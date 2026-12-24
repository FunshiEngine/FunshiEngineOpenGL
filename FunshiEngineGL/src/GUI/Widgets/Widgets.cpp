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
#include "Widgets.h"

#include <cstdarg>

#include <algorithm>
#include <cmath>
#include <cstdio>

#include <imgui_internal.h>

#include "../Tema/Escala.h"

namespace Widgets {

namespace {

ImFont* fuenteTitulo = nullptr;

ImVec4 gris(float v) { return ImVec4(v, v, v, 1.0f); }

bool temaOscuro() {
    const ImVec4 t = ImGui::GetStyle().Colors[ImGuiCol_Text];
    return t.x * 0.299f + t.y * 0.587f + t.z * 0.114f > 0.5f;
}

struct Colores {
    ImU32 cuerpo;
    ImU32 cabecera;
    ImU32 cabeceraEncima;
    ImU32 borde;
    ImU32 texto;
    ImU32 textoTenue;
};

Colores colores() {
    const Paleta p = paleta();
    Colores c;
    c.cuerpo = ImGui::GetColorU32(p.caja);
    c.cabecera = ImGui::GetColorU32(p.cabecera);
    c.cabeceraEncima = ImGui::GetColorU32(p.cabeceraEncima);
    c.borde = ImGui::GetColorU32(p.borde);
    c.texto = ImGui::GetColorU32(ImGuiCol_Text);
    c.textoTenue = ImGui::GetColorU32(ImGuiCol_TextDisabled);
    return c;
}

constexpr int kColoresEstilo = 13;
constexpr int kMedidasEstilo = 7;
int profundidadEstilo = 0;

bool temaEnGrises() {
    const ImVec4 marca = ImGui::GetStyle().Colors[ImGuiCol_CheckMark];
    return std::fabs(marca.x - marca.y) < 0.02f && std::fabs(marca.y - marca.z) < 0.02f;
}

float redondeo() { return Ui::px(4.0f); }
float margenCaja() { return Ui::px(8.0f); }
float margenArribaCaja() { return Ui::px(5.0f); }

// Pila de cajas abiertas. Cada caja separa su dibujo en dos canales: en el 1
// va todo lo que dibuja el panel y en el 0, al cerrar, el fondo y el borde,
// que recien ahi tienen su alto. Un divisor propio por caja permite anidarlas.
struct EstadoCaja {
    ImDrawListSplitter divisor;
    ImDrawList* lista = nullptr;
    ImVec2 inicio;
    float derecha = 0.0f;
    float finCabecera = 0.0f;
    bool abierta = false;
    bool hastaAbajo = false;
    float workMaxAnterior = 0.0f;
    float contenidoMaxAnterior = 0.0f;
};
constexpr int kMaxCajas = 8;
EstadoCaja pilaCajas[kMaxCajas];
int cajasAbiertas = 0;

std::uint64_t totalEdiciones = 0;

// Marca de "cambio durante este arrastre" para las fichas de eje, que no son
// campos de ImGui y por eso no tienen IsItemDeactivatedAfterEdit.
Edicion edicionDeArrastre(ImGuiID id, bool cambio) {
    Edicion e;
    ImGuiStorage* estado = ImGui::GetStateStorage();
    e.cambio = cambio;
    e.empezo = ImGui::IsItemActivated();
    if (cambio) {
        ++totalEdiciones;
        estado->SetBool(id, true);
    }
    if (ImGui::IsItemDeactivated()) {
        e.termino = estado->GetBool(id, false);
        estado->SetBool(id, false);
    }
    return e;
}

Edicion edicionDelItem(bool cambio) {
    Edicion e;
    e.cambio = cambio;
    if (cambio) ++totalEdiciones;
    e.empezo = ImGui::IsItemActivated();
    e.termino = ImGui::IsItemDeactivatedAfterEdit();
    return e;
}

}  // namespace

std::uint64_t contadorEdiciones() noexcept { return totalEdiciones; }
void notificarEdicion() noexcept { ++totalEdiciones; }

void fijarFuenteTitulo(ImFont* fuente) { fuenteTitulo = fuente; }
ImFont* fuenteNegrita() { return fuenteTitulo ? fuenteTitulo : ImGui::GetFont(); }

Paleta paleta() {
    Paleta p;
    if (temaOscuro()) {
        p.ventana = gris(0.155f);
        p.caja = gris(0.205f);
        p.cabecera = gris(0.245f);
        p.cabeceraEncima = gris(0.285f);
        p.borde = gris(0.105f);
        p.campo = gris(0.115f);
        p.campoEncima = gris(0.15f);
        p.campoActivo = gris(0.10f);
        p.bordeCampo = gris(0.075f);
        p.boton = gris(0.27f);
        p.botonEncima = gris(0.33f);
    } else {
        p.ventana = gris(0.93f);
        p.caja = gris(0.97f);
        p.cabecera = gris(0.88f);
        p.cabeceraEncima = gris(0.84f);
        p.borde = gris(0.74f);
        p.campo = gris(1.0f);
        p.campoEncima = gris(0.96f);
        p.campoActivo = gris(0.92f);
        p.bordeCampo = gris(0.78f);
        p.boton = gris(0.85f);
        p.botonEncima = gris(0.80f);
    }
    return p;
}

void comenzarEstilo() {
    const Paleta p = paleta();
    const ImVec4 acento = ImGui::GetStyleColorVec4(ImGuiCol_CheckMark);
    struct Par {
        ImGuiCol rol;
        ImVec4 color;
    };
    const Par pares[] = {
        {ImGuiCol_WindowBg, p.ventana},
        {ImGuiCol_ChildBg, ImVec4(0, 0, 0, 0)},
        {ImGuiCol_FrameBg, p.campo},
        {ImGuiCol_FrameBgHovered, p.campoEncima},
        {ImGuiCol_FrameBgActive, p.campoActivo},
        {ImGuiCol_Border, p.bordeCampo},
        {ImGuiCol_Button, p.boton},
        {ImGuiCol_ButtonHovered, p.botonEncima},
        {ImGuiCol_ButtonActive, ImVec4(acento.x, acento.y, acento.z, 0.85f)},
        {ImGuiCol_HeaderHovered, p.cabeceraEncima},
        {ImGuiCol_Separator, p.borde},
        {ImGuiCol_SliderGrab, temaOscuro() ? gris(0.50f) : gris(0.60f)},
        {ImGuiCol_ScrollbarBg, ImVec4(0, 0, 0, 0)},
    };
    static_assert(sizeof(pares) / sizeof(pares[0]) == kColoresEstilo,
                  "kColoresEstilo debe coincidir con pares");
    for (const Par& par : pares) ImGui::PushStyleColor(par.rol, par.color);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, Ui::px(8.0f, 8.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, Ui::px(6.0f, 3.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, Ui::px(6.0f, 4.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemInnerSpacing, Ui::px(4.0f, 4.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, Ui::px(3.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_IndentSpacing, Ui::px(16.0f));
    ++profundidadEstilo;
}

void terminarEstilo() {
    IM_ASSERT(profundidadEstilo > 0 && "terminarEstilo() sin comenzarEstilo()");
    if (profundidadEstilo <= 0) return;
    ImGui::PopStyleVar(kMedidasEstilo);
    ImGui::PopStyleColor(kColoresEstilo);
    --profundidadEstilo;
}

float ladoIconoCabecera() { return std::round(ImGui::GetFontSize() * 1.4f); }

ImU32 colorEje(int eje) {
    if (temaEnGrises()) {
        static const float grises[3] = {0.78f, 0.55f, 0.34f};
        const float g = grises[std::clamp(eje, 0, 2)];
        return ImGui::GetColorU32(ImVec4(g, g, g, 1.0f));
    }
    static const ImVec4 ejes[3] = {
        ImVec4(0.86f, 0.30f, 0.28f, 1.0f),
        ImVec4(0.42f, 0.72f, 0.22f, 1.0f),
        ImVec4(0.26f, 0.52f, 0.94f, 1.0f),
    };
    return ImGui::GetColorU32(ejes[std::clamp(eje, 0, 2)]);
}

float bordeDerecho() {
    return ImGui::GetCursorScreenPos().x + ImGui::GetContentRegionAvail().x;
}

float anchoEtiqueta() {
    const float fila = std::max(0.0f, bordeDerecho() - ImGui::GetCursorScreenPos().x);
    const float ancho = std::max(Ui::px(70.0f), fila * kProporcionEtiqueta);
    return std::min(ancho, fila * 0.5f);
}

float anchoValor() { return std::max(1.0f, bordeDerecho() - ImGui::GetCursorScreenPos().x); }

void etiqueta(const char* texto) {
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    // La columna del valor empieza en un pixel entero: asi todas las filas
    // alinean sus campos aunque el cursor venga con decimales.
    const float ancho = std::floor(pos.x + anchoEtiqueta()) - pos.x;
    const float alto = ImGui::GetFrameHeight();
    ImGui::Dummy(ImVec2(ancho, alto));
    const char* fin = ImGui::FindRenderedTextEnd(texto);
    const ImVec2 tamano = ImGui::CalcTextSize(texto, fin);
    const float limite = pos.x + ancho - Ui::px(6.0f);
    const float y = pos.y + ImGui::GetStyle().FramePadding.y;
    ImGui::RenderTextEllipsis(ImGui::GetWindowDrawList(), ImVec2(pos.x, y),
                              ImVec2(limite, y + tamano.y), limite, texto, fin, &tamano);
    if (pos.x + tamano.x > limite && ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort))
        ImGui::SetTooltip("%.*s", static_cast<int>(fin - texto), texto);
    ImGui::SameLine(0.0f, 0.0f);
}

Edicion campoFloat(const char* texto, float* valor, float paso, float minimo, float maximo,
                   const char* formato) {
    etiqueta(texto);
    ImGui::PushID(texto);
    ImGui::SetNextItemWidth(anchoValor());
    const bool cambio = ImGui::DragFloat("##valor", valor, paso, minimo, maximo, formato);
    Edicion e = edicionDelItem(cambio);
    ImGui::PopID();
    return e;
}

Edicion campoVector(const char* texto, float* valores, int componentes, float paso, float minimo,
                    float maximo, const char* formato) {
    static const char* letras[4] = {"X", "Y", "Z", "W"};
    componentes = std::clamp(componentes, 1, 4);
    if (texto) etiqueta(texto);
    ImGui::PushID(texto ? texto : "##vector");

    const ImGuiStyle& estilo = ImGui::GetStyle();
    const float separacion = Ui::px(4.0f);
    const float inicio = ImGui::GetCursorScreenPos().x;
    const float fin = bordeDerecho();
    const float total = std::max(1.0f, fin - inicio);
    const float porEje = std::max(1.0f, (total - separacion * (componentes - 1)) / componentes);
    const float alto = ImGui::GetFrameHeight();
    const float ficha = std::min(Ui::px(16.0f), porEje * 0.4f);
    const bool limitado = maximo > minimo;
    ImDrawList* lista = ImGui::GetWindowDrawList();

    Edicion resultado;
    for (int i = 0; i < componentes; ++i) {
        if (i > 0) ImGui::SameLine(0.0f, separacion);
        ImGui::PushID(i);

        // Ficha de color con la letra del eje: arrastrarla cambia el valor
        // igual que arrastrar el campo.
        const ImVec2 p = ImGui::GetCursorScreenPos();
        ImGui::InvisibleButton("##eje", ImVec2(ficha, alto));
        bool cambio = false;
        if (ImGui::IsItemActive() && !ImGui::IsItemActivated() &&
            ImGui::GetIO().MouseDelta.x != 0.0f) {
            float v = valores[i] + ImGui::GetIO().MouseDelta.x * paso;
            if (limitado) v = std::clamp(v, minimo, maximo);
            cambio = v != valores[i];
            valores[i] = v;
        }
        if (ImGui::IsItemHovered() || ImGui::IsItemActive())
            ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeEW);
        resultado |= edicionDeArrastre(ImGui::GetID("##arrastre"), cambio);
        // La ficha se extiende por debajo del campo para tapar sus esquinas
        // redondeadas del lado izquierdo y que ambos se lean como una pieza.
        lista->AddRectFilled(p, ImVec2(p.x + ficha + estilo.FrameRounding + 1.0f, p.y + alto),
                             colorEje(i), estilo.FrameRounding, ImDrawFlags_RoundCornersLeft);
        const ImVec2 tl = ImGui::CalcTextSize(letras[i]);
        lista->AddText(ImVec2(p.x + (ficha - tl.x) * 0.5f, p.y + (alto - tl.y) * 0.5f),
                       IM_COL32(255, 255, 255, 235), letras[i]);

        ImGui::SameLine(0.0f, 0.0f);
        // Cada eje termina en un pixel entero calculado desde el inicio de la
        // fila (el ultimo, en el borde): sin acumular redondeos, las filas
        // quedan alineadas entre si.
        const float finEje = i == componentes - 1
                                 ? fin
                                 : std::floor(inicio + (i + 1) * porEje + i * separacion);
        ImGui::SetNextItemWidth(std::max(1.0f, finEje - ImGui::GetCursorScreenPos().x));
        const bool cambioCampo =
            ImGui::DragFloat("##valor", &valores[i], paso, minimo, maximo, formato);
        resultado |= edicionDelItem(cambioCampo);
        ImGui::PopID();
    }
    ImGui::PopID();
    return resultado;
}

bool casilla(const char* texto, bool* valor) {
    etiqueta(texto);
    ImGui::PushID(texto);
    const bool cambio = ImGui::Checkbox("##valor", valor);
    if (cambio) ++totalEdiciones;
    ImGui::PopID();
    return cambio;
}

Edicion campoEntero(const char* texto, int* valor, float paso, int minimo, int maximo) {
    etiqueta(texto);
    ImGui::PushID(texto);
    ImGui::SetNextItemWidth(anchoValor());
    const bool cambio = ImGui::DragInt("##valor", valor, paso, minimo, maximo);
    const Edicion e = edicionDelItem(cambio);
    ImGui::PopID();
    return e;
}

Edicion campoDeslizador(const char* texto, float* valor, float minimo, float maximo,
                        const char* formato, int banderas) {
    etiqueta(texto);
    ImGui::PushID(texto);
    const float separacion = ImGui::GetStyle().ItemInnerSpacing.x;
    const float inicio = ImGui::GetCursorScreenPos().x;
    const float total = std::max(1.0f, bordeDerecho() - inicio);
    const float anchoNumero = std::min(std::floor(total * 0.35f), Ui::px(64.0f));
    const float anchoBarra = std::max(1.0f, total - anchoNumero - separacion);
    Edicion e;
    ImGui::SetNextItemWidth(anchoBarra);
    e |= edicionDelItem(ImGui::SliderFloat("##barra", valor, minimo, maximo, "",
                                           static_cast<ImGuiSliderFlags>(banderas)));
    ImGui::SameLine(0.0f, 0.0f);
    ImGui::SetCursorScreenPos(
        ImVec2(inicio + anchoBarra + separacion, ImGui::GetCursorScreenPos().y));
    ImGui::SetNextItemWidth(std::max(1.0f, inicio + total - ImGui::GetCursorScreenPos().x));
    const float paso = (maximo - minimo) / 200.0f;
    e |= edicionDelItem(ImGui::DragFloat("##numero", valor, paso, minimo, maximo, formato,
                                         ImGuiSliderFlags_AlwaysClamp));
    ImGui::PopID();
    return e;
}

Edicion campoRango(const char* texto, float* minimo, float* maximo, float paso, float limiteBajo,
                   float limiteAlto, const char* formato) {
    etiqueta(texto);
    ImGui::PushID(texto);
    const float guion = ImGui::CalcTextSize("-").x + Ui::px(8.0f);
    const float inicio = ImGui::GetCursorScreenPos().x;
    const float total = std::max(1.0f, bordeDerecho() - inicio);
    const float cada = std::max(1.0f, std::floor((total - guion) * 0.5f));
    Edicion e;
    ImGui::SetNextItemWidth(cada);
    e |= edicionDelItem(ImGui::DragFloat("##minimo", minimo, paso, limiteBajo, limiteAlto, formato));
    ImGui::SameLine(0.0f, 0.0f);
    ImGui::SetCursorScreenPos(ImVec2(inicio + cada, ImGui::GetCursorScreenPos().y));
    ImGui::AlignTextToFramePadding();
    const float anchoGuion = ImGui::CalcTextSize("-").x;
    ImGui::SetCursorScreenPos(
        ImVec2(inicio + cada + (guion - anchoGuion) * 0.5f, ImGui::GetCursorScreenPos().y));
    ImGui::TextDisabled("-");
    ImGui::SameLine(0.0f, 0.0f);
    ImGui::SetCursorScreenPos(ImVec2(inicio + cada + guion, ImGui::GetCursorScreenPos().y));
    ImGui::SetNextItemWidth(std::max(1.0f, inicio + total - (inicio + cada + guion)));
    e |= edicionDelItem(ImGui::DragFloat("##maximo", maximo, paso, limiteBajo, limiteAlto, formato));
    if (*maximo < *minimo) *maximo = *minimo;
    ImGui::PopID();
    return e;
}

bool campoCombo(const char* texto, int* actual, const char* const* opciones, int cantidad) {
    etiqueta(texto);
    ImGui::PushID(texto);
    ImGui::SetNextItemWidth(anchoValor());
    const bool cambio = ImGui::Combo("##valor", actual, opciones, cantidad);
    if (cambio) ++totalEdiciones;
    ImGui::PopID();
    return cambio;
}

bool campoTexto(const char* texto, char* buffer, size_t tamano, int banderas) {
    etiqueta(texto);
    ImGui::PushID(texto);
    ImGui::SetNextItemWidth(anchoValor());
    const bool cambio = ImGui::InputText("##valor", buffer, tamano, banderas);
    if (cambio) ++totalEdiciones;
    ImGui::PopID();
    return cambio;
}

void nota(const char* formato, ...) {
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
    va_list args;
    va_start(args, formato);
    ImGui::TextWrappedV(formato, args);
    va_end(args);
    ImGui::PopStyleColor();
}

void notaValor(const char* texto) {
    const float borde = bordeDerecho() - ImGui::GetWindowPos().x + ImGui::GetScrollX();
    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + anchoEtiqueta());
    ImGui::PushTextWrapPos(borde);
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled));
    ImGui::TextUnformatted(texto);
    ImGui::PopStyleColor();
    ImGui::PopTextWrapPos();
}

