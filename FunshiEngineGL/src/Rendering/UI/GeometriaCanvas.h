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
#ifndef GEOMETRIA_CANVAS_H
#define GEOMETRIA_CANVAS_H

#include <string>
#include <vector>

#include "../../Scenes/Juego/PlanoCanvas.h"
#include "../../UI/LienzoUI.h"

class SistemaUI;
class AtlasFuente;

// Geometria de un Canvas en modo Camara o Mundo: los widgets ya colocados
// (LienzoUI) pasados a triangulos en el mundo. CPU puro, sin GL.
//
// Cada vertice tiene 9 floats: posicion (3), uv (2) y color RGBA (4), el
// mismo formato que el lote de particulas del backend. Los triangulos se
// agrupan en tramos que se dibujan seguidos con el mismo estado (color
// plano, una imagen o el texto del atlas), en el orden de los widgets.
namespace GeometriaCanvas {

constexpr int kFloatsPorVertice = 9;

enum class TipoTramo { Color, Imagen, Texto };

struct Tramo {
    TipoTramo tipo = TipoTramo::Color;
    // Ruta de la imagen (solo TipoTramo::Imagen).
    std::string rutaTextura;
    std::vector<float> vertices;

    std::size_t cantidadVertices() const { return vertices.size() / kFloatsPorVertice; }
};

// Arma los tramos del lienzo (que ya tiene su layout calculado) sobre el
// plano. `sistema` aporta el raton para el color de los botones (puede ser
// nulo). Sin atlas el texto no se dibuja.
std::vector<Tramo> construir(const LienzoUI& lienzo, const SistemaUI* sistema,
                             const PlanoCanvas& plano, const AtlasFuente* atlas);

// Lineas de un texto con ajuste de linea a `anchoMaximo` pixeles (0 = sin
// ajuste): corta en los espacios y en los saltos de linea.
std::vector<std::string> lineas(const std::string& texto, float tamano,
                                float anchoMaximo, const AtlasFuente& atlas);

} // namespace GeometriaCanvas

#endif // GEOMETRIA_CANVAS_H
