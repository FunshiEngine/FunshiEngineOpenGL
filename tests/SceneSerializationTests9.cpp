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
#include "SceneSerializationTestsDetalle.h"
#include "../FunshiEngineGL/src/GUI/ObjetosGUI/SettingsComponent.h"
#include "../FunshiEngineGL/src/GUI/WindowNames.h"
#include "../FunshiEngineGL/src/Localizacion/Localizacion.h"
#include <imgui_internal.h>
#include <fstream>
#include "../FunshiEngineGL/src/GUI/DockSpaceGUI/DockSpaceInterface.h"
#include "../FunshiEngineGL/src/GUI/EditorTexto/EditorTextoInterface.h"
#include "../FunshiEngineGL/src/Input/InputScripts.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Efectos/EmisorParticulas.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Interfaz/CanvasUI.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Juego2D/Animador2D.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Render/Material.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Render/SpriteRenderer.h"
#include "../FunshiEngineGL/src/Particulas/SistemaParticulas.h"

// Fisica: el paso es fijo (1/60) con subpasos, asi un frame largo avanza su
// tiempo completo; quitar un cuerpo no reinicia los contactos de los demas; y
// cada btRigidBody conoce su RigidBody (busqueda O(1) en los contactos).
void fisicaPasoFijoYContactosAlQuitar() {
    // 1. Caida libre de 0.1 s en un solo frame: v = g * t con g = -9.81.
    {
        GameObject cae;
        Transform* t = cae.getComponent<Transform>();
        t->setTranslatef(0.0f, 100.0f, 0.0f);
        auto col = std::make_unique<EsfereCollider>(0.5f, t, &cae);
        Collider* colPtr = col.get();
        cae.addComponent(std::move(col));
        auto cuerpo = std::make_unique<RigidBody>(colPtr, 1.0f);
        RigidBody* cuerpoPtr = cuerpo.get();
        cae.addComponent(std::move(cuerpo));
        CHECK(cuerpoPtr->getRigidBody()->getUserPointer() == cuerpoPtr,
              "el btRigidBody apunta a su RigidBody");

        BulletPhysicsAdapter fisica;
        fisica.addRigidBody(cuerpoPtr);
        fisica.stepSimulation(0.1f);
        const float vy = cuerpoPtr->getRigidBody()->getLinearVelocity().y();
        CHECK(std::abs(vy - (-9.81f * 0.1f)) < 0.05f,
              "un frame de 0.1 s simula 0.1 s completos (antes solo 1/60)");
        fisica.removeRigidBody(cuerpoPtr);
    }

    // 2. Un contacto que sigue no vuelve a ser "Inicio" porque salga del mundo
    //    otro cuerpo que no participa en el.
    {
        GameObject sensor, movil, lejano;
        Transform* tS = sensor.getComponent<Transform>();
        Transform* tM = movil.getComponent<Transform>();
        Transform* tL = lejano.getComponent<Transform>();
        tS->setTranslatef(0.0f, 10.0f, 0.0f);
        tM->setTranslatef(0.1f, 10.0f, 0.0f);
        tL->setTranslatef(50.0f, 10.0f, 0.0f);
        auto colS = std::make_unique<EsfereCollider>(1.0f, tS, &sensor);
        auto colM = std::make_unique<EsfereCollider>(1.0f, tM, &movil);
        auto colL = std::make_unique<EsfereCollider>(1.0f, tL, &lejano);
        Collider* pS = colS.get();
        Collider* pM = colM.get();
        Collider* pL = colL.get();
        sensor.addComponent(std::move(colS));
        movil.addComponent(std::move(colM));
        lejano.addComponent(std::move(colL));
        auto bS = std::make_unique<RigidBody>(pS, 0.0f);
        auto bM = std::make_unique<RigidBody>(pM, 1.0f);
        auto bL = std::make_unique<RigidBody>(pL, 0.0f);
        RigidBody* rS = bS.get();
        RigidBody* rM = bM.get();
        RigidBody* rL = bL.get();
        rS->fijarSensor(true);
        rM->fijarUsoGravedad(false);
        sensor.addComponent(std::move(bS));
        movil.addComponent(std::move(bM));
        lejano.addComponent(std::move(bL));

        BulletPhysicsAdapter fisica;
        fisica.addRigidBody(rS);
        fisica.addRigidBody(rM);
        fisica.addRigidBody(rL);
        auto tipoDelPar = [&](const std::vector<EventoContacto>& eventos, int& tipo) {
            tipo = -1;
            for (const EventoContacto& e : eventos)
                if ((e.colliderA == pS && e.colliderB == pM) || (e.colliderA == pM && e.colliderB == pS))
                    tipo = static_cast<int>(e.tipo);
        };
        int tipo = -1;
        for (int i = 0; i < 3; ++i) {
            fisica.stepSimulation(1.0f / 60.0f);
            tipoDelPar(fisica.tomarEventosContacto(), tipo);
        }
        CHECK(tipo == static_cast<int>(TipoContacto::Persistencia),
              "el sensor y el movil siguen en contacto");
        fisica.removeRigidBody(rL);
        CHECK(pM->cantidadContactos() > 0, "quitar otro cuerpo no borra los contactos del movil");
        fisica.stepSimulation(1.0f / 60.0f);
        tipoDelPar(fisica.tomarEventosContacto(), tipo);
        CHECK(tipo == static_cast<int>(TipoContacto::Persistencia),
              "el contacto sigue siendo persistente tras quitar un cuerpo ajeno");
        fisica.removeRigidBody(rS);
        CHECK(pM->cantidadContactos() == 0, "al quitar el sensor el movil lo olvida");
        fisica.removeRigidBody(rM);
    }
}

