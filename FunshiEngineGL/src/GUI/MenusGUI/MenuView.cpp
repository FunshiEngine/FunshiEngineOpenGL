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
#include "MenuViewDetalle.h"
#include "VersionMotor.h"
#include "../../Localizacion/Localizacion.h"
#include "../../Configuracion/EditorConfig.h"
#include "../../Herramientas/IconosGUI/IconosGUI.h"
#include "../Widgets/Widgets.h"

#include <chrono>
#include <ctime>
#include <filesystem>

MenuView::MenuView(MenuModel* model, StartMenuPresenter* presenter, GLFWwindow* window)
    : GeneralUserInterface("Menu", true, ImGuiWindowFlags_NoTitleBar |
                                             ImGuiWindowFlags_NoResize |
                                             ImGuiWindowFlags_NoMove |
                                             ImGuiWindowFlags_NoCollapse |
                                             ImGuiWindowFlags_NoDocking),
      model(model),
      presenter(presenter),
      window(window) {}

void MenuView::initGUI() {
    // Pantalla completa sin decoracion, fondo opaco propio del menu. El color
    // se deriva del tema activo (TemaEditor) en lugar de un azul fijo, asi el
    // menu acompana al modo claro/oscuro y al modo blanco y negro.
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0);
    // Fondo un poco mas oscuro que los paneles, asi las tarjetas del menu se
    // despegan de el. Se calcula del estilo vigente en cada frame y se saca de
    // la pila apenas despues del Begin (que es quien pinta el fondo): si
    // quedara apilado hasta el final del frame, el Pop devolveria el fondo
    // viejo cuando la apariencia cambia en ese mismo frame.
    ImVec4 fondoMenu = ImGui::GetStyleColorVec4(ImGuiCol_WindowBg);
    const bool oscuro = fondoMenu.x + fondoMenu.y + fondoMenu.z < 1.5f;
    if (oscuro)
        fondoMenu = ImVec4(0.105f, 0.105f, 0.105f, 1.0f);
    else
        fondoMenu = ImVec4(fondoMenu.x * 0.94f, fondoMenu.y * 0.94f, fondoMenu.z * 0.94f, 1.0f);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, fondoMenu);
    ImGui::Begin(getNameGui().c_str(), &stateGUI, getFlagGui());
    ImGui::PopStyleColor();
    // El menu ocupa toda la pantalla con poco contenido: se dibuja con letra
    // mas grande que el editor. Todas sus medidas usan Ui::px, asi que cajas,
    // botones y margenes crecen en la misma proporcion.
    ImGui::PushFont(nullptr, ImGui::GetFontSize() * kEscalaMenu);
}

void MenuView::contentGUI() {
    // Un solo Begin por frame: switch sobre la vista activa del modelo.
    switch (model->getVista()) {
    case MenuModel::Vista::Principal:
        renderizarPrincipal();
        break;
    case MenuModel::Vista::Opciones:
        renderizarOpciones();
        break;
    case MenuModel::Vista::ConfigProyecto:
        renderizarConfigProyecto();
        break;
    case MenuModel::Vista::Ninguna:
        break;
    }
}

void MenuView::endGUI() {
    ImGui::PopFont();
    ImGui::End();
    ImGui::PopStyleVar();
}

void MenuView::printGUI() {
    // El menu (todas sus vistas) se dibuja solo si el modelo lo declara visible.
    if (!model->estaVisible()) return;
    initGUI();
    contentGUI();
    endGUI();
}

ImTextureID MenuView::icono(const char* ruta) const {
    if (!iconos_) return ImTextureID_Invalid;
    return iconos_->getIconoComponente(std::string("GUI-Image/") + ruta);
}

