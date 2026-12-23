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

#include "../../Assets/Imagenes/Image.h"
#include "../../Assets/Imagenes/TextureManager.h"
#include "../Escena/RenderTarget.h"
#include "../Shaders/GestorShaders.h"
#include "../Shaders/ShaderSources.h"
#include "../Texturas/TextureGL.h"

namespace Rendering {

using funshi::escena::ParametroEfecto;

struct PasadaEfectos::Paso {
    std::shared_ptr<ShaderProgram> shader;
    float intensidad = 0.0f;
    float tiempoEfecto = 0.0f;
    const float* parametros = nullptr;
    const std::vector<ParametroEfecto>* uniformes = nullptr;
};

PasadaEfectos::PasadaEfectos(Backend::IRenderBackend& backend)
    : backend_(backend) {}

PasadaEfectos::~PasadaEfectos() = default;

bool PasadaEfectos::hayQueDibujar(const EfectosPantalla& estado,
                                  const std::vector<EfectoResuelto>& componentes) {
    return !componentes.empty() || estado.hayActivos();
}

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
    archivo.fallo = false;
    archivo.error.clear();
    gestor_->olvidar(archivo.programa);
    std::ifstream entrada(archivo.ruta, std::ios::binary);
    if (!archivo.existe || !entrada) {
        std::cerr << "[efectos] no se encontro el shader '" << archivo.ruta
                  << "'" << std::endl;
        archivo.existe = false;
        archivo.error = "no se encontro el archivo";
        return false;
    }
    std::stringstream contenido;
    contenido << entrada.rdbuf();
    // El gestor le resuelve el #include "efecto_comun".
    gestor_->registrarShader(archivo.programa, kEfectoVertexShader, contenido.str());
    return true;
}

PasadaEfectos::Archivo* PasadaEfectos::archivo(const std::string& ruta) {
    if (!gestor_ || ruta.empty()) return nullptr;
    for (Archivo& a : archivos_)
        if (a.ruta == ruta) return &a;
    Archivo nuevo;
    nuevo.ruta = ruta;
    nuevo.programa = "efecto_archivo:" + ruta;
    cargar(nuevo);
    archivos_.push_back(nuevo);
    return &archivos_.back();
}

std::string PasadaEfectos::errorDe(const std::string& ruta) const {
    for (const Archivo& a : archivos_)
        if (a.ruta == ruta) return a.error;
    return std::string();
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

TextureGL* PasadaEfectos::textura(const std::string& ruta) {
    if (ruta.empty() || !texturas_) return nullptr;
    if (texturas_->version() != versionTexturas_) {
        gpuTexturas_.clear();
        texturasFallidas_.clear();
        versionTexturas_ = texturas_->version();
    }
    if (texturasFallidas_.count(ruta) != 0) return nullptr;
    auto it = gpuTexturas_.find(ruta);
    if (it != gpuTexturas_.end()) return it->second.get();
    try {
        std::shared_ptr<const Image> imagen = texturas_->getTexture(ruta);
        auto gpu = std::make_unique<TextureGL>(backend_);
        gpu->upload(*imagen, Backend::TextureFilter::Linear, true);
        return gpuTexturas_.emplace(ruta, std::move(gpu)).first->second.get();
    } catch (const std::exception& e) {
        texturasFallidas_.insert(ruta);  // no reintentar cada frame
        std::cerr << "[efectos] textura '" << ruta << "': " << e.what() << std::endl;
        return nullptr;
    }
}

void PasadaEfectos::aplicar(EfectosPantalla& estado,
                            const std::vector<EfectoResuelto>& componentes,
                            RenderTarget* destino, int ancho, int alto) {
    Backend::Handle origen = escena_ ? escena_->getColorTexture()
                                     : Backend::kInvalidHandle;

    backend_.setDepthTestEnabled(false);
    backend_.setDepthMask(false);
    backend_.setBlendEnabled(false);

    // Programa de un fragment: los que no compilan se marcan y se saltan.
    auto programaDe = [this](const std::string& ruta) -> std::shared_ptr<ShaderProgram> {
        Archivo* a = archivo(ruta);
        if (!a || !a->existe || a->fallo) return nullptr;
        std::shared_ptr<ShaderProgram> shader;
        try {
            shader = gestor_->obtener(a->programa);
        } catch (const std::exception& error) {
            a->error = error.what();
            std::cerr << "[efectos] '" << ruta << "' no compila: " << error.what()
                      << std::endl;
        }
        if (!shader || !shader->isValid()) {
            a->fallo = true;
            if (a->error.empty()) a->error = "no compila";
            return nullptr;
        }
        return shader;
    };

    static const float kCero[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    std::vector<Paso> cadena;
    for (const EfectoResuelto& efecto : componentes) {
        Paso paso;
        paso.shader = programaDe(efecto.archivo);
        if (!paso.shader) continue;
        paso.intensidad = efecto.intensidad;
        paso.tiempoEfecto = efecto.tiempoEfecto;
        paso.parametros = kCero;
        paso.uniformes = efecto.uniformes;
        cadena.push_back(std::move(paso));
    }
    for (const EfectosPantalla::Efecto* efecto : estado.activos()) {
        Paso paso;
        paso.shader = programaDe(efecto->archivo);
        if (!paso.shader) {
            estado.marcarFallo(efecto->nombre);
            continue;
        }
        paso.intensidad = efecto->intensidad;
        paso.tiempoEfecto = efecto->tiempoEfecto;
        paso.parametros = efecto->parametros;
        cadena.push_back(std::move(paso));
    }

    // Sin nada que aplicar se copia la escena tal cual (efecto de paso).
    if (cadena.empty()) {
        Paso copia;
        try {
            copia.shader = gestor_->obtener("efecto_paso");
        } catch (const std::exception&) {
        }
        copia.parametros = kCero;
        cadena.push_back(std::move(copia));
    }

    for (std::size_t i = 0; i < cadena.size(); ++i) {
        const bool ultimo = (i + 1 == cadena.size());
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

        const Paso& paso = cadena[i];
        ShaderProgram* shader = paso.shader.get();
        if (!shader) break;
        shader->use();
        backend_.bindTexture2D(origen, 0);
        shader->setInt("uEscena", 0);
        shader->setVec2("uResolucion", static_cast<float>(ancho),
                        static_cast<float>(alto));
        shader->setFloat("uTiempo", estado.tiempo());
        shader->setFloat("uIntensidad", paso.intensidad);
        shader->setFloat("uTiempoEfecto", paso.tiempoEfecto);
        shader->setVec4("uParametros", paso.parametros);

        // Uniforms con nombre del componente; las texturas desde la unidad 1.
        int unidad = 1;
        if (paso.uniformes) {
            for (const ParametroEfecto& p : *paso.uniformes) {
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
                    if (unidad < 16) {
                        if (TextureGL* t = textura(p.ruta)) {
                            t->bindUnit(unidad);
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
        for (int u = 1; u < unidad; ++u) backend_.bindTexture2D(Backend::kInvalidHandle, u);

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
    gpuTexturas_.clear();
    texturasFallidas_.clear();
    if (gestor_)
        for (const Archivo& a : archivos_) gestor_->olvidar(a.programa);
    archivos_.clear();
}

}  // namespace Rendering
