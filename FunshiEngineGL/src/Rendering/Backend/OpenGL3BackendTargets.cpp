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

namespace Rendering::Backend {

// ---------------------------------------------------------------------------
// Render target (FBO texturizado)
// ---------------------------------------------------------------------------

Handle OpenGL3Backend::createRenderTarget(int width, int height) {
    if (width <= 0 || height <= 0) return kInvalidHandle;
    if (!fboFuncionesCargadas()) {
        std::cerr << "[RenderTarget] FBO no disponible en este GPU.\n";
        return kInvalidHandle;
    }

    GLuint fbo = 0, depthTex = 0, colorTex = 0;
    pfnGenFramebuffers(1, &fbo);
    glGenTextures(1, &colorTex);
    glGenTextures(1, &depthTex);

    enlazarEnActiva(CacheEstadoGL::ObjetivoTextura::Textura2D, colorTex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA,
                 GL_UNSIGNED_BYTE, nullptr);

    // La profundidad va en una textura (no en un renderbuffer) para que una
    // pasada posterior pueda leerla: el resaltado de la seleccion compara la
    // profundidad del objeto con la de la escena ya dibujada. Sin comparacion
    // de hardware y con filtro NEAREST: se lee el valor tal cual.
    enlazarEnActiva(CacheEstadoGL::ObjetivoTextura::Textura2D, depthTex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_NONE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, width, height, 0,
                 GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr);
    enlazarEnActiva(CacheEstadoGL::ObjetivoTextura::Textura2D, 0);

    pfnBindFramebuffer(GL_FRAMEBUFFER, fbo);
    pfnFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D,
                            colorTex, 0);
    pfnFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D,
                            depthTex, 0);

    const GLenum estado = pfnCheckFramebufferStatus(GL_FRAMEBUFFER);
    if (estado != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "[RenderTarget] Framebuffer incompleto: " << estado
                  << "\n";
    }
    pfnBindFramebuffer(GL_FRAMEBUFFER, 0);

    const Handle handle = static_cast<Handle>(fbo);
    targets_[handle] = GpuTarget{fbo, depthTex, colorTex};
    return handle;
}

void OpenGL3Backend::destroyRenderTarget(Handle target) {
    if (target == kInvalidHandle) return;
    const auto it = targets_.find(target);
    if (it == targets_.end()) return;

    // Copiar valores ANTES de borrar: el erase destruye el GpuTarget
    // y la referencia 't' quedaría colgando (use-after-free).
    const GLuint fbo = it->second.fbo;
    const GLuint depthTex = it->second.depthTex;
    const GLuint colorTex = it->second.colorTex;

    targets_.erase(it);

    if (pfnDeleteFramebuffers) {
        pfnDeleteFramebuffers(1, &fbo);
    }
    if (depthTex) {
        borrarTextura(depthTex);
    }
    if (colorTex) {
        borrarTextura(colorTex);
    }
}

void OpenGL3Backend::bindRenderTarget(Handle target) {
    if (target == kInvalidHandle || !pfnBindFramebuffer ||
        targets_.find(target) == targets_.end())
        return;
    pfnBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(target));
    // En contextos legacy el buffer destino del FBO puede quedar en GL_BACK y
    // entonces todos los draws se descartan (textura negra). Se fuerza el
    // attachment de color del FBO para que el render llegue a la textura.
#if defined(FUNSHI_GLES3) || defined(__ANDROID__)
    const GLenum drawBufs[1] = {GL_COLOR_ATTACHMENT0};
    glDrawBuffers(1, drawBufs);
#else
    glDrawBuffer(GL_COLOR_ATTACHMENT0);
#endif
    glReadBuffer(GL_COLOR_ATTACHMENT0);
}

void OpenGL3Backend::bindDefaultFramebuffer() {
    if (pfnBindFramebuffer) pfnBindFramebuffer(GL_FRAMEBUFFER, 0);
}

Handle OpenGL3Backend::renderTargetColorTexture(Handle target) const {
    const auto it = targets_.find(target);
    if (it == targets_.end()) return kInvalidHandle;
    return static_cast<Handle>(it->second.colorTex);
}

Handle OpenGL3Backend::renderTargetDepthTexture(Handle target) const {
    const auto it = targets_.find(target);
    if (it == targets_.end()) return kInvalidHandle;
    return static_cast<Handle>(it->second.depthTex);
}

void* OpenGL3Backend::imguiTextureId(Handle texture) const {
    if (texture == kInvalidHandle) return nullptr;
    // El handle es el GLuint en opaco; ImGui lo trata como ImTextureID (void*).
    return reinterpret_cast<void*>(static_cast<std::uintptr_t>(texture));
}

// ---------------------------------------------------------------------------
// Objetivo de profundidad (mapa de sombras)
// ---------------------------------------------------------------------------

