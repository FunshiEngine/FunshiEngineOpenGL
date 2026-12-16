/*
    FunshiEngineGL - Motor de juegos 3D con OpenGL e ImGui
    Copyright 2026 Gianfranco Ivan Enrique
    SPDX-License-Identifier: Apache-2.0
*/
#include "LienzoSprite.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <queue>
#include <utility>

#include <miniz/miniz.h>
#include <stb_image/stb_image.h>

bool LienzoSprite::crearNuevo(int ancho, int alto, ColorPixel relleno) {
    if (ancho < 1 || alto < 1 || ancho > kMaxLado || alto > kMaxLado) return false;
    ancho_ = ancho;
    alto_ = alto;
    pixeles_.resize(static_cast<std::size_t>(ancho_) * static_cast<std::size_t>(alto_) * 4);
    for (std::size_t i = 0; i < pixeles_.size(); i += 4) {
        pixeles_[i + 0] = relleno.r;
        pixeles_[i + 1] = relleno.g;
        pixeles_[i + 2] = relleno.b;
        pixeles_[i + 3] = relleno.a;
    }
    undo_.clear();
    redo_.clear();
    ++version_;
    modificado_ = true;
    return true;
}

bool LienzoSprite::cargarDesdeArchivo(const std::string& rutaAbsoluta, std::string& error) {
    error.clear();
    int w = 0, h = 0, comp = 0;
    unsigned char* datos = stbi_load(rutaAbsoluta.c_str(), &w, &h, &comp, 4);
    if (!datos || w < 1 || h < 1) {
        if (datos) stbi_image_free(datos);
        error = "No se pudo decodificar la imagen '" + rutaAbsoluta + "'";
        return false;
    }
    if (w > kMaxLado || h > kMaxLado) {
        stbi_image_free(datos);
        error = "La imagen supera el limite editable de " + std::to_string(kMaxLado) + "px";
        return false;
    }
    ancho_ = w;
    alto_ = h;
    const std::size_t bytes = static_cast<std::size_t>(w) * static_cast<std::size_t>(h) * 4;
    pixeles_.assign(datos, datos + bytes);
    stbi_image_free(datos);
    undo_.clear();
    redo_.clear();
    ++version_;
    modificado_ = false;
    return true;
}

bool LienzoSprite::guardarPng(const std::string& rutaAbsoluta, std::string& error) const {
    error.clear();
    if (!valido()) {
        error = "El lienzo de sprite esta vacio";
        return false;
    }
    std::size_t tamPng = 0;
    void* pngMem = tdefl_write_image_to_png_file_in_memory_ex(
        pixeles_.data(), ancho_, alto_, 4, &tamPng, 6, MZ_FALSE);
    if (!pngMem || tamPng == 0) {
        if (pngMem) mz_free(pngMem);
        error = "No se pudo codificar el PNG en memoria";
        return false;
    }
    std::error_code ec;
    const std::filesystem::path p(rutaAbsoluta);
    if (p.has_parent_path()) std::filesystem::create_directories(p.parent_path(), ec);
    if (ec) {
        mz_free(pngMem);
        error = "No se pudo crear la carpeta destino para '" + rutaAbsoluta + "'";
        return false;
    }
    std::ofstream out(rutaAbsoluta, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) {
        mz_free(pngMem);
        error = "No se pudo abrir '" + rutaAbsoluta + "' para escritura";
        return false;
    }
    out.write(static_cast<const char*>(pngMem), static_cast<std::streamsize>(tamPng));
    out.close();
    mz_free(pngMem);
    if (out.fail()) {
        error = "Error de escritura al guardar '" + rutaAbsoluta + "'";
        return false;
    }
    return true;
}

