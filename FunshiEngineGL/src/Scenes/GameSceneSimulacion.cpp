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
#include "../Behaviour/AvisosEscenaScript.h"
#include "../Behaviour/EventosScript.h"
#include "../Behaviour/DatosPartida.h"
#include "../Red/RedScripts.h"
#include <filesystem>

void GameScene::saveScene(const std::string& filename) {
    if (sceneSerializer) sceneSerializer->save(filename);
    if (auto* objs = getGameObjectsScene(); objs && !objs->isEmpty()) {
        for (auto* p = objs->first(); p != nullptr;
             p = (p != objs->last()) ? objs->next(p) : nullptr) {
            if (GameObject* o = p->getElement()) o->setDirty(false);
        }
    }
    // Manifiesto de assets (add-on): se regenera en CADA guardado, asi el
    // JSON centraliza siempre el estado vigente de las rutas (mover/renombrar
    // assets lo renueva de paso). Es independiente del .db binario.
    ManifiestoAssets::guardar(filename + "SceneAssets.json",
                              getGameObjectsScene());
    if (vigilanteEscena_) {
        vigilanteEscena_->fijarCambiosSinGuardar(false);
        vigilanteEscena_->marcarSincronizadoConDisco();
        recargaExternaPendiente_ = false;
    }
    cambiosAntesDeSimulacion_ = false;
    edicionEnDepuracion_ = false;
    if (editorController && editorController->getGestorComandos()) {
        ultimoTamUndo_ = editorController->getGestorComandos()->cantidadDeshacer();
    }
}

bool GameScene::isStart() { return start; }

// La maquina de estados (orquestador) es la fuente de verdad de la simulacion;
// main refleja su decision aca al inicio de cada frame.
void GameScene::setStart(bool activo) noexcept { start = activo; }

void GameScene::setModoJuego(bool juego) noexcept { modoJuego = juego; }

void GameScene::solicitarResetSimulacion() noexcept {
    if (start) resetSimulacionPendiente = true;
}

void GameScene::cerrarSimulacionAntesDeGuardar() {
    resetSimulacionPendiente = false;
    if (!previousStart) {
        start = false;
        eliminarSnapshotSimulacion();
        return;
    }
    start = false;
    simulacionPausada = false;
    update(0.0f);
}

bool GameScene::isModoJuego() const noexcept { return modoJuego; }

bool GameScene::isEditorGUIVisible() const noexcept { return menuActivo; }

bool GameScene::guardarSnapshotSimulacion() {
    eliminarSnapshotSimulacion();
    if (!sceneSerializer || directorioEscena_.empty()) return false;

    namespace fs = std::filesystem;
    std::error_code ec;
    const auto marca = std::chrono::steady_clock::now().time_since_epoch().count();
    const fs::path base = fs::path(directorioEscena_).parent_path();
    for (unsigned int intento = 0; intento < 32; ++intento) {
        const fs::path candidato =
            base / (".funshi-simulation-" + std::to_string(marca) + "-" +
                    std::to_string(intento));
        ec.clear();
        if (!fs::create_directory(candidato, ec)) {
            if (ec) return false;
            continue;
        }
        ec.clear();
        if (!fs::create_directory(candidato / "Scene", ec) || ec) {
            fs::remove_all(candidato, ec);
            return false;
        }
        directorioSnapshot_ = candidato.string();
        indiceSnapshot_ = (candidato / "SceneBBDDObjetos.txt").string();
        break;
    }
    if (directorioSnapshot_.empty()) return false;

    camaraActivaAlIniciar = getActiveCameraId();
    sceneSerializer->save((fs::path(directorioSnapshot_) / "Scene").string());
    if (!snapshotSimulacionDisponible()) {
        std::cerr << "[escena] no se pudo crear el estado inicial de la "
                     "simulacion; Reset y la restauracion al terminar no "
                     "estaran disponibles\n";
        eliminarSnapshotSimulacion();
        return false;
    }
    return true;
}

bool GameScene::snapshotSimulacionDisponible() const {
    if (indiceSnapshot_.empty() || directorioSnapshot_.empty()) return false;
    namespace fs = std::filesystem;
    std::error_code ec;
    const fs::path indicePath(indiceSnapshot_);
    if (!fs::is_regular_file(indicePath, ec) || ec ||
        fs::file_size(indicePath, ec) == 0 || ec)
        return false;

    const fs::path raizBinaria =
        fs::path(directorioSnapshot_) / "Scene" / "ObjectN0.db";
    ec.clear();
    if (!fs::is_regular_file(raizBinaria, ec) || ec ||
        fs::file_size(raizBinaria, ec) == 0 || ec)
        return false;

    std::ifstream indice(indiceSnapshot_, std::ios::binary);
    if (!indice.is_open()) return false;
    std::string nombreObjeto;
    while (std::getline(indice, nombreObjeto)) {
        if (!nombreObjeto.empty() && nombreObjeto.back() == '\r')
            nombreObjeto.pop_back();
        if (nombreObjeto.empty() || nombreObjeto == "=>" ||
            nombreObjeto == "<=")
            continue;
        const fs::path binario =
            fs::path(directorioSnapshot_) / "Scene" / nombreObjeto;
        ec.clear();
        if (!fs::is_regular_file(binario, ec) || ec ||
            fs::file_size(binario, ec) == 0 || ec)
            return false;
    }
    return !indice.bad() && indice.eof();
}

