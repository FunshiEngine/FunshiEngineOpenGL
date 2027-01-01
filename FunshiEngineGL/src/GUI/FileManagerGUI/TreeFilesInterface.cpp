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
#include "TreeFilesInterface.h"
#include "../Tema/TemaEditor.h"

#include <cstring>
#include <filesystem>
#include <vector>

#include "../../Herramientas/PathUtils.h"
#include "../../Events/EditorEventBus.h"
#include "../../FileManager/FileManager.h"
#include "../../FileManager/FileSelection.h"
#include "../../GestorDeArchivos/Carpeta.h"
#include "../../Herramientas/IconosGUI/IconosGUI.h"
#include "SoltarEnCarpeta.h"
#include "CrearCarpeta.h"
#include <imgui.h>
#include "../../Localizacion/Localizacion.h"
#include "../WindowNames.h"
#include "../Tema/Escala.h"
#include "../Widgets/Widgets.h"
#include "../Widgets/Busqueda.h"

#include <algorithm>
#include <functional>

using Localizacion::Texto;

namespace {
std::string rutaDe(Carpeta* c) {
    return c->getPathRoot() + PATH_SEP + c->getPathName();
}

// Ruta completa de un elemento del arbol (la raiz se trata como contenedor y
// no se dibuja, por eso su pathRoot+pathName nunca se indexa).
std::string rutaDeElemento(File* elemento) {
    return elemento->getPathRoot() + PATH_SEP + elemento->getPathName();
}

// Elimina un nodo y TODO su subarbol del ArbolEnlazado (que nunca es dueno de
// sus File*): limpia el estado de colapso por ruta, libera cada elemento y
// desvincula los nodos. Sin esto, deleteNodeInternalNode() promovia el primer
// hijo al lugar del padre y quedaban "carpetas fantasma" inexistentes en disco
// .
void limpiarYLiberarSubarbol(ArbolEnlazado<File*>* arbol,
                             Position<File*>* p,
                             std::set<std::string>& openPaths) {
    if (!arbol || !p) return;
    if (p->getElement())
        openPaths.erase(rutaDeElemento(p->getElement()));
    if (arbol->isInternal(p)) {
        auto* hijos = arbol->childsOf(p);
        auto* it = hijos->first();
        while (it) {
            Position<File*>* hijo = it->getElement();
            limpiarYLiberarSubarbol(arbol, hijo, openPaths);
            it = (it != hijos->last()) ? hijos->next(it) : nullptr;
        }
        delete hijos;
    }
    // Ya sin hijos, el nodo es hoja: deleteNode la desvincula y devuelve el
    // File*, que liberamos.
    delete arbol->deleteNode(p);
}

// Se conserva la expansion de la rama renombrada: todos los paths que empiezan
// con el prefijo viejo pasan al prefijo nuevo (el nodo y sus descendientes).
// El cotejo usa la regla unica de prefijos (PathUtils), no una comparacion a
// mano: los paths de la expansion y el prefijo pueden venir con separadores
// distintos en Windows.
void trasladarPrefijoEnPaths(std::set<std::string>& paths,
                             const std::string& prefixViejo,
                             const std::string& prefixNuevo) {
    std::vector<std::string> aEliminar;
    std::vector<std::string> aInsertar;
    for (const auto& p : paths) {
        if (!rutaBajo(p, prefixViejo)) continue;
        aEliminar.push_back(p);
        aInsertar.push_back(prefixNuevo + p.substr(prefixViejo.size()));
    }
    for (const auto& e : aEliminar) paths.erase(e);
    for (const auto& i : aInsertar) paths.insert(i);
}

// Dice si `carpeta` es `objetivo` o un DESCENDIENTE suyo, caminando la jerarquia
// hacia arriba desde una posicion del arbol.
//
// Hace falta antes de liberar una rama: la seleccion compartida
// (FileSelection::carpetaActual) puede estar DENTRO del subarbol que se borra
// (se selecciono una subcarpeta y despues se borro su padre), y quedaria
// apuntando a memoria liberada — el grid la desreferencia al frame siguiente.
// Solo compara punteros: no toca el elemento, asi que tambien es seguro si la
// seleccion ya venia de una rama liberada.
bool estaEnSubarbol(ArbolEnlazado<File*>* arbol, Carpeta* carpeta, Carpeta* objetivo) {
    if (!arbol || arbol->isEmpty() || !carpeta || !objetivo) return false;
    Position<File*>* posicion = arbol->whatIsPositionOf(carpeta);
    while (posicion) {
        if (posicion->getElement() == static_cast<File*>(objetivo)) return true;
        if (arbol->isRoot(posicion)) break;
        posicion = arbol->dadOf(posicion);
    }
    return false;
}
} // namespace

