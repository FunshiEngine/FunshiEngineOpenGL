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
#include "SocketHueso.h"

#include <cstdint>
#include <cstring>
#include <fstream>

namespace {

const char kSocketMagicV1[4] = {'F', 'S', 'k', '1'};
constexpr std::uint32_t kMaxNombreHueso = 512;

}  // namespace

void SocketHueso::serializeComponent(std::ofstream* file) {
    if (!file || !file->is_open()) return;
    file->write(kSocketMagicV1, sizeof(kSocketMagicV1));
    const std::uint8_t act = activo_ ? 1 : 0;
    file->write(reinterpret_cast<const char*>(&act), sizeof(act));
    const std::uint32_t len = static_cast<std::uint32_t>(nombreHueso_.size());
    file->write(reinterpret_cast<const char*>(&len), sizeof(len));
    if (len > 0) {
        file->write(nombreHueso_.data(), static_cast<std::streamsize>(len));
    }
}

void SocketHueso::deserializeComponent(std::ifstream* file) {
    if (!file || !file->is_open()) return;
    char magic[4] = {};
    file->read(magic, sizeof(magic));
    if (file->gcount() != static_cast<std::streamsize>(sizeof(magic)) ||
        std::memcmp(magic, kSocketMagicV1, sizeof(magic)) != 0) {
        file->seekg(-static_cast<std::streamoff>(file->gcount()), std::ios::cur);
        return;
    }
    std::uint8_t act = 1;
    file->read(reinterpret_cast<char*>(&act), sizeof(act));
    activo_ = act != 0;
    std::uint32_t len = 0;
    file->read(reinterpret_cast<char*>(&len), sizeof(len));
    if (len > kMaxNombreHueso) {
        file->seekg(static_cast<std::streamoff>(len), std::ios::cur);
        nombreHueso_.clear();
        return;
    }
    nombreHueso_.assign(len, '\0');
    if (len > 0) {
        file->read(nombreHueso_.data(), static_cast<std::streamsize>(len));
    }
}
