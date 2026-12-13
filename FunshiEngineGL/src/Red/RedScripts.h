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
#ifndef FUNSHI_RED_RED_SCRIPTS_H
#define FUNSHI_RED_RED_SCRIPTS_H

// API de red para scripts, sobre SesionRed:
//   - entrada en dos pasos: el servidor saluda con un numero al azar y el
//     cliente contesta con la clave de partida firmada con ese numero (la
//     clave no viaja) y un texto propio (por ejemplo el nombre del jugador);
//     el servidor puede aprobar o rechazar a mano (aviso PedirEntrada);
//   - mensajes con tipo ("disparo") y tres canales: no confiable, confiable y
//     confiable en orden;
//   - mensajes confiables de hasta 64 KB, partidos y armados solos;
//   - avisos (conecto, se fue, me conecte, fallo, perdi la conexion, pidio
//     entrar, llego un mensaje) que llaman a funciones de los scripts en el
//     hilo principal; cada oyente es del script que lo registro;
//   - la direccion puede ser un nombre: se busca en otro hilo sin trabar el
//     juego;
//   - el servidor puede llevar a todos a otra escena: cada cliente la carga
//     y avisa, y el servidor se entera cuando estan todos (aviso
//     EscenaListaEnTodos). Mientras una escena carga, los mensajes y avisos
//     que llegan esperan y se entregan a los scripts de la escena nueva.
// Los mensajes crudos de la API vieja (redEnviar/redRecibir) siguen andando y
// viajan aparte. Todo se usa desde el hilo principal.

#include "SesionRed.h"

#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace FunshiRed {

enum class CanalRed : int {
    NoConfiable = 0,  // puede perderse; solo llega el mas nuevo de cada jugador
    Confiable   = 1,  // llega siempre, en cualquier orden
    EnOrden     = 2,  // llega siempre y en el orden en que se mando
};

enum class AvisoRed : int {
    ConectarJugador    = 1,  // servidor: entro un jugador (ya aprobado)
    DesconectarJugador = 2,  // servidor: se fue un jugador (con motivo)
    Conectarse         = 3,  // cliente: entro a la partida
    FallarConexion     = 4,  // cliente: no pudo entrar (con motivo)
    PerderConexion     = 5,  // cliente: estaba adentro y se corto (con motivo)
    PedirEntrada       = 6,  // servidor: un jugador quiere entrar; puede rechazarlo
    Recibir            = 7,  // llego un mensaje (de un tipo o de cualquiera)
    EscenaListaEnTodos = 8,  // servidor: todos cargaron la escena (texto: nombre)
};

enum class EstadoRed : int {
    Desconectado = 0,
    Servidor     = 1,
    Conectando   = 2,  // buscando la direccion, saludando o esperando entrar
    Conectado    = 3,
};

// Lo que recibe un oyente. Los punteros valen solo durante la llamada.
struct DatosAvisoRed {
    AvisoRed aviso = AvisoRed::Recibir;
    int jugador = -1;
    MotivoRed motivo = MotivoRed::Ninguno;
    std::string tipo;                    // Recibir
    const std::uint8_t* datos = nullptr; // Recibir
    int tam = 0;
    CanalRed canal = CanalRed::NoConfiable;
    std::string texto;                   // PedirEntrada: lo que mando el cliente;
                                         // EscenaListaEnTodos: la escena
    bool aceptar = true;                 // PedirEntrada: false lo rechaza
};

struct OpcionesServidorRed {
    std::string clave;          // vacia: entra cualquiera
    std::uint32_t idJuego = 0;  // 0: cualquiera
    std::string ipEscucha;      // vacia: todas las interfaces
    bool jugadorLocal = true;   // false: servidor dedicado, sin jugador propio
};

struct OpcionesConexionRed {
    std::string clave;
    std::string datosEntrada;  // texto para el servidor (nombre, version...)
    std::uint32_t idJuego = 0;
};

class RedScripts {
public:
    using Dueno = const void*;
    using Oyente = std::function<void(DatosAvisoRed&)>;
    using Funcion = std::function<void()>;

    static constexpr int kMaxTipo = 32;
    static constexpr int kMaxMensaje = 64 * 1024;
    // Lo mas grande que entra en un paquete; mas grande solo por confiable.
    static constexpr int kMaxNoConfiable = 1100;
    static constexpr int kMaxDatosEntrada = 256;
    // Tiempo para completar la entrada despues del saludo.
    static constexpr float kTiempoEntrada = 6.0f;
    static constexpr int kMaxNombreEscena = 256;

    explicit RedScripts(SesionRed& sesion);
    ~RedScripts();

    RedScripts(const RedScripts&) = delete;
    RedScripts& operator=(const RedScripts&) = delete;

