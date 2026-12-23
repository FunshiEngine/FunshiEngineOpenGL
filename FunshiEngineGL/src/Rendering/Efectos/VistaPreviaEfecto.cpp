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
#include "VistaPreviaEfecto.h"

#include "PlantillaEfecto.h"

#include "../../Assets/Imagenes/Image.h"
#include "../../Assets/Imagenes/TextureManager.h"
#include "../Escena/RenderTarget.h"
#include "../Shaders/GestorShaders.h"
#include "../Shaders/ShaderSources.h"
#include "../Texturas/TextureGL.h"

namespace Rendering {

using funshi::escena::ParametroEfecto;

namespace {
constexpr const char* kPrograma = "taller:vista";
constexpr int kLadoPatron = 256;
}  // namespace

VistaPreviaEfecto::VistaPreviaEfecto(Backend::IRenderBackend& backend)
    : backend_(backend), gestor_(std::make_unique<GestorShaders>(backend)) {}

VistaPreviaEfecto::~VistaPreviaEfecto() = default;

void VistaPreviaEfecto::asegurarPatron() {
    if (origen_ != Backend::kInvalidHandle || !backend_.available()) return;
    const std::vector<std::uint8_t> px = patronPruebaEfecto(kLadoPatron, kLadoPatron);
    Backend::Image2D img;
    img.width = kLadoPatron;
    img.height = kLadoPatron;
    img.pixels = px.data();
    img.format = Backend::TextureFormat::RGBA8;
    img.filter = Backend::TextureFilter::Linear;
    img.clampToEdge = true;
    origen_ = backend_.createTexture2D(img);
    origenPropio_ = true;
}

std::string VistaPreviaEfecto::compilar(const std::string& fuente) {
    gestor_->olvidar(kPrograma);
    gestor_->registrarShader(kPrograma, kEfectoVertexShader, fuente);
    compilado_ = false;
    try {
        auto shader = gestor_->obtener(kPrograma);
        if (!shader || !shader->isValid()) return "no compila";
    } catch (const std::exception& e) {
        return e.what();
    }
    compilado_ = true;
    return std::string();
}

bool VistaPreviaEfecto::fijarImagen(const std::string& ruta, TextureManager* texturas) {
    imagen_.reset();
    if (ruta.empty() || !texturas) return ruta.empty();
    try {
        std::shared_ptr<const Image> img = texturas->getTexture(ruta);
        imagen_ = std::make_unique<TextureGL>(backend_);
        imagen_->upload(*img, Backend::TextureFilter::Linear, true);
        return true;
    } catch (const std::exception&) {
        imagen_.reset();
        return false;
    }
}

void* VistaPreviaEfecto::dibujar(int ancho, int alto, const Valores& valores,
                                 TextureManager* texturas) {
    (void)texturas;
    if (!compilado_ || ancho <= 0 || alto <= 0 || !backend_.available()) return nullptr;
    std::shared_ptr<ShaderProgram> shader;
    try {
        shader = gestor_->obtener(kPrograma);
    } catch (const std::exception&) {
        compilado_ = false;
        return nullptr;
    }
    if (!shader || !shader->isValid()) return nullptr;

    asegurarPatron();
    if (!salida_) salida_ = std::make_unique<RenderTarget>(backend_);
    salida_->resize(ancho, alto);
    if (salida_->getColorTexture() == Backend::kInvalidHandle) return nullptr;
    salida_->bind();
    backend_.setViewport(0, 0, ancho, alto);
    backend_.setDepthTestEnabled(false);
    backend_.setDepthMask(false);
    backend_.setBlendEnabled(false);

    shader->use();
    if (imagen_) imagen_->bindUnit(0);
    else backend_.bindTexture2D(origen_, 0);
    shader->setInt("uEscena", 0);
    shader->setVec2("uResolucion", static_cast<float>(ancho), static_cast<float>(alto));
    shader->setFloat("uTiempo", valores.tiempo);
    shader->setFloat("uTiempoEfecto", valores.tiempo);
    shader->setFloat("uIntensidad", valores.intensidad);
    shader->setVec4("uParametros", valores.parametros);

    // Texturas de los parametros: se cargan una vez por ruta.
    int unidad = 1;
    if (valores.uniformes) {
        for (const ParametroEfecto& p : *valores.uniformes) {
            const char* n = p.nombre.c_str();
            switch (p.tipo) {
            case ParametroEfecto::Flotante: shader->setFloat(n, p.valor[0]); break;
            case ParametroEfecto::Vec2: shader->setVec2(n, p.valor[0], p.valor[1]); break;
            case ParametroEfecto::Vec3:
                shader->setVec3(n, glm::vec3(p.valor[0], p.valor[1], p.valor[2]));
                break;
            case ParametroEfecto::Vec4:
            case ParametroEfecto::ColorRGBA: shader->setVec4(n, p.valor); break;
            case ParametroEfecto::Textura:
                if (texturas && !p.ruta.empty() && unidad < 16) {
                    auto it = texturas_.find(p.ruta);
                    if (it == texturas_.end()) {
                        std::unique_ptr<TextureGL> gpu;
                        try {
                            auto img = texturas->getTexture(p.ruta);
                            gpu = std::make_unique<TextureGL>(backend_);
                            gpu->upload(*img, Backend::TextureFilter::Linear, true);
                        } catch (const std::exception&) {
                            gpu.reset();  // queda vacia: no se reintenta cada cuadro
                        }
                        it = texturas_.emplace(p.ruta, std::move(gpu)).first;
                    }
                    if (it->second) {
                        it->second->bindUnit(unidad);
                        shader->setInt(n, unidad);
                        ++unidad;
                    }
                }
                break;
            default: break;
            }
        }
    }
    backend_.drawFullscreenTriangle();
    for (int u = 0; u < unidad; ++u) backend_.bindTexture2D(Backend::kInvalidHandle, u);
    ShaderProgram::unbind(backend_);
    backend_.setDepthMask(true);
    backend_.setDepthTestEnabled(true);
    backend_.bindDefaultFramebuffer();
    return backend_.imguiTextureId(salida_->getColorTexture());
}

void VistaPreviaEfecto::destruir() {
    if (origenPropio_ && origen_ != Backend::kInvalidHandle) backend_.destroyTexture2D(origen_);
    origen_ = Backend::kInvalidHandle;
    origenPropio_ = false;
    imagen_.reset();
    texturas_.clear();
    salida_.reset();
    gestor_->invalidar();
    compilado_ = false;
}

}  // namespace Rendering
