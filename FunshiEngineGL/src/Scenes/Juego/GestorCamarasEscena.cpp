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
#include "GestorCamarasEscena.h"

#include <cstdio>
#include <string>

#include "../../Objetos/Componentes/Escena/CameraComponent.h"
#include "../../Objetos/Componentes/Escena/Transform.h"
#include "../../Objetos/GameObject.h"
#include "../../Objetos/SimpleObject.h"
#include "../Editor/EditorController.h"
#include "../Registro/SiembraEscena.h"
#include "../Registro/SceneRegistry.h"

GestorCamarasEscena::GestorCamarasEscena(SceneRegistry* registry,
                                         EditorController* editor)
    : sceneRegistry_(registry), editorController_(editor) {}

GestorCamarasEscena::~GestorCamarasEscena() = default;

void GestorCamarasEscena::fijarCamaraSolicitada(GameObject* object) noexcept {
    requestedActiveCamera_ = object;
    requestedActiveCameraHandle_ = object ? object->getHandle() : ObjetoHandle{};
}

bool GestorCamarasEscena::camaraSolicitadaVigente() const noexcept {
    return requestedActiveCamera_ && sceneRegistry_ &&
           sceneRegistry_->resolver(requestedActiveCameraHandle_) ==
               requestedActiveCamera_;
}

void GestorCamarasEscena::limpiarCacheCamaraActiva() noexcept {
    activeCamera_ = nullptr;
    activeCameraObject_ = nullptr;
    fijarCamaraSolicitada(nullptr);
}

CameraComponent* GestorCamarasEscena::getActiveCamera(
    DimensionProyecto dimension) {
    if (!sceneRegistry_) {
        activeCamera_ = nullptr;
        activeCameraObject_ = nullptr;
        return nullptr;
    }
    sceneRegistry_->refreshGameObjectView();
    auto* gameObjects = sceneRegistry_->getGameObjects();

    if (requestedActiveCamera_) {
        if (camaraSolicitadaVigente() &&
            requestedActiveCamera_->getComponent<CameraComponent>()) {
            CameraComponent* camara =
                requestedActiveCamera_->getComponent<CameraComponent>();
            camara->setUp(requestedActiveCamera_);
            activeCamera_ = camara;
            activeCameraObject_ = requestedActiveCamera_;
            return camara;
        }
        fijarCamaraSolicitada(nullptr);
    }

    if (gameObjects && !gameObjects->isEmpty()) {
        Position<GameObject*>* pos = gameObjects->first();
        while (pos && pos->getElement()) {
            GameObject* objeto = pos->getElement();
            if (CameraComponent* camara =
                    objeto->getComponent<CameraComponent>()) {
                camara->setUp(objeto);
                activeCamera_ = camara;
                activeCameraObject_ = objeto;
                return camara;
            }
            pos = (pos != gameObjects->last()) ? gameObjects->next(pos)
                                               : nullptr;
        }
    }

    if (editorController_) {
        GameObject* creada = editorController_->createGameObject(
            std::make_unique<SimpleObject>(), nullptr);
        if (creada) {
            std::snprintf(creada->inputName, sizeof(creada->inputName),
                          "CamaraPrincipal");
            Transform* transform = creada->getComponent<Transform>();
            if (!transform) {
                creada->addComponent(std::make_unique<Transform>());
                transform = creada->getComponent<Transform>();
            }
            if (transform) {
                const SiembraEscena::PosicionInicial pos =
                    SiembraEscena::posicionCamaraInicial(dimension);
                transform->setTranslatef(pos.x, pos.y, pos.z);
            }
            creada->addComponent(std::make_unique<CameraComponent>());
            if (dimension == DimensionProyecto::DosD) {
                if (CameraComponent* camaraNueva =
                        creada->getComponent<CameraComponent>()) {
                    camaraNueva->setProjection(
                        CameraComponent::Projection::Orthographic);
                }
            }
            return getActiveCamera(dimension);
        }
    }

    activeCamera_ = nullptr;
    activeCameraObject_ = nullptr;
    return nullptr;
}

void GestorCamarasEscena::asegurarCamaraEdicion(DimensionProyecto dimension) {
    if (camaraEdicionObjeto_) return;
    auto objeto = std::make_unique<SimpleObject>();
    std::snprintf(objeto->inputName, sizeof(objeto->inputName),
                  "CamaraEdicion");
    Transform* transform = objeto->getComponent<Transform>();
    if (!transform) {
        objeto->addComponent(std::make_unique<Transform>());
        transform = objeto->getComponent<Transform>();
    }
    if (transform) {
        const SiembraEscena::PosicionInicial pos =
            SiembraEscena::posicionCamaraInicial(dimension);
        transform->setTranslatef(pos.x, pos.y, pos.z);
    }
    auto camara = std::make_unique<CameraComponent>();
    if (dimension == DimensionProyecto::DosD) {
        camara->setProjection(CameraComponent::Projection::Orthographic);
    }
    objeto->addComponent(std::move(camara));
    if (CameraComponent* comp = objeto->getComponent<CameraComponent>()) {
        comp->onLoaded(*objeto);
    }
    camaraEdicionObjeto_ = std::move(objeto);
}

