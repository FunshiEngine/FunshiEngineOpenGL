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

// Carga dinamica multiplataforma compartida con el subsistema de mods.
// Se extrae a Mods/CargaDinamica.h para reutilizarla en la carga de .dll/.so de mods.
#include "../../Mods/Carga/CargaDinamica.h"

#include "BackendCpp.h"
#include "CacheArtefactosCpp.h"
#include "ComandoCompilacionCpp.h"
#include "RutaCabecerasScript.h"
#include "../ManifiestoScriptsPrecompilados.h"
#include "../../Configuracion/ProjectPaths.h"
#include "../../FileManager/Procesos/Proceso.h"

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include "../ScriptGameObject.h"
#include "../IScriptBehaviour.h"
#include "../../Diagnosticos/RegistroDiagnosticos.h"
#include <exception>

#ifndef FUNSHI_CXX_COMPILER
#define FUNSHI_CXX_COMPILER "g++"
#endif
#ifndef FUNSHI_SRC_DIR
#define FUNSHI_SRC_DIR ""
#endif

namespace {
const char* nombreFabrica() { return FUNSHI_SYM_CREAR; }

void registrarFalloCallback(ComportamientoCargado& comportamiento,
                            const char* callback,
                            const std::string& detalle) noexcept {
    if (comportamiento.falloRuntime) return;
    comportamiento.falloRuntime = true;
    comportamiento.callbackFallido = callback;
    comportamiento.errorRuntime = detalle;
    try {
        EventoDiagnostico evento;
        evento.nivel = NivelDiagnostico::Error;
        evento.modulo = "Scripts";
        evento.tipoExcepcion = "SCRIPT_CALLBACK_FAILED";
        evento.mensaje = "El callback '" + comportamiento.callbackFallido +
                         "' fallo en '" + comportamiento.fuente + "': " + detalle;
        RegistroDiagnosticos::global().registrar(std::move(evento));
    } catch (...) {
    }
}

template <typename Funcion>
void invocarCallback(ComportamientoCargado& comportamiento,
                     const char* callback, Funcion&& funcion) noexcept {
    if (!comportamiento.valido() || comportamiento.falloRuntime) return;
    try {
        funcion();
    } catch (const std::exception& excepcion) {
        registrarFalloCallback(comportamiento, callback, excepcion.what());
    } catch (...) {
        registrarFalloCallback(comportamiento, callback,
                               "excepcion C++ no estandar");
    }
}

// Ruta del compilador a invocar, en este orden:
//   1. FUNSHI_CXX del entorno: override explicito del usuario, gana siempre.
//   2. La horneada por CMake, SOLO si existe en disco. Sin esta comprobacion el
//      paquete publicado invoca el compilador del runner que lo compilo
//      (C:\Program Files\Microsoft Visual Studio\...\cl.exe), una ruta que en
//      el equipo del usuario no existe: el fallo era un "no se encuentra" con
//      una ruta de otra maquina, sin pista de cual era el problema.
//   3. "cl" a secas si esta el toolset de MSVC en la maquina. Con el entorno de
//      vcvars en el PATH (ver mas abajo) el nombre sin ruta basta, y asi el
//      motor no queda atado a la version instalada.
//   4. "g++" como nombre standard: lo resuelve el PATH, que es lo unico que se
//      puede afirmar sin conocer la maquina.
// El valor puede quedar con comillas externas en algunos generadores
// (Ninja/MinGW): se normalizan aca y el comando las repone explicitamente,
// porque una ruta sin comillas se parte en el primer espacio (cmd.exe intenta
// ejecutar "C:/Program" y no lo reconoce).
std::string compilador() {
    const char* env = std::getenv("FUNSHI_CXX");
    const std::string overrideEntorno = (env && *env) ? env : std::string();
    if (!overrideEntorno.empty()) {
        std::error_code ec;
        if (!std::filesystem::exists(overrideEntorno, ec))
            std::cerr << "[scripts] FUNSHI_CXX apunta a '" << overrideEntorno
                      << "', que no existe en este equipo; se usara tal cual "
                         "y la compilacion fallara\n";
    }
    return CompilacionCpp::elegirCompilador(
        overrideEntorno, FUNSHI_CXX_COMPILER,
        !CompilacionCpp::vcvars64EnRaices(
             CompilacionCpp::raicesVisualStudio()).empty());
}

// Directorio con las cabeceras del motor para que el script pueda incluir
// ScriptGameObject.h. Prioridad: variable de entorno FUNSHI_SRC_DIR; si no, el
// valor horneado en el build. El valor puede ser absoluto (checkout de
// desarrollo o tests) o un nombre relativo a la carpeta del ejecutable (paquete
// instalado, donde vale "include"). Vacio si no hay cabeceras utilizables, para
// que el backend avise en vez de pasar un -I a una ruta inexistente.
std::string directorioSrcMotor() {
    const char* env = std::getenv("FUNSHI_SRC_DIR");
    const std::string configurado = (env && *env) ? env : FUNSHI_SRC_DIR;
    const auto existe = [](const std::string& ruta) {
        std::error_code ec;
        return std::filesystem::exists(ruta, ec);
    };
    return RutaCabecerasScript::resolver(
        configurado, ProjectPaths::directorioEjecutable(), existe);
}

std::string directorioCache() {
    std::error_code ec;
    std::filesystem::path base;
#if defined(_WIN32)
    const char* tmp = std::getenv("TEMP");
    if (tmp && *tmp) base = tmp;
    else base = ".";
#else
    const char* tmp = std::getenv("TMPDIR");
    if (tmp && *tmp) base = tmp;
    else base = "/tmp";
#endif
    return (base / "funshi_scripts").string();
}

std::string mtimeDe(const std::string& ruta) {
    std::error_code ec;
    auto t = std::filesystem::last_write_time(ruta, ec);
    if (ec) return "";
    return std::to_string(static_cast<long long>(t.time_since_epoch().count()));
}

// El artefacto esta vigente si existe y no es mas viejo que su fuente. La
// clave del artefacto es por fuente (con compilador y flags), asi que dos
// componentes de la escena que apuntan al mismo .cpp comparten la salida:
// decidir la recompilacion por la frescura del ARCHIVO, y no por el mtime
// que guarda cada componente (vacio en uno recien cargado), evita volver a
// enlazar una salida que otro componente del mismo proceso ya dejo cargada.
// En Windows una imagen cargada bloquea su archivo y el enlazador no puede
// reescribirlo (permiso denegado); con el artefacto al dia, el segundo
// componente solo lo vuelve a abrir (la biblioteca se referencia, no se
// duplica).
bool artefactoDisponible(const std::string& artefactoPath) {
    std::error_code ec;
    return std::filesystem::is_regular_file(artefactoPath, ec) && !ec &&
           std::filesystem::file_size(artefactoPath, ec) > 0 && !ec;
}
} // namespace

