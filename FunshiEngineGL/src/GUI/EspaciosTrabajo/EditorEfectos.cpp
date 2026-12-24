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
#include "../Widgets/Busqueda.h"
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

void EditorEfectos::dibujarBarraSuperior() {
    Widgets::comenzarBarraPanel();

    const bool hayArchivo = texto_ && !documento_.ruta().empty();
    const bool sucio = tieneCambiosSinGuardar();

    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("%s", tr(Texto::EfectoShader));
    ImGui::SameLine(0.0f, Ui::px(6.0f));
    if (hayArchivo) {
        ImGui::TextUnformatted(documento_.nombre().c_str());
        if (sucio) {
            ImGui::SameLine(0.0f, Ui::px(4.0f));
            TemaEditor::texto(TemaEditor::RolColor::Aviso, "*");
        }
    } else {
        ImGui::TextDisabled("(%s)", tr(Texto::EfectoNingunShader));
    }

    ImGui::SameLine(0.0f, Ui::px(12.0f));
    if (ImGui::Button(Localizacion::etiqueta(Texto::EfectosNuevo).c_str())) {
        abrirNuevo_ = true;
        errorNuevo_.clear();
    }

    ImGui::SameLine();
    ImGui::BeginDisabled(!sucio);
    const std::string lblGuardar = Localizacion::etiqueta(Texto::Guardar);
    const float anchoGuardar =
        ImGui::CalcTextSize(lblGuardar.c_str(), nullptr, true).x +
        ImGui::GetStyle().FramePadding.x * 2.0f + Ui::px(8.0f);
    if (sucio) {
        if (Widgets::botonPrincipal(lblGuardar.c_str(), ImVec2(anchoGuardar, 0.0f))) guardar();
    } else {
        if (ImGui::Button(lblGuardar.c_str(), ImVec2(anchoGuardar, 0.0f))) guardar();
    }
    ImGui::EndDisabled();

    ImGui::SameLine();
    if (ImGui::Button(Localizacion::etiqueta(Texto::Recargar).c_str())) refrescarLista(true);

    if (!mensaje_.empty()) {
        ImGui::SameLine(0.0f, Ui::px(12.0f));
        ImGui::AlignTextToFramePadding();
        TemaEditor::texto(mensajeEsError_ ? TemaEditor::RolColor::Error
                                          : TemaEditor::RolColor::Exito,
                          "%s", mensaje_.c_str());
    } else if (hayArchivo && sucio) {
        ImGui::SameLine(0.0f, Ui::px(12.0f));
        ImGui::AlignTextToFramePadding();
        ImGui::TextDisabled("(%s)", tr(Texto::EfectosSinGuardar));
    }

    Widgets::terminarBarraPanel();
}

void EditorEfectos::dibujarLista(float alto) {
    ImGui::BeginChild("##EfectosPanelIzq", ImVec2(Ui::px(250.0f), alto), ImGuiChildFlags_None);
    refrescarLista(false);
    Widgets::OpcionesCaja op;
    op.sinMenu = true;
    op.hastaAbajo = true;
    if (Widgets::comenzarCaja(tr(Texto::EfectosLista), "##CajaListaEfectos", op).abierta) {
        Widgets::campoBuscar("##filtroEfectos", filtro_.data(), filtro_.size(), 0.0f,
                             tr(Texto::Buscar));
        ImGui::Spacing();
        const float altoLista = std::max(Ui::px(60.0f), ImGui::GetContentRegionAvail().y);
        ImGui::BeginChild("##listaEfectos", ImVec2(0.0f, altoLista), ImGuiChildFlags_None);
        if (archivos_.empty()) {
            Widgets::nota("%s", tr(Texto::EfectosSinShaders));
        } else {
            const float altoFila = Widgets::altoFila();
            int visibles = 0;
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,
                                ImVec2(ImGui::GetStyle().ItemSpacing.x, Ui::px(1.0f)));
            for (int i = 0; i < static_cast<int>(archivos_.size()); ++i) {
                const std::string& ruta = archivos_[static_cast<std::size_t>(i)];
                std::string relativa = fs::path(ruta).lexically_relative(raiz_).generic_string();
                if (relativa.empty()) relativa = ruta;
                if (!Busqueda::coincide(relativa, filtro_.data())) continue;
                ++visibles;
                ImGui::PushID(i);
                const ImVec2 ini = ImGui::GetCursorScreenPos();
                const float anchoFila = std::max(1.0f, ImGui::GetContentRegionAvail().x);
                const ImVec2 fin(ini.x + anchoFila, ini.y + altoFila);
                if (ImGui::InvisibleButton("##itemEfecto", ImVec2(anchoFila, altoFila)))
                    abrirArchivo(ruta);
                const bool encima = ImGui::IsItemHovered();
                Widgets::fondoFila(ini, fin, ruta == documento_.ruta(), encima);
                Widgets::contenidoFila(ImVec2(ini.x + Ui::px(6.0f), ini.y), altoFila,
                                       ImTextureID_Invalid, relativa.c_str(), nullptr, fin.x);
                if (encima) ImGui::SetTooltip("%s", relativa.c_str());
                ImGui::PopID();
            }
            ImGui::PopStyleVar();
            if (visibles == 0) Widgets::nota("%s", tr(Texto::SinResultados));
        }
        ImGui::EndChild();
    }
    Widgets::terminarCaja();
    ImGui::EndChild();
}

