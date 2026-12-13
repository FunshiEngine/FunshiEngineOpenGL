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
// Cambio de escena con el juego en marcha (Play del editor y juego
// exportado): los scripts piden la escena por nombre y el cambio se aplica al
// terminar el frame.
#include "GameSceneDetalle.h"

#include <filesystem>
#include <iostream>

namespace {

bool archivosEscenaExisten(const CatalogoEscenasJuego::Escena& escena) {
    std::error_code ec;
    return std::filesystem::is_regular_file(escena.rutaBBDD, ec);
}

} // namespace

void GameScene::fijarFuenteEscenas(
    std::function<CatalogoEscenasJuego::Catalogo()> fuente) {
    fuenteEscenas_ = std::move(fuente);
}

bool GameScene::solicitarCambioEscena(const std::string& nombreOId) {
    if (!start || escenaJuegoId_.empty()) return false;
    const CatalogoEscenasJuego::Escena* escena =
        CatalogoEscenasJuego::buscar(catalogoJuego_, nombreOId);
    if (!escena) return false;
    // La escena del inicio vuelve desde el snapshot aunque no este guardada.
    const bool desdeSnapshot =
        escena->id == escenaInicioJuegoId_ && snapshotSimulacionDisponible();
    if (!desdeSnapshot && !archivosEscenaExisten(*escena)) {
        std::cerr << "[escena] la escena '" << escena->nombre
                  << "' no tiene archivos guardados\n";
        return false;
    }
    cambioEscenaPendiente_ = escena->id;
    return true;
}

void GameScene::conectarEscenasScript() {
    MotorScript::ServiciosEscenasScript servicios;
    servicios.contexto = this;
    servicios.solicitar = [](void* contexto, const char* nombre) {
        return static_cast<GameScene*>(contexto)->solicitarCambioEscena(nombre);
    };
    servicios.actual = [](void* contexto) -> const char* {
        const auto* escena = static_cast<GameScene*>(contexto);
        const CatalogoEscenasJuego::Escena* e =
            CatalogoEscenasJuego::porId(escena->catalogoJuego_, escena->escenaJuegoId_);
        return e ? e->nombre.c_str() : "";
    };
    servicios.cantidad = [](void* contexto) {
        return static_cast<int>(
            static_cast<GameScene*>(contexto)->catalogoJuego_.escenas.size());
    };
    servicios.nombre = [](void* contexto, int indice) -> const char* {
        const auto& escenas = static_cast<GameScene*>(contexto)->catalogoJuego_.escenas;
        if (indice < 0 || indice >= static_cast<int>(escenas.size())) return "";
        return escenas[static_cast<std::size_t>(indice)].nombre.c_str();
    };
    MotorScript::inyectarEscenasScript(&servicios);
}

void GameScene::prepararEscenaCargadaJuego(int camaraActivaId) {
    if (editorController) editorController->registerSceneRigidBodies();
    if (selecteableGUI) {
        selecteableGUI->bindScene(sceneRegistry.get(), editorController.get(),
                                   &events);
        selecteableGUI->setReturnableEntity(nullptr);
    }
    if (managerGUI) managerGUI->removeSettingsGUI();
    requestedActiveCamera = nullptr;
    activeCameraObject = nullptr;
    activeCamera = nullptr;
    contadorCamaras = 0;
    setActiveCameraById(camaraActivaId);
    getGameObjectsScene();
}

bool GameScene::cargarEscenaJuego(const CatalogoEscenasJuego::Escena& escena) {
    if (!sceneSerializer || !archivosEscenaExisten(escena)) return false;
    sceneSerializer->load(escena.rutaBBDD, escena.rutaDir);
    // Como al abrirla en el editor: el manifiesto de assets manda sobre las
    // rutas del .db (en el juego exportado no hay manifiesto).
    const std::string sufijo = "BBDDObjetos.txt";
    const std::string& ruta = escena.rutaBBDD;
    if (ruta.size() > sufijo.size() &&
        ruta.compare(ruta.size() - sufijo.size(), sufijo.size(), sufijo) == 0) {
        ManifiestoAssets::cargar(ruta.substr(0, ruta.size() - sufijo.size()) +
                                     "SceneAssets.json",
                                 getGameObjectsScene());
    }
    prepararEscenaCargadaJuego(escena.camaraActivaId);
    if (assetManager) assetManager->clearUnusedMeshes();
    if (textureManager) textureManager->clearUnusedTextures();
    return true;
}

void GameScene::aplicarCambioEscenaPendiente() {
    if (cambioEscenaPendiente_.empty()) return;
    const std::string id = cambioEscenaPendiente_;
    cambioEscenaPendiente_.clear();
    const CatalogoEscenasJuego::Escena* encontrada = CatalogoEscenasJuego::porId(catalogoJuego_, id);
    if (!start || !encontrada) return;
    const CatalogoEscenasJuego::Escena destino = *encontrada;

    // Los scripts de la escena que se deja reciben onStop y el audio se
    // corta, igual que al terminar la partida. La sesion de red sigue
    // abierta: los jugadores conectados no se caen al cambiar de escena.
    limpiarRuntimeSimulacion(false);
    bool cargada = false;
    if (destino.id == escenaInicioJuegoId_ && snapshotSimulacionDisponible())
        cargada = restaurarSnapshotSimulacion();
    if (!cargada) cargada = cargarEscenaJuego(destino);
    if (cargada) {
        escenaJuegoId_ = destino.id;
        std::cout << "[escena] juego en la escena '" << destino.nombre << "'\n";
    } else {
        std::cerr << "[escena] no se pudo cargar la escena '" << destino.nombre
                  << "'\n";
    }
    // El proximo frame arranca la escena cargada como un inicio de Play
    // (servicios, audio y scripts), sin volver a leer el catalogo.
    cambiandoEscena_ = true;
    previousStart = false;
}
