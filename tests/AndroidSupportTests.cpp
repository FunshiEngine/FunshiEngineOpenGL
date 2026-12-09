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
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

#include "../FunshiEngineGL/src/Configuracion/EditorConfig.h"
#include "../FunshiEngineGL/src/Exportador/ExportadorAndroid.h"
#include "../FunshiEngineGL/src/Exportador/GameExporter.h"
#include "../FunshiEngineGL/src/Rendering/Shaders/AdaptadorGlslEs3.h"
#include "../FunshiEngineGL/src/Rendering/Shaders/PreprocesadorShaders.h"
#include "../FunshiEngineGL/src/Rendering/Shaders/ShaderSources.h"
#include "../FunshiEngineGL/src/WebUI/BackendAndroidWebView.h"

namespace fs = std::filesystem;

namespace {

int fallos = 0;

void check(bool cond, const char* msg) {
    if (!cond) {
        std::cerr << "[FAIL] " << msg << '\n';
        ++fallos;
    }
}

std::string leerArchivo(const fs::path& p) {
    std::ifstream f(p);
    return std::string((std::istreambuf_iterator<char>(f)),
                       std::istreambuf_iterator<char>());
}

void probarAdaptacionGlslEs3TodosLosShaders() {
    const Rendering::PreprocesadorShaders::Fragmentos frags = {
        {"iluminacion", kFragmentoIluminacion},
    };
    const std::vector<std::pair<const char*, const char*>> shaders = {
        {"LineVS", kLineVertexShader},
        {"LineFS", kLineFragmentShader},
        {"DefaultVS", kDefaultVertexShader},
        {"DefaultFS", kDefaultFragmentShader},
        {"TerrenoVS", kTerrenoVertexShader},
        {"TerrenoFS", kTerrenoFragmentShader},
        {"TerrenoDepthFS", kTerrenoProfundidadFragmentShader},
        {"SpriteVS", kSpriteVertexShader},
        {"SpriteFS", kSpriteFragmentShader},
        {"ParticulasVS", kParticulasVertexShader},
        {"ParticulasFS", kParticulasFragmentShader},
        {"DepthVS", kDepthVertexShader},
        {"DepthFS", kDepthFragmentShader},
        {"DepthCuboVS", kDepthCuboVertexShader},
        {"DepthCuboFS", kDepthCuboFragmentShader},
        {"SkyVS", kSkyVertexShader},
        {"SkyFS", kSkyFragmentShader},
        {"CubemapVS", kCubemapVertexShader},
        {"CubemapFS", kCubemapFragmentShader},
    };

    for (const auto& par : shaders) {
        const std::string pre =
            Rendering::PreprocesadorShaders::preprocesar(par.second, frags);
        const std::string es3 = Rendering::AdaptadorGlslEs3::adaptar(pre);
        if (!Rendering::AdaptadorGlslEs3::esValidoEs3(es3)) {
            std::cerr << "[FAIL] Shader ES3 invalido: " << par.first << '\n';
            ++fallos;
        }
    }
    check(shaders.size() == 19, "los 19 shaders del motor fueron validados para GLES 3.0");
}

void probarBackendAndroidWebView() {
    BackendAndroidWebView wv;
    check(std::string(wv.nombre()) == "android_webview",
          "BackendAndroidWebView expone nombre android_webview");
    check(wv.ejecutarSubproceso(0, nullptr) == -1,
          "BackendAndroidWebView no relanza subprocesos");
    check(wv.inicializar(0, nullptr), "BackendAndroidWebView inicializa");

    VistaWebUI vista;
    std::string err;
    check(wv.cargar(vista, "UI/hud.html", 1280, 720, err),
          "BackendAndroidWebView carga vista HTML");
    check(vista.cargada && vista.manejador != nullptr,
          "vista Android WebView queda marcada como cargada");

    wv.establecerEstado(vista, "{\"vida\":90}");
    wv.registrarSalidaDesdeJni(vista.manejador, "{\"accion\":\"jugar\"}");
    check(wv.leerSalida(vista) == "{\"accion\":\"jugar\"}",
          "BackendAndroidWebView entrega salida JS recibida por JNI");
    check(wv.leerSalida(vista).empty(), "salida se consume tras leerla");

    wv.redimensionar(vista, 1920, 1080);
    check(vista.ancho == 1920 && vista.alto == 1080,
          "BackendAndroidWebView redimensiona vista");
    wv.descargar(vista);
    check(!vista.cargada && vista.manejador == nullptr,
          "BackendAndroidWebView descarga vista limpiamente");
    wv.apagar();
}

void probarExportadorGradleAndroid() {
    const auto plats = GameExporter::plataformasDisponibles();
    const bool tieneAndroid =
        std::find(plats.begin(), plats.end(), GameExporter::Plataforma::Android) !=
        plats.end();
    check(tieneAndroid, "GameExporter::plataformasDisponibles incluye Android");

    check(ExportadorAndroid::validarPackageName("com.funshi.mi_juego"),
          "packageName valido aceptado");
    check(!ExportadorAndroid::validarPackageName("invalido"),
          "packageName sin punto rechazado");
    check(!ExportadorAndroid::validarPackageName("123.bad"),
          "packageName con segmento numerico rechazado");

    const fs::path tmpOut =
        fs::temp_directory_path() / "funshi_test_android_export";
    std::error_code ec;
    fs::remove_all(tmpOut, ec);

    ConfigAndroidExportacion cfg;
    cfg.packageName = "com.estudio.aventura";
    cfg.versionCode = 7;
    cfg.versionName = "2.1.0";
    cfg.abis = {"arm64-v8a", "x86_64"};
    cfg.orientacion = "portrait";
    cfg.soloGenerarProyectoGradle = true;

    std::string err;
    const bool ok = ExportadorAndroid::generarProyectoGradle(
        "ProyectoPruebaAndroid", "Aventura", tmpOut.string(),
        "/ruta/ficticia/FunshiEngineGL", cfg, nullptr, err);
    if (!ok) std::cerr << "Error Android export: " << err << '\n';
    check(ok, "ExportadorAndroid::generarProyectoGradle genera proyecto completo");

    check(fs::exists(tmpOut / "settings.gradle.kts", ec),
          "settings.gradle.kts generado");
    check(fs::exists(tmpOut / "build.gradle.kts", ec),
          "build.gradle.kts raiz generado");
    check(fs::exists(tmpOut / "app" / "build.gradle.kts", ec),
          "app/build.gradle.kts generado");
    check(fs::exists(tmpOut / "app" / "src" / "main" / "AndroidManifest.xml", ec),
          "AndroidManifest.xml generado");
    check(fs::exists(tmpOut / "app" / "src" / "main" / "java" / "com" /
                         "estudio" / "aventura" / "MainActivity.kt",
                     ec),
          "MainActivity.kt generado en paquete correcto");
    check(fs::exists(tmpOut / "app" / "src" / "main" / "cpp" / "CMakeLists.txt",
                     ec),
          "CMakeLists.txt NDK generado");
    check(fs::exists(tmpOut / "app" / "src" / "main" / "assets" / "Data" /
                         "JuegoExportado.json",
                     ec),
          "JuegoExportado.json generado en assets/Data/");
    const fs::path manifestAssetsPath =
        tmpOut / "app" / "src" / "main" / "assets" / "Data" / "funshi_manifest.txt";
    check(fs::exists(manifestAssetsPath, ec),
          "funshi_manifest.txt generado en assets/Data/");
    const std::string manifestAssets = leerArchivo(manifestAssetsPath);
    check(manifestAssets.find("JuegoExportado.json") != std::string::npos,
          "funshi_manifest.txt incluye JuegoExportado.json");

    const std::string gradleApp = leerArchivo(tmpOut / "app" / "build.gradle.kts");
    check(gradleApp.find("com.estudio.aventura") != std::string::npos &&
              gradleApp.find("\"arm64-v8a\", \"x86_64\"") != std::string::npos &&
              gradleApp.find("versionCode = 7") != std::string::npos,
          "app/build.gradle.kts contiene packageName, ABIs y versionCode");

    const std::string manifest =
        leerArchivo(tmpOut / "app" / "src" / "main" / "AndroidManifest.xml");
    check(manifest.find("0x00030000") != std::string::npos &&
              manifest.find("android:screenOrientation=\"portrait\"") !=
                  std::string::npos,
          "AndroidManifest.xml requiere GLES 3.0 y orientacion portrait");

    fs::remove_all(tmpOut, ec);
}

}  // namespace

int main() {
    probarAdaptacionGlslEs3TodosLosShaders();
    probarBackendAndroidWebView();
    probarExportadorGradleAndroid();
    if (fallos > 0) {
        std::cerr << fallos << " pruebas fallaron en android-support-tests\n";
        return 1;
    }
    std::cout << "[OK] android-support-tests\n";
    return 0;
}
