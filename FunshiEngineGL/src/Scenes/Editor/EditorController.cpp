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
#include "EditorController.h"

#include "../Registro/RecorridoComponentes.h"
#include "../Registro/SceneRegistry.h"
#include "../../Fisicas/PhysicsEngine.h"
#include "../../Objetos/ClonadorObjetos.h"
#include "../../Objetos/PortapapelesComponente.h"
#include "../../Objetos/GameObject.h"
#include "../../Objetos/NombreUnico.h"
#include "../../Objetos/Componentes/Juego2D/Tilemap.h"
#include "../../Objetos/Componentes/Nucleo/CatalogoComponentes.h"
#include "../../Objetos/Componentes/Render/Model.h"
#include "../../Objetos/Componentes/RigidBody/RigidBody.h"
#include "../../Objetos/Componentes/Colliders/TerrenoCollider.h"
#include "../../Objetos/Componentes/Colliders/TilemapCollider.h"
#include "../../Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h"
#include "../../Objetos/PrefabLibrary.h"
#include "../../Objetos/Prefab.h"
#include "../../Events/EventBus.h"
#include "../../Comandos/GestorComandos.h"
#include "../../Comandos/Objetos/CrearObjetoComando.h"
#include "../../Comandos/Objetos/BorrarObjetoComando.h"
#include "../../Comandos/Objetos/ReparentarComando.h"
#include "../../Comandos/Componentes/AgregarComponenteComando.h"
#include "../../Comandos/Componentes/QuitarComponenteComando.h"
#include "../../Comandos/Transform/TransformComando.h"
#include "../../Comandos/Objetos/LimpiarEscenaComando.h"

void PrefabLibraryDeleter::operator()(PrefabLibrary* ptr) noexcept {
    delete ptr;
}

EditorController::EditorController(SceneRegistry* value, PhysicsEngine* world,
                                    EventBus* bus, AssetManager* assetsManager)
    : scene(value), physics(world), events(bus), assets(assetsManager),
      prefabLibrary(new PrefabLibrary(), PrefabLibraryDeleter()) {}

void EditorController::setScene(SceneRegistry* value) noexcept {
    scene = value;
    selected = nullptr;
    seleccion_.clear();
    clearGizmoTarget();
}
void EditorController::setEventBus(EventBus* value) noexcept { events = value; }
void EditorController::setAssetManager(AssetManager* value) noexcept {
    assets = value;
}

void EditorController::setDimensionProvider(
    std::function<DimensionProyecto()> provider) {
    dimensionProvider = std::move(provider);
}

bool EditorController::proyectoEs2D() const {
    return dimensionProvider &&
           dimensionProvider() == DimensionProyecto::DosD;
}

GameObject* EditorController::createGameObject(std::unique_ptr<GameObject> object,
                                               GameObject* parent) {
    // Propagar el AssetManager al componente Model del objeto creado desde la
    // GUI: el objeto recien construido todavia es nuestro (antes del
    // std::move) y es el unico momento en que podemos inyectarle la fuente de
    // mallas compartidas.
    if (Model* model = object->getComponent<Model>())
        model->setAssetManager(assets);
    GameObject* created = scene ? scene->createObject(std::move(object), parent) : nullptr;
    if (created && events) {
        events->publish({SceneEventType::ObjectCreated, created->getHandle(),
                         parent ? parent->getHandle() : ObjetoHandle{},
                         created->getId()});
    }
    return created;
}

bool EditorController::deleteGameObject(GameObject* object) {
    if (!scene || !scene->contains(object)) return false;
    if (object == scene->getRoot()) {
        clearScene();
        return true;
    }
    // Mismo camino que el borrado con deshacer: saca de la fisica los cuerpos
    // de TODO el subarbol, suelta seleccion y gizmo si apuntan adentro, avisa
    // cada objeto borrado y extrae el subarbol entero. Antes solo se quitaba
    // el objeto: los hijos quedaban registrados (y sus cuerpos en la fisica).
    std::vector<std::unique_ptr<GameObject>> subarbol = extraerSubarbol(object);
    if (subarbol.empty()) return false;
    // Preorden: se destruye de los hijos hacia el padre.
    while (!subarbol.empty()) subarbol.pop_back();
    return true;
}

