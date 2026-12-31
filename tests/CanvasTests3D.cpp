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
// Pruebas headless del Canvas en modo Camara y Mundo: tamano y ubicacion del
// plano, corte del raton, pixeles, orden de los impactos y que objetos
// conservan la transformacion.
#include <cmath>
#include <cstdio>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "../FunshiEngineGL/src/Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Colliders/CubeCollider.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Escena/Transform.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Interfaz/CanvasUI.h"
#include "../FunshiEngineGL/src/Objetos/GameObject.h"
#include "../FunshiEngineGL/src/Objetos/GameObjectFactory.h"
#include "../FunshiEngineGL/src/Scenes/Juego/Canvas3D.h"
#include "../FunshiEngineGL/src/Scenes/Juego/PlanoCanvas.h"
#include "../FunshiEngineGL/src/Scenes/Juego/RecolectorCanvas.h"

extern int total;
extern int fallos;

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
bool cerca(const glm::vec3& a, const glm::vec3& b) {
    return cerca(a.x, b.x) && cerca(a.y, b.y) && cerca(a.z, b.z);
}

struct Escena3D {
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
    ~Escena3D() {
        while (!objetos.empty()) objetos.pop_back();
    }
};

Canvas& canvasEnModo(GameObject& o, int modo, float ancho = 200.f, float alto = 100.f) {
    auto c = std::make_unique<Canvas>();
    auto d = c->datos();
    d.modo = static_cast<std::uint8_t>(modo);
    d.referencia[0] = ancho;
    d.referencia[1] = alto;
    d.pixelesPorUnidad = 100.f;
    c->fijarDatos(d);
    Canvas& ref = *c;
    o.addComponent(std::move(c));
    return ref;
}

void tamanoDelPlano() {
    float w = 0.f, h = 0.f;
    PlanoCanvasUtil::tamanoPlanoCamara(false, 60.f, 0.f, 1.f, 1.f, w, h);
    CHECK(cerca(h, 2.f * std::tan(glm::radians(30.f))) && cerca(w, h),
          "fov 60 a distancia 1");
    PlanoCanvasUtil::tamanoPlanoCamara(false, 60.f, 0.f, 2.f, 10.f, w, h);
    CHECK(cerca(h, 20.f * std::tan(glm::radians(30.f))) && cerca(w, 2.f * h),
          "fov 60 a distancia 10 con aspecto 2");
    PlanoCanvasUtil::tamanoPlanoCamara(false, 90.f, 0.f, 1.f, 1.f, w, h);
    CHECK(cerca(h, 2.f), "fov 90 a distancia 1");
    PlanoCanvasUtil::tamanoPlanoCamara(false, 90.f, 0.f, 1.5f, 10.f, w, h);
    CHECK(cerca(h, 20.f) && cerca(w, 30.f), "fov 90 a distancia 10");
    PlanoCanvasUtil::tamanoPlanoCamara(true, 90.f, 3.f, 2.f, 50.f, w, h);
    CHECK(cerca(h, 6.f) && cerca(w, 12.f), "en ortografica no depende de la distancia");
}

void planoDeMundo() {
    // 200 x 100 pixeles a 100 por unidad: 2 x 1 unidades, centrado en el
    // objeto y mirando a +Z.
    const PlanoCanvas p = PlanoCanvasUtil::deMundo(glm::mat4(1.f), 200.f, 100.f, 100.f);
    CHECK(p.valido(), "plano valido");
    CHECK(cerca(p.centro(), glm::vec3(0.f)), "centrado en el objeto");
    CHECK(cerca(p.punto(0, 0), glm::vec3(-1.f, 0.5f, 0.f)), "pixel 0,0 arriba a la izquierda");
    CHECK(cerca(p.punto(200, 100), glm::vec3(1.f, -0.5f, 0.f)), "esquina de abajo a la derecha");
    CHECK(cerca(p.normal(), glm::vec3(0.f, 0.f, 1.f)), "mira hacia +Z");

    const PlanoCanvas doble = PlanoCanvasUtil::deMundo(
        glm::scale(glm::mat4(1.f), glm::vec3(2.f)), 200.f, 100.f, 50.f);
    CHECK(cerca(doble.punto(200, 0), glm::vec3(4.f, 2.f, 0.f)),
          "la escala del objeto y los pixeles por unidad se multiplican");
}

