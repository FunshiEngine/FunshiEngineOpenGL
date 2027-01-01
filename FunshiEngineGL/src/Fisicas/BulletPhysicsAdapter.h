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
#ifndef BULLET_PHYSICS_ADAPTER_H
#define BULLET_PHYSICS_ADAPTER_H

#include "IPhysicsBackend.h"
#include <btBulletDynamicsCommon.h>
#include <cstdint>
#include <set>
#include <unordered_set>
#include <vector>

// Filtro de la fase ancha: las capas del proyecto (grupo y mascara de cada
// cuerpo) y, como el filtro por defecto de Bullet, nunca dos cuerpos
// estaticos o cinematicos entre si.
struct FiltroCapasFisica : public btOverlapFilterCallback {
    bool needBroadphaseCollision(btBroadphaseProxy* a, btBroadphaseProxy* b) const override;
};

class BulletPhysicsAdapter final : public IPhysicsBackend {
private:
    btDefaultCollisionConfiguration* collisionConfig;
    btCollisionDispatcher* dispatcher;
    btBroadphaseInterface* overlappingPairCache;
    btSequentialImpulseConstraintSolver* solver;
    btDiscreteDynamicsWorld* dynamicsWorld;
    btCollisionShape* groundShape;
    btDefaultMotionState* groundMotionState;
    btRigidBody* groundRigidBody;
    std::unordered_set<RigidBody*> cuerpos_;
    // Subconjunto de cuerpos_ actualmente insertados en dynamicsWorld: un
    // RigidBody inactivo (o cuyo objeto esta desactivado) se saca del mundo
    // para que ningun collider bloquee ni dispare contactos sin RigidBody activo.
    std::unordered_set<RigidBody*> enMundo_;
    void sincronizarCuerpoEnMundo(RigidBody* body);
    void sincronizarTodosEnMundo();
    void olvidarContactosDe(Collider* quitado);
    // Paso y tope de subpasos por cuadro: los del proyecto
    // (Rendimiento.json: fisica.hz y fisica.subpasosMaximos; 60 y 8 por
    // defecto). El acumulado imita al de Bullet para saber si un cuadro pidio
    // mas subpasos que el tope.
    float tiempoAcumulado_ = 0.0f;
    bool alTopeSubpasos_ = false;
    // Reposo aplicado a los cuerpos del mundo (fisica.dormir) y si el piso
    // invisible esta en el mundo (fisica.pisoInvisible).
    bool reposoPermitido_ = true;
    bool pisoEnMundo_ = false;
    void aplicarConfiguracion();
    void aplicarReposo(RigidBody* body) const;
    // Grupo y mascara de colision de Bullet para una capa del proyecto.
    static int grupoCapa(int capa);
    static int mascaraCapa(int capa);
    // Matriz de capas y revision de capas de los cuerpos ya aplicadas.
    std::uint64_t firmaCapas_ = 0;
    FiltroCapasFisica filtroCapas_;
    // RigidBody registrado y activo de un objeto de Bullet (userPointer), o
    // nullptr (suelo, cuerpo inactivo o no registrado).
    RigidBody* cuerpoRegistrado(const btCollisionObject* objeto) const;
    using ParColliders = std::pair<Collider*, Collider*>;
    // Pares que se tocaban en el paso anterior y en el actual, ordenados.
    std::vector<ParColliders> contactosAnteriores_;
    std::vector<ParColliders> contactosActuales_;
    // Un punto de contacto del paso (se reutiliza entre cuadros).
    struct PuntoPaso {
        ParColliders par;
        float punto[3] = {0.0f, 0.0f, 0.0f};
        float normal[3] = {0.0f, 0.0f, 0.0f};
        float impulso = 0.0f;
        bool esSensor = false;
    };
    std::vector<PuntoPaso> puntosPaso_;
    std::vector<EventoContacto> eventosContacto_;

public:
    BulletPhysicsAdapter();
    ~BulletPhysicsAdapter() override;
    void stepSimulation(float deltaTime) override;
    void addRigidBody(RigidBody* body) override;
    void removeRigidBody(RigidBody* body) override;
    std::vector<EventoContacto> tomarEventosContacto() override;
    void tomarEventosContacto(std::vector<EventoContacto>& salida) override;
    void fijarGravedad(float x, float y, float z) override;
    void gravedad(float& x, float& y, float& z) const override;
    ResultadoRaycast raycast(float ox, float oy, float oz,
                             float dx, float dy, float dz,
                             float alcance,
                             std::uint32_t mascaraCapas) override;
    ResultadoRaycast raycastIgnorando(float ox, float oy, float oz,
                                      float dx, float dy, float dz,
                                      float alcance,
                                      std::uint32_t mascaraCapas,
                                      const void* ignorarObjeto) override;
    EstadisticasMundoFisico estadisticas() const override;
    void fijarAvisoPasoFijo(std::function<void(float)> aviso) override;

private:
    static ParColliders ordenarPar(Collider* a, Collider* b);
    // Bullet llama esto antes de cada subpaso interno.
    static void alEmpezarSubpaso(btDynamicsWorld* mundo, btScalar paso);
    std::function<void(float)> avisoPasoFijo_;
};

#endif
