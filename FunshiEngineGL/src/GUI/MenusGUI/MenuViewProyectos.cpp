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
#include "../../Configuracion/ProjectPaths.h"
#include "../../FileManager/FileManager.h"
#include "../../Localizacion/Localizacion.h"
#include "../Tema/Escala.h"
#include "../Widgets/Widgets.h"
#include "../../Herramientas/IconosGUI/IconosGUI.h"

#include <cfloat>
#include <cmath>
#include <cstdio>
#include <filesystem>

using Localizacion::Texto;

namespace {

// Fila de la lista de secciones (y de proyectos): fondo de seleccion, icono,
// texto y un dato en gris a la derecha. Devuelve true con el clic.
bool filaLista(const char* id, ImTextureID icono, const char* texto, const char* extra,
               bool elegida, bool habilitada = true) {
    const float alto = std::round(Widgets::altoFila() + Ui::px(4.0f));
    const ImVec2 inicio = ImGui::GetCursorScreenPos();
    const float ancho = ImGui::GetContentRegionAvail().x;
    ImGui::BeginDisabled(!habilitada);
    const bool clic = ImGui::InvisibleButton(id, ImVec2(ancho, alto));
    const bool encima = ImGui::IsItemHovered();
    const ImVec2 fin(inicio.x + ancho, inicio.y + alto);
    Widgets::fondoFila(inicio, fin, elegida, encima && habilitada);
    Widgets::contenidoFila(ImVec2(inicio.x + Ui::px(6.0f), inicio.y), alto, icono, texto, extra,
                           fin.x);
    ImGui::EndDisabled();
    return clic && habilitada;
}

// Cuadrado blanco de la tarjeta 2D, en la zona de imagen de la tarjeta recien
// dibujada (la mitad de arriba).
void dibujarCuadrado2D() {
    const ImVec2 a = ImGui::GetItemRectMin();
    const ImVec2 b = ImGui::GetItemRectMax();
    const float altoImagen = std::round((b.y - a.y) * 0.50f);
    const float lado = std::round(altoImagen * 0.28f);
    const ImVec2 c((a.x + b.x) * 0.5f, a.y + altoImagen * 0.5f);
    ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(c.x - lado, c.y - lado),
                                              ImVec2(c.x + lado, c.y + lado),
                                              IM_COL32(240, 240, 240, 255), Ui::px(3.0f));
}

}  // namespace

