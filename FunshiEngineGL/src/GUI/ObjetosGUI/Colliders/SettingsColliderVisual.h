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
#ifndef SETTINGS_COLLIDER_VISUAL_H
#define SETTINGS_COLLIDER_VISUAL_H

#include "../../../Localizacion/Localizacion.h"
#include "../../../Objetos/Componentes/Colliders/Collider.h"
#include "../../Widgets/Widgets.h"

namespace SettingsColliderVisual {

// Controles visuales compartidos por todos los componentes que dibujan un
// collider: visibilidad persistente y color RGBA propio opcional.
inline void dibujar(Collider* collider) {
    if (!collider) return;
    using Localizacion::Texto;
    using Localizacion::tr;

    bool visible = collider->estaVisibleEnEscena();
    if (Widgets::casilla(tr(Texto::VisibleEnEscena), &visible)) {
        collider->setVisibleEnEscena(visible);
    }

    bool colorPropio = collider->tieneColorPersonalizado();
    if (Widgets::casilla(tr(Texto::ColorPersonalizadoCollider), &colorPropio)) {
        collider->setColorPersonalizado(colorPropio);
    }
    if (colorPropio) {
        const float* actual = collider->getColor();
        float rgba[4] = {actual[0], actual[1], actual[2], actual[3]};
        const Widgets::Edicion e =
            Widgets::campoColor4(tr(Texto::ColorCollider), rgba);
        if (e.cambio) {
            collider->setColor(rgba[0], rgba[1], rgba[2], rgba[3]);
        }
    }
}

}  // namespace SettingsColliderVisual

#endif  // SETTINGS_COLLIDER_VISUAL_H
