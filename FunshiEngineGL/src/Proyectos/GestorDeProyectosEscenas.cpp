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
// Varias escenas por proyecto: indice, escena abierta y operaciones sobre las
// escenas (crear, duplicar, renombrar, borrar, cambiar).
#include "GestorDeProyectos.h"

#include <filesystem>
#include <iostream>
#include <map>

#include "../Configuracion/ProjectPaths.h"
#include "../GUIManager/GUIManager.h"
#include "../Scenes/Editor/OperacionGizmo.h"
#include "../Scenes/GameScene.h"

namespace fs = std::filesystem;

namespace {

// Archivos de una escena a partir de su prefijo (<...>/Scene): el indice de
// objetos, el manifiesto de assets y la carpeta con un .db por objeto.
std::string bbddDe(const std::string& prefijo) { return prefijo + "BBDDObjetos.txt"; }
std::string manifiestoDe(const std::string& prefijo) { return prefijo + "SceneAssets.json"; }
std::string carpetaDe(const std::string& prefijo) { return prefijo + "/"; }

} // namespace

const IndiceEscenas::Entrada& GestorDeProyectos::escenaActual() const {
    const IndiceEscenas::Entrada* e = IndiceEscenas::buscarPorId(indice_, escenaActualId_);
    return e ? *e : IndiceEscenas::inicial(indice_);
}

std::string GestorDeProyectos::prefijoEscenaActual() const {
    return ProjectPaths::rutaEscena(proyectoActual_, escenaActual().prefijo);
}

std::string GestorDeProyectos::rutaBBDDEscenaActual() const {
    return bbddDe(prefijoEscenaActual());
}

std::string GestorDeProyectos::rutaDirEscenaActual() const {
    return carpetaDe(prefijoEscenaActual());
}

void GestorDeProyectos::cargarIndiceEscenas() {
    std::string error;
    if (!IndiceEscenas::leer(ProjectPaths::rutaIndiceEscenas(proyectoActual_), indice_, error)) {
        // Un indice roto no se pisa: se abre la escena de siempre y el archivo
        // queda como esta para que se pueda revisar.
        std::cerr << "[escenas] " << error << "; se abre la escena principal\n";
        indice_ = IndiceEscenas::porDefecto();
    }
    configurarVigilanteMemory();
    EditorConfig::Datos& d = config_.datos();
    // La camara de la config (campos sueltos) es la de la escena que estaba
    // abierta; en un proyecto anterior a las escenas, la principal.
    const std::string duenaCamara =
        d.escenaAbierta.empty() ? std::string(IndiceEscenas::kIdPrincipal) : d.escenaAbierta;
    const IndiceEscenas::Entrada* abrir =
        arrancarEnInicial_ ? &IndiceEscenas::inicial(indice_)
                           : IndiceEscenas::buscarPorId(indice_, duenaCamara);
    if (!abrir) abrir = &IndiceEscenas::inicial(indice_);
    escenaActualId_ = abrir->id;
    if (escenaActualId_ != duenaCamara) {
        const auto it = d.estadoEscenas.find(escenaActualId_);
        const EstadoEscenaEditor estado =
            it != d.estadoEscenas.end() ? it->second : EstadoEscenaEditor{};
        d.camaraActivaId = estado.camaraActivaId;
        d.camaraEdicion = estado.camaraEdicion;
    }
    d.escenaAbierta = escenaActualId_;
}

bool GestorDeProyectos::escribirIndiceEscenas(std::string& error) {
    const bool ok =
        IndiceEscenas::escribir(ProjectPaths::rutaIndiceEscenas(proyectoActual_), indice_, error);
    if (ok) recordarSelloIndice();
    return ok;
}

void GestorDeProyectos::configurarVigilanteMemory() {
    configExternaPendiente_ = false;
    indiceExternoPendiente_ = false;
    if (proyectoActual_.empty()) {
        vigilanteMemory_.limpiar();
        return;
    }
    vigilanteMemory_.configurar(
        ProjectPaths::directorioMemory(proyectoActual_),
        ProjectPaths::rutaConfiguracionProyecto(proyectoActual_),
        ProjectPaths::rutaIndiceEscenas(proyectoActual_));
}

