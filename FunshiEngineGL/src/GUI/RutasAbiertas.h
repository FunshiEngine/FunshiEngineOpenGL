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
#ifndef RUTASABIERTAS_H
#define RUTASABIERTAS_H

#include <filesystem>
#include <string>

// Comparacion de rutas de archivo con las rutas abiertas en los espacios de
// trabajo (Sprites, Animaciones, Efectos): dos rutas nombran el mismo archivo
// si son iguales como texto o si su forma canonica (weakly_canonical, que
// resuelve enlaces simbolicos) es la misma.
namespace RutasAbiertas {

// Forma canonica de `ruta` con weakly_canonical; vacia si falla.
std::filesystem::path formaCanonica(const std::string& ruta);

// true si `ruta` y `abierta` nombran el mismo archivo. Una ruta abierta vacia
// no coincide con nada.
bool coinciden(const std::string& ruta, const std::string& abierta);

}  // namespace RutasAbiertas

#endif
