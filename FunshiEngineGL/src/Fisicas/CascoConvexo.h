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
#ifndef FISICAS_CASCOCONVEXO_H
#define FISICAS_CASCOCONVEXO_H

#include <memory>
#include <vector>

#include "../Matematicas/StructVec3.h"

class btConvexHullShape;

namespace Fisicas {

// Mas vertices que esto en un casco ya optimizado se simplifican (si el
// proyecto lo pide): la consulta de contacto recorre todos los puntos.
constexpr int kMaxPuntosCasco = 64;

// Casco convexo de los vertices de una malla para un MallaCollider. Siempre
// quedan solo los vertices del casco (los duplicados de costura y los puntos
// interiores no cambian la forma y encarecen cada consulta). Con
// `simplificar`, un casco de mas de kMaxPuntosCasco puntos se reemplaza por
// uno aproximado de pocas caras. nullptr con menos de 4 vertices.
std::unique_ptr<btConvexHullShape> crearCascoConvexo(const std::vector<vec3>& vertices,
                                                     bool simplificar);

}  // namespace Fisicas

#endif
