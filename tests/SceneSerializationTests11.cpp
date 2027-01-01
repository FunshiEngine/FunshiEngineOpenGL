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
#include "../FunshiEngineGL/src/Configuracion/ProjectPaths.h"
#include <cstdlib>
#include "../FunshiEngineGL/src/Comandos/Componentes/AgregarComponenteComando.h"
#include "../FunshiEngineGL/src/Comandos/Objetos/BorrarObjetoComando.h"
#include "../FunshiEngineGL/src/Comandos/Objetos/CrearObjetoComando.h"
#include "../FunshiEngineGL/src/GUI/Escenas/PanelEscenas.h"
#include "../FunshiEngineGL/src/GUI/SceneGUI/MenuCrearInterfaz.h"
#include "../FunshiEngineGL/src/Objetos/ClonadorObjetos.h"
#include <ImGuiColorTextEdit/TextEditor.h>
#include "../FunshiEngineGL/src/Objetos/Componentes/Audio/AudioSource.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Audio/Musica.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Colliders/MallaCollider.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Efectos/AnimadorEsqueletico.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Efectos/EmisorParticulas.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Efectos/SocketHueso.h"
#include "../FunshiEngineGL/src/Navegacion/NavGrid2D.h"
#include "../FunshiEngineGL/src/Input/InputScripts.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Escena/Grid.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Escena/Light.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Render/SpriteRenderer.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Scripting/Script.h"
#include "../FunshiEngineGL/src/Iluminacion/LightSystem.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Escena/PropiedadesEscena.h"
#include "../FunshiEngineGL/src/Scenes/Editor/HerramientaCanvas.h"
#include "../FunshiEngineGL/src/Scenes/Editor/RastreadorCambiosEscena.h"
#include "../FunshiEngineGL/src/Scenes/Editor/SeleccionMultiple.h"
#include "../FunshiEngineGL/src/Scenes/Juego/AplicadorPropiedadesEscena.h"
#include "../FunshiEngineGL/src/Scenes/Juego/CapaInterfazJuego.h"
#include "../FunshiEngineGL/src/Scenes/Juego/CompiladorScriptsEscena.h"
#include "../FunshiEngineGL/src/Rendering/Backend/IRenderBackend.h"
#include "../FunshiEngineGL/src/Scenes/Juego/GestorCamarasEscena.h"
#include "../FunshiEngineGL/src/Scenes/Juego/RecolectorCanvas.h"

#include <cstdint>

// Las escenas viejas pueden traer un bloque de la interfaz nativa anterior.
// Este componente de prueba escribe ese mismo formato con su mismo nombre de
// tipo para comprobar que la carga lo salta sin desalinear lo que sigue.
class UIComponent : public Component {
protected:
    void serializeComponent(std::ostream* file) override {
        const std::size_t marca = 0x55494A31u;
        const std::uint8_t version = 3, activo = 1;
        const float z = 2.0f;
        const std::string bloque(37, 'x');
        const std::size_t tamano = bloque.size();
        file->write(reinterpret_cast<const char*>(&marca), sizeof(marca));
        file->write(reinterpret_cast<const char*>(&version), sizeof(version));
        file->write(reinterpret_cast<const char*>(&activo), sizeof(activo));
        file->write(reinterpret_cast<const char*>(&z), sizeof(z));
        file->write(reinterpret_cast<const char*>(&tamano), sizeof(tamano));
        file->write(bloque.data(), static_cast<std::streamsize>(tamano));
    }
    void deserializeComponent(std::istream*) override {}
};

namespace {

struct CarpetaCanvas {
    TempPruebas::CarpetaPrueba carpeta;
    std::string prefijo;
    std::string pathTxt;
    std::string semiPath;

    explicit CarpetaCanvas(const char* nombre) : carpeta(nombre) {
        const fs::path base = carpeta.ruta();
        std::error_code ec;
        fs::create_directories(base / "Scene", ec);
        prefijo = (base / "Scene").string();
        pathTxt = (base / "SceneBBDDObjetos.txt").string();
        semiPath = (base / "Scene").string() + "/";
    }
};

GameObject* buscarPorNombre(Entity* nodo, const std::string& nombre) {
    auto* objeto = dynamic_cast<GameObject*>(nodo);
    if (objeto && nombre == objeto->inputName) return objeto;
    for (Entity* hijo : nodo->getChildEntities())
        if (GameObject* encontrado = buscarPorNombre(hijo, nombre)) return encontrado;
    return nullptr;
}

GameObject* crearHijo(EditorController& editor, GameObject* padre, const char* nombre) {
    auto obj = GameObjectFactory::createSimpleObject(padre, nombre);
    return editor.createGameObject(std::move(obj), padre);
}

} // namespace

// --- El Canvas y sus elementos se guardan y se recargan ----------------------
void canvasSobreviveElGuardado() {
    CarpetaCanvas dir("funshi_canvas_escena");
    {
        SceneRegistry registry;
        EventBus events;
        AssetManager assets;
        EditorController editor(&registry, nullptr, &events, &assets);
        SceneSerializer serializer(&registry, &editor, &assets);

        GameObject* hud = crearHijo(editor, registry.getRoot(), "HUD");
        auto canvas = std::make_unique<Canvas>();
        canvas->datos().orden = 4;
        canvas->datos().modoEscalado = 0;
        canvas->datos().factorFijo = 1.5f;
        hud->addComponent(std::move(canvas));

        GameObject* fondo = crearHijo(editor, hud, "Fondo");
        auto rect = std::make_unique<RectTransformUI>();
        rect->datos().anclaMin[0] = 0.0f;
        rect->datos().anclaMax[0] = 1.0f;
        rect->datos().posicion[1] = 12.0f;
        rect->datos().tamano[0] = 300.0f;
        fondo->addComponent(std::move(rect));
        auto panel = std::make_unique<PanelUI>();
        panel->datos().color[2] = 0.75f;
        panel->datos().bloqueaRaton = false;
        fondo->addComponent(std::move(panel));

        GameObject* icono = crearHijo(editor, fondo, "Icono");
        icono->addComponent(std::make_unique<RectTransformUI>());
        auto imagen = std::make_unique<ImagenUI>();
        imagen->datos().rutaTextura = "UI/corazon.png";
        icono->addComponent(std::move(imagen));

        GameObject* titulo = crearHijo(editor, fondo, "Titulo");
        titulo->addComponent(std::make_unique<RectTransformUI>());
        auto texto = std::make_unique<TextoUI>();
        texto->datos().texto = "Vida: 3";
        texto->datos().tamanoFuente = 32.0f;
        texto->datos().alineacion = 2;
        texto->datos().ajustarLinea = true;
        titulo->addComponent(std::move(texto));

        GameObject* jugar = crearHijo(editor, hud, "Jugar");
        jugar->addComponent(std::make_unique<RectTransformUI>());
        auto boton = std::make_unique<BotonUI>();
        boton->datos().interactivo = false;
        boton->datos().colorSobre[0] = 0.9f;
        jugar->addComponent(std::move(boton));

        GameObject* viejo = crearHijo(editor, registry.getRoot(), "Viejo");
        viejo->addComponent(std::make_unique<UIComponent>());
        auto despues = std::make_unique<Canvas>();
        despues->datos().orden = 7;
        viejo->addComponent(std::move(despues));

        serializer.save(dir.prefijo);
    }

    SceneRegistry registry;
    EventBus events;
    AssetManager assets;
    EditorController editor(&registry, nullptr, &events, &assets);
    SceneSerializer serializer(&registry, &editor, &assets);
    serializer.load(dir.pathTxt, dir.semiPath);

    GameObject* hud = buscarPorNombre(registry.getRoot(), "HUD");
    GameObject* fondo = buscarPorNombre(registry.getRoot(), "Fondo");
    GameObject* icono = buscarPorNombre(registry.getRoot(), "Icono");
    GameObject* titulo = buscarPorNombre(registry.getRoot(), "Titulo");
    GameObject* jugar = buscarPorNombre(registry.getRoot(), "Jugar");
    CHECK(hud && fondo && icono && titulo && jugar, "los objetos del Canvas se recargan");
    if (!(hud && fondo && icono && titulo && jugar)) return;
    CHECK(fondo->getParentEntity() == hud && icono->getParentEntity() == fondo &&
              titulo->getParentEntity() == fondo && jugar->getParentEntity() == hud,
          "la jerarquia del Canvas se conserva");

    auto* canvas = hud->getComponent<Canvas>();
    CHECK(canvas && canvas->datos().orden == 4 && canvas->datos().modoEscalado == 0 &&
              std::abs(canvas->datos().factorFijo - 1.5f) < 1e-5f,
          "el Canvas recarga orden y escalado");

    auto* rect = fondo->getComponent<RectTransformUI>();
    CHECK(rect && rect->datos().anclaMin[0] == 0.0f && rect->datos().anclaMax[0] == 1.0f &&
              rect->datos().posicion[1] == 12.0f && rect->datos().tamano[0] == 300.0f,
          "el RectTransformUI recarga anclas, posicion y tamano");
    auto* panel = fondo->getComponent<PanelUI>();
    CHECK(panel && std::abs(panel->datos().color[2] - 0.75f) < 1e-5f &&
              !panel->datos().bloqueaRaton,
          "el PanelUI recarga color y bloqueo del raton");

    auto* imagen = icono->getComponent<ImagenUI>();
    CHECK(imagen && imagen->datos().rutaTextura == "UI/corazon.png",
          "la ImagenUI recarga su textura");

    auto* texto = titulo->getComponent<TextoUI>();
    CHECK(texto && texto->datos().texto == "Vida: 3" &&
              texto->datos().tamanoFuente == 32.0f && texto->datos().alineacion == 2 &&
              texto->datos().ajustarLinea,
          "el TextoUI recarga texto, tamano, alineacion y ajuste");

    auto* boton = jugar->getComponent<BotonUI>();
    CHECK(boton && !boton->datos().interactivo &&
              std::abs(boton->datos().colorSobre[0] - 0.9f) < 1e-5f,
          "el BotonUI recarga interactivo y colores");

    GameObject* viejo = buscarPorNombre(registry.getRoot(), "Viejo");
    auto* despues = viejo ? viejo->getComponent<Canvas>() : nullptr;
    CHECK(despues && despues->datos().orden == 7,
          "el bloque de la interfaz nativa anterior se salta y lo que sigue se lee bien");
}

// --- #7: Cada objeto tiene un unico Transform (incluidas las camaras) --------
void transformUnicoPorObjeto() {
    auto contarTransforms = [](GameObject* obj) -> int {
        int cuenta = 0;
        if (!obj || !obj->getComponents() || obj->getComponents()->isEmpty()) return 0;
        auto* lista = obj->getComponents();
        for (auto* p = lista->first(); p != nullptr;
             p = (p != lista->last()) ? lista->next(p) : nullptr) {
            if (dynamic_cast<Transform*>(p->getElement())) ++cuenta;
        }
        return cuenta;
    };

    auto obj = GameObjectFactory::createSimpleObject(nullptr, "CamaraPrueba");
    CHECK(contarTransforms(obj.get()) == 1,
          "un SimpleObject nace con exactamente un Transform");

    Transform* original = obj->getComponent<Transform>();
    if (original) original->setTranslatef(1.0f, 2.0f, 3.0f);

    // Intentar agregar un segundo Transform debe ser ignorado sin alterar el original.
    auto duplicado = std::make_unique<Transform>();
    duplicado->setTranslatef(99.0f, 99.0f, 99.0f);
    obj->addComponent(std::move(duplicado));

    CHECK(contarTransforms(obj.get()) == 1,
          "Entity::addComponent rechaza un segundo Transform");
    CHECK(obj->getComponent<Transform>() == original &&
              original && original->getTranslatef()[0] == 1.0f &&
              original->getTranslatef()[1] == 2.0f &&
              original->getTranslatef()[2] == 3.0f,
          "el Transform original se conserva intacto tras rechazar un duplicado");

    // Agregar CameraComponent reutilizando el Transform no duplica el Transform.
    obj->addComponent(std::make_unique<CameraComponent>());
    CHECK(contarTransforms(obj.get()) == 1 && obj->getComponent<CameraComponent>() != nullptr,
          "una camara conserva un unico Transform");

    // Otros componentes repetibles (como Script) siguen pudiendo agregarse varias veces.
    obj->addComponent(std::make_unique<Script>());
    obj->addComponent(std::make_unique<Script>());
    int scripts = 0;
    auto* lista = obj->getComponents();
    for (auto* p = lista->first(); p != nullptr;
         p = (p != lista->last()) ? lista->next(p) : nullptr) {
        if (dynamic_cast<Script*>(p->getElement())) ++scripts;
    }
    CHECK(scripts == 2,
          "la guarda de Transform unico no impide componentes repetibles como Script");
}

// --- #11: Reutilizacion de IDs liberados en SceneRegistry --------------------
void reutilizacionDeIdsLiberados() {
    SceneRegistry registry;
    GameObject* raiz = registry.getRoot();
    GameObject* a = registry.createObject(GameObjectFactory::createSimpleObject(raiz, "A"), raiz);
    GameObject* b = registry.createObject(GameObjectFactory::createSimpleObject(raiz, "B"), raiz);
    GameObject* c = registry.createObject(GameObjectFactory::createSimpleObject(raiz, "C"), raiz);
    GameObject* d = registry.createObject(GameObjectFactory::createSimpleObject(raiz, "D"), raiz);
    CHECK(a && b && c && d, "se crean los cuatro objetos iniciales");
    const int idA = a->getId();
    const int idB = b->getId();
    const int idC = c->getId();
    const int idD = d->getId();
    CHECK(idA == 1 && idB == 2 && idC == 3 && idD == 4,
          "los ids iniciales se asignan secuencialmente 1..4");

    // Borrar 3 y luego 2: el siguiente disponible debe ser el menor libre (2).
    CHECK(registry.deleteObject(c), "se borra el objeto 3");
    CHECK(registry.deleteObject(b), "se borra el objeto 2");
    CHECK(registry.siguienteIdDisponible() == 2,
          "siguienteIdDisponible devuelve el menor id libre (2)");

    GameObject* e = registry.createObject(GameObjectFactory::createSimpleObject(raiz, "E"), raiz);
    CHECK(e && e->getId() == 2, "el nuevo objeto reutiliza primero el id 2");
    GameObject* f = registry.createObject(GameObjectFactory::createSimpleObject(raiz, "F"), raiz);
    CHECK(f && f->getId() == 3, "el siguiente reutiliza el id 3");
    GameObject* g = registry.createObject(GameObjectFactory::createSimpleObject(raiz, "G"), raiz);
    CHECK(g && g->getId() == 5, "sin ids libres vuelve a max+1 (5)");

    // Flujo undo: extraer subarbol libera su id; restaurarlo lo reclama sin duplicar.
    auto extraido = registry.takeSubtree(e);
    CHECK(extraido.size() == 1 && registry.siguienteIdDisponible() == 2,
          "takeSubtree libera el id 2 para reutilizacion");
    GameObject* restaurado = registry.restoreSubtree(std::move(extraido), raiz);
    CHECK(restaurado && restaurado->getId() == 2,
          "restoreSubtree recupera el id 2 si nadie lo tomo");
    CHECK(registry.siguienteIdDisponible() == 6,
          "tras restaurar el id 2 ya no queda libre");

    // Colision controlada: si alguien tomo el id mientras estaba fuera, restore
    // reasigna para no duplicar ids vivos.
    auto extraido2 = registry.takeSubtree(restaurado);
    GameObject* intruso = registry.createObject(GameObjectFactory::createSimpleObject(raiz, "Intruso"), raiz);
    CHECK(intruso && intruso->getId() == 2,
          "un objeto nuevo puede reutilizar el id extraido");
    GameObject* restauradoSinChoque = registry.restoreSubtree(std::move(extraido2), raiz);
    CHECK(restauradoSinChoque && restauradoSinChoque->getId() != 2 &&
              restauradoSinChoque->getId() > 0,
          "restoreSubtree reasigna el id si ya estaba ocupado por otro objeto vivo");

    // clear limpia los ids libres.
    registry.clear();
    CHECK(registry.siguienteIdDisponible() == 1,
          "clear vacia los ids libres y vuelve a empezar en 1");
}

// --- #3: Seleccion multiple con Shift en EditorController --------------------
void seleccionMultipleConShift() {
    // Helpers puros de rango y alternancia.
    const std::vector<int> orden = {10, 20, 30, 40, 50};
    const auto rAdelante = SeleccionMultiple::calcularRango(orden, 20, 40);
    CHECK(rAdelante.size() == 3 && rAdelante[0] == 20 && rAdelante[2] == 40,
          "calcularRango hacia adelante incluye ancla y destino");
    const auto rAtras = SeleccionMultiple::calcularRango(orden, 40, 20);
    CHECK(rAtras.size() == 3 && rAtras[0] == 20 && rAtras[2] == 40,
          "calcularRango hacia atras devuelve el rango en orden visible");

    SceneRegistry registry;
    EventBus events;
    AssetManager assets;
    EditorController editor(&registry, nullptr, &events, &assets);
    GameObject* raiz = registry.getRoot();
    GameObject* padre = editor.createGameObject(GameObjectFactory::createSimpleObject(raiz, "Padre"), raiz);
    GameObject* hijo = editor.createGameObject(GameObjectFactory::createSimpleObject(padre, "Hijo"), padre);
    GameObject* hermano = editor.createGameObject(GameObjectFactory::createSimpleObject(raiz, "Hermano"), raiz);

    editor.selectObject(padre);
    editor.agregarASeleccion(hijo);
    editor.agregarASeleccion(hermano);
    CHECK(editor.cantidadSeleccion() == 3 &&
              editor.estaSeleccionado(padre) &&
              editor.estaSeleccionado(hijo) &&
              editor.estaSeleccionado(hermano) &&
              editor.getSelectedObject() == hermano,
          "agregarASeleccion arma seleccion multiple y actualiza el primario");

    // Al operar en lote, el hijo cubierto por su padre seleccionado se filtra.
    const auto raices = editor.seleccionSinDescendientes();
    CHECK(raices.size() == 2 &&
              SeleccionMultiple::contiene(raices, padre) &&
              SeleccionMultiple::contiene(raices, hermano) &&
              !SeleccionMultiple::contiene(raices, hijo),
          "seleccionSinDescendientes omite descendientes ya cubiertos por su ancestro");

    // Alternar quita el objeto y promueve otro a primario.
    editor.alternarSeleccion(hermano);
    CHECK(editor.cantidadSeleccion() == 2 && !editor.estaSeleccionado(hermano) &&
              editor.getSelectedObject() == hijo,
          "alternarSeleccion quita del conjunto y actualiza el primario");

    // Borrar un ancestro limpia tanto el padre como el hijo de la seleccion.
    editor.deleteGameObject(padre);
    CHECK(editor.cantidadSeleccion() == 0 && editor.getSelectedObject() == nullptr,
          "borrar un ancestro depura todo su subarbol de la seleccion multiple");
}

