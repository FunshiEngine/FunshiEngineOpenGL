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
#ifndef RENDERING_SOMBRAS_CACHESOMBRAS_H
#define RENDERING_SOMBRAS_CACHESOMBRAS_H

#include <cstddef>
#include <cstdint>
#include <vector>

namespace Rendering {

// Firma de todo lo que entra en un mapa de sombra: matrices de la luz, cada
// malla y terreno que toca su volumen, resolucion y textura del mapa. Dos
// firmas iguales dibujan exactamente la misma profundidad.
class FirmaSombra {
public:
    void agregar(std::uint64_t valor) noexcept;
    void agregar(const float* valores, int cantidad) noexcept;
    void agregar(const void* puntero) noexcept;
    // Algo del mapa cambia solo (un modelo animado): no se puede guardar.
    void invalidar() noexcept { valida_ = false; }
    bool valida() const noexcept { return valida_; }
    std::uint64_t valor() const noexcept { return valor_; }

private:
    std::uint64_t valor_ = 1469598103934665603ull;
    bool valida_ = true;
};

// Lo que tiene dibujado cada slot de mapa de sombra. Un slot cuya firma no
// cambio no hace falta volver a dibujarlo.
class CacheSombras {
public:
    // true si el slot ya tiene dibujado exactamente esto.
    bool vigente(int slot, const FirmaSombra& firma) const noexcept;
    // El slot quedo dibujado con esta firma (una invalida lo olvida).
    void recordar(int slot, const FirmaSombra& firma);
    void olvidar(int slot) noexcept;
    void olvidarDesde(int slot) noexcept;
    void olvidarTodo() noexcept { slots_.clear(); }

private:
    struct Slot {
        bool valido = false;
        std::uint64_t firma = 0;
    };
    std::vector<Slot> slots_;
};

}  // namespace Rendering

#endif
