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
#include "SceneRegistryDetalle.h"

SceneRegistry::SceneRegistry() { createDefaultRoot(); }

SceneRegistry::~SceneRegistry() {
    gameObjects.clear();
    while (!entitys.isEmpty()) entitys.deleteRoot();
    vaciarIndices();
    ownedGameObjects.clear();
}

void SceneRegistry::vaciarIndices() {
    // Los objetos que dejan de estar registrados ya no avisan sus cambios de
    // componentes a este registro.
    for (const SlotObjeto& slot : slots_) {
        if (slot.objeto) slot.objeto->fijarContadorCambiosComponentes(nullptr);
    }
    slots_.clear();
    slotsLibres_.clear();
    slotPorHandle_.clear();
    posicionPorObjeto_.clear();
    indicePorId_.clear();
    indicePorEtiqueta_.clear();
}

void SceneRegistry::registrarIndicesObjeto(GameObject* obj,
                                           Position<GameObject*>* pos) {
    if (!obj) return;
    auto itPos = posicionPorObjeto_.find(obj);
    if (itPos != posicionPorObjeto_.end()) {
        itPos->second = pos;
    } else {
        // Toma el ultimo slot liberado o agrega uno al final.
        std::uint32_t slot;
        if (!slotsLibres_.empty()) {
            slot = slotsLibres_.back();
            slotsLibres_.pop_back();
        } else {
            slot = static_cast<std::uint32_t>(slots_.size());
            slots_.emplace_back();
        }
        slots_[slot].objeto = obj;
        slots_[slot].handle = obj->getHandle();
        slotPorHandle_[obj->getHandle().valor] = slot;
        posicionPorObjeto_.emplace(obj, pos);
        obj->fijarContadorCambiosComponentes(&revisionComponentes_);
    }
    GameObject*& enIndice = indicePorId_[obj->getId()];
    if (enIndice && enIndice != obj && enIndice->getId() == obj->getId() &&
        posicionPorObjeto_.find(enIndice) != posicionPorObjeto_.end()) {
        idsRepetidos_ = true;
    }
    enIndice = obj;
    if (obj->getId() > maxIdVisto_) maxIdVisto_ = obj->getId();
    ++revisionEstructura_;
}

void SceneRegistry::desregistrarIndicesObjeto(GameObject* obj) {
    if (!obj) return;
    posicionPorObjeto_.erase(obj);
    obj->fijarContadorCambiosComponentes(nullptr);
    auto itSlot = slotPorHandle_.find(obj->getHandle().valor);
    if (itSlot != slotPorHandle_.end()) {
        slots_[itSlot->second] = SlotObjeto{};
        slotsLibres_.push_back(itSlot->second);
        slotPorHandle_.erase(itSlot);
    }
    auto itId = indicePorId_.find(obj->getId());
    if (itId != indicePorId_.end() && itId->second == obj) {
        indicePorId_.erase(itId);
    }
    ++revisionEstructura_;
}

void SceneRegistry::asegurarIndiceEtiquetas() const {
    const std::uint64_t revTags = GameObject::revisionEtiquetas();
    if (revisionEstructuraCache_ == revisionEstructura_ &&
        revisionEtiquetasCache_ == revTags) {
        return;
    }
    indicePorEtiqueta_.clear();
    auto* lista = const_cast<ListaDE<GameObject*>*>(&gameObjects);
    if (!viewDirty && !lista->isEmpty()) {
        for (auto* nodo = lista->first(); nodo;
             nodo = (nodo != lista->last()) ? lista->next(nodo) : nullptr) {
            GameObject* o = nodo->getElement();
            if (o) indicePorEtiqueta_[o->getTag()].push_back(o);
        }
    } else {
        for (const auto& up : ownedGameObjects) {
            if (up) indicePorEtiqueta_[up->getTag()].push_back(up.get());
        }
    }
    revisionEstructuraCache_ = revisionEstructura_;
    revisionEtiquetasCache_ = revTags;
}

const std::vector<GameObject*>& SceneRegistry::obtenerObjetosPorEtiqueta(
    const std::string& etiqueta) const {
    static const std::vector<GameObject*> kVacio;
    asegurarIndiceEtiquetas();
    auto it = indicePorEtiqueta_.find(etiqueta);
    return it != indicePorEtiqueta_.end() ? it->second : kVacio;
}

void SceneRegistry::finalizarCargaLote() {
    if (enCargaLote_ > 0) --enCargaLote_;
    if (enCargaLote_ == 0 && viewDirty) {
        refreshGameObjectView();
    }
}

