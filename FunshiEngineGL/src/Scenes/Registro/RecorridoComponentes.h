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
#ifndef RECORRIDO_COMPONENTES_H
#define RECORRIDO_COMPONENTES_H

#include "../../Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h"
#include "../../Objetos/GameObject.h"
#include "SceneRegistry.h"

// Visita, en el orden de 'objetos', cada objeto que tiene un componente T y le
// pasa el primero de ellos en orden de insercion (el mismo que devuelve
// getComponent<T>()): visitar(GameObject*, T*).
//
// Si 'registro' es el dueno de 'objetos' (su vista plana) recorre la vista por
// tipo del registro y solo visita los objetos que tienen el componente; si no
// (registro nulo o una lista suelta) recorre la lista y le pregunta a cada
// objeto. Los dos caminos visitan los mismos objetos en el mismo orden.
//
// El recorrido por la vista no admite que 'visitar' modifique la escena ni que
// agregue o quite componentes de los objetos registrados.
template <typename T, typename F>
void recorrerConComponente(ListaDE<GameObject*>* objetos, SceneRegistry* registro,
                           F&& visitar) {
    if (registro && objetos == registro->getGameObjects()) {
        GameObject* anterior = nullptr;
        for (const ParComponente& par : registro->vistaComponentes<T>()) {
            // Un objeto con varios componentes del tipo aparece una vez por
            // cada uno: solo cuenta el primero.
            if (par.objeto == anterior) continue;
            anterior = par.objeto;
            visitar(par.objeto, static_cast<T*>(par.componente));
        }
        return;
    }
    if (!objetos || objetos->isEmpty()) return;
    Position<GameObject*>* pos = objetos->first();
    while (pos) {
        GameObject* objeto = pos->getElement();
        pos = (pos != objetos->last()) ? objetos->next(pos) : nullptr;
        if (!objeto) continue;
        if (T* componente = objeto->getComponent<T>()) visitar(objeto, componente);
    }
}

#endif
