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

void transformPorCapa(const std::string& base, const std::string& rutaTileset) {
    Tilemap mapa;
    mapa.setRutaTileset(rutaTileset);
    const int c0 = mapa.agregarCapa("Fondo", 2, 2, false);
    const int c1 = mapa.agregarCapa("Decor", 2, 2, true);
    mapa.pintar(c0, 0, 0, 1);
    mapa.pintar(c1, 0, 0, 1);

    mapa.setCapaPosicion(c0, 3.0f, -2.0f, -0.5f);
    mapa.setCapaEscala(c0, 2.0f, 2.0f);
    mapa.setCapaPosicion(c1, 10.0f, 5.0f, 0.25f);
    mapa.setCapaRotacionZ(c1, 90.0f);
    mapa.setCapaEscala(c1, 1.5f, 0.5f);

    Mesh malla;
    CHECK(mapa.construirGeometria(malla) && malla.vertices.size() == 8,
          "construirGeometria incluye ambas capas con transform independiente");
    // Vertice 0 de c0 corresponde a local (0, -1, 0) -> escala (0, -2) + pos (3, -2, -0.5) = (3, -4, -0.5)
    CHECK(std::fabs(malla.vertices[0].x - 3.0f) < 1e-4f &&
              std::fabs(malla.vertices[0].y - (-4.0f)) < 1e-4f &&
              std::fabs(malla.vertices[0].z - (-0.5f)) < 1e-4f,
          "la capa 0 aplica su propia posicion y escala a los vertices");
    // Vertice 4 de c1 corresponde a local (0, -1, 0) -> escala (0, -0.5) -> rot 90 deg (0.5, 0) + pos (10, 5, 0.25)
    CHECK(std::fabs(malla.vertices[4].x - 10.5f) < 1e-4f &&
              std::fabs(malla.vertices[4].y - 5.0f) < 1e-4f &&
              std::fabs(malla.vertices[4].z - 0.25f) < 1e-4f,
          "la capa 1 aplica su propia posicion, rotacion Z y escala a los vertices");

    const std::string archivo = base + "/tilemap_capas_transform.bin";
    {
        std::ofstream out(archivo, std::ios::binary);
        mapa.saveComponent(&out);
    }
    Tilemap recargado;
    {
        std::ifstream in(archivo, std::ios::binary);
        recargado.loadComponent(&in);
    }
    const CapaTilemap* rc0 = recargado.capa(0);
    const CapaTilemap* rc1 = recargado.capa(1);
    CHECK(rc0 && rc1 &&
              std::fabs(rc0->posicion[0] - 3.0f) < 1e-5f &&
              std::fabs(rc0->posicion[1] - (-2.0f)) < 1e-5f &&
              std::fabs(rc0->posicion[2] - (-0.5f)) < 1e-5f &&
              std::fabs(rc0->escala[0] - 2.0f) < 1e-5f &&
              std::fabs(rc1->posicion[0] - 10.0f) < 1e-5f &&
              std::fabs(rc1->rotacionZ - 90.0f) < 1e-5f &&
              std::fabs(rc1->escala[0] - 1.5f) < 1e-5f &&
              std::fabs(rc1->escala[1] - 0.5f) < 1e-5f,
          "el transform local de cada capa sobrevive la serializacion y recarga");
}

