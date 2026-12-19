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
#include "../Tema/TemaEditor.h"

#include "Exportador/IconoYFirmaExportacion.h"
#include "Exportador/PrecondicionesExportacion.h"
#include "FileManager/FileManager.h"
#include "Toolchains/GestorToolchains.h"

#include <imgui.h>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <memory>
#include <cmath>
#include <filesystem>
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
    // colas (van declarados despues de exporter_, asi que sus destructores
    // correrian primero): mientras el hilo siga encolando, esa memoria tiene
    // que seguir viva.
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

    // Procesar mensajes del hilo de exportacion en el hilo UI
    procesarColas();

    ImGui::OpenPopup("###Exportar Juego");
    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

    // El boton X del titulo solo esta disponible fuera de una exportacion:
    // cerrar a mitad uniria el hilo en el destructor y congelaria el editor.
    if (ImGui::BeginPopupModal(Localizacion::etiqueta(Texto::ExportarJuego, "###Exportar Juego").c_str(),
                               estado_.exportando() ? nullptr : &abierto_,
                               ImGuiWindowFlags_AlwaysAutoResize)) {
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
        // Cerrar el popup de ImGui junto con el dialogo: sin esto, el estado
        // del popup quedaria abierto en el contexto de ImGui aunque el
        // dialogo deje de renderizarse.
        if (!abierto_) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }

    if (!abierto_) cerrado_ = true;
}