TreeFilesInterface::TreeFilesInterface(bool stateGUI, FileManager* fileManager)
    : GeneralUserInterface(WindowNames::BrowseFile, stateGUI, ImGuiWindowFlags_None),
      fileManager(fileManager),
      arbolDeArchivos(fileManager->getArbol()) {
    if (arbolDeArchivos && !arbolDeArchivos->isEmpty()) {
        Position<File*>* rootPos = arbolDeArchivos->rootOfTree();
        if (rootPos && rootPos->getElement()) {
            openPaths.insert(rutaDeElemento(rootPos->getElement()));
        }
    }
}

void TreeFilesInterface::setIconosGUI(IconosGUI* iconosG) { iconosGUI = iconosG; }

void TreeFilesInterface::setEditorEventBus(EditorEventBus* bus) noexcept {
    eventoArchivos_ = bus;
}

// Recorre el arbol cuando cambio el arbol o el texto del buscador: cantidad
// de elementos de cada carpeta, cuales tienen subcarpetas y, con el buscador
// escrito, cuales se ven (las que coinciden y sus padres). Si nada cambio
// desde el cuadro anterior, se conserva lo calculado.
void TreeFilesInterface::prepararFiltro() {
    if (!revisionFiltro_.necesitaRecalcular(arbolDeArchivos, filtro_, ImGui::GetFrameCount()))
        return;
    visibles_.clear();
    conSubcarpetas_.clear();
    cantidades_.clear();
    sinResultados_ = false;
    if (!arbolDeArchivos || arbolDeArchivos->isEmpty()) return;
    const bool filtrando = !Busqueda::filtroVacio(filtro_);
    bool algunaCoincidencia = false;
    std::function<bool(Position<File*>*)> visitar = [&](Position<File*>* pos) {
        auto* nodo = (TNodo<File*>*)pos;
        File* elemento = nodo->getElement();
        if (!dynamic_cast<Carpeta*>(elemento)) return false;
        int cantidad = 0;
        bool hijoVisible = false;
        TreeIG::forEachChild(nodo, [&](Position<File*>* hijo) {
            ++cantidad;
            if (dynamic_cast<Carpeta*>(hijo->getElement())) {
                conSubcarpetas_.insert(elemento);
                hijoVisible = visitar(hijo) || hijoVisible;
            }
        });
        cantidades_[elemento] = cantidad;
        if (!filtrando) return false;
        if (pos == arbolDeArchivos->rootOfTree()) return hijoVisible;
        const bool coincide = Busqueda::coincide(elemento->getPathName(), filtro_);
        if (coincide) algunaCoincidencia = true;
        if (coincide || hijoVisible) visibles_.insert(elemento);
        return coincide || hijoVisible;
    };
    visitar(arbolDeArchivos->rootOfTree());
    sinResultados_ = filtrando && !algunaCoincidencia;
}

std::string TreeFilesInterface::etiquetaCarpeta(Carpeta* carpeta) const {
    if (!carpeta) return {};
    if (arbolDeArchivos && !arbolDeArchivos->isEmpty()) {
        if (Position<File*>* raizPos = arbolDeArchivos->rootOfTree();
            raizPos && raizPos->getElement() == carpeta && fileManager) {
            return fileManager->getDisplayRootName();
        }
    }
    return carpeta->getPathName();
}

