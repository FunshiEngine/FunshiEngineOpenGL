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
#ifndef SETTINGSTRANSFORM_H
#define SETTINGSTRANSFORM_H
#include "../SettingsComponent.h"
#include "../../../Objetos/Componentes/Escena/Transform.h"
#include "../../../Configuracion/DimensionProyecto.h"

#include <memory>

#include <glm/glm.hpp>

class GameObject;
class TransformComando;

class SettingsTransform : public SettingsComponent {
    Transform* componentTransform;
    GameObject* ownerObject;
    // Dimension del proyecto: en 2D la rotacion se limita al eje Z (el plano).
    DimensionProyecto dimension_ = DimensionProyecto::TresD;
    // Edicion en curso desde el panel: guarda el estado de antes y al soltar
    // el campo queda en el historial como un solo paso de Ctrl+Z.
    std::unique_ptr<TransformComando> edicion_;
    // Rotacion en Euler tal como la escribio el panel. Mientras el Transform
    // conserve la rotacion que el panel le dio, se muestran estos valores y
    // no los recalculados (que pueden saltar, p. ej. de 190 a -170 grados).
    glm::vec3 euler_ = glm::vec3(0.0f);
    float rotacionEscrita_[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    bool eulerValido_ = false;

    bool editaElObjeto() const;
    void empezarEdicion();
    void terminarEdicion();
public:
    explicit SettingsTransform(Transform* componentTransform, GameObject* ownerObject = nullptr);
    ~SettingsTransform() override;
    void setDimension(DimensionProyecto dimension) noexcept { dimension_ = dimension; }
    virtual void showDataComponent() override;
    void alFijarObjetivo() override {
        if (auto* propio = dynamic_cast<Transform*>(objetivo_)) componentTransform = propio;
    }
    virtual Component* getComponent() override { return componentTransform; }
};
#endif
