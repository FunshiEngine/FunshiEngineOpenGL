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
#include <string>

#include <imgui.h>

#include "../../GUI/Tema/Escala.h"
#include "../../GUI/Widgets/Widgets.h"
#include "../../GUI/WindowNames.h"
#include "../../Input/Acciones/MapaAccionesJuego.h"
#include "../../Localizacion/Localizacion.h"

namespace VentanaAccionesJuegoGUI {

using Localizacion::Texto;
using Localizacion::etiqueta;
using Localizacion::tr;

void dibujar(bool& abierta, MapaAccionesJuego& mapa,
             const std::function<bool()>& guardar,
             const std::function<void(const std::string&)>& mostrarMensaje) {
    if (!abierta) return;

    Widgets::comenzarEstilo();
    ImGui::SetNextWindowSize(Ui::px(600.0f, 480.0f), ImGuiCond_FirstUseEver);
    const std::string titulo = WindowNames::titulo(WindowNames::InputActions);
    if (!ImGui::Begin(titulo.c_str(), &abierta)) {
        ImGui::End();
        Widgets::terminarEstilo();
        return;
    }

    // Franja superior fija: preajustes y guardado.
    Widgets::comenzarBarraPanel();
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("%s", tr(Texto::AccionesPresets));
    ImGui::SameLine(0.0f, Ui::px(8.0f));
    const Widgets::Segmento presets[] = {
        {ImTextureID_Invalid, tr(Texto::AccionesPresetFps), nullptr},
        {ImTextureID_Invalid, tr(Texto::AccionesPresetPlataformas), nullptr},
        {ImTextureID_Invalid, tr(Texto::AccionesPresetTopDown), nullptr}};
    const int presetPulsado = Widgets::grupoInterruptores("##presetsAcciones", presets, 3, nullptr);
    if (presetPulsado == 0) {
        mapa.aplicarPreset("fps");
        if (guardar) guardar();
        if (mostrarMensaje) mostrarMensaje(tr(Texto::AccionesGuardado));
    } else if (presetPulsado == 1) {
        mapa.aplicarPreset("platformer2d");
        if (guardar) guardar();
        if (mostrarMensaje) mostrarMensaje(tr(Texto::AccionesGuardado));
    } else if (presetPulsado == 2) {
        mapa.aplicarPreset("topdown");
        if (guardar) guardar();
        if (mostrarMensaje) mostrarMensaje(tr(Texto::AccionesGuardado));
    }

    const std::string lblGuardar = etiqueta(Texto::Guardar);
    const float anchoGuardar =
        ImGui::CalcTextSize(lblGuardar.c_str(), nullptr, true).x +
        ImGui::GetStyle().FramePadding.x * 2.0f + Ui::px(12.0f);
    ImGui::SameLine();
    const float sobra = ImGui::GetContentRegionAvail().x - anchoGuardar;
    if (sobra > 0.0f) ImGui::SetCursorPosX(ImGui::GetCursorPosX() + sobra);
    if (Widgets::botonPrincipal(lblGuardar.c_str(), ImVec2(anchoGuardar, 0.0f))) {
        if (guardar && guardar() && mostrarMensaje) {
            mostrarMensaje(tr(Texto::AccionesGuardado));
        }
    }
    Widgets::terminarBarraPanel();

    static char nuevaNombre[64] = "";
    static int nuevoTipo = 0;
    const char* kTipos[] = {tr(Texto::AccionesTipoDigital), tr(Texto::AccionesTipoEje1D),
                            tr(Texto::AccionesTipoEje2D)};

    static std::string capturandoAccion;
    static char nuevoCodigo[64] = "SPACE";
    static int nuevoDisp = 0;
    static float nuevaEscala = 1.0f;
    static int nuevoComp = 0;
    const char* kDispositivos[] = {"teclado",       "mouse_boton",   "mouse_eje",
                                   "gamepad_boton", "gamepad_eje",   "tactil_virtual"};

    ImGui::BeginChild("##cuerpoAccionesJuego", ImVec2(0.0f, 0.0f));

    Widgets::OpcionesCaja opNueva;
    opNueva.sinMenu = true;
    opNueva.abiertaPorDefecto = true;
    if (Widgets::comenzarCaja(tr(Texto::AccionesNueva), "##cajaNuevaAccion", opNueva).abierta) {
        Widgets::campoTexto(tr(Texto::Nombre), nuevaNombre, sizeof(nuevaNombre));
        Widgets::campoCombo(tr(Texto::Tipo), &nuevoTipo, kTipos, 3);
        ImGui::BeginDisabled(nuevaNombre[0] == '\0');
        if (Widgets::botonPrincipal(tr(Texto::AccionesAgregar), ImVec2(0.0f, 0.0f))) {
            const TipoAccionJuego t =
                nuevoTipo == 1 ? TipoAccionJuego::Eje1D
                               : (nuevoTipo == 2 ? TipoAccionJuego::Eje2D
                                                 : TipoAccionJuego::Digital);
            if (mapa.definirAccion(nuevaNombre, t)) {
                nuevaNombre[0] = '\0';
                if (guardar) guardar();
            }
        }
        ImGui::EndDisabled();
    }
    Widgets::terminarCaja();

    const auto accionesCopia = mapa.acciones();
    if (accionesCopia.empty()) {
        Widgets::nota("%s", tr(Texto::AccionesSinAcciones));
    }

    const Widgets::Paleta pal = Widgets::paleta();
    const float altoFila = Widgets::altoFila();
    const float altoCtrl = ImGui::GetFrameHeight();

    for (std::size_t idx = 0; idx < accionesCopia.size(); ++idx) {
        const AccionJuego& acc = accionesCopia[idx];
        ImGui::PushID(static_cast<int>(idx));
        const std::string tituloCaja =
            acc.nombre + "  [" + nombreTipoAccion(acc.tipo) + "] (" +
            std::to_string(acc.bindings.size()) + ")";
        Widgets::OpcionesCaja opAcc;
        opAcc.abiertaPorDefecto = true;
        const Widgets::ResultadoCaja caja =
            Widgets::comenzarCaja(tituloCaja.c_str(), acc.nombre.c_str(), opAcc);

        if (caja.abrirMenu) ImGui::OpenPopup("##menuAccion");
        bool eliminada = false;
        Widgets::comenzarEstiloMenus();
        if (ImGui::BeginPopupContextItem("##menuAccion", ImGuiPopupFlags_MouseButtonRight)) {
            if (Widgets::opcionMenu(tr(Texto::Eliminar))) {
                mapa.eliminarAccion(acc.nombre);
                if (guardar) guardar();
                eliminada = true;
            }
            ImGui::EndPopup();
        }
        Widgets::terminarEstiloMenus();

        if (!eliminada && caja.abierta) {
            for (std::size_t bIdx = 0; bIdx < acc.bindings.size(); ++bIdx) {
                const BindingEntrada& b = acc.bindings[bIdx];
                ImGui::PushID(static_cast<int>(bIdx));
                const ImVec2 p = ImGui::GetCursorScreenPos();
                const float anchoTotal = std::max(1.0f, Widgets::anchoValor());
                const float anchoTexto = std::max(1.0f, anchoTotal - altoCtrl - Ui::px(6.0f));
                const ImVec2 finFila(p.x + anchoTotal, p.y + altoFila);
                ImGui::GetWindowDrawList()->AddRectFilled(
                    p, finFila, ImGui::GetColorU32(bIdx % 2 ? pal.caja : pal.cabecera),
                    Ui::px(3.0f));

                char linea[192];
                std::snprintf(linea, sizeof(linea), "%s : %s",
                              nombreDispositivoEntrada(b.dispositivo), b.codigo.c_str());
                char detalle[96];
                std::snprintf(detalle, sizeof(detalle), "%s %.2f | %s %d",
                              tr(Texto::AccionesEscala), b.escala,
                              tr(Texto::AccionesComponente), b.componente);
                Widgets::contenidoFila(ImVec2(p.x + Ui::px(6.0f), p.y), altoFila,
                                       ImTextureID_Invalid, linea, detalle, p.x + anchoTexto);
                ImGui::SetCursorScreenPos(
                    ImVec2(p.x + anchoTotal - altoCtrl,
                           p.y + std::max(0.0f, (altoFila - altoCtrl) * 0.5f)));
                const bool quitar = ImGui::Button("x##quitarBinding", ImVec2(altoCtrl, altoCtrl));
                ImGui::SetCursorScreenPos(ImVec2(p.x, finFila.y + Ui::px(2.0f)));
                ImGui::Dummy(ImVec2(0.0f, 0.0f));
                ImGui::PopID();
                if (quitar) {
                    mapa.eliminarBinding(acc.nombre, bIdx);
                    if (guardar) guardar();
                    break;
                }
            }

            ImGui::Spacing();
            if (Widgets::seccion(tr(Texto::AccionesAgregarBinding), true)) {
                Widgets::campoCombo(tr(Texto::AccionesDispositivo), &nuevoDisp, kDispositivos, 6);

                Widgets::etiqueta(tr(Texto::AccionesCodigo));
                const bool capturando = (capturandoAccion == acc.nombre);
                const char* lblCap =
                    capturando ? tr(Texto::AccionesPulsaTecla) : tr(Texto::AccionesCapturar);
                const float anchoCap =
                    ImGui::CalcTextSize(lblCap).x + ImGui::GetStyle().FramePadding.x * 2.0f +
                    Ui::px(6.0f);
                const float sep = Ui::px(4.0f);
                ImGui::SetNextItemWidth(std::max(Ui::px(60.0f), Widgets::anchoValor() - anchoCap - sep));
                ImGui::InputText("##Cod", nuevoCodigo, sizeof(nuevoCodigo));
                ImGui::SameLine(0.0f, sep);
                if (capturando) {
                    Widgets::botonPrincipal(lblCap, ImVec2(anchoCap, 0.0f));
                    if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
                        capturandoAccion.clear();
                    } else {
                        for (int k = ImGuiKey_NamedKey_BEGIN; k < ImGuiKey_NamedKey_END; ++k) {
                            const ImGuiKey ik = static_cast<ImGuiKey>(k);
                            if (ik == ImGuiKey_MouseLeft || ik == ImGuiKey_MouseRight ||
                                ik == ImGuiKey_MouseMiddle)
                                continue;
                            if (ImGui::IsKeyPressed(ik, false)) {
                                const char* kn = ImGui::GetKeyName(ik);
                                if (kn && kn[0] != '\0') {
                                    std::string cod = kn;
                                    for (char& ch : cod) {
                                        ch = static_cast<char>(
                                            std::toupper(static_cast<unsigned char>(ch)));
                                    }
                                    std::snprintf(nuevoCodigo, sizeof(nuevoCodigo), "%s",
                                                  cod.c_str());
                                    nuevoDisp = 0;
                                    capturandoAccion.clear();
                                }
                                break;
                            }
                        }
                    }
                } else if (ImGui::Button(lblCap, ImVec2(anchoCap, 0.0f))) {
                    capturandoAccion = acc.nombre;
                }

                Widgets::campoFloat(tr(Texto::AccionesEscala), &nuevaEscala, 0.1f, -10.0f, 10.0f,
                                    "%.1f");
                if (Widgets::campoEntero(tr(Texto::AccionesComponente), &nuevoComp, 0.1f, 0, 1))
                    nuevoComp = std::clamp(nuevoComp, 0, 1);

                ImGui::BeginDisabled(nuevoCodigo[0] == '\0');
                if (Widgets::botonAncho(tr(Texto::AccionesAgregarBinding))) {
                    BindingEntrada nb;
                    dispositivoEntradaDesdeNombre(kDispositivos[nuevoDisp], nb.dispositivo);
                    nb.codigo = nuevoCodigo;
                    nb.escala = nuevaEscala;
                    nb.componente = std::clamp(nuevoComp, 0, 1);
                    mapa.agregarBinding(acc.nombre, nb);
                    if (guardar) guardar();
                }
                ImGui::EndDisabled();
                Widgets::terminarSeccion();
            }
        }
        Widgets::terminarCaja();
        ImGui::PopID();
        if (eliminada) break;
    }

    ImGui::EndChild();
    ImGui::End();
    Widgets::terminarEstilo();
}

}  // namespace VentanaAccionesJuegoGUI
