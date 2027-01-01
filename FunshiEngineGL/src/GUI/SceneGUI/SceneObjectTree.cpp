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
#include "SceneObjectTreeDetalle.h"
#include "../../Scenes/Editor/SeleccionMultiple.h"
#include "../../Localizacion/Localizacion.h"
#include "../Tema/Escala.h"
#include "../Widgets/Widgets.h"
#include "../Widgets/Busqueda.h"
#include "FilasJerarquia.h"
#include "IconoObjeto.h"
#include "../../Herramientas/IconosGUI/CatalogoIconos.h"

#include <algorithm>
#include <functional>

using Localizacion::Texto;

SceneObjectTree::~SceneObjectTree() { unbind(); }

void SceneObjectTree::unbind() {
    if (events && eventSubscription) events->unsubscribe(eventSubscription);
    eventSubscription = 0;
}

void SceneObjectTree::bindScene(SceneRegistry* value, EditorController* controller,
                                EventBus* bus, bool preservarEstado) {
    unbind();
    scene = value;
    editor = controller;
    events = bus;
    resetState(!preservarEstado);
    if (preservarEstado) sincronizarAperturaImGui_ = true;
    if (events) {
        // Mantener el estado interno coherente con la vida de los objetos.
        eventSubscription = events->subscribe([this](const SceneEvent& event) {
            auto coincide = [&](const GameObject* ptr) noexcept {
                return ptr != nullptr && ptr->getHandle() == event.object;
            };
            if (event.type == SceneEventType::ObjectDeleted) {
                if (event.objectId >= 0) openNodeIds_.erase(event.objectId);
                if (coincide(renombrando)) renombrando = nullptr;
                if (coincide(objetoSeleccionPendiente))
                    objetoSeleccionPendiente = nullptr;
                if (coincide(objetoBajoMouseAlSoltar_))
                    objetoBajoMouseAlSoltar_ = nullptr;
                auto purgarVector = [&](std::vector<GameObject*>& vec) {
                    vec.erase(std::remove_if(vec.begin(), vec.end(),
                                             [&](const GameObject* p) { return coincide(p); }),
                              vec.end());
                };
                auto purgarHandles = [&](std::vector<ObjetoHandle>& vec) {
                    vec.erase(std::remove(vec.begin(), vec.end(), event.object), vec.end());
                };
                if (anclaSeleccion_ == event.object) anclaSeleccion_ = ObjetoHandle{};
                purgarVector(objetosAEliminar_);
                if (coincide(objetoAReParentar)) objetoAReParentar = nullptr;
                if (coincide(objetoPadreNuevo)) objetoPadreNuevo = nullptr;
                if (coincide(objetoDestinoArchivo_))
                    objetoDestinoArchivo_ = nullptr;
                if (coincide(padreCreacionPendiente_))
                    padreCreacionPendiente_ = nullptr;
                purgarVector(objetosADesanidar_);
                purgarHandles(objetosEnDialogoEliminar_);
                if (coincide(objetoEnDialogo)) {
                    objetoEnDialogo = nullptr;
                    if (dialogoActivo != DialogoTipo::Eliminar ||
                        objetosEnDialogoEliminar_.empty()) {
                        dialogoActivo = DialogoTipo::Ninguno;
                    }
                }
                purgarHandles(objetosCopiados_);
                if (objetosCopiados_.empty()) cortePendiente = false;
                purgarVector(objetosAPegar_);
                if (coincide(padreDePegado)) {
                    padreDePegado = nullptr;
                }
                if (coincide(objetoDestinoComponente_) ||
                    (event.objectId >= 0 &&
                     event.objectId == origenObjetoComponente_)) {
                    origenObjetoComponente_ = -1;
                    componenteSoltado_ = nullptr;
                    objetoDestinoComponente_ = nullptr;
                }
            } else if (event.type == SceneEventType::SceneCleared) {
                // Limpiar solo punteros transitorios: conservar openNodeIds_ para
                // que el arbol no se cierre al terminar una simulacion o recargar.
                resetState(false);
                sincronizarAperturaImGui_ = true;
            }
        });
    }
}

