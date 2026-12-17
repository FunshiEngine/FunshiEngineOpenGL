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
#include "Tileset.h"
#include "../../Diagnosticos/RegistroDiagnosticos.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <utility>

#include <nlohmann/json.hpp>

namespace {
// El tipo de los campos numericos del JSON de Tiled es entero. Una entrada de
// otro tipo o ausente se resuelve con el valor por defecto (0 = "recalcular").
int leerEntero(const nlohmann::json& objeto, const char* campo, int porDefecto) {
    if (!objeto.contains(campo)) return porDefecto;
    const nlohmann::json& valor = objeto[campo];
    if (!valor.is_number_integer()) return porDefecto;
    return valor.get<int>();
}
float acotarUnitario(float v) { return std::clamp(v, 0.0f, 1.0f); }

ColisionTile leerColisionJson(const nlohmann::json& colObj) {
    ColisionTile col;
    if (!colObj.is_object()) return col;
    const std::string tipo =
        (colObj.contains("type") && colObj["type"].is_string())
            ? colObj["type"].get<std::string>()
            : std::string();
    if (tipo == "full") {
        col.tipo = TipoColisionTile::CajaCompleta;
    } else if (tipo == "rect" && colObj.contains("rect") &&
               colObj["rect"].is_array() && colObj["rect"].size() >= 4) {
        const auto& r = colObj["rect"];
        if (r[0].is_number() && r[1].is_number() && r[2].is_number() && r[3].is_number()) {
            const float x0 = acotarUnitario(r[0].get<float>());
            const float y0 = acotarUnitario(r[1].get<float>());
            const float x1 = acotarUnitario(r[2].get<float>());
            const float y1 = acotarUnitario(r[3].get<float>());
            col.minX = std::min(x0, x1);
            col.maxX = std::max(x0, x1);
            col.minY = std::min(y0, y1);
            col.maxY = std::max(y0, y1);
            col.tipo = TipoColisionTile::Rectangulo;
        }
    } else if (tipo == "polygon" && colObj.contains("points") &&
               colObj["points"].is_array()) {
        for (const auto& pt : colObj["points"]) {
            if (!pt.is_array() || pt.size() < 2) continue;
            if (!pt[0].is_number() || !pt[1].is_number()) continue;
            if (col.vertices.size() >= 8) break;
            col.vertices.push_back(
                {acotarUnitario(pt[0].get<float>()), acotarUnitario(pt[1].get<float>())});
        }
        if (col.vertices.size() >= 3) col.tipo = TipoColisionTile::Poligono;
    }
    return col;
}
} // namespace

void Tileset::uvDeTile(std::uint32_t id, float out[4]) const {
    out[0] = 0.0f; out[1] = 0.0f; out[2] = 1.0f; out[3] = 1.0f;
    if (!esValido()) return;
    // id 1-based (0 = vacio): el indice real en la grilla es id - 1.
    if (id == 0 || id > static_cast<std::uint32_t>(tileCount)) return;
    const std::uint32_t indice = id - 1;

    const std::uint32_t col = indice % static_cast<std::uint32_t>(columns);
    const std::uint32_t fila = indice / static_cast<std::uint32_t>(columns);
    const float invW = 1.0f / static_cast<float>(imageWidth);
    const float invH = 1.0f / static_cast<float>(imageHeight);
    const float pasoX = static_cast<float>(tileWidth + spacing);
    const float pasoY = static_cast<float>(tileHeight + spacing);
    const float margen = static_cast<float>(margin);

    const float x0 = margen + static_cast<float>(col) * pasoX;
    const float y0 = margen + static_cast<float>(fila) * pasoY;

    float u0 = x0 * invW;
    float u1 = (x0 + static_cast<float>(tileWidth)) * invW;
    // La imagen se sube invertida en vertical (flip on load), por eso el borde
    // inferior del tile en la imagen corresponde a una v menor.
    float v1 = 1.0f - (y0 * invH);
    float v0 = 1.0f - ((y0 + static_cast<float>(tileHeight)) * invH);

    const float insetU = 0.5f * invW;
    const float insetV = 0.5f * invH;
    if (u1 - u0 > 2.0f * insetU) { u0 += insetU; u1 -= insetU; }
    if (v1 - v0 > 2.0f * insetV) { v0 += insetV; v1 -= insetV; }

    out[0] = u0; out[1] = v0; out[2] = u1; out[3] = v1;
}

