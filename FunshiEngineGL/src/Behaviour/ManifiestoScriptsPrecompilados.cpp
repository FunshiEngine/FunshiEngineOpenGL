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
#include "ManifiestoScriptsPrecompilados.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <unordered_map>

#include <nlohmann/json.hpp>

#include "../Configuracion/ProjectPaths.h"

namespace fs = std::filesystem;

namespace {

std::string aMinusculas(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return s;
}

bool mismaRutaRelativa(const std::string& a, const std::string& b) {
#if defined(_WIN32)
    return aMinusculas(a) == aMinusculas(b);
#else
    if (a == b) return true;
    // Permite coincidencia entre prefijo "Scripts/" y "scripts/".
    if (a.size() == b.size() && a.size() >= 8 &&
        aMinusculas(a.substr(0, 8)) == "scripts/" &&
        aMinusculas(b.substr(0, 8)) == "scripts/") {
        return a.substr(8) == b.substr(8);
    }
    return false;
#endif
}

std::string nombreArchivo(const std::string& ruta) {
    const std::size_t sep = ruta.find_last_of("/\\");
    return sep == std::string::npos ? ruta : ruta.substr(sep + 1);
}

std::string claveRutaNorm(const std::string& rutaRel) {
#if defined(_WIN32)
    return aMinusculas(rutaRel);
#else
    if (rutaRel.size() >= 8 && aMinusculas(rutaRel.substr(0, 8)) == "scripts/") {
        return "scripts/" + rutaRel.substr(8);
    }
    return rutaRel;
#endif
}

struct CacheManifiesto {
    std::string rutaArchivo;
    std::string dirBaseCanon;
    fs::file_time_type mtime{};
    std::uintmax_t tamano = 0;
    bool valido = false;
    ManifiestoScriptsPrecompilados manifiesto;
    std::unordered_map<std::string, std::size_t> porLangRutaClase;
    std::unordered_map<std::string, std::size_t> porLangRuta;
    std::unordered_map<std::string, std::pair<int, std::size_t>> porLangNombre;
};

std::mutex& mutexCacheManifiesto() {
    static std::mutex m;
    return m;
}

std::unordered_map<std::string, CacheManifiesto>& mapaCacheManifiesto() {
    static std::unordered_map<std::string, CacheManifiesto> mapa;
    return mapa;
}

} // namespace

std::string ManifiestoScriptsPrecompilados::normalizarRutaRelativa(
    const std::string& ruta) {
    std::string s = ruta;
    std::replace(s.begin(), s.end(), '\\', '/');
    while (s.rfind("./", 0) == 0) s.erase(0, 2);
    while (!s.empty() && s.front() == '/') s.erase(0, 1);
    std::string compacta;
    compacta.reserve(s.size());
    bool barraPrev = false;
    for (char c : s) {
        if (c == '/') {
            if (!barraPrev) compacta.push_back(c);
            barraPrev = true;
        } else {
            compacta.push_back(c);
            barraPrev = false;
        }
    }
    return compacta;
}

std::string ManifiestoScriptsPrecompilados::extraerClaveRelativa(
    const std::string& dirBase, const std::string& fuente) {
    if (fuente.empty()) return {};
    if (!dirBase.empty()) {
        std::error_code ec1, ec2;
        const fs::path baseCanon = fs::weakly_canonical(fs::path(dirBase), ec1);
        const fs::path fuenteCanon = fs::weakly_canonical(fs::path(fuente), ec2);
        if (!ec1 && !ec2) {
            const fs::path rel = fuenteCanon.lexically_relative(baseCanon);
            const std::string relStr = normalizarRutaRelativa(rel.generic_string());
            if (!relStr.empty() && relStr.rfind("..", 0) != 0) return relStr;
        }
    }
    std::string norm = fuente;
    std::replace(norm.begin(), norm.end(), '\\', '/');
    const std::string low = aMinusculas(norm);
    const std::size_t pos = low.rfind("/scripts/");
    if (pos != std::string::npos) {
        return "Scripts/" + norm.substr(pos + 9);
    }
    if (low.rfind("scripts/", 0) == 0) {
        return "Scripts/" + norm.substr(8);
    }
    return normalizarRutaRelativa(norm);
}

std::string ManifiestoScriptsPrecompilados::rutaPorDefecto(
    const std::string& dirBase) {
    if (dirBase.empty()) return {};
    return (fs::path(dirBase) / "scripts_bin" / "manifiesto.json").string();
}

