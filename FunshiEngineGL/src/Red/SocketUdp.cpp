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
#include "SocketUdp.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <mstcpip.h>
#include <ws2tcpip.h>
#ifndef SIO_UDP_CONNRESET
#define SIO_UDP_CONNRESET _WSAIOW(IOC_VENDOR, 12)
#endif
#else
#include <arpa/inet.h>
#include <cerrno>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#include <cstring>

namespace FunshiRed {

namespace {

#ifdef _WIN32
constexpr std::uintptr_t kSocketInvalido = static_cast<std::uintptr_t>(INVALID_SOCKET);
#else
constexpr int kSocketInvalido = -1;
#endif

}  // namespace

bool DireccionUdp::desdeTexto(const std::string& host, std::uint16_t puertoHost,
                              DireccionUdp& out) {
    if (host.empty() || puertoHost == 0) return false;

    in_addr addr{};
    if (inet_pton(AF_INET, host.c_str(), &addr) == 1) {
        out.ipRed = addr.s_addr;
        out.puerto = puertoHost;
        return true;
    }

#ifdef _WIN32
    // getaddrinfo necesita Winsock iniciado aunque todavia no haya socket (la
    // resolucion puede correr en otro hilo, antes de abrir el cliente).
    WSADATA wsa{};
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return false;
    struct LimpiarWsa {
        ~LimpiarWsa() { WSACleanup(); }
    } limpiarWsa;
#endif
    addrinfo hints{};
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_DGRAM;
    addrinfo* res = nullptr;
    if (getaddrinfo(host.c_str(), nullptr, &hints, &res) != 0 || !res) {
        return false;
    }
    const auto* sin = reinterpret_cast<const sockaddr_in*>(res->ai_addr);
    out.ipRed = sin->sin_addr.s_addr;
    out.puerto = puertoHost;
    freeaddrinfo(res);
    return true;
}

bool DireccionUdp::esIpLiteral(const std::string& host) {
    in_addr addr{};
    return !host.empty() && inet_pton(AF_INET, host.c_str(), &addr) == 1;
}

std::string DireccionUdp::aTexto() const {
    in_addr addr{};
    addr.s_addr = ipRed;
    char buf[INET_ADDRSTRLEN] = {};
    inet_ntop(AF_INET, &addr, buf, sizeof(buf));
    return std::string(buf) + ":" + std::to_string(puerto);
}

SocketUdp::~SocketUdp() { cerrar(); }

bool SocketUdp::abierto() const noexcept { return fd_ != kSocketInvalido; }

bool SocketUdp::crearNoBloqueante() {
    cerrar();
#ifdef _WIN32
    WSADATA wsa{};
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return false;
    wsaInit_ = true;
    SOCKET s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s == INVALID_SOCKET) {
        WSACleanup();
        wsaInit_ = false;
        return false;
    }
    u_long modo = 1;
    if (ioctlsocket(s, FIONBIO, &modo) != 0) {
        closesocket(s);
        WSACleanup();
        wsaInit_ = false;
        return false;
    }
    fd_ = static_cast<std::uintptr_t>(s);
#else
    const int s = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (s < 0) return false;
    const int flags = fcntl(s, F_GETFL, 0);
    if (flags < 0 || fcntl(s, F_SETFL, flags | O_NONBLOCK) < 0) {
        close(s);
        return false;
    }
    fd_ = s;
#endif
    return true;
}

