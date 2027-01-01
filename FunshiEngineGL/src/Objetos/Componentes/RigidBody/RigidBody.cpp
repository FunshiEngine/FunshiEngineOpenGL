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
#include "RigidBodyDetalle.h"
#include "../../../Configuracion/ConfigRendimiento.h"
#include "../../GameObject.h"
#include <algorithm>
#include <cstring>

namespace {

btTransform transformGlobalABullet(Transform& gt) {
    const float* tr = gt.getTranslatef();
    const float* rotAA = gt.getRotatef();
    btVector3 axis(rotAA[1], rotAA[2], rotAA[3]);
    if (axis.length2() < btScalar(1e-8)) axis = btVector3(0, 1, 0);
    btQuaternion q;
    q.setRotation(axis.normalized(), rotAA[0] * SIMD_RADS_PER_DEG);
    btTransform t;
    t.setIdentity();
    t.setOrigin(btVector3(tr[0], tr[1], tr[2]));
    t.setRotation(q);
    return t;
}

void recolectarCollidersHijosSinCuerpo(Entity* nodo, Collider* excluir,
                                       std::vector<Collider*>& salida) {
    if (!nodo) return;
    for (Entity* hijo : nodo->getChildEntities()) {
        if (!hijo) continue;
        if (hijo->getComponent<RigidBody>()) continue;
        if (Collider* col = hijo->getComponent<Collider>()) {
            if (col != excluir && col->getCollisionShape()) {
                salida.push_back(col);
            }
        }
        recolectarCollidersHijosSinCuerpo(hijo, excluir, salida);
    }
}

}  // namespace

RigidBody::RigidBody(Collider* collider, float mass)
    : collider(collider), mass(mass) {
    pos[0] = pos[1] = pos[2] = 0.0f;
    // rot es un cuaternion x, y, z, w: sin collider queda la identidad (antes
    // (0, 0, 1, 0), un giro de 180 grados en Z que se serializaba asi).
    rot[0] = 0.0f;
    rot[1] = 0.0f;
    rot[2] = 0.0f;
    rot[3] = 1.0f;
    createRigidBody();
}

RigidBody::~RigidBody() = default;

