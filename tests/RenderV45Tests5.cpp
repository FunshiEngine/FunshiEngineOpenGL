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
// Pruebas headless de render-v45-tests (quinta unidad): lotes de dibujo.
//
//   - Lote estatico: la pasada principal y la vista previa de una camara ven
//     conjuntos distintos de piezas estaticas de la misma celda y material.
//     Cada vista dibuja siempre lo mismo y, sin cambios en la escena, sus
//     lotes no se vuelven a hornear (no se crean ni destruyen mallas en GPU).
//     La cache de una vista previa se suelta cuando su camara deja de pintar
//     o no hay interfaz del editor.
//   - Materiales: la pasada de objetos dibuja cada malla en el mismo orden y
//     con el mismo estado (programa, textura difusa, banderas, mezcla) cuadro
//     tras cuadro; un material o una textura que cambian se ven en el cuadro
//     siguiente.
//   - Sprites y terreno: con y sin instanciado en el backend se rasteriza lo
//     mismo en el mismo orden (cada copia de un dibujo instanciado cuenta
//     como un dibujo, con su matriz o su nodo): sprites de atras hacia
//     adelante y en el orden de la jerarquia con el mismo Z, y los nodos del
//     terreno en el orden de la seleccion del quadtree.
//   - Particulas: los grupos (perfil y textura propia del emisor) se dibujan
//     en el orden de su clave (direccion del perfil y ruta), primero los de
//     mezcla alfa y despues los aditivos, cada uno con sus particulas.

#include "RenderV45TestsDetalle.h"

#include <map>
#include <sstream>

#include "../FunshiEngineGL/src/Assets/Imagenes/Image.h"
#include "../FunshiEngineGL/src/Assets/Imagenes/TextureManager.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Escena/CameraComponent.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Render/SpriteRenderer.h"
#include "../FunshiEngineGL/src/Scenes/Registro/SceneRegistry.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Terreno/Terreno.h"
#include "../FunshiEngineGL/src/Rendering/Terreno/TerrenoRenderer.h"
#include "../FunshiEngineGL/src/Rendering/Escena/OrdenDibujo.h"
#include "../FunshiEngineGL/src/Rendering/Escena/SceneRenderer.h"
#include "../FunshiEngineGL/src/Rendering/Render2D/ParticulasRenderer.h"

namespace {

// Escena con piezas estaticas de la misma celda y del mismo color: dos cerca
// del origen y dos lejos sobre X. La camara del ojo ve las cuatro; la camara
// que pinta (vista previa) solo las dos cercanas.
struct EscenaLoteEstatico {
    BackendV45Falso backend;
    Rendering::GestorShaders gestor{backend};
    SceneRenderer renderer{backend};
    AssetManager assets;
    std::unique_ptr<GameObject> ojo;
    CameraComponent* camaraOjo = nullptr;
    std::unique_ptr<GameObject> vigia;
    std::vector<std::unique_ptr<GameObject>> piezas;
    std::vector<std::shared_ptr<Mesh>> mallas;
    ListaDE<GameObject*> objetos;
    SceneRenderer::FrameContext ctx;

    explicit EscenaLoteEstatico(bool conVistaPrevia) {
        renderer.setGestorShaders(&gestor);

        ojo = GameObjectFactory::createSimpleObject(nullptr, "Ojo");
        ojo->getComponent<Transform>()->setTranslatef(11.0f, 0.0f, 30.0f);
        auto cam = std::make_unique<CameraComponent>();
        camaraOjo = cam.get();
        camaraOjo->setUp(ojo.get());
        ojo->addComponent(std::move(cam));

        const float xs[4] = {1.0f, 2.5f, 19.0f, 20.5f};
        for (int i = 0; i < 4; ++i) {
            auto obj = GameObjectFactory::createSimpleObject(nullptr, "Pieza");
            obj->getComponent<Transform>()->setTranslatef(xs[i], 0.0f, 1.0f);
            // Una malla por pieza: el instanciado no las junta y van al lote.
            auto malla = crearTrianguloConNormales(1.0f, 0u);
            auto modelo = std::make_unique<Model>();
            modelo->asignarMallaDinamica(malla);
            obj->addComponent(std::move(modelo));
            malla->revisionGeometria = 0u;
            objetos.addLast(obj.get());
            mallas.push_back(std::move(malla));
            piezas.push_back(std::move(obj));
        }

        if (conVistaPrevia) {
            vigia = GameObjectFactory::createSimpleObject(nullptr, "Vigia");
            vigia->getComponent<Transform>()->setTranslatef(1.75f, 0.0f, 6.0f);
            auto camVigia = std::make_unique<CameraComponent>();
            camVigia->setPintar(true);
            vigia->addComponent(std::move(camVigia));
            objetos.addLast(vigia.get());
        }

        ctx.gameObjects = &objetos;
        ctx.assetManager = &assets;
        ctx.deltaTime = 1.0f / 60.0f;
        ctx.framebufferWidth = 64;
        ctx.framebufferHeight = 64;
        ctx.mostrarGrilla = false;
        ctx.mostrarVisualesDepuracion = false;
    }

    ~EscenaLoteEstatico() { renderer.setGestorShaders(nullptr); }

    struct Cuadro {
        int mallasCreadas = 0;
        int mallasDestruidas = 0;
        int dibujos = 0;
        std::uint32_t objetosDibujados = 0;
        std::uint32_t lotes = 0;
        std::uint32_t objetosEnLote = 0;
    };

