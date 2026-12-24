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
#include "OverlayEstadisticas.h"

#include <algorithm>
#include <cstdio>

#include <imgui.h>

#include "../../Localizacion/Localizacion.h"
#include "../../Rendering/Estadisticas/EstadisticasCuadro.h"
#include "../Tema/Escala.h"

namespace OverlayEstadisticas {

using Localizacion::Texto;

namespace {

// Miles con separador fino: 1234567 -> "1 234 567".
std::string miles(unsigned long long n) {
    std::string s = std::to_string(n);
    for (int i = static_cast<int>(s.size()) - 3; i > 0; i -= 3) s.insert(static_cast<std::size_t>(i), " ");
    return s;
}

}  // namespace

std::vector<std::string> lineas(const Rendering::EstadisticasCuadro& p) {
    std::vector<std::string> salida;
    const float fps = p.msCuadro > 0.0001f ? 1000.0f / p.msCuadro : 0.0f;
    salida.push_back(Localizacion::formato(Texto::EstadCuadro, p.msCuadro, fps));
    salida.push_back(Localizacion::formato(Texto::EstadDibujo, p.msDibujo, p.llamadasDibujo,
                                           miles(p.triangulos).c_str()));
    salida.push_back(
        Localizacion::formato(Texto::EstadObjetos, p.objetosDibujados, p.totalDescartados()));
    salida.push_back(Localizacion::formato(Texto::EstadSombras, p.mapasSombra, p.mallasEnSombra));
    if (p.mapasSombraReutilizados > 0)
        salida.push_back(
            Localizacion::formato(Texto::EstadSombrasReutilizadas, p.mapasSombraReutilizados));
    salida.push_back(Localizacion::formato(Texto::EstadFisica, p.msFisica, p.fisica.cuerposActivos,
                                           p.fisica.cuerposDormidos, p.fisica.paresFaseAncha));
    if (p.fisica.alTopeSubpasos) salida.push_back(Localizacion::tr(Texto::EstadFisicaAlTope));
    salida.push_back(Localizacion::formato(Texto::EstadOtros, p.llamadasDibujoOtros));
    return salida;
}

void dibujar(ImDrawList* lista, float x, float y, float ancho, float alto) {
    if (!lista || ancho < 40.0f || alto < 40.0f) return;
    const std::vector<std::string> texto =
        lineas(Rendering::Estadisticas::global().promedio());
    const float margen = Ui::px(8.0f);
    const float relleno = Ui::px(6.0f);
    const float altoLinea = ImGui::GetTextLineHeightWithSpacing();
    float anchoTexto = 0.0f;
    for (const std::string& l : texto) anchoTexto = std::max(anchoTexto, ImGui::CalcTextSize(l.c_str()).x);
    const ImVec2 a(x + margen, y + margen);
    const ImVec2 b(a.x + anchoTexto + relleno * 2.0f,
                   a.y + altoLinea * static_cast<float>(texto.size()) + relleno * 2.0f -
                       ImGui::GetStyle().ItemSpacing.y);
    lista->PushClipRect(ImVec2(x, y), ImVec2(x + ancho, y + alto), true);
    lista->AddRectFilled(a, b, IM_COL32(12, 14, 18, 190), Ui::px(4.0f));
    float yl = a.y + relleno;
    for (const std::string& l : texto) {
        lista->AddText(ImVec2(a.x + relleno, yl), IM_COL32(235, 238, 245, 255), l.c_str());
        yl += altoLinea;
    }
    lista->PopClipRect();
}

}  // namespace OverlayEstadisticas