void planoDeCamara() {
    // Camara en el origen mirando a -Z (vista identidad), fov 90, a 10.
    const PlanoCanvas p = PlanoCanvasUtil::deCamara(glm::mat4(1.f), false, 90.f, 0.f, 2.f,
                                                    10.f, 1920.f, 960.f);
    CHECK(p.valido(), "plano valido");
    CHECK(cerca(p.centro(), glm::vec3(0.f, 0.f, -10.f)), "a la distancia, en el eje");
    CHECK(cerca(p.punto(0, 0), glm::vec3(-20.f, 10.f, -10.f)),
          "la esquina coincide con la del frustum");
    CHECK(cerca(p.normal(), glm::vec3(0.f, 0.f, 1.f)), "mira hacia la camara");

    // Camara movida: el plano la sigue.
    const glm::mat4 vista = glm::lookAt(glm::vec3(5.f, 0.f, 0.f), glm::vec3(5.f, 0.f, -1.f),
                                        glm::vec3(0.f, 1.f, 0.f));
    const PlanoCanvas q =
        PlanoCanvasUtil::deCamara(vista, false, 90.f, 0.f, 1.f, 2.f, 100.f, 100.f);
    CHECK(cerca(q.centro(), glm::vec3(5.f, 0.f, -2.f)), "sigue a la camara");
}

void corteDelRayo() {
    const PlanoCanvas p = PlanoCanvasUtil::deMundo(glm::mat4(1.f), 200.f, 100.f, 100.f);
    float x = 0, y = 0, t = 0;
    CHECK(PlanoCanvasUtil::cortar(p, glm::vec3(0, 0, 5), glm::vec3(0, 0, -1), x, y, t),
          "el rayo de frente corta");
    CHECK(cerca(x, 100.f) && cerca(y, 50.f) && cerca(t, 5.f), "en el centro, a 5");
    CHECK(PlanoCanvasUtil::cortar(p, glm::vec3(-0.5f, 0.25f, 5), glm::vec3(0, 0, -1), x, y, t) &&
              cerca(x, 50.f) && cerca(y, 25.f),
          "coordenadas locales con y hacia abajo");
    CHECK(!PlanoCanvasUtil::cortar(p, glm::vec3(0, 0, -5), glm::vec3(0, 0, -1), x, y, t),
          "el plano detras del rayo no cuenta");
    CHECK(!PlanoCanvasUtil::cortar(p, glm::vec3(0, 0, 5), glm::vec3(1, 0, 0), x, y, t),
          "paralelo no corta");
    CHECK(!PlanoCanvasUtil::cortar(p, glm::vec3(3, 0, 5), glm::vec3(0, 0, -1), x, y, t),
          "fuera del rectangulo no cuenta");
    // Por detras del Canvas tambien se puede pulsar (el plano no tiene cara).
    CHECK(PlanoCanvasUtil::cortar(p, glm::vec3(0, 0, -5), glm::vec3(0, 0, 1), x, y, t) &&
              cerca(x, 100.f),
          "desde atras corta igual");

    float px = 0, py = 0;
    PlanoCanvasUtil::pixelDe(p, glm::vec3(0.5f, -0.25f, 3.f), px, py);
    CHECK(cerca(px, 150.f) && cerca(py, 75.f), "pixel de un punto fuera del plano");
}

void ordenDeImpactos() {
    Escena3D e;
    GameObject& lejos = e.crear("Lejos");
    canvasEnModo(lejos, Canvas3D::Mundo);
    GameObject& cerca1 = e.crear("Cerca");
    canvasEnModo(cerca1, Canvas3D::Mundo);
    GameObject& hud = e.crear("Hud");
    canvasEnModo(hud, Canvas3D::Camara);
    std::vector<Canvas3D::Impacto> v = {
        {&lejos, 0, 0, 9.f}, {&cerca1, 0, 0, 2.f}, {&hud, 0, 0, 20.f}};
    Canvas3D::ordenarImpactos(v);
    CHECK(v[0].canvas == &hud, "primero el de camara aunque este mas lejos");
    CHECK(v[1].canvas == &cerca1 && v[2].canvas == &lejos,
          "despues los de mundo, el mas cercano primero");
}

void modosYTransformacion() {
    Escena3D e;
    GameObject& pantalla = e.crear("Pantalla");
    canvasEnModo(pantalla, Canvas3D::Pantalla);
    GameObject& mundo = e.crear("Mundo");
    canvasEnModo(mundo, Canvas3D::Mundo);
    GameObject& camara = e.crear("CanvasCamara");
    canvasEnModo(camara, Canvas3D::Camara);
    GameObject& elemento = e.crear("Elemento", &mundo);
    GameObject& suelto = e.crear("Suelto");

    const auto pantallas = Canvas3D::recolectarPantalla(&e.lista);
    const auto escena = Canvas3D::recolectar(&e.lista);
    CHECK(pantallas.size() == 1 && pantallas[0] == &pantalla, "solo el de pantalla");
    CHECK(escena.size() == 2, "camara y mundo van a la escena");

    CHECK(RecolectorCanvas::sinTransformacion(pantalla), "el canvas de pantalla no la usa");
    CHECK(!RecolectorCanvas::sinTransformacion(mundo), "el canvas de mundo la conserva");
    CHECK(RecolectorCanvas::sinTransformacion(camara), "el de camara no la usa");
    CHECK(RecolectorCanvas::sinTransformacion(elemento), "sus elementos no la usan");
    CHECK(!RecolectorCanvas::sinTransformacion(suelto), "un objeto fuera de la interfaz");

    float w = 0, h = 0;
    Canvas3D::tamano(mundo, 1920.f, 1080.f, w, h);
    CHECK(cerca(w, 200.f) && cerca(h, 100.f), "en mundo manda la resolucion de referencia");
    Canvas3D::tamano(camara, 1920.f, 1080.f, w, h);
    CHECK(cerca(w, 1920.f) && cerca(h, 1080.f), "en camara manda la vista");
}

