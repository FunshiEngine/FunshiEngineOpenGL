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
#include "SettingsTransform.h"
#include "../../../Objetos/GameObject.h"
#include "../../../Objetos/Componentes/RigidBody/RigidBody.h"
#include <imgui.h>
#include <vector>
#include <utility>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/matrix_decompose.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "../../../Localizacion/Localizacion.h"
#include "../../../Comandos/Transform/TransformComando.h"
#include "../../../Scenes/Editor/EditorController.h"
#include "../../Widgets/Widgets.h"
#include "RotacionEuler.h"

#include <cmath>
#include <cstring>

using Localizacion::Texto;

SettingsTransform::SettingsTransform(Transform* componentTransform, GameObject* ownerObject)
    : SettingsComponent(demangle(typeid(Transform).name())),
      componentTransform(componentTransform),
      ownerObject(ownerObject) {}

SettingsTransform::~SettingsTransform() = default;

// Solo el transform propio del objeto va al historial: el de un collider o
// un offset no es el que restaura TransformComando.
bool SettingsTransform::editaElObjeto() const {
    return editor_ && ownerObject && ownerObject->getId() > 0 &&
           ownerObject->getComponent<Transform>() == componentTransform;
}

void SettingsTransform::empezarEdicion() {
    if (edicion_ || !editaElObjeto()) return;
    // El constructor toma el estado actual como el "anterior".
    edicion_ = std::make_unique<TransformComando>(editor_, ownerObject, editor_->getScene());
}

void SettingsTransform::terminarEdicion() {
    if (!edicion_) return;
    if (editaElObjeto() && editor_->getGestorComandos()) {
        const float* p = componentTransform->getTranslatef();
        const float* r = componentTransform->getRotatef();
        const float* e = componentTransform->getScalef();
        edicion_->setNuevoEstado(p[0], p[1], p[2], r[0], r[1], r[2], r[3], e[0], e[1], e[2]);
        editor_->getGestorComandos()->ejecutar(std::move(edicion_));
    }
    edicion_.reset();
}

