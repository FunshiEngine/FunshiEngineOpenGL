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

ColorUI aplicarAlfa(ColorUI c, float alfa) {
    c.a *= std::clamp(alfa, 0.0f, 1.0f);
    return c;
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
                    float alfaGrupo, bool interactivoGrupo,
                    LienzoUI& salida) {
    const std::string id = objeto.inputName;
    const auto* boton = objeto.getComponent<BotonUI>();
    const auto* panel = objeto.getComponent<PanelUI>();
    const auto* imagen = objeto.getComponent<ImagenUI>();
    const auto* texto = objeto.getComponent<TextoUI>();
    const auto* deslizador = objeto.getComponent<DeslizadorUI>();
    const auto* casilla = objeto.getComponent<CasillaUI>();
    const auto* desplegable = objeto.getComponent<DesplegableUI>();
    const auto* grupo = objeto.getComponent<GrupoUI>();
    const bool bloqueaGrupo = grupo && grupo->datos().bloqueaRaton;

    if (panel) {
        WidgetUI w = widgetBase(id, TipoWidgetUI::Panel, r);
        w.color = aplicarAlfa(color(panel->datos().color), alfaGrupo);
        w.bloqueaRaton = panel->datos().bloqueaRaton || bloqueaGrupo;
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
        w.color = aplicarAlfa(multiplicar(color(b.colorNormal), tinte), alfaGrupo);
        w.colorSobre = aplicarAlfa(multiplicar(color(b.colorSobre), tinte), alfaGrupo);
        w.colorPulsado = aplicarAlfa(multiplicar(color(b.colorPulsado), tinte), alfaGrupo);
        w.coloresDeEstado = true;
        w.interactivo = b.interactivo && interactivoGrupo;
        salida.agregar(std::move(w));
    } else if (imagen) {
        // Sin textura la imagen es un rectangulo de su color.
        const auto& d = imagen->datos();
        WidgetUI w = widgetBase(
            id,
            d.rutaTextura.empty() ? TipoWidgetUI::Panel : TipoWidgetUI::Imagen, r);
        w.color = aplicarAlfa(color(d.color), alfaGrupo);
        w.rutaTextura = d.rutaTextura;
        w.bloqueaRaton = d.bloqueaRaton || bloqueaGrupo;
        salida.agregar(std::move(w));
    }

    if (deslizador) {
        const auto& d = deslizador->datos();
        WidgetUI w = widgetBase(id, TipoWidgetUI::Deslizador, r);
        w.valorMin = d.valorMin;
        w.valorMax = d.valorMax;
        w.valor = d.valor;
        w.paso = d.paso;
        w.interactivo = d.interactivo && interactivoGrupo;
        w.color = aplicarAlfa(color(d.colorFondo), alfaGrupo);
        w.colorRelleno = aplicarAlfa(color(d.colorRelleno), alfaGrupo);
        w.colorPerilla = aplicarAlfa(color(d.colorPerilla), alfaGrupo);
        salida.agregar(std::move(w));
    }
    if (casilla) {
        const auto& d = casilla->datos();
        WidgetUI w = widgetBase(id, TipoWidgetUI::Casilla, r);
        w.marcada = d.marcada;
        w.valor = d.marcada ? 1.0f : 0.0f;
        w.interactivo = d.interactivo && interactivoGrupo;
        w.texto = d.texto;
        w.tamanoTexto = std::max(1.0f, d.tamanoFuente * escala);
        w.color = aplicarAlfa(color(d.colorFondo), alfaGrupo);
        w.colorMarca = aplicarAlfa(color(d.colorMarca), alfaGrupo);
        w.colorTexto = aplicarAlfa(color(d.colorTexto), alfaGrupo);
        salida.agregar(std::move(w));
    }
    if (desplegable) {
        const auto& d = desplegable->datos();
        WidgetUI w = widgetBase(id, TipoWidgetUI::Desplegable, r);
        w.opciones = d.opciones;
        w.indiceSeleccionado = d.indiceSeleccionado;
        w.valor = static_cast<float>(d.indiceSeleccionado);
        w.interactivo = d.interactivo && interactivoGrupo;
        w.tamanoTexto = std::max(1.0f, d.tamanoFuente * escala);
        w.color = aplicarAlfa(color(d.colorFondo), alfaGrupo);
        w.colorLista = aplicarAlfa(color(d.colorLista), alfaGrupo);
        w.colorResalte = aplicarAlfa(color(d.colorResalte), alfaGrupo);
        w.colorTexto = aplicarAlfa(color(d.colorTexto), alfaGrupo);
        salida.agregar(std::move(w));
    }

    if (texto) {
        const auto& d = texto->datos();
        WidgetUI w = widgetBase(id, TipoWidgetUI::Etiqueta, r);
        w.texto = d.texto;
        w.colorTexto = aplicarAlfa(color(d.color), alfaGrupo);
        w.tamanoTexto = std::max(1.0f, d.tamanoFuente * escala);
        w.alineacionTexto = static_cast<AlineacionTextoUI>(
            std::min<int>(d.alineacion, kTotalAlineacionesTextoUI - 1));
        w.ajustarLinea = d.ajustarLinea;
        w.centrarVertical = true;
        salida.agregar(std::move(w));
    }
}