std::string Tileset::rutaImagenAbsoluta(const std::string& rutaTilesetAbs) const {
    if (rutaImagen.empty()) return std::string();
    const std::filesystem::path base =
        std::filesystem::path(rutaTilesetAbs).parent_path();
    return (base / rutaImagen).string();
}

bool cargarTilesetDesdeJson(const std::string& rutaAbsoluta, Tileset& out,
                            std::string& error) {
    error.clear();
    std::ifstream archivo(rutaAbsoluta, std::ios::binary);
    if (!archivo.is_open()) {
        error = "no se pudo abrir el tileset";
        return false;
    }

    nlohmann::json raiz;
    try {
        archivo >> raiz;
    } catch (const std::exception& e) {
        error = std::string("JSON invalido: ") + e.what();
        registrarExcepcionDiagnostica(
            "Assets/Tileset", e, NivelDiagnostico::Advertencia,
            "tileset:" + rutaAbsoluta);
        return false;
    }
    if (!raiz.is_object()) {
        error = "el tileset no es un objeto JSON";
        return false;
    }

    Tileset t;
    if (raiz.contains("image") && raiz["image"].is_string())
        t.rutaImagen = raiz["image"].get<std::string>();
    if (t.rutaImagen.empty()) {
        error = "el tileset no declara 'image'";
        return false;
    }

    t.imageWidth = leerEntero(raiz, "imagewidth", 0);
    t.imageHeight = leerEntero(raiz, "imageheight", 0);
    t.tileWidth = leerEntero(raiz, "tilewidth", 0);
    t.tileHeight = leerEntero(raiz, "tileheight", 0);
    t.margin = leerEntero(raiz, "margin", 0);
    t.spacing = leerEntero(raiz, "spacing", 0);

    if (t.imageWidth <= 0 || t.imageHeight <= 0) {
        error = "faltan 'imagewidth'/'imageheight' positivos";
        return false;
    }
    if (t.tileWidth <= 0 || t.tileHeight <= 0) {
        error = "faltan 'tilewidth'/'tileheight' positivos";
        return false;
    }
    if (t.margin < 0 || t.spacing < 0) {
        error = "'margin'/'spacing' no pueden ser negativos";
        return false;
    }

    const int pasoX = t.tileWidth + t.spacing;
    const int pasoY = t.tileHeight + t.spacing;
    int columnas = leerEntero(raiz, "columns", 0);
    if (columnas <= 0)
        columnas = (t.imageWidth - 2 * t.margin + t.spacing) / pasoX;
    int filas = (t.imageHeight - 2 * t.margin + t.spacing) / pasoY;
    if (columnas <= 0 || filas <= 0) {
        error = "la grilla del tileset no tiene celdas (revisar margen/spacing)";
        return false;
    }
    t.columns = columnas;
    t.rows = filas;

    int total = leerEntero(raiz, "tilecount", 0);
    if (total <= 0 || total > columnas * filas) total = columnas * filas;
    t.tileCount = total;
    t.solido.assign(static_cast<std::size_t>(total), 0);
    t.colisiones.assign(static_cast<std::size_t>(total), ColisionTile{});

    if (raiz.contains("tiles") && raiz["tiles"].is_array()) {
        for (const nlohmann::json& tile : raiz["tiles"]) {
            if (!tile.is_object() || !tile.contains("id")) continue;
            const int id = leerEntero(tile, "id", -1);
            if (id < 0 || id >= total) continue;

            ColisionTile col;
            bool tieneColisionExplicita = false;
            if (tile.contains("collision") && tile["collision"].is_object()) {
                col = leerColisionJson(tile["collision"]);
                tieneColisionExplicita = true;
            }
            if (!tieneColisionExplicita) {
                bool solido = false;
                if (tile.contains("properties") && tile["properties"].is_array()) {
                    for (const nlohmann::json& prop : tile["properties"]) {
                        if (!prop.is_object() || !prop.contains("name")) continue;
                        if (!prop["name"].is_string()) continue;
                        if (prop["name"].get<std::string>() != "solid") continue;
                        if (!prop.contains("value")) continue;
                        const nlohmann::json& v = prop["value"];
                        if (v.is_boolean())
                            solido = v.get<bool>();
                        else if (v.is_number())
                            solido = v.get<double>() != 0.0;
                        else if (v.is_string())
                            solido = (v.get<std::string>() == "true");
                    }
                }
                if (solido) col.tipo = TipoColisionTile::CajaCompleta;
            }
            t.colisiones[static_cast<std::size_t>(id)] = col;
            t.solido[static_cast<std::size_t>(id)] = col.tieneColision() ? 1 : 0;
        }
    }

    out = std::move(t);
    return true;
}

