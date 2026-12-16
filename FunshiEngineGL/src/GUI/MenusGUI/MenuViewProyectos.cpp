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
#include "MenuViewDetalle.h"
#include "../../Configuracion/ProjectPaths.h"
#include "../../FileManager/FileManager.h"
#include "../../Localizacion/Localizacion.h"
#include "../Tema/Escala.h"
#include "../Widgets/Widgets.h"
#include "../../Herramientas/IconosGUI/IconosGUI.h"

#include <cfloat>
#include <cmath>
#include <cstdio>
#include <filesystem>

using Localizacion::Texto;

namespace {

// Fila de la lista de secciones (y de proyectos): fondo de seleccion, icono,
// texto y un dato en gris a la derecha. Devuelve true con el clic.
bool filaLista(const char* id, ImTextureID icono, const char* texto, const char* extra,
               bool elegida, bool habilitada = true) {
    const float alto = std::round(Widgets::altoFila() + Ui::px(4.0f));
    const ImVec2 inicio = ImGui::GetCursorScreenPos();
    const float ancho = ImGui::GetContentRegionAvail().x;
    ImGui::BeginDisabled(!habilitada);
    const bool clic = ImGui::InvisibleButton(id, ImVec2(ancho, alto));
    const bool encima = ImGui::IsItemHovered();
    const ImVec2 fin(inicio.x + ancho, inicio.y + alto);
    Widgets::fondoFila(inicio, fin, elegida, encima && habilitada);
    Widgets::contenidoFila(ImVec2(inicio.x + Ui::px(6.0f), inicio.y), alto, icono, texto, extra,
                           fin.x);
    ImGui::EndDisabled();
    return clic && habilitada;
}

ImU32 conAlfa(ImVec4 c, float alfa) {
    c.w = alfa;
    return ImGui::ColorConvertFloat4ToU32(c);
}

ImU32 mezclar(const ImVec4& a, const ImVec4& b, float t, float alfa = 1.0f) {
    ImVec4 r(a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t, alfa);
    return ImGui::ColorConvertFloat4ToU32(r);
}

// Ilustracion minimalista de escena 2D (plataformas laterales + personaje +
// coleccionable + mini ejes X/Y) en la mitad superior de la tarjeta recien dibujada.
void dibujarEscena2D(bool elegida) {
    const ImVec2 a = ImGui::GetItemRectMin();
    const ImVec2 b = ImGui::GetItemRectMax();
    const float w = b.x - a.x;
    const float h = std::round((b.y - a.y) * 0.50f);
    if (w <= 12.0f || h <= 12.0f) return;

    ImDrawList* dl = ImGui::GetWindowDrawList();
    const Widgets::Paleta pal = Widgets::paleta();
    const ImVec4 txt = ImGui::GetStyleColorVec4(ImGuiCol_Text);
    const ImVec4 acento = ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive);
    const ImVec4 fondo = pal.cabecera;

    const float pad = Ui::px(2.0f);
    dl->PushClipRect(ImVec2(a.x + pad, a.y + pad), ImVec2(b.x - pad, a.y + h - 1.0f), true);

    const auto pt = [&](float nx, float ny) { return ImVec2(a.x + w * nx, a.y + h * ny); };

    // Colinas planas muy suaves al fondo (sensacion de escenario 2D sin ruido).
    const ImU32 colFondo1 = mezclar(fondo, txt, 0.08f, 1.0f);
    const ImU32 colFondo2 = mezclar(fondo, txt, 0.13f, 1.0f);
    const ImVec2 colinaIzq[] = {pt(0.00f, 0.84f), pt(0.18f, 0.54f), pt(0.38f, 0.84f)};
    const ImVec2 colinaDer[] = {pt(0.46f, 0.84f), pt(0.66f, 0.48f), pt(0.90f, 0.84f)};
    dl->AddConvexPolyFilled(colinaIzq, 3, colFondo1);
    dl->AddConvexPolyFilled(colinaDer, 3, colFondo2);

    // Suelo plano inferior y dos plataformas escalonadas.
    const ImU32 colSuelo = mezclar(fondo, txt, 0.28f, 1.0f);
    const ImU32 colBordeSuelo = mezclar(fondo, txt, 0.46f, 1.0f);
    const float ySuelo = a.y + h * 0.80f;
    dl->AddRectFilled(ImVec2(a.x, ySuelo), ImVec2(b.x, a.y + h), colSuelo);
    dl->AddLine(ImVec2(a.x, ySuelo), ImVec2(b.x, ySuelo), colBordeSuelo, Ui::px(1.5f));

