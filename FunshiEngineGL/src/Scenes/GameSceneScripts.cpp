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
#include "GameSceneDetalle.h"

void GameScene::encolarScriptsIniciales() {
    const bool esRuntimeExportado = (managerGUI == nullptr);
    compiladorScripts_.encolarIniciales(getGameObjectsScene(), esRuntimeExportado);
}

void GameScene::procesarColaCompilacion() {
    const bool esRuntimeExportado = (managerGUI == nullptr);
    compiladorScripts_.procesar(getGameObjectsScene(), start, esRuntimeExportado);
}

void GameScene::limpiarColaCompilacion() {
    compiladorScripts_.limpiarCola(getGameObjectsScene());
}

void GameScene::descargarScripts() {
    compiladorScripts_.descargarTodos(getGameObjectsScene());
}

void GameScene::ejecutarInicioScriptsEscena() {
    auto* gameObjects = getGameObjectsScene();
    if (!gameObjects || gameObjects->isEmpty() || !sceneRegistry) return;

    std::vector<ObjetoHandle> handles;
    Position<GameObject*>* pos = gameObjects->first();
    while (pos && pos->getElement()) {
        handles.push_back(pos->getElement()->getHandle());
        pos = (pos != gameObjects->last()) ? gameObjects->next(pos) : nullptr;
    }

    for (ObjetoHandle h : handles) {
        GameObject* objeto = sceneRegistry->resolver(h);
        if (!objeto || !objeto->estaActivoEnJerarquia()) continue;
        ListaDE<Component*>* componentes = objeto->getComponents();
        if (!componentes || componentes->isEmpty()) continue;
        std::vector<Script*> scripts;
        Position<Component*>* comp = componentes->first();
        while (comp) {
            if (Script* s = dynamic_cast<Script*>(comp->getElement())) {
                scripts.push_back(s);
            }
            comp = (comp != componentes->last()) ? componentes->next(comp)
                                                 : nullptr;
        }
        for (Script* s : scripts) {
            GameObject* vivo = sceneRegistry->resolver(h);
            if (!vivo || !vivo->estaActivoEnJerarquia()) break;
            s->iniciarSiNecesario(vivo);
        }
    }
}

void GameScene::sincronizarScriptsActivosEscena() {
    auto* gameObjects = getGameObjectsScene();
    if (!gameObjects || gameObjects->isEmpty() || !sceneRegistry) return;

    // Buffers de la escena reutilizados entre cuadros: se toman prestados y
    // se devuelven al final, asi una llamada anidada (desde un onEnable u
    // onDisable) usa los suyos sin pisar los del recorrido en curso.
    std::vector<ObjetoHandle> handles;
    handles.swap(handlesScriptsActivos_);
    std::vector<Script*> scripts;
    scripts.swap(scriptsActivosObjeto_);
    handles.clear();

    Position<GameObject*>* pos = gameObjects->first();
    while (pos && pos->getElement()) {
        handles.push_back(pos->getElement()->getHandle());
        pos = (pos != gameObjects->last()) ? gameObjects->next(pos) : nullptr;
    }

    for (ObjetoHandle h : handles) {
        GameObject* objeto = sceneRegistry->resolver(h);
        if (!objeto) continue;
        ListaDE<Component*>* componentes = objeto->getComponents();
        if (!componentes || componentes->isEmpty()) continue;
        scripts.clear();
        Position<Component*>* comp = componentes->first();
        while (comp) {
            if (Script* s = dynamic_cast<Script*>(comp->getElement())) {
                scripts.push_back(s);
            }
            comp = (comp != componentes->last()) ? componentes->next(comp)
                                                 : nullptr;
        }
        for (Script* s : scripts) {
            GameObject* vivo = sceneRegistry->resolver(h);
            if (!vivo) break;
            s->sincronizarEstadoActivo(vivo);
        }
    }

    handles.clear();
    scripts.clear();
    handlesScriptsActivos_.swap(handles);
    scriptsActivosObjeto_.swap(scripts);
}
