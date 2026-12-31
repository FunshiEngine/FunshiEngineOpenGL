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
// Consistencia de los indices de SceneRegistry: el indice por etiqueta sigue
// el preorden del arbol despues de reparentar.
#include "SceneSerializationTestsDetalle.h"

// --- Indice por etiqueta tras reparentar -------------------------------------
// obtenerObjetosPorEtiqueta devuelve los objetos en el preorden de la escena.
// Reparentar cambia ese preorden sin altas, bajas ni cambios de etiqueta: la
// consulta siguiente tiene que devolver el orden nuevo, tambien desde los
// servicios de scripts.
void reparentarActualizaElOrdenPorEtiqueta() {
    SceneRegistry registry;
    GameObject* raiz = registry.getRoot();
    GameObject* a = registry.createObject(GameObjectFactory::createSimpleObject(raiz, "A"), raiz);
    GameObject* b = registry.createObject(GameObjectFactory::createSimpleObject(raiz, "B"), raiz);
    GameObject* p = registry.createObject(GameObjectFactory::createSimpleObject(raiz, "P"), raiz);
    CHECK(a && b && p, "se crean A, B y P bajo la raiz");
    if (!a || !b || !p) return;
    a->setTag("enemigo");
    b->setTag("enemigo");

    const std::vector<GameObject*> antes = registry.obtenerObjetosPorEtiqueta("enemigo");
    CHECK(antes.size() == 2 && antes[0] == a && antes[1] == b,
          "antes de reparentar el indice por etiqueta sigue el preorden A, B");

    CHECK(registry.reparent(a, p, false), "A pasa a ser hijo de P");
    const std::vector<GameObject*> despues = registry.obtenerObjetosPorEtiqueta("enemigo");
    CHECK(despues.size() == 2 && despues[0] == b && despues[1] == a,
          "tras reparentar A bajo P el indice por etiqueta sigue el preorden nuevo B, A");

    MotorScript::inyectarServiciosScript(nullptr, &registry, nullptr);
    const MotorScript::ScriptServices* servicios = MotorScript::tablaServicios();
    CHECK(servicios->objetoPorEtiqueta("enemigo") == b,
          "los scripts reciben como primer objeto con la etiqueta el primero del preorden nuevo");
    MotorScript::inyectarServiciosScript(nullptr, nullptr, nullptr);

    // Volver a la raiz deja a A al final de los hijos de la raiz: B, P, A.
    CHECK(registry.reparent(a, raiz, false), "A vuelve a la raiz");
    const std::vector<GameObject*> vuelta = registry.obtenerObjetosPorEtiqueta("enemigo");
    CHECK(vuelta.size() == 2 && vuelta[0] == b && vuelta[1] == a,
          "al volver a la raiz A queda despues de B en el indice por etiqueta");

    // Un reparentado rechazado (ciclo) no cambia el orden.
    CHECK(registry.reparent(b, p, false), "B pasa a ser hijo de P");
    CHECK(!registry.reparent(p, b, false), "P no puede colgar de su propio hijo");
    const std::vector<GameObject*> trasCiclo = registry.obtenerObjetosPorEtiqueta("enemigo");
    CHECK(trasCiclo.size() == 2 && trasCiclo[0] == b && trasCiclo[1] == a,
          "tras mover B bajo P y rechazar el ciclo el orden sigue B, A");
}
