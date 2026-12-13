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
#include "RecolectorCanvas.h"

#include <algorithm>
#include <utility>

#include "../../Objetos/Componentes/Interfaz/CanvasUI.h"
#include "../../Objetos/GameObject.h"
#include "../../UI/LayoutCanvas.h"

namespace RecolectorCanvas {
namespace {

// Profundidad maxima que se recorre (corta una jerarquia rota con ciclos).
constexpr int kProfundidadMaxima = 256;

Vec2UI vec2(const float (&v)[2]) { return Vec2UI{v[0], v[1]}; }

ColorUI color(const float (&c)[4]) { return ColorUI{c[0], c[1], c[2], c[3]}; }

ColorUI multiplicar(const ColorUI& a, const ColorUI& b) {
    return ColorUI{a.r * b.r, a.g * b.g, a.b * b.b, a.a * b.a};
}

GeometriaUI geometriaDe(const funshi::escena::RectTransformUI& rt) {
    GeometriaUI g;
    g.anclaMin = vec2(rt.anclaMin);
    g.anclaMax = vec2(rt.anclaMax);
    g.pivote = vec2(rt.pivote);
    g.posicion = vec2(rt.posicion);
    g.tamano = vec2(rt.tamano);
    return g;
}

EscaladoCanvas escaladoDe(const funshi::escena::Canvas& c) {
    EscaladoCanvas e;
    e.modo = c.modoEscalado == 0 ? ModoEscaladoUI::PixelesConstantes
                                 : ModoEscaladoUI::EscalarConPantalla;
    e.referenciaAncho = c.referencia[0];
    e.referenciaAlto = c.referencia[1];
    e.mezcla = c.mezcla;
    e.factorFijo = c.factorFijo;
    return e;
}

// Widget base de un elemento: su nombre y su rectangulo ya resuelto.
WidgetUI widgetBase(const std::string& id, TipoWidgetUI tipo, const RectUI& r) {
    WidgetUI w;
    w.id = id;
    w.tipo = tipo;
    w.ancla = AnclaUI::ArribaIzquierda;
    w.desplazamiento = Vec2UI{r.x, r.y};
    w.tamano = Vec2UI{r.ancho, r.alto};
    return w;
}

void agregarWidgets(GameObject& objeto, const RectUI& r, float escala,
                    LienzoUI& salida) {
    const std::string id = objeto.inputName;
    const auto* boton = objeto.getComponent<BotonUI>();
    const auto* panel = objeto.getComponent<PanelUI>();
    const auto* imagen = objeto.getComponent<ImagenUI>();
    const auto* texto = objeto.getComponent<TextoUI>();

    if (panel) {
        WidgetUI w = widgetBase(id, TipoWidgetUI::Panel, r);
        w.color = color(panel->datos().color);
        w.bloqueaRaton = panel->datos().bloqueaRaton;
        salida.agregar(std::move(w));
    }
    if (boton) {
        // El boton tine la imagen del mismo objeto con el color de su estado;
        // sin imagen se dibuja como un rectangulo de ese color.
        const auto& b = boton->datos();
        WidgetUI w = widgetBase(id, TipoWidgetUI::Boton, r);
        ColorUI tinte;
        if (imagen) {
            tinte = color(imagen->datos().color);
            w.rutaTextura = imagen->datos().rutaTextura;
        }
        w.color = multiplicar(color(b.colorNormal), tinte);
        w.colorSobre = multiplicar(color(b.colorSobre), tinte);
        w.colorPulsado = multiplicar(color(b.colorPulsado), tinte);
        w.coloresDeEstado = true;
        w.interactivo = b.interactivo;
        salida.agregar(std::move(w));
    } else if (imagen) {
        // Sin textura la imagen es un rectangulo de su color.
        const auto& d = imagen->datos();
        WidgetUI w = widgetBase(
            id,
            d.rutaTextura.empty() ? TipoWidgetUI::Panel : TipoWidgetUI::Imagen, r);
        w.color = color(d.color);
        w.rutaTextura = d.rutaTextura;
        w.bloqueaRaton = d.bloqueaRaton;
        salida.agregar(std::move(w));
    }

    if (texto) {
        const auto& d = texto->datos();
        WidgetUI w = widgetBase(id, TipoWidgetUI::Etiqueta, r);
        w.texto = d.texto;
        w.colorTexto = color(d.color);
        w.tamanoTexto = std::max(1.0f, d.tamanoFuente * escala);
        w.alineacionTexto = static_cast<AlineacionTextoUI>(
            std::min<int>(d.alineacion, kTotalAlineacionesTextoUI - 1));
        w.ajustarLinea = d.ajustarLinea;
        w.centrarVertical = true;
        salida.agregar(std::move(w));
    }
}

void recorrer(GameObject& padre, const RectUI& rectPadre, float escala,
              std::vector<ElementoCanvas>& salida, int profundidad) {
    if (profundidad > kProfundidadMaxima) return;
    for (Entity* e : padre.getChildEntities()) {
        auto* hijo = dynamic_cast<GameObject*>(e);
        if (!hijo || !hijo->getState()) continue;
        RectUI rect = rectPadre;
        if (const auto* rt = hijo->getComponent<RectTransformUI>()) {
            rect = resolverRectUI(geometriaDe(rt->datos()), rectPadre, escala);
            salida.push_back(ElementoCanvas{hijo, rect, rectPadre});
        }
        recorrer(*hijo, rect, escala, salida, profundidad + 1);
    }
}

template <typename Visitante>
bool visitarElementos(GameObject& padre, Visitante&& visitar, int profundidad) {
    if (profundidad > kProfundidadMaxima) return false;
    for (Entity* e : padre.getChildEntities()) {
        auto* hijo = dynamic_cast<GameObject*>(e);
        if (!hijo) continue;
        if (hijo->getComponent<RectTransformUI>() && visitar(*hijo)) return true;
        if (visitarElementos(*hijo, visitar, profundidad + 1)) return true;
    }
    return false;
}

} // namespace

std::vector<GameObject*> recolectar(ListaDE<GameObject*>* objetos) {
    std::vector<GameObject*> canvases;
    if (!objetos || objetos->isEmpty()) return canvases;

    Position<GameObject*>* posicion = objetos->first();
    while (posicion != nullptr) {
        GameObject* objeto = posicion->getElement();
        if (objeto && objeto->estaActivoEnJerarquia() &&
            objeto->getComponent<Canvas>()) {
            auto* padre = dynamic_cast<GameObject*>(objeto->getParentEntity());
            if (!padre || !canvasQueContiene(*padre)) canvases.push_back(objeto);
        }
        posicion = (posicion != objetos->last()) ? objetos->next(posicion)
                                                 : nullptr;
    }

    std::stable_sort(canvases.begin(), canvases.end(),
                     [](GameObject* a, GameObject* b) {
                         return a->getComponent<Canvas>()->datos().orden <
                                b->getComponent<Canvas>()->datos().orden;
                     });
    return canvases;
}

float escalaDe(GameObject& canvas, float ancho, float alto) {
    const auto* c = canvas.getComponent<Canvas>();
    if (!c) return 1.0f;
    return escaladoDe(c->datos()).factor(ancho, alto);
}

std::vector<ElementoCanvas> resolver(GameObject& canvas, float ancho, float alto) {
    std::vector<ElementoCanvas> elementos;
    if (!canvas.getComponent<Canvas>()) return elementos;
    // Por ahora todos los modos se colocan sobre la pantalla.
    const float escala = escalaDe(canvas, ancho, alto);
    const RectUI pantalla{0.0f, 0.0f, std::max(0.0f, ancho), std::max(0.0f, alto)};
    recorrer(canvas, pantalla, escala, elementos, 0);
    return elementos;
}

GameObject* canvasRaiz(GameObject& objeto) {
    GameObject* raiz = nullptr;
    int profundidad = 0;
    for (Entity* e = &objeto; e && profundidad <= kProfundidadMaxima;
         e = e->getParentEntity(), ++profundidad) {
        auto* go = dynamic_cast<GameObject*>(e);
        if (go && go->getComponent<Canvas>()) raiz = go;
    }
    return raiz;
}

bool enCanvasDePantalla(GameObject& objeto) {
    GameObject* raiz = canvasRaiz(objeto);
    const Canvas* c = raiz ? raiz->getComponent<Canvas>() : nullptr;
    return c && c->datos().modo == 0;
}

bool sinTransformacion(GameObject& objeto) {
    GameObject* raiz = canvasRaiz(objeto);
    if (!raiz) return false;
    const Canvas* c = raiz->getComponent<Canvas>();
    // Modo 2: Mundo.
    return !(raiz == &objeto && c && c->datos().modo == 2);
}

void construir(GameObject& canvas, float ancho, float alto, LienzoUI& salida) {
    salida = LienzoUI{};
    if (!canvas.getComponent<Canvas>()) return;
    const float escala = escalaDe(canvas, ancho, alto);
    for (const ElementoCanvas& e : resolver(canvas, ancho, alto))
        agregarWidgets(*e.objeto, e.rect, escala, salida);
}

GameObject* elementoPorNombre(GameObject& canvas, const std::string& nombre) {
    GameObject* encontrado = nullptr;
    visitarElementos(
        canvas,
        [&](GameObject& elemento) {
            if (nombre != elemento.inputName) return false;
            encontrado = &elemento;
            return true;
        },
        0);
    return encontrado;
}

std::vector<std::string> nombresDeElementos(GameObject& canvas) {
    std::vector<std::string> nombres;
    visitarElementos(
        canvas,
        [&](GameObject& elemento) {
            nombres.emplace_back(elemento.inputName);
            return false;
        },
        0);
    return nombres;
}

} // namespace RecolectorCanvas
