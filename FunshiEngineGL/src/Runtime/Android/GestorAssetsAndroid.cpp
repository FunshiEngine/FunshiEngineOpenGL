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
#include "GestorAssetsAndroid.h"

#ifdef __ANDROID__
#include <android/log.h>

#include <filesystem>
#include <fstream>
#include <sstream>
#include <vector>

namespace fs = std::filesystem;

namespace GestorAssetsAndroid {

namespace {

bool copiarArchivoAsset(AAssetManager* manager, const std::string& rutaAsset,
                        const fs::path& destino) {
    AAsset* asset = AAssetManager_open(manager, rutaAsset.c_str(), AASSET_MODE_STREAMING);
    if (!asset) return false;
    std::error_code ec;
    fs::create_directories(destino.parent_path(), ec);
    std::ofstream out(destino, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) {
        AAsset_close(asset);
        return false;
    }
    std::vector<char> buf(65536);
    int leidos = 0;
    while ((leidos = AAsset_read(asset, buf.data(), buf.size())) > 0) {
        out.write(buf.data(), leidos);
    }
    AAsset_close(asset);
    return out.good();
}

void copiarDirectorioAsset(AAssetManager* manager, const std::string& dirAsset,
                           const fs::path& dirDestino) {
    AAssetDir* dir = AAssetManager_openDir(manager, dirAsset.c_str());
    if (!dir) return;
    while (const char* nombre = AAssetDir_getNextFileName(dir)) {
        const std::string sub = dirAsset.empty() ? std::string(nombre)
                                                 : (dirAsset + "/" + nombre);
        copiarArchivoAsset(manager, sub, dirDestino / nombre);
    }
    AAssetDir_close(dir);
}

bool copiarDesdeManifiesto(AAssetManager* manager, const fs::path& destino,
                           int& copiadosOut) {
    copiadosOut = 0;
    AAsset* mf = AAssetManager_open(manager, "Data/funshi_manifest.txt",
                                    AASSET_MODE_BUFFER);
    if (!mf) return false;
    const off_t tam = AAsset_getLength(mf);
    std::string contenido;
    if (tam > 0) {
        contenido.resize(static_cast<std::size_t>(tam));
        const int leidos = AAsset_read(mf, contenido.data(), contenido.size());
        if (leidos >= 0) contenido.resize(static_cast<std::size_t>(leidos));
    }
    AAsset_close(mf);

    std::istringstream iss(contenido);
    std::string linea;
    while (std::getline(iss, linea)) {
        while (!linea.empty() && (linea.back() == '\r' || linea.back() == '\n')) {
            linea.pop_back();
        }
        if (linea.empty()) continue;
        if (linea[0] == '/' || linea.find("..") != std::string::npos) continue;
        if (copiarArchivoAsset(manager, "Data/" + linea, destino / linea)) {
            ++copiadosOut;
        }
    }
    return true;
}

}  // namespace

bool sincronizarAssetsADisco(AAssetManager* manager,
                             const std::string& internalDataPath,
                             const std::string& versionBuild,
                             std::string& directorioDatosOut) {
    if (!manager || internalDataPath.empty()) return false;
    const fs::path destino = fs::path(internalDataPath) / "Data";
    const fs::path marcador = destino / ".funshi_version";
    directorioDatosOut = destino.string();

    // Combinar versionBuild con funshi_build_id.txt (generado en cada export)
    // para garantizar re-sincronizacion aunque MainAndroid.cpp no se recompile.
    std::string claveVersion = versionBuild;
    if (AAsset* bid = AAssetManager_open(manager, "Data/funshi_build_id.txt",
                                         AASSET_MODE_BUFFER)) {
        const off_t tam = AAsset_getLength(bid);
        if (tam > 0 && tam < 512) {
            std::string s(static_cast<std::size_t>(tam), '\0');
            const int leidos = AAsset_read(bid, s.data(), s.size());
            if (leidos > 0) {
                s.resize(static_cast<std::size_t>(leidos));
                while (!s.empty() && (s.back() == '\n' || s.back() == '\r')) {
                    s.pop_back();
                }
                if (!s.empty()) claveVersion += "|" + s;
            }
        }
        AAsset_close(bid);
    }

    std::error_code ec;
    if (fs::exists(marcador, ec)) {
        std::ifstream f(marcador);
        std::string actual;
        std::getline(f, actual);
        if (actual == claveVersion) return true;
    }

    fs::create_directories(destino, ec);
    int copiados = 0;
    if (copiarDesdeManifiesto(manager, destino, copiados)) {
        __android_log_print(ANDROID_LOG_INFO, "FunshiEngine",
                            "Assets sincronizados desde manifiesto (%d archivos)",
                            copiados);
    } else {
        // Fallback para APKs antiguos sin funshi_manifest.txt
        copiarDirectorioAsset(manager, "Data", destino);
        copiarDirectorioAsset(manager, "Data/scenes", destino / "scenes");
        copiarDirectorioAsset(manager, "Data/scenes/SceneDir", destino / "scenes" / "SceneDir");
        copiarDirectorioAsset(manager, "Data/Assets", destino / "Assets");
        copiarDirectorioAsset(manager, "Data/Data", destino / "Data");
        copiarDirectorioAsset(manager, "Data/Sonidos", destino / "Sonidos");
        copiarDirectorioAsset(manager, "Data/Texturas", destino / "Texturas");
        copiarDirectorioAsset(manager, "Data/Musica", destino / "Musica");
        copiarDirectorioAsset(manager, "Data/Audio", destino / "Audio");
        copiarDirectorioAsset(manager, "Data/UI", destino / "UI");
        copiarDirectorioAsset(manager, "Data/Modelos", destino / "Modelos");
    }

    std::ofstream f(marcador, std::ios::trunc);
    f << claveVersion << '\n';
    return true;
}

}  // namespace GestorAssetsAndroid
#endif