bool EditorController::deleteObjectByID(int id) {
    if (!scene) return false;
    scene->refreshGameObjectView();
    GameObject* object = nullptr;
    if (scene->getGameObjects() && !scene->getGameObjects()->isEmpty()) {
        auto* position = scene->getGameObjects()->first();
        while (position) {
            if (position->getElement()->getId() == id) {
                object = position->getElement();
                break;
            }
            position = (position != scene->getGameObjects()->last())
                           ? scene->getGameObjects()->next(position)
                           : nullptr;
        }
    }
    if (!object && scene->getRoot() && scene->getRoot()->getId() == id)
        object = scene->getRoot();
    return deleteGameObject(object);
}

bool EditorController::reparentGameObject(GameObject* object, GameObject* parent) {
    const bool changed = scene && scene->reparent(object, parent);
    if (changed) {
        // El cuerpo fisico sigue ligado a su transform viejo: al cambiar de
        // padre hay que reconstruirlo para que herede la pose preservada y no
        // se teletransporte de vuelta en el siguiente paso de simulacion.
        // Queda anotado que reconstruirlo reinicia la velocidad: en edicion es
        // inofensivo, pero reparentar durante Play frena el objeto.
        refreshRigidBody(object);
        if (events) {
            events->publish({SceneEventType::ObjectReparented,
                             object ? object->getHandle() : ObjetoHandle{},
                             parent ? parent->getHandle() : ObjetoHandle{},
                             object ? object->getId() : -1});
        }
    }
    return changed;
}

GameObject* EditorController::duplicarObjeto(GameObject* original,
                                             GameObject* parent) {
    if (!scene || !original || !scene->contains(original)) return nullptr;
    if (original == scene->getRoot()) return nullptr;
    if (parent && !scene->contains(parent)) parent = nullptr;
    auto nodos = ClonadorObjetos::clonar(
        original, parent, NombresUnicos::enUso(scene->getRoot()));
    GameObject* cima = nullptr;
    for (auto& nodo : nodos) {
        GameObject* destino =
            (nodo.second && scene->contains(nodo.second)) ? nodo.second
                                                         : nullptr;
        GameObject* insertado =
            createGameObject(std::move(nodo.first), destino);
        if (!cima) cima = insertado;
        // createGameObject no registra cuerpos (solo addComponent lo hace).
        if (insertado && insertado->getComponent<RigidBody>())
            refreshRigidBody(insertado);
    }
    return cima;
}

namespace {
void cuerposDeSubarbol(GameObject* raiz, std::vector<RigidBody*>& salida) {
    if (!raiz) return;
    if (RigidBody* body = raiz->getComponent<RigidBody>()) salida.push_back(body);
    for (Entity* hijo : raiz->getChildEntities()) {
        if (GameObject* hijoObjeto = dynamic_cast<GameObject*>(hijo))
            cuerposDeSubarbol(hijoObjeto, salida);
    }
}

// Objetos del subarbol en preorden (la raiz primero).
void objetosDeSubarbol(GameObject* raiz, std::vector<GameObject*>& salida) {
    if (!raiz) return;
    salida.push_back(raiz);
    for (Entity* hijo : raiz->getChildEntities()) {
        if (GameObject* hijoObjeto = dynamic_cast<GameObject*>(hijo))
            objetosDeSubarbol(hijoObjeto, salida);
    }
}

bool estaDentro(GameObject* nodo, GameObject* ancestro) {
    for (Entity* p = nodo ? nodo->getParentEntity() : nullptr; p;
         p = p->getParentEntity()) {
        if (p == ancestro) return true;
    }
    return false;
}
} // namespace

