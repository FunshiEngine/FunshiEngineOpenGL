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
// Oclusion Hi-Z en CPU (PiramideProfundidad): vive con las pruebas del
// descarte de objetos (frustum, distancia y tamano) de SombrasTests3.
#include "SombrasTestsDetalle.h"
#include "../FunshiEngineGL/src/Rendering/Escena/PiramideProfundidad.h"

#include <glm/gtc/matrix_transform.hpp>

using Rendering::PiramideProfundidad;

namespace {

// Camara en el origen mirando a -Z, 60 grados, 2:1.
glm::mat4 vistaProyeccionPrueba() {
    const glm::mat4 p = glm::perspective(glm::radians(60.0f), 2.0f, 0.1f, 100.0f);
    const glm::mat4 v = glm::lookAt(glm::vec3(0.0f), glm::vec3(0, 0, -1), glm::vec3(0, 1, 0));
    return p * v;
}

float profundidadA(const glm::mat4& vp, float z) {
    const glm::vec4 c = vp * glm::vec4(0.0f, 0.0f, z, 1.0f);
    return (c.z / c.w) * 0.5f + 0.5f;
}

// Pared a 10 m: en toda la pantalla, o solo en la mitad izquierda.
PiramideProfundidad piramideConPared(bool soloIzquierda) {
    const glm::mat4 vp = vistaProyeccionPrueba();
    const float pared = profundidadA(vp, -10.0f);
    const int ancho = 64, alto = 32;
    std::vector<float> d(static_cast<std::size_t>(ancho * alto), 1.0f);
    for (int y = 0; y < alto; ++y)
        for (int x = 0; x < ancho; ++x)
            if (!soloIzquierda || x < ancho / 2) d[static_cast<std::size_t>(y * ancho + x)] = pared;
    PiramideProfundidad p;
    p.fijar(std::move(d), ancho, alto, vp);
    return p;
}

}  // namespace

void testOclusionHiZ() {
    PiramideProfundidad vacia;
    CHECK(!vacia.tapada(glm::vec3(-1, -1, -30), glm::vec3(1, 1, -29)),
          "sin piramide nada esta tapado");

    const PiramideProfundidad pared = piramideConPared(false);
    CHECK(pared.valida() && pared.ancho() == 64 && pared.alto() == 32, "piramide armada");
    CHECK(pared.tapada(glm::vec3(-1, -1, -21), glm::vec3(1, 1, -19)),
          "una caja detras de la pared esta tapada");
    CHECK(!pared.tapada(glm::vec3(-1, -1, -6), glm::vec3(1, 1, -4)),
          "una caja delante de la pared se ve");
    CHECK(!pared.tapada(glm::vec3(-1, -1, -12), glm::vec3(1, 1, -8)),
          "una caja que atraviesa la pared se ve");
    CHECK(!pared.tapada(glm::vec3(-1, -1, -1), glm::vec3(1, 1, 1)),
          "una caja que envuelve la camara se ve");
    CHECK(!pared.tapada(glm::vec3(-1, -1, 4), glm::vec3(1, 1, 6)),
          "una caja detras de la camara la decide el frustum");

    const PiramideProfundidad mitad = piramideConPared(true);
    CHECK(mitad.tapada(glm::vec3(-12, -1, -21), glm::vec3(-10, 1, -19)),
          "detras de la mitad tapada no se ve");
    CHECK(!mitad.tapada(glm::vec3(10, -1, -21), glm::vec3(12, 1, -19)),
          "detras de la mitad libre se ve");
    CHECK(!mitad.tapada(glm::vec3(-2, -1, -21), glm::vec3(2, 1, -19)),
          "una caja que asoma por la mitad libre se ve");

    PiramideProfundidad rota;
    rota.fijar(std::vector<float>(10, 0.5f), 64, 32, vistaProyeccionPrueba());
    CHECK(!rota.valida(), "un nivel 0 de tamano equivocado no arma piramide");

    bool conservador = true;
    for (float d : {0.0f, 0.25f, 0.5f, 0.999f, 0.9999999f, 1.0f}) {
        std::uint8_t c[4];
        PiramideProfundidad::empacar(d, c);
        const float r = PiramideProfundidad::desempacar(c);
        if (r < d || r - d > 1e-6f) conservador = false;
    }
    CHECK(conservador, "empacar en 24 bits redondea hacia lejos y casi no pierde");
}
