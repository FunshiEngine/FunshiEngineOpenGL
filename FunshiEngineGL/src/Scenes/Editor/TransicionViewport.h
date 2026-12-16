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
#ifndef SCENES_EDITOR_TRANSICION_VIEWPORT_H
#define SCENES_EDITOR_TRANSICION_VIEWPORT_H

#include <algorithm>
#include <cmath>

// Logica pura para la transicion suave entre el rect del panel SceneView (t=0)
// y el viewport a pantalla completa (t=1) al ocultar o mostrar el editor.
namespace TransicionViewport {

inline constexpr float kDuracionSeg = 0.18f;

struct RectViewport {
    float x = 0.0f;
    float y = 0.0f;
    float w = 0.0f;
    float h = 0.0f;

    bool valido() const noexcept { return w > 1.0f && h > 1.0f; }
};

inline float smoothstep(float t) noexcept {
    if (!std::isfinite(t)) return 0.0f;
    const float u = std::clamp(t, 0.0f, 1.0f);
    return u * u * (3.0f - 2.0f * u);
}

inline float avanzar(float actual, float objetivo, float dt,
                     float duracion = kDuracionSeg) noexcept {
    const float meta = std::isfinite(objetivo) ? std::clamp(objetivo, 0.0f, 1.0f) : 0.0f;
    if (!std::isfinite(actual)) return meta;
    const float inicio = std::clamp(actual, 0.0f, 1.0f);
    if (!std::isfinite(dt) || dt <= 0.0f) return inicio;
    if (!std::isfinite(duracion) || duracion <= 0.0f) return meta;
    const float paso = dt / duracion;
    if (inicio < meta) return std::min(meta, inicio + paso);
    if (inicio > meta) return std::max(meta, inicio - paso);
    return meta;
}

inline RectViewport interpolar(const RectViewport& panel,
                               const RectViewport& completo,
                               float t) noexcept {
    const float s = smoothstep(t);
    const float inv = 1.0f - s;
    return {panel.x * inv + completo.x * s,
            panel.y * inv + completo.y * s,
            panel.w * inv + completo.w * s,
            panel.h * inv + completo.h * s};
}

inline bool enCurso(float t) noexcept {
    return std::isfinite(t) && t > 0.0f && t < 1.0f;
}

}  // namespace TransicionViewport

#endif  // SCENES_EDITOR_TRANSICION_VIEWPORT_H
