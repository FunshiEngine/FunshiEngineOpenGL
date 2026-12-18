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
#ifndef EDITOR_CONTROLLER_H
#define EDITOR_CONTROLLER_H

template <typename E> class ListaDE;
#include "HerramientaTerreno.h"
#include "HerramientaTilemap.h"
#include "ModoViewport.h"
#include <functional>
#include <memory>
#include <vector>

#include "Comandos/GestorComandos.h"
#include "../../Configuracion/DimensionProyecto.h"

class Component;
class GameObject;
class PhysicsEngine;
class SceneRegistry;
class EventBus;
class Transform;
class AssetManager;
class PrefabLibrary;

// Deleter para unique_ptr<PrefabLibrary> definido en el .cpp
struct PrefabLibraryDeleter {
    void operator()(PrefabLibrary* ptr) noexcept;
};

// Objetivo generico del gizmo: el Transform LOCAL a editar mas el Transform
// GLOBAL del contexto padre (para recomponer/mover en espacio local). Con
// owner = objeto con RigidBody a sincronizar tras la edicion.
//
// Es la misma maquinaria para editar el transform de un GameObject o el
// transform local (offset) de un componente como un collider: cambia el par
// {local, parentGlobal} y el gizmo hace lo mismo.
struct GizmoTarget {
    Transform* local = nullptr;
    Transform* parentGlobal = nullptr;
    GameObject* owner = nullptr;
};

/**
 * Application-facing editor operations. It does not own the registry or
 * physics world; both are injected and outlive this controller.
 */
class EditorController {
private:
    SceneRegistry* scene = nullptr;
    PhysicsEngine* physics = nullptr;
    EventBus* events = nullptr;
    // Proveedor de assets de malla inyectado: se propaga a los Modelos3D que
    // crea el controlador para que compartan meshes (Flyweight).
    AssetManager* assets = nullptr;

    // Unica fuente de verdad de la seleccion del editor. `selected` es el
    // objeto primario (ancla de gizmo e inspectores); `seleccion_` guarda la
    // seleccion multiple ordenada (siempre contiene a `selected` cuando no es
    // nulo).
    GameObject* selected = nullptr;
    std::vector<GameObject*> seleccion_;

    // Objetivo del gizmo cuando NO es el transform del objeto seleccionado
    // (p. ej. el offset local de un collider). Se limpia al cambiar de
    // seleccion o borrar objetos.
    GizmoTarget gizmoTarget;

    // Proveedor de la dimension del proyecto (lo inyecta GameScene, que es
    // quien la conoce). Se usa para restringir los cuerpos al plano cuando el
    // proyecto es 2D, reutilizando el freeze por ejes del RigidBody.
    std::function<DimensionProyecto()> dimensionProvider;

    // Guia de eje activa: 0 = X, 1 = Y, 2 = Z, -1 = ninguna. Es la fuente de
    // verdad compartida por los tres consumidores de la funcionalidad:
    // el input (X/Y/Z la alternan), el gizmo (mientras haya guia NO se dibuja,
    // porque la guia ya limita el movimiento del objeto a un unico eje) y el
    // renderer (dibuja la recta). Se limpia sola al cambiar de seleccion.
    int guiaEje = -1;

    // Gestor de comandos para undo/redo
    GestorComandos gestorComandos;
    // Pintado de tiles en la escena: lo comparten el panel del Tilemap y la
    // escena, que ambos conocen al controlador.
    HerramientaTilemap herramientaTilemap;
    // Pinceles del terreno: lo comparten el panel del Terreno y la escena.
    HerramientaTerreno herramientaTerreno;
    ModoViewport modoViewport_ = ModoViewport::Seleccion;
    bool focoRetenido_ = false;

    // Biblioteca de prefabs (deleter definido en .cpp para evitar incluir header)
    std::unique_ptr<PrefabLibrary, PrefabLibraryDeleter> prefabLibrary;