void RigidBody::createRigidBody() {
    // Reentrante: descarta el cuerpo/anterior antes de recrear
    rigidBody.reset();
    motionState.reset();
    compoundShape_.reset();
    subColliders_.clear();

    if (!collider) return;

    // 1. Obtener la posicion GLOBAL del collider (no la local)
    Transform globalTransform = collider->getGlobalTransform();
    const float* tr = globalTransform.getTranslatef();
    pos[0] = tr[0];
    pos[1] = tr[1];
    pos[2] = tr[2];

    // 2. Copiar la rotacion: getRotatef devuelve punteros a arrays internos
    //    del objeto: [angulo, ejeX, ejeY, ejeZ].
    const float* rotAxisAngle = globalTransform.getRotatef();
    const float anguloGrados = rotAxisAngle[0];
    btVector3 axis(rotAxisAngle[1], rotAxisAngle[2], rotAxisAngle[3]);

    // Convertir de angulo+eje a cuaternion
    if (axis.length2() == 0) {
        axis = btVector3(0, 1, 0); // eje por defecto si no hay rotacion
    }
    btQuaternion q;
    q.setRotation(axis.normalized(), anguloGrados * SIMD_RADS_PER_DEG);

    // Guardar cuaternion en rot[]
    rot[0] = q.x();
    rot[1] = q.y();
    rot[2] = q.z();
    rot[3] = q.w();

    // Shape prestada del collider (el collider es duenio y la mantiene viva)
    btCollisionShape* shapeBase = collider->getCollisionShape();
    if (!shapeBase) return;

    // Escalar la shape segun la escala global del collider (heredada del padre)
    const float* scales = globalTransform.getScalef();
    shapeBase->setLocalScaling(btVector3(scales[0], scales[1], scales[2]));

    // Configurar transform inicial del rigid body
    btTransform startTransform;
    startTransform.setIdentity();
    startTransform.setOrigin(btVector3(pos[0], pos[1], pos[2]));
    startTransform.setRotation(q);

    // Detectar hitboxes/colliders hijos sin RigidBody propio para agruparlos
    // en un btCompoundShape conservando el indice -> Collider*.
    btCollisionShape* shapeFinal = shapeBase;
    std::vector<Collider*> hijosCol;
    if (GameObject* owner = collider->getOwner()) {
        recolectarCollidersHijosSinCuerpo(owner, collider, hijosCol);
    }
    if (!hijosCol.empty()) {
        compoundShape_ = std::make_unique<btCompoundShape>(
            true, static_cast<int>(1 + hijosCol.size()));
        btTransform identidad;
        identidad.setIdentity();
        compoundShape_->addChildShape(identidad, shapeBase);
        subColliders_.push_back(collider);

        const btTransform invBase = startTransform.inverse();
        for (Collider* colHijo : hijosCol) {
            btCollisionShape* shHijo = colHijo->getCollisionShape();
            if (!shHijo) continue;
            Transform gtHijo = colHijo->getGlobalTransform();
            const float* scHijo = gtHijo.getScalef();
            shHijo->setLocalScaling(btVector3(scHijo[0], scHijo[1], scHijo[2]));
            const btTransform trHijo = invBase * transformGlobalABullet(gtHijo);
            compoundShape_->addChildShape(trHijo, shHijo);
            subColliders_.push_back(colHijo);
        }
        shapeFinal = compoundShape_.get();
    }

    // Calcular inercia (si la masa no es 0). Un collider que solo puede ser
    // estatico (el de un terreno) ignora la masa: Bullet no simula un
    // heightfield que se mueve.
    const float masaCuerpo = masaEfectiva();
    btVector3 localInertia(0, 0, 0);
    if (masaCuerpo != 0.f) shapeFinal->calculateLocalInertia(masaCuerpo, localInertia);

    // Crear motion state y rigid body
    motionState = std::make_unique<btDefaultMotionState>(startTransform);
    btRigidBody::btRigidBodyConstructionInfo rbInfo(masaCuerpo, motionState.get(),
                                                    shapeFinal, localInertia);
    rigidBody = std::make_unique<btRigidBody>(rbInfo);
    // El backend de fisica resuelve el RigidBody de cada contacto por aca.
    rigidBody->setUserPointer(this);
    if (!estaSimulacionActiva())
        rigidBody->forceActivationState(DISABLE_SIMULATION);
    aplicarPropiedades();
}

void RigidBody::actualizarSubShapesCompuestas() {
    if (!compoundShape_ || !rigidBody || !collider || subColliders_.size() <= 1) return;
    const btTransform invBase = rigidBody->getWorldTransform().inverse();
    bool cambio = false;
    for (std::size_t i = 1; i < subColliders_.size(); ++i) {
        Collider* colHijo = subColliders_[i];
        if (!colHijo || !colHijo->getCollisionShape()) continue;
        Transform gtHijo = colHijo->getGlobalTransform();
        const float* scHijo = gtHijo.getScalef();
        colHijo->getCollisionShape()->setLocalScaling(
            btVector3(scHijo[0], scHijo[1], scHijo[2]));
        const btTransform nuevoRel = invBase * transformGlobalABullet(gtHijo);
        const btTransform& actualRel =
            compoundShape_->getChildTransform(static_cast<int>(i));
        if ((nuevoRel.getOrigin() - actualRel.getOrigin()).length2() > btScalar(1e-7) ||
            std::fabs(nuevoRel.getRotation().dot(actualRel.getRotation())) < btScalar(0.99999)) {
            compoundShape_->updateChildTransform(static_cast<int>(i), nuevoRel, false);
            cambio = true;
        }
    }
    if (cambio) {
        compoundShape_->recalculateLocalAabb();
        aabbSucia_ = true;
    }
}

