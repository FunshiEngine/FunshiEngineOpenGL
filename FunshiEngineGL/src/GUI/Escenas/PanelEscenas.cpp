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
#include "PanelEscenas.h"

#include <algorithm>
#include <cstdio>
#include <cstring>

#include <imgui.h>

#include "../../Herramientas/IconosGUI/IconosGUI.h"
#include "../../Localizacion/Localizacion.h"
#include "../Tema/Escala.h"
#include "../Tema/TemaEditor.h"
#include "../Widgets/Busqueda.h"
#include "../Widgets/Widgets.h"
#include "../WindowNames.h"

using Localizacion::Texto;

namespace {

std::string recortar(const std::string& s) {
    const auto inicio = s.find_first_not_of(" \t\r\n");
    if (inicio == std::string::npos) return {};
    const auto fin = s.find_last_not_of(" \t\r\n");
    return s.substr(inicio, fin - inicio + 1);
}

const char* idPopup(int dialogo) {
    static const char* kIds[] = {"", "###dlgEscenaNueva", "###dlgEscenaRenombrar",
                                 "###dlgEscenaDuplicar", "###dlgEscenaBorrar",
                                 "###dlgEscenaSinGuardar"};
    return kIds[dialogo];
}

std::string tituloPopup(Texto texto, int dialogo) {
    return std::string(Localizacion::tr(texto)) + idPopup(dialogo);
}

}  // namespace

PanelEscenas::PanelEscenas(bool visible)
    : GeneralUserInterface(WindowNames::Escenas, visible, ImGuiWindowFlags_None) {}

void PanelEscenas::printGUI() {
    if (!conectado()) return;
    if (stateGUI) {
        Widgets::comenzarEstilo();
        const bool mostrar =
            ImGui::Begin(WindowNames::titulo(nameGUI).c_str(), &stateGUI, flagGUI);
        if (mostrar) {
            ImGui::BeginDisabled(bloqueado_);
            contentGUI();
            ImGui::EndDisabled();
        }
        ImGui::End();
        Widgets::terminarEstilo();
    }
    dibujarDialogos();
}

void PanelEscenas::contentGUI() {
    Widgets::comenzarBarraPanel();
    if (Widgets::botonMas("##nuevaEscena", Localizacion::tr(Texto::NuevaEscena)))
        solicitarNueva();
    ImGui::SameLine(0.0f, Ui::px(6.0f));
    Widgets::campoBuscar("##buscarEscenas", filtro_, sizeof(filtro_), 0.0f,
                         Localizacion::tr(Texto::Buscar));
    Widgets::terminarBarraPanel();

    if (!aviso_.empty()) {
        const ImVec4 colErr = TemaEditor::color(TemaEditor::RolColor::Error);
        Widgets::textoMultilineaSeleccionable("##avisoEscenas", aviso_, ImVec2(-1.0f, 0.0f),
                                              true, &colErr, 80.0f);
    }

    ImGui::BeginChild("##listaEscenas", ImVec2(0.0f, 0.0f));
    Widgets::OpcionesCaja opciones;
    opciones.hastaAbajo = true;
    opciones.sinMenu = true;
    const Widgets::ResultadoCaja caja = Widgets::comenzarCaja(
        Localizacion::tr(Texto::VentanaEscenas), "cajaEscenas", opciones);
    if (caja.abierta) dibujarLista();
    Widgets::terminarCaja();
    ImGui::EndChild();
}