bool SocketUdp::abrirServidor(std::uint16_t puerto, std::uint32_t ipRed) {
    if (!crearNoBloqueante()) return false;

#ifdef _WIN32
    // Sin esto Windows deja que otro proceso abra el mismo puerto y le robe
    // los paquetes. En Linux y macOS, sin SO_REUSEADDR, el puerto ya es
    // exclusivo.
    const int exclusivo = 1;
    setsockopt(static_cast<SOCKET>(fd_), SOL_SOCKET, SO_EXCLUSIVEADDRUSE,
               reinterpret_cast<const char*>(&exclusivo), sizeof(exclusivo));
    // Un "puerto inalcanzable" de un jugador que se fue no debe cortar la
    // lectura de los paquetes de los demas.
    BOOL reportar = FALSE;
    DWORD devueltos = 0;
    WSAIoctl(static_cast<SOCKET>(fd_), SIO_UDP_CONNRESET, &reportar, sizeof(reportar),
             nullptr, 0, &devueltos, nullptr, nullptr);
#endif

    sockaddr_in sin{};
    sin.sin_family = AF_INET;
    sin.sin_addr.s_addr = ipRed != 0 ? ipRed : htonl(INADDR_ANY);
    sin.sin_port = htons(puerto);

#ifdef _WIN32
    if (bind(static_cast<SOCKET>(fd_), reinterpret_cast<const sockaddr*>(&sin),
             sizeof(sin)) != 0) {
        cerrar();
        return false;
    }
    int len = sizeof(sin);
    if (getsockname(static_cast<SOCKET>(fd_), reinterpret_cast<sockaddr*>(&sin), &len) == 0) {
        puertoLocal_ = ntohs(sin.sin_port);
    }
#else
    if (bind(fd_, reinterpret_cast<const sockaddr*>(&sin), sizeof(sin)) != 0) {
        cerrar();
        return false;
    }
    socklen_t len = sizeof(sin);
    if (getsockname(fd_, reinterpret_cast<sockaddr*>(&sin), &len) == 0) {
        puertoLocal_ = ntohs(sin.sin_port);
    }
#endif
    return true;
}

bool SocketUdp::abrirCliente() { return abrirServidor(0, 0); }

void SocketUdp::cerrar() {
    if (abierto()) {
#ifdef _WIN32
        closesocket(static_cast<SOCKET>(fd_));
#else
        close(fd_);
#endif
        fd_ = kSocketInvalido;
    }
    puertoLocal_ = 0;
#ifdef _WIN32
    if (wsaInit_) {
        WSACleanup();
        wsaInit_ = false;
    }
#endif
}

bool SocketUdp::enviar(const DireccionUdp& destino, const void* datos, int tam) const {
    if (!abierto() || !destino.valida() || !datos || tam <= 0) return false;
    sockaddr_in sin{};
    sin.sin_family = AF_INET;
    sin.sin_addr.s_addr = destino.ipRed;
    sin.sin_port = htons(destino.puerto);
#ifdef _WIN32
    const int n = sendto(static_cast<SOCKET>(fd_), static_cast<const char*>(datos), tam, 0,
                         reinterpret_cast<const sockaddr*>(&sin), sizeof(sin));
    return n == tam;
#else
    const ssize_t n = sendto(fd_, datos, static_cast<std::size_t>(tam), 0,
                             reinterpret_cast<const sockaddr*>(&sin), sizeof(sin));
    return n == tam;
#endif
}

int SocketUdp::recibir(DireccionUdp& origen, void* buffer, int maxTam) const {
    if (!abierto() || !buffer || maxTam <= 0) return -1;
    sockaddr_in sin{};
#ifdef _WIN32
    int len = sizeof(sin);
    const int n = recvfrom(static_cast<SOCKET>(fd_), static_cast<char*>(buffer), maxTam, 0,
                           reinterpret_cast<sockaddr*>(&sin), &len);
    if (n == SOCKET_ERROR) {
        const int err = WSAGetLastError();
        if (err == WSAEWOULDBLOCK) return 0;
        // Un aviso de "puerto inalcanzable" (si SIO_UDP_CONNRESET no se pudo
        // apagar) no es un error del socket: se sigue leyendo.
        if (err == WSAECONNRESET) return 0;
        return -1;
    }
#else
    socklen_t len = sizeof(sin);
    const ssize_t n = recvfrom(fd_, buffer, static_cast<std::size_t>(maxTam), 0,
                               reinterpret_cast<sockaddr*>(&sin), &len);
    if (n < 0) {
        if (errno == EWOULDBLOCK || errno == EAGAIN || errno == EINTR) return 0;
        return -1;
    }
#endif
    origen.ipRed = sin.sin_addr.s_addr;
    origen.puerto = ntohs(sin.sin_port);
    return static_cast<int>(n);
}

}  // namespace FunshiRed
