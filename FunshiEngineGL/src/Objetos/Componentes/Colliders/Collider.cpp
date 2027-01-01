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
#include "Collider.h"

#include <algorithm>

#include <cmath>
#include <cstdint>
#include <cstring>
#include <btBulletDynamicsCommon.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "../../../Objetos/GameObject.h"
#include "../../../Rendering/Lineas/LineBatch.h"

namespace {
constexpr std::uint32_t kColliderMagic = 0x324C4F43;
constexpr std::uint32_t kColliderVersion = 2;

float acotarCanalColor(float v, float defecto) noexcept {
    if (!std::isfinite(v)) return defecto;
    if (v < 0.0f) return 0.0f;
    if (v > 1.0f) return 1.0f;
    return v;
}
}

void Collider::setColor(float r, float g, float b, float a) noexcept {
    color_[0] = acotarCanalColor(r, color_[0]);
    color_[1] = acotarCanalColor(g, color_[1]);
    color_[2] = acotarCanalColor(b, color_[2]);
    color_[3] = acotarCanalColor(a, color_[3]);
}

void Collider::restablecerColor() noexcept {
    colorPersonalizado_ = false;
    color_[0] = 0.0f;
    color_[1] = 1.0f;
    color_[2] = 0.0f;
    color_[3] = 1.0f;
}

void Collider::serializeComponent(std::ostream* fileNamePathContentObject) {
    // Se conserva version 1 byte-a-byte cuando no hay color personalizado
    // para mantener retrocompatibilidad total con escenas y lectores previos.
    const std::uint32_t version = colorPersonalizado_ ? 2u : 1u;
    fileNamePathContentObject->write(
        reinterpret_cast<const char*>(&kColliderMagic), sizeof(kColliderMagic));
    fileNamePathContentObject->write(
        reinterpret_cast<const char*>(&version), sizeof(version));
    fileNamePathContentObject->write(
        reinterpret_cast<const char*>(&visibleInScene), sizeof(visibleInScene));
    fileNamePathContentObject->write(reinterpret_cast<const char*>(&radio),
                                     sizeof(float));
    transformOfDadObject->saveComponent(fileNamePathContentObject);
    myTransform->saveComponent(fileNamePathContentObject);
    if (version >= 2u) {
        fileNamePathContentObject->write(
            reinterpret_cast<const char*>(&colorPersonalizado_),
            sizeof(colorPersonalizado_));
        fileNamePathContentObject->write(
            reinterpret_cast<const char*>(color_), sizeof(color_));
    }
}

void Collider::deserializeComponent(std::istream* fileNamePathContentObject) {
    restablecerColor();
    const std::streampos inicio = fileNamePathContentObject->tellg();
    std::uint32_t magic = 0;
    std::uint32_t versionLeida = 0;
    fileNamePathContentObject->read(reinterpret_cast<char*>(&magic),
                                    sizeof(magic));
    if (magic == kColliderMagic) {
        fileNamePathContentObject->read(reinterpret_cast<char*>(&versionLeida),
                                        sizeof(versionLeida));
        if (versionLeida < 1u || versionLeida > kColliderVersion) {
            fileNamePathContentObject->setstate(std::ios::failbit);
            return;
        }
        fileNamePathContentObject->read(
            reinterpret_cast<char*>(&visibleInScene), sizeof(visibleInScene));
    } else {
        fileNamePathContentObject->clear();
        fileNamePathContentObject->seekg(inicio);
        visibleInScene = false;
    }
    fileNamePathContentObject->read(reinterpret_cast<char*>(&radio),
                                    sizeof(float));
    transformOfDadObject->loadComponent(fileNamePathContentObject);
    myTransform->loadComponent(fileNamePathContentObject);
    if (versionLeida >= 2u) {
        bool personalizado = false;
        float rgba[4] = {0.0f, 1.0f, 0.0f, 1.0f};
        fileNamePathContentObject->read(
            reinterpret_cast<char*>(&personalizado), sizeof(personalizado));
        fileNamePathContentObject->read(
            reinterpret_cast<char*>(rgba), sizeof(rgba));
        if (*fileNamePathContentObject) {
            colorPersonalizado_ = personalizado;
            setColor(rgba[0], rgba[1], rgba[2], rgba[3]);
        }
    }
    // el flag de gizmo no se serializa: al cargar una escena el offset queda
    // dormido de nuevo (mismo estado por defecto que al crearlo).
    myTransform->gizmoHabilitado = false;
}

Collider::Collider(float radio, Transform* transformOfDadObject,
                   GameObject* owner)
    : radio(radio),
      transformOfDadObject(transformOfDadObject),
      myTransform(std::make_unique<Transform>()),
      owner(owner) {
    // El gizmo del offset del collider arranca DORMIDO: si estuviera activo
    // por defecto, al seleccionar un objeto con collider el gizmo editaria el
    // offset y no el transform del objeto (molesto, se activaria a cada rato).
    // El usuario lo enciende con el checkbox "Gizmo activo" del transform del
    // collider en los settings.
    myTransform->gizmoHabilitado = false;
}

Collider::~Collider() = default;

LineBatch& Collider::obtenerWireBatch() {
    if (!wireBatch_) {
        wireBatch_.reset(new LineBatch(Rendering::Backend::activeBackend()));
    }
    return *wireBatch_;
}

void Collider::setRadio(float radio) {
    if (radio > 0 && this->radio != radio) {
        this->radio = radio;
        invalidateCollisionShape();
    }
}

float Collider::getRadio() { return radio; }

