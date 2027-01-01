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
#include "OpenGL3BackendDetalle.h"

#include <cstdint>
#include <vector>

namespace Rendering::Backend {

// ---------------------------------------------------------------------------
// Textura 2D
// ---------------------------------------------------------------------------

namespace {

// Formato interno, formato y tipo de los pixels de GL para cada TextureFormat.
struct FormatoGL {
    GLint interno;
    GLenum formato;
    GLenum tipo;
};

FormatoGL formatoGL(TextureFormat formato) {
    switch (formato) {
    case TextureFormat::R8: return {GL_R8, GL_RED, GL_UNSIGNED_BYTE};
    case TextureFormat::R16:
#if defined(FUNSHI_GLES3) || defined(__ANDROID__)
        // OpenGL ES 3.0 core no garantiza GL_R16 sin GL_EXT_texture_norm16:
        // se promueve transparentemente a GL_R32F normalizado [0, 1].
        return {GL_R32F, GL_RED, GL_FLOAT};
#else
        return {GL_R16, GL_RED, GL_UNSIGNED_SHORT};
#endif
    case TextureFormat::RGBA8: break;
    }
    return {GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE};
}

#if defined(FUNSHI_GLES3) || defined(__ANDROID__)
std::vector<float> convertirR16AFloat(const void* pixels, int w, int h) {
    const std::size_t n = static_cast<std::size_t>(w) * static_cast<std::size_t>(h);
    std::vector<float> out(n, 0.0f);
    const auto* src = static_cast<const std::uint16_t*>(pixels);
    for (std::size_t i = 0; i < n; ++i) {
        out[i] = static_cast<float>(src[i]) / 65535.0f;
    }
    return out;
}
#endif

}  // namespace

Handle OpenGL3Backend::createTexture2D(const Image2D& image) {
    if (!image.pixels || image.width <= 0 || image.height <= 0)
        return kInvalidHandle;

    // Los mipmaps son GL 3.0+; se cargan por puntero como los FBO y solo se
    // usan si llegan. Si no, se cae al nivel base con filtrado lineal.
    const bool filtroCercano = image.filter == TextureFilter::Nearest;
    const bool conMipmaps =
        !filtroCercano && image.generateMipmaps &&
        (cargar("glGenerateMipmap", pfnGenerateMipmap),
         pfnGenerateMipmap != nullptr);

    // glGenTextures/glBindTexture/glTexParameteri/glTexImage2D son GL 1.1,
    // estan en gl.h de cualquier plataforma (a diferencia de glActiveTexture).
    GLuint texture = 0;
    glGenTextures(1, &texture);
    enlazarEnActiva(CacheEstadoGL::ObjetivoTextura::Textura2D, texture);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    const GLint minFilter =
        filtroCercano ? GL_NEAREST
                      : (conMipmaps ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
    const GLint magFilter = filtroCercano ? GL_NEAREST : GL_LINEAR;
    const GLint wrapMode =
        (filtroCercano || image.clampToEdge) ? GL_CLAMP_TO_EDGE : GL_REPEAT;
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, minFilter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, magFilter);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrapMode);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrapMode);

    const FormatoGL gl = formatoGL(image.format);
#if defined(FUNSHI_GLES3) || defined(__ANDROID__)
    if (image.format == TextureFormat::R16) {
        const auto floats = convertirR16AFloat(image.pixels, image.width, image.height);
        glTexImage2D(GL_TEXTURE_2D, 0, gl.interno, image.width, image.height, 0,
                     gl.formato, gl.tipo, floats.data());
    } else {
        glTexImage2D(GL_TEXTURE_2D, 0, gl.interno, image.width, image.height, 0,
                     gl.formato, gl.tipo, image.pixels);
    }
#else
    glTexImage2D(GL_TEXTURE_2D, 0, gl.interno, image.width, image.height, 0,
                 gl.formato, gl.tipo, image.pixels);
#endif

    if (conMipmaps) pfnGenerateMipmap(GL_TEXTURE_2D);

    enlazarEnActiva(CacheEstadoGL::ObjetivoTextura::Textura2D, 0);
    tamanosTextura2D_[static_cast<Handle>(texture)] = {image.width, image.height,
                                                       image.format};
    return static_cast<Handle>(texture);
}

void OpenGL3Backend::destroyTexture2D(Handle texture) {
    if (texture == kInvalidHandle) return;
    tamanosTextura2D_.erase(texture);
    GLuint id = static_cast<GLuint>(texture);
    borrarTextura(id);
}

void OpenGL3Backend::bindTexture2D(Handle texture, int unit) {
    enlazarEnUnidad(CacheEstadoGL::ObjetivoTextura::Textura2D, texture, unit);
}

