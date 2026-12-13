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
#ifndef SETTINGSSCRIPT_H
#define SETTINGSSCRIPT_H
#include "../SettingsComponent.h"
#include "../../../Objetos/Componentes/Scripting/Script.h"
#include "../SelectorArchivoProyecto.h"

class SettingsScript : public SettingsComponent {
protected:
    Script* myScript;
    bool editandoNombre_ = false;
    char bufferNombre_[256] = "";
    // Si el usuario solto un .cpp/.java en este frame, la carga se difiere
    // al SIGUIENTE frame: compilar con cl.exe/javac adentro del handler de
    // drop congelaba la ventana en plena interaccion de ImGui (H-4).
    bool cargaDiferidaPendiente_ = false;
    SelectorArchivoProyecto selector_;
public:
    explicit SettingsScript(Script* script);
    void iniciarEdicionNombre();
    bool estaEditandoNombre() const noexcept { return editandoNombre_; }

    // CONFIGURAR EL SISTEMA PARA QUE AL ACTIVAR SEA UN GHOST BODY, FALSO UN COMUN BODY
    void showDataComponent() override;
    void alFijarObjetivo() override {
        if (auto* propio = dynamic_cast<Script*>(objetivo_)) myScript = propio;
    }
    Component* getComponent() override { return myScript; }
};
#endif