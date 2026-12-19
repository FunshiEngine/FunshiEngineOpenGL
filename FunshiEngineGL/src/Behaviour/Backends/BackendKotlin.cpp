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
#include "BackendKotlin.h"

#include <atomic>
#include <cstdint>

#include "BackendJavaDetalle.h"
#include "../ManifiestoScriptsPrecompilados.h"
#include "ResolucionKotlin.h"
#include "SdkKotlinEmbebido.h"

namespace {

std::string leerTextoArchivo(const std::string& ruta) {
    std::ifstream f(ruta);
    return std::string((std::istreambuf_iterator<char>(f)),
                       std::istreambuf_iterator<char>());
}

void escribirArchivoSiCambia(const std::string& ruta,
                             const std::string& contenido) {
    std::error_code ec;
    if (fs::exists(ruta, ec) && leerTextoArchivo(ruta) == contenido) return;
    fs::create_directories(fs::path(ruta).parent_path(), ec);
    std::ofstream f(ruta, std::ios::out | std::ios::trunc);
    f << contenido;
}

std::string mtimeArchivo(const std::string& ruta) {
    std::error_code ec;
    const auto t = fs::last_write_time(ruta, ec);
    if (ec) return {};
    return std::to_string(t.time_since_epoch().count());
}

}  // namespace

const char* BackendKotlin::lenguaje() const { return "kotlin"; }

std::string BackendKotlin::kotlincRuta() {
    return ResolucionKotlin::detectar(ProjectPaths::directorioEjecutable()).kotlinc;
}

std::string BackendKotlin::kotlinStdlibRuta() {
    return ResolucionKotlin::detectar(ProjectPaths::directorioEjecutable()).stdlibJar;
}

bool BackendKotlin::disponible() {
    const std::string k = kotlincRuta();
    return ResolucionKotlin::compiladorEjecutable(k);
}

bool BackendKotlin::asegurarSdkKotlinCompilado(std::string& clasesDirOut,
                                               std::string& error) {
    std::string clasesDir;
    std::string sdkDir;
    if (!asegurarSdkJavaCompilado(clasesDir, sdkDir, error)) return false;

    const std::string sdkKt = (fs::path(sdkDir) / "FunshiSdk.kt").string();
    escribirArchivoSiCambia(sdkKt, SdkKotlinEmbebido::kCodigoSdk);

    std::error_code ec;
    const fs::path marker = fs::path(clasesDir) / "ScriptFunshi.class";
    const fs::path markerUi = fs::path(clasesDir) / "InterfazKotlin.class";
    bool necesitaCompilar = !fs::exists(marker, ec) || !fs::exists(markerUi, ec);
    if (!necesitaCompilar) {
        const auto tClass = fs::last_write_time(marker, ec);
        std::error_code ecSrc;
        const auto tSrc = fs::last_write_time(sdkKt, ecSrc);
        if (ec || ecSrc || tClass < tSrc) necesitaCompilar = true;
    }

    if (necesitaCompilar) {
        const std::string kotlinc = kotlincRuta();
        if (!ResolucionKotlin::compiladorEjecutable(kotlinc)) {
            error = "No se encontro kotlinc para compilar el SDK Kotlin. "
                    "Instala Kotlin o define FUNSHI_KOTLINC / KOTLIN_HOME.";
            return false;
        }
        const std::string logPath =
            (fs::path(clasesDir).parent_path() / "kotlinc_sdk.log").string();
        const std::vector<std::string> argv = {
            kotlinc, "-cp", clasesDir, "-d", clasesDir, sdkKt};
        if (Proceso::ejecutar(argv, logPath) != 0) {
            error = "Error al compilar el SDK Kotlin:\n" +
                    leerTextoArchivo(logPath);
            return false;
        }
    }

    clasesDirOut = clasesDir;
    return true;
}

