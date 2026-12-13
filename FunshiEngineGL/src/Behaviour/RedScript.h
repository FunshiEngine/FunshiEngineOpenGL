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
// Red para scripts C++ (servicios v21). Se usa desde IScriptBehaviour con
// red():
//
//   red().iniciarServidor(7777);                     // o
//   red().conectar("mi-servidor.com", 7777, "clave", "Ivan");
//
//   red().alRecibir("disparo", [this](int jugador, LectorMensaje& m) {
//       float x = m.real(), y = m.real();
//       ...
//   });
//   EscritorMensaje m;
//   m.real(x).real(y);
//   red().enviarATodos("disparo", m, CanalRed::EnOrden);
//
// Los oyentes son de este script: se quitan solos al detenerlo, recargarlo o
// cambiar de escena. Todo se usa desde el hilo principal.
#ifndef FUNSHI_RED_SCRIPT_H
#define FUNSHI_RED_SCRIPT_H

#include "ScriptGameObject.h"

#include <cstdint>
#include <cstring>
#include <functional>
#include <string>
#include <utility>
#include <vector>

namespace MotorScript {

enum class CanalRed : int {
    NoConfiable = 0,  // puede perderse (posiciones que se mandan seguido)
    Confiable   = 1,  // llega siempre, en cualquier orden
    EnOrden     = 2,  // llega siempre y en el orden en que se mando
};

// Por que se corto o fallo una conexion.
enum class MotivoRed : int {
    Ninguno = 0,
    CerradaPorOtro = 1,        // el otro lado cerro
    SinRespuesta = 2,          // no llego nada por demasiado tiempo
    ServidorLleno = 3,
    VersionDistinta = 4,       // motores con versiones de red distintas
    JuegoDistinto = 5,         // el servidor es de otro juego (idJuego)
    ClaveIncorrecta = 6,
    EnvioPerdido = 7,          // un mensaje confiable no se pudo entregar
    CerradaLocal = 8,          // la cerro este lado
    RechazadoPorServidor = 9,  // el servidor dijo que no en alPedirEntrada
    Expulsado = 10,
    NombreNoResuelto = 11,     // la direccion no existe
    SinEntrada = 12,           // no completo la entrada a tiempo
};

// Arma un mensaje: numeros en little-endian, textos con su largo delante.
class EscritorMensaje {
public:
    EscritorMensaje& entero(std::int32_t v) { return poner(&v, 4); }
    EscritorMensaje& real(float v) { return poner(&v, 4); }
    EscritorMensaje& logico(bool v) {
        bytes_.push_back(v ? 1 : 0);
        return *this;
    }
    EscritorMensaje& texto(const std::string& v) {
        const std::uint16_t n = static_cast<std::uint16_t>(v.size() > 65535 ? 65535 : v.size());
        bytes_.push_back(static_cast<std::uint8_t>(n & 0xFF));
        bytes_.push_back(static_cast<std::uint8_t>(n >> 8));
        bytes_.insert(bytes_.end(), v.begin(), v.begin() + n);
        return *this;
    }
    EscritorMensaje& bytes(const void* datos, int tam) {
        if (datos && tam > 0) {
            const auto* p = static_cast<const std::uint8_t*>(datos);
            bytes_.insert(bytes_.end(), p, p + tam);
        }
        return *this;
    }
    const void* datos() const { return bytes_.data(); }
    int tam() const { return static_cast<int>(bytes_.size()); }
    void vaciar() { bytes_.clear(); }

private:
    std::vector<std::uint8_t> bytes_;
    EscritorMensaje& poner(const void* v, int n) {
        std::uint8_t b[4];
        std::memcpy(b, v, 4);
        if (!esLittleEndian()) std::swap(b[0], b[3]), std::swap(b[1], b[2]);
        bytes_.insert(bytes_.end(), b, b + n);
        return *this;
    }
    static bool esLittleEndian() {
        const std::uint16_t x = 1;
        std::uint8_t b;
        std::memcpy(&b, &x, 1);
        return b == 1;
    }
    friend class LectorMensaje;
};

// Lee un mensaje en el mismo orden en que se armo. Si faltan datos devuelve
// 0, false o "" y ok() pasa a false.
class LectorMensaje {
public:
    LectorMensaje(const void* datos, int tam)
        : p_(static_cast<const std::uint8_t*>(datos)), tam_(datos ? tam : 0) {}
    std::int32_t entero() {
        std::int32_t v = 0;
        sacar(&v);
        return v;
    }
    float real() {
        float v = 0.0f;
        sacar(&v);
        return v;
    }
    bool logico() {
        if (pos_ + 1 > tam_) return falta();
        return p_[pos_++] != 0;
    }
    std::string texto() {
        if (pos_ + 2 > tam_) return falta(), std::string();
        const int n = p_[pos_] | (p_[pos_ + 1] << 8);
        if (pos_ + 2 + n > tam_) return falta(), std::string();
        std::string s(reinterpret_cast<const char*>(p_ + pos_ + 2), static_cast<std::size_t>(n));
        pos_ += 2 + n;
        return s;
    }
    const void* datos() const { return p_; }
    int tam() const { return tam_; }
    int quedan() const { return tam_ - pos_; }
    bool ok() const { return ok_; }

private:
    const std::uint8_t* p_;
    int tam_;
    int pos_ = 0;
    bool ok_ = true;
    bool falta() {
        ok_ = false;
        pos_ = tam_;
        return false;
    }
    void sacar(void* v) {
        if (pos_ + 4 > tam_) {
            falta();
            return;
        }
        std::uint8_t b[4];
        std::memcpy(b, p_ + pos_, 4);
        if (!EscritorMensaje::esLittleEndian()) std::swap(b[0], b[3]), std::swap(b[1], b[2]);
        std::memcpy(v, b, 4);
        pos_ += 4;
    }
};

class Red {
public:
    explicit Red(const ScriptServices* s) : s_(s && s->version >= 21 ? s : nullptr) {}

