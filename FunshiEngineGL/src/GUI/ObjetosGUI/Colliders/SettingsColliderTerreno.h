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
#ifndef SETTINGSCOLLIDERTERRENO_H
#define SETTINGSCOLLIDERTERRENO_H

#include "../SettingsComponent.h"

class EditorController;
class GameObject;
class SettingsTransform;
class TerrenoCollider;

// Panel del collider de terreno: visibilidad del wireframe, bloques de la
// forma y reconstruccion de la colision.
class SettingsColliderTerreno : public SettingsComponent {
public:
    explicit SettingsColliderTerreno(GameObject* objeto);
    ~SettingsColliderTerreno() override;
    void setEditor(EditorController* editor) { editor_ = editor; }
    void showDataComponent() override;
    void alFijarObjetivo() override;
    Component* getComponent() override;

private:
    SettingsTransform* settingsTransform_ = nullptr;
    TerrenoCollider* collider_ = nullptr;
    EditorController* editor_ = nullptr;
};

#endif  // SETTINGSCOLLIDERTERRENO_H