CameraComponent* GestorCamarasEscena::getEditorCamera(
    DimensionProyecto dimension) {
    asegurarCamaraEdicion(dimension);
    CameraComponent* cam =
        camaraEdicionObjeto_
            ? camaraEdicionObjeto_->getComponent<CameraComponent>()
            : nullptr;
    if (cam) cam->setUp(camaraEdicionObjeto_.get());
    return cam;
}

GameObject* GestorCamarasEscena::getEditorCameraObject(
    DimensionProyecto dimension) {
    asegurarCamaraEdicion(dimension);
    return camaraEdicionObjeto_.get();
}

CameraComponent* GestorCamarasEscena::getViewportCamera(
    bool usarCamaraJuego, DimensionProyecto dimension) {
    if (usarCamaraJuego) return getActiveCamera(dimension);
    return getEditorCamera(dimension);
}

GameObject* GestorCamarasEscena::getViewportCameraObject(
    bool usarCamaraJuego, DimensionProyecto dimension) {
    if (usarCamaraJuego) {
        getActiveCamera(dimension);
        return activeCameraObject_;
    }
    return getEditorCameraObject(dimension);
}

CamaraEdicion GestorCamarasEscena::obtenerEstadoCamaraEdicion() const {
    CamaraEdicion estado;
    if (!camaraEdicionObjeto_) return estado;
    Transform* transform = camaraEdicionObjeto_->getComponent<Transform>();
    const CameraComponent* camara =
        camaraEdicionObjeto_->getComponent<CameraComponent>();
    if (!transform || !camara) return estado;
    const float* pos = transform->getTranslatef();
    const float* rot = transform->getRotatef();
    estado.posicion[0] = pos[0];
    estado.posicion[1] = pos[1];
    estado.posicion[2] = pos[2];
    estado.rotacion[0] = rot[0];
    estado.rotacion[1] = rot[1];
    estado.rotacion[2] = rot[2];
    estado.rotacion[3] = rot[3];
    estado.fov = camara->getFov();
    estado.orthoSize = camara->getOrthoSize();
    estado.proyeccion =
        camara->getProjection() == CameraComponent::Projection::Orthographic ? 1
                                                                             : 0;
    estado.configurada = true;
    return estado;
}

void GestorCamarasEscena::aplicarEstadoCamaraEdicion(
    const CamaraEdicion& estado, DimensionProyecto dimension) {
    asegurarCamaraEdicion(dimension);
    if (!camaraEdicionObjeto_) return;
    Transform* transform = camaraEdicionObjeto_->getComponent<Transform>();
    CameraComponent* camara =
        camaraEdicionObjeto_->getComponent<CameraComponent>();
    if (!transform || !camara) return;
    if (estado.configurada) {
        const float posX = estado.posicion[0];
        const float posY = estado.posicion[1];
        float posZ = estado.posicion[2];
        if (dimension == DimensionProyecto::DosD) {
            if (posZ <= 1.0f) {
                posZ =
                    SiembraEscena::posicionCamaraInicial(DimensionProyecto::DosD)
                        .z;
            }
            transform->setTranslatef(posX, posY, posZ);
            transform->setRotatef(0.0f, 0.0f, 1.0f, 0.0f);
            camara->setFov(estado.fov);
            camara->setOrthoSize(estado.orthoSize > 0.05f ? estado.orthoSize
                                                          : 5.0f);
            camara->setProjection(CameraComponent::Projection::Orthographic);
        } else {
            transform->setTranslatef(posX, posY, posZ);
            transform->setRotatef(estado.rotacion[0], estado.rotacion[1],
                                  estado.rotacion[2], estado.rotacion[3]);
            camara->setFov(estado.fov);
            camara->setOrthoSize(estado.orthoSize);
            camara->setProjection(
                estado.proyeccion == 1
                    ? CameraComponent::Projection::Orthographic
                    : CameraComponent::Projection::Perspective);
        }
    } else {
        const SiembraEscena::PosicionInicial pos =
            SiembraEscena::posicionCamaraInicial(dimension);
        transform->setTranslatef(pos.x, pos.y, pos.z);
        transform->setRotatef(0.0f, 0.0f, 1.0f, 0.0f);
        camara->setFov(45.0f);
        camara->setOrthoSize(5.0f);
        camara->setProjection(dimension == DimensionProyecto::DosD
                                  ? CameraComponent::Projection::Orthographic
                                  : CameraComponent::Projection::Perspective);
    }
    camara->onLoaded(*camaraEdicionObjeto_);
}

