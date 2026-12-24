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
// Vistas del dialogo de exportacion (formulario, progreso y resultado),
// estilizadas con los controles compartidos de Widgets.
#include "ExportDialog.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include <imgui.h>

#include "FileManager/FileManager.h"
#include "Toolchains/GestorToolchains.h"
#include "../../Localizacion/Localizacion.h"
#include "../Tema/Escala.h"
#include "../Tema/TemaEditor.h"
#include "../Widgets/Widgets.h"

using Localizacion::Texto;
using Localizacion::etiqueta;
using Localizacion::tr;

namespace {

void campoRutaSistema(const char* label, const char* id, char* buffer, std::size_t tamano,
                      const char* pista, bool conQuitar) {
    Widgets::etiqueta(label);
    ImGui::PushID(id);
    const float sep = Ui::px(4.0f);
    const float anchoBuscar = Ui::px(76.0f);
    const float anchoQuitar = (conQuitar && buffer[0] != '\0') ? Ui::px(64.0f) + sep : 0.0f;
    ImGui::SetNextItemWidth(
        std::max(Ui::px(80.0f), Widgets::anchoValor() - anchoBuscar - sep - anchoQuitar));
    ImGui::InputTextWithHint("##ruta", pista, buffer, tamano);
    ImGui::SameLine(0.0f, sep);
    if (ImGui::Button("Buscar...", ImVec2(anchoBuscar, 0.0f))) {
        const std::string elegido = FileManager::seleccionarArchivoSistema();
        if (!elegido.empty()) std::snprintf(buffer, tamano, "%s", elegido.c_str());
    }
    if (conQuitar && buffer[0] != '\0') {
        ImGui::SameLine(0.0f, sep);
        if (ImGui::Button(etiqueta(Texto::Quitar).c_str(), ImVec2(Ui::px(64.0f), 0.0f)))
            buffer[0] = '\0';
    }
    ImGui::PopID();
}

}  // namespace

