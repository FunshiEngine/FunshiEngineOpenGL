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
#ifndef GUI_TEMA_FUENTESEDITOR_H
#define GUI_TEMA_FUENTESEDITOR_H

// Fuente de la interfaz: Noto Sans (latin y cirilico) con Noto Sans JP
// fusionada para el japones (Fuentes/, ver su LEEME). Cubre los idiomas del
// editor. Si los archivos no estan, queda la fuente por defecto de ImGui.
struct ImFont;

namespace FuentesEditor {

// Tamano base de la fuente en px a escala 1 (la escala del monitor u Opciones
// se aplica aparte con FontScaleDpi).
constexpr float kTamanoBase = 15.0f;

// Carga las fuentes en el atlas del contexto actual. Devuelve false si no se
// encontraron (se uso la fuente por defecto).
bool cargar();

// Noto Sans Bold (con el japones fusionado, igual que la regular) para los
// titulos de las cajas del Inspector. Si Fuentes/NotoSans-Bold.ttf no esta,
// devuelve la fuente regular: nunca nullptr despues de cargar().
ImFont* negrita();

// Noto Sans Mono (con el japones fusionado) para la terminal integrada y el
// editor de codigo. Si Fuentes/NotoSansMono-Regular.ttf no esta, devuelve la
// fuente regular: nunca nullptr despues de cargar().
ImFont* monoespaciada();

}  // namespace FuentesEditor

#endif
