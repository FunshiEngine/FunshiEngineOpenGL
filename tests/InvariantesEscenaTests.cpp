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
#include "InvariantesEscenaTestsDetalle.h"

#include <algorithm>
#include <utility>

#include "../FunshiEngineGL/src/Objetos/GameObjectFactory.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Audio/AudioSource.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Escena/Light.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Escena/Transform.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Render/Color.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Render/Material.h"
#include "../FunshiEngineGL/src/Scenes/Registro/SceneRegistry.h"

namespace InvariantesEscenaTestsDetalle {

int total = 0;
int fallos = 0;

std::vector<Component*> componentesDe(GameObject& objeto) {
    std::vector<Component*> salida;
    ListaDE<Component*>* lista = objeto.getComponents();
    if (!lista || lista->isEmpty()) return salida;
    Position<Component*>* pos = lista->first();
    while (pos) {
        salida.push_back(pos->getElement());
        pos = pos != lista->last() ? lista->next(pos) : nullptr;
    }
    return salida;
}

bool esSubsecuencia(const std::vector<Component*>& parte,
                    const std::vector<Component*>& todo) {
    std::size_t i = 0;
    for (Component* c : todo) {
        if (i < parte.size() && c == parte[i]) ++i;
    }
    return i == parte.size();
}

}  // namespace InvariantesEscenaTestsDetalle

namespace {

// Agrega un ComponentePrueba<N> por cada N de la secuencia y anota sus
// punteros: muchos tipos distintos fuerzan a crecer el almacenamiento de
// componentes del objeto.
template <int... N>
void agregarComponentesPrueba(GameObject& objeto, std::vector<Component*>& salida,
                              std::integer_sequence<int, N...>) {
    auto agregar = [&](std::unique_ptr<Component> componente) {
        salida.push_back(componente.get());
        objeto.addComponent(std::move(componente));
    };
    (agregar(std::make_unique<ComponentePrueba<N + 100>>()), ...);
}

}  // namespace

