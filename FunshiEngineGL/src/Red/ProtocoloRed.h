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
#ifndef FUNSHI_RED_PROTOCOLO_RED_H
#define FUNSHI_RED_PROTOCOLO_RED_H

#include <cstdint>
#include <vector>

namespace FunshiRed {

constexpr std::uint32_t kMagicPaquete = 0x464E5348u;  // "FNSH"
constexpr int kTamCabeceraPaquete = 14;
constexpr int kMaxPayloadPaquete = 1180;
constexpr int kMaxPaqueteTotal = kTamCabeceraPaquete + kMaxPayloadPaquete;

enum class TipoPaquete : std::uint8_t {
    HandshakeReq    = 1,
    HandshakeAck    = 2,
    DatosUnreliable = 3,
    DatosReliable   = 4,
    Ack             = 5,
    Ping            = 6,
    Pong            = 7,
    Desconexion     = 8,
};

struct CabeceraPaquete {
    std::uint32_t magic = kMagicPaquete;
    TipoPaquete tipo = TipoPaquete::DatosUnreliable;
    std::uint8_t canal = 0;  // 0 = unreliable-sequenced, 1 = reliable
    std::uint16_t seq = 0;
    std::uint16_t ack = 0;
    std::uint16_t peerId = 0;
    std::uint16_t payloadTam = 0;
};

// Serializa cabecera + payload en formato little-endian compacto.
int codificarPaquete(const CabeceraPaquete& cab, const void* payload,
                     std::uint8_t* outBuf, int maxOut);

// Decodifica y valida magic + tamano; devuelve puntero al payload (o nullptr).
bool decodificarPaquete(const std::uint8_t* buf, int tam,
                        CabeceraPaquete& outCab, const std::uint8_t*& outPayload);

// Comparacion segura con wrap-around de secuencias uint16_t.
inline bool seqEsMasReciente(std::uint16_t a, std::uint16_t b) noexcept {
    return static_cast<std::int16_t>(a - b) > 0;
}

}  // namespace FunshiRed

#endif  // FUNSHI_RED_PROTOCOLO_RED_H
