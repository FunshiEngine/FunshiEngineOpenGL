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
#include "SettingsPropiedadesEscena.h"

#include <memory>
#include <typeinfo>

#include <imgui.h>

#include "../../../Comandos/Componentes/AjustarPropiedadesEscenaComando.h"
#include "../../../Comandos/GestorComandos.h"
#include "../../../Herramientas/TypeUtils.h"
#include "../../../Localizacion/Localizacion.h"
#include "../../../Objetos/Componentes/Escena/PropiedadesEscena.h"
#include "../../../Objetos/GameObject.h"
#include "../../../Scenes/Editor/EditorController.h"

using Localizacion::Texto;

SettingsPropiedadesEscena::SettingsPropiedadesEscena(GameObject* raiz,
                                                     EditorController* editor,
                                                     DimensionProyecto dimension)
    : SettingsComponent(demangle(typeid(PropiedadesEscena).name())),
      raiz_(raiz), editor_(editor), dimension_(dimension) {}

Component* SettingsPropiedadesEscena::getComponent() {
    return objetivo<PropiedadesEscena>(raiz_);
}

void SettingsPropiedadesEscena::showDataComponent() {
    PropiedadesEscena* props = objetivo<PropiedadesEscena>(raiz_);
    if (!props) return;

    // El cambio pendiente se registra cuando ya no queda ningun control
    // activo: un arrastre o una sesion en el selector de color es un solo
    // paso de deshacer.
    if (pendiente_ && !ImGui::IsAnyItemActive()) {
        pendiente_ = false;
        if (editor_) {
            editor_->getGestorComandos()->ejecutar(
                std::make_unique<AjustarPropiedadesEscenaComando>(editor_, antes_,
                                                                  props->datos()));
        }
    }

    const funshi::escena::PropiedadesEscena previo = props->datos();
    bool cambio = false;

    if (dimension_ == DimensionProyecto::TresD) {
        float ambiente[3] = {props->luzAmbiente()[0], props->luzAmbiente()[1],
                             props->luzAmbiente()[2]};
        if (ImGui::ColorEdit3(Localizacion::etiqueta(Texto::LuzAmbienteEscena).c_str(),
                              ambiente)) {
            props->fijarLuzAmbiente(ambiente[0], ambiente[1], ambiente[2]);
            cambio = true;
        }

        ImGui::Separator();
        ImGui::TextUnformatted(Localizacion::tr(Texto::NieblaEscena));
        bool niebla = props->nieblaActiva();
        if (ImGui::Checkbox(Localizacion::etiqueta(Texto::NieblaActivaEscena).c_str(),
                            &niebla)) {
            props->fijarNieblaActiva(niebla);
            cambio = true;
        }
        ImGui::BeginDisabled(!props->nieblaActiva());
        float colorNiebla[3] = {props->nieblaColor()[0], props->nieblaColor()[1],
                                props->nieblaColor()[2]};
        if (ImGui::ColorEdit3(Localizacion::etiqueta(Texto::ColorNieblaEscena).c_str(),
                              colorNiebla)) {
            props->fijarNieblaColor(colorNiebla[0], colorNiebla[1], colorNiebla[2]);
            cambio = true;
        }
        float inicio = props->nieblaInicio();
        float fin = props->nieblaFin();
        if (ImGui::DragFloat(Localizacion::etiqueta(Texto::InicioNieblaEscena).c_str(),
                             &inicio, 0.5f, 0.f, 100000.f, "%.1f")) {
            props->fijarNieblaDistancias(inicio, fin);
            cambio = true;
        }
        if (ImGui::DragFloat(Localizacion::etiqueta(Texto::FinNieblaEscena).c_str(),
                             &fin, 0.5f, 0.f, 100000.f, "%.1f")) {
            props->fijarNieblaDistancias(props->nieblaInicio(), fin);
            cambio = true;
        }
        ImGui::EndDisabled();
    } else {
        ImGui::TextUnformatted(Localizacion::tr(Texto::Fondo2DEscena));
        bool propio = props->fondo2DPropio();
        if (ImGui::Checkbox(Localizacion::etiqueta(Texto::Fondo2DPropioEscena).c_str(),
                            &propio)) {
            props->fijarFondo2DPropio(propio);
            cambio = true;
        }
        if (props->fondo2DPropio()) {
            float fondo[3] = {props->fondo2D()[0], props->fondo2D()[1],
                              props->fondo2D()[2]};
            if (ImGui::ColorEdit3(Localizacion::etiqueta(Texto::Color).c_str(), fondo)) {
                props->fijarFondo2D(fondo[0], fondo[1], fondo[2]);
                cambio = true;
            }
        } else {
            ImGui::TextDisabled("%s", Localizacion::tr(Texto::Fondo2DAyudaEscena));
        }
    }

    ImGui::Separator();
    float gravedad[3] = {props->gravedad()[0], props->gravedad()[1],
                         props->gravedad()[2]};
    if (ImGui::DragFloat3(Localizacion::etiqueta(Texto::Gravedad).c_str(), gravedad,
                          0.05f, -1000.f, 1000.f, "%.2f")) {
        props->fijarGravedad(gravedad[0], gravedad[1], gravedad[2]);
        cambio = true;
    }

    ImGui::Spacing();
    ImGui::TextDisabled("%s", Localizacion::tr(Texto::PropiedadesSoloEnRaiz));

    if (cambio && !pendiente_) {
        antes_ = previo;
        pendiente_ = true;
    }
}
