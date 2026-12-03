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
#include "FuentesEditor.h"

#include <iostream>

#include <imgui.h>

#include "../../Herramientas/IconosGUI/RutasIconos.h"

namespace FuentesEditor {

bool cargar() {
    ImGuiIO& io = ImGui::GetIO();
    const std::string latina = RutasIconos::resolverRecurso("Fuentes", "NotoSans-Regular.ttf");
    const std::string japonesa = RutasIconos::resolverRecurso("Fuentes", "NotoSansJP-Regular.otf");
    if (latina.empty()) {
        std::cerr << "[fuentes] no se encontro Fuentes/NotoSans-Regular.ttf: se usa la fuente "
                     "por defecto (solo latin)\n";
        io.Fonts->AddFontDefault();
        return false;
    }
    io.Fonts->AddFontFromFileTTF(latina.c_str(), kTamanoBase);
    if (!japonesa.empty()) {
        ImFontConfig fusion;
        fusion.MergeMode = true;
        io.Fonts->AddFontFromFileTTF(japonesa.c_str(), kTamanoBase, &fusion);
    } else {
        std::cerr << "[fuentes] no se encontro Fuentes/NotoSansJP-Regular.otf: el japones no "
                     "se va a ver\n";
    }
    ImGui::GetStyle().FontSizeBase = kTamanoBase;
    return true;
}

}  // namespace FuentesEditor
