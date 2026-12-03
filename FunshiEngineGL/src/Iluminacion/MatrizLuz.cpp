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
#include "MatrizLuz.h"

#include <cmath>

// glm::lookAt y glm::ortho no estan en el nucleo de glm (glm/glm.hpp): viven
// en la extension de transformaciones de matriz.
#include <glm/gtc/matrix_transform.hpp>

namespace {

// Direccion auxiliar de la vista. Se usa el (0,1,0) salvo que la luz apunte
// casi vertical: ahi seria paralelo a la direccion de la vista y el producto
// vectorial daria un vector nulo (el NaN del lookAt).
glm::vec3 auxiliarVista(const glm::vec3& direccion) {
    if (std::fabs(direccion.y) > 0.999f) return glm::vec3(0.f, 0.f, 1.f);
    return glm::vec3(0.f, 1.f, 0.f);
}

}  // namespace

glm::mat4 vistaLuz(const glm::vec3& posicion, const glm::vec3& direccion) {
    glm::vec3 dir = direccion;
    const float largo = glm::length(dir);
    // Una direccion de luz de longitud cero no define una vista: se usa la
    // direccion por defecto (hacia abajo) en vez de propagar un NaN.
    if (largo < 1e-6f) {
        dir = glm::vec3(0.f, -1.f, 0.f);
    } else {
        dir = dir / largo;
    }
    return glm::lookAt(posicion, posicion + dir, auxiliarVista(dir));
}

glm::mat4 proyeccionLuz(float radio, float cerca, float lejos) {
    // El frustum tiene que tener volumen: con el plano lejano por delante del
    // cercano la proyeccion se invierte y el mapa de sombras sale vacio.
    if (radio < 0.001f) radio = 0.001f;
    if (lejos <= cerca) lejos = cerca + 0.001f;
    return glm::ortho(-radio, radio, -radio, radio, cerca, lejos);
}

glm::mat4 matrizLuz(const FocoLuz& foco) {
    return proyeccionLuz(foco.radio, foco.cerca, foco.lejos) *
           vistaLuz(foco.posicion, foco.direccion);
}

FocoLuz focoPosicional(const glm::vec3& posicion, const glm::vec3& direccion,
                       float radio, float alcance) {
    FocoLuz foco;
    foco.posicion = posicion;
    foco.direccion = direccion;
    foco.radio = radio;
    foco.cerca = 0.05f;
    foco.lejos = alcance;
    return foco;
}

FocoLuz focoDireccional(const glm::vec3& centro, const glm::vec3& direccion,
                        float radio, float alcance) {
    glm::vec3 dir = direccion;
    const float largo = glm::length(dir);
    if (largo < 1e-6f) {
        dir = glm::vec3(0.f, -1.f, 0.f);
    } else {
        dir = dir / largo;
    }
    FocoLuz foco;
    // La luz direccional no esta en ningun sitio: se coloca 'alcance' unidades
    // atras del centro para que el frustum abarque desde ese punto hasta el
    // doble de alcance por delante del centro.
    foco.posicion = centro - dir * alcance;
    foco.direccion = dir;
    foco.radio = radio;
    foco.cerca = 0.05f;
    foco.lejos = alcance * 2.f;
    return foco;
}

namespace {

glm::vec3 direccionUnitaria(const glm::vec3& direccion) {
    const float largo = glm::length(direccion);
    if (largo < 1e-6f) return glm::vec3(0.f, -1.f, 0.f);
    return direccion / largo;
}

}  // namespace

glm::mat4 matrizDireccionalEstable(const glm::vec3& centro,
                                   const glm::vec3& direccion, float radio,
                                   float alcance, int resolucion) {
    const glm::vec3 dir = direccionUnitaria(direccion);
    if (radio < 0.001f) radio = 0.001f;
    if (resolucion <= 0) return matrizLuz(focoDireccional(centro, dir, radio, alcance));

    // La vista de la luz depende solo de la direccion: se arma en el origen y
    // ahi se mide el centro. Redondear sus coordenadas X/Y al tamano de un
    // texel deja el frustum siempre alineado con la misma grilla.
    const glm::mat4 vistaOrigen = vistaLuz(glm::vec3(0.f), dir);
    glm::vec3 centroLuz = glm::vec3(vistaOrigen * glm::vec4(centro, 1.f));
    const float texel = (2.f * radio) / static_cast<float>(resolucion);
    centroLuz.x = std::floor(centroLuz.x / texel) * texel;
    centroLuz.y = std::floor(centroLuz.y / texel) * texel;
    const glm::vec3 centroAjustado =
        glm::vec3(glm::inverse(vistaOrigen) * glm::vec4(centroLuz, 1.f));

    return matrizLuz(focoDireccional(centroAjustado, dir, radio, alcance));
}