void PanelEscenas::dibujarLista() {
    const IndiceEscenas::Indice& indice = acciones_.indice();
    const std::string actual = acciones_.actual();
    const bool unica = indice.escenas.size() <= 1;
    const bool filtrando = !Busqueda::filtroVacio(filtro_);
    const float alto = Widgets::altoFila();
    const ImTextureID iconoEscena =
        iconosGUI_ ? iconosGUI_->getIconoEscena() : ImTextureID_Invalid;

    // Copia del id: las acciones cambian el indice y la referencia venceria.
    std::string abrirId;
    int visibles = 0;
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,
                        ImVec2(ImGui::GetStyle().ItemSpacing.x, Ui::px(1.0f)));
    for (const IndiceEscenas::Entrada& e : indice.escenas) {
        if (filtrando && !Busqueda::coincide(e.nombre, filtro_)) continue;
        ++visibles;
        const std::string id = e.id;
        const bool abierta = id == actual;
        const bool esInicial = id == indice.inicial;
        ImGui::PushID(id.c_str());

        const ImVec2 inicio = ImGui::GetCursorScreenPos();
        const float ancho = std::max(1.0f, ImGui::GetContentRegionAvail().x);
        const ImVec2 fin(inicio.x + ancho, inicio.y + alto);
        ImGui::InvisibleButton("##fila", ImVec2(ancho, alto));
        const bool encima = ImGui::IsItemHovered();
        if (encima && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) abrirId = id;
        if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) ImGui::OpenPopup("##menuEscena");

        Widgets::fondoFila(inicio, fin, abierta, encima);
        const char* extra = esInicial ? Localizacion::tr(Texto::EscenaInicialMarca) : nullptr;
        Widgets::contenidoFila(ImVec2(inicio.x + Ui::px(6.0f), inicio.y), alto, iconoEscena,
                               e.nombre.c_str(), extra, fin.x);
        if (encima && esInicial)
            ImGui::SetTooltip("%s", Localizacion::tr(Texto::EscenaInicialAyuda));

        Widgets::comenzarEstiloMenus();
        if (ImGui::BeginPopup("##menuEscena")) {
            if (Widgets::opcionMenu(Localizacion::tr(Texto::AbrirEscenaItem), iconoEscena,
                                    nullptr, abierta, !abierta))
                abrirId = id;
            if (Widgets::opcionMenu(Localizacion::tr(Texto::Renombrar))) {
                idObjetivo_ = id;
                std::snprintf(nombre_, sizeof(nombre_), "%s", e.nombre.c_str());
                pedirDialogo(Dialogo::Renombrar);
            }
            if (Widgets::opcionMenu(Localizacion::tr(Texto::DuplicarEscena))) {
                idObjetivo_ = id;
                const std::string copia =
                    Localizacion::formato(Texto::EscenaCopiaSufijo, e.nombre.c_str());
                std::snprintf(nombre_, sizeof(nombre_), "%s", copia.c_str());
                pedirDialogo(Dialogo::Duplicar);
            }
            if (Widgets::opcionMenu(Localizacion::tr(Texto::MarcarEscenaInicial),
                                    ImTextureID_Invalid, nullptr, esInicial, !esInicial)) {
                std::string error;
                if (!acciones_.marcarInicial(id, error))
                    aviso_ = Localizacion::formato(Texto::ErrorOperacionEscena, error.c_str());
                else
                    aviso_.clear();
            }
            ImGui::Separator();
            const bool sePuedeBorrar = !abierta && !unica;
            if (Widgets::opcionMenu(Localizacion::tr(Texto::Eliminar), ImTextureID_Invalid,
                                    nullptr, false, sePuedeBorrar)) {
                idObjetivo_ = id;
                pedirDialogo(Dialogo::Borrar);
            }
            if (!sePuedeBorrar &&
                ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                ImGui::SetTooltip("%s", Localizacion::tr(unica ? Texto::ErrorUltimaEscena
                                                               : Texto::ErrorBorrarEscenaAbierta));
            ImGui::EndPopup();
        }
        Widgets::terminarEstiloMenus();
        ImGui::PopID();
    }
    ImGui::PopStyleVar();
    if (filtrando && visibles == 0)
        Widgets::nota("%s", Localizacion::tr(Texto::SinResultados));
    if (!abrirId.empty()) solicitarAbrir(abrirId);
}

void PanelEscenas::solicitarAbrir(const std::string& id) {
    if (!conectado() || bloqueado_ || id == acciones_.actual()) return;
    idObjetivo_ = id;
    pendiente_ = Pendiente::Abrir;
    if (acciones_.hayCambios())
        pedirDialogo(Dialogo::CambiosSinGuardar);
    else
        ejecutarPendiente(false);
}

void PanelEscenas::solicitarNueva() {
    if (!conectado() || bloqueado_) return;
    nombre_[0] = '\0';
    pedirDialogo(Dialogo::Nueva);
}

void PanelEscenas::pedirDialogo(Dialogo d) {
    dialogo_ = d;
    abrirDialogo_ = true;
    error_.clear();
}

void PanelEscenas::cerrarDialogo() {
    dialogo_ = Dialogo::Ninguno;
    error_.clear();
    ImGui::CloseCurrentPopup();
}

std::string PanelEscenas::nombreDe(const std::string& id) const {
    const IndiceEscenas::Entrada* e = IndiceEscenas::buscarPorId(acciones_.indice(), id);
    return e ? e->nombre : id;
}