const char* BackendCpp::lenguaje() const { return "cpp"; }

std::string BackendCpp::compiladorRuta() {
    return compilador();
}

std::string BackendCpp::cacheDir() { return directorioCache(); }

std::string BackendCpp::hashBaseArtefacto(const std::string& fuente) {
    std::error_code ec;
    const auto canon = std::filesystem::weakly_canonical(fuente, ec);
    const std::string rutaBase = ec ? fuente : canon.string();
    const std::string clave =
        rutaBase + "|" + compilador() + "|" +
        CompilacionCpp::flagsCompilador(std::string()) + "|runtime=" +
        std::to_string(MotorScript::versionRuntimeScript);
    return CacheArtefactosCpp::hex64(CacheArtefactosCpp::fnv1a64Texto(clave));
}

std::string BackendCpp::artefacto(const std::string& fuente,
                                  const std::string& hashBase) {
    std::vector<std::string> dirsInclude;
    const std::string dirSrc = directorioSrcMotor();
    if (!dirSrc.empty()) dirsInclude.push_back(dirSrc);
    // Dentro de una carga de scripts (CompiladorScriptsEscena) la huella de
    // cada fuente se calcula una vez y la comparten la consulta de cache y la
    // compilacion de todas sus instancias.
    const std::string version =
        CacheArtefactosCpp::huellaVersionFuenteMemo(fuente, dirsInclude);
    return (std::filesystem::path(directorioCache()) /
            ("script_" + hashBase + "_" + version + "." + FUNSHI_ARTEFACTO_EXT))
        .string();
}

