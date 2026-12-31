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
#ifndef SCENE_OBJECT_TREE_H
#define SCENE_OBJECT_TREE_H

#include <functional>
#include <string>
#include <unordered_set>
#include <vector>

#include "../../Herramientas/TreeGUI/TreeGUI.h"
#include "FilasJerarquia.h"
#include "MenuCrearInterfaz.h"
#include "../../Objetos/ObjetoHandle.h"

class Component;
class GameObject;
class SceneRegistry;
class EditorController;
class EventBus;
class IconosGUI;
class CatalogoIconos;
class MapaAtajosEditor;

/**
 * Widget reutilizable que dibuja la jerarquia de la escena: una fila por
 * GameObject con icono, nombre, colapso/expansion con estado persistente,
 * renombrado en linea, menu contextual y drag & drop.
 *
 * Es un componente puro de contenido: se dibuja dentro de la ventana activa
 * de ImGui (no abre/cierra ventanas). Se enlaza a la escena con bindScene(),
 * igual que los paneles de GUI.
 *
 * El delete y el reparent se aplican de forma diferida (tras el recorrido)
 * para no invalidar los iteradores del arbol mientras se dibuja.
 */
class SceneObjectTree {
public:
    SceneObjectTree() = default;
    ~SceneObjectTree();

    // No se copia: posee una suscripcion al EventBus.
    SceneObjectTree(const SceneObjectTree&) = delete;
    SceneObjectTree& operator=(const SceneObjectTree&) = delete;

    void bindScene(SceneRegistry* value, EditorController* controller,
                   EventBus* bus, bool preservarEstado = false);
    void setIconosGUI(IconosGUI* iconos);
    // Nombre de la escena abierta, para la fila de la raiz. Sin el, la fila
    // muestra el nombre del objeto raiz.
    void setNombreEscena(std::function<std::string()> nombre) {
        nombreEscena_ = std::move(nombre);
    }
    // Icono de cada fila segun el componente principal del objeto.
    void setResolutorIconos(const CatalogoIconos* resolutor);
    void setProveedorAtajos(std::function<const MapaAtajosEditor*()> proveedor) {
        proveedorAtajos_ = std::move(proveedor);
    }
    // Texto del buscador: muestra los objetos cuyo nombre lo contiene y sus
    // padres (abiertos), y oculta el resto. nullptr o "" muestra todo.
    void setFiltro(const char* filtro);
    void draw();
    // true si el ultimo draw() con filtro no encontro ningun objeto.
    bool sinResultados() const noexcept { return sinResultados_; }

    const std::set<int>& nodosAbiertos() const noexcept { return openNodeIds_; }
    const std::vector<GameObject*>& ordenVisible() const noexcept {
        return ordenVisible_;
    }
    // Filas de objetos que dibujo el ultimo draw(): las que caen en la
    // ventana mas la que se renombra, la del menu abierto y la arrastrada.
    std::size_t filasDibujadas() const noexcept { return filasDibujadas_; }
    void fijarNodosAbiertos(const std::set<int>& ids) {
        openNodeIds_ = ids;
        sincronizarAperturaImGui_ = true;
    }

private:
    TreeIG::RowResult drawRow(GameObject* object, bool wasOpen);
    void dibujarFilas();
    void dibujarFila(std::size_t indice);
    // Fila de la escena (la raiz): la selecciona para ver sus propiedades y
    // ofrece vaciarla. Tambien recibe objetos para llevarlos a la raiz.
    void dibujarFilaEscena();
    std::string nombreEscenaVisible() const;
    void applyDeferredOperations();
    void resetState(bool limpiarNodosAbiertos = true);
    void unbind();
    void dibujarDialogosModales();
    void manejarAtajos();
    static bool esDescendiente(GameObject* nodo, GameObject* ancestro);
    // Handles de los objetos, en el mismo orden.
    static std::vector<ObjetoHandle> handlesDe(const std::vector<GameObject*>& objetos);
    // Objetos de la escena con esos handles, en el mismo orden; omite los que
    // ya no estan registrados.
    std::vector<GameObject*> resolverObjetos(const std::vector<ObjetoHandle>& handles) const;
    void prepararFiltro();
    ImTextureID iconoDe(GameObject* object) const;

    SceneRegistry* scene = nullptr;
    EditorController* editor = nullptr;
    EventBus* events = nullptr;
    size_t eventSubscription = 0;
    IconosGUI* iconosGUI = nullptr;
    const CatalogoIconos* resolutorIconos_ = nullptr;