bool GameScene::restaurarSnapshotSimulacion() {
    if (!sceneSerializer || !snapshotSimulacionDisponible()) return false;

    struct GuardCargaSnapshot {
        bool& bandera;
        bool previo;
        explicit GuardCargaSnapshot(bool& b) : bandera(b), previo(b) { bandera = true; }
        ~GuardCargaSnapshot() { bandera = previo; }
    };
    const GuardCargaSnapshot guardCarga(cargandoEscena_);

    const int idSeleccionadoPrevio =
        (selecteableGUI && selecteableGUI->getReturnableEntity())
            ? selecteableGUI->getReturnableEntity()->getId()
            : -1;
    const std::set<int> nodosAbiertosPrevios =
        selecteableGUI ? selecteableGUI->arbolObjetos().nodosAbiertos()
                       : std::set<int>{};

    sceneSerializer->load(indiceSnapshot_,
                          (std::filesystem::path(directorioSnapshot_) / "Scene")
                              .string());
    prepararEscenaCargadaJuego(camaraActivaAlIniciar, /*preservarEstado=*/true);
    if (selecteableGUI) {
        selecteableGUI->arbolObjetos().fijarNodosAbiertos(nodosAbiertosPrevios);
        GameObject* restaurado =
            (idSeleccionadoPrevio >= 0 && sceneRegistry)
                ? sceneRegistry->getObjectByID(idSeleccionadoPrevio)
                : nullptr;
        selecteableGUI->setReturnableEntity(restaurado);
    }
    return true;
}

void GameScene::eliminarSnapshotSimulacion() noexcept {
    if (directorioSnapshot_.empty()) return;
    std::error_code ec;
    std::filesystem::remove_all(directorioSnapshot_, ec);
    if (ec) {
        std::cerr << "[escena] no se pudo retirar el estado temporal de la "
                     "simulacion: " << ec.message() << '\n';
    }
    directorioSnapshot_.clear();
    indiceSnapshot_.clear();
}

void GameScene::limpiarRuntimeSimulacion(bool finPartida) {
    limpiarColaCompilacion();
    if (detectorColisionesSinCuerpo_) detectorColisionesSinCuerpo_->limpiar();
    auto* gameObjects = getGameObjectsScene();
    if (gameObjects && !gameObjects->isEmpty()) {
        Position<GameObject*>* pos = gameObjects->first();
        while (pos && pos->getElement()) {
            ListaDE<Component*>* componentes =
                pos->getElement()->getComponents();
            if (componentes && !componentes->isEmpty()) {
                Position<Component*>* componente = componentes->first();
                while (componente) {
                    if (Script* script =
                            dynamic_cast<Script*>(componente->getElement()))
                        script->detener(pos->getElement());
                    componente = componente != componentes->last()
                                     ? componentes->next(componente)
                                     : nullptr;
                }
            }
            pos = (pos != gameObjects->last()) ? gameObjects->next(pos) : nullptr;
        }
    }
    sincronizarAudioPlay(false, !finPartida);
    // Tareas sin dueno conocido (o de scripts que no recibieron onStop): no
    // pasan a la escena ni a la partida siguiente.
    ScriptRuntime::tareas().detenerTodo();
    MotorScript::inyectarServiciosScript(nullptr, nullptr, nullptr);
    MotorScript::inyectarEscenasScript(nullptr);
    // La conexion es de la partida, no de la escena: solo se cierra al
    // terminar o reiniciar la simulacion.
    FunshiRed::RedScripts::global().fijarPedirEscena(nullptr);
    if (finPartida) {
        objetosALlevarEscena_.clear();
        objetosPersistentesEscena_.clear();
        FunshiRed::RedScripts::global().desconectar();
        FunshiRed::RedScripts::global().quitarDe(nullptr);
        // Los datos de la partida duran lo que dura el juego.
        DatosPartida::global().limpiar();
        AvisosEscenaScript::global().quitarDe(nullptr);
        EventosScript::global().quitarDe(nullptr);
    }
    inputScripts.reset();
    // Limpia el estado JSON de las interfaces y descarga sus vistas para que
    // una nueva partida no arrastre datos de la anterior.
    estadoInterfaces_.vaciar();
    overlayInterfaces_.vaciar();
    canvasesJuego_.clear();
    canvases3DJuego_.clear();
    interfacesGraficas_.clear();
}

