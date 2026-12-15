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

void SceneMenuBarInterface::setDimensionProyecto(bool dosD) noexcept { dosD_ = dosD; }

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
        nombre == WindowNames::CameraList || nombre == WindowNames::Escenas)
        return WindowNames::nombreVisible(nombre);
    return nullptr;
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

ImTextureID SceneMenuBarInterface::icono(const char* ruta) const {
    if (!iconosGUI_) return ImTextureID_Invalid;
    return iconosGUI_->getIconoComponente(std::string("GUI-Image/") + ruta);
}

void SceneMenuBarInterface::publicarVentana(const char* nombre, bool abierta) {
    if (!busEditor) return;
    EditorEvent ev;
    ev.type = EditorEventType::VentanaEstadoCambio;
    ev.nombreVentana = nombre;
    ev.abierta = abierta;
    busEditor->publish(ev);
}

void SceneMenuBarInterface::dibujarMenus() {
    ImGui::BeginDisabled(modoJuego_ && *modoJuego_);
    // Barra mas alta y oscura que la de herramientas; los desplegables son
    // cajas grises redondeadas con icono, texto y el atajo en una pastilla.
    Widgets::comenzarEstiloMenus();
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(Ui::px(8.0f), Ui::px(6.0f)));
    ImGui::PushStyleColor(ImGuiCol_MenuBarBg, ImVec4(0.115f, 0.115f, 0.115f, 1.0f));
    if (ImGui::BeginMainMenuBar()) {
        ImGui::PopStyleVar();
        // Marca a la izquierda: el cubo del editor (el isotipo se ve borroso a
        // este tamano porque su textura no tiene mipmaps).
        const ImTextureID marca = icono("Inspector/cubo.png");
        if (marca != ImTextureID_Invalid) {
            const float lado = std::round(ImGui::GetFontSize() + Ui::px(2.0f));
            const ImVec2 p = ImGui::GetCursorScreenPos();
            const float y = p.y + std::floor((ImGui::GetFrameHeight() - lado) * 0.5f);
            ImGui::GetWindowDrawList()->AddImage(marca, ImVec2(p.x + Ui::px(2.0f), y),
                                                 ImVec2(p.x + Ui::px(2.0f) + lado, y + lado));
            ImGui::Dummy(ImVec2(lado + Ui::px(6.0f), lado));
            ImGui::SameLine();
        }
        if (ImGui::BeginMenu(Localizacion::etiqueta(Texto::Archivo).c_str())) {
            if (panelEscenas_ && panelEscenas_->conectado()) {
                const bool libre = !panelEscenas_->bloqueado();
                if (Widgets::opcionMenu(Localizacion::etiqueta(Texto::NuevaEscena).c_str(),
                                        ImTextureID_Invalid, nullptr, false, libre))
                    panelEscenas_->solicitarNueva();
                if (ImGui::BeginMenu(Localizacion::etiqueta(Texto::AbrirEscena).c_str(), libre)) {
                    if (const auto* indice = panelEscenas_->indice()) {
                        const std::string actual = panelEscenas_->actual();
                        std::string elegida;
                        for (const IndiceEscenas::Entrada& e : indice->escenas) {
                            ImGui::PushID(e.id.c_str());
                            if (Widgets::opcionMenu(e.nombre.c_str(), ImTextureID_Invalid,
                                                    nullptr, e.id == actual))
                                elegida = e.id;
                            ImGui::PopID();
                        }
                        if (!elegida.empty()) panelEscenas_->solicitarAbrir(elegida);
                    }
                    ImGui::EndMenu();
                }
                ImGui::Separator();
            }
            if (Widgets::opcionMenu(Localizacion::etiqueta(Texto::ExportarJuego).c_str(),
                                    icono("package-white.png")))
                abrirDialogoExportacion();
            if (Widgets::opcionMenu("Controles del juego (Input Actions)",
                                    icono("gamepad-white.png")))
                publicarVentana(WindowNames::InputActions, true);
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
                WindowNames::AnimacionesParticulas, WindowNames::CameraList,
                WindowNames::Escenas};
            for (const char* nombre : kVentanasEditables) {
                const char* etiqueta = etiquetaVentana(nombre);
                if (!etiqueta) continue;
                auto it = ventanas_.find(nombre);
                const bool abierta = it != ventanas_.end() ? it->second : true;
                if (Widgets::opcionMenu(etiqueta, ImTextureID_Invalid, nullptr, abierta))
                    publicarVentana(nombre, !abierta);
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
                    if (Widgets::opcionMenu(panel.second.c_str(), icono("Component-Image/plugin-white.png"),
                                            nullptr, abierta))
                        publicarVentana(panel.first.c_str(), !abierta);
                }
            }
            ImGui::EndMenu();
        }
        if (gizmoGlobal && ImGui::BeginMenu(Localizacion::etiqueta(Texto::Gizmo).c_str())) {
            // Sistema de coordenadas del gizmo: LOCAL (los ejes rotan con el
            // objeto seleccionado) o GLOBAL (ejes del mundo fijos, el gizmo no
            // rota con el objeto). Tambien se alterna con la tecla G.
            if (Widgets::opcionMenu(Localizacion::etiqueta(Texto::LocalEjesDelObjeto).c_str(),
                                    icono("Inspector/cubo.png"), "G", !*gizmoGlobal))
                *gizmoGlobal = false;
            if (Widgets::opcionMenu(Localizacion::etiqueta(Texto::GlobalEjesDelMundo).c_str(),
                                    icono("Inspector/scene-white.png"), "G", *gizmoGlobal))
                *gizmoGlobal = true;
            ImGui::Separator();
            ImGui::TextDisabled("%s", Localizacion::tr(Texto::LaTeclaGAlternaEntre));
            ImGui::EndMenu();
        }
        if (ImGui::BeginMenu("Android")) {
            auto& tc = GestorToolchains::global();
            if (Widgets::opcionMenu("Exportar y ejecutar en dispositivo conectado...",
                                    icono("MenuBar/play-button-triangle-white.png")))
                abrirDialogoExportacionAndroid(true);
            if (Widgets::opcionMenu("Configurar y exportar proyecto Android...",
                                    icono("package-white.png")))
                abrirDialogoExportacionAndroid(false);
            ImGui::Separator();
            const bool scrcpyOk = !tc.rutaScrcpy().empty();
            const bool emuOk = !tc.rutaEmulator().empty();
            if (Widgets::opcionMenu("Abrir telefono conectado (scrcpy)",
                                    icono("Component-Image/video-white.png"), nullptr, false,
                                    scrcpyOk))
                tc.lanzarScrcpy("", nullptr);
            if (Widgets::opcionMenu("Iniciar Emulador Android (FunshiPhone_API34)",
                                    icono("Component-Image/comp-network-white.png"), nullptr,
                                    false, emuOk))
                tc.lanzarEmulador(GestorToolchains::kNombreAvdPorDefecto, nullptr);
            ImGui::Separator();
            if (Widgets::opcionMenu("Controles del juego (Input Actions)",
                                    icono("gamepad-white.png")))
                publicarVentana(WindowNames::InputActions, true);
            if (!scrcpyOk || !emuOk) {
                ImGui::Separator();
                ImGui::TextDisabled("Instala SDK/Emulador/scrcpy en Opciones -> Proyectos.");
            }
            ImGui::EndMenu();
        }
        dibujarMenuAyuda();

        // Derecha: proyecto abierto y su dimension.
        if (!proyectoActual_.empty()) {
            const std::string texto = proyectoActual_ + "  \xC2\xB7  " + (dosD_ ? "2D" : "3D");
            const float ancho = ImGui::CalcTextSize(texto.c_str()).x;
            const float x = ImGui::GetWindowWidth() - ancho - Ui::px(14.0f);
            if (x > ImGui::GetCursorPosX()) {
                ImGui::SetCursorPosX(x);
                ImGui::TextDisabled("%s", texto.c_str());
            }
        }
        ImGui::EndMainMenuBar();
    } else {
        ImGui::PopStyleVar();
    }
    ImGui::PopStyleColor();
    Widgets::terminarEstiloMenus();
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
    auto item = [this](Texto texto, const char* rutaIcono, AccionEditor accion,
                       const std::function<void()>& hacer,
                       const std::function<bool()>& habilitado) {
        const std::string atajo = textoAtajo(accion);
        const bool activo = hacer && (!habilitado || habilitado());
        if (Widgets::opcionMenu(Localizacion::etiqueta(texto).c_str(), icono(rutaIcono),
                                atajo.empty() ? nullptr : atajo.c_str(), false, activo))
            hacer();
    };
    item(Texto::MenuDeshacer, "MenuBar/restart-button-white.png", AccionEditor::Deshacer,
         acciones_.deshacer, acciones_.puedeDeshacer);
    item(Texto::MenuRehacer, "MenuBar/restart-button-white.png", AccionEditor::Rehacer,
         acciones_.rehacer, acciones_.puedeRehacer);
    ImGui::Separator();
    item(Texto::MenuSeleccionarTodo, "Inspector/cubo.png",
         AccionEditor::SeleccionarTodo, acciones_.seleccionarTodo, nullptr);
    item(Texto::MenuEliminarSeleccion, "MenuBar/stop-button-white.png",
         AccionEditor::EliminarSeleccion, acciones_.eliminarSeleccion, acciones_.haySeleccion);
    ImGui::EndMenu();
}