// Soltar un "ARCHIVO_PATH" (grid u otro origen) sobre la carpeta lo MUEVE a
// ella, siempre: arrastrar desde el panel de contenido hasta una carpeta del
// arbol es cortar y pegar, sin opcion de copia. Es el mismo helper que usa el
// grid, y al mover publica ArchivosReubicados para que el gestor de proyectos
// reescriba las referencias de la escena (mallas, texturas, scripts).
//
// El tooltip va ANTES de aceptar el payload: en cuanto se acepta, el arrastre
// termina y ya no hay nada sobre lo que hovering.
void TreeFilesInterface::destinoSoltar(Carpeta* carpeta) {
    if (const ImGuiPayload* arrastre = ImGui::GetDragDropPayload()) {
        if (strcmp(arrastre->DataType, "ARCHIVO_PATH") == 0 && ImGui::IsItemHovered()) {
            const std::string etiqueta = etiquetaCarpeta(carpeta);
            ImGui::SetTooltip(Localizacion::tr(Texto::MoverA), etiqueta.c_str());
        }
    }
    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* aceptado = ImGui::AcceptDragDropPayload("ARCHIVO_PATH")) {
            const char* origen = static_cast<const char*>(aceptado->Data);
            if (origen)
                soltarEnCarpeta(fileManager, eventoArchivos_, origen, rutaDe(carpeta), false,
                                nullptr);
        }
        ImGui::EndDragDropTarget();
    }
}

void TreeFilesInterface::menuCarpeta(Carpeta* folderRoot) {
    Widgets::comenzarEstiloMenus();
    if (!ImGui::BeginPopupContextItem("MenuContextualCarpeta")) {
        Widgets::terminarEstiloMenus();
        return;
    }
    const std::string etiqueta = etiquetaCarpeta(folderRoot);
    ImGui::TextDisabled(Localizacion::tr(Texto::Carpeta), etiqueta.c_str());
    ImGui::Separator();
    const bool esRaiz = (arbolDeArchivos && !arbolDeArchivos->isEmpty() &&
                         folderRoot == arbolDeArchivos->rootOfTree()->getElement());
    if (!esRaiz && Widgets::opcionMenu(Localizacion::etiqueta(Texto::RenombrarCarpeta).c_str())) {
        // El modal compartido con el grid se encarga del disco y del
        // aviso a la escena; aca se registra la RUTA (no el puntero: un
        // rescaneo reconstruye el arbol y deja punteros colgando) y el
        // rescaneo se pide al confirmar.
        modalRenombrar.solicitar(rutaDe(folderRoot), true, folderRoot->getPathName());
    }
    if (Widgets::opcionMenu(Localizacion::etiqueta(Texto::NuevaCarpeta).c_str())) {
        errorNuevaCarpeta.clear();
        abrirPopupNombre = true;
        memset(nombreNuevo, 0, sizeof(nombreNuevo));
        rutaPadreNuevaCarpeta = rutaDe(folderRoot);
        ImGui::CloseCurrentPopup();
    }
    if (!esRaiz && Widgets::opcionMenu(Localizacion::etiqueta(Texto::EliminarCarpeta).c_str())) {
        carpetaAConfirmar = rutaDe(folderRoot);
        confirmarEliminar = true;
    }
    ImGui::EndPopup();
    Widgets::terminarEstiloMenus();
}

