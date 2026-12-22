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
#include "ResaltadoSeleccion.h"

#include <cmath>

#include "../../Configuracion/Apariencia.h"

namespace ResaltadoSeleccion {

namespace {

float acotar(float v, float minimo, float maximo) {
    return v < minimo ? minimo : (v > maximo ? maximo : v);
}

float smoothstep(float a, float b, float x) {
    if (b <= a) return x < a ? 0.0f : 1.0f;
    const float t = acotar((x - a) / (b - a), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

}  // namespace

Parametros resolver(const Apariencia* apariencia, float escalaInterfaz) {
    Parametros p;
    float escala = std::isfinite(escalaInterfaz) ? escalaInterfaz : 1.0f;
    escala = acotar(escala, kEscalaMinima, kEscalaMaxima);

    if (apariencia) {
        if (apariencia->blancoYNegro) {
            const float v = apariencia->temaClaro ? 0.0f : 1.0f;
            p.color[0] = p.color[1] = p.color[2] = v;
        } else {
            for (int i = 0; i < 3; ++i) {
                const float c = apariencia->acento[i];
                p.color[i] = std::isfinite(c) ? acotar(c, 0.0f, 1.0f) : p.color[i];
            }
        }
    }

    p.nucleo = kNucleo * escala;
    p.caida = kCaida * escala;
    p.grosorOculto = kGrosorOculto * escala;
    p.periodoPunteado = kPeriodoPunteado * escala;
    p.alfaOculto = kAlfaOculto;
    const int radio = static_cast<int>(std::ceil(p.nucleo + p.caida));
    p.radio = radio > kRadioMaximo ? kRadioMaximo : (radio < 1 ? 1 : radio);
    return p;
}

float alfaHalo(float distancia, const Parametros& p) {
    if (!std::isfinite(distancia) || distancia < 0.0f) return 0.0f;
    if (distancia <= p.nucleo) return 1.0f;
    return 1.0f - smoothstep(p.nucleo, p.nucleo + p.caida, distancia);
}

float alfaOculto(float distancia, float x, float y, const Parametros& p) {
    if (!std::isfinite(distancia) || distancia < 0.0f) return 0.0f;
    if (distancia > p.grosorOculto) return 0.0f;
    const float periodo = p.periodoPunteado > 0.0f ? p.periodoPunteado : 1.0f;
    const float t = (x + y) / periodo;
    const float fraccion = t - std::floor(t);
    return fraccion >= 0.5f ? p.alfaOculto : 0.0f;
}

float distanciaVista(float profundidad, float p10, float p14, bool ortografica) {
    const float ndc = profundidad * 2.0f - 1.0f;
    if (ortografica) {
        // ndc = p10 * z + p14, z = -distancia.
        if (p10 == 0.0f) return 0.0f;
        return -(ndc - p14) / p10;
    }
    // ndc = (p10 * z + p14) / -z, z = -distancia.
    const float denominador = ndc + p10;
    if (denominador == 0.0f) return 0.0f;
    return p14 / denominador;
}

float margen(float distancia) {
    const float d = std::fabs(distancia);
    const float relativo = d * 0.002f;
    return relativo > 0.01f ? relativo : 0.01f;
}

bool esVisible(float distanciaObjeto, float distanciaEscena) {
    return distanciaObjeto <= distanciaEscena + margen(distanciaEscena);
}

}  // namespace ResaltadoSeleccion