bool guardarTilesetAJson(const std::string& rutaAbsoluta, const Tileset& tileset,
                         std::string& error) {
    error.clear();
    if (rutaAbsoluta.empty() || !tileset.esValido()) {
        error = "tileset o ruta invalidos";
        return false;
    }

    nlohmann::json raiz = nlohmann::json::object();
    {
        std::ifstream existente(rutaAbsoluta, std::ios::binary);
        if (existente.is_open()) {
            try {
                nlohmann::json leido;
                existente >> leido;
                if (leido.is_object()) raiz = std::move(leido);
            } catch (...) {
                raiz = nlohmann::json::object();
            }
        }
    }

    raiz["image"] = tileset.rutaImagen;
    raiz["imagewidth"] = tileset.imageWidth;
    raiz["imageheight"] = tileset.imageHeight;
    raiz["tilewidth"] = tileset.tileWidth;
    raiz["tileheight"] = tileset.tileHeight;
    raiz["margin"] = tileset.margin;
    raiz["spacing"] = tileset.spacing;
    raiz["columns"] = tileset.columns;
    raiz["tilecount"] = tileset.tileCount;

    nlohmann::json arrTiles = nlohmann::json::array();
    for (int id = 1; id <= tileset.tileCount; ++id) {
        const ColisionTile col = tileset.colisionDe(static_cast<std::uint32_t>(id));
        if (!col.tieneColision()) continue;

        nlohmann::json entry = nlohmann::json::object();
        entry["id"] = id - 1;
        entry["properties"] = nlohmann::json::array(
            {nlohmann::json{{"name", "solid"}, {"type", "bool"}, {"value", true}}});

        nlohmann::json colJson = nlohmann::json::object();
        switch (col.tipo) {
            case TipoColisionTile::CajaCompleta:
                colJson["type"] = "full";
                break;
            case TipoColisionTile::Rectangulo:
                colJson["type"] = "rect";
                colJson["rect"] = {col.minX, col.minY, col.maxX, col.maxY};
                break;
            case TipoColisionTile::Poligono: {
                colJson["type"] = "polygon";
                nlohmann::json pts = nlohmann::json::array();
                for (const PuntoColisionTile& p : col.vertices) {
                    pts.push_back(nlohmann::json::array({p.x, p.y}));
                }
                colJson["points"] = std::move(pts);
                break;
            }
            case TipoColisionTile::Ninguna:
                break;
        }
        entry["collision"] = std::move(colJson);
        arrTiles.push_back(std::move(entry));
    }
    raiz["tiles"] = std::move(arrTiles);

    std::ofstream salida(rutaAbsoluta, std::ios::binary | std::ios::trunc);
    if (!salida.is_open()) {
        error = "no se pudo escribir el tileset";
        return false;
    }
    salida << raiz.dump(2) << '\n';
    return static_cast<bool>(salida);
}
