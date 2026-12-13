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
#ifndef SETTINGSINTERFACE_H
#define SETTINGSINTERFACE_H

#include "../SettingsComponent.h"
#include "../../../Objetos/GameObject.h"
#include "../../../Objetos/Componentes/Interfaz/InterfaceComponent.h"

// Inspector del InterfaceComponent: ruta del .html de la interfaz (HUD) que se
// muestra delante de la camara principal al entrar en modo play, mas su
// colocacion (activo, ancla, desplazamiento, tamano y z).
class SettingsInterface : public SettingsComponent {
    GameObject* gameObject;

public:
    explicit SettingsInterface(GameObject* gameObject);
    void showDataComponent() override;
    bool tieneActivoEnCabecera() override;
    bool activoEnCabecera() override;
    void fijarActivoEnCabecera(bool activo) override;
    Component* getComponent() override { return objetivo<InterfaceComponent>(gameObject); }
};

#endif // SETTINGSINTERFACE_H