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
#include "EditorEfectos.h"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <filesystem>
#include <fstream>

#include <imgui.h>
#include <ImGuiColorTextEdit/TextEditor.h>

#include "../../Comandos/Componentes/AgregarComponenteComando.h"
#include "../../Comandos/GestorComandos.h"
#include "../../Localizacion/Localizacion.h"
#include "../../Objetos/Componentes/Efectos/EfectoPantalla.h"
#include "../../Objetos/GameObject.h"
#include "../../Rendering/Backend/IRenderBackend.h"
#include "../../Rendering/Efectos/EfectosPantalla.h"
#include "../../Rendering/Efectos/PlantillaEfecto.h"
#include "../../Rendering/Efectos/VistaPreviaEfecto.h"
#include "../../Scenes/Editor/EditorController.h"
#include "../Tema/Escala.h"
#include "../Tema/TemaEditor.h"
#include "../Widgets/Widgets.h"

namespace fs = std::filesystem;
using Localizacion::Texto;
using Localizacion::tr;

EditorEfectos::EditorEfectos()
    : vista_(std::make_unique<Rendering::VistaPreviaEfecto>(
          Rendering::Backend::activeBackend())) {}

EditorEfectos::~EditorEfectos() { destruir(); }

void EditorEfectos::configurarProyecto(const std::string& raizAssets) {
    raiz_ = raizAssets;
    archivos_.clear();
    documento_ = DocumentoTexto();
    texto_.reset();
    mensaje_.clear();
    errorCompilacion_.clear();
    fuenteCompilada_.clear();
    recompilar_ = true;
    refrescarLista(true);
}

bool EditorEfectos::tieneCambiosSinGuardar() const {
    return texto_ && !documento_.ruta().empty() && documento_.estaSucio(texto_->GetText());
}

void EditorEfectos::refrescarLista(bool forzar) {
    const auto ahora = std::chrono::steady_clock::now();
    if (!forzar && ahora - ultimaLista_ < std::chrono::seconds(2)) return;
    ultimaLista_ = ahora;
    archivos_.clear();
    std::error_code ec;
    if (raiz_.empty() || !fs::is_directory(raiz_, ec)) return;
    fs::recursive_directory_iterator it(raiz_, fs::directory_options::skip_permission_denied, ec);
    for (const fs::recursive_directory_iterator fin; !ec && it != fin; it.increment(ec)) {
        const std::string nombre = it->path().filename().string();
        if (it->is_directory(ec)) {
            // Carpetas de compilacion y ocultas: no tienen efectos del juego.
            if (!nombre.empty() && (nombre[0] == '.' || nombre == "build" || nombre == "Build"))
                it.disable_recursion_pending();
            ec.clear();
            continue;
        }
        if (Rendering::EfectosPantalla::esArchivo(nombre)) archivos_.push_back(it->path().string());
        if (archivos_.size() >= 500) break;
    }
    std::sort(archivos_.begin(), archivos_.end());
}

bool EditorEfectos::abrirArchivo(const std::string& ruta) {
    if (ruta == documento_.ruta()) return true;
    if (tieneCambiosSinGuardar()) {
        pendienteAbrir_ = ruta;
        confirmarDescartar_ = true;
        return false;
    }
    abrirAhora(ruta);
    return !documento_.ruta().empty();
}

void EditorEfectos::abrirAhora(const std::string& ruta) {
    DocumentoTexto doc;
    std::string error;
    if (!doc.abrir(ruta, error)) {
        mensaje_ = Localizacion::formato(Texto::EfectosNoSeAbrio, error.c_str());
        mensajeEsError_ = true;
        return;
    }
    documento_ = doc;
    texto_ = std::make_unique<TextEditor>();
    texto_->SetLanguageDefinition(TextEditor::LanguageDefinition::GLSL());
    const ImVec4 color = ImGui::GetStyleColorVec4(ImGuiCol_Text);
    texto_->SetPalette((color.x + color.y + color.z) > 1.5f ? TextEditor::GetDarkPalette()
                                                            : TextEditor::GetLightPalette());
    texto_->SetShowWhitespaces(false);
    texto_->SetTabSize(4);
    texto_->SetText(documento_.textoGuardado());
    mensaje_.clear();
    recompilar_ = true;
    valoresPrueba_.clear();
}

