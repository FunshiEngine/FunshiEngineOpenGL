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
#include "AnimadorTransform.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>

#include "../../../Configuracion/EditorConfig.h"
#include "../../GameObject.h"
#include "../Escena/Transform.h"
#include "../RigidBody/RigidBody.h"

namespace {

// Marcadores binarios del payload de AnimadorTransform (v1 y v2 con grafo).
const char kAnimadorTransformMagicV1[4] = {'F', 'A', '3', '1'};
const char kAnimadorTransformMagicV2[4] = {'F', 'A', '3', '2'};
constexpr std::size_t kMaxRutaClip = 4096;
constexpr float kMaxVelocidad = 100.0f;

void escribirPath(std::ofstream* file, const std::string& path) {
    const std::uint32_t len = static_cast<std::uint32_t>(path.size());
    file->write(reinterpret_cast<const char*>(&len), sizeof(len));
    file->write(path.data(), static_cast<std::streamsize>(len));
}

void leerPath(std::ifstream* file, std::string& path) {
    std::uint32_t len = 0;
    file->read(reinterpret_cast<char*>(&len), sizeof(len));
    if (len > kMaxRutaClip) {
        file->seekg(static_cast<std::streamoff>(len), std::ios::cur);
        path.clear();
        return;
    }
    path.assign(len, '\0');
    if (len > 0) file->read(path.data(), static_cast<std::streamsize>(len));
}

}  // namespace

AnimadorTransform::AnimadorTransform() = default;

void AnimadorTransform::setRutaClip(const std::string& ruta) {
    rutaClip_ = ruta;
    tiempoActual_ = 0.0f;
    clipFinalizado_ = false;
    recargarClip();
}

void AnimadorTransform::setRutaGrafoEstado(const std::string& ruta) {
    rutaGrafoEstado_ = ruta;
    recargarGrafoEstado();
}

void AnimadorTransform::setGrafoEnMemoria(
    std::shared_ptr<const GrafoAnimacion> grafo) {
    grafo_ = std::move(grafo);
    errorGrafo_.clear();
    ultimoEstadoAplicadoId_ = 0;
    clipFinalizado_ = false;
    maquina_.reiniciarConGrafo(grafo_.get());
    aplicarEstadoActual();
}

void AnimadorTransform::recargarGrafoEstado() {
    grafo_.reset();
    errorGrafo_.clear();
    ultimoEstadoAplicadoId_ = 0;
    clipFinalizado_ = false;
    if (rutaGrafoEstado_.empty()) {
        maquina_.reiniciarConGrafo(nullptr);
        return;
    }
    auto cargado = std::make_shared<GrafoAnimacion>();
    std::string error;
    if (!cargarGrafoAnimacionDesdeJson(
            EditorConfig::absolutizarRuta(rutaGrafoEstado_), *cargado, error)) {
        errorGrafo_ = error;
        maquina_.reiniciarConGrafo(nullptr);
        return;
    }
    grafo_ = cargado;
    maquina_.reiniciarConGrafo(grafo_.get());
    aplicarEstadoActual();
}

void AnimadorTransform::aplicarEstadoActual() {
    const EstadoAnimacion* estado = maquina_.estadoActual();
    if (!estado) return;
    ultimoEstadoAplicadoId_ = estado->id;
    setVelocidad(estado->velocidad);
    bucle_ = estado->bucle;
    reproduciendo_ = true;
    clipFinalizado_ = false;
    tiempoActual_ = 0.0f;
    if (!estado->rutaClip.empty() && estado->rutaClip != rutaClip_) {
        rutaClip_ = estado->rutaClip;
        recargarClip();
    } else if (!estado->rutaClip.empty() && !clip_) {
        recargarClip();
    }
}

void AnimadorTransform::setClipEnMemoria(
    std::shared_ptr<const ClipAnimacion> clip) {
    clip_ = std::move(clip);
    errorClip_.clear();
    tiempoActual_ = 0.0f;
    if (clip_) bucle_ = clip_->bucle;
}

void AnimadorTransform::setVelocidad(float velocidad) noexcept {
    if (!std::isfinite(velocidad)) return;
    if (velocidad < 0.0f) velocidad = 0.0f;
    if (velocidad > kMaxVelocidad) velocidad = kMaxVelocidad;
    velocidad_ = velocidad;
}

void AnimadorTransform::setTiempoActual(float tiempo) noexcept {
    if (!std::isfinite(tiempo) || tiempo < 0.0f) tiempo = 0.0f;
    const float dur = duracion();
    if (dur > 0.0f && tiempo > dur) tiempo = dur;
    tiempoActual_ = tiempo;
}

