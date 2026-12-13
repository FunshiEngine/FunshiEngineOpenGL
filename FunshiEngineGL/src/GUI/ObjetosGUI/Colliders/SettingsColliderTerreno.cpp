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
#include "SettingsColliderTerreno.h"

#include <typeinfo>

#include <imgui.h>
#include "../../Widgets/Widgets.h"

#include "../../../Fisicas/FormaFisicaTerreno.h"
#include "../../../Herramientas/TypeUtils.h"
#include "../../../Localizacion/Localizacion.h"
#include "../../../Objetos/Componentes/Colliders/TerrenoCollider.h"
#include "../../../Objetos/GameObject.h"
#include "../../../Scenes/Editor/EditorController.h"
#include "../Transform/SettingsTransform.h"

using Localizacion::Texto;

SettingsColliderTerreno::SettingsColliderTerreno(GameObject* objeto)
    : SettingsComponent(demangle(typeid(TerrenoCollider).name())),
      collider_(objeto ? objeto->getComponent<TerrenoCollider>() : nullptr) {
    settingsTransform_ =
        new SettingsTransform(collider_ ? collider_->getTransform() : nullptr, objeto);
}

SettingsColliderTerreno::~SettingsColliderTerreno() { delete settingsTransform_; }

void SettingsColliderTerreno::alFijarObjetivo() {
    if (auto* propio = dynamic_cast<TerrenoCollider*>(objetivo_)) collider_ = propio;
}

Component* SettingsColliderTerreno::getComponent() { return collider_; }

void SettingsColliderTerreno::showDataComponent() {
    if (!collider_) return;
    bool visible = collider_->estaVisibleEnEscena();
    if (Widgets::casilla(Localizacion::tr(Texto::VisibleEnEscena), &visible))
        collider_->setVisibleEnEscena(visible);
    // Texto de ayuda en gris, a todo el ancho de la caja.
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
    ImGui::TextWrapped("%s", Localizacion::tr(Texto::TerrenoColliderInfo));
    if (const FormaFisicaTerreno* forma = collider_->forma()) {
        if (forma->bloquesPorLado() > 0)
            ImGui::TextWrapped(Localizacion::tr(Texto::TerrenoColliderBloques),
                               forma->bloquesHeightfield(), forma->bloquesMalla(),
                               forma->bloquesVacios());
    }
    ImGui::PopStyleColor();
    if (Widgets::botonAncho(Localizacion::tr(Texto::RecargarColision))) {
        // refreshRigidBody invalida la forma, saca el cuerpo viejo del mundo y
        // lo recrea con los datos actuales del terreno.
        if (editor_ && collider_->getOwner()) editor_->refreshRigidBody(collider_->getOwner());
        else collider_->invalidateCollisionShape();
    }
    settingsTransform_->fijarContexto(contexto_);
    settingsTransform_->showDataComponent();
}
