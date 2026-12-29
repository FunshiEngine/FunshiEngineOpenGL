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
// Pruebas headless del sistema opcional de impostores 3D (sin Blender):
//   - Matematica pura CPU (Impostor.h/.cpp): atlas, encuadre ortografico,
//     camaras azimutales, seleccion de vista con rotacion de objeto, matriz
//     billboard cilindrica, fallback cenital y reglas de decision.
//   - Horneado y dibujado GPU (ImpostorRenderer.h/.cpp) sobre un backend
//     falso: dos RenderTarget (albedo transparente + mapa de normales),
//     limpieza RGBA con alfa 0, restauracion de FBO/viewport/wireframe,
//     instanciado de multiples copias, cache e invalidacion por firma de
//     material/resolucion/vistas, y respaldo ante fallo de FBO.

#include <array>
#include <cmath>
#include <iostream>
#include <set>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "../FunshiEngineGL/src/Assets/Mallas/Mesh.h"
#include "../FunshiEngineGL/src/Assets/Mallas/Primitivas3D.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Render/Material.h"
#include "../FunshiEngineGL/src/Objetos/GameObject.h"
#include "../FunshiEngineGL/src/Rendering/Backend/IRenderBackend.h"
#include "../FunshiEngineGL/src/Rendering/Escena/RenderTarget.h"
#include "../FunshiEngineGL/src/Rendering/Mallas/Impostor.h"
#include "../FunshiEngineGL/src/Rendering/Mallas/ImpostorRenderer.h"
#include "../FunshiEngineGL/src/Rendering/Mallas/MeshRenderer.h"
#include "../FunshiEngineGL/src/Rendering/Shaders/GestorShaders.h"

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

class BackendImpostorFalso : public IRenderBackend {
public:
    bool permitirFbo = true;
    bool soportaInst = true;
    int renderTargetsCreados = 0;
    int renderTargetsDestruidos = 0;
    std::vector<std::pair<int, int>> tamanosTarget;
    std::vector<std::array<float, 4>> limpiezasRgba;
    std::vector<std::array<int, 4>> viewports;
    Handle ultimoFboLigado = kInvalidHandle;
    bool volvioADefault = false;
    bool wireframeActual = false;
    int mallasDibujadas = 0;
    int llamadasInstanciadas = 0;
    unsigned int ultimaCantidadInstancias = 0;
    unsigned int ultimoIndexCountInst = 0;
    std::unordered_map<int, Handle> texturasLigadas;

    bool init() override { return true; }
    bool available() const override { return true; }

