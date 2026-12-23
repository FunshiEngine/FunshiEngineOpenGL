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
#ifndef SETTINGS_EFECTO_PANTALLA_H
#define SETTINGS_EFECTO_PANTALLA_H

#include <filesystem>
#include <string>
#include <vector>

#include "../SettingsComponent.h"
#include "../../../Rendering/Efectos/ReflexionUniforms.h"
#include "funshi/escena/Componentes.h"

class EfectoPantalla;
class GameObject;

// Panel del inspector de EfectoPantalla: shader, modo (camara o zona), forma
// y tamano de la zona, mezcla, prioridad, orden, intensidad, fundidos y los
// parametros del shader, que salen de los uniforms que declara el fragment.
// Cada ajuste se puede deshacer.
class SettingsEfectoPantalla : public SettingsComponent {
public:
    SettingsEfectoPantalla(GameObject* objeto, EditorController* editor);

    void showDataComponent() override;
    Component* getComponent() override;

private:
    GameObject* objeto_ = nullptr;
    // Cambio en curso: se registra para deshacer cuando se suelta el control.
    bool pendiente_ = false;
    funshi::escena::EfectoPantalla antes_;
    // Uniforms del fragment, releidos cuando cambia la ruta o el archivo.
    std::string rutaLeida_;
    std::filesystem::file_time_type fechaLeida_{};
    bool leido_ = false;
    std::vector<Rendering::UniformEfecto> uniforms_;

    void releerUniforms(const std::string& ruta);
    bool editarCamara(funshi::escena::EfectoPantalla& d);
    bool editarParametros(funshi::escena::EfectoPantalla& d);
    void registrarCambio(EfectoPantalla& efecto);
};

#endif  // SETTINGS_EFECTO_PANTALLA_H
