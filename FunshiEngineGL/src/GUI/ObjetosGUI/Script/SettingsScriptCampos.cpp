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
#include "SettingsScriptDetalle.h"
#include "../../Widgets/Widgets.h"
#include "../../Tema/Escala.h"
#include <cmath>
#include "../../../Localizacion/Localizacion.h"

#include <cstdio>

using Localizacion::Texto;
using Localizacion::tr;

namespace {

// Campo de referencia sin etiqueta: el nombre guardado o "Ninguno (...)" en
// gris. El boton redondo abre un menu con Ninguno para quitarla. Al volver, el
// ultimo item es el campo, para colgarle el destino del arrastre.
bool campoReferencia(std::string& nombre, const char* vacio, const char* ayuda) {
    Widgets::CampoObjeto campo;
    campo.nombre = nombre.c_str();
    campo.nombreVacio = vacio;
    campo.detalle = ayuda;
    const Widgets::AccionCampoObjeto accion = Widgets::campoObjeto(nullptr, campo);
    if (accion.elegir) ImGui::OpenPopup("##referencia");
    bool quitado = false;
    if (ImGui::BeginPopup("##referencia")) {
        if (ImGui::Selectable(vacio, nombre.empty())) {
            quitado = !nombre.empty();
            nombre.clear();
        }
        ImGui::Separator();
        ImGui::TextDisabled("%s", ayuda);
        ImGui::EndPopup();
    }
    return quitado;
}

}  // namespace

bool editarReferenciaObjeto(std::string& nombre) {
    bool modificado = campoReferencia(nombre, tr(Texto::NingunObjeto), tr(Texto::ArrastraUnObjetoDeLa));
    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* payload =
                ImGui::AcceptDragDropPayload("ENTITY_NODE")) {
            if (payload->DataSize == static_cast<int>(sizeof(GameObject*))) {
                GameObject* objeto = nullptr;
                std::memcpy(&objeto, payload->Data, sizeof(objeto));
                if (objeto) {
                    nombre = objeto->inputName;
                    modificado = true;
                }
            }
        }
        ImGui::EndDragDropTarget();
    }
    return modificado;
}

// Referencia a un COMPONENTE de otro objeto (TagTipo::Componente): el nombre
// guardado es el del OBJETO dueño del componente. Se asigna arrastrando el
// componente desde su inspector (p. ej. la interfaz del jugador) al campo.
bool editarReferenciaComponente(std::string& nombre, const std::string& tipo) {
    char ayuda[256];
    std::snprintf(ayuda, sizeof(ayuda), tr(Texto::ArrastraElComponenteDeUn), tipo.c_str());
    bool modificado = campoReferencia(nombre, tr(Texto::NingunComponente), ayuda);
    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* payload =
                ImGui::AcceptDragDropPayload("COMPONENTE_INTERFAZ")) {
            // El payload lleva el nombre del objeto dueno del componente
            // (la interfaz web o la nativa).
            if (tipo == "InterfaceComponent" || tipo == "Canvas") {
                const char* dueno = static_cast<const char*>(payload->Data);
                if (dueno && *dueno) {
                    nombre = dueno;
                    modificado = true;
                }
            }
        }
        ImGui::EndDragDropTarget();
    }
    return modificado;
}

bool etiquetaElemento(int indice) {
    // Columna de etiquetas: el indice a la izquierda y una x a la derecha
    // para quitar el elemento; el cursor queda en la columna del valor.
    const ImVec2 inicio = ImGui::GetCursorScreenPos();
    const float columna = std::floor(inicio.x + Widgets::anchoEtiqueta());
    char texto[16];
    std::snprintf(texto, sizeof(texto), "%d", indice);
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("%s", texto);
    ImGui::SameLine();
    const float lado = ImGui::GetFrameHeight();
    ImGui::SetCursorScreenPos(ImVec2(columna - lado - Ui::px(6.0f), inicio.y));
    const bool quitar = ImGui::Button("x", ImVec2(lado, lado));
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", tr(Texto::Quitar));
    ImGui::SameLine(0.0f, 0.0f);
    ImGui::SetCursorScreenPos(ImVec2(columna, inicio.y));
    return quitar;
}

// Widget para un valor escalar/objeto segun su tag, SIN etiqueta: ocupa la
// columna del valor desde el cursor. Devuelve true si el widget modifico
// `valor` (el arbol se reescribe solo aca).
bool editarScalar(ReflejoScripts::ValorCampo& valor,
                  const ReflejoScripts::DefCampo* def) {
    using namespace ReflejoScripts;
    switch (valor.tag) {
    case TagTipo::Entero: {
        int dato = valor.como<int>();
        ImGui::SetNextItemWidth(Widgets::anchoValor());
        const bool cambio = (def && def->tieneRango)
            ? ImGui::SliderInt("##v", &dato, static_cast<int>(def->rangoMin),
                               static_cast<int>(def->rangoMax))
            : ImGui::DragInt("##v", &dato, 0.5f);
        if (cambio) {
            valor.contenido = dato;
            return true;
        }
        break;
    }
    case TagTipo::Flotante: {
        float dato = valor.como<float>();
        ImGui::SetNextItemWidth(Widgets::anchoValor());
        const bool cambio = (def && def->tieneRango)
            ? ImGui::SliderFloat("##v", &dato, static_cast<float>(def->rangoMin),
                                 static_cast<float>(def->rangoMax))
            : ImGui::DragFloat("##v", &dato, 0.05f);
        if (cambio) {
            valor.contenido = dato;
            return true;
        }
        break;
    }
    case TagTipo::Doble: {
        double dato = valor.como<double>();
        ImGui::SetNextItemWidth(Widgets::anchoValor());
        bool cambio = false;
        if (def && def->tieneRango) {
            const double mn = def->rangoMin;
            const double mx = def->rangoMax;
            cambio = ImGui::SliderScalar("##v", ImGuiDataType_Double, &dato, &mn, &mx);
        } else {
            cambio = ImGui::DragScalar("##v", ImGuiDataType_Double, &dato, 0.01);
        }
        if (cambio) {
            valor.contenido = dato;
            return true;
        }
        break;
    }
    case TagTipo::Booleano: {
        bool dato = valor.como<bool>();
        if (ImGui::Checkbox("##v", &dato)) {
            Widgets::notificarEdicion();
            valor.contenido = dato;
            return true;
        }
        break;
    }
    case TagTipo::Texto: {
        char buffer[1024];
        const std::string& texto = valor.como<std::string>();
        std::strncpy(buffer, texto.c_str(), sizeof(buffer) - 1);
        buffer[sizeof(buffer) - 1] = '\0';
        ImGui::SetNextItemWidth(Widgets::anchoValor());
        if (ImGui::InputText("##v", buffer, sizeof(buffer))) {
            valor.contenido = std::string(buffer);
            return true;
        }
        break;
    }
    case TagTipo::Vec3: {
        vec3 dato = valor.como<vec3>();
        float comp[3] = {dato.x, dato.y, dato.z};
        if (Widgets::campoVector(nullptr, comp, 3)) {
            dato.x = comp[0];
            dato.y = comp[1];
            dato.z = comp[2];
            valor.contenido = dato;
            return true;
        }
        break;
    }
    case TagTipo::Objeto: {
        std::string& nombre = valor.como<std::string>();
        if (editarReferenciaObjeto(nombre)) return true;
        break;
    }
    default:
        break;
    }
    return false;
}
