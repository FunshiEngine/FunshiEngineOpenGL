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
#include "BulletPhysicsAdapter.h"

#include <algorithm>
#include <functional>
#include <map>

#include "../Objetos/Componentes/RigidBody/RigidBody.h"

BulletPhysicsAdapter::BulletPhysicsAdapter()
    : collisionConfig(new btDefaultCollisionConfiguration()),
      dispatcher(new btCollisionDispatcher(collisionConfig)),
      overlappingPairCache(new btDbvtBroadphase()),
      solver(new btSequentialImpulseConstraintSolver()),
      dynamicsWorld(new btDiscreteDynamicsWorld(dispatcher, overlappingPairCache,
                                                solver, collisionConfig)),
      groundShape(new btStaticPlaneShape(btVector3(0, 1, 0), 0)),
      groundMotionState(new btDefaultMotionState(
          btTransform(btQuaternion(0, 0, 0, 1), btVector3(0, -1, 0)))),
      groundRigidBody(nullptr) {
    dynamicsWorld->setGravity(btVector3(0, kGravedadPorDefectoY, 0));
    btRigidBody::btRigidBodyConstructionInfo info(
        0, groundMotionState, groundShape, btVector3(0, 0, 0));
    groundRigidBody = new btRigidBody(info);
    dynamicsWorld->addRigidBody(groundRigidBody);
}

BulletPhysicsAdapter::~BulletPhysicsAdapter() {
    if (dynamicsWorld && groundRigidBody)
        dynamicsWorld->removeRigidBody(groundRigidBody);
    delete groundRigidBody;
    delete groundMotionState;
    delete groundShape;
    delete dynamicsWorld;
    delete solver;
    delete overlappingPairCache;
    delete dispatcher;
    delete collisionConfig;
}

void BulletPhysicsAdapter::sincronizarCuerpoEnMundo(RigidBody* body) {
    if (!dynamicsWorld || !body) return;
    btRigidBody* btBody = body->getRigidBody();
    const bool debeEstar =
        btBody != nullptr && body->getCollider() != nullptr &&
        body->estaSimulacionActiva();
    const bool estaba = enMundo_.count(body) != 0;
    if (debeEstar && !estaba) {
        dynamicsWorld->addRigidBody(btBody);
        enMundo_.insert(body);
        const btVector3 actual = dynamicsWorld->getGravity();
        body->aplicarGravedadMundo(actual.x(), actual.y(), actual.z());
        btBody->activate();
    } else if (!debeEstar && estaba) {
        if (btBody) dynamicsWorld->removeRigidBody(btBody);
        enMundo_.erase(body);
        body->actualizarEstadoSuelo(false);
        olvidarContactosDe(body->getCollider());
    }
}

void BulletPhysicsAdapter::sincronizarTodosEnMundo() {
    for (RigidBody* body : cuerpos_) sincronizarCuerpoEnMundo(body);
}

void BulletPhysicsAdapter::olvidarContactosDe(Collider* quitado) {
    if (!quitado) return;
    quitado->limpiarContactos();
    for (RigidBody* registrado : cuerpos_)
        if (registrado && registrado->getCollider())
            registrado->getCollider()->olvidarContacto(quitado);
    for (auto it = contactosAnteriores_.begin(); it != contactosAnteriores_.end();) {
        if (it->first == quitado || it->second == quitado) {
            it = contactosAnteriores_.erase(it);
        } else {
            ++it;
        }
    }
    eventosContacto_.erase(
        std::remove_if(eventosContacto_.begin(), eventosContacto_.end(),
                       [quitado](const EventoContacto& e) {
                           return e.colliderA == quitado || e.colliderB == quitado;
                       }),
        eventosContacto_.end());
}

