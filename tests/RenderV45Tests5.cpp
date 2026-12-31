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

#include "RenderV45TestsDetalle.h"

#include "../FunshiEngineGL/src/Objetos/Componentes/Escena/CameraComponent.h"
#include "../FunshiEngineGL/src/Rendering/Escena/SceneRenderer.h"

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
}