void ExportDialog::renderFormulario() {
    const float anchoContenido = Ui::px(540.0f);
    const float altoMax = std::max(Ui::px(260.0f), ImGui::GetMainViewport()->WorkSize.y * 0.70f);

    const std::vector<GameExporter::Plataforma> plataformas =
        GameExporter::plataformasDisponibles();
    const GameExporter::Plataforma platActual =
        (plataformaIdx_ >= 0 && plataformaIdx_ < static_cast<int>(plataformas.size()))
            ? plataformas[static_cast<std::size_t>(plataformaIdx_)]
            : GameExporter::Plataforma::Linux;
    const bool esAndroid = (platActual == GameExporter::Plataforma::Android);
    const bool esWindows = (platActual == GameExporter::Plataforma::Windows);

    // Con opciones de Android o firma abiertas, el formulario usa un area con
    // scroll acotada al viewport para no cortar el pie del modal.
    const bool conScroll = esAndroid || firmaHabilitada_;
    if (conScroll) {
        ImGui::BeginChild("##FormExportScroll", ImVec2(anchoContenido, altoMax),
                          ImGuiChildFlags_None);
    } else {
        ImGui::Dummy(ImVec2(anchoContenido, 0.0f));
    }

    Widgets::OpcionesCaja opCaja;
    opCaja.sinMenu = true;
    opCaja.abiertaPorDefecto = true;

    if (Widgets::comenzarCaja(tr(Texto::ConfiguracionDeExportacion), "##cajaExportGen", opCaja)
            .abierta) {
        Widgets::etiqueta(tr(Texto::TipoProyecto));
        ImGui::AlignTextToFramePadding();
        if (proyectoActual_.empty()) {
            TemaEditor::texto(TemaEditor::RolColor::Error, "%s", tr(Texto::ProyectoNinguno));
        } else {
            ImGui::TextUnformatted(proyectoActual_.c_str());
        }

        Widgets::campoTexto(tr(Texto::NombreDelEjecutable), nombreEjecutable_,
                            IM_ARRAYSIZE(nombreEjecutable_));
        Widgets::campoTexto(tr(Texto::NombreDelProyectoExportado), nombreProyectoExportado_,
                            IM_ARRAYSIZE(nombreProyectoExportado_));

        std::vector<const char*> etiquetasPlat;
        etiquetasPlat.reserve(plataformas.size());
        for (GameExporter::Plataforma plataforma : plataformas)
            etiquetasPlat.push_back(GameExporter::etiquetaPlataforma(plataforma));
        Widgets::campoCombo(tr(Texto::PlataformaObjetivo), &plataformaIdx_,
                            etiquetasPlat.data(), static_cast<int>(etiquetasPlat.size()));

        campoRutaSistema(esAndroid ? "Icono app (.png)" : "Icono (.png/.ico)", "IconoExport",
                         rutaIcono_, IM_ARRAYSIZE(rutaIcono_), "(opcional)", true);
    }
    Widgets::terminarCaja();

    Widgets::OpcionesCaja opFirma;
    opFirma.sinMenu = true;
    opFirma.abiertaPorDefecto = firmaHabilitada_;
    if (Widgets::comenzarCaja("Firma digital", "##cajaExportFirma", opFirma).abierta) {
        Widgets::casilla("Firmar paquete", &firmaHabilitada_);
        if (firmaHabilitada_) {
            if (esWindows) {
                Widgets::nota("Firma Authenticode (Windows .pfx / .p12)");
                campoRutaSistema("Certificado", "CertWin", firmaCertificado_,
                                 IM_ARRAYSIZE(firmaCertificado_), "Ruta al .pfx / .p12", false);
                Widgets::campoTexto("Contrasena", firmaPasswordCert_,
                                    IM_ARRAYSIZE(firmaPasswordCert_),
                                    ImGuiInputTextFlags_Password);
                Widgets::campoTexto("Timestamp", firmaTimestamp_, IM_ARRAYSIZE(firmaTimestamp_));
            } else if (esAndroid) {
                Widgets::nota("Firma Release Android (Keystore .jks / .keystore)");
                campoRutaSistema("Keystore", "KeystoreAnd", firmaKeystore_,
                                 IM_ARRAYSIZE(firmaKeystore_), "Ruta al .jks / .keystore", false);
                Widgets::campoTexto("Pass Keystore", firmaPasswordKeystore_,
                                    IM_ARRAYSIZE(firmaPasswordKeystore_),
                                    ImGuiInputTextFlags_Password);
                Widgets::campoTexto("Alias clave", firmaAliasKeystore_,
                                    IM_ARRAYSIZE(firmaAliasKeystore_));
                Widgets::campoTexto("Pass clave", firmaPasswordClave_,
                                    IM_ARRAYSIZE(firmaPasswordClave_),
                                    ImGuiInputTextFlags_Password);
            } else {
                Widgets::nota("Firma Linux (SHA-256 + firma GPG separada .asc)");
                Widgets::campoTexto("Clave GPG", firmaClaveGpg_, IM_ARRAYSIZE(firmaClaveGpg_));
            }
        }
    }
    Widgets::terminarCaja();

    if (esAndroid) {
        if (!dispositivosConsultados_) refrescarDispositivosAndroid();

        if (Widgets::comenzarCaja("Android (OpenGL ES 3.0 / GameActivity)",
                                  "##cajaExportAndroid", opCaja)
                .abierta) {
            Widgets::campoTexto("Package Name", androidPackage_, IM_ARRAYSIZE(androidPackage_));
            if (Widgets::campoEntero("Version Code", &androidVersionCode_, 0.2f, 1, 999999) &&
                androidVersionCode_ < 1)
                androidVersionCode_ = 1;
            Widgets::campoTexto("Version Name", androidVersionName_,
                                IM_ARRAYSIZE(androidVersionName_));
            const char* kOrientaciones[] = {"Horizontal (landscape)", "Vertical (portrait)",
                                            "Sensor"};
            Widgets::campoCombo("Orientacion", &androidOrientacionIdx_, kOrientaciones, 3);
            Widgets::casilla("ABI arm64-v8a", &androidAbiArm64_);
            Widgets::casilla("ABI x86_64 (emulador)", &androidAbiX86_64_);
            Widgets::casilla("Compilacion Debug", &androidModoDebug_);
            Widgets::casilla("Generar App Bundle (.aab)", &androidGenerarAab_);

            if (Widgets::seccion("Dispositivo Android (adb)", true)) {
                Widgets::etiqueta("Dispositivo");
                const float anchoRef = Ui::px(84.0f);
                const float sep = Ui::px(4.0f);
                const float anchoCombo =
                    std::max(Ui::px(80.0f), Widgets::anchoValor() - anchoRef - sep);
                if (dispositivosAndroid_.empty()) {
                    ImGui::BeginDisabled();
                    ImGui::SetNextItemWidth(anchoCombo);
                    if (ImGui::BeginCombo("##devAnd", "Ningun dispositivo autorizado"))
                        ImGui::EndCombo();
                    ImGui::EndDisabled();
                } else {
                    const auto& actual =
                        dispositivosAndroid_[static_cast<std::size_t>(dispositivoAndroidIdx_)];
                    const std::string preview = actual.modelo + " (" + actual.serial + ")";
                    ImGui::SetNextItemWidth(anchoCombo);
                    if (ImGui::BeginCombo("##devAnd", preview.c_str())) {
                        for (int i = 0; i < static_cast<int>(dispositivosAndroid_.size()); ++i) {
                            const auto& d = dispositivosAndroid_[static_cast<std::size_t>(i)];
                            const std::string lbl = d.modelo + " (" + d.serial + ")";
                            if (ImGui::Selectable(lbl.c_str(), dispositivoAndroidIdx_ == i))
                                dispositivoAndroidIdx_ = i;
                        }
                        ImGui::EndCombo();
                    }
                }
                ImGui::SameLine(0.0f, sep);
                if (ImGui::Button("Refrescar", ImVec2(anchoRef, 0.0f)))
                    refrescarDispositivosAndroid();

                ImGui::BeginDisabled(dispositivosAndroid_.empty() || androidGenerarAab_);
                Widgets::casilla("Instalar y abrir al terminar", &androidDesplegarAlFinalizar_);
                ImGui::EndDisabled();

                const EntornoAndroid envAndroid = ExportadorAndroid::detectarEntorno();
                if (envAndroid.listoParaCompilarApk()) {
                    TemaEditor::texto(TemaEditor::RolColor::Exito,
                                      "Android SDK/NDK/Gradle listos para compilar APK/AAB.");
                } else {
                    TemaEditor::texto(
                        TemaEditor::RolColor::Aviso,
                        "Faltan dependencias Android (SDK/NDK/Gradle): se generara proyecto Gradle.");
                    auto& gestorTc = GestorToolchains::global();
                    const auto tareaTc = gestorTc.estadoTarea(IdToolchain::AndroidExport);
                    ImGui::BeginDisabled(tareaTc.activa);
                    if (Widgets::botonAncho("Instalar dependencias Android ahora"))
                        gestorTc.iniciarInstalacion(IdToolchain::AndroidExport, false);
                    ImGui::EndDisabled();
                    if (tareaTc.activa && tareaTc.objetivo == IdToolchain::AndroidExport) {
                        Widgets::barraProgreso(tareaTc.progreso, tareaTc.etapa.c_str());
                    } else {
                        Widgets::nota("Tambien puedes gestionarlo en Opciones -> Proyectos.");
                    }
                }
                Widgets::terminarSeccion();
            }
        }
        Widgets::terminarCaja();
    }

    if (estado_.hayMensaje() && estado_.resultado() == EstadoExportacion::Resultado::Error) {
        ImGui::Spacing();
        const ImVec4 colErr = TemaEditor::color(TemaEditor::RolColor::Error);
        Widgets::textoMultilineaSeleccionable("##errorPrecondExport", estado_.mensaje(),
                                              ImVec2(-1.0f, 0.0f), true, &colErr, 120.0f);
    }

    if (conScroll) ImGui::EndChild();

    ImGui::Spacing();
    if (Widgets::botonPrincipal(etiqueta(Texto::Exportar).c_str(), Ui::px(130.0f, 0.0f))) {
        iniciarExportacion();
    }
    if (esAndroid && !androidGenerarAab_ && !dispositivosAndroid_.empty()) {
        ImGui::SameLine();
        const auto& dev =
            dispositivosAndroid_[static_cast<std::size_t>(dispositivoAndroidIdx_)];
        const std::string btnTxt = "Exportar y ejecutar en " + dev.modelo;
        const float anchoBtn =
            ImGui::CalcTextSize(btnTxt.c_str()).x + ImGui::GetStyle().FramePadding.x * 2.0f +
            Ui::px(8.0f);
        if (Widgets::botonPrincipal(btnTxt.c_str(), ImVec2(anchoBtn, 0.0f))) {
            androidDesplegarAlFinalizar_ = true;
            androidModoDebug_ = true;
            iniciarExportacion();
        }
    }
    ImGui::SameLine();
    if (ImGui::Button(etiqueta(Texto::Cancelar).c_str(), Ui::px(110.0f, 0.0f)) ||
        ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
        abierto_ = false;
    }
}

