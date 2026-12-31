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
#include "../Objetos/Componentes/Render/Material.h"
#include "../Objetos/Componentes/Render/Materiales.h"
#include "../Objetos/Componentes/Render/SpriteRenderer.h"
#include "../Objetos/Componentes/Render/Skybox.h"
#include "../Objetos/Componentes/Juego2D/Tilemap.h"
#include "../Objetos/Componentes/Efectos/EmisorParticulas.h"
#include "../Objetos/Componentes/Terreno/Terreno.h"
#include "../Objetos/Componentes/Interfaz/CanvasUI.h"
#include <filesystem>
#include <unordered_set>

namespace {

std::vector<std::filesystem::path> candidatosBaseSnapshotSimulacion(
    const std::string& directorioEscena) {
    namespace fs = std::filesystem;
    std::vector<fs::path> candidatos;
    auto agregar = [&candidatos](const fs::path& p) {
        if (p.empty()) return;
        for (const auto& existente : candidatos) {
            if (existente == p) return;
        }
        candidatos.push_back(p);
    };
    std::error_code ec;
#if defined(__linux__)
    const fs::path shm("/dev/shm");
    if (fs::is_directory(shm, ec) && !ec) {
        agregar(shm);
    }
    ec.clear();
#endif
    const fs::path tempDir = fs::temp_directory_path(ec);
    if (!ec && !tempDir.empty()) agregar(tempDir);
    if (!directorioEscena.empty()) {
        agregar(fs::path(directorioEscena).parent_path());
    }
    return candidatos;
}

std::unordered_set<std::string> recolectarRutasTexturaEscena(
    ListaDE<GameObject*>* objs) {
    std::unordered_set<std::string> rutas;
    if (!objs || objs->isEmpty()) return rutas;
    auto agregar = [&rutas](const std::string& p) {
        if (!p.empty()) rutas.insert(EditorConfig::absolutizarRuta(p));
    };
    for (auto* pos = objs->first(); pos != nullptr;
         pos = (pos != objs->last()) ? objs->next(pos) : nullptr) {
        GameObject* obj = pos->getElement();
        if (!obj) continue;
        auto* comps = obj->getComponents();
        if (!comps || comps->isEmpty()) continue;
        for (auto* cp = comps->first(); cp != nullptr;
             cp = (cp != comps->last()) ? comps->next(cp) : nullptr) {
            Component* c = cp->getElement();
            if (!c) continue;
            if (auto* mat = dynamic_cast<Material*>(c)) {
                agregar(mat->getDiffuseMapPath());
                agregar(mat->getSpecularMapPath());
                agregar(mat->getEmissionMapPath());
                agregar(mat->getNormalMapPath());
            } else if (auto* mats = dynamic_cast<Materiales*>(c)) {
                for (const auto& reg : mats->regiones()) {
                    if (!reg.material) continue;
                    const Material& m = *reg.material;
                    agregar(m.getDiffuseMapPath());
                    agregar(m.getSpecularMapPath());
                    agregar(m.getEmissionMapPath());
                    agregar(m.getNormalMapPath());
                }
            } else if (auto* spr = dynamic_cast<SpriteRenderer*>(c)) {
                agregar(spr->getRutaTextura());
            } else if (auto* tm = dynamic_cast<Tilemap*>(c)) {
                agregar(tm->rutaImagenTileset());
            } else if (auto* em = dynamic_cast<EmisorParticulas*>(c)) {
                agregar(em->texturaParticula());
            } else if (auto* ter = dynamic_cast<Terreno*>(c)) {
                for (int i = 0; i < ter->cantidadCapas(); ++i) {
                    agregar(ter->capa(i).rutaTextura);
                    agregar(ter->capa(i).rutaNormal);
                }
            } else if (auto* sb = dynamic_cast<Skybox*>(c)) {
                agregar(sb->getCaraMasX());
                agregar(sb->getCaraMenosX());
                agregar(sb->getCaraMasY());
                agregar(sb->getCaraMenosY());
                agregar(sb->getCaraMasZ());
                agregar(sb->getCaraMenosZ());
            }
        }
    }
    return rutas;
}

}  // namespace

