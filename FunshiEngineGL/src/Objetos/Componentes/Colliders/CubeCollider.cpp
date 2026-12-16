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
#include "CubeCollider.h"

#include <algorithm>
#include <cstring>
#include <memory>
#include <btBulletDynamicsCommon.h>

#include "../../../Rendering/Lineas/LineBuilder.h"
#include "../../../Rendering/Lineas/LineRenderer.h"

namespace {
constexpr float kAnchoWire = 2.0f;
const char kCubeColliderMagicV2[4] = {'F', 'C', 'b', '2'};
} // namespace

CubeCollider::CubeCollider(float radio, Transform* transformOfDadObject,
                           GameObject* owner)
    : Collider(radio, transformOfDadObject, owner),
      halfExtents_{radio, radio, radio} {}

CubeCollider::CubeCollider(float hx, float hy, float hz,
                           Transform* transformOfDadObject, GameObject* owner)
    : Collider(std::max({hx, hy, hz, 0.01f}), transformOfDadObject, owner),
      halfExtents_{hx > 0.f ? hx : 0.5f, hy > 0.f ? hy : 0.5f,
                   hz > 0.f ? hz : 0.5f} {}

void CubeCollider::setRadio(float r) {
    if (r > 0.f) {
        Collider::setRadio(r);
        halfExtents_[0] = r;
        halfExtents_[1] = r;
        halfExtents_[2] = r;
        invalidateCollisionShape();
    }
}

void CubeCollider::setHalfExtents(float hx, float hy, float hz) {
    if (hx > 0.f) halfExtents_[0] = hx;
    if (hy > 0.f) halfExtents_[1] = hy;
    if (hz > 0.f) halfExtents_[2] = hz;
    Collider::setRadio(std::max({halfExtents_[0], halfExtents_[1], halfExtents_[2]}));
    invalidateCollisionShape();
}

void CubeCollider::serializeComponent(std::ofstream* file) {
    if (!file || !file->is_open()) return;
    file->write(kCubeColliderMagicV2, sizeof(kCubeColliderMagicV2));
    Collider::serializeComponent(file);
    file->write(reinterpret_cast<const char*>(halfExtents_), sizeof(halfExtents_));
}

void CubeCollider::deserializeComponent(std::ifstream* file) {
    if (!file || !file->is_open()) return;
    const std::streampos inicio = file->tellg();
    char magic[4] = {};
    file->read(magic, sizeof(magic));
    const bool esV2 =
        file->gcount() == static_cast<std::streamsize>(sizeof(magic)) &&
        std::memcmp(magic, kCubeColliderMagicV2, sizeof(kCubeColliderMagicV2)) == 0;
    if (!esV2) {
        file->clear();
        file->seekg(inicio);
    }
    Collider::deserializeComponent(file);
    if (esV2) {
        file->read(reinterpret_cast<char*>(halfExtents_), sizeof(halfExtents_));
    } else {
        halfExtents_[0] = radio;
        halfExtents_[1] = radio;
        halfExtents_[2] = radio;
    }
}

std::unique_ptr<btCollisionShape> CubeCollider::createCollisionShape() {
    return std::make_unique<btBoxShape>(
        btVector3(halfExtents_[0], halfExtents_[1], halfExtents_[2]));
}

void CubeCollider::dibujarCollider(const float color[4]) {
    Transform globalT = getGlobalTransform();

    float modelArr[16];
    buildMatrixFromTransform(&globalT, modelArr);

    static constexpr float kVerde[4] = {0.0f, 1.0f, 0.0f, 1.0f};
    const float* trazo = color ? color : kVerde;
    const float origen[3] = {0.0f, 0.0f, 0.0f};

    LineBuilder builder;
    builder.agregarCaja(origen, halfExtents_, trazo);
    lineRenderer().dibujar(builder, obtenerWireBatch(), modelArr, kAnchoWire);
}
