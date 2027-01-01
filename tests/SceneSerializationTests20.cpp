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
// por handle solo mientras esta registrado. Tambien los slots densos del
// registro y la validacion por handle cuando un objeto nuevo ocupa la
// direccion de uno borrado, en el registro, en los pedidos diferidos de los
// scripts y en la camara pedida como activa.
#include "SceneSerializationTestsDetalle.h"
#include "../FunshiEngineGL/src/Comandos/GestorComandos.h"
#include "../FunshiEngineGL/src/Comandos/Objetos/BorrarObjetoComando.h"
#include "../FunshiEngineGL/src/Comandos/Objetos/CrearObjetoComando.h"
#include "../FunshiEngineGL/src/Scenes/Juego/GestorCamarasEscena.h"

namespace {

// Objeto de prueba que siempre nace en la misma direccion: simula que el
// asignador entrega a un objeto nuevo la memoria de uno borrado. Solo admite
// una instancia viva a la vez.
alignas(64) unsigned char gAlmacenReciclable[16384];
bool gAlmacenEnUso = false;

class ObjetoReciclable : public SimpleObject {
public:
    explicit ObjetoReciclable(const char* nombre) {
        std::snprintf(inputName, sizeof(inputName), "%s", nombre);
        addComponent(std::make_unique<Transform>());
    }
    static void* operator new(std::size_t tam) {
        if (tam > sizeof(gAlmacenReciclable) || gAlmacenEnUso) throw std::bad_alloc();
        gAlmacenEnUso = true;
        return gAlmacenReciclable;
    }
    static void operator delete(void* p) noexcept {
        if (p == gAlmacenReciclable) gAlmacenEnUso = false;
    }
};

std::unique_ptr<GameObject> reciclable(const char* nombre) {
    return std::unique_ptr<GameObject>(new ObjetoReciclable(nombre));
}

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


void slotsDensosReutilizados() {
    SceneRegistry reg;
    GameObject* raiz = reg.getRoot();
    CHECK(reg.slotDe(raiz) == 0u && reg.capacidadSlots() == 1u,
          "la raiz ocupa el primer slot");
    GameObject* a = reg.createObject(GameObjectFactory::createSimpleObject(raiz, "A"), raiz);
    GameObject* b = reg.createObject(GameObjectFactory::createSimpleObject(raiz, "B"), raiz);
    GameObject* c = reg.createObject(GameObjectFactory::createSimpleObject(b, "C"), b);
    const std::uint32_t sA = reg.slotDe(a);
    const std::uint32_t sB = reg.slotDe(b);
    const std::uint32_t sC = reg.slotDe(c);
    CHECK(reg.capacidadSlots() == 4u && sA != sB && sB != sC && sA != sC &&
              sA < 4u && sB < 4u && sC < 4u,
          "cada objeto registrado ocupa un slot propio dentro de la capacidad");
    CHECK(reg.objetoEnSlot(sB) == b && reg.handleEnSlot(sB) == b->getHandle(),
          "el slot guarda el objeto y su handle");
    CHECK(reg.slotDe(nullptr) == SceneRegistry::kSinSlot &&
              reg.objetoEnSlot(99u) == nullptr && !reg.handleEnSlot(99u).valido(),
          "un objeto nulo no tiene slot y un slot fuera de rango esta vacio");

    const ObjetoHandle hB = b->getHandle();
    const ObjetoHandle hC = c->getHandle();
    auto fuera = reg.takeSubtree(b);
    CHECK(reg.slotDe(b) == SceneRegistry::kSinSlot &&
              reg.slotDe(c) == SceneRegistry::kSinSlot &&
              reg.objetoEnSlot(sB) == nullptr && !reg.handleEnSlot(sB).valido(),
          "takeSubtree libera los slots del subarbol");

    GameObject* d = reg.createObject(GameObjectFactory::createSimpleObject(raiz, "D"), raiz);
    GameObject* e = reg.createObject(GameObjectFactory::createSimpleObject(raiz, "E"), raiz);
    const std::uint32_t sD = reg.slotDe(d);
    const std::uint32_t sE = reg.slotDe(e);
    CHECK(reg.capacidadSlots() == 4u &&
              ((sD == sB && sE == sC) || (sD == sC && sE == sB)),
          "los objetos nuevos reutilizan los slots libres sin agrandar el vector");
    CHECK(reg.handleEnSlot(sB) != hB && reg.handleEnSlot(sC) != hC &&
              reg.resolver(hB) == nullptr && reg.resolver(hC) == nullptr,
          "el handle del slot reutilizado es otro: los handles viejos no resuelven");

    GameObject* vuelto = reg.restoreSubtree(std::move(fuera), raiz);
    CHECK(vuelto == b && reg.resolver(hB) == b && reg.resolver(hC) == c,
          "el subarbol restaurado se resuelve por sus handles de siempre");
    CHECK(reg.capacidadSlots() == 6u && reg.slotDe(b) >= 4u && reg.slotDe(c) >= 4u &&
              reg.handleEnSlot(reg.slotDe(b)) == hB && reg.handleEnSlot(reg.slotDe(c)) == hC,
          "sin slots libres el subarbol restaurado toma slots nuevos con su handle");

    CHECK(reg.deleteObject(a) && reg.slotDe(a) == SceneRegistry::kSinSlot,
          "borrar un objeto libera su slot");
    GameObject* f = reg.createObject(GameObjectFactory::createSimpleObject(raiz, "F"), raiz);
    CHECK(reg.slotDe(f) == sA && reg.capacidadSlots() == 6u,
          "el slot de un objeto borrado se reutiliza");

    reg.clear();
    CHECK(reg.capacidadSlots() == 1u && reg.slotDe(reg.getRoot()) == 0u &&
              reg.resolver(hB) == nullptr,
          "vaciar la escena reinicia los slots con la raiz nueva");
}

void slotsAlDeshacerYRehacer() {
    SceneRegistry reg;
    EventBus bus;
    AssetManager assets;
    EditorController editor(&reg, nullptr, &bus, &assets);
    GestorComandos& comandos = *editor.getGestorComandos();
    GameObject* raiz = reg.getRoot();
    GameObject* a =
        editor.createGameObject(GameObjectFactory::createSimpleObject(raiz, "A"), raiz);
    const ObjetoHandle hA = a->getHandle();
    comandos.ejecutar(std::make_unique<BorrarObjetoComando>(&editor, a, &reg));
    CHECK(reg.slotDe(a) == SceneRegistry::kSinSlot, "el objeto borrado no tiene slot");
    comandos.deshacer();
    const std::uint32_t slot = reg.slotDe(a);
    CHECK(slot != SceneRegistry::kSinSlot && reg.objetoEnSlot(slot) == a &&
              reg.handleEnSlot(slot) == hA,
          "deshacer el borrado vuelve a dar un slot al objeto, con su mismo handle");
}

// contains valida por direccion: un objeto nuevo en la direccion de uno
// borrado la pasa. El handle del borrado ya no resuelve.
void direccionReutilizadaNoPasaPorHandle() {
    SceneRegistry reg;
    GameObject* a = reg.createObject(reciclable("A"), nullptr);
    const ObjetoHandle hA = a->getHandle();
    CHECK(reg.deleteObject(a), "borra el objeto A");
    CHECK(!reg.contains(a) && !reg.contiene(hA), "el objeto borrado no esta en la escena");
    GameObject* b = reg.createObject(reciclable("B"), nullptr);
    CHECK(b == a, "el objeto nuevo ocupa la direccion del borrado");
    CHECK(reg.contains(a), "contains acepta la direccion reutilizada");
    CHECK(!reg.contiene(hA) && reg.resolver(hA) == nullptr,
          "el handle del objeto borrado no resuelve aunque su direccion este ocupada");
    CHECK(b->getHandle() != hA && reg.resolver(b->getHandle()) == b,
          "el objeto nuevo tiene otro handle y se resuelve por el");
}

// Los pedidos diferidos de los scripts se resuelven por handle al final del
// cuadro: si el objeto se borra antes y otro ocupa su direccion, el pedido
// no se aplica al objeto nuevo.
void pedidosDeScriptsConDireccionReutilizada() {
    SceneRegistry reg;
    PhysicsEngine fisica;
    EventBus bus;
    EditorController editor(&reg, &fisica, &bus, nullptr);
    MotorScript::inyectarServiciosScript(nullptr, &reg, nullptr, &fisica, &editor);
    const MotorScript::ScriptServices* srv = MotorScript::tablaServicios();
    GameObject* raiz = reg.getRoot();

    GameObject* a = editor.createGameObject(reciclable("A"), raiz);
    CHECK(srv->destruirObjeto(a), "el script pide borrar A");
    CHECK(editor.deleteGameObject(a), "A se borra antes del final del cuadro");
    GameObject* b = editor.createGameObject(reciclable("B"), raiz);
    CHECK(b == a, "B ocupa la direccion de A");
    MotorScript::procesarPeticionesObjetos();
    CHECK(reg.contains(b) && reg.resolver(b->getHandle()) == b,
          "la baja pedida para A no borra a B");

    CHECK(srv->agregarColliderEsfera(b, 1.0f), "el script pide un collider para B");
    CHECK(editor.deleteGameObject(b), "B se borra antes del final del cuadro");
    GameObject* c = editor.createGameObject(reciclable("C"), raiz);
    CHECK(c == b, "C ocupa la direccion de B");
    MotorScript::procesarPeticionesObjetos();
    CHECK(c->getComponent<Collider>() == nullptr, "el collider pedido para B no entra en C");

    GameObject* hijo = static_cast<GameObject*>(srv->crearObjeto("Hijo", c));
    CHECK(hijo != nullptr, "el script pide un hijo de C");
    CHECK(editor.deleteGameObject(c), "C se borra antes del final del cuadro");
    GameObject* d = editor.createGameObject(reciclable("D"), raiz);
    CHECK(d == c, "D ocupa la direccion de C");
    MotorScript::procesarPeticionesObjetos();
    CHECK(hijo && reg.contains(hijo) && hijo->getParentEntity() == raiz,
          "el hijo pedido para C entra en la raiz y no bajo D");

    CHECK(srv->agregarColliderEsfera(d, 1.0f) && srv->destruirObjeto(hijo),
          "sin borrados de por medio los pedidos se encolan");
    MotorScript::procesarPeticionesObjetos();
    CHECK(d->getComponent<Collider>() != nullptr && !reg.contains(hijo),
          "sin borrados de por medio los pedidos se aplican");
    MotorScript::inyectarServiciosScript(nullptr, nullptr, nullptr);
}

// La camara pedida como activa dura entre cuadros: si se borra y otro objeto
// con camara ocupa su direccion, el gestor no la toma por la pedida.
void camaraPedidaConDireccionReutilizada() {
    SceneRegistry reg;
    EventBus bus;
    AssetManager assets;
    EditorController editor(&reg, nullptr, &bus, &assets);
    GestorCamarasEscena camaras(&reg, &editor);
    GameObject* raiz = reg.getRoot();

    auto primera = GameObjectFactory::createSimpleObject(raiz, "Primera");
    primera->addComponent(std::make_unique<CameraComponent>());
    GameObject* ptrPrimera = editor.createGameObject(std::move(primera), raiz);
    auto pedida = reciclable("Pedida");
    pedida->addComponent(std::make_unique<CameraComponent>());
    GameObject* ptrPedida = editor.createGameObject(std::move(pedida), raiz);
    camaras.setActiveCamera(ptrPedida);
    CHECK(camaras.getActiveCameraId() == ptrPedida->getId() &&
              camaras.getActiveCamera(DimensionProyecto::TresD) ==
                  ptrPedida->getComponent<CameraComponent>(),
          "la camara pedida es la activa");

    CHECK(editor.deleteGameObject(ptrPedida), "la camara pedida se borra");
    auto otra = reciclable("Otra");
    otra->addComponent(std::make_unique<CameraComponent>());
    GameObject* ptrOtra = editor.createGameObject(std::move(otra), raiz);
    CHECK(ptrOtra == ptrPedida, "otra camara ocupa la direccion de la pedida");
    CHECK(camaras.getActiveCameraId() == -1,
          "la camara pedida borrada no tiene id aunque su direccion este ocupada");
    CHECK(camaras.getActiveCamera(DimensionProyecto::TresD) ==
              ptrPrimera->getComponent<CameraComponent>(),
          "sin camara pedida vigente se usa la primera camara de la escena");
}

}  // namespace

void identidadDeObjetosEnLaEscena() {
    identidadAlBorrarDeshacerYRehacer();
    identidadAlCrearDeshacerYRehacer();
    identidadAlSacarYRestaurarSubarbol();
    slotsDensosReutilizados();
    slotsAlDeshacerYRehacer();
    direccionReutilizadaNoPasaPorHandle();
    pedidosDeScriptsConDireccionReutilizada();
    camaraPedidaConDireccionReutilizada();
}
