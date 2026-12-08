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
#ifndef GESTOR_ASSETS_ANDROID_H
#define GESTOR_ASSETS_ANDROID_H

#include <string>

#ifdef __ANDROID__
#include <android/asset_manager.h>
#endif

// Extrae y sincroniza `assets/Data/` del APK hacia `internalDataPath/Data/` en
// el primer arranque (verificando marcador de version), para que SceneSerializer,
// Assimp, FunshiEngineAssets y MapaAccionesJuego operen con std::filesystem sin
// cambios.
namespace GestorAssetsAndroid {

#ifdef __ANDROID__
bool sincronizarAssetsADisco(AAssetManager* manager,
                             const std::string& internalDataPath,
                             const std::string& versionBuild,
                             std::string& directorioDatosOut);
#endif

}  // namespace GestorAssetsAndroid

#endif  // GESTOR_ASSETS_ANDROID_H
