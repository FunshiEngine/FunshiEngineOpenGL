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
#ifndef ROTACIONEULER_H
#define ROTACIONEULER_H

#include <glm/glm.hpp>

// El Transform guarda la rotacion como angulo (grados) + eje; el inspector la
// muestra como tres angulos de Euler en grados (X, Y, Z), que es como se
// piensa una rotacion al editarla a mano. Estas funciones pasan de una forma
// a la otra con la misma convencion que glm::quat(vec3) / glm::eulerAngles.
namespace RotacionEuler {

// Angulo + eje -> Euler en grados. Un eje nulo o un angulo nulo dan (0, 0, 0).
glm::vec3 aEuler(float anguloGrados, const glm::vec3& eje);

// Euler en grados -> angulo (grados) + eje normalizado. Sin rotacion devuelve
// angulo 0 y eje Z.
void desdeEuler(const glm::vec3& eulerGrados, float& anguloGrados, glm::vec3& eje);

}  // namespace RotacionEuler

#endif