bool BackendCpp::tieneArtefactoVigente(const std::string& fuente,
                                       const std::string& nombreClase) const {
#if defined(__ANDROID__)
    (void)fuente;
    (void)nombreClase;
    return true;
#else
    if (fuente.empty()) return false;
    {
        std::string rutaPrecomp;
        std::string errManifiesto;
        const std::string dirBase =
            ManifiestoScriptsPrecompilados::directorioBaseRuntime();
        if (ManifiestoScriptsPrecompilados::buscarArtefacto(
                dirBase, fuente, nombreClase, "cpp",
                MotorScript::versionRuntimeScript, rutaPrecomp,
                errManifiesto)) {
            return true;
        }
    }
    std::error_code ec;
    if (!std::filesystem::exists(fuente, ec)) return false;
    const std::string hashBase = hashBaseArtefacto(fuente);
    const std::string artefactoPath = artefacto(fuente, hashBase);
    return artefactoDisponible(artefactoPath);
#endif
}

bool BackendCpp::compilarYCargar(const std::string& fuente,
                                 const std::string& nombreClase,
                                 ComportamientoCargado& salida,
                                 std::string& error) {
    return compilarYCargarConOpciones(fuente, nombreClase, salida, error,
                                      OpcionesCompilacionScript{}, nullptr);
}

