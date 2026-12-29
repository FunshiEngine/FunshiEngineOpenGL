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
// Pruebas headless de integracion v0.0.45:
//   - PasadaSombras: separacion estatico/dinamico con copyDepthTarget +
//     reutilizacion del mapa estatico cuando un objeto dinamico rota, y
//     priorizacion direccional + cercania cuando hay > 4 proyectores.
//   - CacheShadersMaterial: carga de .frag con #include "iluminacion", cache,
//     respaldo seguro ante archivo faltante o error de compilacion.
//   - MeshRenderer: transparencia/recorte alfa, depthMask false durante mezcla
//     y restaurado a true, shader personalizado por material, y re-subida GPU
//     al incrementar revisionGeometria en mallas dinamicas.
//   - Model dinamico + ApiScriptGameObject v19 (runtime v0.0.45).

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "TempPruebas.h"
#include "../FunshiEngineGL/src/Assets/Mallas/AssetManager.h"
#include "../FunshiEngineGL/src/Assets/Mallas/Mesh.h"
#include "../FunshiEngineGL/src/Assets/Mallas/Primitivas3D.h"
#include "../FunshiEngineGL/src/Behaviour/ScriptGameObject.h"
#include "../FunshiEngineGL/src/Configuracion/ConfigRendimiento.h"
#include "../FunshiEngineGL/src/Configuracion/EditorConfig.h"
#include "../FunshiEngineGL/src/Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h"
#include "../FunshiEngineGL/src/Iluminacion/LightSystem.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Efectos/AnimadorTransform.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Escena/Transform.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Render/Material.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Render/Materiales.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Render/Model.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Render/ResolvedorMateriales.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Sombras/Sombras.h"
#include "../FunshiEngineGL/src/Objetos/GameObject.h"
#include "../FunshiEngineGL/src/Objetos/GameObjectFactory.h"
#include "../FunshiEngineGL/src/Rendering/Backend/IRenderBackend.h"
#include "../FunshiEngineGL/src/Rendering/Estadisticas/EstadisticasCuadro.h"
#include "../FunshiEngineGL/src/Rendering/Mallas/CacheShadersMaterial.h"
#include "../FunshiEngineGL/src/Rendering/Mallas/MeshRenderer.h"
#include "../FunshiEngineGL/src/Rendering/Shaders/GestorShaders.h"
#include "../FunshiEngineGL/src/Rendering/Shaders/ShaderException.h"
#include "../FunshiEngineGL/src/Rendering/Sombras/PasadaSombras.h"

namespace fs = std::filesystem;

using Rendering::Backend::BlendMode;
using Rendering::Backend::DepthFunc;
using Rendering::Backend::Handle;
using Rendering::Backend::Image2D;
using Rendering::Backend::IRenderBackend;
using Rendering::Backend::kInvalidHandle;
using Rendering::Backend::MeshData;

namespace {

int total = 0;
int fallos = 0;

#define CHECK(cond, msg)                                                       \
    do {                                                                       \
        ++total;                                                               \
        if (!(cond)) {                                                         \
            ++fallos;                                                          \
            std::cout << "  [FALLO] " << msg << " (linea " << __LINE__ << ")"  \
                      << std::endl;                                            \
        }                                                                      \
    } while (0)

class BackendV45Falso : public IRenderBackend {
public:
    bool fallarCompilacion = false;
    bool soportaCopiaProf = true;
    int mallasCreadas = 0;
    int mallasDestruidas = 0;
    int mallasDibujadas = 0;
    int programasCreados = 0;
    int copiasProfundidad = 0;
    Handle programaActivo = kInvalidHandle;
    Handle programaAlDibujar = kInvalidHandle;
    bool depthMaskActual = true;
    bool depthMaskAlDibujar = true;
    bool blendActual = false;
    bool blendAlDibujar = false;
    float ultimoTimeSubido = -1.0f;
    std::string ultimoVertex;
    std::string ultimoFragment;
    std::unordered_map<std::string, int> locations;
    int locTime = -1;

