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
// Helpers de modales estandar y controles complementarios de Widgets.
// Viven en un archivo separado para mantener los modulos de Widgets acotados.

#include "Widgets.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <vector>

#include <imgui_internal.h>

#include "../Tema/Escala.h"

namespace Widgets {

namespace {

bool esTemaOscuro() {
    const ImVec4 t = ImGui::GetStyle().Colors[ImGuiCol_Text];
    return t.x * 0.299f + t.y * 0.587f + t.z * 0.114f > 0.5f;
}

Edicion edicionControl(bool cambio) {
    Edicion e;
    e.cambio = cambio;
    if (cambio) notificarEdicion();
    e.empezo = ImGui::IsItemActivated();
    e.termino = ImGui::IsItemDeactivatedAfterEdit();
    return e;
}

}  // namespace

ImVec4 colorBarraFija() {
    return esTemaOscuro() ? ImVec4(0.115f, 0.115f, 0.115f, 1.0f)
                          : ImVec4(0.84f, 0.84f, 0.84f, 1.0f);
}

float anchoModalEstandar() { return Ui::px(460.0f); }

bool comenzarModal(const char* titulo, bool* abierto, ImGuiWindowFlags flags,
                   const ImVec2& tamanoInicial) {
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    if (vp) {
        ImGui::SetNextWindowPos(vp->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    }
    if (flags & ImGuiWindowFlags_AlwaysAutoResize) {
        // Ancho fijo: los campos de Widgets llegan hasta el borde derecho, y
        // si la ventana se ajustara al contenido tambien a lo ancho crecería
        // un poco en cada cuadro, sin fin. Solo el alto se ajusta, hasta el
        // 90 % de la pantalla.
        const float maxAncho = vp ? vp->WorkSize.x * 0.9f : FLT_MAX;
        const float maxAlto = vp ? vp->WorkSize.y * 0.9f : FLT_MAX;
        const float ancho =
            std::min(tamanoInicial.x > 0.0f ? tamanoInicial.x : anchoModalEstandar(), maxAncho);
        ImGui::SetNextWindowSizeConstraints(ImVec2(ancho, 0.0f), ImVec2(ancho, maxAlto));
    } else if (tamanoInicial.x > 0.0f || tamanoInicial.y > 0.0f) {
        ImGui::SetNextWindowSize(tamanoInicial, ImGuiCond_Appearing);
    }
    comenzarEstilo();
    ImGui::PushStyleColor(ImGuiCol_PopupBg, paleta().ventana);
    if (!ImGui::BeginPopupModal(titulo, abierto, flags)) {
        ImGui::PopStyleColor();
        terminarEstilo();
        return false;
    }
    return true;
}

void terminarModal() {
    ImGui::EndPopup();
    ImGui::PopStyleColor();
    terminarEstilo();
}

Edicion campoDeslizadorEntero(const char* texto, int* valor, int minimo, int maximo,
                              const char* formato) {
    etiqueta(texto);
    ImGui::PushID(texto);
    const float separacion = ImGui::GetStyle().ItemInnerSpacing.x;
    const float inicio = ImGui::GetCursorScreenPos().x;
    const float total = std::max(1.0f, bordeDerecho() - inicio);
    const float anchoNumero = std::min(std::floor(total * 0.35f), Ui::px(64.0f));
    const float anchoBarra = std::max(1.0f, total - anchoNumero - separacion);
    Edicion e;
    ImGui::SetNextItemWidth(anchoBarra);
    e |= edicionControl(ImGui::SliderInt("##barra", valor, minimo, maximo, ""));
    ImGui::SameLine(0.0f, 0.0f);
    ImGui::SetCursorScreenPos(
        ImVec2(inicio + anchoBarra + separacion, ImGui::GetCursorScreenPos().y));
    ImGui::SetNextItemWidth(std::max(1.0f, inicio + total - ImGui::GetCursorScreenPos().x));
    e |= edicionControl(ImGui::DragInt("##numero", valor, 0.25f, minimo, maximo, formato,
                                       ImGuiSliderFlags_AlwaysClamp));
    ImGui::PopID();
    return e;
}

bool campoTextoMultilinea(const char* texto, std::string& valor, float alto) {
    etiqueta(texto);
    ImGui::PushID(texto);
    const float altoReal = alto > 0.0f ? alto : ImGui::GetTextLineHeight() * 3.5f;
    std::vector<char> buffer(valor.size() + 1024, '\0');
    std::copy(valor.begin(), valor.end(), buffer.begin());
    const bool cambio = ImGui::InputTextMultiline("##valor", buffer.data(), buffer.size(),
                                                  ImVec2(anchoValor(), altoReal));
    if (cambio) {
        valor = buffer.data();
        notificarEdicion();
    }
    ImGui::PopID();
    return cambio;
}

void barraProgreso(float fraccion, const char* texto, float ancho) {
    const Paleta p = paleta();
    const float clamped = std::clamp(fraccion, 0.0f, 1.0f);
    const float anchoReal =
        ancho <= 0.0f ? std::max(1.0f, ImGui::GetContentRegionAvail().x) : ancho;
    const float alto = ImGui::GetFrameHeight();
    const ImVec2 inicio = ImGui::GetCursorScreenPos();
    const ImVec2 fin(inicio.x + anchoReal, inicio.y + alto);
    const float r = Ui::px(3.0f);
    ImDrawList* lista = ImGui::GetWindowDrawList();

    lista->AddRectFilled(inicio, fin, ImGui::GetColorU32(p.campo), r);
    if (clamped > 0.001f) {
        const ImVec4 acento = ImGui::GetStyleColorVec4(ImGuiCol_CheckMark);
        const float fillW = std::max(r * 2.0f, anchoReal * clamped);
        const ImVec2 finFill(std::min(fin.x, inicio.x + fillW), fin.y);
        lista->AddRectFilled(inicio, finFill,
                             ImGui::GetColorU32(ImVec4(acento.x, acento.y, acento.z, 0.85f)), r);
    }
    lista->AddRect(inicio, fin, ImGui::GetColorU32(p.bordeCampo), r);
    if (texto && texto[0] != '\0') {
        const ImVec2 tam = ImGui::CalcTextSize(texto);
        const float tx = std::max(inicio.x + Ui::px(6.0f),
                                  inicio.x + (anchoReal - tam.x) * 0.5f);
        const float ty = inicio.y + (alto - tam.y) * 0.5f;
        const float limite = fin.x - Ui::px(6.0f);
        ImGui::RenderTextEllipsis(lista, ImVec2(tx, ty), ImVec2(limite, fin.y), limite, texto,
                                  nullptr, &tam);
    }
    ImGui::Dummy(ImVec2(anchoReal, alto));
}

}  // namespace Widgets