    // false si este motor no trae la red nueva.
    bool disponible() const { return s_ != nullptr; }

    // Abre la partida. clave vacia: entra cualquiera. idJuego != 0 deja
    // afuera a otros juegos. dedicado: el servidor no juega (sin jugador 0).
    bool iniciarServidor(int puerto, int maxJugadores = 8, const std::string& clave = "",
                         unsigned idJuego = 0, bool dedicado = false,
                         const std::string& ipEscucha = "") const {
        return s_ && s_->redIniciarServidor(puerto, maxJugadores, clave.c_str(), idJuego,
                                            ipEscucha.c_str(), !dedicado);
    }
    // direccion: IP o nombre. datosEntrada llega al servidor (alPedirEntrada).
    bool conectar(const std::string& direccion, int puerto, const std::string& clave = "",
                  const std::string& datosEntrada = "", unsigned idJuego = 0) const {
        return s_ && s_->redConectarA(direccion.c_str(), puerto, clave.c_str(),
                                      datosEntrada.c_str(), idJuego);
    }
    void desconectar() const {
        if (s_) s_->redCerrar();
    }
    bool expulsar(int jugador) const { return s_ && s_->redExpulsar(jugador); }

    bool esServidor() const { return s_ && s_->redEstado() == 1; }
    bool conectando() const { return s_ && s_->redEstado() == 2; }
    bool estaConectado() const { return s_ && s_->redEstado() == 3; }
    // En una partida (como servidor o ya adentro como cliente).
    bool enPartida() const { return esServidor() || estaConectado(); }
    // 0 el servidor, 1.. los clientes, -1 sin partida.
    int miId() const { return s_ ? s_->redMiPeerId() : -1; }
    std::vector<int> jugadores() const {
        std::vector<int> ids;
        if (!s_) return ids;
        int n = s_->redJugadores(nullptr, 0);
        ids.resize(static_cast<std::size_t>(n > 0 ? n : 0));
        if (n > 0) n = s_->redJugadores(ids.data(), n);
        ids.resize(static_cast<std::size_t>(n > 0 ? n : 0));
        return ids;
    }
    float ping(int jugador = 0) const { return s_ ? s_->redPing(jugador) : -1.0f; }
    float perdida(int jugador = 0) const { return s_ ? s_->redPerdida(jugador) : 0.0f; }
    MotivoRed ultimoMotivo() const {
        return s_ ? static_cast<MotivoRed>(s_->redUltimoMotivo()) : MotivoRed::Ninguno;
    }

    bool enviar(int jugador, const std::string& tipo, const EscritorMensaje& m,
                CanalRed canal = CanalRed::EnOrden) const {
        return enviar(jugador, tipo, m.datos(), m.tam(), canal);
    }
    bool enviar(int jugador, const std::string& tipo, const void* datos, int tam,
                CanalRed canal = CanalRed::EnOrden) const {
        return s_ && s_->redEnviarMensaje(jugador, tipo.c_str(), datos, tam,
                                          static_cast<int>(canal));
    }
    // Del servidor a todos; del cliente, al servidor.
    bool enviarATodos(const std::string& tipo, const EscritorMensaje& m,
                      CanalRed canal = CanalRed::EnOrden) const {
        return enviar(-1, tipo, m, canal);
    }

