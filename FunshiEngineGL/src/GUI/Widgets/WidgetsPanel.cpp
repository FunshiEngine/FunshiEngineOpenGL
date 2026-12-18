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
// Controles de los paneles que no son el Inspector: pestanas, barras de
// panel, buscadores, grupos de botones pegados y filas de listas. Usan la
// misma paleta de grises que las cajas del Inspector (Widgets.cpp).

#include "Widgets.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include <imgui_internal.h>

#include "../Tema/Escala.h"

namespace Widgets {

namespace {

ImVec4 gris(float v, float a = 1.0f) { return ImVec4(v, v, v, a); }

bool temaOscuro() {
    const ImVec4 t = ImGui::GetStyle().Colors[ImGuiCol_Text];
    return t.x * 0.299f + t.y * 0.587f + t.z * 0.114f > 0.5f;
}

ImVec4 acento(float alfa) {
    const ImVec4 a = ImGui::GetStyleColorVec4(ImGuiCol_CheckMark);
    return ImVec4(a.x, a.y, a.z, alfa);
}

ImU32 u32(const ImVec4& c) { return ImGui::GetColorU32(c); }

float redondeoControl() { return Ui::px(3.0f); }

// Lo que el estilo de pestanas cambia fuera de la pila de ImGui (no tiene
// variable de estilo propia) y hay que devolver al terminar.
struct EstiloGuardado {
    ImGuiDir menuVentana = ImGuiDir_Left;
    float cerrarElegida = -1.0f;
    bool activo = false;
};
EstiloGuardado guardado;
constexpr int kColoresPestanas = 10;
constexpr int kMedidasPestanas = 4;

// Dibuja los segmentos y devuelve el indice del apretado (o -1). activo(i)
// dice si el segmento i va con el acento.
float anchoSegmento(const Segmento& s) {
    const ImGuiStyle& estilo = ImGui::GetStyle();
    const float alto = ImGui::GetFrameHeight();
    const float lado = std::round(alto - Ui::px(8.0f));
    const bool conIcono = s.icono != ImTextureID_Invalid;
    const bool conTexto = s.texto != nullptr && s.texto[0] != '\0';
    const float anchoTexto = conTexto ? ImGui::CalcTextSize(s.texto, nullptr, true).x : 0.0f;
    float ancho = estilo.FramePadding.x * 2.0f + anchoTexto;
    if (conIcono) ancho += lado + (conTexto ? Ui::px(6.0f) : 0.0f);
    if (!conTexto) ancho = std::max(ancho, alto + Ui::px(6.0f));
    return ancho;
}

template <typename Activo>
int dibujarSegmentos(const char* id, const Segmento* segmentos, int cantidad, Activo&& activo) {
    if (cantidad <= 0) return -1;
    ImGui::PushID(id);
    ImDrawList* lista = ImGui::GetWindowDrawList();
    const ImGuiStyle& estilo = ImGui::GetStyle();
    const float alto = ImGui::GetFrameHeight();
    const float lado = std::round(alto - Ui::px(8.0f));
    const ImVec2 inicio = ImGui::GetCursorScreenPos();
    const Paleta p = paleta();
    float x = inicio.x;
    int apretado = -1;
    for (int i = 0; i < cantidad; ++i) {
        const Segmento& s = segmentos[i];
        const bool conIcono = s.icono != ImTextureID_Invalid;
        const bool conTexto = s.texto != nullptr && s.texto[0] != '\0';
        const float ancho = anchoSegmento(s);

        ImGui::SetCursorScreenPos(ImVec2(x, inicio.y));
        ImGui::PushID(i);
        if (ImGui::InvisibleButton("##segmento", ImVec2(ancho, alto))) apretado = i;
        const bool encima = ImGui::IsItemHovered();
        if (encima && s.ayuda) ImGui::SetTooltip("%s", s.ayuda);
        ImGui::PopID();

        ImDrawFlags esquinas = ImDrawFlags_RoundCornersNone;
        if (cantidad == 1)
            esquinas = ImDrawFlags_RoundCornersAll;
        else if (i == 0)
            esquinas = ImDrawFlags_RoundCornersLeft;
        else if (i == cantidad - 1)
            esquinas = ImDrawFlags_RoundCornersRight;
        const bool elegido = activo(i);
        const ImVec4 fondo = elegido ? acento(0.85f) : (encima ? p.botonEncima : p.cabecera);
        lista->AddRectFilled(ImVec2(x, inicio.y), ImVec2(x + ancho, inicio.y + alto), u32(fondo),
                             redondeoControl(), esquinas);

        float cx = x + estilo.FramePadding.x;
        if (!conTexto) cx = x + (ancho - lado) * 0.5f;
        if (conIcono) {
            const float y = inicio.y + (alto - lado) * 0.5f;
            lista->AddImage(s.icono, ImVec2(cx, y), ImVec2(cx + lado, y + lado));
            cx += lado + Ui::px(6.0f);
        }
        if (conTexto)
            lista->AddText(ImVec2(cx, inicio.y + estilo.FramePadding.y),
                           ImGui::GetColorU32(ImGuiCol_Text), s.texto,
                           ImGui::FindRenderedTextEnd(s.texto));
        // Una linea de un pixel separa los segmentos.
        x += ancho + 1.0f;
    }
    lista->AddRect(inicio, ImVec2(x - 1.0f, inicio.y + alto), u32(p.borde), redondeoControl());
    ImGui::SetCursorScreenPos(inicio);
    ImGui::Dummy(ImVec2(x - 1.0f - inicio.x, alto));
    ImGui::PopID();
    return apretado;
}

}  // namespace

void comenzarEstiloPestanas() {
    const bool oscuro = temaOscuro();
    const Paleta p = paleta();
    const ImVec4 fondoBarra = oscuro ? gris(0.11f) : gris(0.82f);
    const ImVec4 pestana = oscuro ? gris(0.12f) : gris(0.84f);
    const ImVec4 encima = oscuro ? gris(0.22f) : gris(0.90f);
    ImGui::PushStyleColor(ImGuiCol_TitleBg, fondoBarra);
    ImGui::PushStyleColor(ImGuiCol_TitleBgActive, fondoBarra);
    ImGui::PushStyleColor(ImGuiCol_TitleBgCollapsed, fondoBarra);
    ImGui::PushStyleColor(ImGuiCol_Tab, pestana);
    ImGui::PushStyleColor(ImGuiCol_TabHovered, encima);
    ImGui::PushStyleColor(ImGuiCol_TabSelected, p.ventana);
    ImGui::PushStyleColor(ImGuiCol_TabSelectedOverline, acento(1.0f));
    ImGui::PushStyleColor(ImGuiCol_TabDimmed, pestana);
    ImGui::PushStyleColor(ImGuiCol_TabDimmedSelected, p.ventana);
    ImGui::PushStyleColor(ImGuiCol_TabDimmedSelectedOverline, oscuro ? gris(0.40f) : gris(0.60f));
    ImGui::PushStyleVar(ImGuiStyleVar_TabRounding, Ui::px(3.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_TabBorderSize, 0.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_TabBarOverlineSize, 2.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_TabBarBorderSize, 1.0f);

    // ImGui guarda los colores de la pestana de cada ventana acoplada cuando
    // la ventana hace Begin (DockStyle) y los usa al dibujar el nodo. Los
    // paneles hacen Begin con el tema global, asi que aca se pisan con los de
    // este estilo antes de que el DockSpace dibuje las pestanas.
    const ImGuiCol roles[ImGuiWindowDockStyleCol_COUNT] = {
        ImGuiCol_Text, ImGuiCol_TabHovered, ImGuiCol_Tab, ImGuiCol_TabSelected,
        ImGuiCol_TabSelectedOverline, ImGuiCol_TabDimmed, ImGuiCol_TabDimmedSelected,
        ImGuiCol_TabDimmedSelectedOverline};
    for (ImGuiWindow* ventana : GImGui->Windows) {
        if (!ventana->DockNode) continue;
        for (int i = ImGuiWindowDockStyleCol_TabHovered; i < ImGuiWindowDockStyleCol_COUNT; ++i)
            ventana->DockStyle.Colors[i] = ImGui::GetColorU32(roles[i]);
    }

    ImGuiStyle& estilo = ImGui::GetStyle();
    guardado.menuVentana = estilo.WindowMenuButtonPosition;
    guardado.cerrarElegida = estilo.TabCloseButtonMinWidthSelected;
    guardado.activo = true;
    estilo.WindowMenuButtonPosition = ImGuiDir_None;
    estilo.TabCloseButtonMinWidthSelected = 0.0f;
}

void terminarEstiloPestanas() {
    ImGui::PopStyleVar(kMedidasPestanas);
    ImGui::PopStyleColor(kColoresPestanas);
    if (!guardado.activo) return;
    ImGuiStyle& estilo = ImGui::GetStyle();
    estilo.WindowMenuButtonPosition = guardado.menuVentana;
    estilo.TabCloseButtonMinWidthSelected = guardado.cerrarElegida;
    guardado.activo = false;
}

int banderasNodosDock() {
    return ImGuiDockNodeFlags_NoWindowMenuButton | ImGuiDockNodeFlags_NoCloseButton;
}

void comenzarBarraPanel() {
    ImGuiWindow* ventana = ImGui::GetCurrentWindow();
    const ImGuiStyle& estilo = ImGui::GetStyle();
    const bool oscuro = temaOscuro();
    const float alto = ImGui::GetFrameHeight() + Ui::px(8.0f);
    // La franja va de borde a borde de la ventana, sin el relleno interior.
    const float arriba = ventana->InnerRect.Min.y;
    const ImVec2 minimo(ventana->InnerRect.Min.x, arriba);
    const ImVec2 maximo(ventana->InnerRect.Max.x, arriba + alto);
    ImDrawList* lista = ventana->DrawList;
    lista->AddRectFilled(minimo, maximo, u32(oscuro ? gris(0.185f) : gris(0.88f)));
    lista->AddLine(ImVec2(minimo.x, maximo.y - 1.0f), ImVec2(maximo.x, maximo.y - 1.0f),
                   u32(paleta().borde));
    ImGui::SetCursorScreenPos(
        ImVec2(ImGui::GetCursorScreenPos().x, arriba + (alto - ImGui::GetFrameHeight()) * 0.5f));
    (void)estilo;
}

void terminarBarraPanel() {
    ImGuiWindow* ventana = ImGui::GetCurrentWindow();
    const float alto = ImGui::GetFrameHeight() + Ui::px(8.0f);
    ImGui::SetCursorScreenPos(ImVec2(ventana->DC.CursorStartPos.x,
                                     ventana->InnerRect.Min.y + alto + Ui::px(6.0f)));
    ImGui::Dummy(ImVec2(0.0f, 0.0f));
}

bool campoBuscar(const char* id, char* buffer, size_t tamano, float ancho, const char* pista) {
    const ImVec2 p = ImGui::GetCursorScreenPos();
    if (ancho <= 0.0f) ancho = std::max(1.0f, ImGui::GetContentRegionAvail().x);
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,
                        ImVec2(Ui::px(24.0f), ImGui::GetStyle().FramePadding.y));
    ImGui::SetNextItemWidth(ancho);
    const bool cambio =
        ImGui::InputTextWithHint(id, pista ? pista : "", buffer, tamano);
    ImGui::PopStyleVar();
    const float alto = ImGui::GetFrameHeight();
    const ImVec2 c(p.x + Ui::px(12.0f), p.y + alto * 0.5f - Ui::px(1.0f));
    const ImU32 color = ImGui::GetColorU32(ImGuiCol_TextDisabled);
    ImDrawList* lista = ImGui::GetWindowDrawList();
    const float r = Ui::px(4.5f);
    lista->AddCircle(c, r, color, 0, Ui::px(1.5f));
    const float d = r * 0.71f;
    lista->AddLine(ImVec2(c.x + d, c.y + d), ImVec2(c.x + d + Ui::px(3.5f), c.y + d + Ui::px(3.5f)),
                   color, Ui::px(1.6f));
    return cambio;
}

bool botonMas(const char* id, const char* ayuda) {
    const float alto = ImGui::GetFrameHeight();
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const bool apretado = ImGui::Button(id, ImVec2(alto + Ui::px(10.0f), alto));
    if (ayuda && ImGui::IsItemHovered()) ImGui::SetTooltip("%s", ayuda);
    ImDrawList* lista = ImGui::GetWindowDrawList();
    const ImU32 texto = ImGui::GetColorU32(ImGuiCol_Text);
    const ImVec2 c(p.x + alto * 0.5f, p.y + alto * 0.5f);
    const float brazo = Ui::px(5.0f);
    lista->AddLine(ImVec2(c.x - brazo, c.y), ImVec2(c.x + brazo, c.y), texto, Ui::px(2.0f));
    lista->AddLine(ImVec2(c.x, c.y - brazo), ImVec2(c.x, c.y + brazo), texto, Ui::px(2.0f));
    ImGui::RenderArrow(lista, ImVec2(p.x + alto + Ui::px(1.0f), c.y - Ui::px(3.5f)),
                       ImGui::GetColorU32(ImGuiCol_TextDisabled), ImGuiDir_Down, 0.5f);
    return apretado;
}

bool botonIcono(const char* id, ImTextureID icono, const char* ayuda) {
    const float alto = ImGui::GetFrameHeight();
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const bool apretado = ImGui::Button(id, ImVec2(alto, alto));
    if (ayuda && ImGui::IsItemHovered()) ImGui::SetTooltip("%s", ayuda);
    if (icono != ImTextureID_Invalid) {
        const float m = Ui::px(4.0f);
        ImGui::GetWindowDrawList()->AddImage(icono, ImVec2(p.x + m, p.y + m),
                                             ImVec2(p.x + alto - m, p.y + alto - m));
    }
    return apretado;
}

bool grupoSegmentado(const char* id, const Segmento* segmentos, int cantidad, int* elegido) {
    const int actual = elegido ? *elegido : -1;
    const int apretado =
        dibujarSegmentos(id, segmentos, cantidad, [actual](int i) { return i == actual; });
    if (apretado < 0 || apretado == actual) return false;
    if (elegido) *elegido = apretado;
    return true;
}

float anchoGrupo(const Segmento* segmentos, int cantidad) {
    float ancho = 0.0f;
    for (int i = 0; i < cantidad; ++i) ancho += anchoSegmento(segmentos[i]) + 1.0f;
    return cantidad > 0 ? ancho - 1.0f : 0.0f;
}

int grupoInterruptores(const char* id, const Segmento* segmentos, int cantidad,
                       const bool* activos) {
    return dibujarSegmentos(id, segmentos, cantidad,
                            [activos](int i) { return activos && activos[i]; });
}

float altoFila() { return std::round(ImGui::GetTextLineHeight() + Ui::px(6.0f)); }

void fondoFila(const ImVec2& minimo, const ImVec2& maximo, bool seleccionada, bool encima) {
    ImDrawList* lista = ImGui::GetWindowDrawList();
    if (seleccionada) {
        lista->AddRectFilled(minimo, maximo, u32(acento(0.30f)), redondeoControl());
        lista->AddRectFilled(minimo, ImVec2(minimo.x + Ui::px(2.0f), maximo.y), u32(acento(1.0f)),
                             Ui::px(1.0f));
    } else if (encima) {
        lista->AddRectFilled(minimo, maximo, u32(paleta().cabeceraEncima), redondeoControl());
    }
}

void contenidoFila(const ImVec2& inicio, float alto, ImTextureID icono, const char* texto,
                   const char* extra, float derecha) {
    ImDrawList* lista = ImGui::GetWindowDrawList();
    float x = inicio.x;
    const float lado = std::round(ImGui::GetFontSize() - 1.0f);
    if (icono != ImTextureID_Invalid) {
        const float y = inicio.y + (alto - lado) * 0.5f;
        lista->AddImage(icono, ImVec2(x, y), ImVec2(x + lado, y + lado));
        x += lado + Ui::px(6.0f);
    }
    const float yTexto = inicio.y + (alto - ImGui::GetFontSize()) * 0.5f;
    float limite = derecha - Ui::px(6.0f);
    if (extra && extra[0] != '\0') {
        const ImVec2 t = ImGui::CalcTextSize(extra);
        lista->AddText(ImVec2(derecha - t.x - Ui::px(6.0f), yTexto),
                       ImGui::GetColorU32(ImGuiCol_TextDisabled), extra);
        limite -= t.x + Ui::px(8.0f);
    }
    if (texto && texto[0] != '\0') {
        const char* fin = ImGui::FindRenderedTextEnd(texto);
        const ImVec2 t = ImGui::CalcTextSize(texto, fin);
        ImGui::RenderTextEllipsis(lista, ImVec2(x, yTexto), ImVec2(limite, yTexto + t.y), limite,
                                  texto, fin, &t);
    }
}

ImU32 colorNivel(Nivel nivel) {
    switch (nivel) {
        case Nivel::Aviso: return u32(ImVec4(0.93f, 0.70f, 0.25f, 1.0f));
        case Nivel::Error: return u32(ImVec4(0.90f, 0.33f, 0.30f, 1.0f));
        case Nivel::Info:
        default: return u32(ImVec4(0.55f, 0.65f, 0.80f, 1.0f));
    }
}

void simboloNivel(ImDrawList* lista, const ImVec2& centro, Nivel nivel, float radio) {
    static const char* letras[] = {"i", "!", "x"};
    const char* letra = letras[static_cast<int>(nivel)];
    lista->AddCircleFilled(centro, radio, colorNivel(nivel));
    const ImVec2 t = ImGui::CalcTextSize(letra);
    lista->AddText(ImVec2(std::round(centro.x - t.x * 0.5f), std::round(centro.y - t.y * 0.5f)),
                   IM_COL32(20, 20, 20, 255), letra);
}

ImU32 colorTextoNivel(Nivel nivel) {
    const bool oscuro = temaOscuro();
    switch (nivel) {
        case Nivel::Aviso:
            return u32(oscuro ? ImVec4(0.96f, 0.82f, 0.55f, 1.0f) : ImVec4(0.60f, 0.40f, 0.02f, 1.0f));
        case Nivel::Error:
            return u32(oscuro ? ImVec4(0.95f, 0.62f, 0.60f, 1.0f) : ImVec4(0.70f, 0.16f, 0.14f, 1.0f));
        case Nivel::Info:
        default: return ImGui::GetColorU32(ImGuiCol_Text);
    }
}

int filtrosNivel(const char* id, const int* cantidades, const bool* activos) {
    const Paleta p = paleta();
    const float alto = ImGui::GetFrameHeight();
    const ImVec2 inicio = ImGui::GetCursorScreenPos();
    ImDrawList* lista = ImGui::GetWindowDrawList();
    const float radio = std::floor(alto * 0.27f);
    int apretado = -1;
    float x = inicio.x;
    ImGui::PushID(id);
    for (int i = 0; i < 3; ++i) {
        char numero[16];
        std::snprintf(numero, sizeof(numero), "%d", cantidades[i]);
        const ImVec2 tam = ImGui::CalcTextSize(numero);
        const float ancho = radio * 2.0f + tam.x + Ui::px(16.0f);
        ImGui::SetCursorScreenPos(ImVec2(x, inicio.y));
        ImGui::PushID(i);
        if (ImGui::InvisibleButton("##filtro", ImVec2(ancho, alto))) apretado = i;
        const bool encima = ImGui::IsItemHovered();
        ImGui::PopID();
        const ImDrawFlags esquinas = i == 0 ? ImDrawFlags_RoundCornersLeft
                                     : i == 2 ? ImDrawFlags_RoundCornersRight
                                              : ImDrawFlags_RoundCornersNone;
        const ImVec4 fondo = encima ? p.botonEncima : (activos[i] ? p.boton : p.cabecera);
        lista->AddRectFilled(ImVec2(x, inicio.y), ImVec2(x + ancho, inicio.y + alto), u32(fondo),
                             redondeoControl(), esquinas);
        const float alfa = activos[i] ? 1.0f : 0.35f;
        ImGui::PushStyleVar(ImGuiStyleVar_Alpha, ImGui::GetStyle().Alpha * alfa);
        simboloNivel(lista, ImVec2(x + Ui::px(6.0f) + radio, inicio.y + alto * 0.5f),
                     static_cast<Nivel>(i), radio);
        lista->AddText(ImVec2(x + Ui::px(10.0f) + radio * 2.0f, inicio.y + (alto - tam.y) * 0.5f),
                       ImGui::GetColorU32(ImGuiCol_Text), numero);
        ImGui::PopStyleVar();
        x += ancho + 1.0f;
    }
    lista->AddRect(inicio, ImVec2(x - 1.0f, inicio.y + alto), u32(p.borde), redondeoControl());
    ImGui::PopID();
    ImGui::SetCursorScreenPos(inicio);
    ImGui::Dummy(ImVec2(x - 1.0f - inicio.x, alto));
    return apretado;
}

void insigniaCantidad(ImDrawList* lista, float derecha, float centroY, int cantidad) {
    char numero[16];
    std::snprintf(numero, sizeof(numero), "%d", cantidad);
    const ImVec2 tam = ImGui::CalcTextSize(numero);
    const float alto = tam.y + Ui::px(2.0f);
    const float ancho = std::max(alto * 1.4f, tam.x + Ui::px(12.0f));
    const ImVec2 minimo(derecha - ancho, centroY - alto * 0.5f);
    lista->AddRectFilled(minimo, ImVec2(derecha, centroY + alto * 0.5f),
                         u32(temaOscuro() ? gris(0.32f) : gris(0.74f)), alto * 0.5f);
    lista->AddText(ImVec2(minimo.x + (ancho - tam.x) * 0.5f, centroY - tam.y * 0.5f),
                   ImGui::GetColorU32(ImGuiCol_Text), numero);
}

int migas(const char* id, const char* const* partes, int cantidad, ImTextureID icono,
          float ancho) {
    const Paleta p = paleta();
    const float alto = ImGui::GetFrameHeight();
    const ImVec2 inicio = ImGui::GetCursorScreenPos();
    if (ancho <= 0.0f) ancho = std::max(1.0f, ImGui::GetContentRegionAvail().x);
    ImDrawList* lista = ImGui::GetWindowDrawList();
    const ImVec2 fin(inicio.x + ancho, inicio.y + alto);
    lista->AddRectFilled(inicio, fin, u32(p.campo), redondeoControl());
    lista->AddRect(inicio, fin, u32(p.bordeCampo), redondeoControl());

    ImGui::PushID(id);
    ImGui::PushClipRect(inicio, ImVec2(fin.x - Ui::px(4.0f), fin.y), true);
    float x = inicio.x + Ui::px(6.0f);
    if (icono != ImTextureID_Invalid) {
        const float lado = alto - Ui::px(8.0f);
        const float y = inicio.y + (alto - lado) * 0.5f;
        lista->AddImage(icono, ImVec2(x, y), ImVec2(x + lado, y + lado));
        x += lado + Ui::px(6.0f);
    }
    const ImU32 tenue = ImGui::GetColorU32(ImGuiCol_TextDisabled);
    const ImU32 texto = ImGui::GetColorU32(ImGuiCol_Text);
    const float yTexto = inicio.y + (alto - ImGui::GetFontSize()) * 0.5f;
    int apretada = -1;
    for (int i = 0; i < cantidad; ++i) {
        if (i > 0) {
            ImGui::RenderArrow(lista, ImVec2(x, inicio.y + alto * 0.5f - ImGui::GetFontSize() * 0.3f),
                               tenue, ImGuiDir_Right, 0.55f);
            x += ImGui::GetFontSize() * 0.55f + Ui::px(6.0f);
        }
        const ImVec2 tam = ImGui::CalcTextSize(partes[i]);
        const bool ultima = i == cantidad - 1;
        ImGui::SetCursorScreenPos(ImVec2(x - Ui::px(2.0f), inicio.y));
        ImGui::PushID(i);
        const bool apretado = ImGui::InvisibleButton("##parte", ImVec2(tam.x + Ui::px(4.0f), alto));
        const bool encima = ImGui::IsItemHovered();
        ImGui::PopID();
        if (!ultima && encima)
            lista->AddRectFilled(ImVec2(x - Ui::px(3.0f), inicio.y + Ui::px(3.0f)),
                                 ImVec2(x + tam.x + Ui::px(3.0f), fin.y - Ui::px(3.0f)),
                                 u32(p.botonEncima), redondeoControl());
        lista->AddText(ImVec2(x, yTexto), ultima || encima ? texto : tenue, partes[i]);
        if (apretado && !ultima) apretada = i;
        x += tam.x + Ui::px(8.0f);
    }
    ImGui::PopClipRect();
    ImGui::PopID();
    ImGui::SetCursorScreenPos(inicio);
    ImGui::Dummy(ImVec2(ancho, alto));
    return apretada;
}

void tarjeta(const ImVec2& minimo, const ImVec2& maximo, ImTextureID icono, const char* nombre,
             const char* tipo, bool seleccionada, bool encima, bool abierto, bool activo) {
    const Paleta p = paleta();
    ImDrawList* lista = ImGui::GetWindowDrawList();
    const float ancho = maximo.x - minimo.x;
    const float alto = maximo.y - minimo.y;
    const float r = Ui::px(4.0f);
    const float altoTexto = ImGui::GetTextLineHeight();
    // La parte del icono ocupa lo que dejan las dos lineas de texto.
    const float altoIcono = std::max(1.0f, alto - altoTexto * 2.0f - Ui::px(12.0f));
    lista->AddRectFilled(minimo, maximo, u32(encima ? p.cabecera : p.caja), r);
    lista->AddRectFilled(minimo, ImVec2(maximo.x, minimo.y + altoIcono),
                         u32(encima ? p.cabeceraEncima : p.cabecera), r,
                         ImDrawFlags_RoundCornersTop);
    if (icono != ImTextureID_Invalid) {
        const float lado = std::min(altoIcono - Ui::px(16.0f), ancho - Ui::px(24.0f));
        if (lado > 1.0f) {
            const ImVec2 c(minimo.x + ancho * 0.5f, minimo.y + altoIcono * 0.5f);
            lista->AddImage(icono, ImVec2(c.x - lado * 0.5f, c.y - lado * 0.5f),
                            ImVec2(c.x + lado * 0.5f, c.y + lado * 0.5f));
        }
    }
    const float limite = maximo.x - Ui::px(6.0f);
    const float izquierda = minimo.x + Ui::px(6.0f);
    auto linea = [&](const char* texto, float y, ImU32 color) {
        if (!texto || !*texto) return;
        const ImVec2 tam = ImGui::CalcTextSize(texto);
        const float x = std::max(izquierda, minimo.x + (ancho - tam.x) * 0.5f);
        ImGui::PushStyleColor(ImGuiCol_Text, color);
        ImGui::RenderTextEllipsis(lista, ImVec2(x, y), ImVec2(limite, y + tam.y), limite, texto,
                                  nullptr, &tam);
        ImGui::PopStyleColor();
    };
    const float yNombre = minimo.y + altoIcono + Ui::px(5.0f);
    linea(nombre, yNombre, ImGui::GetColorU32(ImGuiCol_Text));
    linea(tipo, yNombre + altoTexto + Ui::px(1.0f), ImGui::GetColorU32(ImGuiCol_TextDisabled));
    if (abierto || activo) {
        // Indicador superior + punto en esquina superior derecha para archivos
        // actualmente abiertos en el editor (mas intenso en el activo).
        const ImU32 colMarca = u32(acento(activo ? 1.0f : 0.55f));
        lista->AddRectFilled(minimo, ImVec2(maximo.x, minimo.y + Ui::px(activo ? 3.0f : 2.0f)),
                             colMarca, r, ImDrawFlags_RoundCornersTop);
        const float radio = Ui::px(activo ? 4.0f : 3.2f);
        lista->AddCircleFilled(
            ImVec2(maximo.x - Ui::px(7.0f), minimo.y + Ui::px(9.0f)), radio, colMarca);
    }
    const ImU32 colBorde =
        seleccionada ? u32(acento(1.0f)) : (activo ? u32(acento(0.75f)) : u32(p.borde));
    const float grosorBorde = (seleccionada || activo) ? Ui::px(2.0f) : 1.0f;
    lista->AddRect(minimo, maximo, colBorde, r, 0, grosorBorde);
}

void comenzarEstiloMenus() {
    const bool oscuro = temaOscuro();
    ImGui::PushStyleVar(ImGuiStyleVar_PopupRounding, Ui::px(6.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_PopupBorderSize, 1.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, Ui::px(6.0f, 6.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(Ui::px(6.0f), Ui::px(2.0f)));
    ImGui::PushStyleColor(ImGuiCol_PopupBg, oscuro ? gris(0.20f) : gris(0.96f));
    ImGui::PushStyleColor(ImGuiCol_Border, oscuro ? gris(0.07f) : gris(0.70f));
    ImGui::PushStyleColor(ImGuiCol_Separator, oscuro ? gris(0.12f) : gris(0.80f));
    // La opcion abierta de la barra: gris, sin el azul del tema.
    ImGui::PushStyleColor(ImGuiCol_Header, oscuro ? gris(0.27f) : gris(0.80f));
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, oscuro ? gris(0.27f) : gris(0.80f));
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, oscuro ? gris(0.30f) : gris(0.76f));
}

void terminarEstiloMenus() {
    ImGui::PopStyleColor(6);
    ImGui::PopStyleVar(4);
}

bool opcionMenu(const char* texto, ImTextureID icono, const char* atajo, bool marcada,
                bool habilitada) {
    const bool oscuro = temaOscuro();
    const float alto = ImGui::GetTextLineHeight() + Ui::px(10.0f);
    const float lado = ImGui::GetFontSize();
    const float margen = Ui::px(8.0f);
    const ImVec2 tamTexto = ImGui::CalcTextSize(texto, nullptr, true);
    const bool conAtajo = atajo && atajo[0];
    const ImVec2 tamAtajo = conAtajo ? ImGui::CalcTextSize(atajo) : ImVec2(0.0f, 0.0f);
    const float anchoAtajo = conAtajo ? tamAtajo.x + Ui::px(12.0f) : 0.0f;
    const float necesario = margen + lado + Ui::px(8.0f) + tamTexto.x +
                            (conAtajo ? Ui::px(28.0f) + anchoAtajo : Ui::px(12.0f));

    ImGui::BeginDisabled(!habilitada);
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const ImVec4 nada(0.0f, 0.0f, 0.0f, 0.0f);
    ImGui::PushStyleColor(ImGuiCol_Header, nada);
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, nada);
    ImGui::PushStyleColor(ImGuiCol_HeaderActive, nada);
    ImGui::PushID(texto);
    // Reportar solo el ancho intrinseco `necesario` a ItemSize evita que popups
    // con AlwaysAutoResize (BeginPopupContextItem/BeginPopup/BeginMenu)
    // realimenten GetContentRegionAvail() y se estiren hacia la derecha cada
    // frame; SpanAvailWidth expande el area interactiva al ancho del popup.
    const bool elegida = ImGui::Selectable(
        "##opcion", false,
        ImGuiSelectableFlags_SpanAvailWidth | ImGuiSelectableFlags_NoPadWithHalfSpacing,
        ImVec2(necesario, alto));
    ImGui::PopID();
    ImGui::PopStyleColor(3);
    const float ancho = std::max(necesario, ImGui::GetItemRectMax().x - p.x);
    const bool encima = ImGui::IsItemHovered();
    ImDrawList* lista = ImGui::GetWindowDrawList();
    if (encima && habilitada)
        lista->AddRectFilled(p, ImVec2(p.x + ancho, p.y + alto),
                             u32(oscuro ? gris(0.30f) : gris(0.86f)), Ui::px(4.0f));
    const float yTexto = p.y + (alto - ImGui::GetTextLineHeight()) * 0.5f;
    const ImVec2 icono0(p.x + margen, p.y + (alto - lado) * 0.5f);
    if (marcada) {
        ImGui::RenderCheckMark(lista, ImVec2(icono0.x + lado * 0.1f, icono0.y + lado * 0.1f),
                               u32(acento(1.0f)), lado * 0.8f);
    } else if (icono != ImTextureID_Invalid) {
        lista->AddImage(icono, icono0, ImVec2(icono0.x + lado, icono0.y + lado), ImVec2(0, 0),
                        ImVec2(1, 1), ImGui::GetColorU32(ImVec4(1.0f, 1.0f, 1.0f, 0.9f)));
    }
    lista->AddText(ImVec2(icono0.x + lado + Ui::px(8.0f), yTexto), ImGui::GetColorU32(ImGuiCol_Text),
                   texto, ImGui::FindRenderedTextEnd(texto));
    if (conAtajo) {
        const float derecha = p.x + ancho - Ui::px(4.0f);
        lista->AddRectFilled(ImVec2(derecha - anchoAtajo, p.y + Ui::px(3.0f)),
                             ImVec2(derecha, p.y + alto - Ui::px(3.0f)),
                             u32(oscuro ? gris(0.15f) : gris(0.88f)), Ui::px(3.0f));
        lista->AddText(ImVec2(derecha - anchoAtajo + Ui::px(6.0f), yTexto),
                       ImGui::GetColorU32(ImGuiCol_TextDisabled), atajo);
    }
    ImGui::EndDisabled();
    return elegida && habilitada;
}

