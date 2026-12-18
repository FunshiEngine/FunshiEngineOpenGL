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
#include "EditorController.h"

#include <algorithm>

#include "SeleccionMultiple.h"
#include "../../Events/EventBus.h"
#include "../../Objetos/GameObject.h"
#include "../Registro/SceneRegistry.h"

namespace {

bool esDescendienteDe(const GameObject* nodo, const GameObject* ancestro) {
    for (const Entity* p = nodo ? nodo->getParentEntity() : nullptr; p;
         p = p->getParentEntity()) {
        if (p == ancestro) return true;
    }
    return false;
}

}  // namespace

void EditorController::notificarCambioSeleccion(GameObject* anteriorPrimario) {
    if (anteriorPrimario != selected) {
        clearGizmoTarget();
        clearGuiaEje();
    }
    if (events) {
        events->publish({SceneEventType::ObjectSelected,
                         selected ? selected->getHandle() : ObjetoHandle{},
                         ObjetoHandle{},
                         selected ? selected->getId() : -1});
    }
}

void EditorController::selectObject(GameObject* object) {
    // Nunca seleccionar un puntero que ya no pertenece a la escena.
    if (object && scene && !scene->contains(object)) return;
    GameObject* anterior = selected;
    seleccion_.clear();
    if (object) seleccion_.push_back(object);
    selected = object;
    notificarCambioSeleccion(anterior);
}

void EditorController::clearSelection() { selectObject(nullptr); }

void EditorController::agregarASeleccion(GameObject* object) {
    if (!object) return;
    if (scene && !scene->contains(object)) return;
    GameObject* raiz = scene ? scene->getRoot() : nullptr;
    if (raiz && object == raiz) {
        selectObject(raiz);
        return;
    }
    GameObject* anterior = selected;
    if (raiz) SeleccionMultiple::quitar(seleccion_, raiz);
    SeleccionMultiple::agregar(seleccion_, object);
    selected = object;
    notificarCambioSeleccion(anterior);
}

void EditorController::quitarDeSeleccion(GameObject* object) {
    if (!object) return;
    if (!SeleccionMultiple::quitar(seleccion_, object)) return;
    GameObject* anterior = selected;
    if (selected == object) {
        selected = seleccion_.empty() ? nullptr : seleccion_.back();
    }
    notificarCambioSeleccion(anterior);
}

void EditorController::alternarSeleccion(GameObject* object) {
    if (!object) return;
    if (estaSeleccionado(object)) {
        quitarDeSeleccion(object);
    } else {
        agregarASeleccion(object);
    }
}

void EditorController::seleccionarLista(const std::vector<GameObject*>& objetos,
                                        GameObject* primario) {
    GameObject* anterior = selected;
    GameObject* raiz = scene ? scene->getRoot() : nullptr;
    seleccion_.clear();
    for (GameObject* obj : objetos) {
        if (!obj) continue;
        if (scene && !scene->contains(obj)) continue;
        if (raiz && obj == raiz) continue;
        SeleccionMultiple::agregar(seleccion_, obj);
    }
    if (primario && SeleccionMultiple::contiene(seleccion_, primario)) {
        selected = primario;
    } else {
        selected = seleccion_.empty() ? nullptr : seleccion_.back();
    }
    notificarCambioSeleccion(anterior);
}

bool EditorController::estaSeleccionado(const GameObject* object) const noexcept {
    if (!object) return false;
    return std::find(seleccion_.begin(), seleccion_.end(), object) !=
           seleccion_.end();
}

std::vector<GameObject*> EditorController::seleccionSinDescendientes() const {
    GameObject* raiz = scene ? scene->getRoot() : nullptr;
    std::vector<GameObject*> validos;
    validos.reserve(seleccion_.size());
    for (GameObject* obj : seleccion_) {
        if (!obj || (raiz && obj == raiz)) continue;
        if (scene && !scene->contains(obj)) continue;
        validos.push_back(obj);
    }
    return SeleccionMultiple::filtrarRaices(
        validos, [](GameObject* nodo, GameObject* ancestro) {
            return esDescendienteDe(nodo, ancestro);
        });
}

void EditorController::depurarSeleccionSubarbol(GameObject* raizSubarbol) {
    if (!raizSubarbol) return;
    GameObject* anterior = selected;
    seleccion_.erase(
        std::remove_if(seleccion_.begin(), seleccion_.end(),
                       [raizSubarbol](GameObject* obj) {
                           return obj == raizSubarbol ||
                                  esDescendienteDe(obj, raizSubarbol);
                       }),
        seleccion_.end());
    if (selected && (selected == raizSubarbol ||
                     esDescendienteDe(selected, raizSubarbol))) {
        selected = seleccion_.empty() ? nullptr : seleccion_.back();
        notificarCambioSeleccion(anterior);
    }
}
