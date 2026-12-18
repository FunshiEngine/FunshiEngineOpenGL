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
#include "MenuGUI.h"
#include "../../Configuracion/ConfigPersistence.h"
#include "../../Configuracion/EditorConfig.h"
#include "../../Configuracion/ProjectManager.h"
#include "../../Configuracion/Proyecto/RegistroProyectos.h"
#include "../../Events/EditorEventBus.h"

#include <algorithm>
#include <filesystem>
#include <string>
#include <unordered_set>
#include <vector>

MenuGUI::MenuGUI(GLFWwindow* window)
    : view(&model, &presenter, window), presenter(&model) {
    // Observer del modelo: TODA mutacion (setter de la fachada o clic del
    // usuario en la vista, que toca el modelo directo) publica su evento en el
    // bus. Sin esto, las ediciones de la vista Opciones nunca llegarian a la
    // escena/persistencia (las vistas solo mutan el modelo, no conocen el bus).
    model.setOnCampoCambio([this](MenuModel::Campo campo) {
        publicarCambio(campo);
    });
}

bool MenuGUI::ConsultarMenu() const noexcept {
    // Delegado en el presentador: main no interpreta el modelo directamente.
    return presenter.MenuEstaActivo();
}

void MenuGUI::SetMenuActivo(bool abierto) noexcept {
    if (abierto) {
        model.mostrarMenu();
    } else if (model.estaVisible()) {
        model.iniciarEstudio();
    }
}

bool MenuGUI::ConsultarCierre() noexcept {
    // Consumo unico: el presenter auto-limpia la peticion al entregarla.
    return presenter.DebeCerrar();
}

void MenuGUI::Renderizar() { view.printGUI(); }

void MenuGUI::PedirCierre() noexcept {
    presenter.PedirCierre();
}

float MenuGUI::getSensibilidadCamara() const noexcept {
    return model.getSensibilidadCamara();
}

void MenuGUI::setSensibilidadCamara(float sensibilidad) {
    model.setSensibilidadCamara(sensibilidad); // publica SensibilidadCambio
}

float MenuGUI::getSensibilidadMovimientoCamara() const noexcept {
    return model.getSensibilidadMovimientoCamara();
}

void MenuGUI::setSensibilidadMovimientoCamara(float sensibilidad) {
    model.setSensibilidadMovimientoCamara(
        sensibilidad); // publica SensibilidadMovimientoCambio
}

float MenuGUI::getVolumenMaestro() const noexcept {
    return model.getVolumenMaestro();
}

float MenuGUI::getEscalaInterfaz() const noexcept { return model.getEscalaInterfaz(); }

void MenuGUI::setEscalaInterfaz(float escala) {
    model.setEscalaInterfaz(escala); // publica EscalaInterfazCambio
}

void MenuGUI::setVolumenMaestro(float volumen) {
    model.setVolumenMaestro(volumen); // publica VolumenCambio
}

const Apariencia& MenuGUI::getApariencia() const noexcept {
    return model.getApariencia();
}

void MenuGUI::setApariencia(const Apariencia& valor) {
    model.setApariencia(valor); // publica AparienciaCambio
}

const MapaAtajosEditor& MenuGUI::getAtajosEditor() const noexcept {
    return model.getAtajosEditor();
}

void MenuGUI::setAtajosEditor(const MapaAtajosEditor& valor) {
    model.setAtajosEditor(valor); // publica AtajosEditorCambio
}

const GestorPerfilesAtajosEditor& MenuGUI::getPerfilesAtajos() const noexcept {
    return model.getPerfilesAtajos();
}

void MenuGUI::setPerfilesAtajos(const GestorPerfilesAtajosEditor& valor) {
    model.setPerfilesAtajos(valor); // publica AtajosEditorCambio
}

void MenuGUI::reiniciarConfiguracion() {
    model.restablecerConfiguracion(); // publica ReiniciarConfiguracion
}

const std::string& MenuGUI::getNombreProyecto() const noexcept {
    return model.getNombreProyecto();
}

void MenuGUI::setNombreProyecto(const std::string& nombre) noexcept {
    model.setNombreProyecto(nombre);
}

const std::string& MenuGUI::getProyectoARenombrar() const noexcept {
    return model.getProyectoARenombrar();
}

void MenuGUI::setProyectoARenombrar(const std::string& nombre) noexcept {
    model.setProyectoARenombrar(nombre);
}

void MenuGUI::limpiarProyectoARenombrar() noexcept {
    model.limpiarProyectoARenombrar();
}

const std::string& MenuGUI::getProyectoAEliminar() const noexcept {
    return model.getProyectoAEliminar();
}

void MenuGUI::setProyectoAEliminar(const std::string& nombre) noexcept {
    model.setProyectoAEliminar(nombre);
}

void MenuGUI::limpiarProyectoAEliminar() noexcept {
    model.limpiarProyectoAEliminar();
}

const std::string& MenuGUI::getProyectoADesvincular() const noexcept {
    return model.getProyectoADesvincular();
}

