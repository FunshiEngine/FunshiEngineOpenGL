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

#include <unordered_set>

std::unique_ptr<GameObject> SceneRegistry::takeObject(GameObject* object) {
    if (!object || object == getRoot()) {
        return nullptr;
    }
    auto itPos = posicionPorObjeto_.find(object);
    if (itPos == posicionPorObjeto_.end() || !itPos->second) {
        return nullptr;
    }
    Position<GameObject*>* position = itPos->second;

    viewDirty = true;
    try {
        entitys.deleteNode(position);
    } catch (...) {
        return nullptr;
    }

    desregistrarIndicesObjeto(object);
    for (auto it = ownedGameObjects.begin(); it != ownedGameObjects.end(); ++it) {
        if (it->get() == object) {
            auto result = std::move(*it);
            ownedGameObjects.erase(it);
            object->setParentEntity(nullptr);
            if (enCargaLote_ == 0) refreshGameObjectView();
            return result;
        }
    }

    if (enCargaLote_ == 0) refreshGameObjectView();
    return nullptr;
}

std::vector<std::unique_ptr<GameObject>> SceneRegistry::takeSubtree(GameObject* object) {
    if (!object || object == getRoot()) {
        return {};
    }

    auto itObjPos = posicionPorObjeto_.find(object);
    if (itObjPos == posicionPorObjeto_.end() || !itObjPos->second) {
        return {};
    }
    Position<GameObject*>* objPosition = itObjPos->second;

    std::vector<GameObject*> subtreeObjects;
    std::vector<Position<GameObject*>*> subtreePositions;
    std::function<void(Position<GameObject*>*)> collectSubtree =
        [&](Position<GameObject*>* pos) {
            if (!pos) return;
            GameObject* go = pos->getElement();
            if (!go) return;
            subtreeObjects.push_back(go);
            subtreePositions.push_back(pos);

            ListaDE<Position<GameObject*>*>* children = nullptr;
            try {
                children = entitys.childsOf(pos);
            } catch (...) {
                return;
            }
            if (children && !children->isEmpty()) {
                Position<Position<GameObject*>*>* child = children->first();
                while (child) {
                    collectSubtree(child->getElement());
                    child = (child != children->last())
                                  ? children->next(child)
                                  : nullptr;
                }
            }
            delete children;
        };
    collectSubtree(objPosition);

    viewDirty = true;

    for (std::size_t i = subtreePositions.size(); i > 0; --i) {
        try {
            if (subtreePositions[i - 1]) {
                entitys.deleteNode(subtreePositions[i - 1]);
            }
        } catch (...) {
        }
    }

    std::unordered_map<const GameObject*, std::size_t> ordenSalida;
    ordenSalida.reserve(subtreeObjects.size());
    for (std::size_t i = 0; i < subtreeObjects.size(); ++i) {
        GameObject* go = subtreeObjects[i];
        ordenSalida[go] = i;
        desregistrarIndicesObjeto(go);
        if (go && go->getId() != 0) idsLibres_.insert(go->getId());
    }

    std::vector<std::unique_ptr<GameObject>> result(subtreeObjects.size());
    auto nuevoFin = std::remove_if(
        ownedGameObjects.begin(), ownedGameObjects.end(),
        [&](std::unique_ptr<GameObject>& cand) {
            auto it = ordenSalida.find(cand.get());
            if (it == ordenSalida.end()) return false;
            result[it->second] = std::move(cand);
            return true;
        });
    ownedGameObjects.erase(nuevoFin, ownedGameObjects.end());
    result.erase(
        std::remove_if(result.begin(), result.end(),
                       [](const std::unique_ptr<GameObject>& p) { return !p; }),
        result.end());

    object->setParentEntity(nullptr);

    if (enCargaLote_ == 0) refreshGameObjectView();
    return result;
}