    // Plataforma media (izquierda-centro) y plataforma alta (derecha).
    const float radPlat = Ui::px(2.5f);
    const ImVec2 p1a = pt(0.24f, 0.62f), p1b = pt(0.48f, 0.69f);
    const ImVec2 p2a = pt(0.58f, 0.46f), p2b = pt(0.80f, 0.53f);
    dl->AddRectFilled(p1a, p1b, colSuelo, radPlat);
    dl->AddLine(ImVec2(p1a.x + radPlat, p1a.y), ImVec2(p1b.x - radPlat, p1a.y),
                colBordeSuelo, Ui::px(1.5f));
    dl->AddRectFilled(p2a, p2b, colSuelo, radPlat);
    dl->AddLine(ImVec2(p2a.x + radPlat, p2a.y), ImVec2(p2b.x - radPlat, p2a.y),
                colBordeSuelo, Ui::px(1.5f));

    // Personaje 2D minimalista sobre la plataforma media (sombra + cuerpo + cabeza + ojos).
    const float cx = a.x + w * 0.36f;
    const float baseY = p1a.y;
    const float bw = Ui::px(11.0f);
    const float bh = Ui::px(14.0f);
    const float rCabeza = Ui::px(5.2f);
    dl->AddRectFilled(ImVec2(cx - bw * 0.55f, baseY - Ui::px(1.5f)),
                      ImVec2(cx + bw * 0.55f, baseY + Ui::px(1.0f)),
                      conAlfa(fondo, 0.55f), Ui::px(1.0f));
    const ImU32 colCuerpo = elegida ? mezclar(txt, acento, 0.35f, 1.0f) : conAlfa(txt, 0.92f);
    const ImU32 colCabeza = conAlfa(txt, 0.96f);
    const ImU32 colOjo = conAlfa(fondo, 0.95f);
    dl->AddRectFilled(ImVec2(cx - bw * 0.5f, baseY - bh),
                      ImVec2(cx + bw * 0.5f, baseY - Ui::px(1.0f)), colCuerpo, Ui::px(4.0f));
    const ImVec2 centroCabeza(cx, baseY - bh - rCabeza * 0.65f);
    dl->AddCircleFilled(centroCabeza, rCabeza, colCabeza);
    dl->AddCircleFilled(ImVec2(centroCabeza.x + Ui::px(1.2f), centroCabeza.y - Ui::px(0.5f)),
                        Ui::px(1.1f), colOjo);
    dl->AddCircleFilled(ImVec2(centroCabeza.x + Ui::px(3.5f), centroCabeza.y - Ui::px(0.5f)),
                        Ui::px(1.1f), colOjo);

    // Coleccionable / objetivo (rombo brillante) flotando sobre la plataforma alta.
    const ImVec2 gemC(a.x + w * 0.69f, p2a.y - Ui::px(12.0f));
    const float gr = Ui::px(5.5f);
    dl->AddCircleFilled(gemC, gr * 1.55f, conAlfa(acento, 0.22f));
    const ImVec2 rombo[] = {
        ImVec2(gemC.x, gemC.y - gr),
        ImVec2(gemC.x + gr * 0.78f, gemC.y),
        ImVec2(gemC.x, gemC.y + gr),
        ImVec2(gemC.x - gr * 0.78f, gemC.y),
    };
    dl->AddConvexPolyFilled(rombo, 4, conAlfa(acento, 0.95f));
    dl->AddPolyline(rombo, 4, conAlfa(txt, 0.45f), ImDrawFlags_Closed, 1.0f);

    // Mini ejes 2D (X, Y) discretos abajo a la izquierda.
    const ImVec2 orig(a.x + Ui::px(12.0f), ySuelo - Ui::px(8.0f));
    const float eje = Ui::px(11.0f);
    dl->AddLine(orig, ImVec2(orig.x + eje, orig.y), Widgets::colorEje(0), Ui::px(1.5f));
    dl->AddLine(orig, ImVec2(orig.x, orig.y - eje), Widgets::colorEje(1), Ui::px(1.5f));
    dl->AddCircleFilled(orig, Ui::px(1.6f), conAlfa(txt, 0.75f));

    dl->PopClipRect();
}

