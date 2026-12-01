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
#ifndef ASSETS_TILESETDESDEIMAGEN_H
#define ASSETS_TILESETDESDEIMAGEN_H

#include <string>

// Usar una imagen (PNG, JPG...) directamente como tileset: se escribe al lado
// de la imagen un tileset JSON (el mismo subset de Tiled que lee
// cargarTilesetDesdeJson) con la grilla de tiles del tamano pedido. Asi el
// Tilemap sigue cargando siempre un .json y no hay dos caminos de carga.
//
// Las medidas de la imagen entran como parametro (quien llama las lee con
// stbi_info): la funcion no decodifica imagenes y se prueba sin archivos de
// imagen reales.

// <imagen sin extension>.tileset.json, al lado de la imagen.
std::string rutaTilesetDeImagen(const std::string& rutaImagen);

// Escribe el tileset de la imagen. Devuelve false (y el motivo en error) si las
// medidas no alcanzan para un tile o si no se pudo escribir el archivo.
bool escribirTilesetDesdeImagen(const std::string& rutaImagen, int anchoImagen, int altoImagen,
                                int anchoTile, int altoTile, std::string& rutaTileset,
                                std::string& error);

#endif
