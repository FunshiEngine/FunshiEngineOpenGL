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
#include "SceneMenuBarInterface.h"
#include "../Escenas/PanelEscenas.h"
#include "../WindowNames.h"
#include "../../Herramientas/IconosGUI/IconosGUI.h"
#include "../../Localizacion/Localizacion.h"
#include "../../Toolchains/GestorToolchains.h"
#include "../Tema/Escala.h"
#include <imgui_internal.h>

using Localizacion::Texto;

SceneMenuBarInterface::SceneMenuBarInterface(bool state)
    : GeneralUserInterface(
          "MenuBar", state,
          ImGuiWindowFlags_MenuBar | ImGuiWindowFlags_NoTitleBar |
              ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoScrollbar |
              ImGuiWindowFlags_NoScrollWithMouse),
      toggleBool(nullptr) {}
void SceneMenuBarInterface::setActivador(bool* target) { toggleBool = target; }

void SceneMenuBarInterface::setPausa(bool* pausada) noexcept {
    pausada_ = pausada;
}

void SceneMenuBarInterface::setModoJuego(bool* modoJuego) noexcept {
    modoJuego_ = modoJuego;
}

void SceneMenuBarInterface::setAccionSimulacion(
    std::function<void(AccionSimulacion)> accion) {
    accionSimulacion_ = std::move(accion);
}

void SceneMenuBarInterface::setIconosGUI(IconosGUI* iconos) noexcept {
    iconosGUI_ = iconos;
}

void SceneMenuBarInterface::setGizmoGlobal(bool* target) { gizmoGlobal = target; }
bool* SceneMenuBarInterface::getActivador() { return toggleBool; }
void SceneMenuBarInterface::setEditorEventBus(EditorEventBus* bus) {
    busEditor = bus;
}
void SceneMenuBarInterface::setVentanas(const std::map<std::string, bool>& estados) {
    ventanas_ = estados;
}

void SceneMenuBarInterface::setPanelesMods(
    const std::vector<std::pair<std::string, std::string>>& paneles) {
    panelesMods_ = paneles;
}

void SceneMenuBarInterface::setProyectoActual(const std::string& proyecto) {
    proyectoActual_ = proyecto;
    if (exportDialog_) {
        exportDialog_->setProyectoActual(proyecto);
    }
}

void SceneMenuBarInterface::abrirDialogoExportacion() {
    if (!exportDialog_) {
        exportDialog_ = std::make_unique<ExportDialog>(proyectoActual_);
    }
    mostrarExportDialog_ = true;
}

void SceneMenuBarInterface::abrirDialogoExportacionAndroid(
    bool desplegarEnDispositivo) {
    exportDialog_ = std::make_unique<ExportDialog>(proyectoActual_);
    exportDialog_->seleccionarPlataformaAndroid(desplegarEnDispositivo);
    mostrarExportDialog_ = true;
}

void SceneMenuBarInterface::initGUI() {
    // Oculta la pestana/titulo de la barra superior incluso en layouts ya
    // guardados en imgui.ini, dejando una barra limpia y profesional.
    ImGuiWindowClass claseBarra;
    claseBarra.DockNodeFlagsOverrideSet = ImGuiDockNodeFlags_NoTabBar;
    ImGui::SetNextWindowClass(&claseBarra);
    ImGui::Begin(WindowNames::idImGui(getNameGui()).c_str(), nullptr, getFlagGui());
    ImGui::PushID(this);

    // El dialogo de exportacion se renderiza aqui y el dueno lo destruye
    // DESPUES de render(), nunca dentro: hacerlo dentro dejaria el frame
    // corriendo sobre el objeto liberado.
    if (mostrarExportDialog_ && exportDialog_) {
        exportDialog_->render();
        if (exportDialog_->debeCerrarse()) {
            mostrarExportDialog_ = false;
            exportDialog_.reset();
        }
    }
}
// Nombre visible (idioma vigente) de las ventanas que se alternan desde el
// menu "Ventanas"; nullptr para las demas (dock, propia barra, inspector).
static const char* etiquetaVentana(const std::string& nombre) {
    if (nombre == WindowNames::BrowseFile || nombre == WindowNames::ShowFolder ||
        nombre == WindowNames::SelectedObjects || nombre == WindowNames::Status ||
        nombre == WindowNames::Terminal || nombre == WindowNames::EditorTexto ||
        nombre == WindowNames::AnimacionesParticulas ||
        nombre == WindowNames::CameraList || nombre == WindowNames::Escenas)
        return WindowNames::nombreVisible(nombre);
    return nullptr;
}