ColorPixel LienzoSprite::obtenerPixel(int x, int y) const noexcept {
    if (!valido() || x < 0 || y < 0 || x >= ancho_ || y >= alto_) return {0, 0, 0, 0};
    const std::size_t idx =
        (static_cast<std::size_t>(y) * static_cast<std::size_t>(ancho_) + static_cast<std::size_t>(x)) * 4;
    return {pixeles_[idx], pixeles_[idx + 1], pixeles_[idx + 2], pixeles_[idx + 3]};
}

void LienzoSprite::escribirCrudo(int x, int y, ColorPixel c) noexcept {
    if (x < 0 || y < 0 || x >= ancho_ || y >= alto_) return;
    const std::size_t idx =
        (static_cast<std::size_t>(y) * static_cast<std::size_t>(ancho_) + static_cast<std::size_t>(x)) * 4;
    pixeles_[idx + 0] = c.r;
    pixeles_[idx + 1] = c.g;
    pixeles_[idx + 2] = c.b;
    pixeles_[idx + 3] = c.a;
}

void LienzoSprite::pintarPixel(int x, int y, ColorPixel color) {
    if (!valido() || x < 0 || y < 0 || x >= ancho_ || y >= alto_) return;
    if (obtenerPixel(x, y) == color) return;
    escribirCrudo(x, y, color);
    ++version_;
    modificado_ = true;
}

void LienzoSprite::pintarPincel(int cx, int cy, int radioPx, ColorPixel color,
                                bool simetriaH, bool simetriaV) {
    if (!valido()) return;
    const int tam = std::max(1, std::min(radioPx, 32));
    const int minOff = -(tam - 1) / 2;
    const int maxOff = tam / 2;
    auto aplicar = [&](int bx, int by) {
        for (int dy = minOff; dy <= maxOff; ++dy) {
            for (int dx = minOff; dx <= maxOff; ++dx) {
                escribirCrudo(bx + dx, by + dy, color);
            }
        }
    };
    aplicar(cx, cy);
    if (simetriaH) aplicar(ancho_ - 1 - cx, cy);
    if (simetriaV) aplicar(cx, alto_ - 1 - cy);
    if (simetriaH && simetriaV) aplicar(ancho_ - 1 - cx, alto_ - 1 - cy);
    ++version_;
    modificado_ = true;
}

