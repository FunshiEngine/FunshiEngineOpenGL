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
#include "GameSceneDetalle.h"

CameraComponent* GameScene::getActiveCamera() {
    auto* gameObjects = getGameObjectsScene();

    // Camara elegida con "Usar": se valida que siga viva en la escena y que
    // conserve su CameraComponent (si fue eliminada se vuelve al scan normal).
    if (requestedActiveCamera) {
        if (sceneRegistry->contains(requestedActiveCamera) &&
            requestedActiveCamera->getComponent<CameraComponent>()) {
            CameraComponent* camara =
                requestedActiveCamera->getComponent<CameraComponent>();
            camara->setUp(requestedActiveCamera);
            activeCamera = camara;
            activeCameraObject = requestedActiveCamera;
            return camara;
        }
        requestedActiveCamera = nullptr;
    }

    if (gameObjects && !gameObjects->isEmpty()) {
        Position<GameObject*>* pos = gameObjects->first();
        while (pos && pos->getElement()) {
            GameObject* objeto = pos->getElement();
            if (CameraComponent* camara =
                    objeto->getComponent<CameraComponent>()) {
                camara->setUp(objeto);
                activeCamera = camara;
                activeCameraObject = objeto;
                return camara;
            }
            pos = (pos != gameObjects->last()) ? gameObjects->next(pos)
                                               : nullptr;
        }
    }

    // Si la escena no tiene camara, se siembra "CamaraPrincipal": un objeto
    // vacio con Transform + CameraComponent, encarando la grilla. La camara
    // nueva nace sin rotacion y mira en -Z (convencion del CameraComponent),
    // asi que se coloca en +Z mirando hacia el origen: la posicion vieja
    // (1, 1, -50) quedaba DE ESPALDAS a la grilla (que vive en el origen y
    // con tam 70 se extiende varios metros a la redonda) y al entrar al
    // editor parecia que la grilla "no se imprimia". Como en modo editor el
    // mouse no rota la camara (main.onMouse solo mira con !isEditorActivo),
    // esa orientacion inicial es la que ve el usuario hasta salir al menu.
    if (editorController) {
        GameObject* creada = editorController->createGameObject(
            std::make_unique<SimpleObject>(), nullptr);
        if (creada) {
            std::snprintf(creada->inputName, sizeof(creada->inputName),
                          "CamaraPrincipal");
            // Entity ya nace con su Transform: se reutiliza en vez de agregar
            // un segundo (bug de la camara con dos Transforms).
            Transform* transform = creada->getComponent<Transform>();
            if (!transform) {
                creada->addComponent(std::make_unique<Transform>());
                transform = creada->getComponent<Transform>();
            }
            if (transform) {
                const SiembraEscena::PosicionInicial pos =
                    SiembraEscena::posicionCamaraInicial(dimensionProyecto);
                transform->setTranslatef(pos.x, pos.y, pos.z);
            }
            creada->addComponent(std::make_unique<CameraComponent>());
            // En un proyecto 2D la camara sembrada mira el plano XY de frente:
            // nace ortografica (vista de plano), no en perspectiva.
            if (dimensionProyecto == DimensionProyecto::DosD) {
                if (CameraComponent* camaraNueva =
                        creada->getComponent<CameraComponent>()) {
                    camaraNueva->setProjection(
                        CameraComponent::Projection::Orthographic);
                }
            }
            return getActiveCamera();
        }
    }

    activeCamera = nullptr;
    activeCameraObject = nullptr;
    return nullptr;
}