    // true si el proyecto actual es 2D, segun el proveedor inyectado.
    bool proyectoEs2D() const;
    void notificarCambioSeleccion(GameObject* anteriorPrimario);
    void depurarSeleccionSubarbol(GameObject* raizSubarbol);

public:
    EditorController(SceneRegistry* scene, PhysicsEngine* physics = nullptr,
                     EventBus* events = nullptr,
                     AssetManager* assetsManager = nullptr);

    void setScene(SceneRegistry* scene) noexcept;
    SceneRegistry* getScene() const noexcept { return scene; }
    // Inyecta el proveedor de dimension (GameScene). Sin el, el controlador
    // asume 3D y no restringe ningun eje.
    void setDimensionProvider(std::function<DimensionProyecto()> provider);
    void setPhysics(PhysicsEngine* physics) noexcept;
    void setEventBus(EventBus* events) noexcept;
    void setAssetManager(AssetManager* assetsManager) noexcept;
    // Proveedor de assets de malla: lo consultan los paneles que necesitan los
    // datos del modelo (por ejemplo, las regiones con material de una malla).
    AssetManager* getAssetManager() const noexcept { return assets; }
    PrefabLibrary* getPrefabLibrary() noexcept { return prefabLibrary.get(); }
    const PrefabLibrary* getPrefabLibrary() const noexcept { return prefabLibrary.get(); }

    // Raw pointers are non-owning scene views.
    GameObject* createGameObject(std::unique_ptr<GameObject> object,
                                 GameObject* parent = nullptr);
    bool deleteGameObject(GameObject* object);
    bool deleteObjectByID(int id);
    bool reparentGameObject(GameObject* object, GameObject* parent);
    // Copia profunda del objeto y su subarbol como hijo de `parent` (raiz si
    // es nulo). Inserta cada copia con createGameObject y registra sus
    // cuerpos. Comparte el clonador con la gestion de objetos desde scripts.
    GameObject* duplicarObjeto(GameObject* original, GameObject* parent);
    // Extrae el subarbol sin destruirlo (para undo de borrar): desregistra sus
    // cuerpos, limpia seleccion/gizmo si apuntan adentro y lo saca del
    // registro. La raiz no se extrae (vacio).
    std::vector<std::unique_ptr<GameObject>> extraerSubarbol(
        GameObject* object);
    // Restaura un subarbol extraido bajo `parent` (raiz si nulo o ausente) y
    // re-registra sus cuerpos. Devuelve la cima restaurada.
    GameObject* restaurarSubarbol(
        std::vector<std::unique_ptr<GameObject>> nodos, GameObject* parent);
    void clearScene();
    bool addComponent(GameObject* object, std::unique_ptr<Component> component);
    bool removeComponent(GameObject* object, Component* component);
    // Extraccion sin destruir (para undo): espeja removeComponent pero devuelve
    // el componente vivo en vez de liberarlo. Null si no estaba.
    std::unique_ptr<Component> extraerComponente(GameObject* object,
                                                 Component* component);
    // Aplica un snapshot binario de PortapapelesComponente sobre un componente
    // existente de `object`, sincronizando fisica, mallas y tilemap de forma
    // segura (retira el RigidBody viejo antes de deserializar).
    bool aplicarBytesComponente(GameObject* object, Component* target,
                                const std::vector<char>& bytes);

    // Registra los RigidBody de TODA la escena en el mundo de fisica. Al
    // deserializar una escena, los componentes se crean con GameObject::
    // addComponent (no via EditorController), por lo que los cuerpos nunca
    // entran al mundo y los colliders quedan con la shape de respaldo (la malla
    // aun no estaba cargada). Este metodo invalida la shape (se reconstruye con
    // la malla ya disponible) y recrea+registra cada cuerpo.
    void registerSceneRigidBodies();

