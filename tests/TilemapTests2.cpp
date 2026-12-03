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
// Tilemap, segunda parte: imagen usada directo como tileset y borrado de una
// seleccion de celdas del pincel (Ctrl+D) como un solo comando.

#include "TilemapTestsDetalle.h"

#include <fstream>

#include "../FunshiEngineGL/src/Assets/Tiles/TilesetDesdeImagen.h"
#include "../FunshiEngineGL/src/Scenes/Editor/HerramientaTilemap.h"

void tilesetDesdeImagen(const std::string& base) {
    const std::string imagen = base + "/atlas.png";
    std::ofstream(imagen, std::ios::binary) << "no hace falta que sea un png de verdad";
    std::string rutaTileset;
    std::string error;
    CHECK(escribirTilesetDesdeImagen(imagen, 128, 64, 32, 32, rutaTileset, error),
          "una imagen de 128x64 con tiles de 32 genera su tileset");
    CHECK(rutaTileset == base + "/atlas.tileset.json", "el tileset queda al lado de la imagen");
    Tileset ts;
    CHECK(cargarTilesetDesdeJson(rutaTileset, ts, error), "el tileset generado se carga como cualquier .json");
    CHECK(ts.columns == 4 && ts.rows == 2 && ts.tileCount == 8 && ts.tileWidth == 32 &&
              ts.rutaImagen == "atlas.png",
          "la grilla del tileset sale de las medidas de la imagen y del tile");
    CHECK(!escribirTilesetDesdeImagen(imagen, 16, 16, 32, 32, rutaTileset, error) && !error.empty(),
          "una imagen mas chica que un tile se rechaza con su motivo");
}

void borrarSeleccionDeCeldas(const std::string& rutaTileset) {
    SceneRegistry registro;
    auto objeto = GameObjectFactory::createSimpleObject(registro.getRoot(), "Mapa");
    auto componente = std::make_unique<Tilemap>();
    Tilemap* t = componente.get();
    t->setRutaTileset(rutaTileset);
    t->agregarCapa("Suelo", 4, 4, false);
    for (int y = 0; y < 4; ++y)
        for (int x = 0; x < 4; ++x) PincelTilemap::pintar(*t, 0, {x, y}, 1);
    objeto->addComponent(std::move(componente));
    GameObject* enEscena = registro.createObject(std::move(objeto), nullptr);

    HerramientaTilemap pincel;
    pincel.setCapa(0);
    GestorComandos comandos;
    CHECK(!pincel.borrarSeleccion(enEscena, &registro, &comandos),
          "sin seleccion, Ctrl+D no borra tiles");
    pincel.setSeleccion({2, 2}, {1, 1});  // esquinas en cualquier orden
    CHECK(pincel.borrarSeleccion(enEscena, &registro, &comandos), "la seleccion se borra");
    CHECK(t->tileEn(0, 1, 1) == 0 && t->tileEn(0, 2, 2) == 0 && t->tileEn(0, 2, 1) == 0,
          "se borran todas las celdas del rectangulo seleccionado");
    CHECK(t->tileEn(0, 0, 0) == 1 && t->tileEn(0, 3, 3) == 1, "las celdas fuera de la seleccion quedan");
    CHECK(!pincel.haySeleccion(), "borrar suelta la seleccion");
    comandos.deshacer();
    CHECK(t->tileEn(0, 1, 1) == 1 && t->tileEn(0, 2, 2) == 1, "Ctrl+Z devuelve la seleccion borrada entera");
}
