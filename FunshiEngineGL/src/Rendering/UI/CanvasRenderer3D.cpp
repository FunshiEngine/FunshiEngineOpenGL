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
#include "CanvasRenderer3D.h"

#include <exception>
#include <iostream>

#include <glm/gtc/type_ptr.hpp>

#include "../../Assets/Imagenes/TextureManager.h"
#include "../../Herramientas/IconosGUI/RutasIconos.h"
#include "../Shaders/GestorShaders.h"
#include "../Shaders/ShaderProgram.h"
#include "../Texturas/TextureGL.h"

namespace Rendering {
namespace {

// Frames sin dibujarse tras los que se liberan los lotes de un Canvas.
constexpr std::uint64_t kFramesSinUso = 120;

} // namespace

CanvasRenderer3D::CanvasRenderer3D() = default;

CanvasRenderer3D::~CanvasRenderer3D() { destruir(); }

bool CanvasRenderer3D::inicializar() {
    if (shader_) return true;
    if (shaderFallado_ || !backend_ || !gestorShaders_) return false;
    try {
        shader_ = gestorShaders_->obtener("ui3d");
    } catch (const std::exception& e) {
        std::cerr << "[interfaz] no se pudo obtener el shader ui3d: " << e.what() << "\n";
        shaderFallado_ = true;
        shader_.reset();
        return false;
    }
    return true;
}

const AtlasFuente* CanvasRenderer3D::atlas() {
    if (!atlasIntentado_) {
        atlasIntentado_ = true;
        const std::string ruta = RutasIconos::resolverRecurso("Fuentes", "NotoSans-Regular.ttf");
        if (ruta.empty() || !atlas_.cargar(ruta)) {
            std::cerr << "[interfaz] no se encontro Fuentes/NotoSans-Regular.ttf: el texto del "
                         "Canvas en Camara y Mundo no se dibuja\n";
        }
    }
    return atlas_.valido() ? &atlas_ : nullptr;
}

bool CanvasRenderer3D::enlazarAtlas() {
    if (!atlas() || !backend_) return false;
    if (texturaAtlas_ == Backend::kInvalidHandle) {
        Backend::Image2D imagen;
        imagen.width = atlas_.ancho();
        imagen.height = atlas_.alto();
        imagen.pixels = atlas_.pixeles().data();
        imagen.format = Backend::TextureFormat::R8;
        imagen.filter = Backend::TextureFilter::Linear;
        imagen.clampToEdge = true;
        texturaAtlas_ = backend_->createTexture2D(imagen);
        if (texturaAtlas_ == Backend::kInvalidHandle) return false;
    }
    backend_->bindTexture2D(texturaAtlas_, 0);
    return true;
}

bool CanvasRenderer3D::enlazarImagen(const std::string& ruta) {
    if (ruta.empty() || !textureManager_ || !backend_) return false;
    if (imagenesFallidas_.count(ruta)) return false;
    try {
        std::shared_ptr<const Image> imagen = textureManager_->getTexture(ruta);
        if (!imagen || imagen->isEmpty()) throw std::runtime_error("imagen vacia");
        const std::uint64_t clave = imagen->idInstancia;
        auto it = imagenes_.find(clave);
        if (it == imagenes_.end()) {
            auto gpu = std::make_unique<TextureGL>(*backend_);
            gpu->upload(*imagen, Backend::TextureFilter::Linear, true, true);
            it = imagenes_.emplace(clave, std::move(gpu)).first;
        }
        it->second->bindUnit(0);
        return true;
    } catch (const std::exception& e) {
        // Una imagen que falla no se reintenta cada frame.
        imagenesFallidas_.insert(ruta);
        std::cerr << "[interfaz] no se pudo cargar la imagen '" << ruta << "': " << e.what()
                  << "\n";
        return false;
    }
}

void CanvasRenderer3D::dibujar(const void* clave, const void* vista,
                               const std::vector<GeometriaCanvas::Tramo>& tramos,
                               const float view[16], const float projection[16]) {
    if (!inicializar()) return;
    Entrada& entrada = canvas_[{clave, vista}];
    entrada.ultimoFrame = frame_;

    // Un lote por tramo; se reusan los que ya hay y se suben solo si cambio
    // su geometria.
    for (std::size_t i = tramos.size(); i < entrada.lotes.size(); ++i) {
        if (entrada.lotes[i].handle != Backend::kInvalidHandle)
            backend_->destroyParticulasBatch(entrada.lotes[i].handle);
    }
    entrada.lotes.resize(tramos.size());
    for (std::size_t i = 0; i < tramos.size(); ++i) {
        Lote& lote = entrada.lotes[i];
        const std::vector<float>& datos = tramos[i].vertices;
        const std::size_t n = tramos[i].cantidadVertices();
        if (lote.handle == Backend::kInvalidHandle) {
            lote.handle = backend_->createParticulasBatch(datos.data(), n);
            lote.datos = datos;
        } else if (lote.datos != datos) {
            backend_->updateParticulasBatch(lote.handle, datos.data(), n);
            lote.datos = datos;
        }
        lote.vertices = n;
    }

    shader_->use();
    shader_->setMat4("uView", glm::make_mat4(view));
    shader_->setMat4("uProjection", glm::make_mat4(projection));
    shader_->setInt("uTexture", 0);
    backend_->setBlendEnabled(true);
    backend_->setBlendMode(Backend::BlendMode::Alpha);
    backend_->setDepthMask(false);
    for (std::size_t i = 0; i < tramos.size(); ++i) {
        const Lote& lote = entrada.lotes[i];
        if (lote.handle == Backend::kInvalidHandle || lote.vertices == 0) continue;
        int modo = 0;
        if (tramos[i].tipo == GeometriaCanvas::TipoTramo::Imagen) {
            if (!enlazarImagen(tramos[i].rutaTextura)) continue;
            modo = 1;
        } else if (tramos[i].tipo == GeometriaCanvas::TipoTramo::Texto) {
            if (!enlazarAtlas()) continue;
            modo = 2;
        }
        shader_->setInt("uModo", modo);
        backend_->drawParticulasBatch(lote.handle, static_cast<unsigned int>(lote.vertices));
    }
    backend_->setDepthMask(true);
    backend_->setBlendEnabled(false);
    ShaderProgram::unbind(*backend_);
}

void CanvasRenderer3D::liberar(Entrada& entrada) {
    if (!backend_) return;
    for (Lote& lote : entrada.lotes) {
        if (lote.handle != Backend::kInvalidHandle) backend_->destroyParticulasBatch(lote.handle);
        lote.handle = Backend::kInvalidHandle;
    }
    entrada.lotes.clear();
}

void CanvasRenderer3D::finFrame() {
    for (auto it = canvas_.begin(); it != canvas_.end();) {
        if (frame_ - it->second.ultimoFrame > kFramesSinUso) {
            liberar(it->second);
            it = canvas_.erase(it);
        } else {
            ++it;
        }
    }
    ++frame_;
}

void CanvasRenderer3D::limpiarEscena() {
    for (auto& par : canvas_) liberar(par.second);
    canvas_.clear();
    imagenes_.clear();
    imagenesFallidas_.clear();
}

void CanvasRenderer3D::destruir() {
    for (auto& par : canvas_) liberar(par.second);
    canvas_.clear();
    imagenes_.clear();
    if (backend_ && texturaAtlas_ != Backend::kInvalidHandle)
        backend_->destroyTexture2D(texturaAtlas_);
    texturaAtlas_ = Backend::kInvalidHandle;
    shader_.reset();
}

} // namespace Rendering
