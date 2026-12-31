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
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <utility>

#include "../FunshiEngineGL/src/Behaviour/Backends/ComandoCompilacionCpp.h"
#include "../FunshiEngineGL/src/Behaviour/Backends/SondeoToolchain.h"
#include "../FunshiEngineGL/src/Objetos/GameObjectFactory.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Audio/AudioSource.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Colliders/CubeCollider.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Escena/Light.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Escena/Transform.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Render/Color.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Render/Material.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/RigidBody/RigidBody.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Scripting/Script.h"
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

// Componente que deja su huella en la X del Transform del dueno: x = x*10 + D.
// Leida al final del cuadro, la X dice en que orden paso cada componente (y,
// con la sincronizacion del RigidBody, si la pose del cuerpo se escribio
// antes que todos).
template <int D>
class ComponenteDigito : public Component {
public:
    void onUpdate(GameObject& owner, float /*deltaTime*/) override {
        Transform* t = owner.getComponent<Transform>();
        const float* p = t->getTranslatef();
        t->setTranslatef(p[0] * 10.0f + static_cast<float>(D), p[1], p[2]);
    }

protected:
    void serializeComponent(std::ostream* /*file*/) override {}
    void deserializeComponent(std::istream* /*file*/) override {}
};

// Script C++ que deja el digito 2 con la misma regla, usando la API de
// scripts del motor (como lo haria un script de usuario).
std::string fuenteScriptDigito() {
    return
        "#include \"Behaviour/IScriptBehaviour.h\"\n"
        "\n"
        "class FUNSHI_NOMBRE_CLASE : public IScriptBehaviour {\n"
        "public:\n"
        "    int pasos = 0;\n"
        "\n"
        "    REFLECT_INICIO(FUNSHI_NOMBRE_CLASE)\n"
        "        REFLECT_CAMPO(pasos)\n"
        "    REFLECT_FIN\n"
        "\n"
        "    void onStart(GameObject*) override {}\n"
        "    void onUpdate(GameObject* owner, float) override {\n"
        "        ++pasos;\n"
        "        if (!api) return;\n"
        "        api->fijarPosicion(owner, api->posicionX(owner) * 10.0f + 2.0f,\n"
        "                           api->posicionY(owner), api->posicionZ(owner));\n"
        "    }\n"
        "\n"
        "    std::vector<::ReflejoScripts::DefCampo>\n"
        "    camposReflejados() const override { return reflexion(); }\n"
        "};\n"
        "\n"
        "extern \"C\" FUNSHI_COMPORTAMIENTO_EXPORT IScriptBehaviour*\n"
        "FUNSHI_CREAR_COMPORTAMIENTO(const MotorScript::ApiScriptGameObject* api) {\n"
        "    (void)api;\n"
        "    return new FUNSHI_NOMBRE_CLASE();\n"
        "}\n";
}

// Script cuyo onUpdate de componente deja el digito 5: separa en la huella
// lo que hace Script::actualizar (el script de usuario, digito 2) de lo que
// hace el hook onUpdate del mismo componente.
class ScriptConHuella : public Script {
public:
    void onUpdate(GameObject& owner, float /*deltaTime*/) override {
        Transform* t = owner.getComponent<Transform>();
        const float* p = t->getTranslatef();
        t->setTranslatef(p[0] * 10.0f + 5.0f, p[1], p[2]);
    }
};

// Mismo criterio que scripts-runtime-tests: con MSVC el compilador necesita
// el entorno de Visual Studio, y sin compilador no hay script que cargar.
bool puedeCompilarScripts(std::string& motivo) {
    if (CompilacionCpp::familiaCompilador() == CompilacionCpp::Familia::Msvc) {
        motivo = "toolchain MSVC: requiere el entorno de Visual Studio";
        return false;
    }
    const char* cxx = std::getenv("FUNSHI_CXX");
    const std::string ruta = cxx && *cxx ? cxx : FUNSHI_CXX_COMPILER;
    if (!SondeoToolchain::sondear(ruta, "--version")) {
        motivo = "no hay compilador C++";
        return false;
    }
    return true;
}

