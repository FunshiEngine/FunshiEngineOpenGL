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
#include "FilasJerarquia.h"

#include "../../Herramientas/TreeGUI/TreeGUI.h"
#include "../../Objetos/GameObject.h"

namespace {

struct Aplanador {
    const std::set<int>& abiertos;
    const std::unordered_set<const GameObject*>* visibles;
    const std::unordered_set<const GameObject*>& conHijos;
    const GameObject* renombrando;
    std::vector<FilaJerarquia>& filas;

    void visitar(TNodo<GameObject*>* nodo, int padre, int profundidad) {
        GameObject* objeto = nodo->getElement();
        if (!objeto) return;
        FilaJerarquia fila;
        fila.objeto = objeto;
        fila.padre = padre;
        fila.profundidad = profundidad;
        if (objeto == renombrando) {
            fila.renombrando = true;
            filas.push_back(fila);
            return;
        }
        if (visibles && visibles->count(objeto) == 0) return;
        fila.tieneHijos = conHijos.count(objeto) != 0;
        fila.abierta = abiertos.count(objeto->getId()) != 0;
        fila.forzarAbierta = visibles != nullptr && fila.tieneHijos;
        const int indice = static_cast<int>(filas.size());
        filas.push_back(fila);
        if (!fila.abierta && !fila.forzarAbierta) return;
        TreeIG::forEachChild(nodo, [&](Position<GameObject*>* hijo) {
            visitar(static_cast<TNodo<GameObject*>*>(hijo), indice, profundidad + 1);
        });
    }
};

}  // namespace

void aplanarFilasJerarquia(ArbolEnlazado<GameObject*>* arbol, const std::set<int>& abiertos,
                           const std::unordered_set<const GameObject*>* visibles,
                           const std::unordered_set<const GameObject*>& conHijos,
                           const GameObject* renombrando, std::vector<FilaJerarquia>& filas) {
    filas.clear();
    if (!arbol || arbol->isEmpty()) return;
    Aplanador aplanador{abiertos, visibles, conHijos, renombrando, filas};
    TreeIG::forEachChild(static_cast<TNodo<GameObject*>*>(arbol->rootOfTree()),
                         [&](Position<GameObject*>* hijo) {
                             aplanador.visitar(static_cast<TNodo<GameObject*>*>(hijo), -1, 0);
                         });
}