void textoSeleccionable(const char* id, const std::string& texto, float ancho,
                        bool fondoTransparente, const ImVec4* colorTexto) {
    std::string copia = texto;
    const float anchoReal =
        (ancho < 0.0f) ? (std::max)(1.0f, ImGui::GetContentRegionAvail().x) : ancho;

    int coloresExtra = 0;
    int estilosExtra = 0;
    if (fondoTransparente) {
        ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
        ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
        ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
        coloresExtra += 3;
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(0.0f, 0.0f));
        estilosExtra += 2;
    }
    if (colorTexto != nullptr) {
        ImGui::PushStyleColor(ImGuiCol_Text, *colorTexto);
        ++coloresExtra;
    }

    ImGui::SetNextItemWidth(anchoReal);
    ImGui::InputText(id, copia.data(), copia.size() + 1, ImGuiInputTextFlags_ReadOnly);

    if (estilosExtra > 0) ImGui::PopStyleVar(estilosExtra);
    if (coloresExtra > 0) ImGui::PopStyleColor(coloresExtra);

    if (ImGui::BeginPopupContextItem()) {
        if (ImGui::MenuItem("Copiar todo", "Ctrl+C", false, !texto.empty())) {
            ImGui::SetClipboardText(texto.c_str());
        }
        ImGui::EndPopup();
    }
}

