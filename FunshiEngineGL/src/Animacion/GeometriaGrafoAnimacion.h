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
#ifndef ANIMACION_GEOMETRIA_GRAFO_ANIMACION_H
#define ANIMACION_GEOMETRIA_GRAFO_ANIMACION_H

#include <vector>

#include "GrafoAnimacion.h"

namespace GeometriaGrafoAnimacion {

struct Vec2Anim {
    float x = 0.0f;
    float y = 0.0f;
};

struct RectNodoAnim {
    int id = 0;
    float minX = 0.0f;
    float minY = 0.0f;
    float maxX = 0.0f;
    float maxY = 0.0f;

    Vec2Anim centro() const noexcept {
        return {(minX + maxX) * 0.5f, (minY + maxY) * 0.5f};
    }
};

struct GeometriaArcoAnim {
    int transicionId = 0;
    int desdeId = 0;
    int haciaId = 0;
    Vec2Anim pIni;
    Vec2Anim control;
    Vec2Anim pFin;
    Vec2Anim puntoMedio;
    Vec2Anim medioCentros;
    Vec2Anim tangenteMedio;
    Vec2Anim tangenteFin;
    bool controlManual = false;
};

// Intersecta el rayo desde el centro del rectangulo hacia el punto objetivo y
// devuelve el punto de anclaje sobre el borde del rectangulo.
Vec2Anim anclajeBordeRect(const RectNodoAnim& rect, Vec2Anim objetivo) noexcept;

// Evalua una curva Bezier cuadratica (p0, q, p2) en t en [0, 1].
Vec2Anim evaluarCuadratica(Vec2Anim p0, Vec2Anim q, Vec2Anim p2,
                           float t) noexcept;

// Distancia euclidiana minima de un punto a un segmento.
float distanciaPuntoSegmento(Vec2Anim p, Vec2Anim a, Vec2Anim b) noexcept;

// Detecta el puerto de salida bajo el puntero en coordenadas de pantalla con
// area tolerante compensada por zoom y z-order inverso.
int hitPuertoSalida(const std::vector<RectNodoAnim>& nodosPantalla,
                    float mouseX, float mouseY, float zoom) noexcept;

// Busca el nodo destino mas adecuado al conectar una transicion: prioriza el
// interior directo del nodo, luego el margen magnetico ampliado y la zona
// completa alrededor del puerto de entrada izquierdo.
int buscarDestinoTransicion(const std::vector<RectNodoAnim>& nodosPantalla,
                            int desdeId, float mouseX, float mouseY, float zoom,
                            bool permitirAutoTransicion = false) noexcept;

// Calcula la geometria en coordenadas de mundo de todas las transiciones del
// grafo con separacion automatica para pares bidireccionales, paralelos y
// auto-transiciones, o usando el desplazamiento manual persistido.
std::vector<GeometriaArcoAnim> calcularGeometriasTransiciones(
    const GrafoAnimacion& grafo, float anchoNodo, float altoNodo,
    float anchoAny, float altoAny);

// Calcula el desplazamiento (controlOffsetX, controlOffsetY) respecto a
// medioCentros para que el punto medio de la curva cuadratica (t = 0.5)
// pase por puntoMedioObjetivoMundo tras reanclar los bordes.
void calcularOffsetDesdePuntoMedio(const RectNodoAnim& rectA,
                                   const RectNodoAnim& rectB,
                                   Vec2Anim puntoMedioObjetivoMundo,
                                   float& outOffsetX,
                                   float& outOffsetY) noexcept;

// Selecciona la transicion cuya curva en pantalla esta a menor distancia del
// puntero por debajo de umbralPx, o 0 si ninguna cae dentro del umbral.
int hitTransicionPantalla(const std::vector<GeometriaArcoAnim>& arcosMundo,
                          float origenX, float origenY, float zoom,
                          float mouseX, float mouseY,
                          float umbralPx = 10.0f) noexcept;

} // namespace GeometriaGrafoAnimacion

#endif // ANIMACION_GEOMETRIA_GRAFO_ANIMACION_H