void ExportDialog::renderFormulario() {
    ImGui::Text("%s", Localizacion::tr(Texto::ConfiguracionDeExportacion));
    ImGui::Separator();
    ImGui::Spacing();

    // De que proyecto se exporta: sin esta linea no se ve de donde sale la
    // exportacion (y un proyecto sin nombre es un fallo silencioso).
    if (proyectoActual_.empty()) {
        ImGui::TextColored(TemaEditor::color(TemaEditor::RolColor::Error),
                           "%s", Localizacion::tr(Texto::ProyectoNinguno));
    } else {
        ImGui::Text(Localizacion::tr(Texto::Proyecto), proyectoActual_.c_str());
    }

    ImGui::InputText(
            Localizacion::etiqueta(Texto::NombreDelEjecutable).c_str(),
            nombreEjecutable_, IM_ARRAYSIZE(nombreEjecutable_));
    ImGui::InputText(
            Localizacion::etiqueta(Texto::NombreDelProyectoExportado).c_str(),
            nombreProyectoExportado_, IM_ARRAYSIZE(nombreProyectoExportado_));

    // La plataforma destino depende de la maquina: en Windows el toolchain
    // es el nativo (sale un .exe con sus DLL al lado); en Linux se puede
    // ademas cruzar a Windows.
    const std::vector<GameExporter::Plataforma> plataformas =
        GameExporter::plataformasDisponibles();
    std::vector<const char*> etiquetas;
    etiquetas.reserve(plataformas.size());
    for (GameExporter::Plataforma plataforma : plataformas) {
        etiquetas.push_back(GameExporter::etiquetaPlataforma(plataforma));
    }
    ImGui::Combo(Localizacion::etiqueta(Texto::PlataformaObjetivo).c_str(), &plataformaIdx_, etiquetas.data(),
                 static_cast<int>(etiquetas.size()));

    const GameExporter::Plataforma platActual =
        (plataformaIdx_ >= 0 &&
         plataformaIdx_ < static_cast<int>(plataformas.size()))
            ? plataformas[static_cast<std::size_t>(plataformaIdx_)]
            : GameExporter::Plataforma::Linux;
    const bool esAndroid = (platActual == GameExporter::Plataforma::Android);
    const bool esWindows = (platActual == GameExporter::Plataforma::Windows);

    // --- Icono del ejecutable / aplicacion (todas las plataformas) ---
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::TextDisabled(esAndroid ? "Icono de la app (.png):"
                                  : "Icono del ejecutable (.png / .ico / .jpg):");
    ImGui::SetNextItemWidth(Ui::px(290.0f));
    ImGui::InputTextWithHint("##RutaIconoExport", "(opcional)", rutaIcono_,
                             IM_ARRAYSIZE(rutaIcono_));
    ImGui::SameLine();
    if (ImGui::Button("Buscar...##IconoExport")) {
        const std::string elegido = FileManager::seleccionarArchivoSistema();
        if (!elegido.empty()) {
            std::snprintf(rutaIcono_, sizeof(rutaIcono_), "%s", elegido.c_str());
        }
    }
    if (rutaIcono_[0] != '\0') {
        ImGui::SameLine();
        if (ImGui::Button("Quitar##IconoExport")) rutaIcono_[0] = '\0';
    }

    // --- Firma digital (se adapta a Windows, Linux o Android) ---
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Checkbox("Firmar ejecutable / paquete digitalmente", &firmaHabilitada_);
    if (firmaHabilitada_) {
        if (esWindows) {
            ImGui::TextDisabled("Firma Authenticode (Windows .pfx / .p12):");
            ImGui::SetNextItemWidth(Ui::px(290.0f));
            ImGui::InputTextWithHint("##CertWin", "Ruta al certificado .pfx / .p12",
                                     firmaCertificado_, IM_ARRAYSIZE(firmaCertificado_));
            ImGui::SameLine();
            if (ImGui::Button("Buscar...##CertWin")) {
                const std::string elegido = FileManager::seleccionarArchivoSistema();
                if (!elegido.empty()) {
                    std::snprintf(firmaCertificado_, sizeof(firmaCertificado_), "%s",
                                  elegido.c_str());
                }
            }
            ImGui::InputText("Contrasena certificado", firmaPasswordCert_,
                             IM_ARRAYSIZE(firmaPasswordCert_),
                             ImGuiInputTextFlags_Password);
            ImGui::InputText("Servidor timestamp", firmaTimestamp_,
                             IM_ARRAYSIZE(firmaTimestamp_));
        } else if (esAndroid) {
            ImGui::TextDisabled("Firma Release Android (Keystore .jks / .keystore):");
            ImGui::SetNextItemWidth(Ui::px(290.0f));
            ImGui::InputTextWithHint("##KeystoreAndroid", "Ruta al archivo .jks / .keystore",
                                     firmaKeystore_, IM_ARRAYSIZE(firmaKeystore_));
            ImGui::SameLine();
            if (ImGui::Button("Buscar...##KeystoreAndroid")) {
                const std::string elegido = FileManager::seleccionarArchivoSistema();
                if (!elegido.empty()) {
                    std::snprintf(firmaKeystore_, sizeof(firmaKeystore_), "%s",
                                  elegido.c_str());
                }
            }
            ImGui::InputText("Contrasena Keystore", firmaPasswordKeystore_,
                             IM_ARRAYSIZE(firmaPasswordKeystore_),
                             ImGuiInputTextFlags_Password);
            ImGui::InputText("Alias de clave", firmaAliasKeystore_,
                             IM_ARRAYSIZE(firmaAliasKeystore_));
            ImGui::InputText("Contrasena de clave", firmaPasswordClave_,
                             IM_ARRAYSIZE(firmaPasswordClave_),
                             ImGuiInputTextFlags_Password);
        } else {
            ImGui::TextDisabled("Firma Linux (SHA-256 + firma GPG separada .asc):");
            ImGui::InputTextWithHint("Clave GPG", "(vacio = clave GPG por defecto)",
                                     firmaClaveGpg_, IM_ARRAYSIZE(firmaClaveGpg_));
        }
    }

    if (esAndroid) {
        if (!dispositivosConsultados_) {
            refrescarDispositivosAndroid();
        }
        ImGui::Separator();
        ImGui::TextDisabled("Opciones Android (OpenGL ES 3.0 / GameActivity):");
        ImGui::InputText("Package Name", androidPackage_, IM_ARRAYSIZE(androidPackage_));
        ImGui::InputInt("Version Code", &androidVersionCode_);
        if (androidVersionCode_ < 1) androidVersionCode_ = 1;
        ImGui::InputText("Version Name", androidVersionName_, IM_ARRAYSIZE(androidVersionName_));
        const char* kOrientaciones[] = {"Horizontal (landscape)", "Vertical (portrait)", "Sensor"};
        ImGui::Combo("Orientacion", &androidOrientacionIdx_, kOrientaciones, 3);
        ImGui::Checkbox("ABI arm64-v8a (telefono real)", &androidAbiArm64_);
        ImGui::SameLine();
        ImGui::Checkbox("ABI x86_64 (emulador)", &androidAbiX86_64_);
        ImGui::Checkbox("Compilacion Debug (firmada para pruebas)", &androidModoDebug_);
        ImGui::Checkbox("Generar Android App Bundle (.aab)", &androidGenerarAab_);

        ImGui::Spacing();
        ImGui::TextDisabled("Ejecucion en dispositivo Android (adb):");
        if (dispositivosAndroid_.empty()) {
            ImGui::TextDisabled("  No se detecto ningun telefono/emulador autorizado.");
        } else {
            const auto& actual =
                dispositivosAndroid_[static_cast<std::size_t>(dispositivoAndroidIdx_)];
            const std::string preview = actual.modelo + " (" + actual.serial + ")";
            if (ImGui::BeginCombo("Dispositivo destino", preview.c_str())) {
                for (int i = 0; i < static_cast<int>(dispositivosAndroid_.size()); ++i) {
                    const auto& d = dispositivosAndroid_[static_cast<std::size_t>(i)];
                    const std::string lbl = d.modelo + " (" + d.serial + ")";
                    if (ImGui::Selectable(lbl.c_str(), dispositivoAndroidIdx_ == i)) {
                        dispositivoAndroidIdx_ = i;
                    }
                }
                ImGui::EndCombo();
            }
        }
        ImGui::SameLine();
        if (ImGui::SmallButton("Refrescar")) {
            refrescarDispositivosAndroid();
        }
        ImGui::BeginDisabled(dispositivosAndroid_.empty() || androidGenerarAab_);
        ImGui::Checkbox("Instalar y abrir automaticamente al terminar",
                        &androidDesplegarAlFinalizar_);
        ImGui::EndDisabled();

        const EntornoAndroid envAndroid = ExportadorAndroid::detectarEntorno();
        if (envAndroid.listoParaCompilarApk()) {
            ImGui::TextColored(TemaEditor::color(TemaEditor::RolColor::Exito),
                               "Android SDK/NDK/Gradle listos para compilar APK/AAB.");
        } else {
            ImGui::TextColored(ImVec4(1.0f, 0.78f, 0.25f, 1.0f),
                               "Faltan dependencias Android (SDK/NDK/Gradle): se generara proyecto Gradle.");
            auto& gestorTc = GestorToolchains::global();
            const auto tareaTc = gestorTc.estadoTarea(IdToolchain::AndroidExport);
            ImGui::BeginDisabled(tareaTc.activa);
            if (ImGui::Button("Instalar dependencias Android ahora")) {
                gestorTc.iniciarInstalacion(IdToolchain::AndroidExport, false);
            }
            ImGui::EndDisabled();
            if (tareaTc.activa && tareaTc.objetivo == IdToolchain::AndroidExport) {
                ImGui::ProgressBar(tareaTc.progreso, Ui::px(280, 0), tareaTc.etapa.c_str());
            } else {
                ImGui::TextDisabled("Tambien puedes gestionarlo en Opciones -> Proyectos.");
            }
        }
    }

    // El motivo de un intento anterior que no llego a exportarse: sin esto el
    // fallo se pierde y el dialogo parece que no respondio.
    if (estado_.hayMensaje() &&
        estado_.resultado() == EstadoExportacion::Resultado::Error) {
        ImGui::Spacing();
        const ImVec4 colErr = TemaEditor::color(TemaEditor::RolColor::Error);
        Widgets::textoMultilineaSeleccionable("##errorPrecondExport", estado_.mensaje(),
                                              ImVec2(-1.0f, 0.0f), true, &colErr, 120.0f);
    }

    ImGui::Spacing();
    ImGui::Separator();

    if (ImGui::Button(Localizacion::etiqueta(Texto::Exportar).c_str(), Ui::px(120, 0))) {
        iniciarExportacion();
    }
    if (esAndroid && !androidGenerarAab_ && !dispositivosAndroid_.empty()) {
        ImGui::SameLine();
        const auto& dev =
            dispositivosAndroid_[static_cast<std::size_t>(dispositivoAndroidIdx_)];
        const std::string btnTxt = "Exportar y ejecutar en " + dev.modelo;
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.14f, 0.52f, 0.66f, 1.0f));
        if (ImGui::Button(btnTxt.c_str())) {
            androidDesplegarAlFinalizar_ = true;
            androidModoDebug_ = true;
            iniciarExportacion();
        }
        ImGui::PopStyleColor();
    }
    ImGui::SameLine();
    if (ImGui::Button(Localizacion::etiqueta(Texto::Cancelar).c_str(), Ui::px(120, 0))) {
        abierto_ = false;
    }
}

