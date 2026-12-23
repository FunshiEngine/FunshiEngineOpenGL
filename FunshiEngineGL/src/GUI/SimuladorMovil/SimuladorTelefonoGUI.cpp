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
#include "SimuladorTelefonoGUI.h"

#include <algorithm>
#include <cstdio>

#include "../../Localizacion/Localizacion.h"
#include "../../Scenes/Editor/OpcionesVistaEscena.h"
#include "../../Toolchains/GestorToolchains.h"
#include "../Tema/Escala.h"
#include "../Widgets/Widgets.h"

using Localizacion::Texto;

PerfilDispositivoMovil SimuladorTelefonoGUI::perfilActual() const noexcept {
    const auto& lista = SimuladorMovilUtil::perfilesPredefinidos();
    if (indicePerfil_ >= 0 && indicePerfil_ < static_cast<int>(lista.size())) {
        return lista[static_cast<std::size_t>(indicePerfil_)];
    }
    PerfilDispositivoMovil custom;
    custom.id = "custom";
    custom.nombre = "Personalizado";
    custom.anchoHorizontal = std::clamp(anchoPersonalizado_, 240, 3840);
    custom.altoHorizontal = std::clamp(altoPersonalizado_, 240, 2160);
    custom.tieneNotch = false;
    custom.safeHorizontal = {0.0f, 16.0f, 0.0f, 0.0f};
    return custom;
}

float SimuladorTelefonoGUI::renderBarraControles(ImTextureID iconoEscritorio,
                                                  ImTextureID iconoTelefono,
                                                  OpcionesVistaEscena* opcionesVista,
                                                  bool mallaDisponible) {
    const float inicioY = ImGui::GetCursorPosY();
    Widgets::comenzarEstilo();
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(Ui::px(6.0f), Ui::px(3.0f)));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(Ui::px(8.0f), Ui::px(4.0f)));

    const Widgets::Segmento vistas[] = {{iconoEscritorio, "Escritorio", nullptr},
                                        {iconoTelefono, "Telefono", nullptr}};
    int vista = activo_ ? 1 : 0;
    if (Widgets::grupoSegmentado("##vistaEscena", vistas, 2, &vista)) activo_ = vista == 1;

    // Como se dibuja la escena y que ayudas del editor se ven. Entre grupos va
    // un poco mas de aire que entre botones sueltos.
    if (opcionesVista) {
        const float separacionGrupos = Ui::px(14.0f);
        if (mallaDisponible) {
            ImGui::SameLine(0.0f, separacionGrupos);
            const Widgets::Segmento modos[] = {
                {ImTextureID_Invalid, Localizacion::tr(Texto::VistaSombreado),
                 Localizacion::tr(Texto::AyudaVistaSombreado)},
                {ImTextureID_Invalid, Localizacion::tr(Texto::VistaMalla),
                 Localizacion::tr(Texto::AyudaVistaMalla)}};
            int modo = opcionesVista->malla ? 1 : 0;
            if (Widgets::grupoSegmentado("##modoVistaEscena", modos, 2, &modo))
                opcionesVista->malla = modo == 1;
        }
        ImGui::SameLine(0.0f, separacionGrupos);
        const Widgets::Segmento ayudas[] = {
            {ImTextureID_Invalid, Localizacion::tr(Texto::VistaGrilla),
             Localizacion::tr(Texto::AyudaVistaGrilla)},
            {ImTextureID_Invalid, Localizacion::tr(Texto::VistaGizmos),
             Localizacion::tr(Texto::AyudaVistaGizmos)},
            {ImTextureID_Invalid, Localizacion::tr(Texto::VistaEstadisticas),
             Localizacion::tr(Texto::AyudaVistaEstadisticas)}};
        const bool activas[] = {opcionesVista->grilla, opcionesVista->gizmos,
                                opcionesVista->estadisticas};
        const int ayuda = Widgets::grupoInterruptores("##ayudasVistaEscena", ayudas, 3, activas);
        if (ayuda == 0) opcionesVista->grilla = !opcionesVista->grilla;
        if (ayuda == 1) opcionesVista->gizmos = !opcionesVista->gizmos;
        if (ayuda == 2) opcionesVista->estadisticas = !opcionesVista->estadisticas;
    }

    if (activo_) {
        const auto& lista = SimuladorMovilUtil::perfilesPredefinidos();
        const PerfilDispositivoMovil actual = perfilActual();
        ImGui::SameLine();
        ImGui::SetNextItemWidth(210.0f);
        if (ImGui::BeginCombo("##perfilMovil", actual.nombre)) {
            for (int i = 0; i < static_cast<int>(lista.size()); ++i) {
                if (ImGui::Selectable(lista[static_cast<std::size_t>(i)].nombre,
                                      indicePerfil_ == i)) {
                    indicePerfil_ = i;
                }
            }
            if (ImGui::Selectable("Personalizado",
                                  indicePerfil_ == static_cast<int>(lista.size()))) {
                indicePerfil_ = static_cast<int>(lista.size());
            }
            ImGui::EndCombo();
        }

        if (indicePerfil_ == static_cast<int>(lista.size())) {
            ImGui::SameLine();
            ImGui::SetNextItemWidth(68.0f);
            ImGui::DragInt("##wMovil", &anchoPersonalizado_, 10.0f, 240, 3840, "%d");
            ImGui::SameLine();
            ImGui::TextUnformatted("x");
            ImGui::SameLine();
            ImGui::SetNextItemWidth(68.0f);
            ImGui::DragInt("##hMovil", &altoPersonalizado_, 10.0f, 240, 2160, "%d");
        }

        ImGui::SameLine();
        const Widgets::Segmento orientaciones[] = {{ImTextureID_Invalid, "Horizontal", nullptr},
                                                   {ImTextureID_Invalid, "Vertical", nullptr}};
        int orientacion = orientacion_ == OrientacionMovil::Horizontal ? 0 : 1;
        if (Widgets::grupoSegmentado("##orientacionMovil", orientaciones, 2, &orientacion))
            alternarOrientacion();

        ImGui::SameLine();
        const Widgets::Segmento opciones[] = {{ImTextureID_Invalid, "Safe Area", nullptr},
                                              {ImTextureID_Invalid, "Tactil", nullptr}};
        const bool activas[] = {mostrarSafeArea_, simularTactil_};
        const int opcion = Widgets::grupoInterruptores("##opcionesMovil", opciones, 2, activas);
        if (opcion == 0) mostrarSafeArea_ = !mostrarSafeArea_;
        if (opcion == 1) simularTactil_ = !simularTactil_;

        ImGui::SameLine();
        if (ImGui::Button("Dispositivo...")) {
            ImGui::OpenPopup("##popupDispositivoMovil");
        }
        if (ImGui::BeginPopup("##popupDispositivoMovil")) {
            auto& tc = GestorToolchains::global();
            const bool emuOk = !tc.rutaEmulator().empty();
            const bool scrcpyOk = !tc.rutaScrcpy().empty();
            if (ImGui::MenuItem("Iniciar Emulador Android (FunshiPhone_API34)",
                                nullptr, false, emuOk)) {
                std::string err;
                if (!tc.lanzarEmulador(GestorToolchains::kNombreAvdPorDefecto, &err)) {
                    mensajeDispositivo_ = err;
                } else {
                    mensajeDispositivo_ = "Emulador Android lanzado.";
                }
            }
            if (ImGui::MenuItem("Abrir telefono real (scrcpy Apache-2.0)",
                                nullptr, false, scrcpyOk)) {
                std::string err;
                if (!tc.lanzarScrcpy("", &err)) {
                    mensajeDispositivo_ = err;
                } else {
                    mensajeDispositivo_ = "scrcpy lanzado.";
                }
            }
            ImGui::Separator();
            ImGui::TextDisabled(
                "Para instalar y abrir tu juego en el telefono: menu Android -> Exportar y ejecutar.");
            if (!emuOk || !scrcpyOk) {
                ImGui::TextDisabled(
                    "Instala Emulador o scrcpy en Opciones -> Proyectos -> Pruebas y Entorno.");
            }
            ImGui::EndPopup();
        }

        const ResolucionMovil res = resolucionActual();
        ImGui::SameLine();
        ImGui::TextDisabled("%dx%d", res.ancho, res.alto);
        if (!mensajeDispositivo_.empty()) {
            ImGui::SameLine();
            ImGui::TextDisabled("| %s", mensajeDispositivo_.c_str());
        }
    }

    ImGui::PopStyleVar(2);
    Widgets::terminarEstilo();
    return ImGui::GetCursorPosY() - inicioY;
}

