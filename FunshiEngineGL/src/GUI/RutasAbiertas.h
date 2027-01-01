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

#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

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

// Llena `formas` con la forma canonica de cada ruta de `rutas`, en el mismo
// orden (para listas que se escanean una vez y se dibujan en cada cuadro).
void calcularFormas(const std::vector<std::string>& rutas,
                    std::vector<std::filesystem::path>& formas);

// Cantidad de formas canonicas calculadas desde que arranco el proceso (cada
// una resuelve la ruta en disco). Sirve para medir cuantas evita la cache.
std::size_t formasCalculadas() noexcept;

// Forma canonica de la ruta abierta en un espacio de trabajo: se calcula una
// vez y se reutiliza mientras la ruta sea la misma.
class FormaCacheada {
public:
    const std::filesystem::path& de(const std::string& ruta);

private:
    std::string ruta_;
    std::filesystem::path forma_;
    bool calculada_ = false;
};

// Igual que coinciden(), con la forma canonica de `ruta` ya calculada y la de
// `abierta` sacada de su cache.
bool coinciden(const std::string& ruta, const std::filesystem::path& formaRuta,
               const std::string& abierta, FormaCacheada& formaAbierta);

// Una consulta compara una ruta con una o varias rutas abiertas con la misma
// regla que coinciden(): la forma canonica de la ruta consultada se calcula
// como mucho una vez y la de cada ruta abierta sale de su FormaCacheada.
class Consulta {
public:
    explicit Consulta(const std::string& ruta) : ruta_(ruta) {}
    bool coincide(const std::string& abierta, FormaCacheada& formaAbierta);

private:
    const std::string& ruta_;
    std::filesystem::path forma_;
    bool calculada_ = false;
};

}  // namespace RutasAbiertas

#endif
