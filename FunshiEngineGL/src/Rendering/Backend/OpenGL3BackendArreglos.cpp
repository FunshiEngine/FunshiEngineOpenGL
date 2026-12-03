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
// Arreglos de texturas 2D (GL_TEXTURE_2D_ARRAY) del backend OpenGL 3.
#include "OpenGL3BackendDetalle.h"

namespace Rendering::Backend {

namespace {

struct FormatoArregloGL {
    GLint interno;
    GLenum formato;
    GLenum tipo;
};

FormatoArregloGL formatoArregloGL(TextureFormat formato) {
    switch (formato) {
    case TextureFormat::R8: return {GL_R8, GL_RED, GL_UNSIGNED_BYTE};
    case TextureFormat::R16: return {GL_R16, GL_RED, GL_UNSIGNED_SHORT};
    case TextureFormat::RGBA8: break;
    }
    return {GL_RGBA8, GL_RGBA, GL_UNSIGNED_BYTE};
}

bool funcionesArreglo() {
    cargar("glTexImage3D", pfnTexImage3D);
    cargar("glTexSubImage3D", pfnTexSubImage3D);
    return pfnTexImage3D && pfnTexSubImage3D;
}

}  // namespace

Handle OpenGL3Backend::createTexture2DArray(const DescArregloTexturas2D& desc) {
    if (desc.width <= 0 || desc.height <= 0 || desc.layers <= 0 || !funcionesArreglo())
        return kInvalidHandle;
    const bool filtroCercano = desc.filter == TextureFilter::Nearest;
    const bool conMipmaps = !filtroCercano && desc.generateMipmaps &&
                            (cargar("glGenerateMipmap", pfnGenerateMipmap),
                             pfnGenerateMipmap != nullptr);

    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D_ARRAY, texture);
    const GLint minFilter =
        filtroCercano ? GL_NEAREST : (conMipmaps ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
    const GLint magFilter = filtroCercano ? GL_NEAREST : GL_LINEAR;
    const GLint wrap = desc.clampToEdge ? GL_CLAMP_TO_EDGE : GL_REPEAT;
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, minFilter);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, magFilter);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_S, wrap);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_WRAP_T, wrap);
    const FormatoArregloGL gl = formatoArregloGL(desc.format);
    // Sin datos: el almacenamiento se reserva y cada capa se escribe despues.
    pfnTexImage3D(GL_TEXTURE_2D_ARRAY, 0, gl.interno, desc.width, desc.height, desc.layers, 0,
                  gl.formato, gl.tipo, nullptr);
    glBindTexture(GL_TEXTURE_2D_ARRAY, 0);
    if (glGetError() != GL_NO_ERROR) {
        glDeleteTextures(1, &texture);
        return kInvalidHandle;
    }
    arreglos2D_[static_cast<Handle>(texture)] = {desc.width, desc.height, desc.layers,
                                                 desc.format, conMipmaps};
    return static_cast<Handle>(texture);
}

void OpenGL3Backend::destroyTexture2DArray(Handle texture) {
    if (texture == kInvalidHandle) return;
    arreglos2D_.erase(texture);
    GLuint id = static_cast<GLuint>(texture);
    glDeleteTextures(1, &id);
}

void OpenGL3Backend::bindTexture2DArray(Handle texture, int unit) {
    if (!GLFuncs::pfnActiveTexture) return;
    GLFuncs::pfnActiveTexture(static_cast<GLenum>(GL_TEXTURE0 + unit));
    glBindTexture(GL_TEXTURE_2D_ARRAY,
                  texture != kInvalidHandle ? static_cast<GLuint>(texture) : 0);
}

void OpenGL3Backend::updateTexture2DArray(Handle texture, int capa, int x, int y,
                                          const Image2D& image) {
    if (texture == kInvalidHandle || !image.pixels || image.width <= 0 || image.height <= 0 ||
        x < 0 || y < 0 || capa < 0 || !funcionesArreglo())
        return;
    // Fuera del arreglo o en otro formato GL rechazaria la subida y dejaria un
    // error pendiente para otro llamado.
    auto it = arreglos2D_.find(texture);
    if (it == arreglos2D_.end() || it->second.formato != image.format ||
        capa >= it->second.capas || x + image.width > it->second.ancho ||
        y + image.height > it->second.alto)
        return;
    glBindTexture(GL_TEXTURE_2D_ARRAY, static_cast<GLuint>(texture));
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    const FormatoArregloGL gl = formatoArregloGL(image.format);
    pfnTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, x, y, capa, image.width, image.height, 1,
                     gl.formato, gl.tipo, image.pixels);
    glBindTexture(GL_TEXTURE_2D_ARRAY, 0);
}

void OpenGL3Backend::generateMipmaps2DArray(Handle texture) {
    auto it = arreglos2D_.find(texture);
    if (it == arreglos2D_.end() || !it->second.mipmaps || !pfnGenerateMipmap) return;
    glBindTexture(GL_TEXTURE_2D_ARRAY, static_cast<GLuint>(texture));
    pfnGenerateMipmap(GL_TEXTURE_2D_ARRAY);
    glBindTexture(GL_TEXTURE_2D_ARRAY, 0);
}

}  // namespace Rendering::Backend
