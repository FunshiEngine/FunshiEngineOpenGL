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
#include "Grid.h"

#include <cstdint>
#include <iostream>

namespace {
constexpr std::uint32_t kGridMagic = 0x31445247u; // "GRD1"
constexpr std::uint32_t kGridVersion = 1u;
constexpr std::uint32_t kGridPayloadV1 =
    1u + 3u * sizeof(float) + 2u * sizeof(float);
} // namespace

void Grid::serializeComponent(std::ofstream* file) {
    if (!file || !file->is_open()) return;
    file->write(reinterpret_cast<const char*>(&kGridMagic), sizeof(kGridMagic));
    file->write(reinterpret_cast<const char*>(&kGridVersion),
                sizeof(kGridVersion));
    file->write(reinterpret_cast<const char*>(&kGridPayloadV1),
                sizeof(kGridPayloadV1));
    const std::uint8_t vis = visible ? 1u : 0u;
    file->write(reinterpret_cast<const char*>(&vis), sizeof(vis));
    file->write(reinterpret_cast<const char*>(&color), sizeof(color));
    file->write(reinterpret_cast<const char*>(&tam), sizeof(float));
    file->write(reinterpret_cast<const char*>(&separacion), sizeof(float));
}

void Grid::deserializeComponent(std::ifstream* file) {
    if (!file || !file->is_open()) {
        std::cerr << "Grid: archivo invalido o no abierto para lectura.\n";
        return;
    }
    const std::streampos inicio = file->tellg();
    std::uint32_t magic = 0u;
    file->read(reinterpret_cast<char*>(&magic), sizeof(magic));
    if (*file && magic == kGridMagic) {
        std::uint32_t version = 0u;
        std::uint32_t payloadLen = 0u;
        file->read(reinterpret_cast<char*>(&version), sizeof(version));
        file->read(reinterpret_cast<char*>(&payloadLen), sizeof(payloadLen));
        if (!*file || version < 1u || payloadLen < kGridPayloadV1) {
            file->setstate(std::ios::failbit);
            return;
        }
        const std::streampos posDatos = file->tellg();
        std::uint8_t vis = 0u;
        file->read(reinterpret_cast<char*>(&vis), sizeof(vis));
        visible = vis != 0u;
        file->read(reinterpret_cast<char*>(&color), sizeof(color));
        file->read(reinterpret_cast<char*>(&tam), sizeof(float));
        file->read(reinterpret_cast<char*>(&separacion), sizeof(float));
        if (posDatos != std::streampos(-1) && payloadLen > kGridPayloadV1) {
            file->seekg(posDatos + static_cast<std::streamoff>(payloadLen));
        }
        return;
    }
    file->clear();
    file->seekg(inicio);
    file->read(reinterpret_cast<char*>(&visible), sizeof(bool));
    file->read(reinterpret_cast<char*>(&color), sizeof(color));
    file->read(reinterpret_cast<char*>(&tam), sizeof(float));
    file->read(reinterpret_cast<char*>(&separacion), sizeof(float));
}

void Grid::setColor(float r, float g, float b) {
    color[0] = r;
    color[1] = g;
    color[2] = b;
}