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
#include "GestorToolchains.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <string>
#include <vector>

#include "../FileManager/Procesos/Proceso.h"

namespace fs = std::filesystem;

namespace {

std::string leerLogFinal(const fs::path& p) {
    std::ifstream f(p);
    if (!f.is_open()) return {};
    std::string todo((std::istreambuf_iterator<char>(f)),
                     std::istreambuf_iterator<char>());
    if (todo.size() > 1200) {
        todo = todo.substr(todo.size() - 1200);
    }
    return todo;
}

std::string detectarJdkGestionado(const fs::path& tcRoot) {
    std::error_code ec;
    const fs::path jdkDir = tcRoot / "jdk";
    if (!fs::is_directory(jdkDir, ec)) return {};
#if defined(_WIN32)
    const char* exe = "javac.exe";
#else
    const char* exe = "javac";
#endif
    if (fs::is_regular_file(jdkDir / "bin" / exe, ec)) return jdkDir.string();
    for (const auto& entry : fs::directory_iterator(jdkDir, ec)) {
        if (entry.is_directory(ec) &&
            fs::is_regular_file(entry.path() / "bin" / exe, ec)) {
            return entry.path().string();
        }
    }
    return {};
}

}  // namespace

std::string GestorToolchains::urlAndroidCmdlineTools() {
#if defined(_WIN32)
    return "https://dl.google.com/android/repository/commandlinetools-win-11076708_latest.zip";
#else
    return "https://dl.google.com/android/repository/commandlinetools-linux-11076708_latest.zip";
#endif
}

std::string GestorToolchains::urlGradlePortable() {
    return "https://services.gradle.org/distributions/gradle-8.7-bin.zip";
}

std::string GestorToolchains::urlJdk17Portable() {
#if defined(_WIN32)
    return "https://api.adoptium.net/v3/binary/latest/17/ga/windows/x64/jdk/hotspot/normal/eclipse";
#else
    return "https://api.adoptium.net/v3/binary/latest/17/ga/linux/x64/jdk/hotspot/normal/eclipse";
#endif
}

std::string GestorToolchains::urlKotlinPortable() {
    return "https://github.com/JetBrains/kotlin/releases/download/v2.0.21/kotlin-compiler-2.0.21.zip";
}

std::string GestorToolchains::urlScrcpyPortable() {
#if defined(_WIN32)
    return "https://github.com/Genymobile/scrcpy/releases/download/v5.0.1/scrcpy-win64-v5.0.1.zip";
#else
    return "https://github.com/Genymobile/scrcpy/releases/download/v5.0.1/scrcpy-linux-x86_64-v5.0.1.tar.gz";
#endif
}

bool GestorToolchains::descargarArchivo(IdToolchain id,
                                        const std::string& url,
                                        const std::string& destino,
                                        const std::string& logPath,
                                        std::string& errorOut) {
    if (cancelado(id)) {
        errorOut = "Operacion cancelada por el usuario.";
        return false;
    }
    std::error_code ec;
    fs::create_directories(fs::path(destino).parent_path(), ec);
    registrarLogArchivo(id, logPath, "[DESCARGA] URL: " + url);
    registrarLogArchivo(id, logPath, "[DESCARGA] Destino: " + destino);
#if defined(_WIN32)
    const std::string curlExe = "curl.exe";
#else
    const std::string curlExe = "curl";
#endif
    const int rc = Proceso::ejecutar(
        {curlExe, "-fSL", "--retry", "2", "-o", destino, url},
        logPath, {}, {}, false);
    if (rc != 0 || !fs::is_regular_file(destino, ec)) {
        fs::remove(destino, ec);
        registrarLogArchivo(id, logPath,
                            "[DESCARGA] Fallo con exit code " + std::to_string(rc));
        errorOut = "Fallo la descarga desde " + url + " (exit " + std::to_string(rc) +
                   "). Revisa el log: " + logPath + "\n" + leerLogFinal(logPath);
        return false;
    }
    registrarLogArchivo(
        id, logPath,
        "[DESCARGA] OK (" + std::to_string(fs::file_size(destino, ec)) + " bytes)");
    return true;
}