// --- Borrar el Texto hijo de un BotonUI lo quita al instante sin esperar a Play ---
void borrarTextoDeBotonDesapareceAlInstante() {
    SceneRegistry registry;
    EventBus events;
    AssetManager assets;
    EditorController editor(&registry, nullptr, &events, &assets);
    GameObject* raiz = registry.getRoot();

    GameObject* canvasObj = crearHijo(editor, raiz, "Canvas");
    canvasObj->addComponent(std::make_unique<Canvas>());

    GameObject* botonObj = crearHijo(editor, canvasObj, "Boton");
    botonObj->addComponent(std::make_unique<RectTransformUI>());
    botonObj->addComponent(std::make_unique<BotonUI>());

    GameObject* textoObj = crearHijo(editor, botonObj, "Texto");
    textoObj->addComponent(std::make_unique<RectTransformUI>());
    auto textoComp = std::make_unique<TextoUI>();
    textoComp->datos().texto = "Jugar";
    textoObj->addComponent(std::move(textoComp));

    LienzoUI lienzo;
    RecolectorCanvas::construir(*canvasObj, 1280.0f, 720.0f, lienzo);
    CHECK(lienzo.widgets().size() == 2 &&
              lienzo.widgets()[0].tipo == TipoWidgetUI::Boton &&
              lienzo.widgets()[1].tipo == TipoWidgetUI::Etiqueta &&
              lienzo.widgets()[1].texto == "Jugar",
          "antes de borrar, el boton tiene su etiqueta de texto hija");

    // Borrar por el comando real del editor (deja el subarbol vivo en undo).
    editor.getGestorComandos()->ejecutar(
        std::make_unique<BorrarObjetoComando>(&editor, textoObj, &registry));
    CHECK(botonObj->getChildEntities().empty(),
          "al borrar el Texto hijo, se desacopla de inmediato de childEntities del boton");

    RecolectorCanvas::construir(*canvasObj, 1280.0f, 720.0f, lienzo);
    CHECK(lienzo.widgets().size() == 1 &&
              lienzo.widgets()[0].tipo == TipoWidgetUI::Boton,
          "el texto borrado desaparece al instante del Canvas sin necesidad de dar Play");

    // Ctrl+Z lo restaura completo bajo el boton.
    editor.getGestorComandos()->deshacer();
    CHECK(botonObj->getChildEntities().size() == 1,
          "deshacer vuelve a adjuntar el Texto hijo al boton");
    RecolectorCanvas::construir(*canvasObj, 1280.0f, 720.0f, lienzo);
    CHECK(lienzo.widgets().size() == 2 &&
              lienzo.widgets()[1].tipo == TipoWidgetUI::Etiqueta &&
              lienzo.widgets()[1].texto == "Jugar",
          "deshacer restaura inmediatamente el texto del boton");
}

// --- Clonar y asignar un componente arrastrado a otro GameObject -------------
void clonarComponenteParaOtroObjeto() {
    SceneRegistry registry;
    EventBus events;
    AssetManager assets;
    EditorController editor(&registry, nullptr, &events, &assets);
    GameObject* raiz = registry.getRoot();

    GameObject* origen = crearHijo(editor, raiz, "Jugador");
    auto sp = std::make_unique<SpriteRenderer>();
    sp->setTamano(3.5f, 2.25f);
    sp->setTint(0.2f, 0.4f, 0.8f, 0.9f);
    sp->setUvRect(0.25f, 0.0f, 0.5f, 0.5f);
    sp->setFiltroCercano(true);
    SpriteRenderer* spRaw = sp.get();
    origen->addComponent(std::move(sp));

    GameObject* destino = crearHijo(editor, raiz, "Enemigo");
    CHECK(ClonadorObjetos::clonarComponente(origen->getComponent<Transform>(), *destino) ==
              nullptr,
          "clonarComponente no duplica Transform");

    std::unique_ptr<Component> clon =
        ClonadorObjetos::clonarComponente(spRaw, *destino);
    CHECK(clon != nullptr && clon.get() != spRaw,
          "clonarComponente crea una instancia nueva e independiente");
    editor.getGestorComandos()->ejecutar(
        std::make_unique<AgregarComponenteComando>(&editor, destino, std::move(clon),
                                                   &registry));

    SpriteRenderer* spDestino = destino->getComponent<SpriteRenderer>();
    CHECK(spDestino != nullptr && spDestino != spRaw &&
              std::abs(spDestino->getTamano()[0] - 3.5f) < 1e-5f &&
              std::abs(spDestino->getTamano()[1] - 2.25f) < 1e-5f &&
              std::abs(spDestino->getTint()[2] - 0.8f) < 1e-5f &&
              spDestino->getFiltroCercano(),
          "el componente clonado conserva todas sus propiedades en el objeto destino");

    editor.getGestorComandos()->deshacer();
    CHECK(destino->getComponent<SpriteRenderer>() == nullptr,
          "deshacer quita el componente asignado por arrastre");
}

// --- Vista compuesta de escena + interfaces al seleccionar la raiz -----------
void mostrarTodoEnRaizDeEscena() {
    SceneRegistry registry;
    EventBus events;
    AssetManager assets;
    EditorController editor(&registry, nullptr, &events, &assets);
    GameObject* raiz = registry.getRoot();
    GameObject* otro = crearHijo(editor, raiz, "Jugador");

    CHECK(HerramientaCanvas::mostrarTodoEnRaiz(raiz, raiz),
          "seleccionar la raiz de la escena activa la vista compuesta");
    CHECK(!HerramientaCanvas::mostrarTodoEnRaiz(otro, raiz),
          "un objeto hijo no activa la vista compuesta de raiz");
    CHECK(!HerramientaCanvas::mostrarTodoEnRaiz(nullptr, raiz),
          "sin seleccion no activa la vista compuesta");
}

// --- Ctrl+Z de borrado sigue funcionando tras guardar y restaurar snapshot (Play -> Stop) ---
void undoSobreviveGuardarYRestaurarSnapshot() {
    CarpetaCanvas dir("funshi_undo_play_snapshot");
    SceneRegistry registry;
    EventBus events;
    AssetManager assets;
    EditorController editor(&registry, nullptr, &events, &assets);
    SceneSerializer serializer(&registry, &editor, &assets);

    GameObject* raiz = registry.getRoot();
    GameObject* contenedor = crearHijo(editor, raiz, "Contenedor");
    GameObject* borrable = crearHijo(editor, contenedor, "ElementoBorrable");
    const int idContenedor = contenedor->getId();
    const int idBorrable = borrable->getId();

    // 1. El usuario borra un objeto antes de dar Play.
    editor.getGestorComandos()->ejecutar(
        std::make_unique<BorrarObjetoComando>(&editor, borrable, &registry));
    CHECK(registry.getObjectByID(idBorrable) == nullptr &&
              editor.getGestorComandos()->puedeDeshacer(),
          "el objeto queda borrado y el comando vive en el historial de undo");

    // 2. Simula Play -> Stop: guardar snapshot de la escena sin el objeto y
    //    restaurarlo en el mismo registry (con los mismos IDs).
    serializer.save(dir.prefijo);
    serializer.load(dir.pathTxt, dir.semiPath);
    CHECK(registry.getObjectByID(idContenedor) != nullptr &&
              registry.getObjectByID(idBorrable) == nullptr,
          "el snapshot restaurado conserva el contenedor y no tiene el borrado");

    // 3. Ctrl+Z despues de salir de Play debe restaurar el objeto bajo su padre.
    editor.getGestorComandos()->deshacer();
    GameObject* restaurado = registry.getObjectByID(idBorrable);
    GameObject* padreRestaurado = registry.getObjectByID(idContenedor);
    CHECK(restaurado != nullptr && padreRestaurado != nullptr &&
              restaurado->getParentEntity() == padreRestaurado &&
              std::string(restaurado->inputName) == "ElementoBorrable",
          "Ctrl+Z tras Play->Stop restaura el objeto borrado bajo su padre original");
}

// --- Creacion contextual en Jerarquia: padre explicito vs espacio vacio (raiz) ---
void creacionContextualEnJerarquia() {
    SceneRegistry registry;
    EventBus events;
    AssetManager assets;
    EditorController editor(&registry, nullptr, &events, &assets);
    GameObject* raiz = registry.getRoot();

    GameObject* player = crearHijo(editor, raiz, "Player");
    GameObject* hud = MenuCrearInterfaz::crear(
        &editor, &registry, MenuCrearInterfaz::ElementoUI::Canvas, raiz, true);
    CHECK(hud && hud->getParentEntity() == raiz,
          "crear Canvas con padre explicito raiz cuelga directamente de la escena");

    // 1. Con `hud` seleccionado, crear en espacio vacio (padreExplicito = raiz)
    //    NO anida dentro de `hud`: crea un Canvas nuevo directo bajo la raiz.
    editor.selectObject(hud);
    GameObject* textoEnVacio = MenuCrearInterfaz::crear(
        &editor, &registry, MenuCrearInterfaz::ElementoUI::Texto, raiz, true);
    CHECK(textoEnVacio != nullptr &&
              textoEnVacio->getParentEntity() != hud &&
              textoEnVacio->getParentEntity() != nullptr &&
              textoEnVacio->getParentEntity()->getParentEntity() == raiz,
          "click derecho en vacio crea UI bajo la escena aunque otro Canvas este seleccionado");

    // 2. Click derecho sobre `hud` (padreExplicito = hud) anida directamente en `hud`
    //    aunque otro objeto este seleccionado.
    editor.selectObject(player);
    GameObject* textoEnHud = MenuCrearInterfaz::crear(
        &editor, &registry, MenuCrearInterfaz::ElementoUI::Texto, hud, true);
    CHECK(textoEnHud != nullptr && textoEnHud->getParentEntity() == hud,
          "click derecho sobre un Canvas anida el elemento UI directamente como su hijo");

    // 3. Click derecho sobre `player` -> Nuevo objeto simple anida bajo `player`
    //    y se deshace con Ctrl+Z.
    auto cmdSimple = std::make_unique<CrearObjetoComando>(
        &editor, &registry, GameObjectFactory::createSimpleObject(raiz), player);
    const int idEsperado = -1;
    (void)idEsperado;
    CrearObjetoComando* refCmd = cmdSimple.get();
    editor.getGestorComandos()->ejecutar(std::move(cmdSimple));
    GameObject* hijoPlayer = registry.getObjectByID(refCmd->idCreado());
    CHECK(hijoPlayer != nullptr && hijoPlayer->getParentEntity() == player,
          "crear objeto simple sobre otro objeto lo anida automaticamente");

    // 4. Click derecho sobre `player` -> Interfaz > Canvas anida el Canvas bajo `player`.
    GameObject* canvasEnPlayer = MenuCrearInterfaz::crear(
        &editor, &registry, MenuCrearInterfaz::ElementoUI::Canvas, player, true);
    CHECK(canvasEnPlayer != nullptr && canvasEnPlayer->getParentEntity() == player,
          "crear Canvas sobre un objeto lo anida como hijo de ese objeto");
}

// --- Mensajes de consola de scripts se persisten en RegistroDiagnosticos ---
void consolaScriptsPersisteEnRegistro() {
    CarpetaCanvas dir("funshi_consola_scripts");
    const std::filesystem::path logPrevio = RegistroDiagnosticos::global().archivo();
    const std::string proyectoPrevio = RegistroDiagnosticos::global().proyecto();
    RegistroDiagnosticos::global().cambiarArchivo(
        fs::path(dir.prefijo) / "diagnosticos_test.jsonl", "TestProyecto");

    MotorScript::tablaApi()->imprimirConsola("Control Play: Boton pulsado");
    const auto eventos = RegistroDiagnosticos::global().ultimos(10);
    bool encontrado = false;
    for (const EventoDiagnostico& e : eventos) {
        if (e.modulo == "Script" && e.mensaje == "Control Play: Boton pulsado" &&
            e.nivel == NivelDiagnostico::Informacion) {
            encontrado = true;
            break;
        }
    }
    CHECK(encontrado,
          "imprimirConsola registra el mensaje en RegistroDiagnosticos para Consola -> Registro");

    RegistroDiagnosticos::global().cambiarArchivo(logPrevio, proyectoPrevio);
}

// --- Guardar en edicion conserva referencias de objetos y componentes en Script ---
void scriptConservaReferenciasObjetoAlGuardar() {
    CarpetaCanvas dir("funshi_script_refs_save");
    SceneRegistry registry;
    EventBus events;
    AssetManager assets;
    EditorController editor(&registry, nullptr, &events, &assets);
    SceneSerializer serializer(&registry, &editor, &assets);

    GameObject* raiz = registry.getRoot();
    GameObject* boton = crearHijo(editor, raiz, "BotonJugar");
    (void)boton;
    GameObject* menu = crearHijo(editor, raiz, "Menu");
    auto script = std::make_unique<Script>();
    script->setDllPath("/tmp/Menu.java");

    ReflejoScripts::ValorCampo vObj;
    vObj.nombre = "botonJugar";
    vObj.tag = ReflejoScripts::TagTipo::Objeto;
    vObj.contenido = std::string("BotonJugar");

    ReflejoScripts::ValorCampo vComp;
    vComp.nombre = "hud";
    vComp.tag = ReflejoScripts::TagTipo::Componente;
    vComp.contenido = std::string("Gui_Stats");

    script->obtenerValores() = {vObj, vComp};
    menu->addComponent(std::move(script));

    // Guardar sin resolver activo (como ocurre en modo edicion con g_escena=null)
    ReflejoScripts::fijarResolverObjetos({});
    serializer.save(dir.prefijo);

    SceneRegistry recargada;
    EditorController editor2(&recargada, nullptr, &events, &assets);
    SceneSerializer serializer2(&recargada, &editor2, &assets);
    serializer2.load(dir.pathTxt, dir.semiPath);

    GameObject* menu2 = buscarPorNombre(recargada.getRoot(), "Menu");
    Script* script2 = menu2 ? menu2->getComponent<Script>() : nullptr;
    CHECK(script2 && script2->obtenerValores().size() == 2 &&
              script2->obtenerValores()[0].tag == ReflejoScripts::TagTipo::Objeto &&
              script2->obtenerValores()[0].como<std::string>() == "BotonJugar" &&
              script2->obtenerValores()[1].tag == ReflejoScripts::TagTipo::Componente &&
              script2->obtenerValores()[1].como<std::string>() == "Gui_Stats",
          "guardar y recargar en edicion preserva los objetos/componentes asignados por drag&drop en Script");
}

// --- Tabulado automatico en el editor de texto nativo ---
void autoIndentacionEditorTexto() {
    TextEditor ed;
    ed.SetLanguageDefinition(TextEditor::LanguageDefinition::CPlusPlus());
    ed.SetTabSize(4);
    ed.SetText("void f() {}");
    // Cursor justo entre '{' y '}' (columna 10)
    ed.SetCursorPosition(TextEditor::Coordinates(0, 10));
    ed.EnterCharacter('\n', false);
    const std::string dividido = ed.GetText();
    CHECK(dividido == "void f() {\n    \n}\n",
          "Enter entre { y } indenta el bloque y baja el cierre alineado");
    CHECK(ed.GetCursorPosition().mLine == 1 && ed.GetCursorPosition().mColumn == 4,
          "el cursor queda indentado dentro del bloque tras Enter");

    ed.Undo();
    CHECK(ed.GetText() == "void f() {}\n",
          "Ctrl+Z deshace por completo el Enter con auto-indentacion");

    // Escribir '}' en una linea con sangria vacia desindenta un nivel
    ed.SetText("void f() {\n    ");
    ed.SetCursorPosition(TextEditor::Coordinates(1, 4));
    ed.EnterCharacter('}', false);
    CHECK(ed.GetText() == "void f() {\n}\n",
          "escribir } al inicio de una linea indentada desindenta automaticamente");
}

// --- Fisicas de Collider solo con RigidBody activo y persistencia de checkboxes ---
void colliderSoloConRigidBodyYCheckboxes() {
    // 1. Un objeto con RigidBody inactivo (checkbox apagado) NO bloquea a otros
    //    cuerpos ni recibe raycast ni dispara contactos.
    {
        GameObject obstaculo, cae;
        Transform* tObs = obstaculo.getComponent<Transform>();
        Transform* tCae = cae.getComponent<Transform>();
        tObs->setTranslatef(0.0f, 5.0f, 0.0f);
        tCae->setTranslatef(0.0f, 7.0f, 0.0f);

        auto colObs = std::make_unique<CubeCollider>(1.0f, tObs, &obstaculo);
        auto colCae = std::make_unique<EsfereCollider>(0.5f, tCae, &cae);
        Collider* pObs = colObs.get();
        Collider* pCae = colCae.get();
        obstaculo.addComponent(std::move(colObs));
        cae.addComponent(std::move(colCae));

        auto bObs = std::make_unique<RigidBody>(pObs, 0.0f);
        auto bCae = std::make_unique<RigidBody>(pCae, 1.0f);
        RigidBody* rObs = bObs.get();
        RigidBody* rCae = bCae.get();
        rObs->setActivo(false);
        obstaculo.addComponent(std::move(bObs));
        cae.addComponent(std::move(bCae));

        BulletPhysicsAdapter fisica;
        fisica.addRigidBody(rObs);
        fisica.addRigidBody(rCae);

        // Raycast hacia el obstaculo inactivo no debe impactar con el.
        const ResultadoRaycast rayoInactivo =
            fisica.raycast(0.0f, 10.0f, 0.0f, 0.0f, -1.0f, 0.0f, 8.0f, 0xFFFFFFFFu);
        CHECK(rayoInactivo.collider != pObs,
              "un RigidBody desactivado no recibe impactos de raycast");

        // La esfera cae atravesando y=5 sin quedar frenada por el obstaculo inactivo.
        for (int i = 0; i < 60; ++i) fisica.stepSimulation(1.0f / 60.0f);
        btTransform tr;
        rCae->getRigidBody()->getMotionState()->getWorldTransform(tr);
        CHECK(tr.getOrigin().y() < 4.0f,
              "una esfera cae atravesando un collider cuyo RigidBody esta desactivado");
        CHECK(pCae->cantidadContactos() == 0,
              "un RigidBody desactivado no genera contactos");

        // Al reactivar el RigidBody, el obstaculo vuelve al mundo y responde al raycast.
        rObs->setActivo(true);
        const ResultadoRaycast rayoActivo =
            fisica.raycast(0.0f, 10.0f, 0.0f, 0.0f, -1.0f, 0.0f, 8.0f, 0xFFFFFFFFu);
        CHECK(rayoActivo.impacto && rayoActivo.collider == pObs,
              "al reactivar el RigidBody vuelve a participar en la fisica");

        fisica.removeRigidBody(rObs);
        fisica.removeRigidBody(rCae);
    }

    // 2. Roundtrip completo de checkboxes en componentes (RigidBody, Collider,
    //    Transform, CameraComponent, SpriteRenderer).
    {
        CarpetaCanvas dir("funshi_checkboxes_roundtrip");
        {
            SceneRegistry reg;
            EventBus ev;
            AssetManager assets;
            EditorController editor(&reg, nullptr, &ev, &assets);
            SceneSerializer ser(&reg, &editor, &assets);

            GameObject* obj = crearHijo(editor, reg.getRoot(), "JugadorCheck");
            obj->getComponent<Transform>()->childsFreeze = true;

            auto col = std::make_unique<CubeCollider>(1.5f, obj->getComponent<Transform>(), obj);
            col->setVisibleEnEscena(true);
            Collider* colPtr = col.get();
            obj->addComponent(std::move(col));

            auto rb = std::make_unique<RigidBody>(colPtr, 2.0f);
            rb->setActivo(false);
            rb->fijarUsoGravedad(false);
            rb->fijarSensor(true);
            rb->fijarFreezePosicion(true, false, true);
            rb->fijarFreezeRotacion(false, true, true);
            obj->addComponent(std::move(rb));

            auto cam = std::make_unique<CameraComponent>();
            cam->setPintar(true);
            obj->addComponent(std::move(cam));

            auto spr = std::make_unique<SpriteRenderer>();
            spr->setFiltroCercano(true);
            obj->addComponent(std::move(spr));

            ser.save(dir.prefijo);
        }

        SceneRegistry reg2;
        EventBus ev2;
        AssetManager assets2;
        EditorController editor2(&reg2, nullptr, &ev2, &assets2);
        SceneSerializer ser2(&reg2, &editor2, &assets2);
        ser2.load(dir.pathTxt, dir.semiPath);

        GameObject* obj2 = buscarPorNombre(reg2.getRoot(), "JugadorCheck");
        CHECK(obj2 != nullptr, "el objeto de checkboxes se recarga");
        if (obj2) {
            CHECK(obj2->getComponent<Transform>() && obj2->getComponent<Transform>()->childsFreeze,
                  "Transform::childsFreeze persiste al guardar y recargar");
            auto* col2 = obj2->getComponent<Collider>();
            CHECK(col2 && col2->estaVisibleEnEscena(),
                  "Collider::visibleInScene persiste al guardar y recargar");
            auto* rb2 = obj2->getComponent<RigidBody>();
            CHECK(rb2 && !rb2->estaActivo() && !rb2->usaGravedad() && rb2->esSensor() &&
                      rb2->posicionCongelada(0) && !rb2->posicionCongelada(1) &&
                      rb2->posicionCongelada(2) && !rb2->rotacionCongelada(0) &&
                      rb2->rotacionCongelada(1) && rb2->rotacionCongelada(2),
                  "todos los checkboxes de RigidBody persisten al guardar y recargar");
            auto* cam2 = obj2->getComponent<CameraComponent>();
            CHECK(cam2 && cam2->getPintar(),
                  "CameraComponent::pintar persiste al guardar y recargar");
            auto* spr2 = obj2->getComponent<SpriteRenderer>();
            CHECK(spr2 && spr2->getFiltroCercano(),
                  "SpriteRenderer::filtroCercano persiste al guardar y recargar");
        }
    }
}