std::string PanelEscenas::validarNombre(const std::string& nombre,
                                        const std::string& idIgnorar) const {
    if (nombre.empty()) return Localizacion::tr(Texto::ErrorNombreEscenaVacio);
    if (nombre.find_first_of("/\\:*?\"<>|") != std::string::npos)
        return Localizacion::tr(Texto::ErrorNombreEscenaCaracteres);
    const IndiceEscenas::Entrada* otra =
        IndiceEscenas::buscarPorNombre(acciones_.indice(), nombre);
    if (otra && otra->id != idIgnorar)
        return Localizacion::tr(Texto::ErrorNombreEscenaRepetido);
    return {};
}

void PanelEscenas::ejecutarPendiente(bool guardar) {
    if (pendiente_ == Pendiente::Ninguno) return;
    operacionDiferida_ = pendiente_;
    guardarDiferido_ = guardar;
    idDiferido_ = idObjetivo_;
    nombreDiferido_ = nombreObjetivo_;
    pendiente_ = Pendiente::Ninguno;
}

void PanelEscenas::procesarOperacionDiferida() {
    if (operacionDiferida_ == Pendiente::Ninguno || !conectado()) return;
    const Pendiente p = operacionDiferida_;
    const bool guardar = guardarDiferido_;
    const std::string id = std::move(idDiferido_);
    const std::string nombre = std::move(nombreDiferido_);
    operacionDiferida_ = Pendiente::Ninguno;
    guardarDiferido_ = false;
    idDiferido_.clear();
    nombreDiferido_.clear();

    std::string error;
    bool ok = true;
    if (p == Pendiente::Abrir) {
        ok = acciones_.abrir(id, guardar);
        if (!ok) error = nombreDe(id);
    } else if (p == Pendiente::Crear) {
        ok = acciones_.crear(nombre, guardar, error);
    }
    aviso_ = ok ? std::string()
                : Localizacion::formato(Texto::ErrorOperacionEscena, error.c_str());
}

void PanelEscenas::dibujarDialogos() {
    if (dialogo_ == Dialogo::Ninguno) return;
    const int idx = static_cast<int>(dialogo_);
    if (abrirDialogo_) {
        ImGui::OpenPopup(idPopup(idx));
        abrirDialogo_ = false;
    }
    switch (dialogo_) {
        case Dialogo::Nueva:
            dialogoNombre(tituloPopup(Texto::NuevaEscena, idx).c_str(), dialogo_);
            break;
        case Dialogo::Renombrar:
            dialogoNombre(tituloPopup(Texto::TituloRenombrarEscena, idx).c_str(), dialogo_);
            break;
        case Dialogo::Duplicar:
            dialogoNombre(tituloPopup(Texto::TituloDuplicarEscena, idx).c_str(), dialogo_);
            break;
        case Dialogo::Borrar: dialogoBorrar(); break;
        case Dialogo::CambiosSinGuardar: dialogoCambiosSinGuardar(); break;
        case Dialogo::Ninguno: break;
    }
    // Si el popup se cerro por fuera (Escape), el panel lo olvida.
    if (dialogo_ != Dialogo::Ninguno && !abrirDialogo_ &&
        !ImGui::IsPopupOpen(idPopup(static_cast<int>(dialogo_)))) {
        dialogo_ = Dialogo::Ninguno;
        pendiente_ = Pendiente::Ninguno;
    }
}