// Ilustracion minimalista de escena 3D (grilla en perspectiva + montanas low-poly +
// bloque con volumen + personaje con sombra + objetivo lejano + mini ejes X/Y/Z).
void dibujarEscena3D(bool elegida) {
    const ImVec2 a = ImGui::GetItemRectMin();
    const ImVec2 b = ImGui::GetItemRectMax();
    const float w = b.x - a.x;
    const float h = std::round((b.y - a.y) * 0.50f);
    if (w <= 12.0f || h <= 12.0f) return;

    ImDrawList* dl = ImGui::GetWindowDrawList();
    const Widgets::Paleta pal = Widgets::paleta();
    const ImVec4 txt = ImGui::GetStyleColorVec4(ImGuiCol_Text);
    const ImVec4 acento = ImGui::GetStyleColorVec4(ImGuiCol_ButtonActive);
    const ImVec4 fondo = pal.cabecera;

    const float pad = Ui::px(2.0f);
    dl->PushClipRect(ImVec2(a.x + pad, a.y + pad), ImVec2(b.x - pad, a.y + h - 1.0f), true);

    const float yHorizonte = a.y + h * 0.44f;
    const ImVec2 fuga(a.x + w * 0.56f, yHorizonte);

    // Plano del suelo con tono ligeramente distinto al cielo.
    dl->AddRectFilled(ImVec2(a.x, yHorizonte), ImVec2(b.x, a.y + h),
                      mezclar(fondo, txt, 0.05f, 1.0f));

    // Montanas low-poly minimalistas (cara iluminada + cara en sombra) sobre el horizonte.
    const ImU32 colLuzM = mezclar(fondo, txt, 0.22f, 1.0f);
    const ImU32 colSombraM = mezclar(fondo, txt, 0.12f, 1.0f);
    {
        const ImVec2 pico(a.x + w * 0.26f, a.y + h * 0.16f);
        const ImVec2 baseIzq(a.x + w * 0.06f, yHorizonte);
        const ImVec2 cresta(a.x + w * 0.28f, yHorizonte);
        const ImVec2 baseDer(a.x + w * 0.46f, yHorizonte);
        const ImVec2 izq[] = {baseIzq, pico, cresta};
        const ImVec2 der[] = {cresta, pico, baseDer};
        dl->AddConvexPolyFilled(izq, 3, colLuzM);
        dl->AddConvexPolyFilled(der, 3, colSombraM);
    }
    {
        const ImVec2 pico(a.x + w * 0.68f, a.y + h * 0.22f);
        const ImVec2 baseIzq(a.x + w * 0.50f, yHorizonte);
        const ImVec2 cresta(a.x + w * 0.69f, yHorizonte);
        const ImVec2 baseDer(a.x + w * 0.84f, yHorizonte);
        const ImVec2 izq[] = {baseIzq, pico, cresta};
        const ImVec2 der[] = {cresta, pico, baseDer};
        dl->AddConvexPolyFilled(izq, 3, colLuzM);
        dl->AddConvexPolyFilled(der, 3, colSombraM);
    }

    // Grilla 3D en perspectiva hacia el punto de fuga.
    const ImU32 colGrilla = conAlfa(txt, 0.14f);
    dl->AddLine(ImVec2(a.x, yHorizonte), ImVec2(b.x, yHorizonte), conAlfa(txt, 0.22f), 1.0f);
    for (int i = -3; i <= 3; ++i) {
        const float xAbajo = fuga.x + static_cast<float>(i) * (w * 0.21f);
        dl->AddLine(fuga, ImVec2(xAbajo, a.y + h), colGrilla, 1.0f);
    }
    const float filasProf[] = {0.14f, 0.34f, 0.60f, 0.88f};
    for (float t : filasProf) {
        const float y = yHorizonte + (a.y + h - yHorizonte) * t;
        dl->AddLine(ImVec2(a.x, y), ImVec2(b.x, y), conAlfa(txt, 0.08f + t * 0.10f), 1.0f);
    }

    // Cubo 3D alineado en perspectiva de 1 punto hacia el mismo punto de fuga
    // de la grilla (base paralela a las filas horizontales y profundidad hacia `fuga`).
    const auto haciaFuga = [&](ImVec2 p, float d) {
        return ImVec2(p.x + (fuga.x - p.x) * d, p.y + (fuga.y - p.y) * d);
    };
    const float ladoCubo = Ui::px(18.0f);
    const float x0 = a.x + w * 0.72f;
    const float x1 = x0 + ladoCubo;
    const float yBot = a.y + h * 0.81f;
    const float yTop = yBot - ladoCubo;
    const float profCubo = 0.32f;
    const ImVec2 fTL(x0, yTop), fTR(x1, yTop), fBR(x1, yBot), fBL(x0, yBot);
    const ImVec2 bTL = haciaFuga(fTL, profCubo);
    const ImVec2 bTR = haciaFuga(fTR, profCubo);
    const ImVec2 bBL = haciaFuga(fBL, profCubo);
    const ImVec2 bBR = haciaFuga(fBR, profCubo);

    const ImVec2 sombraCubo[] = {
        ImVec2(fBL.x + Ui::px(1.5f), fBL.y + Ui::px(1.0f)),
        ImVec2(fBR.x + Ui::px(3.5f), fBR.y + Ui::px(1.0f)),
        ImVec2(bBR.x + Ui::px(2.5f), bBR.y + Ui::px(1.0f)),
        ImVec2(bBL.x + Ui::px(1.0f), bBL.y + Ui::px(1.0f)),
    };
    dl->AddConvexPolyFilled(sombraCubo, 4, conAlfa(fondo, 0.50f));
    const ImVec2 caraSup[] = {bTL, bTR, fTR, fTL};
    const ImVec2 caraIzq[] = {bTL, fTL, fBL, bBL};
    const ImVec2 caraFrente[] = {fTL, fTR, fBR, fBL};
    dl->AddConvexPolyFilled(caraSup, 4, mezclar(fondo, txt, 0.44f, 1.0f));
    dl->AddConvexPolyFilled(caraIzq, 4, mezclar(fondo, txt, 0.20f, 1.0f));
    dl->AddConvexPolyFilled(caraFrente, 4, mezclar(fondo, txt, 0.31f, 1.0f));
    dl->AddLine(fTL, fTR, conAlfa(txt, 0.22f), 1.0f);
    dl->AddLine(fTL, fBL, conAlfa(txt, 0.18f), 1.0f);

    // Cristal 3D lejano en la linea de profundidad (acento + sombra proyectada).
    const ImVec2 objC(a.x + w * 0.56f, a.y + h * 0.52f);
    const float orad = Ui::px(6.0f);
    dl->AddEllipseFilled(ImVec2(objC.x, objC.y + Ui::px(11.0f)),
                         ImVec2(orad * 0.9f, orad * 0.35f), conAlfa(fondo, 0.50f));
    dl->AddCircleFilled(objC, orad * 1.6f, conAlfa(acento, 0.20f));
    const ImVec2 cristIzq[] = {
        ImVec2(objC.x, objC.y - orad),
        ImVec2(objC.x, objC.y + orad),
        ImVec2(objC.x - orad * 0.72f, objC.y),
    };
    const ImVec2 cristDer[] = {
        ImVec2(objC.x, objC.y - orad),
        ImVec2(objC.x + orad * 0.72f, objC.y),
        ImVec2(objC.x, objC.y + orad),
    };
    dl->AddConvexPolyFilled(cristIzq, 3, mezclar(acento, txt, 0.25f, 0.96f));
    dl->AddConvexPolyFilled(cristDer, 3, conAlfa(acento, 0.78f));

    // Personaje 3D en primer plano (sombra eliptica + cuerpo con sombreado + cabeza).
    const float px = a.x + w * 0.34f;
    const float py = a.y + h * 0.84f;
    const float cw = Ui::px(13.0f);
    const float ch = Ui::px(18.0f);
    const float rCab = Ui::px(6.0f);
    dl->AddEllipseFilled(ImVec2(px + Ui::px(2.0f), py),
                         ImVec2(cw * 0.78f, Ui::px(3.6f)), conAlfa(fondo, 0.62f));
    const ImU32 colCuerpoLuz = elegida ? mezclar(txt, acento, 0.32f, 1.0f) : conAlfa(txt, 0.92f);
    const ImU32 colCuerpoSombra = elegida ? mezclar(acento, fondo, 0.35f, 0.92f)
                                          : mezclar(txt, fondo, 0.32f, 0.95f);
    dl->AddRectFilled(ImVec2(px - cw * 0.5f, py - ch),
                      ImVec2(px + cw * 0.5f, py - Ui::px(1.5f)), colCuerpoLuz, Ui::px(5.0f));
    // Cara derecha sutilmente sombreada para volumen 3D.
    dl->AddRectFilled(ImVec2(px + cw * 0.04f, py - ch + Ui::px(1.0f)),
                      ImVec2(px + cw * 0.5f, py - Ui::px(1.5f)), colCuerpoSombra, Ui::px(4.0f),
                      ImDrawFlags_RoundCornersRight);
    const ImVec2 cCab(px, py - ch - rCab * 0.72f);
    dl->AddCircleFilled(cCab, rCab, conAlfa(txt, 0.96f));
    dl->AddCircleFilled(ImVec2(cCab.x - rCab * 0.25f, cCab.y - rCab * 0.25f),
                        rCab * 0.32f, IM_COL32(255, 255, 255, 55));
    const ImU32 colOjo = conAlfa(fondo, 0.95f);
    dl->AddCircleFilled(ImVec2(cCab.x + Ui::px(1.0f), cCab.y - Ui::px(0.5f)),
                        Ui::px(1.2f), colOjo);
    dl->AddCircleFilled(ImVec2(cCab.x + Ui::px(3.6f), cCab.y - Ui::px(0.5f)),
                        Ui::px(1.2f), colOjo);

    // Mini ejes 3D (X, Y, Z) discretos abajo a la izquierda.
    const ImVec2 orig(a.x + Ui::px(12.0f), a.y + h - Ui::px(10.0f));
    const float eje = Ui::px(11.0f);
    dl->AddLine(orig, ImVec2(orig.x + eje, orig.y), Widgets::colorEje(0), Ui::px(1.5f));
    dl->AddLine(orig, ImVec2(orig.x, orig.y - eje), Widgets::colorEje(1), Ui::px(1.5f));
    dl->AddLine(orig, ImVec2(orig.x + eje * 0.65f, orig.y - eje * 0.50f),
                Widgets::colorEje(2), Ui::px(1.5f));
    dl->AddCircleFilled(orig, Ui::px(1.6f), conAlfa(txt, 0.75f));

    dl->PopClipRect();
}

}  // namespace

