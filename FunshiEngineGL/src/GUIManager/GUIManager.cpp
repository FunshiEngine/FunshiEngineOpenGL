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
#include "GUIManager.h"
#include "../Configuracion/EditorConfig.h"
#include "../Configuracion/ProjectPaths.h"
#include "../Objetos/GameObject.h"
#include "../Objetos/Componentes/Render/Model.h"
#include "../Scenes/Editor/EditorController.h"
#include "../Scenes/Registro/SceneRegistry.h"
#include "../Mods/Api/RegistroPanelesMods.h"

#include <cstdlib>
#include <filesystem>
#include <vector>

GUIManager::GUIManager(GLFWwindow* window)
    : menuGUI(new MenuGUI(window)),
      modeloSettings(std::make_unique<GameObject>()),
      settingGUI(new SettingsObjectInterface(modeloSettings.get(), false)),
      selecteableGUI(new SceneSelectedInterface(true)),
      menuBarGUI(std::make_unique<SceneMenuBarInterface>(true)),
      treeFilesGUI(nullptr), contentOfThisFolder(nullptr) {
    // El FileManager nace vacio sin watcher ni escaneo de disco hasta que se
    // seleccione un proyecto mediante configurarProyecto(nombreProyecto).
    fileManager = std::make_unique<FileManager>("", "");
    treeFilesGUI = std::make_unique<TreeFilesInterface>(true, fileManager.get());
    contentOfThisFolder = std::make_unique<ContentFolderInterface>(false, fileManager.get());
    // Servicios del sistema operativo para el explorador: el portapapeles y
    // la recepcion de archivos soltados sobre la ventana. El gestor los crea
    // porque es quien tiene la ventana de GLFW, y los inyecta en la fachada
    // del explorador, que es la unica que ve el contrato.
    portapapeles = std::make_unique<PortapapelesSistema>(window);
    receptorDrop = std::make_unique<ReceptorDropGlfw>();
    fileManager->setPortapapeles(portapapeles.get());
    fileManager->setReceptorDrop(receptorDrop.get());
    if (window != nullptr) receptorDrop->registrar(window);
    dockSpaceGUI = std::make_unique<DockSpaceInterface>(true);
    iconosGUI = std::make_unique<IconosGUI>();
    iconosGUI->init();
    // Los iconos de componente se resuelven por el catalogo (fuente unica) y
    // se cargan a demanda en el inspector.
    reglaIconos = std::make_unique<ReglaIconoCatalogo>();
    resolutorIconos =
        std::make_unique<CatalogoIconos>(*iconosGUI, *reglaIconos);
    settingGUI->setResolutorIconos(resolutorIconos.get());
    selecteableGUI->setResolutorIconos(resolutorIconos.get());
    settingGUI->setIconosGUI(iconosGUI.get());
    settingGUI->setArchivos(fileManager.get());
    menuBarGUI->setIconosGUI(iconosGUI.get());
    menuGUI->setIconosGUI(iconosGUI.get());
    statusBarGUI = std::make_unique<StatusBarInterface>(true);
    // La barra de estado es donde el explorador avisa del resultado de una
    // importacion (archivos pegados o arrastrados, errores al copiar).
    contentOfThisFolder->setStatusBar(statusBarGUI.get());
    terminalGUI = std::make_unique<TerminalInterface>(true);
    // El registro ya no tiene ventana propia: se dibuja en la Consola.
    terminalGUI->setContenidoRegistro(
        [estado = statusBarGUI.get()] { estado->contentGUI(); });
    terminalGUI->setBarraRegistro(
        [estado = statusBarGUI.get()] { estado->dibujarBarraRegistro(); });
    menuBarGUI->setMostrarRegistro(
        [consola = terminalGUI.get()] { consola->mostrarRegistro(); });
    // Cada ventana se registra al crearse: el gestor no lleva una lista fija,
    // asi que agregar una ventana no obliga a tocar el estado ni el menu. La
    // ventana se registra DESPUES de existir: registrarla antes guardaria un
    // puntero nulo y la ventana quedaria fuera del registro (sin estado
    // persistido y sin entrada en el menu de ventanas).
    registrarVentana(selecteableGUI.get());
    registrarVentana(menuBarGUI.get());
    registrarVentana(treeFilesGUI.get());
    registrarVentana(contentOfThisFolder.get());
    registrarVentana(dockSpaceGUI.get());
    registrarVentana(terminalGUI.get());
    // Editor de texto: oculto hasta que se abre un archivo (o desde Ventanas).
    editorTextoGUI = std::make_unique<EditorTextoInterface>();
    registrarVentana(editorTextoGUI.get());
    panelesModsGUI = std::make_unique<PanelesModsInterface>();
    // El taller de efectos se registra igual que el resto: su estado se
    // persiste con el nombre de la ventana y el menu Ventanas la lista solo.
    animacionesParticulasGUI =
        std::make_unique<AnimacionesParticulasInterface>();
    registrarVentana(animacionesParticulasGUI.get());
    panelEscenasGUI = std::make_unique<PanelEscenas>(true);
    panelEscenasGUI->setIconosGUI(iconosGUI.get());
    registrarVentana(panelEscenasGUI.get());
    // El menu Archivo abre y crea escenas con los mismos dialogos del panel.
    menuBarGUI->setPanelEscenas(panelEscenasGUI.get());
    // La jerarquia muestra la escena abierta como fila de la raiz.
    selecteableGUI->setNombreEscena([panel = panelEscenasGUI.get()]() {
        return panel->nombreActual();
    });
    editorAnimacionesGUI = std::make_unique<EditorAnimaciones>();
    editorSpritesGUI = std::make_unique<EditorSprites>();
    editorEfectosGUI = std::make_unique<EditorEfectos>();
    contentOfThisFolder->setConsultaArchivoAbierto([this](const std::string& ruta) -> int {
        if (ruta.empty()) return 0;
        if (editorTextoGUI) {
            if (editorTextoGUI->esArchivoActivo(ruta)) return 2;
            if (editorTextoGUI->estaAbierto(ruta)) return 1;
        }
        // La forma canonica de cada ruta abierta queda cacheada entre consultas
        // y la de `ruta` se calcula como mucho una vez por consulta.
        RutasAbiertas::Consulta consulta(ruta);
        if (editorSpritesGUI &&
            consulta.coincide(editorSpritesGUI->rutaAbierta(), formaAbiertaSprites_))
            return espacioActivo_ == EspacioTrabajoEditor::Sprites ? 2 : 1;
        if (editorAnimacionesGUI &&
            consulta.coincide(editorAnimacionesGUI->rutaAbierta(), formaAbiertaAnimaciones_))
            return espacioActivo_ == EspacioTrabajoEditor::Animaciones ? 2 : 1;
        if (editorEfectosGUI &&
            consulta.coincide(editorEfectosGUI->rutaAbierta(), formaAbiertaEfectos_))
            return espacioActivo_ == EspacioTrabajoEditor::Efectos ? 2 : 1;
        return 0;
    });
    menuBarGUI->setOnCambiarEspacio([this](EspacioTrabajoEditor esp) {
        setEspacioActivo(esp);
    });
    settingGUI->setEditorEventBus(&eventosEditor);
    // El estado de la interfaz y la barra de la orbita son piezas de la GUI:
    // las usa el input (que consulta el estado) y main (que dibuja la barra).
    estadoInterfaz = std::make_unique<EstadoInterfazImGui>();
    sidebarOrbitaGUI = std::make_unique<SidebarOrbitaGUI>();
    treeFilesGUI->setIconosGUI(iconosGUI.get());
    contentOfThisFolder->setIconosGUI(iconosGUI.get());
    selecteableGUI->setIconosGUI(iconosGUI.get());
    // El bus de GUI interna se inyecta a los publicadores internos del paquete
    // (menu fachada, ventana Estado); el resto del motor lo alcanza con
    // getEditorEventBus().
    menuGUI->setEditorEventBus(&eventosEditor);
    statusBarGUI->setEditorEventBus(&eventosEditor);
    // El menu "Ventanas" de la barra publica VentanaEstadoCambio para alternar
    // la visibilidad de los paneles del editor (explorador, contenido, etc).
    menuBarGUI->setEditorEventBus(&eventosEditor);
    // Movimientos/renombrados dentro del explorador (arbol o grid): se
    // publican para que main reescriba las referencias de la escena.
    treeFilesGUI->setEditorEventBus(&eventosEditor);
    contentOfThisFolder->setEditorEventBus(&eventosEditor);
    // "Usar" una camara en la ventana Camaras: la escena publica y la fachada
    // reacciona seleccionando el objeto para el inspector (antes GameScene
    // llamaba a EditorController directamente).
    // Doble clic en un archivo de texto del explorador: se abre en el editor.
    tokensEventosEditor_.push_back(eventosEditor.subscribe([this](const EditorEvent& ev) {
        if (ev.type != EditorEventType::AbrirEnEditorTexto || !editorTextoGUI) return;
        if (dockSpaceGUI) dockSpaceGUI->cancelarRestauracionTabs();
        editorTextoGUI->abrir(ev.ruta);
    }));
    tokensEventosEditor_.push_back(eventosEditor.subscribe([this](const EditorEvent& ev) {
        if (ev.type != EditorEventType::CamaraActivaCambio) return;
        GameObject* cam = (scene_ && ev.camara) ? scene_->resolver(ev.camara) : nullptr;
        if (editor && cam) editor->selectObject(cam);
    }));
    tokensEventosEditor_.push_back(eventosEditor.subscribe([this](const EditorEvent& ev) {
        if (ev.type == EditorEventType::AbrirEnAnimaciones && editorAnimacionesGUI) {
            if (!ev.ruta.empty()) {
                editorAnimacionesGUI->solicitarAbrirArchivo(ev.ruta);
            } else if (ev.objeto && scene_) {
                if (GameObject* go = scene_->resolver(ev.objeto)) {
                    editorAnimacionesGUI->solicitarAbrirParaObjeto(go);
                }
            }
            setEspacioActivo(EspacioTrabajoEditor::Animaciones);
        } else if (ev.type == EditorEventType::AbrirEnEditorSprites && editorSpritesGUI) {
            if (!ev.ruta.empty()) {
                editorSpritesGUI->abrirArchivo(ev.ruta);
            }
            setEspacioActivo(EspacioTrabajoEditor::Sprites);
        }
    }));
}

