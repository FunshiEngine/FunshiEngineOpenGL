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
#include "DescarteObjetos.h"

#include <algorithm>
#include <cmath>

namespace Rendering {

Frustum Frustum::desdeMatriz(const glm::mat4& m) {
    // Gribb y Hartmann: cada plano es la fila 4 mas o menos otra fila.
    Frustum f;
    const glm::vec4 fila0(m[0][0], m[1][0], m[2][0], m[3][0]);
    const glm::vec4 fila1(m[0][1], m[1][1], m[2][1], m[3][1]);
    const glm::vec4 fila2(m[0][2], m[1][2], m[2][2], m[3][2]);
    const glm::vec4 fila3(m[0][3], m[1][3], m[2][3], m[3][3]);
    f.planos[0] = fila3 + fila0;
    f.planos[1] = fila3 - fila0;
    f.planos[2] = fila3 + fila1;
    f.planos[3] = fila3 - fila1;
    f.planos[4] = fila3 + fila2;
    f.planos[5] = fila3 - fila2;
    for (glm::vec4& p : f.planos) {
        const float largo = glm::length(glm::vec3(p));
        if (largo > 0.f) p /= largo;
    }
    return f;
}

bool Frustum::cajaVisible(const glm::vec3& mn, const glm::vec3& mx) const {
    for (const glm::vec4& p : planos) {
        // La esquina mas adentro del plano: si esa queda afuera, toda la caja
        // queda afuera.
        const glm::vec3 v(p.x >= 0.f ? mx.x : mn.x, p.y >= 0.f ? mx.y : mn.y,
                          p.z >= 0.f ? mx.z : mn.z);
        if (p.x * v.x + p.y * v.y + p.z * v.z + p.w < 0.f) return false;
    }
    return true;
}

void cajaEnMundo(const glm::mat4& modelo, const glm::vec3& a, const glm::vec3& b,
                 glm::vec3& minimo, glm::vec3& maximo) {
    // Arvo: el centro se transforma y la mitad crece con el valor absoluto
    // de la rotacion y escala (8 esquinas sin recorrerlas).
    const glm::vec3 centro = (a + b) * 0.5f;
    const glm::vec3 mitad = (b - a) * 0.5f;
    const glm::vec3 c = glm::vec3(modelo * glm::vec4(centro, 1.f));
    glm::vec3 e(0.f);
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j) e[i] += std::fabs(modelo[j][i]) * mitad[j];
    minimo = c - e;
    maximo = c + e;
}

DescarteObjetos::DescarteObjetos(const glm::mat4& vista, const glm::mat4& proyeccion,
                                 int altoPx, const ReglasDescarte& reglas)
    : frustum_(Frustum::desdeMatriz(proyeccion * vista)), reglas_(reglas) {
    const glm::mat4 inversa = glm::inverse(vista);
    camara_ = glm::vec3(inversa[3]);
    perspectiva_ = std::fabs(proyeccion[3][3]) < 1e-6f;
    escalaPx_ = proyeccion[1][1] * static_cast<float>(std::max(altoPx, 1)) * 0.5f;
    escalaFraccion_ = proyeccion[1][1];
}

float DescarteObjetos::fraccionPantalla(const glm::vec3& mn, const glm::vec3& mx) const {
    const float radio = glm::length(mx - mn) * 0.5f;
    // Ortografica: el tamano no depende de la distancia.
    if (!perspectiva_) return radio * escalaFraccion_;
    const float centro = glm::length((mn + mx) * 0.5f - camara_);
    // Diametro / alto visible a esa distancia = (2r / d) * proy11 / 2.
    return radio / std::max(centro, 1e-4f) * escalaFraccion_;
}

bool DescarteObjetos::descartar(const glm::vec3& mn, const glm::vec3& mx,
                                MotivoDescarte& motivo) const {
    if (reglas_.frustum && !frustum_.cajaVisible(mn, mx)) {
        motivo = MotivoDescarte::Frustum;
        return true;
    }
    const bool porDistancia = reglas_.distancia && reglas_.distanciaMaxima > 0.f;
    const bool porTamano = reglas_.tamanoMinimoPx > 0 && perspectiva_;
    if (!porDistancia && !porTamano) return false;

    // Distancia de la camara al punto mas cercano de la caja (0 adentro).
    const glm::vec3 cercano = glm::clamp(camara_, mn, mx);
    const float distancia = glm::length(cercano - camara_);
    if (porDistancia && distancia >= reglas_.distanciaMaxima) {
        motivo = MotivoDescarte::Distancia;
        return true;
    }
    if (porTamano && distancia > 0.f) {
        const float radio = glm::length(mx - mn) * 0.5f;
        const float centro = glm::length((mn + mx) * 0.5f - camara_);
        const float px = 2.f * radio / std::max(centro, 1e-4f) * escalaPx_;
        if (px < static_cast<float>(reglas_.tamanoMinimoPx)) {
            motivo = MotivoDescarte::Tamano;
            return true;
        }
    }
    return false;
}

float distanciaMasLejana(const glm::vec3& punto, const glm::vec3& minimo,
                         const glm::vec3& maximo) {
    const glm::vec3 lejos = glm::max(glm::abs(punto - minimo), glm::abs(punto - maximo));
    return glm::length(lejos);
}

}  // namespace Rendering
