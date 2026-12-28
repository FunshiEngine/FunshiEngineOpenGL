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

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <filesystem>

#include <imgui.h>

#include "../../../Assets/Mallas/Mesh.h"
#include "../../../Configuracion/EditorConfig.h"
#include "../../../Events/EditorEventBus.h"
#include "../../../Localizacion/Localizacion.h"
#include "../../../Objetos/Componentes/Render/Model.h"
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

SettingsAnimadorEsqueletico::SettingsAnimadorEsqueletico(GameObject* gameObject)
    : SettingsComponent(demangle(typeid(AnimadorEsqueletico).name())),
      gameObject(gameObject) {}

void SettingsAnimadorEsqueletico::showDataComponent() {
    AnimadorEsqueletico* anim = objetivo<AnimadorEsqueletico>(gameObject);
    if (!anim) return;

    using Localizacion::tr;
    bool modificado = false;
    bool reproduciendo = anim->reproduciendo();
    if (Widgets::casilla(tr(Texto::Reproduciendo), &reproduciendo)) {
        anim->setReproduciendo(reproduciendo);
        modificado = true;
    }

    bool bucle = anim->bucle();
    if (Widgets::casilla(tr(Texto::Bucle), &bucle)) {
        anim->setBucle(bucle);
        modificado = true;
    }

    float velocidad = anim->velocidad();
    if (Widgets::campoFloat(tr(Texto::Velocidad), &velocidad, 0.05f, 0.0f, 20.0f, "%.2fx")) {
        anim->setVelocidad(velocidad);
        modificado = true;
    }

    float blend = anim->duracionBlend();
    if (Widgets::campoFloat("Blending", &blend, 0.02f, 0.0f, 5.0f, "%.2f s")) {
        anim->setDuracionBlend(blend);
        modificado = true;
    }

    bool ignorarRoot = anim->ignorarRootMotion();
    if (Widgets::casilla("Ignorar Root Motion", &ignorarRoot)) {
        anim->setIgnorarRootMotion(ignorarRoot);
        modificado = true;
    }

    char bufOcultos[512];
    std::snprintf(bufOcultos, sizeof(bufOcultos), "%s", anim->huesosOcultosTexto().c_str());
    if (Widgets::campoTexto("Huesos ocultos", bufOcultos, sizeof(bufOcultos))) {
        anim->setHuesosOcultos(std::string(bufOcultos));
        modificado = true;
    }

    bool ocultarEnSombras = anim->ocultarHuesosEnSombras();
    if (Widgets::casilla("Ocultar huesos en sombras", &ocultarEnSombras)) {
        anim->setOcultarHuesosEnSombras(ocultarEnSombras);
        modificado = true;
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
        Widgets::etiqueta("Clip");
        ImGui::SetNextItemWidth(Widgets::anchoValor());
        if (ImGui::BeginCombo("##clip", preview)) {
            for (const ClipEsqueletico& c : clips) {
                const bool seleccionado =
                    (actual.empty() && &c == &clips[0]) ||
                    (actual == c.nombre);
                if (ImGui::Selectable(c.nombre.c_str(), seleccionado)) {
                    anim->reproducirClip(c.nombre, anim->duracionBlend(),
                                         anim->bucle());
                    modificado = true;
                }
                if (seleccionado) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }
        Widgets::nota("Huesos: %zu | Clips: %zu | Tiempo: %.2f s",
                      malla->esqueleto->huesos.size(), clips.size(),
                      anim->tiempoActual());
    } else {
        char buf[256];
        std::snprintf(buf, sizeof(buf), "%s", anim->clipActivo().c_str());
        if (Widgets::campoTexto("Clip", buf, sizeof(buf))) {
            anim->setClipActivo(std::string(buf));
            modificado = true;
        }
        Widgets::nota("Requiere un componente Model con esqueleto.");
    }

    if (modificado && gameObject) gameObject->setDirty(true);

    if (Widgets::botonAncho(tr(Texto::Reiniciar))) anim->reiniciar();

    // Diagrama de estados (.animgraph.json)
    ImGui::PushID("GrafoAnimEsq");
    CampoArchivo campoGrafo;
    campoGrafo.etiqueta = "Diagrama";
    campoGrafo.vacio = "Ninguno (.animgraph.json)";
    std::string nuevoGrafo;
    if (campoArchivo(&contexto_, campoGrafo, anim->rutaGrafoEstado(), esGrafoJson, nuevoGrafo)) {
        anim->setRutaGrafoEstado(nuevoGrafo.empty() ? std::string()
                                                    : EditorConfig::relativizarRuta(nuevoGrafo));
        if (gameObject) gameObject->setDirty(true);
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
    if (editorEventBus_ && Widgets::botonAncho("Abrir en pestana Animaciones##esq")) {
        EditorEvent ev;
        ev.type = EditorEventType::AbrirEnAnimaciones;
        ev.objeto = gameObject ? gameObject->getHandle() : ObjetoHandle{};
        editorEventBus_->publish(ev);
    }
}
