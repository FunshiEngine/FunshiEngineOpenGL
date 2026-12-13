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

#include <cstddef>
#include <cstdint>
#include <vector>

namespace FunshiRed {

constexpr std::uint32_t kMagicPaquete = 0x464E5348u;  // "FNSH"
// Version del protocolo. Va en el saludo: un cliente y un servidor de
// versiones distintas no se conectan (el servidor contesta con un rechazo).
constexpr std::uint16_t kVersionProtocolo = 3;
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
    // Saludo en dos pasos: el cliente pide (HandshakeReq), el servidor
    // contesta con un desafio que depende de la direccion del cliente, y el
    // cliente lo devuelve (Respuesta). Recien ahi el servidor le da un lugar:
    // quien manda saludos con una direccion falsa nunca ve el desafio.
    Desafio         = 9,
    Respuesta       = 10,
    // El servidor no acepta la conexion; el motivo va en `ack`.
    Rechazo         = 11,
};

// Por que se cerro o no se pudo abrir una conexion. Viaja en el campo `ack`
// de un paquete Rechazo y queda disponible para los scripts.
enum class MotivoRed : std::uint16_t {
    Ninguno         = 0,
    CerradaPorOtro  = 1,  // el otro lado cerro la conexion
    SinRespuesta    = 2,  // no llego nada durante demasiado tiempo
    ServidorLleno   = 3,
    VersionDistinta = 4,  // versiones de protocolo distintas
    JuegoDistinto   = 5,  // el servidor es de otro juego
    ClaveIncorrecta = 6,
    EnvioPerdido    = 7,  // un mensaje confiable no se pudo entregar
    CerradaLocal    = 8,  // la cerro este lado
    RechazadoPorServidor = 9,   // el servidor no lo dejo entrar (alPedirEntrada)
    Expulsado            = 10,  // el servidor lo saco de la partida
    NombreNoResuelto     = 11,  // la direccion no corresponde a ningun equipo
    SinEntrada           = 12,  // no completo la entrada a tiempo
};

struct CabeceraPaquete {
    std::uint32_t magic = kMagicPaquete;
    TipoPaquete tipo = TipoPaquete::DatosUnreliable;
    // bit 0: confiable. bit 1: mensaje de la API de red de scripts (con tipo
    // y canal propios), para no mezclarlo con los mensajes crudos.
    std::uint8_t canal = 0;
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

// Lectura y escritura little-endian para la carga util de los paquetes.
inline void escribirU16(std::uint8_t* p, std::uint16_t v) noexcept {
    p[0] = static_cast<std::uint8_t>(v & 0xFFu);
    p[1] = static_cast<std::uint8_t>((v >> 8) & 0xFFu);
}
inline void escribirU32(std::uint8_t* p, std::uint32_t v) noexcept {
    for (int i = 0; i < 4; ++i) p[i] = static_cast<std::uint8_t>((v >> (8 * i)) & 0xFFu);
}
inline void escribirU64(std::uint8_t* p, std::uint64_t v) noexcept {
    for (int i = 0; i < 8; ++i) p[i] = static_cast<std::uint8_t>((v >> (8 * i)) & 0xFFu);
}
inline std::uint16_t leerU16(const std::uint8_t* p) noexcept {
    return static_cast<std::uint16_t>(p[0] | (p[1] << 8));
}
inline std::uint32_t leerU32(const std::uint8_t* p) noexcept {
    std::uint32_t v = 0;
    for (int i = 0; i < 4; ++i) v |= static_cast<std::uint32_t>(p[i]) << (8 * i);
    return v;
}
inline std::uint64_t leerU64(const std::uint8_t* p) noexcept {
    std::uint64_t v = 0;
    for (int i = 0; i < 8; ++i) v |= static_cast<std::uint64_t>(p[i]) << (8 * i);
    return v;
}

// SipHash-2-4: resumen con clave para el desafio del saludo. No cifra nada;
// solo hace que el desafio no se pueda adivinar sin conocer la clave.
std::uint64_t sipHash24(const std::uint8_t clave[16], const void* datos,
                        std::size_t tam) noexcept;

// Comparacion segura con wrap-around de secuencias uint16_t.
inline bool seqEsMasReciente(std::uint16_t a, std::uint16_t b) noexcept {
    return static_cast<std::int16_t>(a - b) > 0;
}

}  // namespace FunshiRed

#endif  // FUNSHI_RED_PROTOCOLO_RED_H