void OpenGL3Backend::updateTexture2D(Handle texture, const Image2D& image) {
    if (texture == kInvalidHandle || !image.pixels || image.width <= 0 ||
        image.height <= 0)
        return;

    enlazarEnActiva(CacheEstadoGL::ObjetivoTextura::Textura2D, static_cast<GLuint>(texture));
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    // Mismo tamano: se reescribe la region completa con glTexSubImage2D, que no
    // reasigna el almacenamiento (el caso por frame de una vista offscreen). Si
    // el tamano cambio (p. ej. resize de la ventana), se reasigna con
    // glTexImage2D y se actualiza el registro.
    auto it = tamanosTextura2D_.find(texture);
    const bool mismoTamano =
        it != tamanosTextura2D_.end() && it->second.ancho == image.width &&
        it->second.alto == image.height && it->second.formato == image.format;
    const FormatoGL gl = formatoGL(image.format);
    if (mismoTamano) {
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, image.width, image.height,
                        gl.formato, gl.tipo, image.pixels);
    } else {
        glTexImage2D(GL_TEXTURE_2D, 0, gl.interno, image.width, image.height, 0,
                     gl.formato, gl.tipo, image.pixels);
        tamanosTextura2D_[texture] = {image.width, image.height, image.format};
    }

    enlazarEnActiva(CacheEstadoGL::ObjetivoTextura::Textura2D, 0);
}

void OpenGL3Backend::updateTexture2DRegion(Handle texture, int x, int y,
                                           const Image2D& image) {
    if (texture == kInvalidHandle || !image.pixels || image.width <= 0 ||
        image.height <= 0 || x < 0 || y < 0)
        return;
    // El rectangulo tiene que caber en la textura y venir en su formato: GL
    // rechazaria la subida y dejaria un error pendiente para otro llamado.
    auto it = tamanosTextura2D_.find(texture);
    if (it == tamanosTextura2D_.end() || it->second.formato != image.format ||
        x + image.width > it->second.ancho || y + image.height > it->second.alto)
        return;

    enlazarEnActiva(CacheEstadoGL::ObjetivoTextura::Textura2D, static_cast<GLuint>(texture));
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    const FormatoGL gl = formatoGL(image.format);
    glTexSubImage2D(GL_TEXTURE_2D, 0, x, y, image.width, image.height,
                    gl.formato, gl.tipo, image.pixels);
    enlazarEnActiva(CacheEstadoGL::ObjetivoTextura::Textura2D, 0);
}

void OpenGL3Backend::enlazarEnActiva(CacheEstadoGL::ObjetivoTextura objetivo,
                                     unsigned int nombre) {
    if (!cache_.textura(objetivo, nombre)) return;
    GLenum destino = GL_TEXTURE_2D;
    if (objetivo == CacheEstadoGL::ObjetivoTextura::Cubo) destino = GL_TEXTURE_CUBE_MAP;
    else if (objetivo == CacheEstadoGL::ObjetivoTextura::Arreglo2D) destino = GL_TEXTURE_2D_ARRAY;
    glBindTexture(destino, nombre);
}

void OpenGL3Backend::enlazarEnUnidad(CacheEstadoGL::ObjetivoTextura objetivo, Handle textura,
                                     int unidad) {
    if (!GLFuncs::pfnActiveTexture) return;
    if (cache_.unidadActiva(unidad))
        GLFuncs::pfnActiveTexture(static_cast<GLenum>(GL_TEXTURE0 + unidad));
    enlazarEnActiva(objetivo, textura != kInvalidHandle ? static_cast<GLuint>(textura) : 0);
}

void OpenGL3Backend::borrarTextura(unsigned int nombre) {
    if (nombre == 0) return;
    glDeleteTextures(1, &nombre);
    cache_.texturaBorrada(nombre);
}

// --- Textura Cubemap ---------------------------------------------------------

Handle OpenGL3Backend::createTextureCube(const ImageCube& image) {
    if (image.width <= 0 || image.height <= 0) return kInvalidHandle;
    for (int i = 0; i < 6; ++i) {
        if (!image.faces[i]) return kInvalidHandle;
    }

    const bool conMipmaps =
        image.generateMipmaps && (cargar("glGenerateMipmap", pfnGenerateMipmap),
                                  pfnGenerateMipmap != nullptr);

    GLuint texture = 0;
    glGenTextures(1, &texture);
    enlazarEnActiva(CacheEstadoGL::ObjetivoTextura::Cubo, texture);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER,
                    conMipmaps ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    // Orden de caras: +X, -X, +Y, -Y, +Z, -Z
    static const GLenum cubeFaces[6] = {
        GL_TEXTURE_CUBE_MAP_POSITIVE_X, GL_TEXTURE_CUBE_MAP_NEGATIVE_X,
        GL_TEXTURE_CUBE_MAP_POSITIVE_Y, GL_TEXTURE_CUBE_MAP_NEGATIVE_Y,
        GL_TEXTURE_CUBE_MAP_POSITIVE_Z, GL_TEXTURE_CUBE_MAP_NEGATIVE_Z
    };

    for (int i = 0; i < 6; ++i) {
        glTexImage2D(cubeFaces[i], 0, GL_RGBA8, image.width, image.height, 0,
                     GL_RGBA, GL_UNSIGNED_BYTE, image.faces[i]);
    }

    if (conMipmaps) pfnGenerateMipmap(GL_TEXTURE_CUBE_MAP);

    enlazarEnActiva(CacheEstadoGL::ObjetivoTextura::Cubo, 0);
    return static_cast<Handle>(texture);
}