    Cuadro cuadro() {
        Cuadro c;
        const int creadasAntes = backend.mallasCreadas;
        const int destruidasAntes = backend.mallasDestruidas;
        const int dibujosAntes = backend.mallasDibujadas;
        Rendering::Estadisticas::global().reiniciar();
        renderer.render(ctx, ojo.get(), camaraOjo);
        Rendering::Estadisticas::global().cerrarCuadro(1.0f);
        const auto stats = Rendering::Estadisticas::global().ultimo();
        c.mallasCreadas = backend.mallasCreadas - creadasAntes;
        c.mallasDestruidas = backend.mallasDestruidas - destruidasAntes;
        c.dibujos = backend.mallasDibujadas - dibujosAntes;
        c.objetosDibujados = stats.objetosDibujados;
        c.lotes = stats.lotesEstaticos;
        c.objetosEnLote = stats.objetosEnLoteEstatico;
        return c;
    }
};

ConfigRendimiento configLoteEstatico() {
    ConfigRendimiento cfg = ConfigRendimiento::actual();
    cfg.dibujado.descarteFrustum = true;
    cfg.dibujado.ordenarObjetos = true;
    cfg.dibujado.instanciado = false;
    cfg.dibujado.loteEstatico = true;
    cfg.dibujado.oclusion = false;
    cfg.dibujado.clusteres = false;
    cfg.calidad.lod = false;
    cfg.calidad.impostores = false;
    return cfg;
}

// Una sola vista: el lote se hornea en el primer cuadro y despues se reutiliza.
void testLoteEstaticoUnaVista() {
    const ConfigRendimiento cfgOriginal = ConfigRendimiento::actual();
    ConfigRendimiento::actual() = configLoteEstatico();

    EscenaLoteEstatico escena(false);
    const EscenaLoteEstatico::Cuadro primero = escena.cuadro();
    CHECK(primero.lotes == 1u && primero.objetosEnLote == 4u && primero.objetosDibujados == 4u,
          "la pasada principal junta las cuatro piezas en un lote");
    bool sinRehornear = true;
    bool mismoConjunto = true;
    for (int i = 0; i < 4; ++i) {
        const EscenaLoteEstatico::Cuadro c = escena.cuadro();
        sinRehornear = sinRehornear && c.mallasCreadas == 0 && c.mallasDestruidas == 0;
        mismoConjunto = mismoConjunto && c.lotes == primero.lotes &&
                        c.objetosDibujados == primero.objetosDibujados &&
                        c.dibujos == primero.dibujos;
    }
    CHECK(sinRehornear, "sin cambios el lote de una sola vista no se vuelve a hornear");
    CHECK(mismoConjunto, "una sola vista dibuja lo mismo en cada cuadro");

    ConfigRendimiento::actual() = cfgOriginal;
}

// Dos vistas por cuadro (vista previa y pasada principal) con conjuntos
// distintos de la misma celda: cada una dibuja siempre lo mismo.
void testLoteEstaticoDosVistas() {
    const ConfigRendimiento cfgOriginal = ConfigRendimiento::actual();
    ConfigRendimiento::actual() = configLoteEstatico();

    EscenaLoteEstatico escena(true);
    const EscenaLoteEstatico::Cuadro primero = escena.cuadro();
    CHECK(escena.renderer.viewportObjects().size() == 1u,
          "la camara que pinta deja su vista previa");
    CHECK(primero.lotes == 2u && primero.objetosEnLote == 6u && primero.objetosDibujados == 6u,
          "la vista previa junta sus dos piezas y la principal las cuatro");

    int creadas = 0;
    int destruidas = 0;
    bool mismoConjunto = true;
    constexpr int kCuadros = 6;
    for (int i = 0; i < kCuadros; ++i) {
        const EscenaLoteEstatico::Cuadro c = escena.cuadro();
        creadas += c.mallasCreadas;
        destruidas += c.mallasDestruidas;
        mismoConjunto = mismoConjunto && c.lotes == primero.lotes &&
                        c.objetosEnLote == primero.objetosEnLote &&
                        c.objetosDibujados == primero.objetosDibujados &&
                        c.dibujos == primero.dibujos;
    }
    CHECK(mismoConjunto, "con dos vistas cada cuadro dibuja el mismo conjunto");
    CHECK(creadas == 0 && destruidas == 0,
          "sin cambios ninguna de las dos vistas vuelve a hornear su lote");
    const auto& caches = escena.renderer.lotesEstaticos();
    CHECK(caches.cantidadVistasPrevias() == 1u && caches.cantidadEnCache() == 2u,
          "la vista previa y la principal guardan un lote cada una");
    std::cout << "  [lote estatico] dos vistas, mallas creadas/destruidas en " << kCuadros
              << " cuadros sin cambios: " << creadas << "/" << destruidas
              << " (dibujos por cuadro " << primero.dibujos << ", geometria en cache "
              << caches.bytesEnCache() << " bytes)" << std::endl;

    // Sin interfaz del editor la vista previa no se dibuja: su cache se
    // suelta con su malla en GPU y la principal sigue sin rehornear.
    escena.ctx.hayInterfazEditor = false;
    const EscenaLoteEstatico::Cuadro sinInterfaz = escena.cuadro();
    CHECK(caches.cantidadVistasPrevias() == 0u && caches.cantidadEnCache() == 1u,
          "sin interfaz del editor se suelta la cache de la vista previa");
    CHECK(sinInterfaz.mallasCreadas == 0 && sinInterfaz.objetosDibujados == 4u &&
              sinInterfaz.lotes == 1u,
          "sin interfaz la pasada principal dibuja su lote sin rehornearlo");

    // Vuelve la interfaz: la vista previa hornea su lote una vez.
    escena.ctx.hayInterfazEditor = true;
    const EscenaLoteEstatico::Cuadro vuelta = escena.cuadro();
    const EscenaLoteEstatico::Cuadro despues = escena.cuadro();
    CHECK(vuelta.mallasCreadas == 1 && vuelta.objetosDibujados == primero.objetosDibujados &&
              despues.mallasCreadas == 0 && despues.mallasDestruidas == 0,
          "al volver la vista previa hornea su lote una vez y despues lo reutiliza");

    // La camara deja de pintar: su cache se suelta.
    escena.vigia->getComponent<CameraComponent>()->setPintar(false);
    escena.cuadro();
    CHECK(caches.cantidadVistasPrevias() == 0u,
          "al dejar de pintar la camara se suelta la cache de su vista previa");

    ConfigRendimiento::actual() = cfgOriginal;
}

// Resolvedor que cuenta las consultas y delega en el del motor.
class ResolvedorContador : public IResolutorMateriales {
public:
    mutable int consultas = 0;
    const IMaterial* materialDeRegion(const GameObject* objeto,
                                      const std::string& nombreRegion) const override {
        ++consultas;
        return real_.materialDeRegion(objeto, nombreRegion);
    }

private:
    ResolvedorMateriales real_;
};

// Backend que da un nombre distinto a cada textura y anota, en cada dibujo,
// la malla, la textura de la unidad 0, la bandera de textura difusa, la mezcla
// y la escritura de profundidad.
class BackendDibujos : public BackendV45Falso {
public:
    struct Dibujo {
        Handle malla = kInvalidHandle;
        Handle textura0 = kInvalidHandle;
        int usaTextura = -1;
        bool mezcla = false;
        bool mascara = true;
        unsigned int instancias = 1;
        bool operator==(const Dibujo& o) const {
            return malla == o.malla && textura0 == o.textura0 && usaTextura == o.usaTextura &&
                   mezcla == o.mezcla && mascara == o.mascara && instancias == o.instancias;
        }
    };
    std::vector<Dibujo> dibujos;
    int texturasCreadas = 0;

    Handle createTexture2D(const Image2D&) override {
        ++texturasCreadas;
        return static_cast<Handle>(700 + texturasCreadas);
    }
    void bindTexture2D(Handle textura, int unidad) override {
        if (unidad >= 0 && unidad < 16) unidades_[unidad] = textura;
    }
    void drawMesh(Handle malla, unsigned int primero, unsigned int cantidad) override {
        BackendV45Falso::drawMesh(malla, primero, cantidad);
        anotar(malla, 1u);
    }
    void drawMeshInstanced(Handle malla, const float* modelos, unsigned int cantidad,
                           unsigned int primero, unsigned int indices) override {
        BackendV45Falso::drawMeshInstanced(malla, modelos, cantidad, primero, indices);
        anotar(malla, cantidad);
    }

private:
    Handle unidades_[16] = {};
    void anotar(Handle malla, unsigned int instancias) {
        Dibujo d;
        d.malla = malla;
        d.textura0 = unidades_[0];
        d.usaTextura = ultimoInt("uUseTexture");
        d.mezcla = blendActual;
        d.mascara = depthMaskActual;
        d.instancias = instancias;
        dibujos.push_back(d);
    }
};

std::shared_ptr<Image> imagenColor(unsigned char r) {
    auto img = std::make_shared<Image>();
    img->width = 1;
    img->height = 1;
    img->channels = 4;
    img->pixels = {r, 0, 0, 255};
    return img;
}

// Rutas de textura largas como las de un proyecto (absolutas): no entran en
// el buffer interno de std::string.
const char* const kTexturaA = "/proyecto/Assets/Texturas/Ambiente/piedra_difusa_a.png";
const char* const kTexturaB = "/proyecto/Assets/Texturas/Ambiente/madera_difusa_b.png";
const char* const kTexturaC = "/proyecto/Assets/Texturas/Ambiente/metal_especular_c.png";

// Malla de dos triangulos con una region por triangulo.
std::shared_ptr<Mesh> crearMallaDosRegiones() {
    auto m = crearTrianguloConNormales(1.0f, 0u);
    m->name = "DosRegiones";
    m->vertices.push_back({-1.0f, 0.5f, -1.0f});
    m->vertices.push_back({1.0f, 0.5f, -1.0f});
    m->vertices.push_back({0.0f, 1.5f, 1.0f});
    m->uvs.push_back({0.0f, 0.0f});
    m->uvs.push_back({1.0f, 0.0f});
    m->uvs.push_back({0.5f, 1.0f});
    m->indices = {0u, 1u, 2u, 3u, 4u, 5u};
    m->computeNormals();
    m->computeTangents();
    SubMalla a;
    a.nombreMaterial = "Casco";
    a.indiceInicio = 0;
    a.indiceCantidad = 3;
    SubMalla b;
    b.nombreMaterial = "Vela";
    b.indiceInicio = 3;
    b.indiceCantidad = 3;
    m->subMallas = {a, b};
    return m;
}

// Escena con objetos de materiales variados: texturizados (dos texturas),
// translucido, solo color, doble cara, con regiones y copias de la misma
// malla y material (para el instanciado y el lote).
struct EscenaMateriales {
    BackendDibujos backend;
    Rendering::GestorShaders gestor{backend};
    SceneRenderer renderer{backend};
    ResolvedorContador resolvedor;
    TextureManager texturas;
    AssetManager assets;
    std::unique_ptr<GameObject> ojo;
    CameraComponent* camaraOjo = nullptr;
    std::vector<std::unique_ptr<GameObject>> objetos;
    std::vector<std::shared_ptr<Mesh>> mallas;
    ListaDE<GameObject*> lista;
    SceneRenderer::FrameContext ctx;
    std::size_t regionesPorCuadro = 0;