void SceneObjectTree::setIconosGUI(IconosGUI* iconos) { iconosGUI = iconos; }

void SceneObjectTree::setResolutorIconos(const CatalogoIconos* resolutor) {
    resolutorIconos_ = resolutor;
}

void SceneObjectTree::setFiltro(const char* filtro) {
    filtro_ = Busqueda::filtroVacio(filtro) ? std::string() : std::string(filtro);
}

ImTextureID SceneObjectTree::iconoDe(GameObject* object) const {
    if (!object) return ImTextureID_Invalid;
    const std::string tipo = IconoObjeto::tipoParaIcono(
        [object](const std::string& nombre) { return object->hasComponent(nombre); });
    ImTextureID icono = ImTextureID_Invalid;
    if (resolutorIconos_)
        icono = resolutorIconos_->iconoPara(tipo.empty() ? std::string("Color") : tipo);
    if (icono == ImTextureID_Invalid && iconosGUI) icono = iconosGUI->getIconoGameObject();
    return icono;
}

// Recorre el arbol una vez por cuadro: anota que objetos tienen hijos y, con
// el buscador escrito, cuales se ven (los que coinciden y sus padres).
void SceneObjectTree::prepararFiltro() {
    visibles_.clear();
    conHijos_.clear();
    sinResultados_ = false;
    auto* tree = scene ? scene->getEntitysTree() : nullptr;
    if (!tree || tree->isEmpty()) return;
    const bool filtrando = !filtro_.empty();
    bool algunaCoincidencia = false;
    // Devuelve true si el nodo o alguno de sus descendientes coincide.
    std::function<bool(Position<GameObject*>*)> visitar = [&](Position<GameObject*>* pos) {
        auto* nodo = (TNodo<GameObject*>*)pos;
        GameObject* objeto = nodo->getElement();
        bool hijoVisible = false;
        if (!nodo->getChilds()->isEmpty()) {
            if (objeto) conHijos_.insert(objeto);
            TreeIG::forEachChild(nodo, [&](Position<GameObject*>* hijo) {
                hijoVisible = visitar(hijo) || hijoVisible;
            });
        }
        if (!objeto || !filtrando) return false;
        const bool coincide = Busqueda::coincide(objeto->inputName, filtro_.c_str());
        if (coincide) algunaCoincidencia = true;
        if (coincide || hijoVisible) visibles_.insert(objeto);
        return coincide || hijoVisible;
    };
    TreeIG::forEachChild((TNodo<GameObject*>*)tree->rootOfTree(),
                         [&](Position<GameObject*>* hijo) { visitar(hijo); });
    sinResultados_ = filtrando && !algunaCoincidencia;
}

void SceneObjectTree::resetState(bool limpiarNodosAbiertos) {
    if (limpiarNodosAbiertos) openNodeIds_.clear();
    renombrando = nullptr;
    objetoSeleccionPendiente = nullptr;
    objetoBajoMouseAlSoltar_ = nullptr;
    anclaSeleccion_ = ObjetoHandle{};
    seleccionConShiftPendiente_ = false;
    seleccionConCtrlPendiente_ = false;
    seleccionConAltPendiente_ = false;
    ordenVisible_.clear();
    objetosAEliminar_.clear();
    objetoAReParentar = nullptr;
    objetoPadreNuevo = nullptr;
    objetosADesanidar_.clear();
    objetosCopiados_.clear();
    cortePendiente = false;
    objetosAPegar_.clear();
    padreDePegado = nullptr;
    objetosEnDialogoEliminar_.clear();
    origenObjetoComponente_ = -1;
    componenteSoltado_ = nullptr;
    objetoDestinoComponente_ = nullptr;
    padreCreacionPendiente_ = nullptr;
    crearSimplePendiente_ = false;
    crearUiPendiente_ = false;
}

