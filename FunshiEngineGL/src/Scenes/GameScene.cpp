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
#include "GameSceneDetalle.h"
#include "../Behaviour/EventosScript.h"
#include "../Configuracion/ConfigRendimiento.h"
#include "../Configuracion/ProjectPaths.h"

GameScene::GameScene(GUIManager* manager, Rendering::Backend::IRenderBackend& backend)
    : managerGUI(manager),
      backend_(backend),
      sceneRegistry(std::make_unique<SceneRegistry>()),
      phisics(std::make_unique<PhysicsEngine>()),
      assetManager(
          std::make_unique<AssetManager>(std::make_unique<AssimpMeshLoader>())),
      textureManager(std::make_unique<TextureManager>(
          std::make_unique<StbImageLoader>())),
      resolvedorMateriales_(std::make_unique<ResolvedorMateriales>()),
      gestorShaders(std::make_unique<Rendering::GestorShaders>(backend)),
      sceneRenderer(std::make_unique<SceneRenderer>(backend)),
      editorController(
          std::make_unique<EditorController>(sceneRegistry.get(), phisics.get(),
                                              &events, assetManager.get())),
      sceneSerializer(
          std::make_unique<SceneSerializer>(sceneRegistry.get(),
                                             editorController.get(),
                                             assetManager.get())),
      audioEngine(
          std::make_unique<AudioEngine>(std::make_unique<MiniAudioBackend>())),
      camaras_(std::make_unique<GestorCamarasEscena>(sceneRegistry.get(),
                                                     editorController.get())),
      interfazJuego_(std::make_unique<CapaInterfazJuego>(
          backend_, textureManager.get())) {
    // En modo runtime (exportación de juego) managerGUI es nullptr: no hay
    // selecteableGUI, menuBarGUI ni gizmo. Solo se inicializa lo necesario
    // para el juego: física, render, scripts, audio.
    if (managerGUI) {
        selecteableGUI = managerGUI->getSelecteableGUI();
        gizmoController_ = std::make_unique<GizmoController>(editorController.get(),
                                                             sceneRegistry.get(),
                                                             selecteableGUI);
        managerGUI->bindScene(sceneRegistry.get(), editorController.get(), &events,
                              [this]() { return getDimensionProyecto(); });
        managerGUI->setAudioEngine(audioEngine.get());
        managerGUI->setTextureManager(textureManager.get());
    }
    // El controlador restringe los cuerpos al plano cuando el proyecto es 2D;
    // lee la dimension viva de la escena por este proveedor.
    editorController->setDimensionProvider(
        [this]() { return getDimensionProyecto(); });
    asegurarGrilla();
    // Cada subpaso fijo de la fisica avisa a los scripts (evento PasoFijo).
    phisics->fijarAvisoPasoFijo(
        [](float segundos) { EventosScript::global().emitirPasoFijo(segundos); });
    compiladorScripts_.vincularEscena(sceneRegistry.get(), &events);
    configurarResolverObjetosScripts();
    if (managerGUI) {
        menuBarGUI = managerGUI->getMenuBarGUI(&start);
        if (menuBarGUI) {
            menuBarGUI->setPausa(&simulacionPausada);
            menuBarGUI->setModoJuego(&modoJuego);
        }
        // El menu del editor alterna LOCAL/GLOBAL del gizmo editando este mismo
        // bool (mismo patron que el boton play/stop con toggleBool).
        if (menuBarGUI) menuBarGUI->setGizmoGlobal(gizmoController_->direccionGizmoGlobal());
        if (menuBarGUI)
            menuBarGUI->setOperacionGizmo(
                [this]() { return getGizmoOperation(); },
                [this](OperacionGizmo operacion) {
                    clearGuiaEje();
                    setGizmoOperation(operacion);
                });
        if (menuBarGUI)
            menuBarGUI->setModoViewport(
                [this]() { return getModoViewport(); },
                [this](ModoViewport modo) { setModoViewport(modo); });
    }
    // El renderer resuelve la textura de cada Material con el cache de imagenes
    // de la escena (un solo decode por archivo, imagen compartida).
    sceneRenderer->setTextureManager(textureManager.get());
    // El resolvedor decide que material se dibuja en cada region de la malla
    // (materiales por parte) y cual es el material unico del objeto.
    sceneRenderer->setResolvedorMateriales(resolvedorMateriales_.get());
    // Los renderers piden los programas al gestor de shaders.
    sceneRenderer->setGestorShaders(gestorShaders.get());
    // Subsistemas exclusivos del editor: en el runtime exportado (managerGUI ==
    // nullptr) no se instancian vista previa de material ni vigilante de disco.
    if (managerGUI) {
        previewMaterial_ = std::make_unique<PreviewMaterial>(
            backend_, gestorShaders.get(), textureManager.get());
        managerGUI->setPreviewMaterial(previewMaterial_.get());
        rastreadorCambios_ = std::make_unique<RastreadorCambiosEscena>(
            events, [this]() { return start; }, [this]() { return modoJuego; });
    }
}

