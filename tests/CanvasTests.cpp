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
// Pruebas headless del Canvas: que objetos de la escena se dibujan, en que
// orden, con que rectangulo y que widget recibe el raton.

#include <cmath>
#include <cstdio>
#include <initializer_list>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "../FunshiEngineGL/src/Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Interfaz/CanvasUI.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Nucleo/CatalogoComponentes.h"
#include "../FunshiEngineGL/src/Objetos/GameObject.h"
#include "../FunshiEngineGL/src/Objetos/GameObjectFactory.h"
#include "../FunshiEngineGL/src/Scenes/Juego/RecolectorCanvas.h"
#include "../FunshiEngineGL/src/UI/SistemaUI.h"

int total = 0;
int fallos = 0;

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

bool cerca(float a, float b) { return std::fabs(a - b) < 0.01f; }

// Arbol de objetos de prueba. Los objetos viven mientras viva la escena; los
// hijos se crean despues que sus padres, asi que se destruyen antes.
struct Escena {
    std::vector<std::unique_ptr<GameObject>> objetos;
    ListaDE<GameObject*> lista;

    GameObject& crear(const std::string& nombre, GameObject* padre = nullptr) {
        auto obj = GameObjectFactory::createSimpleObject(nullptr);
        std::snprintf(obj->inputName, sizeof(obj->inputName), "%s", nombre.c_str());
        if (padre) obj->setParentEntity(padre);
        GameObject& ref = *obj;
        lista.addLast(obj.get());
        objetos.push_back(std::move(obj));
        return ref;
    }

    ~Escena() {
        while (!objetos.empty()) objetos.pop_back();
    }
};

Canvas& conCanvas(GameObject& o, int orden = 0) {
    auto c = std::make_unique<Canvas>();
    c->datos().orden = orden;
    // Una pantalla de 1920x1080 con referencia 1920x1080 deja la escala en 1.
    Canvas& ref = *c;
    o.addComponent(std::move(c));
    return ref;
}

RectTransformUI& conRect(GameObject& o, float x, float y, float ancho,
                         float alto) {
    // Anclado arriba a la izquierda con el pivote en la misma esquina: la
    // posicion es la esquina del elemento.
    auto rt = std::make_unique<RectTransformUI>();
    auto& d = rt->datos();
    d.anclaMin[0] = d.anclaMax[0] = d.pivote[0] = 0.0f;
    d.anclaMin[1] = d.anclaMax[1] = d.pivote[1] = 0.0f;
    d.posicion[0] = x;
    d.posicion[1] = y;
    d.tamano[0] = ancho;
    d.tamano[1] = alto;
    RectTransformUI& ref = *rt;
    o.addComponent(std::move(rt));
    return ref;
}

template <typename T>
T& con(GameObject& o) {
    auto c = std::make_unique<T>();
    T& ref = *c;
    o.addComponent(std::move(c));
    return ref;
}

void recoleccion() {
    Escena e;
    GameObject& arriba = e.crear("Arriba");
    conCanvas(arriba, 5);
    GameObject& abajo = e.crear("Abajo");
    conCanvas(abajo, -1);
    GameObject& apagado = e.crear("Apagado");
    conCanvas(apagado);
    apagado.setState(false);
    GameObject& anidado = e.crear("Anidado", &abajo);
    conCanvas(anidado, 99);
    e.crear("SinCanvas");

    const auto canvases = RecolectorCanvas::recolectar(&e.lista);
    CHECK(canvases.size() == 2, "solo los canvas activos y no anidados");
    CHECK(canvases.size() == 2 && canvases[0] == &abajo && canvases[1] == &arriba,
          "ordenados por su orden");
    CHECK(RecolectorCanvas::recolectar(nullptr).empty(), "lista nula");
}

