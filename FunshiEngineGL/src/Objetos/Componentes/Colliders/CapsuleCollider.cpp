/*
    FunshiEngineGL - Motor de juegos 3D con OpenGL e ImGui
    Copyright 2026 Gianfranco Ivan Enrique

    Licensed under the Apache License, Version 2.0 (the "License");
    you may not use this file except in compliance with the License.
    You may obtain a copy of the License at

        http://www.apache.org/licenses/LICENSE-2.0

    Unless required by applicable law or agreed to in writing, software
    distributed under the License is distributed on an "AS IS" BASIS,
    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
    See the License for the specific language governing permissions and
    limitations under the License.

    SPDX-License-Identifier: Apache-2.0
*/
#include "CapsuleCollider.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <memory>
#include <btBulletDynamicsCommon.h>

#include "../../../Rendering/Lineas/LineBuilder.h"
#include "../../../Rendering/Lineas/LineRenderer.h"

namespace {
constexpr std::uint32_t kCapsulaMagic = 0x31504143;  // "CAP1"
constexpr std::uint32_t kCapsulaVersion = 1;
constexpr float kAnchoWire = 2.0f;
constexpr float kPi = 3.14159265358979323846f;
}  // namespace

CapsuleCollider::CapsuleCollider(float radio, float altura, Transform* transformOfDadObject,
                                 GameObject* owner)
    : Collider(radio, transformOfDadObject, owner), altura_(std::max(0.0f, altura)) {}

void CapsuleCollider::setAltura(float altura) {
    if (!std::isfinite(altura)) return;
    altura = std::max(0.0f, altura);
    if (altura == altura_) return;
    altura_ = altura;
    invalidateCollisionShape();
}

void CapsuleCollider::setEje(int eje) {
    const auto nuevo = static_cast<std::uint8_t>(std::clamp(eje, 0, 2));
    if (nuevo == eje_) return;
    eje_ = nuevo;
    invalidateCollisionShape();
}

void CapsuleCollider::mediaCaja(float salida[3]) const {
    for (int i = 0; i < 3; ++i) salida[i] = radio;
    salida[eje_] = radio + altura_ * 0.5f;
}

std::unique_ptr<btCollisionShape> CapsuleCollider::createCollisionShape() {
    switch (eje_) {
        case EjeX: return std::make_unique<btCapsuleShapeX>(radio, altura_);
        case EjeZ: return std::make_unique<btCapsuleShapeZ>(radio, altura_);
        default: return std::make_unique<btCapsuleShape>(radio, altura_);
    }
}

void CapsuleCollider::serializeComponent(std::ofstream* out) {
    Collider::serializeComponent(out);
    out->write(reinterpret_cast<const char*>(&kCapsulaMagic), sizeof(kCapsulaMagic));
    out->write(reinterpret_cast<const char*>(&kCapsulaVersion), sizeof(kCapsulaVersion));
    out->write(reinterpret_cast<const char*>(&altura_), sizeof(altura_));
    out->write(reinterpret_cast<const char*>(&eje_), sizeof(eje_));
}

void CapsuleCollider::deserializeComponent(std::ifstream* in) {
    Collider::deserializeComponent(in);
    if (!*in) return;
    std::uint32_t magic = 0, version = 0;
    in->read(reinterpret_cast<char*>(&magic), sizeof(magic));
    in->read(reinterpret_cast<char*>(&version), sizeof(version));
    if (magic != kCapsulaMagic || version < 1 || version > kCapsulaVersion) {
        in->setstate(std::ios::failbit);
        return;
    }
    float altura = 1.0f;
    std::uint8_t eje = EjeY;
    in->read(reinterpret_cast<char*>(&altura), sizeof(altura));
    in->read(reinterpret_cast<char*>(&eje), sizeof(eje));
    if (!*in) return;
    setAltura(altura);
    setEje(eje);
}

void CapsuleCollider::dibujarCollider(const float color[4]) {
    Transform globalT = getGlobalTransform();
    float modelArr[16];
    buildMatrixFromTransform(&globalT, modelArr);

    static constexpr float kVerde[4] = {0.0f, 1.0f, 0.0f, 1.0f};
    const float* trazo = color ? color : kVerde;
    const float medio = altura_ * 0.5f;
    // Ejes locales: `a` es el de la capsula; `u` y `v` los otros dos.
    const int a = eje_, u = (eje_ + 1) % 3, v = (eje_ + 2) % 3;
    auto punto = [&](float* p, float enA, float enU, float enV) {
        p[a] = enA;
        p[u] = enU;
        p[v] = enV;
    };

    LineBuilder builder;
    constexpr int kSegmentos = 32;
    float pts[kSegmentos + 1][3];
    // Circulos de las dos puntas del cilindro.
    for (float lado : {-medio, medio}) {
        for (int i = 0; i < kSegmentos; ++i) {
            const float t = 2.0f * kPi * i / kSegmentos;
            punto(pts[i], lado, radio * std::cos(t), radio * std::sin(t));
        }
        builder.agregarPolilinea(&pts[0][0], kSegmentos, true, trazo);
    }
    // Contorno en los dos planos que contienen el eje: dos lineas rectas y
    // una media vuelta en cada punta.
    for (int plano = 0; plano < 2; ++plano) {
        for (float signo : {-1.0f, 1.0f}) {
            const int mitad = kSegmentos / 2;
            for (int i = 0; i <= mitad; ++i) {
                const float t = kPi * i / mitad;  // 0..pi
                const float lateral = radio * std::cos(t);
                const float altoPunta = signo * (medio + radio * std::sin(t));
                if (plano == 0)
                    punto(pts[i], altoPunta, lateral, 0.0f);
                else
                    punto(pts[i], altoPunta, 0.0f, lateral);
            }
            builder.agregarPolilinea(&pts[0][0], mitad + 1, false, trazo);
        }
        for (float lateral : {-radio, radio}) {
            if (plano == 0) {
                punto(pts[0], -medio, lateral, 0.0f);
                punto(pts[1], medio, lateral, 0.0f);
            } else {
                punto(pts[0], -medio, 0.0f, lateral);
                punto(pts[1], medio, 0.0f, lateral);
            }
            builder.agregarPolilinea(&pts[0][0], 2, false, trazo);
        }
    }
    lineRenderer().dibujar(builder, obtenerWireBatch(), modelArr, kAnchoWire);
}
