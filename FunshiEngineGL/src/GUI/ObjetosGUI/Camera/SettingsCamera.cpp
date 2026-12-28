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
#include "SettingsCamera.h"

#include "../../../Objetos/GameObject.h"
#include "../../../Objetos/Componentes/Escena/CameraComponent.h"
#include <imgui.h>
#include "../../Widgets/Widgets.h"
#include "../../../Localizacion/Localizacion.h"

using Localizacion::Texto;

SettingsCamera::SettingsCamera(GameObject* gameObject)
    : SettingsComponent(demangle(typeid(CameraComponent).name())), gameObject(gameObject) {}

void SettingsCamera::showDataComponent() {
    CameraComponent* camera = objetivo<CameraComponent>(gameObject);
    if (!camera) return;


    using Localizacion::tr;
    // En 2D la camara es ortografica por contrato del proyecto: no se ofrece
    // cambiar la proyeccion ni el FOV, solo el zoom (ortoSise) y el plano.
    const bool es2D = dimension_ == DimensionProyecto::DosD;
    if (!es2D) {
        int proyeccion = static_cast<int>(camera->getProjection());
        const char* tipos[] = {tr(Texto::Perspectiva), tr(Texto::Ortografica)};
        if (Widgets::campoCombo(tr(Texto::Proyeccion), &proyeccion, tipos, 2))
            camera->setProjection(
                proyeccion == static_cast<int>(
                                  CameraComponent::Projection::Orthographic)
                    ? CameraComponent::Projection::Orthographic
                    : CameraComponent::Projection::Perspective);
    }

    if (camera->getProjection() == CameraComponent::Projection::Orthographic) {
        float orthoSize = camera->getOrthoSize();
        if (Widgets::campoFloat(tr(Texto::ZoomOrtografico), &orthoSize, 0.05f, 0.1f, 100.f))
            camera->setOrthoSize(orthoSize);
    }

    if (!es2D) {
        float fov = camera->getFov();
        if (Widgets::campoFloat(tr(Texto::CampoDeVision), &fov, 0.2f, 1.f, 120.f, "%.0f\xc2\xb0"))
            camera->setFov(fov);
    }

    float nearPlane = camera->getNearPlane();
    if (Widgets::campoFloat(tr(Texto::PlanoCercano), &nearPlane, 0.005f, 0.01f, 10.f, "%.2f"))
        camera->setNearPlane(nearPlane);

    float farPlane = camera->getFarPlane();
    if (Widgets::campoFloat(tr(Texto::PlanoLejano), &farPlane, 2.0f, 10.f, 5000.f, "%.0f"))
        camera->setFarPlane(farPlane);

    if (!es2D) {
        float nearVm = camera->getNearPrimerPlano();
        if (Widgets::campoFloat("Plano cercano Viewmodel", &nearVm, 0.001f, 0.001f, 0.5f, "%.3f"))
            camera->setNearPrimerPlano(nearVm);

        float fovVm = camera->getFovPrimerPlano();
        if (Widgets::campoFloat("FOV Viewmodel (0=cam)", &fovVm, 0.5f, 0.0f, 120.f, "%.0f\xc2\xb0"))
            camera->setFovPrimerPlano(fovVm);
    }

    float speed = camera->getSpeed();
    if (Widgets::campoFloat(tr(Texto::Velocidad), &speed, 0.05f, 0.5f, 30.f, "%.1f"))
        camera->setSpeed(speed);

    bool pintar = camera->getPintar();
    if (Widgets::casilla(tr(Texto::VistaPrevia), &pintar))
        camera->setPintar(pintar);
}
