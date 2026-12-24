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
// Pruebas headless y end-to-end del sistema global de eventos y notificaciones
// de colision:
//   1. Bus nativo EventosScript (orden FIFO, multiples suscriptores, filtros,
//      deduplicacion por claveUnica, modificacion segura durante dispatch,
//      proteccion contra recursion infinita, separacion motor vs personalizado).
//   2. Integracion real con BulletPhysicsAdapter + SceneRegistry + scripts Java:
//      un script InventoryManager (que NO pertenece ni al Jugador ni al Item)
//      recibe ColisionInicio / ColisionPersistencia / ColisionFin al chocar
//      Jugador e Item, publica "ItemRecogido" con datos JSON, y dos scripts
//      independientes (HudManager y AudioManager) reciben el evento.
//      Tambien valida limpieza automatica al descargar scripts y objetoValido().

#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "TempPruebas.h"
#include "../FunshiEngineGL/src/Behaviour/Backends/BackendJava.h"
#include "../FunshiEngineGL/src/Behaviour/Backends/SondeoToolchain.h"
#include "../FunshiEngineGL/src/Behaviour/EventosScript.h"
#include "../FunshiEngineGL/src/Behaviour/Reflection/BehaviourReflection.h"
#include "../FunshiEngineGL/src/Behaviour/ScriptGameObject.h"
#include "../FunshiEngineGL/src/Behaviour/ScriptRuntime.h"
#include "../FunshiEngineGL/src/Fisicas/BulletPhysicsAdapter.h"
#include "../FunshiEngineGL/src/Fisicas/DetectorColisionesSinCuerpo.h"
#include "../FunshiEngineGL/src/Fisicas/PhysicsEngine.h"
#include "../FunshiEngineGL/src/Hilos/HiloActual.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Colliders/EsfereCollider.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/RigidBody/RigidBody.h"
#include "../FunshiEngineGL/src/Objetos/GameObject.h"
#include "../FunshiEngineGL/src/Objetos/GameObjectFactory.h"
#include "../FunshiEngineGL/src/Scenes/Registro/SceneRegistry.h"

namespace fs = std::filesystem;
using namespace ReflejoScripts;