bool EditorEfectos::guardar() {
    if (!texto_ || documento_.ruta().empty()) return false;
    std::string texto = texto_->GetText();
    // TextEditor agrega un salto de linea al final: se respeta el original.
    if (!documento_.textoGuardado().empty() && documento_.textoGuardado().back() != '\n' &&
        !texto.empty() && texto.back() == '\n')
        texto.pop_back();
    std::string error;
    if (!documento_.guardar(texto, error)) {
        mensaje_ = Localizacion::formato(Texto::EfectosNoSeGuardo, error.c_str());
        mensajeEsError_ = true;
        return false;
    }
    mensaje_ = tr(Texto::EfectosGuardado);
    mensajeEsError_ = false;
    return true;
}

void EditorEfectos::crearNuevo() {
    const std::string archivo = Rendering::nombreArchivoEfecto(nombreNuevo_.data());
    if (archivo.empty() || raiz_.empty()) {
        errorNuevo_ = tr(Texto::EfectosNombreInvalido);
        return;
    }
    const fs::path carpeta = fs::path(raiz_) / "Efectos";
    const fs::path ruta = carpeta / archivo;
    std::error_code ec;
    if (fs::exists(ruta, ec)) {
        errorNuevo_ = tr(Texto::EfectosYaExiste);
        return;
    }
    fs::create_directories(carpeta, ec);
    {
        std::ofstream crear(ruta, std::ios::binary);
        if (!crear) {
            errorNuevo_ = Localizacion::formato(Texto::EfectosNoSeGuardo, ruta.string().c_str());
            return;
        }
        crear << Rendering::plantillaEfecto();
    }
    errorNuevo_.clear();
    abrirNuevo_ = false;
    nombreNuevo_.fill('\0');
    refrescarLista(true);
    abrirArchivo(ruta.string());
}

void EditorEfectos::agregarAlSeleccionado() {
    GameObject* objeto = editor_ ? editor_->getSelectedObject() : nullptr;
    if (!objeto || !escena_ || documento_.ruta().empty()) return;
    auto efecto = std::make_unique<EfectoPantalla>();
    efecto->datos().shader = documento_.ruta();
    // Los valores probados en la vista previa pasan al componente.
    Rendering::sincronizarParametros(uniforms_, efecto->datos().parametros);
    for (auto& p : efecto->datos().parametros)
        for (const auto& v : valoresPrueba_)
            if (v.nombre == p.nombre && v.tipo == p.tipo) p = v;
    editor_->getGestorComandos()->ejecutar(
        std::make_unique<AgregarComponenteComando>(editor_, objeto, std::move(efecto), escena_));
    mensaje_ = Localizacion::formato(Texto::EfectosAgregadoA, objeto->inputName);
    mensajeEsError_ = false;
}

void EditorEfectos::destruir() {
    if (vista_) vista_->destruir();
    recompilar_ = true;
}

