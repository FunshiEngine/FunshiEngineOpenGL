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
#include "AnimadorTransform.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>

#include "../../../Configuracion/EditorConfig.h"
#include "../../GameObject.h"
#include "../Escena/Transform.h"
#include "../RigidBody/RigidBody.h"

namespace {

// Marcador binario del payload de AnimadorTransform (v1).
const char kAnimadorTransformMagicV1[4] = {'F', 'A', '3', '1'};
constexpr std::size_t kMaxRutaClip = 4096;
constexpr float kMaxVelocidad = 100.0f;

void escribirPath(std::ofstream* file, const std::string& path) {
    const std::uint32_t len = static_cast<std::uint32_t>(path.size());
    file->write(reinterpret_cast<const char*>(&len), sizeof(len));
    file->write(path.data(), static_cast<std::streamsize>(len));
}

void leerPath(std::ifstream* file, std::string& path) {
    std::uint32_t len = 0;
    file->read(reinterpret_cast<char*>(&len), sizeof(len));
    if (len > kMaxRutaClip) {
        file->seekg(static_cast<std::streamoff>(len), std::ios::cur);
        path.clear();
        return;
    }
    path.assign(len, '\0');
    if (len > 0) file->read(path.data(), static_cast<std::streamsize>(len));
}

}  // namespace

AnimadorTransform::AnimadorTransform() = default;

void AnimadorTransform::setRutaClip(const std::string& ruta) {
    rutaClip_ = ruta;
    tiempoActual_ = 0.0f;
    recargarClip();
}

void AnimadorTransform::setClipEnMemoria(
    std::shared_ptr<const ClipAnimacion> clip) {
    clip_ = std::move(clip);
    errorClip_.clear();
    tiempoActual_ = 0.0f;
    if (clip_) bucle_ = clip_->bucle;
}

void AnimadorTransform::setVelocidad(float velocidad) noexcept {
    if (!std::isfinite(velocidad)) return;
    if (velocidad < 0.0f) velocidad = 0.0f;
    if (velocidad > kMaxVelocidad) velocidad = kMaxVelocidad;
    velocidad_ = velocidad;
}

void AnimadorTransform::setTiempoActual(float tiempo) noexcept {
    if (!std::isfinite(tiempo) || tiempo < 0.0f) tiempo = 0.0f;
    const float dur = duracion();
    if (dur > 0.0f && tiempo > dur) tiempo = dur;
    tiempoActual_ = tiempo;
}

void AnimadorTransform::recargarClip() {
    clip_.reset();
    errorClip_.clear();
    if (rutaClip_.empty()) return;
    auto cargado = std::make_shared<ClipAnimacion>();
    std::string error;
    if (!cargarClipDesdeJson(EditorConfig::absolutizarRuta(rutaClip_), *cargado,
                             error)) {
        errorClip_ = error;
        return;
    }
    clip_ = cargado;
}

void AnimadorTransform::aplicarPoseActual(GameObject& owner) const {
    if (!clip_ || clip_->keyframes.empty()) return;
    Transform* transform = owner.getComponent<Transform>();
    if (!transform) return;

    const PoseAnimacion pose = clip_->evaluar(tiempoActual_);
    if (pose.tienePosicion) {
        transform->setTranslatef(pose.posicion[0], pose.posicion[1],
                                 pose.posicion[2]);
    }
    if (pose.tieneRotacion) {
        transform->setRotatef(pose.rotacion[0], pose.rotacion[1],
                              pose.rotacion[2], pose.rotacion[3]);
    }
    if (pose.tieneEscala) {
        transform->setScalef(pose.escala[0], pose.escala[1], pose.escala[2]);
    }
    if (pose.tienePosicion || pose.tieneRotacion) {
        if (RigidBody* body = owner.getComponent<RigidBody>())
            body->syncGameObjectToPhysics(false);
    }
}

void AnimadorTransform::onUpdate(GameObject& owner, float deltaTime) {
    if (!reproduciendo_ || !clip_ || clip_->keyframes.empty()) return;
    if (deltaTime <= 0.0f || velocidad_ <= 0.0f) return;

    tiempoActual_ += deltaTime * velocidad_;
    const float dur = clip_->duracion();
    if (dur > 0.0f) {
        if (bucle_) {
            tiempoActual_ = std::fmod(tiempoActual_, dur);
            if (tiempoActual_ < 0.0f) tiempoActual_ += dur;
        } else if (tiempoActual_ >= dur) {
            tiempoActual_ = dur;
            reproduciendo_ = false;
        }
    }
    aplicarPoseActual(owner);
}

void AnimadorTransform::serializeComponent(std::ofstream* file) {
    if (!file || !file->is_open()) return;
    file->write(kAnimadorTransformMagicV1, sizeof(kAnimadorTransformMagicV1));
    file->write(reinterpret_cast<const char*>(&velocidad_), sizeof(float));
    const std::uint8_t flags[2] = {
        static_cast<std::uint8_t>(bucle_ ? 1 : 0),
        static_cast<std::uint8_t>(reproduciendo_ ? 1 : 0),
    };
    file->write(reinterpret_cast<const char*>(flags), sizeof(flags));
    escribirPath(file, EditorConfig::relativizarRuta(rutaClip_));
}

void AnimadorTransform::deserializeComponent(std::ifstream* file) {
    if (!file || !file->is_open()) return;

    char magic[4] = {};
    file->read(magic, sizeof(magic));
    const bool conDatos =
        file->gcount() == static_cast<std::streamsize>(sizeof(magic)) &&
        std::memcmp(magic, kAnimadorTransformMagicV1, sizeof(magic)) == 0;
    if (!conDatos) {
        file->seekg(-static_cast<std::streamoff>(sizeof(magic)), std::ios::cur);
        return;
    }

    float vel = 1.0f;
    file->read(reinterpret_cast<char*>(&vel), sizeof(float));
    setVelocidad(vel);

    std::uint8_t flags[2] = {1, 1};
    file->read(reinterpret_cast<char*>(flags), sizeof(flags));
    bucle_ = flags[0] != 0;
    reproduciendo_ = flags[1] != 0;

    leerPath(file, rutaClip_);
    tiempoActual_ = 0.0f;
}

void AnimadorTransform::onLoaded(GameObject& /*owner*/) {
    recargarClip();
}
