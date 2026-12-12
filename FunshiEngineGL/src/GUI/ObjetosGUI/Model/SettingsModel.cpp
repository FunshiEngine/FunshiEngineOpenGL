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
#include "SettingsModel.h"

#include "../../../Objetos/GameObject.h"
#include "../../../Objetos/Componentes/Render/Model.h"
#include "../../../Assets/Mallas/AssimpMeshLoader.h"
#include "../../../Localizacion/Localizacion.h"

using Localizacion::Texto;
#include <imgui.h>
#include <algorithm>
#include <cctype>
#include <cfloat>
#include <filesystem>
#include <iostream>
#include <string>

#include "../CambioPanel.h"
#include "../../Widgets/Widgets.h"
#include "../../../FileManager/FileManager.h"
#include "../../../Herramientas/IconosGUI/IconosGUI.h"

SettingsModel::SettingsModel(GameObject* objeto)
    : SettingsComponent(demangle(typeid(Model).name())),
      myModel(objeto ? objeto->getComponent<Model>() : nullptr) {}

namespace {

std::string extensionDe(const std::string& ruta) {
    // Con el punto, como lo espera IconosGUI::getIconoPorExtension.
    std::string ext = std::filesystem::path(ruta).extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return ext;
}

}  // namespace

void SettingsModel::asignarRuta(const std::string& ruta) {
    if (!myModel || ruta == myModel->getPath()) return;
    // Se filtra aqui y no en Model::setPath: el componente guarda cualquier
    // cadena porque todas las rutas se serializan, y el formato solo importa
    // al elegir el archivo que se va a cargar.
    if (!AssimpMeshLoader::puedeLeerFormato(ruta)) {
        std::cerr << "[Model] archivo no es un formato 3D que Assimp "
                     "pueda importar; ruta sin asignar: "
                  << ruta << std::endl;
        return;
    }
    auto buscar = CambioPanel::localizador(
        contexto_.editor, contexto_.objeto, myModel,
        [](GameObject* o) -> Component* { return o->getComponent<Model>(); });
    const std::string anterior = myModel->getPath();
    auto fijar = [buscar](const std::string& valor) {
        if (Model* m = dynamic_cast<Model*>(buscar())) m->setPath(valor);
    };
    CambioPanel::ejecutar(contexto_.editor, "Cambiar la malla",
                          [fijar, ruta]() { fijar(ruta); },
                          [fijar, anterior]() { fijar(anterior); });
}

void SettingsModel::buscarModelos() {
    modelos_.clear();
    if (!contexto_.archivos) return;
    std::error_code codigo;
    const std::filesystem::path raiz(contexto_.archivos->getPathProyect());
    constexpr size_t kMaximo = 500;
    for (std::filesystem::recursive_directory_iterator it(
             raiz, std::filesystem::directory_options::skip_permission_denied, codigo),
         fin;
         it != fin && modelos_.size() < kMaximo; it.increment(codigo)) {
        if (codigo) break;
        if (!it->is_regular_file(codigo)) continue;
        const std::string ruta = it->path().string();
        if (!AssimpMeshLoader::puedeLeerFormato(ruta)) continue;
        std::string relativa = std::filesystem::relative(it->path(), raiz, codigo).generic_string();
        if (codigo || relativa.empty()) relativa = it->path().filename().string();
        modelos_.push_back({ruta, relativa});
    }
    std::sort(modelos_.begin(), modelos_.end(),
              [](const Entrada& a, const Entrada& b) { return a.relativa < b.relativa; });
}

void SettingsModel::showDataComponent() {
    if (!myModel) return;
    using Localizacion::tr;
    const std::string& ruta = myModel->getPath();
    const std::string nombre = std::filesystem::path(ruta).filename().string();

    Widgets::CampoObjeto campo;
    campo.nombre = nombre.c_str();
    campo.nombreVacio = tr(Texto::NingunModelo);
    campo.detalle = ruta.c_str();
    if (contexto_.iconos && !ruta.empty())
        campo.icono = contexto_.iconos->getIconoPorExtension(extensionDe(ruta));
    const Widgets::AccionCampoObjeto accion = Widgets::campoObjeto(tr(Texto::Malla), campo);

    // Se puede soltar un archivo del explorador sobre el campo.
    if (ImGui::BeginDragDropTarget()) {
        if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ARCHIVO_PATH")) {
            if (payload->Data) asignarRuta(static_cast<const char*>(payload->Data));
        }
        ImGui::EndDragDropTarget();
    }

    // El boton de la derecha abre la lista de modelos del proyecto.
    if (accion.elegir) {
        buscarModelos();
        filtro_.fill('\0');
        ImGui::OpenPopup("##elegirModelo");
    }
    ImGui::SetNextWindowSizeConstraints(ImVec2(Widgets::anchoValor(), 0.0f),
                                        ImVec2(FLT_MAX, ImGui::GetFontSize() * 24.0f));
    if (ImGui::BeginPopup("##elegirModelo")) {
        if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
        ImGui::SetNextItemWidth(-FLT_MIN);
        ImGui::InputTextWithHint("##filtro", tr(Texto::BuscarModelo), filtro_.data(), filtro_.size());
        ImGui::Separator();
        std::string filtro(filtro_.data());
        std::transform(filtro.begin(), filtro.end(), filtro.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        bool alguno = false;
        const float lado = ImGui::GetFontSize();
        for (const Entrada& e : modelos_) {
            std::string minusculas = e.relativa;
            std::transform(minusculas.begin(), minusculas.end(), minusculas.begin(),
                           [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
            if (!filtro.empty() && minusculas.find(filtro) == std::string::npos) continue;
            alguno = true;
            ImGui::PushID(e.ruta.c_str());
            const ImVec2 p = ImGui::GetCursorScreenPos();
            const bool elegido = ImGui::Selectable("##modelo", e.ruta == ruta);
            ImDrawList* lista = ImGui::GetWindowDrawList();
            float x = p.x;
            if (contexto_.iconos) {
                const ImTextureID icono = contexto_.iconos->getIconoPorExtension(extensionDe(e.ruta));
                if (icono != ImTextureID_Invalid)
                    lista->AddImage(icono, p, ImVec2(p.x + lado, p.y + lado));
                x += lado + ImGui::GetStyle().ItemInnerSpacing.x;
            }
            lista->AddText(ImVec2(x, p.y), ImGui::GetColorU32(ImGuiCol_Text), e.relativa.c_str());
            if (elegido) asignarRuta(e.ruta);
            ImGui::PopID();
        }
        if (!alguno) ImGui::TextDisabled("%s", tr(Texto::SinModelosEnProyecto));
        ImGui::EndPopup();
    }
}
