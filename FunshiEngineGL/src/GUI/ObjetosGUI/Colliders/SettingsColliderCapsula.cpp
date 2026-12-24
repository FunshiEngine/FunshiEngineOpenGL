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
#include "SettingsColliderCapsula.h"

#include <imgui.h>

#include "../CambioPanel.h"
#include "../../Widgets/Widgets.h"
#include "../../../Localizacion/Localizacion.h"
#include "../../../Objetos/GameObject.h"
#include "../../../Objetos/Componentes/RigidBody/RigidBody.h"

using Localizacion::Texto;

namespace {
// La shape de Bullet se cachea con la forma vieja: con RigidBody se recrea el
// cuerpo entero (refreshRigidBody); sin el alcanza con invalidar la shape.
void reconstruir(EditorController* ed, CapsuleCollider* c) {
    if (ed && c->getOwner() && c->getOwner()->getComponent<RigidBody>())
        ed->refreshRigidBody(c->getOwner());
    else
        c->invalidateCollisionShape();
}

void aplicarForma(CapsuleCollider* c, const SettingsColliderCapsula::Forma& f) {
    c->setRadio(f.radio);
    c->setAltura(f.altura);
    c->setEje(f.eje);
}
}  // namespace

SettingsColliderCapsula::SettingsColliderCapsula(GameObject* objeto)
    : SettingsComponent(demangle(typeid(CapsuleCollider).name())),
      myCollider(objeto ? objeto->getComponent<CapsuleCollider>() : nullptr) {
    settingsTransform =
        new SettingsTransform(myCollider ? myCollider->getTransform() : nullptr, objeto);
}

SettingsColliderCapsula::~SettingsColliderCapsula() { delete settingsTransform; }

void SettingsColliderCapsula::setEditor(EditorController* ed) { editor = ed; }

SettingsColliderCapsula::Forma SettingsColliderCapsula::formaActual() const {
    return {myCollider->getRadio(), myCollider->getAltura(), myCollider->getEje()};
}

void SettingsColliderCapsula::fijarAhora(const Forma& forma) {
    aplicarForma(myCollider, forma);
    reconstruir(contexto_.editor ? contexto_.editor : editor, myCollider);
}

void SettingsColliderCapsula::registrar(const Forma& nueva, const Forma& anterior) {
    EditorController* ed = contexto_.editor ? contexto_.editor : editor;
    auto buscar = CambioPanel::localizador(
        ed, contexto_.objeto, myCollider,
        [](GameObject* o) -> Component* { return o->getComponent<CapsuleCollider>(); });
    auto fijar = [buscar, ed](const Forma& f) {
        auto* c = dynamic_cast<CapsuleCollider*>(buscar());
        if (!c) return;
        aplicarForma(c, f);
        reconstruir(ed, c);
    };
    CambioPanel::ejecutar(ed, "Cambiar la forma de la capsula",
                          [fijar, nueva]() { fijar(nueva); },
                          [fijar, anterior]() { fijar(anterior); });
}

void SettingsColliderCapsula::showDataComponent() {
    if (!myCollider) return;
    using Localizacion::tr;
    bool visible = myCollider->estaVisibleEnEscena();
    if (Widgets::casilla(tr(Texto::VisibleEnEscena), &visible))
        myCollider->setVisibleEnEscena(visible);

    // Radio y altura se actualizan en vivo al arrastrar y dejan un unico
    // comando de historial al soltar.
    Forma forma = formaActual();
    const Forma antes = forma;
    Widgets::Edicion e =
        Widgets::campoFloat(tr(Texto::Radio), &forma.radio, 0.01f, 0.001f, 1000.0f, "%.2f");
    bool soltado = ImGui::IsItemDeactivated();
    const Widgets::Edicion eAltura =
        Widgets::campoFloat(tr(Texto::AlturaCapsula), &forma.altura, 0.01f, 0.0f, 1000.0f, "%.2f");
    soltado = soltado || ImGui::IsItemDeactivated();
    e |= eAltura;
    if ((e.empezo || e.cambio) && !editando_) {
        editando_ = true;
        formaAnterior_ = antes;
    }
    if (e.cambio && forma.radio > 0.0f && forma != antes) fijarAhora(forma);
    if (soltado && editando_) {
        editando_ = false;
        const Forma final = formaActual();
        if (final != formaAnterior_) registrar(final, formaAnterior_);
    }

    const char* ejes[] = {"X", "Y", "Z"};
    int eje = myCollider->getEje();
    if (Widgets::campoCombo(tr(Texto::EjeCapsula), &eje, ejes, 3) && eje != myCollider->getEje()) {
        const Forma anterior = formaActual();
        Forma nueva = anterior;
        nueva.eje = eje;
        registrar(nueva, anterior);
    }

    settingsTransform->fijarContexto(contexto_);
    settingsTransform->showDataComponent();
}