void textoMultilineaSeleccionable(const char* id, const std::string& texto,
                                  const ImVec2& tamano, bool fondoTransparente,
                                  const ImVec4* colorTexto, float maxAlto) {
    std::string copia = texto;
    const float anchoReal =
        (tamano.x <= 0.0f) ? (std::max)(1.0f, ImGui::GetContentRegionAvail().x) : tamano.x;

    float altoReal = tamano.y;
    if (altoReal <= 0.0f) {
        const float altoLinea = (std::max)(1.0f, ImGui::GetTextLineHeight());
        const float anchoChar = (std::max)(1.0f, ImGui::CalcTextSize("M").x);
        const float charsPorLinea = (std::max)(16.0f, (anchoReal - Ui::px(16.0f)) / anchoChar);
        int lineas = 1;
        float enLinea = 0.0f;
        for (char c : texto) {
            if (c == '\n') {
                ++lineas;
                enLinea = 0.0f;
            } else {
                enLinea += 1.0f;
                if (enLinea >= charsPorLinea) {
                    ++lineas;
                    enLinea = 0.0f;
                }
            }
        }
        const float padY = fondoTransparente ? Ui::px(2.0f)
                                             : ImGui::GetStyle().FramePadding.y * 2.0f + Ui::px(4.0f);
        const float tope = (std::max)(altoLinea + padY, Ui::px(maxAlto));
        altoReal = std::clamp(lineas * altoLinea + padY, altoLinea + padY, tope);
    }

    int coloresExtra = 0;
    int estilosExtra = 0;
    if (fondoTransparente) {
        ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
        ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
        ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
        coloresExtra += 3;
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);
        estilosExtra += 1;
    }
    if (colorTexto != nullptr) {
        ImGui::PushStyleColor(ImGuiCol_Text, *colorTexto);
        ++coloresExtra;
    }

    ImGui::InputTextMultiline(id, copia.data(), copia.size() + 1, ImVec2(anchoReal, altoReal),
                              ImGuiInputTextFlags_ReadOnly);

    if (estilosExtra > 0) ImGui::PopStyleVar(estilosExtra);
    if (coloresExtra > 0) ImGui::PopStyleColor(coloresExtra);

    if (ImGui::BeginPopupContextItem()) {
        if (ImGui::MenuItem("Copiar todo", "Ctrl+C", false, !texto.empty())) {
            ImGui::SetClipboardText(texto.c_str());
        }
        ImGui::EndPopup();
    }
}