void recorrer(GameObject& padre, const RectUI& rectPadre, float escala,
              float alfaPadre, bool interactivoPadre,
              std::vector<ElementoCanvas>& salida, int profundidad) {
    if (profundidad > kProfundidadMaxima) return;
    for (Entity* e : padre.getChildEntities()) {
        auto* hijo = dynamic_cast<GameObject*>(e);
        if (!hijo || !hijo->getState()) continue;
        float alfaHijo = alfaPadre;
        bool interactivoHijo = interactivoPadre;
        if (const auto* grupo = hijo->getComponent<GrupoUI>()) {
            alfaHijo *= std::clamp(grupo->datos().alfa, 0.0f, 1.0f);
            interactivoHijo = interactivoHijo && grupo->datos().interactivo;
        }
        RectUI rect = rectPadre;
        if (const auto* rt = hijo->getComponent<RectTransformUI>()) {
            rect = resolverRectUI(geometriaDe(rt->datos()), rectPadre, escala);
            salida.push_back(
                ElementoCanvas{hijo, rect, rectPadre, alfaHijo, interactivoHijo});
        }
        recorrer(*hijo, rect, escala, alfaHijo, interactivoHijo, salida,
                 profundidad + 1);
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
    float alfaRaiz = 1.0f;
    bool interactivoRaiz = true;
    if (const auto* grupo = canvas.getComponent<GrupoUI>()) {
        alfaRaiz = std::clamp(grupo->datos().alfa, 0.0f, 1.0f);
        interactivoRaiz = grupo->datos().interactivo;
    }
    const RectUI pantalla{0.0f, 0.0f, std::max(0.0f, ancho), std::max(0.0f, alto)};
    recorrer(canvas, pantalla, escala, alfaRaiz, interactivoRaiz, elementos, 0);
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
        agregarWidgets(*e.objeto, e.rect, escala, e.alfa, e.interactivo, salida);
}

void sincronizarDesdeSistema(GameObject& canvas, const SistemaUI& sistema) {
    visitarElementos(
        canvas,
        [&](GameObject& elemento) {
            const std::string id(elemento.inputName);
            if (id.empty() || !sistema.valorCambio(id)) return false;
            if (auto* d = elemento.getComponent<DeslizadorUI>()) {
                d->datos().valor = sistema.valorActual(id, d->datos().valor);
            }
            if (auto* c = elemento.getComponent<CasillaUI>()) {
                c->datos().marcada = sistema.marcadoActual(id, c->datos().marcada);
            }
            if (auto* dp = elemento.getComponent<DesplegableUI>()) {
                dp->datos().indiceSeleccionado =
                    sistema.indiceSeleccionadoActual(id, dp->datos().indiceSeleccionado);
            }
            return false;
        },
        0);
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
