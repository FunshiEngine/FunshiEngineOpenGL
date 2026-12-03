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
#include "TerrenoRenderer.h"

#include <algorithm>
#include <exception>
#include <iostream>

#include <funshi_assets/TerrenoAsset.h>
#include <glm/gtc/type_ptr.hpp>

#include "../../Assets/Imagenes/TextureManager.h"
#include "../../Diagnosticos/RegistroDiagnosticos.h"
#include "../../Objetos/Componentes/Terreno/Terreno.h"
#include "../Mallas/MeshRenderer.h"
#include "../Shaders/GestorShaders.h"
#include "../Shaders/ShaderProgram.h"
#include "../Texturas/TextureGL.h"

namespace Rendering {

namespace {

constexpr int kUnidadAlturas = 0;
constexpr int kUnidadSplat = 1;
constexpr int kUnidadHuecos = 2;
constexpr int kUnidadCapa0 = 12;  // 12..15 (4..11 son de las sombras)
// Frames sin dibujarse tras los que se suelta la GPU de un terreno.
constexpr std::uint64_t kFramesSinUso = 120;

using Backend::Handle;
using Backend::Image2D;
using Backend::kInvalidHandle;
using Backend::TextureFilter;
using Backend::TextureFormat;

Image2D imagen(int ancho, int alto, const void* pixels, TextureFormat formato,
               TextureFilter filtro) {
    Image2D img;
    img.width = ancho;
    img.height = alto;
    img.pixels = static_cast<const unsigned char*>(pixels);
    img.format = formato;
    img.filter = filtro;
    img.clampToEdge = true;
    return img;
}

// Copia el rectangulo [x0, x0 + ancho) x [z0, z0 + alto) de una imagen de
// "lado" pixels por fila.
template <typename T>
std::vector<T> recorte(const std::vector<T>& origen, int lado, int componentes, int x0,
                       int z0, int ancho, int alto) {
    std::vector<T> salida(static_cast<std::size_t>(ancho * alto * componentes));
    for (int z = 0; z < alto; ++z) {
        const auto* fila = origen.data() +
                           (static_cast<std::size_t>(z0 + z) * static_cast<std::size_t>(lado) +
                            static_cast<std::size_t>(x0)) * static_cast<std::size_t>(componentes);
        std::copy(fila, fila + ancho * componentes,
                  salida.data() + static_cast<std::size_t>(z * ancho * componentes));
    }
    return salida;
}

}  // namespace

struct TerrenoRenderer::GpuTerreno {
    Backend::IRenderBackend* backend = nullptr;
    Handle alturas = kInvalidHandle;
    Handle splat = kInvalidHandle;
    Handle huecos = kInvalidHandle;
    bool hayHuecos = false;
    int resolucion = 0;
    int resolucionSplat = 0;
    std::uint64_t revisionAlturas = 0;
    std::uint64_t revisionPintura = 0;
    std::uint64_t revisionHuecos = 0;
    std::uint64_t ultimoFrame = 0;
    Cdlod::QuadtreeTerreno quadtree;

    ~GpuTerreno() {
        if (!backend) return;
        for (Handle h : {alturas, splat, huecos})
            if (h != kInvalidHandle) backend->destroyTexture2D(h);
    }

