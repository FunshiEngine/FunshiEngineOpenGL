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
#ifndef RENDERING_MALLAS_VISTACLUSTERES_H
#define RENDERING_MALLAS_VISTACLUSTERES_H

#include <glm/glm.hpp>

#include "../Escena/DescarteObjetos.h"

class GameObject;

namespace Rendering {

class OclusionHiZ;

// La camara de la pasada principal, para recortar por pedazos las mallas
// grandes (dibujado.clusteres). Fuera de esa pasada (sombras, miniaturas) no
// hay vista y las mallas se dibujan enteras.
struct VistaClusteres {
    Frustum frustum;
    glm::vec3 camara{0.0f};
    bool perspectiva = true;
    // De la camara hacia la escena (para la proyeccion ortografica).
    glm::vec3 direccionVista{0.0f, 0.0f, -1.0f};
    // Caras de atras descartadas en la pasada (dibujado.descarteCarasTraseras):
    // sin eso el cono de normales no sirve.
    bool carasTraseras = false;
    // Margen de precarga en el borde del frustum (0..1) y radio cercano (m)
    // alrededor de la camara cuyos clusteres se precargan para evitar clipping.
    float margenFrustum = 0.15f;
    float radioCercano = 2.5f;
    // Oclusion activa en este cuadro, o nulo. No se aplica al seleccionado.
    const OclusionHiZ* oclusion = nullptr;
    const GameObject* seleccionado = nullptr;
};

}  // namespace Rendering

#endif