std::vector<std::unique_ptr<GameObject>> EditorController::extraerSubarbol(
    GameObject* object) {
    if (!scene || !object || !scene->contains(object)) return {};
    if (object == scene->getRoot()) return {};
    if (physics) {
        std::vector<RigidBody*> cuerpos;
        cuerposDeSubarbol(object, cuerpos);
        for (RigidBody* body : cuerpos) physics->removeRigidBody(body);
    }
    // La seleccion (simple o multiple) no debe apuntar adentro de lo extraido
    // (puntero colgante al restaurar en otro lado); el gizmo tampoco.
    depurarSeleccionSubarbol(object);
    if (gizmoTarget.owner &&
        (gizmoTarget.owner == object ||
         estaDentro(gizmoTarget.owner, object)))
        clearGizmoTarget();
    // Capturar handles e IDs antes de extraer para emitir ObjectDeleted con
    // la escena ya actualizada y sin exponer punteros a objetos extraidos.
    std::vector<std::pair<ObjetoHandle, int>> avisosBaja;
    if (events) {
        std::vector<GameObject*> objetos;
        objetosDeSubarbol(object, objetos);
        avisosBaja.reserve(objetos.size());
        for (auto it = objetos.rbegin(); it != objetos.rend(); ++it) {
            if (*it) avisosBaja.emplace_back((*it)->getHandle(), (*it)->getId());
        }
    }
    auto nodos = scene->takeSubtree(object);
    if (events) {
        for (const auto& par : avisosBaja) {
            events->publish(
                {SceneEventType::ObjectDeleted, par.first, ObjetoHandle{}, par.second});
        }
    }
    return nodos;
}

GameObject* EditorController::restaurarSubarbol(
    std::vector<std::unique_ptr<GameObject>> nodos, GameObject* parent) {
    if (!scene || nodos.empty()) return nullptr;
    if (!parent || !scene->contains(parent)) parent = scene->getRoot();
    GameObject* cima = scene->restoreSubtree(std::move(nodos), parent);
    if (!cima) return nullptr;
    if (physics) {
        std::vector<RigidBody*> cuerpos;
        cuerposDeSubarbol(cima, cuerpos);
        for (RigidBody* body : cuerpos) {
            if (body->getRigidBody()) physics->addRigidBody(body);
        }
    }
    if (events) {
        events->publish({SceneEventType::ObjectCreated, cima->getHandle(),
                         parent ? parent->getHandle() : ObjetoHandle{},
                         cima->getId()});
    }
    return cima;
}

void EditorController::clearScene() {
    if (!scene) return;
    scene->refreshGameObjectView();
    auto* objects = scene->getGameObjects();
    if (physics && objects && !objects->isEmpty()) {
        auto* position = objects->first();
        while (position) {
            GameObject* object = position->getElement();
            if (object) {
                if (auto* body = object->getComponent<RigidBody>())
                    physics->removeRigidBody(body);
            }
            position = (position != objects->last())
                           ? objects->next(position)
                           : nullptr;
        }
    }
    if (physics && scene->getRoot()) {
        if (auto* body = scene->getRoot()->getComponent<RigidBody>())
            physics->removeRigidBody(body);
    }
    scene->clear();
    selected = nullptr;
    seleccion_.clear();
    clearGizmoTarget();
    if (events) {
        events->publish({SceneEventType::SceneCleared, ObjetoHandle{}, ObjetoHandle{}, -1});
        events->publish({SceneEventType::ObjectSelected, ObjetoHandle{}, ObjetoHandle{}, -1});
    }
}

void EditorController::registerSceneRigidBodies() {
    if (!scene || !physics) return;
    scene->refreshGameObjectView();
    auto* objects = scene->getGameObjects();
    if (objects && !objects->isEmpty()) {
        auto* position = objects->first();
        while (position) {
            GameObject* obj = position->getElement();
            if (obj && obj->getComponent<RigidBody>()) {
                refreshRigidBody(obj);
            }
            position = (position != objects->last())
                           ? objects->next(position)
                           : nullptr;
        }
    }
    if (GameObject* root = scene->getRoot(); root && root->getComponent<RigidBody>()) {
        refreshRigidBody(root);
    }
}

