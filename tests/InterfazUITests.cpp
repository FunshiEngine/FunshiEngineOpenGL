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
// Pruebas headless de la interfaz de juego nativa: la colocacion de los widgets
// en pantalla (los nueve anclajes), la busqueda por identificador, el cambio
// de texto y de visibilidad, y el estado de interaccion con el raton (sobre
// que widget esta, cual se pulso y el flanco de pulsacion).
//
// El modulo es CPU puro (no usa OpenGL, glm ni ImGui), asi que la suite corre
// tambien en el build sin motor.

#include <cmath>
#include <iostream>
#include <string>
#include <vector>

#include "../FunshiEngineGL/src/UI/EdicionRectUI.h"
#include "../FunshiEngineGL/src/UI/EntradaUI.h"
#include "../FunshiEngineGL/src/UI/LayoutCanvas.h"
#include "../FunshiEngineGL/src/UI/LienzoUI.h"
#include "../FunshiEngineGL/src/UI/SistemaUI.h"

namespace {

int total = 0;
int fallos = 0;

#define CHECK(cond, msg)                                                      \
    do {                                                                      \
        ++total;                                                              \
        if (!(cond)) {                                                        \
            ++fallos;                                                         \
            std::cout << "  [FALLO] " << msg << " (linea " << __LINE__ << ")" \
                      << std::endl;                                           \
        }                                                                     \
    } while (0)

constexpr float kAncho = 800.0f;
constexpr float kAlto = 600.0f;

WidgetUI widgetBoton(const std::string& id, AnclaUI ancla, float x, float y) {
    WidgetUI widget;
    widget.id = id;
    widget.tipo = TipoWidgetUI::Boton;
    widget.ancla = ancla;
    widget.desplazamiento = {x, y};
    widget.tamano = {100.0f, 40.0f};
    return widget;
}

// --- Colocacion -------------------------------------------------------------

// Los nueve anclajes: cada uno coloca el widget en su punto de la pantalla y
// lo alinea respecto a ese punto.
void anclajes() {
    const RectUI arribaIzq =
        LienzoUI::colocar(AnclaUI::ArribaIzquierda, {0.0f, 0.0f},
                          {100.0f, 40.0f}, kAncho, kAlto);
    CHECK(arribaIzq.x == 0.0f && arribaIzq.y == 0.0f,
          "arriba izquierda pegado a la esquina");

    const RectUI arribaCentro =
        LienzoUI::colocar(AnclaUI::ArribaCentro, {0.0f, 0.0f},
                          {100.0f, 40.0f}, kAncho, kAlto);
    CHECK(arribaCentro.x == 350.0f && arribaCentro.y == 0.0f,
          "arriba centro centrado en horizontal");

    const RectUI arribaDer =
        LienzoUI::colocar(AnclaUI::ArribaDerecha, {0.0f, 0.0f},
                          {100.0f, 40.0f}, kAncho, kAlto);
    CHECK(arribaDer.x == 700.0f && arribaDer.y == 0.0f,
          "arriba derecha pegado al borde derecho");

    const RectUI medioIzq =
        LienzoUI::colocar(AnclaUI::MedioIzquierda, {0.0f, 0.0f},
                          {100.0f, 40.0f}, kAncho, kAlto);
    CHECK(medioIzq.x == 0.0f && medioIzq.y == 280.0f,
          "medio izquierda centrado en vertical");

    const RectUI centro =
        LienzoUI::colocar(AnclaUI::Centro, {0.0f, 0.0f}, {100.0f, 40.0f},
                          kAncho, kAlto);
    CHECK(centro.x == 350.0f && centro.y == 280.0f, "centro en el centro");

    const RectUI medioDer =
        LienzoUI::colocar(AnclaUI::MedioDerecha, {0.0f, 0.0f},
                          {100.0f, 40.0f}, kAncho, kAlto);
    CHECK(medioDer.x == 700.0f && medioDer.y == 280.0f,
          "medio derecha pegado al borde derecho");

    const RectUI abajoIzq =
        LienzoUI::colocar(AnclaUI::AbajoIzquierda, {0.0f, 0.0f},
                          {100.0f, 40.0f}, kAncho, kAlto);
    CHECK(abajoIzq.x == 0.0f && abajoIzq.y == 560.0f,
          "abajo izquierda pegado a la esquina inferior");

    const RectUI abajoCentro =
        LienzoUI::colocar(AnclaUI::AbajoCentro, {0.0f, 0.0f},
                          {100.0f, 40.0f}, kAncho, kAlto);
    CHECK(abajoCentro.x == 350.0f && abajoCentro.y == 560.0f,
          "abajo centro centrado en horizontal");

    const RectUI abajoDer =
        LienzoUI::colocar(AnclaUI::AbajoDerecha, {0.0f, 0.0f},
                          {100.0f, 40.0f}, kAncho, kAlto);
    CHECK(abajoDer.x == 700.0f && abajoDer.y == 560.0f,
          "abajo derecha pegado a la esquina inferior derecha");
}

// El desplazamiento separa el widget del punto de anclaje.
void desplazamiento() {
    const RectUI rect = LienzoUI::colocar(AnclaUI::ArribaIzquierda,
                                           {25.0f, -10.0f}, {100.0f, 40.0f},
                                           kAncho, kAlto);
    CHECK(rect.x == 25.0f && rect.y == -10.0f,
          "el desplazamiento mueve el widget respecto del anclaje");
    CHECK(rect.ancho == 100.0f && rect.alto == 40.0f,
          "el tamano del widget se respeta");
}

// El layout se recalcula cuando cambia el tamano de la pantalla.
void layoutSigueLaPantalla() {
    LienzoUI lienzo;
    lienzo.agregar(widgetBoton("b", AnclaUI::Centro, 0.0f, 0.0f));

    const std::vector<RectUI>& primero = lienzo.layout(kAncho, kAlto);
    CHECK(primero.size() == 1, "un widget produce un rectangulo");
    CHECK(primero[0].x == 350.0f, "el boton queda centrado en 800 de ancho");

    const std::vector<RectUI>& segundo = lienzo.layout(1000.0f, kAlto);
    CHECK(segundo[0].x == 450.0f, "al cambiar el ancho se recoloca el boton");
    CHECK(&segundo == &lienzo.layout(1000.0f, kAlto),
          "con la misma pantalla el layout se reutiliza");
}

// Al tocar la lista de widgets el layout queda obsoleto y se recalcula.
void layoutSeInvalida() {
    LienzoUI lienzo;
    lienzo.agregar(widgetBoton("b", AnclaUI::Centro, 0.0f, 0.0f));
    lienzo.layout(kAncho, kAlto);
    const std::size_t revisionAntes = lienzo.revision();

    WidgetUI etiqueta;
    etiqueta.id = "texto";
    etiqueta.tipo = TipoWidgetUI::Etiqueta;
    etiqueta.ancla = AnclaUI::Centro;
    etiqueta.tamano = {50.0f, 20.0f};
    lienzo.agregar(etiqueta);

    CHECK(lienzo.revision() != revisionAntes, "anadir un widget cambia la revision");
    CHECK(lienzo.layout(kAncho, kAlto).size() == 2,
          "el layout tiene un rectangulo por widget");
}

// --- Lista de widgets --------------------------------------------------------

void busquedaYEdicion() {
    LienzoUI lienzo;
    WidgetUI vida;
    vida.id = "vida";
    vida.texto = "100";
    vida.tamano = {80.0f, 20.0f};
    lienzo.agregar(vida);

    CHECK(lienzo.existe("vida"), "el widget se encuentra por su identificador");
    CHECK(!lienzo.existe("inexistente"), "un identificador que no existe no aparece");
    CHECK(lienzo.indiceDe("inexistente") == LienzoUI::kNoEncontrado,
          "indiceDe devuelve kNoEncontrado si no esta");
    CHECK(lienzo.indiceDe("") == LienzoUI::kNoEncontrado,
          "un identificador vacio no se busca");

    CHECK(lienzo.establecerTexto("vida", "80"), "se cambia el texto del widget");
    CHECK(lienzo.textoDe("vida") == "80", "el texto nuevo se lee");
    CHECK(!lienzo.establecerTexto("inexistente", "x"),
          "no se cambia el texto de un widget que no existe");

    CHECK(lienzo.visibleDe("vida"), "el widget es visible por defecto");
    CHECK(lienzo.establecerVisible("vida", false), "se oculta el widget");
    CHECK(!lienzo.visibleDe("vida"), "el widget queda oculto");
    CHECK(!lienzo.establecerVisible("inexistente", false),
          "no se oculta un widget que no existe");
    CHECK(lienzo.textoDe("inexistente").empty(),
          "el texto de un widget inexistente sale vacio");
}

void agregarQuitarYMover() {
    LienzoUI lienzo;
    CHECK(lienzo.agregar(widgetBoton("a", AnclaUI::ArribaIzquierda, 0, 0)) == 0,
          "el primer widget ocupa el indice 0");
    CHECK(lienzo.agregar(widgetBoton("b", AnclaUI::ArribaIzquierda, 0, 0)) == 1,
          "el segundo widget ocupa el indice 1");

    CHECK(lienzo.mover(0, 1), "se puede mover un widget");
    CHECK(lienzo.widgets()[1].id == "a", "el widget movido queda en su sitio");
    CHECK(!lienzo.mover(0, 9), "mover a un indice que no existe se rechaza");
    CHECK(!lienzo.quitar(9), "quitar un indice que no existe se rechaza");

    CHECK(lienzo.quitar(0), "se quita un widget");
    CHECK(lienzo.widgets().size() == 1, "la lista queda con un widget");
    CHECK(lienzo.widgets()[0].id == "a", "queda el que no se quito");
}

// --- Interaccion con el raton -----------------------------------------------

// El raton solo hace hover sobre los widgets interactivos.
void deteccionDelRaton() {
    LienzoUI lienzo;
    lienzo.agregar(widgetBoton("b", AnclaUI::ArribaIzquierda, 0.0f, 0.0f));
    WidgetUI etiqueta;
    etiqueta.id = "texto";
    etiqueta.tipo = TipoWidgetUI::Etiqueta;
    etiqueta.ancla = AnclaUI::ArribaIzquierda;
    etiqueta.tamano = {100.0f, 20.0f};
    lienzo.agregar(etiqueta);
    lienzo.layout(kAncho, kAlto);

    SistemaUI sistema;
    EntradaUI entrada;
    entrada.posicion = {50.0f, 20.0f}; // sobre el boton
    sistema.actualizar(lienzo, entrada);

    CHECK(sistema.estaSobre("b"), "el raton esta sobre el boton");
    CHECK(sistema.hayInteractivoSobre(), "hay un interactivo bajo el raton");
    CHECK(sistema.interactivoSobre() == "b", "el interactivo es el boton");
    CHECK(!sistema.estaSobre("texto"), "una etiqueta no es interactiva");

    // El mismo punto, pero ahora sobre la etiqueta: no hay nada interactivo.
    entrada.posicion = {50.0f, 45.0f};
    sistema.actualizar(lienzo, entrada);
    CHECK(!sistema.hayInteractivoSobre(),
          "sobre una etiqueta no hay interactivo");
    CHECK(!sistema.estaSobre("b"), "el boton ya no tiene el raton encima");
}

// El clic se marca solo en el frame en que ocurre.
void flancoDePulsacion() {
    LienzoUI lienzo;
    lienzo.agregar(widgetBoton("b", AnclaUI::ArribaIzquierda, 0.0f, 0.0f));
    lienzo.layout(kAncho, kAlto);

    SistemaUI sistema;
    EntradaUI entrada;
    entrada.posicion = {50.0f, 20.0f};

    entrada.botonIzquierdo = true;
    entrada.clicIzquierdo = true;
    sistema.actualizar(lienzo, entrada);
    CHECK(sistema.fuePulsado("b"), "el clic se marca en el frame del clic");
    CHECK(sistema.estaPulsado("b"), "el boton queda pulsado mientras se mantiene");

    entrada.clicIzquierdo = false;
    sistema.actualizar(lienzo, entrada);
    CHECK(!sistema.fuePulsado("b"),
          "el clic no se repite en el frame siguiente");
    CHECK(sistema.estaPulsado("b"), "el boton sigue pulsado");

    entrada.botonIzquierdo = false;
    sistema.actualizar(lienzo, entrada);
    CHECK(!sistema.estaPulsado("b"), "al soltar el boton deja de estar pulsado");
    CHECK(!sistema.fuePulsado("b"), "el clic ya no queda registrado");
}

// Un clic fuera de los widgets no activa nada.
void clicFueraDeLosWidgets() {
    LienzoUI lienzo;
    lienzo.agregar(widgetBoton("b", AnclaUI::ArribaIzquierda, 0.0f, 0.0f));
    lienzo.layout(kAncho, kAlto);

    SistemaUI sistema;
    EntradaUI entrada;
    entrada.posicion = {500.0f, 400.0f};
    entrada.botonIzquierdo = true;
    entrada.clicIzquierdo = true;
    sistema.actualizar(lienzo, entrada);

    CHECK(!sistema.fuePulsado("b"), "un clic fuera no pulsa ningun boton");
    CHECK(!sistema.hayInteractivoSobre(), "no hay interactivo bajo el raton");
}

// Un widget invisible no se dibuja ni recibe el raton.
void widgetInvisible() {
    LienzoUI lienzo;
    WidgetUI boton = widgetBoton("b", AnclaUI::ArribaIzquierda, 0.0f, 0.0f);
    boton.visible = false;
    lienzo.agregar(boton);
    lienzo.layout(kAncho, kAlto);

    SistemaUI sistema;
    EntradaUI entrada;
    entrada.posicion = {50.0f, 20.0f};
    entrada.clicIzquierdo = true;
    sistema.actualizar(lienzo, entrada);

    CHECK(!sistema.estaSobre("b"), "un widget invisible no tiene el raton encima");
    CHECK(!sistema.fuePulsado("b"), "un widget invisible no recibe el clic");
}

// El widget de encima (el ultimo de la lista) es el que recibe el raton.
void ordenDeApilado() {
    LienzoUI lienzo;
    lienzo.agregar(widgetBoton("abajo", AnclaUI::ArribaIzquierda, 0.0f, 0.0f));
    lienzo.agregar(widgetBoton("encima", AnclaUI::ArribaIzquierda, 0.0f, 0.0f));
    lienzo.layout(kAncho, kAlto);

    SistemaUI sistema;
    EntradaUI entrada;
    entrada.posicion = {50.0f, 20.0f};
    entrada.clicIzquierdo = true;
    sistema.actualizar(lienzo, entrada);

    CHECK(sistema.estaSobre("encima"), "el widget de encima tiene el raton");
    CHECK(!sistema.estaSobre("abajo"), "el de debajo queda tapado");
    CHECK(sistema.fuePulsado("encima"), "el clic lo recibe el de encima");
    CHECK(!sistema.fuePulsado("abajo"), "el de debajo no recibe el clic");
}

// Si el widget de encima se oculta, el de debajo recibe el raton.
void elDeDebajoRecibeElRatonSiElDeArribaSeOculta() {
    LienzoUI lienzo;
    lienzo.agregar(widgetBoton("abajo", AnclaUI::ArribaIzquierda, 0.0f, 0.0f));
    lienzo.agregar(widgetBoton("encima", AnclaUI::ArribaIzquierda, 0.0f, 0.0f));
    lienzo.layout(kAncho, kAlto);
    lienzo.establecerVisible("encima", false);
    lienzo.layout(kAncho, kAlto);

    SistemaUI sistema;
    EntradaUI entrada;
    entrada.posicion = {50.0f, 20.0f};
    entrada.clicIzquierdo = true;
    sistema.actualizar(lienzo, entrada);

    CHECK(sistema.estaSobre("abajo"),
          "con el de encima oculto, el de debajo recibe el raton");
    CHECK(sistema.fuePulsado("abajo"), "y recibe el clic");
}

// Un widget sin identificador no se puede consultar por nombre.
void widgetSinIdentificador() {
    LienzoUI lienzo;
    WidgetUI boton = widgetBoton("", AnclaUI::ArribaIzquierda, 0.0f, 0.0f);
    lienzo.agregar(boton);
    lienzo.layout(kAncho, kAlto);

    SistemaUI sistema;
    EntradaUI entrada;
    entrada.posicion = {50.0f, 20.0f};
    entrada.botonIzquierdo = true;
    entrada.clicIzquierdo = true;
    sistema.actualizar(lienzo, entrada);

    CHECK(sistema.hayInteractivoSobre(),
          "un boton sin identificador sigue siendo interactivo");
    CHECK(!sistema.estaSobre(""), "no se consulta un identificador vacio");
    CHECK(sistema.sobreIndice(0), "por indice el estado si se ve");
    CHECK(sistema.pulsadoIndice(0), "por indice el boton pulsado tambien");
}

// El estado se conserva cuando el widget no cambia: el sistema no toca los
// que no estan bajo el raton.
void losWidgetsFueraDelRatonNoSeActivan() {
    LienzoUI lienzo;
    lienzo.agregar(widgetBoton("a", AnclaUI::ArribaIzquierda, 0.0f, 0.0f));
    lienzo.agregar(widgetBoton("b", AnclaUI::AbajoDerecha, 0.0f, 0.0f));
    lienzo.layout(kAncho, kAlto);

    SistemaUI sistema;
    EntradaUI entrada;
    entrada.posicion = {50.0f, 20.0f};
    entrada.clicIzquierdo = true;
    sistema.actualizar(lienzo, entrada);

    CHECK(sistema.estaSobre("a"), "el boton de arriba tiene el raton");
    CHECK(!sistema.estaSobre("b"), "el boton de abajo no");
    CHECK(!sistema.fuePulsado("b"), "el boton de abajo no registra el clic");
}

void propiedadesDinamicasDeWidgets() {
    LienzoUI lienzo;
    WidgetUI barra;
    barra.id = "barraVida";
    barra.tipo = TipoWidgetUI::Panel;
    barra.ancla = AnclaUI::ArribaIzquierda;
    barra.desplazamiento = {10.0f, 10.0f};
    barra.tamano = {200.0f, 20.0f};
    lienzo.agregar(barra);

    const std::size_t rev0 = lienzo.revision();
    CHECK(lienzo.establecerTamano("barraVida", 120.0f, 18.0f),
          "establecerTamano actualiza el widget existente");
    CHECK(lienzo.revision() != rev0,
          "establecerTamano incrementa la revision del lienzo");
    CHECK(lienzo.widgets()[0].tamano.x == 120.0f &&
              lienzo.widgets()[0].tamano.y == 18.0f,
          "el tamano queda guardado en el widget");
    CHECK(lienzo.establecerTamano("barraVida", -5.0f, 10.0f) &&
              lienzo.widgets()[0].tamano.x == 0.0f,
          "un tamano negativo se acota a 0");
    CHECK(!lienzo.establecerTamano("noExiste", 10.0f, 10.0f),
          "establecerTamano falla para un id inexistente");

    CHECK(lienzo.establecerPosicion("barraVida", 40.0f, 60.0f),
          "establecerPosicion actualiza el desplazamiento");
    CHECK(lienzo.widgets()[0].desplazamiento.x == 40.0f &&
              lienzo.widgets()[0].desplazamiento.y == 60.0f,
          "la posicion nueva se refleja en el widget");
    CHECK(!lienzo.establecerPosicion("noExiste", 1.0f, 2.0f),
          "establecerPosicion falla para un id inexistente");

    CHECK(lienzo.establecerColor("barraVida", 0.2f, 0.8f, 0.1f, 0.9f),
          "establecerColor actualiza el color RGBA");
    const ColorUI& c = lienzo.widgets()[0].color;
    CHECK(c.r == 0.2f && c.g == 0.8f && c.b == 0.1f && c.a == 0.9f,
          "el color RGBA nuevo se refleja en el widget");
    CHECK(!lienzo.establecerColor("noExiste", 1.0f, 1.0f, 1.0f, 1.0f),
          "establecerColor falla para un id inexistente");
}

bool cerca(float a, float b) { return std::fabs(a - b) < 0.01f; }

bool rectEs(const RectUI& r, float x, float y, float ancho, float alto) {
    return cerca(r.x, x) && cerca(r.y, y) && cerca(r.ancho, ancho) &&
           cerca(r.alto, alto);
}

void geometriaAnclaEnUnPunto() {
    const RectUI padre{0.0f, 0.0f, 800.0f, 600.0f};
    GeometriaUI g; // centro, pivote al medio, 160x40
    CHECK(rectEs(resolverRectUI(g, padre, 1.0f), 320.0f, 280.0f, 160.0f, 40.0f),
          "con el ancla y el pivote al centro el elemento queda centrado");

    g.anclaMin = g.anclaMax = {0.0f, 0.0f};
    g.pivote = {0.0f, 0.0f};
    g.posicion = {10.0f, 20.0f};
    CHECK(rectEs(resolverRectUI(g, padre, 1.0f), 10.0f, 20.0f, 160.0f, 40.0f),
          "ancla arriba a la izquierda: la posicion es el desplazamiento");

    g.anclaMin = g.anclaMax = {1.0f, 1.0f};
    g.pivote = {1.0f, 1.0f};
    g.posicion = {-10.0f, -10.0f};
    CHECK(rectEs(resolverRectUI(g, padre, 1.0f), 630.0f, 550.0f, 160.0f, 40.0f),
          "ancla abajo a la derecha con pivote en la esquina");

    g.pivote = {0.0f, 0.0f};
    g.posicion = {0.0f, 0.0f};
    CHECK(rectEs(resolverRectUI(g, padre, 1.0f), 800.0f, 600.0f, 160.0f, 40.0f),
          "con el pivote arriba a la izquierda el elemento sale por la esquina");
}

void geometriaEstirada() {
    const RectUI padre{0.0f, 0.0f, 800.0f, 600.0f};
    GeometriaUI g;
    g.anclaMin = {0.0f, 0.0f};
    g.anclaMax = {1.0f, 1.0f};
    g.tamano = {0.0f, 0.0f};
    CHECK(rectEs(resolverRectUI(g, padre, 1.0f), 0.0f, 0.0f, 800.0f, 600.0f),
          "estirado en los dos ejes sin margen ocupa todo el padre");

    g.tamano = {-40.0f, -20.0f};
    CHECK(rectEs(resolverRectUI(g, padre, 1.0f), 20.0f, 10.0f, 760.0f, 580.0f),
          "un tamano negativo deja el mismo margen a cada lado");

    g.anclaMin = {0.0f, 1.0f};
    g.anclaMax = {1.0f, 1.0f};
    g.pivote = {0.5f, 1.0f};
    g.tamano = {0.0f, 50.0f};
    g.posicion = {0.0f, 0.0f};
    CHECK(rectEs(resolverRectUI(g, padre, 1.0f), 0.0f, 550.0f, 800.0f, 50.0f),
          "barra estirada en X y pegada abajo");

    g.anclaMin = {0.25f, 0.0f};
    g.anclaMax = {0.75f, 0.0f};
    g.pivote = {0.0f, 0.0f};
    g.tamano = {0.0f, 30.0f};
    CHECK(rectEs(resolverRectUI(g, padre, 1.0f), 200.0f, 0.0f, 400.0f, 30.0f),
          "estirado entre el 25 y el 75 por ciento del ancho");

    g.tamano = {-1000.0f, 30.0f};
    CHECK(resolverRectUI(g, padre, 1.0f).ancho == 0.0f,
          "el ancho nunca queda negativo");
}

void geometriaAnidadaYEscalada() {
    const RectUI pantalla{0.0f, 0.0f, 1280.0f, 720.0f};
    GeometriaUI panel;
    panel.tamano = {400.0f, 200.0f};
    const RectUI rPanel = resolverRectUI(panel, pantalla, 0.5f);
    CHECK(rectEs(rPanel, 540.0f, 310.0f, 200.0f, 100.0f),
          "la escala reduce el tamano y el panel sigue centrado");

    GeometriaUI boton;
    boton.anclaMin = boton.anclaMax = {0.0f, 0.0f};
    boton.pivote = {0.0f, 0.0f};
    boton.posicion = {20.0f, 20.0f};
    boton.tamano = {100.0f, 40.0f};
    CHECK(rectEs(resolverRectUI(boton, rPanel, 0.5f), 550.0f, 320.0f, 50.0f, 20.0f),
          "un hijo se coloca dentro del rectangulo de su padre y escala la posicion");

    CHECK(rectEs(resolverRectUI(boton, rPanel, 0.0f), 560.0f, 330.0f, 100.0f, 40.0f),
          "una escala no valida se trata como 1");
}

void escaladoDelCanvas() {
    EscaladoCanvas e; // 1920x1080, mezcla 0.5
    CHECK(cerca(e.factor(1920.0f, 1080.0f), 1.0f),
          "a la resolucion de referencia el factor es 1");
    CHECK(cerca(e.factor(1280.0f, 720.0f), 1280.0f / 1920.0f),
          "con la misma proporcion escala igual en los dos ejes");

    e.mezcla = 0.0f;
    CHECK(cerca(e.factor(960.0f, 1080.0f), 0.5f), "mezcla 0 sigue al ancho");
    e.mezcla = 1.0f;
    CHECK(cerca(e.factor(960.0f, 1080.0f), 1.0f), "mezcla 1 sigue al alto");
    e.mezcla = 0.5f;
    CHECK(cerca(e.factor(960.0f, 1080.0f), std::sqrt(0.5f)),
          "mezcla 0.5 es la media geometrica de los dos ejes");

    CHECK(cerca(e.factor(1080.0f, 1920.0f), 1.0f),
          "en vertical con mezcla 0.5 los dos ejes se compensan");
    CHECK(cerca(e.factor(0.0f, 720.0f), 1.0f),
          "una pantalla sin tamano da factor 1");

    e.modo = ModoEscaladoUI::PixelesConstantes;
    e.factorFijo = 2.0f;
    CHECK(cerca(e.factor(1280.0f, 720.0f), 2.0f),
          "pixeles constantes usa el factor fijo sin mirar la pantalla");
    e.factorFijo = -1.0f;
    CHECK(cerca(e.factor(1280.0f, 720.0f), 1.0f),
          "un factor fijo no valido se trata como 1");
}

// --- Edicion con el raton ---------------------------------------------------

void marcoDeLaPantalla() {
    const RectUI vista{100.0f, 50.0f, 1000.0f, 500.0f};
    MarcoPantallaUI m = encuadrarPantalla(vista, 1920.0f, 1080.0f, 20.0f);
    // Libre: 960 x 460; manda el alto (460 / 1080).
    CHECK(cerca(m.escala, 460.0f / 1080.0f), "el marco entra por el lado mas justo");
    CHECK(cerca(m.y, 70.0f), "el marco deja el margen en el lado justo");
    CHECK(cerca(m.x, 100.0f + (1000.0f - 1920.0f * m.escala) * 0.5f),
          "el marco queda centrado en el otro eje");

    m = encuadrarPantalla(vista, 0.0f, 1080.0f, 20.0f);
    CHECK(cerca(m.escala, 1.0f) && cerca(m.x, 100.0f),
          "una pantalla sin tamano deja el marco en la esquina con escala 1");
}

void moverElRectangulo() {
    const RectUI padre{0.0f, 0.0f, 800.0f, 600.0f};
    GeometriaUI g;
    const RectUI antes = resolverRectUI(g, padre, 0.5f);
    const GeometriaUI movida = moverRectUI(g, 30.0f, -10.0f, 0.5f);
    const RectUI despues = resolverRectUI(movida, padre, 0.5f);
    CHECK(cerca(despues.x - antes.x, 30.0f) && cerca(despues.y - antes.y, -10.0f),
          "mover sigue al raton aunque el canvas este escalado");
    CHECK(cerca(movida.posicion.x, 60.0f), "la posicion se guarda en pixeles de referencia");
}

void redimensionarDesdeCadaBorde() {
    const RectUI padre{0.0f, 0.0f, 800.0f, 600.0f};
    GeometriaUI g;
    g.pivote = {0.25f, 0.75f};
    const RectUI r0 = resolverRectUI(g, padre, 2.0f);

    GeometriaUI d = redimensionarRectUI(g, r0, {1, 0}, 40.0f, 0.0f, 2.0f);
    RectUI r = resolverRectUI(d, padre, 2.0f);
    CHECK(rectEs(r, r0.x, r0.y, r0.ancho + 40.0f, r0.alto),
          "el borde derecho crece y el izquierdo queda quieto");

    d = redimensionarRectUI(g, r0, {-1, 0}, 40.0f, 0.0f, 2.0f);
    r = resolverRectUI(d, padre, 2.0f);
    CHECK(rectEs(r, r0.x + 40.0f, r0.y, r0.ancho - 40.0f, r0.alto),
          "el borde izquierdo se achica y el derecho queda quieto");

    d = redimensionarRectUI(g, r0, {-1, -1}, -10.0f, -20.0f, 2.0f);
    r = resolverRectUI(d, padre, 2.0f);
    CHECK(rectEs(r, r0.x - 10.0f, r0.y - 20.0f, r0.ancho + 10.0f, r0.alto + 20.0f),
          "la esquina de arriba a la izquierda arrastra los dos bordes");

    d = redimensionarRectUI(g, r0, {0, 1}, 0.0f, -1000.0f, 2.0f, 4.0f);
    r = resolverRectUI(d, padre, 2.0f);
    CHECK(rectEs(r, r0.x, r0.y, r0.ancho, 4.0f),
          "el lado no baja del minimo y el borde de arriba no se mueve");

    GeometriaUI estirado;
    estirado.anclaMin = {0.0f, 0.0f};
    estirado.anclaMax = {1.0f, 0.0f};
    estirado.tamano = {-40.0f, 30.0f};
    const RectUI e0 = resolverRectUI(estirado, padre, 1.0f);
    d = redimensionarRectUI(estirado, e0, {1, 0}, -60.0f, 0.0f, 1.0f);
    r = resolverRectUI(d, padre, 1.0f);
    CHECK(rectEs(r, e0.x, e0.y, e0.ancho - 60.0f, e0.alto),
          "un elemento estirado cambia el margen al redimensionar");
}

void moverElPivote() {
    const RectUI padre{0.0f, 0.0f, 800.0f, 600.0f};
    GeometriaUI g;
    g.anclaMin = {0.25f, 0.5f};
    g.anclaMax = {0.75f, 0.5f};
    g.tamano = {-100.0f, 80.0f};
    g.posicion = {15.0f, -5.0f};
    const RectUI r0 = resolverRectUI(g, padre, 1.5f);
    const GeometriaUI p =
        moverPivoteUI(g, r0, padre, r0.x + r0.ancho, r0.y, 1.5f);
    CHECK(cerca(p.pivote.x, 1.0f) && cerca(p.pivote.y, 0.0f),
          "el pivote va a la esquina donde se suelta");
    CHECK(rectEs(resolverRectUI(p, padre, 1.5f), r0.x, r0.y, r0.ancho, r0.alto),
          "mover el pivote no mueve el rectangulo");

    const GeometriaUI fuera = moverPivoteUI(g, r0, padre, -500.0f, 5000.0f, 1.5f);
    CHECK(cerca(fuera.pivote.x, 0.0f) && cerca(fuera.pivote.y, 1.0f),
          "el pivote no sale del rectangulo");
}

void multiTouchYFiltradoPorPuntero() {
    LienzoUI lienzoSuperior;
    lienzoSuperior.agregar(widgetBoton("btn_p1", AnclaUI::ArribaIzquierda, 10.0f, 10.0f));
    lienzoSuperior.agregar(widgetBoton("btn_p2", AnclaUI::AbajoDerecha, 10.0f, 10.0f));
    lienzoSuperior.layout(kAncho, kAlto);

    // 1. Dos dedos sosteniendo simultaneamente botones distintos.
    SistemaUI sis;
    EntradaUI entrada;
    // Campos escalares falsos: cuando punteros no esta vacio no deben sumarse.
    entrada.posicion = {50.0f, 30.0f};
    entrada.botonIzquierdo = false;
    entrada.clicIzquierdo = true;
    entrada.punteros = {
        PunteroUI{0, Vec2UI{50.0f, 30.0f}, true, true},
        PunteroUI{1, Vec2UI{kAncho - 50.0f, kAlto - 30.0f}, true, false},
    };
    sis.actualizar(lienzoSuperior, entrada);

    CHECK(sis.estaPulsado("btn_p1") && sis.fuePulsado("btn_p1"),
          "multi-touch: dedo 0 pulsa y sostiene btn_p1");
    CHECK(sis.estaPulsado("btn_p2") && !sis.fuePulsado("btn_p2"),
          "multi-touch: dedo 1 sostiene btn_p2 en paralelo sin flanco");
    CHECK(sis.idsPulsados().size() == 1 && sis.idsPulsados()[0] == "btn_p1",
          "multi-touch: idsPulsados reporta los botones con flanco");

    // 2. Filtrado por puntero entre dos lienzos apilados: dedo 0 cae en
    //    lienzoSuperior (btn_p1) y dedo 1 queda libre para lienzoInferior.
    LienzoUI lienzoInferior;
    lienzoInferior.agregar(widgetBoton("btn_bajo", AnclaUI::Centro, 0.0f, 0.0f));
    lienzoInferior.layout(kAncho, kAlto);

    EntradaUI dosCapas;
    dosCapas.punteros = {
        PunteroUI{0, Vec2UI{50.0f, 30.0f}, true, false},
        PunteroUI{1, Vec2UI{kAncho * 0.5f, kAlto * 0.5f}, true, true},
    };
    sis.actualizar(lienzoSuperior, dosCapas);
    const EntradaUI restante = sis.filtrarNoTapados(dosCapas);
    CHECK(restante.punteros.size() == 1 && restante.punteros[0].id == 1,
          "filtrarNoTapados elimina solo el puntero tapado por la capa superior");

    SistemaUI sisInferior;
    sisInferior.actualizar(lienzoInferior, restante);
    CHECK(sisInferior.estaPulsado("btn_bajo") && sisInferior.fuePulsado("btn_bajo"),
          "dedo 1 alcanza el boton de la capa inferior aunque dedo 0 este en la superior");
}

} // namespace

int main() {
    anclajes();
    desplazamiento();
    layoutSigueLaPantalla();
    layoutSeInvalida();
    busquedaYEdicion();
    agregarQuitarYMover();
    deteccionDelRaton();
    flancoDePulsacion();
    clicFueraDeLosWidgets();
    widgetInvisible();
    ordenDeApilado();
    elDeDebajoRecibeElRatonSiElDeArribaSeOculta();
    widgetSinIdentificador();
    losWidgetsFueraDelRatonNoSeActivan();
    propiedadesDinamicasDeWidgets();
    geometriaAnclaEnUnPunto();
    geometriaEstirada();
    geometriaAnidadaYEscalada();
    escaladoDelCanvas();
    marcoDeLaPantalla();
    moverElRectangulo();
    redimensionarDesdeCadaBorde();
    moverElPivote();
    multiTouchYFiltradoPorPuntero();

    std::cout << (fallos == 0 ? "OK" : "FALLOS") << ": " << total
              << " comprobaciones" << std::endl;
    return fallos == 0 ? 0 : 1;
}
