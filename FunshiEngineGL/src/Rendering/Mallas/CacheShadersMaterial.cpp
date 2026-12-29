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
#include "CacheShadersMaterial.h"

#include <cstdint>
#include <fstream>
#include <iostream>
#include <sstream>
#include <system_error>

#include "../../Diagnosticos/RegistroDiagnosticos.h"
#include "../Shaders/GestorShaders.h"
#include "../Shaders/ShaderMalla.h"
#include "../Shaders/ShaderProgram.h"

namespace Rendering {

namespace {

std::uint64_t hashFnv1a(const std::string& texto) noexcept {
    std::uint64_t h = 1469598103934665603ull;
    for (unsigned char c : texto) {
        h ^= static_cast<std::uint64_t>(c);
        h *= 1099511628211ull;
    }
    return h;
}

bool leerArchivoTexto(const std::string& ruta, std::string& salida) {
    std::ifstream in(ruta, std::ios::binary);
    if (!in) return false;
    std::ostringstream ss;
    ss << in.rdbuf();
    salida = ss.str();
    return !salida.empty();
}

}  // namespace

void CacheShadersMaterial::setGestorShaders(GestorShaders* gestor) noexcept {
    if (gestor_ != gestor) {
        gestor_ = gestor;
        entradas_.clear();
    }
}

void CacheShadersMaterial::limpiar() {
    if (gestor_) {
        for (const auto& par : entradas_) {
            gestor_->olvidar(par.second.nombrePrograma);
        }
    }
    entradas_.clear();
}

std::string CacheShadersMaterial::claveDe(const std::string& rutaVertex,
                                          const std::string& rutaFragment) {
    return rutaVertex + "\n" + rutaFragment;
}

bool CacheShadersMaterial::archivoCambio(
    const std::string& ruta, bool& existia,
    std::filesystem::file_time_type& mtime) const {
    if (ruta.empty()) return false;
    std::error_code ec;
    const bool existeAhora = std::filesystem::is_regular_file(ruta, ec) && !ec;
    if (existeAhora != existia) {
        existia = existeAhora;
        mtime = existeAhora ? std::filesystem::last_write_time(ruta, ec)
                            : std::filesystem::file_time_type{};
        return true;
    }
    if (!existeAhora) return false;
    const auto ahora = std::filesystem::last_write_time(ruta, ec);
    if (ec) return false;
    if (ahora != mtime) {
        mtime = ahora;
        return true;
    }
    return false;
}

void CacheShadersMaterial::compilar(const std::string& rutaVertex,
                                    const std::string& rutaFragment,
                                    Entrada& entrada) {
    entrada.programa.reset();
    entrada.fallo = false;
    entrada.error.clear();

    if (!gestor_) {
        entrada.fallo = true;
        entrada.error = "sin gestor de shaders";
        return;
    }

    std::string fuenteVert = kDefaultVertexShader;
    if (!rutaVertex.empty()) {
        if (!leerArchivoTexto(rutaVertex, fuenteVert)) {
            entrada.fallo = true;
            entrada.error = "no se pudo leer vertex shader: " + rutaVertex;
            std::cerr << "[ShaderMaterial] " << entrada.error << '\n';
            return;
        }
    }
    std::string fuenteFrag = kDefaultFragmentShader;
    if (!rutaFragment.empty()) {
        if (!leerArchivoTexto(rutaFragment, fuenteFrag)) {
            entrada.fallo = true;
            entrada.error = "no se pudo leer fragment shader: " + rutaFragment;
            std::cerr << "[ShaderMaterial] " << entrada.error << '\n';
            return;
        }
    }

    try {
        gestor_->olvidar(entrada.nombrePrograma);
        gestor_->registrarShader(entrada.nombrePrograma, std::move(fuenteVert),
                                 std::move(fuenteFrag));
        entrada.programa = gestor_->obtener(entrada.nombrePrograma);
    } catch (const std::exception& e) {
        entrada.fallo = true;
        entrada.error = e.what();
        entrada.programa.reset();
        registrarExcepcionDiagnostica("Rendering/CacheShadersMaterial", e,
                                      NivelDiagnostico::Advertencia,
                                      entrada.nombrePrograma);
        std::cerr << "[ShaderMaterial] Error compilando '" << rutaFragment
                  << "' / '" << rutaVertex << "': " << e.what() << '\n';
    }
}

std::shared_ptr<ShaderProgram> CacheShadersMaterial::obtener(
    const std::string& rutaVertex, const std::string& rutaFragment) {
    if (!gestor_ || (rutaVertex.empty() && rutaFragment.empty())) return nullptr;

    const std::string clave = claveDe(rutaVertex, rutaFragment);
    auto it = entradas_.find(clave);
    if (it == entradas_.end()) {
        Entrada nueva;
        nueva.nombrePrograma =
            "mat_custom_" + std::to_string(hashFnv1a(clave));
        std::error_code ec;
        if (!rutaVertex.empty() && std::filesystem::is_regular_file(rutaVertex, ec) && !ec) {
            nueva.tieneVert = true;
            nueva.mtimeVert = std::filesystem::last_write_time(rutaVertex, ec);
        }
        ec.clear();
        if (!rutaFragment.empty() && std::filesystem::is_regular_file(rutaFragment, ec) && !ec) {
            nueva.tieneFrag = true;
            nueva.mtimeFrag = std::filesystem::last_write_time(rutaFragment, ec);
        }
        compilar(rutaVertex, rutaFragment, nueva);
        auto res = entradas_.emplace(clave, std::move(nueva));
        return res.first->second.programa;
    }

    // Recarga en caliente: revisar cambios en disco como maximo cada 500 ms.
    const auto ahora = std::chrono::steady_clock::now();
    if (ahora - ultimaRevision_ >= std::chrono::milliseconds(500)) {
        ultimaRevision_ = ahora;
        bool cambio = archivoCambio(rutaVertex, it->second.tieneVert, it->second.mtimeVert);
        cambio |= archivoCambio(rutaFragment, it->second.tieneFrag, it->second.mtimeFrag);
        if (cambio) {
            compilar(rutaVertex, rutaFragment, it->second);
        }
    }
    return it->second.fallo ? nullptr : it->second.programa;
}

std::string CacheShadersMaterial::ultimoError(
    const std::string& rutaVertex, const std::string& rutaFragment) const {
    const auto it = entradas_.find(claveDe(rutaVertex, rutaFragment));
    if (it == entradas_.end()) return {};
    return it->second.error;
}

}  // namespace Rendering