// --- Dos componentes del mismo tipo: cada panel edita el suyo ----------------
// El inspector decidia si un panel seguia vigente mirando solo el NOMBRE del
// tipo. Con dos Color en el objeto, borrar uno dejaba vivo su panel (seguia
// habiendo "un Color") y ese panel quedaba apuntando al componente liberado.
// Ahora el panel guarda su componente y la purga compara direcciones contra la
// lista viva del objeto.
void dosComponentesIgualesTienenPanelPropio() {
    SceneRegistry registry;
    EventBus events;
    AssetManager assets;
    EditorController editor(&registry, nullptr, &events, &assets);
    GameObject* raiz = registry.getRoot();

    GameObject* a =
        editor.createGameObject(GameObjectFactory::createSimpleObject(raiz), raiz);
    CHECK(a != nullptr, "el objeto con dos Color entra en la escena");
    if (!a) return;

    SettingsObjectInterface inspector(a, true);
    inspector.setEditor(&editor);
    inspector.setEventBus(&events);

    auto primero = std::make_unique<InterfaceComponent>();
    auto segundo = std::make_unique<InterfaceComponent>();
    InterfaceComponent* c1 = primero.get();
    InterfaceComponent* c2 = segundo.get();
    CHECK(editor.addComponent(a, std::move(primero)), "se agrega el primer InterfaceComponent");
    CHECK(editor.addComponent(a, std::move(segundo)), "se agrega el segundo InterfaceComponent");

    SettingsComponent* p1 = inspector.settingsEnIndice(1);
    SettingsComponent* p2 = inspector.settingsEnIndice(2);
    CHECK(p1 && p1->componenteDelPanel() == c1,
          "el primer panel de InterfaceComponent edita el primero");
    CHECK(p2 && p2->componenteDelPanel() == c2,
          "el segundo panel de InterfaceComponent edita el segundo (no el primero)");
    CHECK(p2 && p2->getComponent() == c2,
          "getComponent() del segundo panel devuelve su propio InterfaceComponent");

    // Borrar el PRIMER InterfaceComponent: su panel se va y el del segundo sobrevive.
    CHECK(editor.removeComponent(a, c1), "se borra el primer InterfaceComponent");
    CHECK(inspector.settingsEnIndice(1) == p2,
          "el panel del segundo InterfaceComponent sobrevive y ocupa el lugar del borrado");
    CHECK(inspector.settingsEnIndice(2) == nullptr,
          "el panel del InterfaceComponent borrado no queda en la lista");
    CHECK(inspector.settingsEnIndice(1) &&
              inspector.settingsEnIndice(1)->componenteDelPanel() == c2,
          "ningun panel queda apuntando al InterfaceComponent liberado");
}

