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
#include "SpriteRenderer.h"
#include "../../Diagnosticos/RegistroDiagnosticos.h"

#include <glm/gtc/type_ptr.hpp>

#include <iostream>

#include "../../Assets/Imagenes/Image.h"
#include "../../Assets/Mallas/Mesh.h"
#include "../../Assets/Mallas/Primitivas2D.h"
#include "../../Assets/Imagenes/TextureManager.h"
#include "../../Configuracion/EditorConfig.h"
#include "../Shaders/ShaderProgram.h"
#include "../Shaders/GestorShaders.h"
#include "../Texturas/TextureGL.h"

namespace Rendering {

SpriteRenderer::SpriteRenderer() = default;

SpriteRenderer::~SpriteRenderer() = default;

void SpriteRenderer::destruir() {
    if (quadMalla_ != Backend::kInvalidHandle) {
        backend_->destroyMesh(quadMalla_);
        quadMalla_ = Backend::kInvalidHandle;
    }
    // Los TextureGL son RAII: al vaciar el mapa se liberan sus handles.
    gpuTexturas_.clear();
    texturasFallidas_.clear();
    shader_.reset();
}

bool SpriteRenderer::inicializar() {
    if (shader_) return true;
    if (shaderFallado_) return false;
    if (!backend_) return false;
    auto& backend = *backend_;
    if (!backend.init()) return false;
    // Sin gestor de shaders no hay de donde pedir el programa.
    if (!gestorShaders_) return false;

    try {
        shader_ = gestorShaders_->obtener("sprite");
    } catch (const std::exception& e) {
        registrarExcepcionDiagnostica("Rendering/SpriteRenderer", e,
                                      NivelDiagnostico::Error);
        std::cerr << "[SpriteRenderer] Shader de sprites no disponible: "
                  << e.what() << '\n';
        shaderFallado_ = true;
        shader_.reset();
        return false;
    }

    const Mesh quad = Primitivas2D::quad();
    Backend::MeshData data;
    data.vertices = &quad.vertices[0].x;
    data.vertexCount = quad.vertices.size();
    // Sin normales ni tangentes: el shader solo usa posicion (atributo 0) y UV
    // (atributo 2); el UV debe ir en su slot para respetar el layout del VAO.
    data.uvs = quad.uvs.empty() ? nullptr : &quad.uvs[0].x;
    data.uvCount = quad.uvs.size();
    data.indices = quad.indices.empty() ? nullptr : quad.indices.data();
    data.indexCount = quad.indices.size();

    quadMalla_ = backend.createMesh(data);
    if (quadMalla_ == Backend::kInvalidHandle) {
        std::cerr << "[SpriteRenderer] No se pudo crear la malla del quad 2D\n";
        shader_.reset();
        return false;
    }
    return true;
}

TextureGL* SpriteRenderer::texturaGpu(const std::string& path, bool filtroCercano) {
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
        const std::uintptr_t clave =
            (reinterpret_cast<std::uintptr_t>(image.get()) << 1u) |
            (filtroCercano ? 1u : 0u);
        auto it = gpuTexturas_.find(clave);
        if (it == gpuTexturas_.end()) {
            auto gpu = std::make_unique<TextureGL>(*backend_);
            const auto filtro = filtroCercano
                                    ? Rendering::Backend::TextureFilter::Nearest
                                    : Rendering::Backend::TextureFilter::Linear;
            gpu->upload(*image, filtro, true);
            it = gpuTexturas_.emplace(clave, std::move(gpu)).first;
        }
        return it->second.get();
    } catch (const std::exception& e) {
        texturasFallidas_.insert(rutaResuelta); // no reintentar por frame
        registrarExcepcionDiagnostica("Rendering/SpriteRenderer", e,
                                      NivelDiagnostico::Advertencia);
        std::cerr << "[SpriteRenderer] Textura '" << path << "': " << e.what()
                  << '\n';
        return nullptr;
    }
}

bool SpriteRenderer::enlazarTextura(const std::string& path, bool filtroCercano) {
    TextureGL* textura = texturaGpu(path, filtroCercano);
    if (!textura) return false;
    textura->bindUnit(0);
    shader_->setInt("uTexture", 0);
    return true;
}