std::vector<std::unique_ptr<GameObject>> SceneRegistry::takeAllNonRoot() {
    if (entitys.isEmpty()) {
        return {};
    }
    GameObject* root = getRoot();
    if (!root) {
        return {};
    }

    std::vector<GameObject*> toTake;
    toTake.reserve(ownedGameObjects.size());
    for (const auto& object : ownedGameObjects) {
        if (object && object->getId() != 0) {
            toTake.push_back(object.get());
        }
    }

    if (toTake.empty()) {
        return {};
    }

    viewDirty = true;

    for (auto rit = toTake.rbegin(); rit != toTake.rend(); ++rit) {
        try {
            auto itPos = posicionPorObjeto_.find(*rit);
            if (itPos != posicionPorObjeto_.end() && itPos->second) {
                entitys.deleteNode(itPos->second);
            }
        } catch (...) {
        }
    }

    std::unordered_map<const GameObject*, std::size_t> ordenSalida;
    ordenSalida.reserve(toTake.size());
    for (std::size_t i = 0; i < toTake.size(); ++i) {
        GameObject* go = toTake[i];
        ordenSalida[go] = i;
        desregistrarIndicesObjeto(go);
        if (go && go->getId() != 0) idsLibres_.insert(go->getId());
    }

    std::vector<std::unique_ptr<GameObject>> result(toTake.size());
    auto nuevoFin = std::remove_if(
        ownedGameObjects.begin(), ownedGameObjects.end(),
        [&](std::unique_ptr<GameObject>& cand) {
            auto it = ordenSalida.find(cand.get());
            if (it == ordenSalida.end()) return false;
            result[it->second] = std::move(cand);
            return true;
        });
    ownedGameObjects.erase(nuevoFin, ownedGameObjects.end());
    result.erase(
        std::remove_if(result.begin(), result.end(),
                       [](const std::unique_ptr<GameObject>& p) { return !p; }),
        result.end());

    for (GameObject* go : toTake) {
        if (go && go->getParentEntity() == root) {
            go->setParentEntity(nullptr);
        }
    }

    if (enCargaLote_ == 0) refreshGameObjectView();
    return result;
}

GameObject* SceneRegistry::restoreSubtree(
    std::vector<std::unique_ptr<GameObject>> objects,
    GameObject* parent) {
    if (objects.empty()) {
        return nullptr;
    }

    GameObject* restoreParent = parent ? parent : getRoot();
    auto itParentPos = restoreParent ? posicionPorObjeto_.find(restoreParent)
                                     : posicionPorObjeto_.end();
    if (itParentPos == posicionPorObjeto_.end() || !itParentPos->second) {
        return nullptr;
    }

    viewDirty = true;

    std::vector<GameObject*> restoredObjects;
    restoredObjects.reserve(objects.size());
    std::unordered_set<const GameObject*> enLote;
    enLote.reserve(objects.size());
    for (auto& obj : objects) {
        if (!obj) continue;
        if (obj->getId() == 0) continue;
        if (contains(obj.get())) continue;

        if (getObjectByID(obj->getId()) != nullptr) {
            obj->setId(reservarSiguienteId());
        } else {
            idsLibres_.erase(obj->getId());
        }
        GameObject* raw = obj.get();
        restoredObjects.push_back(raw);
        enLote.insert(raw);
        ownedGameObjects.emplace_back(std::move(obj));
    }

    bool added = true;
    while (added && !restoredObjects.empty()) {
        added = false;
        for (GameObject* obj : restoredObjects) {
            if (posicionPorObjeto_.find(obj) != posicionPorObjeto_.end()) {
                continue;
            }

            GameObject* objParent = static_cast<GameObject*>(obj->getParentEntity());
            GameObject* treeParent = objParent;
            if (!treeParent || enLote.find(treeParent) == enLote.end()) {
                treeParent = restoreParent;
            }

            auto itTreePar = posicionPorObjeto_.find(treeParent);
            if (itTreePar == posicionPorObjeto_.end() || !itTreePar->second) {
                continue;
            }

            Position<GameObject*>* nuevaPos =
                entitys.addNodeChildOf(itTreePar->second, obj);
            registrarIndicesObjeto(obj, nuevaPos);
            obj->setParentEntity(treeParent);
            added = true;
        }
    }

    if (enCargaLote_ == 0) refreshGameObjectView();

    for (GameObject* obj : restoredObjects) {
        if (obj) return obj;
    }
    return nullptr;
}
