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
#ifndef VISTAESCENA_H
#define VISTAESCENA_H

// Zona de la pantalla donde se ve la escena 3D: el panel "Scene view" del
// editor o la ventana entera (GUI oculta). Las herramientas que trabajan con
// el mouse sobre la escena (pinceles de tiles y de terreno) la necesitan para
// llevar el mouse a la camara y para saber si el mouse es de la escena o de
// una ventana del editor.
struct VistaEscena {
    float x = 0.f;
    float y = 0.f;
    float ancho = 0.f;
    float alto = 0.f;
    // El mouse esta sobre la escena: dentro del panel (si la escena se ve en
    // el panel) o fuera de toda ventana del editor (pantalla completa).
    bool mouseEncima = false;

    bool valida() const noexcept { return ancho > 1.f && alto > 1.f; }
    float aspecto() const noexcept { return ancho / alto; }
};

#endif  // VISTAESCENA_H
