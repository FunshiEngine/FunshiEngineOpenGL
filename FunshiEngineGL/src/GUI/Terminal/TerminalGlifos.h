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
#ifndef TERMINAL_GLIFOS_H
#define TERMINAL_GLIFOS_H

#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace TerminalGlifos {

inline ImU32 colorConEscalaAlfa(ImU32 col, float factor) {
    const std::uint32_t a = (col >> IM_COL32_A_SHIFT) & 0xFFu;
    const auto na = static_cast<std::uint32_t>(
        std::clamp(std::lround(static_cast<float>(a) * factor), 0l, 255l));
    return (col & ~(0xFFu << IM_COL32_A_SHIFT)) | (na << IM_COL32_A_SHIFT);
}

// Dibuja glifos de cajas (U+2500..U+257F), bloques (U+2580..U+259F) y Braille
// (U+2800..U+28FF) con primitivas vectoriales alineadas al pixel para que los
// paneles, bordes redondeados, barras de progreso y spinners de TUIs modernas
// (como OpenCode) encajen exactamente sin huecos entre celdas.
inline bool dibujarVectorial(ImDrawList* dl, char32_t cp, ImVec2 pos, float w,
                             float h, ImU32 col) {
    const float x0 = pos.x;
    const float y0 = pos.y;
    const float x1 = pos.x + w;
    const float y1 = pos.y + h;
    const float cx = std::floor(x0 + w * 0.5f) + 0.5f;
    const float cy = std::floor(y0 + h * 0.5f) + 0.5f;

    // 1) Patrones Braille (U+2800..U+28FF): grilla matematica de 2x4 puntos.
    if (cp >= 0x2800 && cp <= 0x28FF) {
        const unsigned mask = static_cast<unsigned>(cp - 0x2800);
        if (mask == 0) return true;
        static constexpr int kBitPos[8][2] = {
            {0, 0}, {0, 1}, {0, 2}, {1, 0}, {1, 1}, {1, 2}, {0, 3}, {1, 3},
        };
        const float r = std::max(1.0f, std::min(w, h) * 0.13f);
        for (int bit = 0; bit < 8; ++bit) {
            if ((mask & (1u << bit)) == 0) continue;
            const float dx = x0 + w * (kBitPos[bit][0] == 0 ? 0.30f : 0.70f);
            const float dy = y0 + h * (0.16f + static_cast<float>(kBitPos[bit][1]) * 0.225f);
            dl->AddCircleFilled(ImVec2(dx, dy), r, col, 8);
        }
        return true;
    }

    // 2) Elementos de bloque (U+2580..U+259F).
    if (cp >= 0x2580 && cp <= 0x259F) {
        switch (cp) {
            case 0x2580:  // ▀ mitad superior
                dl->AddRectFilled(ImVec2(x0, y0), ImVec2(x1, y0 + h * 0.5f), col);
                return true;
            case 0x2581: case 0x2582: case 0x2583: case 0x2584:
            case 0x2585: case 0x2586: case 0x2587: case 0x2588: {
                // ▁..█ bloques inferiores de 1/8 a 8/8
                const float frac = static_cast<float>(cp - 0x2580) / 8.0f;
                dl->AddRectFilled(ImVec2(x0, y1 - h * frac), ImVec2(x1, y1), col);
                return true;
            }
            case 0x2589: case 0x258A: case 0x258B: case 0x258C:
            case 0x258D: case 0x258E: case 0x258F: {
                // ▉..▏ bloques izquierdos de 7/8 a 1/8
                const float frac = static_cast<float>(0x2590 - cp) / 8.0f;
                dl->AddRectFilled(ImVec2(x0, y0), ImVec2(x0 + w * frac, y1), col);
                return true;
            }
            case 0x2590:  // ▐ mitad derecha
                dl->AddRectFilled(ImVec2(x0 + w * 0.5f, y0), ImVec2(x1, y1), col);
                return true;
            case 0x2591:  // ░
                dl->AddRectFilled(ImVec2(x0, y0), ImVec2(x1, y1), colorConEscalaAlfa(col, 0.25f));
                return true;
            case 0x2592:  // ▒
                dl->AddRectFilled(ImVec2(x0, y0), ImVec2(x1, y1), colorConEscalaAlfa(col, 0.50f));
                return true;
            case 0x2593:  // ▓
                dl->AddRectFilled(ImVec2(x0, y0), ImVec2(x1, y1), colorConEscalaAlfa(col, 0.75f));
                return true;
            case 0x2594:  // ▔ 1/8 superior
                dl->AddRectFilled(ImVec2(x0, y0), ImVec2(x1, y0 + h * 0.125f), col);
                return true;
            case 0x2595:  // ▕ 1/8 derecho
                dl->AddRectFilled(ImVec2(x1 - w * 0.125f, y0), ImVec2(x1, y1), col);
                return true;
            default: {
                // Cuadrantes U+2596..U+259F (bits: 1=TL, 2=TR, 4=BL, 8=BR)
                static constexpr std::uint8_t kCuad[10] = {
                    4, 8, 1, 1 | 4 | 8, 1 | 8, 1 | 2 | 4, 1 | 2 | 8, 2, 2 | 4, 2 | 4 | 8,
                };
                const std::uint8_t m = kCuad[cp - 0x2596];
                const float mx = x0 + w * 0.5f;
                const float my = y0 + h * 0.5f;
                if (m & 1) dl->AddRectFilled(ImVec2(x0, y0), ImVec2(mx, my), col);
                if (m & 2) dl->AddRectFilled(ImVec2(mx, y0), ImVec2(x1, my), col);
                if (m & 4) dl->AddRectFilled(ImVec2(x0, my), ImVec2(mx, y1), col);
                if (m & 8) dl->AddRectFilled(ImVec2(mx, my), ImVec2(x1, y1), col);
                return true;
            }
        }
    }

    // 3) Box drawing (U+2500..U+257F).
    if (cp < 0x2500 || cp > 0x257F) return false;

    const float tFino = std::max(1.0f, std::round(w * 0.12f));
    const float tGrueso = std::max(2.0f, std::round(w * 0.24f));
    const float sepDoble = std::max(1.5f, std::round(w * 0.16f));

    // Esquinas redondeadas muy usadas por OpenCode / Bubble Tea (╭ ╮ ╯ ╰).
    if (cp >= 0x256D && cp <= 0x2570) {
        const float r = std::min(w, h) * 0.5f;
        constexpr float kPi = 3.14159265f;
        dl->PathClear();
        if (cp == 0x256D) {  // ╭ abajo -> derecha
            dl->PathLineTo(ImVec2(cx, y1));
            dl->PathArcTo(ImVec2(cx + r, cy + r), r, kPi, kPi * 1.5f, 8);
            dl->PathLineTo(ImVec2(x1, cy));
        } else if (cp == 0x256E) {  // ╮ izquierda -> abajo
            dl->PathLineTo(ImVec2(x0, cy));
            dl->PathArcTo(ImVec2(cx - r, cy + r), r, kPi * 1.5f, kPi * 2.0f, 8);
            dl->PathLineTo(ImVec2(cx, y1));
        } else if (cp == 0x256F) {  // ╯ izquierda -> arriba
            dl->PathLineTo(ImVec2(x0, cy));
            dl->PathArcTo(ImVec2(cx - r, cy - r), r, kPi * 0.5f, 0.0f, 8);
            dl->PathLineTo(ImVec2(cx, y0));
        } else {  // ╰ arriba -> derecha
            dl->PathLineTo(ImVec2(cx, y0));
            dl->PathArcTo(ImVec2(cx + r, cy - r), r, kPi, kPi * 0.5f, 8);
            dl->PathLineTo(ImVec2(x1, cy));
        }
        dl->PathStroke(col, ImDrawFlags_None, tFino);
        return true;
    }

    // Brazos: 0 = nada, 1 = fino, 2 = grueso, 3 = doble (L, R, U, D).
    int L = 0, R = 0, U = 0, D = 0;
    switch (cp) {
        case 0x2500: L = 1; R = 1; break;  // ─
        case 0x2501: L = 2; R = 2; break;  // ━
        case 0x2502: U = 1; D = 1; break;  // │
        case 0x2503: U = 2; D = 2; break;  // ┃
        case 0x2504: case 0x2508: case 0x254C: {  // ┄ ┈ ╌ discontinuas horizontales
            dl->AddLine(ImVec2(x0, cy), ImVec2(x0 + w * 0.38f, cy), col, tFino);
            dl->AddLine(ImVec2(x0 + w * 0.62f, cy), ImVec2(x1, cy), col, tFino);
            return true;
        }
        case 0x2505: case 0x2509: case 0x254D: {
            dl->AddLine(ImVec2(x0, cy), ImVec2(x0 + w * 0.38f, cy), col, tGrueso);
            dl->AddLine(ImVec2(x0 + w * 0.62f, cy), ImVec2(x1, cy), col, tGrueso);
            return true;
        }
        case 0x2506: case 0x250A: case 0x254E: {  // ┆ ┊ ╎ discontinuas verticales
            dl->AddLine(ImVec2(cx, y0), ImVec2(cx, y0 + h * 0.38f), col, tFino);
            dl->AddLine(ImVec2(cx, y0 + h * 0.62f), ImVec2(cx, y1), col, tFino);
            return true;
        }
        case 0x2507: case 0x250B: case 0x254F: {
            dl->AddLine(ImVec2(cx, y0), ImVec2(cx, y0 + h * 0.38f), col, tGrueso);
            dl->AddLine(ImVec2(cx, y0 + h * 0.62f), ImVec2(cx, y1), col, tGrueso);
            return true;
        }
        case 0x250C: R = 1; D = 1; break;  // ┌
        case 0x250D: R = 2; D = 1; break;
        case 0x250E: R = 1; D = 2; break;
        case 0x250F: R = 2; D = 2; break;  // ┏
        case 0x2510: L = 1; D = 1; break;  // ┐
        case 0x2511: L = 2; D = 1; break;
        case 0x2512: L = 1; D = 2; break;
        case 0x2513: L = 2; D = 2; break;  // ┓
        case 0x2514: R = 1; U = 1; break;  // └
        case 0x2515: R = 2; U = 1; break;
        case 0x2516: R = 1; U = 2; break;
        case 0x2517: R = 2; U = 2; break;  // ┗
        case 0x2518: L = 1; U = 1; break;  // ┘
        case 0x2519: L = 2; U = 1; break;
        case 0x251A: L = 1; U = 2; break;
        case 0x251B: L = 2; U = 2; break;  // ┛
        case 0x251C: R = 1; U = 1; D = 1; break;  // ├
        case 0x2523: R = 2; U = 2; D = 2; break;  // ┣
        case 0x2524: L = 1; U = 1; D = 1; break;  // ┤
        case 0x252B: L = 2; U = 2; D = 2; break;  // ┫
        case 0x252C: L = 1; R = 1; D = 1; break;  // ┬
        case 0x2533: L = 2; R = 2; D = 2; break;  // ┳
        case 0x2534: L = 1; R = 1; U = 1; break;  // ┴
        case 0x253B: L = 2; R = 2; U = 2; break;  // ┻
        case 0x253C: L = 1; R = 1; U = 1; D = 1; break;  // ┼
        case 0x254B: L = 2; R = 2; U = 2; D = 2; break;  // ╋
        case 0x2550: L = 3; R = 3; break;  // ═
        case 0x2551: U = 3; D = 3; break;  // ║
        case 0x2554: R = 3; D = 3; break;  // ╔
        case 0x2557: L = 3; D = 3; break;  // ╗
        case 0x255A: R = 3; U = 3; break;  // ╚
        case 0x255D: L = 3; U = 3; break;  // ╝
        case 0x2560: R = 3; U = 3; D = 3; break;  // ╠
        case 0x2563: L = 3; U = 3; D = 3; break;  // ╣
        case 0x2566: L = 3; R = 3; D = 3; break;  // ╦
        case 0x2569: L = 3; R = 3; U = 3; break;  // ╩
        case 0x256C: L = 3; R = 3; U = 3; D = 3; break;  // ╬
        case 0x2574: L = 1; break;  // ╴
        case 0x2575: U = 1; break;  // ╵
        case 0x2576: R = 1; break;  // ╶
        case 0x2577: D = 1; break;  // ╷
        case 0x2578: L = 2; break;
        case 0x2579: U = 2; break;
        case 0x257A: R = 2; break;
        case 0x257B: D = 2; break;
        case 0x257C: L = 1; R = 2; break;
        case 0x257D: U = 1; D = 2; break;
        case 0x257E: L = 2; R = 1; break;
        case 0x257F: U = 2; D = 1; break;
        default: return false;
    }

    auto trazoH = [&](float xa, float xb, int estilo) {
        if (estilo == 0) return;
        if (estilo == 3) {
            dl->AddLine(ImVec2(xa, cy - sepDoble), ImVec2(xb, cy - sepDoble), col, tFino);
            dl->AddLine(ImVec2(xa, cy + sepDoble), ImVec2(xb, cy + sepDoble), col, tFino);
        } else {
            dl->AddLine(ImVec2(xa, cy), ImVec2(xb, cy), col, estilo == 2 ? tGrueso : tFino);
        }
    };
    auto trazoV = [&](float ya, float yb, int estilo) {
        if (estilo == 0) return;
        if (estilo == 3) {
            dl->AddLine(ImVec2(cx - sepDoble, ya), ImVec2(cx - sepDoble, yb), col, tFino);
            dl->AddLine(ImVec2(cx + sepDoble, ya), ImVec2(cx + sepDoble, yb), col, tFino);
        } else {
            dl->AddLine(ImVec2(cx, ya), ImVec2(cx, yb), col, estilo == 2 ? tGrueso : tFino);
        }
    };

    if (L == R && L > 0 && U == 0 && D == 0) {
        trazoH(x0, x1, L);
    } else if (U == D && U > 0 && L == 0 && R == 0) {
        trazoV(y0, y1, U);
    } else {
        const float solape = std::max(tFino, (L == 2 || R == 2 || U == 2 || D == 2) ? tGrueso : tFino) * 0.5f;
        if (L) trazoH(x0, cx + (R ? 0.0f : solape), L);
        if (R) trazoH(cx - (L ? 0.0f : solape), x1, R);
        if (U) trazoV(y0, cy + (D ? 0.0f : solape), U);
        if (D) trazoV(cy - (U ? 0.0f : solape), y1, D);
    }
    return true;
}

}  // namespace TerminalGlifos

#endif
