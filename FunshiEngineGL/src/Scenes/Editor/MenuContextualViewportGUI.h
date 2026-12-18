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
#ifndef MENU_CONTEXTUAL_VIEWPORT_GUI_H
#define MENU_CONTEXTUAL_VIEWPORT_GUI_H

#include <functional>

class EditorController;
class GUIManager;
class SceneRegistry;

namespace MenuContextualViewportGUI {

struct Contexto {
    GUIManager* managerGUI = nullptr;
    EditorController* editorController = nullptr;
    SceneRegistry* sceneRegistry = nullptr;
    bool modoJuego = false;
    bool* menuActivo = nullptr;
    bool* ventanaCamarasAbierta = nullptr;
    bool* menuPendiente = nullptr;
    float x = 0.0f;
    float y = 0.0f;
    std::function<void()> crearObjetoSimple;
    std::function<void()> agregarCamara;
};

void dibujar(const Contexto& ctx);

} // namespace MenuContextualViewportGUI

#endif // MENU_CONTEXTUAL_VIEWPORT_GUI_H
