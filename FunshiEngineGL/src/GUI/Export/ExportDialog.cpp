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
#include "ExportDialog.h"

#include "Exportador/IconoYFirmaExportacion.h"
#include "Exportador/PrecondicionesExportacion.h"
#include "Toolchains/GestorToolchains.h"

#include <imgui.h>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <memory>

#include "../../Localizacion/Localizacion.h"
#include "../Tema/Escala.h"
#include "../Widgets/Widgets.h"

using Localizacion::Texto;

namespace {

std::string slugPaqueteAndroid(const std::string& nombre) {
    std::string out;
    for (unsigned char c : nombre) {
        if (std::isalnum(c)) {
            out.push_back(static_cast<char>(std::tolower(c)));
        }
    }
    if (out.empty() || std::isdigit(static_cast<unsigned char>(out[0]))) {
        out = "juego" + out;
    }
    return out;
}

}  // namespace

ExportDialog::ExportDialog(const std::string& proyectoActual)
    : proyectoActual_(proyectoActual) {
    aplicarValoresPorDefectoProyecto();
}

void ExportDialog::setProyectoActual(const std::string& proyecto) {
    proyectoActual_ = proyecto;
    aplicarValoresPorDefectoProyecto();
}

void ExportDialog::aplicarValoresPorDefectoProyecto() {
    if (proyectoActual_.empty()) return;
    std::snprintf(nombreEjecutable_, sizeof(nombreEjecutable_), "%s",
                  proyectoActual_.c_str());
    std::snprintf(nombreProyectoExportado_, sizeof(nombreProyectoExportado_),
                  "%sExport", proyectoActual_.c_str());
    const std::string pkg = "com.funshi." + slugPaqueteAndroid(proyectoActual_);
    std::snprintf(androidPackage_, sizeof(androidPackage_), "%s", pkg.c_str());
}

void ExportDialog::refrescarDispositivosAndroid() {
    auto estado = adbAsync_;
    {
        std::lock_guard<std::mutex> lock(estado->mtx);
        if (estado->consultando) return;
        estado->consultando = true;
    }
    const bool encolada = MotorHilos::compartido().encolar([estado]() {
        std::vector<DispositivoAndroid> activos;
        for (const auto& d : GestorToolchains::global().listarDispositivosAdb()) {
            if (d.estadoAdb == "device") {
                activos.push_back(d);
            }
        }
        std::lock_guard<std::mutex> lock(estado->mtx);
        estado->dispositivos = std::move(activos);
        estado->listo = true;
        estado->consultando = false;
    });
    if (!encolada) {
        std::lock_guard<std::mutex> lock(estado->mtx);
        estado->consultando = false;
    }
    dispositivosConsultados_ = true;
}

void ExportDialog::seleccionarPlataformaAndroid(bool desplegarAlFinalizar) {
    const auto plataformas = GameExporter::plataformasDisponibles();
    for (std::size_t i = 0; i < plataformas.size(); ++i) {
        if (plataformas[i] == GameExporter::Plataforma::Android) {
            plataformaIdx_ = static_cast<int>(i);
            break;
        }
    }
    if (!proyectoActual_.empty()) {
        std::snprintf(nombreProyectoExportado_, sizeof(nombreProyectoExportado_),
                      "%sAndroid", proyectoActual_.c_str());
    }
    desplegarCuandoHayaDispositivo_ = desplegarAlFinalizar;
    refrescarDispositivosAndroid();
    androidModoDebug_ = true;
    androidGenerarAab_ = false;
    androidDesplegarAlFinalizar_ =
        desplegarAlFinalizar && !dispositivosAndroid_.empty();
}

ExportDialog::~ExportDialog() {
    // Unir el hilo de exportacion ANTES de que se destruyan el mutex y las
    // colas (van declarados despues de exporter_).
    exporter_.reset();
}

ExportDialog::Vista ExportDialog::vista() const noexcept {
    switch (estado_.fase()) {
    case EstadoExportacion::Fase::Exportando:
        return Vista::Progreso;
    case EstadoExportacion::Fase::Resultado:
        return Vista::Resultado;
    case EstadoExportacion::Fase::Configuracion:
        break;
    }
    return Vista::Formulario;
}

