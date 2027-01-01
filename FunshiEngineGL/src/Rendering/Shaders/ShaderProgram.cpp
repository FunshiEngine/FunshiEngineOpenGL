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
#include "ShaderProgram.h"

#include <cstdio>
#include <cstring>
#include <string_view>

#include <glm/gtc/type_ptr.hpp>

using Rendering::Backend::IRenderBackend;
using Rendering::Backend::kInvalidHandle;

Rendering::Backend::Handle ShaderProgram::activo_ = kInvalidHandle;

ShaderProgram ShaderProgram::fromSource(Rendering::Backend::IRenderBackend& backend,
                                        const char* vertexSource,
                                        const char* fragmentSource) {
    ShaderProgram program;
    // Un programa nuevo puede venir de un contexto nuevo (Android lo recrea):
    // hasta el proximo use() no se da por conocido el programa activo.
    activo_ = kInvalidHandle;
    program.backend_ = &backend;
    program.program_ = backend.createProgram(vertexSource, fragmentSource);
    return program;
}

ShaderProgram::~ShaderProgram() {
    if (program_ != kInvalidHandle) {
        if (activo_ == program_) activo_ = kInvalidHandle;
        backend().destroyProgram(program_);
    }
}

ShaderProgram::ShaderProgram(ShaderProgram&& other) noexcept
    : program_(other.program_), backend_(other.backend_),
      uniformLocations_(std::move(other.uniformLocations_)),
      tablasIndexadas_(std::move(other.tablasIndexadas_)),
      valores_(std::move(other.valores_)) {
    other.program_ = kInvalidHandle;
    other.backend_ = nullptr;
    other.uniformLocations_.clear();
    other.tablasIndexadas_.clear();
    other.valores_.clear();
}

ShaderProgram& ShaderProgram::operator=(ShaderProgram&& other) noexcept {
    if (this != &other) {
        if (program_ != kInvalidHandle) backend().destroyProgram(program_);
        program_ = other.program_;
        backend_ = other.backend_;
        other.program_ = kInvalidHandle;
        other.backend_ = nullptr;
        uniformLocations_.clear();
        tablasIndexadas_.clear();
        valores_.clear();
        other.uniformLocations_.clear();
        other.tablasIndexadas_.clear();
        other.valores_.clear();
    }
    return *this;
}

Rendering::Backend::IRenderBackend& ShaderProgram::backend() const {
    return *backend_;
}

void ShaderProgram::use() const {
    if (program_ == kInvalidHandle) return;
    backend().useProgram(program_);
    activo_ = program_;
}

void ShaderProgram::unbind(Rendering::Backend::IRenderBackend& backend) {
    backend.useProgram(kInvalidHandle);
    activo_ = kInvalidHandle;
}

bool ShaderProgram::yaSubido(int loc, std::uint8_t tipo, const void* datos,
                             std::size_t bytes) {
    if (activo_ != program_ || loc >= kMaxLocationCacheada) return false;
    const auto indice = static_cast<std::size_t>(loc);
    if (valores_.size() <= indice) valores_.resize(indice + 1);
    ValorUniform& valor = valores_[indice];
    if (valor.tipo == tipo && std::memcmp(valor.datos, datos, bytes) == 0) return true;
    valor.tipo = tipo;
    std::memcpy(valor.datos, datos, bytes);
    return false;
}

int ShaderProgram::findUniform(const char* name) const {
    if (!name) return -1;
    const std::string_view clave(name);
    auto it = uniformLocations_.find(clave);
    if (it != uniformLocations_.end()) return it->second;

    // Solo la primera consulta de un nombre guarda una copia del texto.
    int location = program_ != kInvalidHandle
                       ? backend().uniformLocation(program_, name)
                       : -1;
    uniformLocations_.emplace(std::string(clave), location);
    return location;
}

const int* ShaderProgram::ubicacionesIndexadas(const char* formato, int cantidad) const {
    static const int kNinguna = -1;
    if (!formato || cantidad <= 0) return &kNinguna;
    const std::string_view clave(formato);
    auto it = tablasIndexadas_.find(clave);
    if (it == tablasIndexadas_.end())
        it = tablasIndexadas_.emplace(std::string(clave), std::vector<int>()).first;
    std::vector<int>& tabla = it->second;
    // Los indices que faltan se resuelven por nombre, como un set por nombre.
    char nombre[96];
    for (int i = static_cast<int>(tabla.size()); i < cantidad; ++i) {
        std::snprintf(nombre, sizeof(nombre), formato, i);
        tabla.push_back(findUniform(nombre));
    }
    return tabla.data();
}

void ShaderProgram::setMat4En(int loc, const glm::mat4& value) {
    if (loc < 0 || yaSubido(loc, 1, glm::value_ptr(value), sizeof(float) * 16)) return;
    backend().setUniformMat4(loc, value);
}

void ShaderProgram::setVec3En(int loc, const glm::vec3& value) {
    if (loc < 0 || yaSubido(loc, 4, glm::value_ptr(value), sizeof(float) * 3)) return;
    backend().setUniformVec3(loc, value);
}

void ShaderProgram::setFloatEn(int loc, float value) {
    if (loc < 0 || yaSubido(loc, 6, &value, sizeof(value))) return;
    backend().setUniformFloat(loc, value);
}

void ShaderProgram::setIntEn(int loc, int value) {
    if (loc < 0 || yaSubido(loc, 7, &value, sizeof(value))) return;
    backend().setUniformInt(loc, value);
}

void ShaderProgram::setMat4(const char* name, const glm::mat4& value) {
    setMat4En(findUniform(name), value);
}

void ShaderProgram::setMat4Array(const char* name, const glm::mat4* values,
                                 int count) {
    if (!values || count <= 0) return;
    const int loc = findUniform(name);
    if (loc < 0) return;
    backend().setUniformMat4Array(loc, values, count);
}

void ShaderProgram::setMat3(const char* name, const glm::mat3& value) {
    const int loc = findUniform(name);
    if (loc < 0 || yaSubido(loc, 2, glm::value_ptr(value), sizeof(float) * 9)) return;
    backend().setUniformMat3(loc, value);
}

void ShaderProgram::setVec2(const char* name, float x, float y) {
    const int loc = findUniform(name);
    const float v[2] = {x, y};
    if (loc < 0 || yaSubido(loc, 3, v, sizeof(v))) return;
    backend().setUniformVec2(loc, x, y);
}

void ShaderProgram::setVec3(const char* name, const glm::vec3& value) {
    setVec3En(findUniform(name), value);
}

void ShaderProgram::setVec4(const char* name, const float* value) {
    const int loc = findUniform(name);
    if (loc < 0 || !value || yaSubido(loc, 5, value, sizeof(float) * 4)) return;
    backend().setUniformVec4(loc, value);
}

void ShaderProgram::setFloat(const char* name, float value) {
    setFloatEn(findUniform(name), value);
}

void ShaderProgram::setInt(const char* name, int value) {
    setIntEn(findUniform(name), value);
}
