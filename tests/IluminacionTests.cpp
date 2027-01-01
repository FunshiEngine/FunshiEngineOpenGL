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
// Pruebas headless del sistema de luces: la recogida de las luces de la
// escena (LightSystem::collectLights), el paralelismo entre la lista de luces
// y la lista de duenos, y la seleccion de las luces de cada dibujo
// (SeleccionLuces).
//
// Ese paralelismo no es cosmetico: el pase de sombras usa el indice de la luz
// para saber a que contribucion de iluminacion pertenece cada mapa de sombra
// (uShadowLightIndex). Si las dos listas se desalinearan, la sombra de una luz
// oscureceria la contribucion de otra, sin que nada fallara de forma visible.
//
// Patron de autoria (ver Skills): CHECK definido en este archivo y salida
// final "OK/FALLOS: N comprobaciones".

#include <cmath>
#include <iostream>
#include <memory>
#include <vector>

#include "../FunshiEngineGL/src/Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h"
#include "../FunshiEngineGL/src/Iluminacion/LightSystem.h"
#include "../FunshiEngineGL/src/Iluminacion/SeleccionLuces.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Escena/Light.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Escena/Transform.h"
#include "../FunshiEngineGL/src/Objetos/GameObject.h"
#include "../FunshiEngineGL/src/Objetos/GameObjectFactory.h"
#include "../FunshiEngineGL/src/Scenes/Registro/SceneRegistry.h"

int total = 0;
int fallos = 0;

#define CHECK(cond, msg)                                                       \
    do {                                                                       \
        ++total;                                                               \
        if (!(cond)) {                                                         \
            ++fallos;                                                          \
            std::cout << "  [FALLO] " << msg << std::endl;                     \
        }                                                                      \
    } while (0)

namespace {

// Objeto con una luz del tipo pedido. El objeto queda vivo mientras el
// unique_ptr lo posea.
std::unique_ptr<GameObject> conLuz(LightType tipo, float x = 0.f, float y = 0.f,
                                   float z = 0.f) {
    auto obj = GameObjectFactory::createSimpleObject(nullptr);
    auto luz = std::make_unique<Light>();
    luz->setType(tipo);
    obj->addComponent(std::move(luz));
    if (Transform* transform = obj->getComponent<Transform>())
        transform->setTranslatef(x, y, z);
    return obj;
}

// Objeto sin luz: sirve para comprobar que no desplaza el indice de las
// luces que vienen despues.
std::unique_ptr<GameObject> sinLuz() {
    return GameObjectFactory::createSimpleObject(nullptr);
}

bool casiIgual(float a, float b) { return std::fabs(a - b) < 1e-4f; }

bool vectorCasiIgual(const float a[3], float x, float y, float z) {
    return casiIgual(a[0], x) && casiIgual(a[1], y) && casiIgual(a[2], z);
}

} // namespace

// Una escena sin luces (o sin lista) no recoge ninguna.
void escenaSinLuces() {
    LightSystem sistema;

    std::vector<LightData> luces(3);
    sistema.collectLights(nullptr, luces);
    CHECK(luces.empty(), "una lista nula no recoge luces");

    ListaDE<GameObject*> vacia;
    luces.resize(3);
    sistema.collectLights(&vacia, luces);
    CHECK(luces.empty(), "una escena vacia no recoge luces");

    auto objeto = sinLuz();
    ListaDE<GameObject*> escena;
    escena.addLast(objeto.get());
    luces.resize(3);
    sistema.collectLights(&escena, luces);
    CHECK(luces.empty(), "un objeto sin luz no aporta luces");
}