void GameScene::asegurarCamaraEdicion() {
    if (camaraEdicionObjeto_) return;
    auto objeto = std::make_unique<SimpleObject>();
    std::snprintf(objeto->inputName, sizeof(objeto->inputName), "CamaraEdicion");
    Transform* transform = objeto->getComponent<Transform>();
    if (!transform) {
        objeto->addComponent(std::make_unique<Transform>());
        transform = objeto->getComponent<Transform>();
    }
    if (transform) {
        const SiembraEscena::PosicionInicial pos =
            SiembraEscena::posicionCamaraInicial(dimensionProyecto);
        transform->setTranslatef(pos.x, pos.y, pos.z);
    }
    auto camara = std::make_unique<CameraComponent>();
    if (dimensionProyecto == DimensionProyecto::DosD) {
        camara->setProjection(CameraComponent::Projection::Orthographic);
    }
    objeto->addComponent(std::move(camara));
    if (CameraComponent* comp = objeto->getComponent<CameraComponent>()) {
        comp->onLoaded(*objeto);
    }
    camaraEdicionObjeto_ = std::move(objeto);
}

CameraComponent* GameScene::getEditorCamera() {
    asegurarCamaraEdicion();
    CameraComponent* cam =
        camaraEdicionObjeto_ ? camaraEdicionObjeto_->getComponent<CameraComponent>() : nullptr;
    if (cam) cam->setUp(camaraEdicionObjeto_.get());
    return cam;
}

GameObject* GameScene::getEditorCameraObject() {
    asegurarCamaraEdicion();
    return camaraEdicionObjeto_.get();
}

CameraComponent* GameScene::getViewportCamera() {
    if (modoJuego || !managerGUI) return getActiveCamera();
    return getEditorCamera();
}

GameObject* GameScene::getViewportCameraObject() {
    if (modoJuego || !managerGUI) {
        getActiveCamera();
        return activeCameraObject;
    }
    return getEditorCameraObject();
}

CamaraEdicion GameScene::obtenerEstadoCamaraEdicion() const {
    CamaraEdicion estado;
    if (!camaraEdicionObjeto_) return estado;
    Transform* transform = camaraEdicionObjeto_->getComponent<Transform>();
    const CameraComponent* camara = camaraEdicionObjeto_->getComponent<CameraComponent>();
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
        camara->getProjection() == CameraComponent::Projection::Orthographic ? 1 : 0;
    estado.configurada = true;
    return estado;
}

void GameScene::aplicarEstadoCamaraEdicion(const CamaraEdicion& estado) {
    asegurarCamaraEdicion();
    if (!camaraEdicionObjeto_) return;
    Transform* transform = camaraEdicionObjeto_->getComponent<Transform>();
    CameraComponent* camara = camaraEdicionObjeto_->getComponent<CameraComponent>();
    if (!transform || !camara) return;
    if (estado.configurada) {
        float posX = estado.posicion[0];
        float posY = estado.posicion[1];
        float posZ = estado.posicion[2];
        if (dimensionProyecto == DimensionProyecto::DosD) {
            // En proyectos 2D la camara de edicion mira siempre el plano XY de
            // frente en proyeccion ortografica: sanea estados heredados de 3D o
            // desplazados detras del plano z=0.
            if (posZ <= 1.0f) {
                posZ = SiembraEscena::posicionCamaraInicial(DimensionProyecto::DosD).z;
            }
            transform->setTranslatef(posX, posY, posZ);
            transform->setRotatef(0.0f, 0.0f, 1.0f, 0.0f);
            camara->setFov(estado.fov);
            camara->setOrthoSize(estado.orthoSize > 0.05f ? estado.orthoSize : 5.0f);
            camara->setProjection(CameraComponent::Projection::Orthographic);
        } else {
            transform->setTranslatef(posX, posY, posZ);
            transform->setRotatef(estado.rotacion[0], estado.rotacion[1],
                                  estado.rotacion[2], estado.rotacion[3]);
            camara->setFov(estado.fov);
            camara->setOrthoSize(estado.orthoSize);
            camara->setProjection(estado.proyeccion == 1
                                      ? CameraComponent::Projection::Orthographic
                                      : CameraComponent::Projection::Perspective);
        }
    } else {
        const SiembraEscena::PosicionInicial pos =
            SiembraEscena::posicionCamaraInicial(dimensionProyecto);
        transform->setTranslatef(pos.x, pos.y, pos.z);
        transform->setRotatef(0.0f, 0.0f, 1.0f, 0.0f);
        camara->setFov(45.0f);
        camara->setOrthoSize(5.0f);
        camara->setProjection(dimensionProyecto == DimensionProyecto::DosD
                                  ? CameraComponent::Projection::Orthographic
                                  : CameraComponent::Projection::Perspective);
    }
    camara->onLoaded(*camaraEdicionObjeto_);
}