void RigidBody::aplicarPropiedades() {
    if (!rigidBody) return;
    rigidBody->setFriction(friccionCuerpo);
    rigidBody->setLinearFactor(btVector3(freezePos[0] ? 0.0f : 1.0f,
                                         freezePos[1] ? 0.0f : 1.0f,
                                         freezePos[2] ? 0.0f : 1.0f));
    rigidBody->setAngularFactor(btVector3(freezeRot[0] ? 0.0f : 1.0f,
                                          freezeRot[1] ? 0.0f : 1.0f,
                                          freezeRot[2] ? 0.0f : 1.0f));
    // Sensor: sin respuesta de contacto (el cuerpo se atraviesa). La
    // generacion de manifolds no depende de este flag, asi que los eventos de
    // colision se siguen reportando en el stepSimulation.
    int collisionFlags = rigidBody->getCollisionFlags();
    if (sensor)
        collisionFlags |= btCollisionObject::CF_NO_CONTACT_RESPONSE;
    else
        collisionFlags &= ~btCollisionObject::CF_NO_CONTACT_RESPONSE;
    rigidBody->setCollisionFlags(collisionFlags);
    // CCD: barre una esfera interior entre pasos para que un cuerpo rapido no
    // atraviese algo fino. Siempre: en todo movimiento; automatico: solo
    // cuando en un paso recorre mas de medio radio.
    if (ccd != CcdApagado && rigidBody->getCollisionShape()) {
        btVector3 centro;
        btScalar radio = 0;
        rigidBody->getCollisionShape()->getBoundingSphere(centro, radio);
        rigidBody->setCcdSweptSphereRadius(radio * btScalar(0.5));
        rigidBody->setCcdMotionThreshold(ccd == CcdSiempre ? btScalar(1e-7)
                                                           : radio * btScalar(0.5));
    } else {
        rigidBody->setCcdMotionThreshold(0);
        rigidBody->setCcdSweptSphereRadius(0);
    }
    // Duerme solo si el cuerpo y el proyecto (fisica.dormir) lo permiten. Un
    // cuerpo fuera de simulacion se deja como esta.
    const int estado = rigidBody->getActivationState();
    if (estado != DISABLE_SIMULATION) {
        if (!puedeDormir || !ConfigRendimiento::actual().fisica.dormir)
            rigidBody->forceActivationState(DISABLE_DEACTIVATION);
        else if (estado == DISABLE_DEACTIVATION)
            rigidBody->forceActivationState(ACTIVE_TAG);
    }
    if (!usarGravedad) {
        rigidBody->setGravity(btVector3(0.0f, 0.0f, 0.0f));
        return;
    }
    rigidBody->setGravity(btVector3(gravedadMundo[0] * escalaGrav,
                                    gravedadMundo[1] * escalaGrav,
                                    gravedadMundo[2] * escalaGrav));
}

void RigidBody::detachCollider() {
    collider = nullptr;
    createRigidBody();
}

void RigidBody::setCollider(Collider* nuevoCollider) {
    collider = nuevoCollider;
    ultimaSync_.valida = false;
    createRigidBody();
}

