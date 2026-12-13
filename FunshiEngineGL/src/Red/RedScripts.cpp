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
#include "RedScripts.h"

#include "../Hilos/TareasScript.h"

#include <algorithm>
#include <cstring>
#include <iostream>
#include <mutex>
#include <random>
#include <thread>

namespace FunshiRed {

namespace {

// Primer byte de cada mensaje de la capa.
constexpr std::uint8_t kBitsCanal = 0x03;
constexpr std::uint8_t kControl = 0x04;
constexpr std::uint8_t kTrozo = 0x08;
constexpr std::uint8_t kPrimero = 0x10;
constexpr std::uint8_t kUltimo = 0x20;

// Mensajes de control de la entrada.
constexpr std::uint8_t kBienvenida = 1;  // servidor -> cliente: numero (u64)
constexpr std::uint8_t kEntrada = 2;     // cliente -> servidor: prueba (u64) + texto
constexpr std::uint8_t kAceptado = 3;    // servidor -> cliente
// Cambio de escena para todos.
constexpr std::uint8_t kEscena = 4;       // servidor -> cliente: nombre
constexpr std::uint8_t kEscenaLista = 5;  // cliente -> servidor: nombre

constexpr int kTamTrozo = 1100;
constexpr std::size_t kMaxColaTipada = 1024;
constexpr std::size_t kMaxColaCruda = 512;
constexpr std::size_t kMaxFueraDeOrden = 1024;
constexpr std::size_t kMaxRetenidos = 256;

bool usaOrden(std::uint8_t marca) {
    return (marca & kBitsCanal) == static_cast<std::uint8_t>(CanalRed::EnOrden) ||
           (marca & (kControl | kTrozo)) != 0;
}

std::uint64_t numeroAlAzar() {
    static std::mt19937_64 generador = [] {
        std::random_device rd;
        std::seed_seq semilla{rd(), rd(), rd(), rd(), rd(), rd()};
        return std::mt19937_64(semilla);
    }();
    std::uint64_t v = 0;
    while (v == 0) v = generador();
    return v;
}

void agregar(std::vector<std::uint8_t>& v, const void* p, std::size_t n) {
    const auto* b = static_cast<const std::uint8_t*>(p);
    v.insert(v.end(), b, b + n);
}

}  // namespace

struct RedScripts::Resolucion {
    std::mutex mutex;
    bool lista = false;
    bool ok = false;
    DireccionUdp direccion{};
};

RedScripts& RedScripts::global() {
    static RedScripts instancia(sesionRedGlobal());
    return instancia;
}

RedScripts::RedScripts(SesionRed& sesion) : sesion_(sesion) {}

RedScripts::~RedScripts() {
    desconectar();
    quitarDe(nullptr);
}

void RedScripts::reiniciarEstado() {
    estado_ = EstadoRed::Desconectado;
    resolucion_.reset();
    equipos_.clear();
    colaTipada_.clear();
    colaCruda_.clear();
    escenaRemota_.clear();
    escenaPartida_.clear();
    sincronizando_ = false;
    escenaSync_.clear();
    faltanListos_.clear();
    localListo_ = false;
}

bool RedScripts::iniciarServidor(int puerto, int maxJugadores,
                                 const OpcionesServidorRed& opciones) {
    desconectar();
    ultimoMotivo_ = MotivoRed::Ninguno;
    if (puerto < 0 || puerto > 65535) return false;  // 0: el sistema elige
    sesion_.fijarIdJuego(opciones.idJuego);
    if (!sesion_.iniciarHost(static_cast<std::uint16_t>(puerto), maxJugadores,
                             opciones.ipEscucha))
        return false;
    opcServidor_ = opciones;
    estado_ = EstadoRed::Servidor;
    return true;
}

bool RedScripts::conectar(const std::string& direccion, int puerto,
                          const OpcionesConexionRed& opciones) {
    desconectar();
    ultimoMotivo_ = MotivoRed::Ninguno;
    if (direccion.empty() || puerto <= 0 || puerto > 65535) return false;
    opcConexion_ = opciones;
    if (opcConexion_.datosEntrada.size() > static_cast<std::size_t>(kMaxDatosEntrada))
        opcConexion_.datosEntrada.resize(kMaxDatosEntrada);
    sesion_.fijarIdJuego(opciones.idJuego);
    puertoDestino_ = static_cast<std::uint16_t>(puerto);
    estado_ = EstadoRed::Conectando;

    // Una IP se usa directo; un nombre se busca en otro hilo, porque puede
    // tardar segundos y el juego no se puede trabar.
    DireccionUdp dir{};
    if (DireccionUdp::esIpLiteral(direccion) &&
        DireccionUdp::desdeTexto(direccion, puertoDestino_, dir)) {
        empezarConexion(dir);
        return estado_ != EstadoRed::Desconectado;
    }
    auto resolucion = std::make_shared<Resolucion>();
    resolucion_ = resolucion;
    const std::uint16_t p = puertoDestino_;
    std::thread([resolucion, direccion, p] {
        DireccionUdp encontrada{};
        const bool ok = DireccionUdp::desdeTexto(direccion, p, encontrada);
        std::lock_guard<std::mutex> lock(resolucion->mutex);
        resolucion->ok = ok;
        resolucion->direccion = encontrada;
        resolucion->lista = true;
    }).detach();
    return true;
}

void RedScripts::empezarConexion(const DireccionUdp& direccion) {
    if (!sesion_.conectarCliente(direccion)) {
        ultimoMotivo_ = sesion_.ultimoMotivo() != MotivoRed::Ninguno ? sesion_.ultimoMotivo()
                                                                     : MotivoRed::SinRespuesta;
        reiniciarEstado();
        return;
    }
    estado_ = EstadoRed::Conectando;
}

void RedScripts::desconectar() {
    if (estado_ != EstadoRed::Desconectado || resolucion_) {
        sesion_.cerrar();
        ultimoMotivo_ = MotivoRed::CerradaLocal;
    }
    reiniciarEstado();
    avisosRetenidos_.clear();  // eran de la partida que se cierra
    retenidosEscena_.clear();
    cargandoEscena_ = false;
}

bool RedScripts::expulsar(int jugador) {
    if (estado_ != EstadoRed::Servidor) return false;
    return sesion_.expulsar(jugador, MotivoRed::Expulsado);
}

int RedScripts::miId() const noexcept {
    if (estado_ == EstadoRed::Servidor) return 0;
    if (estado_ == EstadoRed::Conectado) return sesion_.miPeerId();
    return -1;
}

std::vector<int> RedScripts::jugadores() const {
    std::vector<int> ids;
    if (estado_ == EstadoRed::Servidor) {
        if (opcServidor_.jugadorLocal) ids.push_back(0);
        for (const auto& par : equipos_)
            if (par.second.aprobado) ids.push_back(par.first);
    } else if (estado_ == EstadoRed::Conectado) {
        ids.push_back(0);
        ids.push_back(sesion_.miPeerId());
    }
    return ids;
}

int RedScripts::cantidadConectados() const {
    if (estado_ == EstadoRed::Conectado) return 1;
    if (estado_ != EstadoRed::Servidor) return 0;
    int c = 0;
    for (const auto& par : equipos_)
        if (par.second.aprobado) ++c;
    return c;
}

float RedScripts::ping(int jugador) const {
    if (estado_ == EstadoRed::Servidor) {
        auto it = equipos_.find(jugador);
        if (it == equipos_.end() || !it->second.aprobado) return -1.0f;
    } else if (estado_ != EstadoRed::Conectado || jugador != 0) {
        return -1.0f;
    }
    return sesion_.ping(jugador);
}

float RedScripts::perdida(int jugador) const {
    if (estado_ == EstadoRed::Servidor) {
        auto it = equipos_.find(jugador);
        if (it == equipos_.end() || !it->second.aprobado) return -1.0f;
    } else if (estado_ != EstadoRed::Conectado || jugador != 0) {
        return -1.0f;
    }
    return sesion_.perdida(jugador);
}

std::uint64_t RedScripts::pruebaClave(const std::string& clave, std::uint64_t numero) const {
    // La clave no viaja: se firma el numero de la bienvenida con ella.
    const std::uint8_t cero[16] = {};
    std::uint8_t llave[16];
    escribirU64(llave, sipHash24(cero, clave.data(), clave.size()));
    const std::string otra = clave + '\x01';
    escribirU64(llave + 8, sipHash24(cero, otra.data(), otra.size()));
    std::uint8_t datos[8];
    escribirU64(datos, numero);
    return sipHash24(llave, datos, sizeof(datos));
}

// --- Oyentes ---------------------------------------------------------------

int RedScripts::suscribir(Dueno dueno, AvisoRed aviso, const std::string& tipo,
                          Oyente oyente, Funcion liberar) {
    if (!oyente || tipo.size() > static_cast<std::size_t>(kMaxTipo)) {
        if (liberar) liberar();
        return 0;
    }
    auto s = std::make_shared<Suscripcion>();
    s->id = proximoId_++;
    if (proximoId_ <= 0) proximoId_ = 1;
    s->dueno = dueno;
    s->aviso = aviso;
    s->tipo = tipo;
    s->oyente = std::move(oyente);
    s->liberar = std::move(liberar);
    suscripciones_[s->id] = s;
    return s->id;
}

void RedScripts::soltar(const std::shared_ptr<Suscripcion>& s) {
    s->activa = false;
    suscripciones_.erase(s->id);
    if (s->enUso > 0) return;  // se suelta cuando termine la llamada en curso
    Funcion liberar = std::move(s->liberar);
    s->liberar = nullptr;
    s->oyente = nullptr;
    if (liberar) liberar();
}

bool RedScripts::desuscribir(int id) {
    auto it = suscripciones_.find(id);
    if (it == suscripciones_.end()) return false;
    auto s = it->second;
    soltar(s);
    return true;
}

void RedScripts::quitarDe(Dueno dueno) {
    std::vector<std::shared_ptr<Suscripcion>> quitar;
    for (const auto& par : suscripciones_)
        if (!dueno || par.second->dueno == dueno) quitar.push_back(par.second);
    for (const auto& s : quitar) soltar(s);
}

std::size_t RedScripts::oyentes(Dueno dueno) const {
    if (!dueno) return suscripciones_.size();
    std::size_t c = 0;
    for (const auto& par : suscripciones_)
        if (par.second->dueno == dueno) ++c;
    return c;
}

void RedScripts::retenerAvisos(bool retener) { retenerAvisos_ = retener; }

void RedScripts::retenerPorEscena(bool mensaje, const DatosAvisoRed& datos) {
    if (retenidosEscena_.size() >= kMaxAvisosRetenidos) retenidosEscena_.pop_front();
    RetenidoEscena r;
    r.mensaje = mensaje;
    r.datos = datos;
    if (datos.datos && datos.tam > 0) r.bytes.assign(datos.datos, datos.datos + datos.tam);
    r.datos.datos = nullptr;
    retenidosEscena_.push_back(std::move(r));
}

void RedScripts::entregarRetenidosEscena() {
    while (!cargandoEscena_ && !retenidosEscena_.empty()) {
        RetenidoEscena r = std::move(retenidosEscena_.front());
        retenidosEscena_.pop_front();
        const std::uint8_t* bytes = r.bytes.empty() ? nullptr : r.bytes.data();
        if (r.mensaje) {
            entregar(r.datos.jugador, std::move(r.datos.tipo), r.datos.canal, bytes,
                     static_cast<int>(r.bytes.size()));
        } else {
            r.datos.datos = bytes;
            avisar(r.datos);
        }
    }
}

void RedScripts::avisar(DatosAvisoRed& datos) {
    // PedirEntrada no espera: el servidor decide en el momento.
    if (cargandoEscena_ && datos.aviso != AvisoRed::PedirEntrada) {
        retenerPorEscena(false, datos);
        return;
    }
    if (retenerAvisos_ && datos.aviso != AvisoRed::PedirEntrada) {
        if (avisosRetenidos_.size() >= kMaxAvisosRetenidos) avisosRetenidos_.pop_front();
        AvisoRetenido r;
        r.datos = datos;
        if (datos.datos && datos.tam > 0) r.bytes.assign(datos.datos, datos.datos + datos.tam);
        r.datos.datos = nullptr;
        avisosRetenidos_.push_back(std::move(r));
        return;
    }
    llamarOyentes(datos);
}

void RedScripts::entregarRetenidos() {
    while (!retenerAvisos_ && !avisosRetenidos_.empty()) {
        AvisoRetenido r = std::move(avisosRetenidos_.front());
        avisosRetenidos_.pop_front();
        r.datos.datos = r.bytes.empty() ? nullptr : r.bytes.data();
        llamarOyentes(r.datos);
    }
}

void RedScripts::llamarOyentes(DatosAvisoRed& datos) {
    std::vector<std::shared_ptr<Suscripcion>> foto;
    for (const auto& par : suscripciones_) {
        const Suscripcion& s = *par.second;
        if (s.aviso != datos.aviso) continue;
        if (datos.aviso == AvisoRed::Recibir && !s.tipo.empty() && s.tipo != datos.tipo)
            continue;
        foto.push_back(par.second);
    }
    for (const auto& s : foto) {
        if (!s->activa) continue;
        ++s->enUso;
        try {
            TareasScript::DuenoEnCurso dueno(s->dueno);
            s->oyente(datos);
        } catch (const std::exception& e) {
            std::cerr << "[red] un oyente de red fallo: " << e.what() << '\n';
        } catch (...) {
            std::cerr << "[red] un oyente de red fallo.\n";
        }
        --s->enUso;
        if (!s->activa && s->enUso == 0) {
            Funcion liberar = std::move(s->liberar);
            s->liberar = nullptr;
            s->oyente = nullptr;
            if (liberar) liberar();
        }
    }
}

// --- Envio -----------------------------------------------------------------

bool RedScripts::enviarCapa(int jugador, Equipo& equipo, std::uint8_t marcaBase,
                            const std::vector<std::uint8_t>& cuerpo, bool confiable) {
    std::vector<std::uint8_t> paquete;
    paquete.reserve(cuerpo.size() + 3);
    paquete.push_back(marcaBase);
    if (usaOrden(marcaBase)) {
        std::uint8_t seq[2];
        escribirU16(seq, equipo.seqEnvio);
        agregar(paquete, seq, 2);
    }
    agregar(paquete, cuerpo.data(), cuerpo.size());
    const int destino = estado_ == EstadoRed::Servidor ? jugador : -1;
    if (!sesion_.enviar(destino, paquete.data(), static_cast<int>(paquete.size()), confiable,
                        true))
        return false;
    if (usaOrden(marcaBase)) ++equipo.seqEnvio;
    return true;
}

bool RedScripts::enviarControl(int jugador, std::uint8_t codigo,
                               const std::vector<std::uint8_t>& datos) {
    auto it = equipos_.find(jugador);
    if (it == equipos_.end()) return false;
    std::vector<std::uint8_t> cuerpo;
    cuerpo.push_back(codigo);
    agregar(cuerpo, datos.data(), datos.size());
    return enviarCapa(jugador, it->second, kControl, cuerpo, true);
}

bool RedScripts::enviarA(int jugador, Equipo& equipo, const std::string& tipo,
                         const void* datos, int tam, CanalRed canal) {
    const auto bitsCanal = static_cast<std::uint8_t>(canal);
    const auto* bytes = static_cast<const std::uint8_t*>(datos);
    const bool confiable = canal != CanalRed::NoConfiable;
    const int cabecera = 1 + 2 + 1 + static_cast<int>(tipo.size());
    if (cabecera + tam <= kMaxPayloadPaquete) {
        std::vector<std::uint8_t> cuerpo;
        cuerpo.push_back(static_cast<std::uint8_t>(tipo.size()));
        agregar(cuerpo, tipo.data(), tipo.size());
        if (tam > 0) agregar(cuerpo, bytes, static_cast<std::size_t>(tam));
        return enviarCapa(jugador, equipo, bitsCanal, cuerpo, confiable);
    }
    if (!confiable) return false;
    // Se parte en trozos que viajan en orden; se manda entero o nada.
    const int trozos = (tam + kTamTrozo - 1) / kTamTrozo;
    const int espacio = sesion_.espacioConfiable(estado_ == EstadoRed::Servidor ? jugador : 0);
    if (espacio < trozos) return false;
    for (int i = 0; i < trozos; ++i) {
        const int desde = i * kTamTrozo;
        const int n = std::min(kTamTrozo, tam - desde);
        std::uint8_t marca = static_cast<std::uint8_t>(bitsCanal | kTrozo);
        std::vector<std::uint8_t> cuerpo;
        if (i == 0) {
            marca |= kPrimero;
            cuerpo.push_back(static_cast<std::uint8_t>(tipo.size()));
            agregar(cuerpo, tipo.data(), tipo.size());
            std::uint8_t total[4];
            escribirU32(total, static_cast<std::uint32_t>(tam));
            agregar(cuerpo, total, 4);
        }
        if (i == trozos - 1) marca |= kUltimo;
        agregar(cuerpo, bytes + desde, static_cast<std::size_t>(n));
        if (!enviarCapa(jugador, equipo, marca, cuerpo, true)) return false;
    }
    return true;
}

bool RedScripts::enviar(int destino, const std::string& tipo, const void* datos, int tam,
                        CanalRed canal) {
    if (tipo.empty() || tipo.size() > static_cast<std::size_t>(kMaxTipo)) return false;
    if (tam < 0 || tam > kMaxMensaje || (tam > 0 && !datos)) return false;
    if (canal == CanalRed::NoConfiable && tam > kMaxNoConfiable) return false;
    if (estado_ == EstadoRed::Conectado) {
        if (destino != -1 && destino != 0) return false;
        auto it = equipos_.find(0);
        return it != equipos_.end() && enviarA(0, it->second, tipo, datos, tam, canal);
    }
    if (estado_ != EstadoRed::Servidor) return false;
    if (destino >= 1) {
        auto it = equipos_.find(destino);
        if (it == equipos_.end() || !it->second.aprobado) return false;
        return enviarA(destino, it->second, tipo, datos, tam, canal);
    }
    if (destino != -1) return false;
    bool alguno = false;
    bool todos = true;
    for (auto& par : equipos_) {
        if (!par.second.aprobado) continue;
        alguno = true;
        if (!enviarA(par.first, par.second, tipo, datos, tam, canal)) todos = false;
    }
    return alguno && todos;
}

bool RedScripts::enviarCrudo(int destino, const void* datos, int tam, bool confiable) {
    if (estado_ == EstadoRed::Conectado) return sesion_.enviar(-1, datos, tam, confiable);
    if (estado_ != EstadoRed::Servidor) return false;
    if (destino >= 1) {
        auto it = equipos_.find(destino);
        if (it == equipos_.end() || !it->second.aprobado) return false;
        return sesion_.enviar(destino, datos, tam, confiable);
    }
    bool alguno = false;
    bool todos = true;
    for (auto& par : equipos_) {
        if (!par.second.aprobado) continue;
        alguno = true;
        if (!sesion_.enviar(par.first, datos, tam, confiable)) todos = false;
    }
    return alguno && todos;
}

// --- Recepcion -------------------------------------------------------------

int RedScripts::recibir(int* jugador, std::string* tipo, CanalRed* canal, void* buffer,
                        int maxTam) {
    if (colaTipada_.empty()) return 0;
    const MensajeTipado& m = colaTipada_.front();
    const int tam = static_cast<int>(m.datos.size());
    if (jugador) *jugador = m.jugador;
    if (tipo) *tipo = m.tipo;
    if (canal) *canal = m.canal;
    if (tam > 0 && (!buffer || maxTam < tam)) return -tam;
    if (tam > 0) std::memcpy(buffer, m.datos.data(), static_cast<std::size_t>(tam));
    colaTipada_.pop_front();
    // Un mensaje vacio igual cuenta: se devuelve 0 pero el tipo ya se leyo.
    return tam;
}

int RedScripts::recibirCrudo(int* jugador, void* buffer, int maxTam) {
    if (colaCruda_.empty()) return 0;
    const MensajeRecibido& m = colaCruda_.front();
    const int tam = static_cast<int>(m.datos.size());
    if (jugador) *jugador = m.peerId;
    if (!buffer || maxTam < tam) return -tam;
    std::memcpy(buffer, m.datos.data(), static_cast<std::size_t>(tam));
    colaCruda_.pop_front();
    return tam;
}

void RedScripts::entregar(int jugador, std::string tipo, CanalRed canal,
                          const std::uint8_t* datos, int tam) {
    DatosAvisoRed d;
    d.aviso = AvisoRed::Recibir;
    d.jugador = jugador;
    d.tipo = tipo;
    d.datos = datos;
    d.tam = tam;
    d.canal = canal;
    // Con una escena cargando, el mensaje espera a los oyentes de la nueva.
    if (cargandoEscena_) {
        retenerPorEscena(true, d);
        return;
    }
    bool tomado = false;
    for (const auto& par : suscripciones_) {
        const Suscripcion& s = *par.second;
        if (s.aviso == AvisoRed::Recibir && (s.tipo.empty() || s.tipo == tipo)) {
            tomado = true;
            break;
        }
    }
    if (tomado) {
        avisar(d);
        return;
    }
    if (colaTipada_.size() >= kMaxColaTipada) {
        colaTipada_.pop_front();
        if (!avisoColaLlena_) {
            avisoColaLlena_ = true;
            std::cerr << "[red] llegan mensajes que nadie lee: se tiran los mas viejos.\n";
        }
    }
    MensajeTipado m;
    m.jugador = jugador;
    m.tipo = std::move(tipo);
    m.canal = canal;
    if (tam > 0) m.datos.assign(datos, datos + tam);
    colaTipada_.push_back(std::move(m));
}

void RedScripts::entregarCrudo(MensajeRecibido msg) {
    if (colaCruda_.size() >= kMaxColaCruda) colaCruda_.pop_front();
    colaCruda_.push_back(std::move(msg));
}

void RedScripts::procesarControl(Equipo& equipo, int jugador, const std::uint8_t* p,
                                 int tam) {
    if (tam < 1) return;
    const std::uint8_t codigo = p[0];
    if (estado_ == EstadoRed::Servidor) {
        if (codigo == kEscenaLista && equipo.aprobado) {
            const int largo = std::min(tam - 1, kMaxNombreEscena);
            if (sincronizando_ &&
                std::string(reinterpret_cast<const char*>(p + 1),
                            static_cast<std::size_t>(largo)) == escenaSync_)
                marcarListo(jugador);
            return;
        }
        if (codigo != kEntrada || equipo.aprobado || tam < 9) return;
        const std::uint64_t prueba = leerU64(p + 1);
        if (!opcServidor_.clave.empty() &&
            prueba != pruebaClave(opcServidor_.clave, equipo.numero)) {
            sesion_.expulsar(jugador, MotivoRed::ClaveIncorrecta);
            return;
        }
        const int largo = std::min(tam - 9, kMaxDatosEntrada);
        aprobar(jugador, equipo,
                std::string(reinterpret_cast<const char*>(p + 9), static_cast<std::size_t>(largo)));
        return;
    }
    if (estado_ == EstadoRed::Conectado && codigo == kEscena) {
        const int largo = std::min(tam - 1, kMaxNombreEscena);
        recibirPedidoEscena(std::string(reinterpret_cast<const char*>(p + 1),
                                        static_cast<std::size_t>(largo)));
        return;
    }
    if (estado_ != EstadoRed::Conectando) return;
    if (codigo == kBienvenida && tam >= 9) {
        equipo.numero = leerU64(p + 1);
        std::vector<std::uint8_t> datos(8);
        escribirU64(datos.data(), pruebaClave(opcConexion_.clave, equipo.numero));
        agregar(datos, opcConexion_.datosEntrada.data(), opcConexion_.datosEntrada.size());
        enviarControl(0, kEntrada, datos);
    } else if (codigo == kAceptado) {
        entrarCliente();
    }
}

void RedScripts::aprobar(int jugador, Equipo& equipo, const std::string& texto) {
    DatosAvisoRed pedido;
    pedido.aviso = AvisoRed::PedirEntrada;
    pedido.jugador = jugador;
    pedido.texto = texto;
    avisar(pedido);
    // El oyente pudo haber cerrado el servidor o expulsado al jugador.
    if (estado_ != EstadoRed::Servidor || equipos_.find(jugador) == equipos_.end()) return;
    if (!pedido.aceptar) {
        sesion_.expulsar(jugador, MotivoRed::RechazadoPorServidor);
        return;
    }
    equipo.aprobado = true;
    enviarControl(jugador, kAceptado, {});
    DatosAvisoRed entro;
    entro.aviso = AvisoRed::ConectarJugador;
    entro.jugador = jugador;
    avisar(entro);
    // El que llega tarde va directo a la escena de la partida.
    if (estado_ != EstadoRed::Servidor || escenaPartida_.empty()) return;
    auto it = equipos_.find(jugador);
    if (it == equipos_.end() || !it->second.aprobado) return;
    if (mandarEscena(jugador, escenaPartida_) && sincronizando_ &&
        std::find(faltanListos_.begin(), faltanListos_.end(), jugador) == faltanListos_.end())
        faltanListos_.push_back(jugador);
}

// --- Escenas ---------------------------------------------------------------

bool RedScripts::mandarEscena(int jugador, const std::string& nombre) {
    std::vector<std::uint8_t> datos(nombre.begin(), nombre.end());
    return enviarControl(jugador, kEscena, datos);
}

bool RedScripts::cambiarEscenaParaTodos(const std::string& nombre) {
    if (estado_ != EstadoRed::Servidor) return false;
    if (nombre.empty() || nombre.size() > static_cast<std::size_t>(kMaxNombreEscena))
        return false;
    if (sincronizando_) {
        std::cerr << "[red] todavia no terminaron de cargar '" << escenaSync_
                  << "'; se ignora el cambio a '" << nombre << "'\n";
        return false;
    }
    if (!pedirEscena_ || !pedirEscena_(nombre)) return false;
    sincronizando_ = true;
    escenaSync_ = nombre;
    escenaPartida_ = nombre;
    localListo_ = false;
    faltanListos_.clear();
    cargandoEscena_ = true;
    for (auto& par : equipos_) {
        if (!par.second.aprobado) continue;
        if (mandarEscena(par.first, nombre)) faltanListos_.push_back(par.first);
    }
    return true;
}

void RedScripts::recibirPedidoEscena(const std::string& nombre) {
    // Desde aca, lo que llega es para la escena nueva.
    cargandoEscena_ = true;
    escenaRemota_ = nombre;
    if (!pedirEscena_ || !pedirEscena_(nombre)) {
        std::cerr << "[red] el servidor pidio la escena '" << nombre
                  << "' pero no se pudo cargar; se sigue en la actual\n";
        terminarCargaEscena();
    }
}

void RedScripts::terminarCargaEscena() {
    if (!cargandoEscena_) return;
    cargandoEscena_ = false;
    if (estado_ == EstadoRed::Conectado && !escenaRemota_.empty()) {
        std::vector<std::uint8_t> datos(escenaRemota_.begin(), escenaRemota_.end());
        enviarControl(0, kEscenaLista, datos);
    }
    escenaRemota_.clear();
    entregarRetenidosEscena();
    if (sincronizando_ && estado_ == EstadoRed::Servidor && !cargandoEscena_) {
        localListo_ = true;
        comprobarEscenaLista();
    }
}

void RedScripts::marcarListo(int jugador) {
    faltanListos_.erase(std::remove(faltanListos_.begin(), faltanListos_.end(), jugador),
                        faltanListos_.end());
    comprobarEscenaLista();
}

void RedScripts::comprobarEscenaLista() {
    if (!sincronizando_ || !localListo_ || !faltanListos_.empty()) return;
    sincronizando_ = false;
    DatosAvisoRed d;
    d.aviso = AvisoRed::EscenaListaEnTodos;
    d.jugador = -1;
    d.texto = escenaSync_;
    avisar(d);
}

void RedScripts::entrarCliente() {
    estado_ = EstadoRed::Conectado;
    DatosAvisoRed d;
    d.aviso = AvisoRed::Conectarse;
    d.jugador = sesion_.miPeerId();
    avisar(d);
    auto it = equipos_.find(0);
    if (it == equipos_.end() || estado_ != EstadoRed::Conectado) return;
    std::vector<MensajeRecibido> retenidos = std::move(it->second.retenidos);
    it->second.retenidos.clear();
    for (auto& msg : retenidos) {
        auto eq = equipos_.find(0);
        if (eq == equipos_.end()) return;
        if (msg.capa) procesarCapa(eq->second, 0, msg);
        else entregarCrudo(std::move(msg));
    }
}

void RedScripts::procesarDesempaquetado(Equipo& equipo, int jugador, const std::uint8_t* p,
                                        int tam, std::uint8_t marca) {
    if (marca & kControl) {
        procesarControl(equipo, jugador, p, tam);
        return;
    }
    // Datos de un jugador que todavia no entro: no cuentan.
    if (estado_ == EstadoRed::Servidor && !equipo.aprobado) return;
    const auto canal = static_cast<CanalRed>(marca & kBitsCanal);
    if (marca & kTrozo) {
        Armado& a = equipo.armado;
        if (marca & kPrimero) {
            if (tam < 1) return;
            const int largoTipo = p[0];
            if (tam < 1 + largoTipo + 4) return;
            a = Armado{};
            a.activo = true;
            a.tipo.assign(reinterpret_cast<const char*>(p + 1), static_cast<std::size_t>(largoTipo));
            a.canal = canal;
            a.total = leerU32(p + 1 + largoTipo);
            if (a.total > static_cast<std::uint32_t>(kMaxMensaje)) {
                a = Armado{};
                return;
            }
            a.datos.reserve(a.total);
            const int salto = 1 + largoTipo + 4;
            p += salto;
            tam -= salto;
        }
        if (!a.activo) return;
        if (a.datos.size() + static_cast<std::size_t>(tam) > a.total) {
            a = Armado{};
            return;
        }
        a.datos.insert(a.datos.end(), p, p + tam);
        if (marca & kUltimo) {
            Armado listo = std::move(a);
            a = Armado{};
            if (listo.datos.size() != listo.total) return;
            entregar(jugador, std::move(listo.tipo), listo.canal, listo.datos.data(),
                     static_cast<int>(listo.datos.size()));
        }
        return;
    }
    if (tam < 1) return;
    const int largoTipo = p[0];
    if (largoTipo < 1 || tam < 1 + largoTipo) return;
    std::string tipo(reinterpret_cast<const char*>(p + 1), static_cast<std::size_t>(largoTipo));
    entregar(jugador, std::move(tipo), canal, p + 1 + largoTipo, tam - 1 - largoTipo);
}

void RedScripts::procesarEnOrden(Equipo& equipo, int jugador, MensajeRecibido msg) {
    const std::uint16_t seq = leerU16(msg.datos.data() + 1);
    if (seq != equipo.seqEsperado) {
        if (seqEsMasReciente(seq, equipo.seqEsperado) &&
            equipo.fueraDeOrden.size() < kMaxFueraDeOrden)
            equipo.fueraDeOrden.emplace(seq, std::move(msg));
        return;
    }
    // Se procesa este y los que estaban esperando detras. El equipo puede
    // desaparecer en el medio (un oyente cerro la red o lo expulso).
    MensajeRecibido actual = std::move(msg);
    while (true) {
        ++equipo.seqEsperado;
        const std::uint8_t marca = actual.datos[0];
        procesarDesempaquetado(equipo, jugador, actual.datos.data() + 3,
                               static_cast<int>(actual.datos.size()) - 3, marca);
        auto eq = equipos_.find(jugador);
        if (eq == equipos_.end() || &eq->second != &equipo) return;
        auto sig = equipo.fueraDeOrden.find(equipo.seqEsperado);
        if (sig == equipo.fueraDeOrden.end()) return;
        actual = std::move(sig->second);
        equipo.fueraDeOrden.erase(sig);
    }
}

void RedScripts::procesarCapa(Equipo& equipo, int jugador, MensajeRecibido& msg) {
    if (msg.datos.empty()) return;
    const std::uint8_t marca = msg.datos[0];
    if (usaOrden(marca)) {
        if (msg.datos.size() < 3 || !msg.confiable) return;
        procesarEnOrden(equipo, jugador, std::move(msg));
        return;
    }
    procesarDesempaquetado(equipo, jugador, msg.datos.data() + 1,
                           static_cast<int>(msg.datos.size()) - 1, marca);
}

void RedScripts::procesarMensajes() {
    MensajeRecibido msg;
    while (sesion_.tomarMensaje(msg)) {
        const int jugador = msg.peerId;
        auto it = equipos_.find(estado_ == EstadoRed::Servidor ? jugador : 0);
        if (it == equipos_.end()) continue;
        Equipo& equipo = it->second;
        if (estado_ == EstadoRed::Conectando) {
            // Antes del si del servidor solo pasa lo que viaja en orden (la
            // bienvenida y el si); lo demas espera.
            const bool enOrden = msg.capa && !msg.datos.empty() && usaOrden(msg.datos[0]);
            if (!enOrden) {
                if (equipo.retenidos.size() < kMaxRetenidos)
                    equipo.retenidos.push_back(std::move(msg));
                continue;
            }
        }
        if (msg.capa) {
            procesarCapa(equipo, jugador, msg);
        } else if (estado_ == EstadoRed::Conectado ||
                   (estado_ == EstadoRed::Servidor && equipo.aprobado)) {
            entregarCrudo(std::move(msg));
        }
        if (estado_ == EstadoRed::Desconectado) return;
        msg = MensajeRecibido{};
    }
}

void RedScripts::fallar(MotivoRed motivo) {
    sesion_.cerrar();
    reiniciarEstado();
    ultimoMotivo_ = motivo;
    DatosAvisoRed d;
    d.aviso = AvisoRed::FallarConexion;
    d.jugador = 0;
    d.motivo = motivo;
    avisar(d);
}

void RedScripts::procesarEventosSesion() {
    EventoRed ev;
    while (sesion_.tomarEvento(ev)) {
        switch (ev.tipo) {
            case TipoEventoRed::JugadorConectado: {
                if (estado_ != EstadoRed::Servidor) break;
                Equipo nuevo;
                nuevo.numero = numeroAlAzar();
                equipos_[ev.peerId] = std::move(nuevo);
                std::vector<std::uint8_t> numero(8);
                escribirU64(numero.data(), equipos_[ev.peerId].numero);
                enviarControl(ev.peerId, kBienvenida, numero);
                break;
            }
            case TipoEventoRed::JugadorDesconectado: {
                auto it = equipos_.find(ev.peerId);
                if (it == equipos_.end()) break;
                const bool estaba = it->second.aprobado;
                equipos_.erase(it);
                if (estaba) {
                    DatosAvisoRed d;
                    d.aviso = AvisoRed::DesconectarJugador;
                    d.jugador = ev.peerId;
                    d.motivo = ev.motivo;
                    avisar(d);
                    // Si se estaba esperando que cargue, ya no se lo espera.
                    if (estado_ == EstadoRed::Servidor) marcarListo(ev.peerId);
                }
                break;
            }
            case TipoEventoRed::Conectado:
                if (estado_ == EstadoRed::Conectando) equipos_[0] = Equipo{};
                break;
            case TipoEventoRed::ConexionFallida:
            case TipoEventoRed::ConexionPerdida: {
                if (estado_ != EstadoRed::Conectando && estado_ != EstadoRed::Conectado) break;
                const bool estaba = estado_ == EstadoRed::Conectado;
                reiniciarEstado();
                ultimoMotivo_ = ev.motivo;
                DatosAvisoRed d;
                d.aviso = estaba ? AvisoRed::PerderConexion : AvisoRed::FallarConexion;
                d.jugador = 0;
                d.motivo = ev.motivo;
                avisar(d);
                break;
            }
        }
        if (estado_ == EstadoRed::Desconectado) return;
    }
}

void RedScripts::actualizar(float dt) {
    entregarRetenidos();
    if (resolucion_) {
        bool lista = false;
        bool ok = false;
        DireccionUdp dir{};
        {
            std::lock_guard<std::mutex> lock(resolucion_->mutex);
            lista = resolucion_->lista;
            ok = resolucion_->ok;
            dir = resolucion_->direccion;
        }
        if (lista) {
            resolucion_.reset();
            if (ok) {
                empezarConexion(dir);
                if (estado_ == EstadoRed::Desconectado) {
                    DatosAvisoRed d;
                    d.aviso = AvisoRed::FallarConexion;
                    d.jugador = 0;
                    d.motivo = ultimoMotivo_;
                    avisar(d);
                }
            } else {
                fallar(MotivoRed::NombreNoResuelto);
            }
        }
        return;
    }
    if (estado_ == EstadoRed::Desconectado) return;
    sesion_.actualizar(dt);
    procesarEventosSesion();
    if (estado_ == EstadoRed::Desconectado) return;
    procesarMensajes();
    if (estado_ == EstadoRed::Desconectado) return;
    procesarEventosSesion();
    if (estado_ == EstadoRed::Desconectado) return;

    // Quien no completa la entrada a tiempo queda afuera.
    const float paso = std::max(0.0f, std::min(0.25f, dt));
    if (estado_ == EstadoRed::Servidor) {
        std::vector<int> tarde;
        for (auto& par : equipos_) {
            if (par.second.aprobado) continue;
            par.second.espera += paso;
            if (par.second.espera >= kTiempoEntrada) tarde.push_back(par.first);
        }
        for (int id : tarde) sesion_.expulsar(id, MotivoRed::SinEntrada);
        if (!tarde.empty()) procesarEventosSesion();
    } else if (estado_ == EstadoRed::Conectando) {
        auto it = equipos_.find(0);
        if (it != equipos_.end()) {
            it->second.espera += paso;
            if (it->second.espera >= kTiempoEntrada) fallar(MotivoRed::SinEntrada);
        }
    }
}

}  // namespace FunshiRed
