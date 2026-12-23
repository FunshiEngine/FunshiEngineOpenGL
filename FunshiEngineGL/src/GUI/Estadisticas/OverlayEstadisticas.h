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
#ifndef OVERLAYESTADISTICAS_H
#define OVERLAYESTADISTICAS_H

#include <string>
#include <vector>

struct ImDrawList;
namespace Rendering {
struct EstadisticasCuadro;
}

// Recuadro de estadisticas de rendimiento sobre la vista de escena.
namespace OverlayEstadisticas {

// Lineas de texto (ya traducidas) para unos contadores.
std::vector<std::string> lineas(const Rendering::EstadisticasCuadro& promedio);

// Dibuja el recuadro en la esquina superior izquierda del rectangulo dado.
void dibujar(ImDrawList* lista, float x, float y, float ancho, float alto);

}  // namespace OverlayEstadisticas

#endif  // OVERLAYESTADISTICAS_H
