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
#ifndef FUNSHI_RED_SESION_RED_H
#define FUNSHI_RED_SESION_RED_H

#include "ProtocoloRed.h"
#include "SocketUdp.h"

#include <cstdint>
#include <deque>
#include <vector>

namespace FunshiRed {

enum class EstadoSesion : int {
    Desconectado = 0,
    Host         = 1,
    Conectando   = 2,
    Conectado    = 3,
};

struct MensajeRecibido {
    int peerId = 0;
    std::vector<std::uint8_t> datos;
};

// Sesion multijugador UDP ligera (Host autoritativo o Cliente) con canales
// unreliable-sequenced y reliable con ACK/retransmision, heartbeat y timeout.
class SesionRed {
public:
    static constexpr int kMaxClientes = 16;

    SesionRed() = default;
    ~SesionRed() { cerrar(); }

    SesionRed(const SesionRed&) = delete;
    SesionRed& operator=(const SesionRed&) = delete;

    bool iniciarHost(std::uint16_t puerto, int maxClientes = 10);
    bool conectarCliente(const std::string& ip, std::uint16_t puerto);
    void cerrar();

    void actualizar(float dt);

    // peerDestino == -1: broadcast a todos los clientes (desde host) o envio al host (desde cliente).
    // peerDestino > 0: envio directo a ese peer (desde host).
    bool enviar(int peerDestino, const void* datos, int tam, bool confiable);

    // Extrae el proximo mensaje de la cola. Devuelve tamano en bytes (0 si no hay mensajes).
    int recibir(int* outPeerId, void* buffer, int maxTam);

    EstadoSesion estado() const noexcept { return estado_; }
    int miPeerId() const noexcept { return miPeerId_; }
    int cantidadPeers() const noexcept;
    std::uint16_t puertoLocal() const noexcept { return socket_.puertoLocal(); }

    // Para pruebas: cuantos paquetes confiables esperan ACK en total.
    int pendientesAck() const noexcept;

private:
    struct EnvioConfiable {
        std::uint16_t seq = 0;
        std::vector<std::uint8_t> paqueteCodificado;
        float tiempoDesdeEnvio = 0.0f;
        int intentos = 0;
    };

    struct PeerRemoto {
        bool activo = false;
        int id = 0;
        DireccionUdp direccion{};
        float tiempoSinActividad = 0.0f;
        float tiempoPing = 0.0f;
        std::uint16_t proxSeqUnrel = 1;
        std::uint16_t proxSeqRel = 1;
        std::uint16_t ultimoSeqUnrelRec = 0;
        bool tieneUnrelRec = false;
        std::vector<std::uint16_t> recientesRelRec;
        std::deque<EnvioConfiable> pendientes;
    };

    SocketUdp socket_;
    EstadoSesion estado_ = EstadoSesion::Desconectado;
    int maxClientes_ = 10;
    int miPeerId_ = -1;
    float tiempoHandshake_ = 0.0f;
    float timerReenvioHandshake_ = 0.0f;

    PeerRemoto peers_[kMaxClientes + 1];  // indice 0 = servidor (si somos cliente), 1..16 = clientes (si somos host)
    std::deque<MensajeRecibido> colaRecibidos_;

    void procesarEntrantes();
    void procesarPaqueteHost(const DireccionUdp& origen, const CabeceraPaquete& cab,
                             const std::uint8_t* payload);
    void procesarPaqueteCliente(const DireccionUdp& origen, const CabeceraPaquete& cab,
                                const std::uint8_t* payload);
    void manejarDatosRecibidos(PeerRemoto& peer, const CabeceraPaquete& cab,
                               const std::uint8_t* payload);
    void enviarAPeer(PeerRemoto& peer, const void* datos, int tam, bool confiable);
    void enviarPaqueteSimple(const DireccionUdp& dest, TipoPaquete tipo,
                             std::uint16_t peerId, std::uint16_t ack = 0);
    PeerRemoto* buscarPeerPorDireccion(const DireccionUdp& dir);
    PeerRemoto* asignarNuevoPeer(const DireccionUdp& dir);
    void confirmarAck(PeerRemoto& peer, std::uint16_t seqAck);
    bool yaRecibidoConfiable(PeerRemoto& peer, std::uint16_t seq);
};

// Instancia global de red usada por la API de scripts del motor.
SesionRed& sesionRedGlobal();

}  // namespace FunshiRed

#endif  // FUNSHI_RED_SESION_RED_H
