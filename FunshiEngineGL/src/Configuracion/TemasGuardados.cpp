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
#include "TemasGuardados.h"

#include <algorithm>
#include <filesystem>
#include <fstream>

#include "ConfigPersistence.h"
#include "ProjectPaths.h"

namespace fs = std::filesystem;

namespace TemasGuardados {

std::string carpetaPorDefecto() {
    return ProjectPaths::directorioConfiguraciones() + "/Temas";
}

std::string nombreArchivo(const std::string& nombre) {
    std::string limpio;
    for (unsigned char c : nombre) {
        if (c < 0x20 || c == '/' || c == '\\' || c == ':' || c == '*' ||
            c == '?' || c == '"' || c == '<' || c == '>' || c == '|')
            continue;
        limpio.push_back(static_cast<char>(c));
    }
    // Sin espacios ni puntos en los extremos ("..", " tema." no sirven).
    const auto noVacio = [](unsigned char c) { return c != ' ' && c != '.'; };
    auto ini = std::find_if(limpio.begin(), limpio.end(), noVacio);
    auto fin = std::find_if(limpio.rbegin(), limpio.rend(), noVacio).base();
    if (ini >= fin) return "";
    return std::string(ini, fin) + ".json";
}

nlohmann::json aJson(const std::string& nombre, const Apariencia& ap) {
    nlohmann::json apariencia = ConfigPersistence::aparienciaToJson(ap);
    apariencia.erase("radioDifuminado");
    return {{"version", kVersion}, {"nombre", nombre}, {"apariencia", apariencia}};
}

bool desdeJson(const nlohmann::json& j, const Apariencia& base, Tema& out,
               std::string& error) {
    if (!j.is_object() || !j.contains("version") || !j["version"].is_number_integer()) {
        error = "falta la version del tema";
        return false;
    }
    if (j["version"].get<int>() > kVersion) {
        error = "el tema es de una version mas nueva del editor";
        return false;
    }
    if (!j.contains("apariencia") || !j["apariencia"].is_object()) {
        error = "el tema no trae colores";
        return false;
    }
    nlohmann::json apariencia = j["apariencia"];
    // Lo que el tema no trae queda como en el perfil actual; los colores
    // personalizados, en cambio, se reemplazan enteros (un tema sin "colores"
    // es un tema con todo "del tema").
    nlohmann::json completo = ConfigPersistence::aparienciaToJson(base);
    completo.erase("colores");
    for (auto it = apariencia.begin(); it != apariencia.end(); ++it)
        completo[it.key()] = it.value();
    completo["radioDifuminado"] = base.radioDifuminado;

    out.apariencia = ConfigPersistence::jsonToApariencia(completo);
    out.nombre = (j.contains("nombre") && j["nombre"].is_string())
                     ? j["nombre"].get<std::string>()
                     : std::string();
    return true;
}

namespace {

bool escribir(const std::string& ruta, const nlohmann::json& j, std::string& error) {
    std::error_code ec;
    const fs::path destino(ruta);
    if (destino.has_parent_path()) fs::create_directories(destino.parent_path(), ec);
    std::ofstream archivo(ruta, std::ios::binary | std::ios::trunc);
    if (!archivo) {
        error = "no se pudo escribir " + ruta;
        return false;
    }
    archivo << j.dump(2);
    return static_cast<bool>(archivo);
}

bool leer(const std::string& ruta, nlohmann::json& j, std::string& error) {
    std::ifstream archivo(ruta, std::ios::binary);
    if (!archivo) {
        error = "no se pudo abrir " + ruta;
        return false;
    }
    j = nlohmann::json::parse(archivo, nullptr, false);
    if (j.is_discarded()) {
        error = "el archivo no es JSON valido";
        return false;
    }
    return true;
}

} // namespace

std::vector<Tema> listar(const std::string& carpeta, const Apariencia& base) {
    std::vector<Tema> temas;
    std::error_code ec;
    if (!fs::is_directory(carpeta, ec)) return temas;
    for (const auto& entrada : fs::directory_iterator(carpeta, ec)) {
        if (!entrada.is_regular_file(ec) || entrada.path().extension() != ".json")
            continue;
        Tema tema;
        std::string error;
        if (!importar(entrada.path().string(), base, tema, error)) continue;
        if (tema.nombre.empty()) tema.nombre = entrada.path().stem().string();
        temas.push_back(std::move(tema));
    }
    std::sort(temas.begin(), temas.end(),
              [](const Tema& a, const Tema& b) { return a.nombre < b.nombre; });
    return temas;
}

bool guardar(const std::string& carpeta, const std::string& nombre,
             const Apariencia& ap, std::string& error) {
    const std::string archivo = nombreArchivo(nombre);
    if (archivo.empty()) {
        error = "el nombre del tema esta vacio";
        return false;
    }
    return escribir(carpeta + "/" + archivo, aJson(nombre, ap), error);
}

bool eliminar(const std::string& carpeta, const std::string& nombre) {
    const std::string archivo = nombreArchivo(nombre);
    if (archivo.empty()) return false;
    std::error_code ec;
    return fs::remove(carpeta + "/" + archivo, ec);
}

bool exportar(const std::string& ruta, const std::string& nombre,
              const Apariencia& ap, std::string& error) {
    return escribir(ruta, aJson(nombre, ap), error);
}

bool importar(const std::string& ruta, const Apariencia& base, Tema& out,
              std::string& error) {
    nlohmann::json j;
    if (!leer(ruta, j, error)) return false;
    return desdeJson(j, base, out, error);
}

} // namespace TemasGuardados
