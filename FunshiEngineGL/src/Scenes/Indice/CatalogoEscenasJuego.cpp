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
#include "CatalogoEscenasJuego.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>

namespace fs = std::filesystem;

namespace CatalogoEscenasJuego {

namespace {

std::string minusculas(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

bool idValido(const std::string& id) {
    if (id.empty() || id.size() > 32) return false;
    return std::all_of(id.begin(), id.end(), [](unsigned char c) {
        return std::isalnum(c) || c == '-' || c == '_';
    });
}

std::string conBarra(const std::string& ruta) {
    if (ruta.empty() || ruta.back() == '/' || ruta.back() == '\\') return ruta;
    return ruta + "/";
}

std::string textoDe(const nlohmann::json& j, const char* clave) {
    const auto it = j.find(clave);
    return it != j.end() && it->is_string() ? it->get<std::string>() : std::string();
}

int camaraDe(const std::map<std::string, int>& camaras, const std::string& id) {
    const auto it = camaras.find(id);
    return it != camaras.end() ? it->second : -1;
}

} // namespace

const Escena* porId(const Catalogo& catalogo, const std::string& id) {
    for (const Escena& e : catalogo.escenas) {
        if (e.id == id) return &e;
    }
    return nullptr;
}

const Escena* actual(const Catalogo& catalogo) { return porId(catalogo, catalogo.actual); }

const Escena* buscar(const Catalogo& catalogo, const std::string& nombreOId) {
    const std::string buscado = minusculas(nombreOId);
    for (const Escena& e : catalogo.escenas) {
        if (minusculas(e.nombre) == buscado) return &e;
    }
    for (const Escena& e : catalogo.escenas) {
        if (e.id == nombreOId) return &e;
    }
    return nullptr;
}

Catalogo desdeIndice(const IndiceEscenas::Indice& indice,
                     const std::string& actual,
                     const std::map<std::string, int>& camaras,
                     std::string (*prefijoAbsoluto)(const std::string& proyecto,
                                                    const std::string& relativo),
                     const std::string& proyecto) {
    Catalogo c;
    c.actual = actual;
    for (const IndiceEscenas::Entrada& e : indice.escenas) {
        const std::string prefijo =
            prefijoAbsoluto ? prefijoAbsoluto(proyecto, e.prefijo) : e.prefijo;
        c.escenas.push_back(
            {e.id, e.nombre, prefijo + "BBDDObjetos.txt", prefijo + "/", camaraDe(camaras, e.id)});
    }
    return c;
}

nlohmann::json exportadoAJson(const IndiceEscenas::Indice& indice,
                              const std::map<std::string, int>& camaras) {
    nlohmann::json lista = nlohmann::json::array();
    for (const IndiceEscenas::Entrada& e : indice.escenas) {
        lista.push_back(
            {{"id", e.id}, {"nombre", e.nombre}, {"camaraActivaId", camaraDe(camaras, e.id)}});
    }
    return {{"version", kVersion},
            {"inicial", IndiceEscenas::inicial(indice).id},
            {"escenas", lista}};
}

bool leerExportado(const std::string& carpetaScenes, Catalogo& out, std::string& error) {
    out = {};
    const std::string base = conBarra(carpetaScenes);
    std::error_code ec;
    const std::string rutaIndice = base + kArchivoExportado;
    if (!fs::exists(rutaIndice, ec)) {
        const std::string bbdd = base + "Scene.db";
        if (!fs::exists(bbdd, ec)) {
            error = "no hay escenas en " + carpetaScenes;
            return false;
        }
        out.actual = IndiceEscenas::kIdPrincipal;
        out.escenas.push_back({IndiceEscenas::kIdPrincipal, IndiceEscenas::kNombrePrincipal,
                               bbdd, base + "SceneDir", -1});
        return true;
    }

    nlohmann::json j;
    try {
        std::ifstream in(rutaIndice);
        j = nlohmann::json::parse(in);
    } catch (const std::exception& e) {
        error = std::string("Escenas.json ilegible: ") + e.what();
        return false;
    }
    if (!j.is_object() || !j.contains("escenas") || !j["escenas"].is_array()) {
        error = "Escenas.json sin lista de escenas";
        return false;
    }
    for (const auto& item : j["escenas"]) {
        if (!item.is_object()) continue;
        const std::string id = textoDe(item, "id");
        const std::string nombre = textoDe(item, "nombre");
        if (!idValido(id) || nombre.empty()) continue;
        Escena e;
        e.id = id;
        e.nombre = nombre;
        e.rutaBBDD = base + id + "/Scene.db";
        e.rutaDir = base + id + "/SceneDir";
        if (item.contains("camaraActivaId") && item["camaraActivaId"].is_number_integer())
            e.camaraActivaId = item["camaraActivaId"].get<int>();
        out.escenas.push_back(e);
    }
    if (out.escenas.empty()) {
        error = "Escenas.json no tiene escenas validas";
        return false;
    }
    const std::string inicial = textoDe(j, "inicial");
    const bool existe = std::any_of(out.escenas.begin(), out.escenas.end(),
                                    [&](const Escena& e) { return e.id == inicial; });
    out.actual = existe ? inicial : out.escenas.front().id;
    return true;
}

} // namespace CatalogoEscenasJuego
