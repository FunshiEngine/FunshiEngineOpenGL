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
#ifndef ASSETS_TILESET_H
#define ASSETS_TILESET_H

#include <cstdint>
#include <string>
#include <vector>

// Forma de colision configurable por tipo de tile.
// Las coordenadas estan normalizadas en [0, 1] dentro del tile con origen
// arriba-izquierda (x: izquierda a derecha, y: arriba a abajo).
enum class TipoColisionTile : std::uint8_t {
    Ninguna = 0,
    CajaCompleta = 1,
    Rectangulo = 2,
    Poligono = 3,
};

struct PuntoColisionTile {
    float x = 0.0f;
    float y = 0.0f;
};

struct ColisionTile {
    TipoColisionTile tipo = TipoColisionTile::Ninguna;
    float minX = 0.0f;
    float minY = 0.0f;
    float maxX = 1.0f;
    float maxY = 1.0f;
    std::vector<PuntoColisionTile> vertices;

    bool tieneColision() const {
        if (tipo == TipoColisionTile::Ninguna) return false;
        if (tipo == TipoColisionTile::Rectangulo)
            return maxX > minX + 1e-4f && maxY > minY + 1e-4f;
        if (tipo == TipoColisionTile::Poligono) return vertices.size() >= 3;
        return true;
    }
};

// Metadatos de un tileset para el componente Tilemap: una imagen (atlas) con una
// grilla regular de tiles y definicion de colision por tipo de tile.
//
// Se cargan de un JSON compatible con el export JSON de Tiled (subset): campos
// "image", "imagewidth", "imageheight", "tilewidth", "tileheight", "margin",
// "spacing", "columns", "tilecount" y "tiles" (con "properties" donde el nombre
// "solid" marca el tile como colisionable, y opcionalmente "collision" con
// forma personalizada: rectangulo o poligono). El struct no depende de OpenGL:
// los tests headless lo construyen y lo verifican sin contexto grafico.
struct Tileset {
    // Ruta de la imagen relativa al archivo del tileset (semantica de Tiled).
    std::string rutaImagen;
    int imageWidth = 0;
    int imageHeight = 0;
    int tileWidth = 0;
    int tileHeight = 0;
    int margin = 0;
    int spacing = 0;
    int columns = 0;
    int rows = 0;
    int tileCount = 0;
    // Un byte por id de tile (0..tileCount-1): 1 si el tile es solido.
    std::vector<std::uint8_t> solido;
    // Forma de colision detallada por id de tile (0..tileCount-1).
    std::vector<ColisionTile> colisiones;

    bool esValido() const {
        return imageWidth > 0 && imageHeight > 0 && tileWidth > 0 &&
               tileHeight > 0 && columns > 0 && rows > 0;
    }

    // El id de tile es 1-based (0 = celda vacia, convencion de Tiled); los
    // vectores internos son 0-based, por eso se resta uno.
    bool esSolido(std::uint32_t id) const {
        if (id == 0) return false;
        const std::uint32_t indice = id - 1;
        if (indice < colisiones.size() && colisiones[indice].tieneColision()) return true;
        return indice < solido.size() && solido[indice] != 0;
    }

    ColisionTile colisionDe(std::uint32_t id) const {
        if (id == 0) return {};
        const std::uint32_t indice = id - 1;
        if (indice < colisiones.size() && colisiones[indice].tipo != TipoColisionTile::Ninguna)
            return colisiones[indice];
        if (indice < solido.size() && solido[indice] != 0) {
            ColisionTile caja;
            caja.tipo = TipoColisionTile::CajaCompleta;
            return caja;
        }
        return {};
    }

    void fijarColision(std::uint32_t id, const ColisionTile& col) {
        if (id == 0 || tileCount <= 0) return;
        const std::uint32_t indice = id - 1;
        if (indice >= static_cast<std::uint32_t>(tileCount)) return;
        if (colisiones.size() < static_cast<std::size_t>(tileCount))
            colisiones.resize(static_cast<std::size_t>(tileCount));
        if (solido.size() < static_cast<std::size_t>(tileCount))
            solido.resize(static_cast<std::size_t>(tileCount), 0);
        colisiones[indice] = col;
        solido[indice] = col.tieneColision() ? 1 : 0;
    }

    // Region UV [u0, v0, u1, v1] del tile con la orientacion de la textura tal
    // como la sube el motor (stb la carga espejada en vertical: v=0 es el borde
    // inferior de la imagen). El id es 1-based (0 = celda vacia, convencion de
    // Tiled): se resta uno para indexar la grilla del atlas. Aplica un inset de
    // medio texel para que el muestreo con mipmaps no absorba el tile vecino.
    void uvDeTile(std::uint32_t id, float out[4]) const;

    // Ruta absoluta de la imagen a partir de la ruta absoluta del archivo del
    // tileset (la imagen del JSON es relativa al propio tileset).
    std::string rutaImagenAbsoluta(const std::string& rutaTilesetAbs) const;
};

// Carga un tileset desde el JSON en 'rutaAbsoluta'. Devuelve false y describe el
// motivo en 'error' si el archivo no abre o le faltan campos obligatorios.
bool cargarTilesetDesdeJson(const std::string& rutaAbsoluta, Tileset& out,
                            std::string& error);

// Guarda el tileset (incluyendo colisiones por tile) en 'rutaAbsoluta',
// conservando campos existentes del JSON si el archivo ya existe.
bool guardarTilesetAJson(const std::string& rutaAbsoluta, const Tileset& tileset,
                         std::string& error);

#endif
