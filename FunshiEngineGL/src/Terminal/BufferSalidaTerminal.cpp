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
#include "BufferSalidaTerminal.h"

#include <algorithm>
#include <cstring>

namespace {
// Tamano inicial del anillo: crece duplicandose hasta la capacidad.
constexpr std::size_t kCapacidadInicial = 4096;
// Al extraer, un anillo mas grande que esto se libera: la salida que se lee
// cuadro a cuadro es chica y no necesita retener el MiB.
constexpr std::size_t kCapacidadRetenida = 64 * 1024;

bool esContinuacionUtf8(char c) {
    return (static_cast<unsigned char>(c) & 0xC0) == 0x80;
}
}  // namespace

BufferSalidaTerminal::BufferSalidaTerminal(std::size_t maximo)
    : maximo_(std::max<std::size_t>(1, maximo)),
      capacidad_(std::max<std::size_t>(1, maximo) + kRetrocesoMaximo) {}

char BufferSalidaTerminal::byteEn(std::uint64_t posicion) const {
    return anillo_[static_cast<std::size_t>((posicion - origen_) % anillo_.size())];
}

void BufferSalidaTerminal::copiarDesde(std::uint64_t posicion, const char* datos,
                                       std::size_t cantidad) {
    const std::size_t tam = anillo_.size();
    std::size_t indice = static_cast<std::size_t>((posicion - origen_) % tam);
    while (cantidad > 0) {
        const std::size_t tramo = std::min(cantidad, tam - indice);
        std::memcpy(anillo_.data() + indice, datos, tramo);
        datos += tramo;
        cantidad -= tramo;
        indice = 0;
    }
}

// Crece hasta `necesaria` (acotada a la capacidad) dejando lo guardado al
// principio del anillo nuevo.
void BufferSalidaTerminal::asegurarCapacidad(std::size_t necesaria) {
    necesaria = std::min(necesaria, capacidad_);
    if (anillo_.size() >= necesaria) return;
    std::size_t nuevo = std::max(kCapacidadInicial, anillo_.size() * 2);
    nuevo = std::min(capacidad_, std::max(nuevo, necesaria));
    std::vector<char> otro(nuevo);
    const std::size_t guardados = tamano();
    for (std::size_t i = 0; i < guardados; ++i) otro[i] = byteEn(inicio_ + i);
    movidos_ += guardados;
    anillo_.swap(otro);
    origen_ = inicio_;
}

void BufferSalidaTerminal::agregar(const char* datos, std::size_t cantidad) {
    if (cantidad == 0) return;
    const std::uint64_t inicioPrevio = inicio_;
    const std::uint64_t finNuevo = fin_ + cantidad;
    const std::uint64_t total = finNuevo - inicioPrevio;
    asegurarCapacidad(total > capacidad_ ? capacidad_ : static_cast<std::size_t>(total));

    // Solo entran los ultimos bytes que caben: los anteriores quedarian pisados.
    const std::size_t escritos = std::min(cantidad, anillo_.size());
    copiarDesde(finNuevo - escritos, datos + (cantidad - escritos), escritos);
    fin_ = finNuevo;
    if (fin_ - inicio_ > anillo_.size()) inicio_ = fin_ - anillo_.size();

    if (total > maximo_) {
        std::uint64_t corte = fin_ - maximo_;
        std::size_t retroceso = 0;
        while (corte > inicioPrevio && retroceso < kRetrocesoMaximo &&
               esContinuacionUtf8(byteEn(corte - 1))) {
            --corte;
            ++retroceso;
        }
        inicio_ = corte;
    }
}

std::string BufferSalidaTerminal::extraer() {
    std::string resultado;
    if (vacio()) return resultado;
    const std::size_t guardados = tamano();
    resultado.resize(guardados);
    const std::size_t tam = anillo_.size();
    const std::size_t indice = static_cast<std::size_t>((inicio_ - origen_) % tam);
    const std::size_t primero = std::min(guardados, tam - indice);
    std::memcpy(&resultado[0], anillo_.data() + indice, primero);
    if (primero < guardados)
        std::memcpy(&resultado[primero], anillo_.data(), guardados - primero);
    inicio_ = fin_;
    if (anillo_.size() > kCapacidadRetenida) {
        std::vector<char>().swap(anillo_);
        origen_ = fin_;
    }
    return resultado;
}
