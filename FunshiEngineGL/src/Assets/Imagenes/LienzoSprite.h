/*
    FunshiEngineGL - Motor de juegos 3D con OpenGL e ImGui
    Copyright 2026 Gianfranco Ivan Enrique
    SPDX-License-Identifier: Apache-2.0
*/
#ifndef ASSETS_IMAGENES_LIENZO_SPRITE_H
#define ASSETS_IMAGENES_LIENZO_SPRITE_H

#include <array>
#include <cstdint>
#include <string>
#include <vector>

// Modelo CPU puro (sin OpenGL ni ImGui) para editar sprites RGBA pixel a pixel:
// pincel, borrador, cubeta (flood-fill), cuentagotas, linea, rectangulo, elipse,
// simetria horizontal/vertical, volteo, rotacion 90°, redimensionado,
// historial Undo/Redo y carga/guardado PNG.
struct ColorPixel {
    std::uint8_t r = 255;
    std::uint8_t g = 255;
    std::uint8_t b = 255;
    std::uint8_t a = 255;

    bool operator==(const ColorPixel& o) const noexcept {
        return r == o.r && g == o.g && b == o.b && a == o.a;
    }
    bool operator!=(const ColorPixel& o) const noexcept { return !(*this == o); }
};

class LienzoSprite {
public:
    LienzoSprite() = default;

    bool crearNuevo(int ancho, int alto, ColorPixel relleno = {0, 0, 0, 0});
    bool cargarDesdeArchivo(const std::string& rutaAbsoluta, std::string& error);
    bool guardarPng(const std::string& rutaAbsoluta, std::string& error) const;

    int ancho() const noexcept { return ancho_; }
    int alto() const noexcept { return alto_; }
    bool valido() const noexcept { return ancho_ > 0 && alto_ > 0 && !pixeles_.empty(); }
    const std::vector<std::uint8_t>& pixeles() const noexcept { return pixeles_; }
    std::uint64_t version() const noexcept { return version_; }
    bool modificado() const noexcept { return modificado_; }
    void marcarGuardado() noexcept { modificado_ = false; }

    ColorPixel obtenerPixel(int x, int y) const noexcept;
    void pintarPixel(int x, int y, ColorPixel color);
    void pintarPincel(int cx, int cy, int radioPx, ColorPixel color,
                      bool simetriaH = false, bool simetriaV = false);
    void dibujarLinea(int x0, int y0, int x1, int y1, int radioPx,
                      ColorPixel color, bool simetriaH = false, bool simetriaV = false);
    void dibujarRectangulo(int x0, int y0, int x1, int y1, bool relleno,
                           int grosor, ColorPixel color);
    void dibujarElipse(int x0, int y0, int x1, int y1, bool relleno,
                       ColorPixel color);
    int rellenarCubeta(int x, int y, ColorPixel nuevoColor);

    void voltearHorizontal();
    void voltearVertical();
    void rotar90Horario();
    void limpiarRectangulo(int x0, int y0, int x1, int y1);
    bool redimensionar(int nuevoAncho, int nuevoAlto, bool reescalarVecino = false);

    // Historial Undo/Redo (guardarSnapshot antes de cada trazo u operacion).
    void guardarSnapshot();
    bool puedeDeshacer() const noexcept { return !undo_.empty(); }
    bool puedeRehacer() const noexcept { return !redo_.empty(); }
    bool deshacer();
    bool rehacer();

private:
    struct Snapshot {
        int ancho = 0;
        int alto = 0;
        std::vector<std::uint8_t> pixeles;
    };

    static constexpr std::size_t kMaxHistorial = 50;
    static constexpr int kMaxLado = 2048;

    void escribirCrudo(int x, int y, ColorPixel c) noexcept;

    int ancho_ = 0;
    int alto_ = 0;
    std::vector<std::uint8_t> pixeles_;
    std::vector<Snapshot> undo_;
    std::vector<Snapshot> redo_;
    std::uint64_t version_ = 0;
    bool modificado_ = false;
};

#endif  // ASSETS_IMAGENES_LIENZO_SPRITE_H
