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
// Servicios de escenas y de datos de la partida para scripts (v22). Los
// oyentes de escena son del script cuyo codigo los registra
// (TareasScript::duenoActual) y se quitan al detenerlo o recargarlo.

#include "ScriptServiciosEscenas.h"
#include "AvisosEscenaScript.h"
#include "DatosPartida.h"
#include "ScriptGameObject.h"
#include "ScriptRuntime.h"
#include "../Hilos/TareasScript.h"
#include "../Red/RedScripts.h"

#include <mutex>
#include <string>
#include <vector>

namespace MotorScript {

namespace {

AvisosEscenaScript& avisos() {
    static std::once_flag unaVez;
    std::call_once(unaVez, [] {
        ScriptRuntime::alSoltarScript([](const void* instancia) {
            AvisosEscenaScript::global().quitarDe(instancia);
        });
    });
    return AvisosEscenaScript::global();
}

std::string texto(const char* s) { return s ? std::string(s) : std::string(); }

// Lo que devuelven las funciones de texto: vale hasta la proxima llamada.
std::string g_textoDevuelto;

const char* devolver(std::string valor) {
    g_textoDevuelto = std::move(valor);
    return g_textoDevuelto.c_str();
}

}  // namespace

int serviciosEscenaSuscribir(int aviso,
                             void (*oyente)(void* datos, const AvisoEscenaScript* aviso),
                             void (*liberar)(void* datos), void* datos) {
    AvisosEscenaScript::Funcion soltar;
    if (liberar) soltar = [liberar, datos] { liberar(datos); };
    if (!oyente || aviso < static_cast<int>(AvisosEscenaScript::Aviso::CargarEscena) ||
        aviso > static_cast<int>(AvisosEscenaScript::Aviso::DescargarEscena)) {
        if (soltar) soltar();
        return 0;
    }
    return avisos().suscribir(
        TareasScript::duenoActual(), static_cast<AvisosEscenaScript::Aviso>(aviso),
        [oyente, datos](const AvisosEscenaScript::Datos& d) {
            AvisoEscenaScript a{};
            a.aviso = static_cast<int>(d.aviso);
            a.escena = d.escena.c_str();
            a.otra = d.otra.c_str();
            oyente(datos, &a);
        },
        std::move(soltar));
}

bool serviciosEscenaDesuscribir(int id) { return avisos().desuscribir(id); }

bool serviciosRedCambiarEscenaParaTodos(const char* nombre) {
    return FunshiRed::RedScripts::global().cambiarEscenaParaTodos(texto(nombre));
}

bool serviciosPartidaFijarNumero(const char* clave, double valor) {
    return DatosPartida::global().fijarNumero(texto(clave), valor);
}

bool serviciosPartidaFijarTexto(const char* clave, const char* valor) {
    return DatosPartida::global().fijarTexto(texto(clave), texto(valor));
}

bool serviciosPartidaFijarLogico(const char* clave, bool valor) {
    return DatosPartida::global().fijarLogico(texto(clave), valor);
}

bool serviciosPartidaFijarJson(const char* clave, const char* valorJson) {
    return valorJson && DatosPartida::global().fijarJson(texto(clave), valorJson);
}

int serviciosPartidaTipo(const char* clave) {
    return static_cast<int>(DatosPartida::global().tipo(texto(clave)));
}

double serviciosPartidaNumero(const char* clave, double porDefecto) {
    return DatosPartida::global().numero(texto(clave), porDefecto);
}

const char* serviciosPartidaTexto(const char* clave) {
    const DatosPartida& d = DatosPartida::global();
    const std::string k = texto(clave);
    if (d.tipo(k) != DatosPartida::Tipo::Texto) return nullptr;
    return devolver(d.texto(k));
}

bool serviciosPartidaLogico(const char* clave, bool porDefecto) {
    return DatosPartida::global().logico(texto(clave), porDefecto);
}

const char* serviciosPartidaJson(const char* clave) {
    const DatosPartida& d = DatosPartida::global();
    const std::string k = texto(clave);
    if (!d.existe(k)) return nullptr;
    return devolver(d.json(k));
}

bool serviciosPartidaBorrar(const char* clave) {
    return DatosPartida::global().borrar(texto(clave));
}

void serviciosPartidaLimpiar() { DatosPartida::global().limpiar(); }

int serviciosPartidaCantidad() {
    return static_cast<int>(DatosPartida::global().cantidad());
}

const char* serviciosPartidaClave(int indice) {
    const std::vector<std::string> claves = DatosPartida::global().claves();
    if (indice < 0 || indice >= static_cast<int>(claves.size())) return nullptr;
    return devolver(claves[static_cast<std::size_t>(indice)]);
}

bool serviciosPartidaGuardar(const char* ruta) {
    return DatosPartida::global().guardar(texto(ruta));
}

bool serviciosPartidaCargar(const char* ruta) {
    return DatosPartida::global().cargar(texto(ruta));
}

}  // namespace MotorScript