void SceneRegistry::createDefaultRoot() {
    viewDirty = true;
    auto root = std::make_unique<ObjetoEscena>();
    root->setId(0);
    root->setParentEntity(nullptr);
    GameObject* rootRaw = root.get();
    ownedGameObjects.emplace_back(std::move(root));
    Position<GameObject*>* rootPos = entitys.createRoot(rootRaw);
    registrarIndicesObjeto(rootRaw, rootPos);
}

GameObject* SceneRegistry::getRoot() const noexcept {
    if (entitys.isEmpty()) return nullptr;
    return const_cast<ArbolEnlazado<GameObject*>*>(&entitys)
        ->rootOfTree()->getElement();
}

bool SceneRegistry::contains(GameObject* object) const noexcept {
    return object != nullptr &&
           posicionPorObjeto_.find(object) != posicionPorObjeto_.end();
}

GameObject* SceneRegistry::resolver(ObjetoHandle handle) const noexcept {
    if (!handle.valido()) return nullptr;
    auto it = slotPorHandle_.find(handle.valor);
    if (it == slotPorHandle_.end()) return nullptr;
    const SlotObjeto& slot = slots_[it->second];
    return slot.handle == handle ? slot.objeto : nullptr;
}

bool SceneRegistry::contiene(ObjetoHandle handle) const noexcept {
    return resolver(handle) != nullptr;
}

std::uint32_t SceneRegistry::slotDe(const GameObject* object) const noexcept {
    // Solo se desreferencia un objeto registrado (vivo).
    if (!object || posicionPorObjeto_.find(object) == posicionPorObjeto_.end())
        return kSinSlot;
    auto it = slotPorHandle_.find(object->getHandle().valor);
    return it != slotPorHandle_.end() ? it->second : kSinSlot;
}

GameObject* SceneRegistry::objetoEnSlot(std::uint32_t slot) const noexcept {
    return slot < slots_.size() ? slots_[slot].objeto : nullptr;
}

ObjetoHandle SceneRegistry::handleEnSlot(std::uint32_t slot) const noexcept {
    return slot < slots_.size() ? slots_[slot].handle : ObjetoHandle{};
}

void SceneRegistry::refreshTransformOrigins(Position<GameObject*>* parent) {
    if (!parent || !entitys.isInternal(parent)) return;
    auto* children = entitys.childsOf(parent);
    if (children && !children->isEmpty()) {
        Position<Position<GameObject*>*>* child = children->first();
        while (child) {
            Position<GameObject*>* childPosition = child->getElement();
            childPosition->getElement()->setParentEntity(parent->getElement());
            refreshTransformOrigins(childPosition);
            child = (child != children->last()) ? children->next(child) : nullptr;
        }
    }
    delete children;
}

void SceneRegistry::refreshGameObjectView() {
    // La vista solo se reconstruye cuando hubo alguna mutacion.
    if (!viewDirty) return;
    viewDirty = false;

    gameObjects.clear();
    if (entitys.isEmpty()) return;

    // Pasada unica en preorden (sin la raiz): sincroniza enlaces padre/hijo y
    // construye la vista plana. El recorrido interno del arbol no valida cada
    // posicion entre sus hermanos ni copia las listas de hijos.
    entitys.recorrerDescendientesPreorden(
        [this](GameObject* parentObj, GameObject* childObj) {
            childObj->setParentEntity(parentObj);
            gameObjects.addLast(childObj);
        });
}

void SceneRegistry::actualizarTransformsGlobales() {
    refreshGameObjectView();
    if (revisionEstructuraPasada_ == revisionEstructura_ &&
        Entity::pasadaTransformsVigente(pasadaTransforms_))
        return;
    const std::uint64_t pasada = Entity::empezarPasadaTransforms();
    if (GameObject* raiz = getRoot()) raiz->actualizarGlobalEnPasada(pasada);
    if (!gameObjects.isEmpty()) {
        Position<GameObject*>* pos = gameObjects.first();
        while (pos) {
            if (GameObject* objeto = pos->getElement()) objeto->actualizarGlobalEnPasada(pasada);
            pos = (pos != gameObjects.last()) ? gameObjects.next(pos) : nullptr;
        }
    }
    Entity::terminarPasadaTransforms(pasada);
    pasadaTransforms_ = pasada;
    revisionEstructuraPasada_ = revisionEstructura_;
}