// Las luces se recogen en el orden de la escena y cada una viene con el
// objeto dueno que la lleva. Los objetos sin luz no desplazan el indice: el
// dueno de la luz i es siempre el objeto que tiene el componente Light.
void ordenYDuenos() {
    LightSystem sistema;

    auto sin = sinLuz();
    auto primera = conLuz(LightType::POINT, 1.f, 2.f, 3.f);
    auto otroSin = sinLuz();
    auto segunda = conLuz(LightType::SPOT, 4.f, 5.f, 6.f);

    ListaDE<GameObject*> escena;
    escena.addLast(sin.get());
    escena.addLast(primera.get());
    escena.addLast(otroSin.get());
    escena.addLast(segunda.get());

    std::vector<LightData> luces;
    std::vector<GameObject*> duenos;
    sistema.collectLights(&escena, luces, &duenos);
    const int cantidad = static_cast<int>(luces.size());

    CHECK(cantidad == 2, "se recogen las dos luces de la escena");
    if (cantidad != 2) return;

    CHECK(duenos[0] == primera.get(),
          "el primer dueno es el objeto de la primera luz");
    CHECK(duenos[1] == segunda.get(),
          "el segundo dueno es el objeto de la segunda luz");
    CHECK(luces[0].type == static_cast<int>(LightType::POINT),
          "la primera luz conserva su tipo");
    CHECK(luces[1].type == static_cast<int>(LightType::SPOT),
          "la segunda luz conserva su tipo");
}

// Los datos de cada luz salen del Transform de su dueno: una luz puntual
// toma la posicion del objeto y una direccional toma la direccion (hacia donde
// mira el objeto), porque su posicion no importa.
void datosDesdeElTransform() {
    LightSystem sistema;

    auto puntual = conLuz(LightType::POINT, 1.f, 2.f, 3.f);
    auto direccional = conLuz(LightType::DIRECTIONAL, 7.f, 8.f, 9.f);
    if (Transform* transform =
            direccional->getComponent<Transform>())
        transform->setRotatef(90.f, 0.f, 1.f, 0.f);

    ListaDE<GameObject*> escena;
    escena.addLast(puntual.get());
    escena.addLast(direccional.get());

    std::vector<LightData> luces;
    std::vector<GameObject*> duenos;
    sistema.collectLights(&escena, luces, &duenos);
    const int cantidad = static_cast<int>(luces.size());
    CHECK(cantidad == 2, "se recogen las dos luces");
    if (cantidad != 2) return;

    CHECK(vectorCasiIgual(luces[0].worldPos, 1.f, 2.f, 3.f),
          "la luz puntual usa la posicion de su objeto");
    CHECK(vectorCasiIgual(luces[0].direction, 0.f, 0.f, -1.f),
          "la luz puntual sin rotar mira hacia -Z");

    CHECK(vectorCasiIgual(luces[1].worldPos, -1.f, 0.f, 0.f),
          "la luz direccional usa la direccion de su objeto");
    CHECK(vectorCasiIgual(luces[1].direction, -1.f, 0.f, 0.f),
          "la direccion de la luz direccional es la de su objeto");
}

// La escena no tiene tope de luces: se recogen todas (el limite de
// kMaxLights es por dibujo), con sus duenos en el mismo orden.
void sinTopeDeLuces() {
    LightSystem sistema;

    std::vector<std::unique_ptr<GameObject>> objetos;
    ListaDE<GameObject*> escena;
    const int cuantas = LightSystem::kMaxLights + 7;
    for (int i = 0; i < cuantas; ++i) {
        auto obj = conLuz(LightType::POINT, static_cast<float>(i), 0.f, 0.f);
        escena.addLast(obj.get());
        objetos.push_back(std::move(obj));
    }

    std::vector<LightData> luces;
    std::vector<GameObject*> duenos;
    sistema.collectLights(&escena, luces, &duenos);

    CHECK(static_cast<int>(luces.size()) == cuantas, "se recogen todas las luces de la escena");
    CHECK(duenos.size() == luces.size(), "hay un dueno por luz");
    if (static_cast<int>(duenos.size()) != cuantas) return;
    CHECK(duenos[0] == objetos[0].get(), "el primer dueno es la primera luz");
    CHECK(duenos[cuantas - 1] == objetos[static_cast<std::size_t>(cuantas - 1)].get(),
          "el ultimo dueno es la ultima luz de la escena");
    CHECK(vectorCasiIgual(luces[static_cast<std::size_t>(cuantas - 1)].worldPos,
                          static_cast<float>(cuantas - 1), 0.f, 0.f),
          "la ultima luz conserva su posicion");
}

