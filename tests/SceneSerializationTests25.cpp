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
// Recorridos por tipo de componente sobre la escena: los sistemas que buscan
// los objetos de un tipo (luces, terrenos, tilemaps, sprites, canvas, scripts,
// emisores, cuerpos) los visitan en el orden de la vista plana, que es el
// preorden del arbol sin la raiz, y dentro de un objeto en el orden de
// insercion de sus componentes. Las escenas se arman y se modifican al azar
// (altas, bajas, reparentados, componentes agregados y quitados, objetos
// inactivos, deshacer y rehacer) y en cada paso se compara el recorrido con
// el preorden leido del arbol.
#include "SceneSerializationTestsDetalle.h"
#include "../FunshiEngineGL/src/Comandos/GestorComandos.h"
#include "../FunshiEngineGL/src/Comandos/Componentes/AgregarComponenteComando.h"
#include "../FunshiEngineGL/src/Comandos/Componentes/QuitarComponenteComando.h"
#include "../FunshiEngineGL/src/Comandos/Objetos/BorrarObjetoComando.h"
#include "../FunshiEngineGL/src/Comandos/Objetos/CrearObjetoComando.h"
#include "../FunshiEngineGL/src/Comandos/Objetos/DuplicarObjetoComando.h"
#include "../FunshiEngineGL/src/Comandos/Objetos/ReparentarComando.h"
#include "../FunshiEngineGL/src/Herramientas/TypeUtils.h"
#include "../FunshiEngineGL/src/Iluminacion/LightSystem.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Escena/Light.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Colliders/TerrenoCollider.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Colliders/TilemapCollider.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Juego2D/Tilemap.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Nucleo/CatalogoComponentes.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Render/SpriteRenderer.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Terreno/Terreno.h"
#include "../FunshiEngineGL/src/Scenes/Juego/Canvas3D.h"
#include "../FunshiEngineGL/src/Scenes/Juego/RecolectorCanvas.h"
#include "../FunshiEngineGL/src/Scenes/Registro/RecorridoComponentes.h"

#include <algorithm>
#include <iterator>
#include <random>
#include <utility>

namespace {

// Objetos de la escena en preorden (sin la raiz), leidos del arbol y no de la
// vista plana.
std::vector<GameObject*> preordenDelArbol(SceneRegistry& reg) {
    std::vector<GameObject*> salida;
    reg.getEntitysTree()->recorrerDescendientesPreorden(
        [&](GameObject*, GameObject* hijo) { salida.push_back(hijo); });
    return salida;
}

std::vector<GameObject*> vistaPlana(SceneRegistry& reg) {
    std::vector<GameObject*> salida;
    ListaDE<GameObject*>* lista = reg.getGameObjects();
    if (!lista || lista->isEmpty()) return salida;
    Position<GameObject*>* pos = lista->first();
    while (pos) {
        salida.push_back(pos->getElement());
        pos = (pos != lista->last()) ? lista->next(pos) : nullptr;
    }
    return salida;
}

// Tipos que se agregan al azar. Script, InterfaceComponent e InterfazGrafica
// admiten varias instancias por objeto; los colliders se excluyen entre si y
// RigidBody exige un collider.
const char* const kTipos[] = {
    "Light",          "Terreno",         "SpriteRenderer", "Tilemap",
    "Canvas",         "EmisorParticulas", "Script",        "InterfaceComponent",
    "CubeCollider",   "RigidBody",       "TilemapCollider", "TerrenoCollider",
    "Skybox",         "EfectoPantalla",  "Color",          "GrupoUI",
};

// Escena con su editor y su historial, modificada paso a paso al azar.
struct EscenaAlAzar {
    SceneRegistry reg;
    EventBus bus;
    AssetManager assets;
    EditorController editor{&reg, nullptr, &bus, &assets};
    std::mt19937 azar;
    int creados = 0;

    explicit EscenaAlAzar(unsigned semilla) : azar(semilla) {}

    GestorComandos& comandos() { return *editor.getGestorComandos(); }

    int numero(int hasta) {
        return static_cast<int>(azar() % static_cast<unsigned>(hasta));
    }

    GameObject* alguno() {
        const std::vector<GameObject*> objetos = vistaPlana(reg);
        if (objetos.empty()) return nullptr;
        return objetos[static_cast<std::size_t>(numero(static_cast<int>(objetos.size())))];
    }

    std::unique_ptr<Component> componenteAlAzar(GameObject& objeto) {
        const char* tipo = kTipos[numero(static_cast<int>(std::size(kTipos)))];
        const DescriptorComponente* desc = CatalogoComponentes::instancia().buscar(tipo);
        if (!desc || !desc->crear) return nullptr;
        return desc->crear(objeto);
    }

