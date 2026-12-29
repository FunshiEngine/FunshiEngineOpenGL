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
#include "Prefab.h"

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <vector>
#include <memory>

#include "GameObject.h"
#include "SimpleObject.h"
#include "Scenes/Editor/EditorController.h"
#include "ClonadorObjetos.h"
#include "Configuracion/EditorConfig.h"
#include "Herramientas/TypeUtils.h"
#include "Objetos/Componentes/Nucleo/ComponentFactory.h"
#include "Objetos/Componentes/Render/Material.h"
#include "Objetos/Componentes/Escena/Light.h"
#include "Objetos/Componentes/Render/Model.h"
#include "Objetos/Componentes/Render/Skybox.h"
#include "Objetos/Componentes/Audio/AudioSource.h"
#include "Objetos/Componentes/Interfaz/InterfaceComponent.h"
#include "Objetos/Componentes/Escena/CameraComponent.h"
#include "Objetos/Componentes/Escena/Grid.h"
#include "Objetos/Componentes/Escena/Transform.h"
#include "Objetos/Componentes/Render/Color.h"
#include "Objetos/Componentes/Scripting/Script.h"
#include "Objetos/Componentes/Colliders/EsfereCollider.h"
#include "Objetos/Componentes/Colliders/CubeCollider.h"
#include "Objetos/Componentes/Colliders/MallaCollider.h"
#include "Objetos/Componentes/RigidBody/RigidBody.h"

namespace fs = std::filesystem;

// Formato .prefab:
//   uint32_t magic = 0x42415250 ("PREB")
//   uint32_t version = 1
//   uint32_t numObjetos
//   por cada objeto:
//     uint32_t numComponentes
//     por cada componente: serializacion binaria del componente (saveComponent)
//     uint32_t numHijos
//     (recursivo)

