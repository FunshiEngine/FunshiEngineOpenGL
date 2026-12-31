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

#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>

#include <glm/glm.hpp>

#include "../FunshiEngineGL/src/Assets/Mallas/AssetManager.h"
#include "../FunshiEngineGL/src/Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h"
#include "../FunshiEngineGL/src/Events/EventBus.h"
#include "../FunshiEngineGL/src/Objetos/GameObjectFactory.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Audio/AudioSource.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Audio/Musica.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Colliders/CubeCollider.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Colliders/EsfereCollider.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Escena/CameraComponent.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Escena/Grid.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Escena/Light.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Escena/Transform.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Render/Color.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Render/Material.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Render/SpriteRenderer.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/RigidBody/RigidBody.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Scripting/Script.h"
#include "../FunshiEngineGL/src/Rendering/Backend/IRenderBackend.h"
#include "../FunshiEngineGL/src/Rendering/Escena/SceneRenderer.h"
#include "../FunshiEngineGL/src/Scenes/Editor/EditorController.h"
#include "../FunshiEngineGL/src/Scenes/Registro/SceneRegistry.h"
#include "../FunshiEngineGL/src/Scenes/Serializacion/SceneSerializer.h"

namespace fs = std::filesystem;

using Rendering::Backend::BlendMode;
using Rendering::Backend::DepthFunc;
using Rendering::Backend::Handle;
using Rendering::Backend::Image2D;
using Rendering::Backend::IRenderBackend;
using Rendering::Backend::MeshData;

namespace {

// Backend de render sin GPU: dice estar disponible y entrega handles
// inventados, asi la pasada de la escena recorre los objetos sin contexto
// grafico (mismo patron que render-v45-tests).
class BackendSinGpu : public IRenderBackend {
public:
    bool init() override { return true; }
    bool available() const override { return true; }

    Handle createMesh(const MeshData&) override { return ++siguiente_; }
    void destroyMesh(Handle) override {}
    void drawMesh(Handle, unsigned int, unsigned int) override {}

    Handle createLineBatch(const float*, std::size_t) override { return ++siguiente_; }
    void destroyLineBatch(Handle) override {}
    void updateLineBatch(Handle, const float*, std::size_t) override {}
    void drawLineBatch(Handle, unsigned int) override {}

    Handle createParticulasBatch(const float*, std::size_t) override { return ++siguiente_; }
    void destroyParticulasBatch(Handle) override {}
    void updateParticulasBatch(Handle, const float*, std::size_t) override {}
    void drawParticulasBatch(Handle, unsigned int) override {}

    Handle createTexture2D(const Image2D&) override { return ++siguiente_; }
    void destroyTexture2D(Handle) override {}
    void bindTexture2D(Handle, int) override {}
    void updateTexture2D(Handle, const Image2D&) override {}
    void updateTexture2DRegion(Handle, int, int, const Image2D&) override {}

    Handle createTextureCube(const ImageCube&) override { return ++siguiente_; }
    void destroyTextureCube(Handle) override {}
    void bindTextureCube(Handle, int) override {}

    Handle createProgram(const char*, const char*) override { return ++siguiente_; }
    void destroyProgram(Handle) override {}
    void useProgram(Handle) override {}
    int uniformLocation(Handle, const char*) override { return 1; }
    void setUniformMat4(int, const glm::mat4&) override {}
    void setUniformMat3(int, const glm::mat3&) override {}
    void setUniformVec3(int, const glm::vec3&) override {}
    void setUniformVec4(int, const float*) override {}
    void setUniformFloat(int, float) override {}
    void setUniformInt(int, int) override {}

    Handle createRenderTarget(int, int) override { return ++siguiente_; }
    void destroyRenderTarget(Handle) override {}
    void bindRenderTarget(Handle) override {}
    void bindDefaultFramebuffer() override {}
    Handle renderTargetColorTexture(Handle t) const override { return t + 100000; }
    void* imguiTextureId(Handle) const override { return nullptr; }

    Handle createDepthTarget(int) override { return ++siguiente_; }
    Handle createDepthTargetCubo(int) override { return ++siguiente_; }
    void bindDepthTargetCuboFace(Handle, int) override {}
    void destroyDepthTarget(Handle) override {}
    void bindDepthTarget(Handle) override {}
    Handle depthTargetTexture(Handle t) const override { return t + 200000; }
    bool soportaCopiaProfundidad() const override { return false; }
    bool copyDepthTarget(Handle, Handle, int) override { return false; }

