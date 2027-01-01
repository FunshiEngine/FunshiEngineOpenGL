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

#include "../Configuracion/ConfigRendimiento.h"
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
    dynamicsWorld->getPairCache()->setOverlapFilterCallback(&filtroCapas_);
    dynamicsWorld->setInternalTickCallback(&BulletPhysicsAdapter::alEmpezarSubpaso, this,
                                           /*isPreTick=*/true);
    btRigidBody::btRigidBodyConstructionInfo info(
        0, groundMotionState, groundShape, btVector3(0, 0, 0));
    groundRigidBody = new btRigidBody(info);
    aplicarConfiguracion();
}

void BulletPhysicsAdapter::alEmpezarSubpaso(btDynamicsWorld* mundo, btScalar paso) {
    auto* self = static_cast<BulletPhysicsAdapter*>(mundo ? mundo->getWorldUserInfo() : nullptr);
    if (self && self->avisoPasoFijo_) self->avisoPasoFijo_(static_cast<float>(paso));
}

void BulletPhysicsAdapter::fijarAvisoPasoFijo(std::function<void(float)> aviso) {
    avisoPasoFijo_ = std::move(aviso);
}

void BulletPhysicsAdapter::aplicarConfiguracion() {
    if (!dynamicsWorld) return;
    const auto& fisica = ConfigRendimiento::actual().fisica;

    // Capas: si cambio la matriz del proyecto o la capa de algun cuerpo, los
    // cuerpos vuelven a entrar al mundo con su grupo y mascara (asi Bullet
    // descarta o arma los pares de nuevo).
    std::uint64_t firmaCapas = RigidBody::revisionCapas() * 1000003u;
    for (const auto& par : fisica.noChocan)
        firmaCapas = firmaCapas * 31u + static_cast<std::uint64_t>(par.first * 32 + par.second + 1);
    const bool capasCambiaron = firmaCapas != firmaCapas_;
    firmaCapas_ = firmaCapas;
    if (capasCambiaron) {
        for (RigidBody* body : enMundo_) {
            btRigidBody* btBody = body->getRigidBody();
            if (!btBody) continue;
            dynamicsWorld->removeRigidBody(btBody);
            dynamicsWorld->addRigidBody(btBody, grupoCapa(body->capaColision()),
                                        mascaraCapa(body->capaColision()));
            btBody->activate();
        }
    }

    // Piso invisible: entra o sale del mundo segun el proyecto (es de la
    // capa 0).
    if (groundRigidBody && (fisica.pisoInvisible != pisoEnMundo_ ||
                            (capasCambiaron && pisoEnMundo_))) {
        if (pisoEnMundo_) dynamicsWorld->removeRigidBody(groundRigidBody);
        if (fisica.pisoInvisible)
            dynamicsWorld->addRigidBody(groundRigidBody, grupoCapa(0), mascaraCapa(0));
        pisoEnMundo_ = fisica.pisoInvisible;
    }

    // Reposo: si cambio, se aplica a los cuerpos que ya estan en el mundo
    // (los que entren despues lo toman al entrar).
    if (fisica.dormir != reposoPermitido_) {
        reposoPermitido_ = fisica.dormir;
        for (RigidBody* body : enMundo_) aplicarReposo(body);
    }
}

bool FiltroCapasFisica::needBroadphaseCollision(btBroadphaseProxy* a,
                                                btBroadphaseProxy* b) const {
    if (!(a->m_collisionFilterGroup & b->m_collisionFilterMask) ||
        !(b->m_collisionFilterGroup & a->m_collisionFilterMask))
        return false;
    const auto* objA = static_cast<const btCollisionObject*>(a->m_clientObject);
    const auto* objB = static_cast<const btCollisionObject*>(b->m_clientObject);
    if (objA && objB && objA->isStaticOrKinematicObject() && objB->isStaticOrKinematicObject())
        return false;
    return true;
}

int BulletPhysicsAdapter::grupoCapa(int capa) {
    return static_cast<int>(1u << static_cast<unsigned>(capa & 31));
}

int BulletPhysicsAdapter::mascaraCapa(int capa) {
    return static_cast<int>(ConfigRendimiento::actual().fisica.mascaraCapa(capa & 31));
}

void BulletPhysicsAdapter::aplicarReposo(RigidBody* body) const {
    btRigidBody* btBody = body ? body->getRigidBody() : nullptr;
    if (!btBody) return;
    if (!reposoPermitido_ || !body->puedeDormirCuerpo())
        btBody->forceActivationState(DISABLE_DEACTIVATION);
    else if (btBody->getActivationState() == DISABLE_DEACTIVATION)
        btBody->forceActivationState(ACTIVE_TAG);
}