void MenuView::renderizarConfigProyecto() {
    // Una ventana con margen: a la izquierda la caja de secciones y "Volver",
    // a la derecha las cajas de la seccion activa.
    const ImVec2 win = ImGui::GetWindowSize();
    const ImVec2 margen = Ui::px(48.0f, 40.0f);
    Widgets::comenzarEstilo();
    const Widgets::Paleta paleta = Widgets::paleta();
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, Ui::px(14.0f, 14.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, Ui::px(6.0f));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, paleta.ventana);
    ImGui::PushStyleColor(ImGuiCol_Border, paleta.borde);
    ImGui::SetCursorPos(margen);
    ImGui::BeginChild("##ventanaConfigProyecto",
                      ImVec2(win.x - margen.x * 2.0f, win.y - margen.y * 2.0f),
                      ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding,
                      ImGuiWindowFlags_NoScrollbar);
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(2);

    // Columna izquierda: secciones.
    const float anchoBarra = Ui::px(270.0f);
    ImGui::BeginChild("##barraSecciones", ImVec2(anchoBarra, 0.0f));
    const MenuModel::SeccionConfig activa = model->getSeccionConfig();
    Widgets::OpcionesCaja opcionesSecciones;
    opcionesSecciones.icono = iconos_ ? iconos_->getIconoCarpeta() : ImTextureID_Invalid;
    opcionesSecciones.sinMenu = true;
    if (Widgets::comenzarCaja(model->traducir(Texto::ConfigProyecto), "##cajaSecciones",
                              opcionesSecciones)
            .abierta) {
        if (filaLista("##seccionCrear", icono("Inspector/cubo.png"),
                      model->traducir(Texto::CrearProyecto), nullptr,
                      activa == MenuModel::SeccionConfig::CrearProyecto))
            model->setSeccionConfig(MenuModel::SeccionConfig::CrearProyecto);
        const std::string cantidad = std::to_string(model->getProyectosDisponibles().size());
        if (filaLista("##seccionProyectos",
                      iconos_ ? iconos_->getIconoCarpeta() : ImTextureID_Invalid,
                      model->traducir(Texto::Proyectos), cantidad.c_str(),
                      activa == MenuModel::SeccionConfig::Proyectos))
            model->setSeccionConfig(MenuModel::SeccionConfig::Proyectos);
        if (filaLista("##seccionImportar", icono("Inspector/prefab-white.png"),
                      model->traducir(Texto::ImportarProyecto), nullptr,
                      activa == MenuModel::SeccionConfig::Importar, true))
            model->setSeccionConfig(MenuModel::SeccionConfig::Importar);
    }
    Widgets::terminarCaja();
    const float altoVolver = ImGui::GetFrameHeight() + Ui::px(8.0f);
    ImGui::SetCursorPosY(std::max(ImGui::GetCursorPosY(), ImGui::GetWindowHeight() - altoVolver));
    if (ImGui::Button(etiqueta(model, Texto::Volver).c_str(), ImVec2(-FLT_MIN, altoVolver))) {
        model->volver();
    }
    ImGui::EndChild();

    // Columna derecha: la seccion activa.
    ImGui::SameLine(0.0f, Ui::px(14.0f));
    ImGui::BeginChild("##panelSeccion", ImVec2(0.0f, 0.0f));
    switch (activa) {
    case MenuModel::SeccionConfig::CrearProyecto:
        renderizarSeccionCrearProyecto();
        break;
    case MenuModel::SeccionConfig::Proyectos:
        renderizarSeccionProyectos();
        break;
    case MenuModel::SeccionConfig::Importar:
        renderizarSeccionImportar();
        break;
    }
    renderizarModalesProyectos();
    ImGui::EndChild();
    ImGui::EndChild();
    Widgets::terminarEstilo();
}

