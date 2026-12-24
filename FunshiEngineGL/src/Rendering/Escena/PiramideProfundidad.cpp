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
#include "PiramideProfundidad.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace Rendering {

namespace {
constexpr float kMaximo24 = 16777215.0f;
// Cada caja se prueba en el nivel donde cubre a lo sumo 4x4 pixeles.
constexpr int kPixelesPrueba = 4;
}  // namespace

void PiramideProfundidad::invalidar() {
    niveles_.clear();
    tamanos_.clear();
}

void PiramideProfundidad::fijar(std::vector<float> nivel0, int ancho, int alto,
                                const glm::mat4& vistaProyeccion) {
    invalidar();
    if (ancho <= 0 || alto <= 0 ||
        nivel0.size() != static_cast<std::size_t>(ancho) * static_cast<std::size_t>(alto))
        return;
    vistaProyeccion_ = vistaProyeccion;
    niveles_.push_back(std::move(nivel0));
    tamanos_.push_back({ancho, alto});
    // Cada nivel: el maximo de los (hasta) 2x2 pixeles del anterior que cubre.
    while (tamanos_.back().x > 1 || tamanos_.back().y > 1) {
        const glm::ivec2 t = tamanos_.back();
        const glm::ivec2 n{(t.x + 1) / 2, (t.y + 1) / 2};
        const std::vector<float>& a = niveles_.back();
        std::vector<float> b(static_cast<std::size_t>(n.x) * static_cast<std::size_t>(n.y));
        for (int y = 0; y < n.y; ++y)
            for (int x = 0; x < n.x; ++x) {
                float m = 0.0f;
                for (int dy = 0; dy < 2; ++dy)
                    for (int dx = 0; dx < 2; ++dx) {
                        const int sx = std::min(2 * x + dx, t.x - 1);
                        const int sy = std::min(2 * y + dy, t.y - 1);
                        m = std::max(m, a[static_cast<std::size_t>(sy) * t.x + sx]);
                    }
                b[static_cast<std::size_t>(y) * n.x + x] = m;
            }
        niveles_.push_back(std::move(b));
        tamanos_.push_back(n);
    }
}

float PiramideProfundidad::maximoEn(int nivel, int x0, int y0, int x1, int y1) const {
    const glm::ivec2 t = tamanos_[static_cast<std::size_t>(nivel)];
    const std::vector<float>& d = niveles_[static_cast<std::size_t>(nivel)];
    float m = 0.0f;
    for (int y = std::max(0, y0); y <= std::min(y1, t.y - 1); ++y)
        for (int x = std::max(0, x0); x <= std::min(x1, t.x - 1); ++x)
            m = std::max(m, d[static_cast<std::size_t>(y) * t.x + x]);
    return m;
}

bool PiramideProfundidad::tapada(const glm::vec3& mn, const glm::vec3& mx) const {
    if (!valida()) return false;
    glm::vec2 uvMin{1e30f}, uvMax{-1e30f};
    float zCerca = 1.0f;
    for (int i = 0; i < 8; ++i) {
        const glm::vec3 p{(i & 1) ? mx.x : mn.x, (i & 2) ? mx.y : mn.y, (i & 4) ? mx.z : mn.z};
        const glm::vec4 c = vistaProyeccion_ * glm::vec4(p, 1.0f);
        // Una esquina detras (o casi sobre) el ojo: la caja envuelve la camara.
        if (c.w <= 1e-4f) return false;
        const glm::vec3 ndc = glm::vec3(c) / c.w;
        const glm::vec2 uv = glm::vec2(ndc) * 0.5f + 0.5f;
        uvMin = glm::min(uvMin, uv);
        uvMax = glm::max(uvMax, uv);
        zCerca = std::min(zCerca, ndc.z * 0.5f + 0.5f);
    }
    // Fuera de la pantalla lo decide el frustum; un punto delante del plano
    // cercano no esta tapado.
    if (uvMax.x < 0.0f || uvMax.y < 0.0f || uvMin.x > 1.0f || uvMin.y > 1.0f) return false;
    if (zCerca <= 0.0f) return false;
    uvMin = glm::clamp(uvMin, glm::vec2(0.0f), glm::vec2(1.0f));
    uvMax = glm::clamp(uvMax, glm::vec2(0.0f), glm::vec2(1.0f));
    const glm::ivec2 t0 = tamanos_[0];
    int x0 = static_cast<int>(std::floor(uvMin.x * static_cast<float>(t0.x)));
    int y0 = static_cast<int>(std::floor(uvMin.y * static_cast<float>(t0.y)));
    int x1 = static_cast<int>(std::ceil(uvMax.x * static_cast<float>(t0.x))) - 1;
    int y1 = static_cast<int>(std::ceil(uvMax.y * static_cast<float>(t0.y))) - 1;
    x1 = std::max(x1, x0);
    y1 = std::max(y1, y0);
    int nivel = 0;
    while (nivel + 1 < static_cast<int>(niveles_.size()) &&
           std::max(x1 - x0, y1 - y0) + 1 > kPixelesPrueba) {
        x0 >>= 1; y0 >>= 1; x1 >>= 1; y1 >>= 1;
        ++nivel;
    }
    return zCerca > maximoEn(nivel, x0, y0, x1, y1);
}

void PiramideProfundidad::empacar(float profundidad, std::uint8_t rgba[4]) {
    const float d = std::min(std::max(profundidad, 0.0f), 1.0f);
    const auto q = static_cast<std::uint32_t>(std::ceil(d * kMaximo24));
    rgba[0] = static_cast<std::uint8_t>((q >> 16) & 0xFFu);
    rgba[1] = static_cast<std::uint8_t>((q >> 8) & 0xFFu);
    rgba[2] = static_cast<std::uint8_t>(q & 0xFFu);
    rgba[3] = 255;
}

float PiramideProfundidad::desempacar(const std::uint8_t rgba[4]) {
    const std::uint32_t q = (static_cast<std::uint32_t>(rgba[0]) << 16) |
                            (static_cast<std::uint32_t>(rgba[1]) << 8) |
                            static_cast<std::uint32_t>(rgba[2]);
    return static_cast<float>(q) / kMaximo24;
}

}  // namespace Rendering
