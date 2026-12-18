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
#ifndef RASTREADOR_CAMBIOS_ESCENA_H
#define RASTREADOR_CAMBIOS_ESCENA_H

#include <cstddef>
#include <functional>
#include <memory>
#include <string>

#include "../../Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h"

class EventBus;
class GameObject;
class SceneRegistry;
class VigilanteEscenaExterna;

// Subsistema editor-only: gestiona la vigilancia externa en disco de la escena,
// la suscripcion al EventBus para dirty tracking y el guard RAII de carga.
// No se instancia en juegos exportados (managerGUI == nullptr).
class RastreadorCambiosEscena {
private:
    EventBus* events_ = nullptr;
    std::size_t tokenEventosDirty_ = 0;
    std::unique_ptr<VigilanteEscenaExterna> vigilante_;
    bool cargandoEscena_ = false;
    bool recargaExternaPendiente_ = false;
    bool cambiosAntesDeSimulacion_ = false;
    bool edicionEnDepuracion_ = false;
    std::size_t ultimoTamUndo_ = 0;

public:
    class GuardCarga {
        bool* bandera_ = nullptr;
        bool previo_ = false;
    public:
        explicit GuardCarga(bool* b) noexcept : bandera_(b) {
            if (bandera_) {
                previo_ = *bandera_;
                *bandera_ = true;
            }
        }
        ~GuardCarga() {
            if (bandera_) *bandera_ = previo_;
        }
        GuardCarga(const GuardCarga&) = delete;
        GuardCarga& operator=(const GuardCarga&) = delete;
        GuardCarga(GuardCarga&& otro) noexcept
            : bandera_(otro.bandera_), previo_(otro.previo_) {
            otro.bandera_ = nullptr;
        }
        GuardCarga& operator=(GuardCarga&&) = delete;
    };

    static GuardCarga guardCargaDe(RastreadorCambiosEscena* rastreador) noexcept {
        return GuardCarga(rastreador ? &rastreador->cargandoEscena_ : nullptr);
    }

    RastreadorCambiosEscena(EventBus& events,
                            std::function<bool()> enSimulacion,
                            std::function<bool()> enModoJuego);
    ~RastreadorCambiosEscena();

    GuardCarga guardCarga() noexcept { return GuardCarga(&cargandoEscena_); }
    VigilanteEscenaExterna* vigilante() noexcept { return vigilante_.get(); }
    const VigilanteEscenaExterna* vigilante() const noexcept {
        return vigilante_.get();
    }

    // Evalua el estado dirty (gizmo, historial undo y banderas de objetos) y
    // consulta el vigilante en disco. Devuelve true si corresponde recargar la
    // escena desde disco de inmediato en este frame.
    bool actualizarFrame(float dt, bool enSimulacion, bool gizmoEnUso,
                         std::size_t tamUndo, SceneRegistry* registry,
                         ListaDE<GameObject*>* objetos);

    void configurarDisco(const std::string& directorioMemory,
                         const std::string& rutaEscenaTxt,
                         const std::string& directorioEscena);
    void registrarGuardado(std::size_t tamUndo);
    void registrarCarga(std::size_t tamUndo);
    void registrarRecarga();

    bool tieneCambiosSinGuardar() const noexcept;
    void fijarCambiosSinGuardar(bool dirty) noexcept;
    void limpiarBanderaDirty() noexcept;

    bool recargaExternaPendiente() const noexcept {
        return recargaExternaPendiente_;
    }
    void setRecargaExternaPendiente(bool v) noexcept {
        recargaExternaPendiente_ = v;
    }
    bool cambiosAntesDeSimulacion() const noexcept {
        return cambiosAntesDeSimulacion_;
    }
    void setCambiosAntesDeSimulacion(bool v) noexcept {
        cambiosAntesDeSimulacion_ = v;
    }
    bool edicionEnDepuracion() const noexcept { return edicionEnDepuracion_; }
    void setEdicionEnDepuracion(bool v) noexcept { edicionEnDepuracion_ = v; }
    std::size_t ultimoTamUndo() const noexcept { return ultimoTamUndo_; }
    void setUltimoTamUndo(std::size_t v) noexcept { ultimoTamUndo_ = v; }
};

#endif // RASTREADOR_CAMBIOS_ESCENA_H