// --- API de transferencia/persistencia de objetos entre escenas (v23) ---
void transferenciaObjetosEntreEscenasApi() {
    const MotorScript::ScriptServices* srv = MotorScript::tablaServicios();
    CHECK(srv != nullptr && srv->version >= 23,
          "ScriptServices expone version >= 23 con transferencia de objetos");
    CHECK(srv && srv->llevarObjetoAEscena && srv->mantenerObjetoEntreEscenas &&
              srv->esObjetoPersistente,
          "los punteros de llevar/mantener/esPersistente estan presentes en la tabla");

    // Verificar contrato de inyeccion de servicios de escenas + preservacion de subarbol.
    struct EstadoFalso {
        void* llevado = nullptr;
        void* persistente = nullptr;
        std::string escenaPedida;
    } estado;

    MotorScript::ServiciosEscenasScript s{};
    s.contexto = &estado;
    s.solicitar = [](void* ctx, const char* nombre) {
        static_cast<EstadoFalso*>(ctx)->escenaPedida = nombre ? nombre : "";
        return true;
    };
    s.llevarObjeto = [](void* ctx, void* obj) {
        static_cast<EstadoFalso*>(ctx)->llevado = obj;
        return obj != nullptr;
    };
    s.mantenerObjeto = [](void* ctx, void* obj, bool mantener) {
        auto* e = static_cast<EstadoFalso*>(ctx);
        e->persistente = mantener ? obj : nullptr;
        return obj != nullptr;
    };
    s.esPersistente = [](void* ctx, const void* obj) {
        return static_cast<EstadoFalso*>(ctx)->persistente == obj;
    };
    MotorScript::inyectarEscenasScript(&s);

    SceneRegistry escenaA;
    auto jugador = GameObjectFactory::createSimpleObject(escenaA.getRoot(), "Jugador");
    GameObject* ptrJugador = escenaA.createObject(std::move(jugador), nullptr);
    auto arma = GameObjectFactory::createSimpleObject(ptrJugador, "Espada");
    GameObject* ptrArma = escenaA.createObject(std::move(arma), ptrJugador);
    ptrJugador->getComponent<Transform>()->setTranslatef(7.0f, 2.0f, 0.0f);

    CHECK(srv->mantenerObjetoEntreEscenas(ptrJugador, true) &&
              srv->esObjetoPersistente(ptrJugador),
          "mantenerEntreEscenas marca la instancia como persistente");
    CHECK(srv->llevarObjetoAEscena(ptrJugador) && estado.llevado == ptrJugador,
          "llevarObjetoAEscena registra la instancia a transferir");
    CHECK(srv->cargarEscena("Nivel2") && estado.escenaPedida == "Nivel2",
          "cargarEscena solicita el destino tras marcar el objeto");

    // Extraer el subarbol vivo de escenaA y restaurarlo en escenaB conservando
    // la misma instancia (punteros), sus hijos y componentes.
    auto subarbol = escenaA.takeSubtree(ptrJugador);
    CHECK(subarbol.size() == 2 && !escenaA.contains(ptrJugador),
          "takeSubtree extrae el jugador y su hijo sin destruirlos");

    SceneRegistry escenaB;
    auto enemigo = GameObjectFactory::createSimpleObject(escenaB.getRoot(), "Enemigo");
    escenaB.createObject(std::move(enemigo), nullptr);
    GameObject* restaurado = escenaB.restoreSubtree(std::move(subarbol), escenaB.getRoot());
    CHECK(restaurado == ptrJugador && escenaB.contains(ptrJugador) && escenaB.contains(ptrArma),
          "restoreSubtree transfiere la misma instancia viva del jugador y su hijo a la escena destino");
    CHECK(ptrArma->getParentEntity() == ptrJugador &&
              std::fabs(ptrJugador->getComponent<Transform>()->getTranslatef()[0] - 7.0f) < 1e-4f,
          "el subarbol transferido conserva jerarquia interna y estado del transform");

    MotorScript::inyectarEscenasScript(nullptr);
}

void formatoEscenaV2FramingYCompatibilidadV1() {
    TempPruebas::CarpetaPrueba carpetaDir("funshi_escena_v2_framing");
    const fs::path base = carpetaDir.ruta();
    std::error_code ec;
    fs::create_directories(base / "Scene", ec);
    const std::string prefijo = (base / "Scene").string();
    const std::string pathTxt = (base / "SceneBBDDObjetos.txt").string();
    const std::string semiPath = (base / "Scene").string() + "/";

    int idObj = -1;
    // 1. Guardar escena v2 con los 6 componentes unificados.
    {
        SceneRegistry registry;
        EventBus events;
        AssetManager assets;
        EditorController editor(&registry, nullptr, &events, &assets);
        SceneSerializer serializer(&registry, &editor, &assets);

        auto obj = GameObjectFactory::createSimpleObject(registry.getRoot(), "NodoV2");
        GameObject* creado = editor.createGameObject(std::move(obj), registry.getRoot());
        CHECK(creado != nullptr, "crea objeto para prueba v2");
        if (!creado) return;
        idObj = creado->getId();
        creado->setTag("pruebaV2");

        auto col = std::make_unique<Color>();
        col->setColor(0.2f, 0.6f, 0.9f);
        creado->addComponent(std::move(col));

        auto luz = std::make_unique<Light>();
        luz->setDiffuse(0.4f, 0.5f, 0.6f);
        creado->addComponent(std::move(luz));

        auto grid = std::make_unique<Grid>();
        grid->setTam(32.0f);
        creado->addComponent(std::move(grid));

        auto aud = std::make_unique<AudioSource>();
        aud->setRutaClip("Audio/tema.wav");
        aud->setEspacial(true);
        creado->addComponent(std::move(aud));

        auto mus = std::make_unique<Musica>();
        mus->anadirRuta("Audio/bgm.ogg");
        creado->addComponent(std::move(mus));

        serializer.save(prefijo);
    }

    // Verificar cabecera global en SceneBBDDObjetos.txt y FOB2 en ObjectN#.db.
    {
        std::ifstream idx(pathTxt);
        std::string primeraLinea;
        std::getline(idx, primeraLinea);
        CHECK(primeraLinea == "# FUNSHI_SCENE_VERSION 2",
              "SceneBBDDObjetos.txt incluye cabecera de version global 2");

        std::ifstream bin(base / "Scene" / ("ObjectN" + std::to_string(idObj) + ".db"),
                          std::ios::binary);
        std::uint32_t magic = 0u, ver = 0u;
        bin.read(reinterpret_cast<char*>(&magic), sizeof(magic));
        bin.read(reinterpret_cast<char*>(&ver), sizeof(ver));
        CHECK(magic == 0x32424F46u && ver == 2u,
              "ObjectN#.db comienza con cabecera FOB2 version 2");
    }

    // 2. Recargar escena v2 y comprobar integridad de todos los componentes.
    {
        SceneRegistry registry;
        EventBus events;
        AssetManager assets;
        EditorController editor(&registry, nullptr, &events, &assets);
        SceneSerializer serializer(&registry, &editor, &assets);
        CHECK(serializer.load(pathTxt, semiPath),
              "carga escena v2 con cabecera de indice sin avisos");
        GameObject* o = registry.getObjectByID(idObj);
        CHECK(o != nullptr && o->getTag() == "pruebaV2",
              "recarga objeto v2 y conserva su tag");
        if (o) {
            auto* c = o->getComponent<Color>();
            auto* l = o->getComponent<Light>();
            auto* g = o->getComponent<Grid>();
            auto* a = o->getComponent<AudioSource>();
            auto* m = o->getComponent<Musica>();
            CHECK(c && std::fabs(c->getColor()[1] - 0.6f) < 1e-4f,
                  "Color v1 versionado sobrevive roundtrip v2");
            CHECK(l && std::fabs(l->getDiffuse()[2] - 0.6f) < 1e-4f,
                  "Light v1 versionado sobrevive roundtrip v2");
            CHECK(g && std::fabs(g->getTam() - 32.0f) < 1e-4f,
                  "Grid v1 versionado sobrevive roundtrip v2");
            CHECK(a && a->isEspacial(),
                  "AudioSource v1 versionado sobrevive roundtrip v2");
            CHECK(m && m->getRutas().size() == 1,
                  "Musica v1 versionada sobrevive roundtrip v2");
        }
    }

    // 3. Inyectar un componente desconocido en medio de un ObjectN#.db v2 y
    //    comprobar que se salta limpiamente sin perder el componente posterior ni el tag.
    {
        const fs::path archivoDesconocido = base / "Scene" / "ObjectN99.db";
        {
            std::ofstream out(archivoDesconocido, std::ios::binary | std::ios::trunc);
            const std::uint32_t magic = 0x32424F46u; // FOB2
            const std::uint32_t ver = 2u;
            const std::uint32_t flags = 0u;
            const std::uint8_t hasTO = 0u;
            const std::uint8_t state = 1u;
            const std::int32_t id = 99;
            const std::int32_t tam = 1;
            char nombre[25] = "ConDesconocido";
            const std::uint32_t count = 3u;
            out.write(reinterpret_cast<const char*>(&magic), sizeof(magic));
            out.write(reinterpret_cast<const char*>(&ver), sizeof(ver));
            out.write(reinterpret_cast<const char*>(&flags), sizeof(flags));
            out.write(reinterpret_cast<const char*>(&hasTO), sizeof(hasTO));
            out.write(reinterpret_cast<const char*>(&state), sizeof(state));
            out.write(reinterpret_cast<const char*>(&id), sizeof(id));
            out.write(reinterpret_cast<const char*>(&tam), sizeof(tam));
            out.write(nombre, sizeof(nombre));
            out.write(reinterpret_cast<const char*>(&count), sizeof(count));

            auto escribirComp = [&](const std::string& tipo, auto&& fn) {
                const std::uint32_t tLen = static_cast<std::uint32_t>(tipo.size());
                out.write(reinterpret_cast<const char*>(&tLen), sizeof(tLen));
                out.write(tipo.data(), static_cast<std::streamsize>(tLen));
                const std::streampos posTam = out.tellp();
                const std::uint32_t cero = 0u;
                out.write(reinterpret_cast<const char*>(&cero), sizeof(cero));
                const std::streampos posIni = out.tellp();
                fn(out);
                const std::streampos posFin = out.tellp();
                const std::uint32_t pLen =
                    static_cast<std::uint32_t>(posFin - posIni);
                out.seekp(posTam);
                out.write(reinterpret_cast<const char*>(&pLen), sizeof(pLen));
                out.seekp(posFin);
            };

            Transform tr;
            tr.setTranslatef(5.0f, 6.0f, 7.0f);
            escribirComp("Transform", [&](std::ofstream& f) { tr.saveComponent(&f); });
            escribirComp("ComponenteFuturoXYZ", [&](std::ofstream& f) {
                const char basura[19] = "datos_futuros_1234";
                f.write(basura, sizeof(basura));
            });
            Color c;
            c.setColor(0.3f, 0.7f, 0.1f);
            escribirComp("Color", [&](std::ofstream& f) { c.saveComponent(&f); });

            const std::uint32_t tagM = 0x31474154u;
            const std::uint32_t tagV = 1u;
            const std::string tag = "tagIntacto";
            const std::uint32_t tagL = static_cast<std::uint32_t>(tag.size());
            out.write(reinterpret_cast<const char*>(&tagM), sizeof(tagM));
            out.write(reinterpret_cast<const char*>(&tagV), sizeof(tagV));
            out.write(reinterpret_cast<const char*>(&tagL), sizeof(tagL));
            out.write(tag.data(), static_cast<std::streamsize>(tagL));
        }

        auto obj = std::make_unique<SimpleObject>();
        obj->setId(99);
        CHECK(obj->loadEntity((base / "Scene").string()),
              "carga ObjectN#.db v2 con componente desconocido en medio");
        auto* c = obj->getComponent<Color>();
        CHECK(c && std::fabs(c->getColor()[1] - 0.7f) < 1e-4f,
              "el componente posterior al desconocido se carga alineado");
        CHECK(obj->getTag() == "tagIntacto",
              "el tag posterior al componente desconocido se conserva intacto");
    }

    // 4. Nombres largos (> 24 bytes) con flag kObjetoFlagNombreExtendido y
    //    trailer NAM1 retrocompatible.
    {
        TempPruebas::CarpetaPrueba carpeta("funshi_nombres_largos_fob2");
        const fs::path dirScene = carpeta.ruta() / "Scene";
        fs::create_directories(dirScene);

        const std::string nombreCorto = "PaletaIzq";
        const std::string nombre29 = "btn_opc_musica_partida_acento";
        const std::string nombre120(120, 'x');

        auto corto = std::make_unique<SimpleObject>();
        corto->setId(10);
        CHECK(corto->setName(nombreCorto), "setName acepta nombre corto");
        corto->setTag("Jugador");
        CHECK(corto->saveEntity(dirScene.string()), "guarda objeto con nombre corto");

        auto largo = std::make_unique<SimpleObject>();
        largo->setId(11);
        CHECK(largo->setName(nombre29), "setName acepta nombre de 29 bytes");
        largo->setTag("BotonUI");
        CHECK(largo->saveEntity(dirScene.string()), "guarda objeto con nombre de 29 bytes");

        auto muyLargo = std::make_unique<SimpleObject>();
        muyLargo->setId(12);
        CHECK(muyLargo->setName(nombre120), "setName acepta nombre de 120 bytes");
        CHECK(muyLargo->saveEntity(dirScene.string()), "guarda objeto con nombre de 120 bytes");

        // Verificar cabecera FOB2 flags: 0 para corto, kObjetoFlagNombreExtendido para largo.
        auto leerFlags = [](const fs::path& p) {
            std::ifstream in(p, std::ios::binary);
            std::uint32_t m = 0, v = 0, fl = 0;
            in.read(reinterpret_cast<char*>(&m), sizeof(m));
            in.read(reinterpret_cast<char*>(&v), sizeof(v));
            in.read(reinterpret_cast<char*>(&fl), sizeof(fl));
            return fl;
        };
        CHECK(leerFlags(dirScene / "ObjectN10.db") == 0u,
              "nombre <= 24 bytes deja flags FOB2 en 0");
        CHECK((leerFlags(dirScene / "ObjectN11.db") &
               Entity::kObjetoFlagNombreExtendido) != 0u,
              "nombre > 24 bytes activa kObjetoFlagNombreExtendido");

        auto cortoLeido = std::make_unique<SimpleObject>();
        cortoLeido->setId(10);
        CHECK(cortoLeido->loadEntity(dirScene.string()) &&
                  std::string(cortoLeido->getName()) == nombreCorto &&
                  cortoLeido->getTag() == "Jugador",
              "round-trip de nombre corto conserva nombre y tag");

        auto largoLeido = std::make_unique<SimpleObject>();
        largoLeido->setId(11);
        CHECK(largoLeido->loadEntity(dirScene.string()) &&
                  std::string(largoLeido->getName()) == nombre29 &&
                  largoLeido->getTag() == "BotonUI",
              "round-trip de nombre de 29 bytes conserva nombre completo y tag");

        auto muyLargoLeido = std::make_unique<SimpleObject>();
        muyLargoLeido->setId(12);
        CHECK(muyLargoLeido->loadEntity(dirScene.string()) &&
                  std::string(muyLargoLeido->getName()) == nombre120,
              "round-trip de nombre de 120 bytes conserva nombre completo");

        // setName avisa y trunca limpiamente si excede 255 bytes.
        const std::string excesivo(300, 'z');
        CHECK(!muyLargoLeido->setName(excesivo) &&
                  std::string(muyLargoLeido->getName()).size() ==
                      GameObject::kMaxNombre - 1,
              "setName devuelve false al truncar > 255 bytes con NUL garantizado");
    }
}

void eventBusHandlesSegurosYReentrancia() {
    // 1. Unicidad de ObjetoHandle ante borrado + reciclaje de int id + Undo + clear.
    SceneRegistry reg;
    EventBus bus;
    AssetManager assets;
    EditorController editor(&reg, nullptr, &bus, &assets);

    auto objA = GameObjectFactory::createSimpleObject(reg.getRoot(), "A");
    GameObject* ptrA = editor.createGameObject(std::move(objA), reg.getRoot());
    CHECK(ptrA != nullptr && ptrA->getHandle().valido(),
          "GameObject nace con ObjetoHandle valido");
    const ObjetoHandle handleA = ptrA->getHandle();
    const int idA = ptrA->getId();
    CHECK(reg.resolver(handleA) == ptrA,
          "SceneRegistry::resolver devuelve el objeto vivo por handle");

    // Verificar que ObjectDeleted llega DESPUES de extraer el subarbol y trae
    // tanto handle como objectId snapshot sin punteros crudos.
    ObjetoHandle handleBorrado{};
    int idBorrado = -1;
    bool estabaEnEscenaAlAvisar = true;
    const std::size_t tokObs = bus.subscribe([&](const SceneEvent& ev) {
        if (ev.type == SceneEventType::ObjectDeleted) {
            handleBorrado = ev.object;
            idBorrado = ev.objectId;
            estabaEnEscenaAlAvisar = reg.contiene(ev.object);
        }
    });

    CHECK(editor.deleteGameObject(ptrA), "elimina objeto A");
    CHECK(handleBorrado == handleA && idBorrado == idA,
          "ObjectDeleted entrega ObjetoHandle y snapshot de objectId");
    CHECK(!estabaEnEscenaAlAvisar,
          "al recibir ObjectDeleted el objeto ya fue retirado de SceneRegistry");
    CHECK(reg.resolver(handleA) == nullptr,
          "resolver un ObjetoHandle destruido devuelve nullptr de forma segura");
    bus.unsubscribe(tokObs);

    // Crear nuevo objeto B: reutiliza el mismo int id pero NUNCA el ObjetoHandle.
    auto objB = GameObjectFactory::createSimpleObject(reg.getRoot(), "B");
    GameObject* ptrB = editor.createGameObject(std::move(objB), reg.getRoot());
    CHECK(ptrB != nullptr && ptrB->getId() == idA,
          "el nuevo objeto recicla el int id liberado");
    CHECK(ptrB && ptrB->getHandle() != handleA,
          "el ObjetoHandle nuevo nunca colisiona con el objeto borrado (sin ABA)");
    CHECK(reg.resolver(handleA) == nullptr && reg.resolver(ptrB->getHandle()) == ptrB,
          "resolver distingue el handle antiguo del nuevo aunque compartan int id");

    // 2. Reentrancia segura en EventBus (subscribe/unsubscribe y corte por profundidad).
    int rec = 0;
    std::size_t t1 = 0, t2 = 0;
    t1 = bus.subscribe([&](const SceneEvent&) {
        ++rec;
        bus.unsubscribe(t2);
    });
    t2 = bus.subscribe([&](const SceneEvent&) {
        rec += 100;
    });
    bus.publish({SceneEventType::ComponentChanged, ptrB->getHandle(),
                 ObjetoHandle{}, ptrB->getId()});
    CHECK(rec == 1, "EventBus cancela listener en reentrancia sin UB ni invocacion");
    bus.unsubscribe(t1);

    int profundidad = 0;
    const std::size_t tCiclo = bus.subscribe([&](const SceneEvent& ev) {
        ++profundidad;
        bus.publish(ev);
    });
    bus.publish({SceneEventType::ComponentChanged, ptrB->getHandle(),
                 ObjetoHandle{}, ptrB->getId()});
    CHECK(profundidad == EventBus::kMaxProfundidadEmision,
          "EventBus limita la profundidad recursiva en kMaxProfundidadEmision");
    bus.unsubscribe(tCiclo);
}

