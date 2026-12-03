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
#include "EditorTextoInterface.h"

#include <cstdint>

#include <imgui.h>
#include <ImGuiColorTextEdit/TextEditor.h>

#include "../WindowNames.h"
#include "../../Localizacion/Localizacion.h"

using Localizacion::Texto;

namespace {

TextEditor::LanguageDefinition definicionPara(DocumentoTexto::Lenguaje lenguaje) {
    switch (lenguaje) {
    case DocumentoTexto::Lenguaje::Cpp: return TextEditor::LanguageDefinition::CPlusPlus();
    case DocumentoTexto::Lenguaje::C: return TextEditor::LanguageDefinition::C();
    case DocumentoTexto::Lenguaje::Glsl: return TextEditor::LanguageDefinition::GLSL();
    case DocumentoTexto::Lenguaje::Lua: return TextEditor::LanguageDefinition::Lua();
    case DocumentoTexto::Lenguaje::Texto: break;
    }
    TextEditor::LanguageDefinition plano;
    plano.mName = "Texto";
    return plano;
}

// Texto del editor con el final del archivo original: TextEditor agrega un
// salto de linea final que el archivo puede no tener; sin esto, abrir y
// guardar sin tocar nada ensuciaba el archivo (y la marca de cambios).
std::string textoNormalizado(const TextEditor& editor, const std::string& original) {
    std::string texto = editor.GetText();
    if (!texto.empty() && texto.back() == '\n' && (original.empty() || original.back() != '\n'))
        texto.pop_back();
    return texto;
}

}  // namespace

EditorTextoInterface::EditorTextoInterface()
    : GeneralUserInterface(WindowNames::EditorTexto, false, ImGuiWindowFlags_MenuBar) {}

EditorTextoInterface::~EditorTextoInterface() = default;

void EditorTextoInterface::abrir(const std::string& ruta) {
    stateGUI = true;
    for (std::size_t i = 0; i < pestanas_.size(); ++i) {
        if (pestanas_[i]->documento.ruta() == ruta) {
            enfocar_ = static_cast<int>(i);
            return;
        }
    }
    auto pestana = std::make_unique<Pestana>();
    std::string error;
    if (!pestana->documento.abrir(ruta, error)) {
        mensaje_ = Localizacion::formato(Texto::NoSePudoAbrir, error.c_str());
        return;
    }
    pestana->editor = std::make_unique<TextEditor>();
    pestana->editor->SetLanguageDefinition(
        definicionPara(DocumentoTexto::lenguajeDe(ruta)));
    pestana->editor->SetText(pestana->documento.textoGuardado());
    pestanas_.push_back(std::move(pestana));
    enfocar_ = static_cast<int>(pestanas_.size()) - 1;
    mensaje_.clear();
}

void EditorTextoInterface::guardar(Pestana& pestana) {
    std::string error;
    const std::string texto = textoNormalizado(*pestana.editor, pestana.documento.textoGuardado());
    if (pestana.documento.guardar(texto, error)) {
        pestana.sucio = false;
        pestana.cambioEnDisco = false;
        mensaje_ = Localizacion::formato(Texto::ArchivoGuardado, pestana.documento.nombre().c_str());
    } else {
        mensaje_ = Localizacion::formato(Texto::NoSePudoGuardar, error.c_str());
    }
}

void EditorTextoInterface::recargar(Pestana& pestana) {
    std::string error;
    const std::string ruta = pestana.documento.ruta();
    if (pestana.documento.abrir(ruta, error)) {
        pestana.editor->SetText(pestana.documento.textoGuardado());
        pestana.sucio = false;
    }
    pestana.cambioEnDisco = false;
}

void EditorTextoInterface::cerrar(std::size_t indice) {
    if (indice >= pestanas_.size()) return;
    pestanas_.erase(pestanas_.begin() + static_cast<std::ptrdiff_t>(indice));
    if (activa_ >= static_cast<int>(pestanas_.size())) activa_ = static_cast<int>(pestanas_.size()) - 1;
}

void EditorTextoInterface::revisarDisco() {
    // Una vez por segundo: mirar la fecha de modificacion de cada archivo.
    const double ahora = ImGui::GetTime();
    if (ahora - ultimaRevision_ < 1.0) return;
    ultimaRevision_ = ahora;
    for (auto& pestana : pestanas_) {
        if (!pestana->documento.cambioEnDisco()) continue;
        if (pestana->sucio)
            pestana->cambioEnDisco = true;  // se avisa: hay cambios que se perderian
        else
            recargar(*pestana);
    }
}

void EditorTextoInterface::dibujarMenu() {
    if (!ImGui::BeginMenuBar()) return;
    if (ImGui::BeginMenu(Localizacion::etiqueta(Texto::Archivo).c_str())) {
        Pestana* actual = activa_ >= 0 ? pestanas_[static_cast<std::size_t>(activa_)].get() : nullptr;
        if (ImGui::MenuItem(Localizacion::etiqueta(Texto::Guardar).c_str(), "Ctrl+S", false, actual))
            guardar(*actual);
        if (ImGui::MenuItem(Localizacion::etiqueta(Texto::Recargar).c_str(), nullptr, false, actual))
            recargar(*actual);
        if (ImGui::MenuItem(Localizacion::etiqueta(Texto::Cerrar).c_str(), nullptr, false, actual)) {
            if (actual->sucio) pidiendoCerrar_ = activa_;
            else cerrar(static_cast<std::size_t>(activa_));
        }
        ImGui::EndMenu();
    }
    ImGui::EndMenuBar();
}

