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
// el preorden del arbol despues de reparentar y el indice por id acompana los
// cambios de id.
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

// --- Cambiar el id de un objeto registrado -----------------------------------
// El dialogo "Cambiar ID" de la jerarquia pasa por SceneRegistry::cambiarId:
// un id que ya usa otro objeto se rechaza, la busqueda por id encuentra el id
// nuevo y los ids que reparte el registro despues no repiten el id tomado.
void cambiarIdMantieneElIndicePorId() {
    SceneRegistry registry;
    GameObject* raiz = registry.getRoot();
    GameObject* a = registry.createObject(GameObjectFactory::createSimpleObject(raiz, "A"), raiz);
    GameObject* b = registry.createObject(GameObjectFactory::createSimpleObject(raiz, "B"), raiz);
    GameObject* c = registry.createObject(GameObjectFactory::createSimpleObject(raiz, "C"), raiz);
    CHECK(a && b && c && a->getId() == 1 && b->getId() == 2 && c->getId() == 3,
          "se crean A, B y C con los ids 1, 2 y 3");
    if (!a || !b || !c) return;

    // Ids repetidos.
    CHECK(!registry.cambiarId(b, 1), "cambiarId rechaza un id que ya usa otro objeto");
    CHECK(b->getId() == 2, "el objeto rechazado conserva su id");
    CHECK(!registry.cambiarId(b, 0), "cambiarId rechaza el id de la raiz");
    CHECK(registry.getObjectByID(1) == a && registry.getObjectByID(2) == b &&
              registry.getObjectByID(0) == raiz,
          "tras los rechazos cada id sigue resolviendo a su objeto");
    CHECK(registry.cambiarId(b, 2), "cambiarId acepta el id que el objeto ya tiene");
    CHECK(registry.cambiarId(raiz, 0), "la raiz acepta su propio id");

    // Id nuevo por encima del maximo: el registro no lo vuelve a repartir.
    CHECK(registry.cambiarId(a, 4), "A pasa del id 1 al 4");
    CHECK(a->getId() == 4, "A queda con el id 4");
    CHECK(registry.getObjectByID(4) == a, "la busqueda por id encuentra A con el id nuevo");
    CHECK(registry.getObjectByID(1) == nullptr, "el id viejo de A ya no resuelve a ningun objeto");
    CHECK(registry.siguienteIdDisponible() == 5,
          "el siguiente id disponible sigue al id tomado (5)");
    GameObject* d = registry.createObject(GameObjectFactory::createSimpleObject(raiz, "D"), raiz);
    CHECK(d && d->getId() == 5, "el objeto creado despues recibe el id 5 y no repite el 4");
    CHECK(registry.getObjectByID(4) == a, "el id 4 sigue resolviendo a A");

    // Id liberado por un borrado: deja de estar libre al tomarlo.
    CHECK(registry.deleteObject(c), "se borra C y su id 3 queda libre");
    CHECK(registry.siguienteIdDisponible() == 3, "el id 3 es el menor libre");
    CHECK(registry.cambiarId(b, 3), "B toma el id liberado 3");
    GameObject* e = registry.createObject(GameObjectFactory::createSimpleObject(raiz, "E"), raiz);
    CHECK(e && e->getId() == 6, "el objeto creado despues no recibe el id 3 que tomo B");
    CHECK(registry.getObjectByID(3) == b, "el id 3 resuelve a B");

    // Los scripts encuentran el objeto por el id nuevo.
    MotorScript::inyectarServiciosScript(nullptr, &registry, nullptr);
    const MotorScript::ScriptServices* servicios = MotorScript::tablaServicios();
    CHECK(servicios->objetoPorId(4) == a && servicios->objetoPorId(3) == b,
          "la busqueda por id de los scripts usa los ids nuevos");
    MotorScript::inyectarServiciosScript(nullptr, nullptr, nullptr);

    // Objetos fuera del registro e ids negativos.
    GameObject suelto;
    CHECK(!registry.cambiarId(&suelto, 50), "cambiarId rechaza un objeto que no esta registrado");
    CHECK(suelto.getId() != 50, "el objeto no registrado conserva su id");
    CHECK(!registry.cambiarId(nullptr, 51), "cambiarId rechaza un puntero nulo");
    CHECK(!registry.cambiarId(e, -1), "cambiarId rechaza un id negativo");
    CHECK(e->getId() == 6, "el id negativo rechazado no cambia el objeto");
}
