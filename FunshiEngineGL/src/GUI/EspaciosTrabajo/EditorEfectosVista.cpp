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
#include <string>

#include <imgui.h>
#include <ImGuiColorTextEdit/TextEditor.h>

#include "../../Localizacion/Localizacion.h"
#include "../../Rendering/Efectos/VistaPreviaEfecto.h"
#include "../../Scenes/Editor/EditorController.h"
#include "../ObjetosGUI/SelectorArchivoProyecto.h"
#include "../ObjetosGUI/SettingsComponent.h"
#include "../Tema/Escala.h"
#include "../Tema/FuentesEditor.h"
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

void sincronizarPaletaEditor(TextEditor& editor) {
    const ImVec4 col = ImGui::GetStyleColorVec4(ImGuiCol_Text);
    const bool oscuro = (col.x * 0.299f + col.y * 0.587f + col.z * 0.114f) > 0.5f;
    TextEditor::Palette pal =
        oscuro ? TextEditor::GetDarkPalette() : TextEditor::GetLightPalette();
    const Widgets::Paleta wp = Widgets::paleta();
    pal[static_cast<int>(TextEditor::PaletteIndex::Background)] = ImGui::GetColorU32(wp.campo);
    editor.SetPalette(pal);
}

}  // namespace

void EditorEfectos::dibujarEstadoVacio() {
    const ImVec2 avail = ImGui::GetContentRegionAvail();
    const float anchoTarjeta = std::min(Ui::px(380.0f), avail.x - Ui::px(24.0f));
    const float altoTarjeta = Ui::px(96.0f);
    const ImVec2 pos = ImGui::GetCursorPos();
    ImGui::SetCursorPos(ImVec2(pos.x + std::max(0.0f, (avail.x - anchoTarjeta) * 0.5f),
                               pos.y + std::max(0.0f, (avail.y - altoTarjeta) * 0.42f)));
    const Widgets::Paleta pal = Widgets::paleta();
    ImGui::PushStyleColor(ImGuiCol_ChildBg, pal.caja);
    ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, Ui::px(6.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, Ui::px(16.0f, 14.0f));
    ImGui::BeginChild("##EfectosVacio", ImVec2(anchoTarjeta, altoTarjeta),
                      ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysUseWindowPadding,
                      ImGuiWindowFlags_NoScrollbar);
    ImGui::PushFont(FuentesEditor::negrita());
    ImGui::TextUnformatted(tr(Texto::EfectoShader));
    ImGui::PopFont();
    ImGui::Spacing();
    Widgets::nota("%s", tr(Texto::EfectosElegiUno));
    ImGui::EndChild();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor();
}

void EditorEfectos::dibujarBarraEstado() {
    const Widgets::Paleta pal = Widgets::paleta();
    const float altoPie = ImGui::GetTextLineHeight() + Ui::px(10.0f);
    ImGui::PushStyleColor(ImGuiCol_ChildBg, pal.cabecera);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, Ui::px(10.0f, 4.0f));
    ImGui::BeginChild("##PieEditorEfectos", ImVec2(0.0f, altoPie),
                      ImGuiChildFlags_AlwaysUseWindowPadding | ImGuiChildFlags_Borders,
                      ImGuiWindowFlags_NoScrollbar);
    ImGui::TextDisabled("%s", documento_.nombre().c_str());
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s", documento_.ruta().c_str());

    const auto cur = texto_ ? texto_->GetCursorPosition() : TextEditor::Coordinates(0, 0);
    const int lineas = texto_ ? texto_->GetTotalLines() : 0;
    const std::string info = "Ln " + std::to_string(cur.mLine + 1) + ", Col " +
                             std::to_string(cur.mColumn + 1) + "  -  " +
                             std::to_string(lineas) + "  -  GLSL";
    const float anchoInfo = ImGui::CalcTextSize(info.c_str()).x;
    const float x = ImGui::GetWindowWidth() - anchoInfo - Ui::px(12.0f);
    if (x > ImGui::GetCursorPosX() + Ui::px(10.0f)) {
        ImGui::SameLine();
        ImGui::SetCursorPosX(x);
        ImGui::TextDisabled("%s", info.c_str());
    }
    ImGui::EndChild();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();
}

