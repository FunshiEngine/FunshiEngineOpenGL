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
// Objetivo de render de la pasada principal (panel "Scene view"): RenderTarget
// con el tamano pedido y la pasada de la escena dibujando en todo ese tamano,
// tambien cuando el tamano cambia en cada cuadro (transicion entre el panel y
// la pantalla completa), donde el objetivo se reserva una vez y se dibuja en
// un subrectangulo.
#include <iostream>
#include <memory>
#include <vector>

#include "../FunshiEngineGL/src/Estructuras/ListasEnlazadas/ListasDoblementeEnlazada/ListaDE.h"
#include "../FunshiEngineGL/src/Objetos/GameObject.h"
#include "../FunshiEngineGL/src/Objetos/GameObjectFactory.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Escena/CameraComponent.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Escena/Transform.h"
#include "../FunshiEngineGL/src/Rendering/Backend/IRenderBackend.h"
#include "../FunshiEngineGL/src/Rendering/Escena/RenderTarget.h"
#include "../FunshiEngineGL/src/Rendering/Escena/SceneRenderer.h"

using Rendering::Backend::BlendMode;
using Rendering::Backend::DepthFunc;
using Rendering::Backend::Handle;
using Rendering::Backend::Image2D;
using Rendering::Backend::IRenderBackend;
using Rendering::Backend::kInvalidHandle;
using Rendering::Backend::MeshData;

namespace {

int* totalPtr = nullptr;
int* fallosPtr = nullptr;

#define CHECK(cond, msg)                                                       \
    do {                                                                       \
        ++*totalPtr;                                                           \
        if (!(cond)) {                                                         \
            ++*fallosPtr;                                                      \
            std::cout << "  [FALLO] " << msg << " (linea " << __LINE__ << ")"  \
                      << std::endl;                                            \
        }                                                                      \
    } while (0)

// Backend sin GPU que cuenta los objetivos de render creados y destruidos y
// anota el viewport que se fija sobre cada objetivo ligado.
class BackendObjetivos : public IRenderBackend {
public:
    struct Viewport {
        Handle objetivo;
        int x, y, ancho, alto;
    };
    struct Creacion {
        Handle objetivo;
        int ancho, alto;
    };
    std::vector<Creacion> creados;
    int destruidos = 0;
    Handle ligado = kInvalidHandle;
    std::vector<Viewport> viewports;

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

    Handle createRenderTarget(int ancho, int alto) override {
        const Handle h = ++siguiente_;
        creados.push_back({h, ancho, alto});
        return h;
    }
    void destroyRenderTarget(Handle) override { ++destruidos; }
    void bindRenderTarget(Handle target) override { ligado = target; }
    void bindDefaultFramebuffer() override { ligado = kInvalidHandle; }
    Handle renderTargetColorTexture(Handle t) const override { return t + 100000; }
    Handle renderTargetDepthTexture(Handle t) const override { return t + 300000; }
    void* imguiTextureId(Handle) const override { return nullptr; }

    Handle createDepthTarget(int) override { return ++siguiente_; }
    Handle createDepthTargetCubo(int) override { return ++siguiente_; }
    void bindDepthTargetCuboFace(Handle, int) override {}
    void destroyDepthTarget(Handle) override {}
    void bindDepthTarget(Handle) override {}
    Handle depthTargetTexture(Handle t) const override { return t + 200000; }
    bool soportaCopiaProfundidad() const override { return false; }
    bool copyDepthTarget(Handle, Handle, int) override { return false; }