std::string ManifiestoScriptsPrecompilados::directorioBaseRuntime() {
    if (const char* env = std::getenv("FUNSHI_PRECOMPILED_DIR");
        env && *env) {
        return std::string(env);
    }
    return ProjectPaths::directorioEjecutable();
}

bool ManifiestoScriptsPrecompilados::escribir(
    const std::string& rutaArchivo,
    const ManifiestoScriptsPrecompilados& manifiesto) {
    if (rutaArchivo.empty()) return false;
    std::error_code ec;
    const fs::path p(rutaArchivo);
    if (p.has_parent_path()) fs::create_directories(p.parent_path(), ec);

    nlohmann::json j;
    j["version"] = manifiesto.version;
    j["runtimeVersion"] = manifiesto.runtimeVersion;
    j["apiVersion"] = manifiesto.apiVersion.empty()
                          ? (std::to_string(manifiesto.runtimeVersion / 10000) + "." +
                             std::to_string((manifiesto.runtimeVersion / 100) % 100) + "." +
                             std::to_string(manifiesto.runtimeVersion % 100))
                          : manifiesto.apiVersion;
    j["plataforma"] = manifiesto.plataforma;
    nlohmann::json arr = nlohmann::json::array();
    for (const auto& e : manifiesto.entradas) {
        arr.push_back({{"rutaRelativa", normalizarRutaRelativa(e.rutaRelativa)},
                       {"clase", e.clase},
                       {"lenguaje", e.lenguaje},
                       {"artefacto", normalizarRutaRelativa(e.artefacto)}});
    }
    j["entradas"] = std::move(arr);

    std::ofstream out(rutaArchivo, std::ios::out | std::ios::trunc);
    if (!out.is_open()) return false;
    out << j.dump(2) << '\n';
    out.close();
    {
        std::lock_guard<std::mutex> lock(mutexCacheManifiesto());
        mapaCacheManifiesto().erase(rutaArchivo);
    }
    return static_cast<bool>(out);
}

bool ManifiestoScriptsPrecompilados::leer(
    const std::string& rutaArchivo, ManifiestoScriptsPrecompilados& salida) {
    salida = ManifiestoScriptsPrecompilados{};
    if (rutaArchivo.empty()) return false;
    std::ifstream in(rutaArchivo);
    if (!in.is_open()) return false;
    nlohmann::json j;
    try {
        in >> j;
    } catch (...) {
        return false;
    }
    if (!j.is_object()) return false;
    salida.version = j.value("version", 0);
    salida.runtimeVersion = j.value("runtimeVersion", 0);
    salida.apiVersion = j.value("apiVersion", std::string());
    if (salida.apiVersion.empty() && salida.runtimeVersion > 0) {
        salida.apiVersion = std::to_string(salida.runtimeVersion / 10000) + "." +
                            std::to_string((salida.runtimeVersion / 100) % 100) + "." +
                            std::to_string(salida.runtimeVersion % 100);
    }
    salida.plataforma = j.value("plataforma", std::string());
    if (j.contains("entradas") && j["entradas"].is_array()) {
        for (const auto& item : j["entradas"]) {
            if (!item.is_object()) continue;
            EntradaScriptPrecompilado e;
            e.rutaRelativa =
                normalizarRutaRelativa(item.value("rutaRelativa", std::string()));
            e.clase = item.value("clase", std::string());
            e.lenguaje = item.value("lenguaje", std::string());
            e.artefacto =
                normalizarRutaRelativa(item.value("artefacto", std::string()));
            if (!e.artefacto.empty() && !e.lenguaje.empty())
                salida.entradas.push_back(std::move(e));
        }
    }
    return salida.version >= 1;
}