void RigidBody::syncPhysicsToGameObject() {
    if (!estaSimulacionActiva() || !rigidBody || !collider) return;

    Transform* dadTransform = collider->getDadTransform();
    Transform* colliderTransform = collider->getTransform();
    if (!dadTransform) {
        // Sin objeto padre: escribir directo en el collider.
        btTransform trans;
        rigidBody->getMotionState()->getWorldTransform(trans);
        const btVector3 origin = trans.getOrigin();
        colliderTransform->setTranslatef(origin.x(), origin.y(), origin.z());
        return;
    }

    // 1. Pose del cuerpo (posicion + rotacion del GLOBAL del collider).
    btTransform trans;
    rigidBody->getMotionState()->getWorldTransform(trans);

    // Nada cambio desde la ultima escritura: el resultado seria el mismo.
    btScalar matrizCuerpo[16];
    trans.getOpenGLMatrix(matrizCuerpo);
    float cuerpo[16];
    for (int i = 0; i < 16; ++i) cuerpo[i] = static_cast<float>(matrizCuerpo[i]);
    float offset[10];
    std::memcpy(offset, colliderTransform->getTranslatef(), sizeof(float) * 3);
    std::memcpy(offset + 3, colliderTransform->getRotatef(), sizeof(float) * 4);
    std::memcpy(offset + 6, colliderTransform->getScalef(), sizeof(float) * 3);
    float actual[7];
    std::memcpy(actual, dadTransform->getTranslatef(), sizeof(float) * 3);
    std::memcpy(actual + 3, dadTransform->getRotatef(), sizeof(float) * 4);
    if (ultimaSync_.valida &&
        std::memcmp(cuerpo, ultimaSync_.cuerpo, sizeof(cuerpo)) == 0 &&
        std::memcmp(offset, ultimaSync_.offset, sizeof(offset)) == 0 &&
        std::memcmp(actual, ultimaSync_.escrito, sizeof(actual)) == 0)
        return;
    ultimaSync_.valida = false;
    glm::vec3 bodyPos;
    glm::quat bodyRot;
    bulletWorldToMatrices(trans, bodyPos, bodyRot);

    // 2. Reconstruir el objeto dueño:
    //      ownerGlobal = (T(bodyPos) * R(bodyRot) * S(ownerScale)) x inv(colliderLocal)
    //    Incluir la escala del dueño en bodyWorld es esencial porque
    //    collider->getGlobalTransform() escala el offset local del collider
    //    por ownerScale (bodyPos = ownerPos + R * (ownerScale * offset)). Sin
    //    eso, cada sincronizacion sumaba +(ownerScale - 1) * offset a la posicion.
    const float* scPadre = dadTransform->getScalef();
    const float* scCol = colliderTransform->getScalef();
    const float sx = (std::fabs(scPadre[0] * scCol[0]) > 1e-5f) ? (scPadre[0] * scCol[0]) : 1.0f;
    const float sy = (std::fabs(scPadre[1] * scCol[1]) > 1e-5f) ? (scPadre[1] * scCol[1]) : 1.0f;
    const float sz = (std::fabs(scPadre[2] * scCol[2]) > 1e-5f) ? (scPadre[2] * scCol[2]) : 1.0f;
    glm::mat4 bodyWorld(1.0f);
    glm::mat3 rotMat = glm::mat3_cast(bodyRot);
    bodyWorld[0] = glm::vec4(rotMat[0] * sx, 0.0f);
    bodyWorld[1] = glm::vec4(rotMat[1] * sy, 0.0f);
    bodyWorld[2] = glm::vec4(rotMat[2] * sz, 0.0f);
    bodyWorld[3] = glm::vec4(bodyPos, 1.0f);

    float localArr[16];
    buildMatrixFromTransform(colliderTransform, localArr);
    glm::mat4 ownerGlobal = bodyWorld * glm::inverse(glm::make_mat4(localArr));

    // 3. Extrapolar la pose del padre, pero cuidando que jamás se corrompa
    //    con no-finito (un glm::inverse de matriz singular da Inf/NaN).
    const float* ptr = glm::value_ptr(ownerGlobal);
    for (int i = 0; i < 16; ++i) {
        if (!std::isfinite(ptr[i])) return; // conserva el transform anterior
    }

    // 4. Escribir SOLO posicion+rotacion al padre: la escala del objeto la
    //    controla el editor y la fisica no debe tocarla. La rotacion del
    //    collider (offset local) no se toca: quedo absorbida en los pasos 2-3.
    float ownerArr[16];
    for (int i = 0; i < 16; ++i) ownerArr[i] = ptr[i];
    Transform resultado;
    decomposeMatrixToTransform(ownerArr, &resultado);
    const float* t = resultado.getTranslatef();
    dadTransform->setTranslatef(t[0], t[1], t[2]);
    const float* r = resultado.getRotatef();
    dadTransform->setRotatef(r[0], r[1], r[2], r[3]);
    std::memcpy(ultimaSync_.cuerpo, cuerpo, sizeof(cuerpo));
    std::memcpy(ultimaSync_.offset, offset, sizeof(offset));
    std::memcpy(ultimaSync_.escrito, dadTransform->getTranslatef(), sizeof(float) * 3);
    std::memcpy(ultimaSync_.escrito + 3, dadTransform->getRotatef(), sizeof(float) * 4);
    ultimaSync_.valida = true;

    // Guardar datos en los arrays (pose global del body, como en createRigidBody)
    pos[0] = bodyPos.x;
    pos[1] = bodyPos.y;
    pos[2] = bodyPos.z;
    rot[0] = bodyRot.x;
    rot[1] = bodyRot.y;
    rot[2] = bodyRot.z;
    rot[3] = bodyRot.w;
}

