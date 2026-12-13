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
#include "SesionRed.h"

#include <algorithm>
#include <cstring>
#include <random>

namespace FunshiRed {

namespace {

constexpr float kIntervaloRetransmitir = 0.14f;
constexpr float kIntervaloPing = 1.50f;
constexpr float kTimeoutPeer = 8.00f;
constexpr float kTimeoutHandshake = 6.00f;
constexpr float kIntervaloReenvioHandshake = 0.30f;
// Un desafio vale durante su franja de tiempo y la siguiente.
constexpr double kDuracionFranjaDesafio = 10.0;
constexpr std::size_t kMaxColaRecibidos = 512;
constexpr std::size_t kMaxEventos = 256;

// Carga del saludo: version (2) + id de juego (4). La respuesta agrega el
// desafio (8).
constexpr int kTamSaludo = 6;
constexpr int kTamRespuesta = 14;

std::uint64_t aleatorio64() {
    static std::mt19937_64 generador = [] {
        std::random_device rd;
        std::seed_seq semilla{rd(), rd(), rd(), rd(), rd(), rd(), rd(), rd()};
        return std::mt19937_64(semilla);
    }();
    std::uint64_t v = 0;
    while (v == 0) v = generador();
    return v;
}

}  // namespace

SesionRed& sesionRedGlobal() {
    static SesionRed instancia;
    return instancia;
}

void SesionRed::reiniciar() {
    socket_.cerrar();
    estado_ = EstadoSesion::Desconectado;
    miPeerId_ = -1;
    for (int i = 0; i <= kMaxClientes; ++i) peers_[i] = PeerRemoto{};
    colaRecibidos_.clear();
    tieneDesafio_ = false;
    desafioRecibido_ = 0;
    miToken_ = 0;
}

bool SesionRed::iniciarHost(std::uint16_t puerto, int maxClientes,
                            const std::string& ipEscucha) {
    cerrar();
    eventos_.clear();
    ultimoMotivo_ = MotivoRed::Ninguno;
    maxClientes_ = std::max(1, std::min(kMaxClientes, maxClientes));
    std::uint32_t ip = 0;
    if (!ipEscucha.empty()) {
        DireccionUdp dir{};
        if (!DireccionUdp::desdeTexto(ipEscucha, 1, dir)) return false;
        ip = dir.ipRed;
    }
    if (!socket_.abrirServidor(puerto, ip)) return false;
    for (int i = 0; i < 2; ++i) escribirU64(secreto_ + 8 * i, aleatorio64());
    estado_ = EstadoSesion::Host;
    miPeerId_ = 0;
    proximoLugar_ = 1;
    return true;
}

bool SesionRed::conectarCliente(const std::string& ip, std::uint16_t puerto) {
    DireccionUdp dirHost{};
    if (!DireccionUdp::desdeTexto(ip, puerto, dirHost)) {
        cerrar();
        eventos_.clear();
        ultimoMotivo_ = MotivoRed::NombreNoResuelto;
        return false;
    }
    return conectarCliente(dirHost);
}

bool SesionRed::conectarCliente(const DireccionUdp& dirHost) {
    cerrar();
    eventos_.clear();
    ultimoMotivo_ = MotivoRed::Ninguno;
    if (!dirHost.valida()) return false;
    if (!socket_.abrirCliente()) return false;

    peers_[0] = PeerRemoto{};
    peers_[0].activo = true;
    peers_[0].id = 0;
    peers_[0].direccion = dirHost;
    estado_ = EstadoSesion::Conectando;
    miPeerId_ = -1;
    tiempoHandshake_ = 0.0f;
    timerReenvioHandshake_ = 0.0f;
    enviarSaludoCliente();
    return true;
}

void SesionRed::cerrar() {
    if (socket_.abierto()) {
        std::uint8_t token[8];
        if (estado_ == EstadoSesion::Host) {
            for (int i = 1; i <= kMaxClientes; ++i) {
                if (peers_[i].activo) {
                    escribirU64(token, peers_[i].token);
                    enviarPaquete(peers_[i].direccion, TipoPaquete::Desconexion, 0, 0,
                                  token, sizeof(token));
                }
            }
        } else if (estado_ == EstadoSesion::Conectado && peers_[0].activo) {
            escribirU64(token, miToken_);
            enviarPaquete(peers_[0].direccion, TipoPaquete::Desconexion,
                          static_cast<std::uint16_t>(std::max(0, miPeerId_)), 0,
                          token, sizeof(token));
        }
        ultimoMotivo_ = MotivoRed::CerradaLocal;
    }
    reiniciar();
}

bool SesionRed::expulsar(int peerId, MotivoRed motivo) {
    if (estado_ != EstadoSesion::Host || peerId < 1 || peerId > kMaxClientes ||
        !peers_[peerId].activo)
        return false;
    PeerRemoto& peer = peers_[peerId];
    std::uint8_t token[8];
    escribirU64(token, peer.token);
    // El aviso no es confiable: se manda dos veces. Si igual se pierde, el
    // cliente se entera al rato porque el servidor deja de contestarle.
    for (int i = 0; i < 2; ++i)
        enviarPaquete(peer.direccion, TipoPaquete::Desconexion, 0,
                      static_cast<std::uint16_t>(motivo), token, sizeof(token));
    soltarPeerHost(peer, motivo);
    return true;
}

void SesionRed::cerrarPorMotivo(MotivoRed motivo) {
    // Cierre que no pidio el script (rechazo, corte o mensaje perdido): queda
    // como evento para que el script se entere.
    if (estado_ == EstadoSesion::Conectando || estado_ == EstadoSesion::Conectado) {
        EventoRed ev;
        ev.tipo = estado_ == EstadoSesion::Conectando ? TipoEventoRed::ConexionFallida
                                                       : TipoEventoRed::ConexionPerdida;
        ev.peerId = 0;
        ev.motivo = motivo;
        if (eventos_.size() >= kMaxEventos) eventos_.pop_front();
        eventos_.push_back(ev);
    }
    if (motivo == MotivoRed::EnvioPerdido && estado_ == EstadoSesion::Conectado &&
        peers_[0].activo) {
        // Avisarle al servidor que nos vamos, para que libere el lugar.
        std::uint8_t token[8];
        escribirU64(token, miToken_);
        enviarPaquete(peers_[0].direccion, TipoPaquete::Desconexion,
                      static_cast<std::uint16_t>(std::max(0, miPeerId_)), 0, token,
                      sizeof(token));
    }
    ultimoMotivo_ = motivo;
    reiniciar();
}

int SesionRed::cantidadPeers() const noexcept {
    if (estado_ == EstadoSesion::Host) {
        int c = 0;
        for (int i = 1; i <= kMaxClientes; ++i) {
            if (peers_[i].activo) ++c;
        }
        return c;
    }
    return (estado_ == EstadoSesion::Conectado) ? 1 : 0;
}

std::vector<int> SesionRed::peersActivos() const {
    std::vector<int> ids;
    if (estado_ == EstadoSesion::Host) {
        for (int i = 1; i <= kMaxClientes; ++i)
            if (peers_[i].activo) ids.push_back(i);
    } else if (estado_ == EstadoSesion::Conectado && peers_[0].activo) {
        ids.push_back(0);
    }
    return ids;
}

const SesionRed::PeerRemoto* SesionRed::peerPorId(int peerId) const noexcept {
    if (estado_ == EstadoSesion::Host) {
        if (peerId >= 1 && peerId <= kMaxClientes && peers_[peerId].activo)
            return &peers_[peerId];
        return nullptr;
    }
    if (estado_ == EstadoSesion::Conectado && peerId == 0 && peers_[0].activo)
        return &peers_[0];
    return nullptr;
}

int SesionRed::espacioConfiable(int peerId) const noexcept {
    const PeerRemoto* peer = peerPorId(peerId);
    if (!peer) return -1;
    return kMaxPendientes - static_cast<int>(peer->pendientes.size());
}

float SesionRed::ping(int peerId) const noexcept {
    const PeerRemoto* peer = peerPorId(peerId);
    return peer ? peer->rttMs : -1.0f;
}

float SesionRed::perdida(int peerId) const noexcept {
    const PeerRemoto* peer = peerPorId(peerId);
    return peer ? peer->perdida : -1.0f;
}

void SesionRed::anotarPerdida(PeerRemoto& peer, bool perdido) noexcept {
    // Promedio movil: cada paquete pesa un 10 %.
    peer.perdida = peer.perdida * 0.9f + (perdido ? 0.1f : 0.0f);
}

void SesionRed::recibirPong(PeerRemoto& peer, std::uint16_t seq) {
    peer.tiempoSinActividad = 0.0f;
    if (!peer.esperandoPong || seq != peer.seqPing) return;
    peer.esperandoPong = false;
    const float muestra = std::chrono::duration<float, std::milli>(
                              std::chrono::steady_clock::now() - peer.envioPing)
                              .count();
    peer.rttMs = peer.rttMs < 0.0f ? muestra : peer.rttMs * 0.875f + muestra * 0.125f;
    anotarPerdida(peer, false);
}

int SesionRed::pendientesAck() const noexcept {
    int total = 0;
    for (int i = 0; i <= kMaxClientes; ++i) {
        if (peers_[i].activo) total += static_cast<int>(peers_[i].pendientes.size());
    }
    return total;
}

bool SesionRed::tomarMensaje(MensajeRecibido& out) {
    if (socket_.abierto() && estado_ != EstadoSesion::Desconectado) procesarEntrantes();
    if (colaRecibidos_.empty()) return false;
    out = std::move(colaRecibidos_.front());
    colaRecibidos_.pop_front();
    return true;
}

bool SesionRed::tomarEvento(EventoRed& out) {
    if (eventos_.empty()) return false;
    out = eventos_.front();
    eventos_.pop_front();
    return true;
}

bool SesionRed::enviarCrudo(const DireccionUdp& dest, const void* datos, int tam) {
    if (perdidaSimulada_ > 0) {
        semillaPerdida_ = semillaPerdida_ * 1664525u + 1013904223u;
        if (static_cast<int>((semillaPerdida_ >> 16) % 100u) < perdidaSimulada_) return true;
    }
    return socket_.enviar(dest, datos, tam);
}

void SesionRed::enviarPaquete(const DireccionUdp& dest, TipoPaquete tipo,
                              std::uint16_t peerId, std::uint16_t ack,
                              const void* payload, int tamPayload) {
    CabeceraPaquete cab{};
    cab.tipo = tipo;
    cab.peerId = peerId;
    cab.ack = ack;
    cab.payloadTam = static_cast<std::uint16_t>(payload ? tamPayload : 0);
    std::uint8_t buf[kTamCabeceraPaquete + 32];
    const int n = codificarPaquete(cab, payload, buf, sizeof(buf));
    if (n > 0) enviarCrudo(dest, buf, n);
}

void SesionRed::enviarSaludoCliente() {
    std::uint8_t carga[kTamRespuesta];
    escribirU16(carga, kVersionProtocolo);
    escribirU32(carga + 2, idJuego_);
    if (tieneDesafio_) {
        escribirU64(carga + kTamSaludo, desafioRecibido_);
        enviarPaquete(peers_[0].direccion, TipoPaquete::Respuesta, 0, 0, carga,
                      kTamRespuesta);
    } else {
        enviarPaquete(peers_[0].direccion, TipoPaquete::HandshakeReq, 0, 0, carga,
                      kTamSaludo);
    }
}

std::uint64_t SesionRed::desafioPara(const DireccionUdp& dir, std::uint64_t franja) const {
    std::uint8_t datos[14];
    escribirU32(datos, dir.ipRed);
    escribirU16(datos + 4, dir.puerto);
    escribirU64(datos + 6, franja);
    return sipHash24(secreto_, datos, sizeof(datos));
}

MotivoRed SesionRed::validarSaludo(const CabeceraPaquete& cab, const std::uint8_t* payload,
                                   int tamMinimo) const {
    if (!payload || cab.payloadTam < tamMinimo) return MotivoRed::VersionDistinta;
    if (leerU16(payload) != kVersionProtocolo) return MotivoRed::VersionDistinta;
    const std::uint32_t idJuegoCliente = leerU32(payload + 2);
    if (idJuego_ != 0 && idJuegoCliente != 0 && idJuego_ != idJuegoCliente)
        return MotivoRed::JuegoDistinto;
    return MotivoRed::Ninguno;
}

SesionRed::PeerRemoto* SesionRed::buscarPeerPorDireccion(const DireccionUdp& dir) {
    for (int i = 1; i <= maxClientes_; ++i) {
        if (peers_[i].activo && peers_[i].direccion == dir) return &peers_[i];
    }
    return nullptr;
}

SesionRed::PeerRemoto* SesionRed::asignarNuevoPeer(const DireccionUdp& dir) {
    if (PeerRemoto* existente = buscarPeerPorDireccion(dir)) return existente;
    // Se recorre desde el lugar siguiente al ultimo asignado: un jugador que
    // entra no recibe enseguida el id de uno que se acaba de ir.
    for (int k = 0; k < maxClientes_; ++k) {
        const int i = 1 + (proximoLugar_ - 1 + k) % maxClientes_;
        if (!peers_[i].activo) {
            peers_[i] = PeerRemoto{};
            peers_[i].activo = true;
            peers_[i].id = i;
            peers_[i].direccion = dir;
            peers_[i].token = aleatorio64();
            proximoLugar_ = 1 + i % maxClientes_;
            return &peers_[i];
        }
    }
    return nullptr;
}

void SesionRed::soltarPeerHost(PeerRemoto& peer, MotivoRed motivo) {
    const int id = peer.id;
    if (motivo == MotivoRed::EnvioPerdido) {
        std::uint8_t token[8];
        escribirU64(token, peer.token);
        enviarPaquete(peer.direccion, TipoPaquete::Desconexion, 0, 0, token, sizeof(token));
    }
    peer = PeerRemoto{};
    // Lo que mando y todavia nadie leyo se descarta: si el lugar se vuelve a
    // usar, esos mensajes no se le atribuyen al jugador nuevo.
    colaRecibidos_.erase(std::remove_if(colaRecibidos_.begin(), colaRecibidos_.end(),
                                        [id](const MensajeRecibido& m) {
                                            return m.peerId == id;
                                        }),
                         colaRecibidos_.end());
    EventoRed ev;
    ev.tipo = TipoEventoRed::JugadorDesconectado;
    ev.peerId = id;
    ev.motivo = motivo;
    if (eventos_.size() >= kMaxEventos) eventos_.pop_front();
    eventos_.push_back(ev);
}

void SesionRed::confirmarAck(PeerRemoto& peer, std::uint16_t seqAck) {
    for (auto it = peer.pendientes.begin(); it != peer.pendientes.end(); ++it) {
        if (it->seq == seqAck) {
            if (!it->reenviado) anotarPerdida(peer, false);
            peer.pendientes.erase(it);
            return;
        }
    }
}

bool SesionRed::yaRecibidoConfiable(PeerRemoto& peer, std::uint16_t seq) {
    if (peer.relRecibidos.empty()) peer.relRecibidos.assign(kVentanaConfiables, false);
    const auto bit = [](std::uint16_t s) {
        return static_cast<std::size_t>(s % kVentanaConfiables);
    };
    if (!peer.tieneRelRec) {
        peer.tieneRelRec = true;
        peer.ultimoSeqRelRec = seq;
        peer.relRecibidos[bit(seq)] = true;
        return false;
    }
    if (seqEsMasReciente(seq, peer.ultimoSeqRelRec)) {
        // Avanza la ventana: los lugares entre el anterior y este quedan
        // libres para los numeros nuevos.
        const int salto = static_cast<std::uint16_t>(seq - peer.ultimoSeqRelRec);
        const int limpiar = std::min(salto, kVentanaConfiables);
        for (int k = 1; k <= limpiar; ++k)
            peer.relRecibidos[bit(static_cast<std::uint16_t>(peer.ultimoSeqRelRec + k))] = false;
        peer.ultimoSeqRelRec = seq;
        peer.relRecibidos[bit(seq)] = true;
        return false;
    }
    const int atras = static_cast<std::uint16_t>(peer.ultimoSeqRelRec - seq);
    // Fuera de la ventana: es tan viejo que solo puede ser un reenvio.
    if (atras >= kVentanaConfiables) return true;
    if (peer.relRecibidos[bit(seq)]) return true;
    peer.relRecibidos[bit(seq)] = true;
    return false;
}

void SesionRed::manejarDatosRecibidos(PeerRemoto& peer, const CabeceraPaquete& cab,
                                      const std::uint8_t* payload) {
    if (cab.tipo == TipoPaquete::DatosReliable) {
        enviarPaquete(peer.direccion, TipoPaquete::Ack,
                      static_cast<std::uint16_t>(std::max(0, miPeerId_)), cab.seq);
        if (yaRecibidoConfiable(peer, cab.seq)) return;
    } else if (cab.tipo == TipoPaquete::DatosUnreliable) {
        if (peer.tieneUnrelRec && !seqEsMasReciente(cab.seq, peer.ultimoSeqUnrelRec)) {
            return;
        }
        peer.tieneUnrelRec = true;
        peer.ultimoSeqUnrelRec = cab.seq;
    }
    // Un mensaje vacio no lo puede mandar enviar(): se ignora.
    if (!payload || cab.payloadTam == 0) return;

    if (colaRecibidos_.size() >= kMaxColaRecibidos) colaRecibidos_.pop_front();
    MensajeRecibido msg;
    msg.peerId = peer.id;
    msg.confiable = (cab.canal & 1u) != 0;
    msg.capa = (cab.canal & 2u) != 0;
    if (payload && cab.payloadTam > 0) {
        msg.datos.assign(payload, payload + cab.payloadTam);
    }
    colaRecibidos_.push_back(std::move(msg));
}

void SesionRed::procesarPaqueteHost(const DireccionUdp& origen, const CabeceraPaquete& cab,
                                    const std::uint8_t* payload) {
    if (cab.tipo == TipoPaquete::HandshakeReq) {
        const MotivoRed motivo = validarSaludo(cab, payload, kTamSaludo);
        if (motivo != MotivoRed::Ninguno) {
            enviarPaquete(origen, TipoPaquete::Rechazo, 0, static_cast<std::uint16_t>(motivo));
            return;
        }
        // Todavia no se reserva nada: solo se contesta con el desafio.
        std::uint8_t desafio[8];
        const auto franja = static_cast<std::uint64_t>(reloj_ / kDuracionFranjaDesafio);
        escribirU64(desafio, desafioPara(origen, franja));
        enviarPaquete(origen, TipoPaquete::Desafio, 0, 0, desafio, sizeof(desafio));
        return;
    }

    if (cab.tipo == TipoPaquete::Respuesta) {
        const MotivoRed motivo = validarSaludo(cab, payload, kTamRespuesta);
        if (motivo != MotivoRed::Ninguno) {
            enviarPaquete(origen, TipoPaquete::Rechazo, 0, static_cast<std::uint16_t>(motivo));
            return;
        }
        const std::uint64_t recibido = leerU64(payload + kTamSaludo);
        const auto franja = static_cast<std::uint64_t>(reloj_ / kDuracionFranjaDesafio);
        const bool valido = recibido == desafioPara(origen, franja) ||
                            (franja > 0 && recibido == desafioPara(origen, franja - 1));
        if (!valido) return;  // desafio viejo o inventado: el cliente vuelve a pedir
        const bool yaEstaba = buscarPeerPorDireccion(origen) != nullptr;
        PeerRemoto* p = asignarNuevoPeer(origen);
        if (!p) {
            enviarPaquete(origen, TipoPaquete::Rechazo, 0,
                          static_cast<std::uint16_t>(MotivoRed::ServidorLleno));
            return;
        }
        p->tiempoSinActividad = 0.0f;
        std::uint8_t token[8];
        escribirU64(token, p->token);
        enviarPaquete(origen, TipoPaquete::HandshakeAck, static_cast<std::uint16_t>(p->id), 0,
                      token, sizeof(token));
        if (!yaEstaba) {
            EventoRed ev;
            ev.tipo = TipoEventoRed::JugadorConectado;
            ev.peerId = p->id;
            if (eventos_.size() >= kMaxEventos) eventos_.pop_front();
            eventos_.push_back(ev);
        }
        return;
    }

    PeerRemoto* peer = buscarPeerPorDireccion(origen);
    if (!peer) return;

    switch (cab.tipo) {
        case TipoPaquete::Ack:
            peer->tiempoSinActividad = 0.0f;
            confirmarAck(*peer, cab.ack);
            break;
        case TipoPaquete::Ping:
            peer->tiempoSinActividad = 0.0f;
            enviarPaquete(peer->direccion, TipoPaquete::Pong, 0, cab.ack);
            break;
        case TipoPaquete::Pong:
            recibirPong(*peer, cab.ack);
            break;
        case TipoPaquete::Desconexion:
            // Solo vale con el token que se le dio a ese jugador: un paquete
            // con la direccion falsificada no lo echa.
            if (payload && cab.payloadTam >= 8 && leerU64(payload) == peer->token)
                soltarPeerHost(*peer, MotivoRed::CerradaPorOtro);
            break;
        case TipoPaquete::DatosUnreliable:
        case TipoPaquete::DatosReliable:
            peer->tiempoSinActividad = 0.0f;
            manejarDatosRecibidos(*peer, cab, payload);
            break;
        default:
            break;
    }
}

void SesionRed::procesarPaqueteCliente(const DireccionUdp& origen, const CabeceraPaquete& cab,
                                       const std::uint8_t* payload) {
    if (!peers_[0].activo || origen != peers_[0].direccion) return;

    switch (cab.tipo) {
        case TipoPaquete::Desafio:
            if (estado_ == EstadoSesion::Conectando && payload && cab.payloadTam >= 8) {
                peers_[0].tiempoSinActividad = 0.0f;
                desafioRecibido_ = leerU64(payload);
                tieneDesafio_ = true;
                timerReenvioHandshake_ = 0.0f;
                enviarSaludoCliente();
            }
            break;
        case TipoPaquete::Rechazo:
            if (estado_ == EstadoSesion::Conectando) {
                cerrarPorMotivo(static_cast<MotivoRed>(cab.ack));
            }
            break;
        case TipoPaquete::HandshakeAck:
            // Solo la primera respuesta cuenta: estando conectado no se
            // cambia de id.
            if (estado_ == EstadoSesion::Conectando && payload && cab.payloadTam >= 8) {
                peers_[0].tiempoSinActividad = 0.0f;
                miPeerId_ = static_cast<int>(cab.peerId);
                miToken_ = leerU64(payload);
                estado_ = EstadoSesion::Conectado;
                EventoRed ev;
                ev.tipo = TipoEventoRed::Conectado;
                ev.peerId = 0;
                if (eventos_.size() >= kMaxEventos) eventos_.pop_front();
                eventos_.push_back(ev);
            }
            break;
        case TipoPaquete::Ack:
            peers_[0].tiempoSinActividad = 0.0f;
            confirmarAck(peers_[0], cab.ack);
            break;
        case TipoPaquete::Ping:
            peers_[0].tiempoSinActividad = 0.0f;
            enviarPaquete(peers_[0].direccion, TipoPaquete::Pong,
                          static_cast<std::uint16_t>(std::max(0, miPeerId_)), cab.ack);
            break;
        case TipoPaquete::Pong:
            recibirPong(peers_[0], cab.ack);
            break;
        case TipoPaquete::Desconexion:
            if (estado_ == EstadoSesion::Conectado && payload && cab.payloadTam >= 8 &&
                leerU64(payload) == miToken_) {
                // El servidor puede mandar el motivo (expulsado, rechazado).
                cerrarPorMotivo(cab.ack != 0 ? static_cast<MotivoRed>(cab.ack)
                                             : MotivoRed::CerradaPorOtro);
            }
            break;
        case TipoPaquete::DatosUnreliable:
        case TipoPaquete::DatosReliable:
            if (estado_ == EstadoSesion::Conectado) {
                peers_[0].tiempoSinActividad = 0.0f;
                manejarDatosRecibidos(peers_[0], cab, payload);
            }
            break;
        default:
            break;
    }
}

void SesionRed::procesarEntrantes() {
    std::uint8_t buf[kMaxPaqueteTotal];
    for (int iter = 0; iter < 256; ++iter) {
        if (!socket_.abierto()) break;
        DireccionUdp origen{};
        const int n = socket_.recibir(origen, buf, sizeof(buf));
        if (n <= 0) break;
        CabeceraPaquete cab{};
        const std::uint8_t* payload = nullptr;
        if (!decodificarPaquete(buf, n, cab, payload)) continue;

        if (estado_ == EstadoSesion::Host) {
            procesarPaqueteHost(origen, cab, payload);
        } else if (estado_ == EstadoSesion::Conectando || estado_ == EstadoSesion::Conectado) {
            procesarPaqueteCliente(origen, cab, payload);
        }
    }
}

void SesionRed::actualizar(float dt) {
    if (estado_ == EstadoSesion::Desconectado || !socket_.abierto()) return;
    const float paso = std::max(0.0f, std::min(0.25f, dt));
    reloj_ += paso;

    procesarEntrantes();
    if (estado_ == EstadoSesion::Desconectado) return;

    if (estado_ == EstadoSesion::Conectando) {
        tiempoHandshake_ += paso;
        timerReenvioHandshake_ += paso;
        if (timerReenvioHandshake_ >= kIntervaloReenvioHandshake) {
            timerReenvioHandshake_ = 0.0f;
            enviarSaludoCliente();
        }
        if (tiempoHandshake_ >= kTimeoutHandshake) {
            cerrarPorMotivo(MotivoRed::SinRespuesta);
        }
        return;
    }

    // Devuelve el motivo por el que hay que soltar al peer, o Ninguno.
    auto mantenerPeer = [&](PeerRemoto& peer) -> MotivoRed {
        if (!peer.activo) return MotivoRed::Ninguno;
        peer.tiempoSinActividad += paso;
        peer.tiempoPing += paso;

        if (peer.tiempoPing >= kIntervaloPing) {
            peer.tiempoPing = 0.0f;
            if (peer.esperandoPong) anotarPerdida(peer, true);
            peer.seqPing = static_cast<std::uint16_t>(peer.seqPing + 1);
            peer.esperandoPong = true;
            peer.envioPing = std::chrono::steady_clock::now();
            enviarPaquete(peer.direccion, TipoPaquete::Ping,
                          static_cast<std::uint16_t>(std::max(0, miPeerId_)), peer.seqPing);
        }

        for (auto& env : peer.pendientes) {
            env.tiempoDesdeEnvio += paso;
            env.tiempoTotal += paso;
            // Un confiable que no se confirma en el mismo tiempo que se da a
            // un peer callado no se va a entregar: la conexion no sirve.
            if (env.tiempoTotal >= kTimeoutPeer) return MotivoRed::EnvioPerdido;
            if (env.tiempoDesdeEnvio >= kIntervaloRetransmitir) {
                env.tiempoDesdeEnvio = 0.0f;
                env.reenviado = true;
                anotarPerdida(peer, true);
                enviarCrudo(peer.direccion, env.paqueteCodificado.data(),
                            static_cast<int>(env.paqueteCodificado.size()));
            }
        }

        if (peer.tiempoSinActividad >= kTimeoutPeer) return MotivoRed::SinRespuesta;
        return MotivoRed::Ninguno;
    };

    if (estado_ == EstadoSesion::Host) {
        for (int i = 1; i <= maxClientes_; ++i) {
            const MotivoRed motivo = mantenerPeer(peers_[i]);
            if (motivo != MotivoRed::Ninguno) soltarPeerHost(peers_[i], motivo);
        }
    } else if (estado_ == EstadoSesion::Conectado) {
        const MotivoRed motivo = mantenerPeer(peers_[0]);
        if (motivo != MotivoRed::Ninguno) cerrarPorMotivo(motivo);
    }
}

bool SesionRed::enviarAPeer(PeerRemoto& peer, const void* datos, int tam, bool confiable,
                            bool capa) {
    if (!peer.activo || !datos || tam <= 0 || tam > kMaxPayloadPaquete) return false;
    if (confiable && static_cast<int>(peer.pendientes.size()) >= kMaxPendientes) return false;
    CabeceraPaquete cab{};
    cab.tipo = confiable ? TipoPaquete::DatosReliable : TipoPaquete::DatosUnreliable;
    cab.canal = static_cast<std::uint8_t>((confiable ? 1u : 0u) | (capa ? 2u : 0u));
    cab.seq = confiable ? peer.proxSeqRel++ : peer.proxSeqUnrel++;
    cab.peerId = static_cast<std::uint16_t>(std::max(0, miPeerId_));
    cab.payloadTam = static_cast<std::uint16_t>(tam);

    std::uint8_t buf[kMaxPaqueteTotal];
    const int n = codificarPaquete(cab, datos, buf, sizeof(buf));
    if (n <= 0) return false;

    enviarCrudo(peer.direccion, buf, n);
    if (confiable) {
        EnvioConfiable env;
        env.seq = cab.seq;
        env.paqueteCodificado.assign(buf, buf + n);
        peer.pendientes.push_back(std::move(env));
    }
    return true;
}

bool SesionRed::enviar(int peerDestino, const void* datos, int tam, bool confiable,
                       bool capa) {
    if (!socket_.abierto() || !datos || tam <= 0 || tam > kMaxPayloadPaquete) return false;
    if (estado_ == EstadoSesion::Host) {
        if (peerDestino < 0) {
            bool alguno = false;
            bool todos = true;
            for (int i = 1; i <= maxClientes_; ++i) {
                if (peers_[i].activo) {
                    alguno = true;
                    if (!enviarAPeer(peers_[i], datos, tam, confiable, capa)) todos = false;
                }
            }
            return alguno && todos;
        }
        if (peerDestino >= 1 && peerDestino <= maxClientes_ && peers_[peerDestino].activo) {
            return enviarAPeer(peers_[peerDestino], datos, tam, confiable, capa);
        }
        return false;
    }
    if (estado_ == EstadoSesion::Conectado && peers_[0].activo) {
        return enviarAPeer(peers_[0], datos, tam, confiable, capa);
    }
    return false;
}

int SesionRed::recibir(int* outPeerId, void* buffer, int maxTam) {
    // Drena paquetes recien llegados al socket para latencia minima
    if (socket_.abierto() && estado_ != EstadoSesion::Desconectado) {
        procesarEntrantes();
    }
    if (colaRecibidos_.empty()) return 0;

    const MensajeRecibido& frente = colaRecibidos_.front();
    const int tam = static_cast<int>(frente.datos.size());
    if (!buffer || maxTam < tam) {
        // No alcanza: se avisa cuanto hace falta y el mensaje no se pierde.
        if (outPeerId) *outPeerId = frente.peerId;
        return -tam;
    }
    if (tam > 0) std::memcpy(buffer, frente.datos.data(), static_cast<std::size_t>(tam));
    if (outPeerId) *outPeerId = frente.peerId;
    colaRecibidos_.pop_front();
    return tam;
}

}  // namespace FunshiRed
