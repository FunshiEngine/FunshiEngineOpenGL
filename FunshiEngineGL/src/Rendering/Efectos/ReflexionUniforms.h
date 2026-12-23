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
#ifndef REFLEXIONUNIFORMS_H
#define REFLEXIONUNIFORMS_H

#include <string>
#include <vector>

#include "funshi/escena/Componentes.h"

namespace Rendering {

// Uniforms propios de un fragment de efecto, leidos del fuente (sin GL): las
// lineas `uniform <tipo> <nombre>;` con tipo float, vec2, vec3, vec4 o
// sampler2D. Los que pone el motor (uEscena, uResolucion, uTiempo,
// uTiempoEfecto, uIntensidad, uParametros) no se listan. Un vec4 con
// "color" en el comentario de su linea se edita como color:
//     uniform vec4 uTinte;   // color del tinte
struct UniformEfecto {
    std::string nombre;
    std::uint8_t tipo = funshi::escena::ParametroEfecto::Flotante;
};

std::vector<UniformEfecto> reflejarUniforms(const std::string& fuente);

// Deja `parametros` con los uniforms reflejados, en su orden: conserva el
// valor de los que ya estaban con el mismo nombre y tipo, y los nuevos
// arrancan en 0 (los colores en blanco). Devuelve true si cambio algo.
bool sincronizarParametros(const std::vector<UniformEfecto>& uniforms,
                           std::vector<funshi::escena::ParametroEfecto>& parametros);

}  // namespace Rendering

#endif  // REFLEXIONUNIFORMS_H
