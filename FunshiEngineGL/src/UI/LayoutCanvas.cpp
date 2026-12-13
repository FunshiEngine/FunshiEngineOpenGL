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
#include "LayoutCanvas.h"

#include <algorithm>
#include <cmath>

namespace {

float finito(float v, float porDefecto) { return std::isfinite(v) ? v : porDefecto; }

float fraccion(float v) { return std::clamp(finito(v, 0.0f), 0.0f, 1.0f); }

// Un eje: devuelve el inicio y el largo del elemento.
void resolverEje(float padreInicio, float padreLargo, float anclaMin,
                 float anclaMax, float pivote, float posicion, float tamano,
                 float escala, float* inicio, float* largo) {
    const float minimo = fraccion(anclaMin);
    const float maximo = std::max(minimo, fraccion(anclaMax));
    const float piv = fraccion(pivote);
    const float tramo = padreLargo * (maximo - minimo);
    *largo = std::max(0.0f, tramo + finito(tamano, 0.0f) * escala);
    // El punto de referencia es el pivote proyectado sobre el tramo de las
    // anclas: con anclas iguales es el punto de anclaje.
    const float referencia = padreInicio + padreLargo * (minimo + (maximo - minimo) * piv);
    *inicio = referencia + finito(posicion, 0.0f) * escala - piv * *largo;
}

} // namespace

RectUI resolverRectUI(const GeometriaUI& g, const RectUI& padre, float escala) {
    if (!std::isfinite(escala) || escala <= 0.0f) escala = 1.0f;
    RectUI r;
    resolverEje(padre.x, padre.ancho, g.anclaMin.x, g.anclaMax.x, g.pivote.x,
                g.posicion.x, g.tamano.x, escala, &r.x, &r.ancho);
    resolverEje(padre.y, padre.alto, g.anclaMin.y, g.anclaMax.y, g.pivote.y,
                g.posicion.y, g.tamano.y, escala, &r.y, &r.alto);
    return r;
}

float EscaladoCanvas::factor(float anchoPantalla, float altoPantalla) const {
    if (modo == ModoEscaladoUI::PixelesConstantes) {
        return (std::isfinite(factorFijo) && factorFijo > 0.0f) ? factorFijo : 1.0f;
    }
    if (!(anchoPantalla > 0.0f) || !(altoPantalla > 0.0f) ||
        !(referenciaAncho > 0.0f) || !(referenciaAlto > 0.0f)) {
        return 1.0f;
    }
    const float m = fraccion(mezcla);
    const float logAncho = std::log(anchoPantalla / referenciaAncho);
    const float logAlto = std::log(altoPantalla / referenciaAlto);
    const float f = std::exp(logAncho + (logAlto - logAncho) * m);
    return (std::isfinite(f) && f > 0.0f) ? f : 1.0f;
}
