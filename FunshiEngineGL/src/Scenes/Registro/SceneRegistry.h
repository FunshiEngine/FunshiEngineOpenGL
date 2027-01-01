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
#ifndef SCENE_REGISTRY_H
#define SCENE_REGISTRY_H

#include <cstdint>
#include <memory>
#include <set>
#include <typeinfo>
#include <unordered_map>
#include <vector>

#include "../../Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h"
#include "../../Estructuras/Trees/ArbolesEnlazados/ArbolEnlazado.h"
#include "../../Objetos/ObjetoHandle.h"
#include "VistasComponentes.h"

class Component;
class GameObject;
template <typename E> class Position;

/**
 * Owns all scene GameObjects and the structural hierarchy.
 *
 * The tree and linear list expose raw pointers only as non-owning views. A
 * caller must never delete an object returned by this class.
 */
class SceneRegistry {
private:
    std::vector<std::unique_ptr<GameObject>> ownedGameObjects;
    ArbolEnlazado<GameObject*> entitys;
    ListaDE<GameObject*> gameObjects;
    // La vista lineal solo se reconstruye tras una mutacion; GameScene la
    // consulta 2 veces por frame y reconstruir siempre fugaba nodos.
    bool viewDirty = true;

    // IDs liberados por borrados definitivos (no deshechos). Se reutilizan del
    // menor al mayor antes de volver a max+1. restoreSubtree y createObject con
    // id explicito los retiran para que no se repartan dos veces.
    std::set<int> idsLibres_;

    // Slot denso de cada objeto registrado: indice en slots_, que guarda el
    // objeto y su ObjetoHandle. El handle nunca se reutiliza, asi que hace de
    // generacion del slot: un slot liberado y vuelto a ocupar tiene otro
    // handle. Los slots libres se reutilizan antes de agrandar el vector.
    struct SlotObjeto {
        GameObject* objeto = nullptr;
        ObjetoHandle handle{};
    };
    std::vector<SlotObjeto> slots_;
    std::vector<std::uint32_t> slotsLibres_;
    std::unordered_map<std::uint64_t, std::uint32_t> slotPorHandle_;
    std::unordered_map<const GameObject*, Position<GameObject*>*> posicionPorObjeto_;
    std::unordered_map<int, GameObject*> indicePorId_;
    int maxIdVisto_ = 0;
    // Se activa cuando se registra un objeto con el id de otro objeto que ya
    // esta registrado (indice de escena editado a mano). Vuelve a false al
    // vaciar la escena o reemplazar la raiz.
    bool idsRepetidos_ = false;
    int enCargaLote_ = 0;
    std::uint64_t revisionEstructura_ = 1u;
    mutable std::uint64_t revisionEtiquetasCache_ = 0u;
    mutable std::uint64_t revisionEstructuraCache_ = 0u;
    mutable std::unordered_map<std::string, std::vector<GameObject*>> indicePorEtiqueta_;
    // Altas y bajas de componentes de los objetos registrados: cada objeto
    // registrado recibe la direccion de este contador y lo incrementa al
    // agregar, quitar o extraer un componente.
    std::uint64_t revisionComponentes_ = 1u;
    VistasComponentes vistasComponentes_;
    // Ultima pasada de transforms globales hecha por este registro y la
    // revision de estructura con la que se hizo.
    std::uint64_t pasadaTransforms_ = 0u;
    std::uint64_t revisionEstructuraPasada_ = 0u;

    template <typename T>
    static bool esComponenteDe(const Component* componente) {
        return dynamic_cast<const T*>(componente) != nullptr;
    }

    void createDefaultRoot();
    void refreshTransformOrigins(Position<GameObject*>* parent);
    void registrarIndicesObjeto(GameObject* obj, Position<GameObject*>* pos);
    void desregistrarIndicesObjeto(GameObject* obj);
    void vaciarIndices();
    void asegurarIndiceEtiquetas() const;

public:
    SceneRegistry();
    ~SceneRegistry();

    // Non-owning compatibility views. The registry remains the sole owner.
    ArbolEnlazado<GameObject*>* getEntitysTree() noexcept { return &entitys; }
    ListaDE<GameObject*>* getGameObjects() noexcept { return &gameObjects; }

    void refreshGameObjectView();
    // Modo carga en lote: difiere refreshGameObjectView() hasta terminar
    // toda la insercion del arbol (carga O(N) en lugar de O(N^2)).
    void iniciarCargaLote() noexcept { ++enCargaLote_; }
    void finalizarCargaLote();
    // Non-owning pointer into ownedGameObjects.
    GameObject* getRoot() const noexcept;
    // Pertenencia por direccion: true si hay un objeto registrado en esa
    // direccion. Quien guarda un puntero entre cuadros valida con contiene o
    // resolver por handle, que distinguen un objeto nuevo que ocupa la
    // direccion de uno borrado.
    bool contains(GameObject* object) const noexcept;
    // Objeto registrado con ese handle, o nullptr. O(1) por el slot.
    GameObject* resolver(ObjetoHandle handle) const noexcept;
    bool contiene(ObjetoHandle handle) const noexcept;

