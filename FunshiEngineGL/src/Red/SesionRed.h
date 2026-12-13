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

#include <chrono>
#include <cstdint>
#include <deque>
#include <string>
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
    bool confiable = false;
    // true: lo mando la API de red de scripts (RedScripts), con su cabecera.
    bool capa = false;
    std::vector<std::uint8_t> datos;
};

// Algo que paso en la sesion y que los scripts pueden querer saber: entro o
// salio un jugador, el cliente quedo conectado, no pudo conectarse o perdio
// la conexion. `peerId` es el jugador afectado (0 = el servidor, visto desde
// un cliente).
enum class TipoEventoRed : int {
    JugadorConectado    = 1,  // en el servidor
    JugadorDesconectado = 2,  // en el servidor
    Conectado           = 3,  // en el cliente
    ConexionFallida     = 4,  // en el cliente: no llego a conectarse
    ConexionPerdida     = 5,  // en el cliente: estaba conectado y se corto
};

struct EventoRed {
    TipoEventoRed tipo = TipoEventoRed::JugadorConectado;
    int peerId = 0;
    MotivoRed motivo = MotivoRed::Ninguno;
};

// Sesion multijugador UDP ligera (Host autoritativo o Cliente) con canales
// unreliable-sequenced y reliable con ACK/retransmision, heartbeat y timeout.
//
// La sesion no es thread-safe: se usa desde el hilo principal.
class SesionRed {
public:
    static constexpr int kMaxClientes = 16;
    // Mensajes confiables sin confirmar por jugador. Con la cola llena,
    // enviar() devuelve false en vez de descartar mensajes en silencio.
    static constexpr int kMaxPendientes = 256;

    SesionRed() = default;
    ~SesionRed() { cerrar(); }

    SesionRed(const SesionRed&) = delete;
    SesionRed& operator=(const SesionRed&) = delete;

    // ipEscucha vacia: todas las interfaces. "127.0.0.1": solo este equipo.
    bool iniciarHost(std::uint16_t puerto, int maxClientes = 10,
                     const std::string& ipEscucha = std::string());
    bool conectarCliente(const std::string& ip, std::uint16_t puerto);
    // Igual, con la direccion ya resuelta (sin buscar nombres en la red).
    bool conectarCliente(const DireccionUdp& direccion);
    void cerrar();

    // Solo el servidor: saca a un jugador y le avisa el motivo.
    bool expulsar(int peerId, MotivoRed motivo);

    void actualizar(float dt);

    // peerDestino == -1: broadcast a todos los clientes (desde host) o envio al host (desde cliente).
    // peerDestino > 0: envio directo a ese peer (desde host).
    // Devuelve false si el mensaje no se pudo encolar para algun destino
    // (sin conexion, tamano invalido o cola de confiables llena).
    bool enviar(int peerDestino, const void* datos, int tam, bool confiable,
                bool capa = false);

    // Extrae el proximo mensaje de la cola y devuelve su tamano en bytes.
    // 0: no hay mensajes. Negativo: el buffer no alcanza; el valor es menos
    // el tamano necesario y el mensaje queda en la cola (con buffer nulo o
    // maxTam 0 sirve para preguntar el tamano del proximo mensaje).
    int recibir(int* outPeerId, void* buffer, int maxTam);

    // Saca el proximo mensaje entero de la cola. false si no hay.
    bool tomarMensaje(MensajeRecibido& out);

    // Saca el proximo evento de la cola. false si no hay.
    bool tomarEvento(EventoRed& out);

    // Identificador del juego que viaja en el saludo. 0 = cualquiera. Un
    // cliente y un servidor con identificadores distintos (y no 0) no se
    // conectan.
    void fijarIdJuego(std::uint32_t id) noexcept { idJuego_ = id; }
    std::uint32_t idJuego() const noexcept { return idJuego_; }

    // Motivo del ultimo cierre o rechazo de esta sesion.
    MotivoRed ultimoMotivo() const noexcept { return ultimoMotivo_; }

    EstadoSesion estado() const noexcept { return estado_; }
    int miPeerId() const noexcept { return miPeerId_; }
    int cantidadPeers() const noexcept;
    // Ids de los jugadores conectados (en el cliente, solo el servidor: 0).
    std::vector<int> peersActivos() const;
    // Ida y vuelta con ese jugador en milisegundos, medida con los pings.
    // -1 si todavia no hay medida o el jugador no esta.
    float ping(int peerId) const noexcept;
    // Fraccion (0 a 1) de paquetes recientes que hubo que reenviar o que no
    // tuvieron respuesta. -1 si el jugador no esta.
    float perdida(int peerId) const noexcept;
    std::uint16_t puertoLocal() const noexcept { return socket_.puertoLocal(); }

    // Cuantos confiables mas se le pueden mandar ya a ese jugador (-1: el
    // jugador no esta). Sirve para no partir un mensaje que no entra entero.
    int espacioConfiable(int peerId) const noexcept;