void BulletPhysicsAdapter::stepSimulation(float deltaTime) {
    eventosContacto_.clear();
    sincronizarTodosEnMundo();
    for (RigidBody* body : cuerpos_) {
        if (!body) continue;
        body->actualizarEstadoSuelo(false);
        if (Collider* collider = body->getCollider())
            collider->limpiarContactos();
    }
    // Paso fijo de 1/60 s con hasta kMaxSubPasos subpasos por frame: la
    // simulacion avanza en tiempo real aunque el frame tarde mas de 16 ms (con
    // un solo subpaso, Bullet descartaba el resto y todo iba en camara lenta).
    dynamicsWorld->stepSimulation(deltaTime, kMaxSubPasos, kPasoFijo);

    struct DetalleContacto {
        float punto[3] = {0.0f, 0.0f, 0.0f};
        float normal[3] = {0.0f, 0.0f, 0.0f};
        float impulso = 0.0f;
        bool esSensor = false;
    };
    std::set<ParColliders> contactosActuales;
    std::map<ParColliders, DetalleContacto> detallesContacto;
    for (int i = 0; i < dispatcher->getNumManifolds(); ++i) {
        const btPersistentManifold* manifold =
            dispatcher->getManifoldByIndexInternal(i);
        const auto* objetoA =
            static_cast<const btCollisionObject*>(manifold->getBody0());
        const auto* objetoB =
            static_cast<const btCollisionObject*>(manifold->getBody1());
        for (int contacto = 0; contacto < manifold->getNumContacts(); ++contacto) {
            const btManifoldPoint& punto = manifold->getContactPoint(contacto);
            if (punto.getDistance() > 0.01f) continue;
            const btVector3 normalHaciaA = punto.m_normalWorldOnB;
            // Cada btRigidBody guarda su RigidBody en el userPointer: se
            // resuelve en O(1) en vez de recorrer todos los cuerpos por punto.
            // Solo cuentan los cuerpos registrados y activos (el suelo
            // infinito no tiene RigidBody).
            RigidBody* bodyA = cuerpoRegistrado(objetoA);
            RigidBody* bodyB = cuerpoRegistrado(objetoB);
            // Un sensor no es suelo: atraviesa lo que detecta y no debe
            // habilitar saltos al cuerpo que lo toca.
            if (bodyA && !bodyA->esSensor() && normalHaciaA.y() > 0.5f)
                bodyA->actualizarEstadoSuelo(true);
            if (bodyB && !bodyB->esSensor() && normalHaciaA.y() < -0.5f)
                bodyB->actualizarEstadoSuelo(true);
            Collider* colliderA = bodyA ? bodyA->getCollider() : nullptr;
            Collider* colliderB = bodyB ? bodyB->getCollider() : nullptr;
            if (colliderA && colliderB && colliderA != colliderB) {
                colliderA->registrarContacto(colliderB);
                colliderB->registrarContacto(colliderA);
                const ParColliders par = ordenarPar(colliderA, colliderB);
                contactosActuales.insert(par);
                DetalleContacto& det = detallesContacto[par];
                const float imp = static_cast<float>(punto.getAppliedImpulse());
                if (det.impulso == 0.0f || imp >= det.impulso) {
                    const btVector3 posMundo =
                        (punto.getPositionWorldOnA() + punto.getPositionWorldOnB()) *
                        btScalar(0.5);
                    det.punto[0] = static_cast<float>(posMundo.x());
                    det.punto[1] = static_cast<float>(posMundo.y());
                    det.punto[2] = static_cast<float>(posMundo.z());
                    const float signo = (par.first == colliderA) ? 1.0f : -1.0f;
                    det.normal[0] = static_cast<float>(normalHaciaA.x()) * signo;
                    det.normal[1] = static_cast<float>(normalHaciaA.y()) * signo;
                    det.normal[2] = static_cast<float>(normalHaciaA.z()) * signo;
                    det.impulso = imp;
                }
                det.esSensor = det.esSensor || (bodyA && bodyA->esSensor()) ||
                               (bodyB && bodyB->esSensor());
            }
        }
    }

    for (const ParColliders& par : contactosActuales) {
        EventoContacto ev;
        ev.colliderA = par.first;
        ev.colliderB = par.second;
        ev.tipo = contactosAnteriores_.count(par) ? TipoContacto::Persistencia
                                                  : TipoContacto::Inicio;
        const auto itDet = detallesContacto.find(par);
        if (itDet != detallesContacto.end()) {
            for (int k = 0; k < 3; ++k) {
                ev.punto[k] = itDet->second.punto[k];
                ev.normal[k] = itDet->second.normal[k];
            }
            ev.impulso = itDet->second.impulso;
            ev.esSensor = itDet->second.esSensor;
        }
        eventosContacto_.push_back(ev);
    }
    for (const ParColliders& par : contactosAnteriores_) {
        if (!contactosActuales.count(par)) {
            EventoContacto ev;
            ev.colliderA = par.first;
            ev.colliderB = par.second;
            ev.tipo = TipoContacto::Fin;
            eventosContacto_.push_back(ev);
        }
    }
    contactosAnteriores_ = std::move(contactosActuales);
}