// --- Cambiar de idioma no crea otra ventana ---------------------------------
// El titulo de cada ventana se traduce ("Inspector###Settings"), pero ImGui
// arma el ID solo con la parte desde "###": la misma ventana sigue viva con
// otro titulo, y el dock la encuentra por su ID sin importar el idioma.
void elTituloTraducidoNoCambiaLaVentana() {
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
    io.DisplaySize = ImVec2(1280.0f, 720.0f);
    io.DeltaTime = 1.0f / 60.0f;
    io.IniFilename = nullptr;

    auto dibujar = []() {
        ImGui::NewFrame();
        ImGui::Begin(WindowNames::titulo(WindowNames::Settings).c_str());
        ImGui::End();
        ImGui::EndFrame();
    };

    Localizacion::fijarIdiomaActual("es");
    dibujar();
    ImGuiWindow* enEspanol =
        ImGui::FindWindowByName(WindowNames::idImGui(WindowNames::Settings).c_str());
    CHECK(enEspanol != nullptr, "el dock encuentra la ventana por su ID (###Settings)");
    const int ventanasAntes = ImGui::GetCurrentContext()->Windows.Size;

    Localizacion::fijarIdiomaActual("en");
    dibujar();
    ImGuiWindow* enIngles =
        ImGui::FindWindowByName(WindowNames::idImGui(WindowNames::Settings).c_str());
    CHECK(enIngles == enEspanol, "cambiar de idioma no crea otra ventana");
    CHECK(ImGui::GetCurrentContext()->Windows.Size == ventanasAntes,
          "no aparece una ventana nueva con el titulo traducido");
    CHECK(WindowNames::parteId(enIngles ? enIngles->Name : "") == WindowNames::Settings,
          "la clave del dock es el nombre interno, no el titulo");
    CHECK(WindowNames::titulo(WindowNames::EditorDockSpace) == WindowNames::EditorDockSpace,
          "una ventana sin titulo traducible conserva su nombre");

    Localizacion::fijarIdiomaActual("es");
    ImGui::DestroyContext();
}

// --- Borrar un objeto borra su subarbol ---------------------------------------
// El arbol de la escena, al borrar un nodo con hijos, sube el primer hijo a su
// lugar: SceneRegistry::deleteObject solo quitaba el nodo, asi que los hijos
// seguian registrados y se guardaban colgando de la raiz. Ademas el inspector
// mostrando un hijo quedaba apuntando a memoria liberada.
void borrarUnPadreBorraSusHijos() {
    SceneRegistry registry;
    EventBus events;
    AssetManager assets;
    EditorController editor(&registry, nullptr, &events, &assets);
    GameObject* raiz = registry.getRoot();

    GameObject* padre =
        editor.createGameObject(GameObjectFactory::createSimpleObject(raiz), raiz);
    GameObject* hijo =
        editor.createGameObject(GameObjectFactory::createSimpleObject(padre), padre);
    GameObject* nieto =
        editor.createGameObject(GameObjectFactory::createSimpleObject(hijo), hijo);
    GameObject* hermano =
        editor.createGameObject(GameObjectFactory::createSimpleObject(raiz), raiz);
    CHECK(padre && hijo && nieto && hermano, "la jerarquia padre > hijo > nieto existe");
    if (!padre || !hijo || !nieto || !hermano) return;

    SettingsObjectInterface inspector(nieto, true);
    inspector.setEditor(&editor);
    inspector.setEventBus(&events);

    CHECK(editor.deleteGameObject(padre), "el padre se borra");
    CHECK(!registry.contains(hijo) && !registry.contains(nieto),
          "los hijos y nietos del borrado no quedan en el registro");
    CHECK(registry.contains(hermano), "lo que no estaba debajo del borrado sigue en la escena");
    registry.refreshGameObjectView();
    int enVista = 0;
    for (auto* p = registry.getGameObjects()->isEmpty() ? nullptr : registry.getGameObjects()->first();
         p; p = (p != registry.getGameObjects()->last()) ? registry.getGameObjects()->next(p) : nullptr)
        ++enVista;
    CHECK(enVista == 1, "la escena queda solo con el hermano (nada para guardar en la raiz)");
    CHECK(inspector.getObjectInInspector() == nullptr,
          "el inspector que mostraba un nieto del borrado se desvincula");

    // El borrado directo del registro (lo usa la CLI) tambien borra el subarbol.
    GameObject* otro =
        editor.createGameObject(GameObjectFactory::createSimpleObject(raiz), raiz);
    GameObject* otroHijo =
        editor.createGameObject(GameObjectFactory::createSimpleObject(otro), otro);
    CHECK(otro && otroHijo && registry.deleteObject(otro), "SceneRegistry::deleteObject borra");
    CHECK(!registry.contains(otroHijo), "SceneRegistry::deleteObject no deja al hijo registrado");
}