    EscenaMateriales() {
        texturas.putTexture(kTexturaA, imagenColor(10));
        texturas.putTexture(kTexturaB, imagenColor(20));
        texturas.putTexture(kTexturaC, imagenColor(30));
        renderer.setGestorShaders(&gestor);
        renderer.setResolvedorMateriales(&resolvedor);
        renderer.setTextureManager(&texturas);

        ojo = GameObjectFactory::createSimpleObject(nullptr, "Ojo");
        ojo->getComponent<Transform>()->setTranslatef(0.0f, 0.0f, 25.0f);
        auto cam = std::make_unique<CameraComponent>();
        camaraOjo = cam.get();
        camaraOjo->setUp(ojo.get());
        ojo->addComponent(std::move(cam));

        auto compartida = crearTrianguloConNormales(1.0f, 0u);
        for (int i = 0; i < 14; ++i) {
            auto obj = GameObjectFactory::createSimpleObject(nullptr, "Obj");
            obj->getComponent<Transform>()->setTranslatef(static_cast<float>(i % 7) * 2.5f - 7.5f,
                                                          static_cast<float>(i / 7) * 2.5f,
                                                          -static_cast<float>(i % 3));
            std::shared_ptr<Mesh> malla = (i >= 10) ? compartida
                                          : (i == 6 ? crearMallaDosRegiones()
                                                    : crearTrianguloConNormales(1.0f, 0u));
            auto modelo = std::make_unique<Model>();
            modelo->asignarMallaDinamica(malla);
            obj->addComponent(std::move(modelo));
            malla->revisionGeometria = 0u;
            switch (i) {
            case 0: case 1: case 10: case 11: case 12: case 13: {
                auto* mat = new Material();
                mat->setDiffuseMapPath(i == 1 ? kTexturaB : kTexturaA);
                obj->addComponent(std::unique_ptr<Component>(mat));
                break;
            }
            case 2: {
                auto* mat = new Material();
                mat->setModoTransparencia(IMaterial::ModoTransparencia::Transparente);
                mat->setDiffuseMapPath(kTexturaA);
                obj->addComponent(std::unique_ptr<Component>(mat));
                break;
            }
            case 3: break;  // solo el Color del objeto
            case 4: {
                auto* mat = new Material();
                mat->setDobleCara(true);
                mat->setSpecularMapPath(kTexturaC);
                obj->addComponent(std::unique_ptr<Component>(mat));
                break;
            }
            case 5: {
                auto* mat = new Material();
                mat->setDiffuseRgba(1.0f, 1.0f, 1.0f, 0.5f);
                obj->addComponent(std::unique_ptr<Component>(mat));
                break;
            }
            case 6: {
                auto materiales = std::make_unique<Materiales>();
                materiales->agregarRegion("Casco");
                materiales->agregarRegion("Vela");
                materiales->materialDe("Casco")->setDiffuseMapPath(kTexturaB);
                materiales->materialDe("Vela")->setModoTransparencia(
                    IMaterial::ModoTransparencia::Transparente);
                obj->addComponent(std::move(materiales));
                break;
            }
            default: {
                auto* mat = new Material();
                mat->setDiffuseMapPath(kTexturaC);
                obj->addComponent(std::unique_ptr<Component>(mat));
                break;
            }
            }
            regionesPorCuadro += malla->subMallas.empty() ? 1u : malla->subMallas.size();
            lista.addLast(obj.get());
            mallas.push_back(std::move(malla));
            objetos.push_back(std::move(obj));
        }

        ctx.gameObjects = &lista;
        ctx.assetManager = &assets;
        ctx.deltaTime = 1.0f / 60.0f;
        ctx.framebufferWidth = 64;
        ctx.framebufferHeight = 64;
        ctx.mostrarGrilla = false;
        ctx.mostrarVisualesDepuracion = false;
    }

    ~EscenaMateriales() { renderer.setGestorShaders(nullptr); }