void GameScene::setDimension(DimensionProyecto dimension) noexcept {
    dimensionProyecto = dimension;
    if (camaraEdicionObjeto_ && dimensionProyecto == DimensionProyecto::DosD) {
        if (Transform* t = camaraEdicionObjeto_->getComponent<Transform>()) {
            const float* p = t->getTranslatef();
            const float z =
                p[2] <= 1.0f
                    ? SiembraEscena::posicionCamaraInicial(DimensionProyecto::DosD).z
                    : p[2];
            t->setTranslatef(p[0], p[1], z);
            t->setRotatef(0.0f, 0.0f, 1.0f, 0.0f);
        }
        if (CameraComponent* cam = camaraEdicionObjeto_->getComponent<CameraComponent>()) {
            cam->setProjection(CameraComponent::Projection::Orthographic);
            cam->onLoaded(*camaraEdicionObjeto_);
        }
    }
}

DimensionProyecto GameScene::getDimensionProyecto() const noexcept {
    return dimensionProyecto;
}

void GameScene::setActiveCamera(GameObject* object) {
    if (!object || !sceneRegistry || !sceneRegistry->contains(object) ||
        !object->getComponent<CameraComponent>()) {
        requestedActiveCamera = nullptr;
        return;
    }
    requestedActiveCamera = object;
}

int GameScene::getActiveCameraId() const noexcept {
    // El pedido puede quedar colgando si la escena se limpio por otro camino
    // (p. ej. cambio de proyecto): contains() solo compara direcciones, sin
    // desreferenciar, igual que hace getActiveCamera().
    if (!requestedActiveCamera || !sceneRegistry ||
        !sceneRegistry->contains(requestedActiveCamera))
        return -1;
    return requestedActiveCamera->getId();
}

void GameScene::setActiveCameraById(int id) {
    // Id automatico (-1) o sin escena: modo automatico, sin camara pedida (si
    // quedaba una de otro proyecto, se olvida aqui en vez de colgar).
    if (id < 0 || !sceneRegistry) {
        requestedActiveCamera = nullptr;
        return;
    }

    auto* gameObjects = getGameObjectsScene();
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
    // No se encontro la camara persistida: se deja el modo automatico,
    // olvidando cualquier pedido anterior (puede ser de otro proyecto).
    requestedActiveCamera = nullptr;
}

GameObject* GameScene::agregarCamaraEnVistaActiva() {
    if (!editorController) return nullptr;

    GameObject* origenVista = getViewportCameraObject();
    Transform* transformOrigen =
        origenVista ? origenVista->getGlobalTransform() : nullptr;

    GameObject* creada = editorController->createGameObject(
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

    // Nombre unico tipo "Camara N" para que las ventanas de vista previa no
    // colisionen (ImGui identifica ventanas por titulo).
    int sufijo = ++contadorCamaras;
    std::string nombre;
    for (;;) {
        nombre = "Camara " + std::to_string(sufijo);
        bool usado = false;
        auto* lista = getGameObjectsScene();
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
    contadorCamaras = sufijo;
    std::snprintf(creada->inputName, sizeof(creada->inputName), "%s",
                  nombre.c_str());

    auto componente = std::make_unique<CameraComponent>();
    componente->setPintar(true); // preview automatica de la cámara nueva
    creada->addComponent(std::move(componente));

    // Queda activa y seleccionada para ubicarla con el gizmo.
    setActiveCamera(creada);
    editorController->selectObject(creada);
    return creada;
}
