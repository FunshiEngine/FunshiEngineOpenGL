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
#ifndef EXPORTADOR_ANDROID_H
#define EXPORTADOR_ANDROID_H

#include <functional>
#include <string>
#include <vector>

#include "IconoYFirmaExportacion.h"

struct ConfigAndroidExportacion {
    std::string packageName = "com.funshi.juego";
    int versionCode = 1;
    std::string versionName = "1.0.0";
    int minSdk = 24;
    int targetSdk = 34;
    std::vector<std::string> abis = {"arm64-v8a"};
    std::string orientacion = "landscape";  // "landscape" | "portrait" | "sensor"
    bool modoDebug = true;                  // true = assembleDebug (firmado para pruebas), false = release
    bool generarAab = false;                // false = APK, true = AAB
    bool desplegarEnDispositivo = false;    // instala y abre el APK via adb al terminar
    std::string serialDispositivo;          // vacio = primer dispositivo adb conectado
    bool soloGenerarProyectoGradle = false; // util para CI/tests sin SDK Android
    ConfigIconoExportacion icono;           // icono PNG del launcher Android (opcional)
    ConfigFirmaExportacion firma;           // keystore release para APK/AAB firmado (opcional)
};

struct EntornoAndroid {
    std::string sdkRoot;
    std::string ndkRoot;
    std::string gradle;

    bool tieneSdk() const noexcept { return !sdkRoot.empty(); }
    bool tieneNdk() const noexcept { return !ndkRoot.empty(); }
    bool tieneGradle() const noexcept { return !gradle.empty(); }
    bool listoParaCompilarApk() const noexcept {
        return tieneSdk() && tieneNdk() && tieneGradle();
    }
};

namespace ExportadorAndroid {

EntornoAndroid detectarEntorno();

// Valida que un packageName cumpla el formato Java/Android (al menos dos
// segmentos separados por punto, identificadores validos).
bool validarPackageName(const std::string& pkg);

// Localiza el archivo .apk generado dentro de un proyecto Gradle Android.
std::string buscarApkGenerado(const std::string& directorioSalida,
                              bool preferirDebug = true);

// Genera la estructura completa de proyecto Android Gradle + CMake NDK +
// GameActivity + MainActivity.kt (con puente Android WebView) + assets + scripts.
bool generarProyectoGradle(
    const std::string& nombreProyecto,
    const std::string& nombreApp,
    const std::string& directorioSalida,
    const std::string& raizEngine,
    const ConfigAndroidExportacion& cfg,
    const std::function<void(const std::string&)>& logFn,
    std::string& errorOut);

// Exporta a Android: genera el proyecto Gradle y, si el entorno Android
// (SDK + NDK + Gradle) esta disponible y no se pidio solo proyecto, compila
// el APK o AAB de release.
bool exportar(
    const std::string& nombreProyecto,
    const std::string& nombreApp,
    const std::string& directorioSalida,
    const std::string& raizEngine,
    const ConfigAndroidExportacion& cfg,
    const std::string& rutaLog,
    const std::function<void(const std::string&)>& logFn,
    const std::function<void(float, const std::string&)>& progresoFn,
    std::string& errorOut);

}  // namespace ExportadorAndroid

#endif  // EXPORTADOR_ANDROID_H
