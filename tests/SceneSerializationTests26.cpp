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
// Transform global escrito por setters: toda escritura de un Transform pasa
// por sus setters o por su lectura del binario, y el global de los objetos que
// cuelgan de el (hijos, nietos) refleja el valor nuevo en la consulta
// siguiente, al bit y en la misma direccion. Cubre la escritura desde la API
// de scripts en el mismo cuadro, la lectura del binario (del propio Transform
// y del Transform del dueno que escribe un collider) y el SocketHueso, que se
// recalcula en cada consulta aunque ningun Transform cambie.
#include "SceneSerializationTestsDetalle.h"

#include <cstring>

#include "../FunshiEngineGL/src/Objetos/Componentes/Efectos/AnimadorEsqueletico.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Efectos/SocketHueso.h"

namespace {

// Compara posicion, rotacion y escala bit a bit.
bool mismosValores(Transform a, Transform b) {
    return std::memcmp(a.getTranslatef(), b.getTranslatef(), 3 * sizeof(float)) == 0 &&
           std::memcmp(a.getRotatef(), b.getRotatef(), 4 * sizeof(float)) == 0 &&
           std::memcmp(a.getScalef(), b.getScalef(), 3 * sizeof(float)) == 0;
}

// global = padre x hueso x local, descompuesto sobre un Transform nuevo.
Transform componer(const Transform& padre, const glm::mat4& hueso, const Transform& local) {
    float padreMat[16], localMat[16], globalMat[16];
    buildMatrixFromTransform(const_cast<Transform*>(&padre), padreMat);
    buildMatrixFromTransform(const_cast<Transform*>(&local), localMat);
    const glm::mat4 global = glm::make_mat4(padreMat) * hueso * glm::make_mat4(localMat);
    const float* ptr = glm::value_ptr(global);
    for (int i = 0; i < 16; ++i) globalMat[i] = ptr[i];
    Transform resultado;
    decomposeMatrixToTransform(globalMat, &resultado);
    return resultado;
}

Transform componer(const Transform& padre, const Transform& local) {
    return componer(padre, glm::mat4(1.0f), local);
}

// Cadena abuelo -> padre -> hijo -> nieto con transforms que no son
// identidad y su global de referencia calculado desde cero.
struct Cadena {
    GameObject abuelo;
    GameObject padre;
    GameObject hijo;
    GameObject nieto;

    Cadena() {
        padre.setParentEntity(&abuelo);
        hijo.setParentEntity(&padre);
        nieto.setParentEntity(&hijo);
        local(abuelo)->setTranslatef(1.0f, 2.0f, 3.0f);
        local(abuelo)->setRotatef(30.0f, 0.0f, 1.0f, 0.0f);
        local(padre)->setTranslatef(0.5f, -1.0f, 2.0f);
        local(padre)->setScalef(2.0f, 2.0f, 2.0f);
        local(hijo)->setTranslatef(-3.0f, 0.25f, 1.0f);
        local(hijo)->setRotatef(45.0f, 1.0f, 0.0f, 0.0f);
        local(nieto)->setTranslatef(0.0f, 1.5f, -0.5f);
        local(nieto)->setScalef(1.0f, 0.5f, 1.0f);
    }

    ~Cadena() {
        nieto.setParentEntity(nullptr);
        hijo.setParentEntity(nullptr);
        padre.setParentEntity(nullptr);
    }

    static Transform* local(GameObject& o) { return o.getComponent<Transform>(); }

    Transform refPadre() const {
        return componer(*abuelo.getComponent<Transform>(), *padre.getComponent<Transform>());
    }
    Transform refHijo() const { return componer(refPadre(), *hijo.getComponent<Transform>()); }
    Transform refNieto() const { return componer(refHijo(), *nieto.getComponent<Transform>()); }