Handle OpenGL3Backend::createDepthTarget(int size) {
    if (size <= 0) return kInvalidHandle;
    if (!fboFuncionesCargadas()) {
        std::cerr << "[Sombras] FBO no disponible en este GPU.\n";
        return kInvalidHandle;
    }

    GLuint fbo = 0, depthTex = 0;
    pfnGenFramebuffers(1, &fbo);
    glGenTextures(1, &depthTex);

    enlazarEnActiva(CacheEstadoGL::ObjetivoTextura::Textura2D, depthTex);
    // El modo de comparacion es lo que hace que la textura se pueda leer con
    // un sampler2DShadow: el hardware compara la profundidad del fragmento con
    // la del mapa y devuelve el porcentaje de cobertura (y con el filtrado
    // lineal hace el PCF de 2x2 solo).
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE,
                    GL_COMPARE_REF_TO_TEXTURE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    // Fuera del mapa no hay sombra: con el borde a 1 (el plano lejano) la
    // comparacion da "iluminado" y la sombra no se repite en el borde.
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
#if !defined(FUNSHI_GLES3) && !defined(__ANDROID__)
    const float borde[4] = {1.f, 1.f, 1.f, 1.f};
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borde);
#endif
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, size, size, 0,
                 GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr);
    enlazarEnActiva(CacheEstadoGL::ObjetivoTextura::Textura2D, 0);

    pfnBindFramebuffer(GL_FRAMEBUFFER, fbo);
    pfnFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D,
                            depthTex, 0);
    // El mapa de sombras no tiene color: sin esto, algunos drivers escriben en
    // el attachment 0 y el resultado es indefinido.
#if defined(FUNSHI_GLES3) || defined(__ANDROID__)
    const GLenum noneBuf[1] = {GL_NONE};
    glDrawBuffers(1, noneBuf);
#else
    glDrawBuffer(GL_NONE);
#endif
    glReadBuffer(GL_NONE);

    const GLenum estado = pfnCheckFramebufferStatus(GL_FRAMEBUFFER);
    if (estado != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "[Sombras] Framebuffer de profundidad incompleto: " << estado
                  << "\n";
        pfnBindFramebuffer(GL_FRAMEBUFFER, 0);
        if (pfnDeleteFramebuffers) pfnDeleteFramebuffers(1, &fbo);
        borrarTextura(depthTex);
        return kInvalidHandle;
    }
    pfnBindFramebuffer(GL_FRAMEBUFFER, 0);

    const Handle handle = static_cast<Handle>(fbo);
    depthTargets_[handle] = GpuDepthTarget{fbo, depthTex, size};
    return handle;
}

Handle OpenGL3Backend::createDepthTargetCubo(int size) {
    if (size <= 0) return kInvalidHandle;
    if (!fboFuncionesCargadas()) {
        std::cerr << "[Sombras] FBO no disponible en este GPU.\n";
        return kInvalidHandle;
    }

    GLuint fbo = 0, cuboTex = 0;
    pfnGenFramebuffers(1, &fbo);
    glGenTextures(1, &cuboTex);

    enlazarEnActiva(CacheEstadoGL::ObjetivoTextura::Cubo, cuboTex);
    for (int cara = 0; cara < 6; ++cara) {
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + cara, 0,
                     GL_DEPTH_COMPONENT24, size, size, 0,
                     GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, nullptr);
    }
    // Sin modo de comparacion: cada cara guarda distancia / alcance (lo
    // escribe el shader de profundidad del cubo) y el shader de iluminacion
    // la lee con samplerCube y la compara a mano con la del fragmento.
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    enlazarEnActiva(CacheEstadoGL::ObjetivoTextura::Cubo, 0);

    pfnBindFramebuffer(GL_FRAMEBUFFER, fbo);
    // Attach la cara +X para que el FBO sea completo desde el arranque; las
    // demas caras se attachan por cara en bindDepthTargetCuboFace.
    pfnFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                            GL_TEXTURE_CUBE_MAP_POSITIVE_X, cuboTex, 0);
#if defined(FUNSHI_GLES3) || defined(__ANDROID__)
    const GLenum noneBuf[1] = {GL_NONE};
    glDrawBuffers(1, noneBuf);
#else
    glDrawBuffer(GL_NONE);
#endif
    glReadBuffer(GL_NONE);

    const GLenum estado = pfnCheckFramebufferStatus(GL_FRAMEBUFFER);
    if (estado != GL_FRAMEBUFFER_COMPLETE) {
        std::cerr << "[Sombras] Framebuffer de profundidad cubemap incompleto: "
                  << estado << "\n";
        pfnBindFramebuffer(GL_FRAMEBUFFER, 0);
        if (pfnDeleteFramebuffers) pfnDeleteFramebuffers(1, &fbo);
        borrarTextura(cuboTex);
        return kInvalidHandle;
    }
    pfnBindFramebuffer(GL_FRAMEBUFFER, 0);

    const Handle handle = static_cast<Handle>(fbo);
    depthCuboTargets_[handle] = GpuDepthCuboTarget{fbo, cuboTex, size};
    return handle;
}