void MenuView::renderizarSeccionCrearProyecto() {
    if (!ubicacionCrearInicializada_) {
        std::snprintf(ubicacionCrearBuffer, sizeof(ubicacionCrearBuffer), "%s",
                      ProjectPaths::directorioProyects().c_str());
        ubicacionCrearInicializada_ = true;
    }

    Widgets::OpcionesCaja opcionesTipo;
    opcionesTipo.icono = icono("Inspector/cubo.png");
    opcionesTipo.sinMenu = true;
    const DimensionProyecto actual = model->getDimensionProyecto();
    if (Widgets::comenzarCaja(model->traducir(Texto::Dimension), "##cajaTipoProyecto", opcionesTipo)
            .abierta) {
        // Tarjetas 2D y 3D lado a lado; la elegida es la que se crea.
        const float espacio = Ui::px(12.0f);
        const float ancho =
            std::min(Ui::px(300.0f), (ImGui::GetContentRegionAvail().x - espacio) * 0.5f);
        const ImVec2 tam(ancho, Ui::px(210.0f));
        if (Widgets::tarjetaOpcion("##tarjeta2D", tam, model->traducir(Texto::Dimension2D),
                                   model->traducir(Texto::Descripcion2D),
                                   actual == DimensionProyecto::DosD))
            model->setDimensionProyecto(DimensionProyecto::DosD);
        dibujarCuadrado2D();
        ImGui::SameLine(0.0f, espacio);
        if (Widgets::tarjetaOpcion("##tarjeta3D", tam, model->traducir(Texto::Dimension3D),
                                   model->traducir(Texto::Descripcion3D),
                                   actual == DimensionProyecto::TresD, icono("Inspector/cubo.png")))
            model->setDimensionProyecto(DimensionProyecto::TresD);
        ImGui::Dummy(ImVec2(0.0f, Ui::px(4.0f)));
        // El tipo no se puede revertir: aviso con su simbolo.
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const float radio = std::round(ImGui::GetTextLineHeight() * 0.40f);
        Widgets::simboloNivel(ImGui::GetWindowDrawList(),
                              ImVec2(p.x + radio + Ui::px(1.0f), p.y + ImGui::GetTextLineHeight() * 0.5f),
                              Widgets::Nivel::Aviso, radio);
        ImGui::SetCursorScreenPos(ImVec2(p.x + radio * 2.0f + Ui::px(8.0f), p.y));
        ImGui::PushTextWrapPos(Widgets::bordeDerecho() - ImGui::GetWindowPos().x);
        ImGui::TextDisabled("%s", model->traducir(Texto::AvisoNoRevertir));
        ImGui::PopTextWrapPos();
    }
    Widgets::terminarCaja();

    Widgets::OpcionesCaja opcionesDatos;
    opcionesDatos.icono = icono("Component-Image/Tag/comp-tag-white.png");
    opcionesDatos.sinMenu = true;
    if (Widgets::comenzarCaja(model->traducir(Texto::DatosDelProyecto), "##cajaDatosProyecto",
                              opcionesDatos)
            .abierta) {
        Widgets::campoTexto(model->traducir(Texto::Nombre), nombreCrearBuffer,
                            sizeof(nombreCrearBuffer));

        // Campo de ubicacion editable + boton para elegir carpeta con el
        // explorador de archivos del sistema.
        Widgets::etiqueta(model->traducir(Texto::Ubicacion));
        const float sep = Ui::px(4.0f);
        const float anchoExplorar =
            ImGui::CalcTextSize("...").x + ImGui::GetStyle().FramePadding.x * 2.0f + Ui::px(10.0f);
        ImGui::SetNextItemWidth(
            std::max(Ui::px(80.0f), Widgets::anchoValor() - anchoExplorar - sep));
        ImGui::InputText("##ubicacionCrear", ubicacionCrearBuffer, sizeof(ubicacionCrearBuffer));
        ImGui::SameLine(0.0f, sep);
        if (ImGui::Button("...##explorarUbicCrear", ImVec2(anchoExplorar, 0.0f))) {
            const std::string elegida = FileManager::seleccionarCarpetaSistema();
            if (!elegida.empty()) {
                std::snprintf(ubicacionCrearBuffer, sizeof(ubicacionCrearBuffer), "%s",
                              elegida.c_str());
            }
        }
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("%s", model->traducir(Texto::ElegirCarpeta));
        }

        // Validacion: nombre valido y unico, ubicacion no vacia y carpeta
        // destino libre en disco.
        const std::string nombre = nombreCrearBuffer;
        const std::string ubicacion = ubicacionCrearBuffer;
        const bool vacio = nombre.empty();
        const bool nombreInvalido =
            !vacio && (!ProjectPaths::esNombreValido(nombre) || nombre[0] == '.');
        const bool repetido = !vacio && model->existeProyecto(nombre);
        const bool ubicacionVacia = ubicacion.empty();
        std::string rutaFinal;
        bool carpetaOcupada = false;
        if (!vacio && !nombreInvalido && !ubicacionVacia) {
            rutaFinal = ProjectPaths::directorioProyectoEn(ubicacion, nombre);
            std::error_code ec;
            carpetaOcupada = std::filesystem::exists(rutaFinal, ec);
        }
        const bool esValido =
            !vacio && !nombreInvalido && !repetido && !ubicacionVacia && !carpetaOcupada;

        if (!esValido) {
            const Texto aviso = vacio
                                    ? Texto::NombreVacio
                                    : nombreInvalido
                                          ? Texto::ImportarNombreInvalido
                                          : repetido
                                                ? Texto::NombreRepetido
                                                : ubicacionVacia
                                                      ? Texto::UbicacionInvalida
                                                      : Texto::CarpetaYaExiste;
            Widgets::notaValor(model->traducir(aviso));
        } else if (!rutaFinal.empty()) {
            Widgets::notaValor(rutaFinal.c_str());
        }

        ImGui::Dummy(ImVec2(0.0f, Ui::px(2.0f)));
        const float anchoBoton = Ui::px(160.0f);
        ImGui::SetCursorScreenPos(
            ImVec2(Widgets::bordeDerecho() - anchoBoton, ImGui::GetCursorScreenPos().y));
        ImGui::BeginDisabled(!esValido);
        const bool crear = Widgets::botonPrincipal(
            etiqueta(model, Texto::CrearElProyecto).c_str(),
            ImVec2(anchoBoton, ImGui::GetFrameHeight() + Ui::px(8.0f)));
        ImGui::EndDisabled();
        if (crear && esValido) {
            // La dimension ya esta en el modelo (la tarjeta elegida). Crear
            // registra ubicacion, nombre y la intencion Crear; el gestor crea
            // el proyecto, lo registra en proyectos.json y lo deja seleccionado.
            model->setUbicacionCrearProyecto(ubicacion);
            model->setNombreProyecto(nombre);
            model->setAccionProyecto(MenuModel::AccionProyecto::Crear);
            nombreCrearBuffer[0] = '\0';
        }
    }
    Widgets::terminarCaja();

    // Debajo de "Datos del proyecto" se muestran los proyectos registrados con
    // el proyecto activo/recien creado seleccionado por defecto.
    renderizarListaProyectos("##cajaProyectosCrear", true);
}