GUIManager::~GUIManager() {
    unbindScene();
    for (std::size_t token : tokensEventosEditor_) {
        eventosEditor.unsubscribe(token);
    }
    tokensEventosEditor_.clear();
    if (fileManager) {
        fileManager->setPortapapeles(nullptr);
        fileManager->setReceptorDrop(nullptr);
    }
}

void GUIManager::unbindScene() {
    scene_ = nullptr;
    editor = nullptr;
    audioMotor = nullptr;
    previewMaterial = nullptr;
    if (selecteableGUI) {
        selecteableGUI->bindScene(nullptr, nullptr, nullptr);
        selecteableGUI->setAccionesCrear({}, {});
    }
    if (statusBarGUI) statusBarGUI->bindScene(nullptr);
    if (settingGUI) {
        settingGUI->setEventBus(nullptr);
        settingGUI->setTargetObject(nullptr);
        settingGUI->setEditor(nullptr);
        settingGUI->setAudioEngine(nullptr);
        settingGUI->setPreviewMaterial(nullptr);
        settingGUI->setDimensionProvider({});
    }
    if (editorAnimacionesGUI) editorAnimacionesGUI->setSceneRegistry(nullptr);
    if (editorSpritesGUI) editorSpritesGUI->setTextureManager(nullptr);
    if (editorEfectosGUI) {
        editorEfectosGUI->setTextureManager(nullptr);
        editorEfectosGUI->bindEditor(nullptr, nullptr);
    }
    if (menuBarGUI) {
        menuBarGUI->setActivador(nullptr);
        menuBarGUI->setPausa(nullptr);
        menuBarGUI->setModoJuego(nullptr);
        menuBarGUI->setGizmoGlobal(nullptr);
        menuBarGUI->setOperacionGizmo({}, {});
        menuBarGUI->setModoViewport({}, {});
        menuBarGUI->setAccionesEditor({});
    }
}

