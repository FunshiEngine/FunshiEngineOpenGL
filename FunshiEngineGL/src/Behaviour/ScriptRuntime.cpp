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
#include "ScriptRuntime.h"

#include <algorithm>
#include <atomic>
#include <filesystem>
#include <map>
#include <memory>
#include <vector>

#include "Backends/BackendCpp.h"
#include "Backends/BackendRust.h"
#include "Backends/BackendScript.h"
#include "Hilos/TareasScript.h"

#if defined(FUNSHI_JAVA)
#include "Backends/BackendJava.h"
#include "Backends/BackendKotlin.h"
#endif

namespace {
// Instancias unicas de backend. El registro es estatico para que el motor y la
// GUI compartan el mismo ciclo de compilacion/carga (cache de artefactos).
std::map<std::string, std::unique_ptr<BackendScript>>& backendRegistro() {
    static std::map<std::string, std::unique_ptr<BackendScript>> registro;
    if (registro.empty()) {
        registro.insert({"cpp", std::make_unique<BackendCpp>()});
        registro.insert({"rust", std::make_unique<BackendRust>()});
#if defined(FUNSHI_JAVA)
        registro.insert({"java", std::make_unique<BackendJava>()});
        registro.insert({"kotlin", std::make_unique<BackendKotlin>()});
#endif
    }
    return registro;
}

std::string mtimeDe(const std::string& ruta) {
    std::error_code ec;
    auto t = std::filesystem::last_write_time(ruta, ec);
    if (ec) return "";
    return std::to_string(static_cast<long long>(t.time_since_epoch().count()));
}
} // namespace

const char* ScriptRuntime::lenguajeDeFuente(const std::string& fuente) {
    if (fuente.size() >= 4 &&
        fuente.compare(fuente.size() - 4, 4, ".cpp") == 0)
        return "cpp";
    if (fuente.size() >= 5 &&
        fuente.compare(fuente.size() - 5, 5, ".java") == 0)
        return "java";
    if (fuente.size() >= 3 &&
        fuente.compare(fuente.size() - 3, 3, ".rs") == 0)
        return "rust";
    if (fuente.size() >= 3 &&
        fuente.compare(fuente.size() - 3, 3, ".kt") == 0)
        return "kotlin";
    return "";
}

BackendScript* ScriptRuntime::backendPara(const std::string& lenguaje) {
    auto& registro = backendRegistro();
    auto it = registro.find(lenguaje);
    return it != registro.end() ? it->second.get() : nullptr;
}

bool ScriptRuntime::compilarYCargar(const std::string& fuente,
                                    const std::string& nombreClase,
                                    ComportamientoCargado& salida,
                                    std::string& error) {
    return compilarYCargar(fuente, nombreClase, salida, error,
                           OpcionesCompilacionScript{}, nullptr);
}

bool ScriptRuntime::compilarYCargar(const std::string& fuente,
                                    const std::string& nombreClase,
                                    ComportamientoCargado& salida,
                                    std::string& error,
                                    const OpcionesCompilacionScript& opciones,
                                    std::string* warningsOut) {
    if (warningsOut) warningsOut->clear();
    const char* lenguaje = lenguajeDeFuente(fuente);
    if (!*lenguaje) {
        error = "El fuente del script debe ser .cpp, .java, .rs o .kt:\n" + fuente;
        return false;
    }
    BackendScript* backend = backendPara(lenguaje);
    if (!backend) {
        error = "No hay backend para '" + std::string(lenguaje) + "'.";
        if (std::string(lenguaje) == "java" || std::string(lenguaje) == "kotlin") {
            error += " El motor fue compilado sin soporte JVM (falta el "
                     "JDK en el build).";
        } else {
            error += " ¿El motor fue compilado con soporte para ese lenguaje?";
        }
        return false;
    }
    return backend->compilarYCargarConOpciones(fuente, nombreClase, salida,
                                               error, opciones, warningsOut);
}

bool ScriptRuntime::tieneArtefactoVigente(const std::string& fuente,
                                          const std::string& nombreClase) {
    const char* lenguaje = lenguajeDeFuente(fuente);
    if (!*lenguaje) return false;
    const BackendScript* backend = backendPara(lenguaje);
    return backend && backend->tieneArtefactoVigente(fuente, nombreClase);
}

namespace {

std::vector<std::function<void(const void*)>>& funcionesAlSoltar() {
    static std::vector<std::function<void(const void*)>> funciones;
    return funciones;
}

// Cancela las tareas del script y suelta lo que dejo registrado.
void soltarScript(TareasScript& tareas, const void* instancia) {
    if (instancia) tareas.detenerDe(instancia);
    else tareas.detenerTodo();
    for (const auto& f : funcionesAlSoltar()) f(instancia);
}

}  // namespace

void ScriptRuntime::alSoltarScript(std::function<void(const void*)> funcion) {
    if (funcion) funcionesAlSoltar().push_back(std::move(funcion));
}

TareasScript& ScriptRuntime::tareas() {
    static TareasScript instancia;
    return instancia;
}

void ScriptRuntime::descargar(ComportamientoCargado& c) {
    // Antes de descargar el codigo: nada del script puede seguir corriendo
    // ni quedar una funcion suya por destruir.
    if (c.instancia) soltarScript(tareas(), c.instancia);
    if (BackendScript* backend = backendPara(c.lenguaje))
        backend->descargar(c);
    else
        c = ComportamientoCargado{};
}

