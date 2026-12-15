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
#ifndef GUI_SCENEGUI_SELECCION_ARBOL_H
#define GUI_SCENEGUI_SELECCION_ARBOL_H

#include <algorithm>
#include <vector>

// Reglas puras de navegacion y seleccion sobre el orden visible de la
// jerarquia (sin ImGui ni escena) para Ctrl+D (subir) y Ctrl+A (todo).
namespace SeleccionArbol {

// Devuelve el elemento inmediatamente anterior a `actual` en `ordenVisible`.
// - Si la lista esta vacia, devuelve `vacio`.
// - Si `actual` no esta en la lista, devuelve el ultimo elemento visible.
// - Si `actual` ya es el primero, se mantiene en el primero.
template <typename T>
T anteriorVisible(const std::vector<T>& ordenVisible,
                  const T& actual, const T& vacio) {
    if (ordenVisible.empty()) return vacio;
    auto it = std::find(ordenVisible.begin(), ordenVisible.end(), actual);
    if (it == ordenVisible.end()) return ordenVisible.back();
    if (it == ordenVisible.begin()) return ordenVisible.front();
    return *(it - 1);
}

// Devuelve todos los elementos visibles excluyendo la raiz (y elementos nulos).
template <typename T>
std::vector<T> todosSinRaiz(const std::vector<T>& ordenVisible,
                            const T& raiz, const T& vacio) {
    std::vector<T> out;
    out.reserve(ordenVisible.size());
    for (const T& item : ordenVisible) {
        if (item == vacio || item == raiz) continue;
        out.push_back(item);
    }
    return out;
}

}  // namespace SeleccionArbol

#endif  // GUI_SCENEGUI_SELECCION_ARBOL_H