void deleteObjectBorraDescendientes() {
    SceneRegistry registro;
    GameObject* raiz = registro.getRoot();
    GameObject* padre = registro.createObject(std::make_unique<SimpleObject>(), raiz);
    GameObject* hijo = registro.createObject(std::make_unique<SimpleObject>(), padre);
    GameObject* nieto = registro.createObject(std::make_unique<SimpleObject>(), hijo);
    const int idPadre = padre->getId();
    const int idHijo = hijo->getId();
    const int idNieto = nieto->getId();

    CHECK(registro.deleteObject(padre),
          "SceneRegistry::deleteObject borra un nodo con descendientes");
    CHECK(registro.getObjectByID(idPadre) == nullptr &&
              registro.getObjectByID(idHijo) == nullptr &&
              registro.getObjectByID(idNieto) == nullptr,
          "deleteObject elimina padre, hijo y nieto del registro");
    CHECK(registro.getGameObjects()->isEmpty(),
          "la vista lineal de objetos queda vacia tras borrar el subarbol");
    CHECK(registro.getRoot() == raiz,
          "la raiz permanece intacta tras borrar el subarbol");
}

void estadoActivoHeredadoYUpdate() {
    class ContadorUpdate : public Component {
    public:
        int llamadas = 0;
        void onUpdate(GameObject&, float) override { ++llamadas; }
        void serializeComponent(std::ostream*) override {}
        void deserializeComponent(std::istream*) override {}
    };

    SceneRegistry registro;
    GameObject* raiz = registro.getRoot();
    GameObject* padre = registro.createObject(std::make_unique<SimpleObject>(), raiz);
    GameObject* hijo = registro.createObject(std::make_unique<SimpleObject>(), padre);

    auto contador = std::make_unique<ContadorUpdate>();
    ContadorUpdate* ptrContador = contador.get();
    hijo->addComponent(std::move(contador));

    CHECK(padre->estaActivoEnJerarquia() && hijo->estaActivoEnJerarquia(),
          "los objetos nuevos arrancan activos en la jerarquia");

    hijo->update(1.0f / 60.0f);
    CHECK(ptrContador->llamadas == 1,
          "un objeto activo ejecuta onUpdate en sus componentes");

    hijo->setState(false);
    CHECK(!hijo->estaActivoEnJerarquia(),
          "un objeto con state=false queda inactivo");
    hijo->update(1.0f / 60.0f);
    CHECK(ptrContador->llamadas == 1,
          "un objeto inactivo omite update");

    hijo->setState(true);
    padre->setState(false);
    CHECK(hijo->getState() && !hijo->estaActivoEnJerarquia(),
          "desactivar al padre desactiva al hijo sin alterar su flag propio");
    hijo->update(1.0f / 60.0f);
    CHECK(ptrContador->llamadas == 1,
          "un hijo de padre inactivo omite update");

    padre->setState(true);
    CHECK(hijo->estaActivoEnJerarquia(),
          "reactivar al padre devuelve el estado activo al hijo");
    hijo->update(1.0f / 60.0f);
    CHECK(ptrContador->llamadas == 2,
          "tras reactivar al padre, el hijo vuelve a ejecutar update");

    auto col = std::make_unique<EsfereCollider>(
        0.5f, hijo->getComponent<Transform>(), hijo);
    Collider* colPtr = col.get();
    hijo->addComponent(std::move(col));
    auto rb = std::make_unique<RigidBody>(colPtr, 1.0f);
    RigidBody* rbPtr = rb.get();
    hijo->addComponent(std::move(rb));
    CHECK(rbPtr->estaActivo() && rbPtr->estaSimulacionActiva(),
          "RigidBody arranca con simulacion activa");
    rbPtr->setDuenoActivo(false);
    CHECK(rbPtr->estaActivo() && !rbPtr->estaSimulacionActiva(),
          "desactivar al dueno suspende el RigidBody sin cambiar su flag propio");
    rbPtr->setDuenoActivo(true);
    CHECK(rbPtr->estaSimulacionActiva(),
          "reactivar al dueno restaura la simulacion del RigidBody");
}

