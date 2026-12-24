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
#include "SelectorArchivoProyecto.h"

#include <algorithm>
#include <cctype>
#include <cfloat>
#include <cmath>
#include <filesystem>

#include <imgui.h>

#include "SettingsComponent.h"
#include "../Widgets/Widgets.h"
#include "../../FileManager/FileManager.h"
#include "../../Herramientas/IconosGUI/IconosGUI.h"
#include "../../Localizacion/Localizacion.h"

namespace {

constexpr const char* kPopup = "##elegirArchivo";

std::string minusculas(std::string texto) {
    std::transform(texto.begin(), texto.end(), texto.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return texto;
}

}  // namespace

std::string SelectorArchivoProyecto::extension(const std::string& ruta) {
    return minusculas(std::filesystem::path(ruta).extension().string());
}

void SelectorArchivoProyecto::abrir(const EntornoPanel& entorno, const Filtro& filtro) {
    archivos_.clear();
    filtro_.fill('\0');
    // Se llama justo despues de campoObjeto, con el cursor ya en la fila
    // siguiente: el popup arranca en la columna del valor y cubre el campo y
    // el boton redondo, hasta el borde derecho de la caja.
    const ImVec2 fin = ImGui::GetItemRectMax();
    x_ = std::floor(ImGui::GetCursorScreenPos().x + Widgets::anchoEtiqueta());
    ancho_ = std::max(1.0f, Widgets::bordeDerecho() - x_);
    y_ = fin.y + ImGui::GetStyle().ItemSpacing.y * 0.5f;
    if (entorno.archivos) {
        std::error_code codigo;
        const std::filesystem::path raiz(entorno.archivos->getPathProyect());
        for (std::filesystem::recursive_directory_iterator it(
                 raiz, std::filesystem::directory_options::skip_permission_denied, codigo),
             fin;
             it != fin && archivos_.size() < kMaximo; it.increment(codigo)) {
            if (codigo) break;
            if (!it->is_regular_file(codigo)) continue;
            const std::string ruta = it->path().string();
            if (filtro && !filtro(ruta)) continue;
            std::string relativa =
                std::filesystem::relative(it->path(), raiz, codigo).generic_string();
            if (codigo || relativa.empty()) relativa = it->path().filename().string();
            archivos_.push_back({ruta, relativa});
        }
        std::sort(archivos_.begin(), archivos_.end(),
                  [](const Entrada& a, const Entrada& b) { return a.relativa < b.relativa; });
    }
    ImGui::OpenPopup(kPopup);
}

bool SelectorArchivoProyecto::dibujar(const EntornoPanel& entorno, const std::string& actual,
                                      const Textos& textos, std::string& elegida) {
    ImGui::SetNextWindowPos(ImVec2(x_, y_), ImGuiCond_Appearing);
    const float altoMaximo = ImGui::GetFontSize() * 24.0f;
    // Ancho con tope: el filtro va a todo el ancho y la ventana se ajusta al
    // contenido; sin tope podria crecer hacia la derecha sin fin.
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    const float anchoMaximo = std::max(ancho_, vp ? vp->WorkSize.x * 0.5f : ancho_ * 2.0f);
    ImGui::SetNextWindowSizeConstraints(ImVec2(ancho_, 0.0f), ImVec2(anchoMaximo, altoMaximo));
    // Con pocas filas la lista entra entera: sin barra de desplazamiento, que
    // si no aparece por un pixel de redondeo del autoajuste.
    const float filas = static_cast<float>(archivos_.size() + 2);
    const bool entra = ImGui::GetFrameHeightWithSpacing() + filas * ImGui::GetTextLineHeightWithSpacing() +
                           ImGui::GetStyle().WindowPadding.y * 2.0f <
                       altoMaximo;
    ImGuiWindowFlags banderas = ImGuiWindowFlags_AlwaysAutoResize;
    if (entra) banderas |= ImGuiWindowFlags_NoScrollbar;
    if (!ImGui::BeginPopup(kPopup, banderas)) return false;
    bool eligio = false;
    if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
    ImGui::SetNextItemWidth(-FLT_MIN);
    ImGui::InputTextWithHint("##filtro", textos.pista, filtro_.data(), filtro_.size());
    ImGui::Separator();

    if (textos.ninguno && ImGui::Selectable(textos.ninguno, actual.empty())) {
        elegida.clear();
        eligio = true;
    }

    const std::string filtro = minusculas(filtro_.data());
    const float lado = ImGui::GetFontSize();
    bool alguno = false;
    for (const Entrada& e : archivos_) {
        if (!filtro.empty() && minusculas(e.relativa).find(filtro) == std::string::npos) continue;
        alguno = true;
        ImGui::PushID(e.ruta.c_str());
        const ImVec2 p = ImGui::GetCursorScreenPos();
        if (ImGui::Selectable("##archivo", e.ruta == actual)) {
            elegida = e.ruta;
            eligio = true;
        }
        ImDrawList* lista = ImGui::GetWindowDrawList();
        float x = p.x;
        if (entorno.iconos) {
            const ImTextureID icono = entorno.iconos->getIconoPorExtension(extension(e.ruta));
            if (icono != ImTextureID_Invalid) lista->AddImage(icono, p, ImVec2(p.x + lado, p.y + lado));
            x += lado + ImGui::GetStyle().ItemInnerSpacing.x;
        }
        lista->AddText(ImVec2(x, p.y), ImGui::GetColorU32(ImGuiCol_Text), e.relativa.c_str());
        ImGui::PopID();
    }
    if (!alguno) ImGui::TextDisabled("%s", textos.vacia);
    ImGui::EndPopup();
    return eligio;
}

bool campoArchivo(const EntornoPanel* entorno, const CampoArchivo& campo, const std::string& actual,
                  const SelectorArchivoProyecto::Filtro& filtro, std::string& nueva) {
    static SelectorArchivoProyecto selector;
    static const EntornoPanel vacio{};
    const EntornoPanel& e = entorno ? *entorno : vacio;
    using Localizacion::tr;
    using Localizacion::Texto;

    const std::string nombre = std::filesystem::path(actual).filename().string();
    Widgets::CampoObjeto datos;
    datos.nombre = nombre.c_str();
    datos.nombreVacio = campo.vacio;
    datos.detalle = actual.c_str();
    if (e.iconos && !actual.empty())
        datos.icono = e.iconos->getIconoPorExtension(SelectorArchivoProyecto::extension(actual));
    ImGui::PushID(campo.etiqueta);
    const Widgets::AccionCampoObjeto accion = Widgets::campoObjeto(campo.etiqueta, datos);
    bool cambio = false;
    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ARCHIVO_PATH")) {
            const char* soltada = static_cast<const char*>(payload->Data);
            if (soltada && *soltada && (!filtro || filtro(soltada))) {
                nueva = soltada;
                cambio = true;
            }
        }
        ImGui::EndDragDropTarget();
    }
    if (accion.elegir) selector.abrir(e, filtro);
    SelectorArchivoProyecto::Textos textos;
    textos.pista = tr(Texto::BuscarArchivo);
    textos.vacia = tr(Texto::SinArchivosEnProyecto);
    textos.ninguno = campo.conNinguno ? campo.vacio : nullptr;
    std::string elegida;
    if (selector.dibujar(e, actual, textos, elegida)) {
        nueva = elegida;
        cambio = true;
    }
    ImGui::PopID();
    return cambio && nueva != actual;
}