void GestorDeProyectos::recordarSelloIndice() {
    vigilanteMemory_.marcarIndiceSincronizado();
}

void GestorDeProyectos::recordarSelloConfig() {
    vigilanteMemory_.marcarConfigSincronizada();
}

bool GestorDeProyectos::refrescarIndiceDesdeDiscoSiCambio() {
    if (proyectoActual_.empty()) return false;
    if (!vigilanteMemory_.indiceCambioEnDisco()) return false;
    IndiceEscenas::Indice leido;
    std::string error;
    const std::string ruta = ProjectPaths::rutaIndiceEscenas(proyectoActual_);
    if (!IndiceEscenas::leer(ruta, leido, error)) {
        std::cerr << "[escenas] " << error << "\n";
        return false;
    }
    indice_ = std::move(leido);
    vigilanteMemory_.marcarIndiceSincronizado();
    return true;
}

void GestorDeProyectos::aplicarConfigExternaEnEditor() {
    if (proyectoActual_.empty()) return;
    const bool cambio = config_.recargarProyectoExterno(proyectoActual_);
    vigilanteMemory_.marcarConfigSincronizada();
    if (!cambio) return;

    const EditorConfig::Datos& d = config_.datos();
    int camaraObjetivo = d.camaraActivaId;
    const auto itEsc = d.estadoEscenas.find(escenaActualId_);
    if (itEsc != d.estadoEscenas.end() && itEsc->second.camaraActivaId != -1) {
        camaraObjetivo = itEsc->second.camaraActivaId;
    }
    scene_->setVentanaCamarasAbierta(d.ventanaCamarasAbierta);
    scene_->setGizmoOperation(operacionDesdeNumero(d.gizmoOperacion));
    scene_->setGizmoGlobal(d.gizmoGlobal);
    scene_->setActiveCameraById(camaraObjetivo);
    scene_->aplicarEstadoCamaraEdicion(d.camaraEdicion);
    if (gui_) gui_->restaurarEstadosVentanas(d.estadoVentanas);
}

void GestorDeProyectos::revisarArchivosExternosProyecto(float dt) {
    if (proyectoActual_.empty()) return;
    bool cambioConfig = false;
    bool cambioIndice = false;
    vigilanteMemory_.actualizar(dt, cambioConfig, cambioIndice);
    if (cambioConfig) configExternaPendiente_ = true;
    if (cambioIndice) indiceExternoPendiente_ = true;
    if (scene_->isStart()) return;

    if (configExternaPendiente_) {
        configExternaPendiente_ = false;
        aplicarConfigExternaEnEditor();
    }
    if (indiceExternoPendiente_) {
        indiceExternoPendiente_ = false;
        IndiceEscenas::Indice leido;
        std::string error;
        const std::string ruta = ProjectPaths::rutaIndiceEscenas(proyectoActual_);
        if (!IndiceEscenas::leer(ruta, leido, error)) {
            std::cerr << "[escenas] " << error << "\n";
            return;
        }
        vigilanteMemory_.marcarIndiceSincronizado();
        indice_ = std::move(leido);
        if (!IndiceEscenas::buscarPorId(indice_, escenaActualId_)) {
            std::cerr << "[escenas] la escena abierta se borro fuera del editor; se abre la inicial\n";
            abrirEscena(IndiceEscenas::inicial(indice_).id, false);
            return;
        }
        if (alCambiarEscena_) alCambiarEscena_();
    }
}

void GestorDeProyectos::cargarEscenaActual() {
    const EditorConfig::Datos& d = config_.datos();
    scene_->limpiarDeshacer();
    scene_->setDimension(d.dimension);
    scene_->loadScene(rutaBBDDEscenaActual(), rutaDirEscenaActual());
    scene_->setActiveCameraById(d.camaraActivaId);
    scene_->aplicarEstadoCamaraEdicion(d.camaraEdicion);
}