bool ejesBool(const char* texto, bool* x, bool* y, bool* z) {
    bool* ejes[3] = {x, y, z};
    static const char* letras[3] = {"X", "Y", "Z"};
    etiqueta(texto);
    ImGui::PushID(texto);
    bool cambio = false;
    for (int i = 0; i < 3; ++i) {
        if (i > 0) ImGui::SameLine(0.0f, Ui::px(12.0f));
        cambio |= ImGui::Checkbox(letras[i], ejes[i]);
    }
    if (cambio) ++totalEdiciones;
    ImGui::PopID();
    return cambio;
}

Edicion campoColor(const char* texto, float* rgb, bool conHex) {
    etiqueta(texto);
    ImGui::PushID(texto);
    // La muestra es del alto de la fila y un poco mas ancha que alta.
    const float alto = ImGui::GetFrameHeight();
    const ImGuiColorEditFlags base = ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_NoTooltip;
    const bool cambioMuestra =
        ImGui::ColorButton("##muestra", ImVec4(rgb[0], rgb[1], rgb[2], 1.0f), base | ImGuiColorEditFlags_NoBorder,
                           ImVec2(std::round(alto * 1.25f), alto));
    if (cambioMuestra) ImGui::OpenPopup("##selector");
    Edicion e;
    if (ImGui::BeginPopup("##selector")) {
        const bool cambio = ImGui::ColorPicker3("##picker", rgb, base | ImGuiColorEditFlags_DisplayRGB |
                                                                    ImGuiColorEditFlags_DisplayHex);
        e |= edicionDelItem(cambio);
        ImGui::EndPopup();
    }
    if (conHex) {
        ImGui::SameLine(0.0f, Ui::px(4.0f));
        ImGui::SetNextItemWidth(anchoValor());
        const bool cambio = ImGui::ColorEdit3("##hex", rgb, base | ImGuiColorEditFlags_NoSmallPreview |
                                                                ImGuiColorEditFlags_DisplayHex);
        e |= edicionDelItem(cambio);
    }
    ImGui::PopID();
    return e;
}