    bool iniciarServidor(int puerto, int maxJugadores,
                         const OpcionesServidorRed& opciones = {});
    // direccion: IP o nombre. Con un nombre, devuelve true y lo busca en
    // otro hilo; si no existe llega el aviso FallarConexion.
    bool conectar(const std::string& direccion, int puerto,
                  const OpcionesConexionRed& opciones = {});
    // Cierra sin avisos. Los oyentes siguen registrados.
    void desconectar();
    // Solo el servidor.
    bool expulsar(int jugador);

    EstadoRed estado() const noexcept { return estado_; }
    bool esServidor() const noexcept { return estado_ == EstadoRed::Servidor; }
    bool estaConectado() const noexcept { return estado_ == EstadoRed::Conectado; }
    // 0 en el servidor; el id asignado en un cliente conectado; -1 si no.
    int miId() const noexcept;
    // Jugadores en la partida: en el servidor, los clientes aprobados (y el 0
    // si tiene jugador local); en el cliente, el servidor (0) y el propio id.
    std::vector<int> jugadores() const;
    // Otros equipos conectados y aprobados.
    int cantidadConectados() const;
    float ping(int jugador) const;
    float perdida(int jugador) const;
    MotivoRed ultimoMotivo() const noexcept { return ultimoMotivo_; }

    // destino -1: a todos (servidor) o al servidor (cliente).
    bool enviar(int destino, const std::string& tipo, const void* datos, int tam,
                CanalRed canal);
    // Mensajes con tipo que ningun oyente tomo. Mismo contrato que
    // SesionRed::recibir: negativo = falta lugar, el mensaje queda.
    int recibir(int* jugador, std::string* tipo, CanalRed* canal, void* buffer, int maxTam);

    // Mensajes crudos (API vieja), solo entre equipos ya aprobados.
    bool enviarCrudo(int destino, const void* datos, int tam, bool confiable);
    int recibirCrudo(int* jugador, void* buffer, int maxTam);

    // tipo solo cuenta para Recibir (vacio = cualquier tipo). liberar se
    // llama una vez cuando el oyente se quita. Devuelve un id > 0.
    int suscribir(Dueno dueno, AvisoRed aviso, const std::string& tipo, Oyente oyente,
                  Funcion liberar = {});
    bool desuscribir(int id);
    // Quita los oyentes de ese dueno (nullptr: todos).
    void quitarDe(Dueno dueno);
    std::size_t oyentes(Dueno dueno = nullptr) const;

    // Una vez por frame: avanza la sesion, procesa lo que llego y llama a
    // los oyentes.
    void actualizar(float dt);

    // Con el juego en pausa la red sigue (si no, los demas se desconectan),
    // pero los avisos esperan y se entregan en orden al volver. PedirEntrada
    // no espera: el servidor decide en el momento.
    void retenerAvisos(bool retener);
    std::size_t avisosRetenidos() const noexcept { return avisosRetenidos_.size(); }

    // --- Escenas ---
    // El juego pide el cambio de escena con esta funcion (GameScene la fija;
    // devuelve false si la escena no existe o ya hay otro cambio pedido).
    using PedirEscena = std::function<bool(const std::string& nombre)>;
    void fijarPedirEscena(PedirEscena pedir) { pedirEscena_ = std::move(pedir); }
    // Solo el servidor: pasa a esa escena y les pide a los clientes que
    // tambien pasen (viaja en orden con los mensajes EnOrden). Cuando todos
    // la cargaron llega el aviso EscenaListaEnTodos. Un jugador que entra
    // despues va directo a la ultima escena pedida. false si no es
    // servidor, si la escena no existe o si todavia no termino el cambio
    // anterior.
    bool cambiarEscenaParaTodos(const std::string& nombre);
    bool cambiandoEscenaParaTodos() const noexcept { return sincronizando_; }
    // La ultima escena que el servidor pidio para todos ("" ninguna).
    const std::string& escenaDeLaPartida() const noexcept { return escenaPartida_; }
    // GameScene marca la carga de cualquier escena: desde empezar hasta
    // terminar, lo que llega espera (los oyentes de la escena vieja ya no
    // estan y los de la nueva todavia no). terminar avisa al servidor si
    // fue el quien pidio el cambio.
    void empezarCargaEscena() { cargandoEscena_ = true; }
    void terminarCargaEscena();
    bool cargandoEscena() const noexcept { return cargandoEscena_; }
    std::size_t retenidosPorEscena() const noexcept { return retenidosEscena_.size(); }

    SesionRed& sesion() noexcept { return sesion_; }

