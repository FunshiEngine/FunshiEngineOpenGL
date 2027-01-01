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
// vista plana del registro en todos los estados de la escena, y
// getComponent<T>, comparado contra el recorrido de la lista de componentes
// despues de cada alta, baja, extraccion, carga y clonado. Tambien el orden
// de la vista plana del registro con muchos hermanos, comparado contra el
// preorden del arbol.
#include "SceneSerializationTestsDetalle.h"
#include <algorithm>
#include <vector>
#include "../FunshiEngineGL/src/Objetos/ClonadorObjetos.h"
#include "../FunshiEngineGL/src/Objetos/ObjetoEscena.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Efectos/SocketHueso.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Escena/Light.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Sombras/Sombras.h"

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

namespace {

// Recorrido de referencia: el primer componente de la lista, en orden de
// insercion, que es un T o deriva de T.
template <typename T>
T* primeroDeTipo(Entity& entidad) {
    ListaDE<Component*>* lista = entidad.getComponents();
    if (!lista || lista->isEmpty()) return nullptr;
    for (auto* nodo = lista->first(); nodo;
         nodo = (nodo != lista->last()) ? lista->next(nodo) : nullptr) {
        if (auto* c = dynamic_cast<T*>(nodo->getElement())) return c;
    }
    return nullptr;
}

template <typename T>
bool consultaCoincide(Entity& entidad) {
    const Entity& constante = entidad;
    T* esperado = primeroDeTipo<T>(entidad);
    // Dos veces: la segunda consulta repite la primera.
    return entidad.getComponent<T>() == esperado &&
           entidad.getComponent<T>() == esperado &&
           constante.getComponent<T>() == esperado;
}

// getComponent<T> para los tipos de la prueba, con bases y derivados, en
// version mutable y constante.
void compararConsultas(Entity& entidad, const char* estado) {
    const bool coincide = consultaCoincide<Transform>(entidad) &&
                          consultaCoincide<Color>(entidad) &&
                          consultaCoincide<Light>(entidad) &&
                          consultaCoincide<Sombras>(entidad) &&
                          consultaCoincide<SocketHueso>(entidad) &&
                          consultaCoincide<Collider>(entidad) &&
                          consultaCoincide<EsfereCollider>(entidad) &&
                          consultaCoincide<CubeCollider>(entidad) &&
                          consultaCoincide<Script>(entidad) &&
                          consultaCoincide<InterfaceComponent>(entidad) &&
                          consultaCoincide<Component>(entidad);
    CHECK(coincide, "getComponent coincide con el recorrido de la lista (" << estado << ")");
}

}  // namespace

