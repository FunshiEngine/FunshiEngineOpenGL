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

#include "../../Widgets/Widgets.h"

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

// Fila con un deslizador a todo el ancho del valor.
bool filaDeslizador(const char* texto, float* valor, float minimo, float maximo,
                    ImGuiSliderFlags banderas = 0) {
    return Widgets::campoDeslizador(texto, valor, minimo, maximo, "%.2f", banderas).cambio;
}

}  // namespace

void SettingsTerreno::dibujarPinceles(Terreno& terreno) {
    if (!editor_) return;
    HerramientaTerreno& herramienta = editor_->getHerramientaTerreno();
    // Panel desplegado: el pincel elegido queda activo en la escena.
    herramienta.marcarPanelAbierto();
    using Localizacion::tr;
    if (!Widgets::seccion(tr(Texto::TerrenoPinceles), true)) return;

    OpcionesPincelTerreno& o = herramienta.opciones();
    // Botones de pincel en una grilla de cuatro columnas que ocupa el ancho de
    // la caja; el elegido queda resaltado.
    const ImGuiStyle& estilo = ImGui::GetStyle();
    const char* textos[std::size(kBotones)];
    int elegido = -1;
    for (std::size_t i = 0; i < std::size(kBotones); ++i) {
        const BotonPincel& b = kBotones[i];
        textos[i] = tr(b.texto);
        const bool activo = b.hayPincel ? herramienta.hayPincel() && o.modo == b.modo : !herramienta.hayPincel();
        if (activo) elegido = static_cast<int>(i);
    }
    if (Widgets::segmentado(textos, static_cast<int>(std::size(kBotones)), &elegido, 4)) {
        const BotonPincel& b = kBotones[static_cast<std::size_t>(elegido)];
        if (b.hayPincel) herramienta.elegir(b.modo);
        else herramienta.soltar();
    }

    if (herramienta.hayPincel()) {
        const float maximoRadio = std::max(std::max(terreno.ancho(), terreno.largo()) * 0.5f, 1.0f);
        filaDeslizador(tr(Texto::TerrenoPincelRadio), &o.radio, 0.1f, maximoRadio,
                       ImGuiSliderFlags_Logarithmic);
        o.radio = std::clamp(o.radio, 0.1f, maximoRadio);
        const bool conFuerza = o.modo != ModoPincelTerreno::Hueco && o.modo != ModoPincelTerreno::Tapar;
        if (conFuerza) {
            filaDeslizador(tr(Texto::TerrenoPincelFuerza), &o.fuerza, 0.0f, 1.0f);
            filaDeslizador(tr(Texto::TerrenoPincelDureza), &o.dureza, 0.0f, 1.0f);
        }
        if (o.modo == ModoPincelTerreno::Fijar) {
            filaDeslizador(tr(Texto::TerrenoPincelAltura), &o.altura, 0.0f, terreno.alto());
            Widgets::nota("%s", tr(Texto::TerrenoPincelAyudaFijar));
        }
        if (o.modo == ModoPincelTerreno::Hueco) Widgets::nota("%s", tr(Texto::TerrenoPincelAyudaHueco));
        if (o.modo == ModoPincelTerreno::Pintar) {
            o.capa = std::clamp(o.capa, 0, terreno.cantidadCapas() - 1);
            // Lista de las capas con su color, en la columna del valor; con
            // muchas, se desplaza.
            Widgets::etiqueta(tr(Texto::TerrenoPincelCapa));
            const float alturaFila = ImGui::GetFrameHeightWithSpacing();
            const float altoLista =
                alturaFila * static_cast<float>(std::min(terreno.cantidadCapas(), 8)) + estilo.FramePadding.y * 2.0f;
            if (ImGui::BeginChild("##capasPincel", ImVec2(Widgets::anchoValor(), altoLista),
                                  ImGuiChildFlags_Borders)) {
                for (int i = 0; i < terreno.cantidadCapas(); ++i) {
                    const CapaTerreno& capa = terreno.capa(i);
                    ImGui::PushID(i);
                    ImGui::ColorButton("##color", ImVec4(capa.color[0], capa.color[1], capa.color[2], 1.0f),
                                       ImGuiColorEditFlags_NoTooltip);
                    ImGui::SameLine();
                    if (ImGui::Selectable(capa.nombre.c_str(), o.capa == i)) o.capa = i;
                    ImGui::PopID();
                }
            }
            ImGui::EndChild();
        }
        Widgets::nota("%s", tr(Texto::TerrenoPincelAyuda));
    }
    Widgets::terminarSeccion();
}