const std::string& MenuView::fechaModificacion(const std::string& proyecto) {
    if (proyecto == proyectoFecha_) return fechaModificacion_;
    proyectoFecha_ = proyecto;
    fechaModificacion_.clear();
    // La escena guardada y la configuracion del proyecto: la mas nueva de las
    // dos es la ultima vez que se trabajo en el.
    namespace fs = std::filesystem;
    std::error_code error;
    fs::file_time_type ultima = fs::file_time_type::min();
    for (const std::string& ruta : {EditorConfig::rutaSceneBBDD(proyecto),
                                    EditorConfig::rutaConfiguracionProyecto(proyecto)}) {
        const fs::file_time_type t = fs::last_write_time(ruta, error);
        if (!error && t > ultima) ultima = t;
        error.clear();
    }
    if (ultima == fs::file_time_type::min()) return fechaModificacion_;
    const auto sistema = std::chrono::time_point_cast<std::chrono::system_clock::duration>(
        ultima - fs::file_time_type::clock::now() + std::chrono::system_clock::now());
    const std::time_t segundos = std::chrono::system_clock::to_time_t(sistema);
    std::tm local{};
#if defined(_WIN32)
    localtime_s(&local, &segundos);
#else
    localtime_r(&segundos, &local);
#endif
    char texto[32];
    std::strftime(texto, sizeof(texto), "%d/%m/%Y %H:%M", &local);
    fechaModificacion_ = texto;
    return fechaModificacion_;
}

