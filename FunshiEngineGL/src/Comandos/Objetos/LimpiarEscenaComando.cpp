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
#include "LimpiarEscenaComando.h"
#include "Localizacion/Localizacion.h"
#include "Scenes/Editor/EditorController.h"
#include "Scenes/Registro/SceneRegistry.h"
#include "Objetos/GameObject.h"
#include "Objetos/Componentes/Escena/CameraComponent.h"

LimpiarEscenaComando::LimpiarEscenaComando(EditorController* ec,
                                           SceneRegistry* sr)
    : editorController(ec), sceneRegistry(sr) {}

void LimpiarEscenaComando::ejecutar() {
    if (!sceneRegistry || !editorController) return;
    GameObject* root = sceneRegistry->getRoot();
    if (!root) return;

    // Primero se juntan los hijos directos: extraer muta la lista.
    std::vector<GameObject*> hijos;
    // La camara del juego se queda: es la primera con CameraComponent, la
    // misma que elige la escena. Sin ella el editor sembraria otra en el
    // acto y, al deshacer, convivirian dos camaras. Si cuelga de otro objeto,
    // se queda ese objeto entero.
    GameObject* conservar = nullptr;
    sceneRegistry->refreshGameObjectView();
    ListaDE<GameObject*>* objetos = sceneRegistry->getGameObjects();
    if (objetos && !objetos->isEmpty()) {
        Position<GameObject*>* pos = objetos->first();
        while (pos && pos->getElement()) {
            GameObject* objeto = pos->getElement();
            if (objeto != root && objeto->getComponent<CameraComponent>()) {
                GameObject* tope = objeto;
                while (tope->getParentEntity() &&
                       tope->getParentEntity() != root)
                    tope = static_cast<GameObject*>(tope->getParentEntity());
                if (tope->getParentEntity() == root) conservar = tope;
                break;
            }
            pos = (pos != objetos->last()) ? objetos->next(pos) : nullptr;
        }
        indiceConservado = -1;
        pos = objetos->first();
        while (pos && pos->getElement()) {
            GameObject* objeto = pos->getElement();
            if (objeto == conservar)
                indiceConservado = static_cast<int>(hijos.size());
            else if (objeto != root && objeto->getParentEntity() == root)
                hijos.push_back(objeto);
            pos = (pos != objetos->last()) ? objetos->next(pos) : nullptr;
        }
    }

    // Por la puerta del editor, igual que al borrar un objeto: desregistra
    // los cuerpos de la fisica y limpia la seleccion.
    subarboles.clear();
    for (GameObject* hijo : hijos) {
        auto subarbol = editorController->extraerSubarbol(hijo);
        if (!subarbol.empty()) subarboles.push_back(std::move(subarbol));
    }
}

void LimpiarEscenaComando::deshacer() {
    if (!sceneRegistry || !editorController) return;
    GameObject* root = sceneRegistry->getRoot();
    if (!root) return;
    // Los subarboles vuelven al final de la lista de hijos. Para que la
    // camara quede en su lugar se la saca un momento y se la devuelve
    // entre los demas, en el orden original.
    std::vector<std::unique_ptr<GameObject>> camara;
    if (indiceConservado >= 0) {
        sceneRegistry->refreshGameObjectView();
        ListaDE<GameObject*>* objetos = sceneRegistry->getGameObjects();
        GameObject* quedo = nullptr;
        if (objetos && !objetos->isEmpty()) {
            Position<GameObject*>* pos = objetos->first();
            while (pos && pos->getElement()) {
                GameObject* objeto = pos->getElement();
                if (objeto != root && objeto->getParentEntity() == root) {
                    quedo = objeto;
                    break;
                }
                pos = (pos != objetos->last()) ? objetos->next(pos) : nullptr;
            }
        }
        if (quedo) camara = editorController->extraerSubarbol(quedo);
    }
    for (std::size_t i = 0; i <= subarboles.size(); ++i) {
        if (static_cast<int>(i) == indiceConservado && !camara.empty())
            editorController->restaurarSubarbol(std::move(camara), root);
        if (i < subarboles.size())
            editorController->restaurarSubarbol(std::move(subarboles[i]),
                                                root);
    }
    subarboles.clear();
}

std::string LimpiarEscenaComando::descripcion() const {
    return Localizacion::tr(Localizacion::Texto::VaciarEscena);
}
