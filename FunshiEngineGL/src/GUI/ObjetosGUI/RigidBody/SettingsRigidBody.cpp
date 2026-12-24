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
#include "SettingsRigidBody.h"

#include "../../../Objetos/GameObject.h"
#include "../../../Objetos/Componentes/RigidBody/RigidBody.h"
#include "../../../Scenes/Editor/EditorController.h"
#include <imgui.h>
#include "../../Widgets/Widgets.h"
#include "../../../Localizacion/Localizacion.h"

using Localizacion::Texto;

SettingsRigidBody::SettingsRigidBody(GameObject* objeto)
    : SettingsComponent(demangle(typeid(RigidBody).name())),
      myCollider(objeto ? objeto->getComponent<RigidBody>() : nullptr) {}

void SettingsRigidBody::setEditor(EditorController* editor) {
    this->editor = editor;
}

// La casilla de activo va en la cabecera de la caja del inspector.
bool SettingsRigidBody::tieneActivoEnCabecera() { return myCollider != nullptr; }
bool SettingsRigidBody::activoEnCabecera() { return myCollider && myCollider->estaActivo(); }
void SettingsRigidBody::fijarActivoEnCabecera(bool activo) {
    if (myCollider) myCollider->setActivo(activo);
}

void SettingsRigidBody::showDataComponent() {
    if (!myCollider) return;
    using Localizacion::tr;
    EditorController* ed = editor_ ? editor_ : editor;

    float masa = myCollider->masa();
    if (Widgets::campoFloat(tr(Texto::Masa), &masa, 0.1f, 0.0f, 100.0f, "%.2f")) {
        const bool eraEstatico = myCollider->masa() == 0.0f;
        if (myCollider->fijarMasa(masa) && ed && myCollider->getCollider() &&
            myCollider->getCollider()->getOwner() && (eraEstatico != (masa == 0.0f))) {
            // Cruzar entre estatico y dinamico cambia la naturaleza del
            // cuerpo en Bullet: reconstruirlo via el editor lo re-registra.
            ed->refreshRigidBody(myCollider->getCollider()->getOwner());
        }
    }
    bool usaGravedad = myCollider->usaGravedad();
    if (Widgets::casilla(tr(Texto::UsaGravedad), &usaGravedad))
        myCollider->fijarUsoGravedad(usaGravedad);
    float escala = myCollider->escalaGravedad();
    if (Widgets::campoFloat(tr(Texto::EscalaGravedad), &escala, 0.05f, -5.0f, 5.0f, "%.2f"))
        myCollider->fijarEscalaGravedad(escala);
    float friccion = myCollider->friccion();
    if (Widgets::campoFloat(tr(Texto::Friccion), &friccion, 0.05f, 0.0f, 10.0f, "%.2f"))
        myCollider->fijarFriccion(friccion);
    bool sensor = myCollider->esSensor();
    if (Widgets::casilla(tr(Texto::SensorTrigger), &sensor)) myCollider->fijarSensor(sensor);
    int capa = myCollider->capaColision();
    if (Widgets::campoEntero(tr(Texto::CapaColision), &capa, 0.1f, 0, 31))
        myCollider->fijarCapaColision(capa);
    Widgets::notaValor(tr(Texto::AyudaCapaColision));
    const char* modosCcd[] = {tr(Texto::CcdApagado), tr(Texto::CcdSiempre),
                              tr(Texto::CcdAutomatico)};
    int ccd = myCollider->modoCcd();
    if (Widgets::campoCombo(tr(Texto::ModoCcd), &ccd, modosCcd, 3)) myCollider->fijarModoCcd(ccd);
    bool puedeDormir = myCollider->puedeDormirCuerpo();
    if (Widgets::casilla(tr(Texto::PuedeDormir), &puedeDormir))
        myCollider->fijarPuedeDormir(puedeDormir);

    bool px = myCollider->posicionCongelada(0);
    bool py = myCollider->posicionCongelada(1);
    bool pz = myCollider->posicionCongelada(2);
    if (Widgets::ejesBool(tr(Texto::BloquearPosicion), &px, &py, &pz))
        myCollider->fijarFreezePosicion(px, py, pz);
    bool rx = myCollider->rotacionCongelada(0);
    bool ry = myCollider->rotacionCongelada(1);
    bool rz = myCollider->rotacionCongelada(2);
    if (Widgets::ejesBool(tr(Texto::BloquearRotacion), &rx, &ry, &rz))
        myCollider->fijarFreezeRotacion(rx, ry, rz);
}
