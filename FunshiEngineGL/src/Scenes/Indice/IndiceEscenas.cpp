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
#include "IndiceEscenas.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <random>
#include <set>

namespace fs = std::filesystem;

namespace IndiceEscenas {

namespace {

std::string minusculas(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

std::string recortar(const std::string& s) {
    const auto ini = s.find_first_not_of(" \t\r\n");
    if (ini == std::string::npos) return "";
    const auto fin = s.find_last_not_of(" \t\r\n");
    return s.substr(ini, fin - ini + 1);
}

bool prefijoValido(const std::string& p) {
    if (p.empty() || p.front() == '/' || p.front() == '\\' || p.back() == '/') return false;
    if (p.find(':') != std::string::npos || p.find('\\') != std::string::npos) return false;
    for (const auto& parte : fs::path(p)) {
        if (parte == "..") return false;
    }
    return true;
}

bool idValido(const std::string& id) {
    if (id.empty() || id.size() > 32) return false;
    return std::all_of(id.begin(), id.end(), [](unsigned char c) {
        return std::isalnum(c) || c == '-' || c == '_';
    });
}

} // namespace

Indice porDefecto() {
    Indice i;
    i.inicial = kIdPrincipal;
    i.escenas.push_back({kIdPrincipal, kNombrePrincipal, kPrefijoPrincipal});
    return i;
}

std::string prefijoPara(const std::string& id) { return "Binarios/Escenas/" + id + "/Scene"; }

nlohmann::json aJson(const Indice& indice) {
    nlohmann::json escenas = nlohmann::json::array();
    for (const Entrada& e : indice.escenas)
        escenas.push_back({{"id", e.id}, {"nombre", e.nombre}, {"prefijo", e.prefijo}});
    return {{"version", kVersion}, {"inicial", indice.inicial}, {"escenas", escenas}};
}

bool desdeJson(const nlohmann::json& j, Indice& out, std::string& error) {
    if (!j.is_object() || !j.contains("version") || !j["version"].is_number_integer()) {
        error = "falta la version del indice de escenas";
        return false;
    }
    if (j["version"].get<int>() > kVersion) {
        error = "el indice de escenas es de una version mas nueva del editor";
        return false;
    }
    if (!j.contains("escenas") || !j["escenas"].is_array() || j["escenas"].empty()) {
        error = "el indice no tiene escenas";
        return false;
    }
    Indice leido;
    std::set<std::string> ids;
    std::set<std::string> nombres;
    for (const auto& e : j["escenas"]) {
        if (!e.is_object() || !e.contains("id") || !e["id"].is_string() ||
            !e.contains("nombre") || !e["nombre"].is_string() || !e.contains("prefijo") ||
            !e["prefijo"].is_string()) {
            error = "una escena del indice esta incompleta";
            return false;
        }
        Entrada entrada{e["id"].get<std::string>(), recortar(e["nombre"].get<std::string>()),
                        e["prefijo"].get<std::string>()};
        if (!idValido(entrada.id) || !ids.insert(entrada.id).second) {
            error = "id de escena invalido o repetido: " + entrada.id;
            return false;
        }
        if (entrada.nombre.empty() || !nombres.insert(minusculas(entrada.nombre)).second) {
            error = "nombre de escena vacio o repetido: " + entrada.nombre;
            return false;
        }
        if (!prefijoValido(entrada.prefijo)) {
            error = "ruta de escena invalida: " + entrada.prefijo;
            return false;
        }
        leido.escenas.push_back(std::move(entrada));
    }
    if (j.contains("inicial") && j["inicial"].is_string())
        leido.inicial = j["inicial"].get<std::string>();
    if (!buscarPorId(leido, leido.inicial)) leido.inicial = leido.escenas.front().id;
    out = std::move(leido);
    return true;
}

bool leer(const std::string& ruta, Indice& out, std::string& error) {
    std::error_code ec;
    if (!fs::exists(ruta, ec)) {
        out = porDefecto();
        return true;
    }
    std::ifstream f(ruta);
    if (!f) {
        error = "no se pudo abrir " + ruta;
        return false;
    }
    const nlohmann::json j = nlohmann::json::parse(f, nullptr, false);
    if (j.is_discarded()) {
        error = "el indice de escenas no es JSON valido";
        return false;
    }
    return desdeJson(j, out, error);
}

bool escribir(const std::string& ruta, const Indice& indice, std::string& error) {
    std::error_code ec;
    const fs::path destino(ruta);
    if (destino.has_parent_path()) fs::create_directories(destino.parent_path(), ec);
    const fs::path temporal = destino.string() + ".tmp";
    {
        std::ofstream f(temporal, std::ios::trunc);
        if (!f) {
            error = "no se pudo escribir " + ruta;
            return false;
        }
        f << aJson(indice).dump(2) << '\n';
        if (!f) {
            error = "no se pudo escribir " + ruta;
            return false;
        }
    }
    fs::rename(temporal, destino, ec);
    if (ec) {
        fs::remove(temporal, ec);
        error = "no se pudo reemplazar " + ruta;
        return false;
    }
    return true;
}

const Entrada* buscarPorId(const Indice& indice, const std::string& id) {
    for (const Entrada& e : indice.escenas)
        if (e.id == id) return &e;
    return nullptr;
}

const Entrada* buscarPorNombre(const Indice& indice, const std::string& nombre) {
    const std::string buscado = minusculas(recortar(nombre));
    for (const Entrada& e : indice.escenas)
        if (minusculas(e.nombre) == buscado) return &e;
    return nullptr;
}

const Entrada& inicial(const Indice& indice) {
    const Entrada* e = buscarPorId(indice, indice.inicial);
    return e ? *e : indice.escenas.front();
}

bool nombreValido(const Indice& indice, const std::string& nombre,
                  const std::string& idIgnorar, std::string& error) {
    const std::string limpio = recortar(nombre);
    if (limpio.empty()) {
        error = "el nombre de la escena esta vacio";
        return false;
    }
    if (limpio.find_first_of("/\\:*?\"<>|") != std::string::npos) {
        error = "el nombre tiene caracteres no permitidos";
        return false;
    }
    const Entrada* otra = buscarPorNombre(indice, limpio);
    if (otra && otra->id != idIgnorar) {
        error = "ya hay una escena con ese nombre";
        return false;
    }
    return true;
}

std::string generarId(const Indice& indice) {
    static std::mt19937 generador{std::random_device{}()};
    std::uniform_int_distribution<int> digito(0, 15);
    const char* hex = "0123456789abcdef";
    for (;;) {
        std::string id;
        for (int i = 0; i < 6; ++i) id += hex[digito(generador)];
        if (!buscarPorId(indice, id) && id != kIdPrincipal) return id;
    }
}

bool crear(Indice& indice, const std::string& nombre, Entrada& out, std::string& error) {
    if (!nombreValido(indice, nombre, "", error)) return false;
    const std::string id = generarId(indice);
    out = Entrada{id, recortar(nombre), prefijoPara(id)};
    indice.escenas.push_back(out);
    return true;
}

bool renombrar(Indice& indice, const std::string& id, const std::string& nombre,
               std::string& error) {
    if (!buscarPorId(indice, id)) {
        error = "no existe la escena";
        return false;
    }
    if (!nombreValido(indice, nombre, id, error)) return false;
    for (Entrada& e : indice.escenas)
        if (e.id == id) e.nombre = recortar(nombre);
    return true;
}

bool borrar(Indice& indice, const std::string& id, std::string& error) {
    if (!buscarPorId(indice, id)) {
        error = "no existe la escena";
        return false;
    }
    if (indice.escenas.size() <= 1) {
        error = "el proyecto necesita al menos una escena";
        return false;
    }
    indice.escenas.erase(std::remove_if(indice.escenas.begin(), indice.escenas.end(),
                                        [&](const Entrada& e) { return e.id == id; }),
                         indice.escenas.end());
    if (indice.inicial == id) indice.inicial = indice.escenas.front().id;
    return true;
}

bool marcarInicial(Indice& indice, const std::string& id, std::string& error) {
    if (!buscarPorId(indice, id)) {
        error = "no existe la escena";
        return false;
    }
    indice.inicial = id;
    return true;
}

} // namespace IndiceEscenas