void SceneMenuBarInterface::dibujarMenuObjeto() {
    if (!ImGui::BeginMenu(Localizacion::etiqueta(Texto::MenuObjeto).c_str())) return;
    if (Widgets::opcionMenu(Localizacion::etiqueta(Texto::NuevoObjetoSimple).c_str(),
                            icono("Inspector/cubo.png"), nullptr, false,
                            static_cast<bool>(acciones_.nuevoObjeto)))
        acciones_.nuevoObjeto();
    if (Widgets::opcionMenu(Localizacion::etiqueta(Texto::AgregarCamara).c_str(),
                            icono("Component-Image/Camara/camera-white.png"), nullptr, false,
                            static_cast<bool>(acciones_.nuevaCamara)))
        acciones_.nuevaCamara();
    ImGui::EndMenu();
}

void SceneMenuBarInterface::dibujarMenuAyuda() {
    if (!ImGui::BeginMenu(Localizacion::etiqueta(Texto::MenuAyuda).c_str())) return;
    if (Widgets::opcionMenu(Localizacion::etiqueta(Texto::MenuAtajosTeclado).c_str(),
                            icono("gamepad-white.png")))
        abrirAtajos_ = true;
    ImGui::Separator();
    if (Widgets::opcionMenu(Localizacion::etiqueta(Texto::MenuAcercaDe).c_str(),
                            icono("Inspector/cubo.png")))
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
    // Mismo estilo que las cajas del Inspector (grupos grises, acento solo en
    // lo elegido), asi la franja combina con los paneles.
    Widgets::comenzarEstilo();
    const float alto = std::floor(ImGui::GetFrameHeight() + Ui::px(14.0f));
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

        // Izquierda: modo de viewport (Seleccion/Pan), herramienta del gizmo y
        // sistema de ejes (solo en Escena).
        const bool enJuego = modoJuego_ && *modoJuego_;
        ImGui::BeginDisabled(enJuego || espacioActivo_ != EspacioTrabajoEditor::Escena);
        if (leerModoViewport_ && fijarModoViewport_) {
            const Widgets::Segmento modos[] = {
                {ImTextureID_Invalid, Localizacion::tr(Texto::ModoSeleccion),
                 Localizacion::tr(Texto::AyudaModoSeleccion)},
                {ImTextureID_Invalid, Localizacion::tr(Texto::ModoPan),
                 Localizacion::tr(Texto::AyudaModoPan)}};
            int elegido = ModoViewportUtil::esPan(leerModoViewport_()) ? 1 : 0;
            if (Widgets::grupoSegmentado("##modoViewport", modos, 2, &elegido)) {
                fijarModoViewport_(elegido == 1 ? ModoViewport::Pan
                                                : ModoViewport::Seleccion);
            }
            ImGui::SameLine(0.0f, Ui::px(10.0f));
        }
        if (leerOperacion_ && fijarOperacion_) {
            const Widgets::Segmento herramientas[] = {
                {icono("Component-Image/Transform/comp-transform-white.png"),
                 Localizacion::tr(Texto::HerramientaMover), nullptr},
                {icono("MenuBar/restart-button-white.png"),
                 Localizacion::tr(Texto::HerramientaRotar), nullptr},
                {icono("Component-Image/comp-empty-white.png"),
                 Localizacion::tr(Texto::HerramientaEscalar), nullptr}};
            static constexpr OperacionGizmo kOperaciones[] = {
                OperacionGizmo::Trasladar, OperacionGizmo::Rotar, OperacionGizmo::Escalar};
            int elegida = -1;
            const OperacionGizmo actual = leerOperacion_();
            for (int i = 0; i < 3; ++i)
                if (actual == kOperaciones[i]) elegida = i;
            if (Widgets::grupoSegmentado("##herramientaGizmo", herramientas, 3, &elegida) &&
                elegida >= 0)
                fijarOperacion_(kOperaciones[elegida]);
            ImGui::SameLine(0.0f, Ui::px(10.0f));
        }
        if (gizmoGlobal) {
            const Widgets::Segmento espacios[] = {
                {icono("Inspector/cubo.png"), Localizacion::tr(Texto::EspacioLocal),
                 Localizacion::tr(Texto::LocalEjesDelObjeto)},
                {icono("Inspector/scene-white.png"), Localizacion::tr(Texto::EspacioGlobal),
                 Localizacion::tr(Texto::GlobalEjesDelMundo)}};
            int espacio = *gizmoGlobal ? 1 : 0;
            if (Widgets::grupoSegmentado("##espacioGizmo", espacios, 2, &espacio))
                *gizmoGlobal = espacio == 1;
        }
        ImGui::EndDisabled();

        // Centro: simulacion.
        dibujarBotonesSimulacion(ImGui::GetFrameHeight());

        // Derecha: pestanas de espacio de trabajo (Escena / Animaciones / Sprites).
        ImGui::BeginDisabled(enJuego);
        dibujarEspaciosTrabajo();
        ImGui::EndDisabled();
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

void SceneMenuBarInterface::dibujarEspaciosTrabajo() {
    const Widgets::Segmento espacios[] = {
        {icono("Inspector/scene-white.png"), "Escena",
         "Cambiar al espacio de trabajo Escena (Ctrl+1)"},
        {ImTextureID_Invalid, "Animaciones",
         "Cambiar al espacio de trabajo Animaciones (Ctrl+2)"},
        {ImTextureID_Invalid, "Sprites",
         "Cambiar al espacio de trabajo Sprites (Ctrl+3)"}};
    static constexpr EspacioTrabajoEditor kEspacios[] = {
        EspacioTrabajoEditor::Escena,
        EspacioTrabajoEditor::Animaciones,
        EspacioTrabajoEditor::Sprites};
    int elegido = 0;
    for (int i = 0; i < 3; ++i) {
        if (espacioActivo_ == kEspacios[i]) {
            elegido = i;
            break;
        }
    }
    const float ancho = Widgets::anchoGrupo(espacios, 3);
    const float xDerecha = ImGui::GetWindowWidth() - ancho - Ui::px(8.0f);
    ImGui::SameLine();
    ImGui::SetCursorPosX(std::max(ImGui::GetCursorPosX() + Ui::px(8.0f), xDerecha));
    if (Widgets::grupoSegmentado("##espaciosTrabajo", espacios, 3, &elegido) &&
        elegido >= 0 && onCambiarEspacio_) {
        onCambiarEspacio_(kEspacios[elegido]);
    }
}

void SceneMenuBarInterface::dibujarBotonesSimulacion(float alto) {
    (void)alto;
    if (!toggleBool) return;
    const bool activo = *toggleBool;
    const bool pausada = pausada_ && *pausada_;
    const ImTextureID nada = ImTextureID_Invalid;
    auto icon = [this, nada](ImTextureID (IconosGUI::*getter)() const) {
        return iconosGUI_ ? (iconosGUI_->*getter)() : nada;
    };
    // Grupo de iconos centrado; con la simulacion corriendo, el estado va a
    // su derecha sin mover el grupo.
    if (!activo) {
        const Widgets::Segmento botones[] = {
            {icon(&IconosGUI::getIconoPlay), nullptr, Localizacion::tr(Texto::Juego)},
            {icon(&IconosGUI::getIconoDepuracion), nullptr, Localizacion::tr(Texto::Depuracion)}};
        const float ancho = Widgets::anchoGrupo(botones, 2);
        ImGui::SameLine();
        ImGui::SetCursorPosX(std::max(ImGui::GetCursorPosX(),
                                      std::floor((ImGui::GetWindowWidth() - ancho) * 0.5f)));
        const int apretado = Widgets::grupoInterruptores("##simulacion", botones, 2, nullptr);
        if (apretado >= 0 && accionSimulacion_)
            accionSimulacion_(apretado == 0 ? AccionSimulacion::IniciarJuego
                                            : AccionSimulacion::IniciarDepuracion);
        return;
    }
    char estado[128] = "";
    std::snprintf(estado, sizeof(estado), Localizacion::tr(Texto::Estado),
                  Localizacion::tr(pausada ? Texto::EstadoPausado : Texto::EstadoActivo),
                  Localizacion::tr(modoJuego_ && *modoJuego_ ? Texto::SufijoJuego
                                                             : Texto::SufijoDepuracion));
    const Widgets::Segmento botones[] = {
        {pausada ? icon(&IconosGUI::getIconoPlay) : icon(&IconosGUI::getIconoPausa), nullptr,
         Localizacion::tr(pausada ? Texto::Reanudar : Texto::Pausa)},
        {icon(&IconosGUI::getIconoReset), nullptr, Localizacion::tr(Texto::Reset)},
        {icon(&IconosGUI::getIconoStop), nullptr, Localizacion::tr(Texto::Terminar)}};
    const bool activos[] = {pausada, false, false};
    const float ancho = Widgets::anchoGrupo(botones, 3);
    ImGui::SameLine();
    ImGui::SetCursorPosX(std::max(ImGui::GetCursorPosX(),
                                  std::floor((ImGui::GetWindowWidth() - ancho) * 0.5f)));
    const int apretado = Widgets::grupoInterruptores("##simulacion", botones, 3, activos);
    if (apretado >= 0 && accionSimulacion_) {
        static constexpr AccionSimulacion kAcciones[] = {
            AccionSimulacion::Pausa, AccionSimulacion::Reset, AccionSimulacion::Terminar};
        accionSimulacion_(kAcciones[apretado]);
    }
    ImGui::SameLine(0.0f, Ui::px(10.0f));
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("%s", estado);
}

void SceneMenuBarInterface::dibujarBarraEstado() {
    ImGuiViewport* viewport = ImGui::GetMainViewport();
    const float alto = std::floor(ImGui::GetTextLineHeight() + Ui::px(10.0f));
    Widgets::comenzarEstilo();
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(Ui::px(8.0f), 0.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.115f, 0.115f, 0.115f, 1.0f));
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

        // Toda la franja es un boton: un clic abre el registro en la Consola.
        ImGui::SetCursorScreenPos(min);
        if (ImGui::InvisibleButton("##abrirRegistro", ImVec2(ancho, alto))) abrirRegistro();
        const bool encima = ImGui::IsItemHovered();
        if (encima) {
            dibujo->AddRectFilled(min, ImVec2(min.x + ancho, min.y + alto),
                                  IM_COL32(255, 255, 255, 10));
            ImGui::SetTooltip("%s", Localizacion::tr(Texto::BarraEstadoAbrirRegistro));
        }

        const float lineaY = min.y + std::floor((alto - ImGui::GetTextLineHeight()) * 0.5f);
        const float centroY = lineaY + ImGui::GetTextLineHeight() * 0.5f;
        const float radio = std::round(ImGui::GetTextLineHeight() * 0.36f);
        const ImU32 atenuado = ImGui::GetColorU32(ImGuiCol_TextDisabled);
        const ImU32 normal = ImGui::GetColorU32(ImGuiCol_Text);

        // Derecha: errores y avisos con su simbolo, y los cuadros por segundo.
        char fps[32];
        std::snprintf(fps, sizeof(fps), "%.0f fps", ImGui::GetIO().Framerate);
        char errores[32];
        char avisos[32];
        std::snprintf(errores, sizeof(errores), "%zu", resumen.errores);
        std::snprintf(avisos, sizeof(avisos), "%zu", resumen.advertencias);
        const float xFps = min.x + ancho - Ui::px(12.0f) - ImGui::CalcTextSize(fps).x;
        const float xAvisos = xFps - Ui::px(18.0f) - ImGui::CalcTextSize(avisos).x;
        const float xSimAvisos = xAvisos - Ui::px(6.0f) - radio;
        const float xErrores = xSimAvisos - radio - Ui::px(14.0f) - ImGui::CalcTextSize(errores).x;
        const float xSimErrores = xErrores - Ui::px(6.0f) - radio;
        dibujo->AddText(ImVec2(xFps, lineaY), atenuado, fps);
        Widgets::simboloNivel(dibujo, ImVec2(xSimAvisos, centroY), Widgets::Nivel::Aviso, radio);
        dibujo->AddText(ImVec2(xAvisos, lineaY), resumen.advertencias > 0 ? normal : atenuado,
                        avisos);
        Widgets::simboloNivel(dibujo, ImVec2(xSimErrores, centroY), Widgets::Nivel::Error, radio);
        dibujo->AddText(ImVec2(xErrores, lineaY), resumen.errores > 0 ? normal : atenuado,
                        errores);
        const float limiteDerecho = xSimErrores - radio - Ui::px(20.0f);

        // Izquierda: simbolo del nivel, el ultimo mensaje en una linea y el
        // enlace a la Consola.
        float x = min.x + Ui::px(10.0f);
        std::string linea;
        ImU32 color = atenuado;
        if (resumen.hayUltimo) {
            const EventoDiagnostico& e = resumen.ultimo;
            Widgets::Nivel nivel = Widgets::Nivel::Info;
            if (e.nivel == NivelDiagnostico::Error || e.nivel == NivelDiagnostico::Critico)
                nivel = Widgets::Nivel::Error;
            else if (e.nivel == NivelDiagnostico::Advertencia)
                nivel = Widgets::Nivel::Aviso;
            Widgets::simboloNivel(dibujo, ImVec2(x + radio, centroY), nivel, radio);
            x += radio * 2.0f + Ui::px(8.0f);
            linea = e.modulo.empty() ? e.mensaje : e.modulo + ": " + e.mensaje;
            const std::size_t salto = linea.find_first_of("\r\n");
            if (salto != std::string::npos) linea.resize(salto);
            for (char& c : linea)
                if (c == '\t') c = ' ';
            color = normal;
        } else {
            linea = Localizacion::tr(Texto::BarraEstadoSinMensajes);
        }
        const char* enlace = Localizacion::tr(Texto::VerEnLaConsola);
        const float anchoEnlace = ImGui::CalcTextSize(enlace).x;
        const float limiteTexto = limiteDerecho - (resumen.hayUltimo ? anchoEnlace + Ui::px(12.0f) : 0.0f);
        if (limiteTexto > x) {
            const ImVec2 tamano = ImGui::CalcTextSize(linea.c_str(), linea.c_str() + linea.size());
            ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4(color));
            ImGui::RenderTextEllipsis(dibujo, ImVec2(x, lineaY),
                                      ImVec2(limiteTexto, lineaY + ImGui::GetTextLineHeight()),
                                      limiteTexto, linea.c_str(), linea.c_str() + linea.size(),
                                      &tamano);
            ImGui::PopStyleColor();
            if (resumen.hayUltimo) {
                const float xEnlace = std::min(x + tamano.x, limiteTexto) + Ui::px(12.0f);
                dibujo->AddText(ImVec2(xEnlace, lineaY), encima ? normal : atenuado, enlace);
                if (encima)
                    dibujo->AddLine(ImVec2(xEnlace, lineaY + ImGui::GetTextLineHeight()),
                                    ImVec2(xEnlace + anchoEnlace, lineaY + ImGui::GetTextLineHeight()),
                                    normal);
            }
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

void SceneMenuBarInterface::printGUIFijaArriba(float x, float y, float ancho,
                                               float alto) {
    (void)x;
    (void)y;
    (void)ancho;
    (void)alto;
    // Las franjas de menu, herramientas y estado ya se fijan al viewport
    // principal via BeginMainMenuBar/BeginViewportSideBar.
    printGUI();
}
