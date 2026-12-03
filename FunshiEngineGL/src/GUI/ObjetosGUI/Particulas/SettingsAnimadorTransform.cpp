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
#include "SettingsAnimadorTransform.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <filesystem>

#include <imgui.h>

#include "../../../Configuracion/EditorConfig.h"
#include "../../../Localizacion/Localizacion.h"
#include "../../Tema/TemaEditor.h"

using Localizacion::Texto;

namespace {

bool esClipJson(const char* ruta) {
    if (!ruta || !*ruta) return false;
    std::string ext = std::filesystem::path(ruta).extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return ext == ".json";
}

}  // namespace

SettingsAnimadorTransform::SettingsAnimadorTransform(GameObject* gameObject)
    : SettingsComponent(demangle(typeid(AnimadorTransform).name())),
      gameObject(gameObject) {}

void SettingsAnimadorTransform::showDataComponent() {
    AnimadorTransform* animador = objetivo<AnimadorTransform>(gameObject);
    if (!animador) return;

    bool reproduciendo = animador->reproduciendo();
    if (ImGui::Checkbox(Localizacion::etiqueta(Texto::Reproduciendo).c_str(),
                        &reproduciendo)) {
        animador->setReproduciendo(reproduciendo);
    }

    bool bucle = animador->bucle();
    if (ImGui::Checkbox(Localizacion::etiqueta(Texto::Bucle).c_str(), &bucle)) {
        animador->setBucle(bucle);
    }

    float velocidad = animador->velocidad();
    if (ImGui::DragFloat("Velocidad##animTransform", &velocidad, 0.05f, 0.0f,
                         20.0f, "%.2fx")) {
        animador->setVelocidad(velocidad);
    }

    ImGui::Separator();
    char buffer[1024];
    std::snprintf(buffer, sizeof(buffer), "%s", animador->rutaClip().c_str());
    if (ImGui::InputText(Localizacion::etiqueta(Texto::Ruta, "##clip").c_str(),
                         buffer, sizeof(buffer))) {
        animador->setRutaClip(std::string(buffer));
    }

    ImGui::PushID("ClipAnimacionDrop");
    ImGui::Button(animador->rutaClip().empty() ? "Arrastra un clip .anim.json"
                                               : animador->rutaClip().c_str());
    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* payload =
                ImGui::AcceptDragDropPayload("ARCHIVO_PATH")) {
            const char* rutaSoltada = static_cast<const char*>(payload->Data);
            if (esClipJson(rutaSoltada)) {
                animador->setRutaClip(
                    EditorConfig::relativizarRuta(rutaSoltada));
            }
        }
        ImGui::EndDragDropTarget();
    }
    ImGui::SameLine();
    if (ImGui::Button(Localizacion::etiqueta(Texto::Quitar).c_str())) {
        animador->setRutaClip("");
    }
    ImGui::PopID();

    if (const auto& clip = animador->clip()) {
        const float dur = clip->duracion();
        ImGui::Text("Clip: %s (%zu keyframes, %.2f s)",
                    clip->nombre.empty() ? "(sin nombre)" : clip->nombre.c_str(),
                    clip->keyframes.size(), dur);
        float t = animador->tiempoActual();
        if (dur > 0.0f && ImGui::SliderFloat("Tiempo##animTransform", &t, 0.0f,
                                             dur, "%.2f s")) {
            animador->setTiempoActual(t);
            if (gameObject) animador->aplicarPoseActual(*gameObject);
        }
        if (ImGui::Button(Localizacion::etiqueta(Texto::Reiniciar).c_str())) {
            animador->reiniciar();
            if (gameObject) animador->aplicarPoseActual(*gameObject);
        }
    } else if (!animador->errorClip().empty()) {
        ImGui::TextColored(TemaEditor::color(TemaEditor::RolColor::Error),
                           "%s", animador->errorClip().c_str());
    }
}