void GUIManager::bindScene(SceneRegistry* scene, EditorController* editor,
                           EventBus* events,
                           std::function<DimensionProyecto()> dimensionProvider) {
    this->scene_ = scene;
    this->editor = editor;
    selecteableGUI->bindScene(scene, editor, events);
    statusBarGUI->bindScene(scene);
    settingGUI->setEditor(editor);
    settingGUI->setAudioEngine(audioMotor);
    settingGUI->setEventBus(events);
    if (editorAnimacionesGUI) editorAnimacionesGUI->setSceneRegistry(scene);
    if (editorEfectosGUI) editorEfectosGUI->bindEditor(scene, editor);
    if (dimensionProvider) settingGUI->setDimensionProvider(dimensionProvider);
}
MenuGUI* GUIManager::getMenuGUI() { return menuGUI.get(); }
TreeFilesInterface* GUIManager::getTreeFilesGUI() { return treeFilesGUI.get(); }

SettingsObjectInterface* GUIManager::getSettingGUI(GameObject* gameObject) {
    if (gameObject == nullptr) {
        settingGUI->setStateGui(false);
        return settingGUI.get();
    }
    settingGUI->setEditor(editor);
    // Solo se refresca el contenido al cambiar de objeto; no se recrea la
    // ventana (mismo patron que ContentFolderInterface).
    if (settingGUI->getObjectInInspector() != gameObject) {
        settingGUI->setTargetObject(gameObject);
    }
    settingGUI->setStateGui(true);
    return settingGUI.get();
}

