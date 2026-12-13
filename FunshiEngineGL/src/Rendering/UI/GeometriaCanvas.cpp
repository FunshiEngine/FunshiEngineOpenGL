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
#include "GeometriaCanvas.h"

#include <algorithm>

#include "AtlasFuente.h"
#include "../../UI/EstiloWidgetUI.h"
#include "../../UI/SistemaUI.h"

namespace GeometriaCanvas {
namespace {

// Agrega quads al tramo del final si tiene el mismo estado, o abre uno nuevo.
class Constructor {
public:
    explicit Constructor(const PlanoCanvas& plano) : plano_(plano) {}

    void tramo(TipoTramo tipo, const std::string& ruta = std::string()) {
        if (!tramos_.empty() && tramos_.back().tipo == tipo &&
            tramos_.back().rutaTextura == ruta)
            return;
        Tramo t;
        t.tipo = tipo;
        t.rutaTextura = ruta;
        tramos_.push_back(std::move(t));
    }

    // Rectangulo en pixeles del Canvas con uv de la esquina de arriba a la
    // izquierda (u0, v0) a la de abajo a la derecha (u1, v1).
    void quad(float x0, float y0, float x1, float y1, float u0, float v0, float u1,
              float v1, const ColorUI& c) {
        if (c.a <= 0.0f || x1 <= x0 || y1 <= y0) return;
        const glm::vec3 a = plano_.punto(x0, y0);
        const glm::vec3 b = plano_.punto(x1, y0);
        const glm::vec3 d = plano_.punto(x1, y1);
        const glm::vec3 e = plano_.punto(x0, y1);
        vertice(a, u0, v0, c);
        vertice(b, u1, v0, c);
        vertice(d, u1, v1, c);
        vertice(a, u0, v0, c);
        vertice(d, u1, v1, c);
        vertice(e, u0, v1, c);
    }

    std::vector<Tramo> tomar() {
        tramos_.erase(std::remove_if(tramos_.begin(), tramos_.end(),
                                     [](const Tramo& t) { return t.vertices.empty(); }),
                      tramos_.end());
        return std::move(tramos_);
    }

private:
    void vertice(const glm::vec3& p, float u, float v, const ColorUI& c) {
        std::vector<float>& out = tramos_.back().vertices;
        out.insert(out.end(), {p.x, p.y, p.z, u, v, c.r, c.g, c.b, c.a});
    }

