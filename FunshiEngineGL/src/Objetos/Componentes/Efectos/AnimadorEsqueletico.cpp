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
#include "AnimadorEsqueletico.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>

#include "../../../Animacion/EvaluadorEsqueleto.h"
#include "../../../Assets/Mallas/Mesh.h"
#include "../../../Configuracion/EditorConfig.h"
#include "../../GameObject.h"
#include "../Render/Model.h"

namespace {

const char kAnimadorEsqueleticoMagicV1[4] = {'F', 'A', 'S', '1'};
const char kAnimadorEsqueleticoMagicV2[4] = {'F', 'A', 'S', '2'};
constexpr std::size_t kMaxNombreClip = 1024;
constexpr std::size_t kMaxRutaGrafo = 4096;
constexpr float kMaxVelocidad = 100.0f;
constexpr float kMaxBlend = 10.0f;

}  // namespace

AnimadorEsqueletico::AnimadorEsqueletico() = default;

void AnimadorEsqueletico::setClipActivo(const std::string& nombre) {
    if (clipActivo_ == nombre) return;
    clipActivo_ = nombre;
    tiempoActual_ = 0.0f;
    duracionBlendActiva_ = 0.0f;
    tiempoBlend_ = 0.0f;
}

void AnimadorEsqueletico::reproducirClip(const std::string& nombre,
                                         float duracionBlend, bool bucle) {
    const float blend =
        (duracionBlend < 0.0f) ? duracionBlend_ : duracionBlend;
    if (blend > 1e-4f && clipActivo_ != nombre && !matricesHuesos_.empty()) {
        clipAnterior_ = clipActivo_;
        tiempoAnterior_ = tiempoActual_;
        bucleAnterior_ = bucle_;
        duracionBlendActiva_ = blend > kMaxBlend ? kMaxBlend : blend;
        tiempoBlend_ = 0.0f;
    } else {
        duracionBlendActiva_ = 0.0f;
        tiempoBlend_ = 0.0f;
    }
    clipActivo_ = nombre;
    bucle_ = bucle;
    tiempoActual_ = 0.0f;
    reproduciendo_ = true;
}

void AnimadorEsqueletico::setVelocidad(float velocidad) noexcept {
    if (!std::isfinite(velocidad)) return;
    if (velocidad < 0.0f) velocidad = 0.0f;
    if (velocidad > kMaxVelocidad) velocidad = kMaxVelocidad;
    velocidad_ = velocidad;
}

void AnimadorEsqueletico::setDuracionBlend(float segundos) noexcept {
    if (!std::isfinite(segundos)) return;
    if (segundos < 0.0f) segundos = 0.0f;
    if (segundos > kMaxBlend) segundos = kMaxBlend;
    duracionBlend_ = segundos;
}

void AnimadorEsqueletico::reiniciar() noexcept {
    tiempoActual_ = 0.0f;
    clipFinalizado_ = false;
    duracionBlendActiva_ = 0.0f;
    tiempoBlend_ = 0.0f;
}

void AnimadorEsqueletico::setRutaGrafoEstado(const std::string& ruta) {
    rutaGrafoEstado_ = ruta;
    recargarGrafoEstado();
}

void AnimadorEsqueletico::setGrafoEnMemoria(
    std::shared_ptr<const GrafoAnimacion> grafo) {
    grafo_ = std::move(grafo);
    errorGrafo_.clear();
    ultimoEstadoAplicadoId_ = 0;
    clipFinalizado_ = false;
    maquina_.reiniciarConGrafo(grafo_.get());
    aplicarEstadoActual(0.0f);
}

void AnimadorEsqueletico::recargarGrafoEstado() {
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
    aplicarEstadoActual(0.0f);
}

void AnimadorEsqueletico::aplicarEstadoActual(float blendOverride) {
    const EstadoAnimacion* estado = maquina_.estadoActual();
    if (!estado) return;
    ultimoEstadoAplicadoId_ = estado->id;
    clipFinalizado_ = false;
    setVelocidad(estado->velocidad);
    const float blend =
        blendOverride >= 0.0f ? blendOverride : estado->duracionBlend;
    reproducirClip(estado->rutaClip, blend, estado->bucle);
}

int AnimadorEsqueletico::resolverIndiceClip(const DatosEsqueleto& esqueleto,
                                            const std::string& nombre) const {
    if (esqueleto.clips.empty()) return -1;
    if (nombre.empty()) return 0;
    const int idx = esqueleto.buscarClip(nombre);
    return idx >= 0 ? idx : 0;
}