void ordenYRectangulos() {
    Escena e;
    GameObject& raiz = e.crear("Canvas");
    conCanvas(raiz);
    GameObject& fondo = e.crear("Fondo", &raiz);
    conRect(fondo, 100, 50, 400, 300);
    con<PanelUI>(fondo);
    GameObject& titulo = e.crear("Titulo", &fondo);
    conRect(titulo, 10, 20, 200, 40);
    con<TextoUI>(titulo).datos().tamanoFuente = 30.0f;
    GameObject& oculto = e.crear("Oculto", &raiz);
    conRect(oculto, 0, 0, 10, 10);
    con<PanelUI>(oculto);
    oculto.setState(false);
    GameObject& nietoOculto = e.crear("NietoOculto", &oculto);
    conRect(nietoOculto, 0, 0, 10, 10);
    con<PanelUI>(nietoOculto);
    GameObject& grupo = e.crear("Grupo", &raiz);  // sin RectTransformUI
    GameObject& estirado = e.crear("Estirado", &grupo);
    auto& rt = conRect(estirado, 0, 0, -20, -20);
    rt.datos().anclaMax[0] = rt.datos().anclaMax[1] = 1.0f;
    rt.datos().pivote[0] = rt.datos().pivote[1] = 0.5f;
    con<ImagenUI>(estirado);

    LienzoUI lienzo;
    RecolectorCanvas::construir(raiz, 1920, 1080, lienzo);
    const auto& rects = lienzo.layout(1920, 1080);
    const auto& w = lienzo.widgets();
    CHECK(w.size() == 3, "panel, texto e imagen; nada de lo oculto");
    if (w.size() != 3) return;
    CHECK(w[0].id == "Fondo" && w[0].tipo == TipoWidgetUI::Panel, "el padre primero");
    CHECK(w[1].id == "Titulo" && w[1].tipo == TipoWidgetUI::Etiqueta, "luego su hijo");
    CHECK(w[2].id == "Estirado", "el hijo de un objeto sin rectangulo");
    CHECK(cerca(rects[0].x, 100) && cerca(rects[0].y, 50) &&
              cerca(rects[0].ancho, 400) && cerca(rects[0].alto, 300),
          "rectangulo del panel");
    CHECK(cerca(rects[1].x, 110) && cerca(rects[1].y, 70) &&
              cerca(rects[1].ancho, 200),
          "el hijo se coloca dentro del padre");
    CHECK(cerca(rects[2].x, 10) && cerca(rects[2].y, 10) &&
              cerca(rects[2].ancho, 1900) && cerca(rects[2].alto, 1060),
          "sin rectangulo propio, el hijo usa el del canvas");
    CHECK(w[2].tipo == TipoWidgetUI::Panel,
          "una imagen sin textura se dibuja como rectangulo");

    // A media resolucion el tamano y el texto se escalan a la mitad.
    RecolectorCanvas::construir(raiz, 960, 540, lienzo);
    const auto& mitad = lienzo.layout(960, 540);
    CHECK(lienzo.widgets().size() == 3 && cerca(mitad[0].x, 50) &&
              cerca(mitad[0].ancho, 200),
          "escala con la pantalla");
    CHECK(lienzo.widgets().size() == 3 &&
              cerca(lienzo.widgets()[1].tamanoTexto, 15.0f),
          "el texto escala con la pantalla");

    auto nombres = RecolectorCanvas::nombresDeElementos(raiz);
    CHECK(nombres.size() == 5, "elementos con rectangulo, tambien los ocultos");
    CHECK(RecolectorCanvas::elementoPorNombre(raiz, "Titulo") == &titulo,
          "busca un elemento por nombre");
    CHECK(RecolectorCanvas::elementoPorNombre(raiz, "Grupo") == nullptr,
          "un objeto sin rectangulo no es elemento");
}

void boton() {
    Escena e;
    GameObject& raiz = e.crear("Canvas");
    conCanvas(raiz);
    GameObject& b = e.crear("Jugar", &raiz);
    conRect(b, 0, 0, 100, 40);
    auto& datos = con<BotonUI>(b).datos();
    datos.colorSobre[0] = 0.9f;
    auto& img = con<ImagenUI>(b).datos();
    img.color[3] = 0.5f;
    img.rutaTextura = "ui/boton.png";
    con<PanelUI>(b);
    con<TextoUI>(b);

    LienzoUI lienzo;
    RecolectorCanvas::construir(raiz, 1920, 1080, lienzo);
    const auto& w = lienzo.widgets();
    CHECK(w.size() == 3, "panel debajo, boton y texto encima");
    if (w.size() != 3) return;
    CHECK(w[0].tipo == TipoWidgetUI::Panel, "el panel va debajo del boton");
    CHECK(w[1].tipo == TipoWidgetUI::Boton && w[1].coloresDeEstado, "boton");
    CHECK(cerca(w[1].colorSobre.r, 0.9f) && cerca(w[1].color.a, 0.5f) &&
              w[1].rutaTextura == "ui/boton.png",
          "el boton tine su imagen con el color del estado");
    CHECK(w[2].tipo == TipoWidgetUI::Etiqueta, "texto encima del boton");
}