Edicion campoColor4(const char* texto, float* rgba, bool conHex) {
    etiqueta(texto);
    ImGui::PushID(texto);
    const float alto = ImGui::GetFrameHeight();
    const ImGuiColorEditFlags base = ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_NoTooltip;
    const bool cambioMuestra = ImGui::ColorButton(
        "##muestra", ImVec4(rgba[0], rgba[1], rgba[2], rgba[3]),
        base | ImGuiColorEditFlags_NoBorder | ImGuiColorEditFlags_AlphaPreviewHalf,
        ImVec2(std::round(alto * 1.25f), alto));
    if (cambioMuestra) ImGui::OpenPopup("##selector");
    Edicion e;
    if (ImGui::BeginPopup("##selector")) {
        const bool cambio = ImGui::ColorPicker4(
            "##picker", rgba,
            base | ImGuiColorEditFlags_AlphaBar | ImGuiColorEditFlags_DisplayRGB |
                ImGuiColorEditFlags_DisplayHex);
        e |= edicionDelItem(cambio);
        ImGui::EndPopup();
    }
    if (conHex) {
        ImGui::SameLine(0.0f, Ui::px(4.0f));
        ImGui::SetNextItemWidth(anchoValor());
        const bool cambio = ImGui::ColorEdit4(
            "##hex", rgba, base | ImGuiColorEditFlags_NoSmallPreview | ImGuiColorEditFlags_DisplayHex);
        e |= edicionDelItem(cambio);
    }
    ImGui::PopID();
    return e;
}