void RigidBody::syncGameObjectToPhysics(bool restablecerVelocidades) {
    if (!rigidBody || !collider) return;

    // 1. Transform global actual del collider (padre + local)
    Transform globalTransform = collider->getGlobalTransform();
    const float* tr = globalTransform.getTranslatef();
    pos[0] = tr[0];
    pos[1] = tr[1];
    pos[2] = tr[2];

    // 2. Rotacion: angulo+eje -> cuaternion
    const float* rotAxisAngle = globalTransform.getRotatef();
    const float anguloGrados = rotAxisAngle[0];
    btVector3 axis(rotAxisAngle[1], rotAxisAngle[2], rotAxisAngle[3]);
    if (axis.length2() == 0) {
        axis = btVector3(0, 1, 0);
    }
    btQuaternion q;
    q.setRotation(axis.normalized(), anguloGrados * SIMD_RADS_PER_DEG);
    rot[0] = q.x();
    rot[1] = q.y();
    rot[2] = q.z();
    rot[3] = q.w();

    // 3. Aplicar escala global solo si cambio (evita ensuciar AABB ni despertar
    //    cuerpos dormidos en llamadas redundantes).
    const float* scales = globalTransform.getScalef();
    const btVector3 nuevaEscala(scales[0], scales[1], scales[2]);
    btCollisionShape* shapeObjetivo =
        compoundShape_ ? collider->getCollisionShape() : rigidBody->getCollisionShape();
    bool escalaCambio = false;
    if (shapeObjetivo) {
        const btVector3 escalaActual = shapeObjetivo->getLocalScaling();
        if ((escalaActual - nuevaEscala).length2() > btScalar(1e-10)) {
            shapeObjetivo->setLocalScaling(nuevaEscala);
            escalaCambio = true;
        }
    }

    // 4. Mover el cuerpo y su motion state solo si la pose cambio o se pide
    //    restablecer velocidades.
    btTransform startTransform;
    startTransform.setIdentity();
    startTransform.setOrigin(btVector3(pos[0], pos[1], pos[2]));
    startTransform.setRotation(q);

    const btTransform actualTransform = rigidBody->getWorldTransform();
    const bool poseCambio =
        (actualTransform.getOrigin() - startTransform.getOrigin()).length2() > btScalar(1e-10) ||
        std::fabs(actualTransform.getRotation().dot(startTransform.getRotation())) <
            btScalar(0.999999);

    if (poseCambio || escalaCambio || restablecerVelocidades) {
        rigidBody->setWorldTransform(startTransform);
        rigidBody->getMotionState()->setWorldTransform(startTransform);
        if (compoundShape_) {
            actualizarSubShapesCompuestas();
        }
        if (restablecerVelocidades) {
            rigidBody->setLinearVelocity(btVector3(0, 0, 0));
            rigidBody->setAngularVelocity(btVector3(0, 0, 0));
        }
        if (estaSimulacionActiva())
            rigidBody->activate();
        else
            rigidBody->forceActivationState(DISABLE_SIMULATION);
        aabbSucia_ = true;
    } else if (compoundShape_) {
        actualizarSubShapesCompuestas();
    }
}

bool RigidBody::fijarVelocidadHorizontal(float x, float z) {
    if (!rigidBody) return false;
    if (!estaSimulacionActiva() || !std::isfinite(x) || !std::isfinite(z))
        return true;
    const btVector3 velocidad = rigidBody->getLinearVelocity();
    rigidBody->setLinearVelocity(btVector3(x, velocidad.y(), z));
    rigidBody->activate();
    return true;
}