// Con el raton sobre un boton: lo recibe si nada lo tapa; un panel que tapa
// el raton y esta encima lo bloquea; un texto encima no.
void raton() {
    Escena e;
    GameObject& raiz = e.crear("Canvas");
    conCanvas(raiz);
    GameObject& b = e.crear("Jugar", &raiz);
    conRect(b, 0, 0, 100, 40);
    con<BotonUI>(b);
    GameObject& etiqueta = e.crear("Etiqueta", &b);
    conRect(etiqueta, 0, 0, 100, 40);
    con<TextoUI>(etiqueta);

    EntradaUI entrada;
    entrada.posicion = Vec2UI{50, 20};
    entrada.botonIzquierdo = true;
    entrada.clicIzquierdo = true;

    LienzoUI lienzo;
    SistemaUI sistema;
    RecolectorCanvas::construir(raiz, 1920, 1080, lienzo);
    lienzo.layout(1920, 1080);
    sistema.actualizar(lienzo, entrada);
    CHECK(sistema.fuePulsado("Jugar"), "el texto no tapa el boton");
    CHECK(sistema.ratonTapado(), "el raton queda sobre la interfaz");

    GameObject& tapa = e.crear("Tapa", &raiz);
    conRect(tapa, 0, 0, 1920, 1080);
    con<PanelUI>(tapa);
    RecolectorCanvas::construir(raiz, 1920, 1080, lienzo);
    lienzo.layout(1920, 1080);
    sistema.actualizar(lienzo, entrada);
    CHECK(!sistema.fuePulsado("Jugar"), "un panel encima bloquea el boton");
    CHECK(sistema.ratonTapado(), "el panel tapa el raton");

    tapa.getComponent<PanelUI>()->datos().bloqueaRaton = false;
    RecolectorCanvas::construir(raiz, 1920, 1080, lienzo);
    lienzo.layout(1920, 1080);
    sistema.actualizar(lienzo, entrada);
    CHECK(sistema.fuePulsado("Jugar"), "un panel que no tapa deja pasar");

    b.getComponent<BotonUI>()->datos().interactivo = false;
    RecolectorCanvas::construir(raiz, 1920, 1080, lienzo);
    lienzo.layout(1920, 1080);
    sistema.actualizar(lienzo, entrada);
    CHECK(!sistema.fuePulsado("Jugar") && !sistema.ratonTapado(),
          "un boton no interactivo no recibe el raton");
}

} // namespace

// Los elementos solo se agregan dentro de un Canvas, en el objeto o en un padre.
void requisitoCanvas() {
    const auto& catalogo = CatalogoComponentes::instancia();
    auto suelto = GameObjectFactory::createSimpleObject(nullptr, "Suelto");
    auto lienzo = GameObjectFactory::createSimpleObject(nullptr, "Lienzo");
    lienzo->addComponent(std::make_unique<Canvas>());
    auto hijo = GameObjectFactory::createSimpleObject(nullptr, "Hijo");
    hijo->setParentEntity(lienzo.get());
    for (const char* tipo : {"RectTransformUI", "ImagenUI", "PanelUI", "TextoUI", "BotonUI",
                             "GrupoUI", "DeslizadorUI", "CasillaUI", "DesplegableUI"}) {
        const DescriptorComponente* d = catalogo.buscar(tipo);
        CHECK(d && d->prerequisito, std::string(tipo) + " declara que necesita un Canvas");
        if (!d || !d->prerequisito) continue;
        CHECK(!d->prerequisito(*suelto), std::string(tipo) + " no se agrega fuera de un Canvas");
        CHECK(d->prerequisito(*lienzo) && d->prerequisito(*hijo),
              std::string(tipo) + " se agrega en el Canvas o en un hijo");
    }
    const DescriptorComponente* c = catalogo.buscar("Canvas");
    CHECK(c && (!c->prerequisito || c->prerequisito(*suelto)), "el Canvas se agrega en cualquier objeto");
    CHECK(catalogo.buscar("UIComponent") == nullptr, "la interfaz nativa anterior ya no esta en el catalogo");
}