GameScene::~GameScene() {
    // Desvincular toda la GUI antes de destruir EventBus, SceneRegistry,
    // EditorController, AudioEngine, TextureManager y PreviewMaterial: evita
    // use-after-free cuando ~GUIManager() destruye paneles suscritos al bus.
    if (managerGUI) managerGUI->unbindScene();
    compiladorScripts_.desvincularEscena();
    rastreadorCambios_.reset();
    ReflejoScripts::fijarResolverObjetos(nullptr);
    ReflejoScripts::fijarResolverComponentes({});
    eliminarSnapshotSimulacion();
    // Los renderers sueltan el gestor de shaders antes de que este muera.
    if (sceneRenderer) sceneRenderer->setGestorShaders(nullptr);
    if (interfazJuego_) interfazJuego_->vaciar();
    sceneViewTarget_.reset();
    if (sceneRenderer) sceneRenderer->destruir();
    if (editorController) editorController->clearScene();
    if (selecteableGUI) selecteableGUI->bindScene(nullptr, nullptr, nullptr);
}

void GameScene::configurarProyecto(const std::string& nombreProyecto) {
    ProjectPaths::fijarNombreJuegoActual(nombreProyecto);
    std::error_code ec;
    std::filesystem::create_directories(
        EditorConfig::directorioMemory(nombreProyecto), ec);
    const std::string rutaAcciones =
        EditorConfig::directorioMemory(nombreProyecto) + "/" +
        MapaAccionesJuego::kNombreArchivoPorDefecto;
    inputScripts.mapaAcciones().limpiar();
    inputScripts.mapaAcciones().fijarRutaArchivoBase(rutaAcciones);
    inputScripts.mapaAcciones().fijarRutaPerfil(rutaAcciones);
    inputScripts.mapaAcciones().cargarDesdeArchivo(rutaAcciones, true);

    rutaRendimiento_ = EditorConfig::directorioMemory(nombreProyecto) + "/" +
                       ConfigRendimiento::kNombreArchivo;
    cargarRendimiento(rutaRendimiento_);
    if (!ventanaGit_) ventanaGit_ = std::make_unique<VentanaGit>();
    ventanaGit_->fijarProyecto(EditorConfig::directorioProyecto(nombreProyecto), nombreProyecto);
}

bool GameScene::cargarRendimiento(const std::string& rutaArchivo) {
    std::string error;
    const bool ok = ConfigRendimiento::cargar(rutaArchivo, ConfigRendimiento::actual(), &error);
    if (!error.empty()) std::cerr << "[Rendimiento] " << error << '\n';
    return ok;
}

bool GameScene::guardarRendimiento() const {
    if (rutaRendimiento_.empty()) return false;
    std::string error;
    const bool ok = ConfigRendimiento::actual().guardar(rutaRendimiento_, &error);
    if (!ok) std::cerr << "[Rendimiento] " << error << '\n';
    return ok;
}

bool GameScene::cargarAccionesJuego(const std::string& rutaArchivo,
                                    bool esBase) {
    return inputScripts.mapaAcciones().cargarDesdeArchivo(rutaArchivo, esBase);
}

