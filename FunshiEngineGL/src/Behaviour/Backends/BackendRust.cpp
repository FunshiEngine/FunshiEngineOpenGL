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
#include "../../Mods/Carga/CargaDinamica.h"

#include "BackendRust.h"
#include "../ManifiestoScriptsPrecompilados.h"

#include <atomic>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <nlohmann/json.hpp>
#include <sstream>
#include <string>
#include <vector>

#include "../../FileManager/Procesos/Proceso.h"
#include "../ScriptGameObject.h"
#include "ResolucionRust.h"
#include "SdkRustEmbebido.h"

namespace fs = std::filesystem;

namespace {

using FnVersionAbi = int (*)();
using FnCrear = void* (*)(const MotorScript::ApiScriptGameObject*,
                          const MotorScript::ScriptServices*);
using FnDestruir = void (*)(void*);
using FnIniciar = void (*)(void*, void*);
using FnActualizar = void (*)(void*, void*, float);
using FnDetener = void (*)(void*, void*);
using FnContacto = void (*)(void*, void*, void*, void*, int);
using FnCamposJson = const char* (*)(void*);
using FnInyectarJson = void (*)(void*, const char*);

struct DatosRust {
    FnDestruir destruir = nullptr;
    FnIniciar iniciar = nullptr;
    FnIniciar activar = nullptr;
    FnIniciar desactivar = nullptr;
    FnActualizar actualizar = nullptr;
    FnDetener detener = nullptr;
    FnContacto contacto = nullptr;
    FnCamposJson camposJson = nullptr;
    FnInyectarJson inyectarJson = nullptr;
};

std::string leerTexto(const std::string& ruta) {
    std::ifstream f(ruta);
    return std::string((std::istreambuf_iterator<char>(f)),
                       std::istreambuf_iterator<char>());
}

void escribirSiCambia(const std::string& ruta, const std::string& contenido) {
    std::error_code ec;
    if (fs::exists(ruta, ec) && leerTexto(ruta) == contenido) return;
    fs::create_directories(fs::path(ruta).parent_path(), ec);
    std::ofstream f(ruta, std::ios::out | std::ios::trunc);
    f << contenido;
}

std::string mtimeDe(const std::string& ruta) {
    std::error_code ec;
    const auto t = fs::last_write_time(ruta, ec);
    if (ec) return {};
    return std::to_string(static_cast<long long>(t.time_since_epoch().count()));
}

std::string extensionBiblioteca() {
#if defined(_WIN32)
    return ".dll";
#elif defined(__APPLE__)
    return ".dylib";
#else
    return ".so";
#endif
}

std::string sanitizarNombreCrate(const std::string& nombre) {
    std::string out;
    for (char c : nombre) {
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') || c == '_') {
            out.push_back(c);
        } else {
            out.push_back('_');
        }
    }
    if (out.empty() || (out[0] >= '0' && out[0] <= '9')) {
        out = "script_" + out;
    }
    return out;
}

ReflejoScripts::TagTipo tagDesdeTexto(const std::string& tipo) {
    using ReflejoScripts::TagTipo;
    if (tipo == "int") return TagTipo::Entero;
    if (tipo == "float") return TagTipo::Flotante;
    if (tipo == "double") return TagTipo::Doble;
    if (tipo == "bool") return TagTipo::Booleano;
    return TagTipo::Texto;
}

}  // namespace

const char* BackendRust::lenguaje() const { return "rust"; }

std::string BackendRust::rustcRuta() {
    return ResolucionRust::detectar().rustc;
}

std::string BackendRust::cargoRuta() {
    return ResolucionRust::detectar().cargo;
}

std::string BackendRust::cacheDir() {
    fs::path base;
#if defined(_WIN32)
    const char* tmp = std::getenv("TEMP");
    base = (tmp && *tmp) ? fs::path(tmp) : fs::path(".");
#else
    const char* tmp = std::getenv("TMPDIR");
    base = (tmp && *tmp) ? fs::path(tmp) : fs::path("/tmp");
#endif
    return (base / "funshi_scripts" / "rust").string();
}

bool BackendRust::disponible() {
    return ResolucionRust::compiladorEjecutable(rustcRuta());
}