void ExportDialog::renderProgreso() {
    // UI de progreso con spinner indeterminado
    ImGui::Text(Localizacion::tr(Texto::Exportando), nombreProyectoExportado_);
    ImGui::Separator();
    ImGui::Spacing();

    // Spinner animado
    renderSpinner();
    ImGui::SameLine();
    ImGui::Text("  %s", estado_.etapa().c_str());

    ImGui::ProgressBar(estado_.progreso(), Ui::px(300, 0), "");

    if (estado_.hayMensaje()) {
        ImGui::Spacing();
        Widgets::textoMultilineaSeleccionable("##logExport", estado_.mensaje(),
                                              Ui::px(400, 150), false);
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::BeginDisabled(estado_.exportando());
    if (ImGui::Button(Localizacion::etiqueta(Texto::Cerrar).c_str(), Ui::px(120, 0))) {
        abierto_ = false;
    }
    ImGui::EndDisabled();
    if (estado_.exportando() &&
        ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
        ImGui::SetTooltip("%s", Localizacion::tr(Texto::LaExportacionEnCursoDebe));
    }
}

void ExportDialog::renderResultado() {
    const bool exito = estado_.resultado() == EstadoExportacion::Resultado::Exito;
    ImGui::Text("%s", Localizacion::tr(exito ? Texto::ExportacionTerminada : Texto::ExportacionFallo));
    ImGui::Separator();
    ImGui::Spacing();

    // El motivo (de exito o de error) queda siempre a la vista: es lo que
    // explica al usuario que paso con lo que pidio.
    if (estado_.hayMensaje()) {
        const ImVec4 color = exito ? TemaEditor::color(TemaEditor::RolColor::Exito)
                                   : TemaEditor::color(TemaEditor::RolColor::Error);
        Widgets::textoMultilineaSeleccionable("##msgResultadoExport", estado_.mensaje(),
                                              ImVec2(-1.0f, 0.0f), true, &color, 160.0f);
        if (ImGui::SmallButton("Copiar###copiarResExport")) {
            ImGui::SetClipboardText(estado_.mensaje().c_str());
        }
    }

    if (exito && ultimaExportacionFueAndroid_ && !androidGenerarAab_) {
        const std::string apk = ExportadorAndroid::buscarApkGenerado(
            ultimaSalidaExportacion_, androidModoDebug_);
        if (!apk.empty()) {
            ImGui::Spacing();
            const ImVec4 colTenue = ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);
            Widgets::textoSeleccionable("##rutaApkExport", "APK: " + apk, -1.0f, true, &colTenue);
            if (ImGui::Button("Instalar y ejecutar APK en dispositivo")) {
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
                                                      ImVec2(-1.0f, 0.0f), true, &colD, 110.0f);
            }
        }
    }

    ImGui::Spacing();
    ImGui::Separator();

    if (ImGui::Button(Localizacion::etiqueta(Texto::Cerrar).c_str(), Ui::px(120, 0))) {
        abierto_ = false;
    }
    ImGui::SameLine();
    if (ImGui::Button(Localizacion::etiqueta(Texto::ExportarOtraVez).c_str(), Ui::px(180, 0))) {
        // Vuelta al formulario: el resultado anterior se descarta y el
        // proyecto sigue siendo el mismo.
        mensajeDespliegue_.clear();
        estado_.reiniciar();
    }
}