    // Slots densos: cada objeto registrado ocupa un indice en [0,
    // capacidadSlots()) mientras esta en la escena. Al salir (borrado o
    // takeSubtree) el slot queda libre y lo toma el siguiente objeto que se
    // registre; un objeto restaurado conserva su handle pero puede ocupar
    // otro slot. Sirven para indexar estructuras paralelas por objeto.
    static constexpr std::uint32_t kSinSlot = 0xFFFFFFFFu;
    // Slot del objeto, o kSinSlot si no esta registrado.
    std::uint32_t slotDe(const GameObject* object) const noexcept;
    // Objeto y handle que ocupan el slot; nullptr y handle invalido si el
    // slot esta libre o fuera de rango.
    GameObject* objetoEnSlot(std::uint32_t slot) const noexcept;
    ObjetoHandle handleEnSlot(std::uint32_t slot) const noexcept;
    // Cantidad de slots (ocupados y libres): cota superior de slotDe + 1.
    std::size_t capacidadSlots() const noexcept { return slots_.size(); }

    // Ownership of object is transferred to the registry.
    GameObject* createObject(std::unique_ptr<GameObject> object,
                             GameObject* parent = nullptr);
    // Menor id libre o max+1 (minimo 1). No reserva: es una consulta para el
    // serializador y para quien necesite anticipar el id.
    int siguienteIdDisponible() const noexcept;
    // Toma el menor id libre (lo saca de la lista) o max+1. Lo usa createObject
    // y el serializador al sanar un hijo con id 0.
    int reservarSiguienteId();
    // Cambia el id de un objeto registrado y actualiza el indice por id, los
    // ids libres y el maximo visto. Devuelve false si el objeto no esta
    // registrado, el id es negativo o lo usa otro objeto.
    bool cambiarId(GameObject* object, int nuevoId);
    bool replaceRoot(std::unique_ptr<GameObject> root);
    bool deleteObject(GameObject* object);
    bool deleteObjectByID(int id);
    bool reparent(GameObject* object, GameObject* parent,
                  bool preservarPoseMundial = true);
    void clear();

    // Operaciones de undo/redo: desacoplan ownership del GameObject de la
    // estructura de arbol. takeSubtree devuelve los unique_ptr que poseia el
    // registro (y desconecta los nodos del arbol) para que un comando los
    // conserve y los restaure con restoreSubtree. No se permite desacoplar la
    // raiz (id 0).
    GameObject* getObjectByID(int id) const;
    // true cuando la vista plana esta al dia y ningun id esta repetido: el
    // objeto que devuelve getObjectByID es entonces el primero de la vista con
    // ese id (o la raiz, que la vista no incluye).
    bool indicePorIdCoincideConVista() const noexcept {
        return !viewDirty && !idsRepetidos_;
    }
    // Consulta O(1) amortizada de objetos por etiqueta (reconstruye el mapa
    // solo si cambio la estructura de escena o el tag de algun GameObject).
    const std::vector<GameObject*>& obtenerObjetosPorEtiqueta(const std::string& etiqueta) const;

    // Vista por tipo de componente: pares (objeto, componente) con cada
    // componente que es un T o deriva de T, en el orden de la vista plana
    // (preorden, sin la raiz) y, dentro de un objeto, en orden de insercion.
    // Pone al dia la vista plana y reconstruye la del tipo solo si cambio la
    // estructura de la escena o algun objeto registrado agrego o quito
    // componentes. La lista es valida hasta la siguiente mutacion de la
    // escena: no se puede pedir la misma vista ni modificar la escena
    // mientras se la recorre (quien llama codigo que pueda hacerlo, como los
    // scripts, copia primero lo que necesita).
    template <typename T>
    const std::vector<ParComponente>& vistaComponentes() {
        refreshGameObjectView();
        return vistasComponentes_.obtener(typeid(T), &esComponenteDe<T>, gameObjects,
                                          {revisionEstructura_, revisionComponentes_});
    }
    // Contador de altas y bajas de componentes en los objetos registrados.
    std::uint64_t revisionComponentes() const noexcept { return revisionComponentes_; }
    // Reconstrucciones de vistas por tipo hechas por este registro.
    std::uint64_t reconstruccionesVistasComponentes() const noexcept {
        return vistasComponentes_.reconstrucciones();
    }
    // Calcula los transforms globales de la raiz y de los objetos de la vista
    // plana en preorden, cada uno con el global de su padre ya calculado, y
    // los deja fijados hasta que cambie algun Transform o alguna jerarquia
    // (ver Entity::getGlobalTransform). Los resultados son los mismos que da
    // getGlobalTransform consultado objeto por objeto. Si la ultima pasada de
    // este registro sigue vigente no recorre nada.
    void actualizarTransformsGlobales();
    std::vector<std::unique_ptr<GameObject>> takeSubtree(GameObject* object);
    GameObject* restoreSubtree(std::vector<std::unique_ptr<GameObject>> objects,
                               GameObject* parent);
};

#endif