void AnimadorEsqueletico::evaluar(const DatosEsqueleto& esqueleto,
                                  float deltaTime) {
    if (grafo_) {
        if (ultimoEstadoAplicadoId_ != maquina_.estadoActualId()) {
            aplicarEstadoActual(0.0f);
        } else {
            float blend = -1.0f;
            if (maquina_.evaluarTransiciones(clipFinalizado_, &blend)) {
                aplicarEstadoActual(blend);
            }
        }
    }

    if (esqueleto.huesos.empty()) return;

    const int idxActual = resolverIndiceClip(esqueleto, clipActivo_);
    if (reproduciendo_ && deltaTime > 0.0f && velocidad_ > 0.0f) {
        const float dt = deltaTime * velocidad_;
        tiempoActual_ += dt;
        if (idxActual >= 0) {
            const float dur =
                esqueleto.clips[static_cast<std::size_t>(idxActual)]
                    .duracionSegundos();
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
        }
        if (duracionBlendActiva_ > 0.0f) {
            tiempoAnterior_ += dt;
            tiempoBlend_ += deltaTime;
            if (tiempoBlend_ >= duracionBlendActiva_) {
                duracionBlendActiva_ = 0.0f;
                tiempoBlend_ = 0.0f;
            }
        }
    }

    if (duracionBlendActiva_ > 0.0f) {
        const int idxAnterior = resolverIndiceClip(esqueleto, clipAnterior_);
        const float factor = tiempoBlend_ / duracionBlendActiva_;
        EvaluadorEsqueleto::evaluarPoseConBlend(
            esqueleto, idxAnterior, tiempoAnterior_, bucleAnterior_, idxActual,
            tiempoActual_, bucle_, factor, matricesHuesos_);
    } else {
        EvaluadorEsqueleto::evaluarPose(esqueleto, idxActual, tiempoActual_,
                                        bucle_, matricesHuesos_);
    }
}

void AnimadorEsqueletico::onLoaded(GameObject& /*owner*/) {
    if (!rutaGrafoEstado_.empty()) recargarGrafoEstado();
}

void AnimadorEsqueletico::onUpdate(GameObject& owner, float deltaTime) {
    Model* modelo = owner.getComponent<Model>();
    const Mesh* malla = modelo ? modelo->getMesh() : nullptr;
    if (!malla || !malla->hasSkinning() || !malla->esqueleto) return;
    const bool visto = dibujado_;
    dibujado_ = false;
    const float paso =
        ritmo_.paso(visto, deltaTime, ConfigRendimiento::actual().calidad.animacionFueraDeCamara);
    if (paso >= 0.0f) evaluar(*malla->esqueleto, paso);
}

void AnimadorEsqueletico::serializeComponent(std::ofstream* file) {
    if (!file || !file->is_open()) return;
    file->write(kAnimadorEsqueleticoMagicV2,
                sizeof(kAnimadorEsqueleticoMagicV2));
    file->write(reinterpret_cast<const char*>(&velocidad_), sizeof(float));
    file->write(reinterpret_cast<const char*>(&duracionBlend_), sizeof(float));
    const std::uint8_t flags[2] = {
        static_cast<std::uint8_t>(bucle_ ? 1 : 0),
        static_cast<std::uint8_t>(reproduciendo_ ? 1 : 0),
    };
    file->write(reinterpret_cast<const char*>(flags), sizeof(flags));
    const std::uint32_t len = static_cast<std::uint32_t>(clipActivo_.size());
    file->write(reinterpret_cast<const char*>(&len), sizeof(len));
    if (len > 0)
        file->write(clipActivo_.data(), static_cast<std::streamsize>(len));
    const std::string grafoRel = EditorConfig::relativizarRuta(rutaGrafoEstado_);
    const std::uint32_t lenGrafo = static_cast<std::uint32_t>(grafoRel.size());
    file->write(reinterpret_cast<const char*>(&lenGrafo), sizeof(lenGrafo));
    if (lenGrafo > 0)
        file->write(grafoRel.data(), static_cast<std::streamsize>(lenGrafo));
}

void AnimadorEsqueletico::deserializeComponent(std::ifstream* file) {
    if (!file || !file->is_open()) return;

    char magic[4] = {};
    file->read(magic, sizeof(magic));
    const bool leido =
        file->gcount() == static_cast<std::streamsize>(sizeof(magic));
    const bool esV1 =
        leido && std::memcmp(magic, kAnimadorEsqueleticoMagicV1, sizeof(magic)) == 0;
    const bool esV2 =
        leido && std::memcmp(magic, kAnimadorEsqueleticoMagicV2, sizeof(magic)) == 0;
    if (!esV1 && !esV2) {
        file->seekg(-static_cast<std::streamoff>(sizeof(magic)), std::ios::cur);
        return;
    }

    float vel = 1.0f;
    float blend = 0.2f;
    file->read(reinterpret_cast<char*>(&vel), sizeof(float));
    file->read(reinterpret_cast<char*>(&blend), sizeof(float));
    setVelocidad(vel);
    setDuracionBlend(blend);

    std::uint8_t flags[2] = {1, 1};
    file->read(reinterpret_cast<char*>(flags), sizeof(flags));
    bucle_ = flags[0] != 0;
    reproduciendo_ = flags[1] != 0;

    std::uint32_t len = 0;
    file->read(reinterpret_cast<char*>(&len), sizeof(len));
    if (len > kMaxNombreClip) {
        file->seekg(static_cast<std::streamoff>(len), std::ios::cur);
        clipActivo_.clear();
    } else {
        clipActivo_.assign(len, '\0');
        if (len > 0)
            file->read(clipActivo_.data(), static_cast<std::streamsize>(len));
    }

    rutaGrafoEstado_.clear();
    if (esV2) {
        std::uint32_t lenGrafo = 0;
        file->read(reinterpret_cast<char*>(&lenGrafo), sizeof(lenGrafo));
        if (lenGrafo > kMaxRutaGrafo) {
            file->seekg(static_cast<std::streamoff>(lenGrafo), std::ios::cur);
        } else {
            rutaGrafoEstado_.assign(lenGrafo, '\0');
            if (lenGrafo > 0)
                file->read(rutaGrafoEstado_.data(),
                           static_cast<std::streamsize>(lenGrafo));
        }
    }
    ultimoEstadoAplicadoId_ = 0;
    reiniciar();
}