    // Mensajes que no tomo ningun oyente: false si no hay.
    bool recibir(int& jugador, std::string& tipo, std::vector<std::uint8_t>& datos) const {
        if (!s_) return false;
        char t[40] = {0};
        int canal = 0;
        int tam = 0;
        int r = s_->redRecibirMensaje(&jugador, t, sizeof(t), &canal, nullptr, 0, &tam);
        if (r == 0) return false;
        datos.resize(static_cast<std::size_t>(tam));
        r = s_->redRecibirMensaje(&jugador, t, sizeof(t), &canal,
                                  datos.empty() ? nullptr : datos.data(), tam, &tam);
        tipo = t;
        return r == 1;
    }

    // --- Avisos. Devuelven un id para quitarOyente (0 si no se pudo). ---
    int alRecibir(const std::string& tipo,
                  std::function<void(int jugador, LectorMensaje& mensaje)> f) const {
        return suscribir(7, tipo, [f](AvisoRedScript& a) {
            LectorMensaje m(a.datos, a.tam);
            f(a.jugador, m);
        });
    }
    // Servidor: entro un jugador.
    int alConectarJugador(std::function<void(int jugador)> f) const {
        return suscribir(1, "", [f](AvisoRedScript& a) { f(a.jugador); });
    }
    // Servidor: se fue un jugador.
    int alDesconectarJugador(std::function<void(int jugador, MotivoRed motivo)> f) const {
        return suscribir(2, "", [f](AvisoRedScript& a) {
            f(a.jugador, static_cast<MotivoRed>(a.motivo));
        });
    }
    // Cliente: entre a la partida.
    int alConectarse(std::function<void()> f) const {
        return suscribir(3, "", [f](AvisoRedScript&) { f(); });
    }
    // Cliente: no pude entrar.
    int alFallarConexion(std::function<void(MotivoRed motivo)> f) const {
        return suscribir(4, "", [f](AvisoRedScript& a) { f(static_cast<MotivoRed>(a.motivo)); });
    }
    // Cliente: estaba adentro y se corto.
    int alPerderConexion(std::function<void(MotivoRed motivo)> f) const {
        return suscribir(5, "", [f](AvisoRedScript& a) { f(static_cast<MotivoRed>(a.motivo)); });
    }
    // Servidor: alguien quiere entrar con ese texto. Devolver false lo deja afuera.
    int alPedirEntrada(std::function<bool(int jugador, const std::string& texto)> f) const {
        return suscribir(6, "", [f](AvisoRedScript& a) {
            a.aceptar = f(a.jugador, a.texto ? std::string(a.texto) : std::string());
        });
    }
    bool quitarOyente(int id) const { return s_ && s_->redDesuscribir(id); }

    // --- Escenas (servicios v22) ---
    // Solo el servidor: pasa a esa escena junto con todos los jugadores (los
    // que entran despues van directo a ella). Mientras una escena carga, los
    // mensajes esperan a los scripts de la escena nueva.
    bool cambiarEscenaParaTodos(const std::string& escena) const {
        return s_ && s_->version >= 22 && s_->redCambiarEscenaParaTodos(escena.c_str());
    }
    // Servidor: todos los jugadores terminaron de cargar esa escena.
    int alEscenaListaEnTodos(std::function<void(const std::string& escena)> f) const {
        if (!s_ || s_->version < 22) return 0;
        return suscribir(8, "", [f](AvisoRedScript& a) {
            f(a.texto ? std::string(a.texto) : std::string());
        });
    }

private:
    const ScriptServices* s_;

    struct Oyente {
        std::function<void(AvisoRedScript&)> f;
        static void llamar(void* d, AvisoRedScript* a) { static_cast<Oyente*>(d)->f(*a); }
        static void liberar(void* d) { delete static_cast<Oyente*>(d); }
    };
    int suscribir(int aviso, const std::string& tipo,
                  std::function<void(AvisoRedScript&)> f) const {
        if (!s_ || !f) return 0;
        auto* o = new Oyente{std::move(f)};
        return s_->redSuscribir(aviso, tipo.c_str(), &Oyente::llamar, &Oyente::liberar, o);
    }
};

}  // namespace MotorScript

#endif  // FUNSHI_RED_SCRIPT_H
