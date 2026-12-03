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
#include "Skybox.h"

#include <cstring>
#include <iostream>
#include <cstdint>

#include "Configuracion/EditorConfig.h"

namespace {
const char kSkyboxMagicV2[4] = {'F', 'S', 'k', '2'};
}  // namespace

void Skybox::serializeComponent(std::ofstream* file) {
    auto escribirRuta = [file](const std::string& ruta) {
        const std::string aGuardar = EditorConfig::relativizarRuta(ruta);
        uint32_t len = static_cast<uint32_t>(aGuardar.size());
        file->write(reinterpret_cast<const char*>(&len), sizeof(len));
        if (len > 0) file->write(aGuardar.data(), len);
    };

    escribirRuta(caraMasX);
    escribirRuta(caraMenosX);
    escribirRuta(caraMasY);
    escribirRuta(caraMenosY);
    escribirRuta(caraMasZ);
    escribirRuta(caraMenosZ);
    file->write(reinterpret_cast<const char*>(&visible), sizeof(visible));

    // Bloque opcional v2 al final para mantener compatibilidad con el layout v1.
    file->write(kSkyboxMagicV2, sizeof(kSkyboxMagicV2));
    file->write(reinterpret_cast<const char*>(&fogEnabled), sizeof(fogEnabled));
    file->write(reinterpret_cast<const char*>(fogColor), sizeof(fogColor));
    file->write(reinterpret_cast<const char*>(&fogStart), sizeof(fogStart));
    file->write(reinterpret_cast<const char*>(&fogEnd), sizeof(fogEnd));
}

void Skybox::deserializeComponent(std::ifstream* file) {
    const std::streampos posInicio = file->tellg();
    char magicInicio[4] = {};
    file->read(magicInicio, sizeof(magicInicio));
    const bool esV2Prefijo =
        file->gcount() == static_cast<std::streamsize>(sizeof(magicInicio)) &&
        std::memcmp(magicInicio, kSkyboxMagicV2, sizeof(kSkyboxMagicV2)) == 0;
    if (!esV2Prefijo) {
        file->clear();
        if (posInicio != std::streampos(-1)) {
            file->seekg(posInicio);
        }
    }

    auto leerRuta = [file](std::string& ruta) {
        uint32_t len = 0;
        file->read(reinterpret_cast<char*>(&len), sizeof(len));
        std::string guardada;
        if (len > 0) {
            guardada.resize(len);
            file->read(&guardada[0], len);
        } else {
            guardada.clear();
        }
        ruta = EditorConfig::absolutizarRuta(guardada);
    };

    leerRuta(caraMasX);
    leerRuta(caraMenosX);
    leerRuta(caraMasY);
    leerRuta(caraMenosY);
    leerRuta(caraMasZ);
    leerRuta(caraMenosZ);
    file->read(reinterpret_cast<char*>(&visible), sizeof(visible));

    fogEnabled = false;
    fogColor[0] = 0.78f; fogColor[1] = 0.72f; fogColor[2] = 0.60f;
    fogStart = 22.0f;
    fogEnd = 95.0f;

    bool leerNiebla = esV2Prefijo;
    if (!leerNiebla) {
        const std::streampos posDespuesVisible = file->tellg();
        char magicFinal[4] = {};
        file->read(magicFinal, sizeof(magicFinal));
        if (file->gcount() == static_cast<std::streamsize>(sizeof(magicFinal)) &&
            std::memcmp(magicFinal, kSkyboxMagicV2, sizeof(kSkyboxMagicV2)) == 0) {
            leerNiebla = true;
        } else {
            file->clear();
            if (posDespuesVisible != std::streampos(-1)) {
                file->seekg(posDespuesVisible);
            }
        }
    }

    if (leerNiebla) {
        file->read(reinterpret_cast<char*>(&fogEnabled), sizeof(fogEnabled));
        file->read(reinterpret_cast<char*>(fogColor), sizeof(fogColor));
        file->read(reinterpret_cast<char*>(&fogStart), sizeof(fogStart));
        file->read(reinterpret_cast<char*>(&fogEnd), sizeof(fogEnd));
    }
}