    // Dibujos de un cuadro y consultas al resolvedor.
    std::vector<BackendDibujos::Dibujo> cuadro(int* consultas = nullptr) {
        backend.dibujos.clear();
        resolvedor.consultas = 0;
        renderer.render(ctx, ojo.get(), camaraOjo);
        if (consultas) *consultas = resolvedor.consultas;
        return backend.dibujos;
    }
};

void testMaterialesMismoOrdenYEstado(bool instanciadoYLote) {
    const ConfigRendimiento cfgOriginal = ConfigRendimiento::actual();
    ConfigRendimiento cfg = configLoteEstatico();
    cfg.dibujado.instanciado = instanciadoYLote;
    cfg.dibujado.loteEstatico = instanciadoYLote;
    ConfigRendimiento::actual() = cfg;

    EscenaMateriales escena;
    escena.cuadro();
    int consultas = 0;
    const std::vector<BackendDibujos::Dibujo> primero = escena.cuadro(&consultas);
    reservasRender = 0;
    contarReservasRender = true;
    escena.cuadro();
    contarReservasRender = false;
    const long reservas = reservasRender;
    bool iguales = true;
    for (int i = 0; i < 3; ++i) iguales = iguales && escena.cuadro() == primero;
    CHECK(!primero.empty() && iguales,
          "cada cuadro dibuja las mallas en el mismo orden y con el mismo estado");

    // Las tres regiones translucidas (dos objetos y la vela del objeto con
    // regiones) mezclan y no escriben profundidad, y se dibujan despues de
    // todos los objetos opacos.
    int translucidos = 0;
    bool conMezcla = true;
    std::size_t primerTranslucido = primero.size();
    for (std::size_t i = 0; i < primero.size(); ++i) {
        if (primero[i].mascara) continue;
        ++translucidos;
        conMezcla = conMezcla && primero[i].mezcla;
        primerTranslucido = std::min(primerTranslucido, i);
    }
    CHECK(translucidos == 3 && conMezcla && !primero.back().mascara &&
              primerTranslucido + 4 >= primero.size(),
          "las regiones translucidas mezclan, no escriben profundidad y van al final");

    // Cada region se resuelve una vez por cuadro (mas una por lote estatico,
    // que se dibuja con el material de su primera pieza).
    const int regiones = static_cast<int>(escena.regionesPorCuadro);
    CHECK(instanciadoYLote ? (consultas >= regiones && consultas <= regiones + 2)
                           : consultas == regiones,
          "el material de cada region se resuelve una sola vez por cuadro");

    std::cout << "  [materiales] " << (instanciadoYLote ? "con" : "sin")
              << " instanciado y lote: " << primero.size() << " dibujos, consultas de material "
              << "por cuadro " << consultas << " (" << escena.regionesPorCuadro
              << " regiones), reservas de memoria por cuadro " << reservas << std::endl;

    ConfigRendimiento::actual() = cfgOriginal;
}

// Un material o una textura que cambian se ven en el cuadro siguiente.
void testMaterialCambiadoSeVeEnElCuadroSiguiente() {
    const ConfigRendimiento cfgOriginal = ConfigRendimiento::actual();
    ConfigRendimiento cfg = configLoteEstatico();
    cfg.dibujado.loteEstatico = false;
    ConfigRendimiento::actual() = cfg;

    EscenaMateriales escena;
    // Solo el objeto 1 (textura b) en la escena.
    escena.lista.clear();
    escena.lista.addLast(escena.objetos[1].get());
    const auto antes = escena.cuadro();
    CHECK(antes.size() == 1u && antes[0].usaTextura == 1 && antes[0].textura0 != kInvalidHandle,
          "el objeto texturizado se dibuja con su textura difusa");

    // Otra ruta en el material: el cuadro siguiente usa la textura nueva.
    Material* mat = escena.objetos[1]->getComponent<Material>();
    mat->setDiffuseMapPath(kTexturaC);
    const auto conC = escena.cuadro();
    CHECK(conC.size() == 1u && conC[0].usaTextura == 1 && conC[0].textura0 != antes[0].textura0,
          "al cambiar la ruta del material el cuadro siguiente enlaza la textura nueva");

    // Sin ruta: el cuadro siguiente dibuja sin textura.
    mat->setDiffuseMapPath("");
    const auto sinTextura = escena.cuadro();
    CHECK(sinTextura.size() == 1u && sinTextura[0].usaTextura == 0,
          "al quitar la textura el cuadro siguiente dibuja sin ella");

    // Misma ruta con otra imagen (recarga del archivo): textura nueva en GPU.
    mat->setDiffuseMapPath(kTexturaC);
    const auto otraVezC = escena.cuadro();
    escena.texturas.putTexture(kTexturaC, imagenColor(40));
    const int creadasAntes = escena.backend.texturasCreadas;
    const auto recargada = escena.cuadro();
    CHECK(recargada.size() == 1u && recargada[0].usaTextura == 1 &&
              escena.backend.texturasCreadas == creadasAntes + 1 &&
              recargada[0].textura0 != otraVezC[0].textura0,
          "al recargar la imagen de la misma ruta el cuadro siguiente sube y enlaza la nueva");

    // Una ruta que no carga: sin textura, y no se reintenta en cada cuadro.
    mat->setDiffuseMapPath("/proyecto/Assets/Texturas/no_existe.png");
    const auto rota = escena.cuadro();
    const auto rotaOtraVez = escena.cuadro();
    CHECK(rota.size() == 1u && rota[0].usaTextura == 0 && rotaOtraVez == rota,
          "una textura que no carga se dibuja sin ella en cada cuadro");

    // Deserializar el material cambia lo que se dibuja en el cuadro siguiente.
    Material origen;
    origen.setDiffuseMapPath(kTexturaA);
    std::stringstream flujo;
    origen.saveComponent(&flujo);
    flujo.seekg(0);
    mat->loadComponent(&flujo);
    const auto deserializado = escena.cuadro();
    CHECK(deserializado.size() == 1u && deserializado[0].usaTextura == 1,
          "un material leido de disco se dibuja con su textura en el cuadro siguiente");

    ConfigRendimiento::actual() = cfgOriginal;
}

// La revision de un material cambia con cada setter y al leerlo de disco, y
// nunca se repite entre materiales.
void testRevisionMaterial() {
    Material a;
    Material b;
    CHECK(a.revision() != 0u && b.revision() != 0u && a.revision() != b.revision(),
          "cada material nace con su propia revision");
    std::vector<std::uint64_t> vistas = {a.revision(), b.revision()};
    bool siempreNueva = true;
    auto cambia = [&](const char* que) {
        const bool nueva =
            std::find(vistas.begin(), vistas.end(), a.revision()) == vistas.end();
        if (!nueva) std::cout << "  [revision] no cambio con " << que << std::endl;
        siempreNueva = siempreNueva && nueva;
        vistas.push_back(a.revision());
    };
    a.setAmbient(0.1f, 0.2f, 0.3f); cambia("setAmbient");
    a.setDiffuse(0.1f, 0.2f, 0.3f); cambia("setDiffuse");
    a.setDiffuseRgba(0.1f, 0.2f, 0.3f, 0.4f); cambia("setDiffuseRgba");
    a.setOpacidad(0.5f); cambia("setOpacidad");
    a.setSpecular(0.1f, 0.2f, 0.3f); cambia("setSpecular");
    a.setEmission(0.1f, 0.2f, 0.3f); cambia("setEmission");
    a.setShininess(8.0f); cambia("setShininess");
    a.setUvScale(2.0f, 2.0f); cambia("setUvScale");
    a.setUvOffset(0.5f, 0.5f); cambia("setUvOffset");
    a.setDiffuseMapPath("d.png"); cambia("setDiffuseMapPath");
    a.setSpecularMapPath("s.png"); cambia("setSpecularMapPath");
    a.setNormalMapPath("n.png"); cambia("setNormalMapPath");
    a.setEmissionMapPath("e.png"); cambia("setEmissionMapPath");
    a.setDobleCara(true); cambia("setDobleCara");
    a.setModoTransparencia(IMaterial::ModoTransparencia::RecorteAlfa); cambia("setModoTransparencia");
    a.setModoTransparencia(static_cast<std::uint8_t>(2u)); cambia("setModoTransparencia(uint8)");
    a.setUmbralRecorteAlfa(0.3f); cambia("setUmbralRecorteAlfa");
    a.setShaderFragmentPath("x.frag"); cambia("setShaderFragmentPath");
    a.setShaderVertexPath("x.vert"); cambia("setShaderVertexPath");
    std::stringstream flujo;
    b.saveComponent(&flujo);
    flujo.seekg(0);
    a.loadComponent(&flujo);
    cambia("loadComponent");
    CHECK(siempreNueva, "cada setter y la lectura de disco dan una revision nueva");
    CHECK(a.getDiffuseMapPath().empty() && a.getOpacidad() == 1.0f,
          "leer de disco deja el contenido leido");
}

// Backend que anota lo que se rasteriza: cada dibujo, y cada copia de un
// dibujo instanciado por separado, con los uniforms vigentes (por nombre) y,
// en una copia, su matriz de instancia. soportaInstanciado es configurable.
class BackendRasterizado : public BackendV45Falso {
public:
    struct Copia {
        Handle malla = kInvalidHandle;
        unsigned int primero = 0;
        unsigned int cantidad = 0;
        bool instanciada = false;
        float instancia[16] = {};
        std::unordered_map<std::string, std::vector<float>> uniforms;
        Handle textura0 = kInvalidHandle;
        bool mezcla = false;
        bool mascara = true;
    };
    bool instanciado = true;
    std::vector<Copia> copias;
    int dibujos = 0;
    int texturasCreadas = 0;
    // Subidas de uniforms y llamadas de estado (mezcla, profundidad,
    // texturas) que llegan al backend.
    int subidasUniform = 0;
    int llamadasEstado = 0;

    bool soportaInstanciado() const override { return instanciado; }
    void setBlendEnabled(bool v) override {
        BackendV45Falso::setBlendEnabled(v);
        ++llamadasEstado;
    }
    void setBlendMode(BlendMode) override { ++llamadasEstado; }
    void setDepthMask(bool v) override {
        BackendV45Falso::setDepthMask(v);
        ++llamadasEstado;
    }
    Handle createTexture2D(const Image2D&) override {
        ++texturasCreadas;
        return static_cast<Handle>(700 + texturasCreadas);
    }
    void bindTexture2D(Handle textura, int unidad) override {
        ++llamadasEstado;
        if (unidad == 0) textura0_ = textura;
    }
    void setUniformMat4(int loc, const glm::mat4& m) override {
        ++subidasUniform;
        valores_[loc].assign(glm::value_ptr(m), glm::value_ptr(m) + 16);
    }
    void setUniformVec3(int loc, const glm::vec3& v) override {
        ++subidasUniform;
        valores_[loc] = {v.x, v.y, v.z};
    }
    void setUniformVec4(int loc, const float* v) override {
        ++subidasUniform;
        valores_[loc].assign(v, v + 4);
    }
    void setUniformFloat(int loc, float v) override {
        BackendV45Falso::setUniformFloat(loc, v);
        ++subidasUniform;
        valores_[loc] = {v};
    }
    void setUniformInt(int loc, int v) override {
        BackendV45Falso::setUniformInt(loc, v);
        ++subidasUniform;
        valores_[loc] = {static_cast<float>(v)};
    }
    void drawMesh(Handle malla, unsigned int primero, unsigned int cantidad) override {
        BackendV45Falso::drawMesh(malla, primero, cantidad);
        ++dibujos;
        copias.push_back(copia(malla, primero, cantidad, nullptr));
    }
    void drawMeshInstanced(Handle malla, const float* modelos, unsigned int n,
                           unsigned int primero, unsigned int cantidad) override {
        BackendV45Falso::drawMeshInstanced(malla, modelos, n, primero, cantidad);
        ++dibujos;
        for (unsigned int i = 0; i < n; ++i)
            copias.push_back(copia(malla, primero, cantidad, modelos + 16 * i));
    }