bool GameScene::guardarAccionesJuego() const {
    return inputScripts.mapaAcciones().guardarPerfil();
}

AudioEngine* GameScene::getAudioEngine() const noexcept {
    return audioEngine.get();
}

// Reproduce o detiene los AudioSource y los Musica de la escena segun la
// transicion de modo play. Al ENTRAR en play: inyecta el motor y dispara los
// de reproduccion automatica. Al SALIR de play: detiene todo (evita colas de
// audio en el editor). El motor se inyecta siempre, para que el inspector
// pueda probar.
void GameScene::sincronizarAudioPlay(bool entrarEnPlay, bool conservarMusica) {
    auto* gameObjects = getGameObjectsScene();
    // Con conservarMusica al entrar: si la escena trae musica propia pero
    // ninguna arranca sola, la de antes se corta (sin musica propia, sigue).
    Musica* musicaPropia = nullptr;
    bool suenaMusicaPropia = false;
    if (gameObjects && !gameObjects->isEmpty()) {
        Position<GameObject*>* pos = gameObjects->first();
        while (pos && pos->getElement()) {
            GameObject* objeto = pos->getElement();
            const bool activoEnJerarquia = objeto->estaActivoEnJerarquia();
            if (AudioSource* source = objeto->getComponent<AudioSource>()) {
                source->setMotor(audioEngine.get());
                if (entrarEnPlay) {
                    if (activoEnJerarquia && source->isReproduccionAutomatica() &&
                        !source->isReproduciendo())
                        source->reproducir();
                } else {
                    source->detener();
                }
            }
            // La musica lleva su propia lista de pistas: al entrar en play suena
            // la primera y el motor va pasando a las siguientes.
            if (Musica* musica = objeto->getComponent<Musica>()) {
                musica->setMotor(audioEngine.get());
                if (entrarEnPlay) {
                    if (activoEnJerarquia) {
                        if (!musicaPropia) musicaPropia = musica;
                        if (musica->isReproduccionAutomatica()) {
                            suenaMusicaPropia = true;
                            // La misma lista que ya suena sigue sin cortarse.
                            const bool misma = conservarMusica && audioEngine &&
                                               audioEngine->musicaSonando() &&
                                               audioEngine->musicas() == musica->getRutas();
                            if (!misma) musica->reproducir();
                        }
                    }
                } else if (!conservarMusica) {
                    musica->detener();
                }
            }
            pos = (pos != gameObjects->last()) ? gameObjects->next(pos) : nullptr;
        }
    }
    if (entrarEnPlay && conservarMusica && musicaPropia && !suenaMusicaPropia)
        musicaPropia->detener();
    // Al salir de Play sin conservar musica, cortar tambien cualquier pista
    // disparada por scripts o en medio de un fundido.
    if (!entrarEnPlay && !conservarMusica && audioEngine) {
        audioEngine->detenerMusica(0.0f);
        audioEngine->setVolumenMusica(1.0f);
        audioEngine->setVolumenEfectos(1.0f);
    }
}

ListaDE<GameObject*>* GameScene::getGameObjectsScene() {
    sceneRegistry->refreshGameObjectView();
    return sceneRegistry->getGameObjects();
}

