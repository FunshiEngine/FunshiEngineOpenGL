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
#include "TilesetDesdeImagen.h"

#include <filesystem>
#include <fstream>

#include <nlohmann/json.hpp>

namespace fs = std::filesystem;

std::string rutaTilesetDeImagen(const std::string& rutaImagen) {
    fs::path ruta(rutaImagen);
    ruta.replace_extension(".tileset.json");
    return ruta.string();
}

bool escribirTilesetDesdeImagen(const std::string& rutaImagen, int anchoImagen, int altoImagen,
                                int anchoTile, int altoTile, std::string& rutaTileset,
                                std::string& error) {
    if (anchoTile <= 0 || altoTile <= 0 || anchoImagen < anchoTile || altoImagen < altoTile) {
        error = "la imagen es mas chica que un tile";
        return false;
    }
    const int columnas = anchoImagen / anchoTile;
    const int filas = altoImagen / altoTile;

    nlohmann::json tileset;
    // Ruta de la imagen relativa al tileset (semantica de Tiled): estan juntos.
    tileset["image"] = fs::path(rutaImagen).filename().string();
    tileset["imagewidth"] = anchoImagen;
    tileset["imageheight"] = altoImagen;
    tileset["tilewidth"] = anchoTile;
    tileset["tileheight"] = altoTile;
    tileset["margin"] = 0;
    tileset["spacing"] = 0;
    tileset["columns"] = columnas;
    tileset["tilecount"] = columnas * filas;
    tileset["tiles"] = nlohmann::json::array();

    rutaTileset = rutaTilesetDeImagen(rutaImagen);
    std::ofstream salida(rutaTileset, std::ios::binary | std::ios::trunc);
    if (!salida) {
        error = "no se pudo escribir " + rutaTileset;
        return false;
    }
    salida << tileset.dump(2) << '\n';
    return static_cast<bool>(salida);
}