void EditorController::refreshRigidBody(GameObject* object) {
    if (!scene || !physics || !object || !scene->contains(object)) return;
    RigidBody* body = object->getComponent<RigidBody>();
    if (!body) return;
    // La shape de Bullet se cachea con el radio/escala/malla con que se creo:
    // al cambialo desde la GUI (p. ej. el radio de la esfera/cubo) la shape
    // queda desactualizada y la fisica choca con la forma vieja. Invalidarla
    // hace que getCollisionShape() la reconstruya con el valor actual.
    if (Collider* collider = object->getComponent<Collider>())
        collider->invalidateCollisionShape();
    // En un proyecto 2D el cuerpo queda restringido al plano XY (freeze de la
    // posicion Z y de las rotaciones X/Y) reutilizando el freeze por ejes; se
    // aplica antes de recrear el cuerpo para que herede las restricciones.
    if (proyectoEs2D()) body->fijarRestricciones2D();
    // createRigidBody() construye un btRigidBody NUEVO: si el anterior queda
    // registrado en el mundo tendriamos DOS cuerpos en la misma posicion
    // (autocolision real del objeto contra su gemelo invisible).
    physics->removeRigidBody(body);
    body->createRigidBody();
    if (!body->getRigidBody()) return;
    physics->addRigidBody(body);
}

void EditorController::sincronizarTerrenos(ListaDE<GameObject*>* objetos) {
    if (!objetos || objetos->isEmpty() || !physics) return;
    // Con la vista plana de la escena se recorre su vista de TerrenoCollider.
    recorrerConComponente<TerrenoCollider>(objetos, scene, [&](GameObject* objeto,
                                                               TerrenoCollider* collider) {
        RigidBody* body = objeto->getComponent<RigidBody>();
        if (!body || !body->getRigidBody()) return;
        switch (collider->sincronizar()) {
            case TerrenoCollider::Sincronizacion::AlDia:
                break;
            case TerrenoCollider::Sincronizacion::Region:
                // La forma cambio en el lugar: el cuerpo vuelve a entrar al
                // mundo para que se recalcule su caja y se suelten los
                // contactos con los bloques viejos.
                physics->removeRigidBody(body);
                physics->addRigidBody(body);
                break;
            case TerrenoCollider::Sincronizacion::Completa:
                refreshRigidBody(objeto);
                break;
        }
    });
}

void EditorController::sincronizarTilemaps(ListaDE<GameObject*>* objetos) {
    // Sin ningun TilemapCollider vivo el recorrido no encontraria nada.
    if (TilemapCollider::instanciasVivas() == 0) return;
    if (!objetos || objetos->isEmpty()) return;
    auto* pos = objetos->first();
    while (pos != nullptr) {
        GameObject* objeto = pos->getElement();
        pos = (pos == objetos->last()) ? nullptr : objetos->next(pos);
        if (!objeto) continue;
        auto* collider = objeto->getComponent<TilemapCollider>();
        if (!collider || !collider->sincronizar()) continue;
        if (physics && objeto->getComponent<RigidBody>()) refreshRigidBody(objeto);
    }
}

void EditorController::setGuiaEje(int eje) {
    guiaEje = (eje >= 0 && eje <= 2) ? eje : -1;
}

void EditorController::alternarGuiaEje(int eje) {
    if (eje < 0 || eje > 2) return;
    guiaEje = (guiaEje == eje) ? -1 : eje;
}

void EditorController::clearGuiaEje() { guiaEje = -1; }

void EditorController::setGizmoTarget(const GizmoTarget& target) {
    gizmoTarget = target;
}

void EditorController::clearGizmoTarget() { gizmoTarget = GizmoTarget{}; }

bool EditorController::addComponent(GameObject* object,
                                    std::unique_ptr<Component> component) {
    if (!scene || !scene->contains(object) || !component) return false;
    const std::string tipo = nombreSimpleTipo(typeid(*component));
    if (!CatalogoComponentes::instancia().puedeAgregar(*object, tipo)) return false;
    RigidBody* body = dynamic_cast<RigidBody*>(component.get());
    if (Model* model = dynamic_cast<Model*>(component.get()))
        model->setAssetManager(assets);
    object->addComponent(std::move(component));
    // En un proyecto 2D el cuerpo nace restringido al plano XY.
    if (body && proyectoEs2D()) body->fijarRestricciones2D();
    if (physics && body) physics->addRigidBody(body);
    object->setDirty(true);
    if (events) {
        events->publish({SceneEventType::ComponentStructureChanged,
                         object->getHandle(), ObjetoHandle{}, object->getId()});
    }
    return true;
}

