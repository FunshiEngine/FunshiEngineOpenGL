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
#include "CompiladorScriptsEscena.h"

#include "../../Behaviour/Backends/CacheArtefactosCpp.h"
#include "../../Events/EventBus.h"
#include "../../Objetos/Componentes/Scripting/Script.h"
#include "../../Objetos/GameObject.h"
#include "../../UI/KotlinUI/MotorInterfazKotlin.h"
#include "../Registro/SceneRegistry.h"

namespace {

bool objetoContieneScript(GameObject* owner, const Script* script) {
    if (!owner || !script) return false;
    ListaDE<Component*>* componentes = owner->getComponents();
    if (!componentes || componentes->isEmpty()) return false;
    Position<Component*>* pos = componentes->first();
    while (pos) {
        if (pos->getElement() == static_cast<const Component*>(script)) {
            return true;
        }
        pos = (pos != componentes->last()) ? componentes->next(pos) : nullptr;
    }
    return false;
}

} // namespace

CompiladorScriptsEscena::~CompiladorScriptsEscena() { desvincularEscena(); }

void CompiladorScriptsEscena::vincularEscena(SceneRegistry* registry,
                                             EventBus* events) {
    desvincularEscena();
    registry_ = registry;
    events_ = events;
    if (events_) {
        tokenEventos_ = events_->subscribe([this](const SceneEvent& ev) {
            switch (ev.type) {
                case SceneEventType::SceneCleared:
                    descartarColaSinDesreferenciar();
                    break;
                case SceneEventType::ObjectDeleted:
                    invalidarPorObjeto(ev.object);
                    break;
                case SceneEventType::ComponentStructureChanged:
                    invalidarComponentesMuertos(ev.object);
                    break;
                default:
                    break;
            }
        });
    }
}

void CompiladorScriptsEscena::desvincularEscena() {
    if (events_ && tokenEventos_ != 0) {
        events_->unsubscribe(tokenEventos_);
        tokenEventos_ = 0;
    }
    events_ = nullptr;
    registry_ = nullptr;
}

GameObject* CompiladorScriptsEscena::resolverEntradaValida(
    const CargaPendiente& item, ListaDE<GameObject*>* objs) const {
    if (!item.script) return nullptr;
    GameObject* owner = nullptr;
    if (registry_) {
        if (!item.ownerHandle.valido()) return nullptr;
        owner = registry_->resolver(item.ownerHandle);
    } else if (objs && !objs->isEmpty()) {
        Position<GameObject*>* pos = objs->first();
        while (pos) {
            GameObject* candidato = pos->getElement();
            if (candidato &&
                ((item.ownerHandle.valido() &&
                  candidato->getHandle() == item.ownerHandle) ||
                 (!item.ownerHandle.valido() &&
                  candidato == item.ownerFallback))) {
                owner = candidato;
                break;
            }
            pos = (pos != objs->last()) ? objs->next(pos) : nullptr;
        }
    }
    if (!owner) return nullptr;
    return objetoContieneScript(owner, item.script) ? owner : nullptr;
}

bool CompiladorScriptsEscena::avanzarHastaSiguienteValido(
    ListaDE<GameObject*>* objs) {
    while (indiceCarga_ < colaCompilacion_.size()) {
        if (resolverEntradaValida(colaCompilacion_[indiceCarga_], objs)) {
            return true;
        }
        colaCompilacion_[indiceCarga_] = {};
        ++indiceCarga_;
    }
    return false;
}

void CompiladorScriptsEscena::invalidarPorObjeto(ObjetoHandle handle) noexcept {
    if (!handle.valido()) return;
    for (CargaPendiente& item : colaCompilacion_) {
        if (item.ownerHandle == handle) {
            item = {};
        }
    }
}

void CompiladorScriptsEscena::invalidarComponentesMuertos(ObjetoHandle handle) {
    if (!registry_) return;
    for (CargaPendiente& item : colaCompilacion_) {
        if (!item.script) continue;
        if (handle.valido() && item.ownerHandle != handle) continue;
        GameObject* owner = item.ownerHandle.valido()
                                ? registry_->resolver(item.ownerHandle)
                                : nullptr;
        if (!objetoContieneScript(owner, item.script)) {
            item = {};
        }
    }
}

void CompiladorScriptsEscena::descartarColaSinDesreferenciar() noexcept {
    colaCompilacion_.clear();
    indiceCarga_ = 0;
    faseCarga_ = FaseCarga::Mostrar;
    compilacionEnCurso_ = false;
    cargaActual_.clear();
}