void SceneObjectTree::draw() {
    if (!scene) return;
    auto* tree = scene->getEntitysTree();
    if (!tree || tree->isEmpty()) return;
    objetoBajoMouseAlSoltar_ = nullptr;
    ordenVisible_.clear();
    prepararFiltro();
    izquierdaFilas_ = ImGui::GetCursorScreenPos().x;
    dibujarFilaEscena();
    if (sinResultados_) {
        ImGui::TextDisabled("%s", Localizacion::tr(Texto::SinResultados));
    }
    // Filas compactas con sangria de 16 px por nivel, como en el Inspector.
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,
                        ImVec2(ImGui::GetStyle().ItemSpacing.x, Ui::px(1.0f)));
    // Las filas visibles se deciden antes de dibujar (preorden, nodos
    // abiertos por ID estable del GameObject, filtro y renombrado) y solo se
    // dibujan las que caen en la ventana.
    aplanarFilasJerarquia(tree, openNodeIds_, filtro_.empty() ? nullptr : &visibles_, conHijos_,
                          renombrando, filas_);
    for (const FilaJerarquia& fila : filas_)
        if (!fila.renombrando) ordenVisible_.push_back(fila.objeto);
    dibujarFilas();
    sincronizarAperturaImGui_ = false;
    ImGui::PopStyleVar();
    if (objetoSeleccionPendiente) {
        const ImVec2 mouse = ImGui::GetIO().MousePos;
        const float deltaX = mouse.x - posicionInicioSeleccion.x;
        const float deltaY = mouse.y - posicionInicioSeleccion.y;
        constexpr float umbralArrastre = 6.0f;
        if (deltaX * deltaX + deltaY * deltaY >=
            umbralArrastre * umbralArrastre) {
            objetoSeleccionPendiente = nullptr;
        } else if (ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
            if (objetoBajoMouseAlSoltar_ == objetoSeleccionPendiente && editor) {
                const MapaAtajosEditor* mapa =
                    proveedorAtajos_ ? proveedorAtajos_() : nullptr;
                const bool alternarNoContinuo =
                    mapa ? mapa->coincideModificadores(
                               AccionEditor::SeleccionMultipleAlternar,
                               seleccionConCtrlPendiente_,
                               seleccionConShiftPendiente_,
                               seleccionConAltPendiente_)
                         : (seleccionConCtrlPendiente_ &&
                            seleccionConShiftPendiente_ &&
                            !seleccionConAltPendiente_);
                if (alternarNoContinuo) {
                    editor->alternarSeleccion(objetoSeleccionPendiente);
                    anclaSeleccion_ = objetoSeleccionPendiente->getHandle();
                } else if (seleccionConShiftPendiente_ &&
                           !seleccionConCtrlPendiente_ &&
                           !seleccionConAltPendiente_) {
                    GameObject* ancla = scene ? scene->resolver(anclaSeleccion_) : nullptr;
                    if (!ancla) ancla = editor->getSelectedObject();
                    auto rango = SeleccionMultiple::calcularRango(
                        ordenVisible_, ancla, objetoSeleccionPendiente);
                    if (!rango.empty()) {
                        editor->seleccionarLista(rango, objetoSeleccionPendiente);
                    } else {
                        editor->agregarASeleccion(objetoSeleccionPendiente);
                    }
                    if (!anclaSeleccion_.valido())
                        anclaSeleccion_ = objetoSeleccionPendiente->getHandle();
                } else {
                    editor->selectObject(objetoSeleccionPendiente);
                    anclaSeleccion_ = objetoSeleccionPendiente->getHandle();
                }
            }
            objetoSeleccionPendiente = nullptr;
            seleccionConShiftPendiente_ = false;
            seleccionConCtrlPendiente_ = false;
            seleccionConAltPendiente_ = false;
        }
    }
    applyDeferredOperations();
    manejarAtajos();
    // Clic en el vacio de la ventana deselecciona (para pegar a la raiz o
    // para soltar la seleccion). Solo al presionar, con la ventana enfocada
    // y sin nada bajo el mouse: no pelea con el arrastre ni con los popups.
    if (editor && ImGui::IsWindowHovered() &&
        ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) &&
        ImGui::IsMouseClicked(ImGuiMouseButton_Left) &&
        !ImGui::IsAnyItemHovered())
        editor->clearSelection();
    // Los dialogos modales deben dibujarse cada frame, fuera del recorrido
    // del arbol, para que ImGui los mantenga abiertos.
    dibujarDialogosModales();
}

