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

#include "../../Objetos/Componentes/Efectos/EfectoPantalla.h"
#include "../Efectos/ResolucionEfectos.h"

// Efectos de pantalla de componente: junta los EfectoPantalla activos de la
// escena con su matriz de mundo y los resuelve para la camara que dibuja.
std::vector<Rendering::EfectoResuelto> SceneRenderer::resolverEfectosComponentes(
    const FrameContext& ctx, GameObject* camaraObjeto, CameraComponent* camara) {
    std::vector<Rendering::FuenteEfecto> fuentes;
    if (!ctx.gameObjects || ctx.gameObjects->isEmpty() || !camara) return {};

    Position<GameObject*>* pos = ctx.gameObjects->first();
    while (pos && pos->getElement()) {
        GameObject* objeto = pos->getElement();
        pos = (pos != ctx.gameObjects->last()) ? ctx.gameObjects->next(pos) : nullptr;
        if (!objeto->estaActivoEnJerarquia()) continue;
        ListaDE<Component*>* componentes = objeto->getComponents();
        if (!componentes || componentes->isEmpty()) continue;
        float mundo[16];
        bool conMundo = false;
        Position<Component*>* pc = componentes->first();
        while (pc) {
            auto* efecto = dynamic_cast<EfectoPantalla*>(pc->getElement());
            pc = (pc != componentes->last()) ? componentes->next(pc) : nullptr;
            if (!efecto) continue;
            if (!conMundo) {
                Transform* t = objeto->getComponent<Transform>();
                if (t) buildMatrixFromTransform(t, mundo);
                else
                    for (int i = 0; i < 16; ++i) mundo[i] = (i % 5 == 0) ? 1.f : 0.f;
                conMundo = true;
            }
            Rendering::FuenteEfecto f;
            f.datos = &efecto->datos();
            f.mundo = glm::make_mat4(mundo);
            f.peso = &efecto->peso;
            f.pesoIniciado = &efecto->pesoIniciado;
            f.tiempoVisible = &efecto->tiempoVisible;
            fuentes.push_back(f);
        }
    }
    if (fuentes.empty()) return {};

    // Posicion de la camara desde su matriz de vista: ojo = -(R^T * t).
    float view[16];
    camara->getViewMatrix(view);
    Rendering::VistaEfectos vista;
    vista.posicionCamara = glm::vec3(
        -(view[0] * view[12] + view[1] * view[13] + view[2] * view[14]),
        -(view[4] * view[12] + view[5] * view[13] + view[6] * view[14]),
        -(view[8] * view[12] + view[9] * view[13] + view[10] * view[14]));
    // En el editor, los efectos fijos en una camara se ven si nombran a la
    // camara del juego.
    GameObject* nombrada = ctx.vistaEditor ? ctx.camaraJuego : camaraObjeto;
    if (nombrada) vista.camara = nombrada->inputName;
    vista.vistaEditor = ctx.vistaEditor;
    vista.dt = ctx.deltaTime;
    return Rendering::resolverEfectos(fuentes, vista);
}