namespace {

// Los 10 floats que lee buildMatrixFromTransform: posicion, rotacion y escala
// de los arreglos publicos.
void capturarTransform10(Transform* t, float out[10]) {
    const float* p = t->getTranslatef();
    const float* r = t->getRotatef();
    const float* e = t->getScalef();
    out[0] = p[0]; out[1] = p[1]; out[2] = p[2];
    out[3] = r[0]; out[4] = r[1]; out[5] = r[2]; out[6] = r[3];
    out[7] = e[0]; out[8] = e[1]; out[9] = e[2];
}

constexpr int kCaminoDueno = 1;
constexpr int kCaminoPadre = 2;

} // namespace

Transform Collider::componerConPadre(int camino, Transform* padre) const {
    float padreAhora[10];
    float localAhora[10];
    capturarTransform10(padre, padreAhora);
    capturarTransform10(myTransform.get(), localAhora);
    if (memoGlobal_.valido && memoGlobal_.camino == camino &&
        std::memcmp(padreAhora, memoGlobal_.padre, sizeof(padreAhora)) == 0 &&
        std::memcmp(localAhora, memoGlobal_.local, sizeof(localAhora)) == 0) {
        return memoGlobal_.resultado;
    }

    float parentMat[16], localMat[16], globalMat[16];
    buildMatrixFromTransform(padre, parentMat);
    buildMatrixFromTransform(myTransform.get(), localMat);

    glm::mat4 mParent = glm::make_mat4(parentMat);
    glm::mat4 mLocal = glm::make_mat4(localMat);
    glm::mat4 mGlobal = mParent * mLocal;
    const float* ptr = glm::value_ptr(mGlobal);
    for (int i = 0; i < 16; ++i) globalMat[i] = ptr[i];

    // Siempre sobre un Transform nuevo: si la matriz no es finita la
    // descomposicion se aborta y queda el valor por defecto.
    Transform resultado;
    decomposeMatrixToTransform(globalMat, &resultado);

    memoGlobal_.resultado = resultado;
    std::memcpy(memoGlobal_.padre, padreAhora, sizeof(padreAhora));
    std::memcpy(memoGlobal_.local, localAhora, sizeof(localAhora));
    memoGlobal_.camino = camino;
    memoGlobal_.valido = true;
    return resultado;
}

Transform Collider::getGlobalTransform() const {
    // Composicion real con matrices: global = owner->getGlobalTransform()
    // (incluye jerarquia, rotacion y escala de ancestros) x myTransform. El
    // global del dueno se pide siempre: mantiene su propia cache.
    if (owner) {
        Transform* ownerGlobal = owner->getGlobalTransform();
        if (ownerGlobal) return componerConPadre(kCaminoDueno, ownerGlobal);
    }

    // Fallback legacy (sin owner): MISMA composicion de matrices usando el
    // transform del padre. La version vieja sumaba posiciones a ciegas (dx =
    // myPos + dadPos); eso ignora la MAGNITUD del offset cuando el padre esta
    // rotado o escalado, y la coordenada global del collider se corre respecto
    // de donde tendria que colisionar (el objeto 'flota'). Con la matriz, la
    // rotacion y escala del padre se aplican de verdad sobre el offset local.
    if (transformOfDadObject) return componerConPadre(kCaminoPadre, transformOfDadObject);

    // Ultimo recurso: copia del local (mas que nada por seguridad).
    Transform resultado;
    const float* myPos = myTransform->getTranslatef();
    resultado.setTranslatef(myPos[0], myPos[1], myPos[2]);
    const float* myRots = myTransform->getRotatef();
    resultado.setRotatef(myRots[0], myRots[1], myRots[2], myRots[3]);
    const float* myScales = myTransform->getScalef();
    resultado.setScalef(myScales[0], myScales[1], myScales[2]);
    return resultado;
}

btCollisionShape* Collider::getCollisionShape() {
    if (!collisionShape) {
        collisionShape = createCollisionShape();
        // Respaldo defensivo: nunca devolver nullptr a RigidBody/Bullet.
        if (!collisionShape) {
            collisionShape = std::make_unique<btSphereShape>(radio);
        }
    }
    return collisionShape.get();
}

void Collider::invalidateCollisionShape() {
    collisionShape.reset();
}

bool Collider::isCollision(Collider* other) {
    if (!other) return false;

    Transform myT = this->getGlobalTransform();
    Transform otherT = other->getGlobalTransform();

    const float* myPos = myT.getTranslatef();
    const float* otherPos = otherT.getTranslatef();

    float dxmyTransform = myPos[0];
    float dymyTransform = myPos[1];
    float dzmyTransform = myPos[2];

    float dxotherTransform = otherPos[0];
    float dyotherTransform = otherPos[1];
    float dzotherTransform = otherPos[2];

    float distanciaSinProcesar =
        (dxmyTransform - dxotherTransform) *
            (dxmyTransform - dxotherTransform) +
        (dymyTransform - dyotherTransform) *
            (dymyTransform - dyotherTransform) +
        (dzmyTransform - dzotherTransform) * (dzmyTransform - dzotherTransform);
    float distancia = sqrt(distanciaSinProcesar);
    return distancia < getRadio() + other->getRadio();
}

void Collider::registrarContacto(Collider* otro) {
    if (!otro || otro == this) return;
    for (Collider* contacto : contactos_)
        if (contacto == otro) return;
    contactos_.push_back(otro);
}

void Collider::olvidarContacto(const Collider* otro) {
    contactos_.erase(std::remove(contactos_.begin(), contactos_.end(), otro),
                     contactos_.end());
}

Collider* Collider::contactoEnIndice(std::size_t indice) const {
    return indice < contactos_.size() ? contactos_[indice] : nullptr;
}
