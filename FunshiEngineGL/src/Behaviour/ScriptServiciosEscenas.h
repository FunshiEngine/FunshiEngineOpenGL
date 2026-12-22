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
// Servicios de escenas (avisos de carga y descarga) y datos de la partida
// para scripts (v22).

#pragma once

#include <cstdint>

namespace MotorScript {

struct AvisoEscenaScript;

int serviciosEscenaSuscribir(int aviso,
                             void (*oyente)(void* datos, const AvisoEscenaScript* aviso),
                             void (*liberar)(void* datos), void* datos);
bool serviciosEscenaDesuscribir(int id);
bool serviciosRedCambiarEscenaParaTodos(const char* nombre);

bool serviciosPartidaFijarNumero(const char* clave, double valor);
bool serviciosPartidaFijarTexto(const char* clave, const char* valor);
bool serviciosPartidaFijarLogico(const char* clave, bool valor);
bool serviciosPartidaFijarJson(const char* clave, const char* valorJson);
int serviciosPartidaTipo(const char* clave);
double serviciosPartidaNumero(const char* clave, double porDefecto);
const char* serviciosPartidaTexto(const char* clave);
bool serviciosPartidaLogico(const char* clave, bool porDefecto);
const char* serviciosPartidaJson(const char* clave);
bool serviciosPartidaBorrar(const char* clave);
void serviciosPartidaLimpiar();
int serviciosPartidaCantidad();
const char* serviciosPartidaClave(int indice);
bool serviciosPartidaGuardar(const char* ruta);
bool serviciosPartidaCargar(const char* ruta);
const char* serviciosDirectorioGuardado();
bool serviciosPartidaGuardarEnUsuario(const char* nombreArchivoRelativo);
bool serviciosPartidaCargarDeUsuario(const char* nombreArchivoRelativo);
int serviciosPartidaGuardarEnUsuarioAsincrono(
    const char* nombreArchivoRelativo,
    void (*alTerminar)(void* datos, bool ok),
    void (*liberar)(void* datos), void* datos);
bool serviciosPartidaGuardarEnUsuarioPorPrefijo(
    const char* nombreArchivoRelativo, const char* prefijo);
int serviciosPartidaGuardarEnUsuarioPorPrefijoAsincrono(
    const char* nombreArchivoRelativo, const char* prefijo,
    void (*alTerminar)(void* datos, bool ok),
    void (*liberar)(void* datos), void* datos);
bool serviciosPartidaCargarDeUsuarioOpciones(
    const char* nombreArchivoRelativo, bool mezclar);
std::uint64_t serviciosPartidaSuscribirCambio(
    const char* claveOPrefijo, bool esPrefijo,
    void (*cb)(void* datos, const char* clave),
    void (*liberar)(void* datos), void* datos);
bool serviciosPartidaDesuscribirCambio(std::uint64_t id);

}  // namespace MotorScript
