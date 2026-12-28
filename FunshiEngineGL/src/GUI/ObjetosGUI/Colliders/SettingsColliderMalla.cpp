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
#include "SettingsColliderMalla.h"
#include "SettingsColliderVisual.h"

#include "../Transform/SettingsTransform.h"
#include "../../../Objetos/GameObject.h"
#include "../../../Objetos/Componentes/Colliders/MallaCollider.h"
#include "../../../Objetos/Componentes/RigidBody/RigidBody.h"
#include "../../../Scenes/Editor/EditorController.h"
#include <imgui.h>
#include "../CambioPanel.h"
#include "../../Widgets/Widgets.h"
#include "../../../Localizacion/Localizacion.h"

using Localizacion::Texto;

SettingsColliderMalla::SettingsColliderMalla(GameObject* objeto)
    : SettingsComponent(demangle(typeid(MallaCollider).name())),
      myCollider(objeto ? objeto->getComponent<MallaCollider>() : nullptr),
      newRadio(myCollider ? myCollider->getRadio() : 0.0f) {
    this->settingsTransform =
        new SettingsTransform(myCollider ? myCollider->getTransform() : nullptr, objeto);
}

SettingsColliderMalla::~SettingsColliderMalla() { delete settingsTransform; }

void SettingsColliderMalla::setEditor(EditorController* editor) {
    this->editor = editor;
}

void SettingsColliderMalla::aplicarRadio(float nuevo, float anterior) {
    EditorController* ed = contexto_.editor ? contexto_.editor : editor;
    auto buscar = CambioPanel::localizador(
        ed, contexto_.objeto, myCollider,
        [](GameObject* o) -> Component* { return o->getComponent<MallaCollider>(); });
    // La shape de Bullet se cachea con el radio viejo: refreshRigidBody la
    // invalida, saca el cuerpo viejo del mundo, lo recrea y lo re-registra.
    auto fijar = [buscar, ed](float radio) {
        auto* collider = dynamic_cast<MallaCollider*>(buscar());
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

void SettingsColliderMalla::aplicarConcava(bool nuevo, bool anterior) {
    EditorController* ed = contexto_.editor ? contexto_.editor : editor;
    auto buscar = CambioPanel::localizador(
        ed, contexto_.objeto, myCollider,
        [](GameObject* o) -> Component* { return o->getComponent<MallaCollider>(); });
    auto fijar = [buscar, ed](bool concava) {
        auto* collider = dynamic_cast<MallaCollider*>(buscar());
        if (!collider) return;
        collider->setConcava(concava);
        if (ed && collider->getOwner() && collider->getOwner()->getComponent<RigidBody>())
            ed->refreshRigidBody(collider->getOwner());
        else
            collider->invalidateCollisionShape();
    };
    CambioPanel::ejecutar(ed, "Cambiar modo concavo del colisionador de malla",
                          [fijar, nuevo]() { fijar(nuevo); },
                          [fijar, anterior]() { fijar(anterior); });
}

void SettingsColliderMalla::showDataComponent() {
    if (!myCollider) return;
    using Localizacion::tr;
    SettingsColliderVisual::dibujar(myCollider);

    bool concava = myCollider->esConcava();
    if (Widgets::casilla("Malla concava (solo estatica)", &concava)) {
        aplicarConcava(concava, myCollider->esConcava());
    }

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
