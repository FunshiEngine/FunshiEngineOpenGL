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
#include "TilemapRenderer.h"
#include "../../Diagnosticos/RegistroDiagnosticos.h"

#include <glm/gtc/type_ptr.hpp>

#include <iostream>

#include "../../Assets/Imagenes/Image.h"
#include "../../Assets/Mallas/Mesh.h"
#include "../../Assets/Imagenes/TextureManager.h"
#include "../../Configuracion/EditorConfig.h"
#include "../Shaders/ShaderProgram.h"
#include "../Shaders/GestorShaders.h"
#include "../Texturas/TextureGL.h"

namespace Rendering {

TilemapRenderer::TilemapRenderer() = default;

TilemapRenderer::~TilemapRenderer() = default;

void TilemapRenderer::limpiarMallas() {
    if (backend_) {
        for (auto& entrada : mallas_) {
            if (entrada.second.malla != Backend::kInvalidHandle) {
                backend_->destroyMesh(entrada.second.malla);
            }
        }
    }
    mallas_.clear();
}

void TilemapRenderer::destruir() {
    limpiarMallas();
    gpuTexturas_.clear();
    texturasFallidas_.clear();
    shader_.reset();
}

bool TilemapRenderer::inicializar() {
    if (shader_) return true;
    if (shaderFallado_) return false;
    if (!backend_) return false;
    auto& backend = *backend_;
    if (!backend.init()) return false;
    // Sin gestor de shaders no hay de donde pedir el programa.
    if (!gestorShaders_) return false;

    try {
        // Comparte programa con el renderer de sprites: es el mismo GLSL.
        shader_ = gestorShaders_->obtener("sprite");
    } catch (const std::exception& e) {
        registrarExcepcionDiagnostica("Rendering/TilemapRenderer", e,
                                      NivelDiagnostico::Error);
        std::cerr << "[TilemapRenderer] Shader de tiles no disponible: "
                  << e.what() << '\n';
        shaderFallado_ = true;
        shader_.reset();
        return false;
    }
    return true;
}

TextureGL* TilemapRenderer::texturaGpu(const std::string& path) {
    if (path.empty() || !textureManager_ || !backend_) return nullptr;
    if (textureManager_->version() != versionTexturas_) {
        gpuTexturas_.clear();
        texturasFallidas_.clear();
        versionTexturas_ = textureManager_->version();
    }
    const std::string rutaResuelta = EditorConfig::absolutizarRuta(path);
    if (texturasFallidas_.count(rutaResuelta) != 0) return nullptr;
    try {
        std::shared_ptr<const Image> image = textureManager_->getTexture(rutaResuelta);
        auto it = gpuTexturas_.find(image.get());
        if (it == gpuTexturas_.end()) {
            auto gpu = std::make_unique<TextureGL>(*backend_);
            gpu->upload(*image, Rendering::Backend::TextureFilter::Nearest, true);
            it = gpuTexturas_.emplace(image.get(), std::move(gpu)).first;
        }
        return it->second.get();
    } catch (const std::exception& e) {
        texturasFallidas_.insert(rutaResuelta);
        registrarExcepcionDiagnostica("Rendering/TilemapRenderer", e,
                                      NivelDiagnostico::Advertencia);
        std::cerr << "[TilemapRenderer] Textura '" << path << "': " << e.what()
                  << '\n';
        return nullptr;
    }
}

bool TilemapRenderer::enlazarTextura(const std::string& path) {
    TextureGL* textura = texturaGpu(path);
    if (!textura) return false;
    textura->bindUnit(0);
    shader_->setInt("uTexture", 0);
    return true;
}

bool TilemapRenderer::asegurarMalla(std::uint64_t id, const Mesh& malla,
                                    std::uint64_t revision,
                                    Backend::Handle& outMalla,
                                    int& outIndices) {
    const int numIndices = static_cast<int>(malla.indices.size());
    auto it = mallas_.find(id);
    if (it != mallas_.end() && it->second.revision == revision &&
        it->second.indices == numIndices &&
        it->second.malla != Backend::kInvalidHandle && numIndices > 0) {
        outMalla = it->second.malla;
        outIndices = it->second.indices;
        return true;
    }

    if (!backend_) return false;
    auto& backend = *backend_;
    if (it != mallas_.end()) {
        if (it->second.malla != Backend::kInvalidHandle)
            backend.destroyMesh(it->second.malla);
        mallas_.erase(it);
    }
    if (malla.vertices.empty() || malla.indices.empty()) {
        outMalla = Backend::kInvalidHandle;
        outIndices = 0;
        return false;
    }

    Backend::MeshData data;
    data.vertices = &malla.vertices[0].x;
    data.vertexCount = malla.vertices.size();
    data.uvs = malla.uvs.empty() ? nullptr : &malla.uvs[0].x;
    data.uvCount = malla.uvs.size();
    data.indices = malla.indices.data();
    data.indexCount = malla.indices.size();

    const Backend::Handle handle = backend.createMesh(data);
    if (handle == Backend::kInvalidHandle) {
        // No cachear fallos de creacion para permitir reintento en el proximo frame.
        outMalla = Backend::kInvalidHandle;
        outIndices = 0;
        return false;
    }

    MallaCacheada entrada;
    entrada.malla = handle;
    entrada.revision = revision;
    entrada.indices = numIndices;
    outMalla = entrada.malla;
    outIndices = entrada.indices;
    mallas_[id] = entrada;
    return outIndices > 0;
}

bool TilemapRenderer::dibujar(const TilemapDraw& draw) {
    if (!draw.model || !draw.view || !draw.projection || !draw.malla)
        return false;
    if (draw.malla->isEmpty()) return false;
    if (!inicializar()) return false;

    Backend::Handle malla = Backend::kInvalidHandle;
    int indices = 0;
    if (!asegurarMalla(draw.id, *draw.malla, draw.revision, malla, indices))
        return false;

    // Activar el shader ANTES de enlazarTextura (setInt requiere el programa activo).
    shader_->use();
    const bool conTextura =
        draw.rutaTextura && draw.rutaTextura[0] != '\0' &&
        enlazarTextura(draw.rutaTextura);

    shader_->setMat4("uModel", glm::make_mat4(draw.model));
    // El programa es el de los sprites, que tambien dibuja instanciado.
    shader_->setInt("uInstanciado", 0);
    shader_->setMat4("uView", glm::make_mat4(draw.view));
    shader_->setMat4("uProjection", glm::make_mat4(draw.projection));

    // La geometria del tilemap ya trae los UV horneados por vertice; el shader
    // de sprites los multiplica por uUvRect, asi que se fija la region completa.
    const float uvCompleto[4] = {0.0f, 0.0f, 1.0f, 1.0f};
    const float tinteBlanco[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    shader_->setVec4("uUvRect", uvCompleto);
    shader_->setVec4("uTint", draw.tint ? draw.tint : tinteBlanco);
    shader_->setInt("uUseTexture", conTextura ? 1 : 0);

    if (!backend_) return false;
    auto& backend = *backend_;
    backend.setDepthTestEnabled(true);
    backend.setDepthFunc(Backend::kDepthFuncLess);
    backend.setBlendMode(Backend::BlendMode::Alpha);
    backend.setBlendEnabled(true);
    backend.setDepthMask(false);
    backend.drawMesh(malla, 0, indices);
    backend.setDepthMask(true);
    backend.setBlendEnabled(false);
    ShaderProgram::unbind(backend);
    return true;
}

bool TilemapRenderer::dibujarSilueta(const TilemapDraw& draw, ShaderProgram& programa) {
    if (!draw.model || !draw.view || !draw.projection || !draw.malla)
        return false;
    if (draw.malla->isEmpty()) return false;
    if (!inicializar() || !backend_) return false;

    Backend::Handle malla = Backend::kInvalidHandle;
    int indices = 0;
    if (!asegurarMalla(draw.id, *draw.malla, draw.revision, malla, indices))
        return false;

    programa.use();
    TextureGL* textura = (draw.rutaTextura && draw.rutaTextura[0] != '\0')
                             ? texturaGpu(draw.rutaTextura)
                             : nullptr;
    if (textura) textura->bindUnit(0);
    const float uvCompleto[4] = {0.0f, 0.0f, 1.0f, 1.0f};
    const float tinteBlanco[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    programa.setMat4("uModel", glm::make_mat4(draw.model));
    programa.setMat4("uView", glm::make_mat4(draw.view));
    programa.setMat4("uProjection", glm::make_mat4(draw.projection));
    programa.setVec4("uUvRect", uvCompleto);
    programa.setVec4("uTint", draw.tint ? draw.tint : tinteBlanco);
    programa.setInt("uTexture", 0);
    programa.setInt("uUseTexture", textura ? 1 : 0);
    backend_->drawMesh(malla, 0, indices);
    return true;
}

} // namespace Rendering
