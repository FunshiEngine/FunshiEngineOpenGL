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
#include "DetectorColisionesSinCuerpo.h"

#include <btBulletCollisionCommon.h>

#include <algorithm>
#include <functional>
#include <unordered_set>

#include "../Objetos/Componentes/Colliders/Collider.h"
#include "../Objetos/Componentes/RigidBody/RigidBody.h"
#include "../Configuracion/ConfigRendimiento.h"
#include "../Objetos/GameObject.h"

namespace {

constexpr btScalar kToleranciaContacto = btScalar(0.01);

struct EntradaCollider {
    Collider* collider = nullptr;
    btCollisionShape* shape = nullptr;
    btTransform transform;
    btVector3 aabbMin;
    btVector3 aabbMax;
    bool tieneRigidBody = false;
    // Capa de colision (la del RigidBody; sin cuerpo, la 0) y con cuales choca.
    int capa = 0;
    std::uint32_t mascara = 0xFFFFFFFFu;
};

struct CallbackPar : public btCollisionWorld::ContactResultCallback {
    bool huboContacto = false;
    btVector3 punto = btVector3(0, 0, 0);
    btVector3 normal = btVector3(0, 1, 0);
    btScalar mejorDistancia = btScalar(1e30);

    btScalar addSingleResult(btManifoldPoint& cp,
                             const btCollisionObjectWrapper*, int, int,
                             const btCollisionObjectWrapper*, int,
                             int) override {
        const btScalar dist = cp.getDistance();
        if (dist <= kToleranciaContacto && dist < mejorDistancia) {
            huboContacto = true;
            mejorDistancia = dist;
            punto = (cp.getPositionWorldOnA() + cp.getPositionWorldOnB()) *
                    btScalar(0.5);
            normal = cp.m_normalWorldOnB;
        }
        return btScalar(0);
    }
};

btTransform construirTransformBullet(const Transform& globalTransform) {
    Transform copia = globalTransform;
    float* tr = copia.getTranslatef();
    float* rotAxisAngle = copia.getRotatef();
    btVector3 axis(rotAxisAngle[1], rotAxisAngle[2], rotAxisAngle[3]);
    if (axis.length2() == btScalar(0)) axis = btVector3(0, 1, 0);
    btQuaternion q;
    q.setRotation(axis.normalized(),
                  btScalar(rotAxisAngle[0]) * SIMD_RADS_PER_DEG);
    btTransform t;
    t.setIdentity();
    t.setOrigin(btVector3(tr[0], tr[1], tr[2]));
    t.setRotation(q);
    return t;
}

bool aabbSeSolapan(const btVector3& minA, const btVector3& maxA,
                   const btVector3& minB, const btVector3& maxB) {
    return (minA.x() - kToleranciaContacto <= maxB.x() &&
            maxA.x() + kToleranciaContacto >= minB.x()) &&
           (minA.y() - kToleranciaContacto <= maxB.y() &&
            maxA.y() + kToleranciaContacto >= minB.y()) &&
           (minA.z() - kToleranciaContacto <= maxB.z() &&
            maxA.z() + kToleranciaContacto >= minB.z());
}

}  // namespace

DetectorColisionesSinCuerpo::DetectorColisionesSinCuerpo()
    : config_(std::make_unique<btDefaultCollisionConfiguration>()),
      dispatcher_(std::make_unique<btCollisionDispatcher>(config_.get())),
      broadphase_(std::make_unique<btDbvtBroadphase>()),
      mundo_(std::make_unique<btCollisionWorld>(
          dispatcher_.get(), broadphase_.get(), config_.get())) {}

DetectorColisionesSinCuerpo::~DetectorColisionesSinCuerpo() = default;

DetectorColisionesSinCuerpo::ParColliders
DetectorColisionesSinCuerpo::ordenarPar(Collider* a, Collider* b) {
    return std::less<Collider*>{}(b, a) ? ParColliders{b, a}
                                        : ParColliders{a, b};
}

void DetectorColisionesSinCuerpo::limpiar() { contactosAnteriores_.clear(); }