void ExportDialog::render() {
    if (!abierto_) return;

    procesarColas();

    ImGui::OpenPopup("###Exportar Juego");
    const std::string titulo =
        Localizacion::etiqueta(Texto::ExportarJuego, "###Exportar Juego");
    if (Widgets::comenzarModal(titulo.c_str(),
                               estado_.exportando() ? nullptr : &abierto_,
                               ImGuiWindowFlags_AlwaysAutoResize |
                                   ImGuiWindowFlags_NoSavedSettings,
                               ImVec2(Ui::px(560.0f), 0.0f))) {
        switch (vista()) {
        case Vista::Progreso:
            renderProgreso();
            break;
        case Vista::Resultado:
            renderResultado();
            break;
        case Vista::Formulario:
            renderFormulario();
            break;
        }
        if (!abierto_) ImGui::CloseCurrentPopup();
        Widgets::terminarModal();
    }

    if (!abierto_) cerrado_ = true;
}

void ExportDialog::iniciarExportacion() {
    estado_.iniciar();

    const std::string rutaProyecto =
        EditorConfig::directorioProyecto(proyectoActual_);
    std::string error;
    if (!PrecondicionesExportacion::comprobar(proyectoActual_, rutaProyecto,
                                              error)) {
        estado_.finalizar(false, error);
        return;
    }

    GameExporter::Config cfg;
    cfg.proyectoOrigen = rutaProyecto;
    cfg.nombreProyecto = proyectoActual_;
    cfg.nombreEjecutable = nombreEjecutable_;
    cfg.nombreProyectoExportado = nombreProyectoExportado_;
    const std::vector<GameExporter::Plataforma> plataformas =
        GameExporter::plataformasDisponibles();
    const int indice = (plataformaIdx_ >= 0 &&
                        plataformaIdx_ < static_cast<int>(plataformas.size()))
                           ? plataformaIdx_
                           : 0;
    cfg.plataforma = plataformas[static_cast<std::size_t>(indice)];
    cfg.directorioSalida = EditorConfig::directorioExportaciones() + "/" +
                           std::string(nombreProyectoExportado_);
    cfg.icono.rutaIcono = rutaIcono_;
    cfg.firma.habilitar = firmaHabilitada_;
    cfg.firma.rutaCertificado = firmaCertificado_;
    cfg.firma.passwordCertificado = firmaPasswordCert_;
    cfg.firma.servidorTimestamp = firmaTimestamp_;
    cfg.firma.claveGpg = firmaClaveGpg_;
    cfg.firma.rutaKeystore = firmaKeystore_;
    cfg.firma.passwordKeystore = firmaPasswordKeystore_;
    cfg.firma.aliasClave = firmaAliasKeystore_;
    cfg.firma.passwordClave = firmaPasswordClave_;

    {
        const bool esWin = (cfg.plataforma == GameExporter::Plataforma::Windows);
        const bool esAnd = (cfg.plataforma == GameExporter::Plataforma::Android);
        std::string errVal;
        if (!IconoYFirmaExportacion::validarIcono(cfg.icono, esAnd, errVal)) {
            estado_.finalizar(false, errVal);
            return;
        }
        if (!IconoYFirmaExportacion::validarFirma(esWin, esAnd, cfg.firma, errVal)) {
            estado_.finalizar(false, errVal);
            return;
        }
    }

    ultimaSalidaExportacion_ = cfg.directorioSalida;
    ultimaExportacionFueAndroid_ =
        (cfg.plataforma == GameExporter::Plataforma::Android);
    mensajeDespliegue_.clear();
    if (cfg.plataforma == GameExporter::Plataforma::Android) {
        cfg.android.icono = cfg.icono;
        cfg.android.firma = cfg.firma;
        cfg.android.packageName = androidPackage_;
        cfg.android.versionCode = androidVersionCode_;
        cfg.android.versionName = androidVersionName_;
        cfg.android.orientacion =
            androidOrientacionIdx_ == 1
                ? "portrait"
                : (androidOrientacionIdx_ == 2 ? "sensor" : "landscape");
        cfg.android.abis.clear();
        if (androidAbiArm64_) cfg.android.abis.push_back("arm64-v8a");
        if (androidAbiX86_64_) cfg.android.abis.push_back("x86_64");
        if (cfg.android.abis.empty()) cfg.android.abis.push_back("arm64-v8a");
        cfg.android.modoDebug = androidModoDebug_;
        cfg.android.generarAab = androidGenerarAab_;
        cfg.android.desplegarEnDispositivo =
            androidDesplegarAlFinalizar_ && !androidGenerarAab_;
        if (!dispositivosAndroid_.empty() &&
            dispositivoAndroidIdx_ >= 0 &&
            dispositivoAndroidIdx_ < static_cast<int>(dispositivosAndroid_.size())) {
            cfg.android.serialDispositivo =
                dispositivosAndroid_[static_cast<std::size_t>(dispositivoAndroidIdx_)]
                    .serial;
        }
    }

    cfg.onLog = [this](const std::string& msg) { encolarLog(msg); };
    cfg.onProgreso = [this](float p, const std::string& etapa) { encolarProgreso(p, etapa); };
    cfg.onFinalizado = [this](bool exito, const std::string& msg) { encolarFinalizado(exito, msg); };

    exporter_ = std::make_unique<GameExporter>(cfg);
    if (!motorHilos_) motorHilos_ = std::make_unique<MotorHilos>(1);
    exporter_->setMotorHilos(motorHilos_.get());
    exporter_->iniciar();
}

