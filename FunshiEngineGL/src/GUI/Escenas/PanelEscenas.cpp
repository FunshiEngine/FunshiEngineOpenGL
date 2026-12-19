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

#include <cstdio>
#include <cstring>

#include <imgui.h>

#include "../WindowNames.h"
#include "../Tema/TemaEditor.h"
#include "../../Localizacion/Localizacion.h"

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

void textoError(const std::string& texto) {
    if (texto.empty()) return;
    ImGui::PushStyleColor(ImGuiCol_Text, TemaEditor::color(TemaEditor::RolColor::Error));
    ImGui::TextWrapped("%s", texto.c_str());
    ImGui::PopStyleColor();
}

} // namespace

PanelEscenas::PanelEscenas(bool visible)
    : GeneralUserInterface(WindowNames::Escenas, visible, ImGuiWindowFlags_None) {}

void PanelEscenas::printGUI() {
    if (!conectado()) return;
    if (stateGUI) {
        const bool mostrar =
            ImGui::Begin(WindowNames::titulo(nameGUI).c_str(), &stateGUI, flagGUI);
        if (mostrar) {
            ImGui::BeginDisabled(bloqueado_);
            contentGUI();
            ImGui::EndDisabled();
        }
        ImGui::End();
    }
    dibujarDialogos();
}

void PanelEscenas::contentGUI() {
    if (ImGui::Button(Localizacion::etiqueta(Texto::NuevaEscena).c_str()))
        solicitarNueva();
    ImGui::Separator();
    dibujarLista();
    if (!aviso_.empty()) {
        ImGui::Separator();
        textoError(aviso_);
    }
}

