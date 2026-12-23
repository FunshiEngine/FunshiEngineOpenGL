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
#ifndef RESOLUCIONEFECTOS_H
#define RESOLUCIONEFECTOS_H

#include <string>
#include <vector>

#include <glm/glm.hpp>

#include "funshi/escena/Componentes.h"

namespace Rendering {

// Decide que efectos de pantalla de componente se ven en este frame y con
// que intensidad. No sabe de GL ni de objetos: recibe los datos de cada
// componente, su matriz de mundo y su estado de juego (peso y tiempo), asi se
// prueba sin escena.
//
//  - Modo Camara: se ve si no nombra camara o si nombra a la que dibuja.
//  - Modo Zona: se ve con la camara dentro de la caja o esfera (el Transform
//    del objeto por `tamano`); afuera baja de 1 a 0 en `distanciaMezcla`.
//  - El peso va hacia ese objetivo en `fundidoEntrada` / `fundidoSalida`
//    segundos (el primer frame salta directo).
//  - Si dos componentes usan el mismo shader, gana la mayor prioridad.
//  - La cadena se ordena por `orden`, despues por prioridad (mayor primero) y
//    despues por aparicion.
struct FuenteEfecto {
    const funshi::escena::EfectoPantalla* datos = nullptr;
    glm::mat4 mundo{1.0f};
    // Estado del componente: entra y sale actualizado.
    float* peso = nullptr;
    bool* pesoIniciado = nullptr;
    float* tiempoVisible = nullptr;
};

struct EfectoResuelto {
    std::string archivo;
    float intensidad = 0.0f;
    float tiempoEfecto = 0.0f;
    const std::vector<funshi::escena::ParametroEfecto>* uniformes = nullptr;
    int orden = 0;
    int prioridad = 0;
};

struct VistaEfectos {
    glm::vec3 posicionCamara{0.0f};
    // Nombre del objeto camara que dibuja ("" si no hay).
    std::string camara;
    // Vista del editor: solo los efectos con previsualizarEnEditor.
    bool vistaEditor = false;
    float dt = 0.0f;
};

// Distancia (en unidades del mundo) del punto a la zona; 0 adentro.
float distanciaZona(const funshi::escena::EfectoPantalla& datos, const glm::mat4& mundo,
                    const glm::vec3& punto);
// Peso objetivo (0 a 1) del efecto para esa vista, antes de los fundidos.
float pesoObjetivo(const funshi::escena::EfectoPantalla& datos, const glm::mat4& mundo,
                   const VistaEfectos& vista);
// Resuelve todas las fuentes: actualiza su estado y devuelve la cadena.
std::vector<EfectoResuelto> resolverEfectos(std::vector<FuenteEfecto>& fuentes,
                                            const VistaEfectos& vista);

}  // namespace Rendering

#endif  // RESOLUCIONEFECTOS_H