// Objeto con un RigidBody estatico en el origen: su sincronizacion devuelve
// al dueno a X = 0 sin importar donde se lo haya movido.
struct ObjetoConCuerpo {
    GameObject objeto;
    Transform* transform = nullptr;

    void agregarCuerpo() {
        transform = objeto.getComponent<Transform>();
        auto collider = std::make_unique<CubeCollider>(0.5f, 0.5f, 0.5f, transform, &objeto);
        Collider* c = collider.get();
        objeto.addComponent(std::move(collider));
        objeto.addComponent(std::make_unique<RigidBody>(c, 0.0f));
    }
    float xTrasUnCuadro() {
        transform->setTranslatef(7.0f, 0.0f, 0.0f);
        objeto.update(1.0f / 60.0f);
        return transform->getTranslatef()[0];
    }
};

bool igual(float a, float b) { return std::fabs(a - b) < 1e-3f; }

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

// --- I1: orden de actualizacion dentro de un objeto -------------------------
// GameObject::update sincroniza primero el RigidBody (pose del cuerpo al
// dueno) y despues recorre los componentes en orden de insercion: a cada
// Script le llama actualizar y, a todos, onUpdate. Cada paso deja un digito
// en la X del Transform; la X final dice el orden (un 7 delante significa que
// la sincronizacion del cuerpo no fue la primera).
void ordenDeActualizacionPorObjeto() {
    // 1. RigidBody antes que todos los onUpdate, y onUpdate en orden de
    //    insercion aunque haya componentes antes que el cuerpo.
    {
        ObjetoConCuerpo o;
        std::vector<int> registro;
        auto primero = std::make_unique<ComponenteDigito<1>>();
        Component* pPrimero = primero.get();
        o.objeto.addComponent(std::move(primero));
        o.agregarCuerpo();
        o.objeto.addComponent(std::make_unique<ComponenteDigito<3>>());
        o.objeto.addComponent(std::make_unique<ComponenteDigito<4>>());
        auto marca = std::make_unique<ComponentePrueba<9>>();
        marca->registro = &registro;
        o.objeto.addComponent(std::move(marca));

        CHECK(igual(o.xTrasUnCuadro(), 134.0f),
              "RigidBody se sincroniza antes y los onUpdate siguen el orden de insercion");
        CHECK(registro.size() == 1u, "cada componente recibe un onUpdate por cuadro");

        // Sacar y volver a agregar manda al componente al final.
        std::unique_ptr<Component> sacado = o.objeto.extractComponent(pPrimero);
        o.objeto.addComponent(std::move(sacado));
        CHECK(igual(o.xTrasUnCuadro(), 341.0f),
              "un componente que vuelve a agregarse pasa al final del orden");

        // Un objeto inactivo no sincroniza ni actualiza.
        o.objeto.setState(false);
        CHECK(igual(o.xTrasUnCuadro(), 7.0f) && registro.size() == 2u,
              "un objeto inactivo no corre ninguna parte del update");
    }

    // 2. Script::actualizar en su lugar de la lista: despues de la
    //    sincronizacion del cuerpo y de los onUpdate de los componentes
    //    anteriores, antes del onUpdate del propio Script y de los
    //    componentes posteriores. Huella esperada: 0 (cuerpo), 1, 2 (script
    //    de usuario), 5 (onUpdate del Script), 3.
    std::string motivo;
    if (!puedeCompilarScripts(motivo)) {
        std::cout << "  [SKIP] orden con Script (" << motivo << ")" << std::endl;
        return;
    }
    TempPruebas::CarpetaPrueba carpeta("funshi_invariantes_orden_script");
    const std::filesystem::path fuente = carpeta.ruta() / "OrdenScriptDigito.cpp";
    {
        std::ofstream salida(fuente);
        salida << fuenteScriptDigito();
    }

    ObjetoConCuerpo o;
    o.objeto.addComponent(std::make_unique<ComponenteDigito<1>>());
    o.agregarCuerpo();
    auto script = std::make_unique<ScriptConHuella>();
    Script* pScript = script.get();
    pScript->setDllPath(fuente.string());
    o.objeto.addComponent(std::move(script));
    o.objeto.addComponent(std::make_unique<ComponenteDigito<3>>());

    const float x = o.xTrasUnCuadro();
    CHECK(pScript->estaCargado() && pScript->ultimoError().empty(),
          "el script de prueba compila y se carga: " << pScript->ultimoError());
    CHECK(igual(x, 1253.0f),
          "orden por objeto: RigidBody, onUpdate anterior, Script::actualizar, onUpdate "
          "del Script, onUpdate posterior (x="
              << x << ")");
}

