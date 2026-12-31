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
// Identidad de los objetos de la escena: un objeto que sale con deshacer y
// vuelve con rehacer (o al reves) es la misma instancia, con la misma
// direccion, el mismo ObjetoHandle y el mismo id, y el registro lo resuelve
// por handle solo mientras esta registrado.
#include "SceneSerializationTestsDetalle.h"
#include "../FunshiEngineGL/src/Comandos/GestorComandos.h"
#include "../FunshiEngineGL/src/Comandos/Objetos/BorrarObjetoComando.h"
#include "../FunshiEngineGL/src/Comandos/Objetos/CrearObjetoComando.h"

namespace {

bool registrado(const SceneRegistry& reg, GameObject* objeto, ObjetoHandle handle) {
    return reg.contains(objeto) && reg.contiene(handle) && reg.resolver(handle) == objeto;
}

bool ausente(const SceneRegistry& reg, GameObject* objeto, ObjetoHandle handle) {
    return !reg.contains(objeto) && !reg.contiene(handle) && reg.resolver(handle) == nullptr;
}

void identidadAlBorrarDeshacerYRehacer() {
    SceneRegistry reg;
    EventBus bus;
    AssetManager assets;
    EditorController editor(&reg, nullptr, &bus, &assets);
    GestorComandos& comandos = *editor.getGestorComandos();

    GameObject* raiz = reg.getRoot();
    GameObject* padre =
        editor.createGameObject(GameObjectFactory::createSimpleObject(raiz, "Padre"), raiz);
    GameObject* hijo =
        editor.createGameObject(GameObjectFactory::createSimpleObject(padre, "Hijo"), padre);
    GameObject* otro =
        editor.createGameObject(GameObjectFactory::createSimpleObject(raiz, "Otro"), raiz);
    const ObjetoHandle hPadre = padre->getHandle();
    const ObjetoHandle hHijo = hijo->getHandle();
    const ObjetoHandle hOtro = otro->getHandle();
    const int idPadre = padre->getId();
    const int idHijo = hijo->getId();
    CHECK(registrado(reg, padre, hPadre) && registrado(reg, hijo, hHijo) &&
              registrado(reg, otro, hOtro),
          "los objetos creados se resuelven por direccion y por handle");

    comandos.ejecutar(std::make_unique<BorrarObjetoComando>(&editor, padre, &reg));
    CHECK(ausente(reg, padre, hPadre) && ausente(reg, hijo, hHijo),
          "borrar el padre saca de la escena el padre y el hijo");
    CHECK(registrado(reg, otro, hOtro), "borrar el padre no toca a los demas objetos");

    for (int vuelta = 0; vuelta < 2; ++vuelta) {
        comandos.deshacer();
        CHECK(registrado(reg, padre, hPadre) && registrado(reg, hijo, hHijo),
              "deshacer el borrado devuelve la misma instancia con el mismo handle (vuelta "
                  << vuelta << ")");
        CHECK(padre->getHandle() == hPadre && hijo->getHandle() == hHijo &&
                  padre->getId() == idPadre && hijo->getId() == idHijo,
              "el objeto restaurado conserva handle e id (vuelta " << vuelta << ")");
        CHECK(hijo->getParentEntity() == padre,
              "el hijo restaurado sigue colgando de su padre (vuelta " << vuelta << ")");
        comandos.rehacer();
        CHECK(ausente(reg, padre, hPadre) && ausente(reg, hijo, hHijo),
              "rehacer el borrado vuelve a sacar los dos objetos (vuelta " << vuelta << ")");
    }
    comandos.deshacer();
    CHECK(reg.resolver(hPadre) == padre && reg.getObjectByID(idPadre) == padre,
          "tras varias vueltas el id y el handle siguen llevando al mismo objeto");
}

void identidadAlCrearDeshacerYRehacer() {
    SceneRegistry reg;
    EventBus bus;
    AssetManager assets;
    EditorController editor(&reg, nullptr, &bus, &assets);
    GestorComandos& comandos = *editor.getGestorComandos();

    GameObject* raiz = reg.getRoot();
    auto comando = std::make_unique<CrearObjetoComando>(
        &editor, &reg, GameObjectFactory::createSimpleObject(raiz, "Nuevo"), raiz);
    CrearObjetoComando* crear = comando.get();
    comandos.ejecutar(std::move(comando));
    const int id = crear->idCreado();
    GameObject* creado = reg.getObjectByID(id);
    CHECK(creado != nullptr, "el comando crea el objeto");
    if (!creado) return;
    const ObjetoHandle handle = creado->getHandle();
    CHECK(registrado(reg, creado, handle), "el objeto creado se resuelve por handle");

    comandos.deshacer();
    CHECK(ausente(reg, creado, handle), "deshacer la creacion saca el objeto de la escena");
    comandos.rehacer();
    CHECK(registrado(reg, creado, handle) && creado->getHandle() == handle &&
              reg.getObjectByID(crear->idCreado()) == creado,
          "rehacer la creacion devuelve la misma instancia con el mismo handle");
}

void identidadAlSacarYRestaurarSubarbol() {
    SceneRegistry reg;
    GameObject* raiz = reg.getRoot();
    GameObject* a = reg.createObject(GameObjectFactory::createSimpleObject(raiz, "A"), raiz);
    GameObject* b = reg.createObject(GameObjectFactory::createSimpleObject(a, "B"), a);
    GameObject* c = reg.createObject(GameObjectFactory::createSimpleObject(raiz, "C"), raiz);
    const ObjetoHandle hA = a->getHandle();
    const ObjetoHandle hB = b->getHandle();

    auto fuera = reg.takeSubtree(a);
    CHECK(fuera.size() == 2 && ausente(reg, a, hA) && ausente(reg, b, hB),
          "takeSubtree saca el subarbol de los indices por direccion y por handle");
    CHECK(fuera[0]->getHandle() == hA && fuera[1]->getHandle() == hB,
          "los objetos extraidos conservan su handle fuera de la escena");

    GameObject* vuelto = reg.restoreSubtree(std::move(fuera), c);
    CHECK(vuelto == a && registrado(reg, a, hA) && registrado(reg, b, hB),
          "restoreSubtree devuelve la misma instancia con el mismo handle");
    CHECK(a->getParentEntity() == c && b->getParentEntity() == a,
          "el subarbol restaurado queda bajo el padre pedido y conserva su forma");
}

}  // namespace

void identidadDeObjetosEnLaEscena() {
    identidadAlBorrarDeshacerYRehacer();
    identidadAlCrearDeshacerYRehacer();
    identidadAlSacarYRestaurarSubarbol();
}
