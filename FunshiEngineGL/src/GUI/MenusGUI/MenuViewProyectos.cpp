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
#include "../../Localizacion/Localizacion.h"
#include "../Tema/Escala.h"
#include "../Widgets/Widgets.h"
#include "../../Herramientas/IconosGUI/IconosGUI.h"

#include <cfloat>
#include <cmath>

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
        filaLista("##seccionImportar", icono("Inspector/prefab-white.png"),
                  model->traducir(Texto::ImportarProyecto), nullptr,
                  activa == MenuModel::SeccionConfig::Importar, false);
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
    ImGui::EndChild();
    ImGui::EndChild();
    Widgets::terminarEstilo();
}

void MenuView::renderizarSeccionCrearProyecto() {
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
        const ImVec2 tam(ancho, Ui::px(230.0f));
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
        // Validacion: no vacio y no repetido. Mientras no sea valido se avisa
        // y no se puede crear.
        const std::string nombre = nombreCrearBuffer;
        const bool vacio = nombre.empty();
        const bool repetido = model->existeProyecto(nombre);
        const bool esValido = !vacio && !repetido;
        if (!esValido) {
            ImGui::SetCursorPosX(ImGui::GetCursorPosX() + Widgets::anchoEtiqueta());
            ImGui::TextDisabled("%s", model->traducir(vacio ? Texto::NombreVacio : Texto::NombreRepetido));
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
            // registra el nombre nuevo y la intencion Crear; main la consume al
            // sincronizar proyectos (que decide crear vs abrir segun exista la
            // carpeta).
            model->setNombreProyecto(nombre);
            model->setAccionProyecto(MenuModel::AccionProyecto::Crear);
            nombreCrearBuffer[0] = '\0';
        }
    }
    Widgets::terminarCaja();
}

void MenuView::renderizarSeccionProyectos() {
    // Una caja con los proyectos (las carpetas de <directorioBase>/
    // FunshiEngine-DATA): elegir una la vuelve el proyecto activo con la
    // intencion Abrir (el gestor de proyectos decide crear vs abrir mirando la
    // existencia real de la carpeta; la intencion solo redacta los mensajes).
    Widgets::OpcionesCaja opcionesLista;
    opcionesLista.icono = iconos_ ? iconos_->getIconoCarpeta() : ImTextureID_Invalid;
    opcionesLista.sinMenu = true;
    opcionesLista.hastaAbajo = true;
    const bool abierta =
        Widgets::comenzarCaja(model->traducir(Texto::Proyectos), "##cajaProyectos", opcionesLista)
            .abierta;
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
            // ID unico por fila (incluye el indice) para que ninguna fila
            // colisione, incluso si dos carpetas tienen el mismo nombre.
            const std::string id = "##proyecto" + std::to_string(i);
            if (filaLista(id.c_str(), iconoEscena, nombre.c_str(), dimension, seleccionado)) {
                if (nombre != model->getNombreProyecto()) {
                    model->setNombreProyecto(nombre);
                    model->setAccionProyecto(MenuModel::AccionProyecto::Abrir);
                }
                model->limpiarProyectoARenombrar();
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
            // Popup sin ID explicito: usa el ID del item anterior (unico por
            // fila). "Editar nombre" abre el modal de renombre: una ventana
            // con InputText para el nuevo nombre + botones Renombrar/Cancelar
            // (igual que ContentFolderInterface). El renombre se registra en
            // el modelo y lo ejecuta main en disco.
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
            // Confirmar renombra YA: se fija el nuevo nombre en el modelo y se
            // registra la carpeta original; main aplica el rename en disco el
            // proximo frame al detectar el cambio (mismo mecanismo que elegir
            // un proyecto de la lista).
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
        // Confirmar registra en el modelo la carpeta a eliminar; main la borra
        // de disco el proximo frame al detectar el cambio (mismo mecanismo que
        // el renombre por click derecho).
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
