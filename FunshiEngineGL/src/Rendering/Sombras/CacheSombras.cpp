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
#include "CacheSombras.h"

#include <cstring>

namespace Rendering {

void FirmaSombra::agregar(std::uint64_t valor) noexcept {
    // Mezcla de 64 bits (splitmix): el orden de los valores importa.
    valor_ ^= valor + 0x9e3779b97f4a7c15ull + (valor_ << 6) + (valor_ >> 2);
    valor_ = (valor_ ^ (valor_ >> 30)) * 0xbf58476d1ce4e5b9ull;
    valor_ = (valor_ ^ (valor_ >> 27)) * 0x94d049bb133111ebull;
    valor_ ^= valor_ >> 31;
}

void FirmaSombra::agregar(const float* valores, int cantidad) noexcept {
    for (int i = 0; i < cantidad; ++i) {
        std::uint32_t bits = 0;
        std::memcpy(&bits, &valores[i], sizeof(bits));
        agregar(static_cast<std::uint64_t>(bits));
    }
}

void FirmaSombra::agregar(const void* puntero) noexcept {
    agregar(static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(puntero)));
}

bool CacheSombras::vigente(int slot, const FirmaSombra& firma) const noexcept {
    if (slot < 0 || !firma.valida()) return false;
    const auto i = static_cast<std::size_t>(slot);
    return i < slots_.size() && slots_[i].valido && slots_[i].firma == firma.valor();
}

void CacheSombras::recordar(int slot, const FirmaSombra& firma) {
    if (slot < 0) return;
    const auto i = static_cast<std::size_t>(slot);
    if (i >= slots_.size()) slots_.resize(i + 1);
    slots_[i].valido = firma.valida();
    slots_[i].firma = firma.valor();
}

void CacheSombras::olvidar(int slot) noexcept {
    if (slot >= 0 && static_cast<std::size_t>(slot) < slots_.size())
        slots_[static_cast<std::size_t>(slot)].valido = false;
}

void CacheSombras::olvidarDesde(int slot) noexcept {
    if (slot < 0) slot = 0;
    if (static_cast<std::size_t>(slot) < slots_.size())
        slots_.resize(static_cast<std::size_t>(slot));
}

}  // namespace Rendering