bool BackendCpp::compilarYCargarConOpciones(
    const std::string& fuente, const std::string& nombreClase,
    ComportamientoCargado& salida, std::string& error,
    const OpcionesCompilacionScript& opciones, std::string* warningsOut) {
    if (warningsOut) warningsOut->clear();
    std::string artefactoPath;
    std::string hashBase;
    std::string mtime;
    bool esPrecompilado = false;
#if defined(__ANDROID__)
    // En Android los scripts C++ del proyecto se compilan con NDK al empaquetar
    // el APK como libfunshi_script_<stem>.so dentro de nativeLibraryDir.
    const std::string stem = std::filesystem::path(fuente).stem().string();
    artefactoPath = "libfunshi_script_" + stem + ".so";
    mtime = "android";
    esPrecompilado = true;
    (void)nombreClase;
#else
    {
        std::string rutaPrecomp;
        std::string errManifiesto;
        const std::string dirBase =
            ManifiestoScriptsPrecompilados::directorioBaseRuntime();
        if (ManifiestoScriptsPrecompilados::buscarArtefacto(
                dirBase, fuente, nombreClase, "cpp",
                MotorScript::versionRuntimeScript, rutaPrecomp,
                errManifiesto)) {
            artefactoPath = std::move(rutaPrecomp);
            mtime = "precompilado";
            esPrecompilado = true;
            if (opciones.reusadoCacheOut) *opciones.reusadoCacheOut = true;
        } else if (!errManifiesto.empty()) {
            error = errManifiesto;
            return false;
        }
    }

    if (!esPrecompilado) {
        std::error_code ec;
        if (!std::filesystem::exists(fuente, ec)) {
            error = "El fuente del script no existe:\n" + fuente;
            return false;
        }

        const std::string dirCache = directorioCache();
        try {
            std::filesystem::create_directories(dirCache, ec);
        } catch (...) {
        }

        hashBase = hashBaseArtefacto(fuente);
        artefactoPath = artefacto(fuente, hashBase);
        mtime = mtimeDe(fuente);

        // Lock single-flight por ruta de artefacto: dos hilos que solicitan la
        // misma version de un .cpp se serializan sin frenar scripts distintos.
        auto mtxArtefacto = CacheArtefactosCpp::lockCompilacion(artefactoPath);
        std::lock_guard<std::mutex> lockComp(*mtxArtefacto);

        const std::string strictOkPath = artefactoPath + ".strict_ok";
        const std::string warnCachePath = artefactoPath + ".warnings";
        const bool tieneArtefacto = artefactoDisponible(artefactoPath);
        const bool strictCacheado =
            tieneArtefacto && std::filesystem::is_regular_file(strictOkPath, ec);
        const bool warnCacheado =
            tieneArtefacto && std::filesystem::is_regular_file(warnCachePath, ec);
        const bool cacheSatisfactorio =
            !opciones.forzar && tieneArtefacto &&
            (!opciones.estricto || strictCacheado) &&
            (!opciones.capturarWarnings || warnCacheado || strictCacheado);
        if (opciones.reusadoCacheOut) *opciones.reusadoCacheOut = cacheSatisfactorio;

        if (cacheSatisfactorio && warningsOut && warnCacheado) {
            std::ifstream wIn(warnCachePath);
            if (wIn.is_open()) {
                warningsOut->assign((std::istreambuf_iterator<char>(wIn)),
                                    std::istreambuf_iterator<char>());
            }
        }

        if (!cacheSatisfactorio) {
            const std::uint64_t idTmp = CacheArtefactosCpp::siguienteIdTemporal();
            const std::filesystem::path dirTmp =
                std::filesystem::path(dirCache) /
                ("tmp_" + std::to_string(idTmp));
            const std::string logPath = (dirTmp / "compilar.log").string();
            const std::filesystem::path artefactoTmp =
                dirTmp / ("modulo." + std::string(FUNSHI_ARTEFACTO_EXT));
            std::filesystem::create_directories(dirTmp, ec);

            CompilacionCpp::DatosComando datos;
            datos.compilador = compilador();
            datos.nombreClase = nombreClase;
            datos.fuente = fuente;
            datos.dirSrc = directorioSrcMotor();
            if (datos.dirSrc.empty()) {
                std::filesystem::remove_all(dirTmp, ec);
                error =
                    "No se encontraron las cabeceras del motor para compilar el "
                    "script C++ (se esperaba la carpeta 'include' junto al "
                    "ejecutable, o la ruta de la variable FUNSHI_SRC_DIR).";
                return false;
            }
            datos.dirObjetos = dirTmp.string();
            datos.artefacto = artefactoTmp.string();
            datos.habilitarWarnings =
                opciones.capturarWarnings || opciones.estricto;
            datos.warningsComoErrores = opciones.estricto;
            const std::vector<std::string> argv =
                CompilacionCpp::argumentosCompilacion(datos);

            int rc = -1;
            std::string vcvars = CompilacionCpp::vcvars64Ruta(datos.compilador);
            if (vcvars.empty())
                vcvars = CompilacionCpp::vcvars64EnRaices(
                    CompilacionCpp::raicesVisualStudio());
#if defined(_WIN32)
            if (!vcvars.empty()) {
                const std::wstring bloque =
                    CompilacionCpp::entornoVcvars(vcvars);
                if (!bloque.empty())
                    rc = Proceso::ejecutarConBloque(argv, bloque, logPath);
                else {
                    std::cerr << "[scripts] entorno de vcvars no disponible; se "
                                 "compila con el entorno heredado\n";
                    rc = Proceso::ejecutar(argv, logPath);
                }
            } else
#endif
            {
                (void)vcvars;
                rc = Proceso::ejecutar(argv, logPath);
            }
            if (rc != 0) {
                std::ifstream log(logPath);
                std::string contenido((std::istreambuf_iterator<char>(log)),
                                      std::istreambuf_iterator<char>());
                std::filesystem::remove_all(dirTmp, ec);
                error = "Error al compilar el script C++:\n" + contenido;
                return false;
            }
            std::string contenidoWarnings;
            if (opciones.capturarWarnings || opciones.estricto || warningsOut) {
                std::ifstream log(logPath);
                contenidoWarnings.assign((std::istreambuf_iterator<char>(log)),
                                         std::istreambuf_iterator<char>());
                if (warningsOut && !contenidoWarnings.empty()) {
                    *warningsOut = contenidoWarnings;
                }
            }
            ec.clear();
            std::filesystem::rename(artefactoTmp, artefactoPath, ec);
            if (ec) {
                ec.clear();
                std::filesystem::copy_file(
                    artefactoTmp, artefactoPath,
                    std::filesystem::copy_options::overwrite_existing, ec);
            }
            std::error_code ecClean;
            std::filesystem::remove_all(dirTmp, ecClean);
            if (!artefactoDisponible(artefactoPath)) {
                error = "No se pudo publicar el artefacto compilado:\n" + artefactoPath;
                return false;
            }
            if (opciones.capturarWarnings || opciones.estricto) {
                std::ofstream wOut(warnCachePath, std::ios::binary | std::ios::trunc);
                if (wOut.is_open()) wOut << contenidoWarnings;
            }
            if (opciones.estricto) {
                std::ofstream sOut(strictOkPath, std::ios::binary | std::ios::trunc);
                if (sOut.is_open()) sOut << "ok\n";
            }
        }
    }
#endif  // __ANDROID__

    using Fabrica =
        IScriptBehaviour* (*)(const MotorScript::ApiScriptGameObject*);
    struct ModuloPrecompilado {
        void* manejador = nullptr;
        Fabrica fabrica = nullptr;
    };
    static std::mutex mtxModulosPrecompilados;
    static std::mutex mtxCargaDinamica;
    static std::unordered_map<std::string, ModuloPrecompilado> modulosPrecompilados;

    void* manejador = nullptr;
    Fabrica fabrica = nullptr;
    if (esPrecompilado) {
        std::lock_guard<std::mutex> lock(mtxModulosPrecompilados);
        auto it = modulosPrecompilados.find(artefactoPath);
        if (it != modulosPrecompilados.end()) {
            manejador = it->second.manejador;
            fabrica = it->second.fabrica;
        }
    }

    if (!manejador) {
        std::lock_guard<std::mutex> lockDl(mtxCargaDinamica);
        manejador = FUNSHI_DLOPEN(artefactoPath);
        if (!manejador) {
            std::string detalle;
#if !defined(_WIN32)
            const char* d = dlerror();
            if (d) detalle = d;
#endif
            error = "No se pudo cargar el artefacto del script:\n" + artefactoPath;
            if (!detalle.empty()) error += "\n" + detalle;
            return false;
        }

        fabrica =
            reinterpret_cast<Fabrica>(FUNSHI_DLSYM(manejador, nombreFabrica()));
        if (!fabrica) {
            error = "El .so no exporta 'FUNSHI_CREAR_COMPORTAMIENTO'. ¿El fuente "
                    "deriva de IScriptBehaviour y usa el template del motor?";
            FUNSHI_DLOPENCERRAR(manejador);
            return false;
        }
        if (esPrecompilado) {
            std::lock_guard<std::mutex> lock(mtxModulosPrecompilados);
            modulosPrecompilados[artefactoPath] = ModuloPrecompilado{manejador, fabrica};
        }
    }

    IScriptBehaviour* instancia = fabrica(MotorScript::tablaApi());
    if (!instancia) {
        error = "La fabrica devolvio un comportamiento nulo.";
        if (!esPrecompilado) FUNSHI_DLOPENCERRAR(manejador);
        return false;
    }

    // La fábrica recibe la tabla pero el template no la guarda: el motor la
    // inyecta acá para que `this->api` quede siempre disponible en el script.
    instancia->conectarApi(MotorScript::tablaApi());
    // Lo mismo con los servicios de escena (audio, escenas, red, tareas):
    // sin esto `this->servicios` quedaba nulo en los scripts C++.
    instancia->servicios = MotorScript::tablaServicios();

    salida.fuente = fuente;
    salida.lenguaje = "cpp";
    salida.artefacto = artefactoPath;
    salida.manejador = manejador;
    salida.instancia = instancia;
    salida.campos = instancia->camposReflejados();
    salida.mtimeFuente = mtime;
    salida.cargado = true;
    salida.precompilado = esPrecompilado;
    if (!esPrecompilado) {
        CacheArtefactosCpp::registrarCarga(hashBase, artefactoPath, directorioCache());
    }
    error.clear();
    return true;
}