// Reparto por modo: cada lista conserva el orden del Canvas (estable entre
// iguales) y deja fuera los anidados.
void ordenDeRecoleccionPorModo() {
    Escena3D e;
    auto conOrden = [](Canvas& c, int orden) {
        auto d = c.datos();
        d.orden = orden;
        c.fijarDatos(d);
    };
    GameObject& p1 = e.crear("P1");
    conOrden(canvasEnModo(p1, Canvas3D::Pantalla), 2);
    GameObject& m1 = e.crear("M1");
    conOrden(canvasEnModo(m1, Canvas3D::Mundo), 1);
    GameObject& p2 = e.crear("P2");
    conOrden(canvasEnModo(p2, Canvas3D::Pantalla), 1);
    GameObject& c1 = e.crear("C1");
    conOrden(canvasEnModo(c1, Canvas3D::Camara), 2);
    GameObject& m2 = e.crear("M2");
    conOrden(canvasEnModo(m2, Canvas3D::Mundo), 1);
    GameObject& anidado = e.crear("Anidado", &p1);
    conOrden(canvasEnModo(anidado, Canvas3D::Mundo), 0);

    const auto pantallas = Canvas3D::recolectarPantalla(&e.lista);
    const auto escena = Canvas3D::recolectar(&e.lista);
    CHECK(pantallas.size() == 2 && pantallas[0] == &p2 && pantallas[1] == &p1,
          "los de pantalla por orden del Canvas");
    CHECK(escena.size() == 3 && escena[0] == &m1 && escena[1] == &m2 &&
              escena[2] == &c1,
          "los de camara y mundo por orden del Canvas, estable entre iguales");

    std::vector<GameObject*> repartidaPantalla = {&m1};
    std::vector<GameObject*> repartidaEscena = {&p1, &p2, &m1, &m2};
    Canvas3D::recolectarPorModo(&e.lista, repartidaPantalla, repartidaEscena);
    CHECK(repartidaPantalla == pantallas && repartidaEscena == escena,
          "una sola recoleccion repartida por modo da las mismas listas");
    ListaDE<GameObject*> vacia;
    Canvas3D::recolectarPorModo(&vacia, repartidaPantalla, repartidaEscena);
    CHECK(repartidaPantalla.empty() && repartidaEscena.empty(),
          "sin canvases las dos listas quedan vacias");
}

void impactosEnEscena() {
    Escena3D e;
    GameObject& atras = e.crear("Atras");
    canvasEnModo(atras, Canvas3D::Mundo);
    atras.getComponent<Transform>()->setTranslatef(0.f, 0.f, -4.f);
    GameObject& adelante = e.crear("Adelante");
    canvasEnModo(adelante, Canvas3D::Mundo);
    GameObject& sinCamara = e.crear("HudSinCamara");
    canvasEnModo(sinCamara, Canvas3D::Camara);

    const auto canvases = Canvas3D::recolectar(&e.lista);
    auto v = Canvas3D::impactos(canvases, &e.lista, nullptr, nullptr, glm::vec3(0, 0, 5),
                                glm::vec3(0, 0, -1), 800.f, 600.f);
    CHECK(v.size() == 2, "los dos de mundo; el de camara sin camara no se ubica");
    if (v.size() == 2) {
        CHECK(v[0].canvas == &adelante && cerca(v[0].t, 5.f), "el de adelante primero");
        CHECK(v[1].canvas == &atras && cerca(v[1].t, 9.f), "despues el de atras");
    }

    // Una caja entre los dos tapa al de atras.
    GameObject& caja = e.crear("Caja");
    caja.getComponent<Transform>()->setTranslatef(0.f, 0.f, -2.f);
    caja.addComponent(std::make_unique<CubeCollider>(0.5f, caja.getComponent<Transform>(), &caja));
    CHECK(Canvas3D::distanciaColisionador(&e.lista, glm::vec3(0, 0, 5), glm::vec3(0, 0, -1)) <
              7.f,
          "la caja corta el rayo a 6.5");
    v = Canvas3D::impactos(canvases, &e.lista, nullptr, nullptr, glm::vec3(0, 0, 5),
                           glm::vec3(0, 0, -1), 800.f, 600.f);
    CHECK(v.size() == 1 && v[0].canvas == &adelante, "la caja tapa al de atras");
}

} // namespace

void pruebasCanvas3D() {
    tamanoDelPlano();
    planoDeMundo();
    planoDeCamara();
    corteDelRayo();
    ordenDeImpactos();
    modosYTransformacion();
    ordenDeRecoleccionPorModo();
    impactosEnEscena();
}