void MenuView::renderizarPrincipal() {
    // Una tarjeta centrada: logo y version, la caja del proyecto actual con
    // "Iniciar estudio" y las filas grandes de las demas pantallas.
    const ImVec2 win = ImGui::GetWindowSize();
    const float ancho = std::min(Ui::px(540.0f), win.x - Ui::px(32.0f));
    const float alto = altoTarjetaPrincipal_ > 0.0f ? altoTarjetaPrincipal_ : Ui::px(420.0f);
    ImGui::SetCursorPos(ImVec2(std::floor((win.x - ancho) * 0.5f),
                               std::max(Ui::px(16.0f), std::floor((win.y - alto) * 0.5f))));

    Widgets::comenzarEstilo();
    const Widgets::Paleta paleta = Widgets::paleta();
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, Ui::px(16.0f, 16.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, Ui::px(6.0f));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, paleta.ventana);
    ImGui::PushStyleColor(ImGuiCol_Border, paleta.borde);
    ImGui::BeginChild("##tarjetaInicio", ImVec2(ancho, 0.0f),
                      ImGuiChildFlags_Borders | ImGuiChildFlags_AutoResizeY |
                          ImGuiChildFlags_AlwaysUseWindowPadding,
                      ImGuiWindowFlags_NoScrollbar);
    ImDrawList* lista = ImGui::GetWindowDrawList();

    // Cabecera: el cubo en un bloque, el nombre en negrita y la version.
    {
        const float lado = std::round(Ui::px(48.0f));
        const float marco = Ui::px(6.0f);
        const ImVec2 p = ImGui::GetCursorScreenPos();
        lista->AddRectFilled(p, ImVec2(p.x + lado + marco * 2.0f, p.y + lado + marco * 2.0f),
                             ImGui::GetColorU32(paleta.cabecera), Ui::px(6.0f));
        const ImTextureID cubo = icono("Inspector/cubo.png");
        if (cubo != ImTextureID_Invalid)
            lista->AddImage(cubo, ImVec2(p.x + marco, p.y + marco),
                            ImVec2(p.x + marco + lado, p.y + marco + lado));
        ImGui::Dummy(ImVec2(lado + marco * 2.0f, lado + marco * 2.0f));
        ImGui::SameLine(0.0f, Ui::px(14.0f));
        ImGui::BeginGroup();
        ImGui::Dummy(ImVec2(0.0f, Ui::px(6.0f)));
        ImGui::PushFont(Widgets::fuenteNegrita(), ImGui::GetFontSize() * 1.45f);
        ImGui::TextUnformatted("FunshiEngine");
        ImGui::PopFont();
#ifdef FUNSHI_VERSION_STR
        ImGui::TextDisabled(model->traducir(Texto::AcercaDeVersion), FUNSHI_VERSION_STR);
#endif
        ImGui::EndGroup();
        ImGui::Dummy(ImVec2(0.0f, Ui::px(4.0f)));
    }

    // Proyecto actual. Sin proyecto elegido no se puede entrar al editor:
    // "Iniciar estudio" queda deshabilitado hasta elegir o crear uno.
    const std::string& nombre = model->getNombreProyecto();
    const bool sinProyectoElegido = nombre.empty();
    Widgets::OpcionesCaja opcionesCaja;
    opcionesCaja.icono = iconos_ ? iconos_->getIconoCarpeta() : ImTextureID_Invalid;
    opcionesCaja.sinMenu = true;
    if (Widgets::comenzarCaja(model->traducir(Texto::ProyectoActual), "##cajaProyectoActual",
                              opcionesCaja)
            .abierta) {
        if (sinProyectoElegido) {
            ImGui::TextDisabled("%s", model->traducir(Texto::SinProyectoElegido));
        } else {
            const float lado = std::round(Ui::px(34.0f));
            const float marco = Ui::px(4.0f);
            const ImVec2 p = ImGui::GetCursorScreenPos();
            lista->AddRectFilled(p, ImVec2(p.x + lado + marco * 2.0f, p.y + lado + marco * 2.0f),
                                 ImGui::GetColorU32(paleta.campo), Ui::px(4.0f));
            const ImTextureID escena = icono("Inspector/scene-white.png");
            if (escena != ImTextureID_Invalid)
                lista->AddImage(escena, ImVec2(p.x + marco, p.y + marco),
                                ImVec2(p.x + marco + lado, p.y + marco + lado));
            ImGui::Dummy(ImVec2(lado + marco * 2.0f, lado + marco * 2.0f));
            ImGui::SameLine(0.0f, Ui::px(10.0f));
            ImGui::BeginGroup();
            ImGui::Dummy(ImVec2(0.0f, Ui::px(2.0f)));
            ImGui::TextUnformatted(nombre.c_str());
            char tipo[96];
            std::snprintf(tipo, sizeof(tipo), model->traducir(Texto::ProyectoDeTipo),
                          model->getDimensionDeProyecto(nombre) == DimensionProyecto::DosD ? "2D"
                                                                                          : "3D");
            const std::string& fecha = fechaModificacion(nombre);
            if (fecha.empty()) {
                ImGui::TextDisabled("%s", tipo);
            } else {
                char modificado[96];
                std::snprintf(modificado, sizeof(modificado), model->traducir(Texto::ModificadoEl),
                              fecha.c_str());
                ImGui::TextDisabled("%s  \xC2\xB7  %s", tipo, modificado);
            }
            ImGui::EndGroup();
            const std::string& rutaProyecto = model->getRutaDeProyecto(nombre);
            if (!rutaProyecto.empty() && ImGui::IsItemHovered()) {
                ImGui::SetTooltip("%s", rutaProyecto.c_str());
            }
        }
        ImGui::Dummy(ImVec2(0.0f, Ui::px(2.0f)));
        ImGui::BeginDisabled(sinProyectoElegido);
        if (Widgets::botonPrincipal(etiqueta(model, Texto::IniciarEstudio).c_str(),
                                    ImVec2(0.0f, ImGui::GetFrameHeight() + Ui::px(14.0f)))) {
            // Cerrar el menu afecta al resto del motor: se notifica por el
            // presenter (DebeCerrar -> ConsultarCierre en main), que hace la
            // transicion real. La vista solo informa la intencion.
            presenter->PedirCierre();
        }
        ImGui::EndDisabled();
    }
    Widgets::terminarCaja();
    ImGui::Dummy(ImVec2(0.0f, Ui::px(2.0f)));

    if (Widgets::filaMenu("##filaConfigProyecto",
                          iconos_ ? iconos_->getIconoCarpeta() : ImTextureID_Invalid,
                          model->traducir(Texto::ConfigProyecto),
                          model->traducir(Texto::DescripcionConfigProyecto)))
        model->abrirConfigProyecto();
    if (Widgets::filaMenu("##filaOpciones", icono("MenuBar/settings-white.png"),
                          model->traducir(Texto::Opciones),
                          model->traducir(Texto::DescripcionOpciones)))
        model->abrirOpciones();
    if (Widgets::filaMenu("##filaSalir", icono("MenuBar/stop-button-white.png"),
                          model->traducir(Texto::Salir), model->traducir(Texto::DescripcionSalir))) {
#if !defined(__ANDROID__)
        glfwSetWindowShouldClose(window, GLFW_TRUE);
#endif
    }
    ImGui::EndChild();
    altoTarjetaPrincipal_ = ImGui::GetItemRectSize().y;
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(2);
    Widgets::terminarEstilo();
}
