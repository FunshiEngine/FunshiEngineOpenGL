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
#ifndef FILAS_JERARQUIA_H
#define FILAS_JERARQUIA_H

#include <set>
#include <unordered_set>
#include <vector>

#include "../../Estructuras/Trees/ArbolesEnlazados/ArbolEnlazado.h"

class GameObject;

// Fila de la jerarquia de la escena, ya decidida antes de dibujar.
struct FilaJerarquia {
    GameObject* objeto = nullptr;
    // Fila del padre en la misma lista (-1: el padre es la raiz de la escena).
    int padre = -1;
    int profundidad = 0;
    bool tieneHijos = false;
    // El id del objeto esta entre los nodos abiertos.
    bool abierta = false;
    // Con filtro, un objeto con hijos se muestra abierto.
    bool forzarAbierta = false;
    // Fila en renombrado: muestra el campo de texto, sin hijos debajo.
    bool renombrando = false;
};

// Aplana en preorden las filas que la jerarquia muestra: los hijos de la raiz
// y, debajo de cada fila abierta (por estar en `abiertos` o forzada por el
// filtro), sus hijos. Con `visibles` (filtro escrito) solo entran los objetos
// de ese conjunto; nullptr muestra todos. `conHijos` marca los objetos con
// hijos. La fila de `renombrando` entra aunque el filtro no la muestre y sin
// sus hijos. Un nodo sin objeto no entra ni deja entrar a sus hijos.
void aplanarFilasJerarquia(ArbolEnlazado<GameObject*>* arbol, const std::set<int>& abiertos,
                           const std::unordered_set<const GameObject*>* visibles,
                           const std::unordered_set<const GameObject*>& conHijos,
                           const GameObject* renombrando, std::vector<FilaJerarquia>& filas);

#endif  // FILAS_JERARQUIA_H