bool GestorToolchains::extraerArchivo(IdToolchain id,
                                      const std::string& archivo,
                                      const std::string& dirDestino,
                                      const std::string& logPath,
                                      std::string& errorOut) {
    if (cancelado(id)) {
        errorOut = "Operacion cancelada por el usuario.";
        return false;
    }
    std::error_code ec;
    fs::create_directories(dirDestino, ec);
    registrarLog(id, "Extrayendo en: " + dirDestino);
    const std::string ext = fs::path(archivo).extension().string();
#if defined(_WIN32)
    const int rc = Proceso::ejecutar(
        {"tar.exe", "-xf", archivo, "-C", dirDestino}, logPath, {}, {}, false);
#else
    int rc = 0;
    if (ext == ".zip") {
        rc = Proceso::ejecutar({"unzip", "-qo", archivo, "-d", dirDestino},
                               logPath, {}, {}, false);
        if (rc != 0) {
            rc = Proceso::ejecutar({"tar", "-xf", archivo, "-C", dirDestino},
                                   logPath, {}, {}, false);
        }
    } else {
        rc = Proceso::ejecutar({"tar", "-xf", archivo, "-C", dirDestino},
                               logPath, {}, {}, false);
    }
#endif
    if (rc != 0) {
        errorOut = "Fallo al extraer " + archivo + "\n" + leerLogFinal(logPath);
        return false;
    }
    return true;
}

bool GestorToolchains::ejecutarSdkManager(IdToolchain id,
                                          const std::vector<std::string>& paquetes,
                                          const std::string& logPath,
                                          std::string& errorOut) {
    if (cancelado(id)) {
        errorOut = "Operacion cancelada por el usuario.";
        return false;
    }
    const std::string sdkMgr = rutaSdkManager();
    if (sdkMgr.empty()) {
        errorOut = "sdkmanager no encontrado en Toolchains/android.";
        return false;
    }
    const std::string sdkRoot = (fs::path(raizToolchains_) / "android").string();
    std::vector<std::pair<std::string, std::string>> env = {
        {"ANDROID_HOME", sdkRoot},
        {"ANDROID_SDK_ROOT", sdkRoot},
    };
    const std::string jdk = detectarJdkGestionado(raizToolchains_);
    if (!jdk.empty()) env.push_back({"JAVA_HOME", jdk});

    // Aceptar licencias automaticamente de forma no interactiva antes de instalar.
    registrarLog(id, "Aceptando licencias oficiales de Android SDK...");
    const fs::path resp =
        fs::path(raizToolchains_) / ".tmp" / claveDeToolchain(id) / "yes_licenses.txt";
    {
        std::error_code ec;
        fs::create_directories(resp.parent_path(), ec);
        std::ofstream f(resp);
        for (int i = 0; i < 64; ++i) f << "y\n";
    }
#if defined(_WIN32)
    Proceso::ejecutar({"cmd.exe", "/c",
                       "type \"" + resp.string() + "\" | \"" + sdkMgr +
                           "\" --sdk_root=\"" + sdkRoot + "\" --licenses"},
                      logPath, {}, env, false);
#else
    Proceso::ejecutar({"/bin/sh", "-c",
                       "yes | \"" + sdkMgr + "\" --sdk_root=\"" + sdkRoot + "\" --licenses"},
                      logPath, {}, env, false);
#endif

    std::vector<std::string> argv = {sdkMgr, "--sdk_root=" + sdkRoot};
    for (const auto& p : paquetes) argv.push_back(p);
    registrarLog(id, "Ejecutando sdkmanager...");
    const int rc = Proceso::ejecutar(argv, logPath, {}, env, false);
    if (rc != 0) {
        errorOut = "sdkmanager fallo:\n" + leerLogFinal(logPath);
        return false;
    }
    return true;
}