void colaboradoresGameSceneHeadless() {
    // 1. AplicadorPropiedadesEscena: sincroniza luz ambiente y gravedad solo al
    // cambiar, y respeta color de fondo 2D propio vs Apariencia en 3D.
    {
        SceneRegistry reg;
        PropiedadesEscena* props =
            reg.getRoot()->getComponent<PropiedadesEscena>();
        if (!props) {
            reg.getRoot()->addComponent(std::make_unique<PropiedadesEscena>());
            props = reg.getRoot()->getComponent<PropiedadesEscena>();
        }
        CHECK(props != nullptr, "raiz posee PropiedadesEscena");
        if (props) {
            props->fijarLuzAmbiente(0.2f, 0.4f, 0.6f);
            props->fijarGravedad(0.0f, -15.0f, 0.0f);
            props->fijarFondo2DPropio(true);
            props->fijarFondo2D(0.1f, 0.2f, 0.3f);

            LightSystem luces;
            PhysicsEngine fisica;
            AplicadorPropiedadesEscena aplicador;
            aplicador.aplicar(&reg, luces, &fisica);

            const float* amb = luces.getGlobalAmbient();
            CHECK(amb && std::fabs(amb[0] - 0.2f) < 1e-4f &&
                      std::fabs(amb[1] - 0.4f) < 1e-4f &&
                      std::fabs(amb[2] - 0.6f) < 1e-4f,
                  "AplicadorPropiedadesEscena empuja luz ambiente");
            float gx = 0.0f, gy = 0.0f, gz = 0.0f;
            fisica.gravedad(gx, gy, gz);
            CHECK(std::fabs(gy - (-15.0f)) < 1e-4f,
                  "AplicadorPropiedadesEscena empuja gravedad de escena");

            // Si un script cambia la gravedad directamente, aplicar() no la pisa
            // mientras PropiedadesEscena no cambie.
            fisica.fijarGravedad(0.0f, -3.5f, 0.0f);
            aplicador.aplicar(&reg, luces, &fisica);
            fisica.gravedad(gx, gy, gz);
            CHECK(std::fabs(gy - (-3.5f)) < 1e-4f,
                  "AplicadorPropiedadesEscena no sobreescribe gravedad de script");

            Apariencia ap;
            float fondo2D[3] = {};
            aplicador.colorFondo(&reg, DimensionProyecto::DosD, ap, fondo2D);
            CHECK(std::fabs(fondo2D[0] - 0.1f) < 1e-4f &&
                      std::fabs(fondo2D[2] - 0.3f) < 1e-4f,
                  "colorFondo usa fondo 2D propio en proyectos 2D");
            float fondo3D[3] = {};
            float esperado3D[3] = {};
            AparienciaUtil::fondoEfectivo(ap, esperado3D);
            aplicador.colorFondo(&reg, DimensionProyecto::TresD, ap, fondo3D);
            CHECK(std::fabs(fondo3D[0] - esperado3D[0]) < 1e-4f,
                  "colorFondo usa Apariencia en proyectos 3D");
        }
    }

    // 2. CompiladorScriptsEscena: transiciones del overlay y limpieza de cola.
    {
        CompiladorScriptsEscena comp;
        CHECK(!comp.enCurso() && comp.colaVacia() &&
                  !comp.overlayProgresoVisible() &&
                  !comp.overlayResultadoVisible(),
              "CompiladorScriptsEscena nace inactivo");
        comp.notificarInicioPlay();
        CHECK(comp.overlayProgresoVisible() && !comp.overlayResultadoVisible(),
              "notificarInicioPlay muestra el overlay de progreso");
        comp.actualizarOverlay(CompiladorScriptsEscena::kOverlayProgresoMin + 0.1f);
        CHECK(!comp.overlayProgresoVisible() && comp.overlayResultadoVisible(),
              "al vencer progreso el overlay pasa a mostrar el resultado");
        comp.actualizarOverlay(CompiladorScriptsEscena::kOverlayResultadoSeg + 0.1f);
        CHECK(!comp.overlayResultadoVisible(),
              "el overlay de resultado se oculta al completar su duracion");
        comp.limpiarCola();
        CHECK(comp.colaVacia() && !comp.enCurso(),
              "limpiarCola deja el compilador listo");

        // 2b. Proteccion contra use-after-free al destruir objetos o scripts
        // mientras esperan en la cola de compilacion.
        SceneRegistry regCola;
        EventBus busCola;
        AssetManager assetsCola;
        EditorController edCola(&regCola, nullptr, &busCola, &assetsCola);
        comp.vincularEscena(&regCola, &busCola);

        auto crearObjConScript = [&](const char* nombre, const char* ruta)
            -> std::pair<GameObject*, Script*> {
            auto nuevo = std::make_unique<GameObject>();
            nuevo->setName(nombre);
            GameObject* obj = edCola.createGameObject(std::move(nuevo));
            auto scPtr = std::make_unique<Script>();
            Script* sc = scPtr.get();
            sc->setDllPath(ruta);
            edCola.addComponent(obj, std::move(scPtr));
            return {obj, sc};
        };

        auto [objA, scA] = crearObjConScript("ObjScriptA", "/ruta/inexistente/a.cpp");
        auto [objB, scB] = crearObjConScript("ObjScriptB", "/ruta/inexistente/b.cpp");
        (void)objA;
        (void)scA;
        (void)scB;

        regCola.refreshGameObjectView();
        comp.encolarIniciales(regCola.getGameObjects(), false);
        CHECK(comp.enCurso() && !comp.colaVacia(),
              "encolarIniciales agrega ambos scripts a la cola");

        // Destruir ObjB mientras espera turno en cola no debe desreferenciarlo.
        CHECK(edCola.deleteGameObject(objB), "borra ObjB pendiente en cola");
        regCola.refreshGameObjectView();
        comp.procesar(regCola.getGameObjects(), true, false); // Mostrar A
        comp.procesar(regCola.getGameObjects(), true, false); // Compilar A -> salta B
        CHECK(!comp.enCurso() && comp.colaVacia(),
              "procesar salta ObjB destruido y finaliza sin UAF");

        // Destruir objeto ya procesado antes de limpiarCola (i < indiceCarga_).
        auto [objC, scC] = crearObjConScript("ObjScriptC", "/ruta/inexistente/c.cpp");
        auto [objD, scD] = crearObjConScript("ObjScriptD", "/ruta/inexistente/d.cpp");
        (void)scC;
        regCola.refreshGameObjectView();
        comp.encolarIniciales(regCola.getGameObjects(), false);
        comp.procesar(regCola.getGameObjects(), true, false); // Mostrar C
        comp.procesar(regCola.getGameObjects(), true, false); // Compilar C
        CHECK(edCola.deleteGameObject(objC), "borra ObjC ya compilado");
        regCola.refreshGameObjectView();
        comp.limpiarCola(regCola.getGameObjects());
        CHECK(comp.colaVacia() && !comp.enCurso(),
              "limpiarCola ignora ObjC destruido sin UAF");

        // Remover el componente Script mientras espera en cola.
        scD->setDllPath("/ruta/inexistente/d2.cpp");
        regCola.refreshGameObjectView();
        comp.encolarIniciales(regCola.getGameObjects(), false);
        CHECK(edCola.removeComponent(objD, scD),
              "remueve componente Script pendiente");
        regCola.refreshGameObjectView();
        comp.procesar(regCola.getGameObjects(), true, false);
        CHECK(comp.colaVacia() && !comp.enCurso(),
              "procesar descarta Script removido sin UAF");

        // SceneCleared descarta la cola entera sin desreferenciar punteros.
        auto scEPtr = std::make_unique<Script>();
        scEPtr->setDllPath("/ruta/inexistente/e.cpp");
        edCola.addComponent(objD, std::move(scEPtr));
        regCola.refreshGameObjectView();
        comp.encolarIniciales(regCola.getGameObjects(), false);
        CHECK(!comp.colaVacia(), "cola poblada antes de clearScene");
        edCola.clearScene();
        CHECK(comp.colaVacia() && !comp.enCurso(),
              "SceneCleared vacia la cola sin UAF");
        comp.desvincularEscena();
    }

    // 3. GestorCamarasEscena: siembra 2D/3D, fallback al borrar y camara edicion.
    {
        SceneRegistry reg;
        EventBus bus;
        AssetManager assets;
        EditorController editor(&reg, nullptr, &bus, &assets);
        GestorCamarasEscena camaras(&reg, &editor);

        CameraComponent* cam2D = camaras.getActiveCamera(DimensionProyecto::DosD);
        CHECK(cam2D != nullptr &&
                  cam2D->getProjection() ==
                      CameraComponent::Projection::Orthographic,
              "GestorCamarasEscena siembra CamaraPrincipal ortografica en 2D");
        GameObject* camObj = camaras.getActiveCameraObject();
        CHECK(camObj != nullptr && std::string(camObj->inputName) == "CamaraPrincipal",
              "CamaraPrincipal sembrada queda como activeCameraObject");

        GameObject* extra =
            camaras.agregarCamaraEnVistaActiva(false, DimensionProyecto::DosD);
        CHECK(extra != nullptr && camaras.getActiveCameraId() == extra->getId(),
              "agregarCamaraEnVistaActiva crea y selecciona la nueva camara");

        // Borrar la camara solicitada hace que el gestor vuelva a la disponible.
        CHECK(editor.deleteGameObject(extra), "borra camara extra");
        CHECK(camaras.getActiveCameraId() == -1,
              "getActiveCameraId vuelve a -1 si la camara solicitada murio");
        CameraComponent* fallback =
            camaras.getActiveCamera(DimensionProyecto::DosD);
        CHECK(fallback == cam2D,
              "getActiveCamera recupera CamaraPrincipal tras borrar la extra");

        // Camara de edicion nunca entra al SceneRegistry y persiste su estado.
        auto contarObjetos = [&]() {
            reg.refreshGameObjectView();
            auto* l = reg.getGameObjects();
            int n = 0;
            if (l && !l->isEmpty()) {
                for (auto* p = l->first(); p != nullptr;
                     p = (p != l->last()) ? l->next(p) : nullptr) {
                    ++n;
                }
            }
            return n;
        };
        const int cantAntes = contarObjetos();
        GameObject* edObj = camaras.getEditorCameraObject(DimensionProyecto::TresD);
        CHECK(edObj != nullptr && !reg.contains(edObj) &&
                  contarObjetos() == cantAntes,
              "la camara de edicion permanece fuera de SceneRegistry");
        CamaraEdicion st;
        st.configurada = true;
        st.posicion[0] = 4.0f;
        st.posicion[1] = 5.0f;
        st.posicion[2] = 6.0f;
        st.fov = 60.0f;
        camaras.aplicarEstadoCamaraEdicion(st, DimensionProyecto::TresD);
        const CamaraEdicion leido = camaras.obtenerEstadoCamaraEdicion();
        CHECK(leido.configurada && std::fabs(leido.posicion[0] - 4.0f) < 1e-4f &&
                  std::fabs(leido.fov - 60.0f) < 1e-4f,
              "aplicarEstadoCamaraEdicion y obtenerEstadoCamaraEdicion conservan pose");

        camaras.setSensibilidadCamara(0.5f);
        camaras.setSensibilidadCamara(-2.0f);
        CHECK(std::fabs(camaras.getSensibilidadCamara() - 0.5f) < 1e-4f,
              "setSensibilidadCamara rechaza valores no positivos");
    }

    // 4. RastreadorCambiosEscena: dirty por EventBus, GuardCarga anidado y RAII.
    {
        EventBus bus;
        bool sim = false;
        bool juego = false;
        {
            RastreadorCambiosEscena rastreador(
                bus, [&]() { return sim; }, [&]() { return juego; });
            CHECK(!rastreador.tieneCambiosSinGuardar(),
                  "RastreadorCambiosEscena inicia limpio");

            // GuardCarga anidado suprime dirty mientras cualquiera siga activo.
            {
                auto gExt = RastreadorCambiosEscena::guardCargaDe(&rastreador);
                {
                    auto gInt = rastreador.guardCarga();
                    bus.publish({SceneEventType::ObjectCreated, ObjetoHandle{1},
                                 ObjetoHandle{}, 1});
                }
                // Tras salir del guard interno, el externo sigue suprimiendo.
                bus.publish({SceneEventType::ObjectCreated, ObjetoHandle{2},
                             ObjetoHandle{}, 2});
            }
            CHECK(!rastreador.tieneCambiosSinGuardar(),
                  "GuardCarga anidado suprime dirty hasta cerrar el ambito externo");

            // Fuera del guard y fuera de simulacion marca dirty.
            bus.publish({SceneEventType::ComponentChanged, ObjetoHandle{2},
                         ObjetoHandle{}, 2});
            CHECK(rastreador.tieneCambiosSinGuardar(),
                  "evento de edicion marca cambios sin guardar");

            // En depuracion (sim && !juego) registra edicionEnDepuracion.
            rastreador.fijarCambiosSinGuardar(false);
            sim = true;
            bus.publish({SceneEventType::ComponentChanged, ObjetoHandle{2},
                         ObjetoHandle{}, 2});
            CHECK(rastreador.edicionEnDepuracion() &&
                      !rastreador.tieneCambiosSinGuardar(),
                  "en depuracion registra edicionEnDepuracion sin ensuciar bandera");
        }
        // Destruido el rastreador, publicar en EventBus no invoca callback muerto.
        bus.publish({SceneEventType::ObjectCreated, ObjetoHandle{3},
                     ObjetoHandle{}, 3});
        CHECK(true, "destruccion RAII de RastreadorCambiosEscena desuscribe EventBus");
    }

    // 5. CapaInterfazJuego: cerrojo de liberacion de puntero tras cambio de escena.
    {
        CapaInterfazJuego capa(Rendering::Backend::activeBackend(), nullptr);
        CHECK(!capa.esperandoLiberacionPuntero(),
              "CapaInterfazJuego nace sin bloqueo de puntero");

        capa.limpiarEstadoSimulacion();
        CHECK(capa.esperandoLiberacionPuntero(),
              "limpiarEstadoSimulacion activa el cerrojo de liberacion de puntero");

        // Frame con boton izquierdo y toque aun sostenidos: neutralizados.
        EntradaUI eSostenido;
        eSostenido.botonIzquierdo = true;
        eSostenido.clicIzquierdo = true;
        eSostenido.punteros.push_back(PunteroUI{1, Vec2UI{10.0f, 10.0f}, true, true});
        capa.filtrarEntradaTrasCambioEscena(eSostenido);
        CHECK(!eSostenido.botonIzquierdo && !eSostenido.clicIzquierdo &&
                  !eSostenido.punteros[0].pulsado && !eSostenido.punteros[0].clic &&
                  capa.esperandoLiberacionPuntero(),
              "mientras el puntero sigue pulsado se neutraliza y el cerrojo persiste");

        // Frame con todos los punteros liberados: el cerrojo se desactiva.
        EntradaUI eLibre;
        eLibre.botonIzquierdo = false;
        eLibre.clicIzquierdo = false;
        capa.filtrarEntradaTrasCambioEscena(eLibre);
        CHECK(!capa.esperandoLiberacionPuntero(),
              "un frame con punteros liberados desactiva el cerrojo");

        // Nuevo clic legitimo ya pasa sin filtrarse.
        EntradaUI eNuevoClic;
        eNuevoClic.botonIzquierdo = true;
        eNuevoClic.clicIzquierdo = true;
        capa.filtrarEntradaTrasCambioEscena(eNuevoClic);
        CHECK(eNuevoClic.botonIzquierdo && eNuevoClic.clicIzquierdo,
              "tras liberar el cerrojo los nuevos clics llegan con normalidad");
    }

    // 6. PanelEscenas: cambio de escena diferido fuera de printGUI/solicitarAbrir.
    {
        PanelEscenas panel(true);
        IndiceEscenas::Indice idx;
        idx.escenas.push_back({"principal", "Principal", "Scene"});
        idx.escenas.push_back({"nivel2", "Nivel 2", "Escenas/nivel2/Scene"});
        idx.inicial = "principal";
        std::string actual = "principal";
        std::string abierta;
        int aperturas = 0;

        AccionesEscenas acc;
        acc.indice = [&]() -> const IndiceEscenas::Indice& { return idx; };
        acc.actual = [&]() { return actual; };
        acc.hayCambios = []() { return false; };
        acc.abrir = [&](const std::string& id, bool) {
            abierta = id;
            actual = id;
            ++aperturas;
            return true;
        };
        panel.setAcciones(std::move(acc));

        panel.solicitarAbrir("nivel2");
        CHECK(aperturas == 0 && panel.hayOperacionDiferida(),
              "solicitarAbrir difiere la apertura en lugar de ejecutarla inline");

        panel.procesarOperacionDiferida();
        CHECK(aperturas == 1 && abierta == "nivel2" &&
                  !panel.hayOperacionDiferida(),
              "procesarOperacionDiferida ejecuta la apertura pendiente una sola vez");
    }

    // 7. Dirty-tracking de la raiz: limpiar root->setDirty(false) libera dirty.
    {
        SceneRegistry regDirty;
        EventBus busDirty;
        RastreadorCambiosEscena rast(
            busDirty, []() { return false; }, []() { return false; });
        regDirty.getRoot()->setDirty(true);
        rast.actualizarFrame(0.016f, false, false, 0, &regDirty,
                             regDirty.getGameObjects());
        CHECK(rast.tieneCambiosSinGuardar(),
              "root dirty marca cambios sin guardar en RastreadorCambiosEscena");

        regDirty.getRoot()->setDirty(false);
        rast.fijarCambiosSinGuardar(false);
        rast.actualizarFrame(0.016f, false, false, 0, &regDirty,
                             regDirty.getGameObjects());
        CHECK(!rast.tieneCambiosSinGuardar(),
              "al limpiar root->setDirty(false) el rastreador permanece limpio");
    }
}