bool GestorDeProyectos::abrirEscena(const std::string& id, bool guardarAntes) {
    if (proyectoActual_.empty() || !IndiceEscenas::buscarPorId(indice_, id)) return false;
    if (id == escenaActualId_) return true;
    // Con el juego en marcha la escena cargada no es la del editor.
    if (scene_->isStart()) return false;
    if (guardarAntes) scene_->saveScene(prefijoEscenaActual());

    EditorConfig::Datos& d = config_.datos();
    d.estadoEscenas[escenaActualId_] = {scene_->getActiveCameraId(),
                                        scene_->obtenerEstadoCamaraEdicion()};
    escenaActualId_ = id;
    d.escenaAbierta = id;
    const auto it = d.estadoEscenas.find(id);
    const EstadoEscenaEditor estado =
        it != d.estadoEscenas.end() ? it->second : EstadoEscenaEditor{};
    d.camaraActivaId = estado.camaraActivaId;
    d.camaraEdicion = estado.camaraEdicion;

    cargarEscenaActual();
    config_.guardarProyecto(proyectoActual_);
    recordarSelloConfig();
    if (alCambiarEscena_) alCambiarEscena_();
    return true;
}

bool GestorDeProyectos::crearEscena(const std::string& nombre, bool guardarAntes,
                                    std::string& error) {
    if (proyectoActual_.empty()) {
        error = "no hay proyecto abierto";
        return false;
    }
    if (scene_->isStart()) {
        error = "no se crean escenas con el juego en marcha";
        return false;
    }
    refrescarIndiceDesdeDiscoSiCambio();
    IndiceEscenas::Indice nuevo = indice_;
    IndiceEscenas::Entrada entrada;
    if (!IndiceEscenas::crear(nuevo, nombre, entrada, error)) return false;
    std::error_code ec;
    const std::string prefijo = ProjectPaths::rutaEscena(proyectoActual_, entrada.prefijo);
    fs::create_directories(carpetaDe(prefijo), ec);
    if (ec) {
        error = "no se pudo crear la carpeta de la escena";
        return false;
    }
    const IndiceEscenas::Indice anterior = indice_;
    indice_ = nuevo;
    if (!escribirIndiceEscenas(error)) {
        indice_ = anterior;
        return false;
    }
    // La escena nueva nace con lo que siembra la carga de una escena vacia
    // (grilla y camara) y se guarda enseguida para que exista en disco.
    abrirEscena(entrada.id, guardarAntes);
    scene_->saveScene(prefijoEscenaActual());
    return true;
}

bool GestorDeProyectos::duplicarEscena(const std::string& id, const std::string& nombre,
                                       std::string& error) {
    refrescarIndiceDesdeDiscoSiCambio();
    const IndiceEscenas::Entrada* origen = IndiceEscenas::buscarPorId(indice_, id);
    if (!origen) {
        error = "no existe la escena";
        return false;
    }
    // Se copia lo que hay en disco: si la escena es la abierta, primero se
    // guarda para que la copia tenga lo que se ve.
    if (id == escenaActualId_) scene_->saveScene(prefijoEscenaActual());
    const std::string desde = ProjectPaths::rutaEscena(proyectoActual_, origen->prefijo);

    IndiceEscenas::Indice nuevo = indice_;
    IndiceEscenas::Entrada entrada;
    if (!IndiceEscenas::crear(nuevo, nombre, entrada, error)) return false;
    const std::string hacia = ProjectPaths::rutaEscena(proyectoActual_, entrada.prefijo);

    std::error_code ec;
    fs::create_directories(carpetaDe(hacia), ec);
    if (!ec && fs::exists(carpetaDe(desde)))
        fs::copy(carpetaDe(desde), carpetaDe(hacia),
                 fs::copy_options::recursive | fs::copy_options::overwrite_existing, ec);
    for (const auto& [a, b] : {std::pair{bbddDe(desde), bbddDe(hacia)},
                               std::pair{manifiestoDe(desde), manifiestoDe(hacia)}}) {
        if (!ec && fs::exists(a)) fs::copy_file(a, b, fs::copy_options::overwrite_existing, ec);
    }
    if (ec) {
        fs::remove_all(fs::path(hacia).parent_path(), ec);
        error = "no se pudieron copiar los archivos de la escena";
        return false;
    }
    const IndiceEscenas::Indice anterior = indice_;
    indice_ = nuevo;
    if (!escribirIndiceEscenas(error)) {
        indice_ = anterior;
        return false;
    }
    if (alCambiarEscena_) alCambiarEscena_();
    return true;
}