bool botonPrincipal(const char* texto, const ImVec2& tamano) {
    ImVec2 tam = tamano;
    if (tam.x <= 0.0f) tam.x = ImGui::GetContentRegionAvail().x;
    ImGui::PushStyleColor(ImGuiCol_Button, acento(0.85f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, acento(1.0f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, acento(0.70f));
    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 1.0f, 1.0f, 1.0f));
    const bool apretado = ImGui::Button(texto, tam);
    ImGui::PopStyleColor(4);
    return apretado;
}

bool filaMenu(const char* id, ImTextureID icono, const char* titulo, const char* descripcion) {
    const Paleta p = paleta();
    ImDrawList* lista = ImGui::GetWindowDrawList();
    const ImVec2 inicio = ImGui::GetCursorScreenPos();
    const float ancho = ImGui::GetContentRegionAvail().x;
    const float linea = ImGui::GetTextLineHeight();
    const float alto = std::round(linea * 2.0f + Ui::px(18.0f));
    const bool apretado = ImGui::InvisibleButton(id, ImVec2(ancho, alto));
    const bool encima = ImGui::IsItemHovered();
    const ImVec2 fin(inicio.x + ancho, inicio.y + alto);
    lista->AddRectFilled(inicio, fin, u32(encima ? p.botonEncima : p.cabecera), Ui::px(4.0f));
    lista->AddRect(inicio, fin, u32(p.borde), Ui::px(4.0f));
    const float lado = std::round(linea * 1.6f);
    const float x = inicio.x + Ui::px(12.0f);
    if (icono != ImTextureID_Invalid)
        lista->AddImage(icono, ImVec2(x, inicio.y + (alto - lado) * 0.5f),
                        ImVec2(x + lado, inicio.y + (alto + lado) * 0.5f));
    const float xTexto = x + lado + Ui::px(14.0f);
    const float yTitulo = inicio.y + Ui::px(8.0f);
    lista->AddText(ImVec2(xTexto, yTitulo), ImGui::GetColorU32(ImGuiCol_Text), titulo,
                   ImGui::FindRenderedTextEnd(titulo));
    if (descripcion)
        lista->AddText(ImVec2(xTexto, yTitulo + linea + Ui::px(2.0f)),
                       ImGui::GetColorU32(ImGuiCol_TextDisabled), descripcion);
    ImGui::RenderArrow(lista, ImVec2(fin.x - Ui::px(22.0f), inicio.y + alto * 0.5f - linea * 0.35f),
                       ImGui::GetColorU32(ImGuiCol_TextDisabled), ImGuiDir_Right, 0.7f);
    return apretado;
}

