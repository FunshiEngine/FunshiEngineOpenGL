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
#include "RotacionEuler.h"

#include <algorithm>
#include <cmath>

#include <glm/gtc/quaternion.hpp>

namespace RotacionEuler {

namespace {
constexpr float kEpsilon = 1e-6f;

// -0.0 se ve como "-0.0" en el campo: se limpia.
float limpiar(float v) { return std::fabs(v) < 1e-4f ? 0.0f : v; }
}  // namespace

glm::vec3 aEuler(float anguloGrados, const glm::vec3& eje) {
    const float largo = glm::length(eje);
    if (largo < kEpsilon || std::fabs(anguloGrados) < kEpsilon) return glm::vec3(0.0f);
    const glm::quat q = glm::angleAxis(glm::radians(anguloGrados), eje / largo);
    const glm::vec3 e = glm::degrees(glm::eulerAngles(q));
    return glm::vec3(limpiar(e.x), limpiar(e.y), limpiar(e.z));
}

void desdeEuler(const glm::vec3& eulerGrados, float& anguloGrados, glm::vec3& eje) {
    glm::quat q = glm::quat(glm::radians(eulerGrados));
    // La misma rotacion con el angulo mas corto (de 0 a 180 grados).
    if (q.w < 0.0f) q = -q;
    const float s = std::sqrt(std::max(0.0f, 1.0f - q.w * q.w));
    if (s < kEpsilon) {
        anguloGrados = 0.0f;
        eje = glm::vec3(0.0f, 0.0f, 1.0f);
        return;
    }
    anguloGrados = glm::degrees(2.0f * std::acos(std::min(1.0f, q.w)));
    eje = glm::vec3(q.x, q.y, q.z) / s;
}

}  // namespace RotacionEuler
