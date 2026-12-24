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
// Lectura asincrona del color de un render target: glReadPixels a un buffer
// de lectura (PBO) y un fence; la copia se recoge cuando el fence ya paso,
// sin frenar el cuadro.
#include "OpenGL3BackendDetalle.h"

#include <cstring>

#ifndef GL_PIXEL_PACK_BUFFER
#define GL_PIXEL_PACK_BUFFER 0x88EB
#endif
#ifndef GL_STREAM_READ
#define GL_STREAM_READ 0x88E1
#endif
#ifndef GL_READ_FRAMEBUFFER
#define GL_READ_FRAMEBUFFER 0x8CA8
#endif
#ifndef GL_READ_FRAMEBUFFER_BINDING
#define GL_READ_FRAMEBUFFER_BINDING 0x8CAA
#endif
#ifndef GL_SYNC_GPU_COMMANDS_COMPLETE
#define GL_SYNC_GPU_COMMANDS_COMPLETE 0x9117
#endif
#ifndef GL_ALREADY_SIGNALED
#define GL_ALREADY_SIGNALED 0x911A
#endif
#ifndef GL_CONDITION_SATISFIED
#define GL_CONDITION_SATISFIED 0x911C
#endif
#ifndef GL_MAP_READ_BIT
#define GL_MAP_READ_BIT 0x0001
#endif
#ifndef GL_COLOR_ATTACHMENT0
#define GL_COLOR_ATTACHMENT0 0x8CE0
#endif

namespace Rendering::Backend {

std::uint64_t OpenGL3Backend::iniciarLecturaColor(Handle target, int ancho, int alto) {
    if (target == kInvalidHandle || ancho <= 0 || alto <= 0 || !pfnBindFramebuffer ||
        !GLFuncs::lecturaAsincronaDisponible() || targets_.find(target) == targets_.end())
        return 0;
    LecturaColor* libre = nullptr;
    for (LecturaColor& l : lecturas_)
        if (!l.fence) { libre = &l; break; }
    if (!libre) return 0;

    const std::size_t bytes = static_cast<std::size_t>(ancho) * static_cast<std::size_t>(alto) * 4u;
    if (libre->pbo == 0) GLFuncs::pfnGenBuffers(1, &libre->pbo);
    if (libre->pbo == 0) return 0;
    GLFuncs::pfnBindBuffer(GL_PIXEL_PACK_BUFFER, libre->pbo);
    if (libre->capacidad < bytes) {
        GLFuncs::pfnBufferData(GL_PIXEL_PACK_BUFFER, static_cast<GLsizeiptr>(bytes), nullptr,
                               GL_STREAM_READ);
        libre->capacidad = bytes;
    }
    GLint lecturaPrevia = 0;
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &lecturaPrevia);
    pfnBindFramebuffer(GL_READ_FRAMEBUFFER, static_cast<GLuint>(target));
    glReadBuffer(GL_COLOR_ATTACHMENT0);
    glPixelStorei(GL_PACK_ALIGNMENT, 4);
    glReadPixels(0, 0, ancho, alto, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    pfnBindFramebuffer(GL_READ_FRAMEBUFFER, static_cast<GLuint>(lecturaPrevia));
    GLFuncs::pfnBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
    libre->fence = GLFuncs::pfnFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
    libre->ancho = ancho;
    libre->alto = alto;
    libre->orden = ++ordenLecturas_;
    return libre->fence ? libre->orden : 0;
}

bool OpenGL3Backend::tomarLecturaColor(std::vector<std::uint8_t>& rgba, int& ancho, int& alto,
                                       std::uint64_t& copia) {
    if (!GLFuncs::lecturaAsincronaDisponible()) return false;
    // La mas nueva de las terminadas; las mas viejas que ella se sueltan.
    LecturaColor* lista = nullptr;
    for (LecturaColor& l : lecturas_) {
        if (!l.fence) continue;
        const GLenum estado = GLFuncs::pfnClientWaitSync(l.fence, 0, 0);
        if (estado != GL_ALREADY_SIGNALED && estado != GL_CONDITION_SATISFIED) continue;
        if (!lista || l.orden > lista->orden) lista = &l;
    }
    if (!lista) return false;
    // La GPU termina en orden: las anteriores a la elegida tambien terminaron.
    for (LecturaColor& l : lecturas_)
        if (l.fence && l.orden < lista->orden) {
            GLFuncs::pfnDeleteSync(l.fence);
            l.fence = nullptr;
        }
    const std::size_t bytes =
        static_cast<std::size_t>(lista->ancho) * static_cast<std::size_t>(lista->alto) * 4u;
    GLFuncs::pfnBindBuffer(GL_PIXEL_PACK_BUFFER, lista->pbo);
    const void* datos = GLFuncs::pfnMapBufferRange(GL_PIXEL_PACK_BUFFER, 0,
                                                   static_cast<GLsizeiptr>(bytes), GL_MAP_READ_BIT);
    bool ok = false;
    if (datos) {
        rgba.resize(bytes);
        std::memcpy(rgba.data(), datos, bytes);
        GLFuncs::pfnUnmapBuffer(GL_PIXEL_PACK_BUFFER);
        ancho = lista->ancho;
        alto = lista->alto;
        copia = lista->orden;
        ok = true;
    }
    GLFuncs::pfnBindBuffer(GL_PIXEL_PACK_BUFFER, 0);
    GLFuncs::pfnDeleteSync(lista->fence);
    lista->fence = nullptr;
    return ok;
}

}  // namespace Rendering::Backend