bool EditorController::removeComponent(GameObject* object, Component* component) {
    return extraerComponente(object, component) != nullptr;
}

std::unique_ptr<Component> EditorController::extraerComponente(
    GameObject* object, Component* component) {
    if (!scene || !scene->contains(object) || !component) return nullptr;
    // El gizmo puede estar editando el transform local (myTransform) del
    // collider que se va a borrar: desarmarlo ANTES de liberar el componente.
    // Hacer dynamic_cast despues de deleteComponent() es use-after-free (el
    // puntero queda colgante y __dynamic_cast muere al leer el RTTI).
    if (Tilemap* tilemap = dynamic_cast<Tilemap*>(component)) {
        for (int i = 0; i < tilemap->cantidadCapas(); ++i) {
            if (const CapaTilemap* c = tilemap->capa(i);
                c && c->transform && c->transform.get() == gizmoTarget.local) {
                clearGizmoTarget();
                break;
            }
        }
    }
    if (Collider* collider = dynamic_cast<Collider*>(component)) {
        if (collider->getTransform() == gizmoTarget.local)
            clearGizmoTarget();
        // El RigidBody guarda su collider por puntero y lo usa en cada
        // update/sync (syncPhysicsToGameObject): si se libera el collider sin
        // desacoplarlo, queda un puntero colgante (heap-use-after-free).
        // Des-registrar el cuerpo del mundo y dejarlo inerte (collider=null)
        // ANTES de extraerlo.
        if (RigidBody* body = object->getComponent<RigidBody>()) {
            if (physics) physics->removeRigidBody(body);
            body->detachCollider();
        }
    }
    if (physics) {
        if (auto* body = dynamic_cast<RigidBody*>(component))
            physics->removeRigidBody(body);
    }
    std::unique_ptr<Component> extraido = object->extractComponent(component);
    if (extraido && events) {
        events->publish({SceneEventType::ComponentStructureChanged,
                         object->getHandle(), ObjetoHandle{}, object->getId()});
    }
    return extraido;
}

bool EditorController::aplicarBytesComponente(GameObject* object,
                                              Component* target,
                                              const std::vector<char>& bytes) {
    if (!scene || !scene->contains(object) || !target || bytes.empty())
        return false;
    if (!object->getComponents() || !object->getComponents()->isElement(target))
        return false;

    RigidBody* body = dynamic_cast<RigidBody*>(target);
    if (body && physics) physics->removeRigidBody(body);
    if (Model* model = dynamic_cast<Model*>(target))
        model->setAssetManager(assets);

    const bool ok = PortapapelesComponente::aplicarBytes(*target, *object, bytes);
    if (body) {
        if (proyectoEs2D()) body->fijarRestricciones2D();
        if (physics && body->getRigidBody()) physics->addRigidBody(body);
    } else if (Collider* collider = dynamic_cast<Collider*>(target)) {
        if (object->getComponent<RigidBody>())
            refreshRigidBody(object);
        else
            collider->invalidateCollisionShape();
    } else if (dynamic_cast<Transform*>(target)) {
        if (RigidBody* rb = object->getComponent<RigidBody>())
            rb->syncGameObjectToPhysics();
    } else if (dynamic_cast<Tilemap*>(target)) {
        if (TilemapCollider* tc = object->getComponent<TilemapCollider>()) {
            tc->sincronizar();
            if (object->getComponent<RigidBody>()) refreshRigidBody(object);
        }
    }
    if (ok) object->setDirty(true);
    return ok;
}

std::string EditorController::deshacer() {
    return gestorComandos.deshacer();
}

std::string EditorController::rehacer() {
    return gestorComandos.rehacer();
}

bool EditorController::puedeDeshacer() const noexcept {
    return gestorComandos.puedeDeshacer();
}

bool EditorController::puedeRehacer() const noexcept {
    return gestorComandos.puedeRehacer();
}