    bool coincide() {
        return mismosValores(*padre.getGlobalTransform(), refPadre()) &&
               mismosValores(*hijo.getGlobalTransform(), refHijo()) &&
               mismosValores(*nieto.getGlobalTransform(), refNieto());
    }
};

void setterInvalidaHijosYNietos() {
    Cadena c;
    Transform* gPadre = c.padre.getGlobalTransform();
    Transform* gHijo = c.hijo.getGlobalTransform();
    Transform* gNieto = c.nieto.getGlobalTransform();
    CHECK(gPadre != Cadena::local(c.padre) && gHijo != Cadena::local(c.hijo) &&
              gNieto != Cadena::local(c.nieto),
          "con padres que no son identidad el global es la cache de cada objeto");
    CHECK(c.coincide(), "el global de la cadena coincide al bit con la referencia");

    const Transform antesNieto = *gNieto;
    Cadena::local(c.abuelo)->setTranslatef(4.0f, 2.0f, 3.0f);
    CHECK(c.nieto.getGlobalTransform() == gNieto && !mismosValores(*gNieto, antesNieto),
          "un setter del abuelo cambia el global del nieto en la misma direccion");
    CHECK(c.coincide(), "tras el setter del abuelo toda la cadena coincide con la referencia");
    CHECK(c.padre.getGlobalTransform() == gPadre && c.hijo.getGlobalTransform() == gHijo,
          "las direcciones de los globales no cambian entre consultas");

    // El nieto se consulta antes que sus ancestros: la consulta sube sola.
    Cadena::local(c.padre)->setRotatef(60.0f, 0.0f, 0.0f, 1.0f);
    const Transform nietoTrasPadre = *c.nieto.getGlobalTransform();
    CHECK(mismosValores(nietoTrasPadre, c.refNieto()),
          "un setter del padre se ve en el nieto consultado primero");
    Cadena::local(c.hijo)->setScalef(1.0f, 3.0f, 1.0f);
    CHECK(mismosValores(*c.nieto.getGlobalTransform(), c.refNieto()) &&
              mismosValores(*c.hijo.getGlobalTransform(), c.refHijo()),
          "un setter de escala del hijo se ve en el hijo y en el nieto");

    // Escribir los mismos valores no cambia nada.
    const Transform igual = *c.nieto.getGlobalTransform();
    Cadena::local(c.abuelo)->setTranslatef(4.0f, 2.0f, 3.0f);
    CHECK(c.nieto.getGlobalTransform() == gNieto &&
              mismosValores(*c.nieto.getGlobalTransform(), igual),
          "un setter con los mismos valores deja el mismo global");

    // Abuelo identidad: el padre devuelve su Transform local (misma
    // direccion) y el hijo compone con el.
    Cadena::local(c.abuelo)->setTranslatef(0.0f, 0.0f, 0.0f);
    Cadena::local(c.abuelo)->setRotatef(0.0f, 0.0f, 1.0f, 0.0f);
    CHECK(c.padre.getGlobalTransform() == Cadena::local(c.padre),
          "con el abuelo en identidad el global del padre es su Transform local");
    CHECK(c.hijo.getGlobalTransform() == gHijo &&
              mismosValores(*gHijo, componer(*Cadena::local(c.padre), *Cadena::local(c.hijo))),
          "el hijo compone con el Transform local del padre identidad");
    Cadena::local(c.abuelo)->setRotatef(15.0f, 0.0f, 1.0f, 0.0f);
    CHECK(c.padre.getGlobalTransform() == gPadre && c.coincide(),
          "al dejar la identidad el padre vuelve a su cache y la cadena coincide");

    // Un objeto sin padre devuelve su Transform local.
    CHECK(c.abuelo.getGlobalTransform() == Cadena::local(c.abuelo),
          "sin padre el global es el Transform local");
}

void scriptEscribeYLeeEnElMismoCuadro() {
    const auto* api = MotorScript::tablaApi();
    CHECK(api && api->fijarPosicion && api->posicionGlobalX && api->posicionGlobalY,
          "la tabla de scripts expone fijarPosicion y posicionGlobal");
    if (!api || !api->fijarPosicion || !api->posicionGlobalX) return;

    SceneRegistry reg;
    GameObject* raiz = reg.getRoot();
    GameObject* padre =
        reg.createObject(GameObjectFactory::createSimpleObject(raiz, "PadreScript"), raiz);
    GameObject* hijo =
        reg.createObject(GameObjectFactory::createSimpleObject(padre, "HijoScript"), padre);
    GameObject* nieto =
        reg.createObject(GameObjectFactory::createSimpleObject(hijo, "NietoScript"), hijo);
    padre->getComponent<Transform>()->setTranslatef(1.0f, 0.0f, 0.0f);
    hijo->getComponent<Transform>()->setTranslatef(2.0f, 0.0f, 0.0f);
    nieto->getComponent<Transform>()->setTranslatef(3.0f, 0.0f, 0.0f);
    CHECK(std::fabs(api->posicionGlobalX(nieto) - 6.0f) < 1e-5f,
          "el script lee el global del nieto");

    // Un script mueve al padre y lee el global del nieto en el mismo cuadro.
    api->fijarPosicion(padre, 10.0f, 1.0f, 0.0f);
    CHECK(std::fabs(api->posicionGlobalX(nieto) - 15.0f) < 1e-5f &&
              std::fabs(api->posicionGlobalY(nieto) - 1.0f) < 1e-5f,
          "un script que mueve al padre ve el global nuevo del nieto en el mismo cuadro");
    api->fijarPosicion(hijo, -2.0f, 0.0f, 0.0f);
    CHECK(std::fabs(api->posicionGlobalX(nieto) - 11.0f) < 1e-5f &&
              std::fabs(api->posicionGlobalX(hijo) - 8.0f) < 1e-5f,
          "un segundo cambio en el mismo cuadro tambien se ve");
}

void deserializarInvalida() {
    Cadena c;
    const Transform antes = *c.nieto.getGlobalTransform();

    // El Transform del padre lee otros valores del binario.
    Transform fuente;
    fuente.setTranslatef(-7.0f, 0.5f, 2.0f);
    fuente.setRotatef(90.0f, 0.0f, 0.0f, 1.0f);
    fuente.setScalef(0.5f, 0.5f, 0.5f);
    std::stringstream flujo;
    fuente.saveComponent(&flujo);
    Cadena::local(c.padre)->loadComponent(&flujo);
    CHECK(mismosValores(*Cadena::local(c.padre), fuente),
          "la lectura del binario deja los valores leidos en el Transform");
    CHECK(!mismosValores(*c.nieto.getGlobalTransform(), antes) && c.coincide(),
          "leer el Transform del padre del binario invalida el global del hijo y del nieto");

    // Un collider lee del binario el Transform de su dueno.
    GameObject otro;
    otro.getComponent<Transform>()->setTranslatef(9.0f, -1.0f, 4.0f);
    otro.getComponent<Transform>()->setRotatef(20.0f, 1.0f, 0.0f, 0.0f);
    EsfereCollider colOtro(1.0f, otro.getComponent<Transform>(), &otro);
    std::stringstream flujoCollider;
    colOtro.saveComponent(&flujoCollider);

    const Transform antesCollider = *c.nieto.getGlobalTransform();
    auto nuevo = std::make_unique<EsfereCollider>(1.0f, Cadena::local(c.hijo), &c.hijo);
    EsfereCollider* col = nuevo.get();
    c.hijo.addComponent(std::move(nuevo));
    col->loadComponent(&flujoCollider);
    CHECK(mismosValores(*Cadena::local(c.hijo), *otro.getComponent<Transform>()),
          "el collider lee del binario el Transform de su dueno");
    CHECK(!mismosValores(*c.nieto.getGlobalTransform(), antesCollider) && c.coincide(),
          "el Transform del dueno leido por el collider invalida el global del nieto");
}

void socketHuesoSeRecalculaSiempre() {
    GameObject personaje;
    personaje.getComponent<Transform>()->setTranslatef(4.0f, 0.0f, 2.0f);
    personaje.getComponent<Transform>()->setRotatef(20.0f, 0.0f, 1.0f, 0.0f);
    auto anim = std::make_unique<AnimadorEsqueletico>();
    AnimadorEsqueletico* pAnim = anim.get();
    personaje.addComponent(std::move(anim));
    DatosEsqueleto esq;
    Hueso h;
    h.nombre = "mano_der";
    h.offsetMatrix = glm::mat4(1.0f);
    esq.huesos.push_back(h);
    esq.mapaHuesos["mano_der"] = 0;
    NodoEsqueleto nodo;
    nodo.nombre = "mano_der";
    nodo.indicePadre = -1;
    nodo.indiceHueso = 0;
    nodo.transformLocal = glm::translate(glm::mat4(1.0f), glm::vec3(0.5f, 1.4f, -0.3f));
    esq.nodos.push_back(nodo);
    pAnim->evaluar(esq, 0.0f);

    GameObject arma;
    arma.setParentEntity(&personaje);
    arma.getComponent<Transform>()->setTranslatef(0.0f, 0.1f, 0.0f);
    auto socket = std::make_unique<SocketHueso>();
    socket->setNombreHueso("mano_der");
    arma.addComponent(std::move(socket));
    GameObject mira;
    mira.setParentEntity(&arma);
    mira.getComponent<Transform>()->setTranslatef(0.0f, 0.0f, -1.0f);

    auto esperadoArma = [&]() {
        glm::mat4 hueso(1.0f);
        pAnim->obtenerMatrizHueso("mano_der", hueso);
        return componer(*personaje.getComponent<Transform>(), hueso,
                        *arma.getComponent<Transform>());
    };
    Transform* gArma = arma.getGlobalTransform();
    const Transform primero = *gArma;
    CHECK(mismosValores(primero, esperadoArma()), "el global del arma pasa por el hueso");
    CHECK(mismosValores(*mira.getGlobalTransform(),
                        componer(esperadoArma(), *mira.getComponent<Transform>())),
          "el hijo del arma compone con el global que pasa por el hueso");

    // La pose cambia sin que ningun Transform se escriba.
    esq.nodos[0].transformLocal = glm::translate(glm::mat4(1.0f), glm::vec3(-0.5f, 2.0f, 0.3f));
    pAnim->evaluar(esq, 0.0f);
    CHECK(arma.getGlobalTransform() == gArma && !mismosValores(*gArma, primero) &&
              mismosValores(*gArma, esperadoArma()),
          "con SocketHueso activo el global sigue la pose nueva en la misma direccion");
    esq.nodos[0].transformLocal = glm::translate(glm::mat4(1.0f), glm::vec3(1.0f, 0.0f, 0.0f));
    pAnim->evaluar(esq, 0.0f);
    CHECK(mismosValores(*mira.getGlobalTransform(),
                        componer(esperadoArma(), *mira.getComponent<Transform>())),
          "el hijo del arma consultado primero tambien sigue la pose nueva");

    mira.setParentEntity(nullptr);
    arma.setParentEntity(nullptr);
}

}  // namespace

void transformGlobalEscritoPorSetters() {
    setterInvalidaHijosYNietos();
    scriptEscribeYLeeEnElMismoCuadro();
    deserializarInvalida();
    socketHuesoSeRecalculaSiempre();
}