    Handle createMesh(const MeshData&) override { return ++siguienteMesh_; }
    void destroyMesh(Handle) override {}
    void drawMesh(Handle, unsigned int, unsigned int) override { ++mallasDibujadas; }
    bool soportaInstanciado() const override { return soportaInst; }
    void drawMeshInstanced(Handle, const float*, unsigned int cantidad,
                           unsigned int, unsigned int indexCount) override {
        ++llamadasInstanciadas;
        ultimaCantidadInstancias = cantidad;
        ultimoIndexCountInst = indexCount;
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
    void bindTexture2D(Handle texture, int unit) override {
        texturasLigadas[unit] = texture;
    }
    void updateTexture2D(Handle, const Image2D&) override {}
    void updateTexture2DRegion(Handle, int, int, const Image2D&) override {}

    Handle createTextureCube(const ImageCube&) override { return 1; }
    void destroyTextureCube(Handle) override {}
    void bindTextureCube(Handle, int) override {}

    Handle createProgram(const char*, const char*) override { return ++siguienteProg_; }
    void destroyProgram(Handle) override {}
    void useProgram(Handle) override {}
    int uniformLocation(Handle, const char*) override { return 1; }
    void setUniformMat4(int, const glm::mat4&) override {}
    void setUniformMat3(int, const glm::mat3&) override {}
    void setUniformVec3(int, const glm::vec3&) override {}
    void setUniformVec4(int, const float*) override {}
    void setUniformFloat(int, float) override {}
    void setUniformInt(int, int) override {}

    Handle createRenderTarget(int width, int height) override {
        if (!permitirFbo) return kInvalidHandle;
        ++renderTargetsCreados;
        tamanosTarget.emplace_back(width, height);
        return 100 + static_cast<Handle>(renderTargetsCreados);
    }
    void destroyRenderTarget(Handle) override { ++renderTargetsDestruidos; }
    void bindRenderTarget(Handle target) override {
        ultimoFboLigado = target;
        volvioADefault = false;
    }
    void bindDefaultFramebuffer() override {
        ultimoFboLigado = kInvalidHandle;
        volvioADefault = true;
    }
    Handle renderTargetColorTexture(Handle target) const override {
        return target == kInvalidHandle ? kInvalidHandle : target + 1000;
    }

    Handle createDepthTarget(int) override { return 1; }
    Handle createDepthTargetCubo(int) override { return 1; }
    void bindDepthTargetCuboFace(Handle, int) override {}
    void destroyDepthTarget(Handle) override {}
    void bindDepthTarget(Handle) override {}
    Handle depthTargetTexture(Handle target) const override { return target + 2000; }
    void* imguiTextureId(Handle) const override { return nullptr; }

    void setViewport(int x, int y, int width, int height) override {
        viewports.push_back({x, y, width, height});
    }
    void clearScreen(const float color[3]) override {
        if (color) {
            limpiezasRgba.push_back({color[0], color[1], color[2], 1.0f});
        }
    }
    void clearScreenRgba(const float color[4]) override {
        if (color) {
            limpiezasRgba.push_back({color[0], color[1], color[2], color[3]});
        }
    }
    void applyBaseState() override {}
    void setClearColor(const float[3]) override {}
    const char* diagnosticoGPU() const override { return "impostor-falso"; }
    void setBlendEnabled(bool) override {}
    void setBlendMode(BlendMode) override {}
    void setDepthTestEnabled(bool) override {}
    void setDepthMask(bool) override {}
    void setDepthFunc(DepthFunc) override {}
    bool supportsWireframe() const override { return true; }
    void setWireframeEnabled(bool enabled) override { wireframeActual = enabled; }
    void drawFullscreenTriangle() override {}

private:
    Handle siguienteMesh_ = 0;
    Handle siguienteProg_ = 0;
};

void probarAtlasYRectangulos() {
    using namespace Rendering;
    const AtlasImpostor a1 = calcularAtlasImpostor(256, 1);
    CHECK(a1.vistas == 1 && a1.columnas == 1 && a1.filas == 1 &&
              a1.ancho == 256 && a1.alto == 256,
          "atlas de 1 vista es 1x1");

    const AtlasImpostor a4 = calcularAtlasImpostor(128, 4);
    CHECK(a4.vistas == 4 && a4.columnas == 2 && a4.filas == 2 &&
              a4.ancho == 256 && a4.alto == 256,
          "atlas de 4 vistas es 2x2");

    const AtlasImpostor a8 = calcularAtlasImpostor(300, 10);
    CHECK(a8.tamanoCelda == 256 && a8.vistas == 8 && a8.columnas == 4 && a8.filas == 2 &&
              a8.ancho == 1024 && a8.alto == 512 &&
              std::fabs(a8.margenUv - (0.5f / 256.0f)) < 1e-6f,
          "atlas normaliza resolucion a potencia de dos y vistas validas");

    const AtlasImpostor a16 = calcularAtlasImpostor(999, 99);
    CHECK(a16.tamanoCelda == 512 && a16.vistas == 16 && a16.columnas == 4 && a16.filas == 4,
          "atlas acota resolucion maxima a 512 y vistas maximas a 16");

    std::set<std::pair<int, int>> origenes;
    for (int i = 0; i < a8.vistas; ++i) {
        int x = 0, y = 0, w = 0, h = 0;
        rectanguloCeldaImpostor(a8, i, x, y, w, h);
        CHECK(w == 256 && h == 256 && x >= 0 && y >= 0 &&
                  x + w <= a8.ancho && y + h <= a8.alto,
              "cada celda del atlas cae dentro de los limites");
        origenes.emplace(x, y);
    }
    CHECK(origenes.size() == 8u, "las 8 celdas del atlas son disjuntas");
}

void probarEncuadreYCamarasHorneado() {
    using namespace Rendering;
    const Mesh vacia;
    CHECK(!calcularEncuadreImpostor(vacia).valido, "malla vacia da encuadre invalido");
    CHECK(!calcularEncuadreImpostor(glm::vec3(2.f), glm::vec3(1.f)).valido,
          "AABB invertido da encuadre invalido");

    const glm::vec3 mn(-1.0f, 0.0f, -1.0f);
    const glm::vec3 mx(1.0f, 10.0f, 1.0f);
    const EncuadreImpostor enc = calcularEncuadreImpostor(mn, mx);
    const float radioH = std::sqrt(2.0f);
    CHECK(enc.valido, "encuadre de arbol alto es valido");
    CHECK(std::fabs(enc.centroLocal.y - 5.0f) < 1e-5f, "centro vertical correcto");
    CHECK(std::fabs(enc.semiAncho - radioH * kMargenEncuadreImpostor) < 1e-4f &&
              std::fabs(enc.semiAlto - 5.0f * kMargenEncuadreImpostor) < 1e-4f,
          "semi-dimensiones ajustadas con margen de 4%");

    // Verificar que las 8 esquinas de la caja caen estrictamente dentro de [-1, 1]^3
    // para todas las vistas azimutales.
    for (int v = 0; v < 8; ++v) {
        const CamaraHorneadoImpostor cam = calcularCamaraHorneado(enc, v, 8);
        const glm::mat4 vp = cam.proyeccion * cam.vista;
        bool todasDentro = true;
        for (int mask = 0; mask < 8; ++mask) {
            const glm::vec4 p((mask & 1) ? mx.x : mn.x,
                              (mask & 2) ? mx.y : mn.y,
                              (mask & 4) ? mx.z : mn.z, 1.0f);
            const glm::vec4 ndc = vp * p;
            if (std::fabs(ndc.x) >= 1.0f || std::fabs(ndc.y) >= 1.0f ||
                std::fabs(ndc.z) >= 1.0f) {
                todasDentro = false;
            }
        }
        CHECK(todasDentro, "todas las esquinas del AABB quedan dentro del frustum ortografico");
    }

    const CamaraHorneadoImpostor c0 = calcularCamaraHorneado(enc, 0, 8);
    const CamaraHorneadoImpostor c2 = calcularCamaraHorneado(enc, 2, 8);
    const CamaraHorneadoImpostor c4 = calcularCamaraHorneado(enc, 4, 8);
    const CamaraHorneadoImpostor c6 = calcularCamaraHorneado(enc, 6, 8);
    CHECK(std::fabs(c0.direccionCamara.z - 1.0f) < 1e-5f, "vista 0 mira desde +Z");
    CHECK(std::fabs(c2.direccionCamara.x - 1.0f) < 1e-5f, "vista 2 (de 8) mira desde +X");
    CHECK(std::fabs(c4.direccionCamara.z + 1.0f) < 1e-5f, "vista 4 (de 8) mira desde -Z");
    CHECK(std::fabs(c6.direccionCamara.x + 1.0f) < 1e-5f, "vista 6 (de 8) mira desde -X");
}

void probarVistaYBillboard() {
    using namespace Rendering;
    const glm::vec3 ex(1, 0, 0), ez(0, 0, 1);
    CHECK(elegirVistaImpostor(glm::vec3(0, 0, 1), ex, ez, 8) == 0, "frente -> vista 0");
    CHECK(elegirVistaImpostor(glm::vec3(1, 0, 0), ex, ez, 8) == 2, "derecha -> vista 2");
    CHECK(elegirVistaImpostor(glm::vec3(0, 0, -1), ex, ez, 8) == 4, "atras -> vista 4");
    CHECK(elegirVistaImpostor(glm::vec3(-1, 0, 0), ex, ez, 8) == 6, "izquierda -> vista 6");
    CHECK(elegirVistaImpostor(glm::vec3(-1, 0, 0), ex, ez, 1) == 0, "1 vista siempre da 0");

    // Objeto rotado 90 grados alrededor de Y: su eje -X ahora mira a +Z mundo.
    const glm::mat4 rot90 = glm::rotate(glm::mat4(1.0f), glm::radians(90.0f),
                                        glm::vec3(0.0f, 1.0f, 0.0f));
    const EncuadreImpostor enc = calcularEncuadreImpostor(
        glm::vec3(-1.0f, 0.0f, -1.0f), glm::vec3(1.0f, 4.0f, 1.0f));
    const MatrizBillboardImpostor bb = calcularBillboardImpostor(
        enc, glm::value_ptr(rot90), glm::vec3(0.0f, 2.0f, 20.0f), 8);
    CHECK(bb.indiceVista == 6, "objeto rotado 90 deg en Y selecciona su costado correcto");
    CHECK(std::fabs(bb.datos[3] - 6.0f) < 1e-5f,
          "indice de vista empaquetado en col0.w para instanciado");

    const glm::vec3 right = glm::normalize(glm::vec3(bb.datos[0], bb.datos[1], bb.datos[2]));
    const glm::vec3 up = glm::normalize(glm::vec3(bb.datos[4], bb.datos[5], bb.datos[6]));
    const glm::vec3 fwd(bb.datos[8], bb.datos[9], bb.datos[10]);
    CHECK(std::fabs(glm::dot(right, up)) < 1e-5f &&
              std::fabs(glm::dot(right, fwd)) < 1e-5f &&
              std::fabs(glm::dot(up, fwd)) < 1e-5f &&
              std::fabs(glm::dot(glm::cross(right, up), fwd) - 1.0f) < 1e-4f,
          "base del cartel impostor es ortonormal derecha");

    // Caso degenerado: camara exactamente encima del objeto (no debe dar NaN).
    const glm::mat4 id(1.0f);
    const MatrizBillboardImpostor cenit = calcularBillboardImpostor(
        enc, glm::value_ptr(id), glm::vec3(0.0f, 100.0f, 0.0f), 8);
    bool todoFinito = true;
    for (float v : cenit.datos) {
        if (!std::isfinite(v)) todoFinito = false;
    }
    CHECK(todoFinito && glm::length(glm::vec3(cenit.datos[8], cenit.datos[9], cenit.datos[10])) > 0.99f,
          "camara cenital produce base finita sin NaN");
}

void probarReglasDecisionYQuad() {
    using namespace Rendering;
    ContextoDecisionImpostor c;
    c.habilitadoGlobal = false;
    c.fraccionUmbral = 0.08f;
    c.modoObjeto = ModoImpostorRegla::Automatico;
    c.triangulos = 500;
    c.fraccionPantalla = 0.04f;
    CHECK(!debeUsarImpostor(c), "desactivado globalmente en modo Automatico: no usa impostor");

    c.modoObjeto = ModoImpostorRegla::Siempre;
    c.fraccionPantalla = 0.9f;
    c.seleccionado = true;
    CHECK(debeUsarImpostor(c), "modo Siempre activa impostor incluso con global apagado y cerca");

    c.habilitadoGlobal = true;
    c.modoObjeto = ModoImpostorRegla::Nunca;
    c.fraccionPantalla = 0.01f;
    CHECK(!debeUsarImpostor(c), "modo Nunca impide el impostor");

    c.modoObjeto = ModoImpostorRegla::Automatico;
    c.seleccionado = false;
    c.fraccionPantalla = 0.05f;
    CHECK(debeUsarImpostor(c), "Automatico bajo umbral y >= 64 tris activa impostor");
    c.fraccionPantalla = 0.20f;
    CHECK(!debeUsarImpostor(c), "Automatico por encima del umbral dibuja malla 3D");
    c.fraccionPantalla = 0.05f;
    c.triangulos = 12;
    CHECK(!debeUsarImpostor(c), "Automatico ignora primitivas chicas (< 64 tris)");
    c.triangulos = 500;
    c.seleccionado = true;
    CHECK(!debeUsarImpostor(c), "Automatico conserva 3D en objeto seleccionado");

    c.modoObjeto = ModoImpostorRegla::Siempre;
    c.tieneSkinning = true;
    CHECK(!debeUsarImpostor(c), "malla con skinning nunca pasa a impostor");
    c.tieneSkinning = false;
    c.esTransparente = true;
    CHECK(!debeUsarImpostor(c), "malla transparente nunca pasa a impostor");
    c.esTransparente = false;
    c.fueraDeMundo = true;
    CHECK(!debeUsarImpostor(c), "capa viewmodel/overlay nunca pasa a impostor");

    const Mesh quad = construirQuadImpostor();
    CHECK(quad.vertices.size() == 4 && quad.normals.size() == 4 &&
              quad.uvs.size() == 4 && quad.indices.size() == 6,
          "quad impostor tiene 4 vertices y 2 triangulos");
}

void probarHorneadoYRenderGpu() {
    using namespace Rendering;
    BackendImpostorFalso backend;
    GestorShaders gestor(backend);
    MeshRenderer meshRenderer;
    meshRenderer.setBackend(backend);
    meshRenderer.setGestorShaders(&gestor);
    ImpostorRenderer impostorRenderer(backend);
    impostorRenderer.setGestorShaders(&gestor);

    const Mesh esfera = Primitivas3D::esferaUV(12, 16, 1.0f);
    GameObject arbol;
    arbol.addComponent(std::make_unique<Material>());

    RenderTarget destinoEscena(backend);
    destinoEscena.resize(1280, 720);
    const Handle handleEscena = destinoEscena.getColorTexture();
    (void)handleEscena;
    backend.renderTargetsCreados = 0;
    backend.tamanosTarget.clear();
    backend.limpiezasRgba.clear();
    backend.viewports.clear();
    backend.wireframeActual = true;

    const glm::mat4 vista = glm::lookAt(glm::vec3(0.f, 2.f, 15.f),
                                        glm::vec3(0.f, 0.f, 0.f),
                                        glm::vec3(0.f, 1.f, 0.f));
    const glm::mat4 proj = glm::perspective(glm::radians(45.0f), 16.f / 9.f, 0.1f, 200.f);

    std::vector<ImpostorRenderer::InstanciaPendiente> lote(3);
    for (int i = 0; i < 3; ++i) {
        lote[static_cast<std::size_t>(i)].objeto = &arbol;
        lote[static_cast<std::size_t>(i)].malla = &esfera;
        lote[static_cast<std::size_t>(i)].firmaMaterial = 42u;
        const glm::mat4 m = glm::translate(glm::mat4(1.0f),
                                           glm::vec3(static_cast<float>(i) * 4.0f, 0.0f, 0.0f));
        std::copy(glm::value_ptr(m), glm::value_ptr(m) + 16,
                  lote[static_cast<std::size_t>(i)].modelo);
        lote[static_cast<std::size_t>(i)].distanciaLejana = 15.0f;
    }

    ImpostorRenderer::ContextoPasada ctx;
    ctx.view = glm::value_ptr(vista);
    ctx.projection = glm::value_ptr(proj);
    ctx.camaraMundo = glm::vec3(0.0f, 2.0f, 15.0f);
    ctx.destinoRestaurar = &destinoEscena;
    ctx.viewportAncho = 1280;
    ctx.viewportAlto = 720;
    ctx.instanciar = true;
    ctx.wireframeActivo = true;
    ctx.resolucion = 128;
    ctx.vistas = 8;

    std::vector<std::size_t> fallidos;
    const auto r1 = impostorRenderer.dibujarLote(lote, ctx, meshRenderer, &fallidos);
    CHECK(fallidos.empty(), "primer cuadro sin fallos");
    CHECK(r1.impostoresHorneados == 1 && r1.impostoresDibujados == 3,
          "hornea 1 impostor y dibuja las 3 copias");
    CHECK(impostorRenderer.cantidadEnCache() == 1, "cache guarda 1 entrada");
    CHECK(backend.renderTargetsCreados == 2 &&
              backend.tamanosTarget[0] == std::make_pair(512, 256) &&
              backend.tamanosTarget[1] == std::make_pair(512, 256),
          "crea 2 RenderTargets (albedo + normal) del tamano del atlas 4x2 de 128px");
    CHECK(backend.limpiezasRgba.size() == 2 &&
              backend.limpiezasRgba[0][3] == 0.0f &&
              std::fabs(backend.limpiezasRgba[1][0] - 0.5f) < 1e-4f &&
              std::fabs(backend.limpiezasRgba[1][1] - 0.5f) < 1e-4f &&
              std::fabs(backend.limpiezasRgba[1][2] - 1.0f) < 1e-4f &&
              backend.limpiezasRgba[1][3] == 0.0f,
          "limpia albedo con fondo transparente y normal map con normal neutra transparente");
    CHECK(backend.mallasDibujadas == 16,
          "hornea la malla 3D en 8 vistas de albedo + 8 vistas de normales");
    CHECK(backend.llamadasInstanciadas == 1 &&
              backend.ultimaCantidadInstancias == 3 &&
              backend.ultimoIndexCountInst == 6,
          "dibuja las 3 copias como un unico draw instanciado de 2 triangulos");
    CHECK(!backend.volvioADefault && backend.ultimoFboLigado != kInvalidHandle,
          "restaura el RenderTarget de la escena tras hornear");
    const std::array<int, 4> vpEsperado = {0, 0, 1280, 720};
    CHECK(!backend.viewports.empty() && backend.viewports.back() == vpEsperado,
          "restaura el viewport de la escena tras hornear");
    CHECK(backend.wireframeActual == true, "restaura el modo wireframe tras hornear");

    // Segundo cuadro con los mismos parametros: 0 rehorneados.
    const int drawsAntes = backend.mallasDibujadas;
    const auto r2 = impostorRenderer.dibujarLote(lote, ctx, meshRenderer, &fallidos);
    CHECK(r2.impostoresHorneados == 0 && r2.impostoresDibujados == 3 &&
              backend.mallasDibujadas == drawsAntes &&
              backend.renderTargetsCreados == 2,
          "segundo cuadro reutiliza el atlas cacheado sin rehornear");

    // Cambio en firma de material: invalida clave y hornea nueva entrada.
    for (auto& inst : lote) inst.firmaMaterial = 99u;
    const auto r3 = impostorRenderer.dibujarLote(lote, ctx, meshRenderer, &fallidos);
    CHECK(r3.impostoresHorneados == 1 && impostorRenderer.cantidadEnCache() == 2,
          "cambio de firma de material hornea nueva entrada");

    // Limpiar escena libera los targets cacheados.
    impostorRenderer.limpiarEscena();
    CHECK(impostorRenderer.cantidadEnCache() == 0 &&
              backend.renderTargetsDestruidos == 4,
          "limpiarEscena libera todos los RenderTargets cacheados");

    // Fallo de creacion de FBO devuelve todos los indices como fallidos (respaldo 3D).
    backend.permitirFbo = false;
    fallidos.clear();
    const auto r4 = impostorRenderer.dibujarLote(lote, ctx, meshRenderer, &fallidos);
    CHECK(r4.impostoresDibujados == 0 && fallidos.size() == 3,
          "si el backend no crea FBO, reporta los indices para fallback 3D");
}

}  // namespace

int main() {
    probarAtlasYRectangulos();
    probarEncuadreYCamarasHorneado();
    probarVistaYBillboard();
    probarReglasDecisionYQuad();
    probarHorneadoYRenderGpu();

    std::cout << (fallos == 0 ? "OK" : "FALLOS") << ": " << (total - fallos)
              << '/' << total << " comprobaciones" << std::endl;
    return fallos == 0 ? 0 : 1;
}