namespace {
constexpr std::uint32_t PREFAB_MAGIC = 0x42415250;
constexpr std::uint32_t PREFAB_VERSION = 3;
constexpr std::uint32_t PREFAB_MAX_PAYLOAD = 16u * 1024u * 1024u;

// Constantes para serializacion de tag y nombre extendido (coinciden con GameObject.cpp)
constexpr std::uint32_t TAG_MAGIC = 0x31474154;
constexpr std::uint32_t TAG_VERSION = 1;
constexpr std::size_t TAG_MAX_LENGTH = 1024;
constexpr std::uint32_t NAME_MAGIC = 0x314D414Eu; // "NAM1"
constexpr std::uint32_t NAME_VERSION = 1u;

struct GameObjectProps {
    bool state = true;
    int id = 0;
    int tam = 1;
    char inputName[GameObject::kMaxNombre] = "";
    std::string tag = "Untagged";
};

void escribirGameObjectProps(GameObject* obj, std::ofstream& out) {
    // state (bool)
    bool state = obj->getState();
    out.write(reinterpret_cast<const char*>(&state), sizeof(state));
    // id (int)
    int id = obj->getId();
    out.write(reinterpret_cast<const char*>(&id), sizeof(id));
    // tam (int)
    int tam = obj->getTam();
    out.write(reinterpret_cast<const char*>(&tam), sizeof(tam));
    // slot legacy de 25 bytes
    const std::string nombreCompleto(obj->getName());
    char nombreLegacy[GameObject::kLargoNombreLegacy] = {};
    const std::size_t nLegacy =
        std::min(nombreCompleto.size(), GameObject::kLargoNombreLegacy - 1);
    if (nLegacy > 0) std::memcpy(nombreLegacy, nombreCompleto.data(), nLegacy);
    nombreLegacy[nLegacy] = '\0';
    out.write(nombreLegacy, sizeof(nombreLegacy));
    // tag (magic, version, length, data)
    const std::string& tag = obj->getTag();
    std::uint32_t length = static_cast<std::uint32_t>(tag.size());
    out.write(reinterpret_cast<const char*>(&TAG_MAGIC), sizeof(TAG_MAGIC));
    out.write(reinterpret_cast<const char*>(&TAG_VERSION), sizeof(TAG_VERSION));
    out.write(reinterpret_cast<const char*>(&length), sizeof(length));
    if (length > 0) {
        out.write(tag.data(), static_cast<std::streamsize>(length));
    }
    // bloque NAM1 en PREFAB_VERSION >= 3
    const std::uint32_t nombreLen = static_cast<std::uint32_t>(
        std::min(nombreCompleto.size(), GameObject::kMaxNombre - 1));
    out.write(reinterpret_cast<const char*>(&NAME_MAGIC), sizeof(NAME_MAGIC));
    out.write(reinterpret_cast<const char*>(&NAME_VERSION), sizeof(NAME_VERSION));
    out.write(reinterpret_cast<const char*>(&nombreLen), sizeof(nombreLen));
    if (nombreLen > 0) {
        out.write(nombreCompleto.data(), static_cast<std::streamsize>(nombreLen));
    }
}

GameObjectProps leerGameObjectProps(std::ifstream& in, std::uint32_t versionPrefab) {
    GameObjectProps props;
    in.read(reinterpret_cast<char*>(&props.state), sizeof(props.state));
    in.read(reinterpret_cast<char*>(&props.id), sizeof(props.id));
    in.read(reinterpret_cast<char*>(&props.tam), sizeof(props.tam));
    char nombreLegacy[GameObject::kLargoNombreLegacy] = {};
    in.read(nombreLegacy, sizeof(nombreLegacy));
    std::memset(props.inputName, 0, sizeof(props.inputName));
    std::memcpy(props.inputName, nombreLegacy, GameObject::kLargoNombreLegacy - 1);
    props.inputName[GameObject::kLargoNombreLegacy - 1] = '\0';
    // tag
    std::uint32_t magic = 0, version = 0, length = 0;
    in.read(reinterpret_cast<char*>(&magic), sizeof(magic));
    in.read(reinterpret_cast<char*>(&version), sizeof(version));
    in.read(reinterpret_cast<char*>(&length), sizeof(length));
    if (in && magic == TAG_MAGIC && version == TAG_VERSION && length > 0 && length <= TAG_MAX_LENGTH) {
        props.tag.resize(length);
        in.read(props.tag.data(), static_cast<std::streamsize>(length));
    } else {
        props.tag = "Untagged";
        if (magic != TAG_MAGIC || version != TAG_VERSION) {
            in.seekg(-static_cast<std::streamoff>(sizeof(magic) + sizeof(version) + sizeof(length)), std::ios::cur);
        }
    }
    if (versionPrefab >= 3u) {
        std::uint32_t nMagic = 0, nVer = 0, nLen = 0;
        in.read(reinterpret_cast<char*>(&nMagic), sizeof(nMagic));
        in.read(reinterpret_cast<char*>(&nVer), sizeof(nVer));
        in.read(reinterpret_cast<char*>(&nLen), sizeof(nLen));
        if (in && nMagic == NAME_MAGIC && nVer == NAME_VERSION &&
            nLen < GameObject::kMaxNombre) {
            std::memset(props.inputName, 0, sizeof(props.inputName));
            if (nLen > 0) {
                in.read(props.inputName, static_cast<std::streamsize>(nLen));
                props.inputName[nLen] = '\0';
            }
        }
    }
    return props;
}

// Obtiene el nombre de tipo demangleado del componente (consistente con ComponentFactory y serialización de escena)
namespace {
std::string obtenerNombreComponente(const Component* comp) {
    // Nombre simple y portable: sin namespace y sin el prefijo de class-key
    // que MSVC deja en typeid().name() ("class Transform"). El nombre con el
    // que se persiste un componente tiene que ser el mismo en Windows y en
    // Linux, porque es la clave con la que el catalogo lo reconoce al leer.
    return nombreSimpleTipo(typeid(*comp));
}
} // namespace

void escribirArbol(GameObject* obj, std::ofstream& out) {
    // Propiedades del GameObject (state, id, tam, inputName, tag)
    escribirGameObjectProps(obj, out);

    // Componentes
    std::uint32_t numComp = 0;
    if (obj->getComponents() && !obj->getComponents()->isEmpty()) {
        for (auto* n = obj->getComponents()->first(); n;
             n = (n != obj->getComponents()->last()) ? obj->getComponents()->next(n) : nullptr) {
            if (n->getElement()) ++numComp;
        }
    }
    out.write(reinterpret_cast<const char*>(&numComp), sizeof(numComp));
    if (numComp > 0) {
        for (auto* n = obj->getComponents()->first(); n;
             n = (n != obj->getComponents()->last()) ? obj->getComponents()->next(n) : nullptr) {
            if (Component* c = n->getElement()) {
                // Escribir nombre de tipo (length + string) antes de sus datos
                // Formato consistente con GameObject::serializeEntityComponents
                std::string typeName = obtenerNombreComponente(c);
                std::uint32_t length = static_cast<std::uint32_t>(typeName.size());
                out.write(reinterpret_cast<const char*>(&length), sizeof(length));
                out.write(typeName.c_str(), length);
                const std::streampos posTam = out.tellp();
                const std::uint32_t tamPlaceholder = 0u;
                out.write(reinterpret_cast<const char*>(&tamPlaceholder),
                          sizeof(tamPlaceholder));
                const std::streampos posInicio = out.tellp();
                c->saveComponent(&out);
                const std::streampos posFin = out.tellp();
                if (posTam != std::streampos(-1) &&
                    posInicio != std::streampos(-1) && posFin >= posInicio) {
                    const std::uint32_t tam =
                        static_cast<std::uint32_t>(posFin - posInicio);
                    out.seekp(posTam);
                    out.write(reinterpret_cast<const char*>(&tam), sizeof(tam));
                    out.seekp(posFin);
                }
            }
        }
    }
    // Hijos
    std::uint32_t numHijos = 0;
    for (Entity* hijo : obj->getChildEntities()) {
        if (dynamic_cast<GameObject*>(hijo)) ++numHijos;
    }
    out.write(reinterpret_cast<const char*>(&numHijos), sizeof(numHijos));
    for (Entity* hijo : obj->getChildEntities()) {
        if (GameObject* go = dynamic_cast<GameObject*>(hijo)) {
            escribirArbol(go, out);
        }
    }
}

bool leerArbolDiferido(
    std::ifstream& in, GameObject* padre, std::uint32_t versionPrefab,
    AssetManager* assets,
    std::vector<std::pair<std::unique_ptr<GameObject>, GameObject*>>& salida) {
    // Leer propiedades del GameObject (state, id, tam, inputName, tag, NAM1)
    GameObjectProps props = leerGameObjectProps(in, versionPrefab);
    if (!in) return false;

    // Leer numero de componentes
    std::uint32_t numComp = 0;
    in.read(reinterpret_cast<char*>(&numComp), sizeof(numComp));
    if (!in) return false;

    // Crear el objeto base sin insertarlo todavia en SceneRegistry
    auto obj = std::make_unique<SimpleObject>();
    GameObject* crudo = obj.get();

    // Aplicar propiedades del GameObject
    crudo->setState(props.state);
    // No preservar el ID original: al instanciar un prefab, el SceneRegistry
    // asigna un ID nuevo unico. El ID guardado es solo para referencia.
    crudo->setId(0);
    crudo->setTam(props.tam);
    std::snprintf(crudo->inputName, sizeof(crudo->inputName), "%s", props.inputName);
    crudo->setTag(props.tag);

    // Leer componentes
    for (std::uint32_t i = 0; i < numComp; ++i) {
        std::uint32_t length = 0;
        in.read(reinterpret_cast<char*>(&length), sizeof(length));
        if (!in || length == 0 || length > 256) {
            return false;
        }
        std::string typeName(length, '\0');
        in.read(&typeName[0], static_cast<std::streamsize>(length));
        if (!in) return false;

        const std::string tipoSimple = nombreSimpleTipo(typeName);
        std::uint32_t payloadLen = 0u;
        std::streampos posInicio(-1);
        if (versionPrefab >= 2u) {
            in.read(reinterpret_cast<char*>(&payloadLen), sizeof(payloadLen));
            if (!in || payloadLen > PREFAB_MAX_PAYLOAD) return false;
            posInicio = in.tellg();
        }

        if (tipoSimple == "Transform") {
            if (Transform* t = crudo->getComponent<Transform>()) {
                t->loadComponent(&in);
                if (in) t->onLoaded(*crudo);
            }
        } else {
            std::unique_ptr<Component> comp =
                ComponentFactory::create(tipoSimple, *crudo);
            if (comp) {
                if (Model* m = dynamic_cast<Model*>(comp.get()); m && assets) {
                    m->setAssetManager(assets);
                }
                comp->loadComponent(&in);
                if (in) comp->onLoaded(*crudo);
                crudo->addComponent(std::move(comp));
            } else if (versionPrefab < 2u) {
                return false;
            }
        }
        if (versionPrefab >= 2u && posInicio != std::streampos(-1)) {
            in.clear();
            in.seekg(posInicio + static_cast<std::streamoff>(payloadLen));
        }
    }

    salida.emplace_back(std::move(obj), padre);

    // Leer hijos recursivamente (padre = crudo, en preorden)
    std::uint32_t numHijos = 0;
    in.read(reinterpret_cast<char*>(&numHijos), sizeof(numHijos));
    for (std::uint32_t i = 0; i < numHijos; ++i) {
        leerArbolDiferido(in, crudo, versionPrefab, assets, salida);
    }
    return true;
}
} // namespace