    const PlanoCanvas& plano_;
    std::vector<Tramo> tramos_;
};

ColorUI multiplicarAlfa(ColorUI c) {
    c.r = std::clamp(c.r, 0.0f, 1.0f);
    c.g = std::clamp(c.g, 0.0f, 1.0f);
    c.b = std::clamp(c.b, 0.0f, 1.0f);
    c.a = std::clamp(c.a, 0.0f, 1.0f);
    return c;
}

// Texto como en UIRenderer: el bloque se alinea en el rectangulo y cada
// linea arranca en el borde izquierdo del bloque.
void texto(Constructor& c, const AtlasFuente& atlas, const WidgetUI& w, const RectUI& r,
           bool esBoton) {
    if (w.texto.empty()) return;
    const float tamano = std::max(6.0f, w.tamanoTexto > 0.0f ? w.tamanoTexto : 18.0f);
    const float margen = EstiloWidgetUI::kMargenTexto;
    const float anchoAjuste = w.ajustarLinea ? std::max(1.0f, r.ancho - 2.0f * margen) : 0.0f;
    const std::vector<std::string> ls = lineas(w.texto, tamano, anchoAjuste, atlas);
    float anchoBloque = 0.0f;
    for (const std::string& l : ls) anchoBloque = std::max(anchoBloque, atlas.anchoTexto(l, tamano));
    const float altoBloque = tamano * static_cast<float>(ls.size());

    float x = 0.0f;
    if (esBoton) {
        x = r.x + (r.ancho - anchoBloque) * 0.5f;
        if (w.alineacionTexto == AlineacionTextoUI::Izquierda && w.ajustarLinea)
            x = r.x + margen;
        else if (w.alineacionTexto == AlineacionTextoUI::Derecha)
            x = r.x + r.ancho - margen - anchoBloque;
    } else {
        x = r.x + margen;
        if (w.alineacionTexto == AlineacionTextoUI::Centro)
            x = r.x + (r.ancho - anchoBloque) * 0.5f;
        else if (w.alineacionTexto == AlineacionTextoUI::Derecha)
            x = r.x + r.ancho - margen - anchoBloque;
    }
    const float y = (esBoton || w.centrarVertical) ? r.y + (r.alto - altoBloque) * 0.5f
                                                   : r.y + margen;

    const float escala = tamano / atlas.tamanoBase();
    const ColorUI color = multiplicarAlfa(w.colorTexto);
    c.tramo(TipoTramo::Texto);
    for (std::size_t n = 0; n < ls.size(); ++n) {
        float pluma = x;
        const float base = y + tamano * static_cast<float>(n) + atlas.ascenso() * escala;
        std::size_t i = 0;
        while (i < ls[n].size()) {
            const AtlasFuente::Glifo* g = atlas.glifo(AtlasFuente::siguienteCodigo(ls[n], i));
            if (!g) continue;
            if (g->visible) {
                c.quad(pluma + g->x0 * escala, base + g->y0 * escala, pluma + g->x1 * escala,
                       base + g->y1 * escala, g->u0, g->v0, g->u1, g->v1, color);
            }
            pluma += g->avance * escala;
        }
    }
}

// Imagen del proyecto: el cargador la deja volteada para OpenGL, asi que la
// fila de arriba de la imagen es v = 1.
void imagen(Constructor& c, const std::string& ruta, const RectUI& r, const ColorUI& color) {
    c.tramo(TipoTramo::Imagen, ruta);
    c.quad(r.x, r.y, r.x + r.ancho, r.y + r.alto, 0.0f, 1.0f, 1.0f, 0.0f,
           multiplicarAlfa(color));
}

void rectangulo(Constructor& c, const RectUI& r, const ColorUI& color) {
    c.tramo(TipoTramo::Color);
    c.quad(r.x, r.y, r.x + r.ancho, r.y + r.alto, 0.0f, 0.0f, 1.0f, 1.0f,
           multiplicarAlfa(color));
}

} // namespace

std::vector<std::string> lineas(const std::string& texto, float tamano, float anchoMaximo,
                                const AtlasFuente& atlas) {
    std::vector<std::string> salida;
    std::size_t inicio = 0;
    while (true) {
        const std::size_t salto = texto.find('\n', inicio);
        const std::string parrafo =
            texto.substr(inicio, salto == std::string::npos ? std::string::npos : salto - inicio);
        if (anchoMaximo <= 0.0f || atlas.anchoTexto(parrafo, tamano) <= anchoMaximo) {
            salida.push_back(parrafo);
        } else {
            // Palabra por palabra; una palabra mas larga que el ancho queda
            // sola en su linea.
            std::string linea;
            std::size_t i = 0;
            while (i < parrafo.size()) {
                std::size_t fin = parrafo.find(' ', i);
                if (fin == std::string::npos) fin = parrafo.size();
                const std::string palabra = parrafo.substr(i, fin - i);
                const std::string prueba = linea.empty() ? palabra : linea + " " + palabra;
                if (!linea.empty() && atlas.anchoTexto(prueba, tamano) > anchoMaximo) {
                    salida.push_back(linea);
                    linea = palabra;
                } else {
                    linea = prueba;
                }
                i = fin + 1;
            }
            salida.push_back(linea);
        }
        if (salto == std::string::npos) break;
        inicio = salto + 1;
    }
    return salida;
}

std::vector<Tramo> construir(const LienzoUI& lienzo, const SistemaUI* sistema,
                             const PlanoCanvas& plano, const AtlasFuente* atlas) {
    Constructor c(plano);
    const std::vector<WidgetUI>& widgets = lienzo.widgets();
    const std::vector<RectUI>& rects = lienzo.rectangulos();
    if (!plano.valido() || rects.size() != widgets.size()) return {};

    for (std::size_t i = 0; i < widgets.size(); ++i) {
        const WidgetUI& w = widgets[i];
        if (!w.visible) continue;
        const RectUI& r = rects[i];
        switch (w.tipo) {
        case TipoWidgetUI::Panel:
            rectangulo(c, r, w.color);
            break;
        case TipoWidgetUI::Imagen:
            if (!w.rutaTextura.empty()) imagen(c, w.rutaTextura, r, w.color);
            break;
        case TipoWidgetUI::Etiqueta:
            if (atlas && atlas->valido()) texto(c, *atlas, w, r, false);
            break;
        case TipoWidgetUI::Boton: {
            const bool sobre = sistema && sistema->sobreIndice(i);
            const bool pulsado = sistema && sistema->pulsadoIndice(i);
            const ColorUI fondo = EstiloWidgetUI::fondoBoton(w, sobre, pulsado);
            if (!w.rutaTextura.empty())
                imagen(c, w.rutaTextura, r, fondo);
            else
                rectangulo(c, r, fondo);
            if (atlas && atlas->valido()) texto(c, *atlas, w, r, true);
            break;
        }
        default:
            break;
        }
    }
    return c.tomar();
}

} // namespace GeometriaCanvas
