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
#ifndef SETTINGS_INTERFAZ_GRAFICA_H
#define SETTINGS_INTERFAZ_GRAFICA_H

#include "../SettingsComponent.h"
#include "../../../Objetos/GameObject.h"
#include "../../../Objetos/Componentes/Interfaz/InterfazGrafica.h"

// Inspector unificado para InterfazGrafica: permite agregar, ordenar, activar
// y configurar conjuntamente capas Nativa (LienzoUI), Web (HTML/CSS/JS) y
// Kotlin (InterfazKotlin DSL), mas el estado compartido entre capas.
class SettingsInterfazGrafica : public SettingsComponent {
    GameObject* gameObject;
    int capaSeleccionada_ = -1;

public:
    explicit SettingsInterfazGrafica(GameObject* gameObject);
    void showDataComponent() override;
    // La casilla de activa va en la cabecera de la caja del inspector.
    bool tieneActivoEnCabecera() override;
    bool activoEnCabecera() override;
    void fijarActivoEnCabecera(bool activo) override;
    Component* getComponent() override {
        return objetivo<InterfazGrafica>(gameObject);
    }
};

#endif  // SETTINGS_INTERFAZ_GRAFICA_H