// Sensores (colliders sin RigidBody): el detector encuentra exactamente los
// pares que se tocan, en el orden de la escena (i, j), aunque esten
// desordenados en X.
void sensoresPorBarridoComoTodosContraTodos() {
    const float radio = 0.5f;
    std::vector<std::unique_ptr<GameObject>> objetos;
    std::vector<Collider*> colliders;
    std::vector<std::array<float, 3>> posiciones;
    ListaDE<GameObject*> lista;
    unsigned semilla = 12345u;
    auto azar = [&semilla]() {
        semilla = semilla * 1103515245u + 12345u;
        return static_cast<float>((semilla >> 8) % 10000u) / 10000.0f;
    };
    for (int i = 0; i < 120; ++i) {
        objetos.push_back(std::make_unique<GameObject>());
        GameObject* o = objetos.back().get();
        const std::array<float, 3> p = {azar() * 12.0f, azar() * 3.0f, azar() * 3.0f};
        o->getComponent<Transform>()->setTranslatef(p[0], p[1], p[2]);
        auto col = std::make_unique<EsfereCollider>(radio, o->getComponent<Transform>(), o);
        colliders.push_back(col.get());
        o->addComponent(std::move(col));
        posiciones.push_back(p);
        lista.addLast(o);
    }

    // Lo esperado: cada par (i, j) cuyas esferas se tocan, en orden (i, j).
    std::vector<std::pair<Collider*, Collider*>> esperados;
    for (std::size_t i = 0; i < posiciones.size(); ++i) {
        for (std::size_t j = i + 1; j < posiciones.size(); ++j) {
            const float dx = posiciones[i][0] - posiciones[j][0];
            const float dy = posiciones[i][1] - posiciones[j][1];
            const float dz = posiciones[i][2] - posiciones[j][2];
            const float d = std::sqrt(dx * dx + dy * dy + dz * dz);
            // Lejos del borde de tolerancia, para no depender de redondeos.
            if (std::fabs(d - 2.0f * radio) < 0.02f) continue;
            if (d < 2.0f * radio) esperados.emplace_back(colliders[i], colliders[j]);
        }
    }

    DetectorColisionesSinCuerpo detector;
    const std::vector<EventoContacto> eventos = detector.detectar(&lista);
    std::set<std::pair<Collider*, Collider*>> obtenidos;
    for (const EventoContacto& ev : eventos) obtenidos.insert({ev.colliderA, ev.colliderB});
    bool todos = true;
    for (const auto& par : esperados) {
        const auto ordenado = std::less<Collider*>{}(par.second, par.first)
                                  ? std::make_pair(par.second, par.first)
                                  : par;
        if (!obtenidos.count(ordenado)) todos = false;
    }
    CHECK(!esperados.empty(), "la escena de prueba tiene sensores que se tocan");
    CHECK(todos, "el barrido encuentra todos los pares que se tocan");

    // Orden de la escena: el primer collider de cada par (en la escena) no
    // retrocede.
    auto indice = [&colliders](Collider* c) {
        return static_cast<std::size_t>(std::find(colliders.begin(), colliders.end(), c) -
                                        colliders.begin());
    };
    bool enOrden = true;
    std::pair<std::size_t, std::size_t> anterior{0, 0};
    for (const EventoContacto& ev : eventos) {
        std::size_t a = indice(ev.colliderA), b = indice(ev.colliderB);
        if (a > b) std::swap(a, b);
        if (std::make_pair(a, b) < anterior) enOrden = false;
        anterior = {a, b};
    }
    CHECK(enOrden, "los eventos salen en el orden de la escena");
}

// La sincronizacion fisica -> objeto saltea el calculo solo si no cambio
// nada; si algo movio al dueno, lo devuelve a la pose del cuerpo como siempre.
void syncFisicaSalteaSoloSiNadaCambio() {
    GameObject objeto;
    Transform* t = objeto.getComponent<Transform>();
    t->setTranslatef(1.0f, 5.0f, -2.0f);
    auto col = std::make_unique<CubeCollider>(0.5f, 0.5f, 0.5f, t, &objeto);
    Collider* c = col.get();
    objeto.addComponent(std::move(col));
    auto cuerpo = std::make_unique<RigidBody>(c, 0.0f);
    RigidBody* rb = cuerpo.get();
    objeto.addComponent(std::move(cuerpo));

    rb->syncPhysicsToGameObject();
    const float* p = t->getTranslatef();
    CHECK(std::fabs(p[0] - 1.0f) < 1e-4f && std::fabs(p[1] - 5.0f) < 1e-4f &&
              std::fabs(p[2] + 2.0f) < 1e-4f,
          "la primera sincronizacion deja al objeto en la pose del cuerpo");

    rb->syncPhysicsToGameObject();
    CHECK(std::fabs(p[1] - 5.0f) < 1e-4f, "sin cambios la pose queda igual");

    t->setTranslatef(9.0f, 9.0f, 9.0f);
    rb->syncPhysicsToGameObject();
    CHECK(std::fabs(p[0] - 1.0f) < 1e-4f && std::fabs(p[1] - 5.0f) < 1e-4f,
          "si algo movio al dueno, vuelve a la pose del cuerpo");

    t->setTranslatef(4.0f, p[1], p[2]);  // solo cambia un eje
    rb->syncPhysicsToGameObject();
    CHECK(std::fabs(p[0] - 1.0f) < 1e-4f,
          "un cambio de un solo eje del transform tambien se corrige");
}

// Paso, tope de subpasos, reposo y piso invisible salen de Rendimiento.json.
void fisicaUsaLaConfiguracionDelProyecto() {
    ConfigRendimiento& config = ConfigRendimiento::actual();
    const ConfigRendimiento::Fisica original = config.fisica;

    struct Caja {
        GameObject objeto;
        RigidBody* rb = nullptr;
        explicit Caja(float y) {
            Transform* t = objeto.getComponent<Transform>();
            t->setTranslatef(0.0f, y, 0.0f);
            auto col = std::make_unique<EsfereCollider>(0.5f, t, &objeto);
            Collider* c = col.get();
            objeto.addComponent(std::move(col));
            auto cuerpo = std::make_unique<RigidBody>(c, 1.0f);
            rb = cuerpo.get();
            objeto.addComponent(std::move(cuerpo));
        }
        float vy() const { return rb->getRigidBody()->getLinearVelocity().y(); }
        float y() const {
            btTransform t;
            rb->getRigidBody()->getMotionState()->getWorldTransform(t);
            return t.getOrigin().y();
        }
    };

    // 1. A 30 Hz un cuadro de 1/60 s no alcanza para un paso.
    {
        config.fisica.hz = 30;
        Caja caja(50.0f);
        BulletPhysicsAdapter fisica;
        fisica.addRigidBody(caja.rb);
        fisica.stepSimulation(1.0f / 60.0f);
        CHECK(caja.vy() == 0.0f, "a 30 Hz medio paso no simula");
        fisica.stepSimulation(1.0f / 60.0f);
        CHECK(std::fabs(caja.vy() - (-9.81f / 30.0f)) < 0.01f, "a 30 Hz el paso dura 1/30 s");
        fisica.removeRigidBody(caja.rb);
        config.fisica = original;
    }

    // 2. Con tope de 2 subpasos, un cuadro de 0,1 s pierde tiempo y lo avisa.
    {
        config.fisica.subpasosMaximos = 2;
        Caja caja(50.0f);
        BulletPhysicsAdapter fisica;
        fisica.addRigidBody(caja.rb);
        fisica.stepSimulation(0.1f);
        CHECK(fisica.estadisticas().alTopeSubpasos, "un cuadro largo marca el tope de subpasos");
        CHECK(std::fabs(caja.vy() - (-9.81f * 2.0f / 60.0f)) < 0.01f,
              "con tope 2 solo se simulan dos pasos");
        fisica.stepSimulation(1.0f / 60.0f);
        CHECK(!fisica.estadisticas().alTopeSubpasos, "un cuadro normal no marca el tope");
        fisica.removeRigidBody(caja.rb);
        config.fisica = original;
    }

    // 3. Sin reposo, un cuerpo quieto no se duerme.
    for (bool dormir : {true, false}) {
        config.fisica.dormir = dormir;
        Caja caja(20.0f);
        BulletPhysicsAdapter fisica;
        fisica.fijarGravedad(0.0f, 0.0f, 0.0f);
        fisica.addRigidBody(caja.rb);
        for (int i = 0; i < 240; ++i) fisica.stepSimulation(1.0f / 60.0f);
        CHECK(caja.rb->getRigidBody()->isActive() == !dormir,
              (dormir ? "con reposo un cuerpo quieto se duerme"
                      : "sin reposo un cuerpo quieto sigue activo"));
        fisica.removeRigidBody(caja.rb);
        config.fisica = original;
    }

    // 4. Sin piso invisible, lo que cae pasa de y = -1.
    for (bool piso : {true, false}) {
        config.fisica.pisoInvisible = piso;
        Caja caja(1.0f);
        BulletPhysicsAdapter fisica;
        fisica.addRigidBody(caja.rb);
        for (int i = 0; i < 120; ++i) fisica.stepSimulation(1.0f / 60.0f);
        CHECK(piso ? caja.y() > -1.0f : caja.y() < -2.0f,
              (piso ? "con piso invisible el cuerpo queda encima de y = -1"
                    : "sin piso invisible el cuerpo sigue cayendo"));
        fisica.removeRigidBody(caja.rb);
        config.fisica = original;
    }
}

// Material doble cara: sale en v4 (FMtD) y se relee igual; sin doble cara
// sigue saliendo en v3 (FMtC), que leen tambien los motores anteriores.
void materialDobleCaraIdaYVuelta() {
    const std::filesystem::path ruta =
        std::filesystem::temp_directory_path() / "funshi_material_doble_cara.db";
    auto escribirYLeer = [&ruta](const Material& origen, Material& destino,
                                 std::string& marca) {
        {
            std::ofstream out(ruta, std::ios::binary | std::ios::trunc);
            const_cast<Material&>(origen).saveComponent(&out);
            out << "FIN";  // otro componente detras: la lectura no lo consume
        }
        {
            std::ifstream in(ruta, std::ios::binary);
            char m[4] = {};
            in.read(m, 4);
            marca.assign(m, 4);
        }
        std::ifstream in(ruta, std::ios::binary);
        destino.loadComponent(&in);
        char resto[3] = {};
        in.read(resto, 3);
        return std::string(resto, 3) == "FIN";
    };

    Material comun;
    comun.setShininess(12.f);
    Material leidoComun;
    leidoComun.setDobleCara(true);
    std::string marca;
    const bool alineadoComun = escribirYLeer(comun, leidoComun, marca);
    CHECK(marca == "FMtC", "un material sin doble cara se escribe en v3 (FMtC)");
    CHECK(!leidoComun.esDobleCara(), "al leer un v3 la doble cara queda apagada");
    CHECK(alineadoComun, "la lectura de v3 deja el flujo en el componente siguiente");

    Material doble;
    doble.setShininess(7.f);
    doble.setDobleCara(true);
    Material leidoDoble;
    const bool alineadoDoble = escribirYLeer(doble, leidoDoble, marca);
    CHECK(marca == "FMtD", "un material doble cara se escribe en v4 (FMtD)");
    CHECK(leidoDoble.esDobleCara(), "la doble cara se relee");
    CHECK(leidoDoble.getShininess() == 7.f, "el resto del material se relee igual");
    CHECK(alineadoDoble, "la lectura de v4 deja el flujo en el componente siguiente");

    std::error_code ec;
    std::filesystem::remove(ruta, ec);
}

// Niveles de detalle automaticos: menos triangulos por nivel, los mismos
// vertices, una region por region de la malla y nada para mallas chicas.
void nivelesDetalleAutomaticos() {
    // Esfera UV de 64x32 (4032 triangulos) en dos regiones (mitad de arriba y
    // de abajo).
    Mesh esfera;
    const int anillos = 32, segmentos = 64;
    for (int a = 0; a <= anillos; ++a)
        for (int s = 0; s <= segmentos; ++s) {
            const float fi = 3.14159265f * a / anillos, te = 6.28318531f * s / segmentos;
            esfera.vertices.push_back(
                vec3(std::sin(fi) * std::cos(te), std::cos(fi), std::sin(fi) * std::sin(te)));
        }
    auto indice = [segmentos](int a, int s) {
        return static_cast<unsigned int>(a * (segmentos + 1) + s);
    };
    for (int a = 0; a < anillos; ++a) {
        if (a == anillos / 2) {
            SubMalla arriba;
            arriba.nombreMaterial = "arriba";
            arriba.indiceInicio = 0;
            arriba.indiceCantidad = static_cast<unsigned int>(esfera.indices.size());
            esfera.subMallas.push_back(arriba);
        }
        for (int s = 0; s < segmentos; ++s) {
            esfera.indices.insert(esfera.indices.end(),
                                  {indice(a, s), indice(a + 1, s), indice(a, s + 1),
                                   indice(a, s + 1), indice(a + 1, s), indice(a + 1, s + 1)});
        }
    }
    SubMalla abajo;
    abajo.nombreMaterial = "abajo";
    abajo.indiceInicio = esfera.subMallas[0].indiceCantidad;
    abajo.indiceCantidad =
        static_cast<unsigned int>(esfera.indices.size()) - esfera.subMallas[0].indiceCantidad;
    esfera.subMallas.push_back(abajo);

    const Rendering::NivelesDetalle niveles = Rendering::generarNivelesDetalle(esfera);
    CHECK(niveles.niveles.size() >= 3, "una malla grande tiene al menos dos niveles simplificados");
    bool bajan = true, dosRegiones = true, dentro = true;
    for (std::size_t n = 1; n < niveles.niveles.size(); ++n) {
        if (niveles.niveles[n].triangulos >= niveles.niveles[n - 1].triangulos) bajan = false;
        if (niveles.niveles[n].regiones.size() != 2) dosRegiones = false;
        for (const Rendering::RangoIndices& r : niveles.niveles[n].regiones) {
            if (r.inicio < esfera.indices.size() ||
                r.inicio + r.cantidad > esfera.indices.size() + niveles.indicesExtra.size())
                dentro = false;
        }
    }
    CHECK(bajan, "cada nivel tiene menos triangulos que el anterior");
    CHECK(dosRegiones, "cada nivel conserva las dos regiones");
    CHECK(dentro, "los rangos de los niveles caen en los indices agregados");
    bool verticesValidos = true;
    for (unsigned int i : niveles.indicesExtra)
        if (i >= esfera.vertices.size()) verticesValidos = false;
    CHECK(verticesValidos, "los niveles usan los mismos vertices");
    CHECK(niveles.niveles[0].triangulos == esfera.indices.size() / 3 &&
              niveles.niveles[0].regiones[1].inicio == abajo.indiceInicio,
          "el nivel 0 es la malla original");

    Mesh chica;
    chica.vertices = {vec3(0, 0, 0), vec3(1, 0, 0), vec3(0, 1, 0)};
    chica.indices = {0, 1, 2};
    const Rendering::NivelesDetalle soloOriginal = Rendering::generarNivelesDetalle(chica);
    CHECK(soloOriginal.niveles.size() == 1 && soloOriginal.indicesExtra.empty(),
          "una malla chica no genera niveles");

    using Rendering::elegirNivelDetalle;
    CHECK(elegirNivelDetalle(0.5f, 1.0f, 4) == 0, "grande en pantalla: nivel 0");
    CHECK(elegirNivelDetalle(0.15f, 1.0f, 4) == 1, "un sexto de la pantalla: nivel 1");
    CHECK(elegirNivelDetalle(0.07f, 1.0f, 4) == 2, "chico: nivel 2");
    CHECK(elegirNivelDetalle(0.01f, 1.0f, 4) == 3, "muy chico: nivel 3");
    CHECK(elegirNivelDetalle(0.01f, 1.0f, 2) == 1, "acotado a los niveles que hay");
    CHECK(elegirNivelDetalle(0.3f, 2.0f, 4) == 1, "un sesgo mas alto baja antes el detalle");
    CHECK(elegirNivelDetalle(0.01f, 1.0f, 1) == 0, "sin niveles, siempre el 0");
}

// Casco de MallaCollider: quedan solo los vertices del casco (misma forma) y,
// si el proyecto lo pide, un casco de muchos puntos se simplifica.
void cascoConvexoSoloConVerticesUtiles() {
    // Cubo como lo trae un modelo: 24 vertices (cada esquina 3 veces, una por
    // cara) y un punto en el centro.
    std::vector<vec3> cubo;
    for (int cara = 0; cara < 3; ++cara)
        for (int i = 0; i < 8; ++i)
            cubo.push_back({(i & 1) ? 1.f : -1.f, (i & 2) ? 1.f : -1.f, (i & 4) ? 1.f : -1.f});
    cubo.push_back({0.f, 0.f, 0.f});
    auto casco = Fisicas::crearCascoConvexo(cubo, false);
    CHECK(casco != nullptr, "el cubo tiene casco");
    CHECK(casco && casco->getNumPoints() == 8,
          "solo quedan las 8 esquinas (sin duplicados ni el centro)");
    if (casco) {
        bool esquinas = true;
        for (int i = 0; i < casco->getNumPoints(); ++i) {
            const btVector3& p = casco->getUnscaledPoints()[i];
            if (std::fabs(std::fabs(p.x()) - 1.f) > 1e-5f || std::fabs(std::fabs(p.y()) - 1.f) > 1e-5f ||
                std::fabs(std::fabs(p.z()) - 1.f) > 1e-5f)
                esquinas = false;
        }
        CHECK(esquinas, "los puntos que quedan son las esquinas del cubo (misma forma)");
    }

    // Esfera de muchos vertices: el casco exacto tiene cientos de puntos.
    std::vector<vec3> esfera;
    for (int a = 0; a <= 24; ++a)
        for (int s = 0; s < 48; ++s) {
            const float fi = 3.14159265f * a / 24, te = 6.28318531f * s / 48;
            esfera.push_back({std::sin(fi) * std::cos(te), std::cos(fi), std::sin(fi) * std::sin(te)});
        }
    auto exacta = Fisicas::crearCascoConvexo(esfera, false);
    auto simple = Fisicas::crearCascoConvexo(esfera, true);
    CHECK(exacta && exacta->getNumPoints() > Fisicas::kMaxPuntosCasco,
          "sin simplificar queda el casco exacto");
    CHECK(simple && simple->getNumPoints() <= Fisicas::kMaxPuntosCasco,
          "simplificado no pasa del maximo de puntos");
    auto cuboSimple = Fisicas::crearCascoConvexo(cubo, true);
    CHECK(cuboSimple && cuboSimple->getNumPoints() == 8,
          "un casco chico no se toca aunque se pida simplificar");

    CHECK(Fisicas::crearCascoConvexo({{0.f, 0.f, 0.f}, {1.f, 0.f, 0.f}, {0.f, 1.f, 0.f}}, true) ==
              nullptr,
          "con menos de 4 vertices no hay casco");
    // Cuatro puntos en un plano: el casco exacto se degenera y se usan tal cual.
    auto plano = Fisicas::crearCascoConvexo(
        {{0.f, 0.f, 0.f}, {1.f, 0.f, 0.f}, {0.f, 0.f, 1.f}, {1.f, 0.f, 1.f}}, false);
    CHECK(plano && plano->getNumPoints() == 4, "un plano conserva sus puntos");
}


