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

#include "../../Objetos/Componentes/Scripting/Script.h"
#include "../../Objetos/GameObject.h"
#include "../../UI/KotlinUI/MotorInterfazKotlin.h"

void CompiladorScriptsEscena::encolarIniciales(ListaDE<GameObject*>* objs,
                                               bool inmediato) {
    if (!objs || objs->isEmpty()) return;

    bool hayPendientes = false;
    Position<GameObject*>* pos = objs->first();
    while (pos && pos->getElement()) {
        ListaDE<Component*>* componentes = pos->getElement()->getComponents();
        if (componentes && !componentes->isEmpty()) {
            Position<Component*>* componente = componentes->first();
            while (componente) {
                if (Script* s =
                        dynamic_cast<Script*>(componente->getElement())) {
                    if (s->necesitaCompilar()) {
                        colaCompilacion_.push_back({s, pos->getElement()});
                        if (!inmediato) s->setAplazarCarga(true);
                        hayPendientes = true;
                    }
                }
                componente = componente != componentes->last()
                                 ? componentes->next(componente)
                                 : nullptr;
            }
        }
        pos = (pos != objs->last()) ? objs->next(pos) : nullptr;
    }
    if (!hayPendientes) {
        compilacionEnCurso_ = false;
        cargaActual_.clear();
        cargaTotal_ = 0;
        cargaHecha_ = 0;
        return;
    }

    resultadosCarga_.clear();
    if (inmediato) {
        // En runtime exportado (scripts precompilados) se cargan todos los
        // scripts en un unico lote en el Frame 1 antes del primer paso fisico.
        cargaTotal_ = colaCompilacion_.size();
        cargaHecha_ = 0;
        for (const CargaPendiente& item : colaCompilacion_) {
            item.script->setAplazarCarga(false);
            ScriptRuntime::ResultadoCarga r;
            r.nombre = item.script->rutaFuente();
            r.ok = item.script->aplicarCarga(item.owner);
            r.mensaje = item.script->ultimoError();
            resultadosCarga_.push_back(std::move(r));
            ++cargaHecha_;
        }
        limpiarCola();
        return;
    }
    faseCarga_ = FaseCarga::Mostrar;
    indiceCarga_ = 0;
    cargaTotal_ = colaCompilacion_.size();
    cargaHecha_ = 0;
    compilacionEnCurso_ = true;
    cargaActual_ = colaCompilacion_[0].script->rutaFuente();
}

void CompiladorScriptsEscena::procesar(ListaDE<GameObject*>* objs,
                                       bool enSimulacion,
                                       bool esRuntimeExportado) {
    if (!enSimulacion) {
        limpiarCola();
        return;
    }

    if (colaCompilacion_.empty()) {
        // En runtime exportado no existe hot-reload ni barra de progreso de
        // compilacion: omitimos el escaneo por frame de todos los componentes.
        if (esRuntimeExportado) return;
        if (!objs || objs->isEmpty()) return;
        bool hay = false;
        Position<GameObject*>* pos = objs->first();
        while (pos && pos->getElement()) {
            ListaDE<Component*>* componentes =
                pos->getElement()->getComponents();
            if (componentes && !componentes->isEmpty()) {
                Position<Component*>* componente = componentes->first();
                while (componente) {
                    if (Script* s =
                            dynamic_cast<Script*>(componente->getElement())) {
                        if (s->necesitaCompilar()) {
                            colaCompilacion_.push_back({s, pos->getElement()});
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
            compilacionEnCurso_ = true;
            cargaActual_ = colaCompilacion_[0].script->rutaFuente();
        }
        return;
    }

    if (faseCarga_ == FaseCarga::Mostrar) {
        cargaActual_ = colaCompilacion_[indiceCarga_].script->rutaFuente();
        faseCarga_ = FaseCarga::Compilar;
        return;
    }

    {
        const CargaPendiente& item = colaCompilacion_[indiceCarga_];
        item.script->setAplazarCarga(false);
        ScriptRuntime::ResultadoCarga r;
        r.nombre = item.script->rutaFuente();
        r.ok = item.script->aplicarCarga(item.owner);
        r.mensaje = item.script->ultimoError();
        resultadosCarga_.push_back(std::move(r));
        ++cargaHecha_;
        ++indiceCarga_;
    }
    if (indiceCarga_ >= colaCompilacion_.size()) {
        limpiarCola();
        compilacionEnCurso_ = false;
        cargaActual_.clear();
    } else {
        faseCarga_ = FaseCarga::Mostrar;
        cargaActual_ = colaCompilacion_[indiceCarga_].script->rutaFuente();
    }
}

void CompiladorScriptsEscena::limpiarCola() {
    for (const CargaPendiente& item : colaCompilacion_) {
        if (item.script) item.script->setAplazarCarga(false);
    }
    colaCompilacion_.clear();
    indiceCarga_ = 0;
    faseCarga_ = FaseCarga::Mostrar;
    compilacionEnCurso_ = false;
    cargaActual_.clear();
}

void CompiladorScriptsEscena::descargarTodos(ListaDE<GameObject*>* objs) {
    limpiarCola();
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
