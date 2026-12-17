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
#include "SettingsColliderEsfera.h"

#include "../Transform/SettingsTransform.h"
#include "../../../Objetos/GameObject.h"
#include "../../../Objetos/Componentes/Colliders/EsfereCollider.h"
#include "../../../Objetos/Componentes/RigidBody/RigidBody.h"
#include "../../../Scenes/Editor/EditorController.h"
#include <imgui.h>
#include "../CambioPanel.h"
#include "../../Widgets/Widgets.h"
#include "../../../Localizacion/Localizacion.h"

using Localizacion::Texto;

SettingsColliderEsfera::SettingsColliderEsfera(GameObject* objeto)
    : SettingsComponent(demangle(typeid(EsfereCollider).name())),
      myCollider(objeto ? objeto->getComponent<EsfereCollider>() : nullptr),
      newRadio(myCollider ? myCollider->getRadio() : 0.0f) {
    this->settingsTransform =
        new SettingsTransform(myCollider ? myCollider->getTransform() : nullptr, objeto);
}

SettingsColliderEsfera::~SettingsColliderEsfera() { delete settingsTransform; }

void SettingsColliderEsfera::setEditor(EditorController* editor) {
    this->editor = editor;
}

void SettingsColliderEsfera::aplicarRadio(float nuevo, float anterior) {
    EditorController* ed = contexto_.editor ? contexto_.editor : editor;
    auto buscar = CambioPanel::localizador(
        ed, contexto_.objeto, myCollider,
        [](GameObject* o) -> Component* { return o->getComponent<EsfereCollider>(); });
    // La shape de Bullet se cachea con el radio viejo: sin reconstruirla, la
    // fisica sigue chocando con la esfera del radio anterior. refreshRigidBody
    // invalida la shape, saca el cuerpo viejo del mundo, lo recrea y lo
    // vuelve a registrar.
    auto fijar = [buscar, ed](float radio) {
        auto* collider = dynamic_cast<EsfereCollider*>(buscar());
        if (!collider) return;
        collider->setRadio(radio);
        if (ed && collider->getOwner())
            ed->refreshRigidBody(collider->getOwner());
        else
            collider->invalidateCollisionShape();
    };
    CambioPanel::ejecutar(ed, "Cambiar el radio del colisionador",
                          [fijar, nuevo]() { fijar(nuevo); },
                          [fijar, anterior]() { fijar(anterior); });
}

void SettingsColliderEsfera::showDataComponent() {
    if (!myCollider) return;
    using Localizacion::tr;
    bool visible = myCollider->estaVisibleEnEscena();
    if (Widgets::casilla(tr(Texto::VisibleEnEscena), &visible))
        myCollider->setVisibleEnEscena(visible);

    // Actualizacion continua del radio durante el arrastre y registro de un
    // unico comando de historial al confirmar la edicion.
    if (!editandoRadio_) newRadio = myCollider->getRadio();
    const Widgets::Edicion e =
        Widgets::campoFloat(tr(Texto::Radio), &newRadio, 0.01f, 0.001f, 1000.0f, "%.2f");
    if (e.empezo || (e.cambio && !editandoRadio_)) {
        editandoRadio_ = true;
        radioAnterior_ = myCollider->getRadio();
    }
    if (e.cambio && newRadio > 0.0f) {
        myCollider->setRadio(newRadio);
        EditorController* ed = contexto_.editor ? contexto_.editor : editor;
        if (ed && myCollider->getOwner() && myCollider->getOwner()->getComponent<RigidBody>())
            ed->refreshRigidBody(myCollider->getOwner());
        else
            myCollider->invalidateCollisionShape();
    }
    if (ImGui::IsItemDeactivated()) {
        editandoRadio_ = false;
        if (newRadio > 0.0f && newRadio != radioAnterior_) {
            aplicarRadio(newRadio, radioAnterior_);
        } else if (myCollider->getRadio() != radioAnterior_) {
            myCollider->setRadio(radioAnterior_);
            EditorController* ed = contexto_.editor ? contexto_.editor : editor;
            if (ed && myCollider->getOwner() && myCollider->getOwner()->getComponent<RigidBody>())
                ed->refreshRigidBody(myCollider->getOwner());
            else
                myCollider->invalidateCollisionShape();
        }
    }

    settingsTransform->fijarContexto(contexto_);
    settingsTransform->showDataComponent();
}