BulletPhysicsAdapter::~BulletPhysicsAdapter() {
    if (dynamicsWorld && groundRigidBody && pisoEnMundo_)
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
        dynamicsWorld->addRigidBody(btBody, grupoCapa(body->capaColision()),
                                    mascaraCapa(body->capaColision()));
        enMundo_.insert(body);
        (void)body->consumirAabbSucia();
        if (!reposoPermitido_ || !body->puedeDormirCuerpo()) aplicarReposo(body);
        const btVector3 actual = dynamicsWorld->getGravity();
        body->aplicarGravedadMundo(actual.x(), actual.y(), actual.z());
        btBody->activate();
    } else if (debeEstar && estaba) {
        if (body->esCompuesto()) {
            body->actualizarSubShapesCompuestas();
        }
        if (body->consumirAabbSucia()) {
            dynamicsWorld->updateSingleAabb(btBody);
        }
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
    contactosAnteriores_.erase(
        std::remove_if(contactosAnteriores_.begin(), contactosAnteriores_.end(),
                       [quitado](const ParColliders& par) {
                           return par.first == quitado || par.second == quitado;
                       }),
        contactosAnteriores_.end());
    eventosContacto_.erase(
        std::remove_if(eventosContacto_.begin(), eventosContacto_.end(),
                       [quitado](const EventoContacto& e) {
                           return e.colliderA == quitado || e.colliderB == quitado;
                       }),
        eventosContacto_.end());
}