void GestorCamarasEscena::ajustarDimension(
    DimensionProyecto dimension) noexcept {
    if (!camaraEdicionObjeto_ || dimension != DimensionProyecto::DosD) return;
    if (Transform* t = camaraEdicionObjeto_->getComponent<Transform>()) {
        const float* p = t->getTranslatef();
        const float z =
            p[2] <= 1.0f
                ? SiembraEscena::posicionCamaraInicial(DimensionProyecto::DosD).z
                : p[2];
        t->setTranslatef(p[0], p[1], z);
        t->setRotatef(0.0f, 0.0f, 1.0f, 0.0f);
    }
    if (CameraComponent* cam =
            camaraEdicionObjeto_->getComponent<CameraComponent>()) {
        cam->setProjection(CameraComponent::Projection::Orthographic);
        cam->onLoaded(*camaraEdicionObjeto_);
    }
}

void GestorCamarasEscena::setActiveCamera(GameObject* object) {
    if (!object || !sceneRegistry_ || !sceneRegistry_->contains(object) ||
        !object->getComponent<CameraComponent>()) {
        fijarCamaraSolicitada(nullptr);
        return;
    }
    fijarCamaraSolicitada(object);
}

int GestorCamarasEscena::getActiveCameraId() const noexcept {
    if (!camaraSolicitadaVigente()) return -1;
    return requestedActiveCamera_->getId();
}

void GestorCamarasEscena::setActiveCameraById(int id) {
    if (id < 0 || !sceneRegistry_) {
        fijarCamaraSolicitada(nullptr);
        return;
    }
    sceneRegistry_->refreshGameObjectView();
    auto* gameObjects = sceneRegistry_->getGameObjects();
    if (!gameObjects || gameObjects->isEmpty()) return;

    Position<GameObject*>* pos = gameObjects->first();
    while (pos && pos->getElement()) {
        GameObject* objeto = pos->getElement();
        if (objeto->getId() == id && objeto->getComponent<CameraComponent>()) {
            setActiveCamera(objeto);
            return;
        }
        pos = (pos != gameObjects->last()) ? gameObjects->next(pos) : nullptr;
    }
    fijarCamaraSolicitada(nullptr);
}

GameObject* GestorCamarasEscena::agregarCamaraEnVistaActiva(
    bool usarCamaraJuego, DimensionProyecto dimension) {
    if (!editorController_ || !sceneRegistry_) return nullptr;

    GameObject* origenVista = getViewportCameraObject(usarCamaraJuego, dimension);
    Transform* transformOrigen =
        origenVista ? origenVista->getGlobalTransform() : nullptr;

    GameObject* creada = editorController_->createGameObject(
        std::make_unique<SimpleObject>(), nullptr);
    if (!creada) return nullptr;

    Transform* transform = creada->getComponent<Transform>();
    if (!transform) {
        creada->addComponent(std::make_unique<Transform>());
        transform = creada->getComponent<Transform>();
    }
    if (transform) {
        if (transformOrigen) {
            transform->setTranslatef(transformOrigen->getTranslatef()[0],
                                     transformOrigen->getTranslatef()[1],
                                     transformOrigen->getTranslatef()[2]);
            const float* rot = transformOrigen->getRotatef();
            transform->setRotatef(rot[0], rot[1], rot[2], rot[3]);
        } else {
            transform->setTranslatef(0.f, 0.f, 0.f);
        }
    }

    int sufijo = ++contadorCamaras_;
    std::string nombre;
    for (;;) {
        nombre = "Camara " + std::to_string(sufijo);
        bool usado = false;
        sceneRegistry_->refreshGameObjectView();
        auto* lista = sceneRegistry_->getGameObjects();
        if (lista && !lista->isEmpty()) {
            Position<GameObject*>* pos = lista->first();
            while (pos && pos->getElement()) {
                if (std::string(pos->getElement()->inputName) == nombre) {
                    usado = true;
                    break;
                }
                pos = (pos != lista->last()) ? lista->next(pos) : nullptr;
            }
        }
        if (!usado) break;
        ++sufijo;
    }
    contadorCamaras_ = sufijo;
    std::snprintf(creada->inputName, sizeof(creada->inputName), "%s",
                  nombre.c_str());

    auto componente = std::make_unique<CameraComponent>();
    componente->setPintar(true);
    creada->addComponent(std::move(componente));

    setActiveCamera(creada);
    editorController_->selectObject(creada);
    return creada;
}
