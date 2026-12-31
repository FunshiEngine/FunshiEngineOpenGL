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
#ifndef SHADERPROGRAM_H
#define SHADERPROGRAM_H

#include <glm/glm.hpp>

#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "../Backend/IRenderBackend.h"

// Programa de shaders RAII: compila/linkea via el backend y libera el handle en
// el destructor. La factory fromSource() lanza ShaderCompileException /
// ShaderLinkException / ShaderUnavailableException (se propagan desde
// OpenGL3Backend::createProgram) si el pipeline moderno no esta disponible o
// el shader falla. Los setters de uniforms cachean la location contra el
// backend (la busqueda es costosa y los shaders optimizados devuelven -1 en
// uniforms no usadas, que se ignoran sin ruido). La cache se busca con el
// nombre tal como llega (const char*), sin armar un std::string por llamada.
class ShaderProgram {
private:
    Rendering::Backend::Handle program_ = Rendering::Backend::kInvalidHandle;
    // Backend con el que se compilo el programa. El programa no busca el
    // backend global: lo tiene inyectado (el gestor de shaders lo reparte).
    Rendering::Backend::IRenderBackend* backend_ = nullptr;
    // Location de cada nombre ya consultado (-1 si el programa no lo tiene).
    // El comparador transparente permite buscar con std::string_view.
    mutable std::map<std::string, int, std::less<>> uniformLocations_;
    // Locations de los uniforms indexados ("uLightTypes[%d]" -> la de cada
    // indice), por formato. Se arman una vez por programa.
    mutable std::map<std::string, std::vector<int>, std::less<>> tablasIndexadas_;

    // Ultimo valor subido por location. GL conserva los uniforms dentro de
    // cada programa, asi que subir otra vez el mismo valor no cambia nada: se
    // evita la llamada. Solo se anota mientras este programa es el activo (un
    // set con otro programa activo va a GL como siempre y no se recuerda).
    struct ValorUniform {
        std::uint8_t tipo = 0;  // 0 = sin valor conocido
        float datos[16] = {};
    };
    std::vector<ValorUniform> valores_;
    // Programa activo segun use()/unbind(): todos los cambios de programa del
    // motor pasan por ahi (ImGui usa el suyo y restaura el anterior).
    static Rendering::Backend::Handle activo_;
    static constexpr int kMaxLocationCacheada = 1024;

    // true si `loc` ya tiene ese valor en el programa (no hace falta subirlo).
    bool yaSubido(int loc, std::uint8_t tipo, const void* datos, std::size_t bytes);

    int findUniform(const char* name) const;
    Rendering::Backend::IRenderBackend& backend() const;

    ShaderProgram() = default;

public:
    ~ShaderProgram();
    ShaderProgram(const ShaderProgram&) = delete;
    ShaderProgram& operator=(const ShaderProgram&) = delete;
    ShaderProgram(ShaderProgram&& other) noexcept;
    ShaderProgram& operator=(ShaderProgram&& other) noexcept;

    // Crea el programa con el backend indicado (el gestor de shaders lo
    // inyecta, para no depender del localizador global).
    static ShaderProgram fromSource(Rendering::Backend::IRenderBackend& backend,
                                    const char* vertexSource,
                                    const char* fragmentSource);

    Rendering::Backend::Handle getProgramId() const { return program_; }
    bool isValid() const {
        return program_ != Rendering::Backend::kInvalidHandle;
    }

    void use() const;
    // Suelta el programa en uso (deja el pipeline sin programa). El backend
    // se recibe: el programa no busca el backend global.
    static void unbind(Rendering::Backend::IRenderBackend& backend);

    // Locations de los uniforms que arma `formato` (de printf, con un %d) con
    // los indices 0..cantidad-1, por ejemplo "uLightTypes[%d]" o
    // "uShadowMap%d". Se resuelven una vez por programa y formato, igual que
    // por nombre; los que el programa no tiene valen -1. El puntero vale
    // mientras no se pida el mismo formato con una cantidad mayor ni se
    // asigne otro programa a este.
    const int* ubicacionesIndexadas(const char* formato, int cantidad) const;

    // Setters por location ya resuelta (ubicacionesIndexadas). Con -1 no
    // hacen nada; recuerdan el valor subido igual que los setters por nombre.
    void setMat4En(int location, const glm::mat4& value);
    void setVec3En(int location, const glm::vec3& value);
    void setFloatEn(int location, float value);
    void setIntEn(int location, int value);

    void setMat4(const char* name, const glm::mat4& value);
    void setMat4Array(const char* name, const glm::mat4* values, int count);
    void setMat3(const char* name, const glm::mat3& value);
    void setVec2(const char* name, float x, float y);
    void setVec3(const char* name, const glm::vec3& value);
    void setVec4(const char* name, const float* value);
    void setFloat(const char* name, float value);
    void setInt(const char* name, int value);
};

#endif