void BulletPhysicsAdapter::stepSimulation(float deltaTime) {
    eventosContacto_.clear();
    aplicarConfiguracion();
    sincronizarTodosEnMundo();
    for (RigidBody* body : cuerpos_) {
        if (!body) continue;
        body->actualizarEstadoSuelo(false);
        if (Collider* collider = body->getCollider())
            collider->limpiarContactos();
    }

    // Paso fijo (1/hz del proyecto) con un tope de subpasos por cuadro: la
    // simulacion avanza en tiempo real aunque el cuadro tarde mas que un paso
    // (con un solo subpaso, Bullet descartaba el resto y todo iba en camara
    // lenta). Si un cuadro pide mas subpasos que el tope, Bullet descarta el
    // excedente: se marca para las estadisticas.
    const auto& fisica = ConfigRendimiento::actual().fisica;
    const float paso = 1.0f / static_cast<float>(std::max(1, fisica.hz));
    const int tope = std::max(1, fisica.subpasosMaximos);
    alTopeSubpasos_ = false;
    if (deltaTime > 0.0f) {
        tiempoAcumulado_ += deltaTime;
        if (tiempoAcumulado_ >= paso) {
            const int necesarios = static_cast<int>(tiempoAcumulado_ / paso);
            tiempoAcumulado_ -= static_cast<float>(necesarios) * paso;
            alTopeSubpasos_ = necesarios > tope;
        }
    }
    dynamicsWorld->stepSimulation(deltaTime, tope, paso);

    // Puntos de contacto del paso, uno por punto de cada manifold. Se
    // ordenan por par sin cambiar el orden de los puntos de un mismo par y se
    // juntan: de cada par queda el ultimo punto de mayor impulso (el criterio
    // de siempre) y es sensor si cualquiera de sus puntos lo es. Los vectores
    // son miembros: no se pide memoria en cada cuadro.
    puntosPaso_.clear();
    for (int i = 0; i < dispatcher->getNumManifolds(); ++i) {
        const btPersistentManifold* manifold =
            dispatcher->getManifoldByIndexInternal(i);
        const auto* objetoA =
            static_cast<const btCollisionObject*>(manifold->getBody0());
        const auto* objetoB =
            static_cast<const btCollisionObject*>(manifold->getBody1());
        const int cantidad = manifold->getNumContacts();
        if (cantidad == 0) continue;
        // El cuerpo de cada lado es el mismo para todos los puntos.
        RigidBody* bodyA = cuerpoRegistrado(objetoA);
        RigidBody* bodyB = cuerpoRegistrado(objetoB);
        Collider* colliderA = bodyA ? bodyA->getCollider() : nullptr;
        Collider* colliderB = bodyB ? bodyB->getCollider() : nullptr;
        for (int contacto = 0; contacto < cantidad; ++contacto) {
            const btManifoldPoint& punto = manifold->getContactPoint(contacto);
            // Solo contactos reales (no los predichos por el margen).
            if (punto.getDistance() > 0.01f) continue;
            const btVector3 normalHaciaA = punto.m_normalWorldOnB;
            // Suelo: la normal apunta hacia arriba desde el otro objeto.
            if (bodyA && !bodyA->esSensor() && normalHaciaA.y() > 0.5f)
                bodyA->actualizarEstadoSuelo(true);
            if (bodyB && !bodyB->esSensor() && normalHaciaA.y() < -0.5f)
                bodyB->actualizarEstadoSuelo(true);
            if (!colliderA || !colliderB || colliderA == colliderB) continue;
            colliderA->registrarContacto(colliderB);
            colliderB->registrarContacto(colliderA);
            PuntoPaso p;
            p.par = ordenarPar(colliderA, colliderB);
            p.impulso = static_cast<float>(punto.getAppliedImpulse());
            const btVector3 posMundo =
                (punto.getPositionWorldOnA() + punto.getPositionWorldOnB()) * btScalar(0.5);
            p.punto[0] = static_cast<float>(posMundo.x());
            p.punto[1] = static_cast<float>(posMundo.y());
            p.punto[2] = static_cast<float>(posMundo.z());
            // Normal desde la perspectiva de par.first.
            const float signo = (p.par.first == colliderA) ? 1.0f : -1.0f;
            p.normal[0] = static_cast<float>(normalHaciaA.x()) * signo;
            p.normal[1] = static_cast<float>(normalHaciaA.y()) * signo;
            p.normal[2] = static_cast<float>(normalHaciaA.z()) * signo;
            p.esSensor = (bodyA && bodyA->esSensor()) || (bodyB && bodyB->esSensor());
            puntosPaso_.push_back(p);
        }
    }
    std::stable_sort(puntosPaso_.begin(), puntosPaso_.end(),
                     [](const PuntoPaso& x, const PuntoPaso& y) { return x.par < y.par; });

    contactosActuales_.clear();
    for (std::size_t i = 0; i < puntosPaso_.size();) {
        const ParColliders par = puntosPaso_[i].par;
        EventoContacto ev;
        ev.colliderA = par.first;
        ev.colliderB = par.second;
        ev.tipo = std::binary_search(contactosAnteriores_.begin(), contactosAnteriores_.end(), par)
                      ? TipoContacto::Persistencia
                      : TipoContacto::Inicio;
        bool primero = true;
        for (; i < puntosPaso_.size() && puntosPaso_[i].par == par; ++i) {
            const PuntoPaso& p = puntosPaso_[i];
            if (primero || ev.impulso == 0.0f || p.impulso >= ev.impulso) {
                for (int k = 0; k < 3; ++k) {
                    ev.punto[k] = p.punto[k];
                    ev.normal[k] = p.normal[k];
                }
                ev.impulso = p.impulso;
            }
            ev.esSensor = ev.esSensor || p.esSensor;
            primero = false;
        }
        contactosActuales_.push_back(par);
        eventosContacto_.push_back(ev);
    }

    // Fin: pares del paso anterior que ya no se tocan (en el mismo orden).
    for (const ParColliders& par : contactosAnteriores_) {
        if (!std::binary_search(contactosActuales_.begin(), contactosActuales_.end(), par)) {
            EventoContacto ev;
            ev.colliderA = par.first;
            ev.colliderB = par.second;
            ev.tipo = TipoContacto::Fin;
            eventosContacto_.push_back(ev);
        }
    }
    contactosAnteriores_.swap(contactosActuales_);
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

void BulletPhysicsAdapter::tomarEventosContacto(std::vector<EventoContacto>& salida) {
    // Intercambio de buffers: `salida` recibe los eventos y el adaptador se
    // queda con el almacenamiento vaciado de `salida`, asi ninguno de los dos
    // pierde su capacidad entre cuadros.
    salida.clear();
    salida.swap(eventosContacto_);
}

ResultadoRaycast BulletPhysicsAdapter::raycast(float ox, float oy, float oz,
                                                float dx, float dy, float dz,
                                                float alcance,
                                                std::uint32_t mascaraCapas) {
    ResultadoRaycast resultado;
    if (!dynamicsWorld) return resultado;
    aplicarConfiguracion();
    sincronizarTodosEnMundo();

    btVector3 origen(ox, oy, oz);
    btVector3 fin(ox + dx * alcance, oy + dy * alcance, oz + dz * alcance);

    struct ClosestSubShapeCallback : btCollisionWorld::ClosestRayResultCallback {
        int subShapeIdx = -1;
        ClosestSubShapeCallback(const btVector3& from, const btVector3& to)
            : ClosestRayResultCallback(from, to) {}
        btScalar addSingleResult(btCollisionWorld::LocalRayResult& rayResult,
                                 bool normalInWorldSpace) override {
            if (rayResult.m_localShapeInfo) {
                subShapeIdx = (rayResult.m_localShapeInfo->m_shapePart >= 0)
                                  ? rayResult.m_localShapeInfo->m_shapePart
                                  : rayResult.m_localShapeInfo->m_triangleIndex;
            } else {
                subShapeIdx = -1;
            }
            return ClosestRayResultCallback::addSingleResult(rayResult,
                                                             normalInWorldSpace);
        }
    };

    ClosestSubShapeCallback callback(origen, fin);
    // El rayo pertenece a todas las capas (cualquier cuerpo lo acepta) y
    // solo toca las de la mascara.
    callback.m_collisionFilterGroup = static_cast<int>(0xFFFFFFFFu);
    callback.m_collisionFilterMask = static_cast<int>(mascaraCapas);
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

        // El collider golpeado se recupera del objeto de colision de Bullet;
        // si el cuerpo es compuesto (hitboxes hijas), devuelve el sub-collider exacto.
        if (RigidBody* body = cuerpoRegistrado(callback.m_collisionObject))
            resultado.collider = body->colliderDeSubShape(callback.subShapeIdx);
    }
    return resultado;
}