GameObject* SceneRegistry::createObject(std::unique_ptr<GameObject> object,
                                        GameObject* parent) {
    if (!object) return nullptr;
    if (entitys.isEmpty()) {
        viewDirty = true;
        object->setOriginTransform(nullptr);
        GameObject* raw = object.get();
        ownedGameObjects.emplace_back(std::move(object));
        Position<GameObject*>* rootPos = entitys.createRoot(raw);
        registrarIndicesObjeto(raw, rootPos);
        if (enCargaLote_ == 0) refreshGameObjectView();
        return raw;
    }

    if (!parent) parent = getRoot();
    Position<GameObject*>* parentPosition = nullptr;
    if (parent) {
        auto itPos = posicionPorObjeto_.find(parent);
        if (itPos != posicionPorObjeto_.end()) {
            parentPosition = itPos->second;
        }
    }
    if (!parentPosition) return nullptr;

    if (object->getId() == 0) {
        object->setId(reservarSiguienteId());
    } else {
        // Un id explicito (deserializacion/clon) deja de estar libre.
        idsLibres_.erase(object->getId());
    }

    GameObject* raw = object.get();
    viewDirty = true;
    ownedGameObjects.emplace_back(std::move(object));
    Position<GameObject*>* childPos = entitys.addNodeChildOf(parentPosition, raw);
    registrarIndicesObjeto(raw, childPos);
    raw->setParentEntity(parent);
    if (enCargaLote_ == 0) refreshGameObjectView();
    return raw;
}

int SceneRegistry::siguienteIdDisponible() const noexcept {
    // Reutiliza primero los ids liberados por borrados definitivos.
    if (!idsLibres_.empty()) return *idsLibres_.begin();
    if (maxIdVisto_ > 0) {
        auto it = indicePorId_.find(maxIdVisto_);
        if (it != indicePorId_.end() && it->second &&
            it->second->getId() == maxIdVisto_) {
            int candidato = maxIdVisto_ + 1;
            while (indicePorId_.find(candidato) != indicePorId_.end()) {
                ++candidato;
            }
            return candidato;
        }
    }
    int nextId = 1;
    for (const auto& candidate : ownedGameObjects)
        nextId = std::max(nextId, candidate->getId() + 1);
    return nextId;
}

int SceneRegistry::reservarSiguienteId() {
    if (!idsLibres_.empty()) {
        const int id = *idsLibres_.begin();
        idsLibres_.erase(idsLibres_.begin());
        return id;
    }
    const int id = siguienteIdDisponible();
    if (id > maxIdVisto_) maxIdVisto_ = id;
    return id;
}

bool SceneRegistry::cambiarId(GameObject* object, int nuevoId) {
    if (!contains(object) || nuevoId < 0) return false;
    const int idActual = object->getId();
    if (nuevoId == idActual) return true;
    // getObjectByID cae a un recorrido lineal si el indice no tiene el id, asi
    // que tambien detecta un id repetido que el indice no conozca.
    GameObject* ocupante = getObjectByID(nuevoId);
    if (ocupante && ocupante != object) return false;

    auto itId = indicePorId_.find(idActual);
    if (itId != indicePorId_.end() && itId->second == object) {
        indicePorId_.erase(itId);
    }
    object->setId(nuevoId);
    indicePorId_[nuevoId] = object;
    // El id tomado deja de estar libre y cuenta como maximo visto, para que
    // reservarSiguienteId no lo vuelva a repartir. El id anterior no pasa a
    // los libres: solo se reutilizan ids de borrados.
    idsLibres_.erase(nuevoId);
    if (nuevoId > maxIdVisto_) maxIdVisto_ = nuevoId;
    return true;
}

bool SceneRegistry::replaceRoot(std::unique_ptr<GameObject> root) {
    if (!root) return false;
    viewDirty = true;
    clear();
    entitys.deleteRoot();
    vaciarIndices();
    ++revisionEstructura_;
    maxIdVisto_ = 0;
    idsRepetidos_ = false;
    ownedGameObjects.clear();
    root->setParentEntity(nullptr);
    GameObject* raw = root.get();
    ownedGameObjects.emplace_back(std::move(root));
    Position<GameObject*>* rootPos = entitys.createRoot(raw);
    registrarIndicesObjeto(raw, rootPos);
    if (enCargaLote_ == 0) refreshGameObjectView();
    return true;
}