    // Objeto nuevo con algunos componentes agregados antes de insertarlo (como
    // un prefab o un clon), colgado de la raiz o de un objeto al azar.
    void crear() {
        GameObject* padre = numero(3) == 0 ? reg.getRoot() : alguno();
        if (!padre) padre = reg.getRoot();
        auto objeto = GameObjectFactory::createSimpleObject(
            padre, ("Obj" + std::to_string(++creados)).c_str());
        const int extras = numero(3);
        for (int i = 0; i < extras; ++i) {
            if (auto c = componenteAlAzar(*objeto)) objeto->addComponent(std::move(c));
        }
        comandos().ejecutar(std::make_unique<CrearObjetoComando>(
            &editor, &reg, std::move(objeto), padre));
    }

    void paso() {
        GameObject* objeto = alguno();
        switch (numero(11)) {
            case 0:
            case 1:
                crear();
                break;
            case 2:
                if (objeto)
                    comandos().ejecutar(
                        std::make_unique<BorrarObjetoComando>(&editor, objeto, &reg));
                break;
            case 3: {
                GameObject* padre = numero(3) == 0 ? reg.getRoot() : alguno();
                if (objeto && padre && padre != objeto)
                    comandos().ejecutar(
                        std::make_unique<ReparentarComando>(&editor, objeto, padre, &reg));
                break;
            }
            case 4:
            case 5:
                if (objeto) {
                    if (auto c = componenteAlAzar(*objeto))
                        comandos().ejecutar(std::make_unique<AgregarComponenteComando>(
                            &editor, objeto, std::move(c), &reg));
                }
                break;
            case 6:
                if (objeto) {
                    // Un componente al azar que no sea el Transform.
                    std::vector<Component*> candidatos;
                    ListaDE<Component*>* lista = objeto->getComponents();
                    Position<Component*>* pos = lista->first();
                    while (pos) {
                        if (!dynamic_cast<Transform*>(pos->getElement()))
                            candidatos.push_back(pos->getElement());
                        pos = (pos != lista->last()) ? lista->next(pos) : nullptr;
                    }
                    if (!candidatos.empty()) {
                        Component* c = candidatos[static_cast<std::size_t>(
                            numero(static_cast<int>(candidatos.size())))];
                        comandos().ejecutar(std::make_unique<QuitarComponenteComando>(
                            &editor, objeto, nombreSimpleTipo(typeid(*c)), &reg));
                    }
                }
                break;
            case 7:
                if (comandos().puedeDeshacer()) comandos().deshacer();
                break;
            case 8:
                if (comandos().puedeRehacer()) comandos().rehacer();
                break;
            case 9:
                if (objeto) objeto->setState(!objeto->getState());
                break;
            case 10:
                if (objeto)
                    comandos().ejecutar(std::make_unique<DuplicarObjetoComando>(
                        &editor, objeto, nullptr, &reg));
                break;
        }
    }
};

// Duenos de las luces que recoge el sistema de luces: los objetos activos con
// Light, en preorden.
std::vector<GameObject*> duenosEsperados(SceneRegistry& reg) {
    std::vector<GameObject*> salida;
    for (GameObject* o : preordenDelArbol(reg)) {
        if (o->estaActivoEnJerarquia() && o->getComponent<Light>()) salida.push_back(o);
    }
    return salida;
}

// Pares (objeto, componente) de tipo T leidos del arbol: preorden y, dentro de
// cada objeto, orden de insercion.
template <typename T>
std::vector<std::pair<GameObject*, Component*>> paresEsperados(SceneRegistry& reg) {
    std::vector<std::pair<GameObject*, Component*>> salida;
    for (GameObject* o : preordenDelArbol(reg)) {
        ListaDE<Component*>* lista = o->getComponents();
        if (lista->isEmpty()) continue;
        Position<Component*>* pos = lista->first();
        while (pos) {
            if (dynamic_cast<T*>(pos->getElement())) salida.push_back({o, pos->getElement()});
            pos = (pos != lista->last()) ? lista->next(pos) : nullptr;
        }
    }
    return salida;
}

// La vista por tipo del registro coincide con los pares leidos del arbol, y
// recorrerConComponente visita lo mismo por la vista que por la lista.
template <typename T>
bool vistaCoincide(SceneRegistry& reg, const char* tipo, const std::string& contexto) {
    std::vector<std::pair<GameObject*, Component*>> vista;
    for (const ParComponente& par : reg.vistaComponentes<T>())
        vista.push_back({par.objeto, par.componente});
    const bool pares = vista == paresEsperados<T>(reg);
    CHECK(pares, "la vista de " << tipo << " sigue el preorden y el orden de insercion ("
                                << contexto << ")");

    std::vector<std::pair<GameObject*, T*>> porVista;
    std::vector<std::pair<GameObject*, T*>> porLista;
    recorrerConComponente<T>(reg.getGameObjects(), &reg,
                             [&](GameObject* o, T* c) { porVista.push_back({o, c}); });
    recorrerConComponente<T>(reg.getGameObjects(), nullptr,
                             [&](GameObject* o, T* c) { porLista.push_back({o, c}); });
    const bool recorridos = porVista == porLista;
    CHECK(recorridos, "recorrer " << tipo << " por la vista y por la lista coincide ("
                                  << contexto << ")");
    return pares && recorridos;
}

bool comprobarVistas(SceneRegistry& reg, const std::string& contexto) {
    bool ok = true;
    ok = vistaCoincide<Light>(reg, "Light", contexto) && ok;
    ok = vistaCoincide<Terreno>(reg, "Terreno", contexto) && ok;
    ok = vistaCoincide<SpriteRenderer>(reg, "SpriteRenderer", contexto) && ok;
    ok = vistaCoincide<Tilemap>(reg, "Tilemap", contexto) && ok;
    ok = vistaCoincide<Canvas>(reg, "Canvas", contexto) && ok;
    ok = vistaCoincide<EmisorParticulas>(reg, "EmisorParticulas", contexto) && ok;
    ok = vistaCoincide<Script>(reg, "Script", contexto) && ok;
    ok = vistaCoincide<InterfaceComponent>(reg, "InterfaceComponent", contexto) && ok;
    ok = vistaCoincide<RigidBody>(reg, "RigidBody", contexto) && ok;
    ok = vistaCoincide<Collider>(reg, "Collider", contexto) && ok;
    ok = vistaCoincide<TilemapCollider>(reg, "TilemapCollider", contexto) && ok;
    ok = vistaCoincide<TerrenoCollider>(reg, "TerrenoCollider", contexto) && ok;
    ok = vistaCoincide<GrupoUI>(reg, "GrupoUI", contexto) && ok;
    ok = vistaCoincide<Component>(reg, "Component", contexto) && ok;
    return ok;
}

bool comprobarRecorridos(SceneRegistry& reg, const std::string& contexto) {
    bool ok = true;
    const std::vector<GameObject*> preorden = preordenDelArbol(reg);
    const bool vistaEnPreorden = vistaPlana(reg) == preorden;
    CHECK(vistaEnPreorden, "la vista plana sigue el preorden del arbol (" << contexto << ")");
    ok = ok && vistaEnPreorden;

    LightSystem luces;
    std::vector<LightData> datos;
    std::vector<GameObject*> duenos;
    luces.collectLights(reg.getGameObjects(), datos, &duenos);
    const bool lucesEnOrden = duenos == duenosEsperados(reg) && datos.size() == duenos.size();
    CHECK(lucesEnOrden, "las luces se recogen en preorden (" << contexto << ")");
    ok = ok && lucesEnOrden;

    // Canvas de la escena: por la vista de Canvas del registro salen los
    // mismos, en el mismo orden, que recorriendo la lista entera.
    ListaDE<GameObject*>* lista = reg.getGameObjects();
    const bool canvasIguales =
        RecolectorCanvas::recolectar(lista, &reg) == RecolectorCanvas::recolectar(lista);
    std::vector<GameObject*> pantallaLista, escenaLista, pantallaVista, escenaVista;
    Canvas3D::recolectarPorModo(lista, pantallaLista, escenaLista);
    Canvas3D::recolectarPorModo(lista, pantallaVista, escenaVista, &reg);
    const bool porModoIguales = pantallaLista == pantallaVista && escenaLista == escenaVista &&
                                Canvas3D::recolectar(lista, &reg) == escenaLista &&
                                Canvas3D::recolectarPantalla(lista, &reg) == pantallaLista;
    CHECK(canvasIguales && porModoIguales,
          "los canvas salen iguales por la vista y por la lista (" << contexto << ")");
    ok = ok && canvasIguales && porModoIguales;
    return ok;
}

void recorridosEnEscenasAlAzar() {
    for (unsigned semilla : {7u, 1234u, 98765u}) {
        EscenaAlAzar escena(semilla);
        for (int i = 0; i < 12; ++i) escena.crear();
        std::size_t maxObjetos = 0;
        std::size_t maxLuces = 0;
        for (int paso = 0; paso < 250; ++paso) {
            escena.paso();
            const std::string contexto =
                "semilla " + std::to_string(semilla) + ", paso " + std::to_string(paso);
            if (!comprobarRecorridos(escena.reg, contexto)) break;
            if (!comprobarVistas(escena.reg, contexto)) break;
            maxObjetos = std::max(maxObjetos, vistaPlana(escena.reg).size());
            maxLuces = std::max(maxLuces, duenosEsperados(escena.reg).size());
        }
        CHECK(maxObjetos >= 12 && maxLuces >= 2,
              "la escena al azar llega a tener objetos y luces (semilla " << semilla << ": "
                                                                          << maxObjetos << " objetos, "
                                                                          << maxLuces << " luces)");
    }
}

// Las vistas se rearman solo cuando cambia la escena o los componentes de un
// objeto registrado; un objeto fuera de la escena no las invalida.
void reconstruccionDiferidaDeLasVistas() {
    SceneRegistry reg;
    GameObject* raiz = reg.getRoot();
    raiz->addComponent(std::make_unique<Light>());
    GameObject* a = reg.createObject(GameObjectFactory::createSimpleObject(raiz, "A"), raiz);
    GameObject* b = reg.createObject(GameObjectFactory::createSimpleObject(a, "B"), a);
    a->addComponent(std::make_unique<Light>());
    b->addComponent(std::make_unique<Script>());
    b->addComponent(std::make_unique<Script>());

    const std::vector<ParComponente>& luces = reg.vistaComponentes<Light>();
    CHECK(luces.size() == 1 && luces[0].objeto == a,
          "la vista de luces deja afuera a la raiz y tiene la luz de A");
    const std::vector<ParComponente>& scripts = reg.vistaComponentes<Script>();
    CHECK(scripts.size() == 2 && scripts[0].objeto == b && scripts[1].objeto == b &&
              scripts[0].componente != scripts[1].componente,
          "dos Script del mismo objeto dan dos pares, en orden de insercion");

    const std::uint64_t armadas = reg.reconstruccionesVistasComponentes();
    reg.vistaComponentes<Light>();
    reg.vistaComponentes<Script>();
    b->setState(false);
    reg.vistaComponentes<Light>();
    CHECK(reg.reconstruccionesVistasComponentes() == armadas,
          "sin cambios de estructura ni de componentes las vistas no se rearman");
    CHECK(&reg.vistaComponentes<Light>() == &luces,
          "la lista de un tipo conserva su direccion al pedir otros tipos");

    auto suelto = GameObjectFactory::createSimpleObject(nullptr, "Suelto");
    const std::uint64_t revision = reg.revisionComponentes();
    suelto->addComponent(std::make_unique<Light>());
    CHECK(reg.revisionComponentes() == revision,
          "un objeto fuera de la escena no avisa sus componentes al registro");

    b->addComponent(std::make_unique<Light>());
    CHECK(reg.revisionComponentes() != revision,
          "un objeto registrado avisa al agregar un componente");
    CHECK(reg.vistaComponentes<Light>().size() == 2 &&
              reg.vistaComponentes<Light>()[1].objeto == b,
          "la vista de luces se rearma al agregar una luz a un objeto registrado");

    std::vector<std::unique_ptr<GameObject>> extraidos = reg.takeSubtree(b);
    CHECK(extraidos.size() == 1, "se extrae el subarbol de B");
    const std::uint64_t sinB = reg.revisionComponentes();
    extraidos[0]->addComponent(std::make_unique<Color>());
    CHECK(reg.revisionComponentes() == sinB,
          "un objeto extraido de la escena deja de avisar sus componentes");
    CHECK(reg.vistaComponentes<Script>().empty() && reg.vistaComponentes<Light>().size() == 1,
          "las vistas dejan afuera al subarbol extraido");
    reg.restoreSubtree(std::move(extraidos), a);
    CHECK(reg.vistaComponentes<Script>().size() == 2 && reg.vistaComponentes<Color>().size() == 1,
          "las vistas vuelven a tener al subarbol restaurado con su componente nuevo");
    const std::uint64_t restaurado = reg.revisionComponentes();
    b->deleteComponent(b->getComponent<Color>());
    CHECK(reg.revisionComponentes() != restaurado,
          "el objeto restaurado vuelve a avisar sus componentes");
    CHECK(reg.vistaComponentes<Color>().empty(), "la vista se rearma al quitar un componente");

    reg.clear();
    CHECK(reg.vistaComponentes<Light>().empty() && reg.vistaComponentes<Script>().empty(),
          "las vistas quedan vacias al vaciar la escena");
}

}  // namespace

void recorridosPorTipoEnPreorden() {
    recorridosEnEscenasAlAzar();
    reconstruccionDiferidaDeLasVistas();
}