    void setViewport(int, int, int, int) override {}
    void clearScreen(const float[3]) override {}
    void applyBaseState() override {}
    void setClearColor(const float[3]) override {}
    const char* diagnosticoGPU() const override { return "backend-sin-gpu"; }
    void setBlendEnabled(bool) override {}
    void setBlendMode(BlendMode) override {}
    void setDepthTestEnabled(bool) override {}
    void setDepthMask(bool) override {}
    void setDepthFunc(DepthFunc) override {}
    void drawFullscreenTriangle() override {}

private:
    Handle siguiente_ = 10;
};

bool mismoRgb(const float* a, float r, float g, float b) {
    return a && std::fabs(a[0] - r) < 1e-6f && std::fabs(a[1] - g) < 1e-6f &&
           std::fabs(a[2] - b) < 1e-6f;
}

// Contenido de cada archivo de la carpeta, por ruta relativa.
std::map<std::string, std::string> leerCarpeta(const fs::path& base) {
    std::map<std::string, std::string> archivos;
    for (const auto& entrada : fs::recursive_directory_iterator(base)) {
        if (!entrada.is_regular_file()) continue;
        std::ifstream in(entrada.path(), std::ios::binary);
        archivos[fs::relative(entrada.path(), base).generic_string()] =
            std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    }
    return archivos;
}

// Escena con varios tipos de componentes y tres niveles de jerarquia, mas un
// hermano en la raiz y un nombre que no entra en el campo historico de 25
// bytes.
void armarEscenaVariada(SceneRegistry& registro, EditorController& editor) {
    GameObject* raiz = registro.getRoot();

    GameObject* padre =
        editor.createGameObject(GameObjectFactory::createSimpleObject(raiz, "Padre"), raiz);
    padre->setTag("jugador");
    Transform* tPadre = padre->getComponent<Transform>();
    tPadre->setTranslatef(1.5f, -2.0f, 3.25f);
    tPadre->setRotatef(30.0f, 0.0f, 1.0f, 0.0f);
    tPadre->setScalef(2.0f, 1.0f, 0.5f);
    auto color = std::make_unique<Color>();
    color->setColor(0.2f, 0.6f, 0.9f);
    padre->addComponent(std::move(color));
    auto luz = std::make_unique<Light>();
    luz->setDiffuse(0.4f, 0.5f, 0.6f);
    padre->addComponent(std::move(luz));
    auto audio = std::make_unique<AudioSource>();
    audio->setRutaClip("Audio/tema.wav");
    audio->setEspacial(true);
    padre->addComponent(std::move(audio));
    auto musica = std::make_unique<Musica>();
    musica->anadirRuta("Audio/bgm.ogg");
    padre->addComponent(std::move(musica));

    GameObject* hijo =
        editor.createGameObject(GameObjectFactory::createSimpleObject(raiz, "Hijo"), padre);
    hijo->getComponent<Transform>()->setTranslatef(0.0f, 1.0f, 0.0f);
    auto esfera = std::make_unique<EsfereCollider>(0.75f, hijo->getComponent<Transform>(), hijo);
    EsfereCollider* pEsfera = esfera.get();
    pEsfera->setVisibleEnEscena(true);
    editor.addComponent(hijo, std::move(esfera));
    auto cuerpo = std::make_unique<RigidBody>(pEsfera, 2.0f);
    cuerpo->setActivo(false);
    cuerpo->fijarFreezePosicion(true, false, true);
    editor.addComponent(hijo, std::move(cuerpo));
    auto material = std::make_unique<Material>();
    material->setDiffuse(0.1f, 0.2f, 0.3f);
    material->setShininess(12.0f);
    hijo->addComponent(std::move(material));

    GameObject* nieto = editor.createGameObject(
        GameObjectFactory::createSimpleObject(raiz, "NietoConUnNombreMasLargoQueVeinticincoBytes"),
        hijo);
    nieto->setTag("decorado");
    auto camara = std::make_unique<CameraComponent>();
    camara->setPintar(true);
    nieto->addComponent(std::move(camara));
    auto sprite = std::make_unique<SpriteRenderer>();
    sprite->setFiltroCercano(true);
    nieto->addComponent(std::move(sprite));
    auto script = std::make_unique<Script>();
    script->setDllPath("Scripts/Controlador.cpp");
    nieto->addComponent(std::move(script));

    GameObject* hermano =
        editor.createGameObject(GameObjectFactory::createSimpleObject(raiz, "Hermano"), raiz);
    hermano->getComponent<Transform>()->setTranslatef(-4.0f, 0.0f, 8.0f);
    auto caja = std::make_unique<CubeCollider>(0.5f, 1.0f, 1.5f,
                                               hermano->getComponent<Transform>(), hermano);
    editor.addComponent(hermano, std::move(caja));
    auto grilla = std::make_unique<Grid>();
    grilla->setTam(32.0f);
    hermano->addComponent(std::move(grilla));
}

}  // namespace

