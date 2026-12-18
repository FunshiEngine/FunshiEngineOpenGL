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
#ifndef DETECTOR_COLISIONES_SIN_CUERPO_H
#define DETECTOR_COLISIONES_SIN_CUERPO_H

// Deteccion geometrica de superposicion para colliders sin RigidBody.
// Evalua pares donde al menos uno de los objetos carece de RigidBody sin
// aplicar respuesta fisica (sin fuerzas, gravedad ni bloqueo solido),
// emitiendo eventos de inicio, persistencia y fin de contacto.

#include <memory>
#include <set>
#include <utility>
#include <vector>

#include "ContactoFisico.h"
#include "../Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h"

class GameObject;
class btCollisionWorld;
class btDefaultCollisionConfiguration;
class btCollisionDispatcher;
class btBroadphaseInterface;

class DetectorColisionesSinCuerpo {
public:
    DetectorColisionesSinCuerpo();
    ~DetectorColisionesSinCuerpo();

    DetectorColisionesSinCuerpo(const DetectorColisionesSinCuerpo&) = delete;
    DetectorColisionesSinCuerpo& operator=(const DetectorColisionesSinCuerpo&) = delete;

    // Evalua los colliders activos de la escena y devuelve los eventos de
    // contacto del frame para pares que involucran al menos un collider sin
    // RigidBody.
    std::vector<EventoContacto> detectar(ListaDE<GameObject*>* objetos);

    // Descarta el historial de contactos previos (al salir de simulacion o
    // cambiar de escena).
    void limpiar();

private:
    using ParColliders = std::pair<Collider*, Collider*>;

    std::unique_ptr<btDefaultCollisionConfiguration> config_;
    std::unique_ptr<btCollisionDispatcher> dispatcher_;
    std::unique_ptr<btBroadphaseInterface> broadphase_;
    std::unique_ptr<btCollisionWorld> mundo_;
    std::set<ParColliders> contactosAnteriores_;

    static ParColliders ordenarPar(Collider* a, Collider* b);
};

#endif  // DETECTOR_COLISIONES_SIN_CUERPO_H
