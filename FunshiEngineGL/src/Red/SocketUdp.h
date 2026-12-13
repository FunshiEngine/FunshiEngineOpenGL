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
#ifndef FUNSHI_RED_SOCKET_UDP_H
#define FUNSHI_RED_SOCKET_UDP_H

#include <cstdint>
#include <string>

namespace FunshiRed {

struct DireccionUdp {
    std::uint32_t ipRed = 0;    // IPv4 en orden de red (network byte order)
    std::uint16_t puerto = 0;   // Puerto en orden de host

    bool operator==(const DireccionUdp& o) const noexcept {
        return ipRed == o.ipRed && puerto == o.puerto;
    }
    bool operator!=(const DireccionUdp& o) const noexcept {
        return !(*this == o);
    }
    bool valida() const noexcept { return ipRed != 0 && puerto != 0; }

    // host puede ser una IP o un nombre; con un nombre consulta la red y
    // puede tardar (no usar en el hilo principal si no es una IP).
    static bool desdeTexto(const std::string& host, std::uint16_t puertoHost,
                           DireccionUdp& out);
    // true si el texto es una IPv4 escrita con numeros.
    static bool esIpLiteral(const std::string& host);
    std::string aTexto() const;
};

// Socket UDP IPv4 no bloqueante multiplataforma (POSIX + Winsock2).
class SocketUdp {
public:
    SocketUdp() = default;
    ~SocketUdp();

    SocketUdp(const SocketUdp&) = delete;
    SocketUdp& operator=(const SocketUdp&) = delete;

    // ipRed: interfaz donde escuchar, en orden de red; 0 = todas.
    // El puerto queda para este socket solo: si otro proceso ya lo usa,
    // falla en vez de compartirlo.
    bool abrirServidor(std::uint16_t puerto, std::uint32_t ipRed = 0);
    bool abrirCliente();
    void cerrar();

    bool abierto() const noexcept;
    std::uint16_t puertoLocal() const noexcept { return puertoLocal_; }

    bool enviar(const DireccionUdp& destino, const void* datos, int tam) const;
    // Devuelve >0 bytes leidos, 0 si no habia paquetes pendientes, -1 si hubo error.
    int recibir(DireccionUdp& origen, void* buffer, int maxTam) const;

private:
#ifdef _WIN32
    std::uintptr_t fd_ = ~static_cast<std::uintptr_t>(0);
#else
    int fd_ = -1;
#endif
    std::uint16_t puertoLocal_ = 0;
    bool wsaInit_ = false;

    bool crearNoBloqueante();
};

}  // namespace FunshiRed

#endif  // FUNSHI_RED_SOCKET_UDP_H