// --- I2: direccion del transform global entre cuadros -----------------------
// Con un padre que no es identidad, getGlobalTransform() devuelve siempre el
// mismo buffer del objeto (el gizmo y los colliders guardan ese puntero entre
// cuadros); sin padre, o con padre identidad, devuelve el Transform local.
// Complementa la prueba de la cache del transform global en
// escena-serializacion-tests (A1), que fija el valor y la invalidacion.
void direccionDelTransformGlobalEntreCuadros() {
    SceneRegistry registro;
    GameObject* raiz = registro.getRoot();
    GameObject* abuelo = registro.createObject(
        GameObjectFactory::createSimpleObject(raiz, "Abuelo"), raiz);
    GameObject* padre = registro.createObject(
        GameObjectFactory::createSimpleObject(raiz, "Padre"), abuelo);
    GameObject* hijo = registro.createObject(
        GameObjectFactory::createSimpleObject(raiz, "Hijo"), padre);
    GameObject* hermano = registro.createObject(
        GameObjectFactory::createSimpleObject(raiz, "Hermano"), padre);
    CHECK(abuelo && padre && hijo && hermano, "se crea la jerarquia de prueba");
    if (!abuelo || !padre || !hijo || !hermano) return;
    Transform* tRaiz = raiz->getComponent<Transform>();
    Transform* tAbuelo = abuelo->getComponent<Transform>();
    Transform* tPadre = padre->getComponent<Transform>();
    Transform* tHijo = hijo->getComponent<Transform>();
    Transform* tHermano = hermano->getComponent<Transform>();

    // 1. Sin padre: el Transform local, cuadro tras cuadro.
    {
        auto suelto = GameObjectFactory::createSimpleObject(nullptr, "Suelto");
        Transform* local = suelto->getComponent<Transform>();
        bool siempreLocal = true;
        for (int cuadro = 0; cuadro < 4; ++cuadro) {
            local->setTranslatef(static_cast<float>(cuadro), 2.0f, -3.0f);
            suelto->update(1.0f / 60.0f);
            siempreLocal &= suelto->getGlobalTransform() == local;
        }
        CHECK(siempreLocal, "sin padre getGlobalTransform devuelve el Transform local");
        CHECK(raiz->getGlobalTransform() == tRaiz,
              "la raiz de la escena devuelve su Transform local");
    }

    // 2. Toda la cadena en identidad: cada nivel devuelve su local.
    CHECK(abuelo->getGlobalTransform() == tAbuelo && padre->getGlobalTransform() == tPadre &&
              hijo->getGlobalTransform() == tHijo,
          "con padres identidad cada objeto devuelve su Transform local");

    // 3. Padre no identidad: misma direccion en todos los cuadros, distinta
    //    del local, con el valor del cuadro.
    tPadre->setTranslatef(10.0f, 0.0f, 5.0f);
    Transform* globalHijo = hijo->getGlobalTransform();
    Transform* globalHermano = hermano->getGlobalTransform();
    CHECK(globalHijo != nullptr && globalHijo != tHijo,
          "con padre no identidad el global no es el Transform local");
    CHECK(globalHermano != nullptr && globalHermano != globalHijo &&
              globalHermano != tHermano,
          "cada objeto tiene su propio buffer de transform global");
    bool mismaDireccion = true;
    bool valoresDelCuadro = true;
    for (int cuadro = 0; cuadro < 5; ++cuadro) {
        const float c = static_cast<float>(cuadro);
        tPadre->setTranslatef(10.0f + c, 0.0f, 5.0f);
        tHijo->setTranslatef(2.0f, 3.0f + c, -1.0f);
        padre->update(1.0f / 60.0f);
        hijo->update(1.0f / 60.0f);
        Transform* g = hijo->getGlobalTransform();
        mismaDireccion &= (g == globalHijo) && (hermano->getGlobalTransform() == globalHermano);
        const float* p = g->getTranslatef();
        valoresDelCuadro &= std::fabs(p[0] - (12.0f + c)) < 1e-4f &&
                            std::fabs(p[1] - (3.0f + c)) < 1e-4f &&
                            std::fabs(p[2] - 4.0f) < 1e-4f;
    }
    CHECK(mismaDireccion,
          "con padre no identidad la direccion del global no cambia entre cuadros");
    CHECK(valoresDelCuadro, "el buffer estable tiene el valor del cuadro en curso");

    // 4. El padre vuelve a identidad (local) y despues se mueve otra vez: el
    //    buffer que se reutiliza es el mismo de antes.
    tPadre->setTranslatef(0.0f, 0.0f, 0.0f);
    CHECK(hijo->getGlobalTransform() == tHijo,
          "si el padre vuelve a identidad se devuelve otra vez el local");
    tPadre->setScalef(2.0f, 2.0f, 2.0f);
    CHECK(hijo->getGlobalTransform() == globalHijo,
          "al dejar de ser identidad el padre se vuelve al mismo buffer");
    tPadre->setScalef(1.0f, 1.0f, 1.0f);

    // 5. Padre identidad con abuelo no identidad: el global del padre ya no
    //    es identidad, asi que el hijo usa su buffer, y el padre el suyo.
    tAbuelo->setTranslatef(0.0f, 4.0f, 0.0f);
    Transform* globalPadre = padre->getGlobalTransform();
    CHECK(globalPadre != tPadre, "con abuelo no identidad el padre usa su buffer");
    // Y global del hijo: 4 del abuelo + 7 de su local (ultimo cuadro del paso 3).
    CHECK(hijo->getGlobalTransform() == globalHijo &&
              std::fabs(globalHijo->getTranslatef()[1] - 11.0f) < 1e-4f,
          "el hijo reutiliza su buffer con la pose del abuelo");
    tAbuelo->setTranslatef(0.0f, -2.0f, 1.0f);
    CHECK(padre->getGlobalTransform() == globalPadre && hijo->getGlobalTransform() == globalHijo,
          "mover el abuelo no cambia las direcciones de padre e hijo");

    // 6. Reparentar bajo otro padre no identidad conserva el buffer.
    CHECK(registro.reparent(hijo, abuelo, false), "reparenta el hijo bajo el abuelo");
    CHECK(hijo->getGlobalTransform() == globalHijo,
          "tras reparentar el global sigue en el mismo buffer");
}

int main() {
    punterosEstablesAnteMutaciones();
    ordenDeActualizacionPorObjeto();
    direccionDelTransformGlobalEntreCuadros();
    bytesDeFob2TrasGuardarYRecargar();
    refrescoDelColorDesdeAuxColor();

    std::cout << (fallos == 0 ? "OK" : "FALLOS") << ": " << total
              << " comprobaciones" << std::endl;
    return fallos == 0 ? 0 : 1;
}