void GUIManager::removeSettingsGUI() { settingGUI->setStateGui(false); }
SceneMenuBarInterface* GUIManager::getMenuBarGUI() {
    return menuBarGUI.get();
}
SceneMenuBarInterface* GUIManager::getMenuBarGUI(bool* targetBool) {
    menuBarGUI->setActivador(targetBool);
    return menuBarGUI.get();
}
SceneSelectedInterface* GUIManager::getSelecteableGUI() { return selecteableGUI.get(); }
ContentFolderInterface* GUIManager::getContentFolderGUI() { return contentOfThisFolder.get(); }
DockSpaceInterface* GUIManager::getDockSpaceGUI() { return dockSpaceGUI.get(); }

void GUIManager::setAudioEngine(AudioEngine* motor) {
    audioMotor = motor;
    if (settingGUI) settingGUI->setAudioEngine(motor);
}

void GUIManager::setPreviewMaterial(IPreviewMaterial* preview) {
    previewMaterial = preview;
    if (settingGUI) settingGUI->setPreviewMaterial(preview);
}

void GUIManager::setTextureManager(TextureManager* manager) {
    if (editorSpritesGUI) editorSpritesGUI->setTextureManager(manager);
    if (editorEfectosGUI) editorEfectosGUI->setTextureManager(manager);
}

void GUIManager::setEspacioActivo(EspacioTrabajoEditor espacio) noexcept {
    if (espacio == espacioActivo_) return;
    if (espacioActivo_ == EspacioTrabajoEditor::Escena &&
        espacio != EspacioTrabajoEditor::Escena) {
        if (dockSpaceGUI) dockSpaceGUI->capturarEstadoTabs();
    } else if (espacioActivo_ != EspacioTrabajoEditor::Escena &&
               espacio == EspacioTrabajoEditor::Escena) {
        if (dockSpaceGUI) dockSpaceGUI->solicitarRestaurarEstadoTabs();
    }
    espacioActivo_ = espacio;
    if (menuBarGUI) menuBarGUI->setEspacioActivo(espacio);
}

StatusBarInterface* GUIManager::getStatusBarGUI() { return statusBarGUI.get(); }

void GUIManager::restaurarEstadosVentanas(const std::map<std::string, bool>& estados) {
    for (GeneralUserInterface* ventana : ventanasPersistentes()) {
        if (!ventana) continue;
        auto it = estados.find(ventana->getNameGui());
        if (it != estados.end()) {
            ventana->setStateGui(it->second);
        } else if (ventana == editorTextoGUI.get()) {
            // El editor de texto arranca oculto salvo que se abra explicitamente.
            ventana->setStateGui(false);
        }
    }
    // Los paneles de los mods no son ventanas del registro central: su estado
    // vive en el registro de paneles de mods (por su clave de ventana).
    for (const FunshiMods::PanelMod& panel :
         FunshiMods::RegistroPanelesMods::global().paneles()) {
        auto it = estados.find(panel.nombreVentana);
        if (it != estados.end()) {
            FunshiMods::RegistroPanelesMods::global().establecerEstado(
                panel.nombreVentana, it->second);
        }
    }
}

void GUIManager::registrarVentana(GeneralUserInterface* ventana) {
    if (!ventana) return;
    for (GeneralUserInterface* existente : ventanas_) {
        if (existente == ventana) return;
    }
    ventanas_.push_back(ventana);
}

std::vector<GeneralUserInterface*> GUIManager::ventanasPersistentes() const {
    // Las ventanas registradas: la ventana Settings es dinamica (depende de la
    // seleccion) y no se registra, asi que queda fuera.
    return ventanas_;
}

std::map<std::string, bool> GUIManager::obtenerEstadosVentanas() const {
    std::map<std::string, bool> estados;
    for (const GeneralUserInterface* ventana : ventanasPersistentes()) {
        if (!ventana) continue;
        estados[ventana->getNameGui()] = ventana->getStateGui();
    }
    // Los paneles de los mods se persisten con la misma clave con la que se
    // registra la ventana (unica por mod y panel).
    for (const FunshiMods::PanelMod& panel :
         FunshiMods::RegistroPanelesMods::global().paneles()) {
        estados[panel.nombreVentana] = panel.abierta;
    }
    return estados;
}

