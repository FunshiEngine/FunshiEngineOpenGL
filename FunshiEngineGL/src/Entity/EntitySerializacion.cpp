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
#include "EntityDetalle.h"
#include "../Objetos/Componentes/Juego2D/Animador2D.h"
#include "../Objetos/Componentes/Sombras/Sombras.h"

#include <cstdint>
#include <fstream>

void Entity::serializeGlobalAtributes() {

    serializeExternalAtributes();

    serializeLocalAtributes();
}

void Entity::serializeExternalAtributes() {
    serializeTransformOrigin();
}

void Entity::serializeTransformOrigin() {

    auto* file =
        myBinario->getOfBinariFile();

    const bool hasTransform =
        transformOrigin != nullptr;

    file->write(
        reinterpret_cast<const char*>(&hasTransform),
        sizeof(bool)
    );

    if (hasTransform) {

        const std::string typeName =
            "TransformOrigin";

        const size_t length =
            typeName.size();

        file->write(
            reinterpret_cast<const char*>(&length),
            sizeof(size_t)
        );

        file->write(
            typeName.c_str(),
            length
        );

        transformOrigin->saveComponent(file);
    }
}

void Entity::deserializeGlobalAtributes() {

    deserializeExternalAtributes();

    deserializeLocalAtributes();
}

void Entity::deserializeExternalAtributes() {
    deserializeTransformOrigin();
}

void Entity::deserializeTransformOrigin() {

    auto* file =
        myBinario->getIfBinariFile();

    bool hasTransform = false;

    file->read(
        reinterpret_cast<char*>(&hasTransform),
        sizeof(bool)
    );

    if (!hasTransform) {

        ownedTransformOrigin.reset();

        transformOrigin = nullptr;

        return;
    }

    size_t length = 0;

    file->read(
        reinterpret_cast<char*>(&length),
        sizeof(size_t)
    );

    // Misma cota de sanidad que en deserializeEntityComponents: un length
    // absurdo delata un stream corrupto o desalineado y no debe abortar el
    // proceso al construir el string.
    if (length == 0 || length > 256) {

        std::cerr
            << "Nombre de tipo invalido en el binario (len "
            << length
            << "); se descarta el TransformOrigin\n";

        ownedTransformOrigin.reset();

        transformOrigin = nullptr;

        return;
    }

    std::string typeName(
        length,
        '\0'
    );

    file->read(
        typeName.data(),
        length
    );

    if (typeName == "TransformOrigin") {

        if (!transformOrigin) {

            ownedTransformOrigin =
                std::make_unique<Transform>();

            transformOrigin =
                ownedTransformOrigin.get();
        }

        transformOrigin->loadComponent(file);

    }
    else {

        std::cerr
            << "Tipo de atributo heredado desconocido: "
            << typeName
            << '\n';
    }
}

void Entity::serializeEntityComponents() {

    auto* file =
        myBinario->getOfBinariFile();

    const size_t count =
        components->tam();

    file->write(
        reinterpret_cast<const char*>(&count),
        sizeof(size_t)
    );

    if (components->isEmpty())
        return;

    // PropiedadesEscena va siempre al final: un motor que no lo conoce no
    // puede saltar sus bytes, y asi lee todos los componentes anteriores.
    auto escribirComponente = [file](Component* component) {
        const std::string typeName =
            nombreSimpleTipo(typeid(*component));

        const size_t length =
            typeName.size();

        file->write(
            reinterpret_cast<const char*>(&length),
            sizeof(size_t)
        );

        file->write(
            typeName.c_str(),
            length
        );

        component->saveComponent(file);
    };

    for (int pasada = 0; pasada < 2; ++pasada) {
        Position<Component*>* position =
            components->first();

        while (position != nullptr) {

            Component* component =
                position->getElement();

            const bool alFinal =
                nombreSimpleTipo(typeid(*component)) == "PropiedadesEscena";

            if (alFinal == (pasada == 1))
                escribirComponente(component);

            position =
                (position != components->last())
                    ? components->next(position)
                    : nullptr;
        }
    }
}