    // Valor vigente del uniform 'nombre' en una copia (vacio si no se subio).
    static const std::vector<float>& uniform(const Copia& c, const char* nombre) {
        static const std::vector<float> kVacio;
        const auto it = c.uniforms.find(nombre);
        return it == c.uniforms.end() ? kVacio : it->second;
    }

private:
    std::unordered_map<int, std::vector<float>> valores_;
    Handle textura0_ = kInvalidHandle;

    Copia copia(Handle malla, unsigned int primero, unsigned int cantidad,
                const float* instancia) {
        Copia c;
        c.malla = malla;
        c.primero = primero;
        c.cantidad = cantidad;
        c.instanciada = instancia != nullptr;
        if (instancia) std::copy(instancia, instancia + 16, c.instancia);
        for (const auto& kv : locations) {
            const auto it = valores_.find(kv.second);
            if (it != valores_.end()) c.uniforms[kv.first] = it->second;
        }
        c.textura0 = textura0_;
        c.mezcla = blendActual;
        c.mascara = depthMaskActual;
        return c;
    }
};

// Lo que rasteriza una copia de sprite: matriz mundo (la de la instancia si
// es instanciada), region, tinte, textura y estado de mezcla.
struct SpriteRasterizado {
    std::vector<float> modelo;
    std::vector<float> uv;
    std::vector<float> tinte;
    std::vector<float> usaTextura;
    Handle textura = kInvalidHandle;
    bool mezcla = false;
    bool mascara = true;
    bool operator==(const SpriteRasterizado& o) const {
        return modelo == o.modelo && uv == o.uv && tinte == o.tinte &&
               usaTextura == o.usaTextura && (usaTextura != std::vector<float>{1.0f} ||
                                              textura == o.textura) &&
               mezcla == o.mezcla && mascara == o.mascara;
    }
};

std::vector<SpriteRasterizado> spritesRasterizados(const BackendRasterizado& backend) {
    std::vector<SpriteRasterizado> salida;
    for (const BackendRasterizado::Copia& c : backend.copias) {
        SpriteRasterizado r;
        const bool instanciada =
            c.instanciada && BackendRasterizado::uniform(c, "uInstanciado") ==
                                 std::vector<float>{1.0f};
        r.modelo = instanciada ? std::vector<float>(c.instancia, c.instancia + 16)
                               : BackendRasterizado::uniform(c, "uModel");
        r.uv = BackendRasterizado::uniform(c, "uUvRect");
        r.tinte = BackendRasterizado::uniform(c, "uTint");
        r.usaTextura = BackendRasterizado::uniform(c, "uUseTexture");
        r.textura = c.textura0;
        r.mezcla = c.mezcla;
        r.mascara = c.mascara;
        salida.push_back(std::move(r));
    }
    return salida;
}

// Escena 2D de sprites: tramos de sprites iguales en el mismo Z, uno distinto
// en medio, sin textura, con otra region, volteado, con filtro cercano y en
// otros Z. Cada sprite tiene su propia X para reconocerlo.
struct EscenaSprites {
    BackendRasterizado backend;
    Rendering::GestorShaders gestor{backend};
    SceneRenderer renderer{backend};
    TextureManager texturas;
    AssetManager assets;
    std::unique_ptr<GameObject> ojo;
    CameraComponent* camaraOjo = nullptr;
    std::vector<std::unique_ptr<GameObject>> objetos;
    ListaDE<GameObject*> lista;
    SceneRegistry registro;
    SceneRenderer::FrameContext ctx;
    // X de cada sprite en el orden esperado de dibujo.
    std::vector<float> ordenEsperado;

    // `repeticiones`: cuantas veces se repite la lista de sprites (cada copia
    // un poco mas arriba), para medir escenas con muchos sprites.
    // `conRegistro`: los sprites viven en un registro de escena (colgados de
    // la raiz, intercalados con objetos sin sprite) y el cuadro recorre su
    // vista de sprites.
    explicit EscenaSprites(bool instanciado, int repeticiones = 1, bool conRegistro = false) {
        backend.instanciado = instanciado;
        texturas.putTexture(kTexturaA, imagenColor(10));
        texturas.putTexture(kTexturaB, imagenColor(20));
        renderer.setGestorShaders(&gestor);
        renderer.setTextureManager(&texturas);

        ojo = GameObjectFactory::createSimpleObject(nullptr, "Ojo");
        ojo->getComponent<Transform>()->setTranslatef(0.0f, 0.0f, 30.0f);
        auto cam = std::make_unique<CameraComponent>();
        camaraOjo = cam.get();
        camaraOjo->setUp(ojo.get());
        ojo->addComponent(std::move(cam));

        struct Def {
            float z;
            const char* textura;
            float tinteR;
            bool otraRegion;
            bool volteado;
            bool cercano;
        };
        const Def defs[] = {
            {0.0f, kTexturaA, 1.0f, false, false, false},
            {0.0f, kTexturaA, 1.0f, false, false, false},
            {1.0f, "", 0.5f, false, false, false},
            {0.0f, kTexturaA, 1.0f, false, false, false},
            {0.0f, kTexturaB, 1.0f, false, false, false},
            {0.0f, kTexturaA, 1.0f, false, false, false},
            {1.0f, "", 0.5f, false, false, false},
            {0.0f, kTexturaA, 1.0f, false, false, false},
            {-1.0f, kTexturaA, 1.0f, false, true, false},
            {-1.0f, kTexturaA, 1.0f, false, true, false},
            {0.5f, kTexturaA, 1.0f, true, false, false},
            {0.5f, kTexturaA, 1.0f, true, false, false},
            {0.5f, kTexturaA, 1.0f, false, false, true},
            {1.0f, "", 0.5f, false, false, false},
            {1.0f, "", 0.25f, false, false, false},
            {2.0f, kTexturaB, 1.0f, false, false, false},
        };
        std::vector<std::pair<float, float>> zx;
        int i = 0;
        for (int rep = 0; rep < repeticiones; ++rep)
        for (const Def& d : defs) {
            auto obj = GameObjectFactory::createSimpleObject(nullptr, "Sprite");
            const float x = static_cast<float>(i++) - 8.0f;
            obj->getComponent<Transform>()->setTranslatef(x, static_cast<float>(rep), d.z);
            auto sprite = std::make_unique<SpriteRenderer>();
            sprite->setRutaTextura(d.textura);
            sprite->setTint(d.tinteR, 1.0f, 1.0f, 1.0f);
            sprite->setTamano(1.5f, 0.75f);
            if (d.otraRegion) sprite->setUvRect(0.0f, 0.0f, 0.5f, 0.5f);
            sprite->setFlipX(d.volteado);
            sprite->setFiltroCercano(d.cercano);
            obj->addComponent(std::move(sprite));
            if (conRegistro) {
                registro.createObject(std::move(obj), registro.getRoot());
                registro.createObject(GameObjectFactory::createSimpleObject(nullptr, "Vacio"),
                                      registro.getRoot());
            } else {
                lista.addLast(obj.get());
                objetos.push_back(std::move(obj));
            }
            zx.push_back({d.z, x});
        }
        std::stable_sort(zx.begin(), zx.end(),
                         [](const auto& a, const auto& b) { return a.first < b.first; });
        for (const auto& par : zx) ordenEsperado.push_back(par.second);

        ctx.gameObjects = conRegistro ? registro.getGameObjects() : &lista;
        ctx.registro = conRegistro ? &registro : nullptr;
        ctx.assetManager = &assets;
        ctx.deltaTime = 1.0f / 60.0f;
        ctx.framebufferWidth = 64;
        ctx.framebufferHeight = 64;
        ctx.mostrarGrilla = false;
        ctx.mostrarVisualesDepuracion = false;
        ctx.modo2D = true;
    }
    ~EscenaSprites() { renderer.setGestorShaders(nullptr); }