bool GestorToolchains::instalarJdk17(IdToolchain origen, std::string& errorOut) {
    std::unique_lock<std::mutex> lockJdk(mutexJdk_, std::try_to_lock);
    if (!lockJdk.owns_lock()) {
        actualizarProgreso(origen, 0.08f, "Esperando a otra instalacion de JDK 17...");
        lockJdk.lock();
    }
    if (cancelado(origen)) {
        errorOut = "Operacion cancelada por el usuario.";
        return false;
    }
    // Si se llamo como prerequisito de Android y otro hilo ya instalo JDK, reusarlo.
    if (origen != IdToolchain::ScriptingJava &&
        escanear(IdToolchain::ScriptingJava).estado == EstadoToolchain::Listo) {
        registrarLog(origen, "JDK 17 ya disponible.");
        return true;
    }

    std::error_code ec;
    const fs::path tmpDir = fs::path(raizToolchains_) / ".tmp" / claveDeToolchain(origen);
    const fs::path dest = fs::path(raizToolchains_) / "jdk";
    const fs::path logPath = fs::path(rutaLogDe(origen));
    fs::create_directories(tmpDir, ec);
    fs::create_directories(logPath.parent_path(), ec);

    actualizarProgreso(origen, 0.15f, "Descargando JDK 17 portable (Temurin)...");
#if defined(_WIN32)
    const fs::path archivo = tmpDir / "jdk17.zip";
#else
    const fs::path archivo = tmpDir / "jdk17.tar.gz";
#endif
    if (!descargarArchivo(origen, urlJdk17Portable(), archivo.string(),
                          logPath.string(), errorOut)) {
        return false;
    }
    actualizarProgreso(origen, 0.65f, "Extrayendo JDK 17...");
    fs::remove_all(dest, ec);
    if (!extraerArchivo(origen, archivo.string(), dest.string(),
                        logPath.string(), errorOut)) {
        return false;
    }
    fs::remove(archivo, ec);
    if (origen == IdToolchain::ScriptingJava) {
        actualizarProgreso(origen, 1.0f, "JDK 17 instalado.");
    }
    registrarLog(origen, "JDK 17 listo en: " + dest.string());
    return true;
}