void EditorEfectos::dibujarLista(float alto) {
    ImGui::BeginChild("##listaEfectos", ImVec2(Ui::px(240.0f), alto), ImGuiChildFlags_Borders);
    refrescarLista(false);
    if (Widgets::botonAncho(tr(Texto::EfectosNuevo))) {
        abrirNuevo_ = true;
        errorNuevo_.clear();
    }
    Widgets::campoBuscar("##filtroEfectos", filtro_.data(), filtro_.size());
    ImGui::Separator();
    if (archivos_.empty()) ImGui::TextWrapped("%s", tr(Texto::EfectosSinShaders));
    std::string filtro(filtro_.data());
    std::transform(filtro.begin(), filtro.end(), filtro.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    for (const std::string& ruta : archivos_) {
        std::error_code ec;
        std::string relativa = fs::path(ruta).lexically_relative(raiz_).generic_string();
        if (relativa.empty()) relativa = ruta;
        std::string comparar = relativa;
        std::transform(comparar.begin(), comparar.end(), comparar.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        if (!filtro.empty() && comparar.find(filtro) == std::string::npos) continue;
        if (ImGui::Selectable(relativa.c_str(), ruta == documento_.ruta())) abrirArchivo(ruta);
    }
    ImGui::EndChild();
}

void EditorEfectos::dibujarModales() {
    if (abrirNuevo_) ImGui::OpenPopup("##nuevoEfecto");
    if (ImGui::BeginPopupModal("##nuevoEfecto", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextUnformatted(tr(Texto::EfectosNuevo));
        ImGui::SetNextItemWidth(Ui::px(260.0f));
        if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
        const bool enter = ImGui::InputText(tr(Texto::EfectosNombreNuevo), nombreNuevo_.data(),
                                            nombreNuevo_.size(),
                                            ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::TextDisabled("Efectos/%s", Rendering::nombreArchivoEfecto(nombreNuevo_.data()).c_str());
        if (!errorNuevo_.empty())
            TemaEditor::texto(TemaEditor::RolColor::Error, "%s", errorNuevo_.c_str());
        if (ImGui::Button(tr(Texto::Crear)) || enter) crearNuevo();
        ImGui::SameLine();
        if (ImGui::Button(tr(Texto::Cancelar))) abrirNuevo_ = false;
        if (!abrirNuevo_) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }

    if (confirmarDescartar_) ImGui::OpenPopup("##descartarEfecto");
    if (ImGui::BeginPopupModal("##descartarEfecto", nullptr, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::TextUnformatted(tr(Texto::EfectosDescartarPregunta));
        if (ImGui::Button(tr(Texto::Guardar))) {
            if (guardar()) abrirAhora(pendienteAbrir_);
            confirmarDescartar_ = false;
        }
        ImGui::SameLine();
        if (ImGui::Button(tr(Texto::Descartar))) {
            abrirAhora(pendienteAbrir_);
            confirmarDescartar_ = false;
        }
        ImGui::SameLine();
        if (ImGui::Button(tr(Texto::Cancelar))) confirmarDescartar_ = false;
        if (!confirmarDescartar_) {
            pendienteAbrir_.clear();
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}

void EditorEfectos::renderizarPantallaCompleta(float x, float y, float ancho, float alto) {
    ImGui::SetNextWindowPos(ImVec2(x, y), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(ancho, alto), ImGuiCond_Always);
    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                                   ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
                                   ImGuiWindowFlags_NoBringToFrontOnFocus |
                                   ImGuiWindowFlags_NoDocking;
    if (ImGui::Begin("##EspacioEfectos", nullptr, flags)) {
        const float altoContenido = ImGui::GetContentRegionAvail().y;
        dibujarLista(altoContenido);
        ImGui::SameLine();
        const float anchoVista = std::max(Ui::px(280.0f), ImGui::GetContentRegionAvail().x * 0.38f);
        const float anchoEditor = ImGui::GetContentRegionAvail().x - anchoVista -
                                  ImGui::GetStyle().ItemSpacing.x;
        ImGui::BeginChild("##centroEfectos", ImVec2(anchoEditor, altoContenido));
        dibujarEditor(altoContenido);
        ImGui::EndChild();
        ImGui::SameLine();
        ImGui::BeginChild("##vistaEfectos", ImVec2(0.0f, altoContenido), ImGuiChildFlags_Borders);
        dibujarVista(altoContenido);
        ImGui::EndChild();
        dibujarModales();
    }
    ImGui::End();
}