// --- I3: bytes de FOB2 identicos tras guardar, recargar y volver a guardar --
// Los archivos de escena tienen que ser estables: una escena recargada y
// guardada sin cambios produce los mismos bytes (indice BBDDObjetos.txt y un
// ObjectN<id>.db FOB2 por objeto). Un cambio en el orden de escritura, en el
// framing por componente o en lo que la carga reconstruye se ve aca.
void bytesDeFob2TrasGuardarYRecargar() {
    TempPruebas::CarpetaPrueba carpeta("funshi_invariantes_fob2");
    const fs::path base = carpeta.ruta();
    const std::string prefijo = (base / "Scene").string();
    const std::string pathTxt = (base / "SceneBBDDObjetos.txt").string();
    const std::string semiPath = (base / "Scene").string() + "/";
    std::error_code ec;

    // 1. Primer guardado.
    fs::create_directories(base / "Scene", ec);
    {
        SceneRegistry registro;
        EventBus eventos;
        AssetManager assets;
        EditorController editor(&registro, nullptr, &eventos, &assets);
        SceneSerializer serializador(&registro, &editor, &assets);
        armarEscenaVariada(registro, editor);
        serializador.save(prefijo);
    }
    const std::map<std::string, std::string> primero = leerCarpeta(base);

    std::size_t objetosFob2 = 0;
    for (const auto& [ruta, bytes] : primero) {
        if (ruta.size() < 3 || ruta.compare(ruta.size() - 3, 3, ".db") != 0) continue;
        std::uint32_t magia = 0u, version = 0u;
        if (bytes.size() >= 8) {
            std::memcpy(&magia, bytes.data(), sizeof(magia));
            std::memcpy(&version, bytes.data() + 4, sizeof(version));
        }
        if (magia == 0x32424F46u && version == 2u) ++objetosFob2;
    }
    CHECK(primero.count("SceneBBDDObjetos.txt") == 1u, "el primer guardado escribe el indice");
    CHECK(objetosFob2 == 5u,
          "el primer guardado escribe un FOB2 v2 por objeto (raiz y 4 objetos): "
              << objetosFob2);

    // 2. Recargar en una escena nueva y guardar otra vez en la misma carpeta
    //    vaciada (mismas rutas, mismos nombres de archivo).
    {
        SceneRegistry registro;
        EventBus eventos;
        AssetManager assets;
        EditorController editor(&registro, nullptr, &eventos, &assets);
        SceneSerializer serializador(&registro, &editor, &assets);
        CHECK(serializador.load(pathTxt, semiPath), "la escena guardada se recarga");

        fs::remove_all(base / "Scene", ec);
        fs::remove(pathTxt, ec);
        fs::create_directories(base / "Scene", ec);
        serializador.save(prefijo);
    }
    const std::map<std::string, std::string> segundo = leerCarpeta(base);

    // 3. Los dos guardados tienen los mismos archivos con los mismos bytes.
    bool mismosArchivos = primero.size() == segundo.size();
    for (const auto& [ruta, bytes] : primero) {
        auto it = segundo.find(ruta);
        if (it == segundo.end()) {
            mismosArchivos = false;
            std::cout << "  falta tras recargar: " << ruta << std::endl;
            continue;
        }
        CHECK(it->second == bytes,
              "los bytes de " << ruta << " no cambian tras guardar, recargar y guardar ("
                              << bytes.size() << " -> " << it->second.size() << " bytes)");
    }
    CHECK(mismosArchivos, "el segundo guardado escribe exactamente los mismos archivos");
}