void MenuView::renderizarConfigProyecto() {
    // Una ventana con margen: a la izquierda la caja de secciones y "Volver",
    // a la derecha las cajas de la seccion activa.
    const ImVec2 win = ImGui::GetWindowSize();
    const ImVec2 margen = Ui::px(48.0f, 40.0f);
    Widgets::comenzarEstilo();
    const Widgets::Paleta paleta = Widgets::paleta();
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, Ui::px(14.0f, 14.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, Ui::px(6.0f));
    ImGui::PushStyleColor(ImGuiCol_ChildBg, paleta.ventana);
    ImGui::PushStyleColor(ImGuiCol_Border, paleta.borde);
    ImGui::SetCursorPos(margen);
    ImGui::BeginChild("##ventanaConfigProyecto",
                      ImVec2(win.x - margen.x * 2.0f, win.y - margen.y * 2.0f),
                      ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding,
                      ImGuiWindowFlags_NoScrollbar);
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(2);

    // Columna izquierda: secciones.
    const float anchoBarra = Ui::px(270.0f);
    ImGui::BeginChild("##barraSecciones", ImVec2(anchoBarra, 0.0f));
    const MenuModel::SeccionConfig activa = model->getSeccionConfig();
    Widgets::OpcionesCaja opcionesSecciones;
    opcionesSecciones.icono = iconos_ ? iconos_->getIconoCarpeta() : ImTextureID_Invalid;
    opcionesSecciones.sinMenu = true;
    if (Widgets::comenzarCaja(model->traducir(Texto::ConfigProyecto), "##cajaSecciones",
                              opcionesSecciones)
            .abierta) {
        if (filaLista("##seccionCrear", icono("Inspector/cubo.png"),
                      model->traducir(Texto::CrearProyecto), nullptr,
                      activa == MenuModel::SeccionConfig::CrearProyecto))
            model->setSeccionConfig(MenuModel::SeccionConfig::CrearProyecto);
        const std::string cantidad = std::to_string(model->getProyectosDisponibles().size());
        if (filaLista("##seccionProyectos",
                      iconos_ ? iconos_->getIconoCarpeta() : ImTextureID_Invalid,
                      model->traducir(Texto::Proyectos), cantidad.c_str(),
                      activa == MenuModel::SeccionConfig::Proyectos))
            model->setSeccionConfig(MenuModel::SeccionConfig::Proyectos);
        if (filaLista("##seccionImportar", icono("Inspector/prefab-white.png"),
                      model->traducir(Texto::ImportarProyecto), nullptr,
                      activa == MenuModel::SeccionConfig::Importar, true))
            model->setSeccionConfig(MenuModel::SeccionConfig::Importar);
    }
    Widgets::terminarCaja();
    const float altoVolver = ImGui::GetFrameHeight() + Ui::px(8.0f);
    ImGui::SetCursorPosY(std::max(ImGui::GetCursorPosY(), ImGui::GetWindowHeight() - altoVolver));
    if (ImGui::Button(etiqueta(model, Texto::Volver).c_str(), ImVec2(-FLT_MIN, altoVolver))) {
        model->volver();
    }
    ImGui::EndChild();

    // Columna derecha: la seccion activa.
    ImGui::SameLine(0.0f, Ui::px(14.0f));
    ImGui::BeginChild("##panelSeccion", ImVec2(0.0f, 0.0f));
    switch (activa) {
    case MenuModel::SeccionConfig::CrearProyecto:
        renderizarSeccionCrearProyecto();
        break;
    case MenuModel::SeccionConfig::Proyectos:
        renderizarSeccionProyectos();
        break;
    case MenuModel::SeccionConfig::Importar:
        renderizarSeccionImportar();
        break;
    }
    renderizarModalesProyectos();
    ImGui::EndChild();
    ImGui::EndChild();
    Widgets::terminarEstilo();
}

