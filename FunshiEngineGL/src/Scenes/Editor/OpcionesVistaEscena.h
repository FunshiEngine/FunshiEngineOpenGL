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
#ifndef OPCIONESVISTAESCENA_H
#define OPCIONESVISTAESCENA_H

// Botones de la barra de la vista de escena: Sombreado|Malla elige como se
// dibujan los objetos y Grilla|Gizmos prenden o apagan las ayudas del editor.
// El estado vive en la escena y lo cambia la barra.
struct OpcionesVistaEscena {
    bool malla = false;   // false = Sombreado, true = Malla (aristas)
    bool grilla = true;   // grilla del piso
    bool gizmos = true;   // flechas para mover, guia de eje y marcadores
    bool estadisticas = false;  // recuadro de rendimiento sobre la vista
};

// Lo que dibuja la pasada principal con esas opciones. En Juego no hay ayudas
// del editor ni vista en malla, se elija lo que se elija. La malla tambien
// depende de que el backend pueda dibujar aristas (OpenGL ES no puede).
struct AyudasVistaEscena {
    bool grilla = false;
    bool gizmos = false;  // flechas, guia de eje y marcadores de luz/camara/collider
    bool malla = false;
};

inline AyudasVistaEscena resolverAyudasVistaEscena(const OpcionesVistaEscena& opciones,
                                                   bool modoJuego,
                                                   bool mallaDisponible) noexcept {
    AyudasVistaEscena ayudas;
    if (modoJuego) return ayudas;
    ayudas.grilla = opciones.grilla;
    ayudas.gizmos = opciones.gizmos;
    ayudas.malla = opciones.malla && mallaDisponible;
    return ayudas;
}

#endif  // OPCIONESVISTAESCENA_H
