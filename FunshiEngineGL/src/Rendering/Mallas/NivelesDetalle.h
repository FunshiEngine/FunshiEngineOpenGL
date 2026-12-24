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
#ifndef RENDERING_MALLAS_NIVELESDETALLE_H
#define RENDERING_MALLAS_NIVELESDETALLE_H

#include <cstddef>
#include <vector>

struct Mesh;

namespace Rendering {

// Rango de indices (en el EBO de la malla) que dibuja una region.
struct RangoIndices {
    unsigned int inicio = 0;
    unsigned int cantidad = 0;
};

// Un nivel de detalle: un rango por region de la malla (en el mismo orden que
// Mesh::subMallas, o uno solo si la malla no tiene regiones).
struct NivelDetalle {
    std::vector<RangoIndices> regiones;
    std::size_t triangulos = 0;
};

struct NivelesDetalle {
    // [0] es la malla original; los siguientes, cada vez mas simples. Todos
    // usan los mismos vertices: solo cambian los indices.
    std::vector<NivelDetalle> niveles;
    // Indices de los niveles simplificados, para poner en el EBO despues de
    // los de la malla (los rangos ya cuentan con ese desplazamiento).
    std::vector<unsigned int> indicesExtra;
};

constexpr std::size_t kTriangulosMinimosLod = 512;
constexpr int kMaxNivelesDetalle = 4;

// Arma los niveles simplificados de una malla (meshoptimizer, bordes fijos
// para que no se abran grietas entre regiones ni en las costuras). Una malla
// chica o con huesos devuelve solo el nivel 0.
NivelesDetalle generarNivelesDetalle(const Mesh& malla);

// Nivel para un objeto que ocupa `fraccionPantalla` del alto de la pantalla
// (diametro de su esfera). `sesgo` > 1 baja antes el detalle. Acotado a
// [0, cantidadNiveles - 1].
int elegirNivelDetalle(float fraccionPantalla, float sesgo, int cantidadNiveles);

}  // namespace Rendering

#endif
