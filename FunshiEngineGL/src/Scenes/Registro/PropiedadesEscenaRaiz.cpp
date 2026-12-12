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
#include "PropiedadesEscenaRaiz.h"

#include "SceneRegistry.h"
#include "../../Objetos/GameObject.h"
#include "../../Objetos/Componentes/Escena/PropiedadesEscena.h"
#include "../../Objetos/Componentes/Render/Skybox.h"

#include <memory>

namespace PropiedadesEscenaRaiz {

PropiedadesEscena* de(GameObject* raiz) {
    return raiz ? raiz->getComponent<PropiedadesEscena>() : nullptr;
}

PropiedadesEscena* de(SceneRegistry* escena) {
    return escena ? de(escena->getRoot()) : nullptr;
}

PropiedadesEscena* garantizar(SceneRegistry& escena) {
    GameObject* raiz = escena.getRoot();
    if (!raiz) return nullptr;
    if (PropiedadesEscena* existentes = de(raiz)) return existentes;

    auto nuevas = std::make_unique<PropiedadesEscena>();
    // Mismo recorrido con el que el render buscaba la niebla: la vista plana
    // de la escena, primer Skybox visible.
    escena.refreshGameObjectView();
    ListaDE<GameObject*>* objetos = escena.getGameObjects();
    if (objetos && !objetos->isEmpty()) {
        Position<GameObject*>* pos = objetos->first();
        while (pos && pos->getElement()) {
            Skybox* skybox = pos->getElement()->getComponent<Skybox>();
            if (skybox && skybox->getVisible()) {
                nuevas->tomarNieblaDe(*skybox);
                break;
            }
            pos = (pos != objetos->last()) ? objetos->next(pos) : nullptr;
        }
    }
    PropiedadesEscena* resultado = nuevas.get();
    raiz->addComponent(std::move(nuevas));
    return resultado;
}

} // namespace PropiedadesEscenaRaiz
