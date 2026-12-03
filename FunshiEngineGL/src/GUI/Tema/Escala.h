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
#ifndef GUI_TEMA_ESCALA_H
#define GUI_TEMA_ESCALA_H

#include <imgui.h>

// Medidas de la interfaz relativas a la fuente vigente. La GUI se diseno para
// la fuente de 13 px de ImGui; Ui::px(n) devuelve esa medida escalada al
// tamano de fuente actual (que ya incluye la escala por DPI del monitor y la
// elegida en Opciones). Asi botones, columnas y paneles crecen con el texto en
// lugar de quedar aplastados o enormes segun el monitor.
namespace Ui {

constexpr float kTamanoFuenteDeDiseno = 13.0f;

inline float px(float pixelesDeDiseno) {
    return pixelesDeDiseno * ImGui::GetFontSize() / kTamanoFuenteDeDiseno;
}

inline ImVec2 px(float x, float y) { return ImVec2(px(x), px(y)); }

}  // namespace Ui

#endif