    // Recrea y re-registra el RigidBody de UN objeto: invalida la shape del
    // collider (se reconstruye lazy con el radio/escala/malla actual), saca el
    // cuerpo viejo del mundo, lo crea de nuevo con la shape fresca y lo
    // vuelve a agregar. Se usa cuando cambia el radio del collider desde la
    // GUI: de lo contrario la shape de Bullet queda cacheada con el radio
    // inicial (esfera/caja invisible mas grande/smaller) y la fisica choca
    // con esa forma stale.
    void refreshRigidBody(GameObject* object);
    // Pone al dia la colision de los terrenos de la escena cuando cambian sus
    // datos (pinceles, deshacer, CLI): los cambios por region rehacen solo sus
    // bloques; el resto recrea la forma. Se llama una vez por frame.
    void sincronizarTerrenos(ListaDE<GameObject*>* objetos);
    // Reconstruye automaticamente la colision de los Tilemap cuando cambian
    // sus celdas, capas o formas de colision por tile.
    void sincronizarTilemaps(ListaDE<GameObject*>* objetos);

    // Seleccion del editor: unica fuente de verdad compartida por GUI y gizmo.
    GameObject* getSelectedObject() const noexcept { return selected; }
    const std::vector<GameObject*>& getSeleccion() const noexcept {
        return seleccion_;
    }
    std::size_t cantidadSeleccion() const noexcept { return seleccion_.size(); }
    bool estaSeleccionado(const GameObject* object) const noexcept;
    // Valida que el objeto siga en la escena y propaga ObjectSelected.
    void selectObject(GameObject* object);
    void agregarASeleccion(GameObject* object);
    void quitarDeSeleccion(GameObject* object);
    void alternarSeleccion(GameObject* object);
    void seleccionarLista(const std::vector<GameObject*>& objetos,
                          GameObject* primario = nullptr);
    // Seleccion filtrada para operaciones en lote (sin raiz ni descendientes
    // cuyo ancestro ya esta seleccionado).
    std::vector<GameObject*> seleccionSinDescendientes() const;
    void clearSelection();

    // Objetivo del gizmo: si se setea un GizmoTarget, el gizmo de GameScene
    // edita ESE transform (local) en vez del del objeto seleccionado. Se usa
    // para editar el offset local del collider desde SettingsCollider*.
    void setGizmoTarget(const GizmoTarget& target);
    void clearGizmoTarget();
    bool hasGizmoTarget() const noexcept { return gizmoTarget.local != nullptr; }
    const GizmoTarget& getGizmoTarget() const noexcept { return gizmoTarget; }

    // Guia de eje (X/Y/Z): la recta que marca sobre que eje se mueve el objeto
    // seleccionado. "eje" es 0 = X, 1 = Y, 2 = Z. AlternarGuiaEje la enciende
    // como un interruptor (pulsar dos veces la misma tecla la apaga) y
    // setGuiaEje la fija outright (usada por los atajos de operacion al
    // cambiar de operacion). Con la guia activa el gizmo se apaga; al
    // deseleccionar el objeto la guia se limpia sola.
    int getGuiaEje() const noexcept { return guiaEje; }
    bool hayGuiaEje() const noexcept { return guiaEje >= 0; }
    void setGuiaEje(int eje);
    void alternarGuiaEje(int eje);
    void clearGuiaEje();

    // Sistema de comandos (undo/redo). deshacer/rehacer devuelven la descripcion
    // del comando aplicado (vacia si no habia nada que deshacer/rehacer) para que
    // la vista pueda avisarlo en la barra de estado.
    GestorComandos* getGestorComandos() noexcept { return &gestorComandos; }
    HerramientaTilemap& getHerramientaTilemap() noexcept { return herramientaTilemap; }
    HerramientaTerreno& getHerramientaTerreno() noexcept { return herramientaTerreno; }
    ModoViewport getModoViewport() const noexcept { return modoViewport_; }
    void setModoViewport(ModoViewport modo) noexcept { modoViewport_ = modo; }

    // Un panel desplegado del inspector que retiene el foco (retieneFoco) lo
    // avisa en cada frame que se dibuja; mientras tanto el clic en la escena no
    // cambia la seleccion. tomarFocoRetenido devuelve el aviso y lo consume.
    void retenerFoco() noexcept { focoRetenido_ = true; }
    bool tomarFocoRetenido() noexcept {
        const bool retenido = focoRetenido_;
        focoRetenido_ = false;
        return retenido;
    }
    std::string deshacer();
    std::string rehacer();
    bool puedeDeshacer() const noexcept;
    bool puedeRehacer() const noexcept;
};

#endif
