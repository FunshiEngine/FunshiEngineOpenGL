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
#include "EdicionRectUI.h"

#include <algorithm>
#include <cmath>

namespace {

float valida(float escala) {
    return (std::isfinite(escala) && escala > 0.0f) ? escala : 1.0f;
}

float fraccion(float v) {
    return std::isfinite(v) ? std::clamp(v, 0.0f, 1.0f) : 0.0f;
}

// Un eje del redimensionado. `lado` dice que borde se arrastra.
void redimensionarEje(float largoInicial, int lado, float delta, float escala,
                      float minimo, float pivote, float* tamano,
                      float* posicion) {
    if (lado == 0 || !std::isfinite(delta)) return;
    const float piv = fraccion(pivote);
    // Cuanto crece el lado (negativo si se achica).
    float crecimiento = lado > 0 ? delta : -delta;
    crecimiento = std::max(crecimiento, std::min(0.0f, minimo - largoInicial));
    *tamano += crecimiento / escala;
    // El pivote se aleja del borde quieto en su fraccion del crecimiento.
    const float corrimiento = lado > 0 ? piv * crecimiento : -(1.0f - piv) * crecimiento;
    *posicion += corrimiento / escala;
}

// Un eje del cambio de pivote: el inicio del rectangulo queda igual.
void pivoteEje(float inicio, float largo, float padreInicio, float padreLargo,
               float anclaMin, float anclaMax, float punto, float escala,
               float* pivote, float* posicion) {
    if (largo <= 0.0f || !std::isfinite(punto)) return;
    const float piv = fraccion((punto - inicio) / largo);
    const float minimo = fraccion(anclaMin);
    const float maximo = std::max(minimo, fraccion(anclaMax));
    const float referencia = padreInicio + padreLargo * (minimo + (maximo - minimo) * piv);
    *pivote = piv;
    *posicion = (inicio - referencia + piv * largo) / escala;
}

} // namespace

MarcoPantallaUI encuadrarPantalla(const RectUI& vista, float anchoPantalla,
                                  float altoPantalla, float margen) {
    MarcoPantallaUI marco;
    if (!(anchoPantalla > 0.0f) || !(altoPantalla > 0.0f)) {
        marco.x = vista.x;
        marco.y = vista.y;
        return marco;
    }
    const float m = std::max(0.0f, margen);
    const float libreAncho = std::max(1.0f, vista.ancho - 2.0f * m);
    const float libreAlto = std::max(1.0f, vista.alto - 2.0f * m);
    marco.escala = std::min(libreAncho / anchoPantalla, libreAlto / altoPantalla);
    marco.x = vista.x + (vista.ancho - anchoPantalla * marco.escala) * 0.5f;
    marco.y = vista.y + (vista.alto - altoPantalla * marco.escala) * 0.5f;
    return marco;
}

GeometriaUI moverRectUI(const GeometriaUI& inicial, float dx, float dy,
                        float escala) {
    const float s = valida(escala);
    GeometriaUI g = inicial;
    if (std::isfinite(dx)) g.posicion.x += dx / s;
    if (std::isfinite(dy)) g.posicion.y += dy / s;
    return g;
}

GeometriaUI redimensionarRectUI(const GeometriaUI& inicial,
                                const RectUI& rectInicial, LadosAsaUI lados,
                                float dx, float dy, float escala,
                                float minimo) {
    const float s = valida(escala);
    const float m = std::max(0.0f, minimo);
    GeometriaUI g = inicial;
    redimensionarEje(rectInicial.ancho, lados.x, dx, s, m, inicial.pivote.x,
                     &g.tamano.x, &g.posicion.x);
    redimensionarEje(rectInicial.alto, lados.y, dy, s, m, inicial.pivote.y,
                     &g.tamano.y, &g.posicion.y);
    return g;
}

GeometriaUI moverPivoteUI(const GeometriaUI& inicial, const RectUI& rectInicial,
                          const RectUI& padre, float px, float py,
                          float escala) {
    const float s = valida(escala);
    GeometriaUI g = inicial;
    pivoteEje(rectInicial.x, rectInicial.ancho, padre.x, padre.ancho,
              inicial.anclaMin.x, inicial.anclaMax.x, px, s, &g.pivote.x,
              &g.posicion.x);
    pivoteEje(rectInicial.y, rectInicial.alto, padre.y, padre.alto,
              inicial.anclaMin.y, inicial.anclaMax.y, py, s, &g.pivote.y,
              &g.posicion.y);
    return g;
}