// Capas de colision: dos capas que el proyecto marca como que no chocan se
// atraviesan (cuerpos, piso invisible y colliders sin cuerpo); CCD frena a un
// cuerpo rapido contra una pared fina; un cuerpo que no puede dormir sigue
// activo; y RigidBody se guarda en v4 solo si usa algo de esto.
void capasDeColisionCcdYDormir() {
    ConfigRendimiento& config = ConfigRendimiento::actual();
    const ConfigRendimiento::Fisica original = config.fisica;

    struct Cuerpo {
        GameObject objeto;
        RigidBody* rb = nullptr;
        Collider* col = nullptr;
        Cuerpo(float x, float y, float masa, float radio = 0.5f, bool caja = false,
               float ancho = 0.5f) {
            Transform* t = objeto.getComponent<Transform>();
            t->setTranslatef(x, y, 0.0f);
            std::unique_ptr<Collider> c;
            if (caja)
                c = std::make_unique<CubeCollider>(ancho, 5.0f, 5.0f, t, &objeto);
            else
                c = std::make_unique<EsfereCollider>(radio, t, &objeto);
            col = c.get();
            objeto.addComponent(std::move(c));
            auto cuerpo = std::make_unique<RigidBody>(col, masa);
            rb = cuerpo.get();
            objeto.addComponent(std::move(cuerpo));
        }
        btVector3 pos() const {
            btTransform t;
            rb->getRigidBody()->getMotionState()->getWorldTransform(t);
            return t.getOrigin();
        }
    };

    // 1. Matriz de capas en la configuracion.
    {
        ConfigRendimiento c;
        CHECK(c.fisica.chocan(0, 0) && c.fisica.chocan(3, 7), "sin matriz todo choca");
        c.fisica.fijarChocan(5, 2, false);
        CHECK(!c.fisica.chocan(2, 5) && !c.fisica.chocan(5, 2), "el par se guarda en los dos sentidos");
        CHECK(c.fisica.chocan(2, 2) && c.fisica.chocan(5, 5), "cada capa sigue chocando consigo");
        c.fisica.capas = {"Defecto", "Jugador", "Enemigos"};
        c.fisica.noChocan.push_back({40, 1});
        c.fisica.noChocan.push_back({5, 2});
        const ConfigRendimiento leida = ConfigRendimiento::desdeJson(c.aJson());
        CHECK(leida.fisica.capas.size() == 3 && leida.fisica.capas[1] == "Jugador",
              "los nombres de capa van y vuelven por JSON");
        CHECK(leida.fisica.noChocan.size() == 1 && !leida.fisica.chocan(2, 5),
              "noChocan se relee sin pares repetidos ni fuera de rango");
        c.fisica.fijarChocan(2, 5, true);
        CHECK(c.fisica.chocan(2, 5), "volver a habilitar el par lo saca de la matriz");
    }

    // 2. Dos esferas superpuestas sin gravedad: si chocan se separan; si sus
    //    capas no chocan quedan donde estan.
    for (bool chocan : {true, false}) {
        config.fisica = original;
        config.fisica.pisoInvisible = false;
        if (!chocan) config.fisica.fijarChocan(1, 2, false);
        Cuerpo a(0.0f, 10.0f, 1.0f), b(0.4f, 10.0f, 1.0f);
        a.rb->fijarCapaColision(1);
        b.rb->fijarCapaColision(2);
        BulletPhysicsAdapter fisica;
        fisica.fijarGravedad(0.0f, 0.0f, 0.0f);
        fisica.addRigidBody(a.rb);
        fisica.addRigidBody(b.rb);
        for (int i = 0; i < 30; ++i) fisica.stepSimulation(1.0f / 60.0f);
        const float separacion = b.pos().x() - a.pos().x();
        CHECK(chocan ? separacion > 0.9f : std::fabs(separacion - 0.4f) < 1e-3f,
              (chocan ? "dos capas que chocan se separan" : "dos capas que no chocan se atraviesan"));
        CHECK(fisica.estadisticas().paresFaseAncha == (chocan ? 1 : 0),
              (chocan ? "el par llega a la fase estrecha" : "el par se descarta en la fase ancha"));
        fisica.removeRigidBody(a.rb);
        fisica.removeRigidBody(b.rb);
    }

    // 3. Cambiar la matriz con los cuerpos ya en el mundo vuelve a filtrar.
    {
        config.fisica = original;
        config.fisica.pisoInvisible = false;
        Cuerpo a(0.0f, 10.0f, 1.0f), b(0.4f, 10.0f, 1.0f);
        b.rb->fijarCapaColision(3);
        BulletPhysicsAdapter fisica;
        fisica.fijarGravedad(0.0f, 0.0f, 0.0f);
        fisica.addRigidBody(a.rb);
        fisica.addRigidBody(b.rb);
        config.fisica.fijarChocan(0, 3, false);
        for (int i = 0; i < 30; ++i) fisica.stepSimulation(1.0f / 60.0f);
        CHECK(std::fabs(b.pos().x() - a.pos().x() - 0.4f) < 1e-3f,
              "la matriz nueva se aplica a los cuerpos que ya estaban");
        fisica.removeRigidBody(a.rb);
        fisica.removeRigidBody(b.rb);
    }

    // 4. El piso invisible es de la capa 0.
    {
        config.fisica = original;
        config.fisica.pisoInvisible = true;
        config.fisica.fijarChocan(0, 4, false);
        Cuerpo cae(0.0f, 1.0f, 1.0f);
        cae.rb->fijarCapaColision(4);
        BulletPhysicsAdapter fisica;
        fisica.addRigidBody(cae.rb);
        for (int i = 0; i < 120; ++i) fisica.stepSimulation(1.0f / 60.0f);
        CHECK(cae.pos().y() < -2.0f, "una capa que no choca con la 0 atraviesa el piso invisible");
        fisica.removeRigidBody(cae.rb);
    }

    // 5. Colliders sin cuerpo: siguen la misma matriz (sin cuerpo = capa 0).
    {
        config.fisica = original;
        GameObject sensor;
        sensor.getComponent<Transform>()->setTranslatef(0.0f, 0.0f, 0.0f);
        sensor.addComponent(std::make_unique<EsfereCollider>(1.0f, sensor.getComponent<Transform>(),
                                                             &sensor));
        Cuerpo cuerpo(0.5f, 0.0f, 0.0f);
        cuerpo.rb->fijarCapaColision(6);
        ListaDE<GameObject*> lista;
        lista.addLast(&sensor);
        lista.addLast(&cuerpo.objeto);
        DetectorColisionesSinCuerpo detector;
        CHECK(!detector.detectar(&lista).empty(), "sin matriz el sensor detecta al cuerpo");
        detector.limpiar();
        config.fisica.fijarChocan(0, 6, false);
        CHECK(detector.detectar(&lista).empty(), "con la capa excluida el sensor no lo detecta");
    }

    // 6. CCD: una esfera chica a 300 m/s contra una pared de 2 cm.
    for (int modo : {RigidBody::CcdApagado, RigidBody::CcdSiempre, RigidBody::CcdAutomatico}) {
        config.fisica = original;
        config.fisica.pisoInvisible = false;
        Cuerpo bala(-3.0f, 0.0f, 1.0f, 0.1f);
        Cuerpo pared(0.0f, 0.0f, 0.0f, 0.5f, true, 0.01f);
        bala.rb->fijarModoCcd(modo);
        BulletPhysicsAdapter fisica;
        fisica.fijarGravedad(0.0f, 0.0f, 0.0f);
        fisica.addRigidBody(bala.rb);
        fisica.addRigidBody(pared.rb);
        bala.rb->getRigidBody()->setLinearVelocity(btVector3(300.0f, 0.0f, 0.0f));
        for (int i = 0; i < 10; ++i) fisica.stepSimulation(1.0f / 60.0f);
        const bool cruzo = bala.pos().x() > 0.5f;
        CHECK(modo == RigidBody::CcdApagado ? cruzo : !cruzo,
              (modo == RigidBody::CcdApagado ? "sin CCD un cuerpo rapido atraviesa la pared fina"
                                             : "con CCD el cuerpo rapido no la atraviesa"));
        fisica.removeRigidBody(bala.rb);
        fisica.removeRigidBody(pared.rb);
    }

    // 7. Un cuerpo que no puede dormir sigue activo aunque el proyecto duerma.
    {
        config.fisica = original;
        config.fisica.dormir = true;
        Cuerpo quieto(0.0f, 20.0f, 1.0f);
        quieto.rb->fijarPuedeDormir(false);
        BulletPhysicsAdapter fisica;
        fisica.fijarGravedad(0.0f, 0.0f, 0.0f);
        fisica.addRigidBody(quieto.rb);
        for (int i = 0; i < 240; ++i) fisica.stepSimulation(1.0f / 60.0f);
        CHECK(quieto.rb->getRigidBody()->isActive(), "un cuerpo que no puede dormir sigue activo");
        fisica.removeRigidBody(quieto.rb);
    }
    config.fisica = original;

    // 7b. Raycast por capas (servicios v29): con la mascara de la capa 2 el
    //     rayo atraviesa la caja de la capa 1 y da en la de la capa 2.
    {
        config.fisica = original;
        config.fisica.pisoInvisible = false;
        Cuerpo cerca(0.0f, 0.0f, 0.0f, 0.5f, true), lejos(5.0f, 0.0f, 0.0f, 0.5f, true);
        cerca.rb->fijarCapaColision(1);
        lejos.rb->fijarCapaColision(2);
        BulletPhysicsAdapter fisica;
        fisica.addRigidBody(cerca.rb);
        fisica.addRigidBody(lejos.rb);
        const ResultadoRaycast todo = fisica.raycast(-5.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 20.0f, 0xFFFFFFFFu);
        const ResultadoRaycast capa2 = fisica.raycast(-5.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 20.0f, 1u << 2);
        const ResultadoRaycast nada = fisica.raycast(-5.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 20.0f, 1u << 5);
        CHECK(todo.impacto && todo.collider == cerca.col, "raycast sin mascara da en la primera caja");
        CHECK(capa2.impacto && capa2.collider == lejos.col, "raycast con la capa 2 atraviesa la capa 1");
        CHECK(!nada.impacto, "raycast con una capa vacia no da en nada");
        fisica.removeRigidBody(cerca.rb);
        fisica.removeRigidBody(lejos.rb);
    }
    config.fisica = original;

    // 7b2. Paso fijo: con hz=60 un cuadro de 1/30 s da dos subpasos y cada
    //      uno avisa con su duracion.
    {
        config.fisica = original;
        config.fisica.hz = 60;
        BulletPhysicsAdapter fisica;
        int avisos = 0;
        float ultimo = 0.0f;
        fisica.fijarAvisoPasoFijo([&](float s) { ++avisos; ultimo = s; });
        fisica.stepSimulation(1.0f / 30.0f);
        CHECK(avisos == 2, "un cuadro de 1/30 s con hz=60 avisa dos subpasos");
        CHECK(std::fabs(ultimo - 1.0f / 60.0f) < 1e-6f, "cada subpaso avisa 1/hz");
        fisica.fijarAvisoPasoFijo({});
        fisica.stepSimulation(1.0f / 30.0f);
        CHECK(avisos == 2, "sin aviso no se llama nada");
    }
    config.fisica = original;

    // 7c. Servicios v29 con la tabla real: mascara por nombre y perfil.
    {
        const MotorScript::ScriptServices* srv = MotorScript::tablaServicios();
        CHECK(srv && srv->version >= 29, "la tabla de servicios es v29");
        if (srv && srv->version >= 29) {
            config.fisica.capas = {"Defecto", "Jugador", "Enemigos"};
            CHECK(srv->mascaraDeCapa("Enemigos") == (1u << 2) && srv->mascaraDeCapa("Nada") == 0u,
                  "mascaraDeCapa da el bit de la capa por nombre");
            const ConfigRendimiento copia = config;
            CHECK(srv->calidadFijarPerfil("bajo") && std::string(srv->calidadPerfil()) == "bajo",
                  "calidadFijarPerfil aplica el perfil en memoria");
            CHECK(!srv->calidadFijarPerfil("ultra"), "un perfil desconocido se rechaza");
            config = copia;
            config.fisica = original;
        }
    }

    // 8. Guardado: v3 si no usa nada nuevo; v4 si usa capa, CCD o dormir.
    {
        const std::filesystem::path ruta =
            std::filesystem::temp_directory_path() / "funshi_rigidbody_capas.db";
        auto escribirYLeer = [&ruta](RigidBody& origen, RigidBody& destino,
                                     std::uint32_t& version) {
            {
                std::ofstream out(ruta, std::ios::binary | std::ios::trunc);
                origen.saveComponent(&out);
                out << "FIN";
            }
            {
                std::ifstream in(ruta, std::ios::binary);
                std::uint32_t marca = 0;
                in.read(reinterpret_cast<char*>(&marca), 4);
                in.read(reinterpret_cast<char*>(&version), 4);
            }
            std::ifstream in(ruta, std::ios::binary);
            destino.loadComponent(&in);
            char resto[3] = {};
            in.read(resto, 3);
            return std::string(resto, 3) == "FIN";
        };
        Cuerpo comun(0.0f, 0.0f, 1.0f), leido(0.0f, 0.0f, 1.0f);
        leido.rb->fijarCapaColision(9);
        std::uint32_t version = 0;
        const bool alineado3 = escribirYLeer(*comun.rb, *leido.rb, version);
        CHECK(version == 3, "un RigidBody comun se guarda en v3");
        CHECK(alineado3 && leido.rb->capaColision() == 0, "al leer v3 la capa vuelve a 0");

        comun.rb->fijarCapaColision(7);
        comun.rb->fijarModoCcd(RigidBody::CcdAutomatico);
        comun.rb->fijarPuedeDormir(false);
        Cuerpo otro(0.0f, 0.0f, 1.0f);
        const bool alineado4 = escribirYLeer(*comun.rb, *otro.rb, version);
        CHECK(version == 4, "con capa, CCD o sin dormir se guarda en v4");
        CHECK(alineado4 && otro.rb->capaColision() == 7 &&
                  otro.rb->modoCcd() == RigidBody::CcdAutomatico && !otro.rb->puedeDormirCuerpo(),
              "v4 relee capa, CCD y dormir");
        std::error_code ec;
        std::filesystem::remove(ruta, ec);
    }
}

