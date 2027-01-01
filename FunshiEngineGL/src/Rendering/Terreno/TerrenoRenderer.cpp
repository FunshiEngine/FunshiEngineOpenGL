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
#include "TerrenoRendererDetalle.h"

#include <algorithm>
#include <exception>
#include <iostream>

#include <funshi_assets/TerrenoAsset.h>
#include <glm/gtc/type_ptr.hpp>

#include "../../Assets/Imagenes/TextureManager.h"
#include "../../Diagnosticos/RegistroDiagnosticos.h"
#include "../../Objetos/Componentes/Terreno/Terreno.h"
#include "../Escena/DescarteObjetos.h"
#include "../Escena/OrdenDibujo.h"
#include "../Mallas/MeshRenderer.h"
#include "../Shaders/GestorShaders.h"
#include "../Shaders/ShaderProgram.h"

namespace Rendering {

using namespace TerrenoDetalle;

TerrenoRenderer::TerrenoRenderer() = default;

TerrenoRenderer::~TerrenoRenderer() { clearCache(); }

void TerrenoRenderer::clearCache() {
    terrenos_.clear();
    imagenesCapa_.clear();
    texturasFallidas_.clear();
    if (backend_ && grilla_ != kInvalidHandle) backend_->destroyMesh(grilla_);
    grilla_ = kInvalidHandle;
}

bool TerrenoRenderer::inicializar() {
    if (shader_ && grilla_ != kInvalidHandle) return true;
    if (falloShader_ || !backend_ || !gestorShaders_ || !backend_->init()) return false;
    try {
        shader_ = gestorShaders_->obtener("terreno");
    } catch (const std::exception& e) {
        registrarExcepcionDiagnostica("Rendering/TerrenoRenderer", e, NivelDiagnostico::Error);
        std::cerr << "[TerrenoRenderer] Shader del terreno no disponible: " << e.what() << '\n';
        falloShader_ = true;
        shader_.reset();
        return false;
    }
    std::vector<float> posiciones;
    std::vector<unsigned int> indices;
    Cdlod::construirGrilla(posiciones, indices);
    Backend::MeshData malla;
    malla.vertices = posiciones.data();
    malla.vertexCount = posiciones.size() / 3;
    malla.indices = indices.data();
    malla.indexCount = indices.size();
    grilla_ = backend_->createMesh(malla);
    return grilla_ != kInvalidHandle;
}

void TerrenoRenderer::iniciarFrame() {
    ++frame_;
    for (auto it = terrenos_.begin(); it != terrenos_.end();) {
        if (frame_ - it->second->ultimoFrame > kFramesSinUso) it = terrenos_.erase(it);
        else ++it;
    }
}

TerrenoRenderer::GpuTerreno* TerrenoRenderer::sincronizar(const Terreno& terreno) {
    const funshi::assets::DatosTerrenoAsset& datos = *terreno.datos();
    auto& entrada = terrenos_[&terreno];
    if (!entrada) {
        entrada = std::make_unique<GpuTerreno>();
        entrada->backend = backend_;
    }
    GpuTerreno& gpu = *entrada;
    gpu.ultimoFrame = frame_;
    const int res = datos.resolucion;
    RegionTerreno region;

    if (gpu.revisionAlturas != terreno.revisionAlturas() || gpu.resolucion != res) {
        if (gpu.resolucion == res && gpu.alturas != kInvalidHandle && gpu.quadtree.valido() &&
            terreno.regionDesde(MapaTerreno::Alturas, gpu.revisionAlturas, region)) {
            subirRegion(gpu, terreno, MapaTerreno::Alturas, region);
        } else {
            gpu.subir(gpu.alturas, imagen(res, res, datos.heightmap.data(), TextureFormat::R16,
                                          TextureFilter::Linear));
            const float celdas = static_cast<float>(res - 1);
            if (!gpu.quadtree.construir(res, datos.heightmap, datos.tamanoMundo[1],
                                        datos.tamanoMundo[0] / celdas,
                                        datos.tamanoMundo[2] / celdas))
                return nullptr;
            // La resolucion pudo cambiar: los huecos dependen de ella.
            if (gpu.resolucion != res) gpu.revisionHuecos = 0;
            gpu.resolucion = res;
        }
        gpu.revisionAlturas = terreno.revisionAlturas();
    }
    if (gpu.revisionPintura != terreno.revisionPintura()) {
        if (gpu.splat != kInvalidHandle && gpu.resolucionSplat == datos.resolucionSplat &&
            gpu.gruposSplat * 4 == datos.canalesSplat &&
            terreno.regionDesde(MapaTerreno::Pintura, gpu.revisionPintura, region)) {
            subirRegion(gpu, terreno, MapaTerreno::Pintura, region);
        } else {
            subirPintura(gpu, terreno);
        }
        gpu.revisionPintura = terreno.revisionPintura();
    }
    if (gpu.revisionCapas != terreno.revisionCapas()) {
        subirCapas(gpu, terreno);
        gpu.revisionCapas = terreno.revisionCapas();
    }
    if (gpu.revisionHuecos != terreno.revisionHuecos()) {
        const int celdas = res - 1;
        if (gpu.huecos != kInvalidHandle && gpu.revisionHuecos != 0 &&
            terreno.regionDesde(MapaTerreno::Huecos, gpu.revisionHuecos, region)) {
            subirRegion(gpu, terreno, MapaTerreno::Huecos, region);
        } else {
            gpu.hayHuecos = std::any_of(datos.holemap.begin(), datos.holemap.end(),
                                        [](std::uint8_t h) { return h < 128u; });
            if (datos.holemap.size() == static_cast<std::size_t>(celdas * celdas))
                gpu.subir(gpu.huecos, imagen(celdas, celdas, datos.holemap.data(),
                                             TextureFormat::R8, TextureFilter::Nearest));
        }
        gpu.revisionHuecos = terreno.revisionHuecos();
    }
    return gpu.alturas != kInvalidHandle ? &gpu : nullptr;
}

void TerrenoRenderer::subirRegion(GpuTerreno& gpu, const Terreno& terreno, MapaTerreno mapa,
                                  const RegionTerreno& region) {
    if (region.vacia()) return;
    const auto& datos = *terreno.datos();
    const int res = datos.resolucion;
    const int xa = std::clamp(region.x0, 0, res - 1);
    const int za = std::clamp(region.z0, 0, res - 1);
    const int xb = std::clamp(region.x1, 0, res - 1);
    const int zb = std::clamp(region.z1, 0, res - 1);
    if (xb < xa || zb < za) return;

    if (mapa == MapaTerreno::Alturas) {
        auto bloque = recorte(datos.heightmap, res, 1, xa, za, xb - xa + 1, zb - za + 1);
        backend_->updateTexture2DRegion(
            gpu.alturas, xa, za,
            imagen(xb - xa + 1, zb - za + 1, bloque.data(), TextureFormat::R16,
                   TextureFilter::Linear));
        gpu.quadtree.actualizarRegion(xa, za, xb, zb, datos.heightmap);
    } else if (mapa == MapaTerreno::Pintura) {
        // El splatmap tiene su propia resolucion: se pasa el rectangulo, con
        // un texel de margen por el redondeo.
        const int resS = gpu.resolucionSplat;
        const float escala = static_cast<float>(resS - 1) / static_cast<float>(res - 1);
        const int sxa = std::clamp(static_cast<int>(xa * escala) - 1, 0, resS - 1);
        const int sza = std::clamp(static_cast<int>(za * escala) - 1, 0, resS - 1);
        const int sxb = std::clamp(static_cast<int>(xb * escala) + 1, 0, resS - 1);
        const int szb = std::clamp(static_cast<int>(zb * escala) + 1, 0, resS - 1);
        subirPinturaRegion(gpu, terreno, sxa, sza, sxb, szb);
    } else {
        // Las celdas de la region: las que tienen un vertice en ella.
        const int celdas = res - 1;
        const int cxa = std::max(xa - 1, 0), cza = std::max(za - 1, 0);
        const int cxb = std::min(xb, celdas - 1), czb = std::min(zb, celdas - 1);
        if (cxa > cxb || cza > czb) return;
        auto bloque = recorte(datos.holemap, celdas, 1, cxa, cza, cxb - cxa + 1, czb - cza + 1);
        backend_->updateTexture2DRegion(
            gpu.huecos, cxa, cza,
            imagen(cxb - cxa + 1, czb - cza + 1, bloque.data(), TextureFormat::R8,
                   TextureFilter::Nearest));
        // Basta con mirar la region: si antes habia huecos se sigue
        // descartando (un discard de mas no cambia la imagen).
        gpu.hayHuecos = gpu.hayHuecos || std::any_of(bloque.begin(), bloque.end(),
                                                     [](std::uint8_t h) { return h < 128u; });
    }
}

void TerrenoRenderer::setPincel(const Terreno* terreno, const glm::vec3& centroLocal,
                                float radio, const glm::vec3& color) {
    pincelTerreno_ = terreno;
    pincelCentro_ = centroLocal;
    pincelRadio_ = std::max(radio, 0.0f);
    pincelColor_ = color;
}

bool TerrenoRenderer::dibujar(const Terreno& terreno, const float modelo[16],
                              const float view[16], const float projection[16],
                              MeshRenderer& entorno) {
    seleccion_.clear();
    if (!terreno.tieneDatos() || !inicializar()) return false;
    GpuTerreno* gpu = sincronizar(terreno);
    if (!gpu) return false;
    const auto& datos = *terreno.datos();

    const glm::mat4 model = glm::make_mat4(modelo);
    const glm::mat4 viewMat = glm::make_mat4(view);
    const glm::mat4 proj = glm::make_mat4(projection);
    const glm::vec3 camaraMundo = glm::vec3(glm::inverse(viewMat)[3]);
    const glm::vec3 camaraLocal = glm::vec3(glm::inverse(model) * glm::vec4(camaraMundo, 1.0f));

    Cdlod::ParametrosSeleccion parametros;
    parametros.camara = camaraLocal;
    parametros.usarFrustum = true;
    parametros.rangoBase = terreno.getDistanciaDetalle();
    Cdlod::QuadtreeTerreno::extraerPlanos(proj * viewMat * model, parametros.planos);
    gpu->quadtree.seleccionar(parametros, seleccion_);
    if (seleccion_.empty()) return true;

    ShaderProgram& s = *shader_;
    entorno.aplicarEntorno(s);
    s.setMat4("uModel", model);
    s.setMat4("uView", viewMat);
    s.setMat4("uProjection", proj);
    s.setMat3("uNormalMatrix", glm::mat3(glm::transpose(glm::inverse(model))));
    s.setVec3("uCameraPosition", camaraMundo);
    s.setVec3("uCamaraLocal", camaraLocal);
    s.setFloat("uResolucion", static_cast<float>(datos.resolucion));
    s.setVec3("uTamano", glm::vec3(datos.tamanoMundo[0], datos.tamanoMundo[1],
                                   datos.tamanoMundo[2]));
    s.setFloat("uResolucionSplat", static_cast<float>(std::max(gpu->resolucionSplat, 1)));
    s.setInt("uAlturas", kUnidadAlturas);
    s.setInt("uSplat", kUnidadSplat);
    s.setInt("uHuecos", kUnidadHuecos);
    s.setInt("uUsarHuecos", gpu->hayHuecos ? 1 : 0);
    s.setInt("uNumCapas", gpu->splat != kInvalidHandle ? gpu->cantidadCapas : 0);
    s.setInt("uTexturasCapas", kUnidadTexturasCapas);
    s.setInt("uDatosCapas", kUnidadDatosCapas);
    s.setInt("uNormalesCapas", kUnidadNormalesCapas);
    s.setFloat("uContrasteMezcla", terreno.getContrasteMezcla());
    backend_->bindTexture2D(gpu->alturas, kUnidadAlturas);
    backend_->bindTexture2DArray(gpu->splat, kUnidadSplat);
    backend_->bindTexture2D(gpu->huecos, kUnidadHuecos);
    backend_->bindTexture2DArray(gpu->texturasCapas, kUnidadTexturasCapas);
    backend_->bindTexture2D(gpu->datosCapas, kUnidadDatosCapas);
    backend_->bindTexture2DArray(gpu->normalesCapas, kUnidadNormalesCapas);

    const bool conPincel = pincelTerreno_ == &terreno && pincelRadio_ > 0.0f;
    s.setFloat("uPincelRadio", conPincel ? pincelRadio_ : 0.0f);
    s.setVec3("uPincelCentro", pincelCentro_);
    s.setVec3("uPincelColor", pincelColor_);

    // Con mas luces en la escena de las que ilumina un dibujo, cada nodo usa
    // las que mas lo alcanzan: su caja (con la altura entera del terreno) en
    // el mundo.
    MeshRenderer::LucesSubidas lucesNodo;
    const bool lucesPorNodo = entorno.lucesPorDibujo();
    const float celdas = static_cast<float>(std::max(datos.resolucion - 1, 1));
    const float pasoX = datos.tamanoMundo[0] / celdas;
    const float pasoZ = datos.tamanoMundo[2] / celdas;

    // Con instanciado en el backend los nodos consecutivos del mismo rango de
    // indices van en un dibujo. Con luces por nodo cada nodo sube las suyas y
    // se dibuja solo, como sin instanciado.
    const bool instanciar = backend_->soportaInstanciado() && !lucesPorNodo;
    if (instanciar) {
        dibujarNodosInstanciados(s, gpu->quadtree, seleccion_, parametros.rangoBase);
    } else {
        s.setInt("uInstanciado", 0);
        for (const Cdlod::NodoSeleccionado& nodo : seleccion_) {
            if (lucesPorNodo) {
                const glm::vec3 minimoLocal(static_cast<float>(nodo.x0) * pasoX, 0.0f,
                                            static_cast<float>(nodo.z0) * pasoZ);
                const glm::vec3 maximoLocal(
                    static_cast<float>(nodo.x0 + nodo.tamano) * pasoX, datos.tamanoMundo[1],
                    static_cast<float>(nodo.z0 + nodo.tamano) * pasoZ);
                glm::vec3 minimo, maximo;
                Rendering::cajaEnMundo(model, minimoLocal, maximoLocal, minimo, maximo);
                const glm::vec3 centro = (minimo + maximo) * 0.5f;
                const float c[3] = {centro.x, centro.y, centro.z};
                entorno.aplicarLucesPara(s, c, glm::length(maximo - minimo) * 0.5f, lucesNodo);
            }
            float inicioMorph = 0.0f, finMorph = 0.0f;
            gpu->quadtree.morph(nodo.nivel, parametros.rangoBase, inicioMorph, finMorph);
            s.setVec3("uNodo", glm::vec3(static_cast<float>(nodo.x0),
                                         static_cast<float>(nodo.z0),
                                         static_cast<float>(nodo.tamano)));
            const float morph[4] = {inicioMorph, finMorph, 0.0f, 0.0f};
            s.setVec4("uMorph", morph);
            unsigned int primero = 0, cantidad = 0;
            Cdlod::rangoCuadrante(nodo.cuadrante, primero, cantidad);
            backend_->drawMesh(grilla_, primero, cantidad);
        }
    }
    // La unidad del splat la usan otros shaders como sampler2D: se suelta el
    // arreglo para no dejar dos tipos de textura en la misma unidad.
    backend_->bindTexture2DArray(kInvalidHandle, kUnidadSplat);
    backend_->bindTexture2DArray(kInvalidHandle, kUnidadTexturasCapas);
    ShaderProgram::unbind(*backend_);
    return true;
}

bool TerrenoRenderer::dibujarProfundidad(const Terreno& terreno, const float modelo[16],
                                         const glm::mat4& matrizLuz,
                                         const glm::vec3& camaraMundo, bool esCubo,
                                         const glm::vec3& posicionLuz, float alcance) {
    if (!terreno.tieneDatos() || !inicializar()) return false;
    if (!shaderProfundidad_) {
        if (falloProfundidad_) return false;
        try {
            shaderProfundidad_ = gestorShaders_->obtener("terreno_profundidad");
        } catch (const std::exception& e) {
            registrarExcepcionDiagnostica("Rendering/TerrenoRenderer", e,
                                          NivelDiagnostico::Error);
            std::cerr << "[TerrenoRenderer] Sin sombra del terreno: " << e.what() << '\n';
            falloProfundidad_ = true;
            return false;
        }
    }
    GpuTerreno* gpu = sincronizar(terreno);
    if (!gpu) return false;
    const auto& datos = *terreno.datos();

    const glm::mat4 model = glm::make_mat4(modelo);
    const glm::vec3 camaraLocal = glm::vec3(glm::inverse(model) * glm::vec4(camaraMundo, 1.0f));
    Cdlod::ParametrosSeleccion parametros;
    parametros.camara = camaraLocal;
    parametros.usarFrustum = true;
    parametros.rangoBase = terreno.getDistanciaDetalle();
    Cdlod::QuadtreeTerreno::extraerPlanos(matrizLuz * model, parametros.planos);
    seleccionSombra_.clear();
    gpu->quadtree.seleccionar(parametros, seleccionSombra_);
    if (seleccionSombra_.empty()) return true;

    ShaderProgram& s = *shaderProfundidad_;
    s.use();
    s.setMat4("uModel", model);
    s.setMat4("uView", glm::mat4(1.0f));
    s.setMat4("uProjection", matrizLuz);
    s.setVec3("uCamaraLocal", camaraLocal);
    s.setFloat("uResolucion", static_cast<float>(datos.resolucion));
    s.setVec3("uTamano", glm::vec3(datos.tamanoMundo[0], datos.tamanoMundo[1],
                                   datos.tamanoMundo[2]));
    s.setInt("uAlturas", kUnidadAlturas);
    s.setInt("uHuecos", kUnidadHuecos);
    s.setInt("uUsarHuecos", gpu->hayHuecos ? 1 : 0);
    s.setInt("uEsCubo", esCubo ? 1 : 0);
    s.setVec3("uPosLuz", posicionLuz);
    s.setFloat("uAlcance", alcance > 0.0f ? alcance : 1.0f);
    backend_->bindTexture2D(gpu->alturas, kUnidadAlturas);
    backend_->bindTexture2D(gpu->huecos, kUnidadHuecos);
    backend_->setBlendEnabled(false);

    // Con instanciado en el backend los nodos consecutivos del mismo rango de
    // indices van en un dibujo, igual que en la pasada de color.
    if (backend_->soportaInstanciado()) {
        dibujarNodosInstanciados(s, gpu->quadtree, seleccionSombra_, parametros.rangoBase);
    } else {
        s.setInt("uInstanciado", 0);
        for (const Cdlod::NodoSeleccionado& nodo : seleccionSombra_) {
            float inicioMorph = 0.0f, finMorph = 0.0f;
            gpu->quadtree.morph(nodo.nivel, parametros.rangoBase, inicioMorph, finMorph);
            s.setVec3("uNodo", glm::vec3(static_cast<float>(nodo.x0),
                                         static_cast<float>(nodo.z0),
                                         static_cast<float>(nodo.tamano)));
            const float morph[4] = {inicioMorph, finMorph, 0.0f, 0.0f};
            s.setVec4("uMorph", morph);
            unsigned int primero = 0, cantidad = 0;
            Cdlod::rangoCuadrante(nodo.cuadrante, primero, cantidad);
            backend_->drawMesh(grilla_, primero, cantidad);
        }
    }
    ShaderProgram::unbind(*backend_);
    return true;
}

void TerrenoRenderer::dibujarNodosInstanciados(
    ShaderProgram& s, const Cdlod::QuadtreeTerreno& quadtree,
    const std::vector<Cdlod::NodoSeleccionado>& nodos, float rangoBase) {
    clasesNodos_.clear();
    for (const Cdlod::NodoSeleccionado& nodo : nodos) clasesNodos_.push_back(nodo.cuadrante);
    for (const TramoDibujo& tramo : agruparTramosIguales(clasesNodos_)) {
        unsigned int primero = 0, cantidad = 0;
        Cdlod::rangoCuadrante(nodos[tramo.inicio].cuadrante, primero, cantidad);
        if (tramo.cantidad == 1) {
            const Cdlod::NodoSeleccionado& nodo = nodos[tramo.inicio];
            float inicioMorph = 0.0f, finMorph = 0.0f;
            quadtree.morph(nodo.nivel, rangoBase, inicioMorph, finMorph);
            s.setInt("uInstanciado", 0);
            s.setVec3("uNodo", glm::vec3(static_cast<float>(nodo.x0),
                                         static_cast<float>(nodo.z0),
                                         static_cast<float>(nodo.tamano)));
            const float morph[4] = {inicioMorph, finMorph, 0.0f, 0.0f};
            s.setVec4("uMorph", morph);
            backend_->drawMesh(grilla_, primero, cantidad);
            continue;
        }
        // Mismos valores que suben uNodo y uMorph para un nodo suelto.
        instanciasNodos_.assign(tramo.cantidad * 16u, 0.0f);
        for (std::size_t k = 0; k < tramo.cantidad; ++k) {
            const Cdlod::NodoSeleccionado& nodo = nodos[tramo.inicio + k];
            float inicioMorph = 0.0f, finMorph = 0.0f;
            quadtree.morph(nodo.nivel, rangoBase, inicioMorph, finMorph);
            float* copia = instanciasNodos_.data() + k * 16u;
            copia[0] = static_cast<float>(nodo.x0);
            copia[1] = static_cast<float>(nodo.z0);
            copia[2] = static_cast<float>(nodo.tamano);
            copia[4] = inicioMorph;
            copia[5] = finMorph;
        }
        s.setInt("uInstanciado", 1);
        backend_->drawMeshInstanced(grilla_, instanciasNodos_.data(),
                                    static_cast<unsigned int>(tramo.cantidad), primero, cantidad);
    }
    s.setInt("uInstanciado", 0);
}

}  // namespace Rendering
