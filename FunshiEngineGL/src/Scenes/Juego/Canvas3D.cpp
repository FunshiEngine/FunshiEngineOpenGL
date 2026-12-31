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
#include "Canvas3D.h"

#include <algorithm>
#include <cmath>
#include <limits>

#include <glm/gtc/type_ptr.hpp>

#include "RecolectorCanvas.h"
#include "../../Objetos/Componentes/Escena/CameraComponent.h"
#include "../../Objetos/Componentes/Colliders/CubeCollider.h"
#include "../../Objetos/Componentes/Colliders/CapsuleCollider.h"
#include "../../Objetos/Componentes/Colliders/EsfereCollider.h"
#include "../../Objetos/Componentes/Escena/Transform.h"
#include "../../Objetos/Componentes/Interfaz/CanvasUI.h"
#include "../../Objetos/GameObject.h"

namespace Canvas3D {

int modoDe(GameObject& canvas) {
    const Canvas* c = canvas.getComponent<Canvas>();
    if (!c) return Pantalla;
    const int modo = c->datos().modo;
    return (modo == Camara || modo == Mundo) ? modo : Pantalla;
}

std::vector<GameObject*> recolectar(ListaDE<GameObject*>* objetos, SceneRegistry* registro) {
    std::vector<GameObject*> salida = RecolectorCanvas::recolectar(objetos, registro);
    salida.erase(std::remove_if(salida.begin(), salida.end(),
                                [](GameObject* o) { return modoDe(*o) == Pantalla; }),
                 salida.end());
    return salida;
}

std::vector<GameObject*> recolectarPantalla(ListaDE<GameObject*>* objetos,
                                            SceneRegistry* registro) {
    std::vector<GameObject*> salida = RecolectorCanvas::recolectar(objetos, registro);
    salida.erase(std::remove_if(salida.begin(), salida.end(),
                                [](GameObject* o) { return modoDe(*o) != Pantalla; }),
                 salida.end());
    return salida;
}

void recolectarPorModo(ListaDE<GameObject*>* objetos, std::vector<GameObject*>& pantalla,
                       std::vector<GameObject*>& escena, SceneRegistry* registro) {
    pantalla.clear();
    escena.clear();
    // Particion estable: cada canvas va a su lista en el orden de la
    // recoleccion, el mismo que dejan recolectarPantalla y recolectar.
    for (GameObject* o : RecolectorCanvas::recolectar(objetos, registro)) {
        if (modoDe(*o) == Pantalla) {
            pantalla.push_back(o);
        } else {
            escena.push_back(o);
        }
    }
}

GameObject* camaraDe(GameObject& canvas, ListaDE<GameObject*>* objetos,
                     GameObject* camaraJuego) {
    const Canvas* c = canvas.getComponent<Canvas>();
    if (!c || c->datos().camara.empty() || !objetos || objetos->isEmpty())
        return camaraJuego;
    Position<GameObject*>* pos = objetos->first();
    while (pos) {
        GameObject* o = pos->getElement();
        if (o && o->inputName == c->datos().camara && o->getComponent<CameraComponent>())
            return o;
        pos = (pos != objetos->last()) ? objetos->next(pos) : nullptr;
    }
    return camaraJuego;
}

void tamano(GameObject& canvas, float anchoVista, float altoVista, float& ancho,
            float& alto) {
    const Canvas* c = canvas.getComponent<Canvas>();
    if (c && modoDe(canvas) == Mundo) {
        ancho = std::max(1.0f, c->datos().referencia[0]);
        alto = std::max(1.0f, c->datos().referencia[1]);
        return;
    }
    ancho = std::max(0.0f, anchoVista);
    alto = std::max(0.0f, altoVista);
}

bool plano(GameObject& canvas, GameObject* camara, float anchoVista, float altoVista,
           PlanoCanvas& salida) {
    const Canvas* c = canvas.getComponent<Canvas>();
    if (!c) return false;
    float ancho = 0.0f;
    float alto = 0.0f;
    tamano(canvas, anchoVista, altoVista, ancho, alto);
    if (ancho <= 0.0f || alto <= 0.0f) return false;

    if (modoDe(canvas) == Mundo) {
        Transform* t = canvas.getGlobalTransform();
        if (!t) return false;
        float modelo[16];
        buildMatrixFromTransform(t, modelo);
        salida = PlanoCanvasUtil::deMundo(glm::make_mat4(modelo), ancho, alto,
                                          c->datos().pixelesPorUnidad);
        return salida.valido();
    }
    if (modoDe(canvas) != Camara || !camara) return false;
    CameraComponent* cam = camara->getComponent<CameraComponent>();
    if (!cam) return false;
    float vista[16];
    cam->getViewMatrix(vista);
    salida = PlanoCanvasUtil::deCamara(
        glm::make_mat4(vista), cam->getProjection() == CameraComponent::Projection::Orthographic,
        cam->getFov(), cam->getOrthoSize(), ancho / alto,
        // Mas cerca que el plano cercano la camara no lo veria.
        std::max(c->datos().distancia, cam->getNearPlane() * 1.05f), ancho, alto);
    return salida.valido();
}

void ordenarImpactos(std::vector<Impacto>& impactos) {
    std::stable_sort(impactos.begin(), impactos.end(),
                     [](const Impacto& a, const Impacto& b) {
                         const bool camaraA = a.canvas && modoDe(*a.canvas) == Camara;
                         const bool camaraB = b.canvas && modoDe(*b.canvas) == Camara;
                         if (camaraA != camaraB) return camaraA;
                         return a.t < b.t;
                     });
}

namespace {

// Corte de un rayo (en el espacio de la caja) con una caja alineada a los
// ejes; `t` es la entrada, o 0 si el origen esta adentro.
bool cortarCaja(const glm::vec3& o, const glm::vec3& d, const glm::vec3& min,
                const glm::vec3& max, float& t) {
    float t0 = 0.0f;
    float t1 = std::numeric_limits<float>::max();
    for (int i = 0; i < 3; ++i) {
        if (std::fabs(d[i]) < 1e-8f) {
            if (o[i] < min[i] || o[i] > max[i]) return false;
            continue;
        }
        float a = (min[i] - o[i]) / d[i];
        float b = (max[i] - o[i]) / d[i];
        if (a > b) std::swap(a, b);
        t0 = std::max(t0, a);
        t1 = std::min(t1, b);
        if (t0 > t1) return false;
    }
    t = t0;
    return true;
}

} // namespace

float distanciaColisionador(ListaDE<GameObject*>* objetos, const glm::vec3& origen,
                            const glm::vec3& direccion) {
    float mejor = std::numeric_limits<float>::max();
    if (!objetos || objetos->isEmpty()) return mejor;
    Position<GameObject*>* pos = objetos->first();
    while (pos) {
        GameObject* o = pos->getElement();
        pos = (pos != objetos->last()) ? objetos->next(pos) : nullptr;
        if (!o) continue;
        glm::vec3 medio(0.0f);
        if (auto* esfera = o->getComponent<EsfereCollider>()) {
            medio = glm::vec3(esfera->getRadio());
        } else if (auto* capsula = o->getComponent<CapsuleCollider>()) {
            float media[3];
            capsula->mediaCaja(media);
            medio = glm::vec3(media[0], media[1], media[2]);
        } else if (auto* cubo = o->getComponent<CubeCollider>()) {
            const float* h = cubo->getHalfExtents();
            medio = glm::vec3(h[0], h[1], h[2]);
        } else {
            continue;
        }
        if (medio.x <= 0.0f || medio.y <= 0.0f || medio.z <= 0.0f ||
            RecolectorCanvas::canvasRaiz(*o))
            continue;
        Transform* tr = o->getGlobalTransform();
        if (!tr) continue;
        float modeloArr[16];
        buildMatrixFromTransform(tr, modeloArr);
        const glm::mat4 modelo = glm::make_mat4(modeloArr);
        const glm::mat4 inversa = glm::inverse(modelo);
        const glm::vec3 oLocal = glm::vec3(inversa * glm::vec4(origen, 1.0f));
        const glm::vec3 dLocal = glm::vec3(inversa * glm::vec4(direccion, 0.0f));
        float t = 0.0f;
        if (!cortarCaja(oLocal, dLocal, -medio, medio, t)) continue;
        // La escala del objeto no cambia el parametro del rayo (la direccion
        // local no se normaliza), asi que t ya es la distancia del mundo.
        mejor = std::min(mejor, t);
    }
    return mejor;
}

std::vector<Impacto> impactos(const std::vector<GameObject*>& canvases,
                              ListaDE<GameObject*>* objetos, GameObject* camaraJuego,
                              const GameObject* soloCamara, const glm::vec3& origen, const glm::vec3& direccion,
                              float anchoVista, float altoVista) {
    std::vector<Impacto> salida;
    for (GameObject* canvas : canvases) {
        if (!canvas) continue;
        const int modo = modoDe(*canvas);
        GameObject* camara = nullptr;
        if (modo == Camara) {
            camara = camaraDe(*canvas, objetos, camaraJuego);
            if (!camara || (soloCamara && camara != soloCamara)) continue;
        } else if (modo != Mundo) {
            continue;
        }
        PlanoCanvas p;
        if (!plano(*canvas, camara, anchoVista, altoVista, p)) continue;
        Impacto i;
        i.canvas = canvas;
        if (PlanoCanvasUtil::cortar(p, origen, direccion, i.x, i.y, i.t))
            salida.push_back(i);
    }
    if (salida.empty()) return salida;
    const float oclusor = distanciaColisionador(objetos, origen, direccion);
    salida.erase(std::remove_if(salida.begin(), salida.end(),
                                [oclusor](const Impacto& i) { return i.t > oclusor; }),
                 salida.end());
    ordenarImpactos(salida);
    return salida;
}

} // namespace Canvas3D