void CompiladorScriptsEscena::encolarIniciales(ListaDE<GameObject*>* objs,
                                               bool inmediato) {
    if (!objs || objs->isEmpty()) return;
    // Sesion del memo de huellas durante esta llamada: la consulta de cache y
    // la carga de todas las instancias de un mismo fuente comparten la huella
    // de sus includes. Se cierra al volver, antes del cuadro siguiente.
    const CacheArtefactosCpp::SesionHuellas sesionHuellas;

    std::vector<CargaPendiente> loteInmediato;
    bool hayPendientesCola = false;
    Position<GameObject*>* pos = objs->first();
    while (pos && pos->getElement()) {
        GameObject* objeto = pos->getElement();
        ListaDE<Component*>* componentes = objeto->getComponents();
        if (componentes && !componentes->isEmpty()) {
            Position<Component*>* componente = componentes->first();
            while (componente) {
                if (Script* s =
                        dynamic_cast<Script*>(componente->getElement())) {
                    if (s->necesitaCompilar()) {
                        CargaPendiente item{s, objeto->getHandle(), objeto};
                        if (inmediato || s->listoEnCache()) {
                            s->setAplazarCarga(false);
                            loteInmediato.push_back(item);
                        } else {
                            colaCompilacion_.push_back(item);
                            s->setAplazarCarga(true);
                            hayPendientesCola = true;
                        }
                    }
                }
                componente = componente != componentes->last()
                                 ? componentes->next(componente)
                                 : nullptr;
            }
        }
        pos = (pos != objs->last()) ? objs->next(pos) : nullptr;
    }
    if (loteInmediato.empty() && !hayPendientesCola) {
        compilacionEnCurso_ = false;
        cargaActual_.clear();
        cargaTotal_ = 0;
        cargaHecha_ = 0;
        return;
    }

    resultadosCarga_.clear();
    cargaTotal_ = loteInmediato.size() + colaCompilacion_.size();
    cargaHecha_ = 0;

    // Los scripts precompilados o con artefacto vigente en cache se cargan en
    // un unico lote inmediato en el mismo frame, evitando arranque escalonado.
    for (const CargaPendiente& item : loteInmediato) {
        GameObject* owner = resolverEntradaValida(item, objs);
        if (!owner) continue;
        item.script->setAplazarCarga(false);
        ScriptRuntime::ResultadoCarga r;
        r.nombre = item.script->rutaFuente();
        r.ok = item.script->aplicarCarga(owner);
        if (resolverEntradaValida(item, objs)) {
            r.mensaje = item.script->ultimoError();
        }
        resultadosCarga_.push_back(std::move(r));
        ++cargaHecha_;
    }

    if (colaCompilacion_.empty()) {
        limpiarCola(objs);
        return;
    }
    faseCarga_ = FaseCarga::Mostrar;
    indiceCarga_ = 0;
    if (!avanzarHastaSiguienteValido(objs)) {
        limpiarCola(objs);
        return;
    }
    compilacionEnCurso_ = true;
    cargaActual_ = colaCompilacion_[indiceCarga_].script->rutaFuente();
}