void GameScene::configurarResolverObjetosScripts() {
    auto buscarObjeto = [this](const std::string& nombre) -> GameObject* {
        auto* objetos = getGameObjectsScene();
        if (!objetos || objetos->isEmpty()) return nullptr;
        Position<GameObject*>* pos = objetos->first();
        while (pos && pos->getElement()) {
            if (nombre == pos->getElement()->inputName) return pos->getElement();
            pos = (pos != objetos->last()) ? objetos->next(pos) : nullptr;
        }
        return nullptr;
    };

    ReflejoScripts::fijarResolverObjetos(buscarObjeto);

    // Referencias a componentes (TagTipo::Componente): un campo reflejado puede
    // apuntar al InterfaceComponent (interfaz web) o al Canvas (interfaz
    // nativa) de otro objeto. El tipo se especifica por nombre. El Canvas se
    // entrega como el objeto que lo tiene, que es el handle de las funciones
    // de interfaz nativa.
    ReflejoScripts::fijarResolverComponentes(ReflejoScripts::ResolverComponentes{
        [buscarObjeto](const std::string& nombre,
                       const std::string& tipo) -> void* {
            GameObject* objeto = buscarObjeto(nombre);
            if (!objeto) return nullptr;
            if (tipo == "InterfaceComponent") {
                return static_cast<void*>(
                    objeto->getComponent<InterfaceComponent>());
            }
            if (tipo == "Canvas") {
                return static_cast<void*>(canvasQueContiene(*objeto));
            }
            return nullptr;
        },
        [this](const void* componente, const std::string& tipo) -> std::string {
            if (!componente) return std::string();
            if (tipo != "InterfaceComponent" && tipo != "Canvas")
                return std::string();
            auto* objetos = getGameObjectsScene();
            if (!objetos || objetos->isEmpty()) return std::string();
            Position<GameObject*>* pos = objetos->first();
            while (pos && pos->getElement()) {
                GameObject* o = pos->getElement();
                const bool coincide =
                    (tipo == "InterfaceComponent")
                        ? (o->getComponent<InterfaceComponent>() ==
                           static_cast<const InterfaceComponent*>(componente))
                        : (o == static_cast<const GameObject*>(componente));
                if (coincide) return o->inputName;
                pos = (pos != objetos->last()) ? objetos->next(pos) : nullptr;
            }
            return std::string();
        }});
}

void GameScene::configurarResolverObjetosEditor() {
    // Mismo resolver que en play mode, pero disponible en editor para
    // serializacion/deserializacion y drag&drop de GameObjects en scripts.
    configurarResolverObjetosScripts();
}

void GameScene::asegurarGrilla() {
    // La grilla de rejilla es un auxiliar del mundo 3D: un proyecto 2D juega
    // sobre el plano XY y no se siembra.
    if (!SiembraEscena::sembrarGrilla(dimensionProyecto)) return;
    if (!sceneRegistry || !editorController) return;
    auto* lista = getGameObjectsScene();

    // Buscar grilla existente en la escena (sin importar si la escena esta vacia o no)
    bool tieneGrilla = false;
    if (lista && !lista->isEmpty()) {
        Position<GameObject*>* pos = lista->first();
        while (pos && pos->getElement()) {
            if (std::string(pos->getElement()->inputName) == "Grilla") {
                tieneGrilla = true;
                break;
            }
            pos = (pos != lista->last()) ? lista->next(pos) : nullptr;
        }
    }

    if (tieneGrilla) return;

    // Usar SimpleObject en lugar de Modelos3D para evitar que el dibujado
    // de la grilla se ancle a un modelo inexistente. SimpleObject no tiene malla.
    // Si no hay root, crear uno implicitamente (SceneRegistry::createObject lo hace
    // si entitys esta vacia). Si entitys no esta vacia pero getRoot() devuelve nullptr
    // (no deberia pasar), usamos nullptr como parent y createObject creara el root.
    GameObject* root = sceneRegistry->getRoot();
    GameObject* crea = editorController->createGameObject(
        std::make_unique<SimpleObject>(), root);
    if (!crea) {
        // Si fallo (p. ej., porque root era nullptr y entitys no estaba vacia),
        // intentar con parent = nullptr para que createObject cree un nuevo root.
        crea = editorController->createGameObject(
            std::make_unique<SimpleObject>(), nullptr);
        if (!crea) return;
    }
    std::snprintf(crea->inputName, sizeof(crea->inputName), "Grilla");
    // Forzar actualizacion de la vista de objetos para incluir la grilla recien creada
    getGameObjectsScene();
    Transform* transform = crea->getComponent<Transform>();
    if (!transform) {
        crea->addComponent(std::make_unique<Transform>());
        transform = crea->getComponent<Transform>();
    }
    if (transform) transform->setTranslatef(0.f, -0.5f, 0.f);
    crea->addComponent(std::make_unique<Grid>());
}
