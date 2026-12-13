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
#ifndef MIGASRUTA_H
#define MIGASRUTA_H

#include <string>
#include <vector>

#include "../../Herramientas/PathUtils.h"

// Partes de la ruta que muestra el panel Contenido: la carpeta raiz del
// proyecto y cada subcarpeta hasta la abierta, con la ruta completa de cada
// una para poder volver a ella con un clic.
//
// `raiz` es la ruta completa de la carpeta raiz del proyecto y `nombreRaiz` el
// nombre que se muestra para ella. Si `actual` no esta dentro de la raiz se
// devuelve solo su ultimo nombre (no hay a donde volver).
namespace MigasRuta {

struct Parte {
    std::string nombre;
    std::string ruta;
};

inline std::string sinSeparadorFinal(std::string ruta) {
    while (ruta.size() > 1 && esSeparadorPath(ruta.back())) ruta.pop_back();
    return ruta;
}

inline std::vector<Parte> partes(const std::string& raiz, const std::string& nombreRaiz,
                                 const std::string& actual) {
    std::vector<Parte> resultado;
    const std::string base = sinSeparadorFinal(raiz);
    const std::string abierta = sinSeparadorFinal(actual);
    const bool dentro = !base.empty() && rutaBajo(abierta, base);
    if (!dentro) {
        const std::string::size_type sep = indiceSeparadorFinal(abierta);
        resultado.push_back({sep == std::string::npos ? abierta : abierta.substr(sep + 1), abierta});
        return resultado;
    }
    resultado.push_back({nombreRaiz, base});
    std::string acumulada = base;
    std::string::size_type inicio = base.size();
    while (inicio < abierta.size()) {
        while (inicio < abierta.size() && esSeparadorPath(abierta[inicio]))
            ++inicio;
        std::string::size_type fin = inicio;
        while (fin < abierta.size() && !esSeparadorPath(abierta[fin])) ++fin;
        if (fin > inicio) {
            acumulada = abierta.substr(0, fin);
            resultado.push_back({abierta.substr(inicio, fin - inicio), acumulada});
        }
        inicio = fin;
    }
    return resultado;
}

}  // namespace MigasRuta

#endif