bool GestorToolchains::instalarAndroidExport(IdToolchain origen, bool actualizar,
                                             std::string& errorOut) {
    std::error_code ec;
    const fs::path tcRoot(raizToolchains_);
    const fs::path tmpDir = tcRoot / ".tmp" / claveDeToolchain(origen);
    const fs::path androidRoot = tcRoot / "android";
    const fs::path logPath = fs::path(rutaLogDe(origen));
    fs::create_directories(tmpDir, ec);
    fs::create_directories(androidRoot, ec);
    fs::create_directories(logPath.parent_path(), ec);

    // 1) Asegurar JDK 17 (usa mutexJdk_ antes de tomar mutexAndroidSdk_)
    if (escanear(IdToolchain::ScriptingJava).estado != EstadoToolchain::Listo) {
        actualizarProgreso(origen, 0.08f, "Instalando JDK 17 requerido por Android SDK...");
        if (!instalarJdk17(origen, errorOut)) return false;
    }

    // 2) y 3) Operaciones sobre Toolchains/android serializadas con mutexAndroidSdk_
    {
        std::unique_lock<std::mutex> lockSdk(mutexAndroidSdk_, std::try_to_lock);
        if (!lockSdk.owns_lock()) {
            actualizarProgreso(origen, 0.18f,
                               "Esperando a que finalice otra operacion en Android SDK...");
            lockSdk.lock();
        }
        if (cancelado(origen)) {
            errorOut = "Operacion cancelada por el usuario.";
            return false;
        }

        // 2) Android Command-Line Tools
        if (rutaSdkManager().empty() || actualizar) {
            actualizarProgreso(origen, 0.22f, "Descargando Android Command-Line Tools...");
            const fs::path zip = tmpDir / "cmdline-tools.zip";
            if (!descargarArchivo(origen, urlAndroidCmdlineTools(), zip.string(),
                                  logPath.string(), errorOut)) {
                return false;
            }
            const fs::path extractDir = tmpDir / "cmdline_extract";
            fs::remove_all(extractDir, ec);
            if (!extraerArchivo(origen, zip.string(), extractDir.string(),
                                logPath.string(), errorOut)) {
                return false;
            }
            const fs::path latestDir = androidRoot / "cmdline-tools" / "latest";
            fs::remove_all(latestDir, ec);
            fs::create_directories(latestDir.parent_path(), ec);
            if (fs::is_directory(extractDir / "cmdline-tools", ec)) {
                fs::rename(extractDir / "cmdline-tools", latestDir, ec);
            } else {
                fs::rename(extractDir, latestDir, ec);
            }
            fs::remove(zip, ec);
            fs::remove_all(extractDir, ec);
        }

        // 3) Paquetes SDK + NDK + CMake + platform-tools
        actualizarProgreso(origen, 0.45f,
                           actualizar ? "Actualizando Android SDK/NDK..."
                                      : "Instalando Android SDK 34, NDK 26 y CMake...");
        const std::vector<std::string> paquetes =
            actualizar
                ? std::vector<std::string>{"--update"}
                : std::vector<std::string>{
                      "platform-tools",
                      "platforms;android-34",
                      "build-tools;34.0.0",
                      "ndk;26.3.11579264",
                      "cmake;3.22.1",
                  };
        if (!ejecutarSdkManager(origen, paquetes, logPath.string(), errorOut)) {
            return false;
        }
    }

    // 4) Gradle 8.7 portable (carpeta independiente Toolchains/gradle)
    const fs::path gradleDir = tcRoot / "gradle";
    if (!fs::is_directory(gradleDir, ec) || actualizar) {
        actualizarProgreso(origen, 0.82f, "Descargando Gradle 8.7 portable...");
        const fs::path zip = tmpDir / "gradle-8.7.zip";
        if (!descargarArchivo(origen, urlGradlePortable(), zip.string(),
                              logPath.string(), errorOut)) {
            return false;
        }
        fs::remove_all(gradleDir, ec);
        if (!extraerArchivo(origen, zip.string(), gradleDir.string(),
                            logPath.string(), errorOut)) {
            return false;
        }
        fs::remove(zip, ec);
    }

    if (origen == IdToolchain::AndroidExport) {
        actualizarProgreso(origen, 1.0f, "Toolchain Android listo.");
    }
    registrarLog(origen, "Android SDK/NDK/Gradle listos en: " + androidRoot.string());
    return true;
}

bool GestorToolchains::instalarKotlin(std::string& errorOut) {
    const IdToolchain id = IdToolchain::ScriptingKotlin;
    std::error_code ec;
    const fs::path tcRoot(raizToolchains_);
    const fs::path tmpDir = tcRoot / ".tmp" / claveDeToolchain(id);
    const fs::path dest = tcRoot / "kotlin";
    const fs::path logPath = fs::path(rutaLogDe(id));
    fs::create_directories(tmpDir, ec);
    fs::create_directories(logPath.parent_path(), ec);

    actualizarProgreso(id, 0.20f, "Descargando Kotlin Compiler portable...");
    const fs::path zip = tmpDir / "kotlin-compiler.zip";
    if (!descargarArchivo(id, urlKotlinPortable(), zip.string(),
                          logPath.string(), errorOut)) {
        return false;
    }
    actualizarProgreso(id, 0.70f, "Extrayendo Kotlin Compiler...");
    fs::remove_all(dest, ec);
    if (!extraerArchivo(id, zip.string(), dest.string(),
                        logPath.string(), errorOut)) {
        return false;
    }
    fs::remove(zip, ec);
    actualizarProgreso(id, 1.0f, "Kotlin instalado.");
    registrarLog(id, "Kotlin listo en: " + dest.string());
    return true;
}

