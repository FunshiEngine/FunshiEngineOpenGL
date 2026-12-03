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
#include "SceneRendererDetalle.h"

#include "../../Objetos/Componentes/Terreno/Terreno.h"

void SceneRenderer::dibujarTerrenos(const FrameContext& ctx, const float view[16],
                                    const float projection[16]) {
    terrenoRenderer_.iniciarFrame();
    ListaDE<GameObject*>* gameObjects = ctx.gameObjects;
    if (!gameObjects || gameObjects->isEmpty() || !meshRenderer_) return;

    Position<GameObject*>* pos = gameObjects->first();
    while (pos && pos->getElement()) {
        GameObject* object = pos->getElement();
        const Terreno* terreno =
            object->estaActivoEnJerarquia() ? object->getComponent<Terreno>() : nullptr;
        if (terreno && terreno->tieneDatos()) {
            if (Transform* transform = object->getGlobalTransform()) {
                float modelo[16];
                buildMatrixFromTransform(transform, modelo);
                terrenoRenderer_.dibujar(*terreno, modelo, view, projection, *meshRenderer_);
            }
        }
        pos = (pos != gameObjects->last()) ? gameObjects->next(pos) : nullptr;
    }
}
