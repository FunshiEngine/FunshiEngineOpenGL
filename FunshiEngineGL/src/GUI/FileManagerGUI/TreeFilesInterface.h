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
#ifndef TREEFILESINTERFACE_H
#define TREEFILESINTERFACE_H

#include <set>
#include <string>
#include <unordered_map>
#include <unordered_set>

#include "../GeneralUserInterface.h"
#include "../../Herramientas/TreeGUI/TreeGUI.h"
#include "../WindowNames.h"
#include "RenombrarElemento.h"
#include "RevisionFiltroArbol.h"

class File;
class Carpeta;
class FileManager;
class IconosGUI;
class EditorEventBus;

// Panel "BrowseFile": dibuja el arbol de carpetas del proyecto y es la unica
// vista que actualiza la seleccion compartida (FileSelection). Ya no posee
// modelo: conversa con la fachada FileManager y refleja los cambios del
// Filesystem comparando su ultimo contador con el de la seleccion.
class TreeFilesInterface : public GeneralUserInterface {
protected:
    FileManager* fileManager = nullptr;
    ArbolEnlazado<File*>* arbolDeArchivos = nullptr;
    IconosGUI* iconosGUI = nullptr;
    // Estado de colapso por RUTA: sobrevive a la reconstruccion del arbol
    // (los punteros a File* quedan colgando tras un rescaneo). La clave es la
    // ruta completa de la carpeta, igual que FileSelection::rutaVisible.
    std::set<std::string> openPaths;
    // Eliminacion recursiva diferida: el menu contextual solo encola la RUTA
    // del nodo a borrar y esta se resuelve contra el arbol vigente al final
    // del frame (fuera del recorrido) para no invalidar iteradores. Por
    // ruta, igual que openPaths: los punteros a File* quedan colgando cuando
    // un rescaneo reconstruye el arbol (mismo invariante que ya siguen
    // rutaVisible y navegacionPendiente).
    std::string carpetaAEliminar;
    // Confirmacion modal de "Eliminar Carpeta": ruta de la carpeta a
    // confirmar, re-resuelta a puntero SOLO dentro del modal contra el arbol
    // del frame. Un puntero guardado desde el menu quedaría colgando si un
    // rescaneo entra con el modal abierto.
    bool confirmarEliminar = false;
    std::string carpetaAConfirmar;
    // Renombrado de una carpeta en el arbol: el modal compartido con el
    // grid (RenombrarElemento.h) guarda la ruta a renombrar. Por RUTA y no por
    // puntero: un rescaneo reconstruye el arbol y los File* quedan colgando
    // (mismo invariante que rutaVisible y navegacionPendiente).
    RenombrarElemento::Modal modalRenombrar;
    // Crear nueva carpeta con dialogo de nombre (patron del grid: abrir popup,
    // input texto, confirmar). Estado aislado para no colisionar con renombrado.
    bool abrirPopupNombre = false;
    char nombreNuevo[256] = {0};
    std::string rutaPadreNuevaCarpeta;
    // Motivo por el que no se pudo crear la carpeta, para mostrarlo sin cerrar
    // el modal. Se limpia al abrirlo.
    std::string errorNuevaCarpeta;
    // Ultimo contador de cambios que este panel ya rescaneco.
    unsigned long ultimoContadorVisto = 0;

    // Bandera de vida para el sistema de dock: SIEMPRE true. Garantiza que
    // la ventana exista en g.Windows cada frame para que ImGui pueda re-aplicar
    // su DockId al restaurar el imgui.ini del proyecto (LoadIniSettingsFromDisk
    // itera solo g.Windows; si la ventana no Begin()ea ese frame, nace suelta).
    // La visibilidad visual sigue controlada por stateGUI en printGUI().
    bool dockAlive_ = true;

    // Buscador de la barra del panel. Con texto se ven las carpetas cuyo
    // nombre lo contiene y sus padres, abiertos.
    char filtro_[128] = "";
    std::unordered_set<const File*> visibles_;
    // Carpetas con subcarpetas (las demas no llevan flecha) y cantidad de
    // elementos de cada una, que se muestra en gris a la derecha.
    std::unordered_set<const File*> conSubcarpetas_;
    std::unordered_map<const File*, int> cantidades_;
    // Las tres estructuras de arriba se recalculan solo cuando cambia el
    // arbol o el texto del buscador; entre tanto se reutilizan.
    RevisionFiltroArbol revisionFiltro_;
    bool sinResultados_ = false;
    float izquierdaFilas_ = 0.0f;

public:
    TreeFilesInterface(bool stateGUI, FileManager* fileManager);
    TreeFilesInterface(const TreeFilesInterface&) = delete;
    TreeFilesInterface& operator=(const TreeFilesInterface&) = delete;

    EditorEventBus* eventoArchivos_ = nullptr;

    void setIconosGUI(IconosGUI* iconosG);
    // Bus de eventos del editor: se usa para notificar ArchivosReubicados tras
    // un rename exitoso (lo inyecta GUIManager; opcional, default nullptr).
    void setEditorEventBus(EditorEventBus* bus) noexcept;

    virtual void initGUI() override;
    virtual void contentGUI() override;
    virtual void endGUI() override;
    virtual void printGUI() override;

private:
    void refrescarArbol();
    void aplicarNavegacionPendiente();
    TreeIG::RowResult drawFolderRow(File* element, bool wasOpen);
    void prepararFiltro();
    void menuCarpeta(Carpeta* carpeta);
    void destinoSoltar(Carpeta* carpeta);
    void dibujarMenuCrear();
    std::string etiquetaCarpeta(Carpeta* carpeta) const;
};

#endif