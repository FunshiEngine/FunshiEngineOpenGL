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
// Consultas de la escena que se resuelven con indices: la busqueda de objetos
// por id desde los servicios de scripts, comparada contra el recorrido de la
// vista plana del registro en todos los estados de la escena.
#include "SceneSerializationTestsDetalle.h"
#include <algorithm>
#include <vector>
#include "../FunshiEngineGL/src/Objetos/ObjetoEscena.h"

namespace {

// Recorrido de referencia: el primer objeto de la vista plana del registro con
// ese id que no este marcado para borrarse (la vista no incluye la raiz).
GameObject* primeroEnVistaConId(SceneRegistry& registro, int id,
                                const std::vector<GameObject*>& marcados) {
    ListaDE<GameObject*>* vista = registro.getGameObjects();
    if (!vista || vista->isEmpty()) return nullptr;
    for (auto* nodo = vista->first(); nodo;
         nodo = (nodo != vista->last()) ? vista->next(nodo) : nullptr) {
        GameObject* o = nodo->getElement();
        if (!o || o->getId() != id) continue;
        if (std::find(marcados.begin(), marcados.end(), o) != marcados.end()) continue;
        return o;
    }
    return nullptr;
}

std::unique_ptr<GameObject> objetoConId(int id) {
    auto objeto = std::make_unique<GameObject>();
    objeto->setId(id);
    return objeto;
}

// Compara la busqueda de los servicios con el recorrido de referencia para
// todos los ids entre 'desde' y 'hasta'.
void compararBusquedaPorId(const MotorScript::ScriptServices* servicios,
                           SceneRegistry& registro,
                           const std::vector<GameObject*>& marcados, int desde,
                           int hasta, const char* estado) {
    int distintos = 0;
    int primerDistinto = 0;
    for (int id = desde; id <= hasta; ++id) {
        if (servicios->objetoPorId(id) != primeroEnVistaConId(registro, id, marcados)) {
            if (distintos == 0) primerDistinto = id;
            ++distintos;
        }
    }
    CHECK(distintos == 0, "objetoPorId coincide con el recorrido de la vista ("
                              << estado << "; primer id distinto " << primerDistinto
                              << ")");
}

}  // namespace

