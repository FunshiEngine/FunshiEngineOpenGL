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
#ifndef PERFIL_DISPOSITIVO_MOVIL_H
#define PERFIL_DISPOSITIVO_MOVIL_H

#include <algorithm>
#include <array>
#include <cstdint>
#include <string>

// Catalogo puro y matematica de proyeccion del Simulador de Telefono del editor.
// Sin dependencias de ImGui ni GLFW para permitir pruebas unitarias headless.

enum class OrientacionMovil : std::uint8_t {
    Horizontal = 0,
    Vertical = 1
};

struct SafeAreaMovil {
    float arriba = 0.0f;
    float abajo = 0.0f;
    float izquierda = 0.0f;
    float derecha = 0.0f;
};

struct PerfilDispositivoMovil {
    const char* id = "hd16_9";
    const char* nombre = "Telefono 16:9 HD";
    int anchoHorizontal = 1280;
    int altoHorizontal = 720;
    bool tieneNotch = true;
    // Margenes safe-area en orientacion Horizontal (notch a la izquierda,
    // barra de gestos abajo).
    SafeAreaMovil safeHorizontal{0.0f, 22.0f, 36.0f, 16.0f};
};

struct ResolucionMovil {
    int ancho = 1280;
    int alto = 720;
};

struct RectPantallaSimulada {
    float x = 0.0f;
    float y = 0.0f;
    float ancho = 0.0f;
    float alto = 0.0f;
    float escala = 1.0f;

    bool valida() const noexcept { return ancho > 1.0f && alto > 1.0f && escala > 0.0f; }
};

namespace SimuladorMovilUtil {

inline const std::array<PerfilDispositivoMovil, 5>& perfilesPredefinidos() {
    static const std::array<PerfilDispositivoMovil, 5> kPerfiles = {{
        {"hd16_9", "Telefono 16:9 HD (1280x720)", 1280, 720, false, {0.0f, 16.0f, 0.0f, 0.0f}},
        {"pixel8", "Google Pixel 8 (20:9)", 1200, 540, true, {0.0f, 20.0f, 36.0f, 14.0f}},
        {"galaxy_s24", "Samsung Galaxy S24 (19.5:9)", 1170, 540, true, {0.0f, 20.0f, 34.0f, 14.0f}},
        {"compact18_9", "Telefono 18:9 (1080x540)", 1080, 540, true, {0.0f, 18.0f, 28.0f, 12.0f}},
        {"tablet16_10", "Tablet 16:10 (1280x800)", 1280, 800, false, {0.0f, 22.0f, 0.0f, 0.0f}},
    }};
    return kPerfiles;
}

inline ResolucionMovil calcularResolucionEfectiva(const PerfilDispositivoMovil& perfil,
                                                  OrientacionMovil orientacion) noexcept {
    const int w = std::max(160, perfil.anchoHorizontal);
    const int h = std::max(160, perfil.altoHorizontal);
    if (orientacion == OrientacionMovil::Vertical) {
        return ResolucionMovil{h, w};
    }
    return ResolucionMovil{w, h};
}

inline SafeAreaMovil calcularSafeAreaEfectiva(const PerfilDispositivoMovil& perfil,
                                              OrientacionMovil orientacion) noexcept {
    if (orientacion == OrientacionMovil::Horizontal) {
        return perfil.safeHorizontal;
    }
    // En vertical: el notch pasa al borde superior y la barra de gestos sigue abajo.
    SafeAreaMovil s;
    s.arriba = perfil.safeHorizontal.izquierda;
    s.abajo = perfil.safeHorizontal.abajo;
    s.izquierda = 0.0f;
    s.derecha = 0.0f;
    return s;
}

// Ajusta la pantalla del telefono conservando exactamente su relacion de aspecto
// dentro del contenedor disponible, reservando margen para el bisel del marco.
inline RectPantallaSimulada ajustarEnContenedor(float panelX, float panelY,
                                                float panelW, float panelH,
                                                int resW, int resH,
                                                float margenBisel = 24.0f) noexcept {
    RectPantallaSimulada r;
    if (resW <= 0 || resH <= 0) return r;
    const float dispW = std::max(16.0f, panelW - margenBisel * 2.0f);
    const float dispH = std::max(16.0f, panelH - margenBisel * 2.0f);
    const float sx = dispW / static_cast<float>(resW);
    const float sy = dispH / static_cast<float>(resH);
    r.escala = std::max(0.05f, std::min(sx, sy));
    r.ancho = static_cast<float>(resW) * r.escala;
    r.alto = static_cast<float>(resH) * r.escala;
    r.x = panelX + (panelW - r.ancho) * 0.5f;
    r.y = panelY + (panelH - r.alto) * 0.5f;
    return r;
}

// Convierte una posicion del cursor de escritorio (mouseX, mouseY) a pixeles
// locales del telefono [0..resW, 0..resH]. Devuelve false si cae fuera de la
// pantalla simulada.
inline bool mapearPuntoPantalla(float mouseX, float mouseY,
                                const RectPantallaSimulada& rect,
                                int resW, int resH,
                                float& outX, float& outY) noexcept {
    if (!rect.valida() || resW <= 0 || resH <= 0) return false;
    if (mouseX < rect.x || mouseX > rect.x + rect.ancho ||
        mouseY < rect.y || mouseY > rect.y + rect.alto) {
        return false;
    }
    const float u = (mouseX - rect.x) / rect.ancho;
    const float v = (mouseY - rect.y) / rect.alto;
    outX = u * static_cast<float>(resW);
    outY = v * static_cast<float>(resH);
    return true;
}

}  // namespace SimuladorMovilUtil

#endif  // PERFIL_DISPOSITIVO_MOVIL_H
