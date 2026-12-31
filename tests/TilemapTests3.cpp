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
// contexto grafico no toca la shape ni la revision que mira sincronizar.

#include "TilemapTestsDetalle.h"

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

    // Un tile nuevo: el dibujo no adelanta la sincronizacion de la shape.
    tm->pintar(capa, 0, 1, 3);
    col->dibujarCollider(rojo);
    CHECK(col->getCollisionShape() == shape,
          "dibujar tras pintar no cambia la shape hasta sincronizar");
    CHECK(col->sincronizar(), "sincronizar ve el tile nuevo aunque ya se haya dibujado");
    auto* nueva = TiposShapeBullet::comoCompuesta(col->getCollisionShape());
    CHECK(nueva && nueva->getNumChildShapes() == 2,
          "tras sincronizar la shape tiene el tramo y el tile nuevo");
}
