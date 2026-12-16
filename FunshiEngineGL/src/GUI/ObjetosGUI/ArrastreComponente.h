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
#ifndef ARRASTRE_COMPONENTE_H
#define ARRASTRE_COMPONENTE_H

class Component;
class SettingsComponent;

// Payload de ImGui para arrastrar un componente desde el Inspector:
// - dentro del mismo Inspector reordena los componentes (via `settings`);
// - soltado sobre un GameObject de la jerarquia clona/asigna el componente
//   al objeto destino (via `origenObjetoId` y `componente`, validados al
//   aplicar la operacion diferida).
namespace ArrastreComponente {

constexpr const char* kPayload = "COMPONENT_DRAG";

struct Payload {
    SettingsComponent* settings = nullptr;
    int origenObjetoId = -1;
    Component* componente = nullptr;
    char nombreVisible[128] = "";
};

}  // namespace ArrastreComponente

#endif  // ARRASTRE_COMPONENTE_H
