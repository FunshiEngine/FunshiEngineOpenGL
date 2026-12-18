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
#include <cstdio>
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

    bool modificado = false;
    int columnas = anim->getColumnas();
    if (Widgets::campoEntero(tr(Texto::Columnas), &columnas, 0.1f, 1, 256)) {
        anim->setColumnas(columnas);
        modificado = true;
    }
    int filas = anim->getFilas();
    if (Widgets::campoEntero(tr(Texto::Filas), &filas, 0.1f, 1, 256)) {
        anim->setFilas(filas);
        modificado = true;
    }

    float fps = anim->getFps();
    if (Widgets::campoFloat("FPS", &fps, 0.1f, 0.1f, 240.0f, "%.1f")) {
        anim->setFps(fps);
        modificado = true;
    }

    int primer = anim->getPrimerFrame();
    if (Widgets::campoEntero(tr(Texto::PrimerFrame), &primer, 0.1f, 0, 65535)) {
        anim->setPrimerFrame(primer);
        modificado = true;
    }
    int ultimo = anim->getUltimoFrame();
    if (Widgets::campoEntero(tr(Texto::UltimoFrame), &ultimo, 0.1f, -1, 65535)) {
        if (ultimo >= 0 && ultimo < primer) ultimo = primer;
        anim->setUltimoFrame(ultimo);
        modificado = true;
    }
    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("%s", tr(Texto::UltimoFrame0UsaHasta));

    bool reproduciendo = anim->getReproduciendo();
    if (Widgets::casilla(tr(Texto::Reproduciendo), &reproduciendo)) {
        anim->setReproduciendo(reproduciendo);
        modificado = true;
    }
    bool bucle = anim->getBucle();
    if (Widgets::casilla(tr(Texto::Bucle), &bucle)) {
        anim->setBucle(bucle);
        modificado = true;
    }

    if (modificado && gameObject_) {
        anim->aplicarFrameActual(*gameObject_);
        gameObject_->setDirty(true);
    }

    // Frame actual en la columna de la etiqueta y Reiniciar como valor.
    char frame[64];
    std::snprintf(frame, sizeof(frame), tr(Texto::FrameActual), anim->getFrameActual(),
                  anim->getTotalFrames());
    Widgets::etiqueta(frame);
    if (ImGui::Button(tr(Texto::Reiniciar), ImVec2(Widgets::anchoValor(), 0.0f))) {
        anim->reiniciar();
        if (gameObject_) anim->aplicarFrameActual(*gameObject_);
    }

    Widgets::nota("%s", tr(Texto::RecortaLaTexturaDelSpriteRenderer));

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
    }
    if (editorEventBus_ && Widgets::botonAncho("Abrir en pestana Animaciones##2d")) {
        EditorEvent ev;
        ev.type = EditorEventType::AbrirEnAnimaciones;
        ev.objeto = gameObject_ ? gameObject_->getHandle() : ObjetoHandle{};
        editorEventBus_->publish(ev);
    }
}