TreeIG::RowResult TreeFilesInterface::drawFolderRow(File* element, bool wasOpen) {
    Carpeta* folderRoot = dynamic_cast<Carpeta*>(element);
    if (!folderRoot) return {};
    const bool filtrando = !Busqueda::filtroVacio(filtro_);
    if (filtrando && visibles_.count(element) == 0) return {};
    FileSelection* sel = fileManager->getSelection();

    // Fila propia, igual que la Jerarquia: fondo de seleccion, flecha del
    // TreeNode, icono chico, nombre y la cantidad de elementos en gris.
    const bool isSelected = (sel->carpetaActual == folderRoot);
    const bool tieneSubcarpetas = conSubcarpetas_.count(element) != 0;
    const float alto = Widgets::altoFila();
    const ImVec2 inicio = ImGui::GetCursorScreenPos();
    const float derecha = inicio.x + ImGui::GetContentRegionAvail().x;
    const ImVec2 minimo(std::min(izquierdaFilas_, inicio.x), inicio.y);
    const ImVec2 maximo(derecha, inicio.y + alto);
    const bool encima = ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem) &&
                        ImGui::IsMouseHoveringRect(minimo, maximo);
    Widgets::fondoFila(minimo, maximo, isSelected, encima);

    ImGuiTreeNodeFlags nodeFlags = ImGuiTreeNodeFlags_OpenOnArrow |
                                   ImGuiTreeNodeFlags_SpanAvailWidth |
                                   ImGuiTreeNodeFlags_FramePadding;
    if (!tieneSubcarpetas) nodeFlags |= ImGuiTreeNodeFlags_Leaf;
    const bool forzarAbierto = filtrando && tieneSubcarpetas;
    ImGui::SetNextItemOpen(forzarAbierto || wasOpen, ImGuiCond_Always);

    const ImVec4 nada(0.0f, 0.0f, 0.0f, 0.0f);
    ImGui::PushStyleColor(ImGuiCol_Header, nada);
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, nada);
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, nada);
    const float relleno = Ui::px(4.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,
                        ImVec2(relleno, std::max(0.0f, (alto - ImGui::GetFontSize()) * 0.5f)));
    const bool nodeOpen = ImGui::TreeNodeEx("##carpeta", nodeFlags);
    ImGui::PopStyleVar();
    ImGui::PopStyleColor(3);
    const bool toggled = !forzarAbierto && ImGui::IsItemToggledOpen();

    if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen()) {
        sel->carpetaActual = folderRoot;
        sel->rutaVisible = rutaDe(folderRoot);
        sel->navegacionPendiente.clear();
    }

    const auto cantidad = cantidades_.find(element);
    const std::string extra =
        cantidad != cantidades_.end() ? std::to_string(cantidad->second) : std::string();
    Widgets::contenidoFila(ImVec2(inicio.x + ImGui::GetFontSize() + relleno * 2.0f, inicio.y), alto,
                           iconosGUI ? iconosGUI->getIconoCarpeta() : ImTextureID_Invalid,
                           folderRoot->getPathName().c_str(), extra.c_str(), derecha);

    // Drag source: arrastrar esta carpeta a otra carpeta del arbol
    // (mismo payload ARCHIVO_PATH que usa el grid, para reutilizar drop target)
    if (ImGui::BeginDragDropSource()) {
        const std::string rutaCarpeta = rutaDe(folderRoot);
        ImGui::SetDragDropPayload("ARCHIVO_PATH", rutaCarpeta.c_str(),
                                  rutaCarpeta.size() + 1);
        ImGui::Text(Localizacion::tr(Texto::MoviendoCarpeta), folderRoot->getPathName().c_str());
        ImGui::EndDragDropSource();
    }
    destinoSoltar(folderRoot);
    menuCarpeta(folderRoot);
    return {nodeOpen, toggled};
}

void TreeFilesInterface::dibujarMenuCrear() {
    Widgets::comenzarEstiloMenus();
    if (!ImGui::BeginPopup("##crearEnProyecto")) {
        Widgets::terminarEstiloMenus();
        return;
    }
    FileSelection* sel = fileManager->getSelection();
    Carpeta* destino = sel->carpetaActual;
    if (!destino && arbolDeArchivos && !arbolDeArchivos->isEmpty())
        destino = dynamic_cast<Carpeta*>(arbolDeArchivos->rootOfTree()->getElement());
    if (destino) {
        const std::string etiqueta = etiquetaCarpeta(destino);
        ImGui::TextDisabled(Localizacion::tr(Texto::Carpeta), etiqueta.c_str());
        ImGui::Separator();
    }
    if (Widgets::opcionMenu(Localizacion::etiqueta(Texto::NuevaCarpeta).c_str(),
                            iconosGUI ? iconosGUI->getIconoCarpeta() : ImTextureID_Invalid,
                            nullptr, false, destino != nullptr)) {
        errorNuevaCarpeta.clear();
        abrirPopupNombre = true;
        memset(nombreNuevo, 0, sizeof(nombreNuevo));
        rutaPadreNuevaCarpeta = rutaDe(destino);
    }
    if (Widgets::opcionMenu(Localizacion::etiqueta(Texto::NuevoScript).c_str(),
                            ImTextureID_Invalid, nullptr, false, destino != nullptr)) {
        // El dialogo del tipo de script vive en el panel Contenido: se le pide
        // ahi, en la carpeta elegida, y se lo trae al frente.
        if (sel->carpetaActual != destino) {
            sel->carpetaActual = destino;
            sel->rutaVisible = rutaDe(destino);
        }
        sel->pedirNuevoScript = true;
        ImGui::SetWindowFocus(WindowNames::idImGui(WindowNames::ShowFolder).c_str());
    }
    ImGui::EndPopup();
    Widgets::terminarEstiloMenus();
}