void MenuView::renderizarSeccionCrearProyecto() {
    if (!ubicacionCrearInicializada_) {
        std::snprintf(ubicacionCrearBuffer, sizeof(ubicacionCrearBuffer), "%s",
                      ProjectPaths::directorioProyects().c_str());
        ubicacionCrearInicializada_ = true;
    }

    Widgets::OpcionesCaja opcionesTipo;
    opcionesTipo.icono = icono("Inspector/cubo.png");
    opcionesTipo.sinMenu = true;
    const DimensionProyecto actual = model->getDimensionProyecto();
    if (Widgets::comenzarCaja(model->traducir(Texto::Dimension), "##cajaTipoProyecto", opcionesTipo)
            .abierta) {
        // Tarjetas 2D y 3D lado a lado; la elegida es la que se crea.
        const float espacio = Ui::px(12.0f);
        const float ancho =
            std::min(Ui::px(300.0f), (ImGui::GetContentRegionAvail().x - espacio) * 0.5f);
        const ImVec2 tam(ancho, Ui::px(210.0f));
        if (Widgets::tarjetaOpcion("##tarjeta2D", tam, model->traducir(Texto::Dimension2D),
                                   model->traducir(Texto::Descripcion2D),
                                   actual == DimensionProyecto::DosD))
            model->setDimensionProyecto(DimensionProyecto::DosD);
        dibujarEscena2D(actual == DimensionProyecto::DosD);
        ImGui::SameLine(0.0f, espacio);
        if (Widgets::tarjetaOpcion("##tarjeta3D", tam, model->traducir(Texto::Dimension3D),
                                   model->traducir(Texto::Descripcion3D),
                                   actual == DimensionProyecto::TresD))
            model->setDimensionProyecto(DimensionProyecto::TresD);
        dibujarEscena3D(actual == DimensionProyecto::TresD);
        ImGui::Dummy(ImVec2(0.0f, Ui::px(4.0f)));
        // El tipo no se puede revertir: aviso con su simbolo.
        const ImVec2 p = ImGui::GetCursorScreenPos();
        const float radio = std::round(ImGui::GetTextLineHeight() * 0.40f);
        Widgets::simboloNivel(ImGui::GetWindowDrawList(),
                              ImVec2(p.x + radio + Ui::px(1.0f), p.y + ImGui::GetTextLineHeight() * 0.5f),
                              Widgets::Nivel::Aviso, radio);
        ImGui::SetCursorScreenPos(ImVec2(p.x + radio * 2.0f + Ui::px(8.0f), p.y));
        ImGui::PushTextWrapPos(Widgets::bordeDerecho() - ImGui::GetWindowPos().x);
        ImGui::TextDisabled("%s", model->traducir(Texto::AvisoNoRevertir));
        ImGui::PopTextWrapPos();
    }
    Widgets::terminarCaja();

    Widgets::OpcionesCaja opcionesDatos;
    opcionesDatos.icono = icono("Component-Image/Tag/comp-tag-white.png");
    opcionesDatos.sinMenu = true;
    if (Widgets::comenzarCaja(model->traducir(Texto::DatosDelProyecto), "##cajaDatosProyecto",
                              opcionesDatos)
            .abierta) {
        Widgets::campoTexto(model->traducir(Texto::Nombre), nombreCrearBuffer,
                            sizeof(nombreCrearBuffer));

        // Campo de ubicacion editable + boton para elegir carpeta con el
        // explorador de archivos del sistema.
        Widgets::etiqueta(model->traducir(Texto::Ubicacion));
        const float sep = Ui::px(4.0f);
        const float anchoExplorar =
            ImGui::CalcTextSize("...").x + ImGui::GetStyle().FramePadding.x * 2.0f + Ui::px(10.0f);
        ImGui::SetNextItemWidth(
            std::max(Ui::px(80.0f), Widgets::anchoValor() - anchoExplorar - sep));
        ImGui::InputText("##ubicacionCrear", ubicacionCrearBuffer, sizeof(ubicacionCrearBuffer));
        ImGui::SameLine(0.0f, sep);
        if (ImGui::Button("...##explorarUbicCrear", ImVec2(anchoExplorar, 0.0f))) {
            const std::string elegida = FileManager::seleccionarCarpetaSistema();
            if (!elegida.empty()) {
                std::snprintf(ubicacionCrearBuffer, sizeof(ubicacionCrearBuffer), "%s",
                              elegida.c_str());
            }
        }
        if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("%s", model->traducir(Texto::ElegirCarpeta));
        }

        // Validacion: nombre valido y unico, ubicacion no vacia y carpeta
        // destino libre en disco.
        const std::string nombre = nombreCrearBuffer;
        const std::string ubicacion = ubicacionCrearBuffer;
        const bool vacio = nombre.empty();
        const bool nombreInvalido =
            !vacio && (!ProjectPaths::esNombreValido(nombre) || nombre[0] == '.');
        const bool repetido = !vacio && model->existeProyecto(nombre);
        const bool ubicacionVacia = ubicacion.empty();
        std::string rutaFinal;
        bool carpetaOcupada = false;
        if (!vacio && !nombreInvalido && !ubicacionVacia) {
            rutaFinal = ProjectPaths::directorioProyectoEn(ubicacion, nombre);
            std::error_code ec;
            carpetaOcupada = std::filesystem::exists(rutaFinal, ec);
        }
        const bool esValido =
            !vacio && !nombreInvalido && !repetido && !ubicacionVacia && !carpetaOcupada;

        if (!esValido) {
            const Texto aviso = vacio
                                    ? Texto::NombreVacio
                                    : nombreInvalido
                                          ? Texto::ImportarNombreInvalido
                                          : repetido
                                                ? Texto::NombreRepetido
                                                : ubicacionVacia
                                                      ? Texto::UbicacionInvalida
                                                      : Texto::CarpetaYaExiste;
            Widgets::notaValor(model->traducir(aviso));
        } else if (!rutaFinal.empty()) {
            Widgets::notaValor(rutaFinal.c_str());
        }

        ImGui::Dummy(ImVec2(0.0f, Ui::px(2.0f)));
        const float anchoBoton = Ui::px(160.0f);
        ImGui::SetCursorScreenPos(
            ImVec2(Widgets::bordeDerecho() - anchoBoton, ImGui::GetCursorScreenPos().y));
        ImGui::BeginDisabled(!esValido);
        const bool crear = Widgets::botonPrincipal(
            etiqueta(model, Texto::CrearElProyecto).c_str(),
            ImVec2(anchoBoton, ImGui::GetFrameHeight() + Ui::px(8.0f)));
        ImGui::EndDisabled();
        if (crear && esValido) {
            // La dimension ya esta en el modelo (la tarjeta elegida). Crear
            // registra ubicacion, nombre y la intencion Crear; el gestor crea
            // el proyecto, lo registra en proyectos.json y lo deja seleccionado.
            model->setUbicacionCrearProyecto(ubicacion);
            model->setNombreProyecto(nombre);
            model->setAccionProyecto(MenuModel::AccionProyecto::Crear);
            nombreCrearBuffer[0] = '\0';
        }
    }
    Widgets::terminarCaja();

    // Debajo de "Datos del proyecto" se muestran los ultimos 4 proyectos abiertos
    // (priorizando el proyecto recien creado si corresponde).
    renderizarListaProyectos(model->getProyectosRecientes(), Texto::ProyectosRecientes,
                             Texto::SinProyectosRecientes, "##cajaProyectosCrear", true);
}