    // Buscador: texto vigente, objetos que se muestran con el filtro y
    // objetos que tienen hijos (sin hijos la fila no lleva flecha).
    std::string filtro_;
    std::unordered_set<const GameObject*> visibles_;
    std::unordered_set<const GameObject*> conHijos_;
    bool sinResultados_ = false;
    // Borde izquierdo de las filas: el fondo de la seleccion va de aca al
    // borde derecho, cubriendo tambien la sangria de los hijos.
    float izquierdaFilas_ = 0.0f;

    // Nodos abiertos en la jerarquia indexados por ID estable del GameObject,
    // de modo que el arbol no se colapse al restaurar snapshot de simulacion.
    std::set<int> openNodeIds_;
    bool sincronizarAperturaImGui_ = false;
    // Estado de renombrado en linea (doble click o menu Renombrar).
    GameObject* renombrando = nullptr;
    GameObject* objetoSeleccionPendiente = nullptr;
    ImVec2 posicionInicioSeleccion = ImVec2(0.0f, 0.0f);
    GameObject* objetoBajoMouseAlSoltar_ = nullptr;
    // Ancla de la seleccion por rango (Mayus+clic). Dura entre cuadros, asi
    // que se guarda por handle: si el objeto se borra deja de resolver.
    ObjetoHandle anclaSeleccion_{};
    bool seleccionConShiftPendiente_ = false;
    bool seleccionConCtrlPendiente_ = false;
    bool seleccionConAltPendiente_ = false;
    std::function<const MapaAtajosEditor*()> proveedorAtajos_;
    std::vector<GameObject*> ordenVisible_;
    // Filas del cuadro en preorden (se reutiliza entre cuadros) y ancestros
    // de la fila que se dibuja.
    std::vector<FilaJerarquia> filas_;
    std::vector<int> ancestros_;
    std::size_t filasDibujadas_ = 0;
    // Objeto con su menu contextual abierto en el ultimo cuadro (solo se
    // compara la direccion, nunca se desreferencia).
    const GameObject* objetoMenuAbierto_ = nullptr;
    // Operaciones diferidas: esperan al final del recorrido para mutar el
    // arbol con seguridad.
    std::vector<GameObject*> objetosAEliminar_;
    GameObject* objetoAReParentar = nullptr;
    GameObject* objetoPadreNuevo = nullptr;
    // Archivo del explorador soltado sobre una fila (diferido como el resto).
    std::string archivoSoltado_;
    GameObject* objetoDestinoArchivo_ = nullptr;
    // Componente arrastrado desde el Inspector y soltado sobre una fila.
    int origenObjetoComponente_ = -1;
    Component* componenteSoltado_ = nullptr;
    GameObject* objetoDestinoComponente_ = nullptr;
    // Portapapeles de copiar/pegar (Ctrl+C/X/V): soporta uno o varios objetos
    // raiz (sin descendientes duplicados). Pegar conserva el portapapeles;
    // cortar lo vacia al pegar y agrupa la operacion en un solo ComandoAgrupado.
    // Dura entre cuadros: guarda handles y se resuelve al pegar.
    std::vector<ObjetoHandle> objetosCopiados_;
    bool cortePendiente = false;
    std::vector<GameObject*> objetosAPegar_;
    GameObject* padreDePegado = nullptr;
    // Creacion diferida desde el menu contextual de la escena o de un objeto:
    // se ejecuta al terminar el recorrido del arbol para no invalidar iteradores.
    GameObject* padreCreacionPendiente_ = nullptr;
    bool crearSimplePendiente_ = false;
    bool crearUiPendiente_ = false;
    MenuCrearInterfaz::ElementoUI elementoUiPendiente_ =
        MenuCrearInterfaz::ElementoUI::Canvas;
    // Desanidar a raiz diferido: uno o varios objetos a mover a la raiz.
    std::vector<GameObject*> objetosADesanidar_;

    // Estado de dialogos modales (click derecho -> Cambiar ID / Renombrar / Eliminar).
    std::function<std::string()> nombreEscena_;
    bool vaciarEscenaPendiente_ = false;

    enum class DialogoTipo { Ninguno, CambiarID, Renombrar, Eliminar, CrearPrefab, VaciarEscena };
    DialogoTipo dialogoActivo = DialogoTipo::Ninguno;
    GameObject* objetoEnDialogo = nullptr;
    // Objetos a borrar mientras el dialogo Eliminar sigue abierto (por handle).
    std::vector<ObjetoHandle> objetosEnDialogoEliminar_;
    char bufferDialogo[256] = "";
    // Aviso del dialogo Cambiar ID cuando el id pedido ya lo usa otro objeto.
    std::string errorDialogoId_;
    bool dialogoRecienAbierto = false; // para abrir el popup solo la primera vez
};

#endif