    bool init() override { return true; }
    bool available() const override { return true; }

    Handle createMesh(const MeshData&) override {
        ++mallasCreadas;
        return static_cast<Handle>(10 + mallasCreadas);
    }
    void destroyMesh(Handle) override { ++mallasDestruidas; }
    void drawMesh(Handle, unsigned int, unsigned int) override {
        ++mallasDibujadas;
        depthMaskAlDibujar = depthMaskActual;
        blendAlDibujar = blendActual;
        programaAlDibujar = programaActivo;
    }
    bool soportaInstanciado() const override { return true; }
    void drawMeshInstanced(Handle, const float*, unsigned int, unsigned int,
                           unsigned int) override {
        ++mallasDibujadas;
        depthMaskAlDibujar = depthMaskActual;
        blendAlDibujar = blendActual;
        programaAlDibujar = programaActivo;
    }

    Handle createLineBatch(const float*, std::size_t) override { return 1; }
    void destroyLineBatch(Handle) override {}
    void updateLineBatch(Handle, const float*, std::size_t) override {}
    void drawLineBatch(Handle, unsigned int) override {}

    Handle createParticulasBatch(const float*, std::size_t) override { return 1; }
    void destroyParticulasBatch(Handle) override {}
    void updateParticulasBatch(Handle, const float*, std::size_t) override {}
    void drawParticulasBatch(Handle, unsigned int) override {}

    Handle createTexture2D(const Image2D&) override { return 1; }
    void destroyTexture2D(Handle) override {}
    void bindTexture2D(Handle, int) override {}
    void updateTexture2D(Handle, const Image2D&) override {}
    void updateTexture2DRegion(Handle, int, int, const Image2D&) override {}

    Handle createTextureCube(const ImageCube&) override { return 1; }
    void destroyTextureCube(Handle) override {}
    void bindTextureCube(Handle, int) override {}

    Handle createProgram(const char* v, const char* f) override {
        if (fallarCompilacion) {
            throw ShaderCompileException("fragment", "error simulado");
        }
        ++programasCreados;
        ultimoVertex = v ? v : "";
        ultimoFragment = f ? f : "";
        return static_cast<Handle>(100 + programasCreados);
    }
    void destroyProgram(Handle) override {}
    void useProgram(Handle program) override { programaActivo = program; }
    int uniformLocation(Handle, const char* name) override {
        if (!name) return -1;
        std::string s(name);
        auto it = locations.find(s);
        if (it == locations.end()) {
            const int id = 1 + static_cast<int>(locations.size());
            it = locations.emplace(s, id).first;
            if (s == "uTime") locTime = id;
        }
        return it->second;
    }
    void setUniformMat4(int, const glm::mat4&) override {}
    void setUniformMat3(int, const glm::mat3&) override {}
    void setUniformVec3(int, const glm::vec3&) override {}
    void setUniformVec4(int, const float*) override {}
    void setUniformFloat(int location, float v) override {
        if (location == locTime) ultimoTimeSubido = v;
    }
    void setUniformInt(int, int) override {}

    Handle createRenderTarget(int, int) override { return 20; }
    void destroyRenderTarget(Handle) override {}
    void bindRenderTarget(Handle) override {}
    void bindDefaultFramebuffer() override {}
    Handle renderTargetColorTexture(Handle t) const override { return t + 100; }
    void* imguiTextureId(Handle) const override { return nullptr; }

    Handle createDepthTarget(int) override { return ++siguienteDepth_; }
    Handle createDepthTargetCubo(int) override { return ++siguienteDepth_; }
    void bindDepthTargetCuboFace(Handle, int) override {}
    void destroyDepthTarget(Handle) override {}
    void bindDepthTarget(Handle) override {}
    Handle depthTargetTexture(Handle target) const override { return target + 1000; }
    bool soportaCopiaProfundidad() const override { return soportaCopiaProf; }
    bool copyDepthTarget(Handle, Handle, int) override {
        if (!soportaCopiaProf) return false;
        ++copiasProfundidad;
        return true;
    }

