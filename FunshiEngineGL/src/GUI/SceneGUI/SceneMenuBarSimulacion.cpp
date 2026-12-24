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
// Panel de simulacion: los botones de la barra de herramientas, solos, en una
// franja arriba del todo mientras la simulacion corre con el editor oculto.
#include "SceneMenuBarInterface.h"

#include <cmath>
#include <imgui_internal.h>

#include "../Tema/Escala.h"
#include "../Widgets/Widgets.h"

void SceneMenuBarInterface::dibujarPanelSimulacion() {
    ImGuiViewport* viewport = ImGui::GetMainViewport();
    if (!viewport) return;
    Widgets::comenzarEstilo();
    const float alto = std::floor(ImGui::GetFrameHeight() + Ui::px(10.0f));
    const float margenY = std::floor((alto - ImGui::GetFrameHeight()) * 0.5f);
    ImGui::SetNextWindowPos(viewport->Pos);
    ImGui::SetNextWindowSize(ImVec2(viewport->Size.x, alto));
    ImGui::SetNextWindowViewport(viewport->ID);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(Ui::px(8.0f), margenY));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
    constexpr ImGuiWindowFlags kFlags =
        ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
        ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoNav |
        ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoFocusOnAppearing;
    const bool abierta = ImGui::Begin("##PanelSimulacion", nullptr, kFlags);
    ImGui::PopStyleVar(3);
    if (abierta) {
        // Por encima de la GUI del editor, que sigue dibujandose invisible.
        ImGui::BringWindowToDisplayFront(ImGui::GetCurrentWindow());
        const ImVec2 min = ImGui::GetWindowPos();
        const ImVec2 max(min.x + ImGui::GetWindowWidth(), min.y + ImGui::GetWindowHeight());
        ImGui::GetWindowDrawList()->AddLine(ImVec2(min.x, max.y - 1.0f),
                                            ImVec2(max.x, max.y - 1.0f),
                                            ImGui::GetColorU32(ImGuiCol_Border));
        ImGui::Dummy(ImVec2(0.0f, 0.0f));
        dibujarBotonesSimulacion(ImGui::GetFrameHeight());
    }
    ImGui::End();
    Widgets::terminarEstilo();
}