    void setViewport(int x, int y, int ancho, int alto) override {
        viewports.push_back({ligado, x, y, ancho, alto});
    }
    void clearScreen(const float[3]) override {}
    void applyBaseState() override {}
    void setClearColor(const float[3]) override {}
    const char* diagnosticoGPU() const override { return "backend-objetivos"; }
    void setBlendEnabled(bool) override {}
    void setBlendMode(BlendMode) override {}
    void setDepthTestEnabled(bool) override {}
    void setDepthMask(bool) override {}
    void setDepthFunc(DepthFunc) override {}
    void drawFullscreenTriangle() override {}

private:
    Handle siguiente_ = 10;
};

// resize deja el objetivo con el tamano exacto pedido: lo recrea cuando el
// tamano cambia, no hace nada si es el mismo e ignora tamanos no positivos.
void resizeConTamanoExacto() {
    BackendObjetivos backend;
    RenderTarget objetivo(backend);
    objetivo.resize(100, 50);
    CHECK(backend.creados.size() == 1 && backend.creados[0].ancho == 100 &&
              backend.creados[0].alto == 50,
          "resize crea el objetivo con el tamano pedido");
    CHECK(objetivo.getWidth() == 100 && objetivo.getHeight() == 50,
          "el objetivo informa el tamano pedido");
    CHECK(objetivo.getColorTexture() == backend.creados[0].objetivo + 100000 &&
              objetivo.getDepthTexture() == backend.creados[0].objetivo + 300000,
          "el objetivo toma las texturas de color y profundidad del backend");
    objetivo.resize(100, 50);
    CHECK(backend.creados.size() == 1 && backend.destruidos == 0,
          "resize con el mismo tamano no recrea el objetivo");
    objetivo.resize(0, 80);
    objetivo.resize(80, -1);
    CHECK(backend.creados.size() == 1 && objetivo.getWidth() == 100,
          "resize ignora tamanos no positivos");
    objetivo.resize(120, 60);
    CHECK(backend.creados.size() == 2 && backend.destruidos == 1 &&
              objetivo.getWidth() == 120 && objetivo.getHeight() == 60,
          "resize con otro tamano destruye y recrea el objetivo");
    objetivo.resize(60, 30);
    CHECK(backend.creados.size() == 3 && backend.creados[2].ancho == 60 &&
              backend.creados[2].alto == 30,
          "un tamano menor tambien recrea el objetivo con el tamano exacto");
}

// Camara y escena vacia con las que la pasada recorre el camino del panel.
struct EscenaMinima {
    std::unique_ptr<GameObject> camaraObj;
    CameraComponent* camara = nullptr;
    ListaDE<GameObject*> objetos;

    EscenaMinima() {
        camaraObj = GameObjectFactory::createSimpleObject(nullptr, "Camara");
        camaraObj->getComponent<Transform>()->setTranslatef(0.0f, 0.0f, 5.0f);
        auto componente = std::make_unique<CameraComponent>();
        camara = componente.get();
        camara->setUp(camaraObj.get());
        camaraObj->addComponent(std::move(componente));
    }