bool RigidBody::saltar(float velocidad) {
    if (!rigidBody || !estaSimulacionActiva() || !enSuelo ||
        !std::isfinite(velocidad))
        return false;
    btVector3 actual = rigidBody->getLinearVelocity();
    actual.setY(velocidad);
    rigidBody->setLinearVelocity(actual);
    rigidBody->activate();
    enSuelo = false;
    return true;
}

bool RigidBody::aplicarImpulso(float x, float y, float z) {
    if (!rigidBody || !estaSimulacionActiva() || masaEfectiva() <= 0.0f ||
        !std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z))
        return false;
    rigidBody->activate();
    rigidBody->applyCentralImpulse(btVector3(x, y, z));
    return true;
}

bool RigidBody::aplicarImpulsoEnPunto(float ix, float iy, float iz,
                                      float px, float py, float pz) {
    if (!rigidBody || !estaSimulacionActiva() || masaEfectiva() <= 0.0f ||
        !std::isfinite(ix) || !std::isfinite(iy) || !std::isfinite(iz) ||
        !std::isfinite(px) || !std::isfinite(py) || !std::isfinite(pz))
        return false;
    const btVector3 centro = rigidBody->getCenterOfMassPosition();
    const btVector3 relPos(px - centro.x(), py - centro.y(), pz - centro.z());
    rigidBody->activate();
    rigidBody->applyImpulse(btVector3(ix, iy, iz), relPos);
    return true;
}

bool RigidBody::aplicarTorque(float x, float y, float z) {
    if (!rigidBody || !estaSimulacionActiva() || masaEfectiva() <= 0.0f ||
        !std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z))
        return false;
    rigidBody->activate();
    rigidBody->applyTorqueImpulse(btVector3(x, y, z));
    return true;
}

bool RigidBody::fijarVelocidadLineal(float x, float y, float z) {
    if (!rigidBody || !estaSimulacionActiva() || masaEfectiva() <= 0.0f ||
        !std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z))
        return false;
    rigidBody->setLinearVelocity(btVector3(x, y, z));
    rigidBody->activate();
    return true;
}

bool RigidBody::obtenerVelocidadLineal(float* outX, float* outY,
                                       float* outZ) const {
    if (!rigidBody) return false;
    const btVector3 v = rigidBody->getLinearVelocity();
    if (outX) *outX = static_cast<float>(v.x());
    if (outY) *outY = static_cast<float>(v.y());
    if (outZ) *outZ = static_cast<float>(v.z());
    return true;
}

bool RigidBody::fijarVelocidadAngular(float x, float y, float z) {
    if (!rigidBody || !estaSimulacionActiva() || masaEfectiva() <= 0.0f ||
        !std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z))
        return false;
    rigidBody->setAngularVelocity(btVector3(x, y, z));
    rigidBody->activate();
    return true;
}

bool RigidBody::obtenerVelocidadAngular(float* outX, float* outY,
                                        float* outZ) const {
    if (!rigidBody) return false;
    const btVector3 w = rigidBody->getAngularVelocity();
    if (outX) *outX = static_cast<float>(w.x());
    if (outY) *outY = static_cast<float>(w.y());
    if (outZ) *outZ = static_cast<float>(w.z());
    return true;
}

void RigidBody::setActivo(bool nuevoEstado) {
    if (activo == nuevoEstado) return;
    activo = nuevoEstado;
    if (!rigidBody) return;
    if (estaSimulacionActiva()) {
        rigidBody->forceActivationState(ACTIVE_TAG);
        syncGameObjectToPhysics();
    } else {
        rigidBody->forceActivationState(DISABLE_SIMULATION);
        rigidBody->setLinearVelocity(btVector3(0, 0, 0));
        rigidBody->setAngularVelocity(btVector3(0, 0, 0));
    }
}

void RigidBody::setDuenoActivo(bool nuevoEstado) {
    if (duenoActivo == nuevoEstado) return;
    duenoActivo = nuevoEstado;
    if (!rigidBody) return;
    if (estaSimulacionActiva()) {
        rigidBody->forceActivationState(ACTIVE_TAG);
        syncGameObjectToPhysics();
    } else {
        rigidBody->forceActivationState(DISABLE_SIMULATION);
        rigidBody->setLinearVelocity(btVector3(0, 0, 0));
        rigidBody->setAngularVelocity(btVector3(0, 0, 0));
    }
}