bool BackendRust::compilarYCargar(const std::string& fuente,
                                  const std::string& nombreClase,
                                  ComportamientoCargado& salida,
                                  std::string& error) {
    std::error_code ec;
    fs::path artefacto;
    bool esPrecompilado = false;
    {
        std::string rutaPrecomp;
        std::string errManifiesto;
        const std::string dirBase =
            ManifiestoScriptsPrecompilados::directorioBaseRuntime();
        if (ManifiestoScriptsPrecompilados::buscarArtefacto(
                dirBase, fuente, nombreClase, "rust",
                MotorScript::versionRuntimeScript, rutaPrecomp,
                errManifiesto)) {
            artefacto = fs::path(rutaPrecomp);
            esPrecompilado = true;
        } else if (!errManifiesto.empty()) {
            error = errManifiesto;
            return false;
        }
    }

    if (!esPrecompilado) {
    if (!fs::exists(fuente, ec)) {
        error = "El fuente Rust no existe:\n" + fuente;
        return false;
    }

    const std::string rustc = rustcRuta();
    if (!ResolucionRust::compiladorEjecutable(rustc)) {
        error = "No se encontro rustc para compilar el script Rust:\n" + fuente +
                "\nInstala Rust (rustup) o define FUNSHI_RUSTC.";
        return false;
    }

    const std::string versionDir =
        "runtime_" + std::to_string(MotorScript::versionRuntimeScript);
    const fs::path cache = fs::path(cacheDir()) / versionDir;
    const fs::path sdkRs = cache / "funshi_sdk.rs";
    const fs::path sdkRlib = cache / "libfunshi_sdk.rlib";
    fs::create_directories(cache, ec);
    if (ec) {
        error = "No se pudo crear el cache Rust: " + ec.message();
        return false;
    }

    escribirSiCambia(sdkRs.string(), SdkRustEmbebido::kCodigoSdk);

    // Precompilar libfunshi_sdk.rlib una vez por version de runtime.
    bool compilarSdk = !fs::exists(sdkRlib, ec);
    if (!compilarSdk) {
        const auto tLib = fs::last_write_time(sdkRlib, ec);
        std::error_code ecSrc;
        const auto tSrc = fs::last_write_time(sdkRs, ecSrc);
        if (ec || ecSrc || tLib < tSrc) compilarSdk = true;
    }
    if (compilarSdk) {
        const std::string logSdk = (cache / "rustc_sdk.log").string();
        const std::vector<std::string> argvSdk = {
            rustc,         "--edition",     "2021",
            "--crate-type", "rlib",         "--crate-name",
            "funshi_sdk",  "-O",            "-o",
            sdkRlib.string(), sdkRs.string()};
        if (Proceso::ejecutar(argvSdk, logSdk) != 0) {
            error = "Error al compilar funshi_sdk.rs:\n" + leerTexto(logSdk);
            return false;
        }
    }

    // Cache por hash de (fuente + mtime): evita recompilar con rustc -O cuando
    // el archivo no cambio entre instancias o reinicios de Play, mientras
    // conserva artefactos distintos al editar el fuente (hot reload en dlopen).
    const std::string crate = sanitizarNombreCrate(
        nombreClase.empty() ? fs::path(fuente).stem().string() : nombreClase);
    std::error_code ecStamp;
    const auto mtimeFuente = fs::last_write_time(fuente, ecStamp);
    const auto tamFuente = fs::file_size(fuente, ecStamp);
    const std::string claveCache =
        fuente + "|" +
        std::to_string(ecStamp ? 0LL : static_cast<long long>(mtimeFuente.time_since_epoch().count())) +
        "|" + std::to_string(ecStamp ? 0ULL : static_cast<unsigned long long>(tamFuente));
    std::uint64_t hashClave = 14695981039346656037ULL;
    for (unsigned char c : claveCache) {
        hashClave ^= static_cast<std::uint64_t>(c);
        hashClave *= 1099511628211ULL;
    }
    artefacto =
        cache / (crate + "_" + std::to_string(hashClave) + extensionBiblioteca());
    const bool necesitaCompilar =
        !fs::is_regular_file(artefacto, ec) || ec ||
        fs::last_write_time(artefacto, ec) < fs::last_write_time(sdkRlib, ec);
    if (necesitaCompilar) {
        ec.clear();
        const std::string logScript =
            (cache / (crate + "_" + std::to_string(hashClave) + ".log")).string();

        const std::vector<std::string> argv = {
            rustc,
            "--edition",
            "2021",
            "--crate-type",
            "cdylib",
            "--crate-name",
            crate,
            "-O",
            "--extern",
            "funshi_sdk=" + sdkRlib.string(),
            "-o",
            artefacto.string(),
            fuente,
        };
        if (Proceso::ejecutar(argv, logScript) != 0) {
            error = "Error al compilar el script Rust:\n" + leerTexto(logScript);
            return false;
        }
    }
    }

    void* handle = FUNSHI_DLOPEN(artefacto.string());
    if (!handle) {
        error = "No se pudo cargar la biblioteca Rust '" + artefacto.string() + "'";
        return false;
    }

    auto sym = [handle](const char* nombre) -> void* {
        return reinterpret_cast<void*>(FUNSHI_DLSYM(handle, nombre));
    };

    const auto fnVersion = reinterpret_cast<FnVersionAbi>(sym("funshi_rs_version_abi"));
    const auto fnCrear = reinterpret_cast<FnCrear>(sym("funshi_rs_crear"));
    const auto fnDestruir = reinterpret_cast<FnDestruir>(sym("funshi_rs_destruir"));
    const auto fnIniciar = reinterpret_cast<FnIniciar>(sym("funshi_rs_iniciar"));
    const auto fnActivar = reinterpret_cast<FnIniciar>(sym("funshi_rs_activar"));
    const auto fnDesactivar = reinterpret_cast<FnIniciar>(sym("funshi_rs_desactivar"));
    const auto fnActualizar = reinterpret_cast<FnActualizar>(sym("funshi_rs_actualizar"));
    const auto fnDetener = reinterpret_cast<FnDetener>(sym("funshi_rs_detener"));
    const auto fnContacto = reinterpret_cast<FnContacto>(sym("funshi_rs_contacto"));
    const auto fnCampos = reinterpret_cast<FnCamposJson>(sym("funshi_rs_campos_json"));
    const auto fnInyectar = reinterpret_cast<FnInyectarJson>(sym("funshi_rs_inyectar_json"));

    if (!fnVersion || !fnCrear || !fnDestruir || !fnIniciar || !fnActualizar) {
        FUNSHI_DLOPENCERRAR(handle);
        error = "El script Rust no exporta los simbolos de funshi_script!().";
        return false;
    }
    if (fnVersion() != SdkRustEmbebido::kVersionAbiRust) {
        FUNSHI_DLOPENCERRAR(handle);
        error = "Version ABI Rust incompatible en el script.";
        return false;
    }

    void* instancia = fnCrear(MotorScript::tablaApi(), MotorScript::tablaServicios());
    if (!instancia) {
        FUNSHI_DLOPENCERRAR(handle);
        error = "funshi_rs_crear devolvio nulo.";
        return false;
    }

    auto* datos = new DatosRust();
    datos->destruir = fnDestruir;
    datos->iniciar = fnIniciar;
    datos->activar = fnActivar;
    datos->desactivar = fnDesactivar;
    datos->actualizar = fnActualizar;
    datos->detener = fnDetener;
    datos->contacto = fnContacto;
    datos->camposJson = fnCampos;
    datos->inyectarJson = fnInyectar;

    // Extraer definicion de campos SerializeField desde JSON.
    std::vector<ReflejoScripts::DefCampo> campos;
    if (fnCampos) {
        const char* raw = fnCampos(instancia);
        if (raw && raw[0] != '\0') {
            try {
                const nlohmann::json j = nlohmann::json::parse(raw);
                if (j.is_array()) {
                    for (const auto& item : j) {
                        if (!item.is_object() || !item.contains("name") ||
                            !item["name"].is_string())
                            continue;
                        ReflejoScripts::DefCampo def;
                        def.nombre = item["name"].get<std::string>();
                        def.tag = tagDesdeTexto(
                            item.value("type", std::string("string")));
                        campos.push_back(std::move(def));
                    }
                }
            } catch (...) {
            }
        }
    }

    salida.fuente = fuente;
    salida.lenguaje = "rust";
    salida.artefacto = artefacto.string();
    salida.manejador = handle;
    salida.instancia = instancia;
    salida.datos = datos;
    salida.campos = std::move(campos);
    salida.mtimeFuente = esPrecompilado ? "precompilado" : mtimeDe(fuente);
    salida.cargado = true;
    salida.precompilado = esPrecompilado;
    error.clear();
    return true;
}