void colisionesDinamicasPorTile(const std::string& base, const std::string& rutaTileset) {
    // Copiar el tileset de prueba para no mutar el compartido por otros tests.
    const std::string rutaCopia = base + "/tileset_dinamico.json";
    {
        std::ifstream in(rutaTileset, std::ios::binary);
        std::ofstream out(rutaCopia, std::ios::binary | std::ios::trunc);
        out << in.rdbuf();
    }

    auto obj = GameObjectFactory::createSimpleObject(nullptr, "MapaDinamico");
    obj->addComponent(std::unique_ptr<Component>(new Tilemap()));
    Tilemap* tm = obj->getComponent<Tilemap>();
    tm->setRutaTileset(rutaCopia);
    const int capa = tm->agregarCapa("Col", 4, 2, true);

    obj->addComponent(std::unique_ptr<Component>(
        new TilemapCollider(5.0f, obj->getComponent<Transform>(), obj.get())));
    TilemapCollider* col = obj->getComponent<TilemapCollider>();

    // Asignar colision de rectangulo al tile 1 y poligono (rampa) al tile 2.
    ColisionTile rect;
    rect.tipo = TipoColisionTile::Rectangulo;
    rect.minX = 0.0f;
    rect.minY = 0.5f;
    rect.maxX = 1.0f;
    rect.maxY = 1.0f;
    CHECK(tm->fijarColisionTile(1, rect, true), "se asigna rectangulo al tile 1 y se guarda en JSON");

    ColisionTile rampa;
    rampa.tipo = TipoColisionTile::Poligono;
    rampa.vertices = {{0.0f, 1.0f}, {1.0f, 0.0f}, {1.0f, 1.0f}};
    CHECK(tm->fijarColisionTile(2, rampa, true), "se asigna poligono rampa al tile 2 y se guarda en JSON");

    // Verificar persistencia al recargar el .tileset.json desde disco.
    Tileset recargado;
    std::string error;
    CHECK(cargarTilesetDesdeJson(rutaCopia, recargado, error),
          "el tileset guardado con colisiones dinamicas se recarga sin error");
    const ColisionTile c1 = recargado.colisionDe(1);
    const ColisionTile c2 = recargado.colisionDe(2);
    CHECK(c1.tipo == TipoColisionTile::Rectangulo &&
              std::fabs(c1.minY - 0.5f) < 1e-4f && std::fabs(c1.maxY - 1.0f) < 1e-4f,
          "el rectangulo del tile 1 sobrevive la recarga JSON");
    CHECK(c2.tipo == TipoColisionTile::Poligono && c2.vertices.size() == 3 &&
              std::fabs(c2.vertices[1].x - 1.0f) < 1e-4f &&
              std::fabs(c2.vertices[1].y - 0.0f) < 1e-4f,
          "el poligono rampa del tile 2 sobrevive la recarga JSON");

    // Pintar los tiles y verificar sincronizar() + formas Bullet generadas.
    tm->pintar(capa, 0, 0, 1);  // rectangulo
    tm->pintar(capa, 1, 0, 2);  // poligono
    CHECK(col->sincronizar(), "sincronizar detecta cambios de revision del Tilemap");
    CHECK(!col->sincronizar(), "una segunda llamada sin cambios no invalida de nuevo");

    auto* comp = TiposShapeBullet::comoCompuesta(col->getCollisionShape());
    CHECK(comp && comp->getNumChildShapes() == 2,
          "la shape compuesta tiene 2 formas (1 caja rectangulo + 1 convex hull poligono)");
    if (comp && comp->getNumChildShapes() == 2) {
        auto* caja = TiposShapeBullet::comoCaja(comp->getChildShape(0));
        CHECK(caja != nullptr && std::fabs(caja->getHalfExtentsWithMargin().y() - 0.25f) < 0.05f,
              "el rectangulo media-altura produce una btBoxShape de mitad Y = 0.25");
        CHECK(comp->getChildShape(1)->getShapeType() == CONVEX_HULL_SHAPE_PROXYTYPE,
              "el poligono produce un btConvexHullShape");
    }

    // Quitar colision del tile 1 dinamicamente actualiza revision y reduce shapes a 1.
    ColisionTile ninguna;
    ninguna.tipo = TipoColisionTile::Ninguna;
    CHECK(tm->fijarColisionTile(1, ninguna, true), "quitar colision del tile 1 se persiste");
    CHECK(col->sincronizar(), "sincronizar detecta la edicion de colision del tile");
    auto* comp2 = TiposShapeBullet::comoCompuesta(col->getCollisionShape());
    CHECK(comp2 && comp2->getNumChildShapes() == 1,
          "al quitar colision al tile 1 queda solo la forma del poligono");
}
