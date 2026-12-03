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
#include "SettingsAnimadorEsqueletico.h"

#include <cstdio>

#include <imgui.h>

#include "../../../Assets/Mallas/Mesh.h"
#include "../../../Localizacion/Localizacion.h"
#include "../../../Objetos/Componentes/Render/Model.h"

using Localizacion::Texto;

SettingsAnimadorEsqueletico::SettingsAnimadorEsqueletico(GameObject* gameObject)
    : SettingsComponent(demangle(typeid(AnimadorEsqueletico).name())),
      gameObject(gameObject) {}

void SettingsAnimadorEsqueletico::showDataComponent() {
    AnimadorEsqueletico* anim = objetivo<AnimadorEsqueletico>(gameObject);
    if (!anim) return;

    bool reproduciendo = anim->reproduciendo();
    if (ImGui::Checkbox(Localizacion::etiqueta(Texto::Reproduciendo).c_str(),
                        &reproduciendo)) {
        anim->setReproduciendo(reproduciendo);
    }

    bool bucle = anim->bucle();
    if (ImGui::Checkbox(Localizacion::etiqueta(Texto::Bucle).c_str(), &bucle)) {
        anim->setBucle(bucle);
    }

    float velocidad = anim->velocidad();
    if (ImGui::DragFloat("Velocidad##animEsq", &velocidad, 0.05f, 0.0f, 20.0f,
                         "%.2fx")) {
        anim->setVelocidad(velocidad);
    }

    float blend = anim->duracionBlend();
    if (ImGui::DragFloat("Blending (s)##animEsq", &blend, 0.02f, 0.0f, 5.0f,
                         "%.2f s")) {
        anim->setDuracionBlend(blend);
    }

    // Selector de clip: si el Model hermano ya tiene esqueleto con clips, se
    // ofrece un combo; si no, un campo de texto libre.
    Model* modelo = gameObject ? gameObject->getComponent<Model>() : nullptr;
    const Mesh* malla = modelo ? modelo->getMesh() : nullptr;
    if (malla && malla->hasSkinning() && malla->esqueleto &&
        !malla->esqueleto->clips.empty()) {
        const auto& clips = malla->esqueleto->clips;
        const std::string& actual = anim->clipActivo();
        const char* preview = actual.empty() ? clips[0].nombre.c_str()
                                             : actual.c_str();
        if (ImGui::BeginCombo("Clip##animEsq", preview)) {
            for (const ClipEsqueletico& c : clips) {
                const bool seleccionado =
                    (actual.empty() && &c == &clips[0]) ||
                    (actual == c.nombre);
                if (ImGui::Selectable(c.nombre.c_str(), seleccionado)) {
                    anim->reproducirClip(c.nombre, anim->duracionBlend(),
                                         anim->bucle());
                }
                if (seleccionado) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }
        ImGui::Text("Huesos: %zu | Clips: %zu | Tiempo: %.2f s",
                    malla->esqueleto->huesos.size(), clips.size(),
                    anim->tiempoActual());
    } else {
        char buf[256];
        std::snprintf(buf, sizeof(buf), "%s", anim->clipActivo().c_str());
        if (ImGui::InputText("Clip##animEsqTxt", buf, sizeof(buf))) {
            anim->setClipActivo(std::string(buf));
        }
        ImGui::TextDisabled("Requiere un componente Model con esqueleto.");
    }

    if (ImGui::Button(Localizacion::etiqueta(Texto::Reiniciar).c_str())) {
        anim->reiniciar();
    }
}
