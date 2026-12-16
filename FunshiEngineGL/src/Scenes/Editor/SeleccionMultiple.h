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
#ifndef SCENES_EDITOR_SELECCION_MULTIPLE_H
#define SCENES_EDITOR_SELECCION_MULTIPLE_H

#include <algorithm>
#include <cstddef>
#include <vector>

// Operaciones puras de seleccion multiple (sin ImGui ni OpenGL) para poder
// probar rangos, alternancia y deduplicacion de subarboles en pruebas headless.
namespace SeleccionMultiple {

template <typename T>
bool contiene(const std::vector<T>& lista, const T& valor) {
    return std::find(lista.begin(), lista.end(), valor) != lista.end();
}

template <typename T>
void agregar(std::vector<T>& lista, const T& valor) {
    if (!contiene(lista, valor)) lista.push_back(valor);
}

template <typename T>
bool quitar(std::vector<T>& lista, const T& valor) {
    auto it = std::find(lista.begin(), lista.end(), valor);
    if (it == lista.end()) return false;
    lista.erase(it);
    return true;
}

// Alterna la pertenencia de `valor`: devuelve true si quedo agregado.
template <typename T>
bool alternar(std::vector<T>& lista, const T& valor) {
    if (quitar(lista, valor)) return false;
    lista.push_back(valor);
    return true;
}

// Calcula el rango inclusivo entre `ancla` y `destino` siguiendo `ordenVisible`
// (en cualquiera de las dos direcciones). Si `ancla` no aparece en la lista,
// devuelve solo `{destino}` si `destino` es valido.
template <typename T>
std::vector<T> calcularRango(const std::vector<T>& ordenVisible,
                             const T& ancla, const T& destino) {
    auto itDest = std::find(ordenVisible.begin(), ordenVisible.end(), destino);
    if (itDest == ordenVisible.end()) return {};
    auto itAncla = std::find(ordenVisible.begin(), ordenVisible.end(), ancla);
    if (itAncla == ordenVisible.end()) return {destino};

    std::vector<T> rango;
    if (itAncla <= itDest) {
        rango.assign(itAncla, itDest + 1);
    } else {
        rango.assign(itDest, itAncla + 1);
    }
    return rango;
}

// Filtra elementos cuyo ancestro ya esta en `seleccion` para que operaciones en
// lote (borrar, reparentar, duplicar) actuen solo sobre las cimas de subarbol.
template <typename T, typename EsDescendienteFn>
std::vector<T> filtrarRaices(const std::vector<T>& seleccion,
                             EsDescendienteFn&& esDescendiente) {
    std::vector<T> raices;
    raices.reserve(seleccion.size());
    for (const T& candidato : seleccion) {
        bool cubierto = false;
        for (const T& otro : seleccion) {
            if (otro == candidato) continue;
            if (esDescendiente(candidato, otro)) {
                cubierto = true;
                break;
            }
        }
        if (!cubierto && !contiene(raices, candidato)) {
            raices.push_back(candidato);
        }
    }
    return raices;
}

}  // namespace SeleccionMultiple

#endif  // SCENES_EDITOR_SELECCION_MULTIPLE_H