void AnimadorTransform::recargarClip() {
    clip_.reset();
    errorClip_.clear();
    if (rutaClip_.empty()) return;
    auto cargado = std::make_shared<ClipAnimacion>();
    std::string error;
    if (!cargarClipDesdeJson(EditorConfig::absolutizarRuta(rutaClip_), *cargado,
                             error)) {
        errorClip_ = error;
        return;
    }
    clip_ = cargado;
}

void AnimadorTransform::aplicarPoseActual(GameObject& owner) const {
    if (!clip_ || clip_->keyframes.empty()) return;
    Transform* transform = owner.getComponent<Transform>();
    if (!transform) return;

    const PoseAnimacion pose = clip_->evaluar(tiempoActual_);
    if (pose.tienePosicion) {
        transform->setTranslatef(pose.posicion[0], pose.posicion[1],
                                 pose.posicion[2]);
    }
    if (pose.tieneRotacion) {
        transform->setRotatef(pose.rotacion[0], pose.rotacion[1],
                              pose.rotacion[2], pose.rotacion[3]);
    }
    if (pose.tieneEscala) {
        transform->setScalef(pose.escala[0], pose.escala[1], pose.escala[2]);
    }
    if (pose.tienePosicion || pose.tieneRotacion) {
        if (RigidBody* body = owner.getComponent<RigidBody>())
            body->syncGameObjectToPhysics(false);
    }
}

void AnimadorTransform::onUpdate(GameObject& owner, float deltaTime) {
    if (grafo_) {
        if (ultimoEstadoAplicadoId_ != maquina_.estadoActualId()) {
            aplicarEstadoActual();
        } else if (maquina_.evaluarTransiciones(clipFinalizado_)) {
            aplicarEstadoActual();
        }
    }
    if (!reproduciendo_ || !clip_ || clip_->keyframes.empty()) return;
    if (deltaTime <= 0.0f || velocidad_ <= 0.0f) return;

    tiempoActual_ += deltaTime * velocidad_;
    const float dur = clip_->duracion();
    if (dur > 0.0f) {
        if (bucle_) {
            tiempoActual_ = std::fmod(tiempoActual_, dur);
            if (tiempoActual_ < 0.0f) tiempoActual_ += dur;
        } else if (tiempoActual_ >= dur) {
            tiempoActual_ = dur;
            reproduciendo_ = false;
            clipFinalizado_ = true;
        }
    }
    aplicarPoseActual(owner);
}

void AnimadorTransform::serializeComponent(std::ofstream* file) {
    if (!file || !file->is_open()) return;
    file->write(kAnimadorTransformMagicV2, sizeof(kAnimadorTransformMagicV2));
    file->write(reinterpret_cast<const char*>(&velocidad_), sizeof(float));
    const std::uint8_t flags[2] = {
        static_cast<std::uint8_t>(bucle_ ? 1 : 0),
        static_cast<std::uint8_t>(reproduciendo_ ? 1 : 0),
    };
    file->write(reinterpret_cast<const char*>(flags), sizeof(flags));
    escribirPath(file, EditorConfig::relativizarRuta(rutaClip_));
    escribirPath(file, EditorConfig::relativizarRuta(rutaGrafoEstado_));
}

void AnimadorTransform::deserializeComponent(std::ifstream* file) {
    if (!file || !file->is_open()) return;

    char magic[4] = {};
    file->read(magic, sizeof(magic));
    const bool leido =
        file->gcount() == static_cast<std::streamsize>(sizeof(magic));
    const bool esV1 =
        leido && std::memcmp(magic, kAnimadorTransformMagicV1, sizeof(magic)) == 0;
    const bool esV2 =
        leido && std::memcmp(magic, kAnimadorTransformMagicV2, sizeof(magic)) == 0;
    if (!esV1 && !esV2) {
        file->seekg(-static_cast<std::streamoff>(sizeof(magic)), std::ios::cur);
        return;
    }

    float vel = 1.0f;
    file->read(reinterpret_cast<char*>(&vel), sizeof(float));
    setVelocidad(vel);

    std::uint8_t flags[2] = {1, 1};
    file->read(reinterpret_cast<char*>(flags), sizeof(flags));
    bucle_ = flags[0] != 0;
    reproduciendo_ = flags[1] != 0;

    leerPath(file, rutaClip_);
    rutaGrafoEstado_.clear();
    if (esV2) leerPath(file, rutaGrafoEstado_);
    tiempoActual_ = 0.0f;
    clipFinalizado_ = false;
    ultimoEstadoAplicadoId_ = 0;
}

void AnimadorTransform::onLoaded(GameObject& /*owner*/) {
    if (!rutaGrafoEstado_.empty()) {
        recargarGrafoEstado();
    } else {
        recargarClip();
    }
}
