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
#include "SettingsAnimador2D.h"

#include <algorithm>
#include <cctype>
#include <filesystem>

#include <imgui.h>

#include "../../../Configuracion/EditorConfig.h"
#include "../../../Events/EditorEventBus.h"
#include "../../../Herramientas/TypeUtils.h"
#include "../../../Localizacion/Localizacion.h"
#include "../../../Objetos/Componentes/Juego2D/Animador2D.h"
#include "../../../Objetos/Componentes/Render/SpriteRenderer.h"
#include "../../../Objetos/GameObject.h"
#include "../../Tema/TemaEditor.h"
#include "../../Widgets/Widgets.h"
#include "../SelectorArchivoProyecto.h"

using Localizacion::Texto;

namespace {

bool esGrafoJson(const std::string& ruta) {
    if (ruta.empty()) return false;
    std::string ext = std::filesystem::path(ruta).extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return ext == ".json";
}

}  // namespace

SettingsAnimador2D::SettingsAnimador2D(GameObject* objeto)
    : SettingsComponent(demangle(typeid(Animador2D).name())),
      gameObject_(objeto) {}

Component* SettingsAnimador2D::getComponent() {
    return objetivo<Animador2D>(gameObject_);
}

void SettingsAnimador2D::showDataComponent() {
    Animador2D* anim = objetivo<Animador2D>(gameObject_);
    if (!anim) return;

    using Localizacion::tr;
    if (gameObject_->getComponent<SpriteRenderer>() == nullptr) {
        Widgets::nota("%s", tr(Texto::RequiereUnSpriteRendererEnEl));
        return;
    }

    // Diagrama de estados (.animgraph.json)
    ImGui::PushID("GrafoAnim2D");
    CampoArchivo campoGrafo;
    campoGrafo.etiqueta = "Diagrama";
    campoGrafo.vacio = "Ninguno (.animgraph.json)";
    std::string nuevoGrafo;
    if (campoArchivo(&contexto_, campoGrafo, anim->rutaGrafoEstado(), esGrafoJson, nuevoGrafo)) {
        anim->setRutaGrafoEstado(nuevoGrafo.empty() ? std::string()
                                                    : EditorConfig::relativizarRuta(nuevoGrafo));
        if (gameObject_) {
            anim->aplicarFrameActual(*gameObject_);
            gameObject_->setDirty(true);
        }
    }
    ImGui::PopID();

    if (!anim->rutaGrafoEstado().empty()) {
        if (anim->grafo()) {
            Widgets::nota("Estado actual: %s", anim->nombreEstadoActual().c_str());
        } else if (!anim->errorGrafo().empty()) {
            ImGui::PushStyleColor(ImGuiCol_Text, TemaEditor::color(TemaEditor::RolColor::Error));
            ImGui::TextWrapped("%s", anim->errorGrafo().c_str());
            ImGui::PopStyleColor();
        }
    } else {
        Widgets::nota("Configura los estados, frames y FPS desde la pestana Animaciones.");
    }
    if (editorEventBus_ && Widgets::botonAncho("Abrir en pestana Animaciones##2d")) {
        EditorEvent ev;
        ev.type = EditorEventType::AbrirEnAnimaciones;
        ev.objeto = gameObject_ ? gameObject_->getHandle() : ObjetoHandle{};
        editorEventBus_->publish(ev);
    }
}
