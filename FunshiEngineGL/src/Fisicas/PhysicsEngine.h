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
#ifndef PHYSICSENGINE_H
#define PHYSICSENGINE_H

#include <cstdint>
#include <functional>
#include <memory>
#include <vector>

#include "ContactoFisico.h"
#include "IPhysicsBackend.h"
class RigidBody;

// Fachada del mundo fisico (patron Facade).
//
// Header liviano: no expone Bullet. El backend concreto (BulletPhysicsAdapter)
// se oculta detras de IPhysicsBackend (patron Strategy) y se inyecta por
// constructor; con nullptr se puede montar la fachada sin mundo (tests/editor).
class PhysicsEngine {
public:
    PhysicsEngine();
    explicit PhysicsEngine(std::unique_ptr<IPhysicsBackend> backend);
    ~PhysicsEngine();

    PhysicsEngine(const PhysicsEngine&) = delete;
    PhysicsEngine& operator=(const PhysicsEngine&) = delete;

    void stepSimulation(float deltaTime);
    EstadisticasMundoFisico estadisticas() const {
        return backend_ ? backend_->estadisticas() : EstadisticasMundoFisico{};
    }
    void addRigidBody(RigidBody* body);
    void removeRigidBody(RigidBody* body);
    std::vector<EventoContacto> tomarEventosContacto();
    // Deja en `salida` (reemplazando su contenido) los eventos de contacto
    // pendientes; sin backend la deja vacia.
    void tomarEventosContacto(std::vector<EventoContacto>& salida);
    void fijarGravedad(float x, float y, float z);
    void gravedad(float& x, float& y, float& z) const;
    ResultadoRaycast raycast(float ox, float oy, float oz,
                             float dx, float dy, float dz,
                             float alcance,
                             std::uint32_t mascaraCapas = 0xFFFFFFFFu);
    ResultadoRaycast raycastIgnorando(float ox, float oy, float oz,
                                      float dx, float dy, float dz,
                                      float alcance,
                                      std::uint32_t mascaraCapas,
                                      const void* ignorarObjeto);
    void fijarAvisoPasoFijo(std::function<void(float)> aviso);

private:
    std::unique_ptr<IPhysicsBackend> backend_;
};
#endif