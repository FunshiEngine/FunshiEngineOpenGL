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
#ifndef PLANO_CANVAS_H
#define PLANO_CANVAS_H

#include <glm/glm.hpp>

// Donde cae en el mundo un Canvas en modo Camara o Mundo. Matematica pura
// (solo glm): la usan el dibujo, el raton y el editor, y se prueba sin GL.
//
// El Canvas se coloca igual que en Pantalla, en una superficie de `ancho` x
// `alto` pixeles con el origen arriba a la izquierda y la Y hacia abajo. El
// plano dice a que punto del mundo va cada pixel.
struct PlanoCanvas {
    // Punto del mundo del pixel (0, 0): la esquina de arriba a la izquierda.
    glm::vec3 origen{0.0f};
    // Lo que avanza en el mundo un pixel hacia la derecha y uno hacia abajo.
    glm::vec3 ejeX{0.01f, 0.0f, 0.0f};
    glm::vec3 ejeY{0.0f, -0.01f, 0.0f};
    // Tamano de la superficie en pixeles.
    float ancho = 0.0f;
    float alto = 0.0f;

    // Punto del mundo del pixel (x, y).
    glm::vec3 punto(float x, float y) const { return origen + ejeX * x + ejeY * y; }
    glm::vec3 centro() const { return punto(ancho * 0.5f, alto * 0.5f); }
    // Normal del lado desde el que el Canvas se lee bien (hacia quien lo mira).
    glm::vec3 normal() const;
    bool valido() const;
};

namespace PlanoCanvasUtil {

// Ancho y alto en unidades de mundo del corte del frustum a `distancia` de la
// camara. En perspectiva `fovGrados` es el campo vertical; en ortografica el
// alto es el doble de `mediaAlturaOrto` y no depende de la distancia.
void tamanoPlanoCamara(bool ortografica, float fovGrados, float mediaAlturaOrto,
                       float aspecto, float distancia, float& ancho, float& alto);

// Plano de un Canvas en modo Camara: delante de la camara con esa matriz de
// vista, a `distancia`, llenando el frustum. `anchoPx` x `altoPx` es la
// superficie en pixeles (la de la vista de la camara).
PlanoCanvas deCamara(const glm::mat4& vista, bool ortografica, float fovGrados,
                     float mediaAlturaOrto, float aspecto, float distancia,
                     float anchoPx, float altoPx);

// Plano de un Canvas en modo Mundo: en el plano XY local del objeto, centrado
// en su origen y mirando hacia +Z local. `pixelesPorUnidad` pixeles de
// referencia ocupan una unidad de mundo (antes de la escala del objeto).
PlanoCanvas deMundo(const glm::mat4& modelo, float anchoPx, float altoPx,
                    float pixelesPorUnidad);

// Corte de un rayo con el plano. Devuelve false si el rayo es paralelo, si
// corta por detras de su origen o si el punto cae fuera del rectangulo. En
// `x`, `y` deja el pixel y en `t` la distancia desde el origen del rayo (la
// direccion tiene que ser unitaria).
bool cortar(const PlanoCanvas& plano, const glm::vec3& origenRayo,
            const glm::vec3& direccionRayo, float& x, float& y, float& t);

// Pixel del plano mas cercano a un punto del mundo (lo proyecta sobre el
// plano). Sirve para mover un elemento con el raton.
void pixelDe(const PlanoCanvas& plano, const glm::vec3& punto, float& x, float& y);

} // namespace PlanoCanvasUtil

#endif // PLANO_CANVAS_H