void ExportDialog::iniciarExportacion() {
    estado_.iniciar();

    // Precondiciones: sin proyecto (o sin su carpeta) no hay nada que
    // exportar. El motivo se conserva en el estado para que la interfaz lo
    // muestre en vez de dejar al usuario sin saber que paso.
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
    cfg.directorioSalida = EditorConfig::directorioExportaciones() + "/" + std::string(nombreProyectoExportado_);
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
    ultimaExportacionFueAndroid_ = (cfg.plataforma == GameExporter::Plataforma::Android);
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

    // Callbacks thread-safe: usan cola para pasar mensajes al hilo principal
    cfg.onLog = [this](const std::string& msg) { encolarLog(msg); };
    cfg.onProgreso = [this](float p, const std::string& etapa) { encolarProgreso(p, etapa); };
    cfg.onFinalizado = [this](bool exito, const std::string& msg) { encolarFinalizado(exito, msg); };

    exporter_ = std::make_unique<GameExporter>(cfg);
    // La exportacion corre en el pool de hilos del motor: el trabajo pesado
    // (generar el proyecto, compilar, empaquetar) no bloquea el hilo del
    // editor, que se entera por los callbacks.
    if (!motorHilos_) motorHilos_ = std::make_unique<MotorHilos>(1);
    exporter_->setMotorHilos(motorHilos_.get());
    exporter_->iniciar();
}

// Thread-safe enqueue desde hilo de exportacion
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

// Procesar colas en hilo UI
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
    ImDrawList* draw_list = ImGui::GetWindowDrawList();
    ImVec2 center = ImGui::GetCursorScreenPos();
    center.x += radius;
    center.y += radius;

    float t = ImGui::GetTime() * 8.0f;
    float a_min = 3.14159f * 2.0f * fmodf(t, 1.0f);
    float a_max = a_min + 3.14159f * 2.0f * 0.75f;

    draw_list->PathArcTo(center, radius - thickness, a_min, a_max);
    draw_list->PathStroke(ImGui::GetColorU32(ImGuiCol_ButtonHovered), 0, thickness);
    ImGui::Dummy(ImVec2(radius * 2, radius * 2));
}