void PanelEscenas::dialogoNombre(const char* titulo, Dialogo tipo) {
    if (!Widgets::comenzarModal(titulo)) return;
    if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
    ImGui::TextUnformatted(Localizacion::tr(Texto::Nombre));
    ImGui::SetNextItemWidth(Ui::px(320.0f));
    const bool enter = ImGui::InputText("##nombreEscena", nombre_, sizeof(nombre_),
                                        ImGuiInputTextFlags_EnterReturnsTrue);
    if (!error_.empty())
        TemaEditor::texto(TemaEditor::RolColor::Error, "%s", error_.c_str());
    ImGui::Spacing();
    const Texto textoAceptar = tipo == Dialogo::Renombrar ? Texto::Renombrar
                               : tipo == Dialogo::Duplicar ? Texto::DuplicarEscena
                                                           : Texto::Crear;
    const float anchoBtn = Ui::px(110.0f);
    const bool aceptar =
        Widgets::botonPrincipal(Localizacion::etiqueta(textoAceptar).c_str(),
                                ImVec2(anchoBtn, 0.0f)) || enter;
    ImGui::SameLine();
    const bool cancelar =
        ImGui::Button(Localizacion::etiqueta(Texto::Cancelar).c_str(),
                      ImVec2(anchoBtn, 0.0f)) ||
        ImGui::IsKeyPressed(ImGuiKey_Escape, false);
    if (cancelar) {
        cerrarDialogo();
    } else if (aceptar) {
        const std::string nombre = recortar(nombre_);
        const std::string idIgnorar = tipo == Dialogo::Renombrar ? idObjetivo_ : std::string();
        error_ = validarNombre(nombre, idIgnorar);
        if (error_.empty()) {
            std::string error;
            if (tipo == Dialogo::Nueva) {
                nombreObjetivo_ = nombre;
                pendiente_ = Pendiente::Crear;
                cerrarDialogo();
                if (acciones_.hayCambios())
                    pedirDialogo(Dialogo::CambiosSinGuardar);
                else
                    ejecutarPendiente(false);
            } else {
                const bool ok = tipo == Dialogo::Renombrar
                                    ? acciones_.renombrar(idObjetivo_, nombre, error)
                                    : acciones_.duplicar(idObjetivo_, nombre, error);
                if (ok) {
                    aviso_.clear();
                    cerrarDialogo();
                } else {
                    error_ = Localizacion::formato(Texto::ErrorOperacionEscena, error.c_str());
                }
            }
        }
    }
    Widgets::terminarModal();
}

void PanelEscenas::dialogoBorrar() {
    const std::string titulo = tituloPopup(Texto::TituloBorrarEscena, static_cast<int>(dialogo_));
    if (!Widgets::comenzarModal(titulo.c_str())) return;
    const std::string pregunta = Localizacion::formato(
        Texto::ConfirmarBorrarEscena, nombreDe(idObjetivo_).c_str());
    ImGui::PushTextWrapPos(Ui::px(380.0f));
    ImGui::TextUnformatted(pregunta.c_str());
    ImGui::PopTextWrapPos();
    if (!error_.empty())
        TemaEditor::texto(TemaEditor::RolColor::Error, "%s", error_.c_str());
    ImGui::Spacing();
    const float anchoBtn = Ui::px(110.0f);
    if (Widgets::botonPrincipal(Localizacion::etiqueta(Texto::Eliminar).c_str(),
                                ImVec2(anchoBtn, 0.0f))) {
        std::string error;
        if (acciones_.borrar(idObjetivo_, error)) {
            aviso_.clear();
            cerrarDialogo();
        } else {
            error_ = Localizacion::formato(Texto::ErrorOperacionEscena, error.c_str());
        }
    }
    ImGui::SameLine();
    if (ImGui::Button(Localizacion::etiqueta(Texto::Cancelar).c_str(),
                      ImVec2(anchoBtn, 0.0f)) ||
        ImGui::IsKeyPressed(ImGuiKey_Escape, false))
        cerrarDialogo();
    Widgets::terminarModal();
}

void PanelEscenas::dialogoCambiosSinGuardar() {
    const std::string titulo =
        tituloPopup(Texto::TituloCambiosSinGuardar, static_cast<int>(dialogo_));
    if (!Widgets::comenzarModal(titulo.c_str())) return;
    const std::string pregunta = Localizacion::formato(
        Texto::CambiosSinGuardarEscena, nombreDe(acciones_.actual()).c_str());
    ImGui::PushTextWrapPos(Ui::px(380.0f));
    ImGui::TextUnformatted(pregunta.c_str());
    ImGui::PopTextWrapPos();
    ImGui::Spacing();
    const float anchoBtn = Ui::px(110.0f);
    int respuesta = 0;  // 1 guardar, 2 descartar, 3 cancelar
    if (Widgets::botonPrincipal(Localizacion::etiqueta(Texto::Guardar).c_str(),
                                ImVec2(anchoBtn, 0.0f)))
        respuesta = 1;
    ImGui::SameLine();
    if (ImGui::Button(Localizacion::etiqueta(Texto::Descartar).c_str(),
                      ImVec2(anchoBtn, 0.0f)))
        respuesta = 2;
    ImGui::SameLine();
    if (ImGui::Button(Localizacion::etiqueta(Texto::Cancelar).c_str(),
                      ImVec2(anchoBtn, 0.0f)) ||
        ImGui::IsKeyPressed(ImGuiKey_Escape, false))
        respuesta = 3;
    if (respuesta != 0) {
        cerrarDialogo();
        if (respuesta == 3)
            pendiente_ = Pendiente::Ninguno;
        else
            ejecutarPendiente(respuesta == 1);
    }
    Widgets::terminarModal();
}