int filaBotones(const char* const* textos, int cantidad, bool deshabilitado) {
    if (cantidad <= 0) return -1;
    const float separacion = Ui::px(4.0f);
    const float inicio = ImGui::GetCursorScreenPos().x;
    const float total = std::max(1.0f, bordeDerecho() - inicio);
    const float porBoton = std::max(1.0f, (total - separacion * (cantidad - 1)) / cantidad);
    int apretado = -1;
    ImGui::BeginDisabled(deshabilitado);
    for (int i = 0; i < cantidad; ++i) {
        if (i > 0) ImGui::SameLine(0.0f, separacion);
        const float fin = i == cantidad - 1 ? inicio + total
                                            : std::floor(inicio + (i + 1) * porBoton + i * separacion);
        ImGui::PushID(i);
        if (ImGui::Button(textos[i], ImVec2(std::max(1.0f, fin - ImGui::GetCursorScreenPos().x), 0.0f)))
            apretado = i;
        ImGui::PopID();
    }
    ImGui::EndDisabled();
    return apretado;
}

bool segmentado(const char* const* textos, int cantidad, int* elegido, int columnas, float ancho) {
    if (cantidad <= 0) return false;
    if (columnas <= 0 || columnas > cantidad) columnas = cantidad;
    const ImGuiStyle& estilo = ImGui::GetStyle();
    const float inicio = ImGui::GetCursorScreenPos().x;
    // Sin ancho, el grupo llena la fila; con ancho (barra de herramientas),
    // ocupa solo eso y deja seguir en la misma linea.
    const float total = std::max(1.0f, ancho > 0.0f ? ancho : bordeDerecho() - inicio);
    const float separacion = Ui::px(2.0f);
    const float alto = ImGui::GetFrameHeight();
    bool cambio = false;
    ImGui::PushID("##segmentado");
    for (int i = 0; i < cantidad; ++i) {
        const int columna = i % columnas;
        if (columna > 0) ImGui::SameLine(0.0f, separacion);
        // Cada boton empieza y termina en un pixel entero calculado desde el
        // inicio de la fila, asi las columnas quedan alineadas entre filas.
        const float x0 = std::floor(inicio + columna * (total + separacion) / columnas);
        const float x1 = columna == columnas - 1
                             ? inicio + total
                             : std::floor(inicio + (columna + 1) * (total + separacion) / columnas) - separacion;
        ImGui::SetCursorScreenPos(ImVec2(x0, ImGui::GetCursorScreenPos().y));
        const bool activo = elegido && *elegido == i;
        if (activo) {
            ImGui::PushStyleColor(ImGuiCol_Button, estilo.Colors[ImGuiCol_ButtonActive]);
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, estilo.Colors[ImGuiCol_ButtonActive]);
        }
        ImGui::PushID(i);
        if (ImGui::Button(textos[i], ImVec2(std::max(1.0f, x1 - x0), alto))) {
            if (elegido) *elegido = i;
            cambio = true;
        }
        ImGui::PopID();
        if (activo) ImGui::PopStyleColor(2);
    }
    ImGui::PopID();
    return cambio;
}

AccionCampoObjeto campoObjeto(const char* texto, const CampoObjeto& campo) {
    AccionCampoObjeto accion;
    if (texto) etiqueta(texto);
    ImGui::PushID(texto ? texto : "##objeto");
    ImGuiContext& g = *GImGui;
    const ImGuiStyle& estilo = ImGui::GetStyle();
    const float alto = ImGui::GetFrameHeight();
    const float boton = alto;
    const float separacion = Ui::px(2.0f);
    const float ancho = std::max(1.0f, anchoValor() - boton - separacion);
    const ImVec2 p = ImGui::GetCursorScreenPos();

    ImGui::InvisibleButton("##campo", ImVec2(ancho, alto));
    const ImGuiLastItemData itemCampo = g.LastItemData;
    const bool encima = ImGui::IsItemHovered();
    accion.doble = encima && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left);
    if (encima && campo.detalle && campo.detalle[0]) ImGui::SetTooltip("%s", campo.detalle);

    ImDrawList* lista = ImGui::GetWindowDrawList();
    const ImVec2 q(p.x + ancho, p.y + alto);
    lista->AddRectFilled(p, q, ImGui::GetColorU32(encima ? ImGuiCol_FrameBgHovered : ImGuiCol_FrameBg),
                         estilo.FrameRounding);
    if (estilo.FrameBorderSize > 0.0f)
        lista->AddRect(p, q, ImGui::GetColorU32(ImGuiCol_Border), estilo.FrameRounding, 0,
                       estilo.FrameBorderSize);
    float x = p.x + estilo.FramePadding.x;
    if (campo.icono != ImTextureID_Invalid) {
        const float lado = ImGui::GetFontSize();
        const float y = p.y + (alto - lado) * 0.5f;
        lista->AddImage(campo.icono, ImVec2(x, y), ImVec2(x + lado, y + lado));
        x += lado + Ui::px(4.0f);
    }
    const bool vacio = campo.nombre == nullptr || campo.nombre[0] == '\0';
    const char* mostrar = vacio ? campo.nombreVacio : campo.nombre;
    if (mostrar == nullptr) mostrar = "";
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(vacio ? ImGuiCol_TextDisabled : ImGuiCol_Text));
    const float limite = q.x - estilo.FramePadding.x;
    const float y = p.y + estilo.FramePadding.y;
    ImGui::RenderTextEllipsis(lista, ImVec2(x, y), ImVec2(limite, q.y), limite, mostrar, nullptr, nullptr);
    ImGui::PopStyleColor();

    ImGui::SameLine(0.0f, separacion);
    const ImVec2 b = ImGui::GetCursorScreenPos();
    accion.elegir = ImGui::Button("##elegir", ImVec2(boton, alto));
    // Simbolo de "elegir": un circulo con un punto, como el de Unity.
    const ImVec2 centro(b.x + boton * 0.5f, b.y + alto * 0.5f);
    lista->AddCircle(centro, alto * 0.24f, ImGui::GetColorU32(ImGuiCol_Text), 0, std::max(1.0f, Ui::px(1.3f)));
    lista->AddCircleFilled(centro, alto * 0.09f, ImGui::GetColorU32(ImGuiCol_Text));
    ImGui::PopID();
    g.LastItemData = itemCampo;
    return accion;
}