void GUIManager::setEstadoVentana(const std::string& nombre, bool abierta) {
    for (GeneralUserInterface* ventana : ventanasPersistentes()) {
        if (ventana && ventana->getNameGui() == nombre) {
            const bool estabaCerrada = !ventana->getStateGui();
            ventana->setStateGui(abierta);
            if (ventana == editorTextoGUI.get() && abierta && estabaCerrada) {
                editorTextoGUI->solicitarFoco();
                if (dockSpaceGUI) dockSpaceGUI->cancelarRestauracionTabs();
            }
            return;
        }
    }
    // Si no es una ventana del registro central, puede ser el panel de un
    // mod: su estado vive en el registro de paneles de mods.
    FunshiMods::RegistroPanelesMods::global().establecerEstado(nombre, abierta);
}

void GUIManager::sincronizarVentanasMenu(bool ventanaCamarasAbierta) {
    if (!menuBarGUI) return;
    // Las claves salen en el mismo orden que en obtenerEstadosVentanas (las
    // ventanas registradas, los paneles de los mods y la lista de camaras).
    // Si son las mismas que en el cuadro anterior, el mapa del menu ya las
    // tiene y solo se actualizan sus valores, en ese orden, asi que una clave
    // repetida termina con el mismo valor que al rearmarlo. Si cambiaron, el
    // mapa se rearma como antes.
    static const std::string claveCamaras(WindowNames::CameraList);
    bool faltaClave = false;
    firmaVentanasMenu_.comenzar();
    auto actualizar = [&](const std::string& nombre, bool abierta) {
        if (firmaVentanasMenu_.agregar(nombre) && !menuBarGUI->actualizarVentana(nombre, abierta))
            faltaClave = true;
    };
    for (const GeneralUserInterface* ventana : ventanas_) {
        if (ventana) actualizar(ventana->getNameGui(), ventana->getStateGui());
    }
    for (const FunshiMods::PanelMod& panel :
         FunshiMods::RegistroPanelesMods::global().paneles()) {
        actualizar(panel.nombreVentana, panel.abierta);
    }
    actualizar(claveCamaras, ventanaCamarasAbierta);
    if (!firmaVentanasMenu_.terminar() || faltaClave) {
        auto estados = obtenerEstadosVentanas();
        estados[WindowNames::CameraList] = ventanaCamarasAbierta;
        menuBarGUI->setVentanas(estados);
    }
    // Los paneles de los mods no son ventanas fijas: su lista cambia con los
    // mods que se cargan y descargan, asi que se compara cada frame y el
    // menu recibe una lista nueva solo cuando cambio.
    if (panelesModsGUI && !panelesModsGUI->mismasEtiquetas(menuBarGUI->panelesMods()))
        menuBarGUI->setPanelesMods(panelesModsGUI->etiquetas());
}

void GUIManager::configurarProyecto(const std::string& nombreProyecto) {
    const std::string path = EditorConfig::directorioSrc(nombreProyecto);
    const std::string rootName = EditorConfig::nombreRaizSrc(nombreProyecto);
    const std::string displayRootName =
        "src:" + (nombreProyecto.empty() ? std::string("Nuevo Proyecto") : nombreProyecto);
    espacioActivo_ = EspacioTrabajoEditor::Escena;
    if (menuBarGUI) menuBarGUI->setEspacioActivo(espacioActivo_);
    if (dockSpaceGUI) dockSpaceGUI->cancelarRestauracionTabs();
    if (editorTextoGUI) editorTextoGUI->cerrarTodas();
    if (terminalGUI)
        terminalGUI->setDirectorioProyecto(
            ProjectPaths::directorioProyecto(nombreProyecto));
    if (fileManager) {
        fileManager->setProyecto(path, rootName, displayRootName);
    }
    if (editorAnimacionesGUI) {
        editorAnimacionesGUI->configurarProyecto(path, dimensionProyecto_);
    }
    if (editorEfectosGUI) editorEfectosGUI->configurarProyecto(path);
    if (editorSpritesGUI) {
        editorSpritesGUI->configurarProyecto(path);
    }
}

void GUIManager::setDimensionProyecto(DimensionProyecto dimension) {
    dimensionProyecto_ = dimension;
    if (editorAnimacionesGUI) {
        editorAnimacionesGUI->setDimensionProyecto(dimension);
    }
}