void getComponentPorBaseYOrdenDeInsercion() {
    GameObject objeto;
    compararConsultas(objeto, "objeto nuevo");
    CHECK(objeto.getComponent<Component>() == objeto.getComponent<Transform>(),
          "la consulta por la base Component devuelve el Transform, que es el primero");
    CHECK(objeto.getComponent<Light>() == nullptr, "un tipo ausente no se encuentra");

    auto luz = std::make_unique<Light>();
    Light* luzPtr = luz.get();
    CHECK(objeto.addComponent(std::move(luz)), "se agrega una luz");
    compararConsultas(objeto, "tras agregar una luz");
    CHECK(objeto.getComponent<Light>() == luzPtr, "la luz agregada se encuentra");

    Transform* transform = objeto.getComponent<Transform>();
    auto esfera = std::make_unique<EsfereCollider>(1.0f, transform, &objeto);
    EsfereCollider* esferaPtr = esfera.get();
    CHECK(objeto.addComponent(std::move(esfera)), "se agrega un collider esfera");
    compararConsultas(objeto, "con un collider esfera");
    CHECK(objeto.getComponent<Collider>() == esferaPtr,
          "getComponent<Collider> encuentra el derivado");
    CHECK(objeto.getComponent<CubeCollider>() == nullptr,
          "otro derivado de Collider no se encuentra");
    CHECK(!objeto.addComponent(std::make_unique<CubeCollider>(0.5f, transform, &objeto)),
          "un segundo collider se rechaza");
    compararConsultas(objeto, "tras rechazar un segundo collider");

    objeto.deleteComponent(esferaPtr);
    compararConsultas(objeto, "tras borrar el collider");
    CHECK(objeto.getComponent<Collider>() == nullptr, "sin collider no hay Collider");
    auto cubo = std::make_unique<CubeCollider>(0.5f, transform, &objeto);
    CubeCollider* cuboPtr = cubo.get();
    CHECK(objeto.addComponent(std::move(cubo)), "se agrega un collider cubo");
    compararConsultas(objeto, "con un collider cubo");
    CHECK(objeto.getComponent<Collider>() == cuboPtr,
          "getComponent<Collider> encuentra el collider nuevo");

    std::unique_ptr<Component> extraido = objeto.extractComponent(cuboPtr);
    CHECK(extraido.get() == cuboPtr, "el collider se extrae");
    compararConsultas(objeto, "tras extraer el collider");
    GameObject otro;
    CHECK(otro.addComponent(std::move(extraido)), "el collider extraido entra en otro objeto");
    compararConsultas(otro, "objeto que recibe el collider extraido");
    CHECK(otro.getComponent<Collider>() == cuboPtr, "el otro objeto encuentra el collider");

    // Varias instancias: se devuelve la primera en orden de insercion.
    Script* scripts[3] = {};
    for (Script*& s : scripts) {
        auto script = std::make_unique<Script>();
        s = script.get();
        objeto.addComponent(std::move(script));
    }
    compararConsultas(objeto, "con tres scripts");
    CHECK(objeto.getComponent<Script>() == scripts[0], "se devuelve el primer script");
    objeto.deleteComponent(scripts[0]);
    compararConsultas(objeto, "tras borrar el primer script");
    CHECK(objeto.getComponent<Script>() == scripts[1],
          "al borrar el primero se devuelve el segundo");
    std::unique_ptr<Component> segundo = objeto.extractComponent(scripts[1]);
    compararConsultas(objeto, "tras extraer el segundo script");
    CHECK(objeto.getComponent<Script>() == scripts[2],
          "al extraer el segundo se devuelve el tercero");
    objeto.addComponent(std::move(segundo));
    compararConsultas(objeto, "tras volver a agregar el segundo script");
    CHECK(objeto.getComponent<Script>() == scripts[2],
          "el script agregado de nuevo queda detras del tercero");
    InterfaceComponent* interfaces[2] = {};
    for (InterfaceComponent*& i : interfaces) {
        auto interfaz = std::make_unique<InterfaceComponent>();
        i = interfaz.get();
        objeto.addComponent(std::move(interfaz));
    }
    compararConsultas(objeto, "con dos interfaces");
    CHECK(objeto.getComponent<InterfaceComponent>() == interfaces[0],
          "se devuelve la primera interfaz");

    // Un socket en un hijo: el transform global sigue al padre y el socket
    // deja de encontrarse al borrarlo.
    GameObject padre;
    GameObject hijo;
    hijo.setParentEntity(&padre);
    padre.getComponent<Transform>()->setTranslatef(1.0f, 2.0f, 3.0f);
    auto socket = std::make_unique<SocketHueso>();
    SocketHueso* socketPtr = socket.get();
    CHECK(hijo.addComponent(std::move(socket)), "se agrega un socket de hueso");
    compararConsultas(hijo, "con un socket de hueso");
    const float* conSocket = hijo.getGlobalTransform()->getTranslatef();
    CHECK(conSocket[0] == 1.0f && conSocket[1] == 2.0f && conSocket[2] == 3.0f,
          "sin animador en el padre el socket no cambia el transform global");
    hijo.deleteComponent(socketPtr);
    compararConsultas(hijo, "tras borrar el socket de hueso");

    // Carga desde el binario: la lista se vacia y se vuelve a llenar.
    TempPruebas::CarpetaPrueba carpeta("funshi_indice_tipos");
    GameObject guardado;
    guardado.setId(812);
    guardado.addComponent(std::make_unique<Light>());
    guardado.addComponent(std::make_unique<Sombras>());
    CHECK(guardado.saveEntity(carpeta.ruta().string()), "el objeto con luz se guarda");
    GameObject cargado;
    cargado.setId(812);
    cargado.addComponent(std::make_unique<Color>());
    Transform* transformInicial = cargado.getComponent<Transform>();
    compararConsultas(cargado, "antes de cargar");
    CHECK(cargado.getComponent<Color>() != nullptr, "antes de cargar hay un Color");
    CHECK(cargado.loadEntity(carpeta.ruta().string()), "el objeto se carga");
    compararConsultas(cargado, "tras cargar el binario");
    CHECK(cargado.getComponent<Color>() == nullptr && cargado.getComponent<Light>() != nullptr,
          "tras cargar se ven los componentes del binario");
    CHECK(cargado.getComponent<Transform>() == primeroDeTipo<Transform>(cargado),
          "tras cargar se devuelve el Transform leido (inicial " << transformInicial << ")");

    // Clonado: la copia devuelve sus propios componentes.
    auto copias = ClonadorObjetos::clonar(&guardado, nullptr, {});
    CHECK(copias.size() == 1 && copias[0].first, "el objeto se clona");
    if (copias.size() == 1 && copias[0].first) {
        GameObject& copia = *copias[0].first;
        compararConsultas(copia, "copia clonada");
        CHECK(copia.getComponent<Light>() != nullptr &&
                  copia.getComponent<Light>() != guardado.getComponent<Light>(),
              "la copia devuelve su propia luz");
    }
}

