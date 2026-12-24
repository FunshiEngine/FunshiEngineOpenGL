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
#ifndef RENDERING_PIRAMIDE_PROFUNDIDAD_H
#define RENDERING_PIRAMIDE_PROFUNDIDAD_H

#include <cstdint>
#include <vector>

#include <glm/glm.hpp>

// Oclusion Hi-Z en CPU: la profundidad de un cuadro ya dibujado, reducida a
// pocos pixeles (cada uno guarda la profundidad MAS LEJANA de su bloque de
// pantalla) y armada en niveles de mitad de tamano. Una caja esta tapada si
// su punto mas cercano queda detras de lo mas lejano que se dibujo en todos
// los pixeles que cubre. Sin GL: la GPU arma el nivel 0 y lo entrega empacado
// en RGBA8 (ver empacar/desempacar).
namespace Rendering {

class PiramideProfundidad {
public:
    // nivel0: ancho * alto profundidades de ventana (0 = cerca, 1 = lejos),
    // filas de abajo hacia arriba como las lee OpenGL. vistaProyeccion: la de
    // la pasada que dejo esa profundidad.
    void fijar(std::vector<float> nivel0, int ancho, int alto,
               const glm::mat4& vistaProyeccion);
    void invalidar();
    bool valida() const noexcept { return !niveles_.empty(); }
    const glm::mat4& vistaProyeccion() const noexcept { return vistaProyeccion_; }
    int ancho() const noexcept { return valida() ? tamanos_[0].x : 0; }
    int alto() const noexcept { return valida() ? tamanos_[0].y : 0; }

    // true solo si la caja (en el mundo) queda tapada por completo segun la
    // profundidad guardada. Ante cualquier duda (cruza el plano de la camara,
    // sale de la pantalla, sin piramide) dice que no.
    bool tapada(const glm::vec3& minimo, const glm::vec3& maximo) const;

    // 24 bits en RGB, redondeando hacia lejos (conservador): lo mismo hace el
    // shader de reduccion.
    static void empacar(float profundidad, std::uint8_t rgba[4]);
    static float desempacar(const std::uint8_t rgba[4]);

private:
    float maximoEn(int nivel, int x0, int y0, int x1, int y1) const;

    std::vector<std::vector<float>> niveles_;
    std::vector<glm::ivec2> tamanos_;
    glm::mat4 vistaProyeccion_{1.0f};
};

}  // namespace Rendering

#endif