void ExportDialog::renderProgreso() {
    ImGui::PushFont(Widgets::fuenteNegrita());
    ImGui::Text(tr(Texto::Exportando), nombreProyectoExportado_);
    ImGui::PopFont();
    ImGui::Spacing();

    renderSpinner(12.0f, 2.5f);
    ImGui::SameLine(0.0f, Ui::px(10.0f));
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(estado_.etapa().c_str());

    ImGui::Spacing();
    Widgets::barraProgreso(estado_.progreso(), nullptr, Ui::px(420.0f));

    if (estado_.hayMensaje()) {
        ImGui::Spacing();
        Widgets::textoMultilineaSeleccionable("##logExport", estado_.mensaje(),
                                              Ui::px(420.0f, 160.0f), false);
    }

    ImGui::Spacing();
    ImGui::BeginDisabled(estado_.exportando());
    if (ImGui::Button(etiqueta(Texto::Cerrar).c_str(), Ui::px(120.0f, 0.0f))) {
        abierto_ = false;
    }
    ImGui::EndDisabled();
    if (estado_.exportando() &&
        ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
        ImGui::SetTooltip("%s", tr(Texto::LaExportacionEnCursoDebe));
    }
}

void ExportDialog::renderResultado() {
    const bool exito = estado_.resultado() == EstadoExportacion::Resultado::Exito;
    ImGui::PushFont(Widgets::fuenteNegrita());
    TemaEditor::texto(exito ? TemaEditor::RolColor::Exito : TemaEditor::RolColor::Error,
                      "%s", tr(exito ? Texto::ExportacionTerminada : Texto::ExportacionFallo));
    ImGui::PopFont();
    ImGui::Spacing();

    if (estado_.hayMensaje()) {
        const ImVec4 color = exito ? TemaEditor::color(TemaEditor::RolColor::Exito)
                                   : TemaEditor::color(TemaEditor::RolColor::Error);
        Widgets::textoMultilineaSeleccionable("##msgResultadoExport", estado_.mensaje(),
                                              Ui::px(440.0f, 0.0f), true, &color, 160.0f);
        if (ImGui::Button("Copiar###copiarResExport")) {
            ImGui::SetClipboardText(estado_.mensaje().c_str());
        }
    }

    if (exito && ultimaExportacionFueAndroid_ && !androidGenerarAab_) {
        const std::string apk = ExportadorAndroid::buscarApkGenerado(
            ultimaSalidaExportacion_, androidModoDebug_);
        if (!apk.empty()) {
            ImGui::Spacing();
            const ImVec4 colTenue = ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);
            Widgets::textoSeleccionable("##rutaApkExport", "APK: " + apk, Ui::px(440.0f),
                                        true, &colTenue);
            if (Widgets::botonPrincipal("Instalar y ejecutar APK en dispositivo",
                                        ImVec2(Ui::px(300.0f), 0.0f))) {
                refrescarDispositivosAndroid();
                const std::string serial =
                    dispositivosAndroid_.empty()
                        ? std::string()
                        : dispositivosAndroid_[static_cast<std::size_t>(
                                                   dispositivoAndroidIdx_)]
                              .serial;
                despliegueExito_ =
                    GestorToolchains::global().desplegarApkEnDispositivo(
                        apk, androidPackage_, serial, mensajeDespliegue_);
            }
            if (!mensajeDespliegue_.empty()) {
                const ImVec4 colD =
                    despliegueExito_
                        ? TemaEditor::color(TemaEditor::RolColor::Exito)
                        : TemaEditor::color(TemaEditor::RolColor::Error);
                Widgets::textoMultilineaSeleccionable("##msgDespliegueExport", mensajeDespliegue_,
                                                      Ui::px(440.0f, 0.0f), true, &colD, 110.0f);
            }
        }
    }

    ImGui::Spacing();
    if (Widgets::botonPrincipal(etiqueta(Texto::ExportarOtraVez).c_str(), Ui::px(160.0f, 0.0f))) {
        mensajeDespliegue_.clear();
        estado_.reiniciar();
    }
    ImGui::SameLine();
    if (ImGui::Button(etiqueta(Texto::Cerrar).c_str(), Ui::px(110.0f, 0.0f)) ||
        ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
        abierto_ = false;
    }
}