bool GestorToolchains::instalarRust(bool actualizar, std::string& errorOut) {
    const IdToolchain id = IdToolchain::ScriptingRust;
    std::error_code ec;
    const fs::path tcRoot(raizToolchains_);
    const fs::path tmpDir = tcRoot / ".tmp" / claveDeToolchain(id);
    const fs::path logPath = fs::path(rutaLogDe(id));
    fs::create_directories(tmpDir, ec);
    fs::create_directories(logPath.parent_path(), ec);

    if (actualizar) {
        actualizarProgreso(id, 0.40f, "Actualizando Rust con rustup...");
#if defined(_WIN32)
        const int rc = Proceso::ejecutar({"rustup.exe", "update"}, logPath.string(), {}, {}, true);
#else
        const int rc = Proceso::ejecutar({"rustup", "update"}, logPath.string(), {}, {}, true);
#endif
        if (rc == 0) {
            actualizarProgreso(id, 1.0f, "Rust actualizado.");
            return true;
        }
    }

    actualizarProgreso(id, 0.25f, "Descargando instalador oficial rustup...");
#if defined(_WIN32)
    const fs::path inst = tmpDir / "rustup-init.exe";
    if (!descargarArchivo(id, "https://win.rustup.rs/x86_64", inst.string(),
                          logPath.string(), errorOut)) {
        return false;
    }
    actualizarProgreso(id, 0.60f, "Instalando toolchain Rust estable...");
    const int rc = Proceso::ejecutar({inst.string(), "-y", "--default-toolchain", "stable"},
                                     logPath.string(), {}, {}, false);
#else
    const fs::path inst = tmpDir / "rustup-init.sh";
    if (!descargarArchivo(id, "https://sh.rustup.rs", inst.string(),
                          logPath.string(), errorOut)) {
        return false;
    }
    actualizarProgreso(id, 0.60f, "Instalando toolchain Rust estable...");
    const int rc = Proceso::ejecutar({"/bin/sh", inst.string(), "-y", "--default-toolchain", "stable"},
                                     logPath.string(), {}, {}, false);
#endif
    if (rc != 0) {
        errorOut = "Fallo la instalacion de Rust:\n" + leerLogFinal(logPath);
        return false;
    }
    actualizarProgreso(id, 1.0f, "Rust instalado.");
    return true;
}

bool GestorToolchains::instalarAndroidEmulator(bool actualizar, std::string& errorOut) {
    const IdToolchain id = IdToolchain::AndroidEmulator;
    std::error_code ec;
    const fs::path tcRoot(raizToolchains_);
    const fs::path logPath = fs::path(rutaLogDe(id));
    fs::create_directories(logPath.parent_path(), ec);

    if (rutaSdkManager().empty()) {
        actualizarProgreso(id, 0.10f, "Instalando base de Android SDK requerida...");
        if (!instalarAndroidExport(id, false, errorOut)) return false;
    }

    std::unique_lock<std::mutex> lockSdk(mutexAndroidSdk_, std::try_to_lock);
    if (!lockSdk.owns_lock()) {
        actualizarProgreso(id, 0.25f,
                           "Esperando a que finalice otra operacion en Android SDK...");
        lockSdk.lock();
    }
    if (cancelado(id)) {
        errorOut = "Operacion cancelada por el usuario.";
        return false;
    }

    actualizarProgreso(id, 0.35f,
                       actualizar ? "Actualizando Android Emulator e imagen API 34..."
                                  : "Descargando Android Emulator e imagen API 34 (x86_64)...");
    if (!ejecutarSdkManager(id,
                            {"platform-tools", "emulator",
                             "system-images;android-34;google_apis;x86_64"},
                            logPath.string(), errorOut)) {
        return false;
    }

    // Crear AVD por defecto FunshiPhone_API34 si no existe.
    const std::string avdMgr = rutaAvdManager();
    const std::string avdHome = rutaAvdHome();
    fs::create_directories(avdHome, ec);
    const fs::path avdIni = fs::path(avdHome) / (std::string(kNombreAvdPorDefecto) + ".ini");
    if (!avdMgr.empty() && !fs::exists(avdIni, ec)) {
        actualizarProgreso(id, 0.85f, "Creando telefono virtual FunshiPhone_API34...");
        const std::string sdkRoot = (tcRoot / "android").string();
        std::vector<std::pair<std::string, std::string>> env = {
            {"ANDROID_HOME", sdkRoot},
            {"ANDROID_SDK_ROOT", sdkRoot},
            {"ANDROID_AVD_HOME", avdHome},
        };
        const std::string jdk = detectarJdkGestionado(tcRoot);
        if (!jdk.empty()) env.push_back({"JAVA_HOME", jdk});
#if defined(_WIN32)
        Proceso::ejecutar(
            {"cmd.exe", "/c",
             "echo no | \"" + avdMgr + "\" create avd --force -n " +
                 std::string(kNombreAvdPorDefecto) +
                 " -k \"system-images;android-34;google_apis;x86_64\" -d pixel_7"},
            logPath.string(), {}, env, false);
#else
        Proceso::ejecutar(
            {"/bin/sh", "-c",
             "echo no | \"" + avdMgr + "\" create avd --force -n " +
                 std::string(kNombreAvdPorDefecto) +
                 " -k \"system-images;android-34;google_apis;x86_64\" -d pixel_7"},
            logPath.string(), {}, env, false);
#endif
    }

    actualizarProgreso(id, 1.0f, "Android Emulator y AVD listos.");
    registrarLog(id, "Emulador Android listo (AVD: " + std::string(kNombreAvdPorDefecto) + ").");
    return true;
}