void apiScriptsV14() {
    CHECK(MotorScript::versionRuntimeScript >= 17,
          "versionRuntimeScript se incremento al menos a 17");

    SceneRegistry registro;
    GameObject* raiz = registro.getRoot();
    GameObject* obj = registro.createObject(std::make_unique<SimpleObject>(), raiz);
    std::snprintf(obj->inputName, sizeof(obj->inputName), "Heroe");
    obj->getComponent<Transform>()->setTranslatef(3.0f, 4.0f, 5.0f);

    auto emisor = std::make_unique<EmisorParticulas>();
    EmisorParticulas* emisorPtr = emisor.get();
    obj->addComponent(std::move(emisor));

    auto sprite = std::make_unique<SpriteRenderer>();
    SpriteRenderer* spritePtr = sprite.get();
    obj->addComponent(std::move(sprite));

    auto anim = std::make_unique<Animador2D>();
    Animador2D* animPtr = anim.get();
    animPtr->setColumnas(4);
    animPtr->setFilas(2);
    obj->addComponent(std::move(anim));

    auto mat = std::make_unique<Material>();
    Material* matPtr = mat.get();
    obj->addComponent(std::move(mat));

    obj->addComponent(std::make_unique<Canvas>());
    GameObject* barraObj =
        registro.createObject(std::make_unique<SimpleObject>(), obj);
    std::snprintf(barraObj->inputName, sizeof(barraObj->inputName), "vida");
    auto rect = std::make_unique<RectTransformUI>();
    RectTransformUI* rectPtr = rect.get();
    rectPtr->datos().tamano[0] = 100.0f;
    rectPtr->datos().tamano[1] = 12.0f;
    barraObj->addComponent(std::move(rect));
    auto panel = std::make_unique<PanelUI>();
    PanelUI* panelPtr = panel.get();
    barraObj->addComponent(std::move(panel));

    GameObject* camaraObj =
        registro.createObject(std::make_unique<SimpleObject>(), raiz);
    camaraObj->addComponent(std::make_unique<CameraComponent>());
    GameObject* camaraActivada = nullptr;
    auto activarCamara = [](void* ctx, GameObject* cam) -> bool {
        if (!cam || !cam->getComponent<CameraComponent>()) return false;
        *static_cast<GameObject**>(ctx) = cam;
        return true;
    };

    InputScripts input;
    SistemaParticulas particulas;
    MotorScript::inyectarServiciosScript(nullptr, &registro, &input, nullptr,
                                         nullptr, nullptr, &particulas,
                                         activarCamara, &camaraActivada);

    const auto* api = MotorScript::tablaApi();
    const auto* srv = MotorScript::tablaServicios();
    CHECK(api->version >= 6 && srv->version >= 11,
          "tablas API (v6) y Servicios (v11) actualizadas para runtime v14");

    // 1. EmisorParticulas
    CHECK(api->emisorActivo(obj), "emisor arranca activo");
    CHECK(api->emisorEstablecerActivo(obj, false) && !api->emisorActivo(obj),
          "emisorEstablecerActivo apaga la emision continua");
    CHECK(api->emisorFijarTasa(obj, 42) &&
              emisorPtr->parametros().cantidadPorSegundo == 42,
          "emisorFijarTasa actualiza cantidadPorSegundo");
    CHECK(api->emisorEmitirRafaga(obj, 12) &&
              particulas.particulas().size() == 12,
          "emisorEmitirRafaga suelta 12 particulas inmediatas aun con emisor apagado");

    // 2. Animador2D y SpriteRenderer
    CHECK(api->animador2DFijarRango(obj, 2, 5, 15.0f, false) &&
              animPtr->getPrimerFrame() == 2 &&
              animPtr->getUltimoFrame() == 5 &&
              animPtr->getFps() == 15.0f && !animPtr->getBucle(),
          "animador2DFijarRango actualiza rango, fps y bucle");
    CHECK(api->animador2DReproducir(obj, false) &&
              !animPtr->getReproduciendo(),
          "animador2DReproducir pausa el animador");
    CHECK(api->animador2DReiniciar(obj) && animPtr->getFrameActual() == 2,
          "animador2DReiniciar vuelve al primerFrame del rango");
    CHECK(api->spriteFijarTinte(obj, 1.0f, 0.25f, 0.5f, 0.75f) &&
              spritePtr->getTint()[1] == 0.25f &&
              spritePtr->getTint()[3] == 0.75f,
          "spriteFijarTinte actualiza el RGBA del sprite");
    CHECK(api->spriteFijarFlipX(obj, true) && spritePtr->getFlipX(),
          "spriteFijarFlipX espeja el sprite horizontalmente");

    // 3. Estado activo y Material
    CHECK(api->estaActivo(obj), "objeto arranca activo via API");
    api->fijarActivo(obj, false);
    CHECK(!api->estaActivo(obj) && !obj->getState(),
          "fijarActivo(false) desactiva el GameObject");
    api->fijarActivo(obj, true);
    CHECK(api->estaActivo(obj), "fijarActivo(true) reactiva el GameObject");
    CHECK(api->materialFijarDifuso(obj, 0.9f, 0.1f, 0.2f) &&
              matPtr->getDiffuse()[0] == 0.9f,
          "materialFijarDifuso actualiza color difuso");
    CHECK(api->materialFijarEmision(obj, 0.4f, 0.5f, 0.6f) &&
              matPtr->getEmission()[2] == 0.6f,
          "materialFijarEmision actualiza color de emision");

    // 4. Botones de mouse y bloqueo de cursor
    input.onMouseButton(0, 1);
    CHECK(srv->botonMouseSostiene(0) && srv->botonMousePresionado(0) &&
              !srv->botonMouseSoltado(0),
          "boton izquierdo presionado reporta sostiene y edge presionado");
    input.avanzarFrame();
    CHECK(srv->botonMouseSostiene(0) && !srv->botonMousePresionado(0),
          "avanzarFrame limpia el edge presionado manteniendo sostiene");
    input.onMouseButton(0, 0);
    CHECK(!srv->botonMouseSostiene(0) && srv->botonMouseSoltado(0),
          "soltar el boton dispara edge soltado");
    srv->fijarCursorBloqueado(true);
    CHECK(srv->cursorBloqueado(), "fijarCursorBloqueado(true) se refleja");
    srv->fijarCursorBloqueado(false);
    CHECK(!srv->cursorBloqueado(), "fijarCursorBloqueado(false) libera cursor");

    // 5. Canvas dinamico
    void* hud = srv->interfazNativaDeObjeto("Heroe");
    CHECK(hud == obj, "interfazNativaDeObjeto encuentra el Canvas");
    CHECK(srv->interfazNativaEstablecerTamanoWidget(hud, "vida", 65.0f, 14.0f) &&
              rectPtr->datos().tamano[0] == 65.0f &&
              rectPtr->datos().tamano[1] == 14.0f,
          "interfazNativaEstablecerTamanoWidget cambia tamano de barra");
    CHECK(srv->interfazNativaEstablecerColorWidget(hud, "vida", 1.0f, 0.0f,
                                                   0.0f, 0.8f) &&
              panelPtr->datos().color[0] == 1.0f &&
              panelPtr->datos().color[3] == 0.8f,
          "interfazNativaEstablecerColorWidget cambia color RGBA");
    CHECK(srv->interfazNativaEstablecerPosicionWidget(hud, "vida", 25.0f,
                                                      30.0f) &&
              rectPtr->datos().posicion[0] == 25.0f &&
              rectPtr->datos().posicion[1] == 30.0f,
          "interfazNativaEstablecerPosicionWidget cambia posicion");

    // 6. Camara activa
    CHECK(!srv->fijarCamaraActiva(obj),
          "fijarCamaraActiva rechaza un objeto sin CameraComponent");
    CHECK(srv->fijarCamaraActiva(camaraObj) && camaraActivada == camaraObj,
          "fijarCamaraActiva cambia la camara activa a una camara valida");

    MotorScript::inyectarServiciosScript(nullptr, nullptr, nullptr);
}

