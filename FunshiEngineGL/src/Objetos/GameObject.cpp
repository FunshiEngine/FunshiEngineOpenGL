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
#include "GameObject.h"
#include "Componentes/Escena/CameraComponent.h"
#include "Componentes/Render/Color.h"
#include "Componentes/RigidBody/RigidBody.h"
#include "Componentes/Scripting/Script.h"
#include "TagRegistry.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <utility>

namespace {
constexpr std::uint32_t kTagMagic = 0x31474154;
constexpr std::uint32_t kTagVersion = 1;
constexpr std::size_t kTagMaxLength = 1024;
constexpr std::uint32_t kNombreMagic = 0x314D414Eu; // "NAM1"
constexpr std::uint32_t kNombreVersion = 1u;

std::size_t longitudSeguraNombre(const char* buf, std::size_t capacidad) noexcept {
    if (!buf || capacidad == 0) return 0;
    const void* fin = std::memchr(buf, '\0', capacidad);
    return fin ? static_cast<std::size_t>(static_cast<const char*>(fin) - buf)
               : capacidad - 1;
}
std::atomic<std::uint64_t> gSiguienteHandleRuntime{1u};

ObjetoHandle asignarHandleRuntime() noexcept {
    return ObjetoHandle{
        gSiguienteHandleRuntime.fetch_add(1u, std::memory_order_relaxed)};
}
}

GameObject::GameObject(Entity* origin)
    : Entity(origin), handleRuntime_(asignarHandleRuntime()) {
    TagRegistry::registrar(tag_);
}

GameObject::GameObject()
    : Entity(), handleRuntime_(asignarHandleRuntime()) {
    TagRegistry::registrar(tag_);
}



GameObject::~GameObject() = default;
















int GameObject::compareTo(GameObject* other) {

    Transform* mine =
        getComponent<Transform>();

    Transform* theirs =
        other
            ? other->getComponent<Transform>()
            : nullptr;

    if (!mine || !theirs)
        return 0;

    const float* p =
        mine->getTranslatef();

    const float* q =
        theirs->getTranslatef();

    const float a =
        p[0] * p[0] +
        p[1] * p[1] +
        p[2] * p[2];

    const float b =
        q[0] * q[0] +
        q[1] * q[1] +
        q[2] * q[2];

    return
        (a < b)
            ? -1
            : (a > b)
                ? 1
                : 0;
}


float GameObject::distanciaA(GameObject* other) {

    Transform* mine =
        getComponent<Transform>();

    Transform* theirs =
        other
            ? other->getComponent<Transform>()
            : nullptr;

    if (!mine || !theirs)
        return FLT_MAX;

    const float* p =
        mine->getTranslatef();

    const float* q =
        theirs->getTranslatef();

    const float dx =
        p[0] - q[0];

    const float dy =
        p[1] - q[1];

    const float dz =
        p[2] - q[2];

    return std::sqrt(
        dx * dx +
        dy * dy +
        dz * dz
    );
}


void GameObject::setId(int value) {
    id = value;
}


void GameObject::setState(bool value) {
    state = value;
}


void GameObject::setTam(int value) {
    tam = value;
}


void GameObject::setColor(color value) {

    if (Color* component =
            getComponent<Color>())
    {
        component->setColor(value);
    }
}


const float* GameObject::getColor(
    float*& /*arr*/,
    int /*size*/)
{
    return getComponent<Color>()->getColor();
}


Color* GameObject::getColor() {
    return getComponent<Color>();
}


int GameObject::getId() {
    return id;
}


bool GameObject::getState() {
    return state;
}

bool GameObject::estaActivoEnJerarquia() const noexcept {
    if (!state) return false;
    const Entity* padre = parentEntity;
    int profundidad = 0;
    while (padre && profundidad < 256) {
        // GameObject es la unica clase concreta derivada de Entity (que es
        // abstracta), asi que todo padre es un GameObject.
        if (!static_cast<const GameObject*>(padre)->state) return false;
        padre = padre->getParentEntity();
        ++profundidad;
    }
    return true;
}


int GameObject::getTam() {
    return tam;
}

namespace {
std::uint64_t& contadorRevisionEtiquetas() noexcept {
    static std::uint64_t rev = 1u;
    return rev;
}
}  // namespace

