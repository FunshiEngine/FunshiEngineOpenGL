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
#ifndef EDICIONRECTUI_H
#define EDICIONRECTUI_H

#include "LayoutCanvas.h"

// Edicion con el raton del rectangulo de un elemento de Canvas. Logica pura:
// cada funcion parte de la geometria que tenia el elemento al empezar el
// arrastre y del desplazamiento total del raton, asi el resultado no acumula
// errores de redondeo cuadro a cuadro.
//
// Los desplazamientos van en pixeles de pantalla del Canvas (los mismos del
// rectangulo resuelto) y `escala` es el factor del Canvas que pasa los pixeles
// de referencia a esos pixeles.

// Marco donde se ve una pantalla de `anchoPantalla` x `altoPantalla` dentro de
// una vista: lo mas grande que entra dejando `margen` pixeles alrededor y
// centrado. `escala` pasa pixeles de la pantalla a pixeles de la vista.
struct MarcoPantallaUI {
    float x = 0.0f;
    float y = 0.0f;
    float escala = 1.0f;
};

MarcoPantallaUI encuadrarPantalla(const RectUI& vista, float anchoPantalla,
                                  float altoPantalla, float margen);

// Mueve el elemento `dx`, `dy` pixeles.
GeometriaUI moverRectUI(const GeometriaUI& inicial, float dx, float dy,
                        float escala);

// Lado del rectangulo que arrastra un asa, por eje: -1 el borde de inicio
// (izquierdo o de arriba), 1 el de fin y 0 ninguno.
struct LadosAsaUI {
    int x = 0;
    int y = 0;
};

// Arrastra los bordes del asa `dx`, `dy` pixeles. El borde opuesto queda
// quieto y el lado no baja de `minimo` pixeles. `rectInicial` es el
// rectangulo resuelto al empezar.
GeometriaUI redimensionarRectUI(const GeometriaUI& inicial,
                                const RectUI& rectInicial, LadosAsaUI lados,
                                float dx, float dy, float escala,
                                float minimo = 1.0f);

// Lleva el pivote al punto (`px`, `py`) de la pantalla sin mover el
// rectangulo. El pivote queda dentro del rectangulo (0..1).
GeometriaUI moverPivoteUI(const GeometriaUI& inicial, const RectUI& rectInicial,
                          const RectUI& padre, float px, float py,
                          float escala);

#endif // EDICIONRECTUI_H