std::string SceneObjectTree::nombreEscenaVisible() const {
    std::string nombre = nombreEscena_ ? nombreEscena_() : std::string();
    if (nombre.empty() && scene && scene->getRoot())
        nombre = scene->getRoot()->inputName;
    return nombre;
}

void SceneObjectTree::dibujarFilaEscena() {
    GameObject* raiz = scene ? scene->getRoot() : nullptr;
    if (!raiz) return;

    const std::string nombre = nombreEscenaVisible();
    const bool seleccionada = editor && editor->getSelectedObject() == raiz;
    ImGui::PushID("##FilaEscena");

    const float alto = Widgets::altoFila();
    const ImVec2 inicio = ImGui::GetCursorScreenPos();
    const float ancho = std::max(1.0f, ImGui::GetContentRegionAvail().x);
    const float derecha = inicio.x + ancho;
    const ImVec2 minimo(std::min(izquierdaFilas_, inicio.x), inicio.y);
    const ImVec2 maximo(derecha, inicio.y + alto);
    const bool encima = ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem) &&
                        ImGui::IsMouseHoveringRect(minimo, maximo);
    Widgets::fondoFila(minimo, maximo, seleccionada, encima);

    if (ImGui::InvisibleButton("##FilaEscenaBtn", ImVec2(ancho, alto)) && editor)
        editor->selectObject(raiz);
    if (ImGui::IsItemClicked(ImGuiMouseButton_Right) && editor)
        editor->selectObject(raiz);
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", Localizacion::tr(Texto::RaizEscenaAyuda));

    const ImTextureID iconoEscena =
        iconosGUI ? iconosGUI->getIconoEscena() : ImTextureID_Invalid;
    Widgets::contenidoFila(ImVec2(inicio.x + Ui::px(6.0f), inicio.y), alto,
                           iconoEscena, nombre.c_str(), nullptr, derecha);

    Widgets::comenzarEstiloMenus();
    if (ImGui::BeginPopupContextItem("MenuEscena")) {
        ImGui::TextDisabled("%s", nombre.c_str());
        ImGui::Separator();
        if (Widgets::opcionMenu(Localizacion::etiqueta(Texto::NuevoObjetoSimple).c_str())) {
            padreCreacionPendiente_ = raiz;
            crearSimplePendiente_ = true;
            crearUiPendiente_ = false;
        }
        MenuCrearInterfaz::ElementoUI elementoUi = MenuCrearInterfaz::ElementoUI::Canvas;
        if (MenuCrearInterfaz::dibujarDiferido(elementoUi)) {
            padreCreacionPendiente_ = raiz;
            crearSimplePendiente_ = false;
            crearUiPendiente_ = true;
            elementoUiPendiente_ = elementoUi;
        }
        ImGui::Separator();
        if (Widgets::opcionMenu(Localizacion::etiqueta(Texto::VerPropiedadesEscena).c_str()) &&
            editor)
            editor->selectObject(raiz);
        if (Widgets::opcionMenu(Localizacion::etiqueta(Texto::VaciarEscena).c_str())) {
            dialogoActivo = DialogoTipo::VaciarEscena;
            objetoEnDialogo = raiz;
            dialogoRecienAbierto = true;
        }
        ImGui::EndPopup();
    }
    Widgets::terminarEstiloMenus();

    // Soltar un objeto sobre la escena lo lleva al nivel superior.
    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ENTITY_NODE")) {
            GameObject* arrastrado = nullptr;
            std::memcpy(&arrastrado, payload->Data, sizeof(arrastrado));
            if (arrastrado && arrastrado != raiz) {
                const bool esGrupoSeleccionado =
                    editor && editor->cantidadSeleccion() > 1 &&
                    editor->estaSeleccionado(arrastrado);
                if (esGrupoSeleccionado || arrastrado->getParentEntity() != raiz) {
                    objetoAReParentar = arrastrado;
                    objetoPadreNuevo = raiz;
                }
            }
        }
        ImGui::EndDragDropTarget();
    }
    ImGui::PopID();
    ImGui::Separator();
}