void MenuView::renderizarSeccionProyectos() {
    renderizarListaProyectos(model->getProyectosDisponibles(), Texto::Proyectos,
                             Texto::SinProyectos, "##cajaProyectos", true);
}

void MenuView::renderizarListaProyectos(const std::vector<std::string>& proyectos,
                                        Localizacion::Texto titulo,
                                        Localizacion::Texto textoVacio,
                                        const char* idCaja, bool hastaAbajo) {
    Widgets::OpcionesCaja opcionesLista;
    opcionesLista.icono = iconos_ ? iconos_->getIconoCarpeta() : ImTextureID_Invalid;
    opcionesLista.sinMenu = true;
    opcionesLista.hastaAbajo = hastaAbajo;
    const bool abierta =
        Widgets::comenzarCaja(model->traducir(titulo), idCaja, opcionesLista).abierta;
    if (abierta && proyectos.empty()) {
        ImGui::TextDisabled("%s", model->traducir(textoVacio));
    } else if (abierta) {
        const ImTextureID iconoEscena = icono("Inspector/scene-white.png");
        for (size_t i = 0; i < proyectos.size(); i++) {
            const std::string& nombre = proyectos[i];
            const bool seleccionado = (nombre == model->getNombreProyecto());
            const char* dimension =
                model->getDimensionDeProyecto(nombre) == DimensionProyecto::DosD ? "2D" : "3D";
            const std::string& rutaProyecto = model->getRutaDeProyecto(nombre);
            // ID unico por fila (incluye el indice y la caja) para que ninguna
            // fila colisione.
            const std::string id = std::string(idCaja) + "_proyecto" + std::to_string(i);
            if (filaLista(id.c_str(), iconoEscena, nombre.c_str(), dimension, seleccionado)) {
                if (nombre != model->getNombreProyecto()) {
                    model->setNombreProyecto(nombre);
                    model->setAccionProyecto(MenuModel::AccionProyecto::Abrir);
                }
                model->limpiarProyectoARenombrar();
            }
            if (ImGui::IsItemHovered() && !rutaProyecto.empty()) {
                ImGui::SetTooltip("%s", rutaProyecto.c_str());
            }
            // Doble clic: elige el proyecto (lo hizo el primer clic) y entra al
            // editor, igual que "Iniciar estudio".
            if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
                if (nombre != model->getNombreProyecto()) {
                    model->setNombreProyecto(nombre);
                    model->setAccionProyecto(MenuModel::AccionProyecto::Abrir);
                }
                presenter->PedirCierre();
            }
            Widgets::comenzarEstiloMenus();
            if (ImGui::BeginPopupContextItem()) {
                if (Widgets::opcionMenu(etiqueta(model, Texto::AbrirEscenaItem).c_str(),
                                        iconoEscena)) {
                    if (nombre != model->getNombreProyecto()) {
                        model->setNombreProyecto(nombre);
                        model->setAccionProyecto(MenuModel::AccionProyecto::Abrir);
                    }
                    model->limpiarProyectoARenombrar();
                    presenter->PedirCierre();
                    ImGui::CloseCurrentPopup();
                }
                ImGui::Separator();
                if (Widgets::opcionMenu(etiqueta(model, Texto::EditarNombre).c_str(),
                                        icono("Component-Image/Tag/comp-tag-white.png"))) {
                    proyectoRenombrando = nombre;
                    std::memset(nombreRenombrarBuffer, 0,
                                sizeof(nombreRenombrarBuffer));
                    std::strncpy(nombreRenombrarBuffer, nombre.c_str(),
                                 sizeof(nombreRenombrarBuffer) - 1);
                    abrirModalRenombrar = true;
                    ImGui::CloseCurrentPopup();
                }
                if (Widgets::opcionMenu(etiqueta(model, Texto::QuitarDeLaLista).c_str(),
                                        icono("Inspector/prefab-white.png"))) {
                    model->setProyectoADesvincular(nombre);
                    ImGui::CloseCurrentPopup();
                }
                ImGui::Separator();
                if (Widgets::opcionMenu(etiqueta(model, Texto::EliminarProyecto).c_str(),
                                        icono("MenuBar/stop-button-white.png"))) {
                    proyectoEliminando = nombre;
                    abrirModalEliminar = true;
                    ImGui::CloseCurrentPopup();
                }
                ImGui::EndPopup();
            }
            Widgets::terminarEstiloMenus();
        }
    }

    Widgets::terminarCaja();
}

