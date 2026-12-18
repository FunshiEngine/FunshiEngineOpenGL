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
#include "RastreadorCambiosEscena.h"

#include "../../Events/EventBus.h"
#include "../../Objetos/GameObject.h"
#include "../Registro/SceneRegistry.h"
#include "../VigilanteEscenaExterna.h"

namespace {

bool hayAlgunObjetoDirty(SceneRegistry* registry,
                         ListaDE<GameObject*>* objetos) {
    if (registry && registry->getRoot() && registry->getRoot()->isDirty()) {
        return true;
    }
    if (!objetos || objetos->isEmpty()) return false;
    for (auto* p = objetos->first(); p != nullptr;
         p = (p != objetos->last()) ? objetos->next(p) : nullptr) {
        if (GameObject* o = p->getElement(); o && o->isDirty()) return true;
    }
    return false;
}

} // namespace

RastreadorCambiosEscena::RastreadorCambiosEscena(
    EventBus& events, std::function<bool()> enSimulacion,
    std::function<bool()> enModoJuego)
    : events_(&events), vigilante_(std::make_unique<VigilanteEscenaExterna>()) {
    tokenEventosDirty_ = events_->subscribe(
        [this, enSim = std::move(enSimulacion),
         enJuego = std::move(enModoJuego)](const SceneEvent& ev) {
            if (cargandoEscena_ || !vigilante_) return;
            switch (ev.type) {
                case SceneEventType::ObjectCreated:
                case SceneEventType::ObjectDeleted:
                case SceneEventType::ObjectReparented:
                case SceneEventType::ComponentChanged:
                case SceneEventType::ComponentStructureChanged:
                    if (enSim && enSim()) {
                        if (!enJuego || !enJuego()) edicionEnDepuracion_ = true;
                    } else {
                        vigilante_->fijarCambiosSinGuardar(true);
                    }
                    break;
                default:
                    break;
            }
        });
}

RastreadorCambiosEscena::~RastreadorCambiosEscena() {
    if (events_ && tokenEventosDirty_ != 0) {
        events_->unsubscribe(tokenEventosDirty_);
        tokenEventosDirty_ = 0;
    }
    if (vigilante_) vigilante_->limpiarBanderaDirty();
}

bool RastreadorCambiosEscena::tieneCambiosSinGuardar() const noexcept {
    return vigilante_ && vigilante_->tieneCambiosSinGuardar();
}

void RastreadorCambiosEscena::fijarCambiosSinGuardar(bool dirty) noexcept {
    if (vigilante_) vigilante_->fijarCambiosSinGuardar(dirty);
}

void RastreadorCambiosEscena::limpiarBanderaDirty() noexcept {
    if (vigilante_) vigilante_->limpiarBanderaDirty();
}

bool RastreadorCambiosEscena::actualizarFrame(float dt, bool enSimulacion,
                                              bool gizmoEnUso,
                                              std::size_t tamUndo,
                                              SceneRegistry* registry,
                                              ListaDE<GameObject*>* objetos) {
    if (!vigilante_) return false;

    if (!enSimulacion) {
        if (gizmoEnUso) vigilante_->fijarCambiosSinGuardar(true);
        if (tamUndo != ultimoTamUndo_) {
            ultimoTamUndo_ = tamUndo;
            if (tamUndo > 0) vigilante_->fijarCambiosSinGuardar(true);
        }
        if (!vigilante_->tieneCambiosSinGuardar() &&
            hayAlgunObjetoDirty(registry, objetos)) {
            vigilante_->fijarCambiosSinGuardar(true);
        }
    } else {
        if (gizmoEnUso) edicionEnDepuracion_ = true;
        if (tamUndo != ultimoTamUndo_) {
            ultimoTamUndo_ = tamUndo;
            edicionEnDepuracion_ = true;
        }
        if (!edicionEnDepuracion_ && hayAlgunObjetoDirty(registry, objetos)) {
            edicionEnDepuracion_ = true;
        }
    }

    if (vigilante_->actualizarYDetectarCambioExterno(dt)) {
        if (!enSimulacion && !vigilante_->tieneCambiosSinGuardar()) {
            return true;
        }
        if (enSimulacion) {
            recargaExternaPendiente_ = true;
        }
    }
    return false;
}

void RastreadorCambiosEscena::configurarDisco(
    const std::string& directorioMemory, const std::string& rutaEscenaTxt,
    const std::string& directorioEscena) {
    if (!vigilante_) return;
    vigilante_->configurar(directorioMemory, rutaEscenaTxt, directorioEscena);
    vigilante_->fijarCambiosSinGuardar(false);
    recargaExternaPendiente_ = false;
}

void RastreadorCambiosEscena::registrarGuardado(std::size_t tamUndo) {
    if (vigilante_) {
        vigilante_->fijarCambiosSinGuardar(false);
        vigilante_->marcarSincronizadoConDisco();
        recargaExternaPendiente_ = false;
    }
    cambiosAntesDeSimulacion_ = false;
    edicionEnDepuracion_ = false;
    ultimoTamUndo_ = tamUndo;
}

void RastreadorCambiosEscena::registrarCarga(std::size_t tamUndo) {
    cambiosAntesDeSimulacion_ = false;
    edicionEnDepuracion_ = false;
    ultimoTamUndo_ = tamUndo;
}

void RastreadorCambiosEscena::registrarRecarga() {
    if (vigilante_) {
        vigilante_->fijarCambiosSinGuardar(false);
        vigilante_->marcarSincronizadoConDisco();
        recargaExternaPendiente_ = false;
    }
}