void BackendCpp::descargar(ComportamientoCargado& comportamiento) {
    descargar(comportamiento, nullptr);
}

void BackendCpp::descargar(ComportamientoCargado& comportamiento,
                           GameObject* owner) {
    if (!comportamiento.cargado) return;
    if (owner && comportamiento.instancia && !comportamiento.falloRuntime) {
        invocarCallback(comportamiento, "onStop", [&] {
            reinterpret_cast<IScriptBehaviour*>(comportamiento.instancia)
                ->onStop(owner);
        });
    }
    if (comportamiento.instancia) {
        delete reinterpret_cast<IScriptBehaviour*>(comportamiento.instancia);
    }
    void* manejador = comportamiento.manejador;
    const bool eraPrecompilado = comportamiento.precompilado;
    const std::string rutaArtefacto = comportamiento.artefacto;
    // IMPORTANTE: destruir el arbol de campos (std::function con target dentro
    // del .so) ANTES de dlclose; si no, los destructores saltan a codigo
    // descargado y segfaultean.
    comportamiento = ComportamientoCargado{};
    if (!eraPrecompilado) {
        FUNSHI_DLOPENCERRAR(manejador);
        CacheArtefactosCpp::registrarDescarga(rutaArtefacto);
    }
}

void BackendCpp::llamarInicio(ComportamientoCargado& comportamiento,
                              GameObject* owner) {
    invocarCallback(comportamiento, "onStart", [&] {
        reinterpret_cast<IScriptBehaviour*>(comportamiento.instancia)->onStart(owner);
    });
}

