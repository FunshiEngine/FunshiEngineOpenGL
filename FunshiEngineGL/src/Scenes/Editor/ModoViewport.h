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
#ifndef SCENES_EDITOR_MODO_VIEWPORT_H
#define SCENES_EDITOR_MODO_VIEWPORT_H

#include <algorithm>
#include <cmath>
#include <cstdint>

// Modo de interaccion principal con clic izquierdo sobre el viewport de escena.
enum class ModoViewport : std::uint8_t {
    Seleccion = 0,  // Clic izquierdo selecciona / manipula gizmo (clasico)
    Pan = 1         // Arrastrar con clic izquierdo desplaza la camara
};

// Reglas puras sin ImGui ni OpenGL para probar el modo de viewport headless.
namespace ModoViewportUtil {

inline constexpr float kUmbralArrastrePx = 6.0f;

inline bool esPan(ModoViewport modo) noexcept {
    return modo == ModoViewport::Pan;
}

inline bool superoUmbralArrastre(float acumuladoPx) noexcept {
    return std::isfinite(acumuladoPx) && acumuladoPx >= kUmbralArrastrePx;
}

// Traduce un delta de raton en pixeles (dxPx hacia derecha, dyPx hacia abajo)
// a desplazamiento de camara en el plano de vista (derecha, arriba).
// Arrastrar la escena hacia la derecha mueve la camara hacia la izquierda.
inline void desplazamientoMundo(float dxPx, float dyPx, bool ortografica,
                                float orthoSize, float altoViewportPx,
                                float sensibilidadMovimiento,
                                float& outDerecha, float& outArriba) noexcept {
    if (!std::isfinite(dxPx) || !std::isfinite(dyPx)) {
        outDerecha = 0.0f;
        outArriba = 0.0f;
        return;
    }
    float escala = 0.0f;
    if (ortografica) {
        const float alto = std::max(1.0f, std::isfinite(altoViewportPx) ? altoViewportPx : 1.0f);
        const float mediaAltura = std::max(0.05f, std::isfinite(orthoSize) ? orthoSize : 5.0f);
        escala = (2.0f * mediaAltura) / alto;
    } else {
        const float sens =
            std::max(0.1f, std::isfinite(sensibilidadMovimiento) ? sensibilidadMovimiento : 1.0f);
        escala = 0.015f * sens;
    }
    outDerecha = -dxPx * escala;
    outArriba = dyPx * escala;
}

}  // namespace ModoViewportUtil

#endif  // SCENES_EDITOR_MODO_VIEWPORT_H