void EditorEfectos::dibujarEditor(float alto) {
    if (!texto_) {
        dibujarEstadoVacio();
        return;
    }
    const bool sucio = tieneCambiosSinGuardar();
    // El archivo cambio afuera (otro editor): se recarga si no hay cambios.
    if (!sucio && documento_.cambioEnDisco()) abrirAhora(documento_.ruta());

    const ImGuiIO& io = ImGui::GetIO();
    if (ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows) && io.KeyCtrl &&
        ImGui::IsKeyPressed(ImGuiKey_S, false))
        guardar();

    sincronizarPaletaEditor(*texto_);
    const float altoPie = ImGui::GetTextLineHeight() + Ui::px(14.0f);
    const float altoErrores =
        errorCompilacion_.empty()
            ? 0.0f
            : std::min(alto * 0.28f, ImGui::GetTextLineHeightWithSpacing() * 6.0f + Ui::px(8.0f));
    const float altoTexto = std::max(
        Ui::px(80.0f), ImGui::GetContentRegionAvail().y - altoErrores - altoPie);

    ImGui::PushFont(FuentesEditor::monoespaciada());
    texto_->Render("##fragmentEfecto", ImVec2(0.0f, altoTexto), true);
    ImGui::PopFont();
    if (texto_->IsTextChanged()) {
        ultimoCambio_ = std::chrono::steady_clock::now();
        recompilar_ = true;
        mensaje_.clear();
    }
    if (!errorCompilacion_.empty()) {
        const ImVec4 colErr = TemaEditor::color(TemaEditor::RolColor::Error);
        Widgets::textoMultilineaSeleccionable("##erroresEfecto", errorCompilacion_,
                                              ImVec2(-1.0f, altoErrores - Ui::px(4.0f)),
                                              false, &colErr, altoErrores);
    }
    dibujarBarraEstado();
}

void EditorEfectos::dibujarValoresPrueba() {
    if (!Widgets::seccion(tr(Texto::EfectoParametros), true)) return;
    if (valoresPrueba_.empty()) Widgets::nota("%s", tr(Texto::EfectoSinParametros));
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
    Widgets::OpcionesCaja op;
    op.sinMenu = true;
    op.hastaAbajo = true;
    if (!Widgets::comenzarCaja(tr(Texto::VistaPrevia), "##CajaVistaEfectos", op).abierta) {
        Widgets::terminarCaja();
        return;
    }

    if (!texto_) {
        Widgets::nota("%s", tr(Texto::EfectosElegiUno));
        Widgets::terminarCaja();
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

    const float lado = std::max(16.0f, ImGui::GetContentRegionAvail().x);
    const int anchoPx = std::max(16, static_cast<int>(lado));
    const int altoPx = std::max(16, static_cast<int>(lado * 9.0f / 16.0f));
    Rendering::VistaPreviaEfecto::Valores valores;
    valores.intensidad = intensidad_;
    valores.tiempo = tiempo_;
    std::copy(parametros_, parametros_ + 4, valores.parametros);
    valores.uniformes = &valoresPrueba_;
    void* imagen = vista_->dibujar(anchoPx, altoPx, valores, texturas_);
    const ImVec2 p0 = ImGui::GetCursorScreenPos();
    const ImVec2 p1(p0.x + static_cast<float>(anchoPx), p0.y + static_cast<float>(altoPx));
    if (imagen) {
        ImGui::Image(reinterpret_cast<ImTextureID>(imagen),
                     ImVec2(static_cast<float>(anchoPx), static_cast<float>(altoPx)),
                     ImVec2(0.0f, 1.0f), ImVec2(1.0f, 0.0f));
    } else {
        ImGui::Dummy(ImVec2(static_cast<float>(anchoPx), static_cast<float>(altoPx)));
    }
    ImGui::GetWindowDrawList()->AddRect(p0, p1, ImGui::GetColorU32(Widgets::paleta().borde),
                                        Ui::px(3.0f));

    if (errorCompilacion_.empty() && vista_->compilado())
        TemaEditor::texto(TemaEditor::RolColor::Exito, "%s", tr(Texto::EfectosCompila));
    else
        TemaEditor::texto(TemaEditor::RolColor::Error, "%s", tr(Texto::EfectosNoCompila));

    ImGui::Spacing();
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

    ImGui::Spacing();
    GameObject* seleccionado = editor_ ? editor_->getSelectedObject() : nullptr;
    ImGui::BeginDisabled(!seleccionado || !errorCompilacion_.empty());
    if (Widgets::botonPrincipal(tr(Texto::EfectosAgregarSeleccionado), ImVec2(0.0f, 0.0f)))
        agregarAlSeleccionado();
    ImGui::EndDisabled();
    if (!seleccionado) Widgets::nota("%s", tr(Texto::EfectosSinSeleccion));

    Widgets::terminarCaja();
}