namespace {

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

const ValorCampo* buscarCampo(const std::vector<ValorCampo>& v,
                              const std::string& n) {
    for (const auto& x : v)
        if (x.nombre == n) return &x;
    return nullptr;
}

void probarBusNativoEventosScript() {
    EventosScript bus;
    int duenoA = 1;
    int duenoB = 2;

    // 1. Orden FIFO y multiples suscriptores.
    std::vector<int> orden;
    EventosScript::Filtro f;
    f.nombreEvento = "ItemRecogido";
    const auto id1 = bus.suscribir(&duenoA, f, [&](const EventosScript::Datos& d) {
        if (d.origen == EventosScript::Origen::Personalizado && d.datos == "oro")
            orden.push_back(1);
    });
    const auto id2 = bus.suscribir(&duenoB, f, [&](const EventosScript::Datos& d) {
        if (d.datos == "oro") orden.push_back(2);
    });
    CHECK(id1 > 0 && id2 > id1, "ids de suscripcion crecientes y positivos");
    CHECK(bus.publicarPersonalizado("ItemRecogido", "oro"),
          "publicar evento personalizado devuelve true");
    CHECK(orden.size() == 2 && orden[0] == 1 && orden[1] == 2,
          "distribucion en orden FIFO determinista a multiples oyentes");

    // 2. Separacion motor vs personalizado: rechazo de eventos reservados del motor.
    CHECK(EventosScript::esEventoDelMotor("ColisionInicio"),
          "ColisionInicio es evento reservado del motor");
    CHECK(!EventosScript::esEventoDelMotor("ItemRecogido"),
          "ItemRecogido es evento personalizado");
    CHECK(!bus.publicarPersonalizado("ColisionInicio", "{}"),
          "publicarPersonalizado rechaza nombres reservados del motor");

    // 3. Deduplicacion por claveUnica para el mismo dueno.
    int llamadasUnico = 0;
    EventosScript::Filtro fUnico;
    fUnico.nombreEvento = "Mision";
    fUnico.claveUnica = "mision_principal";
    bus.suscribir(&duenoA, fUnico, [&](const EventosScript::Datos&) { llamadasUnico += 10; });
    bus.suscribir(&duenoA, fUnico, [&](const EventosScript::Datos&) { llamadasUnico += 1; });
    CHECK(bus.oyentesDeEvento("Mision") == 1,
          "claveUnica evita suscripciones duplicadas para el mismo script");
    bus.publicarPersonalizado("Mision", "");
    CHECK(llamadasUnico == 1, "solo corre la suscripcion vigente tras reemplazo por claveUnica");

    // 4. Modificacion segura durante dispatch (desuscribirse a si mismo y a otro).
    std::int64_t idAuto = 0;
    int vecesAuto = 0;
    EventosScript::Filtro fMut;
    fMut.nombreEvento = "Mut";
    idAuto = bus.suscribir(&duenoA, fMut, [&](const EventosScript::Datos&) {
        ++vecesAuto;
        bus.desuscribir(idAuto);
    });
    bus.publicarPersonalizado("Mut", "");
    bus.publicarPersonalizado("Mut", "");
    CHECK(vecesAuto == 1,
          "desuscribirse dentro del callback es seguro y evita nuevas entregas");

    // 5. Proteccion contra recursion infinita.
    int profundidad = 0;
    EventosScript::Filtro fRec;
    fRec.nombreEvento = "Bucle";
    bus.suscribir(&duenoA, fRec, [&](const EventosScript::Datos&) {
        ++profundidad;
        bus.publicarPersonalizado("Bucle", "");
    });
    bus.publicarPersonalizado("Bucle", "");
    CHECK(profundidad == 16,
          "el bus corta la recursion infinita en la profundidad maxima (16)");

    // 6. Limpieza por dueno.
    bus.quitarDe(&duenoA);
    CHECK(bus.oyentes(&duenoA) == 0 && bus.oyentes(&duenoB) == 1,
          "quitarDe limpia solo los oyentes del script indicado");
    bus.quitarDe(nullptr);
    CHECK(bus.oyentes() == 0, "quitarDe(nullptr) limpia todas las suscripciones");
}

void despacharContactosAEventos(const std::vector<EventoContacto>& eventos,
                                SceneRegistry& escena) {
    for (const EventoContacto& evento : eventos) {
        if (!evento.colliderA || !evento.colliderB) continue;
        GameObject* ownerA = evento.colliderA->getOwner();
        GameObject* ownerB = evento.colliderB->getOwner();
        if (!ownerA || !ownerB || !escena.contains(ownerA) ||
            !escena.contains(ownerB)) {
            continue;
        }
        EventosScript::DatosColision col;
        col.tipoContacto = evento.tipo == TipoContacto::Inicio        ? 1
                           : evento.tipo == TipoContacto::Persistencia ? 2
                                                                       : 3;
        col.objetoA = ownerA;
        col.objetoB = ownerB;
        col.colliderA = evento.colliderA;
        col.colliderB = evento.colliderB;
        col.idObjetoA = ownerA->getId();
        col.idObjetoB = ownerB->getId();
        col.nombreA = ownerA->inputName;
        col.nombreB = ownerB->inputName;
        col.etiquetaA = ownerA->getTag();
        col.etiquetaB = ownerB->getTag();
        for (int k = 0; k < 3; ++k) {
            col.punto[k] = evento.punto[k];
            col.normal[k] = evento.normal[k];
        }
        col.impulso = evento.impulso;
        col.esSensor = evento.esSensor;
        EventosScript::global().emitirColision(col.tipoContacto, col);
    }
}

void despacharContactosFisicaAEventos(PhysicsEngine& fisica,
                                      SceneRegistry& escena) {
    despacharContactosAEventos(fisica.tomarEventosContacto(), escena);
}

void probarIntegracionFisicaYJava() {
    Hilos::fijarHiloPrincipal();
    EventosScript::global().quitarDe(nullptr);

    SceneRegistry escena;
    GameObject* raiz = escena.createObject(
        GameObjectFactory::createSimpleObject(nullptr), nullptr);
    PhysicsEngine fisica(std::make_unique<BulletPhysicsAdapter>());
    fisica.fijarGravedad(0.0f, 0.0f, 0.0f);

    // 3 GameObjects independientes:
    //   - Jugador (tag "Jugador", collider + rigidbody)
    //   - Item    (tag "Item", collider + rigidbody)
    //   - Gestor  (SIN collider, aloja InventoryManager / HudManager / AudioManager)
    auto jugadorPtr = GameObjectFactory::createSimpleObject(raiz);
    std::snprintf(jugadorPtr->inputName, sizeof(jugadorPtr->inputName), "Jugador");
    jugadorPtr->setTag("Jugador");
    jugadorPtr->getComponent<Transform>()->setTranslatef(0.0f, 5.0f, 0.0f);
    auto colJ = std::make_unique<EsfereCollider>(
        1.0f, jugadorPtr->getComponent<Transform>(), jugadorPtr.get());
    EsfereCollider* colJPtr = colJ.get();
    jugadorPtr->addComponent(std::move(colJ));
    auto rbJ = std::make_unique<RigidBody>(colJPtr, 1.0f);
    rbJ->fijarUsoGravedad(false);
    RigidBody* rbJPtr = rbJ.get();
    jugadorPtr->addComponent(std::move(rbJ));
    GameObject* jugador = escena.createObject(std::move(jugadorPtr), raiz);
    fisica.addRigidBody(rbJPtr);

    auto itemPtr = GameObjectFactory::createSimpleObject(raiz);
    std::snprintf(itemPtr->inputName, sizeof(itemPtr->inputName), "MonedaDorada");
    itemPtr->setTag("Item");
    itemPtr->getComponent<Transform>()->setTranslatef(1.2f, 5.0f, 0.0f);
    auto colI = std::make_unique<EsfereCollider>(
        1.0f, itemPtr->getComponent<Transform>(), itemPtr.get());
    EsfereCollider* colIPtr = colI.get();
    itemPtr->addComponent(std::move(colI));
    auto rbI = std::make_unique<RigidBody>(colIPtr, 0.0f);
    rbI->fijarSensor(true);
    RigidBody* rbIPtr = rbI.get();
    itemPtr->addComponent(std::move(rbI));
    GameObject* item = escena.createObject(std::move(itemPtr), raiz);
    fisica.addRigidBody(rbIPtr);

    auto gestorPtr = GameObjectFactory::createSimpleObject(raiz);
    std::snprintf(gestorPtr->inputName, sizeof(gestorPtr->inputName), "GestorEscena");
    gestorPtr->setTag("Manager");
    GameObject* gestor = escena.createObject(std::move(gestorPtr), raiz);

    MotorScript::inyectarServiciosScript(nullptr, &escena, nullptr, &fisica);

    TempPruebas::CarpetaPrueba carpeta("funshi_eventos_java");
    const fs::path dir = carpeta.ruta();

    const std::string rutaInv = (dir / "InventoryManager.java").string();
    {
        std::ofstream f(rutaInv);
        f << "public class InventoryManager implements Comportamiento {\n"
             "    private long subInicio;\n"
             "    private long subPersistencia;\n"
             "    private long subFin;\n"
             "    public int inicios = 0;\n"
             "    public int persistencias = 0;\n"
             "    public int fines = 0;\n"
             "    public int sensorDetectado = 0;\n"
             "    public int rechazoMotor = 0;\n"
             "    public int objetoValidoOk = 0;\n"
             "    public String ultimoItem = \"\";\n"
             "    @Override public void iniciar(long objeto) {\n"
             "        FiltroColision filtro = FiltroColision.entreEtiquetas(\"Jugador\", \"Item\");\n"
             "        subInicio = Eventos.alColisionInicio(filtro, this::procesarColision);\n"
             "        subPersistencia = Eventos.alColisionPersistencia(filtro, e -> persistencias++);\n"
             "        subFin = Eventos.alColisionFin(filtro, e -> fines++);\n"
             "        if (Eventos.esEventoDelMotor(Eventos.COLISION_INICIO) &&\n"
             "            !Eventos.publicar(Eventos.COLISION_INICIO, \"falso\")) {\n"
             "            rechazoMotor = 1;\n"
             "        }\n"
             "        if (Eventos.objetoValido(objeto) && !Eventos.objetoValido(0L)) {\n"
             "            objetoValidoOk = 1;\n"
             "        }\n"
             "    }\n"
             "    private void procesarColision(EventoColision ev) {\n"
             "        inicios++;\n"
             "        if (ev.esSensor) sensorDetectado = 1;\n"
             "        long idItem = ev.objetoConEtiqueta(\"Item\");\n"
             "        long idJugador = ev.objetoConEtiqueta(\"Jugador\");\n"
             "        ultimoItem = Nativo.nombre(idItem);\n"
             "        Eventos.publicar(\"ItemRecogido\", \"{\\\"item\\\":\\\"\" + ultimoItem + \"\\\"}\", idJugador);\n"
             "    }\n"
             "    @Override public void actualizar(long o, double dt) {}\n"
             "    @Override public void detener(long o) {\n"
             "        Eventos.desuscribir(subInicio);\n"
             "        Eventos.desuscribir(subPersistencia);\n"
             "        Eventos.desuscribir(subFin);\n"
             "    }\n"
             "}\n";
    }

    const std::string rutaHud = (dir / "HudManager.java").string();
    {
        std::ofstream f(rutaHud);
        f << "public class HudManager implements Comportamiento {\n"
             "    public int recibidos = 0;\n"
             "    public String ultimoDato = \"\";\n"
             "    public int esPersonalizado = 0;\n"
             "    public int emisorValido = 0;\n"
             "    @Override public void iniciar(long objeto) {\n"
             "        Eventos.suscribirUnico(\"ItemRecogido\", \"hud_item\", this::alRecoger);\n"
             "        Eventos.suscribirUnico(\"ItemRecogido\", \"hud_item\", this::alRecoger);\n"
             "    }\n"
             "    private void alRecoger(Evento ev) {\n"
             "        recibidos++;\n"
             "        ultimoDato = ev.datos;\n"
             "        if (ev.esPersonalizado() && !ev.esDelMotor()) esPersonalizado = 1;\n"
             "        if (Eventos.objetoValido(ev.emisor) && Nativo.tieneEtiqueta(ev.emisor, \"Jugador\")) emisorValido = 1;\n"
             "    }\n"
             "    @Override public void actualizar(long o, double dt) {}\n"
             "}\n";
    }

    const std::string rutaAudio = (dir / "AudioManager.java").string();
    {
        std::ofstream f(rutaAudio);
        f << "public class AudioManager implements Comportamiento {\n"
             "    public int sonidos = 0;\n"
             "    public int pasos = 0;\n"
             "    public float ultimoPaso = 0f;\n"
             "    @Override public void iniciar(long objeto) {\n"
             "        Eventos.suscribir(\"ItemRecogido\", ev -> sonidos++);\n"
             "        Eventos.alPasoFijo(s -> { pasos++; ultimoPaso = s; });\n"
             "    }\n"
             "    @Override public void actualizar(long o, double dt) {}\n"
             "}\n";
    }

    ComportamientoCargado inv, hud, audio;
    std::string err;
    CHECK(ScriptRuntime::compilarYCargar(rutaInv, "InventoryManager", inv, err),
          "InventoryManager Java compila y carga");
    if (!inv.valido()) std::cout << "  Error inv: " << err << std::endl;
    CHECK(ScriptRuntime::compilarYCargar(rutaHud, "HudManager", hud, err),
          "HudManager Java compila y carga");
    if (!hud.valido()) std::cout << "  Error hud: " << err << std::endl;
    CHECK(ScriptRuntime::compilarYCargar(rutaAudio, "AudioManager", audio, err),
          "AudioManager Java compila y carga");
    if (!audio.valido()) std::cout << "  Error audio: " << err << std::endl;

    if (inv.valido() && hud.valido() && audio.valido()) {
        // Todos los scripts corren sobre `gestor` (ninguno esta en Jugador ni en Item).
        ScriptRuntime::llamarInicio(inv, gestor);
        ScriptRuntime::llamarInicio(hud, gestor);
        ScriptRuntime::llamarInicio(audio, gestor);

        CHECK(EventosScript::global().oyentesDeEvento("ItemRecogido") == 2,
              "HudManager (deduplicado) + AudioManager dejan exactamente 2 oyentes de ItemRecogido");

        // Cada subpaso fijo avisa a los scripts (evento PasoFijo).
        fisica.fijarAvisoPasoFijo(
            [](float s) { EventosScript::global().emitirPasoFijo(s); });

        // Paso 1 de fisica: Jugador e Item se solapan -> ColisionInicio.
        fisica.stepSimulation(1.0f / 60.0f);
        despacharContactosFisicaAEventos(fisica, escena);

        // Paso 2 de fisica: siguen en contacto -> ColisionPersistencia.
        fisica.stepSimulation(1.0f / 60.0f);
        despacharContactosFisicaAEventos(fisica, escena);

        // Paso 3: separamos al Jugador -> ColisionFin.
        jugador->getComponent<Transform>()->setTranslatef(20.0f, 5.0f, 0.0f);
        rbJPtr->syncGameObjectToPhysics(true);
        fisica.stepSimulation(1.0f / 60.0f);
        despacharContactosFisicaAEventos(fisica, escena);

        auto valsInv = ScriptRuntime::extraer(inv);
        auto valsHud = ScriptRuntime::extraer(hud);
        auto valsAud = ScriptRuntime::extraer(audio);

        CHECK(buscarCampo(valsInv, "inicios") &&
                  buscarCampo(valsInv, "inicios")->como<int>() == 1,
              "InventoryManager (ajeno a Jugador e Item) recibe ColisionInicio");
        CHECK(buscarCampo(valsInv, "persistencias") &&
                  buscarCampo(valsInv, "persistencias")->como<int>() >= 1,
              "InventoryManager recibe ColisionPersistencia");
        CHECK(buscarCampo(valsInv, "fines") &&
                  buscarCampo(valsInv, "fines")->como<int>() == 1,
              "InventoryManager recibe ColisionFin al separarse los objetos");
        CHECK(buscarCampo(valsInv, "sensorDetectado") &&
                  buscarCampo(valsInv, "sensorDetectado")->como<int>() == 1,
              "EventoColision informa correctamente el flag esSensor");
        CHECK(buscarCampo(valsInv, "ultimoItem") &&
                  buscarCampo(valsInv, "ultimoItem")->como<std::string>() == "MonedaDorada",
              "EventoColision resuelve el objeto Item y su nombre");
        CHECK(buscarCampo(valsInv, "rechazoMotor") &&
                  buscarCampo(valsInv, "rechazoMotor")->como<int>() == 1,
              "Java impide falsificar eventos reservados del motor");
        CHECK(buscarCampo(valsInv, "objetoValidoOk") &&
                  buscarCampo(valsInv, "objetoValidoOk")->como<int>() == 1,
              "Eventos.objetoValido distingue handles vivos y nulos");

        CHECK(buscarCampo(valsHud, "recibidos") &&
                  buscarCampo(valsHud, "recibidos")->como<int>() == 1,
              "HudManager recibe ItemRecogido una sola vez (sin duplicados)");
        CHECK(buscarCampo(valsHud, "ultimoDato") &&
                  buscarCampo(valsHud, "ultimoDato")->como<std::string>() ==
                      "{\"item\":\"MonedaDorada\"}",
              "HudManager recibe el payload JSON exacto");
        CHECK(buscarCampo(valsHud, "esPersonalizado") &&
                  buscarCampo(valsHud, "esPersonalizado")->como<int>() == 1,
              "HudManager verifica que ItemRecogido tiene origen Personalizado");
        CHECK(buscarCampo(valsHud, "emisorValido") &&
                  buscarCampo(valsHud, "emisorValido")->como<int>() == 1,
              "HudManager recibe y valida el emisor (Jugador)");
        CHECK(buscarCampo(valsAud, "sonidos") &&
                  buscarCampo(valsAud, "sonidos")->como<int>() == 1,
              "AudioManager tambien recibe ItemRecogido en paralelo");
        CHECK(buscarCampo(valsAud, "pasos") &&
                  buscarCampo(valsAud, "pasos")->como<int>() >= 2,
              "Eventos.alPasoFijo corre en los subpasos de la fisica");
        CHECK(buscarCampo(valsAud, "ultimoPaso") &&
                  std::fabs(buscarCampo(valsAud, "ultimoPaso")->como<float>() - 1.0f / 60.0f) < 1e-4f,
              "alPasoFijo recibe la duracion del subpaso (1/hz)");
        CHECK(!EventosScript::global().publicarPersonalizado("PasoFijo", "1"),
              "PasoFijo es un evento reservado del motor");

        // Al descargar los scripts se liberan automaticamente sus suscripciones.
        ScriptRuntime::descargar(inv, gestor);
        ScriptRuntime::descargar(hud, gestor);
        ScriptRuntime::descargar(audio, gestor);
        CHECK(EventosScript::global().oyentes() == 0,
              "descargar los scripts limpia automaticamente todas las suscripciones");

        // Verificar que despues de destruir un objeto, objetoValido() es false.
        const auto* srv = MotorScript::tablaServicios();
        CHECK(srv->objetoValido(item), "item valido mientras esta en la escena");
        fisica.removeRigidBody(rbIPtr);
        escena.deleteObject(item);
        CHECK(!srv->objetoValido(item),
              "objetoValido devuelve false tras destruir el GameObject");
    }

    fisica.removeRigidBody(rbJPtr);
    MotorScript::inyectarServiciosScript(nullptr, nullptr, nullptr, nullptr);
    EventosScript::global().quitarDe(nullptr);
}

void probarColisionesSinRigidBodyEnJava() {
    Hilos::fijarHiloPrincipal();
    EventosScript::global().quitarDe(nullptr);

    SceneRegistry escena;
    GameObject* raiz = escena.createObject(
        GameObjectFactory::createSimpleObject(nullptr), nullptr);

    // Dos entidades con Collider y SIN RigidBody, mas una tercera entidad
    // gestora que escucha ColisionInicio/Persistencia/Fin desde Java.
    auto objAPtr = GameObjectFactory::createSimpleObject(raiz);
    std::snprintf(objAPtr->inputName, sizeof(objAPtr->inputName), "EntidadA");
    objAPtr->setTag("player");
    objAPtr->getComponent<Transform>()->setTranslatef(0.0f, 0.0f, 0.0f);
    objAPtr->addComponent(std::make_unique<EsfereCollider>(
        1.0f, objAPtr->getComponent<Transform>(), objAPtr.get()));
    GameObject* objA = escena.createObject(std::move(objAPtr), raiz);

    auto objBPtr = GameObjectFactory::createSimpleObject(raiz);
    std::snprintf(objBPtr->inputName, sizeof(objBPtr->inputName), "EntidadB");
    objBPtr->setTag("items");
    objBPtr->getComponent<Transform>()->setTranslatef(1.0f, 0.0f, 0.0f);
    objBPtr->addComponent(std::make_unique<EsfereCollider>(
        1.0f, objBPtr->getComponent<Transform>(), objBPtr.get()));
    GameObject* objB = escena.createObject(std::move(objBPtr), raiz);

    auto gestorPtr = GameObjectFactory::createSimpleObject(raiz);
    std::snprintf(gestorPtr->inputName, sizeof(gestorPtr->inputName), "Gestor");
    GameObject* gestor = escena.createObject(std::move(gestorPtr), raiz);

    MotorScript::inyectarServiciosScript(nullptr, &escena, nullptr, nullptr);

    TempPruebas::CarpetaPrueba carpeta("funshi_colision_sin_rb_java");
    const std::string rutaScript = (carpeta.ruta() / "GestorSinRb.java").string();
    {
        std::ofstream f(rutaScript);
        f << "public class GestorSinRb implements Comportamiento {\n"
             "    public int inicios = 0;\n"
             "    public int persistencias = 0;\n"
             "    public int fines = 0;\n"
             "    @Override public void iniciar(long objeto) {\n"
             "        FiltroColision f = FiltroColision.entreEtiquetas(\"player\", \"items\");\n"
             "        Eventos.alColisionInicio(f, ev -> inicios++);\n"
             "        Eventos.alColisionPersistencia(f, ev -> persistencias++);\n"
             "        Eventos.alColisionFin(f, ev -> fines++);\n"
             "    }\n"
             "    @Override public void actualizar(long o, double dt) {}\n"
             "}\n";
    }

    ComportamientoCargado comp;
    std::string err;
    CHECK(ScriptRuntime::compilarYCargar(rutaScript, "GestorSinRb", comp, err),
          "GestorSinRb compila y carga");
    if (comp.valido()) {
        ScriptRuntime::llamarInicio(comp, gestor);
        DetectorColisionesSinCuerpo detector;

        escena.refreshGameObjectView();
        despacharContactosAEventos(detector.detectar(escena.getGameObjects()), escena);
        despacharContactosAEventos(detector.detectar(escena.getGameObjects()), escena);

        objA->getComponent<Transform>()->setTranslatef(15.0f, 0.0f, 0.0f);
        despacharContactosAEventos(detector.detectar(escena.getGameObjects()), escena);

        auto vals = ScriptRuntime::extraer(comp);
        CHECK(buscarCampo(vals, "inicios") &&
                  buscarCampo(vals, "inicios")->como<int>() == 1,
              "colliders sin RigidBody disparan ColisionInicio");
        CHECK(buscarCampo(vals, "persistencias") &&
                  buscarCampo(vals, "persistencias")->como<int>() == 1,
              "colliders sin RigidBody disparan ColisionPersistencia");
        CHECK(buscarCampo(vals, "fines") &&
                  buscarCampo(vals, "fines")->como<int>() == 1,
              "colliders sin RigidBody disparan ColisionFin al separarse");

        // Volver a juntar y destruir objB: no debe producir lecturas invalidas.
        objA->getComponent<Transform>()->setTranslatef(1.0f, 0.0f, 0.0f);
        despacharContactosAEventos(detector.detectar(escena.getGameObjects()), escena);
        escena.deleteObject(objB);
        escena.refreshGameObjectView();
        despacharContactosAEventos(detector.detectar(escena.getGameObjects()), escena);

        ScriptRuntime::descargar(comp, gestor);
        CHECK(EventosScript::global().oyentes() == 0,
              "descargar GestorSinRb libera sus suscripciones");
    }

    MotorScript::inyectarServiciosScript(nullptr, nullptr, nullptr, nullptr);
    EventosScript::global().quitarDe(nullptr);
}

}  // namespace

int main() {
    probarBusNativoEventosScript();

    const std::string javac = BackendJava::javacRuta();
    if (!SondeoToolchain::sondear(javac, "-version")) {
        std::cout << "eventos-colision-java-tests: SKIP Java (no hay javac)."
                  << std::endl;
        return fallos == 0 ? 77 : 1;
    }

    probarIntegracionFisicaYJava();
    probarColisionesSinRigidBodyEnJava();

    std::cout << "EventosColisionJava: " << total << " verificaciones, "
              << fallos << " fallos" << std::endl;
    return fallos == 0 ? 0 : 1;
}
