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
#ifndef RENDERING_CACHE_SHADERS_MATERIAL_H
#define RENDERING_CACHE_SHADERS_MATERIAL_H

#include <chrono>
#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>

class ShaderProgram;

namespace Rendering {

class GestorShaders;

// Cache de programas GLSL personalizados por material (.frag y .vert opcional).
// Lee los archivos del proyecto, los registra en GestorShaders (con soporte de
// #include "iluminacion"), vigila cambios en disco cada 0.5 s para recarga en
// caliente y recuerda errores de compilacion para no reintentar cada cuadro.
// Ante cualquier fallo devuelve nullptr para que MeshRenderer caiga a "malla".
class CacheShadersMaterial {
public:
    void setGestorShaders(GestorShaders* gestor) noexcept;

    // Resuelve el programa para (rutaVertex, rutaFragment). Si rutaVertex esta
    // vacia usa kDefaultVertexShader; si rutaFragment esta vacia usa
    // kDefaultFragmentShader. Si ambas estan vacias devuelve nullptr.
    std::shared_ptr<ShaderProgram> obtener(const std::string& rutaVertex,
                                           const std::string& rutaFragment);

    // Ultimo mensaje de error para una combinacion (vacio si compilo o no se intento).
    std::string ultimoError(const std::string& rutaVertex,
                            const std::string& rutaFragment) const;

    void limpiar();

private:
    struct Entrada {
        std::string nombrePrograma;
        std::filesystem::file_time_type mtimeVert{};
        std::filesystem::file_time_type mtimeFrag{};
        bool tieneVert = false;
        bool tieneFrag = false;
        bool fallo = false;
        std::string error;
        std::shared_ptr<ShaderProgram> programa;
    };

    static std::string claveDe(const std::string& rutaVertex,
                               const std::string& rutaFragment);
    bool archivoCambio(const std::string& ruta, bool& existia,
                       std::filesystem::file_time_type& mtime) const;
    void compilar(const std::string& rutaVertex, const std::string& rutaFragment,
                  Entrada& entrada);

    GestorShaders* gestor_ = nullptr;
    std::unordered_map<std::string, Entrada> entradas_;
    std::chrono::steady_clock::time_point ultimaRevision_{};
};

}  // namespace Rendering

#endif  // RENDERING_CACHE_SHADERS_MATERIAL_H