void BackendRust::descargar(ComportamientoCargado& comportamiento) {
    descargar(comportamiento, nullptr);
}

void BackendRust::descargar(ComportamientoCargado& comportamiento,
                            GameObject* owner) {
    if (!comportamiento.cargado) return;
    auto* datos = static_cast<DatosRust*>(comportamiento.datos);
    if (datos && comportamiento.instancia) {
        if (owner && datos->detener && !comportamiento.falloRuntime) {
            datos->detener(comportamiento.instancia, owner);
        }
        if (datos->destruir) {
            datos->destruir(comportamiento.instancia);
        }
    }
    delete datos;
    if (comportamiento.manejador) {
        FUNSHI_DLOPENCERRAR(comportamiento.manejador);
    }
    comportamiento = ComportamientoCargado{};
}

void BackendRust::llamarInicio(ComportamientoCargado& comportamiento,
                               GameObject* owner) {
    if (!comportamiento.valido() || comportamiento.falloRuntime) return;
    auto* datos = static_cast<DatosRust*>(comportamiento.datos);
    if (datos && datos->iniciar) datos->iniciar(comportamiento.instancia, owner);
}

void BackendRust::llamarActivar(ComportamientoCargado& comportamiento,
                                GameObject* owner) {
    if (!comportamiento.valido() || comportamiento.falloRuntime) return;
    auto* datos = static_cast<DatosRust*>(comportamiento.datos);
    if (datos && datos->activar) datos->activar(comportamiento.instancia, owner);
}