void EditorTextoInterface::dibujarModalCerrar() {
    if (pidiendoCerrar_ < 0 || pidiendoCerrar_ >= static_cast<int>(pestanas_.size())) {
        pidiendoCerrar_ = -1;
        return;
    }
    ImGui::OpenPopup("###GuardarCambiosTexto");
    if (!ImGui::BeginPopupModal(
            Localizacion::etiqueta(Texto::GuardarCambios, "###GuardarCambiosTexto").c_str(), nullptr,
            ImGuiWindowFlags_AlwaysAutoResize))
        return;
    Pestana& pestana = *pestanas_[static_cast<std::size_t>(pidiendoCerrar_)];
    ImGui::TextUnformatted(
        Localizacion::formato(Texto::GuardarCambiosDe, pestana.documento.nombre().c_str()).c_str());
    const std::size_t indice = static_cast<std::size_t>(pidiendoCerrar_);
    if (ImGui::Button(Localizacion::etiqueta(Texto::Guardar).c_str())) {
        guardar(pestana);
        if (!pestana.sucio) cerrar(indice);
        pidiendoCerrar_ = -1;
        ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ImGui::Button(Localizacion::etiqueta(Texto::Descartar).c_str())) {
        cerrar(indice);
        pidiendoCerrar_ = -1;
        ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ImGui::Button(Localizacion::etiqueta(Texto::Cancelar).c_str())) {
        pidiendoCerrar_ = -1;
        ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
}

void EditorTextoInterface::contentGUI() {
    dibujarMenu();
    revisarDisco();
    if (!mensaje_.empty()) ImGui::TextDisabled("%s", mensaje_.c_str());
    if (pestanas_.empty()) {
        ImGui::TextWrapped("%s", Localizacion::tr(Texto::SinArchivosAbiertos));
        return;
    }

    // Ctrl+S con la ventana enfocada guarda la pestana activa (el Ctrl+S
    // global ademas guarda el proyecto, como siempre).
    const ImGuiIO& io = ImGui::GetIO();
    if (activa_ >= 0 && ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && io.KeyCtrl &&
        ImGui::IsKeyPressed(ImGuiKey_S, false))
        guardar(*pestanas_[static_cast<std::size_t>(activa_)]);

    if (ImGui::BeginTabBar("##documentos", ImGuiTabBarFlags_Reorderable | ImGuiTabBarFlags_AutoSelectNewTabs)) {
        int cerrarSinCambios = -1;
        for (std::size_t i = 0; i < pestanas_.size(); ++i) {
            Pestana& pestana = *pestanas_[i];
            // ID fijo por pestana (la direccion del documento): el titulo
            // cambia con la marca de cambios sin guardar.
            const std::string titulo = pestana.documento.nombre() + "###doc" +
                                       std::to_string(reinterpret_cast<std::uintptr_t>(&pestana));
            ImGuiTabItemFlags flags = pestana.sucio ? ImGuiTabItemFlags_UnsavedDocument : 0;
            if (enfocar_ == static_cast<int>(i)) flags |= ImGuiTabItemFlags_SetSelected;
            bool abierta = true;
            if (ImGui::BeginTabItem(titulo.c_str(), &abierta, flags)) {
                activa_ = static_cast<int>(i);
                if (pestana.cambioEnDisco) {
                    ImGui::TextUnformatted(
                        Localizacion::formato(Texto::CambioEnDisco, pestana.documento.nombre().c_str()).c_str());
                    ImGui::SameLine();
                    if (ImGui::SmallButton(Localizacion::etiqueta(Texto::Recargar).c_str())) recargar(pestana);
                    ImGui::SameLine();
                    if (ImGui::SmallButton(Localizacion::etiqueta(Texto::Ignorar).c_str()))
                        pestana.cambioEnDisco = false;
                }
                pestana.editor->Render("##texto");
                if (pestana.editor->IsTextChanged())
                    pestana.sucio = pestana.documento.estaSucio(
                        textoNormalizado(*pestana.editor, pestana.documento.textoGuardado()));
                ImGui::EndTabItem();
            }
            if (!abierta) {
                if (pestana.sucio) pidiendoCerrar_ = static_cast<int>(i);
                else cerrarSinCambios = static_cast<int>(i);
            }
        }
        enfocar_ = -1;
        ImGui::EndTabBar();
        if (cerrarSinCambios >= 0) cerrar(static_cast<std::size_t>(cerrarSinCambios));
    }
    dibujarModalCerrar();
}

void EditorTextoInterface::printGUI() {
    if (!stateGUI) return;
    ImGui::SetNextWindowSize(ImVec2(ImGui::GetFontSize() * 50.0f, ImGui::GetFontSize() * 35.0f),
                             ImGuiCond_FirstUseEver);
    const bool mostrar = ImGui::Begin(WindowNames::titulo(nameGUI).c_str(), &stateGUI, flagGUI);
    if (mostrar) contentGUI();
    ImGui::End();
}