ResultadoRaycast BulletPhysicsAdapter::raycastIgnorando(
    float ox, float oy, float oz, float dx, float dy, float dz, float alcance,
    std::uint32_t mascaraCapas, const void* ignorarObjeto) {
    if (!ignorarObjeto) {
        return raycast(ox, oy, oz, dx, dy, dz, alcance, mascaraCapas);
    }
    ResultadoRaycast resultado;
    if (!dynamicsWorld) return resultado;
    aplicarConfiguracion();
    sincronizarTodosEnMundo();

    btVector3 origen(ox, oy, oz);
    btVector3 fin(ox + dx * alcance, oy + dy * alcance, oz + dz * alcance);

    struct AllHitsSubShapeCallback : btCollisionWorld::AllHitsRayResultCallback {
        std::vector<int> subShapeIndices;
        AllHitsSubShapeCallback(const btVector3& from, const btVector3& to)
            : AllHitsRayResultCallback(from, to) {}
        btScalar addSingleResult(btCollisionWorld::LocalRayResult& rayResult,
                                 bool normalInWorldSpace) override {
            int idx = -1;
            if (rayResult.m_localShapeInfo) {
                idx = (rayResult.m_localShapeInfo->m_shapePart >= 0)
                          ? rayResult.m_localShapeInfo->m_shapePart
                          : rayResult.m_localShapeInfo->m_triangleIndex;
            }
            subShapeIndices.push_back(idx);
            return AllHitsRayResultCallback::addSingleResult(rayResult,
                                                             normalInWorldSpace);
        }
    };

    AllHitsSubShapeCallback callback(origen, fin);
    callback.m_collisionFilterGroup = static_cast<int>(0xFFFFFFFFu);
    callback.m_collisionFilterMask = static_cast<int>(mascaraCapas);
    dynamicsWorld->rayTest(origen, fin, callback);

    if (!callback.hasHit()) return resultado;

    btScalar mejorFraccion = btScalar(2.0);
    int mejorIndice = -1;
    Collider* mejorCollider = nullptr;
    for (int i = 0; i < callback.m_collisionObjects.size(); ++i) {
        const btCollisionObject* obj = callback.m_collisionObjects[i];
        RigidBody* body = cuerpoRegistrado(obj);
        const int subIdx =
            (static_cast<std::size_t>(i) < callback.subShapeIndices.size())
                ? callback.subShapeIndices[static_cast<std::size_t>(i)]
                : -1;
        Collider* col = body ? body->colliderDeSubShape(subIdx) : nullptr;
        Collider* colRaiz = body ? body->getCollider() : nullptr;
        if ((col && static_cast<const void*>(col->getOwner()) == ignorarObjeto) ||
            (colRaiz && static_cast<const void*>(colRaiz->getOwner()) == ignorarObjeto)) {
            continue;
        }
        const btScalar f = callback.m_hitFractions[i];
        if (f < mejorFraccion) {
            mejorFraccion = f;
            mejorIndice = i;
            mejorCollider = col;
        }
    }

    if (mejorIndice >= 0) {
        resultado.impacto = true;
        resultado.distancia = static_cast<float>(mejorFraccion) * alcance;
        resultado.puntoX = callback.m_hitPointWorld[mejorIndice].getX();
        resultado.puntoY = callback.m_hitPointWorld[mejorIndice].getY();
        resultado.puntoZ = callback.m_hitPointWorld[mejorIndice].getZ();
        resultado.normalX = callback.m_hitNormalWorld[mejorIndice].getX();
        resultado.normalY = callback.m_hitNormalWorld[mejorIndice].getY();
        resultado.normalZ = callback.m_hitNormalWorld[mejorIndice].getZ();
        resultado.collider = mejorCollider;
    }
    return resultado;
}

EstadisticasMundoFisico BulletPhysicsAdapter::estadisticas() const {
    EstadisticasMundoFisico e;
    if (!dynamicsWorld) return e;
    e.alTopeSubpasos = alTopeSubpasos_;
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
