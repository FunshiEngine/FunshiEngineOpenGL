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
#include "../Configuracion/ProjectPaths.h"
#include "../Hilos/TareasScript.h"
#include "../Red/RedScripts.h"

#include <filesystem>
#include <memory>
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

namespace {

std::mutex& mutexGuardadoUsuario() {
    static std::mutex m;
    return m;
}

bool resolverRutaGuardadoUsuario(const char* nombreArchivoRelativo,
                                 std::string& rutaOut) {
    if (!nombreArchivoRelativo || !*nombreArchivoRelativo) return false;
    const std::string rel(nombreArchivoRelativo);
    if (rel.find(':') != std::string::npos) return false;
    namespace fs = std::filesystem;
    const fs::path pRel = fs::u8path(rel);
    if (pRel.is_absolute() || pRel.has_root_name() || pRel.has_root_directory())
        return false;
    bool tieneSegmento = false;
    for (const fs::path& parte : pRel) {
        const std::string s = parte.u8string();
        if (s == "..") return false;
        if (!s.empty() && s != ".") tieneSegmento = true;
    }
    if (!tieneSegmento) return false;
    const std::string base = ProjectPaths::directorioGuardadoJuego();
    if (base.empty()) return false;
    rutaOut = (fs::u8path(base) / pRel).lexically_normal().u8string();
    return true;
}

}  // namespace

const char* serviciosDirectorioGuardado() {
    return devolver(ProjectPaths::directorioGuardadoJuego());
}

bool serviciosPartidaGuardarEnUsuario(const char* nombreArchivoRelativo) {
    std::string ruta;
    if (!resolverRutaGuardadoUsuario(nombreArchivoRelativo, ruta)) return false;
    const std::string json = DatosPartida::global().serializarJson();
    std::lock_guard<std::mutex> lock(mutexGuardadoUsuario());
    return DatosPartida::escribirTextoAtomico(ruta, json);
}

bool serviciosPartidaCargarDeUsuario(const char* nombreArchivoRelativo) {
    std::string ruta;
    if (!resolverRutaGuardadoUsuario(nombreArchivoRelativo, ruta)) return false;
    std::lock_guard<std::mutex> lock(mutexGuardadoUsuario());
    return DatosPartida::global().cargar(ruta);
}

int serviciosPartidaGuardarEnUsuarioAsincrono(
    const char* nombreArchivoRelativo,
    void (*alTerminar)(void* datos, bool ok),
    void (*liberar)(void* datos), void* datos) {
    struct EstadoGuardado {
        void (*cb)(void*, bool) = nullptr;
        void (*lib)(void*) = nullptr;
        void* datos = nullptr;
        bool ok = false;
        ~EstadoGuardado() {
            if (lib) lib(datos);
        }
    };
    auto estado = std::make_shared<EstadoGuardado>();
    estado->cb = alTerminar;
    estado->lib = liberar;
    estado->datos = datos;

    std::string ruta;
    if (!resolverRutaGuardadoUsuario(nombreArchivoRelativo, ruta)) {
        if (estado->cb) estado->cb(estado->datos, false);
        return 0;
    }
    const std::string json = DatosPartida::global().serializarJson();
    auto trabajo = [ruta, json, estado]() {
        std::lock_guard<std::mutex> lock(mutexGuardadoUsuario());
        estado->ok = DatosPartida::escribirTextoAtomico(ruta, json);
    };
    auto fin = [estado]() {
        if (estado->cb) estado->cb(estado->datos, estado->ok);
    };
    return ScriptRuntime::tareas().enSegundoPlano(
        TareasScript::duenoActual(), std::move(trabajo), std::move(fin));
}

}  // namespace MotorScript
