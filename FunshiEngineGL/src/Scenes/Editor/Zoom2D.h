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
#ifndef SCENES_EDITOR_ZOOM2D_H
#define SCENES_EDITOR_ZOOM2D_H

#include <algorithm>
#include <cmath>

// Regla pura del zoom ortografico 2D con la rueda del mouse: cada notch
// multiplica la media altura visible (orthoSize) por un factor fijo, de modo
// que rueda arriba (yoffset > 0) acerca y rueda abajo aleja. Se acota para no
// cruzar el plano ni perder precision.
namespace Zoom2D {

inline constexpr float kMinimo = 0.1f;
inline constexpr float kMaximo = 200.0f;
inline constexpr float kFactorPorNotch = 0.9f;

// Devuelve el nuevo orthoSize. Sin scroll (0) o entradas no finitas conserva el valor actual.
inline float aplicar(float orthoSize, float yoffset) noexcept {
    if (!std::isfinite(orthoSize) || !std::isfinite(yoffset) ||
        orthoSize <= 0.0f || yoffset == 0.0f) {
        return orthoSize;
    }
    const float nuevo = orthoSize * std::pow(kFactorPorNotch, yoffset);
    if (!std::isfinite(nuevo)) return (yoffset > 0.0f) ? kMinimo : kMaximo;
    return std::clamp(nuevo, kMinimo, kMaximo);
}

} // namespace Zoom2D

#endif // SCENES_EDITOR_ZOOM2D_H