void ExportDialog::encolarLog(const std::string& msg) {
    std::lock_guard<std::mutex> lock(mtx_);
    logQueue_.push({msg});
}

void ExportDialog::encolarProgreso(float p, const std::string& etapa) {
    std::lock_guard<std::mutex> lock(mtx_);
    progresoQueue_.push({p, etapa});
}

void ExportDialog::encolarFinalizado(bool exito, const std::string& msg) {
    std::lock_guard<std::mutex> lock(mtx_);
    finalizadoQueue_.push({exito, msg});
}

void ExportDialog::procesarColas() {
    if (adbAsync_) {
        bool actualizar = false;
        std::vector<DispositivoAndroid> nuevos;
        {
            std::lock_guard<std::mutex> lock(adbAsync_->mtx);
            if (adbAsync_->listo) {
                nuevos = std::move(adbAsync_->dispositivos);
                adbAsync_->listo = false;
                actualizar = true;
            }
        }
        if (actualizar) {
            dispositivosAndroid_ = std::move(nuevos);
            if (dispositivoAndroidIdx_ >= static_cast<int>(dispositivosAndroid_.size())) {
                dispositivoAndroidIdx_ = 0;
            }
            if (desplegarCuandoHayaDispositivo_) {
                androidDesplegarAlFinalizar_ = !dispositivosAndroid_.empty();
                desplegarCuandoHayaDispositivo_ = false;
            }
        }
    }
    std::lock_guard<std::mutex> lock(mtx_);
    while (!logQueue_.empty()) {
        estado_.registrarLog(logQueue_.front().msg);
        logQueue_.pop();
    }
    while (!progresoQueue_.empty()) {
        estado_.registrarProgreso(progresoQueue_.front().p,
                                  progresoQueue_.front().etapa);
        progresoQueue_.pop();
    }
    while (!finalizadoQueue_.empty()) {
        estado_.finalizar(finalizadoQueue_.front().exito,
                          finalizadoQueue_.front().msg);
        finalizadoQueue_.pop();
    }
}

void ExportDialog::renderSpinner(float radius, float thickness) {
    const float r = Ui::px(radius);
    const float t = Ui::px(thickness);
    ImDrawList* drawList = ImGui::GetWindowDrawList();
    ImVec2 center = ImGui::GetCursorScreenPos();
    center.x += r;
    center.y += r;

    const float ang = ImGui::GetTime() * 8.0f;
    const float aMin = 3.14159f * 2.0f * std::fmod(ang, 1.0f);
    const float aMax = aMin + 3.14159f * 2.0f * 0.75f;

    drawList->PathArcTo(center, r - t, aMin, aMax);
    drawList->PathStroke(ImGui::GetColorU32(ImGuiCol_CheckMark), 0, t);
    ImGui::Dummy(ImVec2(r * 2.0f, r * 2.0f));
}