void BackendRust::llamarDesactivar(ComportamientoCargado& comportamiento,
                                   GameObject* owner) {
    if (!comportamiento.valido() || comportamiento.falloRuntime) return;
    auto* datos = static_cast<DatosRust*>(comportamiento.datos);
    if (datos && datos->desactivar)
        datos->desactivar(comportamiento.instancia, owner);
}

void BackendRust::llamarActualizar(ComportamientoCargado& comportamiento,
                                   GameObject* owner, float deltaTime) {
    if (!comportamiento.valido() || comportamiento.falloRuntime) return;
    auto* datos = static_cast<DatosRust*>(comportamiento.datos);
    if (datos && datos->actualizar)
        datos->actualizar(comportamiento.instancia, owner, deltaTime);
}

void BackendRust::llamarDetener(ComportamientoCargado& comportamiento,
                                GameObject* owner) {
    if (!comportamiento.valido() || comportamiento.falloRuntime) return;
    auto* datos = static_cast<DatosRust*>(comportamiento.datos);
    if (datos && datos->detener) datos->detener(comportamiento.instancia, owner);
}

void BackendRust::llamarContacto(ComportamientoCargado& comportamiento,
                                 GameObject* owner, Collider* propio,
                                 Collider* otro, TipoContacto tipo) {
    if (!comportamiento.valido() || comportamiento.falloRuntime) return;
    auto* datos = static_cast<DatosRust*>(comportamiento.datos);
    if (datos && datos->contacto)
        datos->contacto(comportamiento.instancia, owner, propio, otro,
                        static_cast<int>(tipo));
}

void BackendRust::inyectar(
    ComportamientoCargado& comportamiento,
    const std::vector<ReflejoScripts::ValorCampo>& valores) {
    if (!comportamiento.valido()) return;
    auto* datos = static_cast<DatosRust*>(comportamiento.datos);
    if (!datos || !datos->inyectarJson) return;
    std::ostringstream os;
    using ReflejoScripts::TagTipo;
    for (const auto& v : valores) {
        os << v.nombre << '=';
        switch (v.tag) {
            case TagTipo::Entero:
                os << v.como<int>();
                break;
            case TagTipo::Flotante:
                os << v.como<float>();
                break;
            case TagTipo::Doble:
                os << v.como<double>();
                break;
            case TagTipo::Booleano:
                os << (v.como<bool>() ? "true" : "false");
                break;
            case TagTipo::Texto:
            case TagTipo::Objeto:
                os << v.como<std::string>();
                break;
            default:
                break;
        }
        os << '\n';
    }
    const std::string payload = os.str();
    datos->inyectarJson(comportamiento.instancia, payload.c_str());
}

std::vector<ReflejoScripts::ValorCampo> BackendRust::extraer(
    ComportamientoCargado& comportamiento) {
    std::vector<ReflejoScripts::ValorCampo> salida;
    if (!comportamiento.valido()) return salida;
    auto* datos = static_cast<DatosRust*>(comportamiento.datos);
    if (!datos || !datos->camposJson) return salida;
    const char* raw = datos->camposJson(comportamiento.instancia);
    if (!raw || raw[0] == '\0') return salida;
    try {
        const nlohmann::json j = nlohmann::json::parse(raw);
        if (!j.is_array()) return salida;
        using ReflejoScripts::TagTipo;
        for (const auto& item : j) {
            if (!item.is_object() || !item.contains("name") ||
                !item["name"].is_string())
                continue;
            ReflejoScripts::ValorCampo v;
            v.nombre = item["name"].get<std::string>();
            v.tag = tagDesdeTexto(item.value("type", std::string("string")));
            if (item.contains("value")) {
                const auto& val = item["value"];
                switch (v.tag) {
                    case TagTipo::Entero:
                        v.contenido = val.is_number() ? val.get<int>() : 0;
                        break;
                    case TagTipo::Flotante:
                        v.contenido = val.is_number() ? val.get<float>() : 0.0f;
                        break;
                    case TagTipo::Doble:
                        v.contenido = val.is_number() ? val.get<double>() : 0.0;
                        break;
                    case TagTipo::Booleano:
                        v.contenido = val.is_boolean() ? val.get<bool>() : false;
                        break;
                    default:
                        v.contenido = val.is_string() ? val.get<std::string>()
                                                      : std::string();
                        break;
                }
            }
            salida.push_back(std::move(v));
        }
    } catch (...) {
    }
    return salida;
}