bool tarjetaOpcion(const char* id, const ImVec2& tamano, const char* titulo, const char* texto,
                   bool elegida, ImTextureID imagen) {
    const Paleta p = paleta();
    ImDrawList* lista = ImGui::GetWindowDrawList();
    const ImVec2 a = ImGui::GetCursorScreenPos();
    const bool apretado = ImGui::InvisibleButton(id, tamano);
    const bool encima = ImGui::IsItemHovered();
    const ImVec2 b(a.x + tamano.x, a.y + tamano.y);
    const float redondeo = Ui::px(5.0f);
    const float altoImagen = std::round(tamano.y * 0.50f);
    lista->AddRectFilled(a, b, u32(p.caja), redondeo);
    lista->AddRectFilled(a, ImVec2(b.x, a.y + altoImagen), u32(encima ? p.cabeceraEncima : p.cabecera),
                         redondeo, ImDrawFlags_RoundCornersTop);
    if (imagen != ImTextureID_Invalid) {
        const float lado = std::round(altoImagen * 0.66f);
        const ImVec2 c((a.x + b.x) * 0.5f, a.y + altoImagen * 0.5f);
        lista->AddImage(imagen, ImVec2(c.x - lado * 0.5f, c.y - lado * 0.5f),
                        ImVec2(c.x + lado * 0.5f, c.y + lado * 0.5f));
    }
    lista->AddRect(a, b, u32(elegida ? acento(1.0f) : p.borde), redondeo, 0,
                   elegida ? Ui::px(2.0f) : 1.0f);
    if (elegida) {
        const float r = Ui::px(9.0f);
        const ImVec2 c(b.x - Ui::px(18.0f), a.y + Ui::px(18.0f));
        lista->AddCircleFilled(c, r, u32(acento(1.0f)));
        ImGui::RenderCheckMark(lista, ImVec2(c.x - r * 0.55f, c.y - r * 0.55f), IM_COL32_WHITE,
                               r * 1.1f);
    }
    const float margen = Ui::px(12.0f);
    float y = a.y + altoImagen + Ui::px(10.0f);
    lista->AddText(fuenteNegrita(), ImGui::GetFontSize(), ImVec2(a.x + margen, y),
                   ImGui::GetColorU32(ImGuiCol_Text), titulo);
    y += ImGui::GetTextLineHeight() + Ui::px(8.0f);
    if (texto)
        lista->AddText(nullptr, 0.0f, ImVec2(a.x + margen, y), ImGui::GetColorU32(ImGuiCol_TextDisabled),
                       texto, nullptr, tamano.x - margen * 2.0f);
    return apretado;
}

}  // namespace Widgets
