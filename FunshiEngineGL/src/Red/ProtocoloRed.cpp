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

inline std::uint64_t rotl(std::uint64_t x, int b) noexcept {
    return (x << b) | (x >> (64 - b));
}

inline void ronda(std::uint64_t& v0, std::uint64_t& v1, std::uint64_t& v2,
                  std::uint64_t& v3) noexcept {
    v0 += v1; v1 = rotl(v1, 13); v1 ^= v0; v0 = rotl(v0, 32);
    v2 += v3; v3 = rotl(v3, 16); v3 ^= v2;
    v0 += v3; v3 = rotl(v3, 21); v3 ^= v0;
    v2 += v1; v1 = rotl(v1, 17); v1 ^= v2; v2 = rotl(v2, 32);
}

}  // namespace

std::uint64_t sipHash24(const std::uint8_t clave[16], const void* datos,
                        std::size_t tam) noexcept {
    const std::uint64_t k0 = leerU64(clave);
    const std::uint64_t k1 = leerU64(clave + 8);
    std::uint64_t v0 = 0x736f6d6570736575ULL ^ k0;
    std::uint64_t v1 = 0x646f72616e646f6dULL ^ k1;
    std::uint64_t v2 = 0x6c7967656e657261ULL ^ k0;
    std::uint64_t v3 = 0x7465646279746573ULL ^ k1;
    const auto* p = static_cast<const std::uint8_t*>(datos);
    const std::size_t bloques = tam / 8;
    for (std::size_t i = 0; i < bloques; ++i) {
        const std::uint64_t m = leerU64(p + 8 * i);
        v3 ^= m;
        ronda(v0, v1, v2, v3);
        ronda(v0, v1, v2, v3);
        v0 ^= m;
    }
    std::uint64_t b = static_cast<std::uint64_t>(tam) << 56;
    const std::uint8_t* resto = p + 8 * bloques;
    for (std::size_t i = 0; i < (tam & 7u); ++i)
        b |= static_cast<std::uint64_t>(resto[i]) << (8 * i);
    v3 ^= b;
    ronda(v0, v1, v2, v3);
    ronda(v0, v1, v2, v3);
    v0 ^= b;
    v2 ^= 0xFFu;
    for (int i = 0; i < 4; ++i) ronda(v0, v1, v2, v3);
    return v0 ^ v1 ^ v2 ^ v3;
}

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