void elementosResueltos() {
    Escena e;
    GameObject& raiz = e.crear("Canvas");
    conCanvas(raiz);
    GameObject& fondo = e.crear("Fondo", &raiz);
    conRect(fondo, 100, 50, 400, 300);
    GameObject& grupo = e.crear("Grupo", &fondo);  // sin RectTransformUI
    GameObject& boton = e.crear("Boton", &grupo);
    conRect(boton, 10, 20, 160, 40);
    GameObject& oculto = e.crear("Oculto", &raiz);
    conRect(oculto, 0, 0, 10, 10);
    oculto.setState(false);
    GameObject& anidado = e.crear("Anidado", &fondo);
    conCanvas(anidado);
    GameObject& dentro = e.crear("Dentro", &anidado);

    const auto elementos = RecolectorCanvas::resolver(raiz, 960, 540);
    CHECK(elementos.size() == 2, "los elementos activos con rectangulo");
    if (elementos.size() == 2) {
        CHECK(elementos[0].objeto == &fondo && elementos[1].objeto == &boton,
              "en el orden de dibujo");
        CHECK(cerca(elementos[0].rect.x, 50) && cerca(elementos[0].rect.ancho, 200),
              "el rectangulo sigue la escala del canvas");
        CHECK(cerca(elementos[1].padre.x, 50) && cerca(elementos[1].padre.y, 25),
              "el padre de un elemento es el rectangulo donde se coloco");
        CHECK(cerca(elementos[1].rect.x, 55) && cerca(elementos[1].rect.y, 35),
              "el hijo se resuelve dentro de ese padre");
    }
    CHECK(cerca(RecolectorCanvas::escalaDe(raiz, 960, 540), 0.5f),
          "factor de escala del canvas");
    CHECK(cerca(RecolectorCanvas::escalaDe(boton, 960, 540), 1.0f),
          "sin Canvas el factor es 1");
    CHECK(RecolectorCanvas::resolver(boton, 960, 540).empty(),
          "un objeto sin Canvas no tiene elementos");

    CHECK(RecolectorCanvas::canvasRaiz(boton) == &raiz, "el canvas de un elemento");
    CHECK(RecolectorCanvas::canvasRaiz(raiz) == &raiz, "un canvas es su propia raiz");
    CHECK(RecolectorCanvas::canvasRaiz(dentro) == &raiz,
          "dentro de un canvas anidado manda el de afuera");
    GameObject& suelto = e.crear("Suelto");
    CHECK(RecolectorCanvas::canvasRaiz(suelto) == nullptr, "fuera de todo canvas");

    CHECK(RecolectorCanvas::enCanvasDePantalla(raiz) &&
              RecolectorCanvas::enCanvasDePantalla(boton),
          "el canvas de pantalla y sus elementos");
    CHECK(!RecolectorCanvas::enCanvasDePantalla(suelto), "un objeto fuera de la interfaz");
    auto datos = raiz.getComponent<Canvas>()->datos();
    datos.modo = 1;
    raiz.getComponent<Canvas>()->fijarDatos(datos);
    CHECK(!RecolectorCanvas::enCanvasDePantalla(boton),
          "con el canvas fuera del modo pantalla no cuenta");
}

void pruebasCanvas3D();