void MenuView::renderizarSeccionProyectos() {
    renderizarListaProyectos("##cajaProyectos", true);
}

void MenuView::renderizarListaProyectos(const char* idCaja, bool hastaAbajo) {
    Widgets::OpcionesCaja opcionesLista;
    opcionesLista.icono = iconos_ ? iconos_->getIconoCarpeta() : ImTextureID_Invalid;
    opcionesLista.sinMenu = true;
    opcionesLista.hastaAbajo = hastaAbajo;
    const bool abierta =
        Widgets::comenzarCaja(model->traducir(Texto::Proyectos), idCaja, opcionesLista).abierta;
    const std::vector<std::string>& proyectos = model->getProyectosDisponibles();
    if (abierta && proyectos.empty()) {
        ImGui::TextDisabled("%s", model->traducir(Texto::SinProyectos));
    } else if (abierta) {
        const ImTextureID iconoEscena = icono("Inspector/scene-white.png");
        for (size_t i = 0; i < proyectos.size(); i++) {
            const std::string& nombre = proyectos[i];
            const bool seleccionado = (nombre == model->getNombreProyecto());
            const char* dimension =
                model->getDimensionDeProyecto(nombre) == DimensionProyecto::DosD ? "2D" : "3D";
            const std::string& rutaProyecto = model->getRutaDeProyecto(nombre);
            // ID unico por fila (incluye el indice y la caja) para que ninguna
            // fila colisione.
            const std::string id = std::string(idCaja) + "_proyecto" + std::to_string(i);
            if (filaLista(id.c_str(), iconoEscena, nombre.c_str(), dimension, seleccionado)) {
                if (nombre != model->getNombreProyecto()) {
                    model->setNombreProyecto(nombre);
                    model->setAccionProyecto(MenuModel::AccionProyecto::Abrir);
                }
                model->limpiarProyectoARenombrar();
            }
            if (ImGui::IsItemHovered() && !rutaProyecto.empty()) {
                ImGui::SetTooltip("%s", rutaProyecto.c_str());
            }
            // Doble clic: elige el proyecto (lo hizo el primer clic) y entra al
            // editor, igual que "Iniciar estudio".
            if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
                if (nombre != model->getNombreProyecto()) {
                    model->setNombreProyecto(nombre);
                    model->setAccionProyecto(MenuModel::AccionProyecto::Abrir);
                }
                presenter->PedirCierre();
            }
            Widgets::comenzarEstiloMenus();
            if (ImGui::BeginPopupContextItem()) {
                if (Widgets::opcionMenu(etiqueta(model, Texto::EditarNombre).c_str(),
                                        icono("Component-Image/Tag/comp-tag-white.png"))) {
                    proyectoRenombrando = nombre;
                    std::memset(nombreRenombrarBuffer, 0,
                                sizeof(nombreRenombrarBuffer));
                    std::strncpy(nombreRenombrarBuffer, nombre.c_str(),
                                 sizeof(nombreRenombrarBuffer) - 1);
                    abrirModalRenombrar = true;
                    ImGui::CloseCurrentPopup();
                }
                if (Widgets::opcionMenu(etiqueta(model, Texto::QuitarDeLaLista).c_str(),
                                        icono("Inspector/prefab-white.png"))) {
                    model->setProyectoADesvincular(nombre);
                    ImGui::CloseCurrentPopup();
                }
                ImGui::Separator();
                if (Widgets::opcionMenu(etiqueta(model, Texto::EliminarProyecto).c_str(),
                                        icono("MenuBar/stop-button-white.png"))) {
                    proyectoEliminando = nombre;
                    abrirModalEliminar = true;
                    ImGui::CloseCurrentPopup();
                }
                ImGui::EndPopup();
            }
            Widgets::terminarEstiloMenus();
        }
    }

    Widgets::terminarCaja();
}