void PanelEscenas::dibujarLista() {
    const IndiceEscenas::Indice& indice = acciones_.indice();
    const std::string actual = acciones_.actual();
    const bool unica = indice.escenas.size() <= 1;

    // Copia del id: las acciones cambian el indice y la referencia vencería.
    std::string abrirId;
    for (const IndiceEscenas::Entrada& e : indice.escenas) {
        const std::string id = e.id;
        const bool abierta = id == actual;
        const bool esInicial = id == indice.inicial;
        ImGui::PushID(id.c_str());
        // La fila es un Selectable sin texto y el nombre se dibuja encima: asi
        // la marca de inicial queda pegada al nombre y no al borde del panel.
        const ImVec2 inicioFila = ImGui::GetCursorPos();
        if (ImGui::Selectable("##fila", abierta, ImGuiSelectableFlags_AllowDoubleClick) &&
            ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
            abrirId = id;
        if (ImGui::IsItemClicked(ImGuiMouseButton_Right)) ImGui::OpenPopup("##menuEscena");
        const ImVec2 finFila = ImGui::GetCursorPos();
        ImGui::SetCursorPos(inicioFila);
        ImGui::TextUnformatted(e.nombre.c_str());
        if (esInicial) {
            ImGui::SameLine();
            ImGui::TextDisabled("%s", Localizacion::tr(Texto::EscenaInicialMarca));
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", Localizacion::tr(Texto::EscenaInicialAyuda));
        }
        ImGui::SetCursorPos(finFila);
        if (ImGui::BeginPopup("##menuEscena")) {
            if (ImGui::MenuItem(Localizacion::tr(Texto::AbrirEscenaItem), nullptr,
                                false, !abierta))
                abrirId = id;
            if (ImGui::MenuItem(Localizacion::tr(Texto::Renombrar))) {
                idObjetivo_ = id;
                std::snprintf(nombre_, sizeof(nombre_), "%s", e.nombre.c_str());
                pedirDialogo(Dialogo::Renombrar);
            }
            if (ImGui::MenuItem(Localizacion::tr(Texto::DuplicarEscena))) {
                idObjetivo_ = id;
                const std::string copia =
                    Localizacion::formato(Texto::EscenaCopiaSufijo, e.nombre.c_str());
                std::snprintf(nombre_, sizeof(nombre_), "%s", copia.c_str());
                pedirDialogo(Dialogo::Duplicar);
            }
            if (ImGui::MenuItem(Localizacion::tr(Texto::MarcarEscenaInicial), nullptr,
                                false, !esInicial)) {
                std::string error;
                if (!acciones_.marcarInicial(id, error))
                    aviso_ = Localizacion::formato(Texto::ErrorOperacionEscena, error.c_str());
                else
                    aviso_.clear();
            }
            ImGui::Separator();
            const bool sePuedeBorrar = !abierta && !unica;
            if (ImGui::MenuItem(Localizacion::tr(Texto::Eliminar), nullptr, false,
                                sePuedeBorrar)) {
                idObjetivo_ = id;
                pedirDialogo(Dialogo::Borrar);
            }
            if (!sePuedeBorrar &&
                ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled))
                ImGui::SetTooltip("%s", Localizacion::tr(unica ? Texto::ErrorUltimaEscena
                                                              : Texto::ErrorBorrarEscenaAbierta));
            ImGui::EndPopup();
        }
        ImGui::PopID();
    }
    ImGui::Dummy(ImVec2(0.0f, 0.0f));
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
                : Localizacion::formato(Texto::ErrorOperacionEscena,
                                        error.c_str());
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
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing,
                            ImVec2(0.5f, 0.5f));
    if (!ImGui::BeginPopupModal(titulo, nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        return;
    if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
    ImGui::SetNextItemWidth(320.0f);
    const bool enter = ImGui::InputText(Localizacion::etiqueta(Texto::Nombre).c_str(),
                                        nombre_, sizeof(nombre_),
                                        ImGuiInputTextFlags_EnterReturnsTrue);
    textoError(error_);
    const Texto textoAceptar = tipo == Dialogo::Renombrar ? Texto::Renombrar
                               : tipo == Dialogo::Duplicar ? Texto::DuplicarEscena
                                                           : Texto::Crear;
    const bool aceptar = ImGui::Button(Localizacion::etiqueta(textoAceptar).c_str()) || enter;
    ImGui::SameLine();
    const bool cancelar = ImGui::Button(Localizacion::etiqueta(Texto::Cancelar).c_str());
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
    ImGui::EndPopup();
}

void PanelEscenas::dialogoBorrar() {
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing,
                            ImVec2(0.5f, 0.5f));
    const std::string titulo = tituloPopup(Texto::TituloBorrarEscena, static_cast<int>(dialogo_));
    if (!ImGui::BeginPopupModal(titulo.c_str(), nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        return;
    const std::string pregunta = Localizacion::formato(
        Texto::ConfirmarBorrarEscena, nombreDe(idObjetivo_).c_str());
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 28.0f);
    ImGui::TextUnformatted(pregunta.c_str());
    ImGui::PopTextWrapPos();
    textoError(error_);
    if (ImGui::Button(Localizacion::etiqueta(Texto::Eliminar).c_str())) {
        std::string error;
        if (acciones_.borrar(idObjetivo_, error)) {
            aviso_.clear();
            cerrarDialogo();
        } else {
            error_ = Localizacion::formato(Texto::ErrorOperacionEscena, error.c_str());
        }
    }
    ImGui::SameLine();
    if (ImGui::Button(Localizacion::etiqueta(Texto::Cancelar).c_str())) cerrarDialogo();
    ImGui::EndPopup();
}

void PanelEscenas::dialogoCambiosSinGuardar() {
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing,
                            ImVec2(0.5f, 0.5f));
    const std::string titulo =
        tituloPopup(Texto::TituloCambiosSinGuardar, static_cast<int>(dialogo_));
    if (!ImGui::BeginPopupModal(titulo.c_str(), nullptr, ImGuiWindowFlags_AlwaysAutoResize))
        return;
    const std::string pregunta = Localizacion::formato(
        Texto::CambiosSinGuardarEscena, nombreDe(acciones_.actual()).c_str());
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 28.0f);
    ImGui::TextUnformatted(pregunta.c_str());
    ImGui::PopTextWrapPos();
    int respuesta = 0;  // 1 guardar, 2 descartar, 3 cancelar
    if (ImGui::Button(Localizacion::etiqueta(Texto::Guardar).c_str())) respuesta = 1;
    ImGui::SameLine();
    if (ImGui::Button(Localizacion::etiqueta(Texto::Descartar).c_str())) respuesta = 2;
    ImGui::SameLine();
    if (ImGui::Button(Localizacion::etiqueta(Texto::Cancelar).c_str())) respuesta = 3;
    if (respuesta != 0) {
        cerrarDialogo();
        if (respuesta == 3)
            pendiente_ = Pendiente::Ninguno;
        else
            ejecutarPendiente(respuesta == 1);
    }
    ImGui::EndPopup();
}
