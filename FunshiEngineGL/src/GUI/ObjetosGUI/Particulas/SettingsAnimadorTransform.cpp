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
#include "../../../Events/EditorEventBus.h"
#include "../../../Localizacion/Localizacion.h"
#include "../../Tema/TemaEditor.h"
#include "../../Widgets/Widgets.h"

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

    using Localizacion::tr;
    bool modificado = false;
    bool reproduciendo = animador->reproduciendo();
    if (Widgets::casilla(tr(Texto::Reproduciendo), &reproduciendo)) {
        animador->setReproduciendo(reproduciendo);
        modificado = true;
    }

    bool bucle = animador->bucle();
    if (Widgets::casilla(tr(Texto::Bucle), &bucle)) {
        animador->setBucle(bucle);
        modificado = true;
    }

    float velocidad = animador->velocidad();
    if (Widgets::campoFloat(tr(Texto::Velocidad), &velocidad, 0.05f, 0.0f, 20.0f, "%.2fx")) {
        animador->setVelocidad(velocidad);
        modificado = true;
    }

    // Clip: campo con el nombre del .anim.json; se le suelta un clip del
    // explorador y el boton redondo abre la lista de clips del proyecto (con
    // "Ninguno" para quitarlo). La ruta completa queda en el tooltip.
    const std::string ruta = animador->rutaClip();
    const std::string nombre = std::filesystem::path(ruta).filename().string();
    Widgets::CampoObjeto campo;
    campo.nombre = nombre.c_str();
    campo.nombreVacio = tr(Texto::NingunClip);
    campo.detalle = ruta.c_str();
    const Widgets::AccionCampoObjeto accion = Widgets::campoObjeto("Clip", campo);
    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* payload =
                ImGui::AcceptDragDropPayload("ARCHIVO_PATH")) {
            const char* rutaSoltada = static_cast<const char*>(payload->Data);
            if (esClipJson(rutaSoltada)) {
                animador->setRutaClip(
                    EditorConfig::relativizarRuta(rutaSoltada));
                modificado = true;
            }
        }
        ImGui::EndDragDropTarget();
    }
    if (accion.elegir)
        selector_.abrir(contexto_, [](const std::string& r) { return esClipJson(r.c_str()); });
    SelectorArchivoProyecto::Textos textos;
    textos.pista = tr(Texto::BuscarArchivo);
    textos.vacia = tr(Texto::SinArchivosEnProyecto);
    textos.ninguno = tr(Texto::NingunClip);
    std::string elegida;
    if (selector_.dibujar(contexto_, ruta, textos, elegida)) {
        animador->setRutaClip(elegida.empty() ? std::string()
                                              : EditorConfig::relativizarRuta(elegida));
        modificado = true;
    }

    if (modificado && gameObject) gameObject->setDirty(true);

    if (const auto& clip = animador->clip()) {
        const float dur = clip->duracion();
        Widgets::nota("Clip: %s (%zu keyframes, %.2f s)",
                      clip->nombre.empty() ? "(sin nombre)" : clip->nombre.c_str(),
                      clip->keyframes.size(), dur);
        float t = animador->tiempoActual();
        if (dur > 0.0f && Widgets::campoFloat("Tiempo", &t, 0.01f, 0.0f, dur, "%.2f s")) {
            animador->setTiempoActual(t);
            if (gameObject) animador->aplicarPoseActual(*gameObject);
        }
        if (Widgets::botonAncho(tr(Texto::Reiniciar))) {
            animador->reiniciar();
            if (gameObject) animador->aplicarPoseActual(*gameObject);
        }
    } else if (!animador->errorClip().empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, TemaEditor::color(TemaEditor::RolColor::Error));
        ImGui::TextWrapped("%s", animador->errorClip().c_str());
        ImGui::PopStyleColor();
    }

    // Diagrama de estados (.animgraph.json)
    ImGui::PushID("GrafoAnimTr");
    CampoArchivo campoGrafo;
    campoGrafo.etiqueta = "Diagrama";
    campoGrafo.vacio = "Ninguno (.animgraph.json)";
    std::string nuevoGrafo;
    if (campoArchivo(&contexto_, campoGrafo, animador->rutaGrafoEstado(),
                     [](const std::string& r) { return esClipJson(r.c_str()); }, nuevoGrafo)) {
        animador->setRutaGrafoEstado(nuevoGrafo.empty() ? std::string()
                                                        : EditorConfig::relativizarRuta(nuevoGrafo));
        if (gameObject) gameObject->setDirty(true);
    }
    ImGui::PopID();

    if (!animador->rutaGrafoEstado().empty()) {
        if (animador->grafo()) {
            Widgets::nota("Estado actual: %s", animador->nombreEstadoActual().c_str());
        } else if (!animador->errorGrafo().empty()) {
            ImGui::PushStyleColor(ImGuiCol_Text, TemaEditor::color(TemaEditor::RolColor::Error));
            ImGui::TextWrapped("%s", animador->errorGrafo().c_str());
            ImGui::PopStyleColor();
        }
    }
    if (editorEventBus_ && Widgets::botonAncho("Abrir en pestana Animaciones##tr")) {
        EditorEvent ev;
        ev.type = EditorEventType::AbrirEnAnimaciones;
        ev.objeto = gameObject ? gameObject->getHandle() : ObjetoHandle{};
        editorEventBus_->publish(ev);
    }
}