void OpenGL3Backend::bindDepthTargetCuboFace(Handle fbo, int cara) {
    if (fbo == kInvalidHandle || !pfnBindFramebuffer) return;
    const auto it = depthCuboTargets_.find(static_cast<unsigned int>(fbo));
    if (it == depthCuboTargets_.end()) return;
    Handle cubemapTex = static_cast<Handle>(it->second.depthCuboTex);
    pfnBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(fbo));
    pfnFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
                            GL_TEXTURE_CUBE_MAP_POSITIVE_X + cara,
                            static_cast<GLuint>(cubemapTex), 0);
    glViewport(0, 0, it->second.size, it->second.size);
}

void OpenGL3Backend::destroyDepthTarget(Handle target) {
    if (target == kInvalidHandle) return;
    // Puede ser un target de profundidad 2D o un cubemap: buscamos en ambos
    // mapas.
    auto it2d = depthTargets_.find(target);
    auto itCubo = depthCuboTargets_.find(target);
    if (it2d == depthTargets_.end() && itCubo == depthCuboTargets_.end()) return;

    if (it2d != depthTargets_.end()) {
        const GLuint fbo = it2d->second.fbo;
        const GLuint depthTex = it2d->second.depthTex;
        depthTargets_.erase(it2d);
        if (pfnDeleteFramebuffers) pfnDeleteFramebuffers(1, &fbo);
        if (depthTex) borrarTextura(depthTex);
    }
    if (itCubo != depthCuboTargets_.end()) {
        const GLuint fbo = itCubo->second.fbo;
        const GLuint cuboTex = itCubo->second.depthCuboTex;
        depthCuboTargets_.erase(itCubo);
        if (pfnDeleteFramebuffers) pfnDeleteFramebuffers(1, &fbo);
        if (cuboTex) borrarTextura(cuboTex);
    }
}

void OpenGL3Backend::bindDepthTarget(Handle target) {
    if (target == kInvalidHandle || !pfnBindFramebuffer) return;
    const auto it = depthTargets_.find(target);
    if (it == depthTargets_.end()) return;
    pfnBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(target));
    // El mapa de sombras es cuadrado: el viewport tiene que ser el suyo, no el
    // de la pantalla.
    glViewport(0, 0, it->second.size, it->second.size);
}

Handle OpenGL3Backend::depthTargetTexture(Handle target) const {
    auto it2d = depthTargets_.find(target);
    if (it2d != depthTargets_.end()) return static_cast<Handle>(it2d->second.depthTex);
    auto itCubo = depthCuboTargets_.find(target);
    if (itCubo != depthCuboTargets_.end()) return static_cast<Handle>(itCubo->second.depthCuboTex);
    return kInvalidHandle;
}

bool OpenGL3Backend::soportaCopiaProfundidad() const {
    return fboCargadas_ && pfnBlitFramebuffer != nullptr;
}

bool OpenGL3Backend::copyDepthTarget(Handle origen, Handle destino, int cara) {
    if (origen == kInvalidHandle || destino == kInvalidHandle ||
        !pfnBindFramebuffer || !pfnBlitFramebuffer) {
        return false;
    }

    if (cara < 0) {
        const auto itOrig = depthTargets_.find(origen);
        const auto itDest = depthTargets_.find(destino);
        if (itOrig == depthTargets_.end() || itDest == depthTargets_.end()) return false;
        if (itOrig->second.size != itDest->second.size || itOrig->second.size <= 0)
            return false;
        const int sz = itDest->second.size;
        pfnBindFramebuffer(GL_READ_FRAMEBUFFER, itOrig->second.fbo);
        pfnBindFramebuffer(GL_DRAW_FRAMEBUFFER, itDest->second.fbo);
        pfnBlitFramebuffer(0, 0, sz, sz, 0, 0, sz, sz, GL_DEPTH_BUFFER_BIT, GL_NEAREST);
        pfnBindFramebuffer(GL_FRAMEBUFFER, itDest->second.fbo);
        glViewport(0, 0, sz, sz);
        return true;
    }

    if (cara >= 6 || !pfnFramebufferTexture2D) return false;
    const auto itOrig = depthCuboTargets_.find(origen);
    const auto itDest = depthCuboTargets_.find(destino);
    if (itOrig == depthCuboTargets_.end() || itDest == depthCuboTargets_.end()) return false;
    if (itOrig->second.size != itDest->second.size || itOrig->second.size <= 0)
        return false;
    const int sz = itDest->second.size;
    const GLenum faceEnum =
        static_cast<GLenum>(GL_TEXTURE_CUBE_MAP_POSITIVE_X + cara);
    pfnBindFramebuffer(GL_READ_FRAMEBUFFER, itOrig->second.fbo);
    pfnFramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, faceEnum,
                            itOrig->second.depthCuboTex, 0);
    pfnBindFramebuffer(GL_DRAW_FRAMEBUFFER, itDest->second.fbo);
    pfnFramebufferTexture2D(GL_DRAW_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, faceEnum,
                            itDest->second.depthCuboTex, 0);
    pfnBlitFramebuffer(0, 0, sz, sz, 0, 0, sz, sz, GL_DEPTH_BUFFER_BIT, GL_NEAREST);
    pfnBindFramebuffer(GL_FRAMEBUFFER, itDest->second.fbo);
    glViewport(0, 0, sz, sz);
    return true;
}

}  // namespace Rendering::Backend
