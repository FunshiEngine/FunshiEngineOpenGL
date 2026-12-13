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
// Servicios de red para scripts: los de bytes sueltos (v14) y los de partida
// (v21), todos sobre FunshiRed::RedScripts::global().

#pragma once

namespace MotorScript {

struct AvisoRedScript;

// v14
bool serviciosRedIniciarHost(int puerto, int maxClientes);
bool serviciosRedConectar(const char* ip, int puerto);
void serviciosRedCerrar();
int serviciosRedEstado();
int serviciosRedMiPeerId();
int serviciosRedCantidadPeers();
bool serviciosRedEnviar(int peerDestino, const void* datos, int tam, bool confiable);
int serviciosRedRecibir(int* outPeerId, void* buffer, int maxTam);

// v21
bool serviciosRedIniciarServidor(int puerto, int maxJugadores, const char* clave,
                                 unsigned idJuego, const char* ipEscucha,
                                 bool jugadorLocal);
bool serviciosRedConectarA(const char* direccion, int puerto, const char* clave,
                           const char* datosEntrada, unsigned idJuego);
bool serviciosRedExpulsar(int jugador);
int serviciosRedJugadores(int* salida, int maxCantidad);
float serviciosRedPing(int jugador);
float serviciosRedPerdida(int jugador);
int serviciosRedUltimoMotivo();
bool serviciosRedEnviarMensaje(int destino, const char* tipo, const void* datos,
                               int tam, int canal);
int serviciosRedRecibirMensaje(int* outJugador, char* outTipo, int maxTipo,
                               int* outCanal, void* buffer, int maxTam, int* outTam);
int serviciosRedSuscribir(int aviso, const char* tipo,
                          void (*oyente)(void* datos, AvisoRedScript* aviso),
                          void (*liberar)(void* datos), void* datos);
bool serviciosRedDesuscribir(int id);

}  // namespace MotorScript