void LienzoSprite::dibujarLinea(int x0, int y0, int x1, int y1, int radioPx,
                                ColorPixel color, bool simetriaH, bool simetriaV) {
    if (!valido()) return;
    int dx = std::abs(x1 - x0);
    int sx = x0 < x1 ? 1 : -1;
    int dy = -std::abs(y1 - y0);
    int sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        pintarPincel(x0, y0, radioPx, color, simetriaH, simetriaV);
        if (x0 == x1 && y0 == y1) break;
        const int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

void LienzoSprite::dibujarRectangulo(int x0, int y0, int x1, int y1, bool relleno,
                                     int grosor, ColorPixel color) {
    if (!valido()) return;
    const int minX = std::max(0, std::min(x0, x1));
    const int maxX = std::min(ancho_ - 1, std::max(x0, x1));
    const int minY = std::max(0, std::min(y0, y1));
    const int maxY = std::min(alto_ - 1, std::max(y0, y1));
    const int g = std::max(1, grosor);
    for (int y = minY; y <= maxY; ++y) {
        for (int x = minX; x <= maxX; ++x) {
            const bool borde = (x - minX < g) || (maxX - x < g) ||
                               (y - minY < g) || (maxY - y < g);
            if (relleno || borde) escribirCrudo(x, y, color);
        }
    }
    ++version_;
    modificado_ = true;
}

void LienzoSprite::dibujarElipse(int x0, int y0, int x1, int y1, bool relleno,
                                 ColorPixel color) {
    if (!valido()) return;
    const int minX = std::min(x0, x1);
    const int maxX = std::max(x0, x1);
    const int minY = std::min(y0, y1);
    const int maxY = std::max(y0, y1);
    const float cx = 0.5f * static_cast<float>(minX + maxX);
    const float cy = 0.5f * static_cast<float>(minY + maxY);
    const float rx = std::max(0.5f, 0.5f * static_cast<float>(maxX - minX));
    const float ry = std::max(0.5f, 0.5f * static_cast<float>(maxY - minY));
    for (int y = std::max(0, minY); y <= std::min(alto_ - 1, maxY); ++y) {
        for (int x = std::max(0, minX); x <= std::min(ancho_ - 1, maxX); ++x) {
            const float nx = (static_cast<float>(x) - cx) / rx;
            const float ny = (static_cast<float>(y) - cy) / ry;
            const float d = nx * nx + ny * ny;
            if (relleno) {
                if (d <= 1.02f) escribirCrudo(x, y, color);
            } else {
                const float irx = std::max(0.1f, rx - 1.0f);
                const float iry = std::max(0.1f, ry - 1.0f);
                const float inx = (static_cast<float>(x) - cx) / irx;
                const float iny = (static_cast<float>(y) - cy) / iry;
                if (d <= 1.05f && (inx * inx + iny * iny) >= 0.88f) {
                    escribirCrudo(x, y, color);
                }
            }
        }
    }
    ++version_;
    modificado_ = true;
}

int LienzoSprite::rellenarCubeta(int x, int y, ColorPixel nuevoColor) {
    if (!valido() || x < 0 || y < 0 || x >= ancho_ || y >= alto_) return 0;
    const ColorPixel objetivo = obtenerPixel(x, y);
    if (objetivo == nuevoColor) return 0;

    std::vector<std::uint8_t> visitado(
        static_cast<std::size_t>(ancho_) * static_cast<std::size_t>(alto_), 0);
    std::queue<std::pair<int, int>> cola;
    cola.push({x, y});
    visitado[static_cast<std::size_t>(y) * static_cast<std::size_t>(ancho_) + static_cast<std::size_t>(x)] = 1;

    int pintados = 0;
    while (!cola.empty()) {
        const auto [px, py] = cola.front();
        cola.pop();
        escribirCrudo(px, py, nuevoColor);
        ++pintados;
        static constexpr int kDirs[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
        for (const auto& d : kDirs) {
            const int nx = px + d[0];
            const int ny = py + d[1];
            if (nx < 0 || ny < 0 || nx >= ancho_ || ny >= alto_) continue;
            const std::size_t idx =
                static_cast<std::size_t>(ny) * static_cast<std::size_t>(ancho_) + static_cast<std::size_t>(nx);
            if (visitado[idx]) continue;
            if (obtenerPixel(nx, ny) == objetivo) {
                visitado[idx] = 1;
                cola.push({nx, ny});
            }
        }
    }
    if (pintados > 0) {
        ++version_;
        modificado_ = true;
    }
    return pintados;
}

void LienzoSprite::voltearHorizontal() {
    if (!valido()) return;
    guardarSnapshot();
    for (int y = 0; y < alto_; ++y) {
        for (int x = 0; x < ancho_ / 2; ++x) {
            const ColorPixel a = obtenerPixel(x, y);
            const ColorPixel b = obtenerPixel(ancho_ - 1 - x, y);
            escribirCrudo(x, y, b);
            escribirCrudo(ancho_ - 1 - x, y, a);
        }
    }
    ++version_;
    modificado_ = true;
}

void LienzoSprite::voltearVertical() {
    if (!valido()) return;
    guardarSnapshot();
    for (int y = 0; y < alto_ / 2; ++y) {
        for (int x = 0; x < ancho_; ++x) {
            const ColorPixel a = obtenerPixel(x, y);
            const ColorPixel b = obtenerPixel(x, alto_ - 1 - y);
            escribirCrudo(x, y, b);
            escribirCrudo(x, alto_ - 1 - y, a);
        }
    }
    ++version_;
    modificado_ = true;
}

void LienzoSprite::rotar90Horario() {
    if (!valido()) return;
    guardarSnapshot();
    const int nW = alto_;
    const int nH = ancho_;
    std::vector<std::uint8_t> nuevo(
        static_cast<std::size_t>(nW) * static_cast<std::size_t>(nH) * 4, 0);
    for (int y = 0; y < alto_; ++y) {
        for (int x = 0; x < ancho_; ++x) {
            const ColorPixel c = obtenerPixel(x, y);
            const int nx = alto_ - 1 - y;
            const int ny = x;
            const std::size_t idx =
                (static_cast<std::size_t>(ny) * static_cast<std::size_t>(nW) + static_cast<std::size_t>(nx)) * 4;
            nuevo[idx + 0] = c.r;
            nuevo[idx + 1] = c.g;
            nuevo[idx + 2] = c.b;
            nuevo[idx + 3] = c.a;
        }
    }
    ancho_ = nW;
    alto_ = nH;
    pixeles_ = std::move(nuevo);
    ++version_;
    modificado_ = true;
}

void LienzoSprite::limpiarRectangulo(int x0, int y0, int x1, int y1) {
    if (!valido()) return;
    guardarSnapshot();
    dibujarRectangulo(x0, y0, x1, y1, true, 1, {0, 0, 0, 0});
}

bool LienzoSprite::redimensionar(int nuevoAncho, int nuevoAlto, bool reescalarVecino) {
    if (!valido() || nuevoAncho < 1 || nuevoAlto < 1 ||
        nuevoAncho > kMaxLado || nuevoAlto > kMaxLado) {
        return false;
    }
    if (nuevoAncho == ancho_ && nuevoAlto == alto_) return true;
    guardarSnapshot();
    std::vector<std::uint8_t> nuevo(
        static_cast<std::size_t>(nuevoAncho) * static_cast<std::size_t>(nuevoAlto) * 4, 0);
    for (int y = 0; y < nuevoAlto; ++y) {
        for (int x = 0; x < nuevoAncho; ++x) {
            int sx = x;
            int sy = y;
            if (reescalarVecino) {
                sx = (x * ancho_) / nuevoAncho;
                sy = (y * alto_) / nuevoAlto;
            }
            if (sx >= 0 && sy >= 0 && sx < ancho_ && sy < alto_) {
                const ColorPixel c = obtenerPixel(sx, sy);
                const std::size_t idx =
                    (static_cast<std::size_t>(y) * static_cast<std::size_t>(nuevoAncho) +
                     static_cast<std::size_t>(x)) * 4;
                nuevo[idx + 0] = c.r;
                nuevo[idx + 1] = c.g;
                nuevo[idx + 2] = c.b;
                nuevo[idx + 3] = c.a;
            }
        }
    }
    ancho_ = nuevoAncho;
    alto_ = nuevoAlto;
    pixeles_ = std::move(nuevo);
    ++version_;
    modificado_ = true;
    return true;
}

void LienzoSprite::guardarSnapshot() {
    if (!valido()) return;
    undo_.push_back({ancho_, alto_, pixeles_});
    if (undo_.size() > kMaxHistorial) undo_.erase(undo_.begin());
    redo_.clear();
}

bool LienzoSprite::deshacer() {
    if (undo_.empty()) return false;
    redo_.push_back({ancho_, alto_, pixeles_});
    Snapshot s = std::move(undo_.back());
    undo_.pop_back();
    ancho_ = s.ancho;
    alto_ = s.alto;
    pixeles_ = std::move(s.pixeles);
    ++version_;
    modificado_ = true;
    return true;
}

bool LienzoSprite::rehacer() {
    if (redo_.empty()) return false;
    undo_.push_back({ancho_, alto_, pixeles_});
    Snapshot s = std::move(redo_.back());
    redo_.pop_back();
    ancho_ = s.ancho;
    alto_ = s.alto;
    pixeles_ = std::move(s.pixeles);
    ++version_;
    modificado_ = true;
    return true;
}
