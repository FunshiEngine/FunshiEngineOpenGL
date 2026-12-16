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
#ifndef TERMINAL_UNICODE_H
#define TERMINAL_UNICODE_H

#include <cstdint>
#include <string>

namespace TerminalUnicode {

inline char32_t decodificarUtf8(const std::string& s) {
    if (s.empty()) return 0;
    const auto b0 = static_cast<unsigned char>(s[0]);
    if (b0 < 0x80) return b0;
    if ((b0 & 0xE0) == 0xC0 && s.size() >= 2) {
        return ((static_cast<char32_t>(b0 & 0x1F) << 6) |
                static_cast<char32_t>(static_cast<unsigned char>(s[1]) & 0x3F));
    }
    if ((b0 & 0xF0) == 0xE0 && s.size() >= 3) {
        return ((static_cast<char32_t>(b0 & 0x0F) << 12) |
                (static_cast<char32_t>(static_cast<unsigned char>(s[1]) & 0x3F) << 6) |
                static_cast<char32_t>(static_cast<unsigned char>(s[2]) & 0x3F));
    }
    if ((b0 & 0xF8) == 0xF0 && s.size() >= 4) {
        return ((static_cast<char32_t>(b0 & 0x07) << 18) |
                (static_cast<char32_t>(static_cast<unsigned char>(s[1]) & 0x3F) << 12) |
                (static_cast<char32_t>(static_cast<unsigned char>(s[2]) & 0x3F) << 6) |
                static_cast<char32_t>(static_cast<unsigned char>(s[3]) & 0x3F));
    }
    return 0xFFFD;
}

// Ancho de visualizacion en columnas de terminal (0 = combinable/invisible,
// 1 = normal, 2 = CJK / Fullwidth / Emoji ancho).
inline int anchoColumnas(char32_t cp) {
    if (cp == 0) return 0;
    if (cp < 0x20 || (cp >= 0x7F && cp < 0xA0)) return 0;

    // Marcas combinables, selectores de variacion y controles de ancho cero.
    if ((cp >= 0x0300 && cp <= 0x036F) ||
        (cp >= 0x1AB0 && cp <= 0x1AFF) ||
        (cp >= 0x1DC0 && cp <= 0x1DFF) ||
        (cp >= 0x200B && cp <= 0x200F) ||
        (cp >= 0x202A && cp <= 0x202E) ||
        (cp >= 0x2060 && cp <= 0x206F) ||
        (cp >= 0x20D0 && cp <= 0x20FF) ||
        (cp >= 0xFE00 && cp <= 0xFE0F) ||
        (cp >= 0xFE20 && cp <= 0xFE2F) ||
        (cp == 0xFEFF) ||
        (cp >= 0xE0100 && cp <= 0xE01EF)) {
        return 0;
    }

    // Rangos East Asian Wide / Fullwidth y emojis principales (Unicode W/F).
    if ((cp >= 0x1100 && cp <= 0x115F) ||
        (cp == 0x2329 || cp == 0x232A) ||
        (cp >= 0x231A && cp <= 0x231B) ||
        (cp >= 0x23E9 && cp <= 0x23EC) ||
        (cp == 0x23F0 || cp == 0x23F3) ||
        (cp >= 0x25FD && cp <= 0x25FE) ||
        (cp >= 0x2614 && cp <= 0x2615) ||
        (cp >= 0x2648 && cp <= 0x2653) ||
        (cp == 0x267F || cp == 0x2693 || cp == 0x26A1) ||
        (cp >= 0x26AA && cp <= 0x26AB) ||
        (cp >= 0x26BD && cp <= 0x26BE) ||
        (cp >= 0x26C4 && cp <= 0x26C5) ||
        (cp == 0x26CE || cp == 0x26D4 || cp == 0x26EA) ||
        (cp >= 0x26F2 && cp <= 0x26F3) ||
        (cp == 0x26F5 || cp == 0x26FA || cp == 0x26FD) ||
        (cp == 0x2705 || cp == 0x270A || cp == 0x270B || cp == 0x2728 ||
         cp == 0x274C || cp == 0x274E) ||
        (cp >= 0x2753 && cp <= 0x2755) ||
        (cp == 0x2757) ||
        (cp >= 0x2795 && cp <= 0x2797) ||
        (cp == 0x27B0 || cp == 0x27BF) ||
        (cp >= 0x2B1B && cp <= 0x2B1C) ||
        (cp == 0x2B50 || cp == 0x2B55) ||
        (cp >= 0x2E80 && cp <= 0x303E) ||
        (cp >= 0x3041 && cp <= 0x33FF) ||
        (cp >= 0x3400 && cp <= 0x4DBF) ||
        (cp >= 0x4E00 && cp <= 0x9FFF) ||
        (cp >= 0xA000 && cp <= 0xA4CF) ||
        (cp >= 0xAC00 && cp <= 0xD7A3) ||
        (cp >= 0xF900 && cp <= 0xFAFF) ||
        (cp >= 0xFE10 && cp <= 0xFE19) ||
        (cp >= 0xFE30 && cp <= 0xFE6F) ||
        (cp >= 0xFF01 && cp <= 0xFF60) ||
        (cp >= 0xFFE0 && cp <= 0xFFE6) ||
        (cp >= 0x1F300 && cp <= 0x1F64F) ||
        (cp >= 0x1F680 && cp <= 0x1F6FF) ||
        (cp >= 0x1F900 && cp <= 0x1FAFF) ||
        (cp >= 0x20000 && cp <= 0x3FFFD)) {
        return 2;
    }

    return 1;
}

}  // namespace TerminalUnicode

#endif