static bool botonSimulacion(const char* id, const char* etiqueta,
                            ImTextureID icono, const ImVec2& tamano) {
    const bool activado = ImGui::Button(id, tamano);
    const ImVec2 minimo = ImGui::GetItemRectMin();
    const bool tieneIcono = icono != ImTextureID_Invalid;
    if (tieneIcono) {
        const float lado = 20.0f;
        const ImVec2 posicion(minimo.x + (tamano.x - lado) * 0.5f,
                              minimo.y + (tamano.y - lado) * 0.5f);
        ImGui::GetWindowDrawList()->AddImage(
            icono, posicion, ImVec2(posicion.x + lado, posicion.y + lado));
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", etiqueta);
    return activado;
}

void SceneMenuBarInterface::contentGUI() {
    ImGui::BeginDisabled(modoJuego_ && *modoJuego_);
    ImGui::BeginMenuBar();
    if (ImGui::BeginMenu(Localizacion::etiqueta(Texto::Archivo).c_str())) {
        if (panelEscenas_ && panelEscenas_->conectado()) {
            const bool libre = !panelEscenas_->bloqueado();
            if (ImGui::MenuItem(Localizacion::etiqueta(Texto::NuevaEscena).c_str(), nullptr,
                                false, libre))
                panelEscenas_->solicitarNueva();
            if (ImGui::BeginMenu(Localizacion::etiqueta(Texto::AbrirEscena).c_str(), libre)) {
                if (const auto* indice = panelEscenas_->indice()) {
                    const std::string actual = panelEscenas_->actual();
                    std::string elegida;
                    for (const IndiceEscenas::Entrada& e : indice->escenas) {
                        ImGui::PushID(e.id.c_str());
                        if (ImGui::MenuItem(e.nombre.c_str(), nullptr, e.id == actual))
                            elegida = e.id;
                        ImGui::PopID();
                    }
                    if (!elegida.empty()) panelEscenas_->solicitarAbrir(elegida);
                }
                ImGui::EndMenu();
            }
            ImGui::Separator();
        }
        if (ImGui::MenuItem(Localizacion::etiqueta(Texto::ExportarJuego).c_str())) {
            abrirDialogoExportacion();
        }
        if (ImGui::MenuItem("Controles del juego (Input Actions)") && busEditor) {
            EditorEvent ev;
            ev.type = EditorEventType::VentanaEstadoCambio;
            ev.nombreVentana = WindowNames::InputActions;
            ev.abierta = true;
            busEditor->publish(ev);
        }
        ImGui::EndMenu();
    }
    // Menu "Ventanas": permite reabrir los paneles cerrados (p. ej. el
    // explorador, que la config persistia cerrado y no se podia volver a
    // mostrar). Al tildar/destildar se publica VentanaEstadoCambio; main lo
    // aplica a la ventana y lo persiste en la config del proyecto.
    if (ImGui::BeginMenu(Localizacion::etiqueta(Texto::Ventanas).c_str())) {
        static const char* kVentanasEditables[] = {
            WindowNames::BrowseFile, WindowNames::ShowFolder,
            WindowNames::SelectedObjects, WindowNames::Status,
            WindowNames::Terminal, WindowNames::EditorTexto,
            WindowNames::AnimacionesParticulas, WindowNames::CameraList,
            WindowNames::Escenas};
        for (const char* nombre : kVentanasEditables) {
            const char* etiqueta = etiquetaVentana(nombre);
            if (!etiqueta) continue;
            auto it = ventanas_.find(nombre);
            const bool abierta = it != ventanas_.end() ? it->second : true;
            if (ImGui::MenuItem(etiqueta, nullptr, abierta) && busEditor) {
                EditorEvent ev;
                ev.type = EditorEventType::VentanaEstadoCambio;
                ev.nombreVentana = nombre;
                ev.abierta = !abierta;
                busEditor->publish(ev);
            }
        }
        // Paneles que aportan los mods cargados: su lista no es fija (depende
        // de los mods cargados y de los paneles que cada uno registro), asi que
        // llega desde afuera. El estado viaja en el mismo mapa de ventanas.
        if (!panelesMods_.empty()) {
            ImGui::Separator();
            ImGui::TextDisabled("%s", Localizacion::tr(Texto::PanelesDeMods));
            for (const auto& panel : panelesMods_) {
                auto it = ventanas_.find(panel.first);
                const bool abierta =
                    it != ventanas_.end() ? it->second : true;
                if (ImGui::MenuItem(panel.second.c_str(), nullptr, abierta) &&
                    busEditor) {
                    EditorEvent ev;
                    ev.type = EditorEventType::VentanaEstadoCambio;
                    ev.nombreVentana = panel.first.c_str();
                    ev.abierta = !abierta;
                    busEditor->publish(ev);
                }
            }
        }
        ImGui::EndMenu();
    }
    if (gizmoGlobal && ImGui::BeginMenu(Localizacion::etiqueta(Texto::Gizmo).c_str())) {
        // Sistema de coordenadas del gizmo: LOCAL (los ejes rotan con el
        // objeto seleccionado) o GLOBAL (ejes del mundo fijos, el gizmo no
        // rota con el objeto). Tambien se alterna con la tecla G.
        if (*gizmoGlobal) {
            if (ImGui::MenuItem(Localizacion::etiqueta(Texto::LocalEjesDelObjeto).c_str(), "G")) *gizmoGlobal = false;
            ImGui::MenuItem(Localizacion::etiqueta(Texto::GlobalEjesDelMundo).c_str(), "G", true);
        } else {
            ImGui::MenuItem(Localizacion::etiqueta(Texto::LocalEjesDelObjeto).c_str(), "G", true);
            if (ImGui::MenuItem(Localizacion::etiqueta(Texto::GlobalEjesDelMundo).c_str(), "G")) *gizmoGlobal = true;
        }
        ImGui::Separator();
        ImGui::TextDisabled("%s", Localizacion::tr(Texto::LaTeclaGAlternaEntre));
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Android")) {
        auto& tc = GestorToolchains::global();
        if (ImGui::MenuItem("Exportar y ejecutar en dispositivo conectado...")) {
            abrirDialogoExportacionAndroid(true);
        }
        if (ImGui::MenuItem("Configurar y exportar proyecto Android...")) {
            abrirDialogoExportacionAndroid(false);
        }
        ImGui::Separator();
        const bool scrcpyOk = !tc.rutaScrcpy().empty();
        const bool emuOk = !tc.rutaEmulator().empty();
        if (ImGui::MenuItem("Abrir telefono conectado (scrcpy)", nullptr, false, scrcpyOk)) {
            tc.lanzarScrcpy("", nullptr);
        }
        if (ImGui::MenuItem("Iniciar Emulador Android (FunshiPhone_API34)", nullptr, false, emuOk)) {
            tc.lanzarEmulador(GestorToolchains::kNombreAvdPorDefecto, nullptr);
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Controles del juego (Input Actions)") && busEditor) {
            EditorEvent ev;
            ev.type = EditorEventType::VentanaEstadoCambio;
            ev.nombreVentana = WindowNames::InputActions;
            ev.abierta = true;
            busEditor->publish(ev);
        }
        if (!scrcpyOk || !emuOk) {
            ImGui::Separator();
            ImGui::TextDisabled("Instala SDK/Emulador/scrcpy en Opciones -> Proyectos.");
        }
        ImGui::EndMenu();
    }
    ImGui::EndMenuBar();
    ImGui::EndDisabled();
    if (!toggleBool) return;
    const bool activo = *toggleBool;
    ImGui::SetCursorPosX(
        (ImGui::GetWindowWidth() - (activo ? 300.0f : 100.0f)) * 0.5f);
    if (activo) {
        const bool pausada = pausada_ && *pausada_;
        const ImTextureID iconoPausa =
            pausada && iconosGUI_ ? iconosGUI_->getIconoPlay()
                                  : iconosGUI_ ? iconosGUI_->getIconoPausa()
                                               : ImTextureID_Invalid;
        if (botonSimulacion("##pausa", Localizacion::tr(pausada ? Texto::Reanudar : Texto::Pausa),
                            iconoPausa,
                            Ui::px(40, 32)) &&
            accionSimulacion_) {
            accionSimulacion_(AccionSimulacion::Pausa);
        }
        ImGui::SameLine();
        if (botonSimulacion("##reset", Localizacion::tr(Texto::Reset),
                            iconosGUI_ ? iconosGUI_->getIconoReset()
                                       : ImTextureID_Invalid,
                            Ui::px(40, 32)) &&
            accionSimulacion_)
            accionSimulacion_(AccionSimulacion::Reset);
        ImGui::SameLine();
        if (botonSimulacion("##terminar", Localizacion::tr(Texto::Terminar),
                            iconosGUI_ ? iconosGUI_->getIconoStop()
                                       : ImTextureID_Invalid,
                            Ui::px(40, 32)) &&
            accionSimulacion_)
            accionSimulacion_(AccionSimulacion::Terminar);
        ImGui::SameLine();
        ImGui::Text(Localizacion::tr(Texto::Estado),
                    Localizacion::tr(pausada ? Texto::EstadoPausado : Texto::EstadoActivo),
                    Localizacion::tr(modoJuego_ && *modoJuego_ ? Texto::SufijoJuego
                                                               : Texto::SufijoDepuracion));
    } else {
        if (botonSimulacion("##depuracion", Localizacion::tr(Texto::Depuracion),
                            iconosGUI_ ? iconosGUI_->getIconoDepuracion()
                                       : ImTextureID_Invalid,
                            Ui::px(40, 32)) &&
            accionSimulacion_) {
            accionSimulacion_(AccionSimulacion::IniciarDepuracion);
        }
        ImGui::SameLine();
        if (botonSimulacion("##juego", Localizacion::tr(Texto::Juego),
                            iconosGUI_ ? iconosGUI_->getIconoPlay()
                                       : ImTextureID_Invalid,
                            Ui::px(40, 32)) &&
            accionSimulacion_) {
            accionSimulacion_(AccionSimulacion::IniciarJuego);
        }
    }
}
void SceneMenuBarInterface::endGUI() { ImGui::PopID(); ImGui::End(); }
void SceneMenuBarInterface::printGUI() {
    if (stateGUI) { initGUI(); contentGUI(); endGUI(); }
}