void TreeFilesInterface::initGUI() {
    // Usa dockAlive_ (siempre true) para que la ventana exista en g.Windows
    // cada frame y ImGui pueda re-aplicar su DockId al restaurar el ini.
    // stateGUI controla solo la visibilidad visual (usuario cierra con X).
    // Mismos grises y medidas que el Inspector.
    Widgets::comenzarEstilo();
    ImGui::Begin(WindowNames::titulo(getNameGui()).c_str(), &dockAlive_, getFlagGui());

    if (confirmarEliminar && !carpetaAConfirmar.empty()) {
        ImGui::OpenPopup("###ConfirmarEliminar");
        confirmarEliminar = false;
    }
    if (Widgets::comenzarModal(
            Localizacion::etiqueta(Texto::ConfirmarEliminar, "###ConfirmarEliminar").c_str())) {
        // Ruta -> puntero SOLO contra el arbol del frame. Si la carpeta ya no
        // existe (rescaneo con el modal abierto), el modal se cierra en vez de
        // leer memoria liberada o eliminar una carpeta distinta por reuso del
        // heap.
        Carpeta* carpetaAConfirmarResuelta =
            fileManager->buscarCarpetaPorRuta(carpetaAConfirmar);
        if (!carpetaAConfirmarResuelta) {
            carpetaAConfirmar.clear();
            ImGui::CloseCurrentPopup();
        } else {
            ImGui::Text(Localizacion::tr(Texto::EliminarYTodoSuContenido),
                        carpetaAConfirmarResuelta->getPathName().c_str());
            ImGui::Spacing();
            ImGui::Separator();
            ImGui::Spacing();
            if (Widgets::botonPrincipal(Localizacion::etiqueta(Texto::Eliminar).c_str(),
                                        Ui::px(120, 0))) {
                carpetaAEliminar = carpetaAConfirmar;
                carpetaAConfirmar.clear();
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button(Localizacion::etiqueta(Texto::Cancelar).c_str(), Ui::px(120, 0)) ||
                ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
                carpetaAConfirmar.clear();
                ImGui::CloseCurrentPopup();
            }
        }
        Widgets::terminarModal();
    }

    // Crear nueva carpeta: modal para ingresar nombre (patron del grid)
    if (abrirPopupNombre) {
        ImGui::OpenPopup("###Ingresar nombre");
        abrirPopupNombre = false;
        errorNuevaCarpeta.clear();
    }
    if (Widgets::comenzarModal(
            Localizacion::etiqueta(Texto::IngresarNombre, "###Ingresar nombre").c_str())) {
        if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
        ImGui::Text("%s", Localizacion::tr(Texto::EscribeElNombreDeLa));
        ImGui::SetNextItemWidth(Ui::px(280.0f));
        const bool enter = ImGui::InputText(
            "##nombreNuevo", nombreNuevo, IM_ARRAYSIZE(nombreNuevo),
            ImGuiInputTextFlags_EnterReturnsTrue);
        if (!errorNuevaCarpeta.empty()) {
            ImGui::Spacing();
            ImGui::TextColored(TemaEditor::color(TemaEditor::RolColor::Error), "%s",
                               errorNuevaCarpeta.c_str());
        }
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();
        const bool confirmado =
            Widgets::botonPrincipal(Localizacion::etiqueta(Texto::Crear).c_str(), Ui::px(120, 0)) ||
            enter;
        if (confirmado) {
            // El modal se cierra SOLO si la carpeta quedo creada: con un nombre
            // repetido o invalido sigue abierto, con el motivo a la vista y el
            // texto en el campo para corregirlo.
            const CrearCarpeta::Resultado resultado =
                CrearCarpeta::crear(fileManager, rutaPadreNuevaCarpeta,
                                    nombreNuevo);
            if (resultado.creada) {
                memset(nombreNuevo, 0, sizeof(nombreNuevo));
                ImGui::CloseCurrentPopup();
            } else {
                errorNuevaCarpeta = resultado.error;
            }
        }
        ImGui::SameLine();
        const bool cancelar =
            ImGui::Button(Localizacion::etiqueta(Texto::Cancelar).c_str(), Ui::px(120, 0)) ||
            ImGui::IsKeyPressed(ImGuiKey_Escape, false);
        if (cancelar) {
            memset(nombreNuevo, 0, sizeof(nombreNuevo));
            ImGui::CloseCurrentPopup();
        }
        Widgets::terminarModal();
    }

    // Renombre de una carpeta del arbol. Modal compartido con el grid
    // (RenombrarElemento.h): el campo se enfoca al abrirse y Enter confirma.
    // El aviso a la escena (ArchivosReubicados) lo publica el helper; aca queda
    // la navegacion, que es por RUTA: la carpeta visible y la expansion de la
    // rama renombrada tienen que seguir al nombre nuevo antes del rescaneo.
    const RenombrarElemento::Resultado renombre = modalRenombrar.dibujar();
    if (renombre.confirmado) {
        const std::string rutaVieja = renombre.ruta;
        if (RenombrarElemento::ejecutar(fileManager, eventoArchivos_, rutaVieja,
                                        renombre.nombreNuevo)) {
            const std::string rutaNueva = RenombrarElemento::rutaConNombreNuevo(
                rutaVieja, renombre.nombreNuevo);
            FileSelection* sel = fileManager->getSelection();
            // rutaVisible puede ser la carpeta renombrada o un descendiente suyo
            // (cotejo por prefijo con la regla de separadores de PathUtils).
            if (rutaBajo(sel->rutaVisible, rutaVieja)) {
                sel->rutaVisible =
                    rutaNueva + sel->rutaVisible.substr(rutaVieja.size());
            }
            trasladarPrefijoEnPaths(openPaths, rutaVieja, rutaNueva);
            // Rescaneo del arbol: refleja el nombre nuevo.
            sel->contadorCambios++;
        }
    }
}