void OpenGL3Backend::destroyTextureCube(Handle texture) {
    if (texture == kInvalidHandle) return;
    GLuint id = static_cast<GLuint>(texture);
    borrarTextura(id);
}

void OpenGL3Backend::bindTextureCube(Handle texture, int unit) {
    enlazarEnUnidad(CacheEstadoGL::ObjetivoTextura::Cubo, texture, unit);
}

// ---------------------------------------------------------------------------
// Programa de shaders
// ---------------------------------------------------------------------------

Handle OpenGL3Backend::createProgram(const char* vertexSource,
                                     const char* fragmentSource) {
    if (!GLFuncs::available()) throw ShaderUnavailableException();

    const GLuint vs = compilarEtapa(GL_VERTEX_SHADER, vertexSource);
    GLuint fs = 0;
    try {
        fs = compilarEtapa(GL_FRAGMENT_SHADER, fragmentSource);
    } catch (...) {
        GLFuncs::pfnDeleteShader(vs);
        throw;
    }

    GLuint program = GLFuncs::pfnCreateProgram();
    if (!program) {
        GLFuncs::pfnDeleteShader(vs);
        GLFuncs::pfnDeleteShader(fs);
        throw ShaderUnavailableException();
    }

    GLFuncs::pfnAttachShader(program, vs);
    GLFuncs::pfnAttachShader(program, fs);
    GLFuncs::pfnLinkProgram(program);

    GLFuncs::pfnDeleteShader(vs);
    GLFuncs::pfnDeleteShader(fs);

    GLint estado = GL_FALSE;
    GLFuncs::pfnGetProgramiv(program, GL_LINK_STATUS, &estado);
    if (estado == GL_FALSE) {
        const std::string log = infoLog(program, GLFuncs::pfnGetProgramiv,
                                        GLFuncs::pfnGetProgramInfoLog);
        GLFuncs::pfnDeleteProgram(program);
        throw ShaderLinkException(log);
    }
    return static_cast<Handle>(program);
}

void OpenGL3Backend::destroyProgram(Handle program) {
    if (program != kInvalidHandle && GLFuncs::pfnDeleteProgram) {
        GLFuncs::pfnDeleteProgram(static_cast<GLuint>(program));
        // GL puede reutilizar el nombre para un programa nuevo.
        cache_.programaBorrado(static_cast<std::uint32_t>(program));
    }
}

void OpenGL3Backend::useProgram(Handle program) {
    if (GLFuncs::pfnUseProgram &&
        cache_.programa(static_cast<std::uint32_t>(program)))
        GLFuncs::pfnUseProgram(static_cast<GLuint>(program));
}

int OpenGL3Backend::uniformLocation(Handle program, const char* name) {
    if (program == kInvalidHandle || !GLFuncs::pfnGetUniformLocation) return -1;
    return GLFuncs::pfnGetUniformLocation(static_cast<GLuint>(program), name);
}

void OpenGL3Backend::setUniformMat4(int location, const glm::mat4& value) {
    if (location < 0) return;
    GLFuncs::pfnUniformMatrix4fv(location, 1, GL_FALSE, glm::value_ptr(value));
}

void OpenGL3Backend::setUniformMat4Array(int location, const glm::mat4* values,
                                         int count) {
    if (location < 0 || !values || count <= 0) return;
    GLFuncs::pfnUniformMatrix4fv(location, count, GL_FALSE,
                                 glm::value_ptr(values[0]));
}

void OpenGL3Backend::setUniformMat3(int location, const glm::mat3& value) {
    if (location < 0) return;
    GLFuncs::pfnUniformMatrix3fv(location, 1, GL_FALSE, glm::value_ptr(value));
}

void OpenGL3Backend::setUniformVec2(int location, float x, float y) {
    if (location < 0) return;
    const float v[2] = {x, y};
    GLFuncs::pfnUniform2fv(location, 1, v);
}

void OpenGL3Backend::setUniformVec3(int location, const glm::vec3& value) {
    if (location < 0) return;
    GLFuncs::pfnUniform3fv(location, 1, glm::value_ptr(value));
}

void OpenGL3Backend::setUniformVec4(int location, const float* value) {
    if (location < 0 || !value) return;
    GLFuncs::pfnUniform4fv(location, 1, value);
}

void OpenGL3Backend::setUniformFloat(int location, float value) {
    if (location < 0) return;
    GLFuncs::pfnUniform1f(location, value);
}

void OpenGL3Backend::setUniformInt(int location, int value) {
    if (location < 0) return;
    GLFuncs::pfnUniform1i(location, value);
}

}  // namespace Rendering::Backend