void MenuGUI::setProyectoADesvincular(const std::string& nombre) noexcept {
    model.setProyectoADesvincular(nombre);
}

void MenuGUI::limpiarProyectoADesvincular() noexcept {
    model.limpiarProyectoADesvincular();
}

const MenuModel::PedidoImportar& MenuGUI::getImportacion() const noexcept {
    return model.getImportacion();
}

void MenuGUI::limpiarImportacion() noexcept { model.limpiarImportacion(); }

void MenuGUI::setResultadoImportacion(const MenuModel::ResultadoImportar& resultado) {
    model.setResultadoImportacion(resultado);
}

MenuModel::SeccionConfig MenuGUI::getSeccionConfig() const noexcept {
    return model.getSeccionConfig();
}

void MenuGUI::setSeccionConfig(MenuModel::SeccionConfig seccion) noexcept {
    model.setSeccionConfig(seccion);
}

MenuModel::AccionProyecto MenuGUI::getAccionProyecto() const noexcept {
    return model.getAccionProyecto();
}

void MenuGUI::setAccionProyecto(MenuModel::AccionProyecto accion) noexcept {
    model.setAccionProyecto(accion);
}

void MenuGUI::limpiarAccionProyecto() noexcept {
    model.limpiarAccionProyecto();
}

DimensionProyecto MenuGUI::getDimensionProyecto() const noexcept {
    return model.getDimensionProyecto();
}

void MenuGUI::setDimensionProyecto(DimensionProyecto dimension) noexcept {
    model.setDimensionProyecto(dimension);
}

const std::string& MenuGUI::getUbicacionCrearProyecto() const noexcept {
    return model.getUbicacionCrearProyecto();
}

void MenuGUI::setUbicacionCrearProyecto(const std::string& ubicacion) noexcept {
    model.setUbicacionCrearProyecto(ubicacion);
}

void MenuGUI::limpiarUbicacionCrearProyecto() noexcept {
    model.limpiarUbicacionCrearProyecto();
}

const std::string& MenuGUI::getUltimoProyectoCreado() const noexcept {
    return model.getUltimoProyectoCreado();
}

void MenuGUI::setUltimoProyectoCreado(const std::string& nombre) noexcept {
    model.setUltimoProyectoCreado(nombre);
}

void MenuGUI::invalidarCacheProyectos() noexcept {
    proyectosSucios_ = true;
}

void MenuGUI::refrescarProyectosSiCorresponde() {
    namespace fs = std::filesystem;
    const auto ahora = std::chrono::steady_clock::now();
    const bool recienteCambio = ultimoCreadoCache_ != model.getUltimoProyectoCreado();
    if (!proyectosCargados_ || proyectosSucios_ || recienteCambio) {
        actualizarProyectos();
        return;
    }
    if (ahora - ultimoCheckProyectos_ < std::chrono::seconds(2)) {
        return;
    }
    ultimoCheckProyectos_ = ahora;

    std::error_code ec;
    const std::string dirProyects = EditorConfig::directorioProyects();
    const bool existeDir = fs::is_directory(dirProyects, ec) && !ec;
    fs::file_time_type mtimeDir{};
    if (existeDir) {
        mtimeDir = fs::last_write_time(dirProyects, ec);
        if (ec) { ec.clear(); mtimeDir = {}; }
    }
    const std::string rutaReg = RegistroProyectos::rutaPorDefecto();
    const bool existeReg = fs::is_regular_file(rutaReg, ec) && !ec;
    fs::file_time_type mtimeReg{};
    if (existeReg) {
        mtimeReg = fs::last_write_time(rutaReg, ec);
        if (ec) { ec.clear(); mtimeReg = {}; }
    }
    if (existeDir != existiaDirProyects_ || mtimeDir != mtimeDirProyects_ ||
        existeReg != existiaRegistro_ || mtimeReg != mtimeRegistro_) {
        actualizarProyectos();
    }
}

