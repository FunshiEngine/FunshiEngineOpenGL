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
#include "UbicacionMotor.h"

#include <filesystem>
#include <fstream>
#include <system_error>

#include <nlohmann/json.hpp>

#include "ProjectPaths.h"

namespace fs = std::filesystem;

namespace UbicacionMotor {

namespace {
constexpr int kVersion = 1;

bool escribirJsonAtomico(const std::string& archivo, const nlohmann::json& j, std::string& error) {
    error.clear();
    if (archivo.empty()) {
        error = "Falta la ruta del archivo";
        return false;
    }
    std::error_code ec;
    const fs::path destino(archivo);
    if (destino.has_parent_path()) fs::create_directories(destino.parent_path(), ec);
    if (ec) {
        error = "No se pudo crear la carpeta de " + archivo + ": " + ec.message();
        return false;
    }
    const fs::path temporal = fs::path(archivo + ".tmp");
    {
        std::ofstream salida(temporal, std::ios::binary | std::ios::trunc);
        if (!salida) {
            error = "No se pudo escribir " + temporal.string();
            return false;
        }
        salida << j.dump(2) << '\n';
        if (!salida) {
            error = "No se pudo escribir " + temporal.string();
            return false;
        }
    }
    fs::rename(temporal, destino, ec);
    if (ec) {
        // Algunas bibliotecas de Windows no reemplazan un destino existente.
        ec.clear();
        fs::remove(destino, ec);
        ec.clear();
        fs::rename(temporal, destino, ec);
    }
    if (ec) {
        fs::remove(temporal, ec);
        error = "No se pudo reemplazar " + archivo;
        return false;
    }
    return true;
}
}  // namespace

std::string archivoPorDefecto() {
    const std::string usuario = ProjectPaths::directorioDatosPorUsuario();
    if (usuario.empty()) return std::string();
    return (fs::path(usuario) / "ubicacion-motor.json").string();
}

std::string directorioRegistro() {
    const std::string home = ProjectPaths::directorioFunshiHome();
    if (home.empty()) return std::string();
    return (fs::path(home) / "registry").string();
}

std::string archivoRegistroHerramienta(const std::string& tool) {
    if (tool.empty()) return std::string();
    const std::string dir = directorioRegistro();
    if (dir.empty()) return std::string();
    return (fs::path(dir) / (tool + ".json")).string();
}

bool anotar(const std::string& archivo, const Datos& datos, std::string& error) {
    error.clear();
    if (archivo.empty() || datos.raizDatos.empty()) {
        error = "Falta el archivo o la carpeta de datos";
        return false;
    }
    nlohmann::json j;
    j["version"] = kVersion;
    j["raizDatos"] = fs::path(datos.raizDatos).lexically_normal().string();
    j["ejecutable"] = datos.ejecutable;
    return escribirJsonAtomico(archivo, j, error);
}

bool leer(const std::string& archivo, Datos& datos) {
    if (archivo.empty()) return false;
    std::ifstream entrada(fs::path(archivo), std::ios::binary);
    if (!entrada) return false;
    const nlohmann::json j = nlohmann::json::parse(entrada, nullptr, false);
    if (j.is_discarded() || !j.is_object()) return false;
    std::string raiz;
    if (j.contains("dataDir") && j["dataDir"].is_string()) {
        raiz = j["dataDir"].get<std::string>();
    } else if (j.contains("raizDatos") && j["raizDatos"].is_string()) {
        raiz = j["raizDatos"].get<std::string>();
    } else {
        return false;
    }
    Datos leidos;
    leidos.raizDatos = raiz;
    if (j.contains("executable") && j["executable"].is_string())
        leidos.ejecutable = j["executable"].get<std::string>();
    else if (j.contains("ejecutable") && j["ejecutable"].is_string())
        leidos.ejecutable = j["ejecutable"].get<std::string>();
    std::error_code ec;
    if (leidos.raizDatos.empty() || !fs::is_directory(fs::path(leidos.raizDatos), ec))
        return false;
    datos = leidos;
    return true;
}

bool anotarHerramienta(const std::string& archivo, const RegistroHerramienta& reg, std::string& error) {
    error.clear();
    if (archivo.empty() || reg.tool.empty()) {
        error = "Falta el archivo o el nombre de la herramienta";
        return false;
    }
    nlohmann::json j;
    j["schemaVersion"] = kVersion;
    j["tool"] = reg.tool;
    if (!reg.version.empty()) j["version"] = reg.version;
    if (!reg.ejecutable.empty()) j["executable"] = fs::path(reg.ejecutable).lexically_normal().string();
    if (!reg.raizDatos.empty()) j["dataDir"] = fs::path(reg.raizDatos).lexically_normal().string();
    if (!reg.comando.empty()) j["command"] = reg.comando;
    if (!reg.args.empty()) j["args"] = reg.args;
    if (!reg.transporte.empty()) j["transport"] = reg.transporte;
    return escribirJsonAtomico(archivo, j, error);
}

bool leerHerramienta(const std::string& archivo, RegistroHerramienta& reg) {
    if (archivo.empty()) return false;
    std::ifstream entrada(fs::path(archivo), std::ios::binary);
    if (!entrada) return false;
    const nlohmann::json j = nlohmann::json::parse(entrada, nullptr, false);
    if (j.is_discarded() || !j.is_object()) return false;
    if (!j.contains("tool") || !j["tool"].is_string()) return false;
    RegistroHerramienta leido;
    leido.tool = j["tool"].get<std::string>();
    if (j.contains("version") && j["version"].is_string()) leido.version = j["version"].get<std::string>();
    if (j.contains("executable") && j["executable"].is_string()) leido.ejecutable = j["executable"].get<std::string>();
    if (j.contains("dataDir") && j["dataDir"].is_string()) leido.raizDatos = j["dataDir"].get<std::string>();
    if (j.contains("command") && j["command"].is_string()) leido.comando = j["command"].get<std::string>();
    if (j.contains("transport") && j["transport"].is_string()) leido.transporte = j["transport"].get<std::string>();
    if (j.contains("args") && j["args"].is_array()) {
        for (const auto& item : j["args"]) {
            if (item.is_string()) leido.args.push_back(item.get<std::string>());
        }
    }
    reg = std::move(leido);
    return true;
}

bool anotarEsteProceso(std::string& error) {
    Datos datos;
    datos.raizDatos = ProjectPaths::directorioBase();
    datos.ejecutable = ProjectPaths::rutaEjecutable();

    RegistroHerramienta reg;
    reg.tool = "engine";
#ifdef FUNSHI_VERSION
    reg.version = FUNSHI_VERSION;
#endif
    reg.ejecutable = datos.ejecutable;
    reg.raizDatos = datos.raizDatos;

    std::string errRegistro;
    const std::string archivoReg = archivoRegistroHerramienta("engine");
    const bool okRegistro = !archivoReg.empty() && anotarHerramienta(archivoReg, reg, errRegistro);

    std::string errLegacy;
    const std::string archivoLegacy = archivoPorDefecto();
    const bool okLegacy = !archivoLegacy.empty() && anotar(archivoLegacy, datos, errLegacy);

    if (okRegistro || okLegacy) {
        error.clear();
        return true;
    }
    error = !errRegistro.empty() ? errRegistro : errLegacy;
    return false;
}

}  // namespace UbicacionMotor