void TreeFilesInterface::refrescarArbol() {
    fileManager->refrescar();
    arbolDeArchivos = fileManager->getArbol();
    // openPaths se indexa por RUTA y sobrevive a la reconstruccion del
    // arbol; ya no se limpia aqui (las ramas borradas quedan como entradas
    // hueso que nunca se dibujan, inofensivas).
    carpetaAEliminar.clear();
    ultimoContadorVisto = fileManager->getSelection()->contadorCambios;
    revisionFiltro_.invalidar();
    // navegacionPendiente NO se limpia: es una ruta y debe aplicarse
    // contra el arbol recien reconstruido; limpiarla aqui perderia el doble
    // clic que coincidio con un rescaneo.
}

void TreeFilesInterface::aplicarNavegacionPendiente() {
    FileSelection* sel = fileManager->getSelection();
    if (sel->navegacionPendiente.empty()) return;
    const std::string ruta = sel->navegacionPendiente;
    Carpeta* objetivo = fileManager->buscarCarpetaPorRuta(ruta);
    sel->navegacionPendiente.clear();
    if (!objetivo) return;
    sel->carpetaActual = objetivo;
    sel->rutaVisible = ruta;

    // Expandir la jerarquia de padres para que sea visible: como openPaths
    // se indexa por ruta y sobrevive a los rescaneos, la expansion persiste.
    Position<File*>* currentPos = arbolDeArchivos->whatIsPositionOf(objetivo);
    while (currentPos) {
        File* currentElement = currentPos->getElement();
        if (currentElement && currentPos != arbolDeArchivos->rootOfTree())
            openPaths.insert(rutaDeElemento(currentElement));
        if (arbolDeArchivos->isRoot(currentPos)) break;
        currentPos = arbolDeArchivos->dadOf(currentPos);
    }
}

