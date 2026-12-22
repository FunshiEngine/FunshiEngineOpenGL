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
#include "PasadaEfectos.h"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <sstream>

#include "../Escena/RenderTarget.h"
#include "../Shaders/GestorShaders.h"
#include "../Shaders/ShaderSources.h"

namespace Rendering {

PasadaEfectos::PasadaEfectos(Backend::IRenderBackend& backend)
    : backend_(backend) {}

PasadaEfectos::~PasadaEfectos() = default;

bool PasadaEfectos::preparar(int ancho, int alto) {
    if (ancho <= 0 || alto <= 0 || !gestor_ || !backend_.available()) return false;
    if (!escena_) escena_ = std::make_unique<RenderTarget>(backend_);
    escena_->resize(ancho, alto);
    if (escena_->getColorTexture() == Backend::kInvalidHandle) return false;
    escena_->bind();
    backend_.setViewport(0, 0, ancho, alto);
    return true;
}

bool PasadaEfectos::cargar(Archivo& archivo) {
    std::error_code ec;
    archivo.modificado = std::filesystem::last_write_time(archivo.ruta, ec);
    archivo.existe = !ec;
    gestor_->olvidar(archivo.programa);
    std::ifstream entrada(archivo.ruta, std::ios::binary);
    if (!archivo.existe || !entrada) {
        std::cerr << "[efectos] no se encontro el shader '" << archivo.ruta
                  << "'" << std::endl;
        archivo.existe = false;
        return false;
    }
    std::stringstream contenido;
    contenido << entrada.rdbuf();
    // El gestor le resuelve el #include "efecto_comun".
    gestor_->registrarShader(archivo.programa, kEfectoVertexShader, contenido.str());
    return true;
}

std::string PasadaEfectos::programa(const EfectosPantalla::Efecto& efecto) {
    if (!gestor_) return std::string();
    for (const Archivo& a : archivos_)
        if (a.ruta == efecto.archivo) return a.existe ? a.programa : std::string();
    Archivo nuevo;
    nuevo.ruta = efecto.archivo;
    nuevo.programa = "efecto_archivo:" + efecto.archivo;
    const bool leido = cargar(nuevo);
    archivos_.push_back(nuevo);
    return leido ? nuevo.programa : std::string();
}

void PasadaEfectos::revisarArchivos(EfectosPantalla& estado) {
    if (!gestor_ || archivos_.empty()) return;
    const auto ahora = std::chrono::steady_clock::now();
    if (ahora - ultimaRevision_ < std::chrono::milliseconds(500)) return;
    ultimaRevision_ = ahora;
    for (Archivo& a : archivos_) {
        std::error_code ec;
        const auto modificado = std::filesystem::last_write_time(a.ruta, ec);
        const bool existe = !ec;
        if (existe == a.existe && (!existe || modificado == a.modificado)) continue;
        cargar(a);
        estado.quitarFallo(a.ruta);
    }
}

void PasadaEfectos::aplicar(EfectosPantalla& estado, RenderTarget* destino,
                            int ancho, int alto) {
    const auto activos = estado.activos();
    Backend::Handle origen = escena_ ? escena_->getColorTexture()
                                     : Backend::kInvalidHandle;

    backend_.setDepthTestEnabled(false);
    backend_.setDepthMask(false);
    backend_.setBlendEnabled(false);

    // Los que se pueden dibujar (los que no compilan se marcan y se saltan).
    std::vector<std::pair<const EfectosPantalla::Efecto*,
                          std::shared_ptr<ShaderProgram>>> cadena;
    for (const EfectosPantalla::Efecto* efecto : activos) {
        const std::string nombre = programa(*efecto);
        std::shared_ptr<ShaderProgram> shader;
        if (!nombre.empty()) {
            try {
                shader = gestor_->obtener(nombre);
            } catch (const std::exception& error) {
                std::cerr << "[efectos] el efecto '" << efecto->nombre
                          << "' no compila: " << error.what() << std::endl;
            }
        }
        if (!shader || !shader->isValid()) {
            estado.marcarFallo(efecto->nombre);
            continue;
        }
        cadena.emplace_back(efecto, std::move(shader));
    }

    // Sin nada que aplicar se copia la escena tal cual (efecto de paso).
    bool copiaSimple = cadena.empty();
    std::shared_ptr<ShaderProgram> copia;
    if (copiaSimple) {
        try {
            copia = gestor_->obtener("efecto_paso");
        } catch (const std::exception&) {
        }
    }

    const std::size_t pasos = copiaSimple ? 1 : cadena.size();
    for (std::size_t i = 0; i < pasos; ++i) {
        const bool ultimo = (i + 1 == pasos);
        if (ultimo) {
            if (destino) destino->bind();
            else backend_.bindDefaultFramebuffer();
        } else {
            auto& siguiente = intermedia_[i % 2];
            if (!siguiente) siguiente = std::make_unique<RenderTarget>(backend_);
            siguiente->resize(ancho, alto);
            siguiente->bind();
        }
        backend_.setViewport(0, 0, ancho, alto);

        ShaderProgram* shader = copiaSimple ? copia.get() : cadena[i].second.get();
        if (!shader) break;
        shader->use();
        backend_.bindTexture2D(origen, 0);
        shader->setInt("uEscena", 0);
        // El fragment lo lee como uResolucion (= uTamanoPantalla.xy).
        shader->setVec3("uTamanoPantalla",
                        glm::vec3(static_cast<float>(ancho),
                                  static_cast<float>(alto), 0.0f));
        shader->setFloat("uTiempo", estado.tiempo());
        if (copiaSimple) {
            shader->setFloat("uIntensidad", 0.0f);
            shader->setFloat("uTiempoEfecto", 0.0f);
            const float cero[4] = {0.0f, 0.0f, 0.0f, 0.0f};
            shader->setVec4("uParametros", cero);
        } else {
            const EfectosPantalla::Efecto& efecto = *cadena[i].first;
            shader->setFloat("uIntensidad", efecto.intensidad);
            shader->setFloat("uTiempoEfecto", efecto.tiempoEfecto);
            shader->setVec4("uParametros", efecto.parametros);
        }
        backend_.drawFullscreenTriangle();

        if (!ultimo) origen = intermedia_[i % 2]->getColorTexture();
    }

    ShaderProgram::unbind(backend_);
    backend_.setDepthMask(true);
    backend_.setDepthTestEnabled(true);
}

void PasadaEfectos::destruir() {
    escena_.reset();
    intermedia_[0].reset();
    intermedia_[1].reset();
    if (gestor_)
        for (const Archivo& a : archivos_) gestor_->olvidar(a.programa);
    archivos_.clear();
}

}  // namespace Rendering
