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
#include "SettingsMusica.h"

#include "../../../Audio/AudioEngine.h"
#include "../../../Audio/ExtensionesAudio.h"
#include "../../../Objetos/GameObject.h"
#include "../../../Objetos/Componentes/Audio/Musica.h"

#include <imgui.h>
#include <cstdio>
#include <algorithm>
#include <iostream>
#include <string>
#include <vector>
#include "../../../Localizacion/Localizacion.h"
#include "../../../Herramientas/IconosGUI/IconosGUI.h"
#include "../../Tema/Escala.h"
#include "../../Widgets/Widgets.h"

using Localizacion::Texto;

namespace {

// Nombre del archivo sin su carpeta: la lista muestra el nombre, no la ruta
// entera (que puede ser larga).
std::string nombreArchivo(const std::string& ruta) {
    const std::size_t separador = ruta.find_last_of("/\\");
    return separador == std::string::npos ? ruta : ruta.substr(separador + 1);
}

} // namespace

SettingsMusica::SettingsMusica(GameObject* gameObject)
    : SettingsComponent(demangle(typeid(Musica).name())), gameObject(gameObject) {}

void SettingsMusica::showDataComponent() {
    Musica* musica = objetivo<Musica>(gameObject);
    if (!musica) return;
    using Localizacion::tr;

    // La lista de pistas: cada una es la ruta de un archivo. El orden es el de
    // reproduccion. Cada fila muestra numero, icono y nombre, y a la derecha
    // subir, bajar y quitar.
    const std::vector<std::string> rutas = musica->getRutas();
    char titulo[64];
    std::snprintf(titulo, sizeof(titulo), tr(Texto::Pistas), rutas.size());
    ImGui::TextDisabled("%s", titulo);

    ImGui::PushID(musica);
    const float alto = ImGui::GetFrameHeight();
    const float lado = ImGui::GetFontSize();
    for (std::size_t i = 0; i < rutas.size(); ++i) {
        ImGui::PushID(static_cast<int>(i));
        const float botones = alto * 3.0f + ImGui::GetStyle().ItemSpacing.x * 2.0f;
        const float fin = Widgets::bordeDerecho();
        const ImVec2 p = ImGui::GetCursorScreenPos();
        // Fila hundida como un campo, con numero, icono y nombre.
        const float anchoFila = std::max(1.0f, fin - botones - ImGui::GetStyle().ItemSpacing.x - p.x);
        ImGui::InvisibleButton("##pista", ImVec2(anchoFila, alto));
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", rutas[i].c_str());
        ImDrawList* lista = ImGui::GetWindowDrawList();
        lista->AddRectFilled(p, ImVec2(p.x + anchoFila, p.y + alto), ImGui::GetColorU32(ImGuiCol_FrameBg),
                             ImGui::GetStyle().FrameRounding);
        float x = p.x + ImGui::GetStyle().FramePadding.x;
        const float yTexto = p.y + (alto - lado) * 0.5f;
        char numero[16];
        std::snprintf(numero, sizeof(numero), "%zu", i + 1);
        lista->AddText(ImVec2(x, yTexto), ImGui::GetColorU32(ImGuiCol_TextDisabled), numero);
        x += ImGui::CalcTextSize("00").x + Ui::px(4.0f);
        if (contexto_.iconos) {
            const ImTextureID icono =
                contexto_.iconos->getIconoPorExtension(SelectorArchivoProyecto::extension(rutas[i]));
            if (icono != ImTextureID_Invalid)
                lista->AddImage(icono, ImVec2(x, yTexto), ImVec2(x + lado, yTexto + lado));
            x += lado + Ui::px(4.0f);
        }
        lista->PushClipRect(p, ImVec2(p.x + anchoFila - ImGui::GetStyle().FramePadding.x, p.y + alto), true);
        lista->AddText(ImVec2(x, yTexto), ImGui::GetColorU32(ImGuiCol_Text), nombreArchivo(rutas[i]).c_str());
        lista->PopClipRect();

        ImGui::SameLine();
        ImGui::BeginDisabled(i == 0);
        if (ImGui::ArrowButton("##subir", ImGuiDir_Up)) musica->moverRuta(i, i - 1);
        ImGui::EndDisabled();
        ImGui::SameLine();
        ImGui::BeginDisabled(i + 1 >= rutas.size());
        if (ImGui::ArrowButton("##bajar", ImGuiDir_Down)) musica->moverRuta(i, i + 1);
        ImGui::EndDisabled();
        ImGui::SameLine();
        if (ImGui::Button("x##quitar", ImVec2(alto, alto))) musica->quitarRuta(i);
        ImGui::PopID();
    }

    // Campo para agregar una pista: se le suelta un audio del explorador o el
    // boton redondo abre la lista de audios del proyecto.
    Widgets::CampoObjeto campo;
    campo.nombreVacio = tr(Texto::NingunAudio);
    const Widgets::AccionCampoObjeto accion = Widgets::campoObjeto(tr(Texto::AgregarPista), campo);
    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* payload =
                ImGui::AcceptDragDropPayload("ARCHIVO_PATH")) {
            const char* rutaSoltada = static_cast<const char*>(payload->Data);
            if (rutaSoltada && *rutaSoltada && esArchivoAudio(rutaSoltada)) {
                musica->anadirRuta(rutaSoltada);
            } else if (rutaSoltada && *rutaSoltada) {
                std::cerr << "[Musica] el archivo arrastrado no es un formato de "
                             "audio (wav/ogg/mp3/flac); pista sin anadir: "
                          << rutaSoltada << std::endl;
            }
        }
        ImGui::EndDragDropTarget();
    }
    if (accion.elegir)
        selector_.abrir(contexto_, [](const std::string& r) { return esArchivoAudio(r); });
    SelectorArchivoProyecto::Textos textos;
    textos.pista = tr(Texto::BuscarArchivo);
    textos.vacia = tr(Texto::SinArchivosEnProyecto);
    std::string elegida;
    if (selector_.dibujar(contexto_, std::string(), textos, elegida) && !elegida.empty())
        musica->anadirRuta(elegida);
    ImGui::PopID();

    float volume = musica->getVolume();
    if (Widgets::campoFloat(tr(Texto::Volumen), &volume, 0.005f, 0.f, 1.f))
        musica->setVolume(volume);

    float fundido = musica->getDuracionFundido();
    if (Widgets::campoFloat(tr(Texto::FundidoS), &fundido, 0.05f, 0.f, 10.f))
        musica->setDuracionFundido(fundido);

    bool repetir = musica->isRepetirLista();
    if (Widgets::casilla(tr(Texto::RepetirLaLista), &repetir))
        musica->setRepetirLista(repetir);

    bool autoPlay = musica->isReproduccionAutomatica();
    if (Widgets::casilla(tr(Texto::ReproducirAlActivar), &autoPlay))
        musica->setReproduccionAutomatica(autoPlay);

    // La escena inyecta el motor; sin motor (inspector aislado) los botones se
    // muestran deshabilitados.
    const char* botones[2] = {tr(Texto::Reproducir), tr(Texto::Detener)};
    const int apretado =
        Widgets::filaBotones(botones, 2, motor == nullptr || musica->getRutas().empty());
    if (apretado == 0) musica->reproducir();
    else if (apretado == 1) musica->detener();
}