void BackendCpp::llamarActivar(ComportamientoCargado& comportamiento,
                               GameObject* owner) {
    invocarCallback(comportamiento, "onEnable", [&] {
        reinterpret_cast<IScriptBehaviour*>(comportamiento.instancia)->onEnable(owner);
    });
}

void BackendCpp::llamarDesactivar(ComportamientoCargado& comportamiento,
                                  GameObject* owner) {
    invocarCallback(comportamiento, "onDisable", [&] {
        reinterpret_cast<IScriptBehaviour*>(comportamiento.instancia)->onDisable(owner);
    });
}

void BackendCpp::llamarActualizar(ComportamientoCargado& comportamiento,
                                  GameObject* owner, float deltaTime) {
    invocarCallback(comportamiento, "onUpdate", [&] {
        reinterpret_cast<IScriptBehaviour*>(comportamiento.instancia)
            ->onUpdate(owner, deltaTime);
    });
}

void BackendCpp::llamarDetener(ComportamientoCargado& comportamiento,
                               GameObject* owner) {
    invocarCallback(comportamiento, "onStop", [&] {
        reinterpret_cast<IScriptBehaviour*>(comportamiento.instancia)->onStop(owner);
    });
}

void BackendCpp::llamarContacto(ComportamientoCargado& comportamiento,
                                GameObject* owner, Collider* propio,
                                Collider* otro, TipoContacto tipo) {
    if (!comportamiento.valido() || comportamiento.falloRuntime) return;
    IScriptBehaviour* script =
        reinterpret_cast<IScriptBehaviour*>(comportamiento.instancia);
    const char* callback = "onCollisionEnter";
    if (tipo == TipoContacto::Persistencia) callback = "onCollisionStay";
    else if (tipo == TipoContacto::Fin) callback = "onCollisionExit";
    invocarCallback(comportamiento, callback, [&] {
        switch (tipo) {
            case TipoContacto::Inicio:
                script->onCollisionEnter(owner, propio, otro);
                break;
            case TipoContacto::Persistencia:
                script->onCollisionStay(owner, propio, otro);
                break;
            case TipoContacto::Fin:
                script->onCollisionExit(owner, propio, otro);
                break;
        }
    });
}
