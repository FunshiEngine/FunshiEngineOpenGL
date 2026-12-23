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
// Paneles central (fragment) y derecho (vista previa) del taller de efectos.
#include "EditorEfectos.h"

#include <algorithm>

#include <imgui.h>
#include <ImGuiColorTextEdit/TextEditor.h>

#include "../../Localizacion/Localizacion.h"
#include "../../Rendering/Efectos/VistaPreviaEfecto.h"
#include "../../Scenes/Editor/EditorController.h"
#include "../ObjetosGUI/SelectorArchivoProyecto.h"
#include "../ObjetosGUI/SettingsComponent.h"
#include "../Tema/Escala.h"
#include "../Tema/TemaEditor.h"
#include "../Widgets/Widgets.h"

using Localizacion::Texto;
using Localizacion::tr;
using funshi::escena::ParametroEfecto;

namespace {

bool esImagen(const std::string& ruta) {
    const std::string ext = SelectorArchivoProyecto::extension(ruta);
    return ext == ".png" || ext == ".jpg" || ext == ".jpeg" || ext == ".bmp" || ext == ".tga";
}

}  // namespace

void EditorEfectos::dibujarEditor(float alto) {
    if (!texto_) {
        ImGui::Dummy(ImVec2(0.0f, alto * 0.4f));
        ImGui::TextWrapped("%s", tr(Texto::EfectosElegiUno));
        return;
    }
    const bool sucio = tieneCambiosSinGuardar();
    ImGui::BeginDisabled(!sucio);
    if (ImGui::Button(tr(Texto::Guardar))) guardar();
    ImGui::EndDisabled();
    ImGui::SameLine();
    ImGui::TextUnformatted(documento_.nombre().c_str());
    if (sucio) {
        ImGui::SameLine();
        ImGui::TextDisabled("(%s)", tr(Texto::EfectosSinGuardar));
    }
    if (!mensaje_.empty()) {
        ImGui::SameLine();
        TemaEditor::texto(mensajeEsError_ ? TemaEditor::RolColor::Error : TemaEditor::RolColor::Exito,
                          "%s", mensaje_.c_str());
    }
    // El archivo cambio afuera (otro editor): se recarga si no hay cambios.
    if (!sucio && documento_.cambioEnDisco()) abrirAhora(documento_.ruta());

    const ImGuiIO& io = ImGui::GetIO();
    if (ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows) && io.KeyCtrl &&
        ImGui::IsKeyPressed(ImGuiKey_S, false))
        guardar();

    const float altoErrores = errorCompilacion_.empty()
                                  ? 0.0f
                                  : std::min(alto * 0.3f, ImGui::GetTextLineHeightWithSpacing() * 6.0f);
    const float altoTexto = ImGui::GetContentRegionAvail().y - altoErrores;
    texto_->Render("##fragmentEfecto", ImVec2(0.0f, altoTexto), true);
    if (texto_->IsTextChanged()) {
        ultimoCambio_ = std::chrono::steady_clock::now();
        recompilar_ = true;
        mensaje_.clear();
    }
    if (!errorCompilacion_.empty()) {
        ImGui::BeginChild("##erroresEfecto", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders);
        ImGui::PushStyleColor(ImGuiCol_Text, TemaEditor::color(TemaEditor::RolColor::Error));
        ImGui::TextWrapped("%s", errorCompilacion_.c_str());
        ImGui::PopStyleColor();
        ImGui::EndChild();
    }
}

void EditorEfectos::dibujarValoresPrueba() {
    if (!Widgets::seccion(tr(Texto::EfectoParametros), true)) return;
    if (valoresPrueba_.empty()) ImGui::TextDisabled("%s", tr(Texto::EfectoSinParametros));
    for (std::size_t i = 0; i < valoresPrueba_.size(); ++i) {
        ParametroEfecto& p = valoresPrueba_[i];
        ImGui::PushID(static_cast<int>(i));
        const char* n = p.nombre.c_str();
        switch (p.tipo) {
        case ParametroEfecto::Flotante: Widgets::campoFloat(n, &p.valor[0], 0.01f); break;
        case ParametroEfecto::Vec2: Widgets::campoVector(n, p.valor, 2, 0.01f); break;
        case ParametroEfecto::Vec3: Widgets::campoVector(n, p.valor, 3, 0.01f); break;
        case ParametroEfecto::Vec4: Widgets::campoVector(n, p.valor, 4, 0.01f); break;
        case ParametroEfecto::ColorRGBA: Widgets::campoColor4(n, p.valor); break;
        case ParametroEfecto::Textura: {
            CampoArchivo campo;
            campo.etiqueta = n;
            campo.vacio = tr(Texto::NingunaImagen);
            std::string nueva;
            if (campoArchivo(nullptr, campo, p.ruta, esImagen, nueva)) p.ruta = nueva;
            break;
        }
        default: break;
        }
        ImGui::PopID();
    }
    Widgets::terminarSeccion();
}

