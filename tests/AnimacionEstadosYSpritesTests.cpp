/*
    FunshiEngineGL - Pruebas headless de diagramas de animacion, editor de
    sprites, serializacion de animadores y preservacion del arbol de escena.
    SPDX-License-Identifier: Apache-2.0
*/
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <memory>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

#include "Animacion/GeometriaGrafoAnimacion.h"
#include "Animacion/GrafoAnimacion.h"
#include "Assets/Imagenes/Image.h"
#include "Assets/Imagenes/LienzoSprite.h"
#include "Assets/Imagenes/TextureManager.h"
#include "Configuracion/EditorConfig.h"
#include "Events/EventBus.h"
#include "GUI/EspaciosTrabajo/EditorAnimaciones.h"
#include "GUI/EspaciosTrabajo/EditorSprites.h"
#include "GUI/EspaciosTrabajo/ExploradorSpritesDatos.h"
#include "GUI/SceneGUI/SceneObjectTree.h"
#include "Objetos/Componentes/Efectos/AnimadorEsqueletico.h"
#include "Objetos/Componentes/Efectos/AnimadorTransform.h"
#include "Objetos/Componentes/Juego2D/Animador2D.h"
#include "Objetos/Componentes/Render/SpriteRenderer.h"
#include "Objetos/GameObject.h"
#include "Scenes/Registro/SceneRegistry.h"

namespace fs = std::filesystem;

