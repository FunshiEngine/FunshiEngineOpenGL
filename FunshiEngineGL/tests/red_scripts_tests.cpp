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
// Pruebas headless de la API de red para scripts (RedScripts): entrada con
// clave y aprobacion, mensajes con tipo, canales, mensajes grandes,
// expulsion, ping, nombres y oyentes. Todo en 127.0.0.1.
#include "Red/RedScripts.h"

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

void bombear(std::vector<RedScripts*> redes, int pasos, float dt = 0.016f) {
    for (int i = 0; i < pasos; ++i) {
        for (RedScripts* r : redes) r->actualizar(dt);
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
}

template <typename Cond>
bool bombearHasta(std::vector<RedScripts*> redes, Cond cond, int maxPasos = 600,
                  float dt = 0.016f) {
    for (int i = 0; i < maxPasos; ++i) {
        if (cond()) return true;
        bombear(redes, 1, dt);
    }
    return cond();
}

// Registro simple de avisos para las pruebas.
struct Registro {
    std::vector<DatosAvisoRed> avisos;
    std::vector<std::string> textos;  // copia de los datos de cada Recibir
    int cuenta(AvisoRed a) const {
        int c = 0;
        for (const auto& d : avisos)
            if (d.aviso == a) ++c;
        return c;
    }
    const DatosAvisoRed* ultimo(AvisoRed a) const {
        for (auto it = avisos.rbegin(); it != avisos.rend(); ++it)
            if (it->aviso == a) return &*it;
        return nullptr;
    }
};

void escuchar(RedScripts& red, Registro& reg, const void* dueno,
              const std::string& tipoRecibir = std::string()) {
    for (AvisoRed a : {AvisoRed::ConectarJugador, AvisoRed::DesconectarJugador,
                       AvisoRed::Conectarse, AvisoRed::FallarConexion,
                       AvisoRed::PerderConexion, AvisoRed::PedirEntrada}) {
        red.suscribir(dueno, a, std::string(), [&reg](DatosAvisoRed& d) {
            reg.avisos.push_back(d);
            reg.avisos.back().datos = nullptr;
        });
    }
    if (!tipoRecibir.empty() || tipoRecibir.empty()) {
        red.suscribir(dueno, AvisoRed::Recibir, tipoRecibir, [&reg](DatosAvisoRed& d) {
            reg.textos.emplace_back(reinterpret_cast<const char*>(d.datos),
                                    static_cast<std::size_t>(d.tam));
            reg.avisos.push_back(d);
            reg.avisos.back().datos = nullptr;
        });
    }
}

struct Par {
    SesionRed sesionServidor;
    SesionRed sesionCliente;
    RedScripts servidor{sesionServidor};
    RedScripts cliente{sesionCliente};
};

bool conectarPar(Par& par, const OpcionesServidorRed& os = {},
                 const OpcionesConexionRed& oc = {}) {
    if (!par.servidor.iniciarServidor(0, 4, os)) return false;
    const int puerto = par.sesionServidor.puertoLocal();
    if (!par.cliente.conectar("127.0.0.1", puerto, oc)) return false;
    return bombearHasta({&par.servidor, &par.cliente}, [&] {
        return par.cliente.estado() != EstadoRed::Conectando &&
               par.servidor.cantidadConectados() > 0;
    });
}

void pruebaEntradaSimple() {
    Par par;
    Registro rs, rc;
    int ds = 0, dc = 0;
    escuchar(par.servidor, rs, &ds);
    escuchar(par.cliente, rc, &dc);
    CHECK(conectarPar(par), "el cliente entra sin clave");
    CHECK(par.cliente.estaConectado(), "el cliente queda conectado");
    CHECK(par.servidor.esServidor(), "el servidor es servidor");
    CHECK(par.servidor.miId() == 0, "el servidor es el 0");
    const int id = par.cliente.miId();
    CHECK(id >= 1, "el cliente recibe un id");
    CHECK(rs.cuenta(AvisoRed::PedirEntrada) == 1, "el servidor recibe el pedido de entrada");
    CHECK(rs.cuenta(AvisoRed::ConectarJugador) == 1, "el servidor recibe alConectarJugador");
    CHECK(rs.ultimo(AvisoRed::ConectarJugador) &&
              rs.ultimo(AvisoRed::ConectarJugador)->jugador == id,
          "alConectarJugador trae el id del cliente");
    CHECK(rc.cuenta(AvisoRed::Conectarse) == 1, "el cliente recibe alConectarse");
    const auto js = par.servidor.jugadores();
    CHECK(js.size() == 2 && js[0] == 0 && js[1] == id, "jugadores del servidor: 0 y el cliente");
    const auto jc = par.cliente.jugadores();
    CHECK(jc.size() == 2 && jc[0] == 0 && jc[1] == id, "jugadores del cliente: 0 y el propio");

    // Se va el cliente: el servidor se entera con motivo.
    par.cliente.desconectar();
    CHECK(bombearHasta({&par.servidor}, [&] {
              return rs.cuenta(AvisoRed::DesconectarJugador) == 1;
          }),
          "el servidor recibe alDesconectarJugador");
    CHECK(rs.ultimo(AvisoRed::DesconectarJugador) &&
              rs.ultimo(AvisoRed::DesconectarJugador)->motivo == MotivoRed::CerradaPorOtro,
          "motivo: lo cerro el otro");
    CHECK(par.servidor.jugadores().size() == 1, "queda solo el jugador del servidor");
    CHECK(rc.cuenta(AvisoRed::PerderConexion) == 0, "desconectar a mano no avisa");
}

void pruebaClave() {
    {
        Par par;
        Registro rs, rc;
        int ds = 0, dc = 0;
        escuchar(par.servidor, rs, &ds);
        escuchar(par.cliente, rc, &dc);
        OpcionesServidorRed os;
        os.clave = "secreta";
        OpcionesConexionRed oc;
        oc.clave = "otra";
        conectarPar(par, os, oc);
        bombearHasta({&par.servidor, &par.cliente},
                     [&] { return rc.cuenta(AvisoRed::FallarConexion) > 0; });
        CHECK(rc.cuenta(AvisoRed::FallarConexion) == 1, "clave mala: el cliente no entra");
        CHECK(rc.ultimo(AvisoRed::FallarConexion) &&
                  rc.ultimo(AvisoRed::FallarConexion)->motivo == MotivoRed::ClaveIncorrecta,
              "motivo: clave incorrecta");
        CHECK(rs.cuenta(AvisoRed::ConectarJugador) == 0, "el servidor no lo cuenta");
        CHECK(rs.cuenta(AvisoRed::DesconectarJugador) == 0,
              "ni avisa que se fue alguien que nunca entro");
        CHECK(!par.cliente.estaConectado(), "el cliente queda desconectado");
    }
    {
        Par par;
        OpcionesServidorRed os;
        os.clave = "secreta";
        OpcionesConexionRed oc;
        oc.clave = "secreta";
        CHECK(conectarPar(par, os, oc) && par.cliente.estaConectado(),
              "con la clave correcta entra");
    }
}

void pruebaPedirEntrada() {
    Par par;
    Registro rc;
    int ds = 0, dc = 0;
    std::string recibido;
    par.servidor.suscribir(&ds, AvisoRed::PedirEntrada, "", [&](DatosAvisoRed& d) {
        recibido = d.texto;
        d.aceptar = d.texto != "Tramposo";
    });
    escuchar(par.cliente, rc, &dc);
    OpcionesConexionRed oc;
    oc.datosEntrada = "Tramposo";
    conectarPar(par, {}, oc);
    bombearHasta({&par.servidor, &par.cliente},
                 [&] { return rc.cuenta(AvisoRed::FallarConexion) > 0; });
    CHECK(recibido == "Tramposo", "el servidor recibe el texto del cliente");
    CHECK(rc.ultimo(AvisoRed::FallarConexion) &&
              rc.ultimo(AvisoRed::FallarConexion)->motivo == MotivoRed::RechazadoPorServidor,
          "rechazado a mano: el cliente se entera del motivo");

    oc.datosEntrada = "Ivan";
    CHECK(par.cliente.conectar("127.0.0.1", par.sesionServidor.puertoLocal(), oc),
          "reintenta con otro nombre");
    CHECK(bombearHasta({&par.servidor, &par.cliente},
                       [&] { return par.cliente.estaConectado(); }),
          "aprobado a mano: entra");
    CHECK(recibido == "Ivan", "el servidor vio el nombre nuevo");
}

void pruebaMensajes() {
    Par par;
    Registro rs;
    int ds = 0;
    CHECK(conectarPar(par), "conectan");
    par.servidor.suscribir(&ds, AvisoRed::Recibir, "hola", [&](DatosAvisoRed& d) {
        rs.textos.emplace_back(reinterpret_cast<const char*>(d.datos),
                               static_cast<std::size_t>(d.tam));
        rs.avisos.push_back(d);
    });
    const std::string hola = "que tal";
    CHECK(par.cliente.enviar(-1, "hola", hola.data(), static_cast<int>(hola.size()),
                             CanalRed::Confiable),
          "el cliente manda 'hola'");
    const std::string otro = "nadie me escucha";
    CHECK(par.cliente.enviar(-1, "otro", otro.data(), static_cast<int>(otro.size()),
                             CanalRed::EnOrden),
          "el cliente manda 'otro'");
    CHECK(par.cliente.enviar(-1, "vacio", nullptr, 0, CanalRed::EnOrden),
          "se puede mandar un mensaje sin datos");
    bombearHasta({&par.servidor, &par.cliente}, [&] { return !rs.textos.empty(); });
    bombear({&par.servidor, &par.cliente}, 20);
    CHECK(rs.textos.size() == 1 && rs.textos[0] == hola, "el oyente de 'hola' lo recibe");
    CHECK(!rs.avisos.empty() && rs.avisos[0].jugador == par.cliente.miId(),
          "con el id de quien lo mando");

    char buf[64];
    int jugador = -1;
    std::string tipo;
    CanalRed canal = CanalRed::NoConfiable;
    int n = par.servidor.recibir(&jugador, &tipo, &canal, buf, sizeof(buf));
    CHECK(n == static_cast<int>(otro.size()) && tipo == "otro" &&
              std::string(buf, static_cast<std::size_t>(n)) == otro &&
              canal == CanalRed::EnOrden,
          "lo que nadie escucha queda en la cola con su tipo y canal");
    tipo.clear();
    n = par.servidor.recibir(&jugador, &tipo, &canal, buf, sizeof(buf));
    CHECK(n == 0 && tipo == "vacio", "el mensaje vacio llega con su tipo");
    tipo.clear();
    CHECK(par.servidor.recibir(&jugador, &tipo, &canal, buf, sizeof(buf)) == 0 && tipo.empty(),
          "la cola quedo vacia");

    // Del servidor al cliente, y a todos.
    const std::string paraTodos = "ronda 2";
    CHECK(par.servidor.enviar(-1, "aviso", paraTodos.data(), static_cast<int>(paraTodos.size()),
                              CanalRed::EnOrden),
          "el servidor manda a todos");
    bombearHasta({&par.servidor, &par.cliente}, [&] {
        return par.cliente.recibir(nullptr, nullptr, nullptr, nullptr, 0) != 0;
    });
    tipo.clear();
    n = par.cliente.recibir(&jugador, &tipo, &canal, buf, sizeof(buf));
    CHECK(n == static_cast<int>(paraTodos.size()) && tipo == "aviso" && jugador == 0,
          "el cliente lo recibe del servidor (0)");

    // Limites.
    std::vector<std::uint8_t> grande(RedScripts::kMaxNoConfiable + 1, 7);
    CHECK(!par.cliente.enviar(-1, "x", grande.data(), static_cast<int>(grande.size()),
                              CanalRed::NoConfiable),
          "un no confiable mas grande que un paquete no se manda");
    std::vector<std::uint8_t> enorme(RedScripts::kMaxMensaje + 1, 7);
    CHECK(!par.cliente.enviar(-1, "x", enorme.data(), static_cast<int>(enorme.size()),
                              CanalRed::EnOrden),
          "mas de 64 KB no se manda");
    CHECK(!par.cliente.enviar(-1, "", "a", 1, CanalRed::EnOrden), "sin tipo no se manda");
    CHECK(!par.cliente.enviar(-1, std::string(RedScripts::kMaxTipo + 1, 't'), "a", 1,
                              CanalRed::EnOrden),
          "un tipo de mas de 32 letras no se manda");
    CHECK(!par.servidor.enviar(99, "x", "a", 1, CanalRed::EnOrden),
          "a un jugador que no esta no se manda");
}

void pruebaOrdenConPerdida() {
    Par par;
    CHECK(conectarPar(par), "conectan");
    std::vector<int> llegados;
    int ds = 0;
    par.servidor.suscribir(&ds, AvisoRed::Recibir, "n", [&](DatosAvisoRed& d) {
        if (d.tam == 4) {
            int v = 0;
            std::memcpy(&v, d.datos, 4);
            llegados.push_back(v);
        }
    });
    par.sesionCliente.simularPerdida(30);
    par.sesionServidor.simularPerdida(30);
    for (int i = 0; i < 60; ++i)
        CHECK(par.cliente.enviar(-1, "n", &i, 4, CanalRed::EnOrden), "manda en orden");
    bombearHasta({&par.servidor, &par.cliente}, [&] { return llegados.size() >= 60; }, 2000);
    bool enOrden = llegados.size() == 60;
    for (std::size_t i = 0; enOrden && i < llegados.size(); ++i)
        enOrden = llegados[i] == static_cast<int>(i);
    CHECK(enOrden, "con 30 % de perdida llegan los 60, sin repetir y en orden");
}

void pruebaMensajeGrande() {
    Par par;
    CHECK(conectarPar(par), "conectan");
    std::vector<std::uint8_t> datos(RedScripts::kMaxMensaje);
    for (std::size_t i = 0; i < datos.size(); ++i)
        datos[i] = static_cast<std::uint8_t>((i * 31u + 7u) & 0xFFu);
    std::vector<std::uint8_t> llegado;
    int veces = 0;
    int ds = 0;
    par.servidor.suscribir(&ds, AvisoRed::Recibir, "mapa", [&](DatosAvisoRed& d) {
        ++veces;
        llegado.assign(d.datos, d.datos + d.tam);
    });
    par.sesionCliente.simularPerdida(15);
    CHECK(par.cliente.enviar(-1, "mapa", datos.data(), static_cast<int>(datos.size()),
                             CanalRed::Confiable),
          "manda 64 KB por confiable");
    const std::string chico = "detras";
    CHECK(par.cliente.enviar(-1, "mapa", chico.data(), static_cast<int>(chico.size()),
                             CanalRed::EnOrden),
          "y uno chico detras");
    bombearHasta({&par.servidor, &par.cliente}, [&] { return veces >= 2; }, 3000);
    CHECK(veces == 2, "llegan los dos");
    par.sesionCliente.simularPerdida(0);
    // El grande se arma entero antes que el chico (viajan en orden).
    CHECK(llegado.size() == chico.size(), "el chico llega despues del grande");
    bool igual = false;
    {
        Par par2;
        CHECK(conectarPar(par2), "conectan de nuevo");
        std::vector<std::uint8_t> llegado2;
        int ds2 = 0;
        par2.servidor.suscribir(&ds2, AvisoRed::Recibir, "mapa", [&](DatosAvisoRed& d) {
            llegado2.assign(d.datos, d.datos + d.tam);
        });
        par2.sesionCliente.simularPerdida(20);
        par2.cliente.enviar(-1, "mapa", datos.data(), static_cast<int>(datos.size()),
                            CanalRed::EnOrden);
        bombearHasta({&par2.servidor, &par2.cliente}, [&] { return !llegado2.empty(); }, 3000);
        igual = llegado2 == datos;
    }
    CHECK(igual, "64 KB con 20 % de perdida llegan enteros e iguales");
}

void pruebaExpulsar() {
    Par par;
    Registro rs, rc;
    int ds = 0, dc = 0;
    escuchar(par.servidor, rs, &ds);
    escuchar(par.cliente, rc, &dc);
    CHECK(conectarPar(par), "conectan");
    const int id = par.cliente.miId();
    CHECK(par.servidor.expulsar(id), "el servidor expulsa al cliente");
    CHECK(!par.cliente.expulsar(0), "un cliente no puede expulsar");
    bombearHasta({&par.servidor, &par.cliente}, [&] {
        return rc.cuenta(AvisoRed::PerderConexion) > 0 &&
               rs.cuenta(AvisoRed::DesconectarJugador) > 0;
    });
    CHECK(rc.ultimo(AvisoRed::PerderConexion) &&
              rc.ultimo(AvisoRed::PerderConexion)->motivo == MotivoRed::Expulsado,
          "el cliente sabe que lo expulsaron");
    CHECK(rs.ultimo(AvisoRed::DesconectarJugador) &&
              rs.ultimo(AvisoRed::DesconectarJugador)->motivo == MotivoRed::Expulsado,
          "el servidor avisa la salida con el mismo motivo");
}

void pruebaPingYCrudos() {
    Par par;
    CHECK(conectarPar(par), "conectan");
    const int id = par.cliente.miId();
    CHECK(bombearHasta({&par.servidor, &par.cliente}, [&] {
              return par.servidor.ping(id) >= 0.0f && par.cliente.ping(0) >= 0.0f;
          }, 400),
          "hay ping en los dos lados");
    CHECK(par.servidor.ping(id) < 1000.0f, "ping razonable en el mismo equipo");
    const float p = par.cliente.perdida(0);
    CHECK(p >= 0.0f && p <= 1.0f, "perdida entre 0 y 1");
    CHECK(par.servidor.ping(77) < 0.0f, "ping de alguien que no esta: -1");

    // La API vieja de bytes crudos sigue andando al lado de la nueva.
    const char crudo[] = "bytes";
    CHECK(par.cliente.enviarCrudo(-1, crudo, 5, true), "manda crudo");
    const std::string conTipo = "tipado";
    par.cliente.enviar(-1, "t", conTipo.data(), static_cast<int>(conTipo.size()),
                       CanalRed::Confiable);
    char buf[32];
    int jugador = -1;
    int n = 0;
    bombearHasta({&par.servidor, &par.cliente}, [&] {
        n = par.servidor.recibirCrudo(&jugador, buf, sizeof(buf));
        return n != 0;
    });
    CHECK(n == 5 && std::memcmp(buf, crudo, 5) == 0 && jugador == id,
          "el crudo llega por la cola cruda");
    std::string tipo;
    bombearHasta({&par.servidor, &par.cliente}, [&] {
        return par.servidor.recibir(nullptr, nullptr, nullptr, nullptr, 0) != 0;
    });
    n = par.servidor.recibir(&jugador, &tipo, nullptr, buf, sizeof(buf));
    CHECK(n == 6 && tipo == "t", "el tipado no se mezcla con el crudo");
}

void pruebaSinEntradaYDedicado() {
    // Un cliente que saluda pero nunca pide entrar (por ejemplo la API vieja
    // de otra version) queda afuera a los pocos segundos.
    SesionRed sesionServidor;
    RedScripts servidor(sesionServidor);
    Registro rs;
    int ds = 0;
    escuchar(servidor, rs, &ds);
    OpcionesServidorRed os;
    os.jugadorLocal = false;
    CHECK(servidor.iniciarServidor(0, 4, os), "servidor dedicado");
    CHECK(servidor.jugadores().empty(), "sin jugador local no hay jugador 0");
    SesionRed mudo;
    CHECK(mudo.conectarCliente("127.0.0.1", sesionServidor.puertoLocal()), "cliente mudo");
    for (int i = 0; i < 40; ++i) {
        servidor.actualizar(0.25f);
        mudo.actualizar(0.016f);
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    CHECK(mudo.estado() == EstadoSesion::Desconectado, "el mudo queda afuera");
    CHECK(mudo.ultimoMotivo() == MotivoRed::SinEntrada, "por no pedir entrada");
    CHECK(rs.cuenta(AvisoRed::ConectarJugador) == 0, "nunca se lo conto como jugador");
}

void pruebaNombres() {
    Par par;
    Registro rc;
    int dc = 0;
    escuchar(par.cliente, rc, &dc);
    CHECK(par.servidor.iniciarServidor(0, 4), "servidor");
    CHECK(par.cliente.conectar("localhost", par.sesionServidor.puertoLocal()),
          "conectar con un nombre no traba: devuelve enseguida");
    CHECK(par.cliente.estado() == EstadoRed::Conectando, "queda buscando la direccion");
    const bool entro = bombearHasta({&par.servidor, &par.cliente},
                                    [&] { return par.cliente.estado() != EstadoRed::Conectando; },
                                    3000);
    if (entro && par.cliente.estaConectado()) {
        CHECK(rc.cuenta(AvisoRed::Conectarse) == 1, "con 'localhost' entra");
    } else {
        std::cout << "  (sin resolucion de 'localhost' en este equipo: se omite)\n";
    }

    Par otro;
    Registro ro;
    int dO = 0;
    escuchar(otro.cliente, ro, &dO);
    CHECK(otro.cliente.conectar("nombre-que-no-existe.invalid", 7777),
          "un nombre que no existe tambien devuelve enseguida");
    const bool termino = bombearHasta({&otro.cliente},
                                      [&] { return ro.cuenta(AvisoRed::FallarConexion) > 0; },
                                      3000);
    if (termino) {
        CHECK(ro.ultimo(AvisoRed::FallarConexion) &&
                  ro.ultimo(AvisoRed::FallarConexion)->motivo == MotivoRed::NombreNoResuelto,
              "aviso: el nombre no existe");
    } else {
        std::cout << "  (la busqueda del nombre no termino a tiempo: se omite)\n";
    }
}

void pruebaOyentes() {
    SesionRed sesion;
    RedScripts red(sesion);
    int a = 0, b = 0;
    int liberadosA = 0, liberadosB = 0;
    red.suscribir(&a, AvisoRed::Recibir, "x", [](DatosAvisoRed&) {},
                  [&] { ++liberadosA; });
    red.suscribir(&a, AvisoRed::Conectarse, "", [](DatosAvisoRed&) {},
                  [&] { ++liberadosA; });
    const int idB = red.suscribir(&b, AvisoRed::Recibir, "", [](DatosAvisoRed&) {},
                                  [&] { ++liberadosB; });
    CHECK(red.oyentes(&a) == 2 && red.oyentes(&b) == 1, "oyentes por dueno");
    red.quitarDe(&a);
    CHECK(liberadosA == 2 && red.oyentes(&a) == 0, "quitarDe suelta los de ese dueno una vez");
    CHECK(red.oyentes(&b) == 1, "y deja los otros");
    CHECK(red.desuscribir(idB) && liberadosB == 1, "desuscribir suelta");
    CHECK(!red.desuscribir(idB) && liberadosB == 1, "dos veces no suelta dos veces");
    int liberadoMalo = 0;
    CHECK(red.suscribir(&a, AvisoRed::Recibir, std::string(40, 't'), [](DatosAvisoRed&) {},
                        [&] { ++liberadoMalo; }) == 0 &&
              liberadoMalo == 1,
          "un tipo demasiado largo se rechaza y se suelta");

    // Un oyente que se quita a si mismo mientras corre.
    Par par;
    CHECK(conectarPar(par), "conectan");
    int corridas = 0;
    int liberado = 0;
    int idPropio = 0;
    int ds = 0;
    idPropio = par.servidor.suscribir(
        &ds, AvisoRed::Recibir, "una",
        [&](DatosAvisoRed&) {
            ++corridas;
            par.servidor.desuscribir(idPropio);
            CHECK(liberado == 0, "no se suelta mientras corre");
        },
        [&] { ++liberado; });
    par.cliente.enviar(-1, "una", "1", 1, CanalRed::EnOrden);
    par.cliente.enviar(-1, "una", "2", 1, CanalRed::EnOrden);
    bombearHasta({&par.servidor, &par.cliente}, [&] { return corridas > 0; });
    bombear({&par.servidor, &par.cliente}, 20);
    CHECK(corridas == 1 && liberado == 1, "corre una vez y se suelta al terminar");
}

void pruebaPausa() {
    Par par;
    CHECK(conectarPar(par), "conectan");
    std::vector<std::string> llegados;
    int ds = 0;
    par.servidor.suscribir(&ds, AvisoRed::Recibir, "p", [&](DatosAvisoRed& d) {
        llegados.emplace_back(reinterpret_cast<const char*>(d.datos),
                              static_cast<std::size_t>(d.tam));
    });
    par.servidor.retenerAvisos(true);
    par.cliente.enviar(-1, "p", "uno", 3, CanalRed::EnOrden);
    par.cliente.enviar(-1, "p", "dos", 3, CanalRed::EnOrden);
    bombearHasta({&par.servidor, &par.cliente},
                 [&] { return par.servidor.avisosRetenidos() >= 2; });
    CHECK(llegados.empty(), "en pausa los avisos esperan");
    CHECK(par.servidor.avisosRetenidos() == 2, "quedan guardados los dos");
    par.servidor.retenerAvisos(false);
    bombear({&par.servidor}, 1);
    CHECK(llegados.size() == 2 && llegados[0] == "uno" && llegados[1] == "dos",
          "al seguir llegan en orden y con sus datos");
}

}  // namespace

// Un equipo de la prueba que hace de "juego": anota las escenas que le piden
// y las carga cuando la prueba lo dice (como GameScene al terminar el frame
// y arrancar los scripts nuevos).
struct JuegoFalso {
    std::vector<std::string> pedidas;
    bool aceptar = true;
    void conectar(RedScripts& red) {
        red.fijarPedirEscena([this](const std::string& nombre) {
            if (!aceptar) return false;
            pedidas.push_back(nombre);
            return true;
        });
    }
};

void enviarTexto(RedScripts& red, int destino, const std::string& tipo, const std::string& t) {
    red.enviar(destino, tipo, t.data(), static_cast<int>(t.size()), CanalRed::EnOrden);
}

bool contiene(const std::vector<std::string>& v, const std::string& t) {
    for (const auto& x : v)
        if (x == t) return true;
    return false;
}

void pruebaEscenaParaTodos() {
    SesionRed sesionServidor, sesionA, sesionB;
    RedScripts servidor{sesionServidor}, a{sesionA}, b{sesionB};
    JuegoFalso js, ja, jb;
    js.conectar(servidor);
    ja.conectar(a);
    jb.conectar(b);
    Registro rs, ra, rb;
    int viejoS = 0, viejoA = 0, viejoB = 0;
    escuchar(servidor, rs, &viejoS);
    escuchar(a, ra, &viejoA);
    escuchar(b, rb, &viejoB);
    servidor.suscribir(&viejoS, AvisoRed::EscenaListaEnTodos, std::string(),
                       [&rs](DatosAvisoRed& d) { rs.avisos.push_back(d); });

    CHECK(servidor.iniciarServidor(0, 4), "el servidor abre");
    const int puerto = sesionServidor.puertoLocal();
    CHECK(a.conectar("127.0.0.1", puerto) && b.conectar("127.0.0.1", puerto),
          "los dos clientes conectan");
    std::vector<RedScripts*> todas{&servidor, &a, &b};
    CHECK(bombearHasta(todas, [&] {
              return a.estaConectado() && b.estaConectado() &&
                     servidor.cantidadConectados() == 2;
          }),
          "los dos clientes entran");

    CHECK(!a.cambiarEscenaParaTodos("Nivel"), "un cliente no puede cambiar la escena de todos");
    js.aceptar = false;
    CHECK(!servidor.cambiarEscenaParaTodos("NoExiste"),
          "si la escena no se puede cargar en el servidor no se pide a nadie");
    CHECK(!servidor.cambiandoEscenaParaTodos(), "y no queda un cambio a medias");
    js.aceptar = true;

    CHECK(servidor.cambiarEscenaParaTodos("Nivel"), "el servidor pide la escena para todos");
    CHECK(js.pedidas.size() == 1 && js.pedidas[0] == "Nivel",
          "el servidor tambien pasa a la escena");
    CHECK(servidor.cambiandoEscenaParaTodos(), "el cambio queda en curso");
    CHECK(servidor.escenaDeLaPartida() == "Nivel", "la escena de la partida queda anotada");
    CHECK(!servidor.cambiarEscenaParaTodos("Otra"), "no se pide otra hasta que terminen");
    CHECK(servidor.cargandoEscena(), "el servidor retiene lo que llega mientras carga");
    // Lo que el servidor manda despues del pedido es para la escena nueva.
    enviarTexto(servidor, -1, "estado", "despues");

    CHECK(bombearHasta(todas, [&] { return !ja.pedidas.empty() && !jb.pedidas.empty(); }),
          "a los dos clientes les llega el pedido");
    CHECK(ja.pedidas[0] == "Nivel" && jb.pedidas[0] == "Nivel", "con el nombre de la escena");
    CHECK(a.cargandoEscena() && b.cargandoEscena(), "los clientes retienen mientras cargan");
    bombearHasta(todas, [&] { return a.retenidosPorEscena() > 0 && b.retenidosPorEscena() > 0; });
    CHECK(a.retenidosPorEscena() > 0, "el mensaje que vino despues espera la escena nueva");
    CHECK(!contiene(ra.textos, "despues"), "los oyentes de la escena vieja no lo reciben");

    // Un cliente manda algo al servidor mientras el servidor carga: espera.
    const std::size_t textosServidor = rs.textos.size();
    enviarTexto(a, 0, "hola", "en-carga");
    bombear(todas, 20);
    CHECK(rs.textos.size() == textosServidor, "el servidor no lo entrega mientras carga");

    // El cliente A termina de cargar: los scripts viejos se fueron y hay uno nuevo.
    a.quitarDe(&viejoA);
    Registro raNueva;
    int nuevoA = 0;
    escuchar(a, raNueva, &nuevoA);
    a.terminarCargaEscena();
    CHECK(!a.cargandoEscena() && a.retenidosPorEscena() == 0, "A suelta lo retenido");
    CHECK(contiene(raNueva.textos, "despues"), "el script nuevo de A recibe lo que esperaba");

    // El servidor termina su carga; falta B.
    servidor.quitarDe(&viejoS);
    Registro rsNueva;
    int nuevoS = 0;
    escuchar(servidor, rsNueva, &nuevoS);
    servidor.suscribir(&nuevoS, AvisoRed::EscenaListaEnTodos, std::string(),
                       [&rsNueva](DatosAvisoRed& d) { rsNueva.avisos.push_back(d); });
    servidor.terminarCargaEscena();
    CHECK(contiene(rsNueva.textos, "en-carga"), "el script nuevo del servidor recibe lo retenido");
    bombear(todas, 30);
    CHECK(rsNueva.cuenta(AvisoRed::EscenaListaEnTodos) == 0, "sin B no estan todos");

    b.quitarDe(&viejoB);
    Registro rbNueva;
    int nuevoB = 0;
    escuchar(b, rbNueva, &nuevoB);
    b.terminarCargaEscena();
    CHECK(bombearHasta(todas, [&] { return rsNueva.cuenta(AvisoRed::EscenaListaEnTodos) > 0; }),
          "cuando B termina, el servidor sabe que estan todos");
    const DatosAvisoRed* lista = rsNueva.ultimo(AvisoRed::EscenaListaEnTodos);
    CHECK(lista && lista->texto == "Nivel", "el aviso trae la escena");
    bombear(todas, 20);
    CHECK(rsNueva.cuenta(AvisoRed::EscenaListaEnTodos) == 1, "el aviso llega una sola vez");
    CHECK(!servidor.cambiandoEscenaParaTodos(), "el cambio termino");
    CHECK(contiene(rbNueva.textos, "despues"), "B tambien recibe lo que esperaba");
    CHECK(a.estaConectado() && b.estaConectado() && servidor.cantidadConectados() == 2,
          "nadie se desconecto por el cambio");

    // Despues del cambio los mensajes van directo.
    enviarTexto(servidor, -1, "estado", "normal");
    CHECK(bombearHasta(todas, [&] { return contiene(raNueva.textos, "normal"); }),
          "despues del cambio los mensajes llegan sin esperar");

    // Uno que entra tarde va a la escena de la partida.
    SesionRed sesionC;
    RedScripts c{sesionC};
    JuegoFalso jc;
    jc.conectar(c);
    CHECK(c.conectar("127.0.0.1", puerto), "un tercero conecta tarde");
    std::vector<RedScripts*> cuatro{&servidor, &a, &b, &c};
    CHECK(bombearHasta(cuatro, [&] { return !jc.pedidas.empty(); }),
          "el que llega tarde recibe la escena de la partida");
    CHECK(!jc.pedidas.empty() && jc.pedidas[0] == "Nivel", "es la escena que se pidio para todos");
    c.terminarCargaEscena();
    bombear(cuatro, 20);
    CHECK(rsNueva.cuenta(AvisoRed::EscenaListaEnTodos) == 1,
          "su carga no repite el aviso de todos");

    // Un jugador se va en medio de un cambio: no se lo espera.
    CHECK(servidor.cambiarEscenaParaTodos("Final"), "el servidor pide otra escena");
    CHECK(bombearHasta(cuatro, [&] {
              return ja.pedidas.size() == 2 && jb.pedidas.size() == 2 && jc.pedidas.size() == 2;
          }),
          "les llega a todos");
    b.desconectar();
    servidor.terminarCargaEscena();
    a.terminarCargaEscena();
    c.terminarCargaEscena();
    std::vector<RedScripts*> sinB{&servidor, &a, &c};
    CHECK(bombearHasta(sinB, [&] { return rsNueva.cuenta(AvisoRed::EscenaListaEnTodos) == 2; }),
          "el que se fue no traba el aviso");
    const DatosAvisoRed* final = rsNueva.ultimo(AvisoRed::EscenaListaEnTodos);
    CHECK(final && final->texto == "Final", "el aviso trae la escena nueva");

    // Un cliente que no puede cargar lo pedido avisa enseguida.
    jc.aceptar = false;
    CHECK(servidor.cambiarEscenaParaTodos("Rota"), "el servidor pide una escena que C no tiene");
    CHECK(bombearHasta(sinB, [&] { return ja.pedidas.size() == 3; }), "A la recibe");
    bombear(sinB, 20);
    CHECK(!c.cargandoEscena(), "C sigue en su escena sin quedar trabado");
    servidor.terminarCargaEscena();
    a.terminarCargaEscena();
    CHECK(bombearHasta(sinB, [&] { return rsNueva.cuenta(AvisoRed::EscenaListaEnTodos) == 3; }),
          "el servidor no queda esperando a C");

    // Cerrar suelta lo retenido y olvida el cambio.
    servidor.empezarCargaEscena();
    servidor.desconectar();
    CHECK(!servidor.cargandoEscena() && servidor.retenidosPorEscena() == 0,
          "desconectar no deja nada retenido");
    CHECK(servidor.escenaDeLaPartida().empty(), "ni la escena de la partida");
    a.desconectar();
    c.desconectar();
}

int main() {
    pruebaEntradaSimple();
    pruebaClave();
    pruebaPedirEntrada();
    pruebaMensajes();
    pruebaOrdenConPerdida();
    pruebaMensajeGrande();
    pruebaExpulsar();
    pruebaPingYCrudos();
    pruebaSinEntradaYDedicado();
    pruebaNombres();
    pruebaOyentes();
    pruebaPausa();
    pruebaEscenaParaTodos();
    if (fallos > 0) {
        std::cerr << "FALLOS: " << fallos << " de " << total << " comprobaciones\n";
        return 1;
    }
    std::cout << "OK: " << total << " comprobaciones, 0 fallos\n";
    return 0;
}