bool GestorDeProyectos::renombrarEscena(const std::string& id, const std::string& nombre,
                                        std::string& error) {
    refrescarIndiceDesdeDiscoSiCambio();
    IndiceEscenas::Indice nuevo = indice_;
    if (!IndiceEscenas::renombrar(nuevo, id, nombre, error)) return false;
    const IndiceEscenas::Indice anterior = indice_;
    indice_ = nuevo;
    if (!escribirIndiceEscenas(error)) {
        indice_ = anterior;
        return false;
    }
    if (alCambiarEscena_) alCambiarEscena_();
    return true;
}

bool GestorDeProyectos::borrarEscena(const std::string& id, std::string& error) {
    refrescarIndiceDesdeDiscoSiCambio();
    const IndiceEscenas::Entrada* entrada = IndiceEscenas::buscarPorId(indice_, id);
    if (!entrada) {
        error = "no existe la escena";
        return false;
    }
    if (id == escenaActualId_) {
        error = "no se puede borrar la escena abierta";
        return false;
    }
    const std::string prefijo = ProjectPaths::rutaEscena(proyectoActual_, entrada->prefijo);
    const bool principal = entrada->prefijo == IndiceEscenas::kPrefijoPrincipal;
    IndiceEscenas::Indice nuevo = indice_;
    if (!IndiceEscenas::borrar(nuevo, id, error)) return false;
    const IndiceEscenas::Indice anterior = indice_;
    indice_ = nuevo;
    if (!escribirIndiceEscenas(error)) {
        indice_ = anterior;
        return false;
    }
    // Primero el indice, despues los archivos: si se corta a mitad, queda una
    // carpeta huerfana y no una entrada que apunta a nada.
    std::error_code ec;
    fs::remove(bbddDe(prefijo), ec);
    fs::remove(manifiestoDe(prefijo), ec);
    fs::remove_all(carpetaDe(prefijo), ec);
    if (!principal) fs::remove(fs::path(prefijo).parent_path(), ec);
    config_.datos().estadoEscenas.erase(id);
    if (alCambiarEscena_) alCambiarEscena_();
    return true;
}

bool GestorDeProyectos::marcarEscenaInicial(const std::string& id, std::string& error) {
    refrescarIndiceDesdeDiscoSiCambio();
    IndiceEscenas::Indice nuevo = indice_;
    if (!IndiceEscenas::marcarInicial(nuevo, id, error)) return false;
    const IndiceEscenas::Indice anterior = indice_;
    indice_ = nuevo;
    if (!escribirIndiceEscenas(error)) {
        indice_ = anterior;
        return false;
    }
    if (alCambiarEscena_) alCambiarEscena_();
    return true;
}

CatalogoEscenasJuego::Catalogo GestorDeProyectos::catalogoJuego() {
    if (proyectoActual_.empty()) return {};
    refrescarIndiceDesdeDiscoSiCambio();
    if (vigilanteMemory_.configCambioEnDisco()) {
        aplicarConfigExternaEnEditor();
    }
    // Camara activa de cada escena: la guardada al dejarla y, para la abierta,
    // la que tiene ahora la escena.
    std::map<std::string, int> camaras;
    for (const auto& [id, estado] : config_.datos().estadoEscenas)
        camaras[id] = estado.camaraActivaId;
    camaras[escenaActualId_] = scene_->getActiveCameraId();
    return CatalogoEscenasJuego::desdeIndice(indice_, escenaActualId_, camaras,
                                             &ProjectPaths::rutaEscena, proyectoActual_);
}
