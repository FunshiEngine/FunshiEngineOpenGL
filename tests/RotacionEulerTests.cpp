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
// Pruebas de la conversion de la rotacion del Transform (angulo + eje) a los
// angulos de Euler en grados que muestra el Inspector, y de vuelta.

#include <cmath>
#include <iostream>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

#include "../FunshiEngineGL/src/GUI/ObjetosGUI/Transform/RotacionEuler.h"

namespace {
int total = 0;
int fallos = 0;

#define CHECK(cond, msg)                                                      \
    do {                                                                      \
        ++total;                                                              \
        if (!(cond)) {                                                        \
            ++fallos;                                                         \
            std::cout << "FALLO: " << msg << " (linea " << __LINE__ << ")"    \
                      << std::endl;                                           \
        }                                                                     \
    } while (0)

bool cerca(const glm::vec3& a, const glm::vec3& b, float tol = 1e-3f) {
    return glm::all(glm::lessThanEqual(glm::abs(a - b), glm::vec3(tol)));
}

// La matriz que arma el motor: glm::rotate con el angulo en radianes.
glm::mat4 matrizAnguloEje(float angulo, const glm::vec3& eje) {
    return glm::rotate(glm::mat4(1.0f), glm::radians(angulo), glm::normalize(eje));
}

bool mismaMatriz(const glm::mat4& a, const glm::mat4& b) {
    for (int c = 0; c < 4; ++c)
        for (int f = 0; f < 4; ++f)
            if (std::fabs(a[c][f] - b[c][f]) > 1e-4f) return false;
    return true;
}

void sinRotacion() {
    CHECK(cerca(RotacionEuler::aEuler(0.0f, glm::vec3(0, 0, 1)), glm::vec3(0)), "angulo 0 da (0, 0, 0)");
    CHECK(cerca(RotacionEuler::aEuler(45.0f, glm::vec3(0)), glm::vec3(0)), "eje nulo da (0, 0, 0)");
    float angulo = 99.0f;
    glm::vec3 eje(0);
    RotacionEuler::desdeEuler(glm::vec3(0), angulo, eje);
    CHECK(angulo == 0.0f && cerca(eje, glm::vec3(0, 0, 1)), "(0, 0, 0) da angulo 0 y eje Z");
}

void ejesPrincipales() {
    CHECK(cerca(RotacionEuler::aEuler(30.0f, glm::vec3(1, 0, 0)), glm::vec3(30, 0, 0)), "30 grados en X");
    CHECK(cerca(RotacionEuler::aEuler(45.0f, glm::vec3(0, 2, 0)), glm::vec3(0, 45, 0)), "45 en Y con eje sin normalizar");
    CHECK(cerca(RotacionEuler::aEuler(-60.0f, glm::vec3(0, 0, 1)), glm::vec3(0, 0, -60)), "-60 en Z");
}

void idaYVueltaConservaLaRotacion() {
    const glm::vec3 casos[] = {
        {10, 20, 30}, {-45, 15, 170}, {0, 80, 0}, {120, -30, 45}, {-170, 60, -90}, {5, 0, 0},
    };
    for (const glm::vec3& euler : casos) {
        float angulo = 0.0f;
        glm::vec3 eje(0);
        RotacionEuler::desdeEuler(euler, angulo, eje);
        CHECK(std::fabs(glm::length(eje) - 1.0f) < 1e-4f, "el eje sale normalizado");
        CHECK(angulo >= 0.0f && angulo <= 180.0f + 1e-3f, "el angulo es el mas corto");
        // La rotacion que arma el motor con angulo + eje es la de los Euler.
        const glm::mat4 desdeEuler = glm::mat4_cast(glm::quat(glm::radians(euler)));
        CHECK(mismaMatriz(matrizAnguloEje(angulo, eje), desdeEuler),
              "angulo + eje rota igual que los Euler pedidos");
        // Y al volver a Euler se recupera la misma rotacion.
        const glm::vec3 vuelta = RotacionEuler::aEuler(angulo, eje);
        CHECK(mismaMatriz(glm::mat4_cast(glm::quat(glm::radians(vuelta))), desdeEuler),
              "volver a Euler da la misma rotacion");
    }
}

}  // namespace

int main() {
    sinRotacion();
    ejesPrincipales();
    idaYVueltaConservaLaRotacion();
    std::cout << (total - fallos) << "/" << total << " pruebas de rotacion OK" << std::endl;
    return fallos == 0 ? 0 : 1;
}