    std::vector<SpriteRasterizado> cuadro(int* dibujos = nullptr) {
        backend.copias.clear();
        backend.dibujos = 0;
        backend.subidasUniform = 0;
        backend.llamadasEstado = 0;
        renderer.render(ctx, ojo.get(), camaraOjo);
        if (dibujos) *dibujos = backend.dibujos;
        return spritesRasterizados(backend);
    }
};

// Muchos sprites (16 repeticiones de la lista: 256): dibujos, subidas de
// uniforms y llamadas de estado por cuadro con y sin instanciado.
void testMuchosSpritesMedicion() {
    EscenaSprites sin(false, 16);
    EscenaSprites con(true, 16);
    sin.cuadro();
    con.cuadro();
    int dibujosSin = 0;
    int dibujosCon = 0;
    const auto rasterSin = sin.cuadro(&dibujosSin);
    const auto rasterCon = con.cuadro(&dibujosCon);
    CHECK(rasterSin.size() == 256u && rasterCon == rasterSin,
          "con muchos sprites se rasteriza lo mismo en el mismo orden con instanciado");
    std::cout << "  [sprites] 256 sprites por cuadro: dibujos " << dibujosSin << " -> "
              << dibujosCon << ", subidas de uniforms " << sin.backend.subidasUniform << " -> "
              << con.backend.subidasUniform << ", llamadas de estado "
              << sin.backend.llamadasEstado << " -> " << con.backend.llamadasEstado
              << std::endl;
}

void testSpritesMismoOrdenConYSinInstanciado() {
    EscenaSprites sin(false);
    EscenaSprites con(true);
    int dibujosSin = 0;
    int dibujosCon = 0;
    sin.cuadro();
    con.cuadro();
    const auto rasterSin = sin.cuadro(&dibujosSin);
    const auto rasterCon = con.cuadro(&dibujosCon);

    bool ordenEsperado = rasterSin.size() == sin.ordenEsperado.size();
    for (std::size_t i = 0; ordenEsperado && i < rasterSin.size(); ++i)
        ordenEsperado = rasterSin[i].modelo.size() == 16 &&
                        rasterSin[i].modelo[12] == sin.ordenEsperado[i];
    CHECK(ordenEsperado,
          "los sprites se dibujan de atras hacia adelante y en orden de jerarquia con el mismo Z");
    bool estado = true;
    for (const SpriteRasterizado& r : rasterSin)
        estado = estado && r.mezcla && !r.mascara;
    CHECK(estado, "cada sprite se dibuja con mezcla y sin escribir profundidad");
    CHECK(rasterCon == rasterSin,
          "con instanciado en el backend se rasteriza lo mismo en el mismo orden");
    std::cout << "  [sprites] " << rasterSin.size() << " sprites, dibujos por cuadro sin "
              << "instanciado " << dibujosSin << ", con instanciado " << dibujosCon << std::endl;
}

// Con el registro de la escena el cuadro recorre la vista de sprites: se
// rasteriza lo mismo, en el mismo orden, que recorriendo la lista entera.
void testSpritesConRegistroMismoOrden() {
    EscenaSprites lista(false);
    EscenaSprites registro(false, 1, true);
    lista.cuadro();
    registro.cuadro();
    const auto rasterLista = lista.cuadro();
    const auto rasterRegistro = registro.cuadro();
    CHECK(!rasterLista.empty() && rasterRegistro == rasterLista,
          "con el registro de la escena los sprites se rasterizan igual y en el mismo orden");
}

// Agrupado de sprites sin GL: solo junta consecutivos con la misma ruta,
// filtro, region y tinte, y nunca reordena.
void testAgruparSpritesContiguos() {
    using Rendering::ClaveSprite;
    auto clave = [](const char* ruta, float tinte = 1.0f, float u1 = 1.0f, bool cercano = false) {
        ClaveSprite c;
        c.rutaTextura = ruta;
        c.tinte[0] = tinte;
        c.uvRect[2] = u1;
        c.filtroCercano = cercano;
        return c;
    };
    const std::string a1 = "a.png";
    const std::string a2 = "a.png";  // otra cadena con la misma ruta
    const std::vector<ClaveSprite> claves = {
        clave(a1.c_str()), clave(a2.c_str()), clave("b.png"), clave(a1.c_str()),
        clave(nullptr),    clave(""),         clave(nullptr, 0.5f), clave(a1.c_str(), 1.0f, 0.5f),
        clave(a1.c_str(), 1.0f, 0.5f), clave(a1.c_str(), 1.0f, 0.5f, true),
    };
    const auto tramos = Rendering::agruparSpritesContiguos(claves);
    const std::vector<std::pair<std::size_t, std::size_t>> esperados = {
        {0, 2}, {2, 1}, {3, 1}, {4, 2}, {6, 1}, {7, 2}, {9, 1}};
    bool iguales = tramos.size() == esperados.size();
    for (std::size_t i = 0; iguales && i < tramos.size(); ++i)
        iguales = tramos[i].inicio == esperados[i].first &&
                  tramos[i].cantidad == esperados[i].second;
    CHECK(iguales,
          "los sprites se juntan solo con sus vecinos de igual ruta, filtro, region y tinte");
    CHECK(Rendering::agruparSpritesContiguos({}).empty(), "sin sprites no hay tramos");
}

// Agrupado por clase sin GL: tramos consecutivos de la misma clase, en orden.
void testAgruparTramosIguales() {
    const auto tramos = Rendering::agruparTramosIguales({-1, -1, -1, 3, -1, 1, 1, 2, -1});
    const std::vector<std::pair<std::size_t, std::size_t>> esperados = {
        {0, 3}, {3, 1}, {4, 1}, {5, 2}, {7, 1}, {8, 1}};
    bool iguales = tramos.size() == esperados.size();
    for (std::size_t i = 0; iguales && i < tramos.size(); ++i)
        iguales = tramos[i].inicio == esperados[i].first &&
                  tramos[i].cantidad == esperados[i].second;
    CHECK(iguales, "los nodos se juntan en tramos consecutivos del mismo rango de indices");
    CHECK(Rendering::agruparTramosIguales({}).empty(), "sin nodos no hay tramos");
}

// Lo que rasteriza una copia de nodo del terreno: rango de indices, nodo y
// deslizamiento (los de la instancia si es instanciada).
struct NodoRasterizado {
    unsigned int primero = 0;
    unsigned int cantidad = 0;
    std::vector<float> nodo;
    std::vector<float> morph;
    bool operator==(const NodoRasterizado& o) const {
        return primero == o.primero && cantidad == o.cantidad && nodo == o.nodo &&
               morph == o.morph;
    }
};

std::vector<NodoRasterizado> nodosRasterizados(const BackendRasterizado& backend) {
    std::vector<NodoRasterizado> salida;
    for (const BackendRasterizado::Copia& c : backend.copias) {
        NodoRasterizado r;
        r.primero = c.primero;
        r.cantidad = c.cantidad;
        const bool instanciada =
            c.instanciada && BackendRasterizado::uniform(c, "uInstanciado") ==
                                 std::vector<float>{1.0f};
        r.nodo = instanciada ? std::vector<float>(c.instancia, c.instancia + 3)
                             : BackendRasterizado::uniform(c, "uNodo");
        r.morph = instanciada ? std::vector<float>(c.instancia + 4, c.instancia + 8)
                              : BackendRasterizado::uniform(c, "uMorph");
        salida.push_back(std::move(r));
    }
    return salida;
}

// Terreno plano visto desde cerca de una esquina: el quadtree elige nodos de
// varios niveles, enteros y por cuartos. Se dibuja la pasada de color y la de
// profundidad de una sombra.
struct EscenaTerreno {
    TempPruebas::CarpetaPrueba carpeta{"funshi_terreno_lotes"};
    BackendRasterizado backend;
    Rendering::GestorShaders gestor{backend};
    MeshRenderer entorno;
    Rendering::TerrenoRenderer renderer;
    Terreno terreno;
    glm::mat4 modelo{1.0f};
    glm::mat4 vista =
        glm::lookAt(glm::vec3(4.0f, 6.0f, 4.0f), glm::vec3(40.0f, 0.0f, 40.0f), glm::vec3(0, 1, 0));
    glm::mat4 proyeccion = glm::perspective(glm::radians(70.0f), 1.0f, 0.1f, 400.0f);

