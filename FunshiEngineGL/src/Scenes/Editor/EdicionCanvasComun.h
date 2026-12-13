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
#ifndef EDICION_CANVAS_COMUN_H
#define EDICION_CANVAS_COMUN_H

#include "../../Objetos/GameObject.h"
#include "../../UI/EdicionRectUI.h"
#include "funshi/escena/Componentes.h"

// Piezas que comparten las herramientas que editan un Canvas sobre la vista
// (en Pantalla y en la escena 3D).
namespace EdicionCanvasComun {

inline GeometriaUI geometriaDe(const funshi::escena::RectTransformUI& d) {
    GeometriaUI g;
    g.anclaMin = Vec2UI{d.anclaMin[0], d.anclaMin[1]};
    g.anclaMax = Vec2UI{d.anclaMax[0], d.anclaMax[1]};
    g.pivote = Vec2UI{d.pivote[0], d.pivote[1]};
    g.posicion = Vec2UI{d.posicion[0], d.posicion[1]};
    g.tamano = Vec2UI{d.tamano[0], d.tamano[1]};
    return g;
}

inline void escribir(const GeometriaUI& g, funshi::escena::RectTransformUI& d) {
    d.pivote[0] = g.pivote.x;
    d.pivote[1] = g.pivote.y;
    d.posicion[0] = g.posicion.x;
    d.posicion[1] = g.posicion.y;
    d.tamano[0] = g.tamano.x;
    d.tamano[1] = g.tamano.y;
}

inline bool iguales(const funshi::escena::RectTransformUI& a,
                    const funshi::escena::RectTransformUI& b) {
    for (int i = 0; i < 2; ++i) {
        if (a.anclaMin[i] != b.anclaMin[i] || a.anclaMax[i] != b.anclaMax[i] ||
            a.pivote[i] != b.pivote[i] || a.posicion[i] != b.posicion[i] ||
            a.tamano[i] != b.tamano[i])
            return false;
    }
    return true;
}

// Hijo directo de `ancestro` en el camino hacia `objeto`, o nulo si
// `ancestro` no contiene a `objeto`.
inline GameObject* hijoHacia(GameObject* ancestro, GameObject* objeto) {
    if (!ancestro || !objeto) return nullptr;
    int profundidad = 0;
    for (Entity* e = objeto; e && profundidad < 256; ++profundidad) {
        Entity* padre = e->getParentEntity();
        if (padre == ancestro) return dynamic_cast<GameObject*>(e);
        e = padre;
    }
    return nullptr;
}

// Elemento a elegir con un clic sobre `arriba` (el de mas arriba bajo el
// raton): el del mismo nivel que la seleccion, es decir el hijo del ancestro
// comun que lleva a `arriba`. Asi un clic sobre la etiqueta de un boton elige
// el boton y no el texto.
inline GameObject* elegirDelMismoNivel(GameObject* canvas, GameObject* seleccionado,
                                       GameObject* arriba) {
    GameObject* contexto = canvas;
    for (Entity* e = seleccionado; e; e = e->getParentEntity()) {
        auto* go = dynamic_cast<GameObject*>(e);
        if (go && (go == arriba || hijoHacia(go, arriba))) {
            contexto = go;
            break;
        }
        if (go == canvas) break;
    }
    GameObject* elegido = hijoHacia(contexto, arriba);
    return elegido ? elegido : arriba;
}

} // namespace EdicionCanvasComun

#endif // EDICION_CANVAS_COMUN_H
