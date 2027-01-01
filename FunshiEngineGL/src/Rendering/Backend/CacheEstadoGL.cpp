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
#include "CacheEstadoGL.h"

#include <cstddef>

namespace Rendering {
namespace Backend {

void CacheEstadoGL::invalidar() {
    programa_ = -1;
    mezcla_ = -1;
    funcionMezcla_ = -1;
    pruebaProfundidad_ = -1;
    mascaraProfundidad_ = -1;
    desplazamiento_ = -1;
    valoresConocidos_ = false;
    unidadActiva_ = -1;
    for (auto& unidad : texturas_)
        for (std::int64_t& nombre : unidad) nombre = -1;
}

bool CacheEstadoGL::cambiarBool(int& anotado, bool valor) {
    const int nuevo = valor ? 1 : 0;
    if (anotado == nuevo) return false;
    anotado = nuevo;
    return true;
}

bool CacheEstadoGL::programa(std::uint32_t nombre) {
    const auto nuevo = static_cast<std::int64_t>(nombre);
    if (programa_ == nuevo) return false;
    programa_ = nuevo;
    return true;
}

void CacheEstadoGL::programaBorrado(std::uint32_t nombre) {
    if (programa_ == static_cast<std::int64_t>(nombre)) programa_ = -1;
}

bool CacheEstadoGL::mezcla(bool activa) { return cambiarBool(mezcla_, activa); }

bool CacheEstadoGL::funcionMezcla(int modo) {
    if (funcionMezcla_ == modo) return false;
    funcionMezcla_ = modo;
    return true;
}

bool CacheEstadoGL::pruebaProfundidad(bool activa) {
    return cambiarBool(pruebaProfundidad_, activa);
}

bool CacheEstadoGL::mascaraProfundidad(bool escribe) {
    return cambiarBool(mascaraProfundidad_, escribe);
}

bool CacheEstadoGL::desplazamiento(bool activo) { return cambiarBool(desplazamiento_, activo); }

bool CacheEstadoGL::valoresDesplazamiento(float factor, float unidades) {
    if (valoresConocidos_ && factor_ == factor && unidades_ == unidades) return false;
    valoresConocidos_ = true;
    factor_ = factor;
    unidades_ = unidades;
    return true;
}

bool CacheEstadoGL::unidadActiva(int unidad) {
    if (unidadActiva_ == unidad) return false;
    unidadActiva_ = unidad;
    return true;
}

bool CacheEstadoGL::textura(ObjetivoTextura objetivo, std::uint32_t nombre) {
    if (unidadActiva_ < 0 || unidadActiva_ >= kUnidades) return true;
    std::int64_t& anotado =
        texturas_[unidadActiva_][static_cast<std::size_t>(objetivo)];
    const auto nuevo = static_cast<std::int64_t>(nombre);
    if (anotado == nuevo) return false;
    anotado = nuevo;
    return true;
}

void CacheEstadoGL::texturaBorrada(std::uint32_t nombre) {
    const auto borrado = static_cast<std::int64_t>(nombre);
    for (auto& unidad : texturas_)
        for (std::int64_t& anotado : unidad)
            if (anotado == borrado) anotado = -1;
}

}  // namespace Backend
}  // namespace Rendering