void busquedaPorIdIgualQueLaVista() {
    SceneRegistry registro;
    EventBus eventos;
    EditorController editor(&registro, nullptr, &eventos, nullptr);
    MotorScript::inyectarServiciosScript(nullptr, &registro, nullptr, nullptr, &editor);
    const MotorScript::ScriptServices* servicios = MotorScript::tablaServicios();
    std::vector<GameObject*> marcados;

    GameObject* a = registro.createObject(objetoConId(0));
    GameObject* b = registro.createObject(objetoConId(40));
    GameObject* c = registro.createObject(objetoConId(0), a);
    GameObject* d = registro.createObject(objetoConId(-2), c);
    GameObject* e = registro.createObject(objetoConId(0), b);
    CHECK(a && b && c && d && e, "el registro crea la jerarquia de busqueda");
    if (!a || !b || !c || !d || !e) return;

    compararBusquedaPorId(servicios, registro, marcados, -4, 45, "jerarquia inicial");
    CHECK(servicios->objetoPorId(40) == b && servicios->objetoPorId(-2) == d,
          "los ids explicitos, tambien negativos, se encuentran");
    CHECK(servicios->objetoPorId(0) == nullptr,
          "el id de la raiz no devuelve objeto (la raiz no esta en la vista)");

    registro.reparent(d, b);
    compararBusquedaPorId(servicios, registro, marcados, -4, 45, "tras reparentar");
    CHECK(registro.cambiarId(c, 77), "cambiarId acepta un id libre");
    compararBusquedaPorId(servicios, registro, marcados, -4, 80, "tras cambiar un id");
    CHECK(servicios->objetoPorId(77) == c, "el id nuevo encuentra el objeto");

    // Objetos marcados para borrarse desde scripts: no se devuelven.
    CHECK(servicios->destruirObjeto(e), "el objeto se marca para borrarse");
    marcados.push_back(e);
    compararBusquedaPorId(servicios, registro, marcados, -4, 80, "con una baja pendiente");
    CHECK(servicios->objetoPorId(e->getId()) == nullptr,
          "un objeto con baja pendiente no se devuelve");

    // Ids repetidos (indice de escena editado a mano): se devuelve el primero
    // de la vista y, si esta marcado, el siguiente.
    GameObject* repetidoEnA = registro.createObject(objetoConId(50), a);
    GameObject* repetidoEnB = registro.createObject(objetoConId(50), b);
    CHECK(repetidoEnA && repetidoEnB, "el registro acepta ids repetidos explicitos");
    compararBusquedaPorId(servicios, registro, marcados, -4, 80, "con ids repetidos");
    CHECK(servicios->objetoPorId(50) == repetidoEnA,
          "con ids repetidos se devuelve el primero de la vista");
    CHECK(servicios->destruirObjeto(repetidoEnA), "el primer repetido se marca para borrarse");
    marcados.push_back(repetidoEnA);
    CHECK(servicios->objetoPorId(50) == repetidoEnB,
          "si el primer repetido tiene baja pendiente se devuelve el siguiente");
    compararBusquedaPorId(servicios, registro, marcados, -4, 80,
                          "con ids repetidos y una baja pendiente");

    // Carga en lote: la vista no ve los objetos nuevos hasta cerrar el lote.
    registro.iniciarCargaLote();
    GameObject* enLote = registro.createObject(objetoConId(90), a);
    compararBusquedaPorId(servicios, registro, marcados, -4, 95, "durante una carga en lote");
    CHECK(servicios->objetoPorId(90) == nullptr,
          "un objeto de un lote abierto no se encuentra por id");
    registro.finalizarCargaLote();
    CHECK(servicios->objetoPorId(90) == enLote, "al cerrar el lote el objeto se encuentra");
    compararBusquedaPorId(servicios, registro, marcados, -4, 95, "tras cerrar el lote");

    // Se descartan las bajas pendientes para seguir con escenas nuevas.
    MotorScript::inyectarServiciosScript(nullptr, nullptr, nullptr);
    MotorScript::inyectarServiciosScript(nullptr, &registro, nullptr, nullptr, &editor);
    marcados.clear();

    // Escena vaciada: la vista queda vacia hasta el proximo refresco.
    registro.clear();
    compararBusquedaPorId(servicios, registro, marcados, -4, 95, "tras vaciar la escena");
    GameObject* nuevo = registro.createObject(objetoConId(0));
    compararBusquedaPorId(servicios, registro, marcados, -4, 95,
                          "tras crear un objeto en la escena vaciada");
    CHECK(nuevo && servicios->objetoPorId(nuevo->getId()) == nuevo,
          "el objeto de la escena vaciada se encuentra por id");

    // Raiz con id propio: sigue fuera de la busqueda.
    auto raiz = std::make_unique<ObjetoEscena>();
    raiz->setId(5);
    CHECK(registro.replaceRoot(std::move(raiz)), "el registro acepta una raiz con id propio");
    GameObject* hijo = registro.createObject(objetoConId(6));
    compararBusquedaPorId(servicios, registro, marcados, -4, 10, "con una raiz de id propio");
    CHECK(servicios->objetoPorId(5) == nullptr,
          "la raiz no se encuentra por id aunque su id no sea cero");
    CHECK(hijo && servicios->objetoPorId(6) == hijo, "el hijo de la raiz nueva se encuentra");

    MotorScript::inyectarServiciosScript(nullptr, nullptr, nullptr);
    CHECK(servicios->objetoPorId(6) == nullptr, "sin escena inyectada no hay busqueda por id");
}
