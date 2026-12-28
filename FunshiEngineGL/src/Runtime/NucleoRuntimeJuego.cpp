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
#include "NucleoRuntimeJuego.h"

#include <filesystem>
#include <iostream>

#include "../Audio/AudioEngine.h"
#include "../Behaviour/ScriptGameObject.h"
#include "../Behaviour/ScriptRuntime.h"
#include "../Configuracion/EditorConfig.h"
#include "../Configuracion/ProjectPaths.h"
#include "../Exportador/ConfigJuegoExportado.h"
#include "../Rendering/Backend/IRenderBackend.h"
#include "../Rendering/Cielo/FondoEscena.h"
#include "../Scenes/GameScene.h"

namespace fs = std::filesystem;

NucleoRuntimeJuego::NucleoRuntimeJuego() = default;

NucleoRuntimeJuego::~NucleoRuntimeJuego() { apagar(); }

bool NucleoRuntimeJuego::iniciar(const std::string& directorioDatos) {
    if (iniciado_) return true;
    ScriptRuntime::setHotReloadHabilitado(false);
    directorioDatos_ = directorioDatos;
    const std::string base =
        (!directorioDatos_.empty() &&
         (directorioDatos_.back() == '/' || directorioDatos_.back() == '\\'))
            ? directorioDatos_
            : directorioDatos_ + "/";

    escena_ = std::make_unique<GameScene>(
        nullptr, Rendering::Backend::activeBackend());

    ConfigJuegoExportado::Datos configJuego;
    if (!ConfigJuegoExportado::leer(
            ConfigJuegoExportado::rutaPorDefecto(directorioDatos_),
            configJuego)) {
        configJuego.proyecto = "JuegoExportado";
    }

    ProjectPaths::fijarNombreJuegoActual(configJuego.proyecto);
    EditorConfig::fijarRaizAssets(directorioDatos_);
    escena_->setDimension(configJuego.dimension);

    std::error_code ec;
    CatalogoEscenasJuego::Catalogo escenasJuego;
    std::string errorEscenas;
    if (CatalogoEscenasJuego::leerExportado(base + "scenes", escenasJuego,
                                             errorEscenas)) {
        const CatalogoEscenasJuego::Escena* inicial =
            CatalogoEscenasJuego::actual(escenasJuego);
        escena_->loadScene(inicial->rutaBBDD, inicial->rutaDir);
        escena_->setActiveCameraById(inicial->camaraActivaId >= 0
                                         ? inicial->camaraActivaId
                                         : configJuego.camaraActivaId);
        escena_->fijarFuenteEscenas([escenasJuego]() { return escenasJuego; });
    }

    const std::string rutaAcciones = base + "Data/InputActions.json";
    const std::string rutaPerfil = base + "Data/InputActionsPerfil.json";
    if (fs::exists(rutaAcciones, ec)) {
        escena_->cargarAccionesJuego(rutaAcciones, true);
    }
    escena_->getInputScripts().mapaAcciones().fijarRutaPerfil(rutaPerfil);
    if (fs::exists(rutaPerfil, ec)) {
        escena_->cargarAccionesJuego(rutaPerfil, false);
    }

    escena_->cargarRendimiento(base + "Data/Rendimiento.json");

    Rendering::Backend::activeBackend().applyBaseState();
    escena_->setModoJuego(true);
    escena_->setStart(true);
    iniciado_ = true;
    pausado_ = false;
    return true;
}

void NucleoRuntimeJuego::pasoFrame(float deltaTime, int ancho, int alto) {
    if (!iniciado_ || !escena_ || pausado_) return;
    if (ancho <= 0 || alto <= 0) return;

    escena_->setStart(true);
    escena_->setModoJuego(true);
    escena_->update(deltaTime);

    {
        float fondo[3];
        escena_->colorFondo(fondo);
        FondoEscena::limpiar(Rendering::Backend::activeBackend(), fondo);
    }
    escena_->gameScene();
}

void NucleoRuntimeJuego::pausar() {
    if (!iniciado_ || pausado_) return;
    pausado_ = true;
    if (escena_) {
        escena_->setSimulacionPausada(true);
        if (AudioEngine* audio = escena_->getAudioEngine()) {
            audio->setVolumenMaestro(0.0f);
            audio->setVolumenMusica(0.0f);
        }
    }
}

void NucleoRuntimeJuego::reanudar() {
    if (!iniciado_ || !pausado_) return;
    pausado_ = false;
    if (escena_) {
        escena_->setSimulacionPausada(false);
        if (AudioEngine* audio = escena_->getAudioEngine()) {
            audio->setVolumenMaestro(1.0f);
            audio->setVolumenMusica(1.0f);
        }
    }
}

void NucleoRuntimeJuego::fijarMargenesSegurosUI(float izquierda, float derecha,
                                                float arriba, float abajo) {
    if (escena_) {
        escena_->setMargenesSegurosUI(izquierda, derecha, arriba, abajo);
    }
}

void NucleoRuntimeJuego::inyectarTecla(int codigoGlfw, int accion) {
    if (escena_) escena_->registrarTeclaScript(codigoGlfw, accion);
}

void NucleoRuntimeJuego::inyectarToque(int pointerId, AccionToque accion,
                                       float x, float y) {
    if (!escena_) return;
    // El puntero primario (pointerId == 0) alimenta tambien el cursor/clic
    // de InterfazGrafica y scripts; todos los punteros se exponen como tactil.
    if (pointerId == 0) {
        escena_->registrarMouseScript(static_cast<double>(x),
                                      static_cast<double>(y));
        if (accion == AccionToque::Presionar) {
            escena_->registrarBotonMouseScript(0, 1);
        } else if (accion == AccionToque::Soltar ||
                   accion == AccionToque::Cancelar) {
            escena_->registrarBotonMouseScript(0, 0);
        }
    }
    const std::string idTouch = "TOUCH_POINTER_" + std::to_string(pointerId);
    const float v = (accion == AccionToque::Presionar ||
                     accion == AccionToque::Mover)
                        ? 1.0f
                        : 0.0f;
    escena_->getInputScripts().inyectarTactilVirtual(idTouch, v);
    escena_->getInputScripts().onToque(pointerId, static_cast<int>(accion), x, y);
}

void NucleoRuntimeJuego::inyectarTactilVirtual(const std::string& id,
                                               float valor) {
    if (escena_) escena_->getInputScripts().inyectarTactilVirtual(id, valor);
}

void NucleoRuntimeJuego::apagar() {
    if (!iniciado_) return;
    if (escena_) {
        escena_->limpiarRuntimeSimulacion(true);
        escena_->descargarScripts();
        escena_.reset();
    }
    ScriptRuntime::apagarScripts();
    iniciado_ = false;
    pausado_ = false;
}

bool NucleoRuntimeJuego::cierreSolicitado() const noexcept {
    return MotorScript::cierreJuegoSolicitado();
}
