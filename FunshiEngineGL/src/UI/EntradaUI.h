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
#ifndef ENTRADAUI_H
#define ENTRADAUI_H

#include <vector>

#include "TiposUI.h"

// Puntero individual (raton o dedo tactil) en pixeles de pantalla.
struct PunteroUI {
    int id = 0;
    Vec2UI posicion;
    bool pulsado = false;
    bool clic = false;
};

// Estado de entrada de punteros de un frame, en pixeles de pantalla. Lo produce
// el motor (leyendo ImGuiIO y los toques activos) y lo consume SistemaUI.
// Si `punteros` no esta vacio, SistemaUI evalua exclusivamente `punteros`
// (soporte multi-touch); si esta vacio, evalua el puntero unico legado.
struct EntradaUI {
    // Posicion del puntero en pixeles de pantalla.
    Vec2UI posicion;
    // Boton izquierdo mantenido pulsado.
    bool botonIzquierdo = false;
    // Flanco de pulsacion: true solo en el frame en el que el boton se acaba
    // de bajar.
    bool clicIzquierdo = false;
    // Lista opcional de punteros simultaneos (multi-touch).
    std::vector<PunteroUI> punteros;
};

#endif // ENTRADAUI_H
