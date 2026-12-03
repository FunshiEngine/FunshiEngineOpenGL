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

namespace FunshiRed {

namespace {

constexpr float kIntervaloRetransmitir = 0.14f;
constexpr float kIntervaloPing = 1.50f;
constexpr float kTimeoutPeer = 8.00f;
constexpr float kTimeoutHandshake = 6.00f;
constexpr int kMaxIntentosConfiable = 24;
constexpr std::size_t kMaxColaRecibidos = 512;

}  // namespace

SesionRed& sesionRedGlobal() {
    static SesionRed instancia;
    return instancia;
}

bool SesionRed::iniciarHost(std::uint16_t puerto, int maxClientes) {
    cerrar();
    maxClientes_ = std::max(1, std::min(kMaxClientes, maxClientes));
    if (!socket_.abrirServidor(puerto)) return false;
    estado_ = EstadoSesion::Host;
    miPeerId_ = 0;
    return true;
}

bool SesionRed::conectarCliente(const std::string& ip, std::uint16_t puerto) {
    cerrar();
    DireccionUdp dirHost{};
    if (!DireccionUdp::desdeTexto(ip, puerto, dirHost)) return false;
    if (!socket_.abrirCliente()) return false;

    peers_[0] = PeerRemoto{};
    peers_[0].activo = true;
    peers_[0].id = 0;
    peers_[0].direccion = dirHost;
    estado_ = EstadoSesion::Conectando;
    miPeerId_ = -1;
    tiempoHandshake_ = 0.0f;
    timerReenvioHandshake_ = 0.0f;
    enviarPaqueteSimple(dirHost, TipoPaquete::HandshakeReq, 0);
    return true;
}

void SesionRed::cerrar() {
    if (socket_.abierto()) {
        if (estado_ == EstadoSesion::Host) {
            for (int i = 1; i <= kMaxClientes; ++i) {
                if (peers_[i].activo) {
                    enviarPaqueteSimple(peers_[i].direccion, TipoPaquete::Desconexion, 0);
                }
            }
        } else if (estado_ == EstadoSesion::Conectado && peers_[0].activo) {
            enviarPaqueteSimple(peers_[0].direccion, TipoPaquete::Desconexion,
                                static_cast<std::uint16_t>(std::max(0, miPeerId_)));
        }
    }
    socket_.cerrar();
    estado_ = EstadoSesion::Desconectado;
    miPeerId_ = -1;
    for (int i = 0; i <= kMaxClientes; ++i) peers_[i] = PeerRemoto{};
    colaRecibidos_.clear();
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

int SesionRed::pendientesAck() const noexcept {
    int total = 0;
    for (int i = 0; i <= kMaxClientes; ++i) {
        if (peers_[i].activo) total += static_cast<int>(peers_[i].pendientes.size());
    }
    return total;
}

void SesionRed::enviarPaqueteSimple(const DireccionUdp& dest, TipoPaquete tipo,
                                    std::uint16_t peerId, std::uint16_t ack) {
    CabeceraPaquete cab{};
    cab.tipo = tipo;
    cab.peerId = peerId;
    cab.ack = ack;
    std::uint8_t buf[kTamCabeceraPaquete];
    const int n = codificarPaquete(cab, nullptr, buf, sizeof(buf));
    if (n > 0) socket_.enviar(dest, buf, n);
}

SesionRed::PeerRemoto* SesionRed::buscarPeerPorDireccion(const DireccionUdp& dir) {
    for (int i = 1; i <= maxClientes_; ++i) {
        if (peers_[i].activo && peers_[i].direccion == dir) return &peers_[i];
    }
    return nullptr;
}

SesionRed::PeerRemoto* SesionRed::asignarNuevoPeer(const DireccionUdp& dir) {
    if (PeerRemoto* existente = buscarPeerPorDireccion(dir)) return existente;
    for (int i = 1; i <= maxClientes_; ++i) {
        if (!peers_[i].activo) {
            peers_[i] = PeerRemoto{};
            peers_[i].activo = true;
            peers_[i].id = i;
            peers_[i].direccion = dir;
            return &peers_[i];
        }
    }
    return nullptr;
}

void SesionRed::confirmarAck(PeerRemoto& peer, std::uint16_t seqAck) {
    for (auto it = peer.pendientes.begin(); it != peer.pendientes.end(); ++it) {
        if (it->seq == seqAck) {
            peer.pendientes.erase(it);
            return;
        }
    }
}

bool SesionRed::yaRecibidoConfiable(PeerRemoto& peer, std::uint16_t seq) {
    for (std::uint16_t prev : peer.recientesRelRec) {
        if (prev == seq) return true;
    }
    peer.recientesRelRec.push_back(seq);
    if (peer.recientesRelRec.size() > 64) {
        peer.recientesRelRec.erase(peer.recientesRelRec.begin());
    }
    return false;
}

void SesionRed::manejarDatosRecibidos(PeerRemoto& peer, const CabeceraPaquete& cab,
                                      const std::uint8_t* payload) {
    if (cab.tipo == TipoPaquete::DatosReliable) {
        enviarPaqueteSimple(peer.direccion, TipoPaquete::Ack,
                            static_cast<std::uint16_t>(std::max(0, miPeerId_)), cab.seq);
        if (yaRecibidoConfiable(peer, cab.seq)) return;
    } else if (cab.tipo == TipoPaquete::DatosUnreliable) {
        if (peer.tieneUnrelRec && !seqEsMasReciente(cab.seq, peer.ultimoSeqUnrelRec)) {
            return;
        }
        peer.tieneUnrelRec = true;
        peer.ultimoSeqUnrelRec = cab.seq;
    }

    if (colaRecibidos_.size() >= kMaxColaRecibidos) colaRecibidos_.pop_front();
    MensajeRecibido msg;
    msg.peerId = peer.id;
    if (payload && cab.payloadTam > 0) {
        msg.datos.assign(payload, payload + cab.payloadTam);
    }
    colaRecibidos_.push_back(std::move(msg));
}

void SesionRed::procesarPaqueteHost(const DireccionUdp& origen, const CabeceraPaquete& cab,
                                    const std::uint8_t* payload) {
    if (cab.tipo == TipoPaquete::HandshakeReq) {
        PeerRemoto* p = asignarNuevoPeer(origen);
        if (!p) return;
        p->tiempoSinActividad = 0.0f;
        enviarPaqueteSimple(origen, TipoPaquete::HandshakeAck,
                            static_cast<std::uint16_t>(p->id));
        return;
    }

    PeerRemoto* peer = buscarPeerPorDireccion(origen);
    if (!peer) return;
    peer->tiempoSinActividad = 0.0f;

    switch (cab.tipo) {
        case TipoPaquete::Ack:
            confirmarAck(*peer, cab.ack);
            break;
        case TipoPaquete::Ping:
            enviarPaqueteSimple(peer->direccion, TipoPaquete::Pong, 0);
            break;
        case TipoPaquete::Pong:
            break;
        case TipoPaquete::Desconexion:
            *peer = PeerRemoto{};
            break;
        case TipoPaquete::DatosUnreliable:
        case TipoPaquete::DatosReliable:
            manejarDatosRecibidos(*peer, cab, payload);
            break;
        default:
            break;
    }
}

void SesionRed::procesarPaqueteCliente(const DireccionUdp& origen, const CabeceraPaquete& cab,
                                       const std::uint8_t* payload) {
    if (!peers_[0].activo || origen != peers_[0].direccion) return;
    peers_[0].tiempoSinActividad = 0.0f;

    switch (cab.tipo) {
        case TipoPaquete::HandshakeAck:
            if (estado_ == EstadoSesion::Conectando || estado_ == EstadoSesion::Conectado) {
                miPeerId_ = static_cast<int>(cab.peerId);
                estado_ = EstadoSesion::Conectado;
            }
            break;
        case TipoPaquete::Ack:
            confirmarAck(peers_[0], cab.ack);
            break;
        case TipoPaquete::Ping:
            enviarPaqueteSimple(peers_[0].direccion, TipoPaquete::Pong,
                                static_cast<std::uint16_t>(std::max(0, miPeerId_)));
            break;
        case TipoPaquete::Pong:
            break;
        case TipoPaquete::Desconexion:
            cerrar();
            break;
        case TipoPaquete::DatosUnreliable:
        case TipoPaquete::DatosReliable:
            if (estado_ == EstadoSesion::Conectado) {
                manejarDatosRecibidos(peers_[0], cab, payload);
            }
            break;
        default:
            break;
    }
}

void SesionRed::procesarEntrantes() {
    std::uint8_t buf[kMaxPaqueteTotal];
    for (int iter = 0; iter < 128; ++iter) {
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

    procesarEntrantes();

    if (estado_ == EstadoSesion::Conectando) {
        tiempoHandshake_ += paso;
        timerReenvioHandshake_ += paso;
        if (timerReenvioHandshake_ >= 0.30f) {
            timerReenvioHandshake_ = 0.0f;
            enviarPaqueteSimple(peers_[0].direccion, TipoPaquete::HandshakeReq, 0);
        }
        if (tiempoHandshake_ >= kTimeoutHandshake) {
            cerrar();
        }
        return;
    }

    auto mantenerPeer = [&](PeerRemoto& peer, bool esClienteAlHost) {
        if (!peer.activo) return;
        peer.tiempoSinActividad += paso;
        peer.tiempoPing += paso;

        if (peer.tiempoPing >= kIntervaloPing) {
            peer.tiempoPing = 0.0f;
            enviarPaqueteSimple(peer.direccion, TipoPaquete::Ping,
                                static_cast<std::uint16_t>(std::max(0, miPeerId_)));
        }

        for (auto it = peer.pendientes.begin(); it != peer.pendientes.end();) {
            it->tiempoDesdeEnvio += paso;
            if (it->tiempoDesdeEnvio >= kIntervaloRetransmitir) {
                it->tiempoDesdeEnvio = 0.0f;
                ++it->intentos;
                if (it->intentos > kMaxIntentosConfiable) {
                    it = peer.pendientes.erase(it);
                    continue;
                }
                socket_.enviar(peer.direccion, it->paqueteCodificado.data(),
                               static_cast<int>(it->paqueteCodificado.size()));
            }
            ++it;
        }

        if (peer.tiempoSinActividad >= kTimeoutPeer) {
            if (esClienteAlHost) {
                cerrar();
            } else {
                peer = PeerRemoto{};
            }
        }
    };

    if (estado_ == EstadoSesion::Host) {
        for (int i = 1; i <= maxClientes_; ++i) mantenerPeer(peers_[i], false);
    } else if (estado_ == EstadoSesion::Conectado) {
        mantenerPeer(peers_[0], true);
    }
}

void SesionRed::enviarAPeer(PeerRemoto& peer, const void* datos, int tam, bool confiable) {
    if (!peer.activo || !datos || tam <= 0 || tam > kMaxPayloadPaquete) return;
    CabeceraPaquete cab{};
    cab.tipo = confiable ? TipoPaquete::DatosReliable : TipoPaquete::DatosUnreliable;
    cab.canal = confiable ? 1 : 0;
    cab.seq = confiable ? peer.proxSeqRel++ : peer.proxSeqUnrel++;
    cab.peerId = static_cast<std::uint16_t>(std::max(0, miPeerId_));
    cab.payloadTam = static_cast<std::uint16_t>(tam);

    std::uint8_t buf[kMaxPaqueteTotal];
    const int n = codificarPaquete(cab, datos, buf, sizeof(buf));
    if (n <= 0) return;

    socket_.enviar(peer.direccion, buf, n);
    if (confiable) {
        EnvioConfiable env;
        env.seq = cab.seq;
        env.paqueteCodificado.assign(buf, buf + n);
        env.tiempoDesdeEnvio = 0.0f;
        env.intentos = 1;
        peer.pendientes.push_back(std::move(env));
        if (peer.pendientes.size() > 128) peer.pendientes.pop_front();
    }
}

bool SesionRed::enviar(int peerDestino, const void* datos, int tam, bool confiable) {
    if (!socket_.abierto() || !datos || tam <= 0 || tam > kMaxPayloadPaquete) return false;
    if (estado_ == EstadoSesion::Host) {
        if (peerDestino < 0) {
            bool alguno = false;
            for (int i = 1; i <= maxClientes_; ++i) {
                if (peers_[i].activo) {
                    enviarAPeer(peers_[i], datos, tam, confiable);
                    alguno = true;
                }
            }
            return alguno;
        }
        if (peerDestino >= 1 && peerDestino <= maxClientes_ && peers_[peerDestino].activo) {
            enviarAPeer(peers_[peerDestino], datos, tam, confiable);
            return true;
        }
        return false;
    }
    if (estado_ == EstadoSesion::Conectado && peers_[0].activo) {
        enviarAPeer(peers_[0], datos, tam, confiable);
        return true;
    }
    return false;
}

int SesionRed::recibir(int* outPeerId, void* buffer, int maxTam) {
    if (!buffer || maxTam <= 0) return -1;
    // Drena paquetes recien llegados al socket para latencia minima
    if (socket_.abierto() && estado_ != EstadoSesion::Desconectado) {
        procesarEntrantes();
    }
    if (colaRecibidos_.empty()) return 0;

    const MensajeRecibido& frente = colaRecibidos_.front();
    const int copiar = std::min(maxTam, static_cast<int>(frente.datos.size()));
    if (copiar > 0) {
        std::memcpy(buffer, frente.datos.data(), static_cast<std::size_t>(copiar));
    }
    if (outPeerId) *outPeerId = frente.peerId;
    colaRecibidos_.pop_front();
    return copiar;
}

}  // namespace FunshiRed