// Dibuja las filas aplanadas con ImGuiListClipper. Las filas miden lo mismo
// salvo la que se renombra (su campo de texto es mas alto): esa se dibuja
// aparte, siempre, entre el tramo de arriba y el de abajo. La fila con el menu
// contextual abierto en el cuadro anterior y la que se esta arrastrando se
// dibujan aunque queden fuera de la ventana, para que el menu y el arrastre
// sigan vivos.
void SceneObjectTree::dibujarFilas() {
    filasDibujadas_ = 0;
    const int cantidad = static_cast<int>(filas_.size());
    GameObject* arrastrado = nullptr;
    if (const ImGuiPayload* payload = ImGui::GetDragDropPayload()) {
        if (payload->IsDataType("ENTITY_NODE") && payload->Data &&
            payload->DataSize == static_cast<int>(sizeof(GameObject*)))
            std::memcpy(&arrastrado, payload->Data, sizeof(arrastrado));
    }
    const GameObject* conMenu = objetoMenuAbierto_;
    objetoMenuAbierto_ = nullptr;
    int filaRenombre = -1;
    int filaMenu = -1;
    int filaArrastre = -1;
    for (int i = 0; i < cantidad; ++i) {
        const GameObject* objeto = filas_[static_cast<std::size_t>(i)].objeto;
        if (filas_[static_cast<std::size_t>(i)].renombrando) filaRenombre = i;
        if (conMenu && objeto == conMenu) filaMenu = i;
        if (arrastrado && objeto == arrastrado) filaArrastre = i;
    }

    auto dibujarTramo = [&](int desde, int hasta) {
        if (desde >= hasta) return;
        ImGuiListClipper recorte;
        recorte.Begin(hasta - desde);
        if (filaMenu >= desde && filaMenu < hasta) recorte.IncludeItemByIndex(filaMenu - desde);
        if (filaArrastre >= desde && filaArrastre < hasta)
            recorte.IncludeItemByIndex(filaArrastre - desde);
        while (recorte.Step()) {
            for (int i = recorte.DisplayStart; i < recorte.DisplayEnd; ++i)
                dibujarFila(static_cast<std::size_t>(desde + i));
        }
    };
    if (filaRenombre >= 0) {
        dibujarTramo(0, filaRenombre);
        dibujarFila(static_cast<std::size_t>(filaRenombre));
        dibujarTramo(filaRenombre + 1, cantidad);
    } else {
        dibujarTramo(0, cantidad);
    }
}

// Una fila con la misma pila de IDs y la misma sangria que tendria dentro de
// los TreeNode abiertos de sus ancestros: por cada ancestro, su id, el id de
// su TreeNode ("##fila") y un nivel de sangria.
void SceneObjectTree::dibujarFila(std::size_t indice) {
    const FilaJerarquia& fila = filas_[indice];
    ancestros_.clear();
    for (int a = fila.padre; a >= 0; a = filas_[static_cast<std::size_t>(a)].padre)
        ancestros_.push_back(a);
    for (auto it = ancestros_.rbegin(); it != ancestros_.rend(); ++it) {
        ImGui::PushID(filas_[static_cast<std::size_t>(*it)].objeto->getId());
        ImGui::PushID("##fila");
        ImGui::Indent();
    }
    const int id = fila.objeto->getId();
    ImGui::PushID(id);
    const TreeIG::RowResult resultado = drawRow(fila.objeto, fila.abierta);
    if (resultado.toggled) {
        if (fila.abierta)
            openNodeIds_.erase(id);
        else
            openNodeIds_.insert(id);
    }
    ImGui::PopID();
    for (std::size_t i = 0; i < ancestros_.size(); ++i) {
        ImGui::Unindent();
        ImGui::PopID();
        ImGui::PopID();
    }
    ++filasDibujadas_;
}

