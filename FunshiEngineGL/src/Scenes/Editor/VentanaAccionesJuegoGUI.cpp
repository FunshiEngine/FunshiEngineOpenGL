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
#include "VentanaAccionesJuegoGUI.h"

#include <algorithm>
#include <cctype>
#include <cstdio>

#include <imgui.h>
#include "../../Input/Acciones/MapaAccionesJuego.h"

namespace VentanaAccionesJuegoGUI {

void dibujar(bool& abierta, MapaAccionesJuego& mapa,
             const std::function<bool()>& guardar,
             const std::function<void(const std::string&)>& mostrarMensaje) {
    if (!abierta) return;
    ImGui::SetNextWindowSize(ImVec2(560.0f, 420.0f), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Controles del juego (Input Actions)###ControlesJuego",
                      &abierta)) {
        ImGui::End();
        return;
    }

    ImGui::TextDisabled("Presets:");
    ImGui::SameLine();
    if (ImGui::SmallButton("FPS")) {
        mapa.aplicarPreset("fps");
        if (guardar) guardar();
        if (mostrarMensaje)
            mostrarMensaje("Preset FPS aplicado a InputActions.json");
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Plataformas 2D")) {
        mapa.aplicarPreset("platformer2d");
        if (guardar) guardar();
        if (mostrarMensaje) mostrarMensaje("Preset Plataformas 2D aplicado");
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Top-Down")) {
        mapa.aplicarPreset("topdown");
        if (guardar) guardar();
        if (mostrarMensaje) mostrarMensaje("Preset Top-Down aplicado");
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Guardar")) {
        if (guardar && guardar() && mostrarMensaje) {
            mostrarMensaje("InputActions.json guardado");
        }
    }

    ImGui::Separator();

    static char nuevaNombre[64] = "";
    static int nuevoTipo = 0;
    const char* kTipos[] = {"Digital", "Eje1D", "Eje2D"};
    ImGui::SetNextItemWidth(180.0f);
    ImGui::InputTextWithHint("##NuevaAccionNombre", "Nombre", nuevaNombre,
                             sizeof(nuevaNombre));
    ImGui::SameLine();
    ImGui::SetNextItemWidth(100.0f);
    ImGui::Combo("##NuevaAccionTipo", &nuevoTipo, kTipos, 3);
    ImGui::SameLine();
    if (ImGui::Button("+ Accion") && nuevaNombre[0] != '\0') {
        const TipoAccionJuego t =
            nuevoTipo == 1 ? TipoAccionJuego::Eje1D
                           : (nuevoTipo == 2 ? TipoAccionJuego::Eje2D
                                             : TipoAccionJuego::Digital);
        if (mapa.definirAccion(nuevaNombre, t)) {
            nuevaNombre[0] = '\0';
            if (guardar) guardar();
        }
    }

    ImGui::Separator();

    static std::string capturandoAccion;
    static char nuevoCodigo[64] = "SPACE";
    static int nuevoDisp = 0;
    static float nuevaEscala = 1.0f;
    static int nuevoComp = 0;
    const char* kDispositivos[] = {"teclado",       "mouse_boton",
                                   "mouse_eje",     "gamepad_boton",
                                   "gamepad_eje",   "tactil_virtual"};