    void setViewport(int, int, int, int) override {}
    void clearScreen(const float[3]) override {}
    void applyBaseState() override {}
    void setClearColor(const float[3]) override {}
    const char* diagnosticoGPU() const override { return "backend-v45"; }
    void setBlendEnabled(bool enabled) override { blendActual = enabled; }
    void setBlendMode(BlendMode) override {}
    void setDepthTestEnabled(bool) override {}
    void setDepthMask(bool write) override { depthMaskActual = write; }
    void setDepthFunc(DepthFunc) override {}
    void drawFullscreenTriangle() override {}

private:
    Handle siguienteDepth_ = 500;
};

std::shared_ptr<Mesh> crearTrianguloConNormales(float tam = 1.0f,
                                                std::uint64_t rev = 0u) {
    auto m = std::make_shared<Mesh>();
    m->name = "TrianguloPrueba";
    m->revisionGeometria = rev;
    m->vertices = {
        {-tam, 0.0f, -tam},
        {tam, 0.0f, -tam},
        {0.0f, tam, tam},
    };
    m->uvs = {{0.0f, 0.0f}, {1.0f, 0.0f}, {0.5f, 1.0f}};
    m->indices = {0u, 1u, 2u};
    m->computeNormals();
    m->computeTangents();
    return m;
}

void testPasadaSombrasCacheEstaticoYDinamico() {
    const ConfigRendimiento cfgOriginal = ConfigRendimiento::actual();
    ConfigRendimiento cfg = cfgOriginal;
    cfg.sombras.estaticasCacheadas = true;
    cfg.dibujado.instanciado = false;
    cfg.calidad.lod = false;
    ConfigRendimiento::actual() = cfg;

    BackendV45Falso backend;
    Rendering::GestorShaders gestor(backend);
    MeshRenderer meshRenderer;
    meshRenderer.setBackend(backend);
    meshRenderer.setGestorShaders(&gestor);

    Rendering::PasadaSombras pasada(backend);

    // Luz direccional con Sombras activadas.
    auto luzObj = GameObjectFactory::createSimpleObject(nullptr);
    luzObj->setName("Sol");
    auto sombrasComp = std::make_unique<Sombras>();
    sombrasComp->setActivado(true);
    sombrasComp->setResolucion(512);
    sombrasComp->setRadio(20.0f);
    luzObj->addComponent(std::move(sombrasComp));

    LightData luz{};
    luz.type = 0;  // Direccional
    luz.direction[0] = 0.0f;
    luz.direction[1] = -1.0f;
    luz.direction[2] = -0.3f;
    GameObject* duenos[1] = {luzObj.get()};

    // 3 mallas estaticas + 1 malla dinamica (con AnimadorTransform).
    ListaDE<GameObject*> lista;
    std::vector<std::unique_ptr<GameObject>> almacen;
    auto agregarMalla = [&](const char* nombre, float x, bool dinamica) {
        auto obj = GameObjectFactory::createSimpleObject(nullptr);
        obj->setName(nombre);
        obj->getComponent<Transform>()->setTranslatef(x, 0.0f, 0.0f);
        auto mod = std::make_unique<Model>();
        // rev = 0 para estaticas y rev = 0 + AnimadorTransform para la dinamica.
        auto m = crearTrianguloConNormales(1.0f, 0u);
        mod->asignarMallaDinamica(m);
        // asignarMallaDinamica pone rev >= 1; para las estaticas forzamos rev = 0
        // para verificar la clasificacion por componentes + geometria estatica.
        if (!dinamica) m->revisionGeometria = 0u;
        obj->addComponent(std::move(mod));
        if (dinamica) obj->addComponent(std::make_unique<AnimadorTransform>());
        lista.addLast(obj.get());
        almacen.push_back(std::move(obj));
    };
    agregarMalla("Est1", -4.0f, false);
    agregarMalla("Est2", 0.0f, false);
    agregarMalla("Est3", 4.0f, false);
    agregarMalla("RuedaDinamica", 1.0f, true);

    Rendering::PasadaSombras::Entrada ent;
    ent.luces = &luz;
    ent.duenos = duenos;
    ent.cantidadLuces = 1;
    ent.objetos = &lista;
    ent.hayCamara = true;
    ent.posicionCamara = glm::vec3(0.0f, 5.0f, 10.0f);
    ent.frenteCamara = glm::normalize(glm::vec3(0.0f, -0.4f, -1.0f));
    ent.framebufferAncho = 1280;
    ent.framebufferAlto = 720;

    // Cuadro 1: hornea 3 estaticas, copia profundidad y dibuja 1 dinamica.
    Rendering::Estadisticas::global().reiniciar();
    pasada.ejecutar(ent, meshRenderer);
    Rendering::Estadisticas::global().cerrarCuadro(1.0f);
    CHECK(backend.copiasProfundidad == 1,
          "cuadro 1: copyDepthTarget copia el mapa estatico al final");
    CHECK(pasada.mallasDibujadas() == 4,
          "cuadro 1: dibuja 3 estaticas + 1 dinamica");

    // Cuadro 2: rota la rueda dinamica sin tocar las estaticas.
    almacen[3]->getComponent<Transform>()->setRotatef(37.0f, 0.0f, 1.0f, 0.0f);
    pasada.ejecutar(ent, meshRenderer);
    Rendering::Estadisticas::global().cerrarCuadro(1.0f);
    const auto stats = Rendering::Estadisticas::global().ultimo();
    CHECK(backend.copiasProfundidad == 2,
          "cuadro 2: reutiliza el mapa estatico mediante copyDepthTarget");
    CHECK(pasada.mallasDibujadas() == 1,
          "cuadro 2: solo redibuja el objeto dinamico (0 estaticos)");
    CHECK(stats.mapasSombraEstaticosReutilizados >= 1u,
          "Estadisticas registra mapasSombraEstaticosReutilizados >= 1");

    ConfigRendimiento::actual() = cfgOriginal;
}

void testPasadaSombrasPrioridadMasDeCuatro() {
    BackendV45Falso backend;
    Rendering::GestorShaders gestor(backend);
    MeshRenderer meshRenderer;
    meshRenderer.setBackend(backend);
    meshRenderer.setGestorShaders(&gestor);
    Rendering::PasadaSombras pasada(backend);

    // 5 spots a distancias distintas + 1 direccional al final (indice 5).
    const float distancias[5] = {50.0f, 5.0f, 30.0f, 2.0f, 80.0f};
    std::vector<std::unique_ptr<GameObject>> duenosObj;
    std::vector<GameObject*> duenosPtr;
    LightData luces[6] = {};
    for (int i = 0; i < 6; ++i) {
        auto o = GameObjectFactory::createSimpleObject(nullptr);
        auto s = std::make_unique<Sombras>();
        s->setActivado(true);
        s->setResolucion(256);
        o->addComponent(std::move(s));
        duenosPtr.push_back(o.get());
        duenosObj.push_back(std::move(o));

        if (i < 5) {
            luces[i].type = 2;  // Spot
            luces[i].worldPos[0] = distancias[i];
            luces[i].direction[1] = -1.0f;
            luces[i].spotCutoffDegrees = 35.0f;
        } else {
            luces[i].type = 0;  // Direccional
            luces[i].direction[1] = -1.0f;
        }
    }

    ListaDE<GameObject*> lista;
    Rendering::PasadaSombras::Entrada ent;
    ent.luces = luces;
    ent.duenos = duenosPtr.data();
    ent.cantidadLuces = 6;
    ent.objetos = &lista;
    ent.hayCamara = true;
    ent.posicionCamara = glm::vec3(0.0f, 0.0f, 0.0f);
    ent.frenteCamara = glm::vec3(0.0f, -1.0f, 0.0f);
    ent.framebufferAncho = 800;
    ent.framebufferAlto = 600;

    pasada.ejecutar(ent, meshRenderer);
    const auto& proy = pasada.proyectores();
    CHECK(proy.size() == static_cast<std::size_t>(Rendering::kMaxProyectoresSombra),
          "con 6 proyectores se eligen exactamente 4");
    auto contiene = [&](int idx) {
        return std::any_of(proy.begin(), proy.end(),
                           [idx](const Rendering::ProyectorSombra& p) {
                               return p.indiceLuz == idx;
                           });
    };
    CHECK(contiene(5), "la luz direccional siempre tiene prioridad sobre spots");
    CHECK(contiene(3) && contiene(1) && contiene(2),
          "se eligen las 3 spots mas cercanas (2m, 5m, 30m) y quedan fuera 50m y 80m");
}

void testCacheShadersMaterial() {
    TempPruebas::CarpetaPrueba carpeta("funshi_cache_shaders_material");
    const fs::path rutaFrag = carpeta.ruta() / "custom.frag";
    {
        std::ofstream f(rutaFrag);
        f << "#version 330 core\n"
          << "#include \"iluminacion\"\n"
          << "uniform float uTime;\n"
          << "out vec4 FragColor;\n"
          << "void main() { FragColor = vec4(uTime, 0.5, 1.0, 1.0); }\n";
    }

    BackendV45Falso backend;
    Rendering::GestorShaders gestor(backend);
    Rendering::CacheShadersMaterial cache;
    cache.setGestorShaders(&gestor);

    CHECK(cache.obtener("", "") == nullptr,
          "sin rutas custom CacheShadersMaterial devuelve nullptr");

    auto p1 = cache.obtener("", rutaFrag.string());
    CHECK(p1 != nullptr, "compila un .frag personalizado con #include \"iluminacion\"");
    CHECK(backend.programasCreados == 1, "compila una sola vez en la primera peticion");
    CHECK(backend.ultimoFragment.find("#include") == std::string::npos &&
              backend.ultimoFragment.find("contribucionLuz") != std::string::npos,
          "resuelve #include \"iluminacion\" en shaders de material");

    auto p2 = cache.obtener("", rutaFrag.string());
    CHECK(p1.get() == p2.get() && backend.programasCreados == 1,
          "la segunda llamada devuelve el programa cacheado");

    const std::string faltante = (carpeta.ruta() / "no_existe.frag").string();
    CHECK(cache.obtener("", faltante) == nullptr,
          "un archivo inexistente devuelve nullptr (fallback a malla)");
    CHECK(!cache.ultimoError("", faltante).empty(),
          "guarda el mensaje de error para archivo inexistente");

    // Error de compilacion simulado: no reintenta en llamadas sucesivas.
    const fs::path rutaRota = carpeta.ruta() / "roto.frag";
    {
        std::ofstream f(rutaRota);
        f << "#version 330 core\nvoid main() { syntax error }\n";
    }
    backend.fallarCompilacion = true;
    const int antes = backend.programasCreados;
    CHECK(cache.obtener("", rutaRota.string()) == nullptr,
          "error de compilacion devuelve nullptr");
    CHECK(!cache.ultimoError("", rutaRota.string()).empty(),
          "registra el error de compilacion");
    CHECK(cache.obtener("", rutaRota.string()) == nullptr &&
              backend.programasCreados == antes,
          "no reintenta compilar el shader roto en cada cuadro");
}

void testMeshRendererAlfaDepthMaskYShaderCustom() {
    TempPruebas::CarpetaPrueba carpeta("funshi_mesh_renderer_v45");
    const fs::path rutaFrag = carpeta.ruta() / "efecto.frag";
    {
        std::ofstream f(rutaFrag);
        f << "#version 330 core\n"
          << "uniform float uTime;\n"
          << "out vec4 FragColor;\n"
          << "void main() { FragColor = vec4(uTime, 1.0, 1.0, 0.5); }\n";
    }

    BackendV45Falso backend;
    Rendering::GestorShaders gestor(backend);
    ResolvedorMateriales resolvedor;
    MeshRenderer renderer;
    renderer.setBackend(backend);
    renderer.setGestorShaders(&gestor);
    renderer.setResolvedorMateriales(&resolvedor);
    renderer.avanzarTiempo(2.25f);

    auto malla = crearTrianguloConNormales(1.0f, 0u);
    auto obj = GameObjectFactory::createSimpleObject(nullptr);
    auto* mat = new Material();
    obj->addComponent(std::unique_ptr<Component>(mat));

    CHECK(!renderer.esTransparente(obj.get(), malla.get()),
          "Opaco con opacidad 1 no es transparente");
    mat->setModoTransparencia(IMaterial::ModoTransparencia::RecorteAlfa);
    CHECK(!renderer.esTransparente(obj.get(), malla.get()),
          "RecorteAlfa se trata como pasada opaca (escribe profundidad)");
    mat->setModoTransparencia(IMaterial::ModoTransparencia::Transparente);
    CHECK(renderer.esTransparente(obj.get(), malla.get()),
          "ModoTransparencia::Transparente activa la pasada translucida");
    mat->setModoTransparencia(IMaterial::ModoTransparencia::Opaco);
    mat->setOpacidad(0.4f);
    CHECK(renderer.esTransparente(obj.get(), malla.get()),
          "opacidad < 1 activa la pasada translucida aunque el modo sea Opaco");

    const glm::mat4 id(1.0f);
    const glm::mat4 vista = glm::lookAt(glm::vec3(0, 0, 5), glm::vec3(0), glm::vec3(0, 1, 0));
    const glm::mat4 proj = glm::perspective(glm::radians(60.0f), 1.0f, 0.1f, 50.0f);

    // Dibujo translucido: depthMask debe estar en false al dibujar y restaurarse a true.
    CHECK(renderer.renderMeshConMaterial(malla.get(), mat, glm::value_ptr(id),
                                         glm::value_ptr(vista), glm::value_ptr(proj)),
          "renderMeshConMaterial dibuja material translucido");
    CHECK(!backend.depthMaskAlDibujar && backend.blendAlDibujar,
          "durante el dibujo translucido depthMask=false y blend=true");
    CHECK(backend.depthMaskActual,
          "despues del dibujo translucido depthMask se restaura a true");
    const Handle progMalla = backend.programaAlDibujar;

    // Dibujo con shader custom: cambia de programa y sube uTime.
    mat->setOpacidad(1.0f);
    mat->setModoTransparencia(IMaterial::ModoTransparencia::Opaco);
    mat->setShaderFragmentPath(rutaFrag.string());
    CHECK(renderer.renderMeshConMaterial(malla.get(), mat, glm::value_ptr(id),
                                         glm::value_ptr(vista), glm::value_ptr(proj)),
          "renderMeshConMaterial dibuja con shader custom");
    CHECK(backend.programaAlDibujar != progMalla,
          "MeshRenderer cambia al programa personalizado del material");
    CHECK(std::fabs(backend.ultimoTimeSubido - 2.25f) < 1e-4f,
          "MeshRenderer sube uTime acumulado al shader del material");
    CHECK(backend.depthMaskAlDibujar,
          "material opaco mantiene depthMask=true");
}

void testMallaDinamicaYApiScriptV45() {
    TempPruebas::CarpetaPrueba carpeta("funshi_dinamica_v45");

    EditorConfig::limpiarRaizAssets();
    EditorConfig::fijarRaizAssets(carpeta.ruta().string());

    const std::string claveMalla = "Modelos/tri_dinamico.obj";
    AssetManager assets;
    assets.putMesh(claveMalla, crearTrianguloConNormales(1.0f, 0u));

    auto obj1 = GameObjectFactory::createSimpleObject(nullptr);
    auto obj2 = GameObjectFactory::createSimpleObject(nullptr);

    auto* mod1 = new Model();
    mod1->setAssetManager(&assets);
    mod1->setPath(claveMalla);
    obj1->addComponent(std::unique_ptr<Component>(mod1));

    auto* mod2 = new Model();
    mod2->setAssetManager(&assets);
    mod2->setPath(claveMalla);
    obj2->addComponent(std::unique_ptr<Component>(mod2));

    auto* mat1 = new Material();
    obj1->addComponent(std::unique_ptr<Component>(mat1));
    auto* mats1 = new Materiales();
    mats1->agregarRegion("Agua");
    obj1->addComponent(std::unique_ptr<Component>(mats1));

    CHECK(mod1->getMesh() != nullptr && mod1->getMesh() == mod2->getMesh(),
          "dos modelos con el mismo asset comparten la malla inicial");
    if (!mod1->getMesh() || !mod2->getMesh()) {
        EditorConfig::limpiarRaizAssets();
        return;
    }
    const std::uint64_t idCompartido = mod1->getMesh()->idInstancia;

    const MotorScript::ApiScriptGameObject* api = MotorScript::tablaApi();
    CHECK(api && api->version >= 19, "ApiScriptGameObject expone version >= 19 (v0.0.45)");
    CHECK(api->materialFijarOpacidad(obj1.get(), 0.35f) &&
              std::fabs(mat1->getOpacidad() - 0.35f) < 1e-5f,
          "api->materialFijarOpacidad actualiza opacidad");
    CHECK(api->materialFijarModoTransparencia(obj1.get(), 2, 0.4f) &&
              mat1->modoTransparencia() == IMaterial::ModoTransparencia::Transparente &&
              std::fabs(mat1->umbralRecorteAlfa() - 0.4f) < 1e-5f,
          "api->materialFijarModoTransparencia actualiza modo y umbral");
    CHECK(api->materialFijarUvOffset(obj1.get(), 0.2f, -0.3f) &&
              std::fabs(mat1->getUvOffset()[0] - 0.2f) < 1e-5f &&
              std::fabs(mat1->getUvOffset()[1] + 0.3f) < 1e-5f,
          "api->materialFijarUvOffset actualiza desplazamiento UV");
    CHECK(api->materialFijarUvScale(obj1.get(), 3.0f, 4.0f) &&
              std::fabs(mat1->getUvScale()[0] - 3.0f) < 1e-5f &&
              std::fabs(mat1->getUvScale()[1] - 4.0f) < 1e-5f,
          "api->materialFijarUvScale actualiza escala UV");
    CHECK(api->materialFijarShader(obj1.get(), "Shaders/lava.frag", "") &&
              mat1->getShaderFragmentPath().find("lava.frag") != std::string::npos &&
              mat1->getShaderVertexPath().empty(),
          "api->materialFijarShader asigna shader custom");
    CHECK(api->materialFijarShader(obj1.get(), nullptr, nullptr) &&
              !mat1->hasCustomShader(),
          "api->materialFijarShader con nullptr restaura shader estandar");

    CHECK(api->materialRegionFijarOpacidad(obj1.get(), "Agua", 0.55f) &&
              api->materialRegionFijarUvOffset(obj1.get(), "Agua", 0.7f, 0.1f) &&
              api->materialRegionFijarUvScale(obj1.get(), "Agua", 2.0f, 2.5f),
          "setters de region (opacidad, uvOffset, uvScale) funcionan");
    Material* matAgua = mats1->materialDe("Agua");
    CHECK(matAgua && std::fabs(matAgua->getOpacidad() - 0.55f) < 1e-5f &&
              std::fabs(matAgua->getUvOffset()[0] - 0.7f) < 1e-5f &&
              std::fabs(matAgua->getUvScale()[1] - 2.5f) < 1e-5f,
          "los valores de la region Agua coinciden");

    // Lectura y edicion de vertices dinamicos.
    const int cant = api->modeloCantidadVertices(obj1.get());
    CHECK(cant == 3, "modeloCantidadVertices devuelve los 3 vertices del triangulo");
    std::vector<float> buf(static_cast<std::size_t>(cant) * 3u, 0.0f);
    CHECK(api->modeloLeerVertices(obj1.get(), buf.data(), cant) == 3,
          "modeloLeerVertices copia los 3 vertices");

    // Rechazar NaN o tamano incorrecto sin clonar/corromper.
    std::vector<float> conNan = buf;
    conNan[1] = std::numeric_limits<float>::quiet_NaN();
    CHECK(!api->modeloActualizarVertices(obj1.get(), conNan.data(), cant, true),
          "modeloActualizarVertices rechaza valores NaN");
    CHECK(!api->modeloActualizarVertices(obj1.get(), buf.data(), cant + 1, true),
          "modeloActualizarVertices rechaza cantidad de vertices distinta");

    // Desplazar el vertice 2 hacia Y = 5.0 y comprobar aislamiento + GPU re-upload.
    buf[7] = 5.0f;
    CHECK(api->modeloActualizarVertices(obj1.get(), buf.data(), cant, true),
          "modeloActualizarVertices deforma la malla dinamica");
    CHECK(mod1->esMallaDinamica() && mod1->getMesh() != mod2->getMesh(),
          "al editar vertices se clona la malla sin afectar al otro objeto");
    CHECK(mod1->getMesh()->idInstancia != idCompartido &&
              mod1->getMesh()->revisionGeometria >= 2u,
          "la malla dinamica tiene nuevo idInstancia y revisionGeometria >= 2");
    CHECK(std::fabs(mod2->getMesh()->vertices[2].y - 1.0f) < 1e-5f,
          "la malla compartida en AssetManager permanece intacta");
    vec3 mn, mx;
    CHECK(mod1->getBoundingBox(mn, mx) && std::fabs(mx.y - 5.0f) < 1e-4f,
          "getBoundingBox refleja los vertices deformados");

    // MeshRenderer: sube en rev N, cachea sin cambios, re-sube al incrementar rev.
    BackendV45Falso backend;
    Rendering::GestorShaders gestor(backend);
    MeshRenderer renderer;
    renderer.setBackend(backend);
    renderer.setGestorShaders(&gestor);
    CHECK(!renderer.puedeInstanciar(mod1->getMesh()),
          "una malla dinamica no entra en instanciado");
    const glm::mat4 id(1.0f);
    const glm::mat4 vista = glm::lookAt(glm::vec3(0, 0, 5), glm::vec3(0), glm::vec3(0, 1, 0));
    const glm::mat4 proj = glm::perspective(glm::radians(60.0f), 1.0f, 0.1f, 50.0f);

    renderer.intentarRenderMesh(obj1.get(), mod1->getMesh(), glm::value_ptr(id),
                                glm::value_ptr(vista), glm::value_ptr(proj), 0.016f);
    CHECK(backend.mallasCreadas == 1, "primera pasada sube la malla dinamica a GPU");
    renderer.intentarRenderMesh(obj1.get(), mod1->getMesh(), glm::value_ptr(id),
                                glm::value_ptr(vista), glm::value_ptr(proj), 0.016f);
    CHECK(backend.mallasCreadas == 1, "sin cambios de revision reutiliza el MeshGPU");
    buf[7] = 8.0f;
    CHECK(api->modeloActualizarVertices(obj1.get(), buf.data(), cant, true),
          "segunda deformacion incrementa revisionGeometria");
    renderer.intentarRenderMesh(obj1.get(), mod1->getMesh(), glm::value_ptr(id),
                                glm::value_ptr(vista), glm::value_ptr(proj), 0.016f);
    CHECK(backend.mallasCreadas == 2 && backend.mallasDestruidas == 1,
          "al cambiar revisionGeometria MeshRenderer reemplaza y re-sube el MeshGPU");

    EditorConfig::limpiarRaizAssets();
}

}  // namespace

int main() {
    testPasadaSombrasCacheEstaticoYDinamico();
    testPasadaSombrasPrioridadMasDeCuatro();
    testCacheShadersMaterial();
    testMeshRendererAlfaDepthMaskYShaderCustom();
    testMallaDinamicaYApiScriptV45();

    std::cout << (fallos == 0 ? "OK" : "FALLOS") << ": " << total
              << " comprobaciones" << std::endl;
    return fallos == 0 ? 0 : 1;
}
