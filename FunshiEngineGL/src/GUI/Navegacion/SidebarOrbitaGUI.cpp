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
#include "SidebarOrbitaGUI.h"

#include <imgui.h>

#include "../../Localizacion/Localizacion.h"
#include "../Tema/Escala.h"
#include "../Widgets/Widgets.h"

using Localizacion::Texto;

float SidebarOrbitaGUI::progreso(float radio, float radioMinimo,
                                 float radioMaximo) {
    if (radioMaximo <= radioMinimo) return 0.0f;
    float avance = (radio - radioMinimo) / (radioMaximo - radioMinimo);
    if (avance < 0.0f) avance = 0.0f;
    if (avance > 1.0f) avance = 1.0f;
    return avance;
}

void SidebarOrbitaGUI::dibujar(const EstadoOrbita& estado) {
    if (!estado.activa) return;
    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                                   ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings |
                                   ImGuiWindowFlags_AlwaysAutoResize;
    Widgets::comenzarEstilo();
    const Widgets::Paleta pal = Widgets::paleta();
    ImGui::SetNextWindowPos(Ui::px(12.0f, 12.0f), ImGuiCond_Always);
    ImGui::PushStyleColor(ImGuiCol_WindowBg,
                          ImVec4(pal.caja.x, pal.caja.y, pal.caja.z, 0.90f));
    ImGui::PushStyleColor(ImGuiCol_Border, pal.borde);
    if (ImGui::Begin("Orbita", nullptr, flags)) {
        ImGui::PushFont(Widgets::fuenteNegrita());
        ImGui::TextUnformatted(Localizacion::tr(Texto::RadioOrbita));
        ImGui::PopFont();
        ImGui::Spacing();

        const float avance = SidebarOrbitaGUI::progreso(estado.radio, estado.radioMinimo,
                                                        estado.radioMaximo);
        const ImVec2 pos = ImGui::GetCursorScreenPos();
        const ImVec2 size = Ui::px(24.0f, 180.0f);
        const float redondeo = Ui::px(3.0f);
        ImDrawList* draw = ImGui::GetWindowDrawList();
        const ImVec4 acento = ImGui::GetStyleColorVec4(ImGuiCol_CheckMark);

        draw->AddRectFilled(pos, ImVec2(pos.x + size.x, pos.y + size.y),
                            ImGui::GetColorU32(pal.campo), redondeo);
        const float fillH = size.y * avance;
        if (fillH > 1.0f) {
            draw->AddRectFilled(
                ImVec2(pos.x, pos.y + size.y - fillH),
                ImVec2(pos.x + size.x, pos.y + size.y),
                ImGui::GetColorU32(ImVec4(acento.x, acento.y, acento.z, 0.85f)), redondeo);
        }
        draw->AddRect(pos, ImVec2(pos.x + size.x, pos.y + size.y),
                      ImGui::GetColorU32(pal.bordeCampo), redondeo);

        ImGui::Dummy(size);
        ImGui::SameLine(0.0f, Ui::px(8.0f));
        ImGui::BeginGroup();
        ImGui::PushFont(Widgets::fuenteNegrita());
        ImGui::Text("%.1f", estado.radio);
        ImGui::PopFont();
        ImGui::Spacing();
        ImGui::TextDisabled(Localizacion::tr(Texto::Min), estado.radioMinimo);
        ImGui::TextDisabled(Localizacion::tr(Texto::Max), estado.radioMaximo);
        ImGui::EndGroup();
    }
    ImGui::End();
    ImGui::PopStyleColor(2);
    Widgets::terminarEstilo();
}