void alfaDeGrupoYControlesNativosV32() {
    Escena e;
    GameObject& raiz = e.crear("Canvas");
    conCanvas(raiz);

    // M-4: GrupoUI hereda alfa e interactividad multiplicativamente a hijos y nietos.
    GameObject& fila = e.crear("FilaOpciones", &raiz);
    conRect(fila, 100, 100, 500, 300);
    auto& grp1 = con<GrupoUI>(fila).datos();
    grp1.alfa = 0.5f;
    grp1.interactivo = true;

    GameObject& sub = e.crear("SubGrupo", &fila);
    conRect(sub, 0, 0, 400, 200);
    auto& grp2 = con<GrupoUI>(sub).datos();
    grp2.alfa = 0.5f;

    GameObject& panelHijo = e.crear("PanelHijo", &sub);
    conRect(panelHijo, 10, 10, 100, 40);
    con<PanelUI>(panelHijo).datos().color[3] = 0.8f;

    // M-7: DeslizadorUI, CasillaUI, DesplegableUI.
    GameObject& sld = e.crear("VolumenSfx", &raiz);
    conRect(sld, 100, 450, 200, 30);
    auto& dSld = con<DeslizadorUI>(sld).datos();
    dSld.valorMin = 0.0f;
    dSld.valorMax = 100.0f;
    dSld.paso = 10.0f;
    dSld.valor = 20.0f;

    GameObject& chk = e.crear("VsyncCheck", &raiz);
    conRect(chk, 100, 500, 30, 30);
    con<CasillaUI>(chk).datos().marcada = false;

    GameObject& dd = e.crear("ResolucionDrop", &raiz);
    conRect(dd, 100, 560, 200, 36);
    auto& dDd = con<DesplegableUI>(dd).datos();
    dDd.opciones = {"1280x720", "1920x1080", "2560x1440"};
    dDd.indiceSeleccionado = 0;

    LienzoUI lienzo;
    SistemaUI sistema;
    RecolectorCanvas::construir(raiz, 1920, 1080, lienzo);
    lienzo.layout(1920, 1080);

    // Verificar alfa heredada: 0.5 * 0.5 * 0.8 = 0.2.
    const WidgetUI* wPanel = nullptr;
    for (const auto& wi : lienzo.widgets()) {
        if (wi.id == "PanelHijo") {
            wPanel = &wi;
            break;
        }
    }
    CHECK(wPanel && cerca(wPanel->color.a, 0.2f),
          "GrupoUI hereda alfa multiplicativamente (0.5 * 0.5 * 0.8 = 0.2)");

    // Interaccion Deslizador: clic al 75% del ancho (x = 100 + 150 = 250) -> 75 redondeado a paso 10 = 80.
    EntradaUI in;
    in.posicion = Vec2UI{250.0f, 465.0f};
    in.botonIzquierdo = true;
    in.clicIzquierdo = true;
    sistema.actualizar(lienzo, in);
    RecolectorCanvas::sincronizarDesdeSistema(raiz, sistema);
    CHECK(sistema.valorCambio("VolumenSfx") && cerca(sistema.valorActual("VolumenSfx"), 80.0f) &&
              cerca(sld.getComponent<DeslizadorUI>()->datos().valor, 80.0f),
          "DeslizadorUI responde a clic, aplica paso=10 y sincroniza el componente");

    // Soltar boton del raton para liberar el arrastre del deslizador.
    in.botonIzquierdo = false;
    in.clicIzquierdo = false;
    sistema.actualizar(lienzo, in);

    // Hacer clic en CasillaUI -> toggle true.
    in.posicion = Vec2UI{115.0f, 515.0f};
    in.botonIzquierdo = true;
    in.clicIzquierdo = true;
    sistema.actualizar(lienzo, in);
    RecolectorCanvas::sincronizarDesdeSistema(raiz, sistema);
    CHECK(sistema.valorCambio("VsyncCheck") && sistema.marcadoActual("VsyncCheck") &&
              chk.getComponent<CasillaUI>()->datos().marcada,
          "CasillaUI alterna estado marcado y sincroniza el componente");

    in.botonIzquierdo = false;
    in.clicIzquierdo = false;
    sistema.actualizar(lienzo, in);

    // DesplegableUI: primer clic abre lista; segundo clic en opcion 1 (1920x1080) selecciona indice 1.
    RecolectorCanvas::construir(raiz, 1920, 1080, lienzo);
    lienzo.layout(1920, 1080);
    in.posicion = Vec2UI{150.0f, 578.0f};
    in.botonIzquierdo = true;
    in.clicIzquierdo = true;
    sistema.actualizar(lienzo, in);
    CHECK(sistema.desplegableAbierto("ResolucionDrop"),
          "primer clic en DesplegableUI abre su lista");

    // Opcion 0 esta en y=[596, 632], opcion 1 en y=[632, 668] -> y=650.
    in.posicion = Vec2UI{150.0f, 650.0f};
    in.botonIzquierdo = true;
    in.clicIzquierdo = true;
    sistema.actualizar(lienzo, in);
    RecolectorCanvas::sincronizarDesdeSistema(raiz, sistema);
    CHECK(!sistema.desplegableAbierto("ResolucionDrop") &&
              sistema.valorCambio("ResolucionDrop") &&
              sistema.indiceSeleccionadoActual("ResolucionDrop") == 1 &&
              dd.getComponent<DesplegableUI>()->datos().indiceSeleccionado == 1,
          "segundo clic en DesplegableUI elige opcion 1, cierra lista y sincroniza componente");

    // GrupoUI interactivo=false deshabilita controles hijos.
    grp1.interactivo = false;
    GameObject& btnBloq = e.crear("BtnBloq", &fila);
    conRect(btnBloq, 0, 0, 80, 30);
    con<BotonUI>(btnBloq);
    RecolectorCanvas::construir(raiz, 1920, 1080, lienzo);
    lienzo.layout(1920, 1080);
    in.posicion = Vec2UI{140.0f, 115.0f};
    in.botonIzquierdo = true;
    in.clicIzquierdo = true;
    sistema.actualizar(lienzo, in);
    CHECK(!sistema.fuePulsado("BtnBloq"),
          "GrupoUI interactivo=false bloquea interaccion de botones descendientes");
}

int main() {
    recoleccion();
    ordenYRectangulos();
    boton();
    raton();
    requisitoCanvas();
    elementosResueltos();
    alfaDeGrupoYControlesNativosV32();
    pruebasCanvas3D();
    if (fallos == 0) {
        std::cout << "OK: " << total << " comprobaciones" << std::endl;
        return 0;
    }
    std::cout << "FALLOS: " << fallos << " de " << total << std::endl;
    return 1;
}