// CapsuleCollider: shape de Bullet segun el eje, se apoya en el piso a la
// altura de su media longitud y guarda radio, altura y eje.
void capsulaColliderFormaYGuardado() {
    ConfigRendimiento& config = ConfigRendimiento::actual();
    const ConfigRendimiento::Fisica original = config.fisica;

    {
        GameObject o;
        CapsuleCollider c(0.5f, 1.0f, o.getComponent<Transform>(), &o);
        CHECK(c.getCollisionShape() && c.getCollisionShape()->getShapeType() == CAPSULE_SHAPE_PROXYTYPE,
              "la capsula usa btCapsuleShape");
        CHECK(static_cast<btCapsuleShape*>(c.getCollisionShape())->getUpAxis() == 1,
              "por defecto la capsula va en Y");
        c.setEje(CapsuleCollider::EjeX);
        CHECK(static_cast<btCapsuleShape*>(c.getCollisionShape())->getUpAxis() == 0,
              "al cambiar el eje se rearma la shape");
        float media[3];
        c.mediaCaja(media);
        CHECK(media[0] == 1.0f && media[1] == 0.5f && media[2] == 0.5f,
              "la caja de la capsula en X mide radio + altura/2 en X");
    }

    // Parada sobre el piso invisible (y = -1): el centro queda a 1 m.
    {
        config.fisica = original;
        config.fisica.pisoInvisible = true;
        GameObject o;
        Transform* t = o.getComponent<Transform>();
        t->setTranslatef(0.0f, 3.0f, 0.0f);
        auto col = std::make_unique<CapsuleCollider>(0.5f, 1.0f, t, &o);
        Collider* pc = col.get();
        o.addComponent(std::move(col));
        auto cuerpo = std::make_unique<RigidBody>(pc, 1.0f);
        RigidBody* rb = cuerpo.get();
        rb->fijarFreezeRotacion(true, true, true);
        o.addComponent(std::move(cuerpo));
        BulletPhysicsAdapter fisica;
        fisica.addRigidBody(rb);
        for (int i = 0; i < 240; ++i) fisica.stepSimulation(1.0f / 60.0f);
        btTransform tr;
        rb->getRigidBody()->getMotionState()->getWorldTransform(tr);
        CHECK(std::fabs(tr.getOrigin().y() - 0.0f) < 0.08f,
              "la capsula de 2 m queda parada con el centro a 1 m del piso");
        fisica.removeRigidBody(rb);
        config.fisica = original;
    }

    // Guardado y lectura.
    {
        const std::filesystem::path ruta =
            std::filesystem::temp_directory_path() / "funshi_capsula.db";
        GameObject a, b;
        CapsuleCollider origen(0.3f, 1.4f, a.getComponent<Transform>(), &a);
        origen.setEje(CapsuleCollider::EjeZ);
        {
            std::ofstream out(ruta, std::ios::binary | std::ios::trunc);
            origen.saveComponent(&out);
            out << "FIN";
        }
        CapsuleCollider leida(1.0f, 1.0f, b.getComponent<Transform>(), &b);
        std::ifstream in(ruta, std::ios::binary);
        leida.loadComponent(&in);
        char resto[3] = {};
        in.read(resto, 3);
        CHECK(std::string(resto, 3) == "FIN", "la lectura deja el flujo en el componente siguiente");
        CHECK(std::fabs(leida.getRadio() - 0.3f) < 1e-6f && std::fabs(leida.getAltura() - 1.4f) < 1e-6f &&
                  leida.getEje() == CapsuleCollider::EjeZ,
              "radio, altura y eje se releen");
        std::error_code ec;
        std::filesystem::remove(ruta, ec);
    }

    // MallaCollider concavo (soloEstatico + serializacion FMC2 retrocompatible).
    {
        const std::filesystem::path ruta =
            std::filesystem::temp_directory_path() / "funshi_malla_concava.db";
        GameObject a, b;
        MallaCollider origen(1.0f, a.getComponent<Transform>(), &a);
        CHECK(!origen.esConcava() && !origen.soloEstatico(),
              "MallaCollider arranca convexo y no soloEstatico");
        origen.setConcava(true);
        CHECK(origen.esConcava() && origen.soloEstatico(),
              "MallaCollider concavo se marca como soloEstatico");
        {
            std::ofstream out(ruta, std::ios::binary | std::ios::trunc);
            origen.saveComponent(&out);
            out << "FIN";
        }
        MallaCollider leida(1.0f, b.getComponent<Transform>(), &b);
        std::ifstream in(ruta, std::ios::binary);
        leida.loadComponent(&in);
        char resto[3] = {};
        in.read(resto, 3);
        CHECK(std::string(resto, 3) == "FIN" && leida.esConcava() && leida.soloEstatico(),
              "MallaCollider concavo conserva bandera FMC2 y alineacion de stream");
        std::error_code ec;
        std::filesystem::remove(ruta, ec);
    }

    // InputScripts: anti-pico al bloquear cursor (descarta warps de X11/GLFW).
    {
        InputScripts inp;
        inp.onMouseMove(100.0, 100.0);
        inp.avanzarFrame();
        inp.fijarCursorBloqueado(true);
        inp.onMouseMove(640.0, 360.0);
        CHECK(std::fabs(inp.deltaMouseX()) < 1e-5f && std::fabs(inp.deltaMouseY()) < 1e-5f,
              "fijarCursorBloqueado(true) descarta pico inicial de mouse");
        inp.avanzarFrame();
        inp.avanzarFrame();
        inp.avanzarFrame();
        inp.onMouseMove(650.0, 370.0);
        CHECK(std::fabs(inp.deltaMouseX() - 10.0f) < 1e-4f &&
                  std::fabs(inp.deltaMouseY() - 10.0f) < 1e-4f,
              "tras los frames de gracia InputScripts acumula delta normal");
    }

    // API v15 (fijarEtiqueta, rigidBodyFijarActivo/EstaActivo) + Servicios v30 (raycastIgnorando).
    {
        const auto* api = MotorScript::tablaApi();
        const auto* srv = MotorScript::tablaServicios();
        CHECK(api && api->version >= 15 && srv && srv->version >= 30,
              "tablaApi v15 y tablaServicios v30 presentes");
        GameObject origenObj, blancoObj;
        origenObj.getComponent<Transform>()->setTranslatef(0.0f, 1.0f, 0.0f);
        blancoObj.getComponent<Transform>()->setTranslatef(0.0f, 1.0f, -5.0f);
        auto col1 = std::make_unique<CubeCollider>(0.5f, origenObj.getComponent<Transform>(), &origenObj);
        Collider* pCol1 = col1.get();
        origenObj.addComponent(std::move(col1));
        auto rb1 = std::make_unique<RigidBody>(pCol1, 0.0f);
        RigidBody* pRb1 = rb1.get();
        origenObj.addComponent(std::move(rb1));

        auto col2 = std::make_unique<CubeCollider>(0.5f, blancoObj.getComponent<Transform>(), &blancoObj);
        Collider* pCol2 = col2.get();
        blancoObj.addComponent(std::move(col2));
        auto rb2 = std::make_unique<RigidBody>(pCol2, 0.0f);
        RigidBody* pRb2 = rb2.get();
        blancoObj.addComponent(std::move(rb2));

        api->fijarEtiqueta(&blancoObj, "EnemigoMuerto");
        CHECK(std::string(api->etiqueta(&blancoObj)) == "EnemigoMuerto",
              "api->fijarEtiqueta actualiza la etiqueta del objeto");
        CHECK(api->rigidBodyEstaActivo(&blancoObj), "rigidBodyEstaActivo inicia en true");
        CHECK(api->rigidBodyFijarActivo(&blancoObj, false) && !api->rigidBodyEstaActivo(&blancoObj),
              "rigidBodyFijarActivo desactiva el cuerpo");
        CHECK(api->rigidBodyFijarActivo(&blancoObj, true) && api->rigidBodyEstaActivo(&blancoObj),
              "rigidBodyFijarActivo reactiva el cuerpo");

        BulletPhysicsAdapter fisica;
        fisica.addRigidBody(pRb1);
        fisica.addRigidBody(pRb2);
        const ResultadoRaycast r = fisica.raycastIgnorando(
            0.0f, 1.0f, 0.0f, 0.0f, 0.0f, -1.0f, 20.0f, 0xFFFFFFFFu, &origenObj);
        CHECK(r.impacto && r.collider == pCol2 && r.distancia > 4.0f && r.distancia < 5.0f,
              "raycastIgnorando ignora el collider propio y golpea el objetivo detras");
        fisica.removeRigidBody(pRb2);
        fisica.removeRigidBody(pRb1);
    }

    // Bug 1: SceneRegistry::reparent(..., preservarPoseMundial = false) conserva local.
    {
        SceneRegistry reg;
        GameObject* root = reg.getRoot();
        GameObject* padre = reg.createObject(GameObjectFactory::createSimpleObject(root, "Padre"), root);
        GameObject* hijo = reg.createObject(GameObjectFactory::createSimpleObject(root, "Hijo"), root);
        padre->getComponent<Transform>()->setTranslatef(10.0f, 0.0f, -5.0f);
        hijo->getComponent<Transform>()->setTranslatef(0.0f, 1.0f, 0.0f);
        CHECK(reg.reparent(hijo, padre, false), "reparent con preservarPoseMundial=false retorna true");
        const float* loc = hijo->getComponent<Transform>()->getTranslatef();
        const float* glo = hijo->getGlobalTransform()->getTranslatef();
        CHECK(std::fabs(loc[0]) < 1e-4f && std::fabs(loc[1] - 1.0f) < 1e-4f && std::fabs(loc[2]) < 1e-4f &&
                  std::fabs(glo[0] - 10.0f) < 1e-4f && std::fabs(glo[2] + 5.0f) < 1e-4f,
              "reparent(false) mantiene local [0,1,0] y global [10,1,-5]");
    }

    // Bug 3: RigidBody estatico rotado por script actualiza broadphase AABB al instante.
    {
        const auto* api = MotorScript::tablaApi();
        GameObject puerta;
        puerta.getComponent<Transform>()->setTranslatef(0.0f, 1.0f, -3.0f);
        auto col = std::make_unique<CubeCollider>(0.5f, puerta.getComponent<Transform>(), &puerta);
        col->setHalfExtents(1.5f, 1.0f, 0.1f);
        col->getTransform()->setTranslatef(1.5f, 0.0f, 0.0f);  // Hoja desde X=0..3 sobre bisagra en X=0
        Collider* pCol = col.get();
        puerta.addComponent(std::move(col));
        auto rb = std::make_unique<RigidBody>(pCol, 0.0f);
        RigidBody* pRb = rb.get();
        puerta.addComponent(std::move(rb));

        BulletPhysicsAdapter fisica;
        fisica.addRigidBody(pRb);
        const ResultadoRaycast rCerrada = fisica.raycast(2.0f, 1.0f, 0.0f, 0.0f, 0.0f, -1.0f, 10.0f, 0xFFFFFFFFu);
        CHECK(rCerrada.impacto && rCerrada.collider == pCol,
              "puerta cerrada bloquea raycast en X=2");
        // Abrir 90 grados sobre bisagra Y: la hoja pasa a Z=-3..-6 en X=0
        api->fijarRotacionEjes(&puerta, 1.5707963f, 0.0f, 1.0f, 0.0f);
        const ResultadoRaycast rAbierta = fisica.raycast(2.0f, 1.0f, 0.0f, 0.0f, 0.0f, -1.0f, 10.0f, 0xFFFFFFFFu);
        const ResultadoRaycast rNuevaPos = fisica.raycast(-2.0f, 1.0f, -5.0f, 1.0f, 0.0f, 0.0f, 10.0f, 0xFFFFFFFFu);
        CHECK(!rAbierta.impacto && rNuevaPos.impacto && rNuevaPos.collider == pCol,
              "tras rotar puerta estatica 90° updateSingleAabb libera paso viejo y bloquea nueva pose");
        fisica.removeRigidBody(pRb);
    }

    // Mejora 7 + 9: SocketHueso + API v16 (posicionGlobal, adelanteGlobal, emisorFijarDireccion).
    {
        const auto* api = MotorScript::tablaApi();
        CHECK(api && api->version >= 16 && MotorScript::versionRuntimeScript >= 39,
              "API v16 y versionRuntimeScript >= 39");
        GameObject personaje, arma;
        personaje.getComponent<Transform>()->setTranslatef(4.0f, 0.0f, 2.0f);
        auto anim = std::make_unique<AnimadorEsqueletico>();
        AnimadorEsqueletico* pAnim = anim.get();
        personaje.addComponent(std::move(anim));

        DatosEsqueleto esq;
        Hueso h;
        h.nombre = "mano_der";
        h.offsetMatrix = glm::mat4(1.0f);
        esq.huesos.push_back(h);
        esq.mapaHuesos["mano_der"] = 0;
        NodoEsqueleto nodo;
        nodo.nombre = "mano_der";
        nodo.indicePadre = -1;
        nodo.indiceHueso = 0;
        nodo.transformLocal = glm::translate(glm::mat4(1.0f), glm::vec3(0.5f, 1.4f, -0.3f));
        esq.nodos.push_back(nodo);
        pAnim->evaluar(esq, 0.0f);

        arma.setParentEntity(&personaje);
        auto sock = std::make_unique<SocketHueso>();
        sock->setNombreHueso("mano_der");
        arma.addComponent(std::move(sock));
        arma.getComponent<Transform>()->setTranslatef(0.0f, 0.1f, 0.0f);

        CHECK(std::fabs(api->posicionGlobalX(&arma) - 4.5f) < 1e-3f &&
                  std::fabs(api->posicionGlobalY(&arma) - 1.5f) < 1e-3f &&
                  std::fabs(api->posicionGlobalZ(&arma) - 1.7f) < 1e-3f,
              "SocketHueso + posicionGlobalX/Y/Z siguen la pose exacta del hueso padre");

        float bx = 0, by = 0, bz = 0;
        CHECK(api->esqueletoPosicionHueso(&personaje, "mano_der", &bx, &by, &bz) &&
                  std::fabs(bx - 4.5f) < 1e-3f && std::fabs(by - 1.4f) < 1e-3f,
              "esqueletoPosicionHueso devuelve posicion mundial del hueso");

        auto em = std::make_unique<EmisorParticulas>();
        EmisorParticulas* pEm = em.get();
        arma.addComponent(std::move(em));
        CHECK(api->emisorFijarDireccion(&arma, 3.0f, 0.0f, 4.0f) &&
                  std::fabs(pEm->parametros().direccion[0] - 0.6f) < 1e-4f &&
                  std::fabs(pEm->parametros().direccion[2] - 0.8f) < 1e-4f,
              "emisorFijarDireccion normaliza y actualiza direccion del emisor");
    }

    // Mejora 8: Hitboxes compuestas por hijos (btCompoundShape reporta sub-collider exacto).
    {
        GameObject enemigo, hitboxCabeza;
        enemigo.getComponent<Transform>()->setTranslatef(0.0f, 0.0f, -6.0f);
        auto colTorso = std::make_unique<CubeCollider>(0.5f, enemigo.getComponent<Transform>(), &enemigo);
        colTorso->setHalfExtents(0.4f, 0.5f, 0.3f);
        colTorso->getTransform()->setTranslatef(0.0f, 0.9f, 0.0f);
        Collider* pTorso = colTorso.get();
        enemigo.addComponent(std::move(colTorso));

        hitboxCabeza.setParentEntity(&enemigo);
        hitboxCabeza.getComponent<Transform>()->setTranslatef(0.0f, 1.75f, 0.0f);
        auto colCab = std::make_unique<CubeCollider>(0.25f, hitboxCabeza.getComponent<Transform>(), &hitboxCabeza);
        colCab->setHalfExtents(0.22f, 0.22f, 0.22f);
        Collider* pCabeza = colCab.get();
        hitboxCabeza.addComponent(std::move(colCab));

        auto rb = std::make_unique<RigidBody>(pTorso, 0.0f);
        RigidBody* pRb = rb.get();
        enemigo.addComponent(std::move(rb));
        CHECK(pRb->esCompuesto(), "RigidBody detecta hitboxes hijas y crea btCompoundShape");

        BulletPhysicsAdapter fisica;
        fisica.addRigidBody(pRb);
        const ResultadoRaycast rCab = fisica.raycast(0.0f, 1.75f, 0.0f, 0.0f, 0.0f, -1.0f, 15.0f, 0xFFFFFFFFu);
        const ResultadoRaycast rTor = fisica.raycast(0.0f, 0.90f, 0.0f, 0.0f, 0.0f, -1.0f, 15.0f, 0xFFFFFFFFu);
        CHECK(rCab.impacto && rCab.collider == pCabeza &&
                  rTor.impacto && rTor.collider == pTorso,
              "raycast sobre btCompoundShape distingue Hitbox_Cabeza y Torso exactos");
        fisica.removeRigidBody(pRb);
    }

    // Mejora 6: NavGrid2D rodea un muro en U con A* + string-pulling.
    {
        NavGrid2D nav;
        const int W = 9, H = 9;
        std::vector<std::uint8_t> grid(static_cast<std::size_t>(W * H), NavGrid2D::Libre);
        // Muro vertical en x=4, z=1..7 bloqueando linea directa de (1,4) a (7,4)
        for (int z = 1; z <= 7; ++z) grid[static_cast<std::size_t>(z * W + 4)] = NavGrid2D::Bloqueada;
        nav.configurarManual(0.0f, 0.0f, 1.0f, W, H, grid, 0.0f);
        std::vector<std::array<float, 3>> ruta;
        const int n = nav.buscarCamino(1.5f, 0.0f, 4.5f, 7.5f, 0.0f, 4.5f, ruta, 32);
        CHECK(n >= 2 && std::fabs(ruta.back()[0] - 7.5f) < 0.6f && std::fabs(ruta.back()[2] - 4.5f) < 0.6f,
              "NavGrid2D encuentra ruta valida rodeando muro vertical");

        // Consultas repetidas sobre la misma grilla, tambien tras rehacerla
        // con otro tamano: mismas rutas que en una grilla recien armada.
        auto mismaRuta = [](const std::vector<std::array<float, 3>>& a,
                            const std::vector<std::array<float, 3>>& b) {
            return a == b;
        };
        NavGrid2D fresca;
        fresca.configurarManual(0.0f, 0.0f, 1.0f, W, H, grid, 0.0f);
        std::vector<std::array<float, 3>> rutaFresca;
        const int nVuelta = nav.buscarCamino(7.5f, 0.0f, 4.5f, 1.5f, 0.0f, 4.5f, ruta, 32);
        fresca.buscarCamino(7.5f, 0.0f, 4.5f, 1.5f, 0.0f, 4.5f, rutaFresca, 32);
        CHECK(nVuelta >= 2 && mismaRuta(ruta, rutaFresca),
              "NavGrid2D repite la ruta de una grilla nueva en consultas sucesivas");
        const int W2 = 15, H2 = 12;
        std::vector<std::uint8_t> grande(static_cast<std::size_t>(W2 * H2), NavGrid2D::Libre);
        for (int z = 0; z <= 9; ++z) grande[static_cast<std::size_t>(z * W2 + 7)] = NavGrid2D::Bloqueada;
        nav.configurarManual(0.0f, 0.0f, 1.0f, W2, H2, grande, 0.0f);
        NavGrid2D frescaGrande;
        frescaGrande.configurarManual(0.0f, 0.0f, 1.0f, W2, H2, grande, 0.0f);
        const int nGrande = nav.buscarCamino(1.5f, 0.0f, 2.5f, 13.5f, 0.0f, 2.5f, ruta, 32);
        frescaGrande.buscarCamino(1.5f, 0.0f, 2.5f, 13.5f, 0.0f, 2.5f, rutaFresca, 32);
        CHECK(nGrande >= 2 && mismaRuta(ruta, rutaFresca),
              "NavGrid2D rehecha con otro tamano da la ruta de una grilla nueva");
        nav.configurarManual(0.0f, 0.0f, 1.0f, W, H, grid, 0.0f);
        nav.buscarCamino(1.5f, 0.0f, 4.5f, 7.5f, 0.0f, 4.5f, ruta, 32);
        fresca.buscarCamino(1.5f, 0.0f, 4.5f, 7.5f, 0.0f, 4.5f, rutaFresca, 32);
        CHECK(mismaRuta(ruta, rutaFresca),
              "NavGrid2D vuelta al tamano chico da la ruta de una grilla nueva");
    }

    // Prioridad de render en Model (v3 retrocompatible para desempatar solapamientos).
    {
        CarpetaCanvas dir("model_render_priority_v3");
        {
            SceneRegistry reg;
            EventBus ev;
            AssetManager assets;
            EditorController editor(&reg, nullptr, &ev, &assets);
            SceneSerializer ser(&reg, &editor, &assets);
            GameObject* a = crearHijo(editor, reg.getRoot(), "MallaPrioritaria");
            auto ma = std::make_unique<Model>();
            ma->setPrioridadRender(5);
            a->addComponent(std::move(ma));
            GameObject* b = crearHijo(editor, reg.getRoot(), "MallaFondo");
            auto mb = std::make_unique<Model>();
            mb->setPrioridadRender(-20); // clamp a -8
            b->addComponent(std::move(mb));
            ser.save(dir.prefijo);
        }
        {
            SceneRegistry reg;
            EventBus ev;
            AssetManager assets;
            EditorController editor(&reg, nullptr, &ev, &assets);
            SceneSerializer ser(&reg, &editor, &assets);
            ser.load(dir.pathTxt, dir.semiPath);
            GameObject* a = buscarPorNombre(reg.getRoot(), "MallaPrioritaria");
            GameObject* b = buscarPorNombre(reg.getRoot(), "MallaFondo");
            Model* ma = a ? a->getComponent<Model>() : nullptr;
            Model* mb = b ? b->getComponent<Model>() : nullptr;
            CHECK(ma && ma->prioridadRender() == 5 && mb && mb->prioridadRender() == -8,
                  "Model serializa/deserializa prioridadRender (-8..+8) en v3 con clamp");
        }
    }

    // Regresion: RigidBody escalado con offset de CubeCollider no debe derivar
    // ni elevarse al sincronizar ida y vuelta (estatico y dinamico).
    {
        GameObject plato;
        plato.getComponent<Transform>()->setTranslatef(5.0f, 0.0f, -2.0f);
        plato.getComponent<Transform>()->setScalef(1.5f, 1.5f, 1.5f);
        auto col = std::make_unique<CubeCollider>(0.3f, plato.getComponent<Transform>(), &plato);
        col->setHalfExtents(0.24f, 0.26f, 0.03f);
        col->getTransform()->setTranslatef(0.0f, 0.30f, 0.0f);
        Collider* pCol = col.get();
        plato.addComponent(std::move(col));
        auto rb = std::make_unique<RigidBody>(pCol, 0.0f);
        RigidBody* pRb = rb.get();
        plato.addComponent(std::move(rb));
        pRb->setActivo(true);
        pRb->setDuenoActivo(true);
        for (int i = 0; i < 10; ++i) {
            plato.getComponent<Transform>()->setRotatef(-8.0f * static_cast<float>(i), 1.0f, 0.0f, 0.0f);
            pRb->syncGameObjectToPhysics(false);
            pRb->syncPhysicsToGameObject();
        }
        CHECK(std::fabs(plato.getComponent<Transform>()->getTranslatef()[1]) < 1e-4f,
              "RigidBody estatico escalado con offset mantiene Y=0 al rotar repetidamente");

        // Dinamico escalado con offset: ida y vuelta exacta sin deriva
        pRb->fijarMasa(1.0f);
        plato.getComponent<Transform>()->setTranslatef(5.0f, 2.0f, -2.0f);
        plato.getComponent<Transform>()->setRotatef(35.0f, 1.0f, 0.0f, 0.0f);
        pRb->syncGameObjectToPhysics(true);
        pRb->syncPhysicsToGameObject();
        const float* posFin = plato.getComponent<Transform>()->getTranslatef();
        CHECK(std::fabs(posFin[0] - 5.0f) < 1e-3f &&
                  std::fabs(posFin[1] - 2.0f) < 1e-3f &&
                  std::fabs(posFin[2] + 2.0f) < 1e-3f,
              "RigidBody dinamico escalado con offset conserva posicion exacta en syncPhysicsToGameObject");
    }

    // ApiScriptGameObject v17: modeloBoundsLocal + dinamica 3D nativa de RigidBody + setCollider
    {
        const auto* api = MotorScript::tablaApi();
        CHECK(api && api->version >= 17 && api->modeloBoundsLocal &&
                  api->rigidBodyAplicarImpulso && api->rigidBodyAplicarImpulsoEnPunto &&
                  api->rigidBodyAplicarTorque && api->rigidBodyFijarVelocidadLineal &&
                  api->rigidBodyObtenerVelocidadLineal && api->rigidBodyFijarVelocidadAngular &&
                  api->rigidBodyObtenerVelocidadAngular,
              "tablaApi v17 expone modeloBoundsLocal y dinamica 3D de RigidBody");

        GameObject prop;
        prop.getComponent<Transform>()->setTranslatef(1.0f, 2.0f, 3.0f);
        float mnx = 0, mny = 0, mnz = 0, mxx = 0, mxy = 0, mxz = 0;
        CHECK(!api->modeloBoundsLocal(&prop, &mnx, &mny, &mnz, &mxx, &mxy, &mxz),
              "modeloBoundsLocal devuelve false si el objeto no tiene Model");

        auto col1 = std::make_unique<CubeCollider>(0.5f, prop.getComponent<Transform>(), &prop);
        Collider* pCol1 = col1.get();
        prop.addComponent(std::move(col1));
        auto rb = std::make_unique<RigidBody>(pCol1, 0.0f);
        RigidBody* pRb = rb.get();
        prop.addComponent(std::move(rb));
        pRb->setActivo(true);
        pRb->setDuenoActivo(true);

        // Estatico (masa == 0) rechaza impulsos y velocidades
        CHECK(!api->rigidBodyAplicarImpulso(&prop, 0.0f, 5.0f, 0.0f) &&
                  !api->rigidBodyFijarVelocidadLineal(&prop, 1.0f, 0.0f, 0.0f),
              "RigidBody estatico (masa=0) rechaza impulsos y velocidades");

        // Dinamico: impulso central, impulso descentrado en punto mundial, torque y velocidades
        pRb->fijarMasa(2.0f);
        CHECK(!api->rigidBodyAplicarImpulso(&prop, std::numeric_limits<float>::quiet_NaN(), 0.0f, 0.0f),
              "rigidBodyAplicarImpulso rechaza NaN");
        CHECK(api->rigidBodyAplicarImpulso(&prop, 4.0f, 0.0f, -2.0f),
              "rigidBodyAplicarImpulso aplica impulso central en cuerpo dinamico");
        float vx = 0, vy = 0, vz = 0;
        CHECK(api->rigidBodyObtenerVelocidadLineal(&prop, &vx, &vy, &vz) &&
                  std::fabs(vx - 2.0f) < 1e-3f && std::fabs(vz + 1.0f) < 1e-3f,
              "impulso central (4,0,-2) sobre masa=2 produce v=(2,0,-1)");

        // Impulso en punto descentrado (+0.4 en Y sobre centro de masa) genera giro angular en X
        CHECK(api->rigidBodyFijarVelocidadLineal(&prop, 0.0f, 0.0f, 0.0f) &&
                  api->rigidBodyFijarVelocidadAngular(&prop, 0.0f, 0.0f, 0.0f),
              "fijarVelocidadLineal/Angular resetea el cuerpo");
        CHECK(api->rigidBodyAplicarImpulsoEnPunto(&prop, 0.0f, 0.0f, -3.0f, 1.0f, 2.4f, 3.0f),
              "rigidBodyAplicarImpulsoEnPunto acepta punto mundial");
        float wx = 0, wy = 0, wz = 0;
        CHECK(api->rigidBodyObtenerVelocidadAngular(&prop, &wx, &wy, &wz) && wx < -0.1f,
              "impulso -Z arriba del centro de masa induce rotacion angular negativa en X");

        CHECK(api->rigidBodyAplicarTorque(&prop, 0.0f, 2.0f, 0.0f) &&
                  api->rigidBodyObtenerVelocidadAngular(&prop, &wx, &wy, &wz) && wy > 0.1f,
              "rigidBodyAplicarTorque induce velocidad angular en Y");

        // setCollider seguro
        auto col2 = std::make_unique<EsfereCollider>(0.4f, prop.getComponent<Transform>(), &prop);
        Collider* pCol2 = col2.get();
        pRb->detachCollider();
        prop.deleteComponent(pCol1);
        prop.addComponent(std::move(col2));
        pRb->setCollider(pCol2);
        CHECK(pRb->getCollider() == pCol2 && pRb->getRigidBody() != nullptr,
              "RigidBody::setCollider reconecta el cuerpo fisico tras reemplazar collider");
    }

    // A1: Cache de Entity::getGlobalTransform() + atajo padre identidad + invalidacion por setters
    {
        auto padre = GameObjectFactory::createSimpleObject(nullptr, "PadreCache");
        auto hijo = GameObjectFactory::createSimpleObject(nullptr, "HijoCache");
        hijo->setParentEntity(padre.get());
        Transform* tPadre = padre->getComponent<Transform>();
        Transform* tHijo = hijo->getComponent<Transform>();
        tHijo->setTranslatef(2.0f, 3.0f, -1.0f);

        // Con padre en identidad, el atajo O(1) devuelve directamente el Transform local.
        Transform* g0 = hijo->getGlobalTransform();
        CHECK(g0 == tHijo && std::fabs(g0->getTranslatef()[0] - 2.0f) < 1e-5f,
              "getGlobalTransform aplica atajo O(1) cuando el padre esta en identidad");

        // Mover padre: calcula global y cachea.
        tPadre->setTranslatef(10.0f, 0.0f, 5.0f);
        Transform* g1 = hijo->getGlobalTransform();
        Transform* g2 = hijo->getGlobalTransform();
        CHECK(g1 != tHijo && g1 == g2 &&
                  std::fabs(g1->getTranslatef()[0] - 12.0f) < 1e-4f &&
                  std::fabs(g1->getTranslatef()[2] - 4.0f) < 1e-4f,
              "getGlobalTransform calcula y reutiliza cache cuando padre y local no cambiaron");

        // Escritura por setter de un solo eje del hijo: debe invalidar.
        tHijo->setTranslatef(6.0f, 3.0f, -1.0f);
        Transform* g3 = hijo->getGlobalTransform();
        CHECK(g3 == g1 && std::fabs(g3->getTranslatef()[0] - 16.0f) < 1e-4f,
              "getGlobalTransform refleja un setter del hijo en la misma direccion");

        // Escritura por setter de un solo eje del padre: tambien debe invalidar.
        tPadre->setTranslatef(10.0f, 0.0f, -2.0f);
        Transform* g4 = hijo->getGlobalTransform();
        CHECK(g4 == g1 && std::fabs(g4->getTranslatef()[2] + 3.0f) < 1e-4f,
              "getGlobalTransform refleja un setter del padre en la misma direccion");
    }

    // A3: Indice O(1) por etiqueta en SceneRegistry (alta, cambio dinamico de tag, borrado y clear)
    {
        SceneRegistry reg;
        GameObject* raiz = reg.getRoot();
        GameObject* e1 = reg.createObject(GameObjectFactory::createSimpleObject(raiz, "E1"), raiz);
        GameObject* e2 = reg.createObject(GameObjectFactory::createSimpleObject(raiz, "E2"), raiz);
        GameObject* p1 = reg.createObject(GameObjectFactory::createSimpleObject(raiz, "P1"), raiz);
        e1->setTag("Enemigo");
        e2->setTag("Enemigo");
        p1->setTag("Puerta");

        CHECK(reg.obtenerObjetosPorEtiqueta("Enemigo").size() == 2 &&
                  reg.obtenerObjetosPorEtiqueta("Puerta").size() == 1 &&
                  reg.obtenerObjetosPorEtiqueta("Inexistente").empty(),
              "SceneRegistry::obtenerObjetosPorEtiqueta devuelve conjuntos exactos tras setTag");

        // Cambio dinamico de etiqueta invalida el indice automaticamente.
        e2->setTag("Aliado");
        CHECK(reg.obtenerObjetosPorEtiqueta("Enemigo").size() == 1 &&
                  reg.obtenerObjetosPorEtiqueta("Aliado").size() == 1,
              "SceneRegistry invalida el indice por etiqueta tras setTag dinamico");

        // Borrado actualiza el indice sin punteros colgantes.
        reg.deleteObject(e1);
        CHECK(reg.obtenerObjetosPorEtiqueta("Enemigo").empty(),
              "SceneRegistry actualiza el indice por etiqueta tras deleteObject");

        reg.clear();
        CHECK(reg.obtenerObjetosPorEtiqueta("Puerta").empty() &&
                  reg.obtenerObjetosPorEtiqueta("Aliado").empty(),
              "SceneRegistry::clear vacia el indice por etiqueta");
    }

    // Regresion: reemplazar un Collider en un objeto con RigidBody y guardar/recargar
    // debe serializar RigidBody despues del nuevo Collider para que no se pierda al cargar.
    {
        CarpetaCanvas dir("rigidbody_despues_de_collider");
        {
            SceneRegistry reg;
            EventBus ev;
            AssetManager assets;
            EditorController editor(&reg, nullptr, &ev, &assets);
            SceneSerializer ser(&reg, &editor, &assets);
            GameObject* obj = crearHijo(editor, reg.getRoot(), "CajaConRb");
            auto col1 = std::make_unique<CubeCollider>(0.5f, obj->getComponent<Transform>(), obj);
            Collider* pCol1 = col1.get();
            obj->addComponent(std::move(col1));
            auto rb = std::make_unique<RigidBody>(pCol1, 0.0f);
            RigidBody* pRb = rb.get();
            obj->addComponent(std::move(rb));
            // Reemplazar collider: ahora RigidBody queda ANTES que col2 en la lista!
            pRb->detachCollider();
            obj->deleteComponent(pCol1);
            auto col2 = std::make_unique<EsfereCollider>(0.75f, obj->getComponent<Transform>(), obj);
            Collider* pCol2 = col2.get();
            obj->addComponent(std::move(col2));
            pRb->setCollider(pCol2);
            ser.save(dir.prefijo);
        }
        {
            SceneRegistry reg;
            EventBus ev;
            AssetManager assets;
            EditorController editor(&reg, nullptr, &ev, &assets);
            SceneSerializer ser(&reg, &editor, &assets);
            ser.load(dir.pathTxt, dir.semiPath);
            GameObject* obj = buscarPorNombre(reg.getRoot(), "CajaConRb");
            auto* col = obj ? obj->getComponent<EsfereCollider>() : nullptr;
            auto* rb = obj ? obj->getComponent<RigidBody>() : nullptr;
            CHECK(obj && col != nullptr && rb != nullptr && rb->getCollider() == col,
                  "RigidBody sobrevive al guardado/recarga tras reemplazar su Collider previo");
        }
    }

    // v43 (M-4, M-5, M-7, M-8, M-9, M-10, M-11): serializacion CanvasUI nuevos +
    // ScriptServices v32 + FUNSHI_HOME en directorioGuardadoJuego.
    {
        CarpetaCanvas dir("canvas_controles_v43");
        {
            SceneRegistry reg;
            EventBus ev;
            AssetManager assets;
            EditorController editor(&reg, nullptr, &ev, &assets);
            SceneSerializer ser(&reg, &editor, &assets);
            GameObject* canvas = crearHijo(editor, reg.getRoot(), "CanvasV43");
            canvas->addComponent(std::make_unique<Canvas>());
            GameObject* grp = crearHijo(editor, canvas, "FilaOpciones");
            grp->addComponent(std::make_unique<RectTransformUI>());
            auto g = std::make_unique<GrupoUI>();
            g->datos().alfa = 0.45f;
            g->datos().interactivo = false;
            grp->addComponent(std::move(g));

            GameObject* sld = crearHijo(editor, grp, "SliderVol");
            sld->addComponent(std::make_unique<RectTransformUI>());
            auto sl = std::make_unique<DeslizadorUI>();
            sl->datos().valorMin = 0.0f;
            sl->datos().valorMax = 10.0f;
            sl->datos().paso = 0.5f;
            sl->datos().valor = 7.5f;
            sld->addComponent(std::move(sl));

            GameObject* chk = crearHijo(editor, grp, "CheckVsync");
            chk->addComponent(std::make_unique<RectTransformUI>());
            auto cb = std::make_unique<CasillaUI>();
            cb->datos().marcada = true;
            chk->addComponent(std::move(cb));

            GameObject* dd = crearHijo(editor, grp, "DropRes");
            dd->addComponent(std::make_unique<RectTransformUI>());
            auto dl = std::make_unique<DesplegableUI>();
            dl->datos().opciones = {"720p", "1080p", "1440p"};
            dl->datos().indiceSeleccionado = 2;
            dd->addComponent(std::move(dl));

            ser.save(dir.prefijo);
        }
        {
            SceneRegistry reg;
            EventBus ev;
            AssetManager assets;
            EditorController editor(&reg, nullptr, &ev, &assets);
            SceneSerializer ser(&reg, &editor, &assets);
            ser.load(dir.pathTxt, dir.semiPath);
            GameObject* grp = buscarPorNombre(reg.getRoot(), "FilaOpciones");
            GameObject* sld = buscarPorNombre(reg.getRoot(), "SliderVol");
            GameObject* chk = buscarPorNombre(reg.getRoot(), "CheckVsync");
            GameObject* dd = buscarPorNombre(reg.getRoot(), "DropRes");
            CHECK(grp && grp->getComponent<GrupoUI>() &&
                      std::fabs(grp->getComponent<GrupoUI>()->datos().alfa - 0.45f) < 1e-4f &&
                      !grp->getComponent<GrupoUI>()->datos().interactivo,
                  "GrupoUI sobrevive a serializacion/deserializacion");
            CHECK(sld && sld->getComponent<DeslizadorUI>() &&
                      std::fabs(sld->getComponent<DeslizadorUI>()->datos().valor - 7.5f) < 1e-4f &&
                      std::fabs(sld->getComponent<DeslizadorUI>()->datos().paso - 0.5f) < 1e-4f,
                  "DeslizadorUI sobrevive a serializacion/deserializacion");
            CHECK(chk && chk->getComponent<CasillaUI>() &&
                      chk->getComponent<CasillaUI>()->datos().marcada,
                  "CasillaUI sobrevive a serializacion/deserializacion");
            CHECK(dd && dd->getComponent<DesplegableUI>() &&
                      dd->getComponent<DesplegableUI>()->datos().opciones.size() == 3 &&
                      dd->getComponent<DesplegableUI>()->datos().opciones[2] == "1440p" &&
                      dd->getComponent<DesplegableUI>()->datos().indiceSeleccionado == 2,
                  "DesplegableUI sobrevive a serializacion/deserializacion");
        }

        // ScriptServices v32: escalaTiempo, cerrarJuego, pantallaCarga, cantidadObjetosPorEtiqueta.
        const auto* srv = MotorScript::tablaServicios();
        CHECK(srv && srv->version >= 32 && srv->cerrarJuego && srv->fijarEscalaTiempo &&
                  srv->escalaTiempo && srv->deltaTimeSinEscala &&
                  srv->cantidadObjetosPorEtiqueta && srv->cantidadObjetosPorNombre &&
                  srv->volumenEfectos && srv->fijarVolumenSonido &&
                  srv->reproducirSonidoEnConAtenuacion && srv->fijarAtenuacionSonido &&
                  srv->ventanaAncho && srv->ventanaFijarResolucion &&
                  srv->pantallaCargaFijarActiva && srv->pantallaCargaVisible &&
                  srv->interfazNativaEstablecerAlfaGrupo && srv->interfazNativaValor &&
                  srv->interfazNativaMarcado && srv->interfazNativaIndiceSeleccionado,
              "ScriptServices v32 expone toda la nueva API");

        MotorScript::reiniciarEstadoRuntimeV32();
        srv->fijarEscalaTiempo(0.25f);
        MotorScript::fijarDeltaTimeSinEscala(0.016f);
        CHECK(std::fabs(srv->escalaTiempo() - 0.25f) < 1e-5f &&
                  std::fabs(srv->deltaTimeSinEscala() - 0.016f) < 1e-5f,
              "escalaTiempo y deltaTimeSinEscala funcionan");
        CHECK(!MotorScript::cierreJuegoSolicitado(), "sin pedir cierreJuego la bandera es false");
        srv->cerrarJuego();
        CHECK(MotorScript::cierreJuegoSolicitado(), "cerrarJuego activa la bandera");
        CHECK(MotorScript::consumirSolicitudCierreJuego() &&
                  !MotorScript::cierreJuegoSolicitado(),
              "cerrarJuego activa la solicitud y consumirSolicitudCierreJuego la resetea");

        // v0.0.45: version semantica normalizada de API (X.Y.Z) + M-3 limpieza al parar Play.
        CHECK(MotorScript::versionApiMayor == 0 && MotorScript::versionApiMenor == 0 &&
                  MotorScript::versionApiParche == 45 &&
                  std::string(MotorScript::versionApiTexto) == "0.0.45" &&
                  std::string(MotorScript::versionApiEtiqueta) == "v0.0.45" &&
                  MotorScript::versionRuntimeScript == 45 &&
                  MotorScript::tablaApi() && MotorScript::tablaApi()->version >= 19,
              "API normalizada al formato del motor v0.0.45");

        // v0.0.44 M-3: reiniciarEstadoRuntimeV32 restaura pantalla de carga completa
        // y capturar/restaurarEstadoVentanaEditor devuelve la ventana del editor.
        srv->pantallaCargaFijarActiva(false);
        srv->pantallaCargaFijarTexto("Personalizado");
        srv->pantallaCargaFijarImagen("ui/carga.png");
        CHECK(!MotorScript::estadoPantallaCarga().habilitada &&
                  std::string(MotorScript::estadoPantallaCarga().texto) == "Personalizado",
              "scripts pueden desactivar y personalizar pantalla de carga en Play");
        MotorScript::reiniciarEstadoRuntimeV32();
        CHECK(MotorScript::estadoPantallaCarga().habilitada &&
                  !MotorScript::estadoPantallaCarga().visible &&
                  std::string(MotorScript::estadoPantallaCarga().texto) == "Cargando..." &&
                  MotorScript::estadoPantallaCarga().rutaImagen[0] == '\0',
              "al parar Play la pantalla de carga vuelve habilitada y con valores por defecto");

        srv->ventanaFijarResolucion(1600, 900);
        srv->ventanaFijarPantallaCompleta(false);
        srv->ventanaFijarVsync(true);
        MotorScript::capturarEstadoVentanaEditor();
        srv->ventanaFijarResolucion(800, 600);
        srv->ventanaFijarPantallaCompleta(true);
        srv->ventanaFijarVsync(false);
        CHECK(srv->ventanaAncho() == 800 && srv->ventanaAlto() == 600 &&
                  srv->ventanaPantallaCompleta() && !srv->ventanaVsync(),
              "scripts cambian ventana en Play");
        MotorScript::restaurarEstadoVentanaEditorSiModificada();
        CHECK(srv->ventanaAncho() == 1600 && srv->ventanaAlto() == 900 &&
                  !srv->ventanaPantallaCompleta() && srv->ventanaVsync(),
              "al parar Play se restaura resolucion, pantalla completa y VSync del editor");
        srv->pantallaCargaFijarTexto("Cargando nivel...");
        srv->pantallaCargaFijarActiva(true);
        MotorScript::fijarPantallaCargaVisibleMotor(true);
        CHECK(srv->pantallaCargaVisible() &&
                  std::string(MotorScript::estadoPantallaCarga().texto) == "Cargando nivel...",
              "pantallaCarga guarda configuracion y reporta visibilidad");
        MotorScript::reiniciarEstadoRuntimeV32();

        SceneRegistry regCnt;
        GameObject* a1 = regCnt.createObject(GameObjectFactory::createSimpleObject(regCnt.getRoot(), "Puerta"), regCnt.getRoot());
        GameObject* cont = regCnt.createObject(GameObjectFactory::createSimpleObject(regCnt.getRoot(), "Sala"), regCnt.getRoot());
        GameObject* a2 = regCnt.createObject(GameObjectFactory::createSimpleObject(cont, "Puerta"), cont);
        a1->setTag("Puerta");
        a2->setTag("Puerta");
        MotorScript::inyectarServiciosScript(nullptr, &regCnt, nullptr);
        void* buf1[1] = {nullptr};
        CHECK(srv->cantidadObjetosPorEtiqueta("Puerta") == 2 &&
                  srv->objetosPorEtiqueta("Puerta", buf1, 1) == 2 &&
                  buf1[0] != nullptr &&
                  srv->cantidadObjetosPorNombre("Puerta") == 2 &&
                  srv->cantidadObjetosPorEtiqueta("Inexistente") == 0,
              "cantidadObjetosPorEtiqueta y cantidadObjetosPorNombre devuelven conteo exacto");
        MotorScript::inyectarServiciosScript(nullptr, nullptr, nullptr);

        // M-11: directorioGuardadoJuego respeta FUNSHI_HOME (cuando FUNSHI_SAVE_DIR esta vacio).
        const auto leerEnv = [](const char* k) -> std::string {
            const char* v = std::getenv(k);
            return v ? std::string(v) : std::string();
        };
        const std::string prevSave = leerEnv("FUNSHI_SAVE_DIR");
        const std::string prevHome = leerEnv("FUNSHI_HOME");
        const std::string prevData = leerEnv("FUNSHI_DATA_DIR");
#ifdef _WIN32
        _putenv_s("FUNSHI_SAVE_DIR", "");
        _putenv_s("FUNSHI_DATA_DIR", "");
        _putenv_s("FUNSHI_HOME", "/tmp/funshi_home_test_m11");
#else
        unsetenv("FUNSHI_SAVE_DIR");
        unsetenv("FUNSHI_DATA_DIR");
        setenv("FUNSHI_HOME", "/tmp/funshi_home_test_m11", 1);
#endif
        const std::string rutaSave = ProjectPaths::directorioGuardadoJuego("RecuerdosTest");
        CHECK(rutaSave.find("funshi_home_test_m11") != std::string::npos &&
                  rutaSave.find("RecuerdosTest") != std::string::npos,
              "directorioGuardadoJuego respeta FUNSHI_HOME: " + rutaSave);
#ifdef _WIN32
        _putenv_s("FUNSHI_SAVE_DIR", prevSave.c_str());
        _putenv_s("FUNSHI_DATA_DIR", prevData.c_str());
        _putenv_s("FUNSHI_HOME", prevHome.c_str());
#else
        if (prevSave.empty()) unsetenv("FUNSHI_SAVE_DIR"); else setenv("FUNSHI_SAVE_DIR", prevSave.c_str(), 1);
        if (prevData.empty()) unsetenv("FUNSHI_DATA_DIR"); else setenv("FUNSHI_DATA_DIR", prevData.c_str(), 1);
        if (prevHome.empty()) unsetenv("FUNSHI_HOME"); else setenv("FUNSHI_HOME", prevHome.c_str(), 1);
#endif
    }
}
