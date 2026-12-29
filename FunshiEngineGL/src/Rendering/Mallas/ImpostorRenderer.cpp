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
#include "ImpostorRenderer.h"

#include <algorithm>
#include <iostream>
#include <limits>

#include <glm/gtc/type_ptr.hpp>

#include "../../Assets/Mallas/Mesh.h"
#include "../../Diagnosticos/RegistroDiagnosticos.h"
#include "../Backend/IRenderBackend.h"
#include "../Escena/RenderTarget.h"
#include "../Estadisticas/EstadisticasCuadro.h"
#include "../Shaders/GestorShaders.h"
#include "../Shaders/ShaderProgram.h"
#include "MeshGPU.h"

namespace Rendering {

namespace {

// Pausa temporalmente el contador de pasada de escena durante el horneado
// offscreen del impostor para que sus llamadas cuenten como "otros" (igual que
// PreviewMaterial) y no inflen los draw calls de la escena en el primer cuadro.
struct PausaPasadaEscena {
    bool reabrir = false;
    PausaPasadaEscena() {
        if (Estadisticas::global().enPasadaEscena()) {
            Estadisticas::global().cerrarPasadaEscena();
            reabrir = true;
        }
    }
    ~PausaPasadaEscena() {
        if (reabrir) Estadisticas::global().abrirPasadaEscena();
    }
};

constexpr int kUnidadImpostorAlbedo = 0;
constexpr int kUnidadImpostorNormal = 1;

}  // namespace

ImpostorRenderer::ImpostorRenderer(Backend::IRenderBackend& backend)
    : backend_(backend) {}

ImpostorRenderer::~ImpostorRenderer() = default;

void ImpostorRenderer::setGestorShaders(GestorShaders* gestorShaders) noexcept {
    if (gestorShaders_ != gestorShaders) {
        gestorShaders_ = gestorShaders;
        shaderHornearAlbedo_.reset();
        shaderHornearNormal_.reset();
        shaderImpostor_.reset();
        shadersFallados_ = false;
    }
}

bool ImpostorRenderer::disponible() const noexcept {
    return backend_.available() && gestorShaders_ != nullptr && !shadersFallados_;
}

void ImpostorRenderer::limpiarEscena() {
    cache_.clear();
}

void ImpostorRenderer::destruir() {
    cache_.clear();
    quadGpu_.reset();
    shaderHornearAlbedo_.reset();
    shaderHornearNormal_.reset();
    shaderImpostor_.reset();
    shadersFallados_ = false;
}

bool ImpostorRenderer::asegurarRecursos() {
    if (shadersFallados_) return false;
    if (!backend_.available() || !gestorShaders_) return false;

    if (!shaderImpostor_ || !shaderHornearAlbedo_ || !shaderHornearNormal_) {
        try {
            shaderHornearAlbedo_ = gestorShaders_->obtener("impostor_hornear_albedo");
            shaderHornearNormal_ = gestorShaders_->obtener("impostor_hornear_normal");
            shaderImpostor_ = gestorShaders_->obtener("impostor");
        } catch (const std::exception& e) {
            registrarExcepcionDiagnostica("Rendering/ImpostorRenderer", e,
                                          NivelDiagnostico::Advertencia);
            std::cerr << "[ImpostorRenderer] Shaders de impostor no disponibles: "
                      << e.what() << '\n';
            shaderHornearAlbedo_.reset();
            shaderHornearNormal_.reset();
            shaderImpostor_.reset();
            shadersFallados_ = true;
            return false;
        }
    }

    if (!quadGpu_) {
        const Mesh quad = construirQuadImpostor();
        auto gpu = std::make_unique<MeshGPU>(backend_);
        gpu->upload(&quad.vertices[0].x, quad.vertices.size(),
                    &quad.normals[0].x, quad.normals.size(),
                    &quad.uvs[0].x, quad.uvs.size(),
                    nullptr, 0, nullptr, 0,
                    quad.indices.data(), quad.indices.size());
        if (!gpu->isUploaded()) return false;
        quadGpu_ = std::move(gpu);
    }
    return shaderImpostor_ && shaderHornearAlbedo_ && shaderHornearNormal_ && quadGpu_;
}

void ImpostorRenderer::desalojarMasAntiguo() {
    if (cache_.empty()) return;
    auto masViejo = cache_.begin();
    for (auto it = cache_.begin(); it != cache_.end(); ++it) {
        if (it->second.ultimoUso < masViejo->second.ultimoUso) masViejo = it;
    }
    cache_.erase(masViejo);
}

ImpostorRenderer::EntradaCache* ImpostorRenderer::hornear(
    const ClaveImpostor& clave, const InstanciaPendiente& representante,
    MeshRenderer& meshRenderer, bool wireframeActivo) {
    if (!representante.malla || representante.malla->isEmpty() ||
        !representante.malla->hasNormals()) {
        return nullptr;
    }
    const EncuadreImpostor encuadre = calcularEncuadreImpostor(*representante.malla);
    if (!encuadre.valido) return nullptr;

    const AtlasImpostor atlas = calcularAtlasImpostor(clave.resolucion, clave.vistas);
    auto targetAlbedo = std::make_unique<RenderTarget>(backend_);
    auto targetNormal = std::make_unique<RenderTarget>(backend_);
    targetAlbedo->resize(atlas.ancho, atlas.alto);
    targetNormal->resize(atlas.ancho, atlas.alto);
    if (targetAlbedo->getColorTexture() == Backend::kInvalidHandle ||
        targetNormal->getColorTexture() == Backend::kInvalidHandle) {
        return nullptr;
    }

    PausaPasadaEscena pausa;
    if (wireframeActivo) backend_.setWireframeEnabled(false);
    backend_.setDepthTestEnabled(true);
    backend_.setDepthMask(true);
    backend_.setDepthFunc(Backend::kDepthFuncLess);
    backend_.setBlendEnabled(false);

    // 1. Pase de albedo con fondo transparente (alfa = 0.0).
    targetAlbedo->bind();
    backend_.setViewport(0, 0, atlas.ancho, atlas.alto);
    static constexpr float kLimpiarAlbedo[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    backend_.clearScreenRgba(kLimpiarAlbedo);
    for (int v = 0; v < atlas.vistas; ++v) {
        int rx = 0, ry = 0, rw = 0, rh = 0;
        rectanguloCeldaImpostor(atlas, v, rx, ry, rw, rh);
        backend_.setViewport(rx, ry, rw, rh);
        const CamaraHorneadoImpostor cam =
            calcularCamaraHorneado(encuadre, v, atlas.vistas);
        if (!meshRenderer.intentarRenderHornearImpostor(
                representante.objeto, representante.malla,
                glm::value_ptr(cam.vista), glm::value_ptr(cam.proyeccion),
                *shaderHornearAlbedo_, true, false)) {
            return nullptr;
        }
    }

    // 2. Pase de mapa de normales en espacio de tarjeta (fondo neutro (0.5, 0.5, 1.0, 0.0)).
    targetNormal->bind();
    backend_.setViewport(0, 0, atlas.ancho, atlas.alto);
    static constexpr float kLimpiarNormal[4] = {0.5f, 0.5f, 1.0f, 0.0f};
    backend_.clearScreenRgba(kLimpiarNormal);
    for (int v = 0; v < atlas.vistas; ++v) {
        int rx = 0, ry = 0, rw = 0, rh = 0;
        rectanguloCeldaImpostor(atlas, v, rx, ry, rw, rh);
        backend_.setViewport(rx, ry, rw, rh);
        const CamaraHorneadoImpostor cam =
            calcularCamaraHorneado(encuadre, v, atlas.vistas);
        if (!meshRenderer.intentarRenderHornearImpostor(
                representante.objeto, representante.malla,
                glm::value_ptr(cam.vista), glm::value_ptr(cam.proyeccion),
                *shaderHornearNormal_, false, true)) {
            return nullptr;
        }
    }

    if (cache_.size() >= kMaxImpostoresEnCache) desalojarMasAntiguo();

    EntradaCache entrada;
    entrada.encuadre = encuadre;
    entrada.atlas = atlas;
    entrada.targetAlbedo = std::move(targetAlbedo);
    entrada.targetNormal = std::move(targetNormal);
    meshRenderer.propiedadesIluminacionImpostor(
        representante.objeto, representante.malla, entrada.ambient,
        entrada.specular, entrada.shininess);
    entrada.ultimoUso = cuadro_;

    auto par = cache_.emplace(clave, std::move(entrada));
    return &par.first->second;
}

ImpostorRenderer::ResultadoDibujo ImpostorRenderer::dibujarLote(
    const std::vector<InstanciaPendiente>& instancias,
    const ContextoPasada& ctx, MeshRenderer& meshRenderer,
    std::vector<std::size_t>* fallidos) {
    ResultadoDibujo resultado;
    if (instancias.empty()) return resultado;

    auto marcarTodosFallidos = [&]() {
        if (!fallidos) return;
        for (std::size_t i = 0; i < instancias.size(); ++i) fallidos->push_back(i);
    };

    if (!ctx.view || !ctx.projection || !asegurarRecursos()) {
        marcarTodosFallidos();
        return resultado;
    }

    ++cuadro_;
    const AtlasImpostor atlasNorm = calcularAtlasImpostor(ctx.resolucion, ctx.vistas);

    // Agrupar instancias por ClaveImpostor preservando orden estable.
    struct Grupo {
        ClaveImpostor clave;
        std::vector<std::size_t> indices;
    };
    std::vector<Grupo> grupos;
    std::unordered_map<ClaveImpostor, std::size_t, HashClaveImpostor> indiceGrupo;
    for (std::size_t i = 0; i < instancias.size(); ++i) {
        const InstanciaPendiente& inst = instancias[i];
        if (!inst.malla || inst.malla->isEmpty() || !inst.malla->hasNormals()) {
            if (fallidos) fallidos->push_back(i);
            continue;
        }
        ClaveImpostor clave;
        clave.idMalla = inst.malla->idInstancia;
        clave.cantidadVertices = inst.malla->vertices.size();
        clave.cantidadIndices = inst.malla->indices.size();
        clave.firmaMaterial = inst.firmaMaterial;
        clave.resolucion = atlasNorm.tamanoCelda;
        clave.vistas = atlasNorm.vistas;
        auto it = indiceGrupo.find(clave);
        if (it == indiceGrupo.end()) {
            indiceGrupo.emplace(clave, grupos.size());
            grupos.push_back(Grupo{clave, {i}});
        } else {
            grupos[it->second].indices.push_back(i);
        }
    }
    if (grupos.empty()) return resultado;

    // Fase 1: hornear en FBO los impostores que todavia no estan en cache.
    bool huboHorneado = false;
    for (const Grupo& g : grupos) {
        if (cache_.find(g.clave) != cache_.end()) continue;
        huboHorneado = true;
        if (hornear(g.clave, instancias[g.indices.front()], meshRenderer,
                    ctx.wireframeActivo) != nullptr) {
            ++resultado.impostoresHorneados;
        }
    }
    if (huboHorneado) {
        if (ctx.destinoRestaurar) {
            ctx.destinoRestaurar->bind();
        } else {
            backend_.bindDefaultFramebuffer();
        }
        if (ctx.viewportAncho > 0 && ctx.viewportAlto > 0) {
            backend_.setViewport(0, 0, ctx.viewportAncho, ctx.viewportAlto);
        }
        if (ctx.wireframeActivo) backend_.setWireframeEnabled(true);
    }

    // Fase 2: dibujar todos los grupos con iluminacion, sombras y niebla del cuadro.
    meshRenderer.aplicarEntorno(*shaderImpostor_);
    lucesSubidas_.cantidad = -1;

    const glm::mat4 viewMat = glm::make_mat4(ctx.view);
    const glm::mat4 projMat = glm::make_mat4(ctx.projection);
    shaderImpostor_->setMat4("uView", viewMat);
    shaderImpostor_->setMat4("uProjection", projMat);
    shaderImpostor_->setVec3("uCameraPosition", ctx.camaraMundo);
    shaderImpostor_->setFloat("uDistanceFadeStart", meshRenderer.horizonteInicio());
    shaderImpostor_->setFloat("uDistanceFadeEnd", meshRenderer.horizonteFin());
    shaderImpostor_->setInt("uImpostorAlbedo", kUnidadImpostorAlbedo);
    shaderImpostor_->setInt("uImpostorNormal", kUnidadImpostorNormal);

    backend_.setDepthTestEnabled(true);
    backend_.setDepthMask(true);
    backend_.setDepthFunc(Backend::kDepthFuncLess);
    backend_.setDescarteCarasTraseras(false);
    backend_.setFrenteHorario(false);

    const bool puedeInstanciar = ctx.instanciar && backend_.soportaInstanciado();
    std::vector<float> matrices;

    for (const Grupo& g : grupos) {
        auto it = cache_.find(g.clave);
        if (it == cache_.end() || !it->second.targetAlbedo || !it->second.targetNormal) {
            if (fallidos) {
                fallidos->insert(fallidos->end(), g.indices.begin(), g.indices.end());
            }
            continue;
        }
        EntradaCache& entrada = it->second;
        entrada.ultimoUso = cuadro_;

        backend_.bindTexture2D(entrada.targetAlbedo->getColorTexture(),
                               kUnidadImpostorAlbedo);
        backend_.bindTexture2D(entrada.targetNormal->getColorTexture(),
                               kUnidadImpostorNormal);

        shaderImpostor_->setInt("uAtlasColumnas", entrada.atlas.columnas);
        shaderImpostor_->setInt("uAtlasFilas", entrada.atlas.filas);
        shaderImpostor_->setInt("uAtlasVistas", entrada.atlas.vistas);
        shaderImpostor_->setFloat("uMargenUv", entrada.atlas.margenUv);
        shaderImpostor_->setVec3(
            "uImpostorAmbient",
            glm::vec3(entrada.ambient[0], entrada.ambient[1], entrada.ambient[2]));
        shaderImpostor_->setVec3(
            "uImpostorSpecular",
            glm::vec3(entrada.specular[0], entrada.specular[1], entrada.specular[2]));
        shaderImpostor_->setFloat("uImpostorShininess", entrada.shininess);

        matrices.clear();
        matrices.reserve(g.indices.size() * 16);
        glm::vec3 mnGrupo(std::numeric_limits<float>::max());
        glm::vec3 mxGrupo(-std::numeric_limits<float>::max());
        float lejanaMax = 0.0f;

        for (std::size_t idx : g.indices) {
            const InstanciaPendiente& inst = instancias[idx];
            const MatrizBillboardImpostor bb = calcularBillboardImpostor(
                entrada.encuadre, inst.modelo, ctx.camaraMundo, entrada.atlas.vistas);
            matrices.insert(matrices.end(), bb.datos, bb.datos + 16);
            mnGrupo = glm::min(mnGrupo, bb.centroMundo - glm::vec3(bb.radioMundo));
            mxGrupo = glm::max(mxGrupo, bb.centroMundo + glm::vec3(bb.radioMundo));
            lejanaMax = (lejanaMax < 0.0f || inst.distanciaLejana < 0.0f)
                            ? -1.0f
                            : std::max(lejanaMax, inst.distanciaLejana);
        }

        if (meshRenderer.lucesPorDibujo()) {
            const glm::vec3 centro = 0.5f * (mnGrupo + mxGrupo);
            const float radio = 0.5f * glm::length(mxGrupo - mnGrupo);
            const float cArr[3] = {centro.x, centro.y, centro.z};
            meshRenderer.aplicarLucesPara(*shaderImpostor_, cArr, radio, lucesSubidas_);
        }

        const bool llegaAlFundido =
            lejanaMax < 0.0f || lejanaMax > meshRenderer.horizonteInicio();
        backend_.setBlendEnabled(llegaAlFundido);

        const unsigned int cantidad = static_cast<unsigned int>(g.indices.size());
        if (puedeInstanciar && cantidad >= 2u) {
            shaderImpostor_->setInt("uInstanciado", 1);
            quadGpu_->drawInstanciado(matrices.data(), cantidad);
        } else {
            shaderImpostor_->setInt("uInstanciado", 0);
            for (unsigned int k = 0; k < cantidad; ++k) {
                shaderImpostor_->setMat4("uModel",
                                         glm::make_mat4(&matrices[static_cast<std::size_t>(k) * 16]));
                quadGpu_->draw();
            }
        }
        resultado.impostoresDibujados += cantidad;
    }

    backend_.setBlendEnabled(false);
    backend_.bindTexture2D(Backend::kInvalidHandle, kUnidadImpostorAlbedo);
    backend_.bindTexture2D(Backend::kInvalidHandle, kUnidadImpostorNormal);
    ShaderProgram::unbind(backend_);
    return resultado;
}

}  // namespace Rendering