// --- I2: punteros estables a GameObject y Component -------------------------
// La identidad de un objeto en las ABI de scripts (C++, Java/Kotlin, Rust) es
// la direccion del GameObject, y el inspector, los comandos y la WebUI guardan
// Component* entre cuadros. Ninguna mutacion de otros componentes, de otros
// objetos del registro ni de la jerarquia puede mover a un objeto vivo ni a
// sus componentes.
void punterosEstablesAnteMutaciones() {
    SceneRegistry registro;
    GameObject* raiz = registro.getRoot();
    GameObject* padreA = registro.createObject(
        GameObjectFactory::createSimpleObject(raiz, "PadreA"), raiz);
    GameObject* padreB = registro.createObject(
        GameObjectFactory::createSimpleObject(raiz, "PadreB"), raiz);
    GameObject* objeto = registro.createObject(
        GameObjectFactory::createSimpleObject(raiz, "Observado"), padreA);
    CHECK(padreA && padreB && objeto, "se crea la jerarquia de prueba");
    if (!padreA || !padreB || !objeto) return;
    padreB->getComponent<Transform>()->setTranslatef(3.0f, -1.0f, 2.0f);

    const int idObjeto = objeto->getId();
    const ObjetoHandle handle = objeto->getHandle();
    Transform* transform = objeto->getComponent<Transform>();

    auto color = std::make_unique<Color>();
    Color* pColor = color.get();
    objeto->addComponent(std::move(color));
    auto prueba = std::make_unique<ComponentePrueba<1>>();
    ComponentePrueba<1>* pPrueba = prueba.get();
    objeto->addComponent(std::move(prueba));
    auto material = std::make_unique<Material>();
    Material* pMaterial = material.get();
    objeto->addComponent(std::move(material));

    const std::vector<Component*> propios = componentesDe(*objeto);
    CHECK(propios.size() == 4 && propios[0] == transform && propios[1] == pColor &&
              propios[2] == pPrueba && propios[3] == pMaterial,
          "el objeto arranca con Transform, Color, prueba y Material en orden");

    auto mismosComponentes = [&]() {
        const std::vector<Component*> ahora = componentesDe(*objeto);
        return esSubsecuencia(propios, ahora) &&
               objeto->getComponent<Transform>() == transform &&
               objeto->getComponent<Color>() == pColor &&
               objeto->getComponent<ComponentePrueba<1>>() == pPrueba &&
               objeto->getComponent<Material>() == pMaterial;
    };
    auto mismoObjeto = [&]() {
        return registro.getObjectByID(idObjeto) == objeto &&
               registro.resolver(handle) == objeto && registro.contains(objeto);
    };

    // 1. Agregar y quitar otros componentes del mismo objeto.
    {
        std::vector<Component*> extra;
        agregarComponentesPrueba(*objeto, extra, std::make_integer_sequence<int, 48>{});
        auto luz = std::make_unique<Light>();
        Light* pLuz = luz.get();
        objeto->addComponent(std::move(luz));
        auto audio = std::make_unique<AudioSource>();
        AudioSource* pAudio = audio.get();
        objeto->addComponent(std::move(audio));
        CHECK(componentesDe(*objeto).size() == propios.size() + extra.size() + 2,
              "se agregan 50 componentes mas al objeto");
        CHECK(mismosComponentes(),
              "agregar componentes no mueve Transform, Color, prueba ni Material");

        // Bajas intercaladas: borrar, extraer y volver a agregar.
        for (std::size_t i = 0; i < extra.size(); i += 2) objeto->deleteComponent(extra[i]);
        std::unique_ptr<Component> extraido = objeto->extractComponent(pLuz);
        CHECK(extraido.get() == pLuz, "extractComponent devuelve el mismo componente");
        objeto->deleteComponent(pAudio);
        CHECK(mismosComponentes(),
              "borrar y extraer otros componentes no mueve los que quedan");
        bool restantesIntactos = true;
        const std::vector<Component*> ahora = componentesDe(*objeto);
        for (std::size_t i = 1; i < extra.size(); i += 2) {
            if (std::find(ahora.begin(), ahora.end(), extra[i]) == ahora.end())
                restantesIntactos = false;
        }
        CHECK(restantesIntactos,
              "los componentes de prueba que no se borraron conservan su direccion");

        objeto->addComponent(std::move(extraido));
        CHECK(objeto->getComponent<Light>() == pLuz,
              "un componente extraido vuelve con la misma direccion");
        CHECK(mismosComponentes() && mismoObjeto(),
              "volver a agregar un componente no mueve al objeto ni a los demas");
    }

    // 2. Agregar y quitar muchos objetos en el registro (crece su
    //    almacenamiento y se reutilizan ids liberados).
    {
        std::vector<std::pair<int, GameObject*>> vivos;
        std::vector<GameObject*> creados;
        for (int i = 0; i < 300; ++i) {
            GameObject* padre = (i % 3 == 0) ? raiz : (i % 3 == 1 ? padreA : objeto);
            GameObject* nuevo = registro.createObject(
                GameObjectFactory::createSimpleObject(nullptr, "Relleno"), padre);
            creados.push_back(nuevo);
        }
        CHECK(mismoObjeto() && mismosComponentes(),
              "crear 300 objetos no mueve al objeto observado ni a sus componentes");

        for (std::size_t i = 0; i < creados.size(); ++i) {
            if (i % 2 == 0) {
                registro.deleteObject(creados[i]);
            } else {
                vivos.emplace_back(creados[i]->getId(), creados[i]);
            }
        }
        for (int i = 0; i < 40; ++i) {
            GameObject* nuevo = registro.createObject(
                GameObjectFactory::createSimpleObject(nullptr, "Reuso"), padreB);
            vivos.emplace_back(nuevo->getId(), nuevo);
        }
        bool vivosIntactos = true;
        for (const auto& [id, puntero] : vivos) {
            if (registro.getObjectByID(id) != puntero) vivosIntactos = false;
        }
        CHECK(vivosIntactos,
              "borrar objetos y reutilizar sus ids no mueve a los que siguen vivos");
        CHECK(mismoObjeto() && mismosComponentes(),
              "borrar objetos (incluidos hijos del observado) no mueve al observado");
    }

    // 3. Reparentar con y sin conservar la pose mundial.
    {
        CHECK(registro.reparent(objeto, padreB), "reparenta el objeto bajo PadreB");
        CHECK(objeto->getParentEntity() == padreB && mismoObjeto() && mismosComponentes(),
              "reparentar conservando la pose mundial no mueve objeto ni componentes");
        CHECK(registro.reparent(objeto, raiz, false), "reparenta el objeto bajo la raiz");
        CHECK(objeto->getParentEntity() == raiz && mismoObjeto() && mismosComponentes(),
              "reparentar sin conservar la pose no mueve objeto ni componentes");
        CHECK(registro.reparent(padreA, objeto), "reparenta PadreA bajo el objeto");
        CHECK(mismoObjeto() && mismosComponentes() &&
                  registro.getObjectByID(padreA->getId()) == padreA,
              "colgar otro objeto debajo no mueve a ninguno de los dos");
        CHECK(registro.reparent(padreA, raiz) && registro.reparent(objeto, padreA),
              "vuelve a la jerarquia original");
        CHECK(objeto->getParentEntity() == padreA && mismoObjeto() && mismosComponentes(),
              "tras varios reparentados el objeto sigue siendo el mismo");
    }

    // 4. Desacoplar y restaurar el subarbol (deshacer y rehacer un borrado):
    //    vuelven las mismas instancias, no copias.
    {
        std::vector<std::unique_ptr<GameObject>> subarbol = registro.takeSubtree(padreA);
        bool contieneObservado = false;
        for (const auto& o : subarbol) contieneObservado |= (o.get() == objeto);
        CHECK(contieneObservado && !registro.contains(objeto),
              "takeSubtree saca al observado del registro sin destruirlo");
        GameObject* restaurado = registro.restoreSubtree(std::move(subarbol), raiz);
        CHECK(restaurado == padreA, "restoreSubtree devuelve la misma raiz del subarbol");
        CHECK(objeto->getParentEntity() == padreA && mismoObjeto() && mismosComponentes(),
              "deshacer el borrado devuelve el mismo objeto con los mismos componentes");
    }
}

int main() {
    punterosEstablesAnteMutaciones();

    std::cout << (fallos == 0 ? "OK" : "FALLOS") << ": " << total
              << " comprobaciones" << std::endl;
    return fallos == 0 ? 0 : 1;
}