TreeIG::RowResult SceneObjectTree::drawRow(GameObject* object, bool wasOpen) {
    if (!object) return {};

    std::string etiqueta = object->inputName;
    if (etiqueta.empty()) etiqueta = demangle(typeid(*object).name());

    if (renombrando == object) {
        // Renombrado en linea (doble click o menu Renombrar): Enter commitea,
        // Escape cancela. No se dibujan los hijos mientras se edita.
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x);
        const bool commit = ImGui::InputText(
            "##renombrar", object->inputName, IM_ARRAYSIZE(object->inputName),
            ImGuiInputTextFlags_EnterReturnsTrue);
        const bool cancelado =
            ImGui::IsKeyPressed(ImGuiKey_Escape) && ImGui::IsItemActive();
        if (commit || cancelado || ImGui::IsItemDeactivatedAfterEdit()) {
            renombrando = nullptr;
            if (commit && events)
                events->publish({SceneEventType::ComponentChanged,
                                 object ? object->getHandle() : ObjetoHandle{},
                                 ObjetoHandle{},
                                 object ? object->getId() : -1});
        }
        return {};
    }

    // La fila ya paso el filtro al aplanar las filas visibles.
    const bool filtrando = !filtro_.empty();

    // Fila propia: fondo de seleccion, flecha del TreeNode e icono chico con
    // el nombre. El TreeNode sigue siendo el item (clic, flecha, arrastre y
    // menu contextual), pero sin texto ni fondo propios.
    const bool selected = editor && editor->estaSeleccionado(object);
    const bool tieneHijos = conHijos_.count(object) != 0;
    const float alto = Widgets::altoFila();
    const ImVec2 inicio = ImGui::GetCursorScreenPos();
    const float derecha = inicio.x + ImGui::GetContentRegionAvail().x;
    const ImVec2 minimo(std::min(izquierdaFilas_, inicio.x), inicio.y);
    const ImVec2 maximo(derecha, inicio.y + alto);
    const bool encima = ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem) &&
                        ImGui::IsMouseHoveringRect(minimo, maximo);
    Widgets::fondoFila(minimo, maximo, selected, encima);

    // Sin TreePush: la sangria y los IDs de los hijos los pone dibujarFila.
    ImGuiTreeNodeFlags nodeFlags = ImGuiTreeNodeFlags_OpenOnArrow |
                                   ImGuiTreeNodeFlags_SpanAvailWidth |
                                   ImGuiTreeNodeFlags_FramePadding |
                                   ImGuiTreeNodeFlags_NoTreePushOnOpen;
    if (!tieneHijos) nodeFlags |= ImGuiTreeNodeFlags_Leaf;
    // Con el buscador escrito, los padres de lo encontrado quedan abiertos.
    const bool forzarAbierto = filtrando && tieneHijos;
    ImGui::SetNextItemOpen(forzarAbierto || wasOpen, ImGuiCond_Always);

    const ImVec4 nada(0.0f, 0.0f, 0.0f, 0.0f);
    ImGui::PushStyleColor(ImGuiCol_Header, nada);
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, nada);
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, nada);
    const float relleno = Ui::px(4.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,
                        ImVec2(relleno, std::max(0.0f, (alto - ImGui::GetFontSize()) * 0.5f)));
    const bool nodeOpen = ImGui::TreeNodeEx("##fila", nodeFlags);
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(3);
    const bool toggled = !forzarAbierto && ImGui::IsItemToggledOpen();

    // El ID va a la derecha, en gris, como la cantidad de las carpetas.
    const std::string id = std::to_string(object->getId());
    Widgets::contenidoFila(ImVec2(inicio.x + ImGui::GetFontSize() + relleno * 2.0f, inicio.y), alto,
                           iconoDe(object), etiqueta.c_str(), id.c_str(), derecha);

    // Doble click izquierdo -> iniciar renombrado inline
    if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left) && editor) {
        editor->selectObject(object);
        renombrando = object;
        ImGui::SetKeyboardFocusHere(-1);
    }

    const bool hovered = ImGui::IsItemHovered();
    if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        objetoSeleccionPendiente = object;
        posicionInicioSeleccion = ImGui::GetIO().MousePos;
        seleccionConShiftPendiente_ = ImGui::GetIO().KeyShift;
        seleccionConCtrlPendiente_ = ImGui::GetIO().KeyCtrl;
        seleccionConAltPendiente_ = ImGui::GetIO().KeyAlt;
    }
    if (hovered && ImGui::IsMouseReleased(ImGuiMouseButton_Left))
        objetoBajoMouseAlSoltar_ = object;
    if (ImGui::IsItemClicked(ImGuiMouseButton_Right) && editor) {
        if (!editor->estaSeleccionado(object)) {
            editor->selectObject(object);
            anclaSeleccion_ = object->getHandle();
        }
    }

    // Menu contextual del objeto: crear hijos anidados + Cambiar ID, Renombrar,
    // Desanidar a raiz, Crear Prefab, Eliminar.
    Widgets::comenzarEstiloMenus();
    if (ImGui::BeginPopupContextItem("MenuObjeto")) {
        objetoMenuAbierto_ = object;
        ImGui::TextDisabled("%s", etiqueta.c_str());
        ImGui::Separator();
        if (Widgets::opcionMenu(Localizacion::etiqueta(Texto::NuevoObjetoSimple).c_str())) {
            padreCreacionPendiente_ = object;
            crearSimplePendiente_ = true;
            crearUiPendiente_ = false;
        }
        MenuCrearInterfaz::ElementoUI elementoUi = MenuCrearInterfaz::ElementoUI::Canvas;
        if (MenuCrearInterfaz::dibujarDiferido(elementoUi)) {
            padreCreacionPendiente_ = object;
            crearSimplePendiente_ = false;
            crearUiPendiente_ = true;
            elementoUiPendiente_ = elementoUi;
        }
        ImGui::Separator();
        if (Widgets::opcionMenu(Localizacion::etiqueta(Texto::CambiarID).c_str())) {
            dialogoActivo = DialogoTipo::CambiarID;
            objetoEnDialogo = object;
            errorDialogoId_.clear();
            std::snprintf(bufferDialogo, sizeof(bufferDialogo), "%d", object->getId());
            dialogoRecienAbierto = true;
        }
        if (Widgets::opcionMenu(Localizacion::etiqueta(Texto::Renombrar).c_str())) {
            dialogoActivo = DialogoTipo::Renombrar;
            objetoEnDialogo = object;
            std::snprintf(bufferDialogo, sizeof(bufferDialogo), "%s", object->inputName);
            dialogoRecienAbierto = true;
        }
        // Desanidar a raiz: si pertenece a una seleccion multiple, ofrece
        // desanidar todos los candidatos del grupo; si no, solo este objeto.
        GameObject* raizEscena = scene ? scene->getRoot() : nullptr;
        std::vector<GameObject*> candidatosDesanidar;
        if (editor && editor->cantidadSeleccion() > 1 &&
            editor->estaSeleccionado(object)) {
            for (GameObject* sel : editor->seleccionSinDescendientes()) {
                if (esCandidatoADesanidar(sel, raizEscena)) {
                    candidatosDesanidar.push_back(sel);
                }
            }
        } else if (esCandidatoADesanidar(object, raizEscena)) {
            candidatosDesanidar.push_back(object);
        }
        if (!candidatosDesanidar.empty()) {
            if (Widgets::opcionMenu(Localizacion::etiqueta(Texto::DesanidarARaiz).c_str())) {
                objetosADesanidar_ = std::move(candidatosDesanidar);
            }
        }
        if (Widgets::opcionMenu(Localizacion::etiqueta(Texto::CrearPrefab).c_str())) {
            dialogoActivo = DialogoTipo::CrearPrefab;
            objetoEnDialogo = object;
            std::snprintf(bufferDialogo, sizeof(bufferDialogo), "%s", object->inputName);
            dialogoRecienAbierto = true;
        }
        if (Widgets::opcionMenu(Localizacion::etiqueta(Texto::Eliminar).c_str())) {
            dialogoActivo = DialogoTipo::Eliminar;
            objetoEnDialogo = object;
            if (editor && editor->cantidadSeleccion() > 1 &&
                editor->estaSeleccionado(object)) {
                objetosEnDialogoEliminar_ = handlesDe(editor->seleccionSinDescendientes());
            } else {
                objetosEnDialogoEliminar_ = {object->getHandle()};
            }
            dialogoRecienAbierto = true;
        }
        ImGui::EndPopup();
    }
    Widgets::terminarEstiloMenus();

    // Drag & drop...
    if (ImGui::BeginDragDropSource()) {
        GameObject* draggable = object;
        ImGui::SetDragDropPayload("ENTITY_NODE", &draggable,
                                  sizeof(draggable));
        if (editor && editor->cantidadSeleccion() > 1 &&
            editor->estaSeleccionado(object)) {
            const std::size_t nGrupo = editor->seleccionSinDescendientes().size();
            const std::string resumen = std::to_string(nGrupo) + " objetos";
            ImGui::Text(Localizacion::tr(Texto::Moviendo), resumen.c_str());
        } else {
            ImGui::Text(Localizacion::tr(Texto::Moviendo), etiqueta.c_str());
        }
        ImGui::EndDragDropSource();
    }
    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* payload =
                ImGui::AcceptDragDropPayload("ENTITY_NODE")) {
            GameObject* arrastrado = nullptr;
            std::memcpy(&arrastrado, payload->Data, sizeof(arrastrado));
            if (arrastrado && arrastrado != object) {
                // Diferido: reparent muta el arbol durante el recorrido.
                objetoAReParentar = arrastrado;
                objetoPadreNuevo = object;
            }
        }
        // Archivo soltado desde el explorador sobre la fila: se aplica a ese
        // objeto (un prefab se instancia como hijo, un modelo/imagen/audio
        // reemplaza o agrega el componente que corresponde).
        if (const ImGuiPayload* archivo = ImGui::AcceptDragDropPayload("ARCHIVO_PATH")) {
            const char* rutaSoltada = static_cast<const char*>(archivo->Data);
            if (rutaSoltada && *rutaSoltada && editor) {
                archivoSoltado_ = rutaSoltada;
                objetoDestinoArchivo_ = object;
            }
        }
        // Componente arrastrado desde el Inspector sobre la fila: se clona y
        // asigna al objeto destino al terminar el recorrido del arbol.
        if (const ImGuiPayload* compPayload =
                ImGui::AcceptDragDropPayload(ArrastreComponente::kPayload)) {
            if (compPayload->Data &&
                compPayload->DataSize == sizeof(ArrastreComponente::Payload)) {
                ArrastreComponente::Payload datos;
                std::memcpy(&datos, compPayload->Data, sizeof(datos));
                if (datos.componente && datos.origenObjetoId > 0 &&
                    datos.origenObjetoId != object->getId()) {
                    origenObjetoComponente_ = datos.origenObjetoId;
                    componenteSoltado_ = datos.componente;
                    objetoDestinoComponente_ = object;
                }
            }
        }
        ImGui::EndDragDropTarget();
    }

    return {nodeOpen, toggled};
}