    // Para pruebas: cuantos paquetes confiables esperan ACK en total.
    int pendientesAck() const noexcept;

    // Para pruebas: tira (sin mandarlo) el porcentaje dado de los paquetes que
    // salen de esta sesion. 0 = ninguno.
    void simularPerdida(int porcentaje) noexcept { perdidaSimulada_ = porcentaje; }

private:
    static constexpr int kVentanaConfiables = 1024;

    struct EnvioConfiable {
        std::uint16_t seq = 0;
        std::vector<std::uint8_t> paqueteCodificado;
        float tiempoDesdeEnvio = 0.0f;
        float tiempoTotal = 0.0f;
        bool reenviado = false;
    };

    struct PeerRemoto {
        bool activo = false;
        int id = 0;
        DireccionUdp direccion{};
        std::uint64_t token = 0;  // prueba de identidad para la desconexion
        float tiempoSinActividad = 0.0f;
        float tiempoPing = 0.0f;
        std::uint16_t seqPing = 0;
        bool esperandoPong = false;
        std::chrono::steady_clock::time_point envioPing{};
        float rttMs = -1.0f;
        float perdida = 0.0f;
        std::uint16_t proxSeqUnrel = 1;
        std::uint16_t proxSeqRel = 1;
        std::uint16_t ultimoSeqUnrelRec = 0;
        bool tieneUnrelRec = false;
        // Ventana de confiables recibidos: el mas reciente y un bit por cada
        // uno de los ultimos kVentanaConfiables.
        bool tieneRelRec = false;
        std::uint16_t ultimoSeqRelRec = 0;
        std::vector<bool> relRecibidos;
        std::deque<EnvioConfiable> pendientes;
    };

    SocketUdp socket_;
    EstadoSesion estado_ = EstadoSesion::Desconectado;
    int maxClientes_ = 10;
    int miPeerId_ = -1;
    int proximoLugar_ = 1;
    float tiempoHandshake_ = 0.0f;
    float timerReenvioHandshake_ = 0.0f;
    double reloj_ = 0.0;
    std::uint32_t idJuego_ = 0;
    std::uint8_t secreto_[16] = {};
    std::uint64_t desafioRecibido_ = 0;
    bool tieneDesafio_ = false;
    std::uint64_t miToken_ = 0;
    MotivoRed ultimoMotivo_ = MotivoRed::Ninguno;
    int perdidaSimulada_ = 0;
    std::uint32_t semillaPerdida_ = 12345u;

    PeerRemoto peers_[kMaxClientes + 1];  // indice 0 = servidor (si somos cliente), 1..16 = clientes (si somos host)
    std::deque<MensajeRecibido> colaRecibidos_;
    std::deque<EventoRed> eventos_;

    void procesarEntrantes();
    void procesarPaqueteHost(const DireccionUdp& origen, const CabeceraPaquete& cab,
                             const std::uint8_t* payload);
    void procesarPaqueteCliente(const DireccionUdp& origen, const CabeceraPaquete& cab,
                                const std::uint8_t* payload);
    void manejarDatosRecibidos(PeerRemoto& peer, const CabeceraPaquete& cab,
                               const std::uint8_t* payload);
    bool enviarAPeer(PeerRemoto& peer, const void* datos, int tam, bool confiable,
                     bool capa);
    void enviarPaquete(const DireccionUdp& dest, TipoPaquete tipo,
                       std::uint16_t peerId, std::uint16_t ack = 0,
                       const void* payload = nullptr, int tamPayload = 0);
    bool enviarCrudo(const DireccionUdp& dest, const void* datos, int tam);
    void enviarSaludoCliente();
    PeerRemoto* buscarPeerPorDireccion(const DireccionUdp& dir);
    PeerRemoto* asignarNuevoPeer(const DireccionUdp& dir);
    void confirmarAck(PeerRemoto& peer, std::uint16_t seqAck);
    bool yaRecibidoConfiable(PeerRemoto& peer, std::uint16_t seq);
    std::uint64_t desafioPara(const DireccionUdp& dir, std::uint64_t franja) const;
    MotivoRed validarSaludo(const CabeceraPaquete& cab, const std::uint8_t* payload,
                            int tamMinimo) const;
    void soltarPeerHost(PeerRemoto& peer, MotivoRed motivo);
    const PeerRemoto* peerPorId(int peerId) const noexcept;
    void recibirPong(PeerRemoto& peer, std::uint16_t seq);
    static void anotarPerdida(PeerRemoto& peer, bool perdido) noexcept;
    void cerrarPorMotivo(MotivoRed motivo);
    void reiniciar();
};

// Instancia global de red usada por la API de scripts del motor.
SesionRed& sesionRedGlobal();

}  // namespace FunshiRed

#endif  // FUNSHI_RED_SESION_RED_H
