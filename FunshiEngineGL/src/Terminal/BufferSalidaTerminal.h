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
#ifndef BUFFER_SALIDA_TERMINAL_H
#define BUFFER_SALIDA_TERMINAL_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Salida de la terminal que todavia no se leyo, acotada a los ultimos
// `maximo` bytes. Es un anillo: con el buffer lleno, cada bloque nuevo pisa
// los bytes mas viejos sin desplazar el resto, asi que dejar la salida sin
// leer (la ventana de la terminal cerrada) no copia el buffer entero por cada
// bloque que llega.
//
// Regla del recorte: al pasarse de `maximo`, el primer byte que se conserva
// es el que queda a `maximo` bytes del final; si los bytes que lo preceden son
// de continuacion UTF-8 (0x80-0xBF), el corte retrocede sobre ellos, hasta
// tres, y se conservan tambien. extraer() devuelve lo guardado en orden y deja
// el buffer vacio.
class BufferSalidaTerminal {
public:
    static constexpr std::size_t kMaximoPorDefecto = 1024 * 1024;
    // Bytes de continuacion que el corte puede conservar por delante de los
    // ultimos `maximo` (un codepoint UTF-8 tiene a lo sumo tres).
    static constexpr std::size_t kRetrocesoMaximo = 3;

    explicit BufferSalidaTerminal(std::size_t maximo = kMaximoPorDefecto);

    void agregar(const char* datos, std::size_t cantidad);
    std::string extraer();

    std::size_t tamano() const noexcept {
        return static_cast<std::size_t>(fin_ - inicio_);
    }
    bool vacio() const noexcept { return fin_ == inicio_; }
    std::size_t maximo() const noexcept { return maximo_; }
    // Bytes copiados dentro del buffer al crecer (sin contar los que entran
    // con agregar ni los que salen con extraer).
    std::uint64_t bytesMovidos() const noexcept { return movidos_; }

private:
    void asegurarCapacidad(std::size_t necesaria);
    char byteEn(std::uint64_t posicion) const;
    void copiarDesde(std::uint64_t posicion, const char* datos, std::size_t cantidad);

    std::size_t maximo_;
    // Capacidad del anillo lleno: maximo_ mas el retroceso del corte.
    std::size_t capacidad_;
    std::vector<char> anillo_;
    // Posiciones absolutas en el flujo: [inicio_, fin_) es lo guardado y
    // origen_ es la posicion que cae en anillo_[0].
    std::uint64_t inicio_ = 0;
    std::uint64_t fin_ = 0;
    std::uint64_t origen_ = 0;
    std::uint64_t movidos_ = 0;
};

#endif  // BUFFER_SALIDA_TERMINAL_H