// La lista de duenos es opcional: quien solo quiere los datos de las luces
// puede llamar igual sin ella.
void duenosOpcionales() {
    LightSystem sistema;

    auto luz = conLuz(LightType::DIRECTIONAL);
    ListaDE<GameObject*> escena;
    escena.addLast(luz.get());

    std::vector<LightData> luces;
    sistema.collectLights(&escena, luces);
    CHECK(luces.size() == 1, "se recoge la luz sin pedir los duenos");
}

// Las luces de objetos inactivos o descendientes de un padre inactivo no
// aportan iluminacion en la escena.
void lucesInactivasSeOmiten() {
    LightSystem sistema;

    auto activa = conLuz(LightType::POINT, 1.f, 0.f, 0.f);
    auto inactiva = conLuz(LightType::POINT, 2.f, 0.f, 0.f);
    inactiva->setState(false);

    auto padreInactivo = sinLuz();
    padreInactivo->setState(false);
    auto hijaDeInactivo = conLuz(LightType::SPOT, 3.f, 0.f, 0.f);
    hijaDeInactivo->setParentEntity(padreInactivo.get());

    ListaDE<GameObject*> escena;
    escena.addLast(activa.get());
    escena.addLast(inactiva.get());
    escena.addLast(padreInactivo.get());
    escena.addLast(hijaDeInactivo.get());

    std::vector<LightData> luces;
    std::vector<GameObject*> duenos;
    sistema.collectLights(&escena, luces, &duenos);

    CHECK(luces.size() == 1, "solo se recoge la luz activa en la jerarquia");
    CHECK(!duenos.empty() && duenos[0] == activa.get(),
          "la unica luz recogida pertenece al objeto activo");

    padreInactivo->setState(true);
    sistema.collectLights(&escena, luces, &duenos);
    CHECK(luces.size() == 2,
          "al reactivar el padre, la luz hija vuelve a recolectarse");
}

// ---------------------------------------------------------------------------
// Seleccion de las luces de cada dibujo.

namespace {

LightData puntual(float x, float y, float z, float intensidad = 1.f, float lineal = 0.09f,
                  float cuadratica = 0.032f) {
    LightData l;
    l.type = 1;
    l.worldPos[0] = x;
    l.worldPos[1] = y;
    l.worldPos[2] = z;
    for (int k = 0; k < 3; ++k) l.diffuse[k] = l.specular[k] = intensidad;
    l.constant = 1.f;
    l.linear = lineal;
    l.quadratic = cuadratica;
    return l;
}

LightData direccional() {
    LightData l;
    l.type = 0;
    l.worldPos[0] = 0.f;
    l.worldPos[1] = -1.f;
    l.worldPos[2] = 0.f;
    return l;
}

bool contiene(const int* indices, int cantidad, int buscado) {
    for (int i = 0; i < cantidad; ++i)
        if (indices[i] == buscado) return true;
    return false;
}

}  // namespace

// Las direccionales entran siempre, esten donde esten los objetos.
void seleccionDireccionales() {
    std::vector<LightData> luces = {puntual(500.f, 0.f, 0.f), direccional()};
    const float centro[3] = {0.f, 0.f, 0.f};
    int salida[LightSystem::kMaxLights];
    const int n = SeleccionLuces::seleccionar(luces.data(), 2, centro, 1.f, salida);
    CHECK(n == 1 && salida[0] == 1, "la direccional entra y la puntual lejana no");
}

