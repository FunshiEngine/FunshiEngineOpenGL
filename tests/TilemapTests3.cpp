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
// Tilemap, tercera parte: el dibujo de depuracion del TilemapCollider sin
// contexto grafico no toca la shape ni la revision que mira sincronizar, y sus
// lineas se arman de nuevo solo cuando cambian el Tilemap, su revision o el
// color del trazo.

#include "TilemapTestsDetalle.h"
#include "../FunshiEngineGL/src/Rendering/Lineas/LineBuilder.h"

#include <vector>

namespace {

std::vector<float> copiaLineas(const LineBuilder* lineas) {
    if (!lineas || !lineas->vertices()) return {};
    return std::vector<float>(lineas->vertices(),
                              lineas->vertices() + lineas->bytes() / sizeof(float));
}

// Color del primer vertice de las lineas (floats 8..11 del vertice).
bool primerColorEs(const LineBuilder* lineas, const float rgba[4]) {
    if (!lineas || lineas->vacio()) return false;
    for (int i = 0; i < 4; ++i)
        if (lineas->vertices()[8 + i] != rgba[i]) return false;
    return true;
}

}  // namespace

void dibujoDepuracionTilemapCollider(const std::string& rutaTileset) {
    auto obj = GameObjectFactory::createSimpleObject(nullptr, "MapaDepuracion");
    obj->addComponent(std::unique_ptr<Component>(new Tilemap()));
    Tilemap* tm = obj->getComponent<Tilemap>();
    tm->setRutaTileset(rutaTileset);
    const int capa = tm->agregarCapa("Solidos", 4, 2, true);
    // Fila 0: un tramo de tres tiles solidos (x=0..2).
    tm->pintar(capa, 0, 0, 3);
    tm->pintar(capa, 1, 0, 3);
    tm->pintar(capa, 2, 0, 3);

    obj->addComponent(std::unique_ptr<Component>(
        new TilemapCollider(5.0f, obj->getComponent<Transform>(), obj.get())));
    TilemapCollider* col = obj->getComponent<TilemapCollider>();
    col->sincronizar();
    btCollisionShape* shape = col->getCollisionShape();
    auto* compuesta = TiposShapeBullet::comoCompuesta(shape);
    CHECK(compuesta && compuesta->getNumChildShapes() == 1,
          "el tramo de tres tiles es una sola caja");

    const float rojo[4] = {1.0f, 0.0f, 0.0f, 1.0f};
    col->dibujarCollider(rojo);
    col->dibujarCollider(rojo);
    col->dibujarCollider(nullptr);
    CHECK(col->getCollisionShape() == shape, "dibujar el collider no rehace la shape");
    CHECK(!col->sincronizar(), "dibujar el collider no cambia lo que ve sincronizar");

    // Una caja: 12 aristas. Con el mismo color las lineas no cambian.
    col->dibujarCollider(rojo);
    const LineBuilder* lineas = col->lineasDepuracion();
    CHECK(lineas && lineas->cantidadSegmentos() == 12, "el tramo se dibuja con las 12 aristas de su caja");
    CHECK(primerColorEs(lineas, rojo), "las lineas usan el color pedido");
    const std::vector<float> primeras = copiaLineas(lineas);
    col->dibujarCollider(rojo);
    CHECK(copiaLineas(col->lineasDepuracion()) == primeras,
          "con la misma revision y el mismo color las lineas son las mismas");
    const float azul[4] = {0.0f, 0.0f, 1.0f, 1.0f};
    col->dibujarCollider(azul);
    CHECK(primerColorEs(col->lineasDepuracion(), azul) &&
              col->lineasDepuracion()->cantidadSegmentos() == 12,
          "otro color arma las lineas de nuevo con ese color");

    // Un tile nuevo: el dibujo no adelanta la sincronizacion de la shape.
    tm->pintar(capa, 0, 1, 3);
    col->dibujarCollider(rojo);
    CHECK(col->getCollisionShape() == shape,
          "dibujar tras pintar no cambia la shape hasta sincronizar");
    CHECK(col->lineasDepuracion()->cantidadSegmentos() == 24,
          "el dibujo ve el tile nuevo en cuanto cambia la revision: dos cajas");
    CHECK(col->sincronizar(), "sincronizar ve el tile nuevo aunque ya se haya dibujado");
    auto* nueva = TiposShapeBullet::comoCompuesta(col->getCollisionShape());
    CHECK(nueva && nueva->getNumChildShapes() == 2,
          "tras sincronizar la shape tiene el tramo y el tile nuevo");

    // Otro Tilemap con la misma revision que el anterior: la clave incluye el
    // Tilemap, asi que el dibujo no reutiliza las lineas viejas.
    col->dibujarCollider(rojo);
    const std::uint64_t revisionVieja = tm->revision();
    obj->deleteComponent(tm);
    obj->addComponent(std::unique_ptr<Component>(new Tilemap()));
    Tilemap* otro = obj->getComponent<Tilemap>();
    otro->setRutaTileset(rutaTileset);
    const int capaOtra = otro->agregarCapa("Solidos", 4, 2, true);
    for (int i = 0; otro->revision() < revisionVieja; ++i)
        otro->pintar(capaOtra, 3, 1, (i % 2 == 0) ? 1u : 0u);
    CHECK(otro->revision() == revisionVieja, "el Tilemap nuevo llega a la misma revision");
    col->dibujarCollider(rojo);
    CHECK(col->lineasDepuracion()->vacio(),
          "con otro Tilemap sin tiles solidos no quedan las lineas del anterior");
}