void EditorEfectos::dibujarModales() {
    const std::string tituloNuevo = Localizacion::etiqueta(Texto::EfectosNuevo, "###nuevoEfecto");
    if (abrirNuevo_) ImGui::OpenPopup(tituloNuevo.c_str());
    if (Widgets::comenzarModal(tituloNuevo.c_str())) {
        ImGui::TextUnformatted(tr(Texto::EfectosNombreNuevo));
        ImGui::SetNextItemWidth(Ui::px(280.0f));
        if (ImGui::IsWindowAppearing()) ImGui::SetKeyboardFocusHere();
        const bool enter = ImGui::InputText("##nombreEfectoNuevo", nombreNuevo_.data(),
                                            nombreNuevo_.size(),
                                            ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::TextDisabled("Efectos/%s", Rendering::nombreArchivoEfecto(nombreNuevo_.data()).c_str());
        if (!errorNuevo_.empty())
            TemaEditor::texto(TemaEditor::RolColor::Error, "%s", errorNuevo_.c_str());
        ImGui::Spacing();
        const float anchoBtn = Ui::px(110.0f);
        if (Widgets::botonPrincipal(tr(Texto::Crear), ImVec2(anchoBtn, 0.0f)) || enter)
            crearNuevo();
        ImGui::SameLine();
        if (ImGui::Button(tr(Texto::Cancelar), ImVec2(anchoBtn, 0.0f)) ||
            ImGui::IsKeyPressed(ImGuiKey_Escape, false))
            abrirNuevo_ = false;
        if (!abrirNuevo_) ImGui::CloseCurrentPopup();
        Widgets::terminarModal();
    }

    const std::string tituloDescartar =
        Localizacion::etiqueta(Texto::EfectosDescartarTitulo, "###descartarEfecto");
    if (confirmarDescartar_) ImGui::OpenPopup(tituloDescartar.c_str());
    if (Widgets::comenzarModal(tituloDescartar.c_str())) {
        ImGui::PushTextWrapPos(Ui::px(380.0f));
        ImGui::TextUnformatted(tr(Texto::EfectosDescartarPregunta));
        ImGui::PopTextWrapPos();
        ImGui::Spacing();
        const float anchoBtn = Ui::px(110.0f);
        if (Widgets::botonPrincipal(tr(Texto::Guardar), ImVec2(anchoBtn, 0.0f))) {
            if (guardar()) abrirAhora(pendienteAbrir_);
            confirmarDescartar_ = false;
        }
        ImGui::SameLine();
        if (ImGui::Button(tr(Texto::Descartar), ImVec2(anchoBtn, 0.0f))) {
            abrirAhora(pendienteAbrir_);
            confirmarDescartar_ = false;
        }
        ImGui::SameLine();
        if (ImGui::Button(tr(Texto::Cancelar), ImVec2(anchoBtn, 0.0f)) ||
            ImGui::IsKeyPressed(ImGuiKey_Escape, false))
            confirmarDescartar_ = false;
        if (!confirmarDescartar_) {
            pendienteAbrir_.clear();
            ImGui::CloseCurrentPopup();
        }
        Widgets::terminarModal();
    }
}

void EditorEfectos::renderizarPantallaCompleta(float x, float y, float ancho, float alto) {
    ImGui::SetNextWindowPos(ImVec2(x, y), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(ancho, alto), ImGuiCond_Always);
    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                                   ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
                                   ImGuiWindowFlags_NoBringToFrontOnFocus |
                                   ImGuiWindowFlags_NoDocking |
                                   ImGuiWindowFlags_NoScrollbar |
                                   ImGuiWindowFlags_NoScrollWithMouse;
    Widgets::comenzarEstilo();
    if (ImGui::Begin("##EspacioEfectos", nullptr, flags)) {
        dibujarBarraSuperior();

        const float altoContenido = std::max(Ui::px(80.0f), ImGui::GetContentRegionAvail().y);
        dibujarLista(altoContenido);
        ImGui::SameLine();
        const float anchoVista =
            std::max(Ui::px(300.0f), ImGui::GetContentRegionAvail().x * 0.36f);
        const float anchoEditor = std::max(
            Ui::px(220.0f),
            ImGui::GetContentRegionAvail().x - anchoVista - ImGui::GetStyle().ItemSpacing.x);
        ImGui::BeginChild("##centroEfectos", ImVec2(anchoEditor, altoContenido),
                          ImGuiChildFlags_None);
        dibujarEditor(altoContenido);
        ImGui::EndChild();
        ImGui::SameLine();
        ImGui::BeginChild("##vistaEfectos", ImVec2(0.0f, altoContenido), ImGuiChildFlags_None);
        dibujarVista(altoContenido);
        ImGui::EndChild();
        dibujarModales();
    }
    ImGui::End();
    Widgets::terminarEstilo();
}
