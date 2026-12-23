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
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "../FunshiEngineGL/src/Behaviour/ScriptGameObject.h"
#include "../FunshiEngineGL/src/Behaviour/ScriptRuntime.h"
#include "../FunshiEngineGL/src/Hilos/TareasScript.h"
#include "../FunshiEngineGL/src/Input/InputScripts.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Interfaz/CanvasUI.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Interfaz/InterfaceComponent.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Interfaz/InterfazGrafica.h"
#include "../FunshiEngineGL/src/Scenes/Juego/RecolectorCanvas.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Nucleo/CatalogoComponentes.h"
#include "../FunshiEngineGL/src/Objetos/GameObject.h"
#include "../FunshiEngineGL/src/Scenes/Juego/InterfacesJuego.h"
#include "../FunshiEngineGL/src/Scenes/Registro/SceneRegistry.h"
#include "../FunshiEngineGL/src/Scenes/Registro/PropiedadesEscenaRaiz.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Escena/PropiedadesEscena.h"
#include "../FunshiEngineGL/src/UI/KotlinUI/MotorInterfazKotlin.h"

#if defined(FUNSHI_JAVA)
#include "../FunshiEngineGL/src/Behaviour/Backends/BackendKotlin.h"
#endif

namespace fs = std::filesystem;

