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
#include "../FunshiEngineGL/src/Comandos/Componentes/AgregarComponenteComando.h"
#include "../FunshiEngineGL/src/Comandos/Objetos/BorrarObjetoComando.h"
#include "../FunshiEngineGL/src/Comandos/Objetos/CrearObjetoComando.h"
#include "../FunshiEngineGL/src/GUI/SceneGUI/MenuCrearInterfaz.h"
#include "../FunshiEngineGL/src/Objetos/ClonadorObjetos.h"
#include <ImGuiColorTextEdit/TextEditor.h>
#include "../FunshiEngineGL/src/Objetos/Componentes/Render/SpriteRenderer.h"
#include "../FunshiEngineGL/src/Scenes/Editor/HerramientaCanvas.h"
#include "../FunshiEngineGL/src/Scenes/Editor/SeleccionMultiple.h"
#include "../FunshiEngineGL/src/Scenes/Juego/RecolectorCanvas.h"

#include <cstdint>

// Las escenas viejas pueden traer un bloque de la interfaz nativa anterior.
// Este componente de prueba escribe ese mismo formato con su mismo nombre de
// tipo para comprobar que la carga lo salta sin desalinear lo que sigue.
class UIComponent : public Component {
protected:
    void serializeComponent(std::ofstream* file) override {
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
    void deserializeComponent(std::ifstream*) override {}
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
