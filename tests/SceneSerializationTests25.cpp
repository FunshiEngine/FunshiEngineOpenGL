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
#include "../FunshiEngineGL/src/Objetos/Componentes/Nucleo/CatalogoComponentes.h"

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
            if (!comprobarRecorridos(escena.reg, "semilla " + std::to_string(semilla) +
                                                     ", paso " + std::to_string(paso)))
                break;
            maxObjetos = std::max(maxObjetos, vistaPlana(escena.reg).size());
            maxLuces = std::max(maxLuces, duenosEsperados(escena.reg).size());
        }
        CHECK(maxObjetos >= 12 && maxLuces >= 2,
              "la escena al azar llega a tener objetos y luces (semilla " << semilla << ": "
                                                                          << maxObjetos << " objetos, "
                                                                          << maxLuces << " luces)");
    }
}

}  // namespace

void recorridosPorTipoEnPreorden() {
    recorridosEnEscenasAlAzar();
}