void MenuGUI::actualizarProyectos() {
    namespace fs = std::filesystem;
    // Los proyectos se descubren desde el registro persistente proyectos.json
    // unido con las carpetas locales de Proyects/ (ProjectManager::descubrirProyectos).
    const std::vector<ProjectManager::Proyecto> descubiertos =
        ProjectManager::descubrirProyectos();
    std::vector<std::string> proyectos;
    proyectos.reserve(descubiertos.size());
    std::unordered_set<std::string> existentes;
    existentes.reserve(descubiertos.size());
    std::map<std::string, DimensionProyecto> dims;
    std::map<std::string, std::string> rutas;
    for (const ProjectManager::Proyecto& p : descubiertos) {
        proyectos.push_back(p.nombre);
        existentes.insert(p.nombre);
        const std::string rutaCfg =
            EditorConfig::rutaConfiguracionProyecto(p.nombre);
        std::error_code ec;
        const bool existeCfg = fs::is_regular_file(rutaCfg, ec) && !ec;
        fs::file_time_type mtimeCfg{};
        if (existeCfg) {
            mtimeCfg = fs::last_write_time(rutaCfg, ec);
            if (ec) { ec.clear(); mtimeCfg = {}; }
        }
        auto itDim = cacheDimensiones_.find(p.nombre);
        if (itDim != cacheDimensiones_.end() &&
            itDim->second.rutaConfig == rutaCfg &&
            itDim->second.existia == existeCfg &&
            (!existeCfg || itDim->second.mtime == mtimeCfg)) {
            dims[p.nombre] = itDim->second.dimension;
        } else {
            const DimensionProyecto dim =
                ConfigPersistence::cargarProyecto(p.nombre).dimension;
            cacheDimensiones_[p.nombre] =
                CacheDimensionProyecto{rutaCfg, existeCfg, mtimeCfg, dim};
            dims[p.nombre] = dim;
        }
        rutas[p.nombre] = p.ruta;
    }

    // Ultimos 4 proyectos abiertos (priorizando el recien creado si sigue existiendo).
    constexpr std::size_t kMaxRecientes = 4;
    const std::vector<std::string> candidatosRecientes =
        RegistroProyectos::recientes(descubiertos.size(), model.getUltimoProyectoCreado());
    std::vector<std::string> recientes;
    recientes.reserve(kMaxRecientes);
    for (const std::string& nombre : candidatosRecientes) {
        if (existentes.find(nombre) == existentes.end()) continue;
        recientes.push_back(nombre);
        if (recientes.size() >= kMaxRecientes) break;
    }

    std::error_code ecStamp;
    const std::string dirProyects = EditorConfig::directorioProyects();
    existiaDirProyects_ = fs::is_directory(dirProyects, ecStamp) && !ecStamp;
    mtimeDirProyects_ = existiaDirProyects_
                            ? fs::last_write_time(dirProyects, ecStamp)
                            : fs::file_time_type{};
    ecStamp.clear();
    const std::string rutaReg = RegistroProyectos::rutaPorDefecto();
    existiaRegistro_ = fs::is_regular_file(rutaReg, ecStamp) && !ecStamp;
    mtimeRegistro_ = existiaRegistro_
                         ? fs::last_write_time(rutaReg, ecStamp)
                         : fs::file_time_type{};
    ultimoCreadoCache_ = model.getUltimoProyectoCreado();
    ultimoCheckProyectos_ = std::chrono::steady_clock::now();
    proyectosCargados_ = true;
    proyectosSucios_ = false;

    model.setDimensionesProyectos(std::move(dims));
    model.setRutasProyectos(std::move(rutas));
    model.setProyectosDisponibles(std::move(proyectos));
    model.setProyectosRecientes(std::move(recientes));
}

const std::string& MenuGUI::getIdioma() const noexcept {
    return model.getIdioma();
}

void MenuGUI::setIdioma(const std::string& valor) noexcept {
    model.setIdioma(valor); // publica IdiomaCambio
}

void MenuGUI::setEditorEventBus(EditorEventBus* bus) noexcept {
    busEditor = bus;
}

void MenuGUI::publicarCambio(MenuModel::Campo campo) {
    if (!busEditor) return;
    EditorEvent ev;
    switch (campo) {
    case MenuModel::Campo::Idioma:
        ev.type = EditorEventType::IdiomaCambio;
        ev.idioma = model.getIdioma();
        break;
    case MenuModel::Campo::SensibilidadCamara:
        ev.type = EditorEventType::SensibilidadCambio;
        ev.sensibilidad = model.getSensibilidadCamara();
        break;
    case MenuModel::Campo::SensibilidadMovimientoCamara:
        ev.type = EditorEventType::SensibilidadMovimientoCambio;
        ev.sensibilidadMovimiento = model.getSensibilidadMovimientoCamara();
        break;
    case MenuModel::Campo::VolumenMaestro:
        ev.type = EditorEventType::VolumenCambio;
        ev.volumen = model.getVolumenMaestro();
        break;
    case MenuModel::Campo::EscalaInterfaz:
        ev.type = EditorEventType::EscalaInterfazCambio;
        ev.escala = model.getEscalaInterfaz();
        break;
    case MenuModel::Campo::Apariencia:
        ev.type = EditorEventType::AparienciaCambio;
        ev.apariencia = model.getApariencia();
        break;
    case MenuModel::Campo::AtajosEditor:
        ev.type = EditorEventType::AtajosEditorCambio;
        ev.atajosEditor = model.getAtajosEditor();
        ev.perfilesAtajos = model.getPerfilesAtajos();
        break;
    case MenuModel::Campo::Reiniciar:
        ev.type = EditorEventType::ReiniciarConfiguracion;
        break;
    case MenuModel::Campo::Nombre:
        // El nombre del proyecto se recoge al salir (EditorConfig); no tiene
        // consumidor en vivo en el bus.
        return;
    }
    busEditor->publish(ev);
}