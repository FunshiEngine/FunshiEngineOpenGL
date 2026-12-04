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
}  // namespace

std::string archivoPorDefecto() {
    const std::string usuario = ProjectPaths::directorioDatosPorUsuario();
    if (usuario.empty()) return std::string();
    return (fs::path(usuario) / "ubicacion-motor.json").string();
}

bool anotar(const std::string& archivo, const Datos& datos, std::string& error) {
    error.clear();
    if (archivo.empty() || datos.raizDatos.empty()) {
        error = "Falta el archivo o la carpeta de datos";
        return false;
    }
    std::error_code ec;
    const fs::path destino(archivo);
    if (destino.has_parent_path()) fs::create_directories(destino.parent_path(), ec);
    if (ec) {
        error = "No se pudo crear la carpeta de " + archivo + ": " + ec.message();
        return false;
    }
    nlohmann::json j;
    j["version"] = kVersion;
    j["raizDatos"] = fs::path(datos.raizDatos).lexically_normal().string();
    j["ejecutable"] = datos.ejecutable;

    // Temporal + renombrar: la CLI puede leer mientras el editor escribe y
    // nunca tiene que ver un archivo a medias.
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

bool leer(const std::string& archivo, Datos& datos) {
    if (archivo.empty()) return false;
    std::ifstream entrada(fs::path(archivo), std::ios::binary);
    if (!entrada) return false;
    const nlohmann::json j = nlohmann::json::parse(entrada, nullptr, false);
    if (j.is_discarded() || !j.is_object()) return false;
    if (!j.contains("raizDatos") || !j["raizDatos"].is_string()) return false;
    Datos leidos;
    leidos.raizDatos = j["raizDatos"].get<std::string>();
    if (j.contains("ejecutable") && j["ejecutable"].is_string())
        leidos.ejecutable = j["ejecutable"].get<std::string>();
    std::error_code ec;
    if (leidos.raizDatos.empty() || !fs::is_directory(fs::path(leidos.raizDatos), ec))
        return false;
    datos = leidos;
    return true;
}

bool anotarEsteProceso(std::string& error) {
    Datos datos;
    datos.raizDatos = ProjectPaths::directorioBase();
    datos.ejecutable = ProjectPaths::rutaEjecutable();
    return anotar(archivoPorDefecto(), datos, error);
}

}  // namespace UbicacionMotor
