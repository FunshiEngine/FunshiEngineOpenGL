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