Prefab::Prefab(const std::string& nombre)
    : nombre_(nombre), rutaArchivo_(rutaParaNombre(nombre)) {}

std::unique_ptr<Prefab> Prefab::desdeArchivo(const std::string& ruta) {
    auto prefab = std::make_unique<Prefab>(fs::path(ruta).stem().string());
    prefab->rutaArchivo_ = ruta;
    return prefab;
}

std::string Prefab::rutaParaNombre(const std::string& nombre) const {
    fs::path base = EditorConfig::raizAssetsFijada();
    fs::path dir = base / "Prefabs";
    fs::create_directories(dir);
    return (dir / (nombre + ".prefab")).string();
}

bool Prefab::guardarDesdeObjeto(GameObject* raiz, EditorController* editor) {
    (void)editor; // no usado en esta versión simple
    std::ofstream out(rutaArchivo_, std::ios::binary);
    if (!out) return false;
    
    out.write(reinterpret_cast<const char*>(&PREFAB_MAGIC), sizeof(PREFAB_MAGIC));
    out.write(reinterpret_cast<const char*>(&PREFAB_VERSION), sizeof(PREFAB_VERSION));
    
    escribirArbol(raiz, out);
    return static_cast<bool>(out);
}

std::vector<std::pair<std::unique_ptr<GameObject>, GameObject*>>
Prefab::deserializarNodos(GameObject* padre, AssetManager* assets) const {
    std::vector<std::pair<std::unique_ptr<GameObject>, GameObject*>> salida;
    if (!existeArchivo()) return salida;

    std::ifstream in(rutaArchivo_, std::ios::binary);
    if (!in) return salida;

    std::uint32_t magic = 0, version = 0;
    in.read(reinterpret_cast<char*>(&magic), sizeof(magic));
    in.read(reinterpret_cast<char*>(&version), sizeof(version));
    if (magic != PREFAB_MAGIC || version < 1u || version > PREFAB_VERSION)
        return salida;

    if (!leerArbolDiferido(in, padre, version, assets, salida)) {
        salida.clear();
    }
    return salida;
}

