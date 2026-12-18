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
    return camaras_ ? camaras_->getActiveCamera(dimensionProyecto) : nullptr;
}

CameraComponent* GameScene::getEditorCamera() {
    return camaras_ ? camaras_->getEditorCamera(dimensionProyecto) : nullptr;
}

GameObject* GameScene::getEditorCameraObject() {
    return camaras_ ? camaras_->getEditorCameraObject(dimensionProyecto)
                    : nullptr;
}

CameraComponent* GameScene::getViewportCamera() {
    return camaras_ ? camaras_->getViewportCamera(modoJuego || !managerGUI,
                                                  dimensionProyecto)
                    : nullptr;
}

GameObject* GameScene::getViewportCameraObject() {
    return camaras_ ? camaras_->getViewportCameraObject(modoJuego || !managerGUI,
                                                        dimensionProyecto)
                    : nullptr;
}

CamaraEdicion GameScene::obtenerEstadoCamaraEdicion() const {
    return camaras_ ? camaras_->obtenerEstadoCamaraEdicion() : CamaraEdicion{};
}

void GameScene::aplicarEstadoCamaraEdicion(const CamaraEdicion& estado) {
    if (camaras_) camaras_->aplicarEstadoCamaraEdicion(estado, dimensionProyecto);
}

void GameScene::setDimension(DimensionProyecto dimension) noexcept {
    dimensionProyecto = dimension;
    if (camaras_) camaras_->ajustarDimension(dimension);
}

DimensionProyecto GameScene::getDimensionProyecto() const noexcept {
    return dimensionProyecto;
}

void GameScene::setActiveCamera(GameObject* object) {
    if (camaras_) camaras_->setActiveCamera(object);
}

int GameScene::getActiveCameraId() const noexcept {
    return camaras_ ? camaras_->getActiveCameraId() : -1;
}

void GameScene::setActiveCameraById(int id) {
    if (camaras_) camaras_->setActiveCameraById(id);
}

GameObject* GameScene::agregarCamaraEnVistaActiva() {
    return camaras_ ? camaras_->agregarCamaraEnVistaActiva(
                          modoJuego || !managerGUI, dimensionProyecto)
                    : nullptr;
}