    void subir(Handle& textura, const Image2D& img) {
        if (textura == kInvalidHandle) textura = backend->createTexture2D(img);
        else backend->updateTexture2D(textura, img);
    }
};

TerrenoRenderer::TerrenoRenderer() = default;

TerrenoRenderer::~TerrenoRenderer() { clearCache(); }

void TerrenoRenderer::clearCache() {
    terrenos_.clear();
    texturasCapa_.clear();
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
        const int resS = datos.resolucionSplat;
        if (gpu.splat != kInvalidHandle && gpu.resolucionSplat == resS &&
            terreno.regionDesde(MapaTerreno::Pintura, gpu.revisionPintura, region)) {
            subirRegion(gpu, terreno, MapaTerreno::Pintura, region);
        } else if (resS > 0 &&
                   datos.splatmap.size() == static_cast<std::size_t>(resS * resS * 4)) {
            gpu.subir(gpu.splat, imagen(resS, resS, datos.splatmap.data(), TextureFormat::RGBA8,
                                        TextureFilter::Linear));
            gpu.resolucionSplat = resS;
        }
        gpu.revisionPintura = terreno.revisionPintura();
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
        auto bloque = recorte(datos.splatmap, resS, 4, sxa, sza, sxb - sxa + 1, szb - sza + 1);
        backend_->updateTexture2DRegion(
            gpu.splat, sxa, sza,
            imagen(sxb - sxa + 1, szb - sza + 1, bloque.data(), TextureFormat::RGBA8,
                   TextureFilter::Linear));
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

const TextureGL* TerrenoRenderer::texturaCapa(const std::string& ruta) {
    if (ruta.empty() || !textureManager_ || texturasFallidas_.count(ruta) != 0) return nullptr;
    auto it = texturasCapa_.find(ruta);
    if (it != texturasCapa_.end()) return it->second.gpu.get();
    try {
        TexturaCapa capa;
        capa.imagen = textureManager_->getTexture(ruta);
        capa.gpu = std::make_unique<TextureGL>(*backend_);
        // Repetida y con mipmaps: se ve de lejos sin parpadear.
        capa.gpu->upload(*capa.imagen, TextureFilter::Linear, false, true);
        return texturasCapa_.emplace(ruta, std::move(capa)).first->second.gpu.get();
    } catch (const std::exception& e) {
        texturasFallidas_.insert(ruta);
        registrarExcepcionDiagnostica("Rendering/TerrenoRenderer", e,
                                      NivelDiagnostico::Advertencia);
        std::cerr << "[TerrenoRenderer] Textura de capa '" << ruta << "': " << e.what() << '\n';
        return nullptr;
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
    backend_->bindTexture2D(gpu->alturas, kUnidadAlturas);
    backend_->bindTexture2D(gpu->splat, kUnidadSplat);
    backend_->bindTexture2D(gpu->huecos, kUnidadHuecos);

    static const char* const kSamplersCapa[Terreno::kCapas] = {"uCapa0", "uCapa1", "uCapa2",
                                                               "uCapa3"};
    for (int i = 0; i < Terreno::kCapas; ++i) {
        const CapaTerreno& capa = terreno.capa(i);
        const TextureGL* tex = texturaCapa(capa.rutaTextura);
        const std::string indice = "[" + std::to_string(i) + "]";
        s.setInt(kSamplersCapa[i], kUnidadCapa0 + i);
        if (tex) tex->bindUnit(kUnidadCapa0 + i);
        else backend_->bindTexture2D(kInvalidHandle, kUnidadCapa0 + i);
        s.setInt(("uCapaTextura" + indice).c_str(), tex ? 1 : 0);
        s.setVec3(("uCapaColor" + indice).c_str(),
                  glm::vec3(capa.color[0], capa.color[1], capa.color[2]));
        s.setFloat(("uCapaTamano" + indice).c_str(), capa.tamanoTextura);
    }

    const bool conPincel = pincelTerreno_ == &terreno && pincelRadio_ > 0.0f;
    s.setFloat("uPincelRadio", conPincel ? pincelRadio_ : 0.0f);
    s.setVec3("uPincelCentro", pincelCentro_);
    s.setVec3("uPincelColor", pincelColor_);

    for (const Cdlod::NodoSeleccionado& nodo : seleccion_) {
        float inicioMorph = 0.0f, finMorph = 0.0f;
        gpu->quadtree.morph(nodo.nivel, parametros.rangoBase, inicioMorph, finMorph);
        s.setVec3("uNodo", glm::vec3(static_cast<float>(nodo.x0), static_cast<float>(nodo.z0),
                                     static_cast<float>(nodo.tamano)));
        const float morph[4] = {inicioMorph, finMorph, 0.0f, 0.0f};
        s.setVec4("uMorph", morph);
        unsigned int primero = 0, cantidad = 0;
        Cdlod::rangoCuadrante(nodo.cuadrante, primero, cantidad);
        backend_->drawMesh(grilla_, primero, cantidad);
    }
    ShaderProgram::unbind(*backend_);
    return true;
}

}  // namespace Rendering