bool GameScene::isSimulacionPausada() const noexcept { return simulacionPausada; }

// Pausa (F6): congela la simulacion SIN salir de play; al reanudar se retoma
// desde donde quedo (fisica y scripts solo avanzan con !pausada).
void GameScene::setSimulacionPausada(bool pausada) noexcept {
    simulacionPausada = pausada;
}

void GameScene::loadScene(const std::string& pathTxt, const std::string& semiPath) {
    struct GuardCargaEscena {
        bool& bandera;
        bool previo;
        explicit GuardCargaEscena(bool& b) : bandera(b), previo(b) { bandera = true; }
        ~GuardCargaEscena() { bandera = previo; }
    };
    const GuardCargaEscena guardCarga(cargandoEscena_);
    rutaEscenaTxt_ = pathTxt;
    directorioEscena_ = semiPath;
    if (!semiPath.empty()) {
        // semiPath es <proyecto>/Memory/Binarios/Scene (escena principal) o
        // <proyecto>/Memory/Binarios/Escenas/<id>/Scene: se sube hasta la
        // carpeta Binarios y su padre es Memory/.
        std::filesystem::path pScene(semiPath);
        if (pScene.filename().empty()) pScene = pScene.parent_path();
        for (std::filesystem::path pBin = pScene.parent_path();
             !pBin.empty() && pBin != pBin.parent_path();
             pBin = pBin.parent_path()) {
            if (pBin.filename() == "Binarios") {
                directorioMemoryProyecto_ = pBin.parent_path().string();
                break;
            }
        }
    }
    if (assetManager) assetManager->clearFailedMeshes();
    if (sceneSerializer) {
        sceneSerializer->load(pathTxt, semiPath);
        // La carga limpia la escena y reconstruye los objetos: los punteros
        // cacheados de camara apuntarian a memoria liberada (heap-use-after-free
        // al cambiar de proyecto). Se olvidan aqui; setActiveCameraById o
        // getActiveCamera los resuelven de nuevo sobre la escena cargada.
        requestedActiveCamera = nullptr;
        activeCameraObject = nullptr;
        activeCamera = nullptr;
        // Los RigidBody deserializados nunca pasan por EditorController: la
        // malla se carga despues de los componentes (shape provisional) y el
        // cuerpo no se registra en el mundo. Aqui se reconstruye la shape con
        // los vertices recien cargados y se registra el cuerpo.
        if (editorController) editorController->registerSceneRigidBodies();
        if (selecteableGUI)
            selecteableGUI->bindScene(sceneRegistry.get(), editorController.get(),
                                       &events);
        if (managerGUI) managerGUI->removeSettingsGUI();
        // Las escenas viejas no guardan el objeto "Grilla": se crea sobre la
        // marcha si falta, conservando la visibilidad por defecto.
        asegurarGrilla();
        // Sembrar la camara activa aqui (aun dentro de cargandoEscena_=true)
        // para que el primer frame tras una recarga externa no dispare
        // ObjectCreated y marque falsamente la escena como con cambios sin guardar.
        getActiveCamera();

        // Manifiesto de assets (add-on de la serializacion binaria): si
        // existe, sus rutas tienen precedencia sobre las que dejo el .db.
        // El pathTxt es <prefijo>BBDDObjetos.txt; el manifiesto comparte el
        // prefijo con nombre SceneAssets.json.
        const std::string sufijoBBDD = "BBDDObjetos.txt";
        std::string prefijoEscena; // vacio si el path no tiene ese formato
        if (pathTxt.size() >= sufijoBBDD.size() &&
            pathTxt.compare(pathTxt.size() - sufijoBBDD.size(),
                            sufijoBBDD.size(), sufijoBBDD) == 0) {
            prefijoEscena =
                pathTxt.substr(0, pathTxt.size() - sufijoBBDD.size());
            ManifiestoAssets::cargar(prefijoEscena + "SceneAssets.json",
                                     getGameObjectsScene());
        }

        // Sanado de referencias rotas: escenas guardadas con un asset que ya
        // no existe en esa ruta (archivos movidos o renombrados fuera del
        // motor, o daño de un guardado anterior). Con una unica coincidencia
        // del nombre bajo la raiz de assets la referencia se repara y queda
        // registrada en el log; con varias o con ninguna no se adivina. Como
        // la reparacion vive solo en memoria, si algo cambio se persiste ya por
        // el mismo camino que la reescritura de un move: si no, cada apertura
        // tendria que sanar otra vez y el manifiesto seguiria reflejando la
        // ruta vieja.
        const int reparadas =
            RutasReescritura::sanarRutasInexistentes(getGameObjectsScene());
        if (reparadas > 0 && !prefijoEscena.empty()) {
            std::cerr << "[escena] " << reparadas
                      << " referencias de asset reparadas al cargar; se guarda "
                         "la escena con las rutas sanadas\n";
            saveScene(prefijoEscena);
        }
    }
    // Configurar resolver para modo editor: permite resolver referencias a
    // GameObjects por nombre durante serializacion/deserializacion y drag&drop
    // de GameObjects en scripts (inspector) mientras se edita.
    configurarResolverObjetosEditor();
    if (assetManager) assetManager->clearUnusedMeshes();
    if (textureManager) textureManager->clearUnusedTextures();
    if (auto* objs = getGameObjectsScene(); objs && !objs->isEmpty()) {
        for (auto* p = objs->first(); p != nullptr;
             p = (p != objs->last()) ? objs->next(p) : nullptr) {
            if (GameObject* o = p->getElement()) o->setDirty(false);
        }
    }
    if (vigilanteEscena_) {
        vigilanteEscena_->configurar(directorioMemoryProyecto_, rutaEscenaTxt_,
                                     directorioEscena_);
        vigilanteEscena_->fijarCambiosSinGuardar(false);
        recargaExternaPendiente_ = false;
    }
    cambiosAntesDeSimulacion_ = false;
    edicionEnDepuracion_ = false;
    if (editorController && editorController->getGestorComandos()) {
        ultimoTamUndo_ = editorController->getGestorComandos()->cantidadDeshacer();
    }
}

