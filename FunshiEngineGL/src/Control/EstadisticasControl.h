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
#ifndef ESTADISTICASCONTROL_H
#define ESTADISTICASCONTROL_H

#include <nlohmann/json.hpp>

namespace Rendering {
struct EstadisticasCuadro;
class Estadisticas;
}

namespace ControlEditor {

// Un cuadro de estadisticas en JSON (claves en ingles, como el resto del
// protocolo).
nlohmann::json cuadroJson(const Rendering::EstadisticasCuadro& c);

// Resultado del comando `stats`: el ultimo cuadro, el promedio y cuantos
// cuadros entran en el promedio.
nlohmann::json estadisticasJson(const Rendering::Estadisticas& e);

}  // namespace ControlEditor

#endif  // ESTADISTICASCONTROL_H