void MenuView::renderizarModalesProyectos() {
    if (abrirModalRenombrar) {
        ImGui::OpenPopup("###RenombrarProyecto");
        abrirModalRenombrar = false;
    }
    if (!proyectoRenombrando.empty() &&
        ImGui::BeginPopupModal(
            Localizacion::etiqueta(Texto::TituloRenombrarProyecto, "###RenombrarProyecto").c_str(), NULL,
                               ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("%s", model->traducir(Texto::Nombre));
        ImGui::InputText("##renombrarProyecto", nombreRenombrarBuffer,
                         sizeof(nombreRenombrarBuffer));
        const bool esValido = nombreRenombrarBuffer[0] != '\0' &&
                              proyectoRenombrando != nombreRenombrarBuffer;
        if (!esValido) {
            ImGui::BeginDisabled();
        }
        const bool confirmado =
            ImGui::Button(etiqueta(model, Texto::Confirmar).c_str(),
                          Ui::px(140, 0)) ||
            (ImGui::IsItemFocused() && ImGui::IsKeyPressed(ImGuiKey_Enter));
        if (!esValido) {
            ImGui::EndDisabled();
        }
        ImGui::SameLine();
        if (ImGui::Button(etiqueta(model, Texto::Volver).c_str(), Ui::px(140, 0))) {
            proyectoRenombrando.clear();
            std::memset(nombreRenombrarBuffer, 0,
                        sizeof(nombreRenombrarBuffer));
            ImGui::CloseCurrentPopup();
        }
        if (confirmado && esValido) {
            model->setProyectoARenombrar(proyectoRenombrando);
            model->setNombreProyecto(nombreRenombrarBuffer);
            proyectoRenombrando.clear();
            std::memset(nombreRenombrarBuffer, 0,
                        sizeof(nombreRenombrarBuffer));
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    if (abrirModalEliminar) {
        ImGui::OpenPopup("###EliminarProyecto");
        abrirModalEliminar = false;
    }
    if (!proyectoEliminando.empty() &&
        ImGui::BeginPopupModal(
            Localizacion::etiqueta(Texto::TituloEliminarProyecto, "###EliminarProyecto").c_str(), NULL,
                               ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("%s", model->traducir(Texto::AvisoEliminar));
        ImGui::TextUnformatted(proyectoEliminando.c_str());
        ImGui::Separator();
        const bool borrarConfirmado =
            ImGui::Button(etiqueta(model, Texto::Eliminar).c_str(), Ui::px(140, 0)) ||
            (ImGui::IsItemFocused() && ImGui::IsKeyPressed(ImGuiKey_Enter));
        ImGui::SameLine();
        if (ImGui::Button(etiqueta(model, Texto::Volver).c_str(), Ui::px(140, 0))) {
            proyectoEliminando.clear();
            ImGui::CloseCurrentPopup();
        }
        if (borrarConfirmado) {
            model->setProyectoAEliminar(proyectoEliminando);
            proyectoEliminando.clear();
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}
