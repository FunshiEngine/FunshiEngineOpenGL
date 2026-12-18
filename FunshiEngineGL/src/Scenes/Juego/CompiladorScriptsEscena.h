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
#ifndef COMPILADOR_SCRIPTS_ESCENA_H
#define COMPILADOR_SCRIPTS_ESCENA_H

#include <cstddef>
#include <string>
#include <vector>

#include "../../Behaviour/ScriptRuntime.h"
#include "../../Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h"
#include "../../Objetos/ObjetoHandle.h"

class EventBus;
class GameObject;
class SceneRegistry;
class Script;

// Cola de compilacion de scripts en dos fases (Mostrar -> Compilar) y
// temporizadores del overlay de progreso/resultado en la barra de estado.
class CompiladorScriptsEscena {
private:
    struct CargaPendiente {
        Script* script = nullptr;
        ObjetoHandle ownerHandle{};
        GameObject* ownerFallback = nullptr;
    };
    enum class FaseCarga { Mostrar, Compilar };

    SceneRegistry* registry_ = nullptr;
    EventBus* events_ = nullptr;
    std::size_t tokenEventos_ = 0;

    std::vector<CargaPendiente> colaCompilacion_;
    FaseCarga faseCarga_ = FaseCarga::Mostrar;
    std::size_t indiceCarga_ = 0;
    std::string cargaActual_;
    std::size_t cargaTotal_ = 0;
    std::size_t cargaHecha_ = 0;
    std::vector<ScriptRuntime::ResultadoCarga> resultadosCarga_;
    bool compilacionEnCurso_ = false;

    float overlayProgresoTimer_ = 0.0f;
    float overlayResultadoTimer_ = 0.0f;
    bool overlayProgresoVisible_ = false;
    bool overlayResultadoVisible_ = false;
    bool overlayResultadoPendiente_ = false;
    bool overlayEnCursoPrev_ = false;

    GameObject* resolverEntradaValida(const CargaPendiente& item,
                                      ListaDE<GameObject*>* objs) const;
    bool avanzarHastaSiguienteValido(ListaDE<GameObject*>* objs);
    void invalidarPorObjeto(ObjetoHandle handle) noexcept;
    void invalidarComponentesMuertos(ObjetoHandle handle);
    void descartarColaSinDesreferenciar() noexcept;

public:
    static constexpr float kOverlayProgresoMin = 0.7f;
    static constexpr float kOverlayResultadoSeg = 2.2f;

    CompiladorScriptsEscena() = default;
    ~CompiladorScriptsEscena();
    CompiladorScriptsEscena(const CompiladorScriptsEscena&) = delete;
    CompiladorScriptsEscena& operator=(const CompiladorScriptsEscena&) = delete;

    void vincularEscena(SceneRegistry* registry, EventBus* events);
    void desvincularEscena();

    void encolarIniciales(ListaDE<GameObject*>* objs, bool inmediato = false);
    void procesar(ListaDE<GameObject*>* objs, bool enSimulacion,
                  bool esRuntimeExportado = false);
    void limpiarCola(ListaDE<GameObject*>* objs = nullptr);
    void descargarTodos(ListaDE<GameObject*>* objs);

    void notificarInicioPlay() noexcept;
    void actualizarOverlay(float dt) noexcept;

    bool enCurso() const noexcept { return compilacionEnCurso_; }
    bool colaVacia() const noexcept { return colaCompilacion_.empty(); }
    const std::string& cargaActual() const noexcept { return cargaActual_; }
    std::size_t cargaHecha() const noexcept { return cargaHecha_; }
    std::size_t cargaTotal() const noexcept { return cargaTotal_; }
    const std::vector<ScriptRuntime::ResultadoCarga>& resultados() const noexcept {
        return resultadosCarga_;
    }
    bool overlayProgresoVisible() const noexcept { return overlayProgresoVisible_; }
    bool overlayResultadoVisible() const noexcept {
        return overlayResultadoVisible_;
    }
};

#endif // COMPILADOR_SCRIPTS_ESCENA_H