void GameScene::recargarEscenaDesdeDisco() {
    if (rutaEscenaTxt_.empty() || directorioEscena_.empty()) return;
    // Si el archivo ya no esta, la escena se borro desde fuera (CLI o MCP):
    // cargarla crearia sus archivos de nuevo en una carpeta que ya no existe.
    // El gestor de proyectos abre otra escena cuando lee el indice cambiado.
    std::error_code errorRuta;
    if (!std::filesystem::exists(rutaEscenaTxt_, errorRuta)) return;
    const int idSeleccionadoPrevio =
        (selecteableGUI && selecteableGUI->getReturnableEntity())
            ? selecteableGUI->getReturnableEntity()->getId()
            : -1;
    const std::set<int> nodosAbiertosPrevios =
        selecteableGUI ? selecteableGUI->arbolObjetos().nodosAbiertos()
                       : std::set<int>{};
    // Vaciar primero los objetos vivos para que los shared_ptr de mallas y
    // texturas queden con refcount=1 y clearUnused* recargue los archivos
    // actualizados en disco (.obj / .png).
    struct GuardRecarga {
        bool& bandera;
        bool previo;
        explicit GuardRecarga(bool& b) : bandera(b), previo(b) { bandera = true; }
        ~GuardRecarga() { bandera = previo; }
    };
    const GuardRecarga guardRecarga(cargandoEscena_);
    if (managerGUI) managerGUI->removeSettingsGUI();
    if (editorController) editorController->clearScene();
    if (assetManager) {
        assetManager->clearUnusedMeshes();
        assetManager->clearFailedMeshes();
    }
    if (textureManager) textureManager->clearUnusedTextures();
    loadScene(rutaEscenaTxt_, directorioEscena_);
    if (selecteableGUI) {
        selecteableGUI->arbolObjetos().fijarNodosAbiertos(nodosAbiertosPrevios);
        if (idSeleccionadoPrevio >= 0 && sceneRegistry) {
            if (GameObject* restaurado = sceneRegistry->getObjectByID(idSeleccionadoPrevio)) {
                selecteableGUI->setReturnableEntity(restaurado);
            }
        }
    }
    if (vigilanteEscena_) {
        vigilanteEscena_->fijarCambiosSinGuardar(false);
        vigilanteEscena_->marcarSincronizadoConDisco();
        recargaExternaPendiente_ = false;
    }
    std::cout << "[escena] recargada automaticamente por cambios externos en disco\n";
    if (managerGUI && managerGUI->getStatusBarGUI()) {
        managerGUI->getStatusBarGUI()->mostrarMensaje("Escena recargada (cambios externos)");
    }
}

bool GameScene::tieneCambiosSinGuardar() const noexcept {
    return vigilanteEscena_ && vigilanteEscena_->tieneCambiosSinGuardar();
}

void GameScene::limpiarDeshacer() {
    if (editorController && editorController->getGestorComandos())
        editorController->getGestorComandos()->limpiar();
    ultimoTamUndo_ = 0;
}
