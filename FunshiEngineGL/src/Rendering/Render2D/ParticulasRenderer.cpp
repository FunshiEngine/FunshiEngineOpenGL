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
#include "ParticulasRenderer.h"

#include "../../Assets/Imagenes/TextureManager.h"
#include "../../Configuracion/EditorConfig.h"
#include "../Shaders/GestorShaders.h"
#include "../Shaders/ShaderProgram.h"
#include "../Texturas/TextureGL.h"

#include <algorithm>
#include <exception>
#include <iostream>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

namespace Rendering {

bool ParticulasRenderer::inicializar() {
    if (shader_) return true;
    if (!backend_ || !gestorShaders_) return false;
    try {
        shader_ = gestorShaders_->obtener("particulas");
    } catch (const std::exception& excepcion) {
        std::cerr << "[particulas] no se pudo obtener el shader: "
                  << excepcion.what() << std::endl;
        shader_.reset();
        return false;
    }
    return true;
}

bool ParticulasRenderer::enlazarTextura(const PerfilParticula* perfil,
                                        const std::string& texturaOverride) {
    const std::string& guardada = !texturaOverride.empty() ? texturaOverride
                                                            : (perfil ? perfil->textura : std::string());
    if (guardada.empty()) return false;
    // El perfil y el emisor guardan la ruta relativa a la carpeta de assets
    // del proyecto (como los materiales): sin resolverla, el cargador la
    // buscaba en la carpeta de trabajo y la textura nunca aparecia.
    const std::string ruta = EditorConfig::absolutizarRuta(guardada);
    if (!textureManager_) return false;
    if (std::find(texturasFallidas_.begin(), texturasFallidas_.end(),
                  ruta) != texturasFallidas_.end())
        return false;
    try {
        std::shared_ptr<const Image> imagen = textureManager_->getTexture(ruta);
        const auto it = texturas_.find(imagen.get());
        if (it == texturas_.end()) {
            if (!backend_) return false;
            auto gpu = std::make_unique<TextureGL>(*backend_);
            // Con mipmaps: una particula suele verse mucho mas chica que su
            // textura, y sin ellos la imagen se reduce a saltos y titila.
            // Borde fijo para que un atlas no tome color del lado opuesto.
            gpu->upload(*imagen, Backend::TextureFilter::Linear, true, true);
            texturas_.emplace(imagen.get(), std::move(gpu));
        }
        texturas_.at(imagen.get())->bindUnit(0);
        shader_->setInt("uTexture", 0);
        return true;
    } catch (const std::exception& excepcion) {
        // La textura que falla no se reintenta cada frame: quedaria el log
        // lleno del mismo error.
        texturasFallidas_.push_back(ruta);
        std::cerr << "[particulas] no se pudo cargar la textura '"
                  << ruta << "': " << excepcion.what() << std::endl;
        return false;
    }
}

void ParticulasRenderer::dibujar(const SistemaParticulas& sistema,
                                 const float view[16], const float projection[16]) {
    if (sistema.particulas().empty()) return;
    if (!inicializar()) return;

    // Agrupar por (perfil, textura propia): las particulas de un perfil
    // comparten textura a menos que su emisor tenga una propia. La clave por
    // particula son sus indices en las tablas del sistema; los grupos se
    // ordenan despues por la direccion del perfil y la ruta.
    grupoDeClave_.clear();
    std::size_t cantidadGrupos = 0;
    for (const Particula& particula : sistema.particulas()) {
        const std::uint64_t clave =
            (static_cast<std::uint64_t>(particula.indicePerfil) << 32u) |
            static_cast<std::uint64_t>(particula.idTexturaOverride);
        auto it = grupoDeClave_.find(clave);
        if (it == grupoDeClave_.end()) {
            if (grupos_.size() <= cantidadGrupos) grupos_.emplace_back();
            Grupo& nuevo = grupos_[cantidadGrupos];
            nuevo.perfil = sistema.perfil(particula.indicePerfil);
            nuevo.texturaOverride = &sistema.texturaOverride(particula.idTexturaOverride);
            nuevo.particulas.clear();
            it = grupoDeClave_.emplace(clave, cantidadGrupos++).first;
        }
        grupos_[it->second].particulas.push_back(&particula);
    }
    ordenGrupos_.resize(cantidadGrupos);
    for (std::size_t i = 0; i < cantidadGrupos; ++i) ordenGrupos_[i] = i;
    std::sort(ordenGrupos_.begin(), ordenGrupos_.end(), [this](std::size_t a, std::size_t b) {
        return grupoAntes(grupos_[a].perfil, *grupos_[a].texturaOverride, grupos_[b].perfil,
                          *grupos_[b].texturaOverride);
    });

    // Ejes derecha y arriba de la camara en espacio mundo (filas 0 y 1 de la
    // matriz de vista en orden column-major) para billboarding 3D real.
    const float cameraRight[3] = {view[0], view[4], view[8]};
    const float cameraUp[3] = {view[1], view[5], view[9]};

    const float uvRect[4] = {0.0f, 0.0f, 1.0f, 1.0f};
    // Primero los efectos con mezcla alfa (humo, sangre) y despues los
    // aditivos (fuego, chispas): asi el brillo queda encima del humo.
    for (int pasada = 0; pasada < 2; ++pasada) {
    const bool aditivas = pasada == 1;
    for (std::size_t indiceGrupo : ordenGrupos_) {
        Grupo& grupo = grupos_[indiceGrupo];
        const PerfilParticula* perfil = grupo.perfil;
        const std::string& texturaOverride = *grupo.texturaOverride;
        if ((perfil && perfil->aditiva) != aditivas) continue;
        std::vector<const Particula*>& lista = grupo.particulas;
        if (!aditivas) {
            // Con mezcla alfa el orden importa: de la mas lejana a la mas
            // cercana a la camara (z de vista mas negativo primero).
            std::sort(lista.begin(), lista.end(),
                      [&view](const Particula* a, const Particula* b) {
                          const float za = view[2] * a->posicion[0] + view[6] * a->posicion[1] +
                                           view[10] * a->posicion[2];
                          const float zb = view[2] * b->posicion[0] + view[6] * b->posicion[1] +
                                           view[10] * b->posicion[2];
                          return za < zb;
                      });
        }
        builder_.limpiar();
        const bool conAtlas = perfil && perfil->cuadros() > 1;
        for (const Particula* particula : lista) {
            if (conAtlas) {
                float uv[4];
                perfil->regionCuadro(
                    perfil->cuadroEn(particula->fraccionVida(),
                                     particula->vidaMaxima - particula->vida,
                                     particula->cuadroInicial),
                    uv);
                builder_.agregarParticula(*particula, uv, cameraRight, cameraUp);
            } else {
                builder_.agregarParticula(*particula, uvRect, cameraRight, cameraUp);
            }
        }
        if (builder_.vacio()) continue;

        Lote& lote = lotes_[perfil];
        if (lote.handle == Backend::kInvalidHandle) {
            lote.handle = backend_->createParticulasBatch(
                builder_.vertices(), builder_.cantidadVertices());
            if (lote.handle == Backend::kInvalidHandle) continue;
        } else {
            backend_->updateParticulasBatch(lote.handle, builder_.vertices(),
                                            builder_.cantidadVertices());
        }
        lote.vertices = builder_.cantidadVertices();

        shader_->use();
        shader_->setMat4("uView", glm::make_mat4(view));
        shader_->setMat4("uProjection", glm::make_mat4(projection));
        const bool conTextura = enlazarTextura(perfil, texturaOverride);
        shader_->setInt("uUseTexture", conTextura ? 1 : 0);

        backend_->setBlendMode(aditivas ? Backend::BlendMode::Additive
                                        : Backend::BlendMode::Alpha);
        backend_->setBlendEnabled(true);
        backend_->setDepthMask(false);
        backend_->drawParticulasBatch(lote.handle,
                                      static_cast<unsigned int>(lote.vertices));
        backend_->setDepthMask(true);
        backend_->setBlendEnabled(false);
        backend_->setBlendMode(Backend::BlendMode::Alpha);
        ShaderProgram::unbind(*backend_);
    }
    }
}

bool ParticulasRenderer::grupoAntes(const PerfilParticula* perfilA, const std::string& rutaA,
                                    const PerfilParticula* perfilB, const std::string& rutaB) {
    // Mismo orden que el par (perfil, ruta) comparado con operator<.
    if (perfilA != perfilB) return perfilA < perfilB;
    return rutaA < rutaB;
}

ParticulasRenderer::ParticulasRenderer() = default;

ParticulasRenderer::~ParticulasRenderer() {
    destruir();
}

void ParticulasRenderer::limpiarEscena() {
    if (backend_) {
        for (auto& par : lotes_) {
            if (par.second.handle != Backend::kInvalidHandle)
                backend_->destroyParticulasBatch(par.second.handle);
        }
    }
    lotes_.clear();
    texturas_.clear();
    texturasFallidas_.clear();
    grupos_.clear();
    grupoDeClave_.clear();
    ordenGrupos_.clear();
}

void ParticulasRenderer::destruir() {
    limpiarEscena();
    shader_.reset();
}

}  // namespace Rendering
