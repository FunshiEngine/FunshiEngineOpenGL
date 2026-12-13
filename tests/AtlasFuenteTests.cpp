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
// Pruebas headless del atlas de la fuente y de la geometria del Canvas en
// modo Camara y Mundo: glifos del atlas, ancho del texto, lectura de UTF-8,
// cortes de linea y los triangulos que se arman sobre el plano.
#include <cmath>
#include <iostream>
#include <string>

#include <glm/glm.hpp>

#include "../FunshiEngineGL/src/Rendering/UI/AtlasFuente.h"
#include "../FunshiEngineGL/src/Rendering/UI/GeometriaCanvas.h"
#include "../FunshiEngineGL/src/Scenes/Juego/PlanoCanvas.h"
#include "../FunshiEngineGL/src/UI/LienzoUI.h"

#ifndef FUNSHI_FUENTES_DIR
#define FUNSHI_FUENTES_DIR "Fuentes"
#endif

static int total = 0;
static int fallos = 0;

#define CHECK(cond, msg)                                                       \
    do {                                                                       \
        ++total;                                                               \
        if (!(cond)) {                                                         \
            ++fallos;                                                          \
            std::cout << "  [FALLO] " << msg << " (linea " << __LINE__ << ")"  \
                      << std::endl;                                            \
        }                                                                      \
    } while (0)