void ScriptRuntime::descargar(ComportamientoCargado& c, GameObject* owner) {
    // Antes de descargar el codigo: nada del script puede seguir corriendo
    // ni quedar una funcion suya por destruir.
    if (c.instancia) soltarScript(tareas(), c.instancia);
    if (BackendScript* backend = backendPara(c.lenguaje))
        backend->descargar(c, owner);
    else
        c = ComportamientoCargado{};
}

void ScriptRuntime::llamarInicio(ComportamientoCargado& c, GameObject* owner) {
    TareasScript::DuenoEnCurso dueno(c.instancia);
    if (BackendScript* backend = backendPara(c.lenguaje))
        backend->llamarInicio(c, owner);
}

void ScriptRuntime::llamarActivar(ComportamientoCargado& c, GameObject* owner) {
    TareasScript::DuenoEnCurso dueno(c.instancia);
    if (BackendScript* backend = backendPara(c.lenguaje))
        backend->llamarActivar(c, owner);
}

void ScriptRuntime::llamarDesactivar(ComportamientoCargado& c, GameObject* owner) {
    TareasScript::DuenoEnCurso dueno(c.instancia);
    if (BackendScript* backend = backendPara(c.lenguaje))
        backend->llamarDesactivar(c, owner);
}

void ScriptRuntime::llamarActualizar(ComportamientoCargado& c, GameObject* owner,
                                     float deltaTime) {
    TareasScript::DuenoEnCurso dueno(c.instancia);
    if (BackendScript* backend = backendPara(c.lenguaje))
        backend->llamarActualizar(c, owner, deltaTime);
}

void ScriptRuntime::llamarDetener(ComportamientoCargado& c, GameObject* owner) {
    TareasScript::DuenoEnCurso dueno(c.instancia);
    if (BackendScript* backend = backendPara(c.lenguaje))
        backend->llamarDetener(c, owner);
    // Lo que el script dejo pendiente no corre despues de onStop.
    soltarScript(tareas(), c.instancia);
}

void ScriptRuntime::llamarContacto(ComportamientoCargado& c,
                                   GameObject* owner, Collider* propio,
                                   Collider* otro, TipoContacto tipo) {
    TareasScript::DuenoEnCurso dueno(c.instancia);
    if (BackendScript* backend = backendPara(c.lenguaje))
        backend->llamarContacto(c, owner, propio, otro, tipo);
}

void ScriptRuntime::inyectar(
    ComportamientoCargado& c,
    const std::vector<ReflejoScripts::ValorCampo>& valores) {
    if (BackendScript* backend = backendPara(c.lenguaje))
        backend->inyectar(c, valores);
}

std::vector<ReflejoScripts::ValorCampo> ScriptRuntime::extraer(
    ComportamientoCargado& c) {
    if (BackendScript* backend = backendPara(c.lenguaje))
        return backend->extraer(c);
    return {};
}

namespace {
std::atomic<bool> g_hotReloadHabilitado{true};
}

void ScriptRuntime::setHotReloadHabilitado(bool habilitado) noexcept {
    g_hotReloadHabilitado.store(habilitado, std::memory_order_release);
}

bool ScriptRuntime::hotReloadHabilitado() noexcept {
    return g_hotReloadHabilitado.load(std::memory_order_acquire);
}

bool ScriptRuntime::cambioElFuente(const ComportamientoCargado& c) {
#if defined(__ANDROID__)
    // En Android los scripts van precompilados como .so dentro del APK; no hay
    // recompilacion en caliente desde archivos fuente en disco.
    (void)c;
    return false;
#else
    if (!g_hotReloadHabilitado.load(std::memory_order_acquire)) return false;
    if (!c.cargado || c.precompilado || c.fuente.empty()) return false;
    return mtimeDe(c.fuente) != c.mtimeFuente;
#endif
}

ScriptRuntime::EstadoHerramientas ScriptRuntime::estadoHerramientas() {
    EstadoHerramientas e;
    auto& registro = backendRegistro();
    if (auto it = registro.find("cpp"); it != registro.end())
        e.compiladorCpp = BackendCpp::compiladorRuta();
    e.soporteRust = true;
    e.rustc = BackendRust::rustcRuta();
    e.cargo = BackendRust::cargoRuta();
    e.rustcDisponible = BackendRust::disponible();
#if defined(FUNSHI_JAVA)
    e.soporteJava = true;
    if (auto it = registro.find("java"); it != registro.end()) {
        e.javac = BackendJava::javacRuta();
        e.javacDisponible = !e.javac.empty();
        e.libjvm = BackendJava::libjvmRuta();
        e.jvmArrancada = BackendJava::jvmArrancada();
    }
    e.soporteKotlin = true;
    e.kotlinc = BackendKotlin::kotlincRuta();
    e.kotlinStdlib = BackendKotlin::kotlinStdlibRuta();
    e.kotlincDisponible = BackendKotlin::disponible();
#endif
    e.cache = BackendCpp::cacheDir();
    return e;
}

void ScriptRuntime::apagarScripts() {
    // Las tareas que queden se liberan antes de apagar los backends (las de
    // Java sueltan referencias del JVM al liberarse).
    soltarScript(tareas(), nullptr);
#if defined(FUNSHI_JAVA)
    if (BackendJava::jvmArrancada()) BackendJava::apagarJvm();
#endif
}