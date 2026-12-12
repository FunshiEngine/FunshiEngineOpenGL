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

#include "../FunshiEngineGL/src/Objetos/Componentes/Escena/PropiedadesEscena.h"
#include "../FunshiEngineGL/src/Scenes/Registro/PropiedadesEscenaRaiz.h"

namespace {

struct CarpetaEscena {
    TempPruebas::CarpetaPrueba carpeta;
    std::string prefijo;
    std::string pathTxt;
    std::string semiPath;

    explicit CarpetaEscena(const char* nombre) : carpeta(nombre) {
        const fs::path base = carpeta.ruta();
        std::error_code ec;
        fs::create_directories(base / "Scene", ec);
        prefijo = (base / "Scene").string();
        pathTxt = (base / "SceneBBDDObjetos.txt").string();
        semiPath = (base / "Scene").string() + "/";
    }
};

std::string leerBinario(const std::string& ruta) {
    std::ifstream in(ruta, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in),
                       std::istreambuf_iterator<char>());
}

} // namespace

// --- Las propiedades de la escena se guardan y se recargan --------------------
void propiedadesDeEscenaSobrevivenElGuardado() {
    CarpetaEscena dir("funshi_propiedades_escena");
    {
        SceneRegistry registry;
        EventBus events;
        AssetManager assets;
        EditorController editor(&registry, nullptr, &events, &assets);
        SceneSerializer serializer(&registry, &editor, &assets);
        PropiedadesEscena* props = PropiedadesEscenaRaiz::de(&registry);
        CHECK(props != nullptr, "una escena nueva trae sus propiedades");
        if (!props) return;
        props->fijarLuzAmbiente(0.5f, 0.25f, 0.125f);
        props->fijarNieblaActiva(true);
        props->fijarNieblaColor(0.1f, 0.2f, 0.3f);
        props->fijarNieblaDistancias(4.0f, 40.0f);
        props->fijarGravedad(0.0f, -3.5f, 1.0f);
        props->fijarFondo2DPropio(true);
        props->fijarFondo2D(0.9f, 0.8f, 0.7f);
        auto obj = GameObjectFactory::createSimpleObject(registry.getRoot());
        editor.createGameObject(std::move(obj), registry.getRoot());
        serializer.save(dir.prefijo);
    }

    // En el binario de la raiz las propiedades van ultimas: un motor viejo
    // que no las conoce corta la lectura ahi sin perder nada mas.
    const std::string raizBin = leerBinario(dir.semiPath + "ObjectN0.db");
    const std::size_t posProps = raizBin.rfind("PropiedadesEscena");
    const std::size_t posTransform = raizBin.rfind("Transform");
    CHECK(posProps != std::string::npos,
          "las propiedades se escriben en el binario de la raiz");
    CHECK(posTransform == std::string::npos || posTransform < posProps,
          "las propiedades son el ultimo componente de la raiz");

    {
        SceneRegistry registry;
        EventBus events;
        AssetManager assets;
        EditorController editor(&registry, nullptr, &events, &assets);
        SceneSerializer serializer(&registry, &editor, &assets);
        serializer.load(dir.pathTxt, dir.semiPath);
        PropiedadesEscena* props = PropiedadesEscenaRaiz::de(&registry);
        CHECK(props != nullptr, "la escena recargada trae sus propiedades");
        if (!props) return;
        int cantidad = 0;
        ListaDE<Component*>* comps = registry.getRoot()->getComponents();
        for (Position<Component*>* p = comps->isEmpty() ? nullptr : comps->first(); p;
             p = (p != comps->last()) ? comps->next(p) : nullptr)
            if (dynamic_cast<PropiedadesEscena*>(p->getElement())) ++cantidad;
        CHECK(cantidad == 1, "la raiz recargada tiene un solo juego de propiedades");
        CHECK(std::abs(props->luzAmbiente()[0] - 0.5f) < 1e-5f &&
                  std::abs(props->luzAmbiente()[2] - 0.125f) < 1e-5f,
              "la luz ambiente se recarga");
        CHECK(props->nieblaActiva() &&
                  std::abs(props->nieblaColor()[1] - 0.2f) < 1e-5f &&
                  std::abs(props->nieblaInicio() - 4.0f) < 1e-5f &&
                  std::abs(props->nieblaFin() - 40.0f) < 1e-5f,
              "la niebla se recarga");
        CHECK(std::abs(props->gravedad()[1] + 3.5f) < 1e-5f &&
                  std::abs(props->gravedad()[2] - 1.0f) < 1e-5f,
              "la gravedad se recarga");
        CHECK(props->fondo2DPropio() && std::abs(props->fondo2D()[0] - 0.9f) < 1e-5f,
              "el fondo 2D se recarga");
    }
}

// --- Una escena guardada sin propiedades toma la niebla de su Skybox ---------
void escenaViejaTomaLaNieblaDelSkybox() {
    CarpetaEscena dir("funshi_propiedades_migracion");
    {
        SceneRegistry registry;
        EventBus events;
        AssetManager assets;
        EditorController editor(&registry, nullptr, &events, &assets);
        SceneSerializer serializer(&registry, &editor, &assets);
        GameObject* raiz = registry.getRoot();
        // Como una escena de antes: la raiz sin propiedades.
        if (PropiedadesEscena* props = PropiedadesEscenaRaiz::de(raiz))
            raiz->deleteComponent(props);
        CHECK(PropiedadesEscenaRaiz::de(raiz) == nullptr,
              "la raiz queda sin propiedades, como una escena vieja");

        auto cieloObj = GameObjectFactory::createSimpleObject(raiz);
        auto* sky = new Skybox();
        sky->setFogEnabled(true);
        sky->setFogColor(0.3f, 0.4f, 0.5f);
        sky->setFogStart(7.0f);
        sky->setFogEnd(70.0f);
        cieloObj->addComponent(std::unique_ptr<Component>(sky));
        editor.createGameObject(std::move(cieloObj), raiz);
        serializer.save(dir.prefijo);
    }

    const std::string raizBin = leerBinario(dir.semiPath + "ObjectN0.db");
    CHECK(raizBin.find("PropiedadesEscena") == std::string::npos,
          "el binario de la raiz se guardo sin propiedades");

    {
        SceneRegistry registry;
        EventBus events;
        AssetManager assets;
        EditorController editor(&registry, nullptr, &events, &assets);
        SceneSerializer serializer(&registry, &editor, &assets);
        serializer.load(dir.pathTxt, dir.semiPath);
        PropiedadesEscena* props = PropiedadesEscenaRaiz::de(&registry);
        CHECK(props != nullptr, "al cargar una escena vieja se crean sus propiedades");
        if (!props) return;
        CHECK(props->nieblaActiva() &&
                  std::abs(props->nieblaColor()[0] - 0.3f) < 1e-5f &&
                  std::abs(props->nieblaInicio() - 7.0f) < 1e-5f &&
                  std::abs(props->nieblaFin() - 70.0f) < 1e-5f,
              "la niebla se toma del Skybox de la escena vieja");
        CHECK(std::abs(props->luzAmbiente()[0] - 0.15f) < 1e-5f &&
                  std::abs(props->gravedad()[1] + 9.81f) < 1e-5f &&
                  !props->fondo2DPropio(),
              "el resto queda con los valores que regian antes");
    }
}