std::uint64_t GameObject::revisionEtiquetas() noexcept {
    return contadorRevisionEtiquetas();
}

void GameObject::setTag(std::string tag) {
    if (tag.empty()) tag = "Untagged";
    if (tag_ != tag) {
        tag_ = std::move(tag);
        ++contadorRevisionEtiquetas();
    }
    TagRegistry::registrar(tag_);
}


void GameObject::update(float deltaTime) {
    if (!estaActivoEnJerarquia()) return;

    if (RigidBody* body =
            getComponent<RigidBody>())
    {
        body->syncPhysicsToGameObject();
    }

    if (components && !components->isEmpty()) {
        Position<Component*>* position = components->first();
        while (position) {
            Component* componente = position->getElement();
            if (Script* script = dynamic_cast<Script*>(componente))
                script->actualizar(this, deltaTime);
            // Hook generico por frame (animacion y demas componentes con
            // estado): cada componente decide si hace algo.
            if (componente) componente->onUpdate(*this, deltaTime);
            position = position != components->last()
                           ? components->next(position)
                           : nullptr;
        }
    }
}




bool GameObject::setName(std::string_view nuevoNombre) {
    std::memset(inputName, 0, sizeof(inputName));
    const bool truncado = nuevoNombre.size() >= kMaxNombre;
    const std::size_t n = std::min(nuevoNombre.size(), kMaxNombre - 1);
    if (n > 0) std::memcpy(inputName, nuevoNombre.data(), n);
    inputName[n] = '\0';
    if (truncado) {
        std::cerr << "[objeto] nombre truncado a " << (kMaxNombre - 1)
                  << " bytes: '" << inputName << "'\n";
    }
    return !truncado;
}

std::uint32_t GameObject::serializeFlags() const {
    const std::size_t len = longitudSeguraNombre(inputName, kMaxNombre);
    return (len > kLargoNombreLegacy - 1) ? kObjetoFlagNombreExtendido : 0u;
}

void GameObject::serializeLocalAtributes() {

    auto* file =
        myBinario->getSalida();

    file->write(
        reinterpret_cast<const char*>(&state),
        sizeof(bool)
    );

    file->write(
        reinterpret_cast<const char*>(&id),
        sizeof(int)
    );

    file->write(
        reinterpret_cast<const char*>(&tam),
        sizeof(int)
    );

    const std::size_t nombreLen = longitudSeguraNombre(inputName, kMaxNombre);
    char nombreLegacy[kLargoNombreLegacy] = {};
    const std::size_t nLegacy = std::min(nombreLen, kLargoNombreLegacy - 1);
    if (nLegacy > 0) std::memcpy(nombreLegacy, inputName, nLegacy);
    nombreLegacy[nLegacy] = '\0';
    file->write(nombreLegacy, sizeof(nombreLegacy));

    serializeEntityComponents();

    const std::uint32_t magic = kTagMagic;
    const std::uint32_t version = kTagVersion;
    const std::uint32_t length = static_cast<std::uint32_t>(tag_.size());
    file->write(reinterpret_cast<const char*>(&magic), sizeof(magic));
    file->write(reinterpret_cast<const char*>(&version), sizeof(version));
    file->write(reinterpret_cast<const char*>(&length), sizeof(length));
    file->write(tag_.data(), static_cast<std::streamsize>(length));

    // Trailer opcional NAM1 tras TAG1 solo cuando el nombre supera los 24 bytes
    // legacy: mantiene compatibilidad binaria exacta con escenas v1/v2.
    if (nombreLen > kLargoNombreLegacy - 1) {
        const std::uint32_t nMagic = kNombreMagic;
        const std::uint32_t nVer = kNombreVersion;
        const std::uint32_t nLen = static_cast<std::uint32_t>(nombreLen);
        file->write(reinterpret_cast<const char*>(&nMagic), sizeof(nMagic));
        file->write(reinterpret_cast<const char*>(&nVer), sizeof(nVer));
        file->write(reinterpret_cast<const char*>(&nLen), sizeof(nLen));
        file->write(inputName, static_cast<std::streamsize>(nLen));
    }
}

