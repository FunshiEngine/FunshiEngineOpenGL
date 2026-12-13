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
// Pruebas headless de la sesion de red: saludo con desafio, rechazos, perdida
// de paquetes, confiables, buffers chicos y desconexiones falsas. Todo en
// 127.0.0.1, sin el resto del motor.
#include "Red/ProtocoloRed.h"
#include "Red/SesionRed.h"
#include "Red/SocketUdp.h"

#include <chrono>
#include <cstring>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

namespace {

int total = 0;
int fallos = 0;

void check(bool cond, const char* msg, int linea) {
    ++total;
    if (!cond) {
        ++fallos;
        std::cerr << "FALLO (linea " << linea << "): " << msg << "\n";
    }
}

#define CHECK(c, m) check((c), (m), __LINE__)

using namespace FunshiRed;

void bombear(std::vector<SesionRed*> sesiones, int pasos, float dt = 0.016f) {
    for (int i = 0; i < pasos; ++i) {
        for (SesionRed* s : sesiones) s->actualizar(dt);
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
}

std::string recibirTexto(SesionRed& s, int* peer = nullptr) {
    char buf[2048];
    int p = -1;
    const int n = s.recibir(&p, buf, sizeof(buf));
    if (peer) *peer = p;
    return n > 0 ? std::string(buf, static_cast<std::size_t>(n)) : std::string();
}

bool hayEvento(SesionRed& s, TipoEventoRed tipo, MotivoRed* motivo = nullptr,
               int* peer = nullptr) {
    EventoRed ev;
    while (s.tomarEvento(ev)) {
        if (ev.tipo == tipo) {
            if (motivo) *motivo = ev.motivo;
            if (peer) *peer = ev.peerId;
            return true;
        }
    }
    return false;
}

void pruebaSipHash() {
    // Vector de referencia de SipHash-2-4 (clave 00..0f, mensaje vacio y
    // mensaje 00..0e).
    std::uint8_t clave[16];
    for (int i = 0; i < 16; ++i) clave[i] = static_cast<std::uint8_t>(i);
    CHECK(sipHash24(clave, nullptr, 0) == 0x726fdb47dd0e0e31ULL, "siphash mensaje vacio");
    std::uint8_t msg[15];
    for (int i = 0; i < 15; ++i) msg[i] = static_cast<std::uint8_t>(i);
    CHECK(sipHash24(clave, msg, 15) == 0xa129ca6149be45e5ULL, "siphash 15 bytes");
}

void pruebaConexionYEventos() {
    SesionRed host, cli;
    CHECK(host.iniciarHost(0, 4, "127.0.0.1"), "host en 127.0.0.1");
    CHECK(cli.conectarCliente("127.0.0.1", host.puertoLocal()), "cliente arranca");
    bombear({&host, &cli}, 20);
    CHECK(cli.estado() == EstadoSesion::Conectado, "cliente conectado con desafio");
    int peer = -1;
    CHECK(hayEvento(host, TipoEventoRed::JugadorConectado, nullptr, &peer) &&
              peer == cli.miPeerId(),
          "host avisa que entro el jugador");
    CHECK(hayEvento(cli, TipoEventoRed::Conectado), "cliente avisa que se conecto");

    cli.cerrar();
    bombear({&host}, 5);
    MotivoRed motivo = MotivoRed::Ninguno;
    CHECK(hayEvento(host, TipoEventoRed::JugadorDesconectado, &motivo, &peer) &&
              motivo == MotivoRed::CerradaPorOtro,
          "host avisa la salida con motivo");
    CHECK(host.cantidadPeers() == 0, "host libera el lugar");
}

void pruebaServidorLleno() {
    SesionRed host, a, b;
    CHECK(host.iniciarHost(0, 1), "host de un lugar");
    a.conectarCliente("127.0.0.1", host.puertoLocal());
    bombear({&host, &a}, 15);
    CHECK(a.estado() == EstadoSesion::Conectado, "primer cliente entra");
    b.conectarCliente("127.0.0.1", host.puertoLocal());
    bombear({&host, &a, &b}, 15);
    MotivoRed motivo = MotivoRed::Ninguno;
    CHECK(b.estado() == EstadoSesion::Desconectado, "segundo cliente no entra");
    CHECK(hayEvento(b, TipoEventoRed::ConexionFallida, &motivo) &&
              motivo == MotivoRed::ServidorLleno,
          "segundo cliente sabe que esta lleno");
    CHECK(b.ultimoMotivo() == MotivoRed::ServidorLleno, "ultimoMotivo lleno");
}

void pruebaJuegoDistinto() {
    SesionRed host, cli;
    host.fijarIdJuego(111);
    cli.fijarIdJuego(222);
    host.iniciarHost(0, 4);
    cli.conectarCliente("127.0.0.1", host.puertoLocal());
    bombear({&host, &cli}, 15);
    CHECK(cli.estado() == EstadoSesion::Desconectado &&
              cli.ultimoMotivo() == MotivoRed::JuegoDistinto,
          "otro juego se rechaza");
    CHECK(host.cantidadPeers() == 0, "host sin jugadores de otro juego");
}

void pruebaVersionDistintaYDesafioFalso() {
    SesionRed host;
    host.iniciarHost(0, 4);
    DireccionUdp dirHost{};
    DireccionUdp::desdeTexto("127.0.0.1", host.puertoLocal(), dirHost);
    SocketUdp crudo;
    crudo.abrirCliente();

    // Saludo de la version vieja (sin carga): rechazo por version.
    CabeceraPaquete cab{};
    cab.tipo = TipoPaquete::HandshakeReq;
    std::uint8_t buf[64];
    int n = codificarPaquete(cab, nullptr, buf, sizeof(buf));
    crudo.enviar(dirHost, buf, n);
    bombear({&host}, 5);
    DireccionUdp origen{};
    std::uint8_t resp[64];
    CabeceraPaquete rc{};
    const std::uint8_t* carga = nullptr;
    n = crudo.recibir(origen, resp, sizeof(resp));
    CHECK(n > 0 && decodificarPaquete(resp, n, rc, carga) &&
              rc.tipo == TipoPaquete::Rechazo &&
              rc.ack == static_cast<std::uint16_t>(MotivoRed::VersionDistinta),
          "saludo viejo recibe rechazo por version");

    // Respuesta con un desafio inventado: no se le da lugar.
    std::uint8_t c[14];
    escribirU16(c, kVersionProtocolo);
    escribirU32(c + 2, 0);
    escribirU64(c + 6, 0x1234567890ULL);
    cab.tipo = TipoPaquete::Respuesta;
    cab.payloadTam = sizeof(c);
    n = codificarPaquete(cab, c, buf, sizeof(buf));
    for (int i = 0; i < 5; ++i) crudo.enviar(dirHost, buf, n);
    bombear({&host}, 5);
    CHECK(host.cantidadPeers() == 0, "desafio inventado no ocupa lugar");
}

void pruebaDesconexionFalsa() {
    // Un tercero que manda Desconexion al cliente desde otra direccion y con
    // un token inventado no lo echa.
    SesionRed host, cli;
    host.iniciarHost(0, 4);
    cli.conectarCliente("127.0.0.1", host.puertoLocal());
    bombear({&host, &cli}, 15);
    CHECK(host.cantidadPeers() == 1, "jugador conectado");
    SocketUdp crudo;
    crudo.abrirCliente();
    DireccionUdp dirCliente{};
    DireccionUdp::desdeTexto("127.0.0.1", cli.puertoLocal(), dirCliente);
    DireccionUdp dirHost{};
    DireccionUdp::desdeTexto("127.0.0.1", host.puertoLocal(), dirHost);
    CabeceraPaquete cab{};
    cab.tipo = TipoPaquete::Desconexion;
    cab.peerId = static_cast<std::uint16_t>(cli.miPeerId());
    std::uint8_t token[8];
    escribirU64(token, 42);
    cab.payloadTam = 8;
    std::uint8_t buf[64];
    const int n = codificarPaquete(cab, token, buf, sizeof(buf));
    crudo.enviar(dirCliente, buf, n);
    crudo.enviar(dirHost, buf, n);
    bombear({&host, &cli}, 5);
    CHECK(cli.estado() == EstadoSesion::Conectado, "el cliente ignora la desconexion falsa");
    CHECK(host.cantidadPeers() == 1, "el host ignora la desconexion falsa");
}

void pruebaPausaLarga() {
    // El editor en pausa sigue llamando a actualizar: con 20 s de pausa
    // nadie se cae.
    SesionRed host, cli;
    host.iniciarHost(0, 4);
    cli.conectarCliente("127.0.0.1", host.puertoLocal());
    bombear({&host, &cli}, 15);
    bombear({&host, &cli}, 200, 0.1f);
    CHECK(cli.estado() == EstadoSesion::Conectado && host.cantidadPeers() == 1,
          "sigue conectado tras 20 s de juego en pausa");
}

void pruebaPerdidaYConfiables() {
    SesionRed host, cli;
    host.iniciarHost(0, 4);
    cli.conectarCliente("127.0.0.1", host.puertoLocal());
    bombear({&host, &cli}, 15);
    host.simularPerdida(40);
    cli.simularPerdida(40);
    const int cantidad = 200;
    for (int i = 0; i < cantidad; ++i) {
        const std::string m = "m" + std::to_string(i);
        CHECK(host.enviar(-1, m.data(), static_cast<int>(m.size()), true), "encola confiable");
    }
    std::vector<bool> visto(cantidad, false);
    int recibidos = 0, repetidos = 0;
    for (int paso = 0; paso < 400 && recibidos < cantidad; ++paso) {
        bombear({&host, &cli}, 1);
        std::string m;
        while (!(m = recibirTexto(cli)).empty()) {
            const int i = std::stoi(m.substr(1));
            if (visto[static_cast<std::size_t>(i)]) ++repetidos;
            else { visto[static_cast<std::size_t>(i)] = true; ++recibidos; }
        }
    }
    CHECK(recibidos == cantidad, "llegan todos los confiables con 40% de perdida");
    CHECK(repetidos == 0, "ningun confiable se entrega dos veces");
    host.simularPerdida(0);
    cli.simularPerdida(0);
    bombear({&host, &cli}, 30);
    CHECK(host.pendientesAck() == 0, "todo confirmado al final");
}

void pruebaColaLlena() {
    SesionRed host, cli;
    host.iniciarHost(0, 4);
    cli.conectarCliente("127.0.0.1", host.puertoLocal());
    bombear({&host, &cli}, 15);
    int aceptados = 0;
    bool rechazo = false;
    for (int i = 0; i < SesionRed::kMaxPendientes + 10; ++i) {
        if (host.enviar(-1, "x", 1, true)) ++aceptados;
        else rechazo = true;
    }
    CHECK(aceptados == SesionRed::kMaxPendientes && rechazo,
          "con la cola llena enviar devuelve false en vez de tirar mensajes");
}

void pruebaEnvioPerdido() {
    // El host pierde todo lo que manda, pero el cliente sigue vivo y le
    // manda pings: el confiable nunca se confirma y el host suelta al
    // jugador con motivo EnvioPerdido en vez de seguir reintentando.
    SesionRed host, cli;
    host.iniciarHost(0, 4);
    cli.conectarCliente("127.0.0.1", host.puertoLocal());
    bombear({&host, &cli}, 15);
    for (EventoRed ev; host.tomarEvento(ev);) {}  // vacia la cola de eventos
    host.simularPerdida(100);
    CHECK(host.enviar(-1, "hola", 4, true), "encola el confiable");
    for (int i = 0; i < 100; ++i) {
        host.actualizar(0.1f);
        cli.actualizar(0.05f);
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    MotivoRed motivo = MotivoRed::Ninguno;
    CHECK(hayEvento(host, TipoEventoRed::JugadorDesconectado, &motivo) &&
              motivo == MotivoRed::EnvioPerdido,
          "jugador que no confirma se suelta con motivo EnvioPerdido");
    CHECK(host.cantidadPeers() == 0, "lugar liberado");
}

void pruebaBufferChico() {
    SesionRed host, cli;
    host.iniciarHost(0, 4);
    cli.conectarCliente("127.0.0.1", host.puertoLocal());
    bombear({&host, &cli}, 15);
    const std::string m = "mensaje de veinte b.";
    cli.enviar(-1, m.data(), static_cast<int>(m.size()), true);
    bombear({&host, &cli}, 5);
    char chico[4];
    int peer = -1;
    CHECK(host.recibir(&peer, chico, sizeof(chico)) == -static_cast<int>(m.size()),
          "buffer chico devuelve menos el tamano necesario");
    CHECK(host.recibir(&peer, nullptr, 0) == -static_cast<int>(m.size()),
          "buffer nulo pregunta el tamano");
    CHECK(recibirTexto(host) == m, "el mensaje sigue en la cola y llega entero");
}

void pruebaIdNoSeRecicla() {
    SesionRed host, a, b;
    host.iniciarHost(0, 4);
    a.conectarCliente("127.0.0.1", host.puertoLocal());
    bombear({&host, &a}, 15);
    const int idA = a.miPeerId();
    a.enviar(-1, "de A", 4, true);
    bombear({&host, &a}, 5);
    a.cerrar();
    bombear({&host}, 3);
    b.conectarCliente("127.0.0.1", host.puertoLocal());
    bombear({&host, &b}, 15);
    CHECK(b.miPeerId() != idA, "el jugador nuevo no toma el id del que se fue");
    CHECK(recibirTexto(host).empty(), "los mensajes del que se fue se descartan");
}

void pruebaPuertoExclusivo() {
    SesionRed a, b;
    CHECK(a.iniciarHost(0, 4), "primer servidor");
    CHECK(!b.iniciarHost(a.puertoLocal(), 4), "segundo servidor en el mismo puerto falla");
}

}  // namespace

int main() {
    pruebaSipHash();
    pruebaConexionYEventos();
    pruebaServidorLleno();
    pruebaJuegoDistinto();
    pruebaVersionDistintaYDesafioFalso();
    pruebaDesconexionFalsa();
    pruebaPausaLarga();
    pruebaPerdidaYConfiables();
    pruebaColaLlena();
    pruebaEnvioPerdido();
    pruebaBufferChico();
    pruebaIdNoSeRecicla();
    pruebaPuertoExclusivo();

    std::cout << (fallos == 0 ? "OK" : "FALLOS") << ": " << total
              << " comprobaciones, " << fallos << " fallos\n";
    return fallos == 0 ? 0 : 1;
}
