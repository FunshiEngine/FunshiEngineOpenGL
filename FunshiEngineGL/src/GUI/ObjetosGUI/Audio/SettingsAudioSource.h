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
#ifndef SETTINGSAUDIOSOURCE_H
#define SETTINGSAUDIOSOURCE_H

#include "../SettingsComponent.h"
#include "../SelectorArchivoProyecto.h"
#include "../../../Objetos/GameObject.h"
#include "../../../Objetos/Componentes/Audio/AudioSource.h"

class AudioEngine;

// Inspector del componente AudioSource: el archivo de audio (se asigna
// arrastrandolo desde el explorador, como con los scripts), volumen, loop,
// reproduccion automatica y botones Reproducir/Detener (requieren el motor
// inyectado por Settings).
class SettingsAudioSource : public SettingsComponent {
private:
    GameObject* gameObject = nullptr;
    AudioEngine* motor = nullptr;
    SelectorArchivoProyecto selector_;
    void asignarClip(const std::string& ruta);

public:
    explicit SettingsAudioSource(GameObject* gameObject);
    void setAudioEngine(AudioEngine* motor) noexcept { this->motor = motor; }
    void showDataComponent() override;
    Component* getComponent() override { return objetivo<AudioSource>(gameObject); }
};

#endif // SETTINGSAUDIOSOURCE_H