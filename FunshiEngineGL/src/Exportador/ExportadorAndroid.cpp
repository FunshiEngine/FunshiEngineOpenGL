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
#include "ExportadorAndroid.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

#include "../Configuracion/EditorConfig.h"
#include "../Configuracion/ProjectPaths.h"
#include "../FileManager/Procesos/Proceso.h"
#include "../Toolchains/GestorToolchains.h"
#include "ConfigJuegoExportado.h"
#include "ExportarEscenas.h"

namespace fs = std::filesystem;

namespace ExportadorAndroid {

namespace {

std::string escaparRutaCMake(const std::string& ruta) {
    std::string out = ruta;
    std::replace(out.begin(), out.end(), '\\', '/');
    return out;
}

bool escribirArchivo(const fs::path& ruta, const std::string& contenido) {
    std::error_code ec;
    if (ruta.has_parent_path()) fs::create_directories(ruta.parent_path(), ec);
    std::ofstream f(ruta, std::ios::out | std::ios::binary | std::ios::trunc);
    if (!f.is_open()) return false;
    f << contenido;
    return f.good();
}

std::string rutaPaqueteJava(const std::string& pkg) {
    std::string res = pkg;
    std::replace(res.begin(), res.end(), '.', '/');
    return res;
}

std::string buscarNdkEnSdk(const fs::path& sdk) {
    std::error_code ec;
    const fs::path ndkDir = sdk / "ndk";
    if (!fs::is_directory(ndkDir, ec)) return {};
    std::vector<fs::path> versiones;
    for (const auto& entry : fs::directory_iterator(ndkDir, ec)) {
        if (entry.is_directory(ec)) versiones.push_back(entry.path());
    }
    if (versiones.empty()) return {};
    std::sort(versiones.begin(), versiones.end());
    return versiones.back().string();
}

std::string buscarGradleEnPath() {
    const char* pathEnv = std::getenv("PATH");
    if (!pathEnv) return {};
    const char sep =
#if defined(_WIN32)
        ';';
#else
        ':';
#endif
    std::stringstream ss(pathEnv);
    std::string seg;
    std::error_code ec;
    while (std::getline(ss, seg, sep)) {
        if (seg.empty()) continue;
#if defined(_WIN32)
        for (const char* nm : {"gradle.bat", "gradle.cmd", "gradle.exe"}) {
            const fs::path p = fs::path(seg) / nm;
            if (fs::is_regular_file(p, ec)) return p.string();
        }
#else
        const fs::path p = fs::path(seg) / "gradle";
        if (fs::is_regular_file(p, ec)) return p.string();
#endif
    }
    return {};
}

std::string buscarGradleEnDir(const fs::path& raiz) {
    std::error_code ec;
    if (!fs::is_directory(raiz, ec)) return {};
    auto probar = [&ec](const fs::path& binDir) -> std::string {
#if defined(_WIN32)
        for (const char* nm : {"gradle.bat", "gradle.cmd", "gradle.exe"}) {
            const fs::path p = binDir / nm;
            if (fs::is_regular_file(p, ec)) return p.string();
        }
#else
        const fs::path p = binDir / "gradle";
        if (fs::is_regular_file(p, ec)) return p.string();
#endif
        return {};
    };
    if (std::string directo = probar(raiz / "bin"); !directo.empty()) return directo;
    std::vector<fs::path> subdirs;
    for (const auto& entry : fs::directory_iterator(raiz, ec)) {
        if (entry.is_directory(ec)) subdirs.push_back(entry.path());
    }
    std::sort(subdirs.begin(), subdirs.end());
    for (auto it = subdirs.rbegin(); it != subdirs.rend(); ++it) {
        if (std::string hallado = probar(*it / "bin"); !hallado.empty()) return hallado;
    }
    return {};
}

std::string buscarJdkEnDir(const fs::path& raiz) {
    std::error_code ec;
    if (!fs::is_directory(raiz, ec)) return {};
#if defined(_WIN32)
    const char* exe = "javac.exe";
#else
    const char* exe = "javac";
#endif
    if (fs::is_regular_file(raiz / "bin" / exe, ec)) return raiz.string();
    for (const auto& entry : fs::directory_iterator(raiz, ec)) {
        if (entry.is_directory(ec) &&
            fs::is_regular_file(entry.path() / "bin" / exe, ec)) {
            return entry.path().string();
        }
    }
    return {};
}

// Gradle 8.7 soporta JDK 17 a 22 (falla con Java 23/24/25). Prioriza el JDK 17
// gestionado en Toolchains/jdk y, si no existe, busca JDK 17/21 en el sistema.
std::string buscarJdkCompatibleGradle() {
    const fs::path tcJdk = fs::path(ProjectPaths::directorioToolchains()) / "jdk";
    if (std::string g = buscarJdkEnDir(tcJdk); !g.empty()) return g;
#if !defined(_WIN32)
    const std::vector<const char*> candidatos = {
        "/usr/lib/jvm/java-17-openjdk-amd64",
        "/usr/lib/jvm/java-17-openjdk",
        "/usr/lib/jvm/openjdk-17",
        "/usr/lib/jvm/java-21-openjdk-amd64",
        "/usr/lib/jvm/java-21-openjdk",
        "/usr/lib/jvm/openjdk-21",
        "/usr/lib/jvm/temurin-17-jdk-amd64",
        "/usr/lib/jvm/temurin-21-jdk-amd64",
    };
    for (const char* c : candidatos) {
        if (std::string hallado = buscarJdkEnDir(c); !hallado.empty()) {
            return hallado;
        }
    }
#endif
    return {};
}

std::string orientacionManifest(const std::string& orientacion) {
    if (orientacion == "portrait") return "portrait";
    if (orientacion == "sensor") return "fullSensor";
    return "sensorLandscape";
}

}  // namespace

EntornoAndroid detectarEntorno() {
    EntornoAndroid env;
    std::error_code ec;

    // 1) Priorizar toolchains gestionados por el motor (<FunshiEngine-DATA>/Toolchains/).
    const fs::path tcRoot = fs::path(ProjectPaths::directorioToolchains());
    const fs::path tcAndroid = tcRoot / "android";
    if (fs::is_directory(tcAndroid, ec) &&
        (fs::is_directory(tcAndroid / "platforms", ec) ||
         fs::is_directory(tcAndroid / "cmdline-tools", ec))) {
        env.sdkRoot = tcAndroid.string();
    }

    if (env.sdkRoot.empty()) {
        for (const char* var : {"ANDROID_SDK_ROOT", "ANDROID_HOME"}) {
            if (const char* v = std::getenv(var)) {
                if (*v && fs::is_directory(v, ec)) {
                    env.sdkRoot = v;
                    break;
                }
            }
        }
    }
    if (env.sdkRoot.empty()) {
#if defined(_WIN32)
        if (const char* local = std::getenv("LOCALAPPDATA")) {
            const fs::path cand = fs::path(local) / "Android" / "Sdk";
            if (fs::is_directory(cand, ec)) env.sdkRoot = cand.string();
        }
#else
        if (const char* home = std::getenv("HOME")) {
            const fs::path cand = fs::path(home) / "Android" / "Sdk";
            if (fs::is_directory(cand, ec)) env.sdkRoot = cand.string();
        }
#endif
    }

    if (!env.sdkRoot.empty()) {
        env.ndkRoot = buscarNdkEnSdk(env.sdkRoot);
    }
    if (env.ndkRoot.empty()) {
        if (const char* ndk = std::getenv("ANDROID_NDK_HOME")) {
            if (*ndk && fs::is_directory(ndk, ec)) env.ndkRoot = ndk;
        }
    }
    if (env.ndkRoot.empty()) {
        if (const char* ndk = std::getenv("ANDROID_NDK_ROOT")) {
            if (*ndk && fs::is_directory(ndk, ec)) env.ndkRoot = ndk;
        }
    }

    env.gradle = buscarGradleEnDir(tcRoot / "gradle");
    if (env.gradle.empty()) {
        env.gradle = buscarGradleEnPath();
    }
    return env;
}

bool validarPackageName(const std::string& pkg) {
    if (pkg.size() < 3) return false;
    int segmentos = 0;
    std::size_t inicio = 0;
    while (inicio <= pkg.size()) {
        const std::size_t punto = pkg.find('.', inicio);
        const std::string seg =
            (punto == std::string::npos) ? pkg.substr(inicio)
                                         : pkg.substr(inicio, punto - inicio);
        if (seg.empty()) return false;
        if (!std::isalpha(static_cast<unsigned char>(seg[0])) && seg[0] != '_')
            return false;
        for (char c : seg) {
            if (!std::isalnum(static_cast<unsigned char>(c)) && c != '_')
                return false;
        }
        ++segmentos;
        if (punto == std::string::npos) break;
        inicio = punto + 1;
    }
    return segmentos >= 2;
}

std::string buscarApkGenerado(const std::string& directorioSalida,
                              bool preferirDebug) {
    std::error_code ec;
    const fs::path apkBase = fs::path(directorioSalida) / "app" / "build" / "outputs" / "apk";
    const std::vector<fs::path> candidatos =
        preferirDebug
            ? std::vector<fs::path>{
                  apkBase / "debug" / "app-debug.apk",
                  apkBase / "release" / "app-release.apk",
                  apkBase / "release" / "app-release-unsigned.apk",
              }
            : std::vector<fs::path>{
                  apkBase / "release" / "app-release.apk",
                  apkBase / "debug" / "app-debug.apk",
                  apkBase / "release" / "app-release-unsigned.apk",
              };
    for (const auto& c : candidatos) {
        if (fs::is_regular_file(c, ec)) return c.string();
    }
    if (fs::is_directory(apkBase, ec)) {
        for (const auto& entry : fs::recursive_directory_iterator(apkBase, ec)) {
            if (!ec && entry.is_regular_file(ec) && entry.path().extension() == ".apk") {
                return entry.path().string();
            }
        }
    }
    return {};
}

bool generarProyectoGradle(
    const std::string& nombreProyecto,
    const std::string& nombreApp,
    const std::string& directorioSalida,
    const std::string& raizEngine,
    const ConfigAndroidExportacion& cfg,
    const std::function<void(const std::string&)>& logFn,
    std::string& errorOut) {
    auto log = [&logFn](const std::string& m) {
        if (logFn) logFn(m);
    };

    if (!validarPackageName(cfg.packageName)) {
        errorOut = "Package name Android invalido: '" + cfg.packageName + "'";
        return false;
    }
    if (directorioSalida.empty()) {
        errorOut = "Directorio de salida vacio para exportacion Android.";
        return false;
    }

    const fs::path raiz(directorioSalida);
    const fs::path appDir = raiz / "app";
    const fs::path mainDir = appDir / "src" / "main";
    const fs::path javaPkgDir = mainDir / "java" / rutaPaqueteJava(cfg.packageName);
    const fs::path cppDir = mainDir / "cpp";
    const fs::path assetsDataDir = mainDir / "assets" / "Data";

    std::error_code ec;
    fs::create_directories(javaPkgDir, ec);
    fs::create_directories(cppDir, ec);
    fs::create_directories(assetsDataDir, ec);
    if (ec) {
        errorOut = "No se pudo crear estructura de proyecto Android: " + ec.message();
        return false;
    }

    const std::string appLabel = nombreApp.empty() ? nombreProyecto : nombreApp;
    const std::vector<std::string> abis =
        cfg.abis.empty() ? std::vector<std::string>{"arm64-v8a"} : cfg.abis;
    std::string abiFiltersStr;
    for (std::size_t i = 0; i < abis.size(); ++i) {
        if (i > 0) abiFiltersStr += ", ";
        abiFiltersStr += "\"" + abis[i] + "\"";
    }

    // 1. settings.gradle.kts
    escribirArchivo(
        raiz / "settings.gradle.kts",
        "pluginManagement {\n"
        "    repositories {\n"
        "        google()\n"
        "        mavenCentral()\n"
        "        gradlePluginPortal()\n"
        "    }\n"
        "}\n"
        "dependencyResolutionManagement {\n"
        "    repositoriesMode.set(RepositoriesMode.FAIL_ON_PROJECT_REPOS)\n"
        "    repositories {\n"
        "        google()\n"
        "        mavenCentral()\n"
        "    }\n"
        "}\n"
        "rootProject.name = \"" + appLabel + "\"\n"
        "include(\":app\")\n");

    // 2. build.gradle.kts (root)
    escribirArchivo(
        raiz / "build.gradle.kts",
        "plugins {\n"
        "    id(\"com.android.application\") version \"8.5.2\" apply false\n"
        "    id(\"org.jetbrains.kotlin.android\") version \"1.9.24\" apply false\n"
        "}\n");

    // 3. gradle.properties y local.properties
    escribirArchivo(
        raiz / "gradle.properties",
        "org.gradle.jvmargs=-Xmx2048m -Dfile.encoding=UTF-8\n"
        "org.gradle.parallel=true\n"
        "org.gradle.caching=true\n"
        "android.useAndroidX=true\n"
        "kotlin.code.style=official\n");
    const EntornoAndroid envLocal = detectarEntorno();
    if (envLocal.tieneSdk()) {
        escribirArchivo(
            raiz / "local.properties",
            "sdk.dir=" + escaparRutaCMake(envLocal.sdkRoot) + "\n");
    }
    const std::string ndkVersionNombre =
        envLocal.tieneNdk() ? fs::path(envLocal.ndkRoot).filename().string() : std::string();

    // 3b. Firma release Android (keystore.properties) e icono de launcher (mipmap).
    const bool tieneFirmaRelease =
        cfg.firma.habilitar && !cfg.firma.rutaKeystore.empty() &&
        !cfg.firma.aliasClave.empty();
    if (tieneFirmaRelease) {
        std::string errFirma;
        if (!IconoYFirmaExportacion::validarFirma(false, true, cfg.firma, errFirma)) {
            errorOut = errFirma;
            return false;
        }
        auto escaparProp = [](const std::string& s) {
            std::string out;
            out.reserve(s.size());
            for (char c : s) {
                if (c == '\\') out += "\\\\";
                else if (c == '\n') out += "\\n";
                else if (c == '\r') out += "\\r";
                else out.push_back(c);
            }
            return out;
        };
        std::ostringstream kp;
        kp << "storeFile=" << escaparRutaCMake(cfg.firma.rutaKeystore) << "\n"
           << "storePassword=" << escaparProp(cfg.firma.passwordKeystore) << "\n"
           << "keyAlias=" << escaparProp(cfg.firma.aliasClave) << "\n"
           << "keyPassword="
           << escaparProp(cfg.firma.passwordClave.empty() ? cfg.firma.passwordKeystore
                                                          : cfg.firma.passwordClave)
           << "\n";
        if (!escribirArchivo(raiz / "keystore.properties", kp.str())) {
            errorOut = "No se pudo escribir keystore.properties para firma Android.";
            return false;
        }
        if (logFn) logFn("Firma release Android configurada (keystore.properties)");
    }

    bool tieneIconoAndroid = false;
    if (!cfg.icono.rutaIcono.empty()) {
        std::string errIcono;
        if (!IconoYFirmaExportacion::validarIcono(cfg.icono, true, errIcono) ||
            !IconoYFirmaExportacion::instalarIconoAndroid(
                cfg.icono.rutaIcono, (mainDir / "res").string(), errIcono)) {
            errorOut = errIcono;
            return false;
        }
        tieneIconoAndroid = true;
        if (logFn) logFn("Icono Android instalado en res/mipmap-*/ic_launcher.png");
    }

    // 4. app/build.gradle.kts
    {
        std::ostringstream g;
        if (tieneFirmaRelease) {
            g << "import java.util.Properties\n"
              << "import java.io.FileInputStream\n\n"
              << "val keystoreProps = Properties().apply {\n"
              << "    val f = rootProject.file(\"keystore.properties\")\n"
              << "    if (f.exists()) load(FileInputStream(f))\n"
              << "}\n\n";
        }
        g << "plugins {\n"
          << "    id(\"com.android.application\")\n"
          << "    id(\"org.jetbrains.kotlin.android\")\n"
          << "}\n\n"
          << "android {\n"
          << "    namespace = \"" << cfg.packageName << "\"\n"
          << "    compileSdk = " << cfg.targetSdk << "\n";
        if (!ndkVersionNombre.empty()) {
            g << "    ndkVersion = \"" << ndkVersionNombre << "\"\n";
        }
        g << "\n"
          << "    defaultConfig {\n"
          << "        applicationId = \"" << cfg.packageName << "\"\n"
          << "        minSdk = " << cfg.minSdk << "\n"
          << "        targetSdk = " << cfg.targetSdk << "\n"
          << "        versionCode = " << cfg.versionCode << "\n"
          << "        versionName = \"" << cfg.versionName << "\"\n"
          << "        ndk {\n"
          << "            abiFilters += listOf(" << abiFiltersStr << ")\n"
          << "        }\n"
          << "        externalNativeBuild {\n"
          << "            cmake {\n"
          << "                arguments += listOf(\"-DFUNSHI_GLES3=ON\", \"-DBUILD_RUNTIME=ON\", \"-DANDROID_STL=c++_shared\")\n"
          << "            }\n"
          << "        }\n"
          << "    }\n\n";
        if (tieneFirmaRelease) {
            g << "    signingConfigs {\n"
              << "        create(\"release\") {\n"
              << "            storeFile = file(keystoreProps.getProperty(\"storeFile\"))\n"
              << "            storePassword = keystoreProps.getProperty(\"storePassword\")\n"
              << "            keyAlias = keystoreProps.getProperty(\"keyAlias\")\n"
              << "            keyPassword = keystoreProps.getProperty(\"keyPassword\")\n"
              << "        }\n"
              << "    }\n\n"
              << "    buildTypes {\n"
              << "        release {\n"
              << "            signingConfig = signingConfigs.getByName(\"release\")\n"
              << "        }\n"
              << "    }\n\n";
        } else {
            g << "    buildTypes {\n"
              << "        release {\n"
              << "            signingConfig = signingConfigs.getByName(\"debug\")\n"
              << "        }\n"
              << "    }\n\n";
        }
        g << "    buildFeatures {\n"
          << "        prefab = true\n"
          << "    }\n\n"
          << "    externalNativeBuild {\n"
          << "        cmake {\n"
          << "            path = file(\"src/main/cpp/CMakeLists.txt\")\n"
          << "            version = \"3.22.1\"\n"
          << "        }\n"
          << "    }\n\n"
          << "    compileOptions {\n"
          << "        sourceCompatibility = JavaVersion.VERSION_17\n"
          << "        targetCompatibility = JavaVersion.VERSION_17\n"
          << "    }\n"
          << "    kotlinOptions {\n"
          << "        jvmTarget = \"17\"\n"
          << "    }\n"
          << "}\n\n"
          << "dependencies {\n"
          << "    implementation(\"androidx.appcompat:appcompat:1.7.0\")\n"
          << "    implementation(\"androidx.games:games-activity:3.0.5\")\n"
          << "    implementation(\"androidx.core:core-ktx:1.13.1\")\n"
          << "}\n";
        escribirArchivo(appDir / "build.gradle.kts", g.str());
    }

    // 5. AndroidManifest.xml
    {
        std::ostringstream m;
        m << "<?xml version=\"1.0\" encoding=\"utf-8\"?>\n"
          << "<manifest xmlns:android=\"http://schemas.android.com/apk/res/android\">\n"
          << "    <uses-feature android:glEsVersion=\"0x00030000\" android:required=\"true\" />\n"
          << "    <uses-permission android:name=\"android.permission.INTERNET\" />\n"
          << "    <application\n"
          << "        android:label=\"" << appLabel << "\"\n";
        if (tieneIconoAndroid) {
            m << "        android:icon=\"@mipmap/ic_launcher\"\n"
              << "        android:roundIcon=\"@mipmap/ic_launcher_round\"\n";
        }
        m << "        android:theme=\"@style/Theme.AppCompat.NoActionBar\"\n"
          << "        android:hasCode=\"true\"\n"
          << "        android:hardwareAccelerated=\"true\">\n"
          << "        <activity\n"
          << "            android:name=\".MainActivity\"\n"
          << "            android:exported=\"true\"\n"
          << "            android:screenOrientation=\"" << orientacionManifest(cfg.orientacion) << "\"\n"
          << "            android:configChanges=\"orientation|screenSize|screenLayout|keyboardHidden\">\n"
          << "            <meta-data android:name=\"android.app.lib_name\" android:value=\"funshi_game\" />\n"
          << "            <intent-filter>\n"
          << "                <action android:name=\"android.intent.action.MAIN\" />\n"
          << "                <category android:name=\"android.intent.category.LAUNCHER\" />\n"
          << "            </intent-filter>\n"
          << "        </activity>\n"
          << "    </application>\n"
          << "</manifest>\n";
        escribirArchivo(mainDir / "AndroidManifest.xml", m.str());
    }

    // 6. MainActivity.kt (GameActivity + pantalla completa inmersiva + puente WebView)
    {
        std::ostringstream kt;
        kt << "package " << cfg.packageName << "\n\n"
           << "import android.os.Build\n"
           << "import android.os.Bundle\n"
           << "import android.view.WindowManager\n"
           << "import android.webkit.WebView\n"
           << "import android.webkit.WebViewClient\n"
           << "import androidx.core.view.WindowCompat\n"
           << "import androidx.core.view.WindowInsetsCompat\n"
           << "import androidx.core.view.WindowInsetsControllerCompat\n"
           << "import com.google.androidgamesdk.GameActivity\n\n"
           << "class MainActivity : GameActivity() {\n"
           << "    companion object {\n"
           << "        init {\n"
           << "            System.loadLibrary(\"funshi_game\")\n"
           << "        }\n"
           << "    }\n\n"
           << "    private var webViewOverlay: WebView? = null\n\n"
           << "    private fun activarPantallaCompletaInmersiva() {\n"
           << "        WindowCompat.setDecorFitsSystemWindows(window, false)\n"
           << "        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.P) {\n"
           << "            val lp = window.attributes\n"
           << "            lp.layoutInDisplayCutoutMode =\n"
           << "                WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES\n"
           << "            window.attributes = lp\n"
           << "        }\n"
           << "        val controller = WindowInsetsControllerCompat(window, window.decorView)\n"
           << "        controller.systemBarsBehavior =\n"
           << "            WindowInsetsControllerCompat.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE\n"
           << "        controller.hide(WindowInsetsCompat.Type.systemBars())\n"
           << "    }\n\n"
           << "    override fun onCreate(savedInstanceState: Bundle?) {\n"
           << "        super.onCreate(savedInstanceState)\n"
           << "        activarPantallaCompletaInmersiva()\n"
           << "    }\n\n"
           << "    override fun onWindowFocusChanged(hasFocus: Boolean) {\n"
           << "        super.onWindowFocusChanged(hasFocus)\n"
           << "        if (hasFocus) {\n"
           << "            activarPantallaCompletaInmersiva()\n"
           << "        }\n"
           << "    }\n\n"
           << "    fun cargarInterfazWeb(rutaHtml: String) {\n"
           << "        runOnUiThread {\n"
           << "            val wv = webViewOverlay ?: WebView(this).also {\n"
           << "                it.settings.javaScriptEnabled = true\n"
           << "                it.webViewClient = WebViewClient()\n"
           << "                webViewOverlay = it\n"
           << "            }\n"
           << "            wv.loadUrl(\"file://\" + rutaHtml)\n"
           << "        }\n"
           << "    }\n"
           << "}\n";
        escribirArchivo(javaPkgDir / "MainActivity.kt", kt.str());
    }

    // 7. app/src/main/cpp/CMakeLists.txt
    {
        const std::string engineNorm = escaparRutaCMake(raizEngine);
        std::ostringstream cm;
        cm << "cmake_minimum_required(VERSION 3.22.1)\n"
           << "project(FunshiAndroidGame LANGUAGES CXX)\n\n"
           << "set(CMAKE_CXX_STANDARD 17)\n"
           << "set(CMAKE_CXX_STANDARD_REQUIRED ON)\n"
           << "set(BUILD_RUNTIME ON CACHE BOOL \"\" FORCE)\n"
           << "set(FUNSHI_GLES3 ON CACHE BOOL \"\" FORCE)\n"
           << "set(FUNSHI_CEF OFF CACHE BOOL \"\" FORCE)\n"
           << "set(ENABLE_ASAN OFF CACHE BOOL \"\" FORCE)\n\n"
           << "find_package(game-activity REQUIRED CONFIG)\n"
           << "include(\"" << engineNorm << "/cmake/AndroidDependencies.cmake\")\n"
           << "add_subdirectory(\"" << engineNorm << "\" funshi_engine_build)\n\n"
           << "add_library(funshi_game SHARED\n"
           << "    \"" << engineNorm << "/src/Runtime/Android/MainAndroid.cpp\"\n"
           << "    \"" << engineNorm << "/src/Runtime/Android/GestorAssetsAndroid.cpp\"\n"
           << ")\n"
           << "target_link_libraries(funshi_game PRIVATE\n"
           << "    funshi_engine\n"
           << "    game-activity::game-activity_static\n"
           << "    ${FUNSHI_ANDROID_LIBS}\n"
           << ")\n"
           << "target_link_options(funshi_game PRIVATE\n"
           << "    -u Java_com_google_androidgamesdk_GameActivity_initializeNativeCode\n"
           << ")\n\n"
           << "# Compilar scripts C++ del proyecto como bibliotecas .so cargables via dlopen\n"
           << "file(GLOB FUNSHI_PROYECTO_SCRIPTS_CPP \"${CMAKE_CURRENT_SOURCE_DIR}/scripts/*.cpp\")\n"
           << "foreach(SCRIPT_SRC ${FUNSHI_PROYECTO_SCRIPTS_CPP})\n"
           << "    get_filename_component(SCRIPT_STEM \"${SCRIPT_SRC}\" NAME_WE)\n"
           << "    add_library(funshi_script_${SCRIPT_STEM} SHARED \"${SCRIPT_SRC}\")\n"
           << "    target_include_directories(funshi_script_${SCRIPT_STEM} PRIVATE \""
           << engineNorm << "/src\")\n"
           << "    target_compile_definitions(funshi_script_${SCRIPT_STEM} PRIVATE\n"
           << "        FUNSHI_NOMBRE_CLASE=${SCRIPT_STEM}\n"
           << "    )\n"
           << "endforeach()\n";
        escribirArchivo(cppDir / "CMakeLists.txt", cm.str());
    }

    // 8. Copiar escenas, InputActions.json, assets y scripts del proyecto.
    // Cada escena va a scenes/<id>/ con la lista en scenes/Escenas.json.
    int camaraEscenaInicial = -1;
    {
        ExportarEscenas::Resultado escenas;
        std::string errorEscenas;
        // Como antes, un proyecto sin escena guardada se exporta igual (el
        // juego arranca vacio); el motivo queda en el log.
        if (ExportarEscenas::copiar(nombreProyecto, (assetsDataDir / "scenes").string(),
                                    log, escenas, errorEscenas)) {
            camaraEscenaInicial = escenas.camaraInicial;
            log("Escenas exportadas: " + std::to_string(escenas.copiadas));
        } else {
            log("Escenas no exportadas: " + errorEscenas);
        }
    }

    const std::string inputActionsOrigen =
        EditorConfig::directorioMemory(nombreProyecto) + "/InputActions.json";
    if (fs::exists(inputActionsOrigen, ec)) {
        fs::create_directories(assetsDataDir / "Data", ec);
        fs::copy_file(inputActionsOrigen,
                      assetsDataDir / "Data" / "InputActions.json",
                      fs::copy_options::overwrite_existing, ec);
        log("InputActions.json incluido en assets/Data/Data/");
    }
    const std::string rendimientoOrigen =
        EditorConfig::directorioMemory(nombreProyecto) + "/Rendimiento.json";
    if (fs::exists(rendimientoOrigen, ec)) {
        fs::create_directories(assetsDataDir / "Data", ec);
        fs::copy_file(rendimientoOrigen,
                      assetsDataDir / "Data" / "Rendimiento.json",
                      fs::copy_options::overwrite_existing, ec);
        log("Rendimiento.json incluido en assets/Data/Data/");
    }

    const std::string srcProyecto = EditorConfig::directorioSrc(nombreProyecto);
    if (fs::exists(srcProyecto, ec)) {
        fs::recursive_directory_iterator it(
            srcProyecto, fs::directory_options::skip_permission_denied, ec);
        const fs::recursive_directory_iterator fin;
        for (; !ec && it != fin; it.increment(ec)) {
            const std::string nombre = it->path().filename().string();
            if (nombre == ".git" || nombre == ".svn" || nombre == ".DS_Store" ||
                nombre.rfind(".funshi-simulation-", 0) == 0) {
                if (it->is_directory(ec)) it.disable_recursion_pending();
                ec.clear();
                continue;
            }
            const fs::path rel = it->path().lexically_relative(srcProyecto);
            const fs::path dst = assetsDataDir / rel;
            if (it->is_directory(ec)) {
                fs::create_directories(dst, ec);
                ec.clear();
                continue;
            }
            if (it->is_regular_file(ec)) {
                bool copiar = true;
                if (fs::is_regular_file(dst, ec) && !ec) {
                    std::error_code ecStat;
                    if (fs::file_size(it->path(), ecStat) == fs::file_size(dst, ecStat) &&
                        fs::last_write_time(it->path(), ecStat) == fs::last_write_time(dst, ecStat) &&
                        !ecStat) {
                        copiar = false;
                    }
                }
                if (copiar) {
                    ec.clear();
                    fs::create_directories(dst.parent_path(), ec);
                    fs::copy_file(it->path(), dst, fs::copy_options::overwrite_existing, ec);
                    std::error_code ecT;
                    const auto tSrc = fs::last_write_time(it->path(), ecT);
                    if (!ecT) fs::last_write_time(dst, tSrc, ecT);
                }
            }
            ec.clear();
        }
    }

    // Scripts: .java y .kt van a app/src/main/java/ (compilados a DEX para ART);
    // .cpp y .rs van a app/src/main/cpp/scripts/.
    const std::string scriptsOrigen = EditorConfig::directorioScripts(nombreProyecto);
    if (fs::exists(scriptsOrigen, ec)) {
        for (const auto& entry : fs::recursive_directory_iterator(scriptsOrigen, ec)) {
            if (ec || !entry.is_regular_file(ec)) continue;
            const std::string ext = entry.path().extension().string();
            if (ext == ".java" || ext == ".kt") {
                fs::copy_file(entry.path(),
                              mainDir / "java" / entry.path().filename(),
                              fs::copy_options::overwrite_existing, ec);
            } else if (ext == ".cpp" || ext == ".h" || ext == ".rs") {
                fs::create_directories(cppDir / "scripts", ec);
                fs::copy_file(entry.path(),
                              cppDir / "scripts" / entry.path().filename(),
                              fs::copy_options::overwrite_existing, ec);
            }
        }
    }

    // Manifiesto JuegoExportado.json dentro de assets/Data/
    ConfigJuegoExportado::Datos datosExport;
    datosExport.proyecto = nombreProyecto;
    datosExport.modoJuego = true;
    datosExport.camaraActivaId = camaraEscenaInicial;
    ConfigJuegoExportado::escribir(
        ConfigJuegoExportado::rutaPorDefecto(assetsDataDir.string()),
        datosExport);

    // Manifiesto recursivo de assets para que GestorAssetsAndroid extraiga
    // todas las subcarpetas (Sonidos, Texturas, Musica, UI, etc.) en Android,
    // donde AAssetDir_getNextFileName no enumera subdirectorios.
    {
        std::vector<std::string> rutasAssets;
        for (const auto& entry : fs::recursive_directory_iterator(assetsDataDir, ec)) {
            if (ec || !entry.is_regular_file(ec)) continue;
            const fs::path rel = fs::relative(entry.path(), assetsDataDir, ec);
            if (ec || rel.empty()) continue;
            const std::string relStr = rel.generic_string();
            if (relStr == "funshi_manifest.txt" ||
                relStr == "funshi_build_id.txt" ||
                relStr == ".funshi_manifest.txt" ||
                relStr == ".funshi_version") {
                continue;
            }
            rutasAssets.push_back(relStr);
        }
        std::sort(rutasAssets.begin(), rutasAssets.end());
        // Sin punto inicial: AAPT2 de Android ignora dotfiles en assets/.
        std::ofstream manifiesto(assetsDataDir / "funshi_manifest.txt",
                                 std::ios::binary | std::ios::trunc);
        std::uint64_t huella = 1469598103934665603ULL;
        auto mezclar = [&huella](std::uint64_t v) {
            huella ^= v;
            huella *= 1099511628211ULL;
        };
        for (const std::string& r : rutasAssets) {
            manifiesto << r << '\n';
            for (unsigned char ch : r) mezclar(ch);
            std::error_code ecStat;
            const auto tam = fs::file_size(assetsDataDir / r, ecStat);
            mezclar(ecStat ? 0ULL : static_cast<std::uint64_t>(tam));
            const auto mtime = fs::last_write_time(assetsDataDir / r, ecStat);
            mezclar(ecStat ? 0ULL
                           : static_cast<std::uint64_t>(
                                 mtime.time_since_epoch().count()));
        }
        std::ofstream buildId(assetsDataDir / "funshi_build_id.txt",
                              std::ios::binary | std::ios::trunc);
        buildId << rutasAssets.size() << "_" << huella << '\n';
        log("Manifiesto de assets Android generado (" +
            std::to_string(rutasAssets.size()) + " archivos)");
    }

    log("Proyecto Android Gradle/NDK generado en: " + directorioSalida);
    return true;
}

bool exportar(
    const std::string& nombreProyecto,
    const std::string& nombreApp,
    const std::string& directorioSalida,
    const std::string& raizEngine,
    const ConfigAndroidExportacion& cfg,
    const std::string& rutaLog,
    const std::function<void(const std::string&)>& logFn,
    const std::function<void(float, const std::string&)>& progresoFn,
    std::string& errorOut) {
    auto prog = [&progresoFn](float p, const std::string& msg) {
        if (progresoFn) progresoFn(p, msg);
    };
    auto log = [&logFn](const std::string& m) {
        if (logFn) logFn(m);
    };

    prog(0.15f, "Generando proyecto Gradle/NDK Android");
    if (!generarProyectoGradle(nombreProyecto, nombreApp, directorioSalida,
                               raizEngine, cfg, logFn, errorOut)) {
        return false;
    }

    if (cfg.soloGenerarProyectoGradle) {
        prog(1.0f, "Proyecto Android Gradle generado");
        return true;
    }

    const EntornoAndroid env = detectarEntorno();
    if (!env.listoParaCompilarApk()) {
        log("Entorno Android incompleto (SDK='" + env.sdkRoot + "', NDK='" +
            env.ndkRoot + "', gradle='" + env.gradle +
            "'). Se dejo el proyecto Android Gradle listo para abrir en Android Studio.");
        prog(1.0f, "Proyecto Gradle generado (sin compilacion APK local)");
        return true;
    }

    const std::string tarea =
        cfg.generarAab ? "bundleRelease"
                       : (cfg.modoDebug ? "assembleDebug" : "assembleRelease");
    prog(0.55f, "Compilando " + tarea + " con Gradle + Android NDK");
    std::vector<std::pair<std::string, std::string>> entornoGradle = {
        {"ANDROID_HOME", env.sdkRoot},
        {"ANDROID_SDK_ROOT", env.sdkRoot},
        {"ANDROID_NDK_HOME", env.ndkRoot},
    };
    const std::string jdkCompatible = buscarJdkCompatibleGradle();
    if (!jdkCompatible.empty()) {
        entornoGradle.push_back({"JAVA_HOME", jdkCompatible});
    }
    std::vector<std::string> argvGradle = {env.gradle, tarea};
    if (!jdkCompatible.empty()) {
        argvGradle.push_back("-Dorg.gradle.java.home=" + jdkCompatible);
    }
    const int rc = Proceso::ejecutar(argvGradle, rutaLog,
                                     directorioSalida, entornoGradle, false);
    if (rc != 0) {
        errorOut = "Gradle fallo ejecutando " + tarea + " (revisa el log: " +
                   rutaLog + ")";
        return false;
    }

    if (cfg.desplegarEnDispositivo && !cfg.generarAab) {
        prog(0.88f, "Instalando y ejecutando APK en dispositivo Android...");
        const std::string apk = buscarApkGenerado(directorioSalida, cfg.modoDebug);
        if (apk.empty()) {
            errorOut = "La compilacion termino pero no se encontro el APK en " +
                       directorioSalida;
            return false;
        }
        std::string msgDeploy;
        if (!GestorToolchains::global().desplegarApkEnDispositivo(
                apk, cfg.packageName, cfg.serialDispositivo, msgDeploy)) {
            errorOut = msgDeploy;
            return false;
        }
        log("APK desplegado en dispositivo: " + apk);
        prog(1.0f, "Juego instalado y ejecutado en Android.");
        return true;
    }

    prog(1.0f, "Compilacion Android completada (" + tarea + ")");
    return true;
}

}  // namespace ExportadorAndroid
