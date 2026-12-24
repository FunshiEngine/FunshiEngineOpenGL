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
#include "OclusionHiZ.h"

#include <algorithm>
#include <cmath>
#include <exception>
#include <iostream>

#include "RenderTarget.h"
#include "../Shaders/GestorShaders.h"
#include "../Shaders/ShaderProgram.h"

namespace Rendering {

namespace {
// Ancho de la imagen reducida: 256 px alcanza para objetos de pocos pixeles y
// la copia pesa poco (256 x 144 x 4 = 147 KB a 16:9).
constexpr int kAnchoReducido = 256;
constexpr std::size_t kCopiasEnCurso = 3;
}  // namespace

OclusionHiZ::OclusionHiZ(Backend::IRenderBackend& backend) : backend_(backend) {}

OclusionHiZ::~OclusionHiZ() = default;

void OclusionHiZ::invalidar() {
    piramide_.invalidar();
    enCurso_.clear();
    activa_ = false;
}

bool OclusionHiZ::camaraParecida(const glm::mat4& vistaA, const glm::mat4& proyA,
                                 const glm::mat4& vistaB, const glm::mat4& proyB) {
    for (int c = 0; c < 4; ++c)
        for (int f = 0; f < 4; ++f)
            if (std::fabs(proyA[c][f] - proyB[c][f]) > 1e-4f) return false;
    const glm::mat4 invA = glm::inverse(vistaA);
    const glm::mat4 invB = glm::inverse(vistaB);
    const glm::vec3 posA(invA[3]), posB(invB[3]);
    if (glm::length(posA - posB) > 1.0f) return false;
    const glm::vec3 frenteA = -glm::normalize(glm::vec3(invA[2]));
    const glm::vec3 frenteB = -glm::normalize(glm::vec3(invB[2]));
    return glm::dot(frenteA, frenteB) >= std::cos(glm::radians(10.0f));
}

void OclusionHiZ::empezarPasada(const glm::mat4& vista, const glm::mat4& proyeccion) {
    vistaActual_ = vista;
    proyeccionActual_ = proyeccion;
    int ancho = 0, alto = 0;
    std::uint64_t copia = 0;
    if (backend_.tomarLecturaColor(rgba_, ancho, alto, copia)) {
        while (!enCurso_.empty() && enCurso_.front().copia < copia) enCurso_.pop_front();
        if (!enCurso_.empty() && enCurso_.front().copia == copia && ancho > 0 && alto > 0) {
            const Captura c = enCurso_.front();
            enCurso_.pop_front();
            std::vector<float> nivel0(static_cast<std::size_t>(ancho) * static_cast<std::size_t>(alto));
            for (std::size_t i = 0; i < nivel0.size(); ++i)
                nivel0[i] = PiramideProfundidad::desempacar(&rgba_[i * 4]);
            piramide_.fijar(std::move(nivel0), ancho, alto, c.proyeccion * c.vista);
            vistaPiramide_ = c.vista;
            proyeccionPiramide_ = c.proyeccion;
        }
    }
    activa_ = piramide_.valida() &&
              camaraParecida(vistaPiramide_, proyeccionPiramide_, vista, proyeccion);
}

bool OclusionHiZ::tapada(const glm::vec3& minimo, const glm::vec3& maximo) const {
    return activa_ && piramide_.tapada(minimo, maximo);
}

void OclusionHiZ::capturar(GestorShaders& shaders, RenderTarget& destino, int ancho, int alto) {
    const Backend::Handle profundidad = destino.getDepthTexture();
    if (sinShader_ || ancho <= 0 || alto <= 0 || profundidad == Backend::kInvalidHandle ||
        !backend_.capacidades().lecturaAsincrona)
        return;
    if (enCurso_.size() >= kCopiasEnCurso) return;  // la GPU va atrasada: se saltea
    if (!reducir_) {
        try {
            reducir_ = shaders.obtener("hiz_reducir");
        } catch (const std::exception& e) {
            std::cerr << "[Oclusion] Shader no disponible: " << e.what() << '\n';
            sinShader_ = true;
            return;
        }
    }
    const int anchoR = std::min(kAnchoReducido, ancho);
    const int altoR = std::max(1, static_cast<int>(std::lround(
                                      static_cast<double>(alto) * anchoR / ancho)));
    if (!reducida_) reducida_ = std::make_unique<RenderTarget>(backend_);
    reducida_->resize(anchoR, altoR);
    if (reducida_->getColorTexture() == Backend::kInvalidHandle) return;

    reducida_->bind();
    backend_.setViewport(0, 0, anchoR, altoR);
    backend_.setBlendEnabled(false);
    backend_.setDepthTestEnabled(false);
    reducir_->use();
    backend_.bindTexture2D(profundidad, 0);
    reducir_->setInt("uProfundidad", 0);
    reducir_->setVec2("uEscala", static_cast<float>(ancho) / static_cast<float>(anchoR),
                      static_cast<float>(alto) / static_cast<float>(altoR));
    backend_.drawFullscreenTriangle();
    backend_.bindTexture2D(Backend::kInvalidHandle, 0);
    const std::uint64_t copia = backend_.iniciarLecturaColor(reducida_->getTargetHandle(), anchoR, altoR);
    if (copia != 0) enCurso_.push_back({copia, vistaActual_, proyeccionActual_});

    // Vuelve al destino con el estado de la pasada de opacos.
    destino.bind();
    backend_.setViewport(0, 0, ancho, alto);
    backend_.setDepthTestEnabled(true);
    backend_.setDepthMask(true);
    ShaderProgram::unbind(backend_);
}

}  // namespace Rendering