void TreeFilesInterface::contentGUI() {
    FileSelection* sel = fileManager->getSelection();

    // Refresco por cambio de FS detectado (el panel de contenido creo/copio
    // una carpeta y subio el contador) o por cambios hechos FUERA del editor
    // (FileSystemWatcher).
    if (!arbolDeArchivos || sel->contadorCambios != ultimoContadorVisto ||
        fileManager->huboCambiosExternos()) {
        refrescarArbol();
    }

    // La navegacion pendiente se aplica DESPUÉS de cualquier refresco y contra el arbol
    // vigente: asi el doble clic sobrevive a un rescaneo.
    aplicarNavegacionPendiente();

    // Barra del panel: "+" para crear en la carpeta elegida y buscador.
    Widgets::comenzarBarraPanel();
    if (Widgets::botonMas("##crear", Localizacion::tr(Texto::Crear)))
        ImGui::OpenPopup("##crearEnProyecto");
    ImGui::SameLine(0.0f, Ui::px(6.0f));
    Widgets::campoBuscar("##buscarProyecto", filtro_, sizeof(filtro_), 0.0f,
                         Localizacion::tr(Texto::Buscar));
    Widgets::terminarBarraPanel();
    dibujarMenuCrear();

    // La lista va en una ventana hija: la barra queda fija al desplazarse.
    ImGui::BeginChild("##listaProyecto", ImVec2(0.0f, 0.0f));
    Carpeta* raiz = arbolDeArchivos->isEmpty()
                        ? nullptr
                        : dynamic_cast<Carpeta*>(arbolDeArchivos->rootOfTree()->getElement());
    if (raiz) {
        // La carpeta raiz del proyecto es la caja; sus carpetas, las filas.
        prepararFiltro();
        Widgets::OpcionesCaja opciones;
        if (iconosGUI) opciones.icono = iconosGUI->getIconoCarpeta();
        opciones.hastaAbajo = true;
        ImGui::PushID("raiz");
        const std::string etiquetaRaiz = etiquetaCarpeta(raiz);
        const Widgets::ResultadoCaja caja =
            Widgets::comenzarCaja(etiquetaRaiz.c_str(), "caja", opciones);
        // La cabecera recibe lo que se suelta (se mueve a la raiz) y tiene el
        // menu de la carpeta, tambien desde los tres puntos.
        destinoSoltar(raiz);
        if (caja.abrirMenu) ImGui::OpenPopup("MenuContextualCarpeta");
        menuCarpeta(raiz);
        ImGui::PopID();
        if (caja.abierta) {
            if (sinResultados_) ImGui::TextDisabled("%s", Localizacion::tr(Texto::SinResultados));
            izquierdaFilas_ = ImGui::GetCursorScreenPos().x;
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,
                                ImVec2(ImGui::GetStyle().ItemSpacing.x, Ui::px(1.0f)));
            TreeIG::drawTreeKeyed(
                arbolDeArchivos, arbolDeArchivos->rootOfTree(), openPaths,
                [this](File* element, bool wasOpen) {
                    return drawFolderRow(element, wasOpen);
                },
                [](File* element) -> std::string {
                    return rutaDeElemento(element);
                },
                false);
            ImGui::PopStyleVar();
        }
        Widgets::terminarCaja();
    }
    ImGui::EndChild();

    // Borrado diferido (fuera del recorrido del arbol). La ruta se resuelve
    // contra el arbol VIGENTE del frame: si un rescaneo reconstruyo el arbol
    // entre la confirmacion y aca, el puntero guardado habria quedado colgando.
    if (!carpetaAEliminar.empty()) {
        const std::string rutaAeliminar = carpetaAEliminar;
        carpetaAEliminar.clear();
        Carpeta* doomed = fileManager->buscarCarpetaPorRuta(rutaAeliminar);
        if (doomed) {
            // La seleccion compartida puede estar DENTRO de la rama que se va a
            // liberar (se selecciono una subcarpeta y despues se borra su
            // padre): hay que soltarla ANTES de liberar, o el grid
            // desreferenciaria memoria liberada en el frame siguiente.
            if (estaEnSubarbol(arbolDeArchivos, sel->carpetaActual, doomed)) {
                sel->carpetaActual = nullptr;
                sel->rutaVisible.clear();
            }
            Position<File*>* posicion = arbolDeArchivos->whatIsPositionOf(doomed);
            if (posicion && posicion != arbolDeArchivos->rootOfTree() &&
                fileManager->eliminarCarpeta(rutaAeliminar)) {
                limpiarYLiberarSubarbol(arbolDeArchivos, posicion, openPaths);
                revisionFiltro_.invalidar();
            }
        }
    }
}

void TreeFilesInterface::endGUI() {
    ImGui::End();
    Widgets::terminarEstilo();
}

void TreeFilesInterface::printGUI() {
    // La ventana SIEMPRE existe en g.Windows (initGUI/endGUI cada frame)
    // para que ImGui pueda re-aplicar su DockId al restaurar el ini.
    // El contenido solo se dibuja si stateGUI (visibilidad).
    initGUI();
    if (stateGUI) {
        contentGUI();
    }
    endGUI();
}
