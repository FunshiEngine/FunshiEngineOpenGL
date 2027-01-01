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

#include <glm/glm.hpp>

#include "../../Objetos/Componentes/Interfaz/CanvasUI.h"
#include "../../Scenes/Juego/Canvas3D.h"
#include "../../Scenes/Juego/RecolectorCanvas.h"
#include "../Lineas/LineBuilder.h"
#include "../UI/GeometriaCanvas.h"

namespace {

// Contorno de un rectangulo del Canvas, apenas separado del plano hacia el
// ojo para que la linea no se pelee con la profundidad del propio Canvas.
void agregarRect(LineBuilder& builder, const PlanoCanvas& plano, float x, float y,
                 float w, float h, const glm::vec3& ojo, const float color[4]) {
    const glm::vec3 esquinas[4] = {plano.punto(x, y), plano.punto(x + w, y),
                                   plano.punto(x + w, y + h), plano.punto(x, y + h)};
    float puntos[12];
    for (int i = 0; i < 4; ++i) {
        const glm::vec3 p = esquinas[i] + (ojo - esquinas[i]) * 0.002f;
        puntos[i * 3 + 0] = p.x;
        puntos[i * 3 + 1] = p.y;
        puntos[i * 3 + 2] = p.z;
    }
    builder.agregarPolilinea(puntos, 4, true, color);
}

} // namespace

void SceneRenderer::dibujarCanvas3D(const FrameContext& ctx, const float view[16],
                                    const float projection[16],
                                    GameObject* camaraOjo, int viewportAncho,
                                    int viewportAlto, bool esPasadaPrincipal) {
    if (!ctx.gameObjects || viewportAncho <= 0 || viewportAlto <= 0) return;
    const std::vector<GameObject*> canvases =
        Canvas3D::recolectar(ctx.gameObjects, ctx.registro);
    if (canvases.empty()) return;

    const float anchoVista = static_cast<float>(viewportAncho);
    const float altoVista = static_cast<float>(viewportAlto);
    const glm::vec3 ojo(
        -(view[0] * view[12] + view[1] * view[13] + view[2] * view[14]),
        -(view[4] * view[12] + view[5] * view[13] + view[6] * view[14]),
        -(view[8] * view[12] + view[9] * view[13] + view[10] * view[14]));

    struct Visible {
        GameObject* objeto;
        PlanoCanvas plano;
        float distancia;
    };
    std::vector<Visible> visibles;
    visibles.reserve(canvases.size());
    for (GameObject* objeto : canvases) {
        PlanoCanvas plano;
        if (Canvas3D::modoDe(*objeto) == Canvas3D::Camara) {
            // Un Canvas de camara solo lo ve su camara; el editor lo muestra
            // tambien en su vista, delante de esa camara, para poder armarlo.
            GameObject* camara =
                Canvas3D::camaraDe(*objeto, ctx.gameObjects, ctx.camaraJuego);
            if (!camara) continue;
            const bool desdeSuCamara = camaraOjo == camara;
            const bool enEditor = ctx.vistaEditor && esPasadaPrincipal;
            if (!desdeSuCamara && !enEditor) continue;
            if (!Canvas3D::plano(*objeto, camara, anchoVista, altoVista, plano))
                continue;
        } else if (!Canvas3D::plano(*objeto, nullptr, anchoVista, altoVista, plano)) {
            continue;
        }
        visibles.push_back({objeto, plano, glm::length(plano.centro() - ojo)});
    }
    if (visibles.empty()) return;

    // Del mas lejano al mas cercano: con mezcla y sin escribir profundidad,
    // el de adelante tiene que dibujarse ultimo.
    std::stable_sort(visibles.begin(), visibles.end(),
                     [](const Visible& a, const Visible& b) {
                         return a.distancia > b.distancia;
                     });

    const AtlasFuente* atlas = canvasRenderer3D_.atlas();
    for (const Visible& v : visibles) {
        Canvas* canvas = v.objeto->getComponent<Canvas>();
        if (!canvas) continue;
        // El lienzo se arma con el tamano de la superficie del Canvas; los
        // indices de los widgets son los mismos que usa su SistemaUI.
        float ancho = 0.0f;
        float alto = 0.0f;
        Canvas3D::tamano(*v.objeto, anchoVista, altoVista, ancho, alto);
        LienzoUI lienzo;
        RecolectorCanvas::construir(*v.objeto, ancho, alto, lienzo);
        lienzo.layout(ancho, alto);
        const std::vector<GeometriaCanvas::Tramo> tramos =
            GeometriaCanvas::construir(lienzo, &canvas->sistema(), v.plano, atlas);
        canvasRenderer3D_.dibujar(v.objeto, camaraOjo, tramos, view, projection);
    }

    // Editor: contorno del Canvas seleccionado (o del que tiene el elemento
    // seleccionado) y, mas marcado, el del elemento.
    if (!esPasadaPrincipal || !ctx.vistaEditor || !ctx.mostrarVisualesDepuracion ||
        !ctx.selectedObject) {
        return;
    }
    GameObject* raiz = RecolectorCanvas::canvasRaiz(*ctx.selectedObject);
    if (!raiz) return;
    for (const Visible& v : visibles) {
        if (v.objeto != raiz) continue;
        const float colorCanvas[4] = {0.85f, 0.85f, 0.85f, 0.6f};
        float colorElemento[4] = {0.26f, 0.59f, 0.98f, 1.0f};
        if (ctx.apariencia) {
            colorElemento[0] = ctx.apariencia->acento[0];
            colorElemento[1] = ctx.apariencia->acento[1];
            colorElemento[2] = ctx.apariencia->acento[2];
        }
        LineBuilder builder;
        agregarRect(builder, v.plano, 0.0f, 0.0f, v.plano.ancho, v.plano.alto, ojo,
                    colorCanvas);
        if (ctx.selectedObject != raiz) {
            for (const RecolectorCanvas::ElementoCanvas& e :
                 RecolectorCanvas::resolver(*raiz, v.plano.ancho, v.plano.alto)) {
                if (e.objeto != ctx.selectedObject) continue;
                agregarRect(builder, v.plano, e.rect.x, e.rect.y, e.rect.ancho,
                            e.rect.alto, ojo, colorElemento);
                break;
            }
        }
        const float identidad[16] = {1, 0, 0, 0, 0, 1, 0, 0,
                                     0, 0, 1, 0, 0, 0, 0, 1};
        lineRenderer().dibujar(builder, marcadoresBatch_, identidad, 1.5f);
        break;
    }
}