bool BackendKotlin::compilarYCargar(const std::string& fuente,
                                    const std::string& nombreClase,
                                    ComportamientoCargado& salida,
                                    std::string& error) {
    std::error_code ec;
    {
        std::string dirPrecomp;
        std::string errManifiesto;
        const std::string dirBase =
            ManifiestoScriptsPrecompilados::directorioBaseRuntime();
        if (ManifiestoScriptsPrecompilados::buscarArtefacto(
                dirBase, fuente, nombreClase, "kotlin",
                MotorScript::versionRuntimeScript, dirPrecomp, errManifiesto)) {
            const fs::path clasePath =
                fs::path(dirPrecomp) / (nombreClase + ".class");
            if (fs::is_regular_file(clasePath, ec) && !ec) {
                if (!cargarClaseJvmEnComportamiento(dirPrecomp, nombreClase,
                                                    fuente, "precompilado",
                                                    "kotlin", true, salida,
                                                    error))
                    return false;
                salida.precompilado = true;
                return true;
            }
        } else if (!errManifiesto.empty()) {
            error = errManifiesto;
            return false;
        }
    }

    if (!fs::exists(fuente, ec)) {
        error = "El fuente Kotlin no existe:\n" + fuente;
        return false;
    }

    std::string clasesDir;
    if (!asegurarSdkKotlinCompilado(clasesDir, error)) return false;

    const std::string claseCompilada =
        (fs::path(clasesDir) / (nombreClase + ".class")).string();
    const std::string mtimeFuente = mtimeArchivo(fuente);

    auto claseVigente = [&]() {
        std::error_code ecClase;
        const auto tClase = fs::last_write_time(claseCompilada, ecClase);
        if (ecClase) return false;
        std::error_code ecFuente;
        const auto tFuente = fs::last_write_time(fuente, ecFuente);
        if (ecFuente) return false;
        return tClase >= tFuente;
    };

    if (!claseVigente()) {
        const std::string kotlinc = kotlincRuta();
        if (!ResolucionKotlin::compiladorEjecutable(kotlinc)) {
            error = "No se encontro kotlinc para compilar el script Kotlin:\n" +
                    fuente +
                    "\nInstala Kotlin o define FUNSHI_KOTLINC / KOTLIN_HOME.";
            return false;
        }
        static std::atomic<std::uint64_t> contadorLogKotlin{1};
        const std::string logPath =
            (fs::path(clasesDir).parent_path() /
             ("kotlinc_" +
              std::to_string(contadorLogKotlin.fetch_add(1, std::memory_order_relaxed)) +
              ".log"))
                .string();
        const std::vector<std::string> argv = {
            kotlinc, "-cp", clasesDir, "-d", clasesDir, fuente};
        if (Proceso::ejecutar(argv, logPath) != 0) {
            error = "Error al compilar el script Kotlin:\n" +
                    leerTextoArchivo(logPath);
            return false;
        }
    }

    return cargarClaseJvmEnComportamiento(clasesDir, nombreClase, fuente,
                                          mtimeFuente, "kotlin", true, salida,
                                          error);
}

void BackendKotlin::descargar(ComportamientoCargado& comportamiento) {
    java_.descargar(comportamiento);
}

void BackendKotlin::descargar(ComportamientoCargado& comportamiento,
                              GameObject* owner) {
    java_.descargar(comportamiento, owner);
}

void BackendKotlin::llamarInicio(ComportamientoCargado& comportamiento,
                                 GameObject* owner) {
    java_.llamarInicio(comportamiento, owner);
}

void BackendKotlin::llamarActivar(ComportamientoCargado& comportamiento,
                                  GameObject* owner) {
    java_.llamarActivar(comportamiento, owner);
}

void BackendKotlin::llamarDesactivar(ComportamientoCargado& comportamiento,
                                     GameObject* owner) {
    java_.llamarDesactivar(comportamiento, owner);
}

void BackendKotlin::llamarActualizar(ComportamientoCargado& comportamiento,
                                     GameObject* owner, float deltaTime) {
    java_.llamarActualizar(comportamiento, owner, deltaTime);
}

void BackendKotlin::llamarDetener(ComportamientoCargado& comportamiento,
                                  GameObject* owner) {
    java_.llamarDetener(comportamiento, owner);
}

void BackendKotlin::llamarContacto(ComportamientoCargado& comportamiento,
                                   GameObject* owner, Collider* propio,
                                   Collider* otro, TipoContacto tipo) {
    java_.llamarContacto(comportamiento, owner, propio, otro, tipo);
}

void BackendKotlin::inyectar(
    ComportamientoCargado& comportamiento,
    const std::vector<ReflejoScripts::ValorCampo>& valores) {
    java_.inyectar(comportamiento, valores);
}

std::vector<ReflejoScripts::ValorCampo> BackendKotlin::extraer(
    ComportamientoCargado& comportamiento) {
    return java_.extraer(comportamiento);
}
