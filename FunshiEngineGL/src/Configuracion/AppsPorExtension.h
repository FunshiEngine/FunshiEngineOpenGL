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
#ifndef CONFIGURACION_APPS_POR_EXTENSION_H
#define CONFIGURACION_APPS_POR_EXTENSION_H

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <map>
#include <mutex>
#include <string>
#include <system_error>

#include <nlohmann/json.hpp>

#include "ConfigPersistence.h"
#include "ProjectPaths.h"

// Persistencia de aplicaciones externas preferidas por extension de script o
// archivo de texto (<FunshiEngine-DATA>/Configuraciones/AppsPorExtension.json).
// Si una extension no tiene entrada (o esta vacia), el motor abre el archivo
// en su Editor de texto nativo.
namespace AppsPorExtension {

inline std::string rutaPorDefecto() {
    const std::filesystem::path dir =
        std::filesystem::path(ProjectPaths::rutaConfiguracionGeneral()).parent_path();
    return (dir / "AppsPorExtension.json").string();
}

inline std::string normalizarExtension(std::string ext) {
    // Quitar espacios extremos y pasar a minusculas con punto inicial.
    while (!ext.empty() && std::isspace(static_cast<unsigned char>(ext.front())))
        ext.erase(ext.begin());
    while (!ext.empty() && std::isspace(static_cast<unsigned char>(ext.back())))
        ext.pop_back();
    if (ext.empty()) return {};
    if (ext.front() != '.') ext.insert(ext.begin(), '.');
    std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return ext;
}

inline std::string recortar(std::string s) {
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front())))
        s.erase(s.begin());
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back())))
        s.pop_back();
    return s;
}

inline std::string nombreLegible(const std::string& comandoApp) {
    const std::string limpio = recortar(comandoApp);
    if (limpio.empty()) return {};
    const std::filesystem::path p(limpio);
    const std::string base = p.filename().string();
    return base.empty() ? limpio : base;
}

namespace detalle {

struct Cache {
    std::string ruta;
    bool existia = false;
    std::filesystem::file_time_type mtime{};
    std::map<std::string, std::string> mapa;
    bool valida = false;
};

inline std::mutex& mutexCache() {
    static std::mutex m;
    return m;
}

inline Cache& cache() {
    static Cache c;
    return c;
}

inline std::string resolverRuta(const std::string& ruta) {
    return ruta.empty() ? rutaPorDefecto() : ruta;
}

inline std::map<std::string, std::string> cargarSinCache(const std::string& ruta) {
    std::map<std::string, std::string> res;
    const nlohmann::json j = ConfigPersistence::leerJson(ruta);
    if (!j.is_object()) return res;
    const nlohmann::json* obj = nullptr;
    if (j.contains("apps") && j["apps"].is_object()) obj = &j["apps"];
    else obj = &j;
    for (auto it = obj->begin(); it != obj->end(); ++it) {
        if (!it.value().is_string()) continue;
        const std::string ext = normalizarExtension(it.key());
        const std::string app = recortar(it.value().get<std::string>());
        if (!ext.empty() && !app.empty()) res[ext] = app;
    }
    return res;
}

}  // namespace detalle

inline std::map<std::string, std::string> leerTodos(const std::string& rutaArchivo = {}) {
    const std::string ruta = detalle::resolverRuta(rutaArchivo);
    std::error_code ec;
    const bool existe = std::filesystem::is_regular_file(ruta, ec) && !ec;
    std::filesystem::file_time_type mtime{};
    if (existe) {
        mtime = std::filesystem::last_write_time(ruta, ec);
        if (ec) mtime = {};
    }

    std::lock_guard<std::mutex> lock(detalle::mutexCache());
    detalle::Cache& c = detalle::cache();
    if (c.valida && c.ruta == ruta && c.existia == existe && (!existe || c.mtime == mtime)) {
        return c.mapa;
    }
    c.ruta = ruta;
    c.existia = existe;
    c.mtime = mtime;
    c.mapa = existe ? detalle::cargarSinCache(ruta) : std::map<std::string, std::string>{};
    c.valida = true;
    return c.mapa;
}

inline std::string obtener(const std::string& extension, const std::string& rutaArchivo = {}) {
    const std::string ext = normalizarExtension(extension);
    if (ext.empty()) return {};
    const auto mapa = leerTodos(rutaArchivo);
    const auto it = mapa.find(ext);
    return it == mapa.end() ? std::string() : it->second;
}

inline void guardarMapa(const std::map<std::string, std::string>& mapa,
                        const std::string& rutaArchivo = {}) {
    const std::string ruta = detalle::resolverRuta(rutaArchivo);
    nlohmann::json apps = nlohmann::json::object();
    for (const auto& [ext, app] : mapa) {
        const std::string e = normalizarExtension(ext);
        const std::string a = recortar(app);
        if (!e.empty() && !a.empty()) apps[e] = a;
    }
    nlohmann::json j = {
        {"version", 1},
        {"apps", std::move(apps)},
    };
    ConfigPersistence::escribirJson(ruta, j);

    std::error_code ec;
    const bool existe = std::filesystem::is_regular_file(ruta, ec) && !ec;
    std::filesystem::file_time_type mtime{};
    if (existe) {
        mtime = std::filesystem::last_write_time(ruta, ec);
        if (ec) mtime = {};
    }
    std::lock_guard<std::mutex> lock(detalle::mutexCache());
    detalle::Cache& c = detalle::cache();
    c.ruta = ruta;
    c.existia = existe;
    c.mtime = mtime;
    c.mapa = mapa;
    c.valida = true;
}

inline void establecer(const std::string& extension, const std::string& comandoApp,
                       const std::string& rutaArchivo = {}) {
    const std::string ext = normalizarExtension(extension);
    if (ext.empty()) return;
    auto mapa = leerTodos(rutaArchivo);
    const std::string app = recortar(comandoApp);
    if (app.empty()) mapa.erase(ext);
    else mapa[ext] = app;
    guardarMapa(mapa, rutaArchivo);
}

inline void quitar(const std::string& extension, const std::string& rutaArchivo = {}) {
    establecer(extension, "", rutaArchivo);
}

inline void invalidarCache() {
    std::lock_guard<std::mutex> lock(detalle::mutexCache());
    detalle::cache() = detalle::Cache{};
}

}  // namespace AppsPorExtension

#endif
