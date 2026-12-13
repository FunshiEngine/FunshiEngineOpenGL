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
#ifndef SETTINGSANIMADORTRANSFORM_H
#define SETTINGSANIMADORTRANSFORM_H

#include "../SettingsComponent.h"
#include "../SelectorArchivoProyecto.h"
#include "../../../Objetos/GameObject.h"
#include "../../../Objetos/Componentes/Efectos/AnimadorTransform.h"

// Panel del animador de Transform (keyframes 3D/2D) en el inspector.
class SettingsAnimadorTransform : public SettingsComponent {
    GameObject* gameObject;
    SelectorArchivoProyecto selector_;

public:
    explicit SettingsAnimadorTransform(GameObject* gameObject);
    void showDataComponent() override;
    Component* getComponent() override {
        return objetivo<AnimadorTransform>(gameObject);
    }
};

#endif // SETTINGSANIMADORTRANSFORM_H