void EditorEfectos::dibujarVista(float alto) {
    (void)alto;
    ImGui::TextUnformatted(tr(Texto::VistaPrevia));
    if (!texto_) {
        ImGui::TextDisabled("%s", tr(Texto::EfectosElegiUno));
        return;
    }

    // Recompila con el texto del editor tras un momento sin escribir.
    const auto ahora = std::chrono::steady_clock::now();
    if (recompilar_ && ahora - ultimoCambio_ > std::chrono::milliseconds(400)) {
        recompilar_ = false;
        const std::string fuente = texto_->GetText();
        if (fuente != fuenteCompilada_ || !vista_->compilado()) {
            fuenteCompilada_ = fuente;
            errorCompilacion_ = vista_->compilar(fuente);
            uniforms_ = Rendering::reflejarUniforms(fuente);
            Rendering::sincronizarParametros(uniforms_, valoresPrueba_);
        }
    }
    if (!tiempoPausado_) tiempo_ += ImGui::GetIO().DeltaTime;

    const float lado = ImGui::GetContentRegionAvail().x;
    const int anchoPx = std::max(16, static_cast<int>(lado));
    const int altoPx = std::max(16, static_cast<int>(lado * 9.0f / 16.0f));
    Rendering::VistaPreviaEfecto::Valores valores;
    valores.intensidad = intensidad_;
    valores.tiempo = tiempo_;
    std::copy(parametros_, parametros_ + 4, valores.parametros);
    valores.uniformes = &valoresPrueba_;
    void* imagen = vista_->dibujar(anchoPx, altoPx, valores, texturas_);
    if (imagen) {
        // El target tiene el origen abajo: se da vuelta en V.
        ImGui::Image(reinterpret_cast<ImTextureID>(imagen),
                     ImVec2(static_cast<float>(anchoPx), static_cast<float>(altoPx)),
                     ImVec2(0.0f, 1.0f), ImVec2(1.0f, 0.0f));
    } else {
        ImGui::Dummy(ImVec2(static_cast<float>(anchoPx), static_cast<float>(altoPx)));
    }
    if (errorCompilacion_.empty() && vista_->compilado())
        TemaEditor::texto(TemaEditor::RolColor::Exito, "%s", tr(Texto::EfectosCompila));
    else
        TemaEditor::texto(TemaEditor::RolColor::Error, "%s", tr(Texto::EfectosNoCompila));

    CampoArchivo campo;
    campo.etiqueta = tr(Texto::EfectosImagenPrueba);
    campo.vacio = tr(Texto::EfectosPatronPrueba);
    std::string nueva;
    if (campoArchivo(nullptr, campo, imagenPrueba_, esImagen, nueva)) {
        imagenPrueba_ = nueva;
        if (!vista_->fijarImagen(imagenPrueba_, texturas_)) imagenPrueba_.clear();
    }
    Widgets::campoDeslizador(tr(Texto::EfectoIntensidad), &intensidad_, 0.0f, 1.0f);
    Widgets::casilla(tr(Texto::EfectosPausarTiempo), &tiempoPausado_);
    Widgets::campoVector(tr(Texto::EfectosParametrosScript), parametros_, 4, 0.01f);
    dibujarValoresPrueba();

    ImGui::Separator();
    GameObject* seleccionado = editor_ ? editor_->getSelectedObject() : nullptr;
    ImGui::BeginDisabled(!seleccionado || !errorCompilacion_.empty());
    if (Widgets::botonAncho(tr(Texto::EfectosAgregarSeleccionado))) agregarAlSeleccionado();
    ImGui::EndDisabled();
    if (!seleccionado) ImGui::TextDisabled("%s", tr(Texto::EfectosSinSeleccion));
}