namespace {

// Preorden de referencia con la API publica del arbol: cada nodo (sin la
// raiz) junto con el elemento de su padre.
void preordenDeReferencia(ArbolEnlazado<GameObject*>& arbol, Position<GameObject*>* nodo,
                          std::vector<std::pair<GameObject*, GameObject*>>& salida) {
    if (!arbol.isInternal(nodo)) return;
    ListaDE<Position<GameObject*>*>* hijos = arbol.childsOf(nodo);
    for (auto* h = hijos->first(); h; h = (h != hijos->last()) ? hijos->next(h) : nullptr) {
        Position<GameObject*>* hijo = h->getElement();
        salida.emplace_back(hijo->getElement(), nodo->getElement());
        preordenDeReferencia(arbol, hijo, salida);
    }
    delete hijos;
}

void compararVistaPlana(SceneRegistry& registro, const char* estado) {
    registro.refreshGameObjectView();
    ArbolEnlazado<GameObject*>* arbol = registro.getEntitysTree();
    std::vector<std::pair<GameObject*, GameObject*>> esperado;
    if (!arbol->isEmpty()) preordenDeReferencia(*arbol, arbol->rootOfTree(), esperado);

    std::vector<GameObject*> vista;
    ListaDE<GameObject*>* lista = registro.getGameObjects();
    if (!lista->isEmpty()) {
        for (auto* n = lista->first(); n; n = (n != lista->last()) ? lista->next(n) : nullptr)
            vista.push_back(n->getElement());
    }
    bool mismoOrden = vista.size() == esperado.size();
    bool mismosPadres = true;
    bool hijosEnOrden = true;
    for (std::size_t i = 0; mismoOrden && i < vista.size(); ++i) {
        mismoOrden = vista[i] == esperado[i].first;
        if (vista[i]->getParentEntity() != esperado[i].second) mismosPadres = false;
    }
    // Los hijos de cada objeto quedan en el mismo orden que en el arbol.
    for (std::size_t i = 0; i < esperado.size(); ++i) {
        std::vector<Entity*> hijosArbol;
        for (const auto& par : esperado)
            if (par.second == esperado[i].first) hijosArbol.push_back(par.first);
        if (esperado[i].first->getChildEntities() != hijosArbol) hijosEnOrden = false;
    }
    CHECK(mismoOrden, "la vista plana sigue el preorden del arbol sin la raiz (" << estado
                          << "; " << vista.size() << " de " << esperado.size() << ")");
    CHECK(mismosPadres, "cada objeto de la vista tiene como padre al del arbol (" << estado << ")");
    CHECK(hijosEnOrden, "los hijos de cada objeto siguen el orden del arbol (" << estado << ")");
    GameObject* raiz = registro.getRoot();
    CHECK(raiz && std::find(vista.begin(), vista.end(), raiz) == vista.end(),
          "la raiz no esta en la vista plana (" << estado << ")");
}

}  // namespace

void vistaPlanaConMuchosHermanos() {
    SceneRegistry registro;
    std::vector<GameObject*> hermanos;
    std::vector<GameObject*> nietos;
    registro.iniciarCargaLote();
    for (int i = 0; i < 400; ++i) {
        GameObject* hermano = registro.createObject(std::make_unique<GameObject>());
        hermanos.push_back(hermano);
        if (i % 10 == 0) {
            for (int j = 0; j < 3; ++j)
                nietos.push_back(registro.createObject(std::make_unique<GameObject>(), hermano));
        }
    }
    // Una cadena larga debajo de un hermano del medio.
    GameObject* eslabon = hermanos[205];
    for (int i = 0; i < 60; ++i)
        eslabon = registro.createObject(std::make_unique<GameObject>(), eslabon);
    registro.finalizarCargaLote();
    compararVistaPlana(registro, "400 hermanos con nietos y una cadena");

    registro.reparent(hermanos[7], hermanos[300]);
    registro.reparent(nietos[4], registro.getRoot());
    registro.reparent(hermanos[205], nietos[0]);
    compararVistaPlana(registro, "tras reparentar");

    registro.deleteObject(hermanos[10]);
    registro.deleteObject(hermanos[399]);
    compararVistaPlana(registro, "tras borrar subarboles");

    std::vector<std::unique_ptr<GameObject>> quitados = registro.takeSubtree(hermanos[300]);
    compararVistaPlana(registro, "tras desacoplar un subarbol");
    registro.restoreSubtree(std::move(quitados), hermanos[20]);
    compararVistaPlana(registro, "tras restaurar el subarbol en otro padre");

    GameObject* nuevo = registro.createObject(std::make_unique<GameObject>(), hermanos[1]);
    CHECK(nuevo != nullptr, "se agrega un hijo con la vista al dia");
    compararVistaPlana(registro, "tras agregar un hijo");
}
