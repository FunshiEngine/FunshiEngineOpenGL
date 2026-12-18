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

namespace {

constexpr std::uint32_t kObjetoMagicV2 = 0x32424F46u; // "FOB2"
constexpr std::uint32_t kObjetoVersionV2 = 2u;
constexpr std::uint32_t kObjetoFlagsV2 = 0u;
constexpr std::uint32_t kMaxComponentesV2 = 4096u;
constexpr std::uint32_t kMaxPayloadComponente = 16u * 1024u * 1024u;

} // namespace

void Entity::serializeGlobalAtributes() {
    auto* file = myBinario->getOfBinariFile();
    if (file && file->is_open()) {
        const std::uint32_t flags = serializeFlags();
        file->write(reinterpret_cast<const char*>(&kObjetoMagicV2),
                    sizeof(kObjetoMagicV2));
        file->write(reinterpret_cast<const char*>(&kObjetoVersionV2),
                    sizeof(kObjetoVersionV2));
        file->write(reinterpret_cast<const char*>(&flags),
                    sizeof(flags));
    }

    serializeExternalAtributes();

    serializeLocalAtributes();
}

void Entity::serializeExternalAtributes() {
    serializeTransformOrigin();
}

void Entity::serializeTransformOrigin() {
    auto* file = myBinario->getOfBinariFile();
    const std::uint8_t hasTransform = transformOrigin != nullptr ? 1u : 0u;
    file->write(reinterpret_cast<const char*>(&hasTransform),
                sizeof(hasTransform));

    if (hasTransform != 0u) {
        const std::string typeName = "TransformOrigin";
        const std::uint32_t length = static_cast<std::uint32_t>(typeName.size());
        file->write(reinterpret_cast<const char*>(&length), sizeof(length));
        file->write(typeName.c_str(), static_cast<std::streamsize>(length));

        const std::streampos posTam = file->tellp();
        const std::uint32_t tamPlaceholder = 0u;
        file->write(reinterpret_cast<const char*>(&tamPlaceholder),
                    sizeof(tamPlaceholder));
        const std::streampos posInicio = file->tellp();
        transformOrigin->saveComponent(file);
        const std::streampos posFin = file->tellp();
        if (posTam != std::streampos(-1) && posInicio != std::streampos(-1) &&
            posFin >= posInicio) {
            const std::uint32_t tam =
                static_cast<std::uint32_t>(posFin - posInicio);
            file->seekp(posTam);
            file->write(reinterpret_cast<const char*>(&tam), sizeof(tam));
            file->seekp(posFin);
        }
    }
}

void Entity::deserializeGlobalAtributes() {
    versionSerializacionLectura_ = 1u;
    flagsSerializacionLectura_ = 0u;
    auto* file = myBinario->getIfBinariFile();
    if (file && file->is_open()) {
        const std::streampos inicio = file->tellg();
        const int primero = file->peek();
        if (primero == static_cast<int>('F')) {
            std::uint32_t magic = 0u;
            std::uint32_t version = 0u;
            std::uint32_t flags = 0u;
            file->read(reinterpret_cast<char*>(&magic), sizeof(magic));
            file->read(reinterpret_cast<char*>(&version), sizeof(version));
            file->read(reinterpret_cast<char*>(&flags), sizeof(flags));
            if (*file && magic == kObjetoMagicV2 && version >= 2u) {
                versionSerializacionLectura_ = version;
                flagsSerializacionLectura_ = flags;
            } else {
                file->clear();
                file->seekg(inicio);
            }
        }
    }

    deserializeExternalAtributes();

    deserializeLocalAtributes();
}

void Entity::deserializeExternalAtributes() {
    deserializeTransformOrigin();
}