namespace {

int fallos = 0;

#define VERIFICAR(cond, msg)                                                   \
    do {                                                                       \
        if (!(cond)) {                                                         \
            std::cerr << "[FAIL] " << __FILE__ << ":" << __LINE__ << " -> "    \
                      << (msg) << "\n";                                        \
            ++fallos;                                                          \
        }                                                                      \
    } while (0)

fs::path crearTempDir(const std::string& sufijo) {
    fs::path dir = fs::temp_directory_path() / ("funshi_test_" + sufijo);
    std::error_code ec;
    fs::remove_all(dir, ec);
    fs::create_directories(dir, ec);
    return dir;
}

void probarGrafoAnimacionYMaquina(const fs::path& dir) {
    GrafoAnimacion g = GrafoAnimacion::crearPorDefecto("Heroe");
    g.estados[0].nombre = "Idle";
    g.estados[0].columnas = 4;
    g.estados[0].filas = 1;
    g.estados[0].primerFrame = 0;
    g.estados[0].ultimoFrame = 1;
    g.estados[0].fps = 6.0f;

    EstadoAnimacion run;
    run.id = g.siguienteIdEstado();
    run.nombre = "Run";
    run.columnas = 4;
    run.filas = 1;
    run.primerFrame = 2;
    run.ultimoFrame = 3;
    run.fps = 12.0f;
    run.bucle = true;
    g.estados.push_back(run);

    EstadoAnimacion ataque;
    ataque.id = g.siguienteIdEstado();
    ataque.nombre = "Attack";
    ataque.columnas = 2;
    ataque.filas = 1;
    ataque.primerFrame = 0;
    ataque.ultimoFrame = 1;
    ataque.fps = 10.0f;
    ataque.bucle = false;
    g.estados.push_back(ataque);

    ParametroAnimacion pVel;
    pVel.nombre = "velocidad";
    pVel.tipo = TipoParametroAnimacion::Float;
    pVel.valorFloat = 0.0f;
    g.parametros.push_back(pVel);

    ParametroAnimacion pAtq;
    pAtq.nombre = "atacar";
    pAtq.tipo = TipoParametroAnimacion::Trigger;
    g.parametros.push_back(pAtq);

    // Idle -> Run cuando velocidad > 0.1
    TransicionAnimacion t1;
    t1.id = g.siguienteIdTransicion();
    t1.desdeId = g.estados[0].id;
    t1.haciaId = run.id;
    t1.condiciones.push_back(
        {"velocidad", OperadorCondicionAnim::Mayor, 0.1f, 0});
    g.transiciones.push_back(t1);

    // Run -> Idle cuando velocidad <= 0.1
    TransicionAnimacion t2;
    t2.id = g.siguienteIdTransicion();
    t2.desdeId = run.id;
    t2.haciaId = g.estados[0].id;
    t2.condiciones.push_back(
        {"velocidad", OperadorCondicionAnim::MenorIgual, 0.1f, 0});
    g.transiciones.push_back(t2);

    // Any State -> Attack cuando trigger atacar disparado
    TransicionAnimacion t3;
    t3.id = g.siguienteIdTransicion();
    t3.desdeId = kIdCualquierEstado;
    t3.haciaId = ataque.id;
    t3.duracionBlend = 0.05f;
    t3.condiciones.push_back(
        {"atacar", OperadorCondicionAnim::Disparado, 0.0f, 0});
    g.transiciones.push_back(t3);

    // Attack -> Idle al finalizar clip
    TransicionAnimacion t4;
    t4.id = g.siguienteIdTransicion();
    t4.desdeId = ataque.id;
    t4.haciaId = g.estados[0].id;
    t4.esperarFinClip = true;
    g.transiciones.push_back(t4);

    const std::string ruta = (dir / "heroe.animgraph.json").string();
    std::string error;
    VERIFICAR(guardarGrafoAnimacionAJson(ruta, g, error),
              "guardarGrafoAnimacionAJson fallo: " + error);

    GrafoAnimacion cargado;
    VERIFICAR(cargarGrafoAnimacionDesdeJson(ruta, cargado, error),
              "cargarGrafoAnimacionDesdeJson fallo: " + error);
    VERIFICAR(cargado.estados.size() == 3, "Deben cargarse 3 estados");
    VERIFICAR(cargado.transiciones.size() == 4, "Deben cargarse 4 transiciones");
    VERIFICAR(cargado.parametros.size() == 2, "Deben cargarse 2 parametros");

    MaquinaEstadosAnimacion m;
    m.reiniciarConGrafo(&cargado);
    VERIFICAR(m.nombreEstadoActual() == "Idle", "Estado inicial debe ser Idle");

    m.setFloat("velocidad", 2.5f);
    VERIFICAR(m.evaluarTransiciones(false), "Debe transicionar Idle -> Run");
    VERIFICAR(m.nombreEstadoActual() == "Run", "Debe estar en Run");

    float blend = -1.0f;
    m.dispararTrigger("atacar");
    VERIFICAR(m.evaluarTransiciones(false, &blend),
              "Debe transicionar AnyState -> Attack");
    VERIFICAR(m.nombreEstadoActual() == "Attack", "Debe estar en Attack");
    VERIFICAR(std::fabs(blend - 0.05f) < 1e-4f, "Blend de Attack debe ser 0.05");

    // Mientras el clip no termino, Attack no debe volver a Idle
    VERIFICAR(!m.evaluarTransiciones(false),
              "No debe salir de Attack antes de clipFinalizado");
    VERIFICAR(m.evaluarTransiciones(true),
              "Debe salir de Attack al terminar clip");
    VERIFICAR(m.nombreEstadoActual() == "Idle", "Debe volver a Idle");
}

void probarAnimadoresSerializacionYOrden(const fs::path& dir) {
    EditorConfig::fijarRaizAssets(dir.string());

    // Crear un grafo en disco
    GrafoAnimacion g = GrafoAnimacion::crearPorDefecto("Npc");
    g.estados[0].columnas = 4;
    g.estados[0].filas = 2;
    g.estados[0].primerFrame = 3;
    g.estados[0].ultimoFrame = 7;
    g.estados[0].fps = 12.0f;
    const std::string rutaGrafo = (dir / "npc.animgraph.json").string();
    std::string error;
    VERIFICAR(guardarGrafoAnimacionAJson(rutaGrafo, g, error),
              "Guardar grafo para animadores");

    // 1) Animador2D agregado ANTES que SpriteRenderer: onLoaded debe diferirse
    // y aplicar el uvRect del primer frame (frame 3 en grilla 4x2 => col=3, fila=0).
    const std::string dirObj = (dir / "entidad_anim").string();
    fs::create_directories(dirObj);
    {
        GameObject obj;
        obj.setId(7);
        std::snprintf(obj.inputName, sizeof(obj.inputName), "%s", "Heroe2D");
        auto anim2d = std::make_unique<Animador2D>();
        anim2d->setColumnas(4);
        anim2d->setFilas(2);
        anim2d->setPrimerFrame(3);
        anim2d->setUltimoFrame(7);
        anim2d->setFps(12.0f);
        anim2d->setRutaGrafoEstado(rutaGrafo);
        obj.addComponent(std::move(anim2d));

        auto sprite = std::make_unique<SpriteRenderer>();
        sprite->setUvRect(0.0f, 0.0f, 1.0f, 1.0f);
        obj.addComponent(std::move(sprite));

        auto animTr = std::make_unique<AnimadorTransform>();
        animTr->setVelocidad(1.5f);
        animTr->setRutaGrafoEstado(rutaGrafo);
        obj.addComponent(std::move(animTr));

        auto animEsq = std::make_unique<AnimadorEsqueletico>();
        animEsq->setClipActivo("Walk");
        animEsq->setRutaGrafoEstado(rutaGrafo);
        obj.addComponent(std::move(animEsq));

        VERIFICAR(obj.saveEntity(dirObj), "Guardar entidad en disco");
    }

    {
        GameObject cargado;
        cargado.setId(7);
        VERIFICAR(cargado.loadEntity(dirObj), "Cargar entidad desde disco");

        auto* anim2d = cargado.getComponent<Animador2D>();
        auto* sprite = cargado.getComponent<SpriteRenderer>();
        auto* animTr = cargado.getComponent<AnimadorTransform>();
        auto* animEsq = cargado.getComponent<AnimadorEsqueletico>();
        VERIFICAR(anim2d != nullptr && sprite != nullptr,
                  "Animador2D y SpriteRenderer deben cargarse");
        VERIFICAR(animTr != nullptr && animEsq != nullptr,
                  "AnimadorTransform y AnimadorEsqueletico deben cargarse");
        if (anim2d && sprite) {
            VERIFICAR(anim2d->getColumnas() == 4 && anim2d->getFilas() == 2,
                      "Grilla 4x2 preservada");
            VERIFICAR(!anim2d->rutaGrafoEstado().empty(),
                      "rutaGrafoEstado preservada en Animador2D");
            VERIFICAR(anim2d->grafo() != nullptr,
                      "Grafo cargado automaticamente en onLoaded");
            // Frame 3 de 4x2: col=3 (u0=0.75, u1=1.0), fila=0 (v0=0.0, v1=0.5)
            const float* uv = sprite->getUvRect();
            VERIFICAR(std::fabs(uv[0] - 0.75f) < 1e-4f &&
                          std::fabs(uv[2] - 1.0f) < 1e-4f &&
                          std::fabs(uv[3] - 0.5f) < 1e-4f,
                      "onLoaded diferido debe aplicar UV del frame 3 al SpriteRenderer");
        }
        if (animTr) {
            VERIFICAR(!animTr->rutaGrafoEstado().empty(),
                      "rutaGrafoEstado preservada en AnimadorTransform");
        }
        if (animEsq) {
            VERIFICAR(animEsq->clipActivo() == "Walk" || animEsq->grafo() != nullptr,
                      "AnimadorEsqueletico restaurado con grafo");
            VERIFICAR(!animEsq->rutaGrafoEstado().empty(),
                      "rutaGrafoEstado preservada en AnimadorEsqueletico");
        }
    }
    EditorConfig::fijarRaizAssets("");
}

void probarLienzoSpriteYPng(const fs::path& dir) {
    LienzoSprite lienzo;
    VERIFICAR(lienzo.crearNuevo(16, 16, {0, 0, 0, 0}), "Crear lienzo 16x16");

    const ColorPixel rojo{255, 0, 0, 255};
    const ColorPixel azul{0, 80, 255, 255};
    const ColorPixel verde{0, 220, 60, 255};

    // Pincel con simetria horizontal
    lienzo.guardarSnapshot();
    lienzo.pintarPincel(2, 3, 0, rojo, true, false);
    VERIFICAR(lienzo.obtenerPixel(2, 3) == rojo, "Pixel pintado en (2,3)");
    VERIFICAR(lienzo.obtenerPixel(13, 3) == rojo,
              "Simetria horizontal debe pintar en (13,3)");

    // Undo / Redo
    VERIFICAR(lienzo.deshacer(), "Undo debe restaurar");
    VERIFICAR(lienzo.obtenerPixel(2, 3).a == 0, "Undo debe limpiar (2,3)");
    VERIFICAR(lienzo.rehacer(), "Redo debe reaplicar");
    VERIFICAR(lienzo.obtenerPixel(2, 3) == rojo, "Redo debe restaurar (2,3)");

    // Rectangulo + cubeta
    lienzo.dibujarRectangulo(0, 0, 15, 15, false, 1, azul);
    VERIFICAR(lienzo.obtenerPixel(0, 0) == azul, "Esquina rectangulo azul");
    const int pintados = lienzo.rellenarCubeta(8, 8, verde);
    VERIFICAR(pintados > 100, "Flood-fill interior debe pintar >100 pixeles");
    VERIFICAR(lienzo.obtenerPixel(8, 8) == verde, "Centro relleno verde");

    // Guardar PNG y volver a cargar
    const std::string rutaPng = (dir / "sprite_editado.png").string();
    std::string error;
    VERIFICAR(lienzo.guardarPng(rutaPng, error),
              "guardarPng fallo: " + error);

    LienzoSprite recargado;
    VERIFICAR(recargado.cargarDesdeArchivo(rutaPng, error),
              "cargarDesdeArchivo fallo: " + error);
    VERIFICAR(recargado.ancho() == 16 && recargado.alto() == 16,
              "Dimensiones PNG 16x16 exactas");
    VERIFICAR(recargado.obtenerPixel(0, 0) == azul, "Pixel (0,0) PNG exacto");
    VERIFICAR(recargado.obtenerPixel(8, 8) == verde, "Pixel (8,8) PNG exacto");
    VERIFICAR(recargado.obtenerPixel(2, 3) == rojo, "Pixel (2,3) PNG exacto");

    // Rotar 90 y redimensionar
    recargado.rotar90Horario();
    VERIFICAR(recargado.ancho() == 16 && recargado.alto() == 16,
              "Rotacion 90 mantiene tamano cuadrado");
    VERIFICAR(recargado.redimensionar(32, 32, true),
              "Redimensionar a 32x32 Nearest");
    VERIFICAR(recargado.ancho() == 32 && recargado.alto() == 32,
              "Nuevo tamano 32x32");
}

void probarInvalidacionTexturasYArbol() {
    TextureManager tm;
    const auto v0 = tm.version();
    auto img = std::make_shared<Image>();
    img->width = 2;
    img->height = 2;
    img->pixels.assign(16, 255);
    tm.putTexture("Sprites/test.png", img);
    VERIFICAR(tm.version() > v0, "putTexture debe incrementar version");
    const auto v1 = tm.version();
    tm.invalidarTextura("Sprites/test.png");
    VERIFICAR(tm.version() > v1, "invalidarTextura debe incrementar version");
    VERIFICAR(!tm.containsTexture("Sprites/test.png"),
              "invalidarTextura debe remover la entrada vieja");

    // Preservacion del estado abierto del arbol por ID tras SceneCleared y bindScene
    SceneRegistry reg;
    EventBus bus;
    SceneObjectTree arbol;
    arbol.bindScene(&reg, nullptr, &bus, false);
    const std::set<int> esperados = {10, 25, 42};
    arbol.fijarNodosAbiertos(esperados);

    SceneEvent ev;
    ev.type = SceneEventType::SceneCleared;
    bus.publish(ev);
    VERIFICAR(arbol.nodosAbiertos() == esperados,
              "SceneCleared no debe colapsar los IDs abiertos del arbol");

    arbol.bindScene(&reg, nullptr, &bus, true);
    VERIFICAR(arbol.nodosAbiertos() == esperados,
              "bindScene con preservarEstado=true debe conservar nodos abiertos");
}

void probarExploradorSpritesDatos(const fs::path& dir) {
    const fs::path raiz = dir / "assets_sprites";
    const fs::path sub = raiz / "Personajes";
    std::error_code ec;
    fs::create_directories(sub, ec);
    std::ofstream(raiz / "fondo.png") << "x";
    std::ofstream(raiz / "notas.txt") << "x";
    std::ofstream(sub / "idle.png") << "x";
    std::ofstream(sub / "run_1.JPG") << "x";
    std::ofstream(sub / "run_2.tga") << "x";

    VERIFICAR(ExploradorSpritesDatos::esImagenSprite("hero.PNG") &&
                  ExploradorSpritesDatos::esImagenSprite("a.tga") &&
                  !ExploradorSpritesDatos::esImagenSprite("notas.txt"),
              "esImagenSprite clasifica extensiones de imagen sin distinguir mayusculas");

    const auto entradasRaiz =
        ExploradorSpritesDatos::listarCarpeta(raiz.string(), raiz.string());
    VERIFICAR(entradasRaiz.size() == 2 &&
                  entradasRaiz[0].esCarpeta && entradasRaiz[0].nombre == "Personajes" &&
                  !entradasRaiz[1].esCarpeta && entradasRaiz[1].nombre == "fondo.png",
              "listarCarpeta ordena carpetas primero, ignora no-imagenes y lista sprites");

    const auto filtradas =
        ExploradorSpritesDatos::listarCarpeta(raiz.string(), sub.string(), "run");
    VERIFICAR(filtradas.size() == 2 &&
                  filtradas[0].nombre == "run_1.JPG" &&
                  filtradas[1].nombre == "run_2.tga",
              "listarCarpeta aplica filtro de busqueda sin distinguir mayusculas");

    const auto migas =
        ExploradorSpritesDatos::partesMigas(raiz.string(), sub.string());
    VERIFICAR(migas.size() == 2 && migas[1] == "Personajes",
              "partesMigas construye los segmentos de navegacion");
    VERIFICAR(ExploradorSpritesDatos::acotarACarpetaRaiz(
                  raiz.string(), (raiz / "..").string()) ==
                  ExploradorSpritesDatos::acotarACarpetaRaiz(raiz.string(), raiz.string()),
              "acotarACarpetaRaiz impide escapar por encima de la raiz de assets");

    // Seleccion simple, Ctrl (alternar) y Shift (rango).
    const std::vector<std::string> orden = {
        "Personajes/idle.png", "Personajes/run_1.JPG", "Personajes/run_2.tga"};
    std::vector<std::string> sel;
    std::string ancla;
    ExploradorSpritesDatos::aplicarSeleccionClick(sel, ancla, orden, orden[0], false, false);
    VERIFICAR(sel.size() == 1 && sel[0] == orden[0],
              "clic simple selecciona una unica imagen");
    ExploradorSpritesDatos::aplicarSeleccionClick(sel, ancla, orden, orden[2], false, true);
    VERIFICAR(sel.size() == 3 && sel[0] == orden[0] && sel[2] == orden[2],
              "Shift+clic selecciona el rango completo de sprites");
    ExploradorSpritesDatos::aplicarSeleccionClick(sel, ancla, orden, orden[1], true, false);
    VERIFICAR(sel.size() == 2 && !SeleccionMultiple::contiene(sel, orden[1]),
              "Ctrl+clic alterna la pertenencia del sprite en la seleccion");
}

void probarConfirmacionNuevoAnimaciones(const fs::path& dir) {
    using Accion = EditorAnimaciones::AccionPendienteGrafo;
    using Modo = EditorAnimaciones::ModoConfirmacionGrafo;

    VERIFICAR(EditorAnimaciones::evaluarConfirmacion(false, true, Accion::NuevoGrafo) ==
                  Modo::EjecutarDirecto,
              "Nuevo sobre diagrama vacio limpio ejecuta directo");
    VERIFICAR(EditorAnimaciones::evaluarConfirmacion(false, false, Accion::NuevoGrafo) ==
                  Modo::ConfirmarNuevo,
              "Nuevo sobre diagrama cargado pide confirmacion");
    VERIFICAR(EditorAnimaciones::evaluarConfirmacion(true, true, Accion::NuevoGrafo) ==
                  Modo::GuardarODescartar,
              "Nuevo con cambios sin guardar pide guardar o descartar");
    VERIFICAR(EditorAnimaciones::evaluarConfirmacion(true, false, Accion::AbrirArchivo) ==
                  Modo::GuardarODescartar,
              "Abrir otro archivo con cambios sin guardar pide guardar o descartar");
    VERIFICAR(EditorAnimaciones::evaluarConfirmacion(false, false, Accion::AbrirArchivo) ==
                  Modo::EjecutarDirecto,
              "Abrir otro archivo sin cambios pendientes ejecuta directo");
    VERIFICAR(EditorAnimaciones::evaluarConfirmacion(true, false, Accion::AbrirObjeto) ==
                  Modo::GuardarODescartar,
              "Cambiar de objeto con cambios sin guardar pide confirmacion");

    // Prueba de integracion sobre EditorAnimaciones con archivo real en disco.
    const std::string ruta = (dir / "confirmar_nuevo.animgraph.json").string();
    GrafoAnimacion g = GrafoAnimacion::crearPorDefecto("Heroe");
    EstadoAnimacion correr;
    correr.id = g.siguienteIdEstado();
    correr.nombre = "Correr";
    g.estados.push_back(correr);
    std::string err;
    VERIFICAR(guardarGrafoAnimacionAJson(ruta, g, err),
              "guarda diagrama para prueba de confirmacion Nuevo");

    EditorAnimaciones editor;
    VERIFICAR(editor.abrirArchivo(ruta), "abre diagrama en EditorAnimaciones");
    VERIFICAR(editor.rutaAbierta() == ruta && !editor.tieneCambiosSinGuardar(),
              "diagrama abierto queda limpio con ruta registrada");

    editor.solicitarNuevoGrafo();
    VERIFICAR(editor.modalConfirmacionPendiente() &&
                  editor.accionPendiente() == Accion::NuevoGrafo &&
                  editor.rutaAbierta() == ruta,
              "solicitarNuevoGrafo no borra el diagrama abierto sin confirmar");
}

void probarToleranciaConexionYArcosManuales(const fs::path& dir) {
    using namespace GeometriaGrafoAnimacion;

    // 1. hitPuertoSalida compensado por zoom (minimo 18 px) y z-order inverso.
    const std::vector<RectNodoAnim> nodos = {
        {kIdCualquierEstado, 20.0f, 20.0f, 185.0f, 68.0f},
        {1, 100.0f, 150.0f, 285.0f, 224.0f},
        {2, 420.0f, 150.0f, 605.0f, 224.0f},
    };
    VERIFICAR(hitPuertoSalida(nodos, 285.0f + 16.0f, 187.0f, 0.4f) == 1,
              "hitPuertoSalida a zoom 0.4 mantiene radio tolerante >= 18 px");
    VERIFICAR(hitPuertoSalida(nodos, 605.0f + 14.0f, 187.0f, 1.0f) == 2,
              "hitPuertoSalida detecta el puerto derecho del nodo 2");
    VERIFICAR(hitPuertoSalida(nodos, 350.0f, 187.0f, 1.0f) == 0,
              "hitPuertoSalida devuelve 0 en zona vacia");

    // 2. buscarDestinoTransicion: hemisferio izquierdo del puerto de entrada +
    //    margen magnetico + prioridad interior + exclusion de origen y AnyState.
    VERIFICAR(buscarDestinoTransicion(nodos, 1, 420.0f - 12.0f, 187.0f, 1.0f) == 2,
              "soltar en el hemisferio izquierdo del puerto de entrada engancha nodo 2");
    VERIFICAR(buscarDestinoTransicion(nodos, 1, 500.0f, 150.0f - 14.0f, 1.0f) == 2,
              "soltar a 14 px por encima del borde superior engancha nodo 2");
    VERIFICAR(buscarDestinoTransicion(nodos, 1, 180.0f, 187.0f, 1.0f) == 0,
              "el nodo origen se excluye por defecto");
    VERIFICAR(buscarDestinoTransicion(nodos, 1, 80.0f, 40.0f, 1.0f) == 0,
              "Cualquier Estado nunca puede ser destino");
    VERIFICAR(buscarDestinoTransicion(nodos, 1, 750.0f, 400.0f, 1.0f) == 0,
              "punto lejano devuelve 0");

    // 3. Anti-solapamiento automatico: par bidireccional y 3 paralelas.
    GrafoAnimacion g = GrafoAnimacion::crearPorDefecto("Arcos");
    g.estados[0].posX = 100.0f;
    g.estados[0].posY = 200.0f;
    EstadoAnimacion e2;
    e2.id = g.siguienteIdEstado();
    e2.nombre = "Correr";
    e2.posX = 460.0f;
    e2.posY = 200.0f;
    g.estados.push_back(e2);

    TransicionAnimacion tAB;
    tAB.id = 1;
    tAB.desdeId = 1;
    tAB.haciaId = 2;
    TransicionAnimacion tBA;
    tBA.id = 2;
    tBA.desdeId = 2;
    tBA.haciaId = 1;
    g.transiciones.push_back(tAB);
    g.transiciones.push_back(tBA);

    const auto arcosBi =
        calcularGeometriasTransiciones(g, 185.0f, 74.0f, 165.0f, 48.0f);
    VERIFICAR(arcosBi.size() == 2, "calcula geometria de par bidireccional");
    const float distBi = std::hypot(
        arcosBi[0].puntoMedio.x - arcosBi[1].puntoMedio.x,
        arcosBi[0].puntoMedio.y - arcosBi[1].puntoMedio.y);
    VERIFICAR(distBi > 40.0f,
              "transiciones bidireccionales se separan en lados opuestos sin solaparse");

    // Tres paralelas en la misma direccion.
    g.transiciones.clear();
    for (int i = 1; i <= 3; ++i) {
        TransicionAnimacion tp;
        tp.id = i;
        tp.desdeId = 1;
        tp.haciaId = 2;
        g.transiciones.push_back(tp);
    }
    const auto arcosPar =
        calcularGeometriasTransiciones(g, 185.0f, 74.0f, 165.0f, 48.0f);
    VERIFICAR(arcosPar.size() == 3 &&
                  std::fabs(arcosPar[0].puntoMedio.y - arcosPar[1].puntoMedio.y) > 12.0f &&
                  std::fabs(arcosPar[1].puntoMedio.y - arcosPar[2].puntoMedio.y) > 12.0f,
              "tres transiciones paralelas obtienen puntos medios separados");

    // 4. Manipulacion directa 1:1 (calcularOffsetDesdePuntoMedio) y hit por menor distancia.
    const RectNodoAnim rA{1, 100.0f, 200.0f, 285.0f, 274.0f};
    const RectNodoAnim rB{2, 460.0f, 200.0f, 645.0f, 274.0f};
    const Vec2Anim objetivo{370.0f, 95.0f};
    float ox = 0.0f, oy = 0.0f;
    calcularOffsetDesdePuntoMedio(rA, rB, objetivo, ox, oy);
    g.transiciones[0].controlManual = true;
    g.transiciones[0].controlOffsetX = ox;
    g.transiciones[0].controlOffsetY = oy;

    const auto arcosMan =
        calcularGeometriasTransiciones(g, 185.0f, 74.0f, 165.0f, 48.0f);
    const float errMid = std::hypot(arcosMan[0].puntoMedio.x - objetivo.x,
                                    arcosMan[0].puntoMedio.y - objetivo.y);
    VERIFICAR(errMid < 0.5f,
              "calcularOffsetDesdePuntoMedio coloca el punto medio exacto bajo el cursor");
    VERIFICAR(hitTransicionPantalla(arcosMan, 0.0f, 0.0f, 1.0f, objetivo.x,
                                    objetivo.y, 10.0f) == 1,
              "hitTransicionPantalla selecciona la curva mas cercana al cursor");

    // 5. Roundtrip JSON de controlManual + compatibilidad con JSON sin esos campos.
    const std::string rutaJson = (dir / "arcos_manuales.animgraph.json").string();
    std::string err;
    VERIFICAR(guardarGrafoAnimacionAJson(rutaJson, g, err),
              "guarda grafo con control manual de transicion");
    GrafoAnimacion recargado;
    VERIFICAR(cargarGrafoAnimacionDesdeJson(rutaJson, recargado, err),
              "recarga grafo con control manual de transicion");
    VERIFICAR(recargado.transiciones.size() == 3 &&
                  recargado.transiciones[0].controlManual &&
                  std::fabs(recargado.transiciones[0].controlOffsetX - ox) < 1e-3f &&
                  std::fabs(recargado.transiciones[0].controlOffsetY - oy) < 1e-3f &&
                  !recargado.transiciones[1].controlManual,
              "roundtrip JSON conserva controlManual y mantiene automaticas las demas");
}

void probarAislamientoProyectosAnimacionesYSprites(const fs::path& dir) {
    const fs::path proj2D = dir / "Proyecto2D" / "srcProyecto2D";
    const fs::path proj3D = dir / "Proyecto3D" / "srcProyecto3D";
    fs::create_directories(proj2D / "Animaciones");
    fs::create_directories(proj2D / "Sprites");
    fs::create_directories(proj3D / "Animaciones");
    fs::create_directories(proj3D / "Sprites");

    const std::string grafo2D = (proj2D / "Animaciones" / "heroe2d.animgraph.json").string();
    const std::string grafo3D = (proj3D / "Animaciones" / "personaje3d.animgraph.json").string();
    std::string err;
    VERIFICAR(guardarGrafoAnimacionAJson(
                  grafo2D, GrafoAnimacion::crearPorDefecto("Heroe2D"), err),
              "crea diagrama de proyecto 2D");
    VERIFICAR(guardarGrafoAnimacionAJson(
                  grafo3D, GrafoAnimacion::crearPorDefecto("Personaje3D"), err),
              "crea diagrama de proyecto 3D");

    const std::string png2D = (proj2D / "Sprites" / "sprite2d.png").string();
    const std::string png3D = (proj3D / "Sprites" / "textura3d.png").string();
    LienzoSprite lienzo;
    lienzo.crearNuevo(4, 4, {255, 0, 0, 255});
    VERIFICAR(lienzo.guardarPng(png2D, err), "guarda png de proyecto 2D");
    VERIFICAR(lienzo.guardarPng(png3D, err), "guarda png de proyecto 3D");

    // 1. EditorAnimaciones: cambiar de proyecto 2D a proyecto 3D aisla archivos,
    //    limpia diagrama abierto y adopta tipo inicial Esqueletico 3D.
    EditorAnimaciones edAnim;
    edAnim.configurarProyecto(proj2D.string(), DimensionProyecto::DosD);
    VERIFICAR(edAnim.archivosGrafoProyecto().size() == 1 &&
                  edAnim.archivosGrafoProyecto()[0] == grafo2D,
              "EditorAnimaciones lista solo grafos del proyecto 2D");
    VERIFICAR(!edAnim.grafoActual().estados.empty() &&
                  edAnim.grafoActual().estados[0].tipo ==
                      TipoEstadoAnimacion::Sprite2D,
              "en proyecto 2D el estado inicial por defecto es Sprite2D");
    VERIFICAR(edAnim.abrirArchivo(grafo2D) && edAnim.rutaAbierta() == grafo2D,
              "abre grafo del proyecto 2D");

    edAnim.configurarProyecto(proj3D.string(), DimensionProyecto::TresD);
    VERIFICAR(edAnim.rutaAbierta().empty() && !edAnim.tieneCambiosSinGuardar(),
              "cambiar a proyecto 3D limpia el grafo abierto del proyecto 2D");
    VERIFICAR(edAnim.archivosGrafoProyecto().size() == 1 &&
                  edAnim.archivosGrafoProyecto()[0] == grafo3D,
              "EditorAnimaciones en proyecto 3D no muestra archivos del proyecto 2D");
    VERIFICAR(!edAnim.grafoActual().estados.empty() &&
                  edAnim.grafoActual().estados[0].tipo ==
                      TipoEstadoAnimacion::Esqueletico,
              "en proyecto 3D el estado inicial por defecto es Esqueletico");

    // 2. EditorSprites: cambiar de proyecto aisla archivos PNG y lienzo abierto.
    EditorSprites edSprites;
    edSprites.configurarProyecto(proj2D.string());
    VERIFICAR(edSprites.archivosProyecto().size() == 1 &&
                  edSprites.archivosProyecto()[0] == png2D,
              "EditorSprites lista solo sprites del proyecto 2D");
    VERIFICAR(edSprites.abrirArchivo(png2D) && edSprites.rutaAbierta() == png2D,
              "abre sprite del proyecto 2D");

    edSprites.configurarProyecto(proj3D.string());
    VERIFICAR(edSprites.rutaAbierta().empty() && !edSprites.tieneCambiosSinGuardar(),
              "cambiar a proyecto 3D limpia el sprite abierto del proyecto 2D");
    VERIFICAR(edSprites.archivosProyecto().size() == 1 &&
                  edSprites.archivosProyecto()[0] == png3D,
              "EditorSprites en proyecto 3D no muestra sprites del proyecto 2D");
}


// Parametros declarados y no declarados, tipos cruzados, nombres repetidos,
// triggers, prioridad entre transiciones y cambios del grafo hechos por el
// editor sobre un grafo referenciado.
void probarMaquinaParametrosYPrioridad() {
    GrafoAnimacion g = GrafoAnimacion::crearPorDefecto("Parametros");
    const int idA = g.estados[0].id;
    auto agregarEstado = [&](const char* nombre) {
        EstadoAnimacion e;
        e.id = g.siguienteIdEstado();
        e.nombre = nombre;
        g.estados.push_back(e);
        return e.id;
    };
    const int idB = agregarEstado("B");
    const int idC = agregarEstado("C");
    const int idD = agregarEstado("D");

    auto agregarParam = [&](const char* nombre, TipoParametroAnimacion tipo,
                            bool b, int i, float f) {
        ParametroAnimacion p;
        p.nombre = nombre;
        p.tipo = tipo;
        p.valorBool = b;
        p.valorInt = i;
        p.valorFloat = f;
        g.parametros.push_back(p);
    };
    agregarParam("vel", TipoParametroAnimacion::Float, false, 0, 1.0f);
    agregarParam("modo", TipoParametroAnimacion::Int, false, 2, 0.0f);
    agregarParam("suelo", TipoParametroAnimacion::Bool, true, 0, 0.0f);
    agregarParam("saltar", TipoParametroAnimacion::Trigger, false, 0, 0.0f);
    // Nombre repetido: el primero decide el tipo y el valor por defecto.
    agregarParam("dup", TipoParametroAnimacion::Bool, true, 0, 0.0f);
    agregarParam("dup", TipoParametroAnimacion::Int, false, 7, 0.0f);

    auto agregarTransicion = [&](int desde, int hacia, float blend,
                                 std::vector<CondicionTransicionAnim> conds,
                                 bool esperarFin = false) {
        TransicionAnimacion t;
        t.id = g.siguienteIdTransicion();
        t.desdeId = desde;
        t.haciaId = hacia;
        t.duracionBlend = blend;
        t.esperarFinClip = esperarFin;
        t.condiciones = std::move(conds);
        g.transiciones.push_back(t);
    };
    agregarTransicion(idA, idB, 0.1f, {{"modo", OperadorCondicionAnim::Igual, 0.0f, 3}});
    agregarTransicion(idA, idC, 0.2f, {{"noDeclarado", OperadorCondicionAnim::EsTrue, 0.0f, 0}});
    agregarTransicion(kIdCualquierEstado, idD, 0.3f,
                      {{"saltar", OperadorCondicionAnim::Disparado, 0.0f, 0}});
    agregarTransicion(idA, idD, 0.4f,
                      {{"vel", OperadorCondicionAnim::Mayor, 2.0f, 0},
                       {"suelo", OperadorCondicionAnim::EsTrue, 0.0f, 0}});
    agregarTransicion(kIdCualquierEstado, idA, 0.5f,
                      {{"suelo", OperadorCondicionAnim::EsFalse, 0.0f, 0}});
    agregarTransicion(idB, idA, 0.6f, {}, true);
    agregarTransicion(idC, idA, 0.7f, {{"dup", OperadorCondicionAnim::Igual, 0.0f, 1}});
    agregarTransicion(idD, idA, 0.8f,
                      {{"otroNoDeclarado", OperadorCondicionAnim::Mayor, 0.5f, 0}});
    agregarTransicion(idB, idC, 0.9f,
                      {{"triggerNoDeclarado", OperadorCondicionAnim::Disparado, 0.0f, 0}});

    MaquinaEstadosAnimacion m;
    m.reiniciarConGrafo(&g);
    VERIFICAR(m.estadoActualId() == idA, "la maquina arranca en el estado inicial");
    VERIFICAR(!m.evaluarTransiciones(false), "sin cambios de parametros no hay transicion");
    VERIFICAR(m.getInt("modo") == 2 && m.getFloat("vel") == 1.0f && m.getBool("suelo") &&
                  m.getBool("noDeclarado", true) && m.getInt("dup") == 7 &&
                  m.getBool("dup") && m.getFloat("dup", 9.0f) == 9.0f,
              "los valores iniciales salen de los parametros declarados por tipo");

    // Tipos cruzados: un entero no cambia el flotante del mismo nombre.
    m.setInt("vel", 100);
    m.setFloat("modo", 3.0f);
    m.setFloat("vel", std::numeric_limits<float>::quiet_NaN());
    VERIFICAR(!m.evaluarTransiciones(false) && m.getFloat("vel") == 1.0f &&
                  m.getInt("vel") == 100,
              "cada tipo de valor es independiente y setFloat ignora NaN");

    float blend = -1.0f;
    m.setFloat("vel", 3.0f);
    VERIFICAR(m.evaluarTransiciones(false, &blend) && m.estadoActualId() == idD &&
                  std::fabs(blend - 0.4f) < 1e-6f,
              "una transicion del estado actual gana a las de Cualquier Estado");

    VERIFICAR(!m.evaluarTransiciones(false), "un parametro no declarado vale su defecto");
    m.setFloat("otroNoDeclarado", 0.7f);
    VERIFICAR(m.evaluarTransiciones(false) && m.estadoActualId() == idA,
              "una condicion sobre un parametro no declarado usa su valor vivo");
    m.setFloat("vel", 1.0f);

    m.setBool("noDeclarado", true);
    m.dispararTrigger("saltar");
    VERIFICAR(m.evaluarTransiciones(false) && m.estadoActualId() == idC,
              "las transiciones del estado actual se prueban en el orden del grafo");
    VERIFICAR(m.evaluarTransiciones(false) && m.estadoActualId() == idA,
              "con un nombre repetido manda el tipo del primer parametro");
    m.setBool("noDeclarado", false);
    m.setBool("dup", false);
    blend = -1.0f;
    VERIFICAR(m.evaluarTransiciones(false, &blend) && m.estadoActualId() == idD &&
                  std::fabs(blend - 0.3f) < 1e-6f,
              "el trigger pendiente dispara la transicion desde Cualquier Estado");
    m.setFloat("otroNoDeclarado", 0.0f);
    VERIFICAR(!m.evaluarTransiciones(false) && m.estadoActualId() == idD,
              "el trigger se consume al disparar");
    m.setFloat("otroNoDeclarado", 1.0f);
    VERIFICAR(m.evaluarTransiciones(false) && m.estadoActualId() == idA, "vuelve a A");

    m.setFloat("vel", 1.0f);
    m.dispararTrigger("saltar");
    m.limpiarTriggers();
    VERIFICAR(!m.evaluarTransiciones(false), "limpiarTriggers apaga los triggers");

    m.setBool("suelo", false);
    VERIFICAR(!m.evaluarTransiciones(false),
              "Cualquier Estado no vuelve a entrar al estado actual");
    m.setBool("suelo", true);

    m.setInt("modo", 3);
    VERIFICAR(m.evaluarTransiciones(false) && m.estadoActualId() == idB, "A -> B por modo");
    m.setInt("modo", 2);
    VERIFICAR(!m.evaluarTransiciones(false), "sin condiciones espera el fin del clip");
    m.dispararTrigger("triggerNoDeclarado");
    VERIFICAR(m.evaluarTransiciones(false) && m.estadoActualId() == idC,
              "un trigger no declarado dispara la transicion");
    m.setBool("dup", true);
    VERIFICAR(m.evaluarTransiciones(false) && m.estadoActualId() == idA, "C -> A");
    m.setInt("modo", 3);
    VERIFICAR(m.evaluarTransiciones(false) && m.estadoActualId() == idB, "A -> B otra vez");
    VERIFICAR(!m.evaluarTransiciones(false), "el trigger no declarado se consumio al disparar");
    m.dispararTrigger("triggerNoDeclarado");
    m.limpiarTriggers();
    blend = -1.0f;
    VERIFICAR(m.evaluarTransiciones(true, &blend) && m.estadoActualId() == idA &&
                  std::fabs(blend - 0.6f) < 1e-6f,
              "al terminar el clip dispara la transicion sin condiciones");

    // El editor modifica el grafo referenciado y avisa con actualizarReferenciaGrafo.
    m.setInt("modo", 2);
    g.transiciones[0].condiciones[0].parametro = "vel";
    g.transiciones[0].condiciones[0].umbralFloat = 1.0f;
    m.actualizarReferenciaGrafo(&g);
    VERIFICAR(m.evaluarTransiciones(false) && m.estadoActualId() == idB,
              "tras editar una condicion se evalua con el parametro nuevo");
    agregarParam("nuevo", TipoParametroAnimacion::Int, false, 5, 0.0f);
    agregarTransicion(idB, idD, 0.25f, {{"nuevo", OperadorCondicionAnim::Igual, 0.0f, 5}});
    m.actualizarReferenciaGrafo(&g);
    VERIFICAR(m.evaluarTransiciones(false) && m.estadoActualId() == idD,
              "un parametro agregado por el editor usa su valor declarado");
    g.transiciones[7].desdeId = idB;
    m.actualizarReferenciaGrafo(&g);
    m.setFloat("otroNoDeclarado", 1.0f);
    VERIFICAR(!m.evaluarTransiciones(false) && m.estadoActualId() == idD,
              "una transicion que el editor movio a otro estado deja de salir del actual");
    g.estados.erase(g.estados.begin() + 3);
    m.actualizarReferenciaGrafo(&g);
    VERIFICAR(m.estadoActualId() == idA,
              "si el editor borra el estado actual la maquina vuelve al inicial");
}


// Maquina de referencia con los valores en mapas por nombre y busquedas
// lineales en el grafo, para comparar con MaquinaEstadosAnimacion.
class MaquinaReferencia {
public:
    void reiniciar(const GrafoAnimacion* g) {
        grafo_ = g;
        bools_.clear();
        ints_.clear();
        floats_.clear();
        triggers_.clear();
        estado_ = 0;
        for (const auto& p : g->parametros) {
            switch (p.tipo) {
                case TipoParametroAnimacion::Bool: bools_[p.nombre] = p.valorBool; break;
                case TipoParametroAnimacion::Int: ints_[p.nombre] = p.valorInt; break;
                case TipoParametroAnimacion::Float: floats_[p.nombre] = p.valorFloat; break;
                case TipoParametroAnimacion::Trigger: triggers_[p.nombre] = false; break;
            }
        }
        if (const EstadoAnimacion* ini = g->estadoInicial()) estado_ = ini->id;
    }
    void setBool(const std::string& n, bool v) { bools_[n] = v; }
    void setInt(const std::string& n, int v) { ints_[n] = v; }
    void setFloat(const std::string& n, float v) {
        if (std::isfinite(v)) floats_[n] = v;
    }
    void disparar(const std::string& n) { triggers_[n] = true; }
    void limpiar() {
        for (auto& kv : triggers_) kv.second = false;
    }
    int estado() const { return estado_; }
    bool evaluar(bool fin, float* blend) {
        if (!grafo_ || estado_ <= 0) return false;
        auto probar = [&](const TransicionAnimacion& tr) {
            if (tr.haciaId <= 0 || !grafo_->buscarEstado(tr.haciaId)) return false;
            if (tr.desdeId == kIdCualquierEstado && tr.haciaId == estado_) return false;
            if (tr.esperarFinClip && !fin) return false;
            if (tr.condiciones.empty() && !tr.esperarFinClip) return false;
            for (const auto& c : tr.condiciones)
                if (!cumple(c)) return false;
            for (const auto& c : tr.condiciones)
                if (c.operador == OperadorCondicionAnim::Disparado) triggers_[c.parametro] = false;
            estado_ = tr.haciaId;
            if (blend) *blend = tr.duracionBlend;
            return true;
        };
        for (const auto& tr : grafo_->transiciones)
            if (tr.desdeId == estado_ && probar(tr)) return true;
        for (const auto& tr : grafo_->transiciones)
            if (tr.desdeId == kIdCualquierEstado && probar(tr)) return true;
        return false;
    }

private:
    template <class M, class T>
    static T leer(const M& m, const std::string& n, T def) {
        const auto it = m.find(n);
        return it != m.end() ? it->second : def;
    }
    bool cumple(const CondicionTransicionAnim& c) const {
        const ParametroAnimacion* p = grafo_->buscarParametro(c.parametro);
        const TipoParametroAnimacion tipo = p ? p->tipo : TipoParametroAnimacion::Bool;
        const bool b = leer(bools_, c.parametro, p ? p->valorBool : false);
        const int i = leer(ints_, c.parametro, p ? p->valorInt : 0);
        const float f = leer(floats_, c.parametro, p ? p->valorFloat : 0.0f);
        switch (c.operador) {
            case OperadorCondicionAnim::EsTrue: return b;
            case OperadorCondicionAnim::EsFalse: return !b;
            case OperadorCondicionAnim::Disparado: return leer(triggers_, c.parametro, false);
            case OperadorCondicionAnim::Igual:
                if (tipo == TipoParametroAnimacion::Int) return i == c.umbralInt;
                if (tipo == TipoParametroAnimacion::Bool) return b == (c.umbralInt != 0);
                return std::fabs(f - c.umbralFloat) <= 1e-4f;
            case OperadorCondicionAnim::Distinto:
                if (tipo == TipoParametroAnimacion::Int) return i != c.umbralInt;
                if (tipo == TipoParametroAnimacion::Bool) return b != (c.umbralInt != 0);
                return std::fabs(f - c.umbralFloat) > 1e-4f;
            case OperadorCondicionAnim::Mayor:
                return tipo == TipoParametroAnimacion::Int ? i > c.umbralInt : f > c.umbralFloat;
            case OperadorCondicionAnim::MayorIgual:
                return tipo == TipoParametroAnimacion::Int ? i >= c.umbralInt : f >= c.umbralFloat;
            case OperadorCondicionAnim::Menor:
                return tipo == TipoParametroAnimacion::Int ? i < c.umbralInt : f < c.umbralFloat;
            case OperadorCondicionAnim::MenorIgual:
                return tipo == TipoParametroAnimacion::Int ? i <= c.umbralInt : f <= c.umbralFloat;
        }
        return false;
    }
    const GrafoAnimacion* grafo_ = nullptr;
    int estado_ = 0;
    std::unordered_map<std::string, bool> bools_;
    std::unordered_map<std::string, int> ints_;
    std::unordered_map<std::string, float> floats_;
    std::unordered_map<std::string, bool> triggers_;
};

// Grafos y secuencias de operaciones al azar: la maquina con indices
// resueltos pasa por los mismos estados y blends que la de referencia,
// tambien cuando el grafo cambia en el lugar y se invalida.
void probarMaquinaContraReferencia() {
    unsigned semilla = 4242u;
    auto azar = [&](int n) {
        semilla = semilla * 1664525u + 1013904223u;
        return static_cast<int>((semilla >> 8) % static_cast<unsigned>(n));
    };
    const char* nombres[] = {"vel", "modo", "suelo", "saltar", "x", "dup", "libre"};
    auto condicionAzar = [&]() {
        CondicionTransicionAnim c;
        c.parametro = nombres[azar(7)];
        c.operador = static_cast<OperadorCondicionAnim>(azar(9));
        c.umbralInt = azar(4) - 1;
        c.umbralFloat = static_cast<float>(azar(5)) * 0.5f;
        return c;
    };
    int pasos = 0;
    int discrepancias = 0;
    for (int caso = 0; caso < 40; ++caso) {
        GrafoAnimacion g = GrafoAnimacion::crearPorDefecto("Azar");
        const int numEstados = 2 + azar(5);
        for (int i = 1; i < numEstados; ++i) {
            EstadoAnimacion e;
            e.id = g.siguienteIdEstado();
            g.estados.push_back(e);
        }
        const int numParams = azar(7);
        for (int i = 0; i < numParams; ++i) {
            ParametroAnimacion p;
            p.nombre = nombres[azar(6)];
            p.tipo = static_cast<TipoParametroAnimacion>(azar(4));
            p.valorBool = azar(2) == 1;
            p.valorInt = azar(4) - 1;
            p.valorFloat = static_cast<float>(azar(5)) * 0.5f;
            g.parametros.push_back(p);
        }
        const int numTr = 1 + azar(12);
        for (int i = 0; i < numTr; ++i) {
            TransicionAnimacion t;
            t.id = g.siguienteIdTransicion();
            t.desdeId = azar(4) == 0 ? kIdCualquierEstado : 1 + azar(numEstados + 1);
            t.haciaId = azar(numEstados + 1);
            t.esperarFinClip = azar(4) == 0;
            t.duracionBlend = static_cast<float>(i) * 0.01f;
            const int numCond = azar(4);
            for (int c = 0; c < numCond; ++c) t.condiciones.push_back(condicionAzar());
            g.transiciones.push_back(t);
        }
        MaquinaEstadosAnimacion m;
        MaquinaReferencia ref;
        m.reiniciarConGrafo(&g);
        ref.reiniciar(&g);
        for (int paso = 0; paso < 60; ++paso) {
            const std::string n = nombres[azar(7)];
            switch (azar(8)) {
                case 0: {
                    const bool v = azar(2) == 1;
                    m.setBool(n, v);
                    ref.setBool(n, v);
                    break;
                }
                case 1: {
                    const int v = azar(4) - 1;
                    m.setInt(n, v);
                    ref.setInt(n, v);
                    break;
                }
                case 2: {
                    const float v = static_cast<float>(azar(5)) * 0.5f;
                    m.setFloat(n, v);
                    ref.setFloat(n, v);
                    break;
                }
                case 3: m.dispararTrigger(n); ref.disparar(n); break;
                case 4: m.limpiarTriggers(); ref.limpiar(); break;
                case 5: {
                    // El editor cambia el grafo en el lugar y avisa.
                    TransicionAnimacion& t =
                        g.transiciones[static_cast<std::size_t>(azar(numTr))];
                    if (azar(2) == 0 && !t.condiciones.empty())
                        t.condiciones[0].parametro = nombres[azar(7)];
                    else
                        t.desdeId = 1 + azar(numEstados);
                    m.invalidarIndices();
                    break;
                }
                case 6: {
                    // Una condicion agregada en el lugar sin avisar.
                    g.transiciones[static_cast<std::size_t>(azar(numTr))].condiciones.push_back(
                        condicionAzar());
                    break;
                }
                default: break;
            }
            const bool fin = azar(3) == 0;
            float bm = -1.0f;
            float br = -1.0f;
            const bool cm = m.evaluarTransiciones(fin, &bm);
            const bool cr = ref.evaluar(fin, &br);
            ++pasos;
            if (cm != cr || m.estadoActualId() != ref.estado() || bm != br) ++discrepancias;
        }
    }
    VERIFICAR(pasos == 2400 && discrepancias == 0,
              "la maquina con indices resueltos sigue a la de referencia en grafos al azar");
}

}  // namespace

int main() {
    const fs::path dir = crearTempDir("anim_estados_sprites");
    probarGrafoAnimacionYMaquina(dir);
    probarMaquinaParametrosYPrioridad();
    probarMaquinaContraReferencia();
    probarAnimadoresSerializacionYOrden(dir);
    probarLienzoSpriteYPng(dir);
    probarInvalidacionTexturasYArbol();
    probarExploradorSpritesDatos(dir);
    probarConfirmacionNuevoAnimaciones(dir);
    probarToleranciaConexionYArcosManuales(dir);
    probarAislamientoProyectosAnimacionesYSprites(dir);

    std::error_code ec;
    fs::remove_all(dir, ec);

    if (fallos == 0) {
        std::cout << "[OK] Todas las pruebas de animaciones, estados, sprites y arbol pasaron.\n";
        return 0;
    }
    std::cerr << "[ERROR] Fallos totales: " << fallos << "\n";
    return 1;
}