float RigidBody::masaEfectiva() const {
    return (collider && collider->soloEstatico()) ? 0.0f : mass;
}

bool RigidBody::fijarMasa(float masa) {
    if (!std::isfinite(masa)) return false;
    if (masa < 0.0f) masa = 0.0f;
    mass = masa;
    if (rigidBody && collider) {
        btVector3 inercia(0, 0, 0);
        if (btCollisionShape* shape = collider->getCollisionShape()) {
            const float masaCuerpo = masaEfectiva();
            if (masaCuerpo != 0.0f) shape->calculateLocalInertia(masaCuerpo, inercia);
            rigidBody->setMassProps(masaCuerpo, inercia);
            rigidBody->updateInertiaTensor();
            int flags = rigidBody->getCollisionFlags();
            if (masaCuerpo > 0.0f)
                flags &= ~btCollisionObject::CF_STATIC_OBJECT;
            else
                flags |= btCollisionObject::CF_STATIC_OBJECT;
            rigidBody->setCollisionFlags(flags);
            if (estaSimulacionActiva()) rigidBody->activate();
        }
    }
    return true;
}

void RigidBody::fijarUsoGravedad(bool usar) {
    usarGravedad = usar;
    aplicarPropiedades();
}

bool RigidBody::fijarEscalaGravedad(float escala) {
    if (!std::isfinite(escala)) return false;
    escalaGrav = escala;
    aplicarPropiedades();
    return true;
}

bool RigidBody::fijarFriccion(float friccion) {
    if (!std::isfinite(friccion)) return false;
    friccionCuerpo = friccion < 0.0f ? 0.0f : friccion;
    aplicarPropiedades();
    return true;
}

bool RigidBody::posicionCongelada(int eje) const {
    if (eje < 0 || eje > 2) return false;
    return freezePos[eje];
}

void RigidBody::fijarFreezePosicion(bool x, bool y, bool z) {
    freezePos[0] = x;
    freezePos[1] = y;
    freezePos[2] = z;
    aplicarPropiedades();
}

bool RigidBody::rotacionCongelada(int eje) const {
    if (eje < 0 || eje > 2) return false;
    return freezeRot[eje];
}

void RigidBody::fijarFreezeRotacion(bool x, bool y, bool z) {
    freezeRot[0] = x;
    freezeRot[1] = y;
    freezeRot[2] = z;
    aplicarPropiedades();
}

void RigidBody::fijarRestricciones2D() {
    // Solo agrega las restricciones del plano: conserva los freeze que el
    // usuario haya fijado en el resto de los ejes.
    freezePos[2] = true;
    freezeRot[0] = true;
    freezeRot[1] = true;
    aplicarPropiedades();
}

void RigidBody::fijarSensor(bool esSensor) {
    sensor = esSensor;
    aplicarPropiedades();
}

namespace {
std::uint64_t& contadorCapas() {
    static std::uint64_t contador = 0;
    return contador;
}
}  // namespace

std::uint64_t RigidBody::revisionCapas() { return contadorCapas(); }

void RigidBody::fijarCapaColision(int nuevaCapa) {
    const auto acotada = static_cast<std::uint8_t>(std::clamp(nuevaCapa, 0, 31));
    if (acotada == capa) return;
    capa = acotada;
    ++contadorCapas();
}

void RigidBody::fijarModoCcd(int modo) {
    ccd = static_cast<std::uint8_t>(std::clamp(modo, 0, 2));
    aplicarPropiedades();
}

void RigidBody::fijarPuedeDormir(bool puede) {
    puedeDormir = puede;
    aplicarPropiedades();
}

void RigidBody::aplicarGravedadMundo(float x, float y, float z) {
    if (std::isfinite(x)) gravedadMundo[0] = x;
    if (std::isfinite(y)) gravedadMundo[1] = y;
    if (std::isfinite(z)) gravedadMundo[2] = z;
    aplicarPropiedades();
}