bool SceneRegistry::deleteObject(GameObject* object) {
    auto itPos = object ? posicionPorObjeto_.find(object) : posicionPorObjeto_.end();
    if (itPos == posicionPorObjeto_.end() || entitys.isEmpty()) return false;
    Position<GameObject*>* position = itPos->second;
    if (!position) return false;

    if (position == entitys.rootOfTree()) {
        clear();
        return true;
    }

    // Se borra el subarbol entero. Quitar solo el nodo dejaba a los hijos
    // registrados: el arbol sube el primer hijo al lugar del borrado y los
    // descendientes se seguian guardando (colgando de la raiz al recargar).
    std::vector<std::unique_ptr<GameObject>> subarbol = takeSubtree(object);
    if (subarbol.empty()) return false;
    // takeSubtree ya registro los ids extraidos en idsLibres_ y devolvio el
    // subarbol en preorden (padre antes que hijos): se destruye de hijos a padre.
    while (!subarbol.empty()) subarbol.pop_back();
    return true;
}

bool SceneRegistry::deleteObjectByID(int id) {
    GameObject* obj = getObjectByID(id);
    return obj ? deleteObject(obj) : false;
}

bool SceneRegistry::reparent(GameObject* object, GameObject* parent,
                             bool preservarPoseMundial) {
    auto itObj = object ? posicionPorObjeto_.find(object) : posicionPorObjeto_.end();
    auto itPar = parent ? posicionPorObjeto_.find(parent) : posicionPorObjeto_.end();
    if (itObj == posicionPorObjeto_.end() || itPar == posicionPorObjeto_.end() ||
        object == parent || object == getRoot())
        return false;
    Position<GameObject*>* objectPosition = itObj->second;
    Position<GameObject*>* parentPosition = itPar->second;
    if (!objectPosition || !parentPosition) return false;

    try {
        Position<GameObject*>* current = parentPosition;
        while (current != entitys.rootOfTree()) {
            if (current == objectPosition) return false;
            current = entitys.dadOf(current);
        }
        // Un reparentado rechazado (ciclo) no toca el arbol: la vista y el
        // indice por etiqueta solo se invalidan cuando el nodo se mueve. El
        // preorden cambia, asi que la proxima consulta por etiqueta reconstruye
        // el indice para devolver los objetos en el orden nuevo.
        viewDirty = true;
        ++revisionEstructura_;
        entitys.positionToChildOf(parentPosition, objectPosition);
        itObj->second = entitys.whatIsPositionOf(object);
    } catch (...) {
        return false;
    }
    // Preservar la pose mundial cuando se solicita (default true): el local se
    // interpreta contra el padre nuevo, asi que hay que reescribirlo con
    // inverse(mundoPadre) * mundoHijo. Con preservarPoseMundial=false se conserva
    // intacto el Transform local (util para acoplar armas/accesorios en [0,0,0]).
    Transform* transformHijo = object->getComponent<Transform>();
    Transform* transformPadre = parent->getComponent<Transform>();
    float mundoHijo[16];
    const bool preservarPose = preservarPoseMundial &&
                               transformHijo != nullptr &&
                               transformPadre != nullptr;
    if (preservarPose)
        buildMatrixFromTransform(object->getGlobalTransform(), mundoHijo);

    object->setParentEntity(parent);

    if (preservarPose) {
        float mundoPadre[16];
        buildMatrixFromTransform(parent->getGlobalTransform(), mundoPadre);
        glm::mat4 localNuevo =
            glm::inverse(glm::make_mat4(mundoPadre)) * glm::make_mat4(mundoHijo);
        float localArr[16];
        const float* ptr = glm::value_ptr(localNuevo);
        for (int i = 0; i < 16; ++i) localArr[i] = ptr[i];
        decomposeMatrixToTransform(localArr, transformHijo);
    }
    refreshGameObjectView();
    return true;
}

void SceneRegistry::clear() {
    viewDirty = true;
    gameObjects.clear();
    while (!entitys.isEmpty()) entitys.deleteRoot();
    vaciarIndices();
    ++revisionEstructura_;
    maxIdVisto_ = 0;
    idsRepetidos_ = false;
    ownedGameObjects.clear();
    // Escena nueva: los ids liberados de la anterior no aplican.
    idsLibres_.clear();
    createDefaultRoot();
}

GameObject* SceneRegistry::getObjectByID(int id) const {
    auto it = indicePorId_.find(id);
    if (it != indicePorId_.end() && it->second && it->second->getId() == id) {
        return it->second;
    }
    for (const auto& object : ownedGameObjects) {
        if (object && object->getId() == id) {
            return object.get();
        }
    }
    return nullptr;
}
