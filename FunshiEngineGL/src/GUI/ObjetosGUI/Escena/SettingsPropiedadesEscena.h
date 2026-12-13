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
#ifndef SETTINGS_PROPIEDADES_ESCENA_H
#define SETTINGS_PROPIEDADES_ESCENA_H

#include <funshi/escena/Componentes.h>

#include "../SettingsComponent.h"
#include "../../../Configuracion/DimensionProyecto.h"

class EditorController;
class GameObject;

// Panel de las propiedades de la escena (raiz): luz ambiente, niebla y
// gravedad en 3D; fondo propio y gravedad en 2D. Cada ajuste se puede
// deshacer: un arrastre completo cuenta como un solo cambio.
class SettingsPropiedadesEscena : public SettingsComponent {
public:
    SettingsPropiedadesEscena(GameObject* raiz, EditorController* editor,
                              DimensionProyecto dimension);
    void showDataComponent() override;
    Component* getComponent() override;

private:
    GameObject* raiz_;
    EditorController* editor_;
    DimensionProyecto dimension_;
    // Estado antes del cambio en curso; se registra al soltar el control.
    funshi::escena::PropiedadesEscena antes_{};
    bool pendiente_ = false;
};

#endif
