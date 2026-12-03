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
// Seccion "Pinceles" del panel del Terreno: elige el pincel de la escena y sus
// opciones. El pincel vive en el EditorController (HerramientaTerreno), que
// tambien conoce la escena.
#include "SettingsTerreno.h"

#include <algorithm>
#include <iterator>

#include <imgui.h>

#include "../../../Localizacion/Localizacion.h"
#include "../../../Objetos/Componentes/Terreno/Terreno.h"
#include "../../../Scenes/Editor/EditorController.h"

using Localizacion::Texto;

namespace {

struct BotonPincel {
    Texto texto;
    bool hayPincel;
    ModoPincelTerreno modo;
};

constexpr BotonPincel kBotones[] = {
    {Texto::TerrenoPincelNinguno, false, ModoPincelTerreno::Subir},
    {Texto::TerrenoPincelSubir, true, ModoPincelTerreno::Subir},
    {Texto::TerrenoPincelBajar, true, ModoPincelTerreno::Bajar},
    {Texto::TerrenoPincelFijar, true, ModoPincelTerreno::Fijar},
    {Texto::TerrenoPincelSuavizar, true, ModoPincelTerreno::Suavizar},
    {Texto::TerrenoPincelPintar, true, ModoPincelTerreno::Pintar},
    {Texto::TerrenoPincelHueco, true, ModoPincelTerreno::Hueco},
    {Texto::TerrenoPincelTapar, true, ModoPincelTerreno::Tapar},
};

}  // namespace

void SettingsTerreno::dibujarPinceles(Terreno& terreno) {
    if (!editor_) return;
    HerramientaTerreno& herramienta = editor_->getHerramientaTerreno();
    // Panel desplegado: el pincel elegido queda activo en la escena.
    herramienta.marcarPanelAbierto();
    if (!ImGui::CollapsingHeader(Localizacion::etiqueta(Texto::TerrenoPinceles).c_str(),
                                 ImGuiTreeNodeFlags_DefaultOpen))
        return;

    OpcionesPincelTerreno& o = herramienta.opciones();
    // Botones en filas que se cortan segun el ancho del panel.
    const float derecha = ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
    const ImGuiStyle& estilo = ImGui::GetStyle();
    for (std::size_t i = 0; i < std::size(kBotones); ++i) {
        const BotonPincel& b = kBotones[i];
        const char* texto = Localizacion::tr(b.texto);
        const bool elegido = b.hayPincel ? herramienta.hayPincel() && o.modo == b.modo
                                         : !herramienta.hayPincel();
        if (i > 0) {
            const float ancho = ImGui::CalcTextSize(texto).x + estilo.FramePadding.x * 2.0f;
            if (ImGui::GetItemRectMax().x + estilo.ItemSpacing.x + ancho <= derecha)
                ImGui::SameLine();
        }
        if (elegido) ImGui::PushStyleColor(ImGuiCol_Button, estilo.Colors[ImGuiCol_ButtonActive]);
        ImGui::PushID(static_cast<int>(i));
        if (ImGui::Button(texto)) {
            if (b.hayPincel) herramienta.elegir(b.modo);
            else herramienta.soltar();
        }
        ImGui::PopID();
        if (elegido) ImGui::PopStyleColor();
    }
    if (!herramienta.hayPincel()) return;

    const float maximoRadio = std::max(std::max(terreno.ancho(), terreno.largo()) * 0.5f, 1.0f);
    ImGui::SliderFloat(Localizacion::etiqueta(Texto::TerrenoPincelRadio).c_str(), &o.radio, 0.1f,
                       maximoRadio, "%.2f", ImGuiSliderFlags_Logarithmic);
    o.radio = std::clamp(o.radio, 0.1f, maximoRadio);
    const bool conFuerza = o.modo != ModoPincelTerreno::Hueco && o.modo != ModoPincelTerreno::Tapar;
    if (conFuerza) {
        ImGui::SliderFloat(Localizacion::etiqueta(Texto::TerrenoPincelFuerza).c_str(), &o.fuerza,
                           0.0f, 1.0f, "%.2f");
        ImGui::SliderFloat(Localizacion::etiqueta(Texto::TerrenoPincelDureza).c_str(), &o.dureza,
                           0.0f, 1.0f, "%.2f");
    }
    if (o.modo == ModoPincelTerreno::Fijar) {
        ImGui::SliderFloat(Localizacion::etiqueta(Texto::TerrenoPincelAltura).c_str(), &o.altura,
                           0.0f, terreno.alto(), "%.2f");
        ImGui::TextDisabled("%s", Localizacion::tr(Texto::TerrenoPincelAyudaFijar));
    }
    if (o.modo == ModoPincelTerreno::Hueco)
        ImGui::TextWrapped("%s", Localizacion::tr(Texto::TerrenoPincelAyudaHueco));
    if (o.modo == ModoPincelTerreno::Pintar) {
        ImGui::TextUnformatted(Localizacion::tr(Texto::TerrenoPincelCapa));
        o.capa = std::clamp(o.capa, 0, terreno.cantidadCapas() - 1);
        // Lista de las capas con su color; con muchas, se desplaza.
        const float alturaFila = ImGui::GetFrameHeightWithSpacing();
        const float alto = alturaFila * static_cast<float>(std::min(terreno.cantidadCapas(), 8)) +
                           ImGui::GetStyle().FramePadding.y * 2.0f;
        if (ImGui::BeginChild("##capasPincel", ImVec2(0.0f, alto), ImGuiChildFlags_Borders)) {
            for (int i = 0; i < terreno.cantidadCapas(); ++i) {
                const CapaTerreno& capa = terreno.capa(i);
                ImGui::PushID(i);
                ImGui::ColorButton("##color",
                                   ImVec4(capa.color[0], capa.color[1], capa.color[2], 1.0f),
                                   ImGuiColorEditFlags_NoTooltip);
                ImGui::SameLine();
                if (ImGui::Selectable(capa.nombre.c_str(), o.capa == i)) o.capa = i;
                ImGui::PopID();
            }
        }
        ImGui::EndChild();
    }
    ImGui::TextDisabled("%s", Localizacion::tr(Texto::TerrenoPincelAyuda));
}
