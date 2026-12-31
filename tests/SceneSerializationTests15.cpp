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
// Dibujo de depuracion del MallaCollider sin contexto grafico: el wireframe
// sale del casco convexo de la shape, dibujarlo no la rehace y sus lineas se
// arman de nuevo solo cuando cambian la shape o el color del trazo.
#include "SceneSerializationTestsDetalle.h"

#include "../FunshiEngineGL/src/Objetos/Componentes/Colliders/MallaCollider.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Colliders/TiposShapeBullet.h"
#include "../FunshiEngineGL/src/Rendering/Lineas/LineBuilder.h"

namespace {

// Cubo de lado 2 centrado en el origen (8 esquinas, 12 triangulos).
std::shared_ptr<Mesh> cuboDePrueba(float semilado) {
    auto m = std::make_shared<Mesh>();
    m->name = "CuboCasco";
    for (int i = 0; i < 8; ++i)
        m->vertices.push_back({(i & 1) ? semilado : -semilado, (i & 2) ? semilado : -semilado,
                               (i & 4) ? semilado : -semilado});
    m->indices = {0, 1, 3, 0, 3, 2, 4, 6, 7, 4, 7, 5, 0, 4, 5, 0, 5, 1,
                  2, 3, 7, 2, 7, 6, 0, 2, 6, 0, 6, 4, 1, 5, 7, 1, 7, 3};
    return m;
}

std::vector<float> copiaLineas(const LineBuilder* lineas) {
    if (!lineas || !lineas->vertices()) return {};
    return std::vector<float>(lineas->vertices(),
                              lineas->vertices() + lineas->bytes() / sizeof(float));
}

// Mayor coordenada absoluta de los extremos de las lineas (floats 0..5 de
// cada vertice): el tamano del wireframe.
float alcanceLineas(const LineBuilder* lineas) {
    float maximo = 0.0f;
    if (!lineas) return maximo;
    for (std::size_t v = 0; v < lineas->cantidadVertices(); ++v)
        for (int i = 0; i < 6; ++i)
            maximo = std::max(maximo, std::fabs(lineas->vertices()[v * LineBuilder::kFloatsPorVertice + i]));
    return maximo;
}

}  // namespace

void dibujoDepuracionMallaCollider() {
    GameObject obj;
    auto* modelo = new Model();
    modelo->asignarMallaDinamica(cuboDePrueba(1.0f));
    obj.addComponent(std::unique_ptr<Component>(modelo));
    auto* col = new MallaCollider(1.0f, obj.getComponent<Transform>(), &obj);
    obj.addComponent(std::unique_ptr<Component>(col));

    btCollisionShape* shape = col->getCollisionShape();
    btConvexHullShape* casco = TiposShapeBullet::comoCascoConvexo(shape);
    CHECK(casco && casco->getNumPoints() == 8, "el casco del cubo tiene sus 8 esquinas");

    const float rojo[4] = {1.0f, 0.0f, 0.0f, 1.0f};
    col->dibujarCollider(rojo);
    col->dibujarCollider(rojo);
    col->dibujarCollider(nullptr);
    CHECK(col->getCollisionShape() == shape, "dibujar el collider no rehace la shape");

    // El anillo del casco: una polilinea cerrada de 8 puntos (8 segmentos).
    col->dibujarCollider(rojo);
    const LineBuilder* lineas = col->lineasDepuracion();
    CHECK(lineas && lineas->cantidadSegmentos() == 8,
          "el wireframe es la polilinea cerrada de las 8 esquinas del casco");
    CHECK(lineas && lineas->vertices()[8] == 1.0f && lineas->vertices()[10] == 0.0f,
          "las lineas usan el color pedido");
    const std::vector<float> primeras = copiaLineas(lineas);
    col->dibujarCollider(rojo);
    CHECK(copiaLineas(col->lineasDepuracion()) == primeras,
          "con la misma shape y el mismo color las lineas son las mismas");
    const float azul[4] = {0.0f, 0.0f, 1.0f, 1.0f};
    col->dibujarCollider(azul);
    CHECK(col->lineasDepuracion()->vertices()[10] == 1.0f &&
              col->lineasDepuracion()->cantidadSegmentos() == 8,
          "otro color arma las lineas de nuevo con ese color");

    // Malla nueva y shape invalidada: el anillo sale del casco nuevo.
    modelo->asignarMallaDinamica(cuboDePrueba(2.0f));
    col->invalidateCollisionShape();
    col->dibujarCollider(azul);
    CHECK(std::fabs(alcanceLineas(col->lineasDepuracion()) - 2.0f) < 1e-4f,
          "al rehacer la shape el wireframe toma el casco de la malla nueva");

    // Concavo: la shape deja de ser un casco y el dibujo cae a la caja.
    col->setConcava(true);
    col->dibujarCollider(rojo);
    CHECK(TiposShapeBullet::comoCascoConvexo(col->getCollisionShape()) == nullptr,
          "concavo la shape ya no es un casco convexo");
    CHECK(col->lineasDepuracion()->cantidadSegmentos() == 12,
          "sin casco el wireframe es la caja del modelo (12 aristas)");
    col->setConcava(false);
    col->dibujarCollider(rojo);
    btConvexHullShape* otraVez = TiposShapeBullet::comoCascoConvexo(col->getCollisionShape());
    CHECK(otraVez && otraVez->getNumPoints() == 8, "al volver a convexo hay casco otra vez");
    CHECK(col->lineasDepuracion()->cantidadSegmentos() == 8,
          "al volver a convexo el wireframe es otra vez el anillo del casco");
}