namespace {

// Las escenas guardadas con la interfaz nativa anterior (UIComponent) traen su
// bloque binario; se salta entero para que el resto del objeto siga alineado.
// Formato: marca, version, activo, z, tamano del bloque y el bloque.
void saltarInterfazNativaAnterior(std::ifstream* file) {
    constexpr std::size_t kMarca = 0x55494A31u;
    constexpr std::size_t kCota = 4u * 1024u * 1024u;
    std::size_t marca = 0;
    file->read(reinterpret_cast<char*>(&marca), sizeof(marca));
    if (!file->good() || marca != kMarca) {
        file->setstate(std::ios::failbit);
        return;
    }
    std::uint8_t version = 0, activo = 0;
    float z = 0.0f;
    std::size_t tamano = 0;
    file->read(reinterpret_cast<char*>(&version), sizeof(version));
    file->read(reinterpret_cast<char*>(&activo), sizeof(activo));
    file->read(reinterpret_cast<char*>(&z), sizeof(z));
    file->read(reinterpret_cast<char*>(&tamano), sizeof(tamano));
    if (!file->good() || tamano > kCota) {
        file->setstate(std::ios::failbit);
        return;
    }
    file->seekg(static_cast<std::streamoff>(tamano), std::ios::cur);
}

} // namespace

void Entity::deserializeEntityComponents(GameObject& owner) {

    auto* file =
        myBinario->getIfBinariFile();

    size_t count = 0;

    file->read(
        reinterpret_cast<char*>(&count),
        sizeof(size_t)
    );

    clearComponents();

    std::vector<Component*> cargados;
    cargados.reserve(count);

    for (size_t i = 0; i < count; ++i) {

        size_t length = 0;

        file->read(
            reinterpret_cast<char*>(&length),
            sizeof(size_t)
        );

        // Cota de sanidad: los nombres de tipo de los componentes son cortos.
        // Un length mayor delata un stream corrupto o desalineado y construir
        // el string con ese valor lanzaria std::length_error, abortando el
        // proceso. Se corta la lectura del objeto con un error claro.
        if (length == 0 || length > 256) {

            std::cerr
                << "Nombre de componente invalido en el binario (len "
                << length
                << "); se corta la lectura del objeto\n";

            break;
        }

        std::string typeName(
            length,
            '\0'
        );

        file->read(
            typeName.data(),
            length
        );

        std::unique_ptr<Component> component =
            ComponentFactory::create(
                typeName,
                owner
            );

        // Durante deserializacion, un componente hermano (p. ej. SpriteRenderer
        // o Light) puede venir despues en el flujo binario: instanciar igual
        // Animador2D/Sombras para no desalinear el stream; onLoaded() corre
        // despues de cargar todos los componentes.
        if (component == nullptr) {
            const std::string simple = nombreSimpleTipo(typeName);
            if (simple == "Animador2D") {
                component = std::make_unique<Animador2D>();
            } else if (simple == "Sombras") {
                component = std::make_unique<Sombras>();
            }
        }

        if (component != nullptr) {

            component->loadComponent(file);
            Component* crudo = component.get();
            addComponent(
                std::move(component)
            );
            // Si addComponent rechazo un componente duplicado (p. ej. un
            // segundo Transform en una escena vieja), no guardamos el puntero
            // liberado para la fase post-carga.
            if (components->isElement(crudo))
                cargados.push_back(crudo);

        }
        else if (typeName == "UIComponent") {

            std::cerr
                << "La interfaz nativa anterior (UIComponent) ya no existe; "
                   "se ignora. Usa un Canvas.\n";

            saltarInterfazNativaAnterior(file);

            if (!file->good())
                return;
        }
        else {

            std::cerr
                << "Tipo de componente desconocido: "
                << typeName
                << '\n';
        }
    }

    // Post-carga polimorfica DESPUES de registrar todos los componentes del
    // objeto: asi Animador2D siempre encuentra al SpriteRenderer hermano y
    // CameraComponent al Transform sin importar el orden de serializacion.
    for (Component* componente : cargados) {
        if (componente) componente->onLoaded(owner);
    }
}

void Entity::serializeEntity() {
    serializeGlobalAtributes();
}

void Entity::deserializeEntity() {
    deserializeGlobalAtributes();
}

Transform* Entity::getGlobalTransform() {
    Transform* result = getComponent<Transform>();
    if (result == nullptr) {
        return nullptr;
    }

    Transform* parentGlobal = nullptr;
    if (parentEntity) {
        parentGlobal = parentEntity->getGlobalTransform();
    } else if (transformOrigin) {
        parentGlobal = transformOrigin;
    }

    if (parentGlobal == nullptr) {
        return result;
    }

    float parentMat[16], localMat[16];
    buildMatrixFromTransform(parentGlobal, parentMat);
    buildMatrixFromTransform(result, localMat);

    glm::mat4 mParent = glm::make_mat4(parentMat);
    glm::mat4 mLocal = glm::make_mat4(localMat);
    glm::mat4 mGlobal = mParent * mLocal;

    float globalMat[16];
    const float* ptr = glm::value_ptr(mGlobal);
    for (int i = 0; i < 16; ++i) globalMat[i] = ptr[i];
    decomposeMatrixToTransform(globalMat, &globalTransformCache);

    return &globalTransformCache;
}