// Una puntual que no llega a la esfera (aporta menos que el umbral) no entra;
// si la esfera crece hasta tocarla, entra.
void seleccionPorAlcance() {
    std::vector<LightData> luces = {puntual(100.f, 0.f, 0.f)};
    const float centro[3] = {0.f, 0.f, 0.f};
    int salida[LightSystem::kMaxLights];
    CHECK(SeleccionLuces::intensidadA(luces[0], 100.f) < SeleccionLuces::kUmbralLuz,
          "a 100 m la puntual de prueba ya no aporta");
    CHECK(SeleccionLuces::seleccionar(luces.data(), 1, centro, 1.f, salida) == 0,
          "una puntual que no llega a la esfera no entra");
    CHECK(SeleccionLuces::seleccionar(luces.data(), 1, centro, 99.f, salida) == 1,
          "la misma puntual entra si la esfera la toca");

    // Sin atenuacion la luz llega a cualquier distancia.
    std::vector<LightData> sinAtenuacion = {puntual(5000.f, 0.f, 0.f, 1.f, 0.f, 0.f)};
    CHECK(SeleccionLuces::seleccionar(sinAtenuacion.data(), 1, centro, 1.f, salida) == 1,
          "una puntual sin atenuacion llega a cualquier distancia");

    // Una luz apagada (difuso y especular en cero) no aporta nada.
    LightData apagada = puntual(0.f, 0.f, 0.f, 0.f);
    CHECK(SeleccionLuces::seleccionar(&apagada, 1, centro, 1.f, salida) == 0,
          "una luz apagada no entra");
}

// Con mas luces cerca de las que entran, quedan las mas fuertes en la esfera
// (las mas cercanas, con la misma atenuacion), ordenadas por indice.
void seleccionLasMasFuertes() {
    std::vector<LightData> luces;
    // Indices 0..(kMaxLights + 3) a distancias decrecientes: las mas cercanas
    // son las ultimas kMaxLights.
    const int totalLuces = LightSystem::kMaxLights + 4;
    for (int i = 0; i < totalLuces; ++i)
        luces.push_back(puntual(static_cast<float>(totalLuces - i), 0.f, 0.f));
    const float centro[3] = {0.f, 0.f, 0.f};
    int salida[LightSystem::kMaxLights];
    const int n = SeleccionLuces::seleccionar(luces.data(), totalLuces, centro, 0.f, salida);
    CHECK(n == LightSystem::kMaxLights, "se llenan los slots del dibujo");
    bool bien = n == LightSystem::kMaxLights;
    for (int k = 0; k < n && bien; ++k) bien = salida[k] == 4 + k;
    CHECK(bien, "quedan las kMaxLights mas cercanas (indices 4..N-1), en orden");

    // Una luz mas fuerte gana aunque este mas lejos.
    luces[0] = puntual(static_cast<float>(totalLuces), 0.f, 0.f, 80.f);
    const int m = SeleccionLuces::seleccionar(luces.data(), totalLuces, centro, 0.f, salida);
    CHECK(contiene(salida, m, 0), "una luz mucho mas intensa entra aunque este lejos");
    CHECK(!contiene(salida, m, 4), "y deja afuera a la mas debil de las cercanas");

    // Con > 64 luces puntuales candidatas (sin tope interno de 64) elige las
    // 16 mas cercanas con exactitud.
    std::vector<LightData> muchas;
    for (int i = 0; i < 80; ++i)
        muchas.push_back(puntual(static_cast<float>(80 - i) * 0.5f, 0.f, 0.f));
    const int c = SeleccionLuces::seleccionar(muchas.data(), 80, centro, 0.f, salida);
    bool top16 = (c == LightSystem::kMaxLights);
    for (int k = 0; k < c && top16; ++k) top16 = (salida[k] == (80 - LightSystem::kMaxLights) + k);
    CHECK(top16, "con 80 puntuales elige exactamente las kMaxLights mas cercanas");
}