namespace {

bool cerca(float a, float b, float tol = 0.001f) { return std::fabs(a - b) < tol; }

bool glifoBien(const AtlasFuente::Glifo* g) {
    return g && g->visible && g->avance > 0.0f && g->u0 >= 0.0f && g->u1 <= 1.0f &&
           g->v0 >= 0.0f && g->v1 <= 1.0f && g->u1 > g->u0 && g->v1 > g->v0 &&
           g->x1 > g->x0 && g->y1 > g->y0;
}

void glifos(const AtlasFuente& atlas) {
    CHECK(atlas.ancho() == 1024, "el atlas mide 1024 de ancho");
    CHECK(atlas.alto() >= 64 && (atlas.alto() & (atlas.alto() - 1)) == 0,
          "el alto es potencia de dos");
    CHECK(static_cast<int>(atlas.pixeles().size()) == atlas.ancho() * atlas.alto(),
          "un byte por pixel");

    int malos = 0;
    for (std::uint32_t c = 0x21; c <= 0x7E; ++c)
        if (!glifoBien(atlas.glifo(c))) ++malos;
    CHECK(malos == 0, "todo el ASCII imprimible tiene su caja en el atlas");
    malos = 0;
    for (std::uint32_t c = 0xA1; c <= 0xFF; ++c) {
        if (c == 0xAD) continue;  // guion opcional: no se ve
        if (!glifoBien(atlas.glifo(c))) ++malos;
    }
    CHECK(malos == 0, "el Latin-1 (tildes, enie, signos) tiene su caja");
    CHECK(glifoBien(atlas.glifo(0x20AC)), "el signo del euro");

    const AtlasFuente::Glifo* espacio = atlas.glifo(' ');
    CHECK(espacio && !espacio->visible && espacio->avance > 0.0f,
          "el espacio avanza sin dibujar");
    CHECK(atlas.glifo(0x4E2D) == atlas.glifo('?'),
          "un caracter que no esta en el atlas se muestra como signo de pregunta");
}

void anchoDelTexto(const AtlasFuente& atlas) {
    float suma = 0.0f;
    for (char c : std::string("Hola")) suma += atlas.glifo(static_cast<unsigned char>(c))->avance;
    const float escala = 24.0f / atlas.tamanoBase();
    CHECK(cerca(atlas.anchoTexto("Hola", 24.0f), suma * escala),
          "el ancho es la suma de los avances a la escala del tamano");
    CHECK(cerca(atlas.anchoTexto("Hola", 48.0f), 2.0f * atlas.anchoTexto("Hola", 24.0f)),
          "el doble de tamano mide el doble");
    CHECK(cerca(atlas.anchoTexto("ab\ncdef", 24.0f), atlas.anchoTexto("ab", 24.0f)),
          "el ancho es el de la primera linea");
}

void utf8() {
    const std::string texto = "a\xC3\xB1\xE2\x82\xAC";  // a, enie, euro
    std::size_t i = 0;
    CHECK(AtlasFuente::siguienteCodigo(texto, i) == 'a' && i == 1, "ASCII");
    CHECK(AtlasFuente::siguienteCodigo(texto, i) == 0xF1 && i == 3, "dos bytes");
    CHECK(AtlasFuente::siguienteCodigo(texto, i) == 0x20AC && i == 6, "tres bytes");

    const std::string cortado = "\xE2\x82";
    i = 0;
    CHECK(AtlasFuente::siguienteCodigo(cortado, i) == 0xFFFD && i == cortado.size(),
          "una secuencia cortada no lee fuera del texto");
}

void lineas(const AtlasFuente& atlas) {
    const auto dos = GeometriaCanvas::lineas("a\nb", 20.0f, 1000.0f, atlas);
    CHECK(dos.size() == 2 && dos[0] == "a" && dos[1] == "b", "el salto de linea parte");
    const float palabra = atlas.anchoTexto("mundo", 20.0f);
    const auto partidas = GeometriaCanvas::lineas("hola mundo", 20.0f, palabra * 1.2f, atlas);
    CHECK(partidas.size() == 2 && partidas[0] == "hola" && partidas[1] == "mundo",
          "sin lugar, la palabra pasa a la linea siguiente");
    const auto una = GeometriaCanvas::lineas("hola mundo", 20.0f, 0.0f, atlas);
    CHECK(una.size() == 1, "sin ancho maximo no se corta");
}

void geometria(const AtlasFuente& atlas) {
    const PlanoCanvas plano = PlanoCanvasUtil::deMundo(glm::mat4(1.0f), 200.0f, 100.0f, 100.0f);

    LienzoUI lienzo;
    WidgetUI panel;
    panel.id = "fondo";
    panel.tipo = TipoWidgetUI::Panel;
    panel.tamano = Vec2UI{100.0f, 50.0f};
    panel.color = ColorUI{1.0f, 0.0f, 0.0f, 1.0f};
    lienzo.agregar(panel);
    WidgetUI etiqueta;
    etiqueta.id = "texto";
    etiqueta.tipo = TipoWidgetUI::Etiqueta;
    etiqueta.texto = "Hi";
    etiqueta.color = ColorUI{0.0f, 0.0f, 0.0f, 0.0f};
    lienzo.agregar(etiqueta);
    lienzo.layout(200.0f, 100.0f);

    const auto tramos = GeometriaCanvas::construir(lienzo, nullptr, plano, &atlas);
    CHECK(tramos.size() == 2, "un tramo de color y uno de texto");
    if (tramos.size() != 2) return;
    CHECK(tramos[0].tipo == GeometriaCanvas::TipoTramo::Color &&
              tramos[0].cantidadVertices() == 6,
          "el panel son dos triangulos");
    const float* v = tramos[0].vertices.data();
    const glm::vec3 esquina = plano.punto(0.0f, 0.0f);
    CHECK(cerca(v[0], esquina.x) && cerca(v[1], esquina.y) && cerca(v[2], esquina.z),
          "el primer vertice cae en la esquina del panel sobre el plano");
    CHECK(cerca(v[5], 1.0f) && cerca(v[6], 0.0f) && cerca(v[8], 1.0f),
          "lleva el color del panel");
    CHECK(tramos[1].tipo == GeometriaCanvas::TipoTramo::Texto &&
              tramos[1].cantidadVertices() == 12,
          "dos letras, dos quads");

    const auto sinAtlas = GeometriaCanvas::construir(lienzo, nullptr, plano, nullptr);
    CHECK(sinAtlas.size() == 1, "sin fuente el texto no se arma y el resto si");
}

} // namespace

int main() {
    AtlasFuente atlas;
    const std::string ruta = std::string(FUNSHI_FUENTES_DIR) + "/NotoSans-Regular.ttf";
    CHECK(atlas.cargar(ruta), "carga la fuente del motor");
    CHECK(!AtlasFuente().cargar(ruta + ".no-existe"), "una ruta que no existe falla");
    utf8();
    if (atlas.valido()) {
        glifos(atlas);
        anchoDelTexto(atlas);
        lineas(atlas);
        geometria(atlas);
    }
    if (fallos == 0) {
        std::cout << "OK: " << total << " comprobaciones" << std::endl;
        return 0;
    }
    std::cout << "FALLOS: " << fallos << " de " << total << std::endl;
    return 1;
}