bool ManifiestoScriptsPrecompilados::buscarArtefacto(
    const std::string& dirBase, const std::string& fuente,
    const std::string& clase, const std::string& lenguaje, int runtimeEsperado,
    std::string& rutaArtefactoOut, std::string& errorOut) {
    rutaArtefactoOut.clear();
    errorOut.clear();
    if (dirBase.empty() || lenguaje.empty()) return false;

    const std::string rutaManifiesto = rutaPorDefecto(dirBase);
    std::error_code ec;
    if (!fs::is_regular_file(rutaManifiesto, ec) || ec) return false;

    const fs::file_time_type mtime = fs::last_write_time(rutaManifiesto, ec);
    if (ec) ec.clear();
    const std::uintmax_t tamano = fs::file_size(rutaManifiesto, ec);
    if (ec) ec.clear();

    std::string artefactoRel;
    {
        std::lock_guard<std::mutex> lock(mutexCacheManifiesto());
        auto& mapa = mapaCacheManifiesto();
        CacheManifiesto& c = mapa[rutaManifiesto];
        if (!c.valido || c.mtime != mtime || c.tamano != tamano) {
            c = CacheManifiesto{};
            c.rutaArchivo = rutaManifiesto;
            c.mtime = mtime;
            c.tamano = tamano;
            std::error_code ecBase;
            const fs::path baseCanon = fs::weakly_canonical(fs::path(dirBase), ecBase);
            c.dirBaseCanon = ecBase ? dirBase : baseCanon.string();
            if (!leer(rutaManifiesto, c.manifiesto)) {
                return false;
            }
            for (std::size_t i = 0; i < c.manifiesto.entradas.size(); ++i) {
                const auto& e = c.manifiesto.entradas[i];
                const std::string rNorm = claveRutaNorm(e.rutaRelativa);
                const std::string kLangRuta = e.lenguaje + "\x1f" + rNorm;
                if (!e.clase.empty()) {
                    c.porLangRutaClase.emplace(kLangRuta + "\x1f" + e.clase, i);
                }
                c.porLangRuta.emplace(kLangRuta, i);
                const std::string nom = claveRutaNorm(nombreArchivo(e.rutaRelativa));
                if (!nom.empty()) {
                    auto& par = c.porLangNombre[e.lenguaje + "\x1f" + nom];
                    par.first += 1;
                    par.second = i;
                }
            }
            c.valido = true;
        }

        if (c.manifiesto.runtimeVersion != runtimeEsperado) {
            const std::string verEsp = std::to_string(runtimeEsperado / 10000) + "." +
                                       std::to_string((runtimeEsperado / 100) % 100) + "." +
                                       std::to_string(runtimeEsperado % 100);
            const std::string verMan =
                c.manifiesto.apiVersion.empty()
                    ? (std::to_string(c.manifiesto.runtimeVersion / 10000) + "." +
                       std::to_string((c.manifiesto.runtimeVersion / 100) % 100) + "." +
                       std::to_string(c.manifiesto.runtimeVersion % 100))
                    : c.manifiesto.apiVersion;
            errorOut =
                "Manifiesto de scripts precompilados incompatible (apiVersion=v" + verMan +
                " / runtimeVersion=" + std::to_string(c.manifiesto.runtimeVersion) +
                ", esperado=v" + verEsp + " / " + std::to_string(runtimeEsperado) +
                "). Reexporte el proyecto.";
            return false;
        }

        std::string claveRel;
        if (!fuente.empty()) {
            std::error_code ecF;
            const fs::path fuenteCanon = fs::weakly_canonical(fs::path(fuente), ecF);
            if (!ecF && !c.dirBaseCanon.empty()) {
                const fs::path rel = fuenteCanon.lexically_relative(fs::path(c.dirBaseCanon));
                const std::string relStr = normalizarRutaRelativa(rel.generic_string());
                if (!relStr.empty() && relStr.rfind("..", 0) != 0) claveRel = relStr;
            }
            if (claveRel.empty()) claveRel = extraerClaveRelativa("", fuente);
        }
        const std::string rNorm = claveRutaNorm(claveRel);
        const std::string nombreBase = claveRutaNorm(nombreArchivo(claveRel));

        std::size_t idxElegida = static_cast<std::size_t>(-1);
        if (!rNorm.empty() && !clase.empty()) {
            auto it = c.porLangRutaClase.find(lenguaje + "\x1f" + rNorm + "\x1f" + clase);
            if (it != c.porLangRutaClase.end()) idxElegida = it->second;
        }
        if (idxElegida == static_cast<std::size_t>(-1) && !rNorm.empty()) {
            auto it = c.porLangRuta.find(lenguaje + "\x1f" + rNorm);
            if (it != c.porLangRuta.end()) idxElegida = it->second;
        }
        if (idxElegida == static_cast<std::size_t>(-1) && !nombreBase.empty()) {
            auto it = c.porLangNombre.find(lenguaje + "\x1f" + nombreBase);
            if (it != c.porLangNombre.end() && it->second.first == 1) {
                idxElegida = it->second.second;
            }
        }
        if (idxElegida == static_cast<std::size_t>(-1)) return false;
        artefactoRel = c.manifiesto.entradas[idxElegida].artefacto;
    }

    const fs::path candidata = fs::path(dirBase) / "scripts_bin" /
                               fs::path(artefactoRel);
    if (!fs::exists(candidata, ec) || ec) return false;

    rutaArtefactoOut = candidata.string();
    return true;
}