bool seccion(const char* titulo, bool abiertaPorDefecto) {
    ImGuiTreeNodeFlags banderas = ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_FramePadding;
    if (abiertaPorDefecto) banderas |= ImGuiTreeNodeFlags_DefaultOpen;
    ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0, 0, 0, 0));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 0.0f);
    const bool abierta = ImGui::TreeNodeEx(titulo, banderas);
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();
    return abierta;
}

void terminarSeccion() { ImGui::TreePop(); }

bool botonAncho(const char* texto) {
    const float disponible = anchoValor();
    const float ancho = std::min(disponible, std::max(Ui::px(160.0f), disponible * 0.6f));
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImGui::SetCursorScreenPos(ImVec2(p.x + (disponible - ancho) * 0.5f, p.y));
    return ImGui::Button(texto, ImVec2(ancho, ImGui::GetFrameHeight() + Ui::px(4.0f)));
}

void bloqueIcono(ImTextureID icono) {
    const ImGuiStyle& estilo = ImGui::GetStyle();
    const float lado = ImGui::GetFrameHeight() * 2.0f + estilo.ItemSpacing.y;
    const ImVec2 p = ImGui::GetCursorScreenPos();
    ImDrawList* lista = ImGui::GetWindowDrawList();
    lista->AddRectFilled(p, ImVec2(p.x + lado, p.y + lado), ImGui::GetColorU32(paleta().cabecera), redondeo());
    if (icono != ImTextureID_Invalid) {
        const float m = std::round(lado * 0.2f);
        lista->AddImage(icono, ImVec2(p.x + m, p.y + m), ImVec2(p.x + lado - m, p.y + lado - m));
    }
    ImGui::Dummy(ImVec2(lado, lado));
    ImGui::SameLine(0.0f, Ui::px(8.0f));
}