    explicit EscenaTerreno(bool instanciado) {
        backend.instanciado = instanciado;
        entorno.setBackend(backend);
        entorno.setGestorShaders(&gestor);
        renderer.setBackend(backend);
        renderer.setGestorShaders(&gestor);
        terreno.crearPlano(129, 256.0f, 10.0f, 256.0f, 0.5f,
                           (carpeta.ruta() / "plano.ftern").string());
        terreno.setDistanciaDetalle(8.0f);
    }
    ~EscenaTerreno() {
        renderer.clearCache();
        renderer.setGestorShaders(nullptr);
    }

    std::vector<NodoRasterizado> color(int* dibujos = nullptr) {
        backend.copias.clear();
        backend.dibujos = 0;
        renderer.dibujar(terreno, glm::value_ptr(modelo), glm::value_ptr(vista),
                         glm::value_ptr(proyeccion), entorno);
        if (dibujos) *dibujos = backend.dibujos;
        return nodosRasterizados(backend);
    }
    std::vector<NodoRasterizado> profundidad(int* dibujos = nullptr) {
        backend.copias.clear();
        backend.dibujos = 0;
        const glm::mat4 luz = glm::ortho(-200.0f, 200.0f, -200.0f, 200.0f, 0.1f, 400.0f) *
                              glm::lookAt(glm::vec3(128, 100, 128), glm::vec3(128, 0, 128),
                                          glm::vec3(0, 0, 1));
        renderer.dibujarProfundidad(terreno, glm::value_ptr(modelo), luz,
                                    glm::vec3(4.0f, 6.0f, 4.0f), false, glm::vec3(0.0f), 1.0f);
        if (dibujos) *dibujos = backend.dibujos;
        return nodosRasterizados(backend);
    }
};

void testTerrenoMismosNodosConYSinInstanciado() {
    EscenaTerreno sin(false);
    EscenaTerreno con(true);
    int dibujosSin = 0;
    int dibujosCon = 0;
    const auto colorSin = sin.color(&dibujosSin);
    const auto colorCon = con.color(&dibujosCon);
    CHECK(sin.terreno.tieneDatos() && colorSin.size() == sin.renderer.nodosDibujados() &&
              colorSin.size() > 4,
          "sin instanciado el terreno dibuja un nodo por dibujo");
    bool niveles = false;
    for (const NodoRasterizado& n : colorSin)
        niveles = niveles || (n.nodo.size() == 3 && n.nodo[2] != colorSin.front().nodo[2]);
    CHECK(niveles, "la seleccion tiene nodos de varios tamanos");
    CHECK(colorCon == colorSin,
          "con instanciado el terreno rasteriza los mismos nodos en el mismo orden");

    int sombraSin = 0;
    int sombraCon = 0;
    const auto profSin = sin.profundidad(&sombraSin);
    const auto profCon = con.profundidad(&sombraCon);
    CHECK(!profSin.empty() && profCon == profSin,
          "la profundidad del terreno rasteriza los mismos nodos con y sin instanciado");
    // Con mas luces de las que ilumina un dibujo cada nodo sube las suyas: se
    // dibuja uno por uno aunque el backend instancie.
    std::vector<LightData> luces(static_cast<std::size_t>(LightSystem::kMaxLights) + 1);
    con.entorno.setLuces(luces.data(), static_cast<int>(luces.size()), nullptr);
    int dibujosLuces = 0;
    const auto colorLuces = con.color(&dibujosLuces);
    CHECK(colorLuces == colorSin && dibujosLuces == static_cast<int>(colorSin.size()),
          "con luces por nodo el terreno dibuja un nodo por dibujo");

    std::cout << "  [terreno] " << colorSin.size() << " nodos de color y " << profSin.size()
              << " de sombra; dibujos sin instanciado " << dibujosSin << "+" << sombraSin
              << ", con instanciado " << dibujosCon << "+" << sombraCon << std::endl;
}

// Backend que anota cada dibujo de un lote de particulas: modo de mezcla,
// vertices, color del primer vertice y si se dibujo con textura.
class BackendParticulas : public BackendV45Falso {
public:
    struct DibujoLote {
        int modo = -1;
        unsigned int vertices = 0;
        float color[4] = {};
        int usaTextura = -1;
        Handle textura0 = kInvalidHandle;
    };
    std::vector<DibujoLote> dibujos;
    int texturasCreadas = 0;

    Handle createTexture2D(const Image2D&) override {
        ++texturasCreadas;
        return static_cast<Handle>(700 + texturasCreadas);
    }
    void bindTexture2D(Handle textura, int unidad) override {
        if (unidad == 0) textura0_ = textura;
    }
    void setBlendMode(BlendMode modo) override { modo_ = static_cast<int>(modo); }
    Handle createParticulasBatch(const float* v, std::size_t n) override {
        const Handle h = siguiente_++;
        datos_[h].assign(v, v + n * ParticulasBuilder::kFloatsPorVertice);
        return h;
    }
    void updateParticulasBatch(Handle h, const float* v, std::size_t n) override {
        datos_[h].assign(v, v + n * ParticulasBuilder::kFloatsPorVertice);
    }
    void drawParticulasBatch(Handle h, unsigned int vertices) override {
        DibujoLote d;
        d.modo = modo_;
        d.vertices = vertices;
        const std::vector<float>& v = datos_[h];
        if (v.size() >= 9) std::copy(v.begin() + 5, v.begin() + 9, d.color);
        d.usaTextura = ultimoInt("uUseTexture");
        d.textura0 = textura0_;
        dibujos.push_back(d);
    }

private:
    int modo_ = -1;
    Handle textura0_ = kInvalidHandle;
    Handle siguiente_ = 50;
    std::unordered_map<Handle, std::vector<float>> datos_;
};

// Escena de particulas: cuatro perfiles (dos aditivos, uno con textura), un
// emisor sin perfil y emisores con textura propia, intercalados. El color de
// cada perfil (o del emisor sin perfil) identifica su grupo y cada grupo
// tiene una cantidad distinta de particulas.
struct EscenaParticulas {
    BackendParticulas backend;
    Rendering::GestorShaders gestor{backend};
    TextureManager texturas;
    Rendering::ParticulasRenderer renderer;
    SistemaParticulas sistema;
    std::vector<std::shared_ptr<PerfilParticula>> perfiles;
    // Particulas emitidas por grupo (perfil, textura propia).
    std::map<std::pair<const PerfilParticula*, std::string>, int> grupos;
    glm::mat4 vista = glm::lookAt(glm::vec3(0, 0, 10), glm::vec3(0), glm::vec3(0, 1, 0));
    glm::mat4 proyeccion = glm::perspective(glm::radians(60.0f), 1.0f, 0.1f, 100.0f);

    const char* const kOverride1 = "/proyecto/Assets/Particulas/Texturas/chispa_propia.png";
    const char* const kOverride2 = "/proyecto/Assets/Particulas/Texturas/humo_propio_b.png";
    const char* const kTexturaPerfil = "/proyecto/Assets/Particulas/Texturas/perfil_humo.png";

    EscenaParticulas() {
        texturas.putTexture(kOverride1, imagenColor(50));
        texturas.putTexture(kOverride2, imagenColor(60));
        texturas.putTexture(kTexturaPerfil, imagenColor(70));
        renderer.setBackend(&backend);
        renderer.setGestorShaders(&gestor);
        renderer.setTextureManager(&texturas);
        for (int i = 0; i < 4; ++i) {
            auto perfil = std::make_shared<PerfilParticula>();
            perfil->nombre = "Perfil" + std::to_string(i);
            perfil->colores = {{0.1f * static_cast<float>(i + 1), 0.0f, 0.0f, 1.0f}};
            perfil->aditiva = (i == 2 || i == 3);
            if (i == 1) perfil->textura = kTexturaPerfil;
            perfiles.push_back(perfil);
        }
    }
    ~EscenaParticulas() { renderer.destruir(); }

