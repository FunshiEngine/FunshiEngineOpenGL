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
#ifndef SETTINGSCOLLIDERCAPSULA_H
#define SETTINGSCOLLIDERCAPSULA_H
#include "../SettingsComponent.h"
#include "../Transform/SettingsTransform.h"
#include "../../../Objetos/Componentes/Colliders/CapsuleCollider.h"
#include "../../../Scenes/Editor/EditorController.h"

class SettingsColliderCapsula : public SettingsComponent {
public:
    // Forma completa de la capsula: lo que se deshace y rehace junto.
    struct Forma {
        float radio = 0.5f;
        float altura = 1.0f;
        int eje = CapsuleCollider::EjeY;
        bool operator==(const Forma& o) const {
            return radio == o.radio && altura == o.altura && eje == o.eje;
        }
        bool operator!=(const Forma& o) const { return !(*this == o); }
    };

    explicit SettingsColliderCapsula(GameObject* objeto);
    ~SettingsColliderCapsula();

    void setEditor(EditorController* editor);
    void showDataComponent() override;
    void alFijarObjetivo() override {
        if (auto* propio = dynamic_cast<CapsuleCollider*>(objetivo_)) myCollider = propio;
    }
    Component* getComponent() override { return myCollider; }

private:
    SettingsTransform* settingsTransform;
    CapsuleCollider* myCollider;
    EditorController* editor = nullptr;
    Forma formaAnterior_;
    bool editando_ = false;

    Forma formaActual() const;
    // Aplica la forma al collider y reconstruye su cuerpo (sin historial).
    void fijarAhora(const Forma& forma);
    // Registra un comando de historial de `anterior` a `nueva`.
    void registrar(const Forma& nueva, const Forma& anterior);
};
#endif