glm::mat4 matrizDireccionalEnvolvente(const glm::vec3& centro,
                                      const glm::vec3& direccion, float radio,
                                      int resolucion, float profMin, float profMax) {
    const glm::vec3 dir = direccionUnitaria(direccion);
    if (radio < 0.001f) radio = 0.001f;
    if (!(profMax > profMin)) {
        profMin = -radio;
        profMax = radio;
    }
    glm::vec3 centroAjustado = centro;
    if (resolucion > 0) {
        const glm::mat4 vistaOrigen = vistaLuz(glm::vec3(0.f), dir);
        glm::vec3 centroLuz = glm::vec3(vistaOrigen * glm::vec4(centro, 1.f));
        const float texel = (2.f * radio) / static_cast<float>(resolucion);
        centroLuz.x = std::floor(centroLuz.x / texel) * texel;
        centroLuz.y = std::floor(centroLuz.y / texel) * texel;
        centroAjustado = glm::vec3(glm::inverse(vistaOrigen) * glm::vec4(centroLuz, 1.f));
    }
    // Un margen para que lo que esta justo en el borde no se recorte.
    const float margen = 0.5f + 0.01f * (profMax - profMin);
    FocoLuz foco;
    foco.posicion = centroAjustado + dir * (profMin - margen);
    foco.direccion = dir;
    foco.radio = radio;
    foco.cerca = 0.f;
    foco.lejos = (profMax - profMin) + 2.f * margen;
    return matrizLuz(foco);
}

bool cajaFueraDelVolumen(const glm::mat4& matriz, const glm::vec3& minimo,
                         const glm::vec3& maximo) {
    glm::vec4 esquinas[8];
    for (int i = 0; i < 8; ++i)
        esquinas[i] = matriz * glm::vec4((i & 1) ? maximo.x : minimo.x,
                                         (i & 2) ? maximo.y : minimo.y,
                                         (i & 4) ? maximo.z : minimo.z, 1.f);
    for (int eje = 0; eje < 3; ++eje) {
        bool todasMenos = true, todasMas = true;
        for (const glm::vec4& c : esquinas) {
            todasMenos = todasMenos && c[eje] < -c.w;
            todasMas = todasMas && c[eje] > c.w;
        }
        if (todasMenos || todasMas) return true;
    }
    return false;
}

glm::vec3 centroSombraDireccional(const glm::vec3& posicionCamara,
                                  const glm::vec3& frenteCamara, float alturaPlano,
                                  float radio) {
    const glm::vec3 frente = direccionUnitaria(frenteCamara);
    if (frente.y < -0.02f) {
        const float t = (posicionCamara.y - alturaPlano) / -frente.y;
        if (t > 0.f && t <= 20.f * radio) return posicionCamara + frente * t;
    }
    return posicionCamara + frente * (radio * 0.5f);
}

float planoCercanoLuz(float alcance) {
    const float cerca = alcance * 0.002f;
    return cerca < 0.05f ? 0.05f : cerca;
}

float campoSpotGrados(float anguloCorteGrados) {
    // El cono abarca 2 * angulo; se agregan unos grados para el filtrado del
    // borde y se acota a un campo que la perspectiva pueda representar.
    float campo = 2.f * anguloCorteGrados + 4.f;
    if (campo < 2.f) campo = 2.f;
    if (campo > 170.f) campo = 170.f;
    return campo;
}

glm::mat4 matrizLuzSpot(const glm::vec3& posicion, const glm::vec3& direccion,
                        float anguloCorteGrados, float alcance) {
    const glm::vec3 dir = direccionUnitaria(direccion);
    const float campo = campoSpotGrados(anguloCorteGrados);
    const float cerca = planoCercanoLuz(alcance);
    float lejos = alcance;
    if (lejos <= cerca) lejos = cerca + 0.001f;
    return glm::perspective(glm::radians(campo), 1.f, cerca, lejos) *
           vistaLuz(posicion, dir);
}

void matricesCaraCubo(const glm::vec3& posicion, float alcance,
                      glm::mat4 salida[kCarasCuboLuz]) {
    // Direccion y "arriba" de cada cara segun la especificacion de cubemaps de
    // OpenGL (tabla 8.19 de la especificacion 3.3): las caras laterales usan
    // -Y como arriba y las verticales +Z / -Z.
    static const glm::vec3 kDirecciones[kCarasCuboLuz] = {
        {1.f, 0.f, 0.f}, {-1.f, 0.f, 0.f}, {0.f, 1.f, 0.f},
        {0.f, -1.f, 0.f}, {0.f, 0.f, 1.f}, {0.f, 0.f, -1.f}};
    static const glm::vec3 kArriba[kCarasCuboLuz] = {
        {0.f, -1.f, 0.f}, {0.f, -1.f, 0.f}, {0.f, 0.f, 1.f},
        {0.f, 0.f, -1.f}, {0.f, -1.f, 0.f}, {0.f, -1.f, 0.f}};

    const float cerca = planoCercanoLuz(alcance);
    float lejos = alcance;
    if (lejos <= cerca) lejos = cerca + 0.001f;
    const glm::mat4 proyeccion =
        glm::perspective(glm::radians(90.f), 1.f, cerca, lejos);
    for (int cara = 0; cara < kCarasCuboLuz; ++cara) {
        salida[cara] = proyeccion * glm::lookAt(posicion,
                                                posicion + kDirecciones[cara],
                                                kArriba[cara]);
    }
}