void transformHijoEscalaCeroYFiltroSprite() {
    SceneRegistry registro;
    GameObject* raiz = registro.getRoot();
    GameObject* padre = registro.createObject(std::make_unique<SimpleObject>(), raiz);
    GameObject* hijo = registro.createObject(std::make_unique<SimpleObject>(), padre);
    padre->getComponent<Transform>()->setTranslatef(2.0f, -1.5f, 0.0f);
    hijo->getComponent<Transform>()->setTranslatef(1.0f, 0.5f, 0.2f);
    hijo->getComponent<Transform>()->setScalef(0.0f, 0.0f, 1.0f);

    Transform* global = hijo->getGlobalTransform();
    CHECK(global != nullptr, "getGlobalTransform devuelve un Transform con escala cero");
    CHECK(std::fabs(global->getTranslatef()[0] - 3.0f) < 1e-4f &&
              std::fabs(global->getTranslatef()[1] - (-1.0f)) < 1e-4f &&
              std::fabs(global->getTranslatef()[2] - 0.2f) < 1e-4f,
          "un hijo con escala cero conserva su traslacion global real");
    CHECK(global->getScalef()[0] == 0.0f && global->getScalef()[1] == 0.0f &&
              std::fabs(global->getScalef()[2] - 1.0f) < 1e-4f,
          "un hijo con escala cero refleja escala (0, 0, 1) sin quedar congelado en (1, 1, 1)");

    // Round-trip de filtroCercano en SpriteRenderer (formato FSp2).
    TempPruebas::CarpetaPrueba dir("funshi_sprite_filtro");
    const std::string archivo = (dir.ruta() / "sprite_v2.bin").string();
    {
        SpriteRenderer sp;
        sp.setRutaTextura("Texturas/pixel.png");
        sp.setTamano(0.5f, 0.5f);
        sp.setFiltroCercano(true);
        std::ofstream out(archivo, std::ios::binary);
        sp.saveComponent(&out);
    }
    {
        SpriteRenderer leido;
        std::ifstream in(archivo, std::ios::binary);
        leido.loadComponent(&in);
        CHECK(leido.getFiltroCercano(),
              "SpriteRenderer persiste filtroCercano=true en formato FSp2");
        CHECK(std::fabs(leido.getTamano()[0] - 0.5f) < 1e-4f,
              "SpriteRenderer conserva tamano junto a filtroCercano");
    }
}

