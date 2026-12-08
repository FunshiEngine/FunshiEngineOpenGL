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
#include <filesystem>
#include <fstream>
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

}  // namespace

bool sincronizarAssetsADisco(AAssetManager* manager,
                             const std::string& internalDataPath,
                             const std::string& versionBuild,
                             std::string& directorioDatosOut) {
    if (!manager || internalDataPath.empty()) return false;
    const fs::path destino = fs::path(internalDataPath) / "Data";
    const fs::path marcador = destino / ".funshi_version";
    directorioDatosOut = destino.string();

    std::error_code ec;
    if (fs::exists(marcador, ec)) {
        std::ifstream f(marcador);
        std::string actual;
        std::getline(f, actual);
        if (actual == versionBuild) return true;
    }

    fs::create_directories(destino, ec);
    copiarDirectorioAsset(manager, "Data", destino);
    copiarDirectorioAsset(manager, "Data/scenes", destino / "scenes");
    copiarDirectorioAsset(manager, "Data/scenes/SceneDir", destino / "scenes" / "SceneDir");
    copiarDirectorioAsset(manager, "Data/Assets", destino / "Assets");
    copiarDirectorioAsset(manager, "Data/Data", destino / "Data");

    std::ofstream f(marcador, std::ios::trunc);
    f << versionBuild << '\n';
    return true;
}

}  // namespace GestorAssetsAndroid
#endif
