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
// Servicios de red para scripts (v14 y v21) sobre RedScripts::global(). El
// dueno de cada oyente es el script cuyo codigo lo registra
// (TareasScript::duenoActual); al detener o recargar ese script se quitan.

#include "ScriptServiciosRed.h"
#include "ScriptGameObject.h"
#include "ScriptRuntime.h"
#include "../Hilos/TareasScript.h"
#include "../Red/RedScripts.h"

#include <algorithm>
#include <cstring>
#include <mutex>
#include <string>

namespace MotorScript {

namespace {

using FunshiRed::AvisoRed;
using FunshiRed::CanalRed;
using FunshiRed::DatosAvisoRed;
using FunshiRed::RedScripts;

RedScripts& red() {
    static std::once_flag unaVez;
    std::call_once(unaVez, [] {
        ScriptRuntime::alSoltarScript(
            [](const void* instancia) { RedScripts::global().quitarDe(instancia); });
    });
    return RedScripts::global();
}

std::string texto(const char* s) { return s ? std::string(s) : std::string(); }

bool puertoValido(int puerto) { return puerto >= 0 && puerto <= 65535; }

}  // namespace

// --- v14 ---

bool serviciosRedIniciarHost(int puerto, int maxClientes) {
    if (!puertoValido(puerto)) return false;
    return red().iniciarServidor(puerto, maxClientes);
}

bool serviciosRedConectar(const char* ip, int puerto) {
    if (!ip || ip[0] == '\0' || puerto <= 0 || puerto > 65535) return false;
    return red().conectar(ip, puerto);
}

void serviciosRedCerrar() { red().desconectar(); }

int serviciosRedEstado() { return static_cast<int>(red().estado()); }

int serviciosRedMiPeerId() { return red().miId(); }

int serviciosRedCantidadPeers() { return red().cantidadConectados(); }

bool serviciosRedEnviar(int peerDestino, const void* datos, int tam, bool confiable) {
    return red().enviarCrudo(peerDestino, datos, tam, confiable);
}

int serviciosRedRecibir(int* outPeerId, void* buffer, int maxTam) {
    return red().recibirCrudo(outPeerId, buffer, maxTam);
}

// --- v21 ---

bool serviciosRedIniciarServidor(int puerto, int maxJugadores, const char* clave,
                                 unsigned idJuego, const char* ipEscucha,
                                 bool jugadorLocal) {
    if (!puertoValido(puerto)) return false;
    FunshiRed::OpcionesServidorRed op;
    op.clave = texto(clave);
    op.idJuego = idJuego;
    op.ipEscucha = texto(ipEscucha);
    op.jugadorLocal = jugadorLocal;
    return red().iniciarServidor(puerto, maxJugadores, op);
}

bool serviciosRedConectarA(const char* direccion, int puerto, const char* clave,
                           const char* datosEntrada, unsigned idJuego) {
    if (!direccion || direccion[0] == '\0') return false;
    FunshiRed::OpcionesConexionRed op;
    op.clave = texto(clave);
    op.datosEntrada = texto(datosEntrada);
    op.idJuego = idJuego;
    return red().conectar(direccion, puerto, op);
}

bool serviciosRedExpulsar(int jugador) { return red().expulsar(jugador); }

int serviciosRedJugadores(int* salida, int maxCantidad) {
    const auto ids = red().jugadores();
    if (salida && maxCantidad > 0) {
        const std::size_t n = std::min(ids.size(), static_cast<std::size_t>(maxCantidad));
        std::copy(ids.begin(), ids.begin() + static_cast<std::ptrdiff_t>(n), salida);
    }
    return static_cast<int>(ids.size());
}

float serviciosRedPing(int jugador) { return red().ping(jugador); }

float serviciosRedPerdida(int jugador) { return red().perdida(jugador); }

int serviciosRedUltimoMotivo() { return static_cast<int>(red().ultimoMotivo()); }

bool serviciosRedEnviarMensaje(int destino, const char* tipo, const void* datos,
                               int tam, int canal) {
    if (!tipo || canal < 0 || canal > 2 || tam < 0 || (tam > 0 && !datos)) return false;
    return red().enviar(destino, tipo, datos, tam, static_cast<CanalRed>(canal));
}

int serviciosRedRecibirMensaje(int* outJugador, char* outTipo, int maxTipo,
                               int* outCanal, void* buffer, int maxTam, int* outTam) {
    int jugador = -1;
    std::string tipo;
    CanalRed canal = CanalRed::NoConfiable;
    // Primero se mira sin buffer: un mensaje con datos queda en la cola (r < 0)
    // y uno vacio ya sale ahi (r == 0 con tipo), asi se distingue de "no hay".
    const int r = red().recibir(&jugador, &tipo, &canal, nullptr, 0);
    if (r == 0 && tipo.empty()) {
        if (outTam) *outTam = 0;
        return 0;
    }
    const int tam = r < 0 ? -r : 0;
    if (outJugador) *outJugador = jugador;
    if (outCanal) *outCanal = static_cast<int>(canal);
    if (outTipo && maxTipo > 0) {
        const std::size_t n = std::min(tipo.size(), static_cast<std::size_t>(maxTipo - 1));
        std::memcpy(outTipo, tipo.data(), n);
        outTipo[n] = '\0';
    }
    if (outTam) *outTam = tam;
    if (tam > 0 && (!buffer || maxTam < tam)) return -1;
    if (r != 0) red().recibir(nullptr, nullptr, nullptr, buffer, maxTam);
    return 1;
}

int serviciosRedSuscribir(int aviso, const char* tipo,
                          void (*oyente)(void* datos, AvisoRedScript* aviso),
                          void (*liberar)(void* datos), void* datos) {
    RedScripts::Funcion soltar;
    if (liberar) soltar = [liberar, datos] { liberar(datos); };
    if (!oyente || aviso < static_cast<int>(AvisoRed::ConectarJugador) ||
        aviso > static_cast<int>(AvisoRed::EscenaListaEnTodos)) {
        if (soltar) soltar();
        return 0;
    }
    return red().suscribir(
        TareasScript::duenoActual(), static_cast<AvisoRed>(aviso), texto(tipo),
        [oyente, datos](DatosAvisoRed& d) {
            AvisoRedScript a{};
            a.aviso = static_cast<int>(d.aviso);
            a.jugador = d.jugador;
            a.motivo = static_cast<int>(d.motivo);
            a.tipo = d.tipo.c_str();
            a.datos = d.datos;
            a.tam = d.tam;
            a.canal = static_cast<int>(d.canal);
            a.texto = d.texto.c_str();
            a.aceptar = d.aceptar;
            oyente(datos, &a);
            d.aceptar = a.aceptar;
        },
        std::move(soltar));
}

bool serviciosRedDesuscribir(int id) { return red().desuscribir(id); }

}  // namespace MotorScript