void retornoEspacioEscenaPreservaPestanaActiva() {
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
    io.DisplaySize = ImVec2(1280.0f, 720.0f);
    io.DeltaTime = 1.0f / 60.0f;
    io.IniFilename = nullptr;
    unsigned char* pixels = nullptr;
    int texW = 0, texH = 0;
    io.Fonts->GetTexDataAsRGBA32(&pixels, &texW, &texH);

    DockSpaceInterface dockSpace(true);
    EditorTextoInterface editorTexto;
    CHECK((editorTexto.getFlagGui() & ImGuiWindowFlags_NoFocusOnAppearing) != 0,
          "EditorTextoInterface usa ImGuiWindowFlags_NoFocusOnAppearing");

    TempPruebas::CarpetaPrueba dir("funshi_retorno_tabs");
    const std::string archivo = (dir.ruta() / "script.cpp").string();
    {
        std::ofstream out(archivo);
        out << "int x = 1;\n";
    }
    editorTexto.abrir(archivo);
    CHECK(editorTexto.focoSolicitado(),
          "EditorTextoInterface::abrir solicita foco explicito");

    auto frameEscena = [&]() {
        ImGui::NewFrame();
        dockSpace.printGUI();
        ImGui::Begin(WindowNames::titulo(WindowNames::SceneView).c_str());
        ImGui::End();
        ImGuiWindow* winEscena = ImGui::FindWindowByName(
            WindowNames::idImGui(WindowNames::SceneView).c_str());
        if (winEscena && winEscena->DockNode) {
            ImGui::SetNextWindowDockID(winEscena->DockNode->ID,
                                       ImGuiCond_FirstUseEver);
        }
        editorTexto.printGUI();
        dockSpace.aplicarRestauracionTabsSiPendiente();
        ImGui::EndFrame();
    };

    frameEscena();
    frameEscena();
    ImGuiWindow* winEscena = ImGui::FindWindowByName(
        WindowNames::idImGui(WindowNames::SceneView).c_str());
    ImGuiWindow* winTexto = ImGui::FindWindowByName(
        WindowNames::idImGui(WindowNames::EditorTexto).c_str());
    CHECK(winEscena != nullptr && winTexto != nullptr &&
              winEscena->DockNode != nullptr &&
              winEscena->DockNode == winTexto->DockNode,
          "SceneView y EditorTexto comparten nodo dock");

    if (winEscena && winTexto && winEscena->DockNode) {
        ImGuiDockNode* nodo = winEscena->DockNode;
        nodo->SelectedTabId = winEscena->TabId;
        if (nodo->TabBar) {
            nodo->TabBar->SelectedTabId = winEscena->TabId;
            nodo->TabBar->NextSelectedTabId = winEscena->TabId;
        }
        ImGui::FocusWindow(winEscena);
        frameEscena();
        CHECK(nodo->SelectedTabId == winEscena->TabId,
              "SceneView queda activa antes de pasar a Animaciones");

        dockSpace.capturarEstadoTabs();
        for (int i = 0; i < 2; ++i) {
            ImGui::NewFrame();
            ImGui::Begin("AnimacionesFullscreen");
            ImGui::End();
            ImGui::EndFrame();
        }

        dockSpace.solicitarRestaurarEstadoTabs();
        CHECK(dockSpace.restauracionTabsPendiente(),
              "solicitarRestaurarEstadoTabs programa restauracion");
        frameEscena();
        frameEscena();
        frameEscena();
        CHECK(nodo->SelectedTabId == winEscena->TabId,
              "volver desde Animaciones conserva SceneView sin abrir EditorTexto");
        CHECK(!dockSpace.restauracionTabsPendiente(),
              "la restauracion concluye tras los frames programados");
    }

    ImGui::DestroyContext();
}

