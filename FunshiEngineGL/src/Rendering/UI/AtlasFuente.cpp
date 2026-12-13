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
#include "AtlasFuente.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iterator>

// Implementacion propia y privada de stb_truetype (la de ImGui es estatica en
// su unidad y no se comparte).
#define STBTT_STATIC
#define STB_TRUETYPE_IMPLEMENTATION
#include "../../ImGui/imstb_truetype.h"

namespace {

// Ancho del atlas en pixeles; el alto sale de lo que ocupen los glifos.
constexpr int kAnchoAtlas = 1024;
// Valor del SDF en el contorno (la mitad de 255, como espera el shader).
constexpr unsigned char kValorContorno = 128;

std::vector<std::uint32_t> codigosDelAtlas() {
    std::vector<std::uint32_t> codigos;
    for (std::uint32_t c = 0x20; c <= 0x7E; ++c) codigos.push_back(c);
    for (std::uint32_t c = 0xA0; c <= 0xFF; ++c) codigos.push_back(c);
    // Comillas, guiones, puntos suspensivos, vineta y euro.
    for (std::uint32_t c : {0x2013u, 0x2014u, 0x2018u, 0x2019u, 0x201Cu, 0x201Du,
                            0x2022u, 0x2026u, 0x20ACu})
        codigos.push_back(c);
    return codigos;
}

} // namespace

bool AtlasFuente::cargar(const std::string& rutaTtf, float tamanoBase, int margen) {
    std::ifstream archivo(rutaTtf, std::ios::binary);
    if (!archivo) return false;
    std::vector<unsigned char> datos((std::istreambuf_iterator<char>(archivo)),
                                     std::istreambuf_iterator<char>());
    return cargarDesdeMemoria(datos, tamanoBase, margen);
}

bool AtlasFuente::cargarDesdeMemoria(const std::vector<unsigned char>& ttf,
                                     float tamanoBase, int margen) {
    pixeles_.clear();
    glifos_.clear();
    ancho_ = alto_ = 0;
    if (ttf.empty()) return false;

    stbtt_fontinfo info;
    const int inicio = stbtt_GetFontOffsetForIndex(ttf.data(), 0);
    if (inicio < 0 || !stbtt_InitFont(&info, ttf.data(), inicio)) return false;

    tamanoBase_ = std::max(8.0f, tamanoBase);
    margen = std::max(1, margen);
    const float escala = stbtt_ScaleForPixelHeight(&info, tamanoBase_);
    int ascenso = 0, descenso = 0, espacio = 0;
    stbtt_GetFontVMetrics(&info, &ascenso, &descenso, &espacio);
    ascenso_ = static_cast<float>(ascenso) * escala;

    // Primero se generan los SDF de cada glifo y despues se acomodan en filas.
    struct Mapa {
        std::uint32_t codigo;
        int w = 0, h = 0, xoff = 0, yoff = 0;
        unsigned char* px = nullptr;
    };
    std::vector<Mapa> mapas;
    const float escalaDistancia = static_cast<float>(kValorContorno) / margen;
    for (std::uint32_t codigo : codigosDelAtlas()) {
        const int indice = stbtt_FindGlyphIndex(&info, static_cast<int>(codigo));
        if (indice == 0 && codigo != 0x20) continue;  // la fuente no lo tiene
        int avance = 0, apoyo = 0;
        stbtt_GetGlyphHMetrics(&info, indice, &avance, &apoyo);
        Glifo g;
        g.avance = static_cast<float>(avance) * escala;
        Mapa m;
        m.codigo = codigo;
        m.px = stbtt_GetGlyphSDF(&info, escala, indice, margen, kValorContorno,
                                 escalaDistancia, &m.w, &m.h, &m.xoff, &m.yoff);
        if (m.px && m.w > 0 && m.h > 0) {
            g.visible = true;
            g.x0 = static_cast<float>(m.xoff);
            g.y0 = static_cast<float>(m.yoff);
            g.x1 = static_cast<float>(m.xoff + m.w);
            g.y1 = static_cast<float>(m.yoff + m.h);
            mapas.push_back(m);
        } else if (m.px) {
            stbtt_FreeSDF(m.px, nullptr);
        }
        glifos_[codigo] = g;
    }

    // Filas de izquierda a derecha, con un pixel de separacion.
    struct Lugar { int x = 0, y = 0; };
    std::vector<Lugar> lugares(mapas.size());
    int x = 1, y = 1, altoFila = 0;
    for (std::size_t i = 0; i < mapas.size(); ++i) {
        if (x + mapas[i].w + 1 > kAnchoAtlas) {
            x = 1;
            y += altoFila + 1;
            altoFila = 0;
        }
        lugares[i] = Lugar{x, y};
        x += mapas[i].w + 1;
        altoFila = std::max(altoFila, mapas[i].h);
    }
    ancho_ = kAnchoAtlas;
    int alto = y + altoFila + 1;
    int potencia = 64;
    while (potencia < alto) potencia *= 2;
    alto_ = potencia;
    pixeles_.assign(static_cast<std::size_t>(ancho_) * alto_, 0);

    for (std::size_t i = 0; i < mapas.size(); ++i) {
        const Mapa& m = mapas[i];
        for (int fila = 0; fila < m.h; ++fila) {
            std::memcpy(&pixeles_[static_cast<std::size_t>(lugares[i].y + fila) * ancho_ +
                                  lugares[i].x],
                        m.px + static_cast<std::size_t>(fila) * m.w,
                        static_cast<std::size_t>(m.w));
        }
        Glifo& g = glifos_[m.codigo];
        g.u0 = static_cast<float>(lugares[i].x) / ancho_;
        g.v0 = static_cast<float>(lugares[i].y) / alto_;
        g.u1 = static_cast<float>(lugares[i].x + m.w) / ancho_;
        g.v1 = static_cast<float>(lugares[i].y + m.h) / alto_;
        stbtt_FreeSDF(m.px, nullptr);
    }
    return true;
}

