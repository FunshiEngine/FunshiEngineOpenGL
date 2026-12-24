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
#ifndef RENDERING_OCLUSION_HIZ_H
#define RENDERING_OCLUSION_HIZ_H

#include <cstdint>
#include <deque>
#include <memory>
#include <vector>

#include <glm/glm.hpp>

#include "../Backend/IRenderBackend.h"
#include "PiramideProfundidad.h"

class RenderTarget;
class ShaderProgram;

namespace Rendering {

class GestorShaders;

// Oclusion Hi-Z de la pasada principal (dibujado.oclusion). Despues de los
// opacos reduce la profundidad de la escena a una imagen chica y la pide a la
// GPU sin esperar; uno o dos cuadros despues la copia llega y arma la
// piramide. Un objeto se descarta si estaba tapado en ese cuadro y la camara
// casi no se movio desde entonces: si se movio mucho, no se descarta nada
// hasta la proxima copia.
class OclusionHiZ {
public:
    explicit OclusionHiZ(Backend::IRenderBackend& backend);
    ~OclusionHiZ();
    OclusionHiZ(const OclusionHiZ&) = delete;
    OclusionHiZ& operator=(const OclusionHiZ&) = delete;

    // Al empezar la pasada principal: recoge la copia terminada (si hay) y
    // decide si la piramide sirve para esta camara.
    void empezarPasada(const glm::mat4& vista, const glm::mat4& proyeccion);
    // Despues de dibujar los opacos en el destino: reduce su profundidad y pide
    // la copia. Deja ligado el destino con su viewport y el estado de opacos.
    void capturar(GestorShaders& shaders, RenderTarget& destino, int ancho, int alto);
    // true si la caja esta tapada (solo entre empezarPasada y el fin de la pasada).
    bool tapada(const glm::vec3& minimo, const glm::vec3& maximo) const;
    bool activa() const noexcept { return activa_; }
    void terminarPasada() noexcept { activa_ = false; }
    // Escena nueva, corte de camara: se descarta lo capturado.
    void invalidar();

    // Si la camara de ahora esta lo bastante cerca de la de la captura (misma
    // proyeccion, menos de 1 m y 10 grados): sin GL, para las pruebas.
    static bool camaraParecida(const glm::mat4& vistaA, const glm::mat4& proyA,
                               const glm::mat4& vistaB, const glm::mat4& proyB);

private:
    struct Captura {
        std::uint64_t copia = 0;
        glm::mat4 vista{1.0f};
        glm::mat4 proyeccion{1.0f};
    };

    Backend::IRenderBackend& backend_;
    std::unique_ptr<RenderTarget> reducida_;
    std::shared_ptr<ShaderProgram> reducir_;
    bool sinShader_ = false;
    std::deque<Captura> enCurso_;
    PiramideProfundidad piramide_;
    glm::mat4 vistaPiramide_{1.0f};
    glm::mat4 proyeccionPiramide_{1.0f};
    glm::mat4 vistaActual_{1.0f};
    glm::mat4 proyeccionActual_{1.0f};
    bool activa_ = false;
    std::vector<std::uint8_t> rgba_;
};

}  // namespace Rendering

#endif