int main() {
    retornoEspacioEscenaPreservaPestanaActiva();
    transformHijoEscalaCeroYFiltroSprite();
    deleteObjectBorraDescendientes();
    estadoActivoHeredadoYUpdate();
    apiScriptsV14();
    fisicaPasoFijoYContactosAlQuitar();
    dosComponentesIgualesTienenPanelPropio();
    elTituloTraducidoNoCambiaLaVentana();
    borrarUnPadreBorraSusHijos();
    nombresPorDefecto();
    roundTripDeEscena();
    tagsCompatiblesConEscenasAnteriores();
    restaurarBaselineDeEscena();
    guardadoConArbolVacio();
    reporteFalloBinario();
    indiceCorruptoSinFantasmas();
    diagnosticosCargaEscena();
    diagnosticosCargaMalla();
    diagnosticosCargaScript();
    hijoConIdCeroSeReasignaAlGuardar();
    hermanosConsecutivosSinPerdida();
    rutasDeCarasDeSkybox();
    reescrituraDeReferencias();
    sanadoDeRutasRotas();
    variosScriptsPorObjeto();
    nombreDeComponenteScriptSeSerializa();
    rotacionApiUsaRadianes();
    elInspectorSeDesvinculaAlBorrar();
    laCamaraBorradaNoSeUsaEnElRestoDelFrame();
    borrarCrearBorrarNoDesalineaElBinario();
    elModeloSeResuelveConLaMatrizMundial();
    elEventoDePropiedadNoReconstruyeElInspector();
    elInspectorDibujaUnFrameSinArrastre();
    reparentarPreservaLaPoseYRefrescaElCuerpo();
    reparentarSobreviveElGuardado();
    opcionesDeRenderYFisicaSePersisten();
    movimientoFisicoYSaltoDesdeScripts();
    eventosDeContactoExponenColliderYPropietario();
    busquedaDeObjetosPorNombreIdYEtiqueta();
    musicaDesdeScripts();
    propiedadesFisicasDesdeScripts();
    rigidBodySerializaPropiedadesNuevas();
    sensorDetectaSinRespuestaYPlano2D();
    gestionDeObjetosDesdeScripts();
    nombresDeObjetosDesdeScripts();
    posicionDeFuenteEspacial();
    siembraPorDimension();
    proyeccionDeCamara();
    spriteRendererSerializaRoundTrip();
    propiedadesDeEscenaSobrevivenElGuardado();
    escenaViejaTomaLaNieblaDelSkybox();
    canvasSobreviveElGuardado();
    transformUnicoPorObjeto();
    reutilizacionDeIdsLiberados();
    seleccionMultipleConShift();
    borrarTextoDeBotonDesapareceAlInstante();
    clonarComponenteParaOtroObjeto();
    mostrarTodoEnRaizDeEscena();
    undoSobreviveGuardarYRestaurarSnapshot();
    creacionContextualEnJerarquia();
    consolaScriptsPersisteEnRegistro();
    sensoresPorBarridoComoTodosContraTodos();
    syncFisicaSalteaSoloSiNadaCambio();
    fisicaUsaLaConfiguracionDelProyecto();
    cascoConvexoSoloConVerticesUtiles();
    capasDeColisionCcdYDormir();
    capsulaColliderFormaYGuardado();
    materialDobleCaraIdaYVuelta();
    scriptConservaReferenciasObjetoAlGuardar();
    autoIndentacionEditorTexto();
    colliderSoloConRigidBodyYCheckboxes();
    transferenciaObjetosEntreEscenasApi();
    formatoEscenaV2FramingYCompatibilidadV1();
    eventBusHandlesSegurosYReentrancia();
    colaboradoresGameSceneHeadless();
    nivelesDetalleAutomaticos();
    clusteresDeMallasGrandes();
    uvLightmapConXatlas();
    reparentarActualizaElOrdenPorEtiqueta();
    cambiarIdMantieneElIndicePorId();
    transformsDerivadosYActivoEnJerarquia();
    dibujoDepuracionMallaCollider();
    cargaFob2ConComponentesDesconocidos();
    validacionDelIndiceDeSnapshot();
    editorPorCuadroSinDibujar();
    busquedaPorIdIgualQueLaVista();
    getComponentPorBaseYOrdenDeInsercion();
    vistaPlanaConMuchosHermanos();
    identidadDeObjetosEnLaEscena();
    listasLargasDelEditor();
    snapshotDePlayConBytesFijos();
    binarioDeObjetoEnFlujoIgualQueEnArchivo();
    snapshotDePlayEnMemoriaIgualQueEnDisco();
    validacionDelSnapshotEnMemoria();
    undoSobreviveSnapshotEnMemoria();
    recorridosPorTipoEnPreorden();
    transformGlobalEscritoPorSetters();

    std::cout << (fallos == 0 ? "OK" : "FALLOS") << ": " << total
              << " comprobaciones" << std::endl;
    return fallos == 0 ? 0 : 1;
}