bool GestorToolchains::instalarScrcpy(std::string& errorOut) {
    const IdToolchain id = IdToolchain::Scrcpy;
    std::error_code ec;
    const fs::path tcRoot(raizToolchains_);
    const fs::path tmpDir = tcRoot / ".tmp" / claveDeToolchain(id);
    const fs::path dest = tcRoot / "scrcpy";
    const fs::path logPath = fs::path(rutaLogDe(id));
    fs::create_directories(tmpDir, ec);
    fs::create_directories(logPath.parent_path(), ec);

    actualizarProgreso(id, 0.20f, "Descargando Genymobile/scrcpy (Apache-2.0)...");
#if defined(_WIN32)
    const fs::path archivo = tmpDir / "scrcpy.zip";
#else
    const fs::path archivo = tmpDir / "scrcpy.tar.gz";
#endif
    if (!descargarArchivo(id, urlScrcpyPortable(), archivo.string(),
                          logPath.string(), errorOut)) {
        return false;
    }
    actualizarProgreso(id, 0.70f, "Extrayendo scrcpy...");
    fs::remove_all(dest, ec);
    if (!extraerArchivo(id, archivo.string(), dest.string(),
                        logPath.string(), errorOut)) {
        return false;
    }
    fs::remove(archivo, ec);
    actualizarProgreso(id, 1.0f, "scrcpy instalado.");
    registrarLog(id, "scrcpy (Apache-2.0) listo en: " + dest.string());
    return true;
}

bool GestorToolchains::ejecutarReceta(IdToolchain id, bool actualizar,
                                      std::string& errorOut) {
    if (id == IdToolchain::EscritorioNativo) {
        errorOut = "El toolchain de escritorio (CMake + C++) se gestiona con el sistema operativo.";
        return false;
    }
    if (id == IdToolchain::Total) {
        errorOut = "Toolchain desconocido.";
        return false;
    }

    const std::string logPath = rutaLogDe(id);
    actualizarProgreso(id, 0.03f, "Verificando espacio libre en disco...");
    const ResultadoEspacioDisco espacio = verificarEspacioPara(id, actualizar);
    registrarLogArchivo(id, logPath, "[ESPACIO] " + espacio.mensaje);
    if (espacio.verificado && !espacio.suficiente) {
        errorOut = espacio.mensaje;
        return false;
    }

    switch (id) {
        case IdToolchain::AndroidExport:
            return instalarAndroidExport(id, actualizar, errorOut);
        case IdToolchain::ScriptingJava:
            return instalarJdk17(id, errorOut);
        case IdToolchain::ScriptingKotlin:
            return instalarKotlin(errorOut);
        case IdToolchain::ScriptingRust:
            return instalarRust(actualizar, errorOut);
        case IdToolchain::AndroidEmulator:
            return instalarAndroidEmulator(actualizar, errorOut);
        case IdToolchain::Scrcpy:
            return instalarScrcpy(errorOut);
        case IdToolchain::EscritorioNativo:
        case IdToolchain::Total:
            break;
    }
    errorOut = "Toolchain desconocido.";
    return false;
}