    void emitir(int perfil, const char* textura, int cantidad, float rojoSinPerfil = 0.9f) {
        ParametrosEmisor parametros;
        parametros.vidaMinima = 5.0f;
        parametros.vidaMaxima = 5.0f;
        parametros.color[0] = rojoSinPerfil;
        const float origen[3] = {0.0f, 0.0f, 0.0f};
        std::shared_ptr<const PerfilParticula> p =
            perfil >= 0 ? perfiles[static_cast<std::size_t>(perfil)] : nullptr;
        for (int i = 0; i < cantidad; ++i) sistema.emitir(parametros, origen, p, textura);
        grupos[{p.get(), textura}] += cantidad;
    }

    // Emisiones intercaladas de todos los grupos.
    void llenar() {
        emitir(0, "", 3);
        emitir(1, "", 2);
        emitir(0, kOverride2, 4);
        emitir(-1, "", 5);
        emitir(2, "", 6);
        emitir(-1, kOverride1, 7);
        emitir(3, kOverride1, 1);
        emitir(1, kOverride1, 8);
        emitir(0, "", 2);
        emitir(3, "", 9);
        emitir(0, kOverride1, 10);
    }

    void cuadro() {
        backend.dibujos.clear();
        renderer.dibujar(sistema, glm::value_ptr(vista), glm::value_ptr(proyeccion));
    }
};

void testParticulasOrdenDeGrupos() {
    EscenaParticulas escena;
    escena.llenar();
    escena.cuadro();

    // Orden esperado: el de la clave (direccion del perfil, ruta propia),
    // primero los grupos con mezcla alfa y despues los aditivos.
    struct Esperado {
        int modo;
        unsigned int vertices;
        float rojo;
        int usaTextura;
    };
    std::vector<Esperado> esperados;
    for (int pasada = 0; pasada < 2; ++pasada) {
        for (const auto& grupo : escena.grupos) {
            const PerfilParticula* perfil = grupo.first.first;
            const bool aditiva = perfil && perfil->aditiva;
            if (aditiva != (pasada == 1)) continue;
            Esperado e;
            e.modo = static_cast<int>(aditiva ? BlendMode::Additive : BlendMode::Alpha);
            e.vertices = static_cast<unsigned int>(grupo.second) *
                         static_cast<unsigned int>(ParticulasBuilder::kVerticesPorParticula);
            e.rojo = perfil ? perfil->colores.front()[0] : 0.9f;
            e.usaTextura = (!grupo.first.second.empty() || (perfil && !perfil->textura.empty()))
                               ? 1
                               : 0;
            esperados.push_back(e);
        }
    }
    const auto& dibujos = escena.backend.dibujos;
    bool iguales = dibujos.size() == esperados.size() && dibujos.size() == 10u;
    for (std::size_t i = 0; iguales && i < dibujos.size(); ++i) {
        iguales = dibujos[i].modo == esperados[i].modo &&
                  dibujos[i].vertices == esperados[i].vertices &&
                  std::fabs(dibujos[i].color[0] - esperados[i].rojo) < 1e-6f &&
                  dibujos[i].usaTextura == esperados[i].usaTextura;
    }
    CHECK(iguales,
          "los grupos de particulas se dibujan en el orden de su clave, los alfa antes que "
          "los aditivos");

    // Dos grupos con la misma ruta propia usan la misma textura; grupos con
    // rutas distintas, texturas distintas.
    Handle conOverride1 = kInvalidHandle;
    bool mismaTextura = iguales;
    for (int pasada = 0, i = 0; pasada < 2; ++pasada) {
        for (const auto& grupo : escena.grupos) {
            const PerfilParticula* perfil = grupo.first.first;
            if ((perfil && perfil->aditiva) != (pasada == 1)) continue;
            if (grupo.first.second == escena.kOverride1) {
                if (conOverride1 == kInvalidHandle)
                    conOverride1 = dibujos[static_cast<std::size_t>(i)].textura0;
                mismaTextura = mismaTextura &&
                               dibujos[static_cast<std::size_t>(i)].textura0 == conOverride1;
            }
            ++i;
        }
    }
    CHECK(mismaTextura && conOverride1 != kInvalidHandle,
          "los grupos con la misma textura propia la comparten");

    // Un segundo cuadro dibuja lo mismo.
    const auto primero = dibujos;
    escena.cuadro();
    bool mismo = escena.backend.dibujos.size() == primero.size();
    for (std::size_t i = 0; mismo && i < primero.size(); ++i)
        mismo = escena.backend.dibujos[i].vertices == primero[i].vertices &&
                escena.backend.dibujos[i].modo == primero[i].modo;
    CHECK(mismo, "el cuadro siguiente dibuja los mismos grupos");

    // Reservas de memoria de un cuadro en regimen (informativo).
    reservasRender = 0;
    contarReservasRender = true;
    escena.cuadro();
    contarReservasRender = false;
    std::cout << "  [particulas] " << escena.sistema.cantidad() << " particulas en "
              << primero.size() << " grupos: reservas de memoria por cuadro "
              << reservasRender << std::endl;
}

// CacheLotesPorVista sola: una cache por vista y desalojo de las vistas
// previas que ya no estan.
void testCacheLotesPorVista() {
    Rendering::CacheLotesPorVista caches;
    auto malla = crearTrianguloConNormales(1.0f, 0u);
    std::vector<Rendering::PiezaLoteEstatico> piezas(2);
    for (std::size_t i = 0; i < piezas.size(); ++i) {
        Rendering::PiezaLoteEstatico& p = piezas[i];
        p.indiceOrigen = i;
        p.idObjeto = static_cast<int>(i + 1);
        p.malla = malla.get();
        p.indiceCantidad = static_cast<unsigned int>(malla->indices.size());
        const glm::mat4 m = glm::translate(glm::mat4(1.0f), glm::vec3(float(i) * 2.0f, 0, 0));
        std::copy(glm::value_ptr(m), glm::value_ptr(m) + 16, p.modelo);
    }
    std::vector<Rendering::PiezaLoteEstatico> solo1 = piezas;
    solo1[1].modelo[12] += 1.0f;

    int a = 0;
    int b = 0;
    Rendering::CacheLotesEstaticos& principal = caches.vista(nullptr);
    Rendering::CacheLotesEstaticos& previaA = caches.vista(&a);
    CHECK(&caches.vista(nullptr) == &principal && &caches.vista(&a) == &previaA &&
              &caches.vista(&b) != &previaA,
          "cada vista tiene su propia cache y la misma vista devuelve la misma");
    bool sinRehornear = true;
    for (int i = 0; i < 3; ++i) {
        const auto r1 = principal.construir(piezas);
        const auto r2 = previaA.construir(solo1);
        if (i > 0) sinRehornear = sinRehornear && r1.lotesReconstruidos == 0 &&
                                  r2.lotesReconstruidos == 0;
    }
    CHECK(sinRehornear, "dos vistas con la misma clave y distintas piezas no se pisan");

    int descartadas = 0;
    caches.conservarVistas({&a}, [&](std::uint64_t) { ++descartadas; });
    CHECK(caches.cantidadVistasPrevias() == 1u && descartadas == 0,
          "conservar las vistas vivas no suelta nada (la vacia de b se quita sin mallas)");
    caches.conservarVistas({}, [&](std::uint64_t) { ++descartadas; });
    CHECK(caches.cantidadVistasPrevias() == 0u && descartadas == 1 &&
              caches.cantidadEnCache() == 1u,
          "una vista previa que ya no esta suelta su lote; la principal queda");
    caches.limpiar([&](std::uint64_t) { ++descartadas; });
    CHECK(caches.cantidadEnCache() == 0u && descartadas == 2,
          "limpiar suelta tambien la cache de la pasada principal");
}

}  // namespace

void pruebasLotesDibujo() {
    testLoteEstaticoUnaVista();
    testLoteEstaticoDosVistas();
    testCacheLotesPorVista();
    testMaterialesMismoOrdenYEstado(false);
    testMaterialesMismoOrdenYEstado(true);
    testMaterialCambiadoSeVeEnElCuadroSiguiente();
    testRevisionMaterial();
    testAgruparSpritesContiguos();
    testSpritesMismoOrdenConYSinInstanciado();
    testSpritesConRegistroMismoOrden();
    testMuchosSpritesMedicion();
    testAgruparTramosIguales();
    testTerrenoMismosNodosConYSinInstanciado();
    testParticulasOrdenDeGrupos();
}
