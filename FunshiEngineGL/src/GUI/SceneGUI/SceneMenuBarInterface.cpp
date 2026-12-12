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
#include "../WindowNames.h"
#include "../../Herramientas/IconosGUI/IconosGUI.h"
#include "../../Localizacion/Localizacion.h"
#include "../../Toolchains/GestorToolchains.h"
#include "../Tema/Escala.h"
#include "../Widgets/Widgets.h"
#include "../Tema/TemaEditor.h"
#include "../../Diagnosticos/RegistroDiagnosticos.h"
#include <imgui_internal.h>
#include <algorithm>
#include <cmath>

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
void SceneMenuBarInterface::setOperacionGizmo(std::function<OperacionGizmo()> leer,
                                              std::function<void(OperacionGizmo)> fijar) {
    leerOperacion_ = std::move(leer);
    fijarOperacion_ = std::move(fijar);
}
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

void SceneMenuBarInterface::initGUI() { ImGui::PushID(this); }

// Nombre visible (idioma vigente) de las ventanas que se alternan desde el
// menu "Ventanas"; nullptr para las demas (dock, propia barra, inspector).
static const char* etiquetaVentana(const std::string& nombre) {
    if (nombre == WindowNames::BrowseFile || nombre == WindowNames::ShowFolder ||
        nombre == WindowNames::SelectedObjects ||
        nombre == WindowNames::Terminal || nombre == WindowNames::EditorTexto ||
        nombre == WindowNames::AnimacionesParticulas ||
        nombre == WindowNames::CameraList)
        return WindowNames::nombreVisible(nombre);
    return nullptr;
}

static bool botonSimulacion(const char* id, const char* etiqueta,
                            ImTextureID icono, const ImVec2& tamano) {
    const bool activado = ImGui::Button(id, tamano);
    const ImVec2 minimo = ImGui::GetItemRectMin();
    const bool tieneIcono = icono != ImTextureID_Invalid;
    if (tieneIcono) {
        const float lado = std::min(Ui::px(16.0f), tamano.y - Ui::px(6.0f));
        const ImVec2 posicion(minimo.x + (tamano.x - lado) * 0.5f,
                              minimo.y + (tamano.y - lado) * 0.5f);
        ImGui::GetWindowDrawList()->AddImage(
            icono, posicion, ImVec2(posicion.x + lado, posicion.y + lado));
    }
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", etiqueta);
    return activado;
}

namespace {

// Ventanas de las franjas: sin titulo, sin mover ni redimensionar y sin
// guardarse en imgui.ini (su lugar lo fija el viewport, no el layout).
constexpr ImGuiWindowFlags kFlagsFranja =
    ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
    ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoNav;

}  // namespace

void SceneMenuBarInterface::contentGUI() {
    dibujarMenus();
    dibujarHerramientas();
    dibujarBarraEstado();
}