bool SpriteRenderer::dibujar(const SpriteDraw& sprite) {
    if (!sprite.model || !sprite.view || !sprite.projection) return false;
    if (!inicializar()) return false;

    shader_->use();

    const bool conTextura =
        sprite.rutaTextura && sprite.rutaTextura[0] != '\0' &&
        enlazarTextura(sprite.rutaTextura, sprite.filtroCercano);

    glm::mat4 model = glm::make_mat4(sprite.model);
    if (sprite.tamano) {
        // El quad base es 1x1 centrado: el tamano del componente escala las
        // columnas X e Y de la matriz mundo (la escala del Transform ya viene
        // incluida en ella).
        model[0] *= sprite.tamano[0];
        model[1] *= sprite.tamano[1];
    }

    shader_->setMat4("uModel", model);
    shader_->setMat4("uView", glm::make_mat4(sprite.view));
    shader_->setMat4("uProjection", glm::make_mat4(sprite.projection));

    const float uvDefault[4] = {0.f, 0.f, 1.0f, 1.0f};
    const float tinteBlanco[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    shader_->setVec4("uUvRect", sprite.uvRect ? sprite.uvRect : uvDefault);
    shader_->setVec4("uTint", sprite.tint ? sprite.tint : tinteBlanco);
    shader_->setInt("uUseTexture", conTextura ? 1 : 0);
    shader_->setInt("uInstanciado", 0);

    if (!backend_) return false;
    auto& backend = *backend_;
    backend.setBlendMode(Backend::BlendMode::Alpha);
    backend.setBlendEnabled(true);
    // Depth test on (de applyBaseState) + depth mask off: los sprites no
    // escriben z-buffer, asi el orden de dibujo (Z creciente, atras->adelante)
    // decide el solapamiento y un sprite detras de la geometria se descarta.
    backend.setDepthMask(false);
    backend.drawMesh(quadMalla_, 0, 6);
    backend.setDepthMask(true);
    backend.setBlendEnabled(false);
    ShaderProgram::unbind(backend);
    return true;
}

bool SpriteRenderer::dibujarLote(const SpriteDraw* sprites, std::size_t cantidad) {
    if (!sprites || cantidad == 0) return false;
    if (cantidad == 1 || !backend_ || !backend_->soportaInstanciado()) {
        bool alguno = false;
        for (std::size_t i = 0; i < cantidad; ++i) alguno = dibujar(sprites[i]) || alguno;
        return alguno;
    }
    const SpriteDraw& primero = sprites[0];
    if (!primero.view || !primero.projection) return false;
    if (!inicializar()) return false;

    // Matriz mundo de cada copia con su tamano aplicado (lo mismo que sube
    // dibujar() en uModel). Un sprite sin matriz no se dibuja, como en
    // dibujar().
    modelosLote_.clear();
    modelosLote_.reserve(cantidad * 16u);
    for (std::size_t i = 0; i < cantidad; ++i) {
        const SpriteDraw& sprite = sprites[i];
        if (!sprite.model) continue;
        glm::mat4 model = glm::make_mat4(sprite.model);
        if (sprite.tamano) {
            model[0] *= sprite.tamano[0];
            model[1] *= sprite.tamano[1];
        }
        const float* m = glm::value_ptr(model);
        modelosLote_.insert(modelosLote_.end(), m, m + 16);
    }
    const unsigned int copias = static_cast<unsigned int>(modelosLote_.size() / 16u);
    if (copias == 0) return false;

    shader_->use();
    const bool conTextura =
        primero.rutaTextura && primero.rutaTextura[0] != '\0' &&
        enlazarTextura(primero.rutaTextura, primero.filtroCercano);
    shader_->setMat4("uView", glm::make_mat4(primero.view));
    shader_->setMat4("uProjection", glm::make_mat4(primero.projection));
    const float uvDefault[4] = {0.f, 0.f, 1.0f, 1.0f};
    const float tinteBlanco[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    shader_->setVec4("uUvRect", primero.uvRect ? primero.uvRect : uvDefault);
    shader_->setVec4("uTint", primero.tint ? primero.tint : tinteBlanco);
    shader_->setInt("uUseTexture", conTextura ? 1 : 0);
    shader_->setInt("uInstanciado", 1);

    auto& backend = *backend_;
    backend.setBlendMode(Backend::BlendMode::Alpha);
    backend.setBlendEnabled(true);
    backend.setDepthMask(false);
    // Las copias de un dibujo instanciado se rasterizan y mezclan en el orden
    // de sus matrices: el mismo que tendrian dibujadas una por una.
    backend.drawMeshInstanced(quadMalla_, modelosLote_.data(), copias, 0, 6);
    backend.setDepthMask(true);
    backend.setBlendEnabled(false);
    // El programa lo comparte el renderer de tilemaps: queda sin instanciado.
    shader_->setInt("uInstanciado", 0);
    ShaderProgram::unbind(backend);
    return true;
}

bool SpriteRenderer::dibujarSilueta(const SpriteDraw& sprite, ShaderProgram& programa) {
    if (!sprite.model || !sprite.view || !sprite.projection) return false;
    if (!inicializar() || !backend_) return false;

    programa.use();
    TextureGL* textura = (sprite.rutaTextura && sprite.rutaTextura[0] != '\0')
                             ? texturaGpu(sprite.rutaTextura, sprite.filtroCercano)
                             : nullptr;
    if (textura) textura->bindUnit(0);

    glm::mat4 model = glm::make_mat4(sprite.model);
    if (sprite.tamano) {
        model[0] *= sprite.tamano[0];
        model[1] *= sprite.tamano[1];
    }
    const float uvDefault[4] = {0.f, 0.f, 1.0f, 1.0f};
    const float tinteBlanco[4] = {1.0f, 1.0f, 1.0f, 1.0f};
    programa.setMat4("uModel", model);
    programa.setMat4("uView", glm::make_mat4(sprite.view));
    programa.setMat4("uProjection", glm::make_mat4(sprite.projection));
    programa.setVec4("uUvRect", sprite.uvRect ? sprite.uvRect : uvDefault);
    programa.setVec4("uTint", sprite.tint ? sprite.tint : tinteBlanco);
    programa.setInt("uTexture", 0);
    programa.setInt("uUseTexture", textura ? 1 : 0);
    backend_->drawMesh(quadMalla_, 0, 6);
    return true;
}

} // namespace Rendering