RectPantallaSimulada SimuladorTelefonoGUI::dibujarMarcoYTextura(
    ImDrawList* drawList, ImTextureID texturaEscena,
    float areaX, float areaY, float areaW, float areaH) {
    rectPantalla_ = RectPantallaSimulada{};
    if (!drawList || areaW <= 4.0f || areaH <= 4.0f) return rectPantalla_;

    const PerfilDispositivoMovil perfil = perfilActual();
    const ResolucionMovil res = resolucionActual();
    const float bisel = 18.0f;
    rectPantalla_ = SimuladorMovilUtil::ajustarEnContenedor(
        areaX, areaY, areaW, areaH, res.ancho, res.alto, bisel + 10.0f);

    // Fondo oscuro de laboratorio alrededor del telefono.
    drawList->AddRectFilled(ImVec2(areaX, areaY),
                            ImVec2(areaX + areaW, areaY + areaH),
                            IM_COL32(14, 16, 22, 255));

    if (!rectPantalla_.valida()) return rectPantalla_;

    const ImVec2 scrMin(rectPantalla_.x, rectPantalla_.y);
    const ImVec2 scrMax(rectPantalla_.x + rectPantalla_.ancho,
                        rectPantalla_.y + rectPantalla_.alto);
    const ImVec2 chasisMin(scrMin.x - bisel, scrMin.y - bisel);
    const ImVec2 chasisMax(scrMax.x + bisel, scrMax.y + bisel);

    // Sombra y chasis redondeado del smartphone.
    drawList->AddRectFilled(
        ImVec2(chasisMin.x + 4.0f, chasisMin.y + 6.0f),
        ImVec2(chasisMax.x + 4.0f, chasisMax.y + 6.0f),
        IM_COL32(0, 0, 0, 120), 26.0f);
    drawList->AddRectFilled(chasisMin, chasisMax, IM_COL32(28, 32, 42, 255), 24.0f);
    drawList->AddRect(chasisMin, chasisMax, IM_COL32(82, 92, 112, 220), 24.0f, 0, 2.0f);

    // Botones laterales decorativos (volumen / encendido).
    if (orientacion_ == OrientacionMovil::Vertical) {
        drawList->AddRectFilled(
            ImVec2(chasisMax.x, chasisMin.y + 72.0f),
            ImVec2(chasisMax.x + 3.0f, chasisMin.y + 112.0f),
            IM_COL32(95, 105, 125, 255), 2.0f);
    } else {
        drawList->AddRectFilled(
            ImVec2(chasisMin.x + 72.0f, chasisMin.y - 3.0f),
            ImVec2(chasisMin.x + 112.0f, chasisMin.y),
            IM_COL32(95, 105, 125, 255), 2.0f);
    }

    // Pantalla de juego (FBO con UV vertical volteado para OpenGL).
    drawList->AddRectFilled(scrMin, scrMax, IM_COL32(8, 10, 16, 255), 10.0f);
    if (texturaEscena != ImTextureID_Invalid) {
        drawList->AddImageRounded(texturaEscena, scrMin, scrMax,
                                  ImVec2(0.0f, 1.0f), ImVec2(1.0f, 0.0f),
                                  IM_COL32(255, 255, 255, 255), 8.0f);
    }

    // Camara perforada / notch.
    if (perfil.tieneNotch) {
        if (orientacion_ == OrientacionMovil::Vertical) {
            const float cx = (scrMin.x + scrMax.x) * 0.5f;
            const float cy = scrMin.y + 12.0f * rectPantalla_.escala + 4.0f;
            drawList->AddCircleFilled(ImVec2(cx, cy), 5.0f, IM_COL32(18, 20, 26, 255));
            drawList->AddCircle(ImVec2(cx, cy), 5.0f, IM_COL32(70, 82, 104, 220), 0, 1.2f);
        } else {
            const float cx = scrMin.x + 12.0f * rectPantalla_.escala + 4.0f;
            const float cy = (scrMin.y + scrMax.y) * 0.5f;
            drawList->AddCircleFilled(ImVec2(cx, cy), 5.0f, IM_COL32(18, 20, 26, 255));
            drawList->AddCircle(ImVec2(cx, cy), 5.0f, IM_COL32(70, 82, 104, 220), 0, 1.2f);
        }
    }

    // Barra indicadora de gestos inferior.
    const float barraW = std::min(110.0f, rectPantalla_.ancho * 0.28f);
    const float barraX = (scrMin.x + scrMax.x - barraW) * 0.5f;
    const float barraY = scrMax.y - 7.0f;
    drawList->AddRectFilled(ImVec2(barraX, barraY),
                            ImVec2(barraX + barraW, barraY + 3.0f),
                            IM_COL32(215, 225, 245, 140), 2.0f);

    // Guia visual de Safe Area (para validar que el HUD no choque con notch/gestos).
    if (mostrarSafeArea_) {
        const SafeAreaMovil sa = safeAreaActual();
        const ImVec2 saMin(scrMin.x + sa.izquierda * rectPantalla_.escala,
                           scrMin.y + sa.arriba * rectPantalla_.escala);
        const ImVec2 saMax(scrMax.x - sa.derecha * rectPantalla_.escala,
                           scrMax.y - sa.abajo * rectPantalla_.escala);
        drawList->AddRect(saMin, saMax, IM_COL32(76, 224, 255, 120), 4.0f, 0, 1.2f);
    }

    return rectPantalla_;
}

void SimuladorTelefonoGUI::dibujarIndicadorTactil(ImDrawList* drawList) const {
    if (!activo_ || !simularTactil_ || !drawList || !rectPantalla_.valida()) return;
    const ImGuiIO& io = ImGui::GetIO();
    const ResolucionMovil res = resolucionActual();
    float lx = 0.0f;
    float ly = 0.0f;
    if (!SimuladorMovilUtil::mapearPuntoPantalla(
            io.MousePos.x, io.MousePos.y, rectPantalla_, res.ancho, res.alto, lx, ly)) {
        return;
    }
    const bool presionado = io.MouseDown[0];
    const float radio = presionado ? 15.0f : 11.0f;
    const ImU32 relleno =
        presionado ? IM_COL32(76, 224, 255, 110) : IM_COL32(235, 242, 255, 55);
    const ImU32 borde =
        presionado ? IM_COL32(76, 224, 255, 235) : IM_COL32(235, 242, 255, 175);
    drawList->AddCircleFilled(io.MousePos, radio, relleno, 24);
    drawList->AddCircle(io.MousePos, radio, borde, 24, 1.8f);
}