GameObject* Prefab::instanciar(EditorController* editor, GameObject* padre) {
    if (!editor) return nullptr;
    auto nodos = deserializarNodos(padre, editor->getAssetManager());
    if (nodos.empty()) return nullptr;

    GameObject* raiz = nullptr;
    for (auto& nodo : nodos) {
        GameObject* insertado =
            editor->createGameObject(std::move(nodo.first), nodo.second);
        if (!insertado) continue;
        if (!raiz) raiz = insertado;
        if (insertado->getComponent<RigidBody>())
            editor->refreshRigidBody(insertado);
    }
    return raiz;
}

bool Prefab::existeArchivo() const noexcept {
    return fs::exists(rutaArchivo_);
}

bool Prefab::validarArchivo(const std::string& ruta) {
    std::ifstream in(ruta, std::ios::binary);
    if (!in) return false;

    // Verificar magic number
    std::uint32_t magic = 0, version = 0;
    in.read(reinterpret_cast<char*>(&magic), sizeof(magic));
    in.read(reinterpret_cast<char*>(&version), sizeof(version));
    if (!in) return false;
    if (magic != PREFAB_MAGIC || version < 1u || version > PREFAB_VERSION)
        return false;

    // Verificar que hay al menos un objeto (numObjetos > 0)
    std::uint32_t numObjetos = 0;
    in.read(reinterpret_cast<char*>(&numObjetos), sizeof(numObjetos));
    if (!in || numObjetos == 0) return false;

    return true;
}