namespace {

int fallos = 0;

void check(bool cond, const char* msg) {
    if (!cond) {
        std::cerr << "[FAIL] " << msg << '\n';
        ++fallos;
    }
}

void probarMulticapaSerializacionYMigracion() {
    check(CatalogoComponentes::instancia().buscar("InterfazGrafica") != nullptr,
          "InterfazGrafica esta registrada en CatalogoComponentes");

    InterfazGrafica ig;
    ig.setActiva(true);
    ig.setZ(5.0f);
    ig.estado().establecer("vida", "85");
    ig.estado().establecer("jugador", "\"Ada\"");

    // Capa 0: Nativa
    CapaInterfaz& cNat = ig.agregarCapaNativa("hud_nativo", 0.0f);
    WidgetUI lbl;
    lbl.id = "lbl_vida";
    lbl.tipo = TipoWidgetUI::Etiqueta;
    lbl.texto = "Jugador {{jugador}} - HP {{vida}}";
    cNat.lienzoNativo.agregar(lbl);

    // Capa 1: Web
    CapaInterfaz& cWeb = ig.agregarCapaWeb("tienda_web", "UI/tienda.html", 10.0f);
    cWeb.web.ancla = AnclaInterfaz::Centro;
    cWeb.web.tamanoAuto = false;
    cWeb.web.tamano = glm::vec2(640.0f, 360.0f);

    // Capa 2: Kotlin
    ig.agregarCapaKotlin("inventario_kt", "Scripts/InventarioUI.kt",
                         "InventarioUI", 20.0f);

    check(ig.capas().size() == 3, "InterfazGrafica combina las 3 capas (Nativa+Web+Kotlin)");
    check(ig.estado().resolverPlaceholders(lbl.texto) == "Jugador Ada - HP 85",
          "EstadoInterfazCompartido resuelve placeholders {{clave}}");

    // Round-trip binario "IGU1".
    const fs::path binPath =
        fs::temp_directory_path() / "funshi_test_interfaz_grafica.bin";
    std::error_code ec;
    fs::remove(binPath, ec);
    {
        std::ofstream out(binPath, std::ios::binary | std::ios::trunc);
        ig.saveComponent(&out);
    }
    InterfazGrafica recargada;
    {
        std::ifstream in(binPath, std::ios::binary);
        recargada.loadComponent(&in);
    }
    fs::remove(binPath, ec);

    check(recargada.estaActiva() && recargada.getZ() == 5.0f,
          "round-trip preserva activo y z");
    check(recargada.capas().size() == 3,
          "round-trip preserva las 3 capas combinadas");
    check(recargada.buscarCapa("hud_nativo") != nullptr &&
              recargada.buscarCapa("hud_nativo")->lienzoNativo.widgets().size() == 1,
          "round-trip preserva capa Nativa y sus widgets");
    check(recargada.buscarCapa("tienda_web") != nullptr &&
              recargada.buscarCapa("tienda_web")->tipo == TipoCapaInterfaz::Web,
          "round-trip preserva capa Web");
    check(recargada.buscarCapa("inventario_kt") != nullptr &&
              recargada.buscarCapa("inventario_kt")->kotlin.nombreClase == "InventarioUI",
          "round-trip preserva capa Kotlin");
    check(recargada.estado().leer("vida") == "85",
          "round-trip preserva EstadoInterfazCompartido");

    // Migracion retrocompatible desde InterfaceComponent.
    InterfaceComponent legacyWeb;
    legacyWeb.setZ(7.0f);
    legacyWeb.setRutaHtml("UI/menu.html");
    auto migWeb = InterfazGrafica::desdeInterfaceComponent(legacyWeb);
    check(migWeb && migWeb->getZ() == 7.0f && migWeb->capas().size() == 1 &&
              migWeb->capas()[0].tipo == TipoCapaInterfaz::Web &&
              migWeb->capas()[0].web.rutaHtml == "UI/menu.html",
          "migracion sin perdida desde InterfaceComponent");
}

void probarPrioridadEntradaPorZLocalYScriptServicesV17() {
    InterfazGrafica ig;

    // Capa inferior (z=0): boton en (0, 0, 200, 60)
    CapaInterfaz& baja = ig.agregarCapaNativa("capa_baja", 0.0f);
    WidgetUI btnBajo;
    btnBajo.id = "btn_bajo";
    btnBajo.tipo = TipoWidgetUI::Boton;
    btnBajo.ancla = AnclaUI::ArribaIzquierda;
    btnBajo.desplazamiento = Vec2UI{10.0f, 10.0f};
    btnBajo.tamano = Vec2UI{200.0f, 60.0f};
    baja.lienzoNativo.agregar(btnBajo);

    // Capa superior (z=10): boton solapado en la misma zona
    CapaInterfaz& alta = ig.agregarCapaNativa("capa_alta", 10.0f);
    WidgetUI btnAlto = btnBajo;
    btnAlto.id = "btn_alto";
    alta.lienzoNativo.agregar(btnAlto);

    EntradaUI clic{Vec2UI{50.0f, 30.0f}, true, true};
    const bool capturado = ig.actualizarInteraccion(clic, 800.0f, 600.0f);
    check(capturado, "InterfazGrafica reporta puntero capturado");
    check(ig.buscarCapa("capa_alta")->sistemaNativo.fuePulsado("btn_alto"),
          "capa superior recibe el clic");
    check(!ig.buscarCapa("capa_baja")->sistemaNativo.fuePulsado("btn_bajo"),
          "capa superior bloquea clic-a-traves hacia la capa inferior");

    // ScriptServices v17
    const MotorScript::ScriptServices* srv = MotorScript::tablaServicios();
    check(srv != nullptr && srv->version >= 17 &&
              MotorScript::versionRuntimeScript >= 22,
          "ScriptServices expone v17 y versionRuntimeScript >= 22");

    // ScriptServices v18: escenas del proyecto
    {
        struct Fuente {
            std::vector<std::string> nombres{"Principal", "Nivel 1"};
            std::string pedida;
        };
        Fuente fuente;
        MotorScript::ServiciosEscenasScript escenas;
        escenas.contexto = &fuente;
        escenas.solicitar = [](void* c, const char* nombre) {
            auto* f = static_cast<Fuente*>(c);
            if (std::string(nombre) != "Nivel 1") return false;
            f->pedida = nombre;
            return true;
        };
        escenas.actual = [](void* c) {
            return static_cast<Fuente*>(c)->nombres[0].c_str();
        };
        escenas.cantidad = [](void* c) {
            return static_cast<int>(static_cast<Fuente*>(c)->nombres.size());
        };
        escenas.nombre = [](void* c, int i) -> const char* {
            auto* f = static_cast<Fuente*>(c);
            if (i < 0 || i >= static_cast<int>(f->nombres.size())) return nullptr;
            return f->nombres[static_cast<std::size_t>(i)].c_str();
        };
        check(srv->version >= 18 && MotorScript::versionRuntimeScript >= 23,
              "ScriptServices expone v18 y versionRuntimeScript >= 23");
        check(!srv->cargarEscena("Nivel 1") && srv->cantidadEscenas() == 0 &&
                  std::string(srv->escenaActual()).empty(),
              "sin escenas cableadas los servicios no hacen nada");
        MotorScript::inyectarEscenasScript(&escenas);
        check(srv->cantidadEscenas() == 2 &&
                  std::string(srv->escenaActual()) == "Principal" &&
                  std::string(srv->nombreEscena(1)) == "Nivel 1" &&
                  std::string(srv->nombreEscena(7)).empty(),
              "los servicios leen las escenas cableadas");
        check(srv->cargarEscena("Nivel 1") && fuente.pedida == "Nivel 1" &&
                  !srv->cargarEscena("No existe") && !srv->cargarEscena(nullptr),
              "cargarEscena pide el cambio solo para escenas existentes");
        MotorScript::inyectarEscenasScript(nullptr);
        check(srv->cantidadEscenas() == 0,
              "inyectarEscenasScript(nullptr) desconecta las escenas");
    }

    // ScriptServices v19: propiedades de la escena abierta
    {
        check(srv->version >= 19 && MotorScript::versionRuntimeScript >= 24,
              "ScriptServices expone v19 y versionRuntimeScript >= 24");
        check(srv->luzAmbiente(0) == 0.0f && !srv->nieblaActiva() &&
                  srv->nieblaFin() == 0.0f,
              "sin escena los lectores de propiedades devuelven cero");
        srv->fijarNieblaActiva(true);  // sin escena no hace nada ni se cae

        SceneRegistry escena;
        MotorScript::inyectarServiciosScript(nullptr, &escena, nullptr);
        srv->fijarLuzAmbiente(0.2f, 0.4f, 0.6f);
        srv->fijarNieblaActiva(true);
        srv->fijarColorNiebla(0.9f, 0.8f, 0.7f);
        srv->fijarDistanciaNiebla(5.0f, 40.0f);
        srv->fijarGravedadGlobal(0.0f, -3.0f, 0.0f);
        check(srv->luzAmbiente(1) == 0.4f && srv->luzAmbiente(9) == 0.0f,
              "luzAmbiente lee por canal");
        check(srv->nieblaActiva() && srv->colorNiebla(2) == 0.7f &&
                  srv->nieblaInicio() == 5.0f && srv->nieblaFin() == 40.0f,
              "los scripts leen y cambian la niebla de la escena");
        const PropiedadesEscena* props = PropiedadesEscenaRaiz::de(&escena);
        check(props && props->luzAmbiente()[2] == 0.6f &&
                  props->nieblaActiva() && props->gravedad()[1] == -3.0f,
              "los cambios quedan en las propiedades de la raiz, gravedad incluida");
        MotorScript::inyectarServiciosScript(nullptr, nullptr, nullptr);
        check(!srv->nieblaActiva(),
              "al desconectar la escena los servicios dejan de leerla");
    }

    SceneRegistry reg;
    auto go = std::make_unique<GameObject>();
    std::snprintf(go->inputName, sizeof(go->inputName), "HUDUnificado");
    auto igComp = std::make_unique<InterfazGrafica>();
    igComp->agregarCapaNativa("base", 0.0f);
    igComp->agregarCapaWeb("overlay", "UI/hud.html", 5.0f);
    go->addComponent(std::move(igComp));
    reg.createObject(std::move(go));

    MotorScript::inyectarServiciosScript(nullptr, &reg, nullptr);
    void* handle = srv->interfazGraficaDeObjeto("HUDUnificado");
    check(handle != nullptr, "srv->interfazGraficaDeObjeto encuentra HUDUnificado");
    check(srv->interfazCapaActiva(handle, "base"),
          "srv->interfazCapaActiva reporta capa base activa");
    check(srv->interfazCapaEstablecerActiva(handle, "base", false),
          "srv->interfazCapaEstablecerActiva desactiva capa base");
    check(!srv->interfazCapaActiva(handle, "base"),
          "capa base quedo desactivada");
    check(srv->interfazEstadoFijar(handle, "oro", "250"),
          "srv->interfazEstadoFijar escribe estado compartido");
    check(std::string(srv->interfazEstadoLeer(handle, "oro")) == "250",
          "srv->interfazEstadoLeer devuelve valor escrito");

    // Recoleccion Web de InterfacesJuego incluye la capa Web de InterfazGrafica
    auto webs = InterfacesJuego::recolectarDeEscena(reg.getGameObjects());
    check(webs.size() == 1 && webs[0]->getRutaHtml() == "UI/hud.html",
          "InterfacesJuego recolecta capa Web embebida en InterfazGrafica");

    // ScriptServices v25 (runtime v31): interfazNativaBotonSostiene y
    // interfazCapaBotonSostiene / interfazCapaBotonSobre + InputScripts::onToque.
    {
        check(srv->version >= 25 && MotorScript::versionRuntimeScript >= 31,
              "ScriptServices expone v25 y versionRuntimeScript >= 31");

        auto objCanvas = std::make_unique<GameObject>();
        objCanvas->setName("HudPong");
        objCanvas->addComponent(std::make_unique<Canvas>());
        GameObject* ptrCanvas = reg.createObject(std::move(objCanvas));

        auto objBtn = std::make_unique<GameObject>();
        objBtn->setName("hud_p1_up");
        auto rt = std::make_unique<RectTransformUI>();
        rt->datos().anclaMin[0] = rt->datos().anclaMax[0] = rt->datos().pivote[0] = 0.0f;
        rt->datos().anclaMin[1] = rt->datos().anclaMax[1] = rt->datos().pivote[1] = 0.0f;
        rt->datos().posicion[0] = 0.0f;
        rt->datos().posicion[1] = 0.0f;
        rt->datos().tamano[0] = 100.0f;
        rt->datos().tamano[1] = 40.0f;
        objBtn->addComponent(std::move(rt));
        objBtn->addComponent(std::make_unique<BotonUI>());
        GameObject* ptrBtn = reg.createObject(std::move(objBtn), ptrCanvas);
        (void)ptrBtn;

        Canvas* canvas = ptrCanvas->getComponent<Canvas>();
        RecolectorCanvas::construir(*ptrCanvas, 1920.0f, 1080.0f, canvas->lienzo());
        canvas->lienzo().layout(1920.0f, 1080.0f);

        void* hudHandle = srv->interfazNativaDeObjeto("HudPong");
        check(hudHandle != nullptr, "interfazNativaDeObjeto encuentra HudPong");

        // Frame 1: flanco + sostenido.
        EntradaUI f1;
        f1.posicion = {50.0f, 20.0f};
        f1.botonIzquierdo = true;
        f1.clicIzquierdo = true;
        canvas->sistema().actualizar(canvas->lienzo(), f1);
        check(srv->interfazNativaBotonPulsado(hudHandle, "hud_p1_up") &&
                  srv->interfazNativaBotonSostiene(hudHandle, "hud_p1_up"),
              "frame 1: botonPulsado y botonSostiene activos");

        // Frame 2: mantenido sin flanco.
        EntradaUI f2 = f1;
        f2.clicIzquierdo = false;
        canvas->sistema().actualizar(canvas->lienzo(), f2);
        check(!srv->interfazNativaBotonPulsado(hudHandle, "hud_p1_up") &&
                  srv->interfazNativaBotonSostiene(hudHandle, "hud_p1_up"),
              "frame 2: botonPulsado es false pero botonSostiene sigue true");

        // Frame 3: soltado.
        EntradaUI f3 = f2;
        f3.botonIzquierdo = false;
        canvas->sistema().actualizar(canvas->lienzo(), f3);
        check(!srv->interfazNativaBotonSostiene(hudHandle, "hud_p1_up") &&
                  srv->interfazNativaBotonSobre(hudHandle, "hud_p1_up"),
              "frame 3: botonSostiene es false al soltar mientras botonSobre sigue true");

        // Capas de InterfazGrafica: interfazCapaBotonSostiene / Sobre.
        srv->interfazCapaEstablecerActiva(handle, "base", true);
        auto* ig = static_cast<InterfazGrafica*>(handle);
        WidgetUI w;
        w.id = "btn_pausa";
        w.tipo = TipoWidgetUI::Boton;
        w.ancla = AnclaUI::ArribaIzquierda;
        w.desplazamiento = {0.0f, 0.0f};
        w.tamano = {100.0f, 40.0f};
        ig->buscarCapa("base")->lienzoNativo.agregar(w);
        ig->actualizarInteraccion(f2, 800.0f, 600.0f);
        check(srv->interfazCapaBotonSostiene(handle, "base", "btn_pausa") &&
                  srv->interfazCapaBotonSobre(handle, "base", "btn_pausa") &&
                  !srv->interfazCapaBotonPulsado(handle, "base", "btn_pausa"),
              "interfazCapaBotonSostiene y Sobre reflejan el estado mantenido");

        // InputScripts::onToque: tap de 1 frame y 2 dedos independientes.
        InputScripts inp;
        inp.onToque(0, 0, 10.0f, 20.0f);
        inp.onToque(0, 2, 10.0f, 20.0f);
        check(inp.toquesActivos().size() == 1 &&
                  inp.toquesActivos()[0].presionadoEsteFrame &&
                  !inp.toquesActivos()[0].mantenido,
              "tap rapido en 1 frame conserva el flanco hasta avanzarFrame");
        inp.avanzarFrame();
        check(inp.toquesActivos().empty(),
              "avanzarFrame limpia el tap rapido completado");

        inp.onToque(0, 0, 10.0f, 20.0f);
        inp.onToque(1, 0, 700.0f, 500.0f);
        inp.avanzarFrame();
        inp.onToque(1, 2, 700.0f, 500.0f);
        check(inp.toquesActivos().size() == 1 && inp.toquesActivos()[0].id == 0 &&
                  inp.toquesActivos()[0].mantenido,
              "soltar dedo 1 deja intacto el dedo 0 mantenido");

        // ScriptServices v26 (runtime v32): algun boton sostenido, busqueda
        // activa por nombre y guardado portable en carpeta de usuario.
        check(srv->version >= 26 && MotorScript::versionRuntimeScript >= 32,
              "ScriptServices expone v26 y versionRuntimeScript >= 32");

        // interfazNativaAlgunBotonSostenido y interfazCapaAlgunBotonSostenido.
        canvas->sistema().actualizar(canvas->lienzo(), f2);
        check(srv->interfazNativaAlgunBotonSostenido(hudHandle),
              "interfazNativaAlgunBotonSostenido es true con boton sostenido");
        canvas->sistema().actualizar(canvas->lienzo(), f3);
        check(!srv->interfazNativaAlgunBotonSostenido(hudHandle),
              "interfazNativaAlgunBotonSostenido es false al soltar");
        check(srv->interfazCapaAlgunBotonSostenido(handle, "base"),
              "interfazCapaAlgunBotonSostenido es true mientras la capa sostiene un boton");

        // objetoActivoPorNombre salta objetos inactivos y bajas pendientes.
        auto dupInactivo = std::make_unique<GameObject>();
        dupInactivo->setName("MenuCanvas");
        dupInactivo->addComponent(std::make_unique<Canvas>());
        dupInactivo->setState(false);
        GameObject* ptrInactivo = reg.createObject(std::move(dupInactivo));

        auto dupActivo = std::make_unique<GameObject>();
        dupActivo->setName("MenuCanvas");
        dupActivo->addComponent(std::make_unique<Canvas>());
        dupActivo->setState(true);
        GameObject* ptrActivo = reg.createObject(std::move(dupActivo));

        auto pausaOculto = std::make_unique<GameObject>();
        pausaOculto->setName("CanvasPausa");
        pausaOculto->addComponent(std::make_unique<Canvas>());
        pausaOculto->setState(false);
        GameObject* ptrPausaOculto = reg.createObject(std::move(pausaOculto));
        reg.refreshGameObjectView();

        check(srv->objetoPorNombre("MenuCanvas") == ptrInactivo,
              "objetoPorNombre mantiene primera coincidencia en preorden");
        check(srv->objetoActivoPorNombre("MenuCanvas") == ptrActivo,
              "objetoActivoPorNombre salta el duplicado inactivo y devuelve el activo");
        check(srv->interfazNativaDeObjeto("MenuCanvas") == ptrActivo,
              "interfazNativaDeObjeto prioriza Canvas activo sobre duplicado inactivo");
        check(srv->interfazNativaDeObjeto("CanvasPausa") == ptrPausaOculto,
              "interfazNativaDeObjeto conserva respaldo al unico Canvas inactivo");

        // Guardado portable de usuario con FUNSHI_SAVE_DIR temporal + asincrono.
        const std::filesystem::path dirSave =
            std::filesystem::temp_directory_path() / "funshi_test_save_v26";
        std::error_code ecSave;
        std::filesystem::remove_all(dirSave, ecSave);
#ifdef _WIN32
        _putenv_s("FUNSHI_SAVE_DIR", dirSave.string().c_str());
#else
        setenv("FUNSHI_SAVE_DIR", dirSave.string().c_str(), 1);
#endif
        const std::string dirResuelto = srv->directorioGuardado();
        check(dirResuelto == dirSave.lexically_normal().string(),
              "directorioGuardado respeta FUNSHI_SAVE_DIR");

        srv->partidaLimpiar();
        srv->partidaFijarNumero("puntos", 42.0);
        srv->partidaFijarTexto("nivel", "Final");
        check(!srv->partidaGuardarEnUsuario("../escape.json"),
              "partidaGuardarEnUsuario rechaza path traversal '..'");
        check(srv->partidaGuardarEnUsuario("progreso.json"),
              "partidaGuardarEnUsuario escribe JSON en FUNSHI_SAVE_DIR");
        srv->partidaLimpiar();
        check(srv->partidaNumero("puntos", -1.0) == -1.0,
              "partidaLimpiar borra estado antes de recargar");
        check(srv->partidaCargarDeUsuario("progreso.json") &&
                  srv->partidaNumero("puntos", 0.0) == 42.0 &&
                  std::string(srv->partidaTexto("nivel")) == "Final",
              "partidaCargarDeUsuario restaura claves guardadas");

        // Variante asincrona de guardado en usuario.
        srv->partidaFijarNumero("puntos", 99.0);
        bool cbInvocado = false;
        bool cbOk = false;
        struct EstadoCb {
            bool* invocado;
            bool* ok;
        };
        auto* est = new EstadoCb{&cbInvocado, &cbOk};
        const int idAsync = srv->partidaGuardarEnUsuarioAsincrono(
            "async/progreso_async.json",
            [](void* d, bool ok) {
                auto* e = static_cast<EstadoCb*>(d);
                *e->invocado = true;
                *e->ok = ok;
            },
            [](void* d) { delete static_cast<EstadoCb*>(d); }, est);
        check(idAsync > 0, "partidaGuardarEnUsuarioAsincrono devuelve id > 0");
        for (int i = 0; i < 200 && !cbInvocado; ++i) {
            ScriptRuntime::tareas().procesar(0.016f);
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        check(cbInvocado && cbOk,
              "partidaGuardarEnUsuarioAsincrono completa callback en hilo principal");
        srv->partidaLimpiar();
        check(srv->partidaCargarDeUsuario("async/progreso_async.json") &&
                  srv->partidaNumero("puntos", 0.0) == 99.0,
              "el archivo escrito asincronamente es legible por cargarDeUsuario");

        // Guardado asincrono persiste en disco aunque se detenga el script/tareas.
        srv->partidaFijarNumero("puntos", 123.0);
        const int idPersistente = srv->partidaGuardarEnUsuarioAsincrono(
            "async/tras_detener.json", nullptr, nullptr, nullptr);
        check(idPersistente > 0,
              "partidaGuardarEnUsuarioAsincrono sin callback devuelve id > 0");
        ScriptRuntime::tareas().detenerTodo();
        MotorScript::esperarGuardadosUsuarioPendientes();
        srv->partidaLimpiar();
        check(srv->partidaCargarDeUsuario("async/tras_detener.json") &&
                  srv->partidaNumero("puntos", 0.0) == 123.0,
              "guardado asincrono sobrevive a detenerTodo() sin perderse");

        // SDK v33 (ScriptServices v27): guardado parcial por prefijo, carga con
        // mezcla y suscripciones reactivas de DatosPartida.
        check(srv->version >= 27, "ScriptServices alcanza version 27");
        srv->partidaLimpiar();
        srv->partidaFijarNumero("prog_puntos", 750.0);
        srv->partidaFijarTexto("prog_skin", "neon");
        srv->partidaFijarTexto("efimero_estado", "jugando");
        check(srv->partidaGuardarEnUsuarioPorPrefijo("perfil_prefijo.json", "prog_"),
              "partidaGuardarEnUsuarioPorPrefijo escribe subconjunto");

        srv->partidaLimpiar();
        srv->partidaFijarTexto("efimero_estado", "menu");
        srv->partidaFijarNumero("prog_puntos", 10.0);
        check(srv->partidaCargarDeUsuarioOpciones("perfil_prefijo.json", true),
              "partidaCargarDeUsuarioOpciones(mezclar=true) carga sin borrar claves ajenas");
        check(std::string(srv->partidaTexto("efimero_estado")) == "menu" &&
                  srv->partidaNumero("prog_puntos", 0.0) == 750.0 &&
                  std::string(srv->partidaTexto("prog_skin")) == "neon",
              "mezclar=true preserva claves efimeras y aplica las del prefijo");

        // Suscripcion reactiva exacta y por prefijo (omitiendo no-op writes).
        int avisosExactos = 0;
        int avisosPrefijo = 0;
        std::string ultimaClavePrefijo;
        struct ContCambio {
            int* contador;
            std::string* ultima;
        };
        auto* cExacto = new ContCambio{&avisosExactos, nullptr};
        auto* cPref = new ContCambio{&avisosPrefijo, &ultimaClavePrefijo};
        const std::uint64_t idExacto = srv->partidaSuscribirCambio(
            "prog_puntos", false,
            [](void* d, const char*) { ++(*static_cast<ContCambio*>(d)->contador); },
            [](void* d) { delete static_cast<ContCambio*>(d); }, cExacto);
        const std::uint64_t idPref = srv->partidaSuscribirCambio(
            "prog_", true,
            [](void* d, const char* k) {
                auto* c = static_cast<ContCambio*>(d);
                ++(*c->contador);
                if (c->ultima) *c->ultima = k ? k : "";
            },
            [](void* d) { delete static_cast<ContCambio*>(d); }, cPref);
        check(idExacto > 0 && idPref > 0, "partidaSuscribirCambio devuelve ids > 0");
        // Mismo valor: no debe notificar.
        srv->partidaFijarNumero("prog_puntos", 750.0);
        check(avisosExactos == 0 && avisosPrefijo == 0,
              "fijar el mismo valor no dispara oyentes de cambio");
        // Valor distinto en clave exacta: dispara ambos.
        srv->partidaFijarNumero("prog_puntos", 800.0);
        check(avisosExactos == 1 && avisosPrefijo == 1 &&
                  ultimaClavePrefijo == "prog_puntos",
              "cambio real dispara oyente exacto y por prefijo");
        // Otra clave con mismo prefijo: solo dispara prefijo, no exacto.
        srv->partidaFijarTexto("prog_skin", "cyber");
        check(avisosExactos == 1 && avisosPrefijo == 2 &&
                  ultimaClavePrefijo == "prog_skin",
              "clave hermana dispara solo prefijo y no exacto");
        check(srv->partidaDesuscribirCambio(idExacto) &&
                  srv->partidaDesuscribirCambio(idPref),
              "partidaDesuscribirCambio da de baja ambos oyentes");
        srv->partidaFijarNumero("prog_puntos", 900.0);
        check(avisosExactos == 1 && avisosPrefijo == 2,
              "tras desuscribir ya no llegan mas notificaciones");
#ifdef _WIN32
        _putenv_s("FUNSHI_SAVE_DIR", "");
#else
        unsetenv("FUNSHI_SAVE_DIR");
#endif
        std::filesystem::remove_all(dirSave, ecSave);
    }

    // SDK v34 (ScriptServices v28): efectos de pantalla. Al desconectar los
    // servicios (fin de la partida) se apagan todos.
    check(srv->version >= 28, "ScriptServices alcanza version 28");
    check(!srv->fijarEfectoPantalla("sodio", 1.0f, 0.0f) &&
              !srv->fijarEfectoPantalla(nullptr, 1.0f, 0.0f),
          "fijarEfectoPantalla rechaza lo que no es un .frag o .glsl");
    check(srv->fijarEfectoPantalla("Shaders/prueba.frag", 0.6f, 0.0f) &&
              srv->efectoPantalla("Shaders/prueba.frag") > 0.59f,
          "fijarEfectoPantalla prende el efecto con su intensidad");
    check(srv->fijarParametroEfectoPantalla("Shaders/prueba.frag", 1, 2.5f) &&
              !srv->fijarParametroEfectoPantalla("Shaders/prueba.frag", 7, 1.0f),
          "fijarParametroEfectoPantalla acepta los indices 0 a 3");
    MotorScript::inyectarServiciosScript(nullptr, nullptr, nullptr);
    check(srv->efectoPantalla("Shaders/prueba.frag") == 0.0f,
          "desconectar los servicios apaga los efectos de pantalla");
    srv->fijarEfectoPantalla("Shaders/prueba.frag", 1.0f, 0.0f);
    srv->quitarEfectosPantalla();
    check(srv->efectoPantalla("Shaders/prueba.frag") == 0.0f,
          "quitarEfectosPantalla apaga todo");
}

void probarKotlinUiDslReactivoSiDisponible() {
#if defined(FUNSHI_JAVA)
    if (!BackendKotlin::disponible()) {
        std::cout << "[INFO] kotlinc no disponible; omitiendo prueba live de Kotlin UI DSL.\n";
        return;
    }

    const fs::path tmpDir =
        fs::temp_directory_path() / "funshi_test_kotlin_ui";
    std::error_code ec;
    fs::remove_all(tmpDir, ec);
    fs::create_directories(tmpDir, ec);
    const fs::path uiKt = tmpDir / "PanelContadorUI.kt";
    {
        std::ofstream f(uiKt, std::ios::out | std::ios::trunc);
        f << R"KOTLIN(
class PanelContadorUI : InterfazKotlin() {
    var clicks = estado(0)

    override fun construir(ui: ConstructorUI) {
        ui.panel(id = "fondo", x = 10f, y = 10f, ancho = 320f, alto = 160f) {
            columna(padding = 10f, espaciado = 8f) {
                etiqueta(id = "lbl_contador", texto = "Clicks: ${clicks.valor}", ancho = 280f, alto = 30f)
                boton(id = "btn_sumar", texto = "+1", ancho = 120f, alto = 40f) {
                    clicks.valor += 1
                    emitirEstado("clicks", clicks.valor.toString())
                }
            }
        }
    }
}
)KOTLIN";
    }

    InterfazGrafica ig;
    ig.agregarCapaKotlin("contador_kt", uiKt.string(), "PanelContadorUI", 5.0f);

    // Frame 1: sincroniza y reconcilia widgets iniciales (Clicks: 0).
    EntradaUI reposo{Vec2UI{0.0f, 0.0f}, false, false};
    ig.actualizarInteraccion(reposo, 800.0f, 600.0f);

    CapaInterfaz* capa = ig.buscarCapa("contador_kt");
    if (!capa->errorKotlinRuntime.empty()) {
        std::cerr << "Error Kotlin UI: " << capa->errorKotlinRuntime << '\n';
    }
    check(capa->errorKotlinRuntime.empty(), "Kotlin UI compila y reconcilia sin errores");
    check(capa->lienzoNativo.widgets().size() == 3,
          "Kotlin UI DSL genero 3 widgets (panel + etiqueta + boton)");
    check(capa->lienzoNativo.textoDe("lbl_contador") == "Clicks: 0",
          "texto inicial reconciliado desde estado(0)");

    // Frame 2: clic sobre el boton "btn_sumar" (en columna dentro de panel (10,10)+padding(10) -> x=20, y=20+30+8=58).
    const std::size_t idxBtn = capa->lienzoNativo.indiceDe("btn_sumar");
    check(idxBtn != LienzoUI::kNoEncontrado, "btn_sumar existe en LienzoUI");
    if (idxBtn != LienzoUI::kNoEncontrado) {
        const RectUI& r = capa->lienzoNativo.rectangulos()[idxBtn];
        EntradaUI clicBtn{Vec2UI{r.x + r.ancho * 0.5f, r.y + r.alto * 0.5f},
                          true, true};
        ig.actualizarInteraccion(clicBtn, 800.0f, 600.0f);

        check(capa->lienzoNativo.textoDe("lbl_contador") == "Clicks: 1",
              "clic en boton Kotlin UI muto estado reactivo y reconcilio a 'Clicks: 1'");
        check(ig.estado().leer("clicks") == "1",
              "emitirEstado sincronizo clicks=1 al EstadoInterfazCompartido");
    }

    MotorInterfazKotlin::limpiarTodas();
    ScriptRuntime::apagarScripts();
    fs::remove_all(tmpDir, ec);
#endif
}

}  // namespace

int main() {
    probarMulticapaSerializacionYMigracion();
    probarPrioridadEntradaPorZLocalYScriptServicesV17();
    probarKotlinUiDslReactivoSiDisponible();
    if (fallos > 0) {
        std::cerr << fallos << " pruebas fallaron en interfaz-grafica-tests\n";
        return 1;
    }
    std::cout << "[OK] interfaz-grafica-tests\n";
    return 0;
}