const AtlasFuente::Glifo* AtlasFuente::glifo(std::uint32_t codigo) const {
    auto it = glifos_.find(codigo);
    if (it != glifos_.end()) return &it->second;
    it = glifos_.find(static_cast<std::uint32_t>('?'));
    return it != glifos_.end() ? &it->second : nullptr;
}

std::vector<std::uint32_t> AtlasFuente::codigos() const {
    std::vector<std::uint32_t> salida;
    salida.reserve(glifos_.size());
    for (const auto& par : glifos_) salida.push_back(par.first);
    std::sort(salida.begin(), salida.end());
    return salida;
}

float AtlasFuente::anchoTexto(const std::string& texto, float tamano) const {
    const float escala = tamano / tamanoBase_;
    float ancho = 0.0f;
    std::size_t i = 0;
    while (i < texto.size()) {
        const std::uint32_t c = siguienteCodigo(texto, i);
        if (c == '\n') break;
        if (const Glifo* g = glifo(c)) ancho += g->avance * escala;
    }
    return ancho;
}

std::uint32_t AtlasFuente::siguienteCodigo(const std::string& texto, std::size_t& i) {
    const auto byte = [&](std::size_t k) {
        return static_cast<unsigned char>(texto[k]);
    };
    const unsigned char b0 = byte(i);
    int extra = 0;
    std::uint32_t codigo = 0;
    if (b0 < 0x80) {
        ++i;
        return b0;
    } else if ((b0 & 0xE0) == 0xC0) {
        extra = 1;
        codigo = b0 & 0x1F;
    } else if ((b0 & 0xF0) == 0xE0) {
        extra = 2;
        codigo = b0 & 0x0F;
    } else if ((b0 & 0xF8) == 0xF0) {
        extra = 3;
        codigo = b0 & 0x07;
    } else {
        ++i;
        return 0xFFFD;
    }
    if (i + static_cast<std::size_t>(extra) >= texto.size()) {
        i = texto.size();
        return 0xFFFD;
    }
    for (int k = 1; k <= extra; ++k) {
        const unsigned char b = byte(i + k);
        if ((b & 0xC0) != 0x80) {
            i += k;
            return 0xFFFD;
        }
        codigo = (codigo << 6) | (b & 0x3F);
    }
    i += extra + 1;
    return codigo;
}