void GameScene::limpiarDirtyEscena() {
    if (sceneRegistry && sceneRegistry->getRoot()) {
        sceneRegistry->getRoot()->setDirty(false);
    }
    if (auto* objs = getGameObjectsScene(); objs && !objs->isEmpty()) {
        for (auto* p = objs->first(); p != nullptr;
             p = (p != objs->last()) ? objs->next(p) : nullptr) {
            if (GameObject* o = p->getElement()) o->setDirty(false);
        }
    }
}

void GameScene::saveScene(const std::string& filename) {
    if (sceneSerializer) sceneSerializer->save(filename);
    limpiarDirtyEscena();
    // Manifiesto de assets (add-on): se regenera en CADA guardado, asi el
    // JSON centraliza siempre el estado vigente de las rutas (mover/renombrar
    // assets lo renueva de paso). Es independiente del .db binario.
    ManifiestoAssets::guardar(filename + "SceneAssets.json",
                              getGameObjectsScene());
    if (rastreadorCambios_) {
        const std::size_t tamUndo =
            (editorController && editorController->getGestorComandos())
                ? editorController->getGestorComandos()->cantidadDeshacer()
                : 0;
        rastreadorCambios_->registrarGuardado(tamUndo);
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
    if (!sceneSerializer) return false;

    namespace fs = std::filesystem;
    const auto marca = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto bases = candidatosBaseSnapshotSimulacion(directorioEscena_);
    camaraActivaAlIniciar = getActiveCameraId();

    for (const fs::path& base : bases) {
        std::error_code ec;
        directorioSnapshot_.clear();
        indiceSnapshot_.clear();
        for (unsigned int intento = 0; intento < 32; ++intento) {
            const fs::path candidato =
                base / (".funshi-simulation-" + std::to_string(marca) + "-" +
                        std::to_string(intento));
            ec.clear();
            if (!fs::create_directory(candidato, ec)) {
                if (ec) break;
                continue;
            }
            ec.clear();
            if (!fs::create_directory(candidato / "Scene", ec) || ec) {
                fs::remove_all(candidato, ec);
                break;
            }
            directorioSnapshot_ = candidato.string();
            indiceSnapshot_ = (candidato / "SceneBBDDObjetos.txt").string();
            break;
        }
        if (directorioSnapshot_.empty()) continue;

        sceneSerializer->save((fs::path(directorioSnapshot_) / "Scene").string());
        if (snapshotSimulacionDisponible()) {
            return true;
        }
        eliminarSnapshotSimulacion();
    }

    std::cerr << "[escena] no se pudo crear el estado inicial de la "
                 "simulacion; Reset y la restauracion al terminar no "
                 "estaran disponibles\n";
    eliminarSnapshotSimulacion();
    return false;
}

bool GameScene::validarIndiceSnapshot(const std::string& indicePathStr,
                                      const std::string& directorioScene) {
    if (indicePathStr.empty() || directorioScene.empty()) return false;
    namespace fs = std::filesystem;
    std::error_code ec;
    const fs::path indicePath(indicePathStr);
    if (!fs::is_regular_file(indicePath, ec) || ec ||
        fs::file_size(indicePath, ec) == 0 || ec)
        return false;

    std::ifstream indice(indicePathStr, std::ios::binary);
    if (!indice.is_open()) return false;
    std::size_t objetosValidados = 0;
    std::string nombreObjeto;
    while (std::getline(indice, nombreObjeto)) {
        if (!nombreObjeto.empty() && nombreObjeto.back() == '\r')
            nombreObjeto.pop_back();
        if (nombreObjeto.empty() || nombreObjeto == "=>" ||
            nombreObjeto == "<=" || nombreObjeto[0] == '#')
            continue;
        const fs::path binario = fs::path(directorioScene) / nombreObjeto;
        ec.clear();
        if (!fs::is_regular_file(binario, ec) || ec ||
            fs::file_size(binario, ec) == 0 || ec)
            return false;
        ++objetosValidados;
    }
    return objetosValidados > 0 && !indice.bad() && indice.eof();
}

bool GameScene::snapshotSimulacionDisponible() const {
    if (indiceSnapshot_.empty() || directorioSnapshot_.empty()) return false;
    return validarIndiceSnapshot(
        indiceSnapshot_,
        (std::filesystem::path(directorioSnapshot_) / "Scene").string());
}

bool GameScene::restaurarSnapshotSimulacion() {
    if (!sceneSerializer || !snapshotSimulacionDisponible()) return false;
    return restaurarSnapshotSimulacionValidado();
}

// Restaura el snapshot sin volver a validar su indice: el llamador ya
// comprobo snapshotSimulacionDisponible() en este mismo paso.
bool GameScene::restaurarSnapshotSimulacionValidado() {
    if (!sceneSerializer) return false;

    const auto guardCarga =
        RastreadorCambiosEscena::guardCargaDe(rastreadorCambios_.get());

    const int idSeleccionadoPrevio =
        (selecteableGUI && selecteableGUI->getReturnableEntity())
            ? selecteableGUI->getReturnableEntity()->getId()
            : -1;
    const std::set<int> nodosAbiertosPrevios =
        selecteableGUI ? selecteableGUI->arbolObjetos().nodosAbiertos()
                       : std::set<int>{};

    if (interfazJuego_) interfazJuego_->vaciar();
    herramientaCanvas_.reiniciar();
    herramientaCanvas3D_.reiniciar();
    if (sceneRenderer) sceneRenderer->limpiarCachesEscena();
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
    MotorScript::inyectarServiciosScript(nullptr, nullptr, nullptr);
    MotorScript::inyectarEscenasScript(nullptr);
    // La conexion es de la partida, no de la escena: solo se cierra al
    // terminar o reiniciar la simulacion.
    FunshiRed::RedScripts::global().fijarPedirEscena(nullptr);
    if (finPartida) {
        // Drenar escrituras asincronas de guardado antes de detener tareas y
        // limpiar DatosPartida.
        MotorScript::esperarGuardadosUsuarioPendientes();
        // Al salir de Play se cancelan todas las tareas pendientes; en cambios
        // de escena (finPartida == false) cada script no persistente ya llamo a
        // script->detener() -> detenerDe(instancia) y los persistentes conservan
        // sus tareas activas.
        ScriptRuntime::tareas().detenerTodo();
        objetosALlevarEscena_.clear();
        objetosPersistentesEscena_.clear();
        persistentesUnicosEscena_.clear();
        FunshiRed::RedScripts::global().desconectar();
        FunshiRed::RedScripts::global().quitarDe(nullptr);
        // Quitar oyentes de DatosPartida ANTES de limpiar para no invocar
        // scripts durante el apagado de Play.
        DatosPartida::global().quitarOyentesDe(nullptr);
        // Los datos de la partida duran lo que dura el juego.
        DatosPartida::global().limpiar();
        AvisosEscenaScript::global().quitarDe(nullptr);
        EventosScript::global().quitarDe(nullptr);
    }
    inputScripts.reset();
    if (interfazJuego_) interfazJuego_->limpiarEstadoSimulacion();
}

bool GameScene::isSimulacionPausada() const noexcept { return simulacionPausada; }

// Pausa (F6): congela la simulacion SIN salir de play; al reanudar se retoma
// desde donde quedo (fisica y scripts solo avanzan con !pausada).
void GameScene::setSimulacionPausada(bool pausada) noexcept {
    simulacionPausada = pausada;
}

void GameScene::loadScene(const std::string& pathTxt, const std::string& semiPath) {
    const auto guardCarga =
        RastreadorCambiosEscena::guardCargaDe(rastreadorCambios_.get());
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
    if (interfazJuego_) interfazJuego_->vaciar();
    herramientaCanvas_.reiniciar();
    herramientaCanvas3D_.reiniciar();
    if (assetManager) assetManager->clearFailedMeshes();
    if (sceneSerializer) {
        if (sceneRenderer) sceneRenderer->limpiarCachesEscena();
        sceneSerializer->load(pathTxt, semiPath);
        if (camaras_) camaras_->limpiarCacheCamaraActiva();

        // Manifiesto de assets (add-on de la serializacion binaria): se aplica
        // ANTES de registrar RigidBodies para que las mallas actualizadas ya
        // esten disponibles al construir las formas de colision.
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

        // Los RigidBody deserializados nunca pasan por EditorController: aqui
        // se reconstruye la shape con los vertices/mallas ya resueltos.
        if (editorController) editorController->registerSceneRigidBodies();
        if (selecteableGUI)
            selecteableGUI->bindScene(sceneRegistry.get(), editorController.get(),
                                       &events);
        if (managerGUI) {
            managerGUI->removeSettingsGUI();
            // Las escenas viejas no guardan el objeto "Grilla": solo se siembra
            // en el editor, no en el juego exportado.
            asegurarGrilla();
        }
        // Sembrar la camara activa aqui (aun dentro de cargandoEscena_=true)
        // para que el primer frame tras una recarga externa no dispare
        // ObjectCreated y marque falsamente la escena como con cambios sin guardar.
        getActiveCamera();

        // Sanado de referencias rotas: solo en editor (en juego exportado la
        // carpeta instalada puede ser de solo lectura y no se reescriben escenas).
        if (managerGUI) {
            const int reparadas =
                RutasReescritura::sanarRutasInexistentes(getGameObjectsScene());
            if (reparadas > 0 && !prefijoEscena.empty()) {
                std::cerr << "[escena] " << reparadas
                          << " referencias de asset reparadas al cargar; se guarda "
                             "la escena con las rutas sanadas\n";
                saveScene(prefijoEscena);
            }
        }
    }
    // Configurar resolver para modo editor: permite resolver referencias a
    // GameObjects por nombre durante serializacion/deserializacion y drag&drop
    // de GameObjects en scripts (inspector) mientras se edita.
    configurarResolverObjetosEditor();
    if (assetManager) assetManager->clearUnusedMeshes();
    if (textureManager) {
        textureManager->conservarSolo(
            recolectarRutasTexturaEscena(getGameObjectsScene()));
    }
    if (sceneRenderer) sceneRenderer->purgarTexturasExpiradas();
    limpiarDirtyEscena();
    if (rastreadorCambios_) {
        rastreadorCambios_->configurarDisco(directorioMemoryProyecto_,
                                            rutaEscenaTxt_, directorioEscena_);
        const std::size_t tamUndo =
            (editorController && editorController->getGestorComandos())
                ? editorController->getGestorComandos()->cantidadDeshacer()
                : 0;
        rastreadorCambios_->registrarCarga(tamUndo);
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
    const auto guardRecarga =
        RastreadorCambiosEscena::guardCargaDe(rastreadorCambios_.get());
    if (editorController) editorController->clearScene();
    if (assetManager) assetManager->clearUnusedMeshes();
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
    if (rastreadorCambios_) rastreadorCambios_->registrarRecarga();
    std::cout << "[escena] recargada automaticamente por cambios externos en disco\n";
    if (managerGUI && managerGUI->getStatusBarGUI()) {
        managerGUI->getStatusBarGUI()->mostrarMensaje("Escena recargada (cambios externos)");
    }
}

bool GameScene::tieneCambiosSinGuardar() const noexcept {
    return rastreadorCambios_ && rastreadorCambios_->tieneCambiosSinGuardar();
}

void GameScene::limpiarDeshacer() {
    if (editorController && editorController->getGestorComandos())
        editorController->getGestorComandos()->limpiar();
    if (rastreadorCambios_) rastreadorCambios_->setUltimoTamUndo(0);
}
