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
#include "MenuContextualViewportGUI.h"

#include <string>

#include <imgui.h>

#include "../../Events/EditorEventBus.h"
#include "../../GUI/SceneGUI/MenuCrearInterfaz.h"
#include "../../GUI/WindowNames.h"
#include "../../GUIManager/GUIManager.h"
#include "../../Localizacion/Localizacion.h"
#include "../../Mods/Api/RegistroPanelesMods.h"

namespace MenuContextualViewportGUI {

using Localizacion::Texto;

void dibujar(const Contexto& ctx) {
    if (!ctx.menuPendiente || !ctx.menuActivo || !ctx.ventanaCamarasAbierta) {
        return;
    }
    if (!ctx.managerGUI || ctx.modoJuego) {
        *ctx.menuPendiente = false;
        return;
    }

    if (*ctx.menuPendiente) {
        ImGui::SetNextWindowPos(ImVec2(ctx.x, ctx.y), ImGuiCond_Appearing);
        ImGui::OpenPopup("###MenuContextualViewport");
        *ctx.menuPendiente = false;
    }

    if (!ImGui::BeginPopup("###MenuContextualViewport")) return;

    if (ImGui::MenuItem(Localizacion::etiqueta(Texto::NuevoObjetoSimple).c_str())) {
        if (ctx.crearObjetoSimple) ctx.crearObjetoSimple();
    }
    if (ImGui::MenuItem(Localizacion::etiqueta(Texto::AgregarCamara).c_str())) {
        if (ctx.agregarCamara) ctx.agregarCamara();
    }
    MenuCrearInterfaz::dibujar(ctx.editorController, ctx.sceneRegistry);

    ImGui::Separator();

    if (ImGui::BeginMenu(Localizacion::etiqueta(Texto::EstablecerPanel).c_str())) {
        const auto estados = ctx.managerGUI->obtenerEstadosVentanas();
        EditorEventBus* bus = ctx.managerGUI->getEditorEventBus();
        auto publicarPanel = [&](const char* nombre, bool abrir) {
            if (abrir && !(*ctx.menuActivo)) *ctx.menuActivo = true;
            if (bus) {
                EditorEvent ev;
                ev.type = EditorEventType::VentanaEstadoCambio;
                ev.nombreVentana = nombre ? nombre : "";
                ev.abierta = abrir;
                bus->publish(ev);
            } else if (std::string(nombre) == WindowNames::CameraList) {
                *ctx.ventanaCamarasAbierta = abrir;
            } else {
                ctx.managerGUI->setEstadoVentana(nombre, abrir);
            }
        };

        static const char* kPanelesViewport[] = {
            WindowNames::MenuBar,
            WindowNames::SelectedObjects,
            WindowNames::BrowseFile,
            WindowNames::ShowFolder,
            WindowNames::Terminal,
            WindowNames::EditorTexto,
            WindowNames::AnimacionesParticulas,
            WindowNames::CameraList};
        for (const char* nombre : kPanelesViewport) {
            const char* etiqueta = WindowNames::nombreVisible(nombre);
            if (!etiqueta) continue;
            bool abierta = true;
            if (std::string(nombre) == WindowNames::CameraList) {
                abierta = *ctx.ventanaCamarasAbierta;
            } else {
                const auto it = estados.find(nombre);
                abierta = it != estados.end() ? it->second : true;
            }
            if (ImGui::MenuItem(etiqueta, nullptr, abierta)) {
                publicarPanel(nombre, !abierta);
            }
        }

        const auto& panelesMods =
            FunshiMods::RegistroPanelesMods::global().paneles();
        if (!panelesMods.empty()) {
            ImGui::Separator();
            ImGui::TextDisabled("%s", Localizacion::tr(Texto::PanelesDeMods));
            for (const FunshiMods::PanelMod& panel : panelesMods) {
                const auto it = estados.find(panel.nombreVentana);
                const bool abierta =
                    it != estados.end() ? it->second : panel.abierta;
                if (ImGui::MenuItem(panel.titulo.c_str(), nullptr, abierta)) {
                    publicarPanel(panel.nombreVentana.c_str(), !abierta);
                }
            }
        }

        ImGui::Separator();
        if (ImGui::MenuItem(Localizacion::etiqueta(Texto::RestaurarPaneles).c_str())) {
            static const char* kPanelesPorDefecto[] = {
                WindowNames::MenuBar,
                WindowNames::SelectedObjects,
                WindowNames::BrowseFile,
                WindowNames::ShowFolder,
                WindowNames::Terminal};
            for (const char* nombre : kPanelesPorDefecto) {
                publicarPanel(nombre, true);
            }
            *ctx.menuActivo = true;
        }
        ImGui::EndMenu();
    }

    ImGui::Separator();
    if (ImGui::MenuItem(
            Localizacion::etiqueta(*ctx.menuActivo ? Texto::OcultarInterfaz
                                                   : Texto::MostrarInterfaz).c_str(),
            "E")) {
        *ctx.menuActivo = !(*ctx.menuActivo);
    }

    ImGui::EndPopup();
}

} // namespace MenuContextualViewportGUI
