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
    std::cout << "  [lote estatico] dos vistas, mallas creadas/destruidas en " << kCuadros
              << " cuadros sin cambios: " << creadas << "/" << destruidas
              << " (dibujos por cuadro " << primero.dibujos << ")" << std::endl;

    ConfigRendimiento::actual() = cfgOriginal;
}

}  // namespace

void pruebasLotesDibujo() {
    testLoteEstaticoUnaVista();
    testLoteEstaticoDosVistas();
}
