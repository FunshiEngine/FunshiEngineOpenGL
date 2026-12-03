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
#include "ProtocoloRed.h"

#include <cstring>

namespace FunshiRed {

namespace {

inline void escribirU16(std::uint8_t* p, std::uint16_t v) {
    p[0] = static_cast<std::uint8_t>(v & 0xFFu);
    p[1] = static_cast<std::uint8_t>((v >> 8) & 0xFFu);
}

inline void escribirU32(std::uint8_t* p, std::uint32_t v) {
    p[0] = static_cast<std::uint8_t>(v & 0xFFu);
    p[1] = static_cast<std::uint8_t>((v >> 8) & 0xFFu);
    p[2] = static_cast<std::uint8_t>((v >> 16) & 0xFFu);
    p[3] = static_cast<std::uint8_t>((v >> 24) & 0xFFu);
}

inline std::uint16_t leerU16(const std::uint8_t* p) {
    return static_cast<std::uint16_t>(p[0]) |
           (static_cast<std::uint16_t>(p[1]) << 8);
}

inline std::uint32_t leerU32(const std::uint8_t* p) {
    return static_cast<std::uint32_t>(p[0]) |
           (static_cast<std::uint32_t>(p[1]) << 8) |
           (static_cast<std::uint32_t>(p[2]) << 16) |
           (static_cast<std::uint32_t>(p[3]) << 24);
}

}  // namespace

int codificarPaquete(const CabeceraPaquete& cab, const void* payload,
                     std::uint8_t* outBuf, int maxOut) {
    if (!outBuf) return 0;
    const int pTam = static_cast<int>(cab.payloadTam);
    if (pTam < 0 || pTam > kMaxPayloadPaquete) return 0;
    const int total = kTamCabeceraPaquete + pTam;
    if (total > maxOut) return 0;

    escribirU32(outBuf + 0, cab.magic);
    outBuf[4] = static_cast<std::uint8_t>(cab.tipo);
    outBuf[5] = cab.canal;
    escribirU16(outBuf + 6, cab.seq);
    escribirU16(outBuf + 8, cab.ack);
    escribirU16(outBuf + 10, cab.peerId);
    escribirU16(outBuf + 12, cab.payloadTam);
    if (pTam > 0 && payload) {
        std::memcpy(outBuf + kTamCabeceraPaquete, payload,
                    static_cast<std::size_t>(pTam));
    }
    return total;
}

bool decodificarPaquete(const std::uint8_t* buf, int tam,
                        CabeceraPaquete& outCab, const std::uint8_t*& outPayload) {
    outPayload = nullptr;
    if (!buf || tam < kTamCabeceraPaquete) return false;
    outCab.magic = leerU32(buf + 0);
    if (outCab.magic != kMagicPaquete) return false;
    outCab.tipo = static_cast<TipoPaquete>(buf[4]);
    outCab.canal = buf[5];
    outCab.seq = leerU16(buf + 6);
    outCab.ack = leerU16(buf + 8);
    outCab.peerId = leerU16(buf + 10);
    outCab.payloadTam = leerU16(buf + 12);
    if (outCab.payloadTam > kMaxPayloadPaquete) return false;
    if (kTamCabeceraPaquete + static_cast<int>(outCab.payloadTam) > tam) return false;
    outPayload = (outCab.payloadTam > 0) ? (buf + kTamCabeceraPaquete) : nullptr;
    return true;
}

}  // namespace FunshiRed
