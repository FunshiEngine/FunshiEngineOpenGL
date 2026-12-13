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
#ifndef LAYOUTCANVAS_H
#define LAYOUTCANVAS_H

#include "TiposUI.h"

// Colocacion de los elementos de un Canvas. Logica pura: no usa OpenGL, glm
// ni ImGui.
//
// Cada elemento tiene un rectangulo definido respecto al de su padre (el
// canvas entero o el elemento que lo contiene). Las coordenadas son de
// pantalla: el origen arriba a la izquierda y la Y crece hacia abajo.

// Geometria de un elemento.
//  - anclaMin y anclaMax: fracciones (0..1) del rectangulo del padre. Si son
//    iguales en un eje, el elemento cuelga de ese punto con un tamano fijo; si
//    son distintas, se estira entre las dos y `tamano` se suma a ese tramo
//    (un valor negativo deja margen).
//  - pivote: punto del propio elemento (0..1) que se coloca en el punto de
//    referencia; tambien es el centro de crecimiento al cambiar el tamano.
//  - posicion: desplazamiento del pivote respecto al punto de referencia, en
//    pixeles de la resolucion de referencia.
//  - tamano: ancho y alto en pixeles de la resolucion de referencia (o lo que
//    se suma al tramo estirado).
struct GeometriaUI {
    Vec2UI anclaMin{0.5f, 0.5f};
    Vec2UI anclaMax{0.5f, 0.5f};
    Vec2UI pivote{0.5f, 0.5f};
    Vec2UI posicion{0.0f, 0.0f};
    Vec2UI tamano{160.0f, 40.0f};
};

// Rectangulo en pantalla del elemento dentro de `padre`. `escala` pasa los
// pixeles de referencia a pixeles de pantalla (ver EscaladoCanvas). El ancho y
// el alto nunca quedan negativos.
RectUI resolverRectUI(const GeometriaUI& geometria, const RectUI& padre,
                      float escala);

// Como el Canvas adapta la resolucion de referencia a la pantalla.
enum class ModoEscaladoUI : unsigned char {
    // Un pixel de referencia es `factorFijo` pixeles de pantalla.
    PixelesConstantes = 0,
    // La escala sigue al tamano de la pantalla respecto a la referencia.
    EscalarConPantalla = 1
};

struct EscaladoCanvas {
    ModoEscaladoUI modo = ModoEscaladoUI::EscalarConPantalla;
    float referenciaAncho = 1920.0f;
    float referenciaAlto = 1080.0f;
    // Con EscalarConPantalla: 0 sigue al ancho, 1 al alto y lo de en medio
    // mezcla los dos (en escala logaritmica, como Unity).
    float mezcla = 0.5f;
    // Con PixelesConstantes.
    float factorFijo = 1.0f;

    // Factor por el que se multiplican los pixeles de referencia en una
    // pantalla de ese tamano. Siempre positivo.
    float factor(float anchoPantalla, float altoPantalla) const;
};

#endif // LAYOUTCANVAS_H
