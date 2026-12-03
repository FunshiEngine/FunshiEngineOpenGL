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
#ifndef TERRENO_TESTS_DETALLE_H
#define TERRENO_TESTS_DETALLE_H

// Lo que comparten las unidades de terreno-tests: el contador de
// comprobaciones y las pruebas de cada unidad.

#include <cmath>
#include <cstdio>
#include <filesystem>

namespace terreno_tests {

inline int total = 0;
inline int fallos = 0;

inline void check(bool ok, const char* que) {
    ++total;
    if (!ok) {
        ++fallos;
        std::printf("FALLA: %s\n", que);
    }
}

inline bool casi(float a, float b, float tol = 1e-3f) { return std::fabs(a - b) <= tol; }

// TerrenoTestsPinceles.cpp: registro de regiones, pinceles, rayo, trazo y
// deshacer, y la colision que sigue a los pinceles.
void pinceles(const std::filesystem::path& dir);

// TerrenoTestsCapas.cpp: lista de capas sin cupo fijo, sus canales, la escena,
// el deshacer y la propiedad JSON.
void capas(const std::filesystem::path& dir);

// TerrenoTestsResolucion.cpp: cambiar la cantidad de vertices de un terreno
// existente, su deshacer y la propiedad resolution.
void vertices(const std::filesystem::path& dir);

}  // namespace terreno_tests

#endif  // TERRENO_TESTS_DETALLE_H
