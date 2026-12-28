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
#include "SettingsSocketHueso.h"

#include <cstring>
#include <imgui.h>

SettingsSocketHueso::SettingsSocketHueso(GameObject* gameObject)
    : SettingsComponent(demangle(typeid(SocketHueso).name())),
      gameObject(gameObject) {}

void SettingsSocketHueso::showDataComponent() {
    auto* socket = objetivo<SocketHueso>(gameObject);
    if (!socket) return;
    bool activo = socket->activo();
    if (ImGui::Checkbox("Activo##SocketHueso", &activo)) {
        socket->setActivo(activo);
    }
    char buf[128] = {};
    std::strncpy(buf, socket->nombreHueso().c_str(), sizeof(buf) - 1);
    if (ImGui::InputText("Hueso##SocketHueso", buf, sizeof(buf))) {
        socket->setNombreHueso(buf);
    }
}