void MenuView::renderizarModalesProyectos() {
    if (abrirModalRenombrar) {
        ImGui::OpenPopup("###RenombrarProyecto");
        abrirModalRenombrar = false;
    }
    if (!proyectoRenombrando.empty() &&
        ImGui::BeginPopupModal(
            Localizacion::etiqueta(Texto::TituloRenombrarProyecto, "###RenombrarProyecto").c_str(), NULL,
                               ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("%s", model->traducir(Texto::Nombre));
        ImGui::InputText("##renombrarProyecto", nombreRenombrarBuffer,
                         sizeof(nombreRenombrarBuffer));
        const bool esValido = nombreRenombrarBuffer[0] != '\0' &&
                              proyectoRenombrando != nombreRenombrarBuffer;
        if (!esValido) {
            ImGui::BeginDisabled();
        }
        const bool confirmado =
            ImGui::Button(etiqueta(model, Texto::Confirmar).c_str(),
                          Ui::px(140, 0)) ||
            (ImGui::IsItemFocused() && ImGui::IsKeyPressed(ImGuiKey_Enter));
        if (!esValido) {
            ImGui::EndDisabled();
        }
        ImGui::SameLine();
        if (ImGui::Button(etiqueta(model, Texto::Volver).c_str(), Ui::px(140, 0))) {
            proyectoRenombrando.clear();
            std::memset(nombreRenombrarBuffer, 0,
                        sizeof(nombreRenombrarBuffer));
            ImGui::CloseCurrentPopup();
        }
        if (confirmado && esValido) {
            model->setProyectoARenombrar(proyectoRenombrando);
            model->setNombreProyecto(nombreRenombrarBuffer);
            proyectoRenombrando.clear();
            std::memset(nombreRenombrarBuffer, 0,
                        sizeof(nombreRenombrarBuffer));
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    if (abrirModalEliminar) {
        ImGui::OpenPopup("###EliminarProyecto");
        abrirModalEliminar = false;
    }
    if (!proyectoEliminando.empty() &&
        ImGui::BeginPopupModal(
            Localizacion::etiqueta(Texto::TituloEliminarProyecto, "###EliminarProyecto").c_str(), NULL,
                               ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("%s", model->traducir(Texto::AvisoEliminar));
        ImGui::TextUnformatted(proyectoEliminando.c_str());
        ImGui::Separator();
        const bool borrarConfirmado =
            ImGui::Button(etiqueta(model, Texto::Eliminar).c_str(), Ui::px(140, 0)) ||
            (ImGui::IsItemFocused() && ImGui::IsKeyPressed(ImGuiKey_Enter));
        ImGui::SameLine();
        if (ImGui::Button(etiqueta(model, Texto::Volver).c_str(), Ui::px(140, 0))) {
            proyectoEliminando.clear();
            ImGui::CloseCurrentPopup();
        }
        if (borrarConfirmado) {
            model->setProyectoAEliminar(proyectoEliminando);
            proyectoEliminando.clear();
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}
