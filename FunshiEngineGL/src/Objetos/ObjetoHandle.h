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
#ifndef OBJETO_HANDLE_H
#define OBJETO_HANDLE_H

#include <cstdint>

// Identificador de runtime inmutable y monotono de un GameObject.
// No se serializa ni reutiliza al borrar, recargar escena o ejecutar Undo/Redo.
struct ObjetoHandle {
    std::uint64_t valor = 0u;

    constexpr bool valido() const noexcept { return valor != 0u; }
    constexpr explicit operator bool() const noexcept { return valor != 0u; }
    constexpr bool operator==(const ObjetoHandle& otro) const noexcept {
        return valor == otro.valor;
    }
    constexpr bool operator!=(const ObjetoHandle& otro) const noexcept {
        return valor != otro.valor;
    }
};

#endif // OBJETO_HANDLE_H