void SceneMenuBarInterface::dibujarMenus() {
    ImGui::BeginDisabled(modoJuego_ && *modoJuego_);
    if (ImGui::BeginMainMenuBar()) {
        if (ImGui::BeginMenu(Localizacion::etiqueta(Texto::Archivo).c_str())) {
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
        dibujarMenuEditar();
        dibujarMenuObjeto();
        // Menu "Ventanas": permite reabrir los paneles cerrados (p. ej. el
        // explorador, que la config persistia cerrado y no se podia volver a
        // mostrar). Al tildar/destildar se publica VentanaEstadoCambio; main lo
        // aplica a la ventana y lo persiste en la config del proyecto.
        if (ImGui::BeginMenu(Localizacion::etiqueta(Texto::Ventanas).c_str())) {
            static const char* kVentanasEditables[] = {
                WindowNames::BrowseFile, WindowNames::ShowFolder,
                WindowNames::SelectedObjects,
                WindowNames::Terminal, WindowNames::EditorTexto,
                WindowNames::AnimacionesParticulas, WindowNames::CameraList};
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
        dibujarMenuAyuda();
        ImGui::EndMainMenuBar();
    }
    ImGui::EndDisabled();
    dibujarVentanasAyuda();
}

std::string SceneMenuBarInterface::textoAtajo(AccionEditor accion) const {
    const MapaAtajosEditor* mapa = acciones_.atajos ? acciones_.atajos() : nullptr;
    if (!mapa) return std::string();
    const CombinacionTecla& combinacion = mapa->obtener(accion);
    return combinacion.vacia() ? std::string() : combinacion.formatear();
}

void SceneMenuBarInterface::dibujarMenuEditar() {
    if (!ImGui::BeginMenu(Localizacion::etiqueta(Texto::MenuEditar).c_str())) return;
    auto item = [this](Texto texto, AccionEditor accion,
                       const std::function<void()>& hacer,
                       const std::function<bool()>& habilitado) {
        const std::string atajo = textoAtajo(accion);
        const bool activo = hacer && (!habilitado || habilitado());
        if (ImGui::MenuItem(Localizacion::etiqueta(texto).c_str(),
                            atajo.empty() ? nullptr : atajo.c_str(), false, activo))
            hacer();
    };
    item(Texto::MenuDeshacer, AccionEditor::Deshacer, acciones_.deshacer,
         acciones_.puedeDeshacer);
    item(Texto::MenuRehacer, AccionEditor::Rehacer, acciones_.rehacer,
         acciones_.puedeRehacer);
    ImGui::Separator();
    item(Texto::MenuEliminarSeleccion, AccionEditor::EliminarSeleccion,
         acciones_.eliminarSeleccion, acciones_.haySeleccion);
    ImGui::EndMenu();
}

void SceneMenuBarInterface::dibujarMenuObjeto() {
    if (!ImGui::BeginMenu(Localizacion::etiqueta(Texto::MenuObjeto).c_str())) return;
    if (ImGui::MenuItem(Localizacion::etiqueta(Texto::NuevoObjetoSimple).c_str(), nullptr,
                        false, static_cast<bool>(acciones_.nuevoObjeto)))
        acciones_.nuevoObjeto();
    if (ImGui::MenuItem(Localizacion::etiqueta(Texto::AgregarCamara).c_str(), nullptr,
                        false, static_cast<bool>(acciones_.nuevaCamara)))
        acciones_.nuevaCamara();
    ImGui::EndMenu();
}

void SceneMenuBarInterface::dibujarMenuAyuda() {
    if (!ImGui::BeginMenu(Localizacion::etiqueta(Texto::MenuAyuda).c_str())) return;
    if (ImGui::MenuItem(Localizacion::etiqueta(Texto::MenuAtajosTeclado).c_str()))
        abrirAtajos_ = true;
    ImGui::Separator();
    if (ImGui::MenuItem(Localizacion::etiqueta(Texto::MenuAcercaDe).c_str()))
        abrirAcercaDe_ = true;
    ImGui::EndMenu();
}

void SceneMenuBarInterface::dibujarVentanasAyuda() {
    // Los popups se abren fuera de la barra de menu: abiertos desde adentro
    // quedarian con el id del menu y no se volverian a encontrar.
    const std::string tituloAtajos =
        std::string(Localizacion::tr(Texto::MenuAtajosTeclado)) + "###AyudaAtajos";
    const std::string tituloAcercaDe =
        std::string(Localizacion::tr(Texto::MenuAcercaDe)) + "###AyudaAcercaDe";
    if (abrirAtajos_) {
        ImGui::OpenPopup(tituloAtajos.c_str());
        abrirAtajos_ = false;
    }
    if (abrirAcercaDe_) {
        ImGui::OpenPopup(tituloAcercaDe.c_str());
        abrirAcercaDe_ = false;
    }
    const ImVec2 centro = ImGui::GetMainViewport()->GetCenter();

    ImGui::SetNextWindowPos(centro, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(Ui::px(420.0f), Ui::px(460.0f)), ImGuiCond_Appearing);
    if (ImGui::BeginPopupModal(tituloAtajos.c_str(), nullptr, ImGuiWindowFlags_NoSavedSettings)) {
        Widgets::comenzarEstilo();
        const MapaAtajosEditor* mapa = acciones_.atajos ? acciones_.atajos() : nullptr;
        const float altoPie = ImGui::GetFrameHeightWithSpacing() * 2.0f +
                              ImGui::GetTextLineHeightWithSpacing();
        if (ImGui::BeginChild("##ListaAtajos", ImVec2(0.0f, -altoPie), ImGuiChildFlags_Borders)) {
            if (mapa && ImGui::BeginTable("##TablaAtajos", 2,
                                          ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp)) {
                ImGui::TableSetupColumn("##Accion", ImGuiTableColumnFlags_WidthStretch, 0.65f);
                ImGui::TableSetupColumn("##Tecla", ImGuiTableColumnFlags_WidthStretch, 0.35f);
                CategoriaAtajoEditor anterior = static_cast<CategoriaAtajoEditor>(255);
                for (const MetadatoAccionEditor& m : MapaAtajosEditor::metadatos()) {
                    if (m.categoria != anterior) {
                        anterior = m.categoria;
                        ImGui::TableNextRow();
                        ImGui::TableSetColumnIndex(0);
                        ImGui::TextDisabled("%s", MapaAtajosEditor::nombreCategoria(m.categoria));
                    }
                    ImGui::TableNextRow();
                    ImGui::TableSetColumnIndex(0);
                    ImGui::TextUnformatted(m.etiqueta);
                    ImGui::TableSetColumnIndex(1);
                    ImGui::TextUnformatted(mapa->obtener(m.accion).formatear().c_str());
                }
                ImGui::EndTable();
            }
        }
        ImGui::EndChild();
        ImGui::TextDisabled("%s", Localizacion::tr(Texto::AtajosSeCambianEnOpciones));
        if (Widgets::botonAncho(Localizacion::etiqueta(Texto::Cerrar).c_str()) ||
            ImGui::IsKeyPressed(ImGuiKey_Escape, false))
            ImGui::CloseCurrentPopup();
        Widgets::terminarEstilo();
        ImGui::EndPopup();
    }

    ImGui::SetNextWindowPos(centro, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    if (ImGui::BeginPopupModal(tituloAcercaDe.c_str(), nullptr,
                               ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings)) {
        Widgets::comenzarEstilo();
        ImGui::TextUnformatted("FunshiEngine");
#ifdef FUNSHI_VERSION_STR
        ImGui::TextDisabled(Localizacion::tr(Texto::AcercaDeVersion), FUNSHI_VERSION_STR);
#endif
        ImGui::Spacing();
        ImGui::TextUnformatted("Copyright 2026 Gianfranco Ivan Enrique");
        ImGui::TextDisabled("%s", Localizacion::tr(Texto::AcercaDeLicencia));
        ImGui::Spacing();
        if (ImGui::Button(Localizacion::etiqueta(Texto::Cerrar).c_str(),
                          ImVec2(Ui::px(240.0f), 0.0f)) ||
            ImGui::IsKeyPressed(ImGuiKey_Escape, false))
            ImGui::CloseCurrentPopup();
        Widgets::terminarEstilo();
        ImGui::EndPopup();
    }
}

void SceneMenuBarInterface::dibujarHerramientas() {
    ImGuiViewport* viewport = ImGui::GetMainViewport();
    // Mismo estilo que las cajas del Inspector (botones grises, acento solo
    // en lo elegido), asi la franja combina con los paneles.
    Widgets::comenzarEstilo();
    const float alto = std::floor(ImGui::GetFrameHeight() + Ui::px(10.0f));
    const float margenY = std::floor((alto - ImGui::GetFrameHeight()) * 0.5f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(Ui::px(8.0f), margenY));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    const bool abierta = ImGui::BeginViewportSideBar("##BarraHerramientas", viewport,
                                                     ImGuiDir_Up, alto, kFlagsFranja);
    ImGui::PopStyleVar(2);
    if (abierta) {
        const ImVec2 min = ImGui::GetWindowPos();
        const ImVec2 max(min.x + ImGui::GetWindowWidth(), min.y + ImGui::GetWindowHeight());
        ImGui::GetWindowDrawList()->AddLine(ImVec2(min.x, max.y - 1.0f),
                                            ImVec2(max.x, max.y - 1.0f),
                                            ImGui::GetColorU32(ImGuiCol_Border));

        // Izquierda: herramienta del gizmo y su sistema de ejes.
        const bool enJuego = modoJuego_ && *modoJuego_;
        ImGui::BeginDisabled(enJuego);
        if (leerOperacion_ && fijarOperacion_) {
            const char* herramientas[] = {Localizacion::tr(Texto::HerramientaMover),
                                          Localizacion::tr(Texto::HerramientaRotar),
                                          Localizacion::tr(Texto::HerramientaEscalar)};
            static constexpr OperacionGizmo kOperaciones[] = {
                OperacionGizmo::Trasladar, OperacionGizmo::Rotar, OperacionGizmo::Escalar};
            int elegida = -1;
            for (int i = 0; i < 3; ++i)
                if (leerOperacion_() == kOperaciones[i]) elegida = i;
            float ancho = 0.0f;
            for (const char* t : herramientas)
                ancho += ImGui::CalcTextSize(t).x + ImGui::GetStyle().FramePadding.x * 2.0f;
            ancho = std::max(ancho + Ui::px(4.0f), Ui::px(190.0f));
            if (Widgets::segmentado(herramientas, 3, &elegida, 0, ancho) && elegida >= 0)
                fijarOperacion_(kOperaciones[elegida]);
            ImGui::SameLine(0.0f, Ui::px(10.0f));
        }
        if (gizmoGlobal) {
            const char* espacios[] = {Localizacion::tr(Texto::EspacioLocal),
                                      Localizacion::tr(Texto::EspacioGlobal)};
            int espacio = *gizmoGlobal ? 1 : 0;
            float ancho = 0.0f;
            for (const char* t : espacios)
                ancho += ImGui::CalcTextSize(t).x + ImGui::GetStyle().FramePadding.x * 2.0f;
            ancho = std::max(ancho + Ui::px(2.0f), Ui::px(120.0f));
            if (Widgets::segmentado(espacios, 2, &espacio, 0, ancho)) *gizmoGlobal = espacio == 1;
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("G");
        }
        ImGui::EndDisabled();

        // Centro: simulacion. Derecha: nombre del proyecto.
        dibujarBotonesSimulacion(ImGui::GetFrameHeight());
        if (!proyectoActual_.empty()) {
            const float anchoNombre = ImGui::CalcTextSize(proyectoActual_.c_str()).x;
            ImGui::SameLine();
            ImGui::SetCursorPosX(std::max(ImGui::GetCursorPosX(),
                                          ImGui::GetWindowWidth() - anchoNombre - Ui::px(12.0f)));
            ImGui::AlignTextToFramePadding();
            ImGui::TextDisabled("%s", proyectoActual_.c_str());
        }
    }
    ImGui::End();
    Widgets::terminarEstilo();

    // El dialogo de exportacion se dibuja fuera de las franjas, siempre en el
    // mismo lugar del cuadro, con el estilo general. El dueno lo destruye
    // DESPUES de render(), nunca dentro.
    if (mostrarExportDialog_ && exportDialog_) {
        exportDialog_->render();
        if (exportDialog_->debeCerrarse()) {
            mostrarExportDialog_ = false;
            exportDialog_.reset();
        }
    }
}

void SceneMenuBarInterface::dibujarBotonesSimulacion(float alto) {
    if (!toggleBool) return;
    const bool activo = *toggleBool;
    const ImVec2 tamano(std::floor(Ui::px(34.0f)), alto);
    const float separacion = ImGui::GetStyle().ItemSpacing.x;
    const bool pausada = pausada_ && *pausada_;
    char estado[128] = "";
    if (activo)
        std::snprintf(estado, sizeof(estado), Localizacion::tr(Texto::Estado),
                      Localizacion::tr(pausada ? Texto::EstadoPausado : Texto::EstadoActivo),
                      Localizacion::tr(modoJuego_ && *modoJuego_ ? Texto::SufijoJuego
                                                                 : Texto::SufijoDepuracion));
    // Centrado con el ancho real del grupo (botones y texto de estado), para
    // que nada se corra ni se corte en pantallas angostas.
    const int botones = activo ? 3 : 2;
    float ancho = botones * tamano.x + (botones - 1) * separacion;
    if (activo) ancho += separacion + ImGui::CalcTextSize(estado).x;
    ImGui::SameLine();
    ImGui::SetCursorPosX(std::max(ImGui::GetCursorPosX(),
                                  std::floor((ImGui::GetWindowWidth() - ancho) * 0.5f)));
    if (activo) {
        const ImTextureID iconoPausa =
            pausada && iconosGUI_ ? iconosGUI_->getIconoPlay()
                                  : iconosGUI_ ? iconosGUI_->getIconoPausa()
                                               : ImTextureID_Invalid;
        if (botonSimulacion("##pausa", Localizacion::tr(pausada ? Texto::Reanudar : Texto::Pausa),
                            iconoPausa, tamano) &&
            accionSimulacion_)
            accionSimulacion_(AccionSimulacion::Pausa);
        ImGui::SameLine();
        if (botonSimulacion("##reset", Localizacion::tr(Texto::Reset),
                            iconosGUI_ ? iconosGUI_->getIconoReset() : ImTextureID_Invalid,
                            tamano) &&
            accionSimulacion_)
            accionSimulacion_(AccionSimulacion::Reset);
        ImGui::SameLine();
        if (botonSimulacion("##terminar", Localizacion::tr(Texto::Terminar),
                            iconosGUI_ ? iconosGUI_->getIconoStop() : ImTextureID_Invalid,
                            tamano) &&
            accionSimulacion_)
            accionSimulacion_(AccionSimulacion::Terminar);
        ImGui::SameLine();
        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted(estado);
    } else {
        if (botonSimulacion("##depuracion", Localizacion::tr(Texto::Depuracion),
                            iconosGUI_ ? iconosGUI_->getIconoDepuracion() : ImTextureID_Invalid,
                            tamano) &&
            accionSimulacion_)
            accionSimulacion_(AccionSimulacion::IniciarDepuracion);
        ImGui::SameLine();
        if (botonSimulacion("##juego", Localizacion::tr(Texto::Juego),
                            iconosGUI_ ? iconosGUI_->getIconoPlay() : ImTextureID_Invalid,
                            tamano) &&
            accionSimulacion_)
            accionSimulacion_(AccionSimulacion::IniciarJuego);
    }
}

void SceneMenuBarInterface::dibujarBarraEstado() {
    ImGuiViewport* viewport = ImGui::GetMainViewport();
    const float alto = std::floor(ImGui::GetTextLineHeight() + Ui::px(8.0f));
    Widgets::comenzarEstilo();
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(Ui::px(8.0f), 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImGui::GetStyleColorVec4(ImGuiCol_MenuBarBg));
    const bool abierta = ImGui::BeginViewportSideBar("##BarraEstado", viewport, ImGuiDir_Down,
                                                     alto, kFlagsFranja);
    ImGui::PopStyleColor();
    ImGui::PopStyleVar(2);
    if (abierta) {
        const RegistroDiagnosticos::Resumen resumen = RegistroDiagnosticos::global().resumen();
        const ImVec2 min = ImGui::GetWindowPos();
        const float ancho = ImGui::GetWindowWidth();
        ImDrawList* dibujo = ImGui::GetWindowDrawList();
        dibujo->AddLine(min, ImVec2(min.x + ancho, min.y), ImGui::GetColorU32(ImGuiCol_Border));

        // Toda la franja es un boton: un clic abre el registro completo.
        ImGui::SetCursorScreenPos(min);
        if (ImGui::InvisibleButton("##abrirRegistro", ImVec2(ancho, alto))) abrirRegistro();
        const bool encima = ImGui::IsItemHovered();
        if (encima) {
            dibujo->AddRectFilled(min, ImVec2(min.x + ancho, min.y + alto),
                                  ImGui::GetColorU32(ImGuiCol_HeaderHovered, 0.35f));
            ImGui::SetTooltip("%s", Localizacion::tr(Texto::BarraEstadoAbrirRegistro));
        }

        // Derecha: contadores de errores y advertencias, con su color solo si
        // hay alguno.
        const float y = min.y + std::floor((alto - ImGui::GetTextLineHeight()) * 0.5f);
        char errores[64];
        char avisos[64];
        std::snprintf(errores, sizeof(errores), "%s: %zu", Localizacion::tr(Texto::BarraEstadoErrores),
                      resumen.errores);
        std::snprintf(avisos, sizeof(avisos), "%s: %zu", Localizacion::tr(Texto::BarraEstadoAvisos),
                      resumen.advertencias);
        const ImU32 atenuado = ImGui::GetColorU32(TemaEditor::color(TemaEditor::RolColor::Atenuado));
        const ImU32 colorErrores = resumen.errores > 0
                                       ? ImGui::GetColorU32(TemaEditor::color(TemaEditor::RolColor::Error))
                                       : atenuado;
        const ImU32 colorAvisos = resumen.advertencias > 0
                                      ? ImGui::GetColorU32(TemaEditor::color(TemaEditor::RolColor::Aviso))
                                      : atenuado;
        const float hueco = Ui::px(14.0f);
        const float xAvisos = min.x + ancho - Ui::px(10.0f) - ImGui::CalcTextSize(avisos).x;
        const float xErrores = xAvisos - hueco - ImGui::CalcTextSize(errores).x;
        dibujo->AddText(ImVec2(xErrores, y), colorErrores, errores);
        dibujo->AddText(ImVec2(xAvisos, y), colorAvisos, avisos);

        // Izquierda: el ultimo mensaje en una linea, recortado con puntos
        // suspensivos antes de los contadores.
        std::string linea;
        ImU32 color = atenuado;
        if (resumen.hayUltimo) {
            const EventoDiagnostico& e = resumen.ultimo;
            linea = e.modulo.empty() ? e.mensaje : e.modulo + ": " + e.mensaje;
            for (char& c : linea)
                if (c == '\n' || c == '\r' || c == '\t') c = ' ';
            if (e.nivel == NivelDiagnostico::Error || e.nivel == NivelDiagnostico::Critico)
                color = ImGui::GetColorU32(TemaEditor::color(TemaEditor::RolColor::Error));
            else if (e.nivel == NivelDiagnostico::Advertencia)
                color = ImGui::GetColorU32(TemaEditor::color(TemaEditor::RolColor::Aviso));
            else
                color = ImGui::GetColorU32(ImGuiCol_Text);
        } else {
            linea = Localizacion::tr(Texto::BarraEstadoSinMensajes);
        }
        const float xTexto = min.x + Ui::px(10.0f);
        const float limite = xErrores - hueco;
        if (limite > xTexto) {
            ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4(color));
            ImGui::RenderTextEllipsis(dibujo, ImVec2(xTexto, y),
                                      ImVec2(limite, y + ImGui::GetTextLineHeight()), limite,
                                      linea.c_str(), linea.c_str() + linea.size(), nullptr);
            ImGui::PopStyleColor();
        }
    }
    ImGui::End();
    Widgets::terminarEstilo();
}

void SceneMenuBarInterface::abrirRegistro() {
    // El registro completo vive en la pestana "Registro" de la Consola: se
    // abre la ventana (si estaba cerrada), se elige esa pestana y se trae al
    // frente.
    if (busEditor) {
        EditorEvent ev;
        ev.type = EditorEventType::VentanaEstadoCambio;
        ev.nombreVentana = WindowNames::Terminal;
        ev.abierta = true;
        busEditor->publish(ev);
    }
    if (mostrarRegistro_) mostrarRegistro_();
    ImGui::SetWindowFocus(WindowNames::idImGui(WindowNames::Terminal).c_str());
}

void SceneMenuBarInterface::endGUI() { ImGui::PopID(); }
void SceneMenuBarInterface::printGUI() {
    if (stateGUI) { initGUI(); contentGUI(); endGUI(); }
}