    SceneRenderer::FrameContext contexto(RenderTarget* destino, int ancho, int alto) {
        SceneRenderer::FrameContext ctx;
        ctx.gameObjects = &objetos;
        ctx.deltaTime = 1.0f / 60.0f;
        ctx.framebufferWidth = 800;
        ctx.framebufferHeight = 600;
        ctx.mostrarGrilla = false;
        ctx.mostrarVisualesDepuracion = false;
        ctx.destinoPrincipal = destino;
        ctx.destinoAncho = ancho;
        ctx.destinoAlto = alto;
        return ctx;
    }
};

// true si durante el cuadro se fijo el viewport (0, 0, ancho, alto) con el
// objetivo `h` ligado.
bool dibujoEnObjetivo(const BackendObjetivos& backend, Handle h, int ancho, int alto) {
    for (const BackendObjetivos::Viewport& v : backend.viewports)
        if (v.objetivo == h && v.x == 0 && v.y == 0 && v.ancho == ancho && v.alto == alto)
            return true;
    return false;
}

// Transicion de viewport: el tamano pedido cambia en cada cuadro y la pasada
// dibuja la escena en el rectangulo (0, 0, ancho, alto) del objetivo; al
// terminar vuelve al framebuffer de la ventana con su viewport.
void pasadaPrincipalSigueElTamanoPedido() {
    BackendObjetivos backend;
    SceneRenderer renderer(backend);
    EscenaMinima escena;
    RenderTarget destino(backend);

    const int tamanos[][2] = {{300, 200}, {420, 290}, {560, 390}, {700, 510}, {800, 600}};
    bool siempreTamanoPedido = true;
    bool siempreDibujaEnElObjetivo = true;
    bool siempreVuelveALaVentana = true;
    for (const auto& t : tamanos) {
        backend.viewports.clear();
        SceneRenderer::FrameContext ctx = escena.contexto(&destino, t[0], t[1]);
        renderer.render(ctx, escena.camaraObj.get(), escena.camara);
        if (destino.getWidth() != t[0] || destino.getHeight() != t[1])
            siempreTamanoPedido = false;
        if (!dibujoEnObjetivo(backend, destino.getTargetHandle(), t[0], t[1]))
            siempreDibujaEnElObjetivo = false;
        const BackendObjetivos::Viewport& ultimo = backend.viewports.back();
        if (backend.ligado != kInvalidHandle || ultimo.ancho != 800 || ultimo.alto != 600)
            siempreVuelveALaVentana = false;
    }
    CHECK(siempreTamanoPedido, "el objetivo del panel queda con el tamano pedido en cada cuadro");
    CHECK(siempreDibujaEnElObjetivo,
          "la pasada dibuja en (0, 0, ancho, alto) con el objetivo del panel ligado");
    CHECK(siempreVuelveALaVentana,
          "al terminar la pasada queda ligado el framebuffer de la ventana con su viewport");
}

// resizeReservando conserva las texturas mientras alcancen, informa el tamano
// en uso y las UV donde termina, y resize vuelve al tamano exacto.
void resizeReservandoReutilizaLasTexturas() {
    BackendObjetivos backend;
    RenderTarget objetivo(backend);
    CHECK(objetivo.getUvMaxU() == 1.0f && objetivo.getUvMaxV() == 1.0f,
          "sin texturas las UV llegan a 1");
    objetivo.resize(300, 200);
    CHECK(objetivo.getAllocatedWidth() == 300 && objetivo.getAllocatedHeight() == 200 &&
              objetivo.getUvMaxU() == 1.0f && objetivo.getUvMaxV() == 1.0f,
          "con tamano exacto las texturas miden lo mismo y las UV llegan a 1");
    objetivo.resizeReservando(320, 210, 800, 600);
    CHECK(backend.creados.size() == 2 && backend.creados[1].ancho == 800 &&
              backend.creados[1].alto == 600,
          "si las texturas no alcanzan se recrean con el tamano de la reserva");
    CHECK(objetivo.getWidth() == 320 && objetivo.getHeight() == 210 &&
              objetivo.getAllocatedWidth() == 800 && objetivo.getAllocatedHeight() == 600,
          "el tamano en uso es el pedido y el de las texturas el reservado");
    CHECK(objetivo.getUvMaxU() == 320.0f / 800.0f && objetivo.getUvMaxV() == 210.0f / 600.0f,
          "las UV terminan donde termina el tamano en uso");
    for (int w = 340; w <= 800; w += 46) objetivo.resizeReservando(w, w * 3 / 4, 800, 600);
    objetivo.resizeReservando(800, 600, 800, 600);
    CHECK(backend.creados.size() == 2 && backend.destruidos == 1,
          "mientras las texturas alcancen no se recrean");
    CHECK(objetivo.getWidth() == 800 && objetivo.getUvMaxU() == 1.0f && objetivo.getUvMaxV() == 1.0f,
          "con el tamano en uso igual al reservado las UV llegan a 1");
    objetivo.resizeReservando(0, 100, 800, 600);
    objetivo.resizeReservando(100, -2, 800, 600);
    CHECK(backend.creados.size() == 2 && objetivo.getWidth() == 800,
          "resizeReservando ignora tamanos no positivos");
    objetivo.resizeReservando(900, 600, 800, 600);
    CHECK(backend.creados.size() == 3 && objetivo.getAllocatedWidth() == 900 &&
              objetivo.getAllocatedHeight() == 600,
          "si el tamano pedido supera la reserva las texturas toman el pedido");
    objetivo.resize(900, 600);
    CHECK(backend.creados.size() == 3, "resize al tamano exacto de las texturas no recrea");
    objetivo.resizeReservando(500, 400, 900, 600);
    objetivo.resize(500, 400);
    CHECK(backend.creados.size() == 4 && objetivo.getAllocatedWidth() == 500 &&
              objetivo.getAllocatedHeight() == 400 && objetivo.getUvMaxU() == 1.0f,
          "resize vuelve a texturas del tamano exacto despues de una reserva");
}

// Transicion de viewport con reserva: un solo objetivo creado para todos los
// cuadros, la pasada dibuja en (0, 0, ancho, alto) de ese objetivo y al
// volver al panel queda con el tamano exacto.
void transicionConReservaCreaUnSoloObjetivo() {
    BackendObjetivos backend;
    SceneRenderer renderer(backend);
    EscenaMinima escena;
    RenderTarget destino(backend);

    SceneRenderer::FrameContext panel = escena.contexto(&destino, 300, 200);
    renderer.render(panel, escena.camaraObj.get(), escena.camara);
    const std::size_t antes = backend.creados.size();

    // El primer cuadro de la transicion ya es mas grande que el panel.
    const int tamanos[][2] = {{340, 230}, {420, 290}, {560, 390}, {700, 510}, {800, 600}};
    bool siempreTamanoPedido = true;
    bool siempreDibujaEnElSubrectangulo = true;
    Handle objetivo = kInvalidHandle;
    bool mismoObjetivo = true;
    for (const auto& t : tamanos) {
        backend.viewports.clear();
        SceneRenderer::FrameContext ctx = escena.contexto(&destino, t[0], t[1]);
        ctx.destinoReservaAncho = 800;
        ctx.destinoReservaAlto = 600;
        renderer.render(ctx, escena.camaraObj.get(), escena.camara);
        if (destino.getWidth() != t[0] || destino.getHeight() != t[1])
            siempreTamanoPedido = false;
        if (!dibujoEnObjetivo(backend, destino.getTargetHandle(), t[0], t[1]))
            siempreDibujaEnElSubrectangulo = false;
        if (objetivo == kInvalidHandle) objetivo = destino.getTargetHandle();
        else if (objetivo != destino.getTargetHandle()) mismoObjetivo = false;
    }
    const std::size_t creadosEnTransicion = backend.creados.size() - antes;

    // Los mismos cuadros sin reserva, sobre otro objetivo que empieza igual.
    RenderTarget sinReserva(backend);
    SceneRenderer::FrameContext panelSinReserva = escena.contexto(&sinReserva, 300, 200);
    renderer.render(panelSinReserva, escena.camaraObj.get(), escena.camara);
    const std::size_t antesSinReserva = backend.creados.size();
    for (const auto& t : tamanos) {
        SceneRenderer::FrameContext ctx = escena.contexto(&sinReserva, t[0], t[1]);
        renderer.render(ctx, escena.camaraObj.get(), escena.camara);
    }
    const std::size_t creadosSinReserva = backend.creados.size() - antesSinReserva;
    std::cout << "  objetivos creados en una transicion de 5 cuadros: " << creadosSinReserva
              << " -> " << creadosEnTransicion << std::endl;
    CHECK(creadosSinReserva == 5, "sin reserva cada cuadro de la transicion recrea el objetivo");
    CHECK(creadosEnTransicion == 1 && mismoObjetivo,
          "la transicion crea un solo objetivo para todos sus cuadros");
    CHECK(siempreTamanoPedido, "el tamano en uso sigue al pedido en cada cuadro");
    CHECK(siempreDibujaEnElSubrectangulo,
          "la pasada dibuja en (0, 0, ancho, alto) del objetivo reservado");

    // Vuelta: la transicion hacia el panel reutiliza el objetivo reservado.
    const std::size_t antesVuelta = backend.creados.size();
    for (int i = 4; i >= 0; --i) {
        SceneRenderer::FrameContext ctx = escena.contexto(&destino, tamanos[i][0], tamanos[i][1]);
        ctx.destinoReservaAncho = 800;
        ctx.destinoReservaAlto = 600;
        renderer.render(ctx, escena.camaraObj.get(), escena.camara);
    }
    CHECK(backend.creados.size() == antesVuelta, "la vuelta al panel no crea objetivos");
    renderer.render(panel, escena.camaraObj.get(), escena.camara);
    CHECK(backend.creados.size() == antesVuelta + 1 && destino.getAllocatedWidth() == 300 &&
              destino.getAllocatedHeight() == 200 && destino.getUvMaxU() == 1.0f &&
              destino.getUvMaxV() == 1.0f,
          "al terminar la transicion el panel vuelve a un objetivo del tamano exacto");
}

}  // namespace

void pruebasObjetivoRenderTransicion(int& total, int& fallos) {
    totalPtr = &total;
    fallosPtr = &fallos;
    resizeConTamanoExacto();
    pasadaPrincipalSigueElTamanoPedido();
    resizeReservandoReutilizaLasTexturas();
    transicionConReservaCreaUnSoloObjetivo();
}
