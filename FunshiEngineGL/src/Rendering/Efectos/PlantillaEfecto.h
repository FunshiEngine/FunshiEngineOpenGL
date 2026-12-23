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
#ifndef PLANTILLAEFECTO_H
#define PLANTILLAEFECTO_H

#include <cstdint>
#include <string>
#include <vector>

// Piezas del taller de efectos que no dependen de GL ni de la interfaz.
namespace Rendering {

// Fragment de un efecto nuevo: incluye efecto_comun, mezcla con uIntensidad
// y trae un uniform de color de ejemplo.
std::string plantillaEfecto();

// Nombre de archivo valido para un efecto nuevo ("Mi efecto" ->
// "Mi_efecto.frag"; "" si no queda ningun caracter valido).
std::string nombreArchivoEfecto(const std::string& nombre);

// Patron de prueba RGBA: degrade, damero y circulos de color, para ver tonos,
// bordes y contraste.
std::vector<std::uint8_t> patronPruebaEfecto(int ancho, int alto);

}  // namespace Rendering

#endif  // PLANTILLAEFECTO_H