void GameObject::deserializeLocalAtributes() {

    auto* file =
        myBinario->getEntrada();

    file->read(
        reinterpret_cast<char*>(&state),
        sizeof(bool)
    );

    file->read(
        reinterpret_cast<char*>(&id),
        sizeof(int)
    );

    file->read(
        reinterpret_cast<char*>(&tam),
        sizeof(int)
    );

    char nombreLegacy[kLargoNombreLegacy] = {};
    file->read(nombreLegacy, sizeof(nombreLegacy));
    std::memset(inputName, 0, sizeof(inputName));
    std::memcpy(inputName, nombreLegacy, kLargoNombreLegacy - 1);
    inputName[kLargoNombreLegacy - 1] = '\0';

    deserializeEntityComponents(*this);

    tag_ = "Untagged";
    if (file->peek() == std::char_traits<char>::eof()) {
        file->clear();
        return;
    }

    std::uint32_t magic = 0;
    std::uint32_t version = 0;
    std::uint32_t length = 0;
    file->read(reinterpret_cast<char*>(&magic), sizeof(magic));
    file->read(reinterpret_cast<char*>(&version), sizeof(version));
    file->read(reinterpret_cast<char*>(&length), sizeof(length));
    if (!*file || magic != kTagMagic || version != kTagVersion ||
        length == 0 || length > kTagMaxLength) {
        std::cerr << "Metadatos de tag invalidos en el objeto\n";
        file->setstate(std::ios::failbit);
        return;
    }

    std::string tag(length, '\0');
    file->read(tag.data(), static_cast<std::streamsize>(length));
    if (!*file) {
        std::cerr << "Tag truncado en el objeto\n";
        return;
    }
    setTag(std::move(tag));

    if (versionSerializacionLectura_ >= 2u) {
        if (file->peek() == std::char_traits<char>::eof()) {
            file->clear();
            return;
        }
        std::uint32_t nMagic = 0;
        std::uint32_t nVer = 0;
        std::uint32_t nLen = 0;
        file->read(reinterpret_cast<char*>(&nMagic), sizeof(nMagic));
        file->read(reinterpret_cast<char*>(&nVer), sizeof(nVer));
        file->read(reinterpret_cast<char*>(&nLen), sizeof(nLen));
        if (*file && nMagic == kNombreMagic && nVer == kNombreVersion &&
            nLen > 0 && nLen < kMaxNombre) {
            std::string nombreExt(nLen, '\0');
            file->read(nombreExt.data(), static_cast<std::streamsize>(nLen));
            if (*file) {
                setName(nombreExt);
            } else {
                file->clear();
            }
        } else {
            file->clear();
        }
    }
}














/*
 * ================================================================
 * GUARDADO DEL BINARIO DEL GAMEOBJECT
 * ================================================================
 *
 * Esta función YA NO modifica BBDDObjetos.txt.
 *
 * Su única responsabilidad es generar:
 *
 *      filename/ObjectN#.db
 *
 * La estructura de la escena y BBDDObjetos.txt es responsabilidad
 * exclusiva de SceneSerializer.
 */
bool GameObject::saveEntity(std::string filename) {

    const std::string path =
        filename +
        "/ObjectN" +
        std::to_string(getId()) +
        ".db";

    myBinario =
        std::make_unique<Binario>(path);

    if (!myBinario->ofOpenBinary())
        return false;

    serializeEntity();

    auto* out = myBinario->getOfBinariFile();
    if (out) out->flush();
    const bool ok = out != nullptr && out->good();
    myBinario->ofCloseBinary();
    return ok;
}


bool GameObject::loadEntity(std::string filename) {

    const std::string path =
        filename +
        "/ObjectN" +
        std::to_string(getId()) +
        ".db";

    myBinario =
        std::make_unique<Binario>(path);

    if (!myBinario->ifOpenBinary())
        return false;

    deserializeEntity();

    myBinario->ifCloseBinary();
    return true;
}


bool GameObject::saveEntity(std::ostream& salida) {

    myBinario =
        std::make_unique<Binario>(salida);

    if (!myBinario->ofOpenBinary())
        return false;

    serializeEntity();

    salida.flush();
    const bool ok = salida.good();
    myBinario->ofCloseBinary();
    return ok;
}


bool GameObject::loadEntity(std::istream& entrada) {

    myBinario =
        std::make_unique<Binario>(entrada);

    if (!myBinario->ifOpenBinary())
        return false;

    deserializeEntity();

    myBinario->ifCloseBinary();
    return true;
}