void CompiladorScriptsEscena::procesar(ListaDE<GameObject*>* objs,
                                       bool enSimulacion,
                                       bool esRuntimeExportado) {
    if (!enSimulacion) {
        limpiarCola(objs);
        return;
    }
    // Sesion del memo de huellas solo durante este paso de la cola.
    const CacheArtefactosCpp::SesionHuellas sesionHuellas;

    if (colaCompilacion_.empty()) {
        // En runtime exportado no existe hot-reload ni barra de progreso de
        // compilacion: omitimos el escaneo por frame de todos los componentes.
        if (esRuntimeExportado) return;
        if (!objs || objs->isEmpty()) return;
        bool hay = false;
        Position<GameObject*>* pos = objs->first();
        while (pos && pos->getElement()) {
            GameObject* objeto = pos->getElement();
            ListaDE<Component*>* componentes = objeto->getComponents();
            if (componentes && !componentes->isEmpty()) {
                Position<Component*>* componente = componentes->first();
                while (componente) {
                    if (Script* s =
                            dynamic_cast<Script*>(componente->getElement())) {
                        if (s->necesitaCompilar()) {
                            colaCompilacion_.push_back(
                                {s, objeto->getHandle(), objeto});
                            s->setAplazarCarga(true);
                            hay = true;
                        }
                    }
                    componente = componente != componentes->last()
                                     ? componentes->next(componente)
                                     : nullptr;
                }
            }
            pos = (pos != objs->last()) ? objs->next(pos) : nullptr;
        }
        if (hay) {
            faseCarga_ = FaseCarga::Mostrar;
            indiceCarga_ = 0;
            cargaTotal_ = colaCompilacion_.size();
            cargaHecha_ = 0;
            if (avanzarHastaSiguienteValido(objs)) {
                compilacionEnCurso_ = true;
                cargaActual_ =
                    colaCompilacion_[indiceCarga_].script->rutaFuente();
            } else {
                limpiarCola(objs);
            }
        }
        return;
    }

    if (!avanzarHastaSiguienteValido(objs)) {
        limpiarCola(objs);
        return;
    }

    if (faseCarga_ == FaseCarga::Mostrar) {
        cargaActual_ = colaCompilacion_[indiceCarga_].script->rutaFuente();
        faseCarga_ = FaseCarga::Compilar;
        return;
    }

    {
        const CargaPendiente item = colaCompilacion_[indiceCarga_];
        ++indiceCarga_;
        if (GameObject* owner = resolverEntradaValida(item, objs)) {
            item.script->setAplazarCarga(false);
            ScriptRuntime::ResultadoCarga r;
            r.nombre = item.script->rutaFuente();
            r.ok = item.script->aplicarCarga(owner);
            if (resolverEntradaValida(item, objs)) {
                r.mensaje = item.script->ultimoError();
            }
            resultadosCarga_.push_back(std::move(r));
            ++cargaHecha_;
        }
    }
    if (!avanzarHastaSiguienteValido(objs)) {
        limpiarCola(objs);
    } else {
        faseCarga_ = FaseCarga::Mostrar;
        cargaActual_ = colaCompilacion_[indiceCarga_].script->rutaFuente();
    }
}

void CompiladorScriptsEscena::limpiarCola(ListaDE<GameObject*>* objs) {
    for (std::size_t i = indiceCarga_; i < colaCompilacion_.size(); ++i) {
        const CargaPendiente& item = colaCompilacion_[i];
        if (resolverEntradaValida(item, objs)) {
            item.script->setAplazarCarga(false);
        }
    }
    descartarColaSinDesreferenciar();
}

void CompiladorScriptsEscena::descargarTodos(ListaDE<GameObject*>* objs) {
    limpiarCola(objs);
    MotorInterfazKotlin::limpiarTodas();
    if (!objs || objs->isEmpty()) return;
    Position<GameObject*>* pos = objs->first();
    while (pos && pos->getElement()) {
        ListaDE<Component*>* componentes = pos->getElement()->getComponents();
        if (componentes && !componentes->isEmpty()) {
            Position<Component*>* componente = componentes->first();
            while (componente) {
                if (Script* script =
                        dynamic_cast<Script*>(componente->getElement())) {
                    script->liberarComportamiento();
                }
                componente = componente != componentes->last()
                                 ? componentes->next(componente)
                                 : nullptr;
            }
        }
        pos = (pos != objs->last()) ? objs->next(pos) : nullptr;
    }
}

void CompiladorScriptsEscena::notificarInicioPlay() noexcept {
    overlayProgresoTimer_ = kOverlayProgresoMin;
    overlayResultadoTimer_ = 0.0f;
    overlayProgresoVisible_ = true;
    overlayResultadoVisible_ = false;
    overlayResultadoPendiente_ = true;
}

void CompiladorScriptsEscena::actualizarOverlay(float dt) noexcept {
    if (compilacionEnCurso_ && !overlayEnCursoPrev_) {
        overlayResultadoPendiente_ = true;
    }
    overlayEnCursoPrev_ = compilacionEnCurso_;

    if (compilacionEnCurso_) {
        overlayProgresoTimer_ = kOverlayProgresoMin;
        overlayResultadoTimer_ = 0.0f;
        overlayProgresoVisible_ = true;
        overlayResultadoVisible_ = false;
    } else if (overlayProgresoTimer_ > 0.0f) {
        overlayProgresoTimer_ -= dt;
        if (overlayProgresoTimer_ <= 0.0f) {
            overlayProgresoVisible_ = false;
            if (overlayResultadoPendiente_) {
                overlayResultadoTimer_ = kOverlayResultadoSeg;
                overlayResultadoVisible_ = true;
                overlayResultadoPendiente_ = false;
            }
        }
    } else if (overlayResultadoTimer_ > 0.0f) {
        overlayResultadoTimer_ -= dt;
        if (overlayResultadoTimer_ <= 0.0f) overlayResultadoVisible_ = false;
    }
}