void BulletPhysicsAdapter::addRigidBody(RigidBody* body) {
    if (!dynamicsWorld || !body || !body->getRigidBody()) return;
    cuerpos_.insert(body);
    sincronizarCuerpoEnMundo(body);
    if (!body->estaSimulacionActiva())
        body->getRigidBody()->forceActivationState(DISABLE_SIMULATION);
    // El cuerpo guarda su respuesta a la gravedad por separado (usar/escala):
    // al entrar al mundo se le empuja la gravedad vigente para que rija.
    const btVector3 actual = dynamicsWorld->getGravity();
    body->aplicarGravedadMundo(actual.x(), actual.y(), actual.z());
}

void BulletPhysicsAdapter::fijarGravedad(float x, float y, float z) {
    if (!dynamicsWorld) return;
    dynamicsWorld->setGravity(btVector3(x, y, z));
    for (RigidBody* body : cuerpos_) {
        if (body) body->aplicarGravedadMundo(x, y, z);
    }
}

void BulletPhysicsAdapter::gravedad(float& x, float& y, float& z) const {
    if (!dynamicsWorld) {
        x = 0.0f;
        y = kGravedadPorDefectoY;
        z = 0.0f;
        return;
    }
    const btVector3 actual = dynamicsWorld->getGravity();
    x = actual.x();
    y = actual.y();
    z = actual.z();
}

void BulletPhysicsAdapter::removeRigidBody(RigidBody* body) {
    if (!body) return;
    const bool estaba = enMundo_.erase(body) != 0;
    cuerpos_.erase(body);
    if (estaba && dynamicsWorld && body->getRigidBody())
        dynamicsWorld->removeRigidBody(body->getRigidBody());
    olvidarContactosDe(body->getCollider());
}

RigidBody* BulletPhysicsAdapter::cuerpoRegistrado(const btCollisionObject* objeto) const {
    if (!objeto) return nullptr;
    auto* body = static_cast<RigidBody*>(objeto->getUserPointer());
    if (!body || !enMundo_.count(body) || !body->estaSimulacionActiva()) return nullptr;
    return body;
}

BulletPhysicsAdapter::ParColliders BulletPhysicsAdapter::ordenarPar(
    Collider* a, Collider* b) {
    return std::less<Collider*>{}(b, a) ? ParColliders{b, a}
                                          : ParColliders{a, b};
}

std::vector<EventoContacto> BulletPhysicsAdapter::tomarEventosContacto() {
    std::vector<EventoContacto> eventos = std::move(eventosContacto_);
    eventosContacto_.clear();
    return eventos;
}

ResultadoRaycast BulletPhysicsAdapter::raycast(float ox, float oy, float oz,
                                                float dx, float dy, float dz,
                                                float alcance) {
    ResultadoRaycast resultado;
    if (!dynamicsWorld) return resultado;
    sincronizarTodosEnMundo();

    btVector3 origen(ox, oy, oz);
    btVector3 fin(ox + dx * alcance, oy + dy * alcance, oz + dz * alcance);

    btCollisionWorld::ClosestRayResultCallback callback(origen, fin);
    dynamicsWorld->rayTest(origen, fin, callback);

    if (callback.hasHit()) {
        resultado.impacto = true;
        resultado.distancia = callback.m_closestHitFraction * alcance;
        resultado.puntoX = callback.m_hitPointWorld.getX();
        resultado.puntoY = callback.m_hitPointWorld.getY();
        resultado.puntoZ = callback.m_hitPointWorld.getZ();
        resultado.normalX = callback.m_hitNormalWorld.getX();
        resultado.normalY = callback.m_hitNormalWorld.getY();
        resultado.normalZ = callback.m_hitNormalWorld.getZ();

        // El collider golpeado se recupera del objeto de colision de Bullet.
        // Cada Collider del motor envuelve un btCollisionObject; lo buscamos
        // comparando punteros de cuerpo rigid.
        if (RigidBody* body = cuerpoRegistrado(callback.m_collisionObject))
            resultado.collider = body->getCollider();
    }
    return resultado;
}

EstadisticasMundoFisico BulletPhysicsAdapter::estadisticas() const {
    EstadisticasMundoFisico e;
    if (!dynamicsWorld) return e;
    const btCollisionObjectArray& objetos = dynamicsWorld->getCollisionObjectArray();
    for (int i = 0; i < objetos.size(); ++i) {
        const btCollisionObject* o = objetos[i];
        if (!o || o->isStaticObject()) continue;
        if (o->isActive()) ++e.cuerposActivos;
        else ++e.cuerposDormidos;
    }
    if (btBroadphaseInterface* fase = dynamicsWorld->getBroadphase()) {
        if (btOverlappingPairCache* pares = fase->getOverlappingPairCache())
            e.paresFaseAncha = pares->getNumOverlappingPairs();
    }
    return e;
}
