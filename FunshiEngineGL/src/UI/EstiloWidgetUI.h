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
#ifndef ESTILOWIDGETUI_H
#define ESTILOWIDGETUI_H

#include <algorithm>

#include "WidgetUI.h"

// Como se ve un widget segun su estado. Logica pura: la comparten el dibujo
// en pantalla (ImGui) y el dibujo del Canvas en Camara y Mundo, asi un boton
// se ve igual en los tres modos.
namespace EstiloWidgetUI {

// Margen interior de los widgets con texto (en pixeles).
constexpr float kMargenTexto = 2.0f;
// Cuanto se aclara el boton que tiene el raton encima.
constexpr float kClaroHover = 0.25f;
// Cuanto se oscurece un boton que no acepta el raton.
constexpr float kAtenuadoInactivo = 0.6f;

// Color de fondo de un boton con el raton encima (`sobre`) o pulsado.
inline ColorUI fondoBoton(const WidgetUI& widget, bool sobre, bool pulsado) {
    ColorUI fondo = widget.color;
    if (!widget.interactivo) {
        fondo.r *= kAtenuadoInactivo;
        fondo.g *= kAtenuadoInactivo;
        fondo.b *= kAtenuadoInactivo;
    } else if (widget.coloresDeEstado) {
        if (pulsado) {
            fondo = widget.colorPulsado;
        } else if (sobre) {
            fondo = widget.colorSobre;
        }
    } else if (sobre) {
        fondo.r = std::min(1.0f, fondo.r + kClaroHover);
        fondo.g = std::min(1.0f, fondo.g + kClaroHover);
        fondo.b = std::min(1.0f, fondo.b + kClaroHover);
    }
    return fondo;
}

} // namespace EstiloWidgetUI

#endif // ESTILOWIDGETUI_H
