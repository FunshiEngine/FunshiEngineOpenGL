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
#ifndef GESTOR_CAMARAS_ESCENA_H
#define GESTOR_CAMARAS_ESCENA_H

#include <memory>

#include "../../Configuracion/CamaraEdicion.h"
#include "../../Configuracion/DimensionProyecto.h"
#include "../../Objetos/ObjetoHandle.h"

class CameraComponent;
class EditorController;
class GameObject;
class SceneRegistry;

// Gestiona la camara activa del juego, la camara libre del viewport del editor,
// su persistencia de estado, la siembra inicial segun dimension 2D/3D y las
// sensibilidades de navegacion.
class GestorCamarasEscena {
private:
    SceneRegistry* sceneRegistry_ = nullptr;
    EditorController* editorController_ = nullptr;
    CameraComponent* activeCamera_ = nullptr;
    GameObject* activeCameraObject_ = nullptr;
    std::unique_ptr<GameObject> camaraEdicionObjeto_;
    // Camara pedida como activa. Se guarda con su handle porque la pedida
    // dura entre cuadros: solo sigue vigente mientras el registro resuelve
    // ese handle a la misma direccion.
    GameObject* requestedActiveCamera_ = nullptr;
    ObjetoHandle requestedActiveCameraHandle_{};
    int contadorCamaras_ = 0;
    float sensibilidadCamara_ = 0.15f;
    float sensibilidadMovimientoCamara_ = 1.0f;

    void asegurarCamaraEdicion(DimensionProyecto dimension);
    void fijarCamaraSolicitada(GameObject* object) noexcept;
    bool camaraSolicitadaVigente() const noexcept;

public:
    GestorCamarasEscena(SceneRegistry* registry, EditorController* editor);
    ~GestorCamarasEscena();

    CameraComponent* getActiveCamera(DimensionProyecto dimension);
    GameObject* getActiveCameraObject() const noexcept {
        return activeCameraObject_;
    }
    GameObject* getRequestedActiveCamera() const noexcept {
        return requestedActiveCamera_;
    }
    void limpiarSiEsSolicitada(const GameObject* objeto) noexcept {
        if (requestedActiveCamera_ == objeto) {
            requestedActiveCamera_ = nullptr;
            requestedActiveCameraHandle_ = ObjetoHandle{};
        }
    }
    void reiniciarContadorCamaras() noexcept { contadorCamaras_ = 0; }

    CameraComponent* getEditorCamera(DimensionProyecto dimension);
    GameObject* getEditorCameraObject(DimensionProyecto dimension);

    CameraComponent* getViewportCamera(bool usarCamaraJuego,
                                       DimensionProyecto dimension);
    GameObject* getViewportCameraObject(bool usarCamaraJuego,
                                        DimensionProyecto dimension);

    CamaraEdicion obtenerEstadoCamaraEdicion() const;
    void aplicarEstadoCamaraEdicion(const CamaraEdicion& estado,
                                    DimensionProyecto dimension);
    void ajustarDimension(DimensionProyecto dimension) noexcept;

    void setActiveCamera(GameObject* object);
    int getActiveCameraId() const noexcept;
    void setActiveCameraById(int id);
    void limpiarCacheCamaraActiva() noexcept;

    GameObject* agregarCamaraEnVistaActiva(bool usarCamaraJuego,
                                           DimensionProyecto dimension);

    float getSensibilidadCamara() const noexcept { return sensibilidadCamara_; }
    void setSensibilidadCamara(float valor) noexcept {
        if (valor > 0.0f) sensibilidadCamara_ = valor;
    }
    float getSensibilidadMovimientoCamara() const noexcept {
        return sensibilidadMovimientoCamara_;
    }
    void setSensibilidadMovimientoCamara(float valor) noexcept {
        if (valor > 0.0f) sensibilidadMovimientoCamara_ = valor;
    }
};

#endif // GESTOR_CAMARAS_ESCENA_H
