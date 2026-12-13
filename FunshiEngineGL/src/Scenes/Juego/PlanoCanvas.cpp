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
#include "PlanoCanvas.h"

#include <algorithm>
#include <cmath>

namespace {

constexpr float kEpsilon = 1e-6f;

float largo2(const glm::vec3& v) { return glm::dot(v, v); }

} // namespace

glm::vec3 PlanoCanvas::normal() const {
    // ejeX va a la derecha y ejeY hacia abajo: derecha x arriba apunta hacia
    // quien lee el Canvas.
    const glm::vec3 n = glm::cross(ejeX, -ejeY);
    const float l = glm::length(n);
    return l > kEpsilon ? n / l : glm::vec3(0.0f, 0.0f, 1.0f);
}

bool PlanoCanvas::valido() const {
    return ancho > 0.0f && alto > 0.0f && largo2(ejeX) > kEpsilon * kEpsilon &&
           largo2(ejeY) > kEpsilon * kEpsilon &&
           largo2(glm::cross(ejeX, ejeY)) > kEpsilon * kEpsilon * kEpsilon;
}

namespace PlanoCanvasUtil {

void tamanoPlanoCamara(bool ortografica, float fovGrados, float mediaAlturaOrto,
                       float aspecto, float distancia, float& ancho, float& alto) {
    if (ortografica) {
        alto = 2.0f * std::max(0.0f, mediaAlturaOrto);
    } else {
        const float mitad = glm::radians(std::clamp(fovGrados, 1.0f, 179.0f)) * 0.5f;
        alto = 2.0f * std::max(0.0f, distancia) * std::tan(mitad);
    }
    ancho = alto * std::max(0.0f, aspecto);
}

PlanoCanvas deCamara(const glm::mat4& vista, bool ortografica, float fovGrados,
                     float mediaAlturaOrto, float aspecto, float distancia,
                     float anchoPx, float altoPx) {
    PlanoCanvas plano;
    plano.ancho = std::max(0.0f, anchoPx);
    plano.alto = std::max(0.0f, altoPx);
    if (plano.ancho <= 0.0f || plano.alto <= 0.0f) return plano;

    // La inversa de la vista es la transformacion de la camara: columnas
    // derecha, arriba, atras y posicion.
    const glm::mat4 camara = glm::inverse(vista);
    const glm::vec3 derecha = glm::normalize(glm::vec3(camara[0]));
    const glm::vec3 arriba = glm::normalize(glm::vec3(camara[1]));
    const glm::vec3 adelante = -glm::normalize(glm::vec3(camara[2]));
    const glm::vec3 posicion = glm::vec3(camara[3]);

    float anchoMundo = 0.0f;
    float altoMundo = 0.0f;
    tamanoPlanoCamara(ortografica, fovGrados, mediaAlturaOrto, aspecto, distancia,
                      anchoMundo, altoMundo);
    const glm::vec3 centro = posicion + adelante * distancia;
    plano.ejeX = derecha * (anchoMundo / plano.ancho);
    plano.ejeY = -arriba * (altoMundo / plano.alto);
    plano.origen = centro - derecha * (anchoMundo * 0.5f) + arriba * (altoMundo * 0.5f);
    return plano;
}

PlanoCanvas deMundo(const glm::mat4& modelo, float anchoPx, float altoPx,
                    float pixelesPorUnidad) {
    PlanoCanvas plano;
    plano.ancho = std::max(0.0f, anchoPx);
    plano.alto = std::max(0.0f, altoPx);
    const float ppu = pixelesPorUnidad > kEpsilon ? pixelesPorUnidad : 100.0f;
    const glm::mat3 lineal(modelo);
    plano.ejeX = lineal * glm::vec3(1.0f / ppu, 0.0f, 0.0f);
    plano.ejeY = lineal * glm::vec3(0.0f, -1.0f / ppu, 0.0f);
    const glm::vec4 esquina =
        modelo * glm::vec4(-plano.ancho * 0.5f / ppu, plano.alto * 0.5f / ppu, 0.0f, 1.0f);
    plano.origen = glm::vec3(esquina);
    return plano;
}

bool cortar(const PlanoCanvas& plano, const glm::vec3& origenRayo,
            const glm::vec3& direccionRayo, float& x, float& y, float& t) {
    if (!plano.valido()) return false;
    const glm::vec3 n = plano.normal();
    const float denominador = glm::dot(n, direccionRayo);
    if (std::fabs(denominador) < kEpsilon) return false;
    t = glm::dot(n, plano.origen - origenRayo) / denominador;
    if (t < 0.0f) return false;
    pixelDe(plano, origenRayo + direccionRayo * t, x, y);
    return x >= 0.0f && y >= 0.0f && x <= plano.ancho && y <= plano.alto;
}

void pixelDe(const PlanoCanvas& plano, const glm::vec3& punto, float& x, float& y) {
    const glm::vec3 d = punto - plano.origen;
    const float lx = largo2(plano.ejeX);
    const float ly = largo2(plano.ejeY);
    x = lx > 0.0f ? glm::dot(d, plano.ejeX) / lx : 0.0f;
    y = ly > 0.0f ? glm::dot(d, plano.ejeY) / ly : 0.0f;
}

} // namespace PlanoCanvasUtil