void SettingsTransform::showDataComponent() {
    // Los campos editan copias locales, tomadas justo antes de cada campo; el
    // Transform solo se escribe con sus setters.
    float trans[3];
    float scale[3];
    float rot[4];

    bool freeze = componentTransform->childsFreeze;
    std::vector<std::pair<Entity*, glm::mat4>> childSnapshots;

    auto snapshotChildren = [&]() {
        childSnapshots.clear();
        if (ownerObject && freeze) {
            for (auto* child : ownerObject->getChildEntities()) {
                if (child && child->getComponent<Transform>()) {
                    float m[16];
                    buildMatrixFromTransform(child->getGlobalTransform(), m);
                    childSnapshots.push_back({child, glm::make_mat4(m)});
                }
            }
        }
    };

    auto applyFreeze = [&]() {
        if (!childSnapshots.empty() && ownerObject) {
            float pM[16];
            buildMatrixFromTransform(ownerObject->getGlobalTransform(), pM);
            glm::mat4 invParent = glm::inverse(glm::make_mat4(pM));
            for (auto& snap : childSnapshots) {
                glm::mat4 newLocal = invParent * snap.second;
                float localArr[16];
                const float* ptr = glm::value_ptr(newLocal);
                for (int i = 0; i < 16; ++i) localArr[i] = ptr[i];
                decomposeMatrixToTransform(localArr, snap.first->getComponent<Transform>());
            }
        }
    };

    // Sincronizar el resultado al RigidBody: si no, la fisica queda con la
    // pose vieja y (con la simulacion corriendo) re-escribe el transform del
    // objeto cada frame, haciendo que los sliders 'no hagan caso'.
    auto syncFisica = [&]() {
        if (ownerObject) {
            if (RigidBody* body = ownerObject->getComponent<RigidBody>())
                body->syncGameObjectToPhysics();
        }
    };

    // Una fila por propiedad con X, Y y Z lado a lado. Cada edicion arranca
    // un comando de deshacer al activar el campo y lo cierra al soltarlo.
    auto alEditar = [&](const Widgets::Edicion& e, auto&& aplicar) {
        if (e.empezo) empezarEdicion();
        if (e.cambio) {
            snapshotChildren();
            aplicar();
            applyFreeze();
            syncFisica();
        }
        if (e.termino) terminarEdicion();
    };

    // La posicion y la escala llegan al Transform en cuanto el campo cambia,
    // antes de abrir el comando de deshacer y de tomar la foto de los hijos;
    // la rotacion se aplica recien dentro de alEditar.
    std::memcpy(trans, componentTransform->getTranslatef(), sizeof(trans));
    const Widgets::Edicion edicionPosicion =
        Widgets::campoVector3(Localizacion::tr(Texto::Posicion), trans, 0.05f, 0.0f, 0.0f, "%.2f");
    if (edicionPosicion.cambio) componentTransform->setTranslatef(trans[0], trans[1], trans[2]);
    alEditar(edicionPosicion,
             [&] { componentTransform->setTranslatef(trans[0], trans[1], trans[2]); });

    std::memcpy(rot, componentTransform->getRotatef(), sizeof(rot));
    const char* textoRotacion = Localizacion::tr(Texto::RotacionDelTransform);
    if (dimension_ == DimensionProyecto::DosD) {
        // En 2D la unica rotacion con sentido es alrededor de Z (perpendicular
        // al plano XY); se oculta el eje y se fija al escribir.
        float anguloZ = rot[0];
        alEditar(Widgets::campoFloat(textoRotacion, &anguloZ, 0.5f, -360.0f, 360.0f, "%.1f°"),
                 [&] { componentTransform->setRotatef(anguloZ, 0.0f, 0.0f, 1.0f); });
    } else {
        // Se muestra en grados de Euler; se sigue guardando angulo + eje.
        bool rotacionAjena = !eulerValido_;
        for (int i = 0; i < 4 && !rotacionAjena; ++i)
            rotacionAjena = std::fabs(rot[i] - rotacionEscrita_[i]) > 1e-5f;
        if (rotacionAjena) {
            euler_ = RotacionEuler::aEuler(rot[0], glm::vec3(rot[1], rot[2], rot[3]));
            std::memcpy(rotacionEscrita_, rot, sizeof(rotacionEscrita_));
            eulerValido_ = true;
        }
        float euler[3] = {euler_.x, euler_.y, euler_.z};
        alEditar(Widgets::campoVector3(textoRotacion, euler, 0.5f, 0.0f, 0.0f, "%.1f°"), [&] {
            euler_ = glm::vec3(euler[0], euler[1], euler[2]);
            float angulo = 0.0f;
            glm::vec3 eje(0.0f, 0.0f, 1.0f);
            RotacionEuler::desdeEuler(euler_, angulo, eje);
            componentTransform->setRotatef(angulo, eje.x, eje.y, eje.z);
            std::memcpy(rotacionEscrita_, componentTransform->getRotatef(), sizeof(rotacionEscrita_));
        });
    }

    std::memcpy(scale, componentTransform->getScalef(), sizeof(scale));
    const Widgets::Edicion edicionEscala =
        Widgets::campoVector3(Localizacion::tr(Texto::Escala), scale, 0.01f, 0.001f, 100.0f, "%.3f");
    if (edicionEscala.cambio) componentTransform->setScalef(scale[0], scale[1], scale[2]);
    alEditar(edicionEscala, [&] { componentTransform->setScalef(scale[0], scale[1], scale[2]); });

    Widgets::casilla(Localizacion::tr(Texto::CongelarHijos), &componentTransform->childsFreeze);
    // Gizmo activo/dormido de ESTE transform: desmarcarlo apaga el gizmo del
    // objeto (o del offset del collider cuando es el transform del collider)
    // sin tener que deseleccionar.
    Widgets::casilla(Localizacion::tr(Texto::GizmoActivo), &componentTransform->gizmoHabilitado);
}