void Entity::deserializeTransformOrigin() {
    auto* file = myBinario->getIfBinariFile();

    if (versionSerializacionLectura_ >= 2u) {
        std::uint8_t hasTransform = 0u;
        file->read(reinterpret_cast<char*>(&hasTransform), sizeof(hasTransform));
        if (!*file || hasTransform == 0u) {
            ownedTransformOrigin.reset();
            transformOrigin = nullptr;
            return;
        }
        std::uint32_t length = 0u;
        file->read(reinterpret_cast<char*>(&length), sizeof(length));
        if (!*file || length == 0u || length > 256u) {
            ownedTransformOrigin.reset();
            transformOrigin = nullptr;
            return;
        }
        std::string typeName(length, '\0');
        file->read(typeName.data(), static_cast<std::streamsize>(length));
        std::uint32_t payloadLen = 0u;
        file->read(reinterpret_cast<char*>(&payloadLen), sizeof(payloadLen));
        if (!*file || payloadLen > kMaxPayloadComponente) {
            ownedTransformOrigin.reset();
            transformOrigin = nullptr;
            return;
        }
        const std::streampos posInicio = file->tellg();
        if (typeName == "TransformOrigin") {
            if (!transformOrigin) {
                ownedTransformOrigin = std::make_unique<Transform>();
                transformOrigin = ownedTransformOrigin.get();
            }
            transformOrigin->loadComponent(file);
        }
        if (posInicio != std::streampos(-1)) {
            file->clear();
            file->seekg(posInicio + static_cast<std::streamoff>(payloadLen));
        }
        return;
    }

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
    auto* file = myBinario->getOfBinariFile();

    const std::uint32_t count = static_cast<std::uint32_t>(components->tam());
    file->write(reinterpret_cast<const char*>(&count), sizeof(count));

    if (components->isEmpty()) return;

    auto escribirComponente = [file](Component* component) {
        const std::string typeName = nombreSimpleTipo(typeid(*component));
        const std::uint32_t length = static_cast<std::uint32_t>(typeName.size());
        file->write(reinterpret_cast<const char*>(&length), sizeof(length));
        file->write(typeName.c_str(), static_cast<std::streamsize>(length));

        const std::streampos posTam = file->tellp();
        const std::uint32_t tamPlaceholder = 0u;
        file->write(reinterpret_cast<const char*>(&tamPlaceholder),
                    sizeof(tamPlaceholder));
        const std::streampos posInicio = file->tellp();
        component->saveComponent(file);
        const std::streampos posFin = file->tellp();
        if (posTam != std::streampos(-1) && posInicio != std::streampos(-1) &&
            posFin >= posInicio) {
            const std::uint32_t tam =
                static_cast<std::uint32_t>(posFin - posInicio);
            file->seekp(posTam);
            file->write(reinterpret_cast<const char*>(&tam), sizeof(tam));
            file->seekp(posFin);
        }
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
    auto* file = myBinario->getIfBinariFile();

    const bool formatoV2 = versionSerializacionLectura_ >= 2u;
    size_t count = 0;
    if (formatoV2) {
        std::uint32_t count32 = 0u;
        file->read(reinterpret_cast<char*>(&count32), sizeof(count32));
        if (!*file || count32 > kMaxComponentesV2) {
            std::cerr << "Cantidad de componentes invalida en el binario v2 ("
                      << count32 << "); se corta la lectura del objeto\n";
            clearComponents();
            return;
        }
        count = static_cast<size_t>(count32);
    } else {
        file->read(reinterpret_cast<char*>(&count), sizeof(size_t));
    }

    clearComponents();

    std::vector<Component*> cargados;
    cargados.reserve(count);

    for (size_t i = 0; i < count; ++i) {
        size_t length = 0;
        if (formatoV2) {
            std::uint32_t length32 = 0u;
            file->read(reinterpret_cast<char*>(&length32), sizeof(length32));
            length = static_cast<size_t>(length32);
        } else {
            file->read(reinterpret_cast<char*>(&length), sizeof(size_t));
        }

        if (!*file || length == 0 || length > 256) {
            std::cerr << "Nombre de componente invalido en el binario (len "
                      << length << "); se corta la lectura del objeto\n";
            break;
        }

        std::string typeName(length, '\0');
        file->read(typeName.data(), static_cast<std::streamsize>(length));
        if (!*file) break;

        std::uint32_t payloadLen = 0u;
        std::streampos posInicio(-1);
        if (formatoV2) {
            file->read(reinterpret_cast<char*>(&payloadLen), sizeof(payloadLen));
            if (!*file || payloadLen > kMaxPayloadComponente) {
                std::cerr << "Tamano de payload invalido en componente '"
                          << typeName << "' (" << payloadLen
                          << "); se corta la lectura del objeto\n";
                break;
            }
            posInicio = file->tellg();
        }

        std::unique_ptr<Component> component =
            ComponentFactory::create(typeName, owner);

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
            addComponent(std::move(component));
            if (components->isElement(crudo)) cargados.push_back(crudo);
            if (formatoV2 && posInicio != std::streampos(-1)) {
                file->clear();
                file->seekg(posInicio +
                            static_cast<std::streamoff>(payloadLen));
            }
        } else if (formatoV2) {
            std::cerr << "Tipo de componente desconocido (se salta "
                      << payloadLen << " bytes): " << typeName << '\n';
            if (posInicio != std::streampos(-1)) {
                file->clear();
                file->seekg(posInicio +
                            static_cast<std::streamoff>(payloadLen));
            }
        } else if (typeName == "UIComponent") {
            std::cerr << "La interfaz nativa anterior (UIComponent) ya no "
                         "existe; se ignora. Usa un Canvas.\n";
            saltarInterfazNativaAnterior(file);
            if (!file->good()) return;
        } else {
            std::cerr << "Tipo de componente desconocido: " << typeName << '\n';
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