// Una spot que apunta para otro lado no ilumina la esfera; apuntandola, entra.
void seleccionSpot() {
    LightData spot = puntual(0.f, 5.f, 0.f);
    spot.type = 2;
    spot.spotCutoffDegrees = 20.f;
    spot.direction[0] = 0.f;
    spot.direction[1] = 1.f;
    spot.direction[2] = 0.f;  // hacia arriba
    const float centro[3] = {0.f, 0.f, 0.f};
    int salida[LightSystem::kMaxLights];
    CHECK(SeleccionLuces::seleccionar(&spot, 1, centro, 1.f, salida) == 0,
          "una spot de espaldas al objeto no entra");
    spot.direction[1] = -1.f;  // hacia abajo, al objeto
    CHECK(SeleccionLuces::seleccionar(&spot, 1, centro, 1.f, salida) == 1,
          "la spot que apunta al objeto entra");
    // Fuera del cono pero con la esfera grande tocandolo: entra.
    spot.direction[0] = 1.f;
    spot.direction[1] = -1.f;
    CHECK(SeleccionLuces::seleccionar(&spot, 1, centro, 4.f, salida) == 1,
          "una spot cuyo cono toca la esfera entra");
}

// Con el registro de la escena las luces salen de su vista de luces, en el
// mismo orden que la vista plana (preorden): el mismo resultado que recorrer
// la lista entera, tambien tras reparentar, desactivar y agregar luces.
void ordenConRegistro() {
    LightSystem sistema;
    SceneRegistry registro;
    GameObject* raiz = registro.getRoot();
    auto crear = [&](GameObject* padre, bool luz, float x) {
        auto obj = luz ? conLuz(LightType::POINT, x) : sinLuz();
        return registro.createObject(std::move(obj), padre);
    };
    GameObject* a = crear(raiz, true, 1.f);
    GameObject* b = crear(a, false, 2.f);
    GameObject* c = crear(raiz, true, 3.f);
    GameObject* d = crear(b, true, 4.f);
    GameObject* e = crear(raiz, false, 5.f);

    auto comparar = [&](const std::vector<GameObject*>& esperado, const char* caso) {
        std::vector<LightData> porRegistro;
        std::vector<GameObject*> duenosRegistro;
        sistema.collectLights(registro, porRegistro, &duenosRegistro);
        std::vector<LightData> porLista;
        std::vector<GameObject*> duenosLista;
        sistema.collectLights(registro.getGameObjects(), porLista, &duenosLista);
        CHECK(duenosRegistro == esperado, "luces en preorden con el registro: " << caso);
        CHECK(duenosLista == duenosRegistro,
              "el registro y la lista recogen las mismas luces: " << caso);
        bool mismosDatos = porRegistro.size() == porLista.size();
        for (std::size_t i = 0; mismosDatos && i < porRegistro.size(); ++i)
            mismosDatos = vectorCasiIgual(porRegistro[i].worldPos, porLista[i].worldPos[0],
                                          porLista[i].worldPos[1], porLista[i].worldPos[2]);
        CHECK(mismosDatos, "las luces tienen los mismos datos: " << caso);
    };

    comparar({a, d, c}, "escena inicial");
    registro.reparent(d, raiz);
    comparar({a, c, d}, "D pasa a colgar de la raiz, al final");
    a->setState(false);
    comparar({c, d}, "A inactivo apaga su luz");
    a->setState(true);
    e->addComponent(std::make_unique<Light>());
    comparar({a, c, e, d}, "E recibe una luz");
    registro.deleteObject(a);
    comparar({c, e, d}, "se borra A con su hijo");
}

int main() {
    escenaSinLuces();
    ordenYDuenos();
    ordenConRegistro();
    datosDesdeElTransform();
    sinTopeDeLuces();
    duenosOpcionales();
    lucesInactivasSeOmiten();
    seleccionDireccionales();
    seleccionPorAlcance();
    seleccionLasMasFuertes();
    seleccionSpot();

    std::cout << (fallos == 0 ? "OK" : "FALLOS") << ": " << total
              << " comprobaciones" << std::endl;
    return fallos == 0 ? 0 : 1;
}