// --- I9: refresco del Color desde auxColor en cada pasada --------------------
// Al dibujar, la pasada de objetos copia auxColor al componente Color de cada
// objeto activo (y fija su tam en 10). Es comportamiento visible: un cambio
// hecho solo sobre el componente Color se pisa en el cuadro siguiente. Los
// objetos inactivos en la jerarquia no se tocan.
void refrescoDelColorDesdeAuxColor() {
    BackendSinGpu backend;
    SceneRenderer renderer(backend);

    auto camaraObj = GameObjectFactory::createSimpleObject(nullptr, "Camara");
    camaraObj->getComponent<Transform>()->setTranslatef(0.0f, 0.0f, 5.0f);
    auto camara = std::make_unique<CameraComponent>();
    CameraComponent* pCamara = camara.get();
    pCamara->setUp(camaraObj.get());
    camaraObj->addComponent(std::move(camara));

    auto conColor = [](const char* nombre, float gris) {
        auto objeto = GameObjectFactory::createSimpleObject(nullptr, nombre);
        auto color = std::make_unique<Color>();
        color->setColor(gris, gris, gris);
        objeto->addComponent(std::move(color));
        return objeto;
    };
    auto pintado = conColor("Pintado", 0.9f);
    pintado->auxColor[0] = 0.1f;
    pintado->auxColor[1] = 0.2f;
    pintado->auxColor[2] = 0.3f;
    auto apagado = conColor("Apagado", 0.5f);
    apagado->auxColor[0] = 1.0f;
    apagado->auxColor[1] = 0.0f;
    apagado->auxColor[2] = 0.0f;
    apagado->setState(false);
    auto sinColor = GameObjectFactory::createSimpleObject(nullptr, "SinColor");
    sinColor->auxColor[1] = 0.8f;

    ListaDE<GameObject*> objetos;
    objetos.addLast(pintado.get());
    objetos.addLast(apagado.get());
    objetos.addLast(sinColor.get());

    SceneRenderer::FrameContext ctx;
    ctx.gameObjects = &objetos;
    ctx.deltaTime = 1.0f / 60.0f;
    ctx.framebufferWidth = 64;
    ctx.framebufferHeight = 64;
    ctx.mostrarGrilla = false;
    ctx.mostrarVisualesDepuracion = false;

    Color* colorPintado = pintado->getComponent<Color>();
    Color* colorApagado = apagado->getComponent<Color>();

    renderer.render(ctx, camaraObj.get(), pCamara);
    CHECK(mismoRgb(colorPintado->getColor(), 0.1f, 0.2f, 0.3f),
          "la pasada copia auxColor al Color del objeto activo");
    CHECK(pintado->getTam() == 10, "la pasada fija tam en 10 al objeto activo");
    CHECK(mismoRgb(colorApagado->getColor(), 0.5f, 0.5f, 0.5f) && apagado->getTam() == 1,
          "un objeto inactivo no recibe el refresco desde auxColor");
    CHECK(sinColor->getTam() == 10, "un objeto sin Color tambien se recorre");

    // Un cambio hecho solo sobre el componente se pisa en el cuadro siguiente.
    colorPintado->setColor(0.7f, 0.7f, 0.7f);
    renderer.render(ctx, camaraObj.get(), pCamara);
    CHECK(mismoRgb(colorPintado->getColor(), 0.1f, 0.2f, 0.3f),
          "un cambio solo en el Color se reemplaza por auxColor al dibujar");

    // Un cambio de auxColor llega al Color en el cuadro siguiente.
    pintado->auxColor[0] = 0.4f;
    pintado->auxColor[1] = 0.5f;
    pintado->auxColor[2] = 0.6f;
    renderer.render(ctx, camaraObj.get(), pCamara);
    CHECK(mismoRgb(colorPintado->getColor(), 0.4f, 0.5f, 0.6f),
          "el auxColor nuevo se ve en el Color en el cuadro siguiente");

    // Al reactivarse, el objeto vuelve a refrescarse.
    apagado->setState(true);
    renderer.render(ctx, camaraObj.get(), pCamara);
    CHECK(mismoRgb(colorApagado->getColor(), 1.0f, 0.0f, 0.0f),
          "al reactivarse el objeto vuelve a tomar su auxColor");
}