std::vector<EventoContacto> DetectorColisionesSinCuerpo::detectar(
    ListaDE<GameObject*>* objetos) {
    std::vector<EventoContacto> eventos;
    if (!objetos || objetos->isEmpty() || !mundo_) {
        contactosAnteriores_.clear();
        return eventos;
    }

    std::vector<EntradaCollider> entradas;
    std::unordered_set<Collider*> vivos;
    bool haySinRigidBody = false;

    for (Position<GameObject*>* pos = objetos->first();
         pos && pos->getElement();
         pos = (pos != objetos->last()) ? objetos->next(pos) : nullptr) {
        GameObject* obj = pos->getElement();
        if (!obj || !obj->estaActivoEnJerarquia()) continue;
        Collider* col = obj->getComponent<Collider>();
        if (!col) continue;
        RigidBody* rb = obj->getComponent<RigidBody>();
        if (rb && !rb->estaSimulacionActiva()) continue;

        vivos.insert(col);
        if (!rb) {
            col->limpiarContactos();
            haySinRigidBody = true;
        }

        btCollisionShape* shape = col->getCollisionShape();
        if (!shape) continue;

        Transform globalT = col->getGlobalTransform();
        if (!rb) {
            float* esc = globalT.getScalef();
            shape->setLocalScaling(btVector3(esc[0], esc[1], esc[2]));
        }

        EntradaCollider entrada;
        entrada.collider = col;
        entrada.shape = shape;
        entrada.transform = construirTransformBullet(globalT);
        shape->getAabb(entrada.transform, entrada.aabbMin, entrada.aabbMax);
        entrada.tieneRigidBody = rb != nullptr;
        entrada.capa = rb ? rb->capaColision() : 0;
        entrada.mascara = ConfigRendimiento::actual().fisica.mascaraCapa(entrada.capa);
        entradas.push_back(entrada);
    }

    std::set<ParColliders> contactosActuales;
    if (haySinRigidBody && entradas.size() >= 2) {
        // Fase ancha por barrido en X: se ordenan las cajas por su minimo en X
        // y cada una solo se compara con las que empiezan antes de que ella
        // termine. Los candidatos se procesan en el orden (i, j) de la
        // escena, el mismo que daba comparar todos contra todos, asi los
        // eventos salen en el mismo orden.
        std::vector<std::size_t> porX(entradas.size());
        for (std::size_t k = 0; k < porX.size(); ++k) porX[k] = k;
        std::sort(porX.begin(), porX.end(), [&entradas](std::size_t a, std::size_t b) {
            return entradas[a].aabbMin.x() < entradas[b].aabbMin.x();
        });
        std::vector<std::pair<std::size_t, std::size_t>> candidatos;
        for (std::size_t k = 0; k < porX.size(); ++k) {
            const EntradaCollider& a = entradas[porX[k]];
            const btScalar finX = a.aabbMax.x() + btScalar(2) * kToleranciaContacto;
            for (std::size_t m = k + 1; m < porX.size(); ++m) {
                const EntradaCollider& b = entradas[porX[m]];
                if (b.aabbMin.x() > finX) break;
                // Los pares con ambos RigidBody ya los evalua BulletPhysicsAdapter.
                if (a.tieneRigidBody && b.tieneRigidBody) continue;
                // Capas que el proyecto marco como que no chocan.
                if (!((a.mascara >> b.capa) & 1u) || !((b.mascara >> a.capa) & 1u)) continue;
                if (!aabbSeSolapan(a.aabbMin, a.aabbMax, b.aabbMin, b.aabbMax)) continue;
                candidatos.emplace_back(std::min(porX[k], porX[m]), std::max(porX[k], porX[m]));
            }
        }
        std::sort(candidatos.begin(), candidatos.end());

        btCollisionObject objA;
        btCollisionObject objB;

        for (const auto& candidato : candidatos) {
            const EntradaCollider& a = entradas[candidato.first];
            {
                const EntradaCollider& b = entradas[candidato.second];

                objA.setCollisionShape(a.shape);
                objA.setWorldTransform(a.transform);
                objB.setCollisionShape(b.shape);
                objB.setWorldTransform(b.transform);

                CallbackPar cb;
                mundo_->contactPairTest(&objA, &objB, cb);
                if (!cb.huboContacto) continue;

                a.collider->registrarContacto(b.collider);
                b.collider->registrarContacto(a.collider);
                const ParColliders par = ordenarPar(a.collider, b.collider);
                contactosActuales.insert(par);

                EventoContacto ev;
                ev.colliderA = par.first;
                ev.colliderB = par.second;
                ev.tipo = contactosAnteriores_.count(par)
                              ? TipoContacto::Persistencia
                              : TipoContacto::Inicio;
                ev.punto[0] = static_cast<float>(cb.punto.x());
                ev.punto[1] = static_cast<float>(cb.punto.y());
                ev.punto[2] = static_cast<float>(cb.punto.z());
                const float signo = (par.first == a.collider) ? 1.0f : -1.0f;
                ev.normal[0] = static_cast<float>(cb.normal.x()) * signo;
                ev.normal[1] = static_cast<float>(cb.normal.y()) * signo;
                ev.normal[2] = static_cast<float>(cb.normal.z()) * signo;
                ev.impulso = 0.0f;
                ev.esSensor = true;
                eventos.push_back(ev);
            }
        }
    }

    for (const ParColliders& par : contactosAnteriores_) {
        if (!contactosActuales.count(par) && vivos.count(par.first) &&
            vivos.count(par.second)) {
            EventoContacto ev;
            ev.colliderA = par.first;
            ev.colliderB = par.second;
            ev.tipo = TipoContacto::Fin;
            ev.esSensor = true;
            eventos.push_back(ev);
        }
    }
    contactosAnteriores_ = std::move(contactosActuales);
    return eventos;
}
