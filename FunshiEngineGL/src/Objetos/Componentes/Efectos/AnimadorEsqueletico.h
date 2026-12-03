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
#ifndef OBJETOS_ANIMADORESQUELETICO_H
#define OBJETOS_ANIMADORESQUELETICO_H

#include <string>
#include <vector>

#include <glm/glm.hpp>

#include "../../../Animacion/Esqueleto.h"
#include "../Nucleo/Component.h"

// Componente de animacion esquelética (skinning GPU): reproduce los clips
// importados por Assimp en la Mesh del componente Model hermano y mantiene las
// matrices de huesos (`uBones[MAX_BONES]`) listas para MeshRenderer y sombras.
// Soporta velocidad, bucle y crossfade (blending) al cambiar de clip.
class AnimadorEsqueletico : public Component {
public:
    AnimadorEsqueletico();

    // Nombre del clip activo (vacio = primer clip disponible del esqueleto).
    const std::string& clipActivo() const noexcept { return clipActivo_; }
    void setClipActivo(const std::string& nombre);

    // Cambia de clip con transicion suave (crossfade) opcional en segundos.
    // Si duracionBlend < 0 usa `duracionBlend_` por defecto.
    void reproducirClip(const std::string& nombre, float duracionBlend = -1.0f,
                        bool bucle = true);

    float velocidad() const noexcept { return velocidad_; }
    void setVelocidad(float velocidad) noexcept;

    bool bucle() const noexcept { return bucle_; }
    void setBucle(bool bucle) noexcept { bucle_ = bucle; }

    bool reproduciendo() const noexcept { return reproduciendo_; }
    void setReproduciendo(bool reproduciendo) noexcept {
        reproduciendo_ = reproduciendo;
    }

    float duracionBlend() const noexcept { return duracionBlend_; }
    void setDuracionBlend(float segundos) noexcept;

    float tiempoActual() const noexcept { return tiempoActual_; }
    void reiniciar() noexcept;

    // Matrices finales de skinning (uBones[0..N-1]) evaluadas para el frame.
    const std::vector<glm::mat4>& matricesHuesos() const noexcept {
        return matricesHuesos_;
    }
    bool tienePoseValida() const noexcept { return !matricesHuesos_.empty(); }

    // Evalua las matrices sobre un esqueleto dado sin depender del componente
    // Model (util para pruebas headless o inicializacion explicita).
    void evaluar(const DatosEsqueleto& esqueleto, float deltaTime);

    void onUpdate(GameObject& owner, float deltaTime) override;

protected:
    void serializeComponent(std::ofstream* file) override;
    void deserializeComponent(std::ifstream* file) override;

private:
    int resolverIndiceClip(const DatosEsqueleto& esqueleto,
                           const std::string& nombre) const;

    std::string clipActivo_;
    float velocidad_ = 1.0f;
    bool bucle_ = true;
    bool reproduciendo_ = true;
    float duracionBlend_ = 0.2f;

    // Estado de ejecucion (no se serializa).
    float tiempoActual_ = 0.0f;
    std::string clipAnterior_;
    float tiempoAnterior_ = 0.0f;
    bool bucleAnterior_ = true;
    float tiempoBlend_ = 0.0f;
    float duracionBlendActiva_ = 0.0f;
    std::vector<glm::mat4> matricesHuesos_;
};

#endif // OBJETOS_ANIMADORESQUELETICO_H