    if (ImGui::BeginChild("##ListaAccionesJuego", ImVec2(0.0f, 0.0f), true)) {
        const auto accionesCopia = mapa.acciones();
        for (std::size_t idx = 0; idx < accionesCopia.size(); ++idx) {
            const AccionJuego& acc = accionesCopia[idx];
            ImGui::PushID(static_cast<int>(idx));
            const std::string header =
                acc.nombre + "  [" + nombreTipoAccion(acc.tipo) + "] (" +
                std::to_string(acc.bindings.size()) + ")###Acc_" + acc.nombre;
            bool abierto = ImGui::CollapsingHeader(
                header.c_str(), ImGuiTreeNodeFlags_DefaultOpen);
            ImGui::SameLine(ImGui::GetWindowContentRegionMax().x - 75.0f);
            if (ImGui::SmallButton("Eliminar")) {
                mapa.eliminarAccion(acc.nombre);
                if (guardar) guardar();
                ImGui::PopID();
                break;
            }
            if (abierto) {
                for (std::size_t bIdx = 0; bIdx < acc.bindings.size(); ++bIdx) {
                    const BindingEntrada& b = acc.bindings[bIdx];
                    ImGui::PushID(static_cast<int>(bIdx));
                    ImGui::BulletText(
                        "%s : %s (escala=%.2f, comp=%d, zm=%.2f)",
                        nombreDispositivoEntrada(b.dispositivo),
                        b.codigo.c_str(), b.escala, b.componente, b.zonaMuerta);
                    ImGui::SameLine();
                    if (ImGui::SmallButton("X")) {
                        mapa.eliminarBinding(acc.nombre, bIdx);
                        if (guardar) guardar();
                        ImGui::PopID();
                        break;
                    }
                    ImGui::PopID();
                }

                ImGui::Indent();
                ImGui::SetNextItemWidth(120.0f);
                ImGui::Combo("##Disp", &nuevoDisp, kDispositivos, 6);
                ImGui::SameLine();
                ImGui::SetNextItemWidth(110.0f);
                ImGui::InputText("##Cod", nuevoCodigo, sizeof(nuevoCodigo));
                ImGui::SameLine();
                if (capturandoAccion == acc.nombre) {
                    ImGui::SmallButton("Pulsa tecla...");
                    if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
                        capturandoAccion.clear();
                    } else {
                        for (int k = ImGuiKey_NamedKey_BEGIN;
                             k < ImGuiKey_NamedKey_END; ++k) {
                            const ImGuiKey ik = static_cast<ImGuiKey>(k);
                            if (ik == ImGuiKey_MouseLeft ||
                                ik == ImGuiKey_MouseRight ||
                                ik == ImGuiKey_MouseMiddle)
                                continue;
                            if (ImGui::IsKeyPressed(ik, false)) {
                                const char* kn = ImGui::GetKeyName(ik);
                                if (kn && kn[0] != '\0') {
                                    std::string cod = kn;
                                    for (char& c : cod) {
                                        c = static_cast<char>(std::toupper(
                                            static_cast<unsigned char>(c)));
                                    }
                                    std::snprintf(nuevoCodigo,
                                                  sizeof(nuevoCodigo), "%s",
                                                  cod.c_str());
                                    nuevoDisp = 0;
                                    capturandoAccion.clear();
                                }
                                break;
                            }
                        }
                    }
                } else if (ImGui::SmallButton("Capturar")) {
                    capturandoAccion = acc.nombre;
                }
                ImGui::SameLine();
                ImGui::SetNextItemWidth(55.0f);
                ImGui::InputFloat("##Esc", &nuevaEscala, 0.0f, 0.0f, "%.1f");
                ImGui::SameLine();
                ImGui::SetNextItemWidth(45.0f);
                ImGui::InputInt("##Comp", &nuevoComp, 0);
                ImGui::SameLine();
                if (ImGui::SmallButton("+ Binding") && nuevoCodigo[0] != '\0') {
                    BindingEntrada nb;
                    dispositivoEntradaDesdeNombre(kDispositivos[nuevoDisp],
                                                  nb.dispositivo);
                    nb.codigo = nuevoCodigo;
                    nb.escala = nuevaEscala;
                    nb.componente = std::clamp(nuevoComp, 0, 1);
                    mapa.agregarBinding(acc.nombre, nb);
                    if (guardar) guardar();
                }
                ImGui::Unindent();
            }
            ImGui::PopID();
        }
    }
    ImGui::EndChild();
    ImGui::End();
}

} // namespace VentanaAccionesJuegoGUI
