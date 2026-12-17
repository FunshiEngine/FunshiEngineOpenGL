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
#ifndef CONTENTFOLDERINTERFACE_H
#define CONTENTFOLDERINTERFACE_H

#include <filesystem>
#include <functional>
#include <string>
#include <vector>

#include "../../FileManager/FileManager.h"
#include "../GeneralUserInterface.h"
#include "RenombrarElemento.h"

class IconosGUI;
class EditorEventBus;
class StatusBarInterface;

// Panel "ShowFolder": muestra el contenido de la carpeta seleccionada en el
// arbol. Ya no se enlaza al arbol por puntero ni le pide el contenido: lee
// cada frame la seleccion compartida (FileSelection), se muestra a si mismo
// cuando hay carpeta (y se oculta si no) y notifica su navegacion por doble
// clic dejando la ruta pendiente en la seleccion. Las operaciones de
// Filesystem van a la fachada FileManager (listado, dialogos nativos, abrir
// con la app del sistema, plantillas), nunca a system() o al Filesystem.
class ContentFolderInterface : public GeneralUserInterface {
private:
    FileManager* fileManager = nullptr;
    EditorEventBus* eventoArchivos_ = nullptr;
    bool abrirPopupNombre = false;
    bool creandoCarpeta = false;
    bool creandoScript = false;
    bool creandoScriptJava = false;
    bool creandoScriptRust = false;
    bool creandoScriptKotlin = false;
    char nombreNuevo[256] = "";
    // Motivo por el que no se pudo crear el elemento, para mostrarlo sin cerrar
    // el modal. Se limpia al abrirlo.
    std::string errorNuevoElemento;
    IconosGUI* iconosGUI = nullptr;

    // Estado de renombrado: el modal compartido con el arbol
    // (RenombrarElemento.h) guarda la ruta del elemento, si es carpeta y el
    // nombre a confirmar.
    RenombrarElemento::Modal modalRenombrar;

    // Estado de eliminacion de archivos y carpetas del grid (R7 similar a TreeFilesInterface):
    // se encola la RUTA en el menu contextual, confirmacion en modal, y eliminacion
    // real diferida a contentGUI() (despues del modal) para que el cache del grid
    // se invalide correctamente en el mismo frame.
    std::string archivoAEliminar;
    bool confirmarEliminarArchivo = false;
    std::string archivoAEliminarConfirmado; // ruta confirmada para borrar en contentGUI()
    std::string carpetaAEliminarGrid;
    bool confirmarEliminarCarpetaGrid = false;
    std::string carpetaAEliminarGridConfirmada; // ruta confirmada para borrar en contentGUI()

    // Estado para seleccionar tipo de script al crear nuevo script
    bool abrirPopupTipoScript = false;
    int tipoScriptSeleccionado = 0; // 0 = C++, 1 = Java

    // Modal para configurar aplicacion externa por defecto segun extension de script.
    bool abrirPopupAppExtension_ = false;
    std::string extensionConfigApp_;
    char comandoAppExtension_[512] = "";

    // Cache del grid: el directorio se lee en disco SOLO cuando cambia
    // la ruta mostrada o su mtime; el dibujo del grid usa este cache en vez
    // de re-scanear cada frame. Las entradas vienen de FileManager.
    std::vector<FileManager::EntradaDirectorio> cacheEntradas;
    // Tipo legible de cada entrada del cache (se calcula al leer el
    // directorio: un .json se abre para saber que es).
    std::vector<std::string> cacheTipos;

    // Barra del panel: buscador, tamano de las tarjetas y la tarjeta elegida
    // con un clic (ruta completa).
    char filtro_[128] = "";
    float tamanoTarjetas_ = 1.0f;
    std::string seleccionado_;
    // Clic derecho en el vacio del grid (ventana hija): el menu "agregar"
    // vive en la ventana del panel y se abre en el cuadro siguiente.
    bool abrirMenuAgregar_ = false;

    // Bandera de vida para el sistema de dock: SIEMPRE true. Garantiza que
    // la ventana exista en g.Windows cada frame para que ImGui pueda re-aplicar
    // su DockId al restaurar el imgui.ini del proyecto (LoadIniSettingsFromDisk
    // itera solo g.Windows; si la ventana no Begin()ea ese frame, nace suelta).
    // La visibilidad visual sigue controlada por stateGUI/hayCarpeta en printGUI().
    bool dockAlive_ = true;
    std::string cacheCarpeta;
    std::filesystem::file_time_type cacheMtime{};
    unsigned long ultimoContadorVisto = 0;  // Para detectar cambios en el arbol y refrescar antes de initGUI

    // Barra de estado del editor (puntero NO propietario, lo inyecta
    // GUIManager): es donde se avisa del resultado de una importacion
    // (archivos pegados, error al copiar) sin abrir un modal.
    StatusBarInterface* statusBar_ = nullptr;
    // Consulta inyectada por GUIManager: 0 = cerrado, 1 = abierto, 2 = activo.
    std::function<int(const std::string&)> consultaArchivoAbierto_;

    std::string crearNuevoElemento();
    // Ruta en migas, buscador y control de tamano arriba del grid.
    void dibujarBarra(FileSelection* sel);
    // Vuelve a una carpeta de la ruta (las migas).
    void irACarpeta(FileSelection* sel, const std::string& ruta);
    void recorrer(const std::string& path);

    // Importa en `destino` los archivos que vienen de fuera del proyecto
    // (soltados sobre la ventana o pegados desde el portapapeles del
    // sistema) y deja la vista al dia: invalida el cache del grid y avisa
    // del resultado.
    void importarRutas(const std::vector<std::string>& rutas,
                       const std::string& destino);

    // Ctrl+V: pega en la carpeta visible lo que el sistema tiene en el
    // portapapeles. Se atiende en el frame de la ventana, con el foco en
    // ella, para que un Ctrl+V dentro de un campo de texto siga siendo del
    // texto.
    void atenderPegadoDelSistema(const std::string& destino);

    // Invalida el cache del grid: la entrada desaparecio de hecho de la
    // carpeta visible y el mtime puede no haberse actualizado todavia.
    void invalidarCache() {
        cacheCarpeta.clear();
        cacheMtime = std::filesystem::file_time_type{};
    }

public:
    ContentFolderInterface(bool stateGUI, FileManager* fileManager);

    void setIconosGUI(IconosGUI* iconosG);
    // Bus de eventos del editor: notifica ArchivosReubicados tras un rename
    // exitoso del grid (lo inyecta GUIManager; opcional, default nullptr).
    void setEditorEventBus(EditorEventBus* bus) noexcept;
    // Barra de estado del editor para los avisos de importacion (opcional).
    void setStatusBar(StatusBarInterface* barra) noexcept;
    // Consulta opcional para marcar archivos abiertos/activos en el editor.
    void setConsultaArchivoAbierto(std::function<int(const std::string&)> consulta);

    virtual void initGUI() override;
    virtual void contentGUI() override;
    virtual void endGUI() override;
    virtual void printGUI() override;
};

#endif