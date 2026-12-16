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
#include "../Widgets/Widgets.h"
#include "TextosImportar.h"
#include "../../Configuracion/ProjectPaths.h"
#include "../../FileManager/FileManager.h"
#include "../../Localizacion/Localizacion.h"
#include "../Tema/TemaEditor.h"
#include "../Tema/Escala.h"

#include <cstdio>
#include <filesystem>

using Localizacion::Texto;

// Seccion "Importar proyecto" de Configurar proyecto. La vista elige el origen
// con el dialogo del sistema, lo analiza UNA vez (no en cada frame) y pide la
// importacion al modelo (vincular en su ubicacion actual o copiar a otra
// ubicacion); GestorDeProyectos ejecuta la operacion, lo registra en
// proyectos.json y lo deja seleccionado.

void MenuView::elegirOrigenImportar(const std::string& ruta) {
    if (ruta.empty()) return;  // el usuario cancelo el dialogo
    origenImportar = ImportarProyecto::analizarParaRegistro(ruta);
    hayOrigenImportar = true;
    std::snprintf(nombreImportarBuffer, sizeof(nombreImportarBuffer), "%s",
                  origenImportar.nombre.c_str());
}

void MenuView::renderizarSeccionImportar() {
    Widgets::OpcionesCaja opciones;
    opciones.icono = icono("Inspector/prefab-white.png");
    opciones.sinMenu = true;
    opciones.hastaAbajo = true;
    const bool abierta =
        Widgets::comenzarCaja(model->traducir(Texto::ImportarProyecto), "##cajaImportar", opciones)
            .abierta;
    if (abierta) renderizarContenidoImportar();
    Widgets::terminarCaja();
}

void MenuView::renderizarContenidoImportar() {
    if (!ubicacionImportarInicializada_) {
        std::snprintf(ubicacionImportarBuffer, sizeof(ubicacionImportarBuffer), "%s",
                      ProjectPaths::directorioProyects().c_str());
        ubicacionImportarInicializada_ = true;
    }

    Widgets::nota("%s", model->traducir(Texto::ImportarAyuda));
    ImGui::Spacing();

    const char* botonesOrigen[] = {model->traducir(Texto::ElegirCarpeta),
                                   model->traducir(Texto::ElegirArchivoFnep)};
    const int accOrigen = Widgets::filaBotones(botonesOrigen, 2);
    if (accOrigen == 0) elegirOrigenImportar(FileManager::seleccionarCarpetaSistema());
    if (accOrigen == 1) elegirOrigenImportar(FileManager::seleccionarArchivoSistema());

    // Resultado de la ultima importacion (lo deja main al terminar).
    const MenuModel::ResultadoImportar& resultado = model->getResultadoImportacion();
    if (resultado.hay) {
        ImGui::Spacing();
        char mensaje[512];
        std::snprintf(mensaje, sizeof(mensaje), model->traducir(resultado.texto),
                      resultado.nombre.c_str());
        ImGui::PushStyleColor(ImGuiCol_Text,
                              TemaEditor::color(resultado.exito ? TemaEditor::RolColor::Exito
                                                                : TemaEditor::RolColor::Error));
        ImGui::TextWrapped("%s", mensaje);
        ImGui::PopStyleColor();
    }

    if (!hayOrigenImportar) return;

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    ImGui::TextWrapped(model->traducir(Texto::OrigenImportar), origenImportar.carpeta.c_str());
    if (!origenImportar.valido()) {
        ImGui::PushStyleColor(ImGuiCol_Text, TemaEditor::color(TemaEditor::RolColor::Error));
        ImGui::TextWrapped("%s", model->traducir(textoProblemaImportar(origenImportar.problema)));
        ImGui::PopStyleColor();
        return;
    }

    ImGui::Spacing();
    const char* modos[] = {model->traducir(Texto::VincularEnUbicacion),
                           model->traducir(Texto::CopiarAUbicacion)};
    Widgets::segmentado(modos, 2, &modoImportar_);
    ImGui::Spacing();

    Widgets::campoTexto(model->traducir(Texto::Nombre), nombreImportarBuffer,
                        sizeof(nombreImportarBuffer));

    const bool copiar = (modoImportar_ == 1);
    std::string destinoCopia;
    if (copiar) {
        Widgets::etiqueta(model->traducir(Texto::Ubicacion));
        const float sep = Ui::px(4.0f);
        const float anchoExplorar =
            ImGui::CalcTextSize("...").x + ImGui::GetStyle().FramePadding.x * 2.0f + Ui::px(10.0f);
        ImGui::SetNextItemWidth(
            std::max(Ui::px(80.0f), Widgets::anchoValor() - anchoExplorar - sep));
        ImGui::InputText("##ubicacionImportar", ubicacionImportarBuffer,
                         sizeof(ubicacionImportarBuffer));
        ImGui::SameLine(0.0f, sep);
        if (ImGui::Button("...##explorarUbicImportar", ImVec2(anchoExplorar, 0.0f))) {
            const std::string elegida = FileManager::seleccionarCarpetaSistema();
            if (!elegida.empty()) {
                std::snprintf(ubicacionImportarBuffer, sizeof(ubicacionImportarBuffer), "%s",
                              elegida.c_str());
            }
        }
        destinoCopia = ubicacionImportarBuffer;
    }

    const std::string nombre = nombreImportarBuffer;
    const char* aviso = nullptr;
    if (nombre.empty())
        aviso = model->traducir(Texto::NombreVacio);
    else if (!ProjectPaths::esNombreValido(nombre) || nombre[0] == '.')
        aviso = model->traducir(Texto::ImportarNombreInvalido);
    else if (model->existeProyecto(nombre))
        aviso = model->traducir(Texto::NombreRepetido);
    else if (copiar && destinoCopia.empty())
        aviso = model->traducir(Texto::UbicacionInvalida);
    else if (copiar) {
        const std::string rutaFinal = ProjectPaths::directorioProyectoEn(destinoCopia, nombre);
        std::error_code ec;
        if (std::filesystem::exists(rutaFinal, ec))
            aviso = model->traducir(Texto::CarpetaYaExiste);
        else
            Widgets::notaValor(rutaFinal.c_str());
    } else {
        Widgets::notaValor(origenImportar.carpeta.c_str());
    }
    if (aviso) Widgets::notaValor(aviso);

    ImGui::Spacing();
    ImGui::BeginDisabled(aviso != nullptr);
    const bool importar = Widgets::botonPrincipal(
        etiqueta(model, Texto::Importar).c_str(),
        ImVec2(Ui::px(150.0f), ImGui::GetFrameHeight() + Ui::px(8.0f)));
    ImGui::EndDisabled();
    ImGui::SameLine();
    if (ImGui::Button(etiqueta(model, Texto::Cancelar).c_str(),
                      ImVec2(Ui::px(120.0f), ImGui::GetFrameHeight() + Ui::px(8.0f))))
        hayOrigenImportar = false;
    if (importar && !aviso) {
        model->pedirImportacion(origenImportar.carpeta, nombre, copiar,
                                copiar ? destinoCopia : std::string());
        hayOrigenImportar = false;
    }
}