    static RedScripts& global();

private:
    struct MensajeTipado {
        int jugador = 0;
        std::string tipo;
        CanalRed canal = CanalRed::NoConfiable;
        std::vector<std::uint8_t> datos;
    };
    struct Armado {
        bool activo = false;
        std::string tipo;
        CanalRed canal = CanalRed::Confiable;
        std::uint32_t total = 0;
        std::vector<std::uint8_t> datos;
    };
    struct Equipo {
        bool aprobado = false;
        std::uint64_t numero = 0;  // el que se mando en la bienvenida
        float espera = 0.0f;
        std::uint16_t seqEnvio = 0;
        std::uint16_t seqEsperado = 0;
        std::map<std::uint16_t, MensajeRecibido> fueraDeOrden;
        Armado armado;
        std::vector<MensajeRecibido> retenidos;  // cliente: llegaron antes del si
    };
    struct Suscripcion {
        int id = 0;
        Dueno dueno = nullptr;
        AvisoRed aviso = AvisoRed::Recibir;
        std::string tipo;
        Oyente oyente;
        Funcion liberar;
        bool activa = true;
        int enUso = 0;
    };
    struct Resolucion;
    struct AvisoRetenido {
        DatosAvisoRed datos;
        std::vector<std::uint8_t> bytes;
    };
    static constexpr std::size_t kMaxAvisosRetenidos = 4096;
    struct RetenidoEscena {
        bool mensaje = false;  // true: pasa por entregar; false: por avisar
        DatosAvisoRed datos;
        std::vector<std::uint8_t> bytes;
    };

    SesionRed& sesion_;
    EstadoRed estado_ = EstadoRed::Desconectado;
    MotivoRed ultimoMotivo_ = MotivoRed::Ninguno;
    OpcionesServidorRed opcServidor_;
    OpcionesConexionRed opcConexion_;
    std::shared_ptr<Resolucion> resolucion_;
    std::uint16_t puertoDestino_ = 0;
    std::map<int, Equipo> equipos_;
    std::deque<MensajeTipado> colaTipada_;
    std::deque<MensajeRecibido> colaCruda_;
    std::map<int, std::shared_ptr<Suscripcion>> suscripciones_;
    int proximoId_ = 1;
    bool avisoColaLlena_ = false;
    bool retenerAvisos_ = false;
    std::deque<AvisoRetenido> avisosRetenidos_;
    PedirEscena pedirEscena_;
    bool cargandoEscena_ = false;
    std::deque<RetenidoEscena> retenidosEscena_;
    std::string escenaRemota_;    // cliente: la que pidio el servidor
    std::string escenaPartida_;   // servidor: la ultima pedida para todos
    bool sincronizando_ = false;  // servidor: esperando a que carguen
    std::string escenaSync_;
    std::vector<int> faltanListos_;
    bool localListo_ = false;

    void reiniciarEstado();
    void procesarEventosSesion();
    void procesarMensajes();
    void procesarCapa(Equipo& equipo, int jugador, MensajeRecibido& msg);
    void procesarEnOrden(Equipo& equipo, int jugador, MensajeRecibido msg);
    void procesarDesempaquetado(Equipo& equipo, int jugador, const std::uint8_t* p, int tam,
                                std::uint8_t marca);
    void procesarControl(Equipo& equipo, int jugador, const std::uint8_t* p, int tam);
    void entregar(int jugador, std::string tipo, CanalRed canal, const std::uint8_t* datos,
                  int tam);
    void entregarCrudo(MensajeRecibido msg);
    void avisar(DatosAvisoRed& datos);
    void llamarOyentes(DatosAvisoRed& datos);
    void entregarRetenidos();
    void retenerPorEscena(bool mensaje, const DatosAvisoRed& datos);
    void entregarRetenidosEscena();
    bool mandarEscena(int jugador, const std::string& nombre);
    void recibirPedidoEscena(const std::string& nombre);
    void marcarListo(int jugador);
    void comprobarEscenaLista();
    void soltar(const std::shared_ptr<Suscripcion>& s);
    bool enviarCapa(int jugador, Equipo& equipo, std::uint8_t marcaBase,
                    const std::vector<std::uint8_t>& cuerpo, bool confiable);
    bool enviarControl(int jugador, std::uint8_t codigo, const std::vector<std::uint8_t>& datos);
    bool enviarA(int jugador, Equipo& equipo, const std::string& tipo, const void* datos,
                 int tam, CanalRed canal);
    void empezarConexion(const DireccionUdp& direccion);
    void fallar(MotivoRed motivo);
    void aprobar(int jugador, Equipo& equipo, const std::string& texto);
    void entrarCliente();
    std::uint64_t pruebaClave(const std::string& clave, std::uint64_t numero) const;
};

}  // namespace FunshiRed

#endif  // FUNSHI_RED_RED_SCRIPTS_H