ResultadoCaja comenzarCaja(const char* titulo, const char* id, const OpcionesCaja& opciones) {
    ResultadoCaja resultado;
    IM_ASSERT(cajasAbiertas < kMaxCajas && "Demasiadas cajas anidadas");
    if (cajasAbiertas >= kMaxCajas) return resultado;

    ImGuiContext& g = *GImGui;
    ImGuiWindow* ventana = ImGui::GetCurrentWindow();
    const ImGuiStyle& estilo = ImGui::GetStyle();
    const Colores c = colores();
    EstadoCaja& caja = pilaCajas[cajasAbiertas++];

    caja.lista = ventana->DrawList;
    caja.inicio = ImGui::GetCursorScreenPos();
    caja.derecha = bordeDerecho();
    caja.divisor.Split(caja.lista, 2);
    caja.divisor.SetCurrentChannel(caja.lista, 1);

    ImGui::PushID(id);
    ImGuiStorage* estado = ImGui::GetStateStorage();
    const ImGuiID idAbierta = ImGui::GetID("##abierta");
    bool abierta = estado->GetBool(idAbierta, opciones.abiertaPorDefecto);
    if (opciones.forzarAbierta) abierta = true;

    const float alto = std::max(ImGui::GetFrameHeight() + Ui::px(6.0f), ladoIconoCabecera() + Ui::px(6.0f));
    const float ancho = std::max(1.0f, caja.derecha - caja.inicio.x);
    ImGui::SetNextItemAllowOverlap();
    const bool pulsada = ImGui::InvisibleButton("##cabecera", ImVec2(ancho, alto));
    const ImGuiLastItemData cabecera = g.LastItemData;
    const bool encima = ImGui::IsItemHovered();
    if (pulsada && !ImGui::IsDragDropActive()) abierta = !abierta;
    estado->SetBool(idAbierta, abierta);
    caja.abierta = abierta;
    caja.hastaAbajo = opciones.hastaAbajo;
    caja.finCabecera = caja.inicio.y + alto;

    // Fondo de la cabecera, debajo de todo.
    caja.divisor.SetCurrentChannel(caja.lista, 0);
    caja.lista->AddRectFilled(caja.inicio, ImVec2(caja.derecha, caja.finCabecera),
                              encima ? c.cabeceraEncima : c.cabecera, redondeo(),
                              abierta ? ImDrawFlags_RoundCornersTop : ImDrawFlags_RoundCornersAll);
    caja.divisor.SetCurrentChannel(caja.lista, 1);

    const float tamanoFuente = ImGui::GetFontSize();
    const float medio = caja.inicio.y + alto * 0.5f;
    float x = caja.inicio.x + margenCaja();
    ImGui::RenderArrow(caja.lista, ImVec2(x, medio - tamanoFuente * 0.5f * 0.7f), c.texto,
                       abierta ? ImGuiDir_Down : ImGuiDir_Right, 0.7f);
    x += tamanoFuente * 0.7f + Ui::px(6.0f);

    if (opciones.icono != ImTextureID_Invalid) {
        const float lado = ladoIconoCabecera();
        caja.lista->AddImage(opciones.icono, ImVec2(x, medio - lado * 0.5f),
                             ImVec2(x + lado, medio + lado * 0.5f));
        x += lado + Ui::px(6.0f);
    }

    if (opciones.activo) {
        // Casilla mas chica que la de las filas, para que entre en la barra.
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, Ui::px(2.0f, 2.0f));
        const float altoCasilla = ImGui::GetFrameHeight();
        ImGui::SetCursorScreenPos(ImVec2(x, medio - altoCasilla * 0.5f));
        resultado.cambioActivo = ImGui::Checkbox("##activo", opciones.activo);
        ImGui::PopStyleVar();
        x += altoCasilla + Ui::px(6.0f);
    }

    // Menu de tres puntos a la derecha (salvo en las cajas que no tienen
    // acciones, donde los puntos no harian nada).
    const float xMenu = opciones.sinMenu ? caja.derecha - Ui::px(6.0f) : caja.derecha - alto;
    if (!opciones.sinMenu) {
        ImGui::SetCursorScreenPos(ImVec2(xMenu, caja.inicio.y));
        resultado.abrirMenu = ImGui::InvisibleButton("##menu", ImVec2(alto, alto));
        if (ImGui::IsItemHovered())
            caja.lista->AddCircleFilled(ImVec2(xMenu + alto * 0.5f, medio), alto * 0.36f,
                                        ImGui::GetColorU32(ImGuiCol_ButtonHovered));
        const float radio = std::max(1.0f, Ui::px(1.5f));
        for (int i = -1; i <= 1; ++i)
            caja.lista->AddCircleFilled(ImVec2(xMenu + alto * 0.5f, medio + i * Ui::px(4.5f)), radio,
                                        c.textoTenue);
    }

    // Titulo en negrita, recortado antes del menu.
    ImGui::PushFont(fuenteTitulo, 0.0f);
    const char* fin = ImGui::FindRenderedTextEnd(titulo);
    const ImVec2 tamano = ImGui::CalcTextSize(titulo, fin);
    const float limite = xMenu - Ui::px(2.0f);
    ImGui::RenderTextEllipsis(caja.lista, ImVec2(x, medio - tamano.y * 0.5f),
                              ImVec2(limite, medio + tamano.y * 0.5f), limite, titulo, fin, &tamano);
    ImGui::PopFont();
    ImGui::PopID();

    ImGui::SetCursorScreenPos(ImVec2(caja.inicio.x, caja.finCabecera + estilo.ItemSpacing.y));
    if (abierta) {
        ImGui::SetCursorScreenPos(ImVec2(caja.inicio.x, caja.finCabecera + margenArribaCaja()));
        ImGui::Indent(margenCaja());
        // El contenido termina un margen antes del borde derecho, tambien para
        // los controles de los paneles que todavia no usan estas funciones.
        caja.workMaxAnterior = ventana->WorkRect.Max.x;
        caja.contenidoMaxAnterior = ventana->ContentRegionRect.Max.x;
        ventana->WorkRect.Max.x = caja.derecha - margenCaja();
        ventana->ContentRegionRect.Max.x = caja.derecha - margenCaja();
    }

    g.LastItemData = cabecera;
    resultado.abierta = abierta;
    return resultado;
}

void terminarCaja() {
    IM_ASSERT(cajasAbiertas > 0 && "terminarCaja() sin comenzarCaja()");
    if (cajasAbiertas <= 0) return;
    EstadoCaja& caja = pilaCajas[--cajasAbiertas];
    ImGuiWindow* ventana = ImGui::GetCurrentWindow();
    const Colores c = colores();

    float fondo = caja.finCabecera;
    if (caja.abierta) {
        ImGui::Unindent(margenCaja());
        ventana->WorkRect.Max.x = caja.workMaxAnterior;
        ventana->ContentRegionRect.Max.x = caja.contenidoMaxAnterior;
        fondo = std::max(caja.finCabecera, ventana->DC.CursorMaxPos.y) + margenArribaCaja();
        if (caja.hastaAbajo) {
            // Hasta el borde visible de la ventana, dejando el margen de abajo
            // y lo que suma el Dummy final: asi no aparece la barra de scroll.
            const ImGuiStyle& estilo = ImGui::GetStyle();
            const float limite = ventana->InnerRect.Max.y - ventana->WindowPadding.y -
                                 Ui::px(2.0f) - estilo.ItemSpacing.y;
            fondo = std::max(fondo, limite);
        }
    }

    caja.divisor.SetCurrentChannel(caja.lista, 0);
    if (caja.abierta)
        caja.lista->AddRectFilled(ImVec2(caja.inicio.x, caja.finCabecera), ImVec2(caja.derecha, fondo),
                                  c.cuerpo, redondeo(), ImDrawFlags_RoundCornersBottom);
    caja.lista->AddRect(caja.inicio, ImVec2(caja.derecha, fondo), c.borde, redondeo());
    caja.divisor.Merge(caja.lista);

    ImGui::SetCursorScreenPos(ImVec2(caja.inicio.x, fondo));
    ImGui::Dummy(ImVec2(0.0f, Ui::px(2.0f)));
}

}  // namespace Widgets
