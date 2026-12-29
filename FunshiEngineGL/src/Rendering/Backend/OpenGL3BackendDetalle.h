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
// Preambulo compartido por las unidades de OpenGL3Backend.cpp (generado al dividirlo).
#ifndef OPENGL3BACKENDDETALLE_H
#define OPENGL3BACKENDDETALLE_H

#include "OpenGL3Backend.h"
#include <cstdio>
#include <iostream>
#include <string>
#include <glm/gtc/type_ptr.hpp>
#include "../Lineas/LineBuilder.h"
#include "../../Particulas/ParticulasBuilder.h"
#include "../Shaders/ShaderException.h"

namespace Rendering::Backend {

// ---------------------------------------------------------------------------
// Carga de funciones de framebuffer (FBO) por puntero ("same fashion as GLFW").
// ---------------------------------------------------------------------------

typedef void (GLAPIENTRY* FN_GenFramebuffers)(GLsizei, GLuint*);
typedef void (GLAPIENTRY* FN_DeleteFramebuffers)(GLsizei, const GLuint*);
typedef void (GLAPIENTRY* FN_BindFramebuffer)(GLenum, GLuint);
typedef void (GLAPIENTRY* FN_FramebufferTexture2D)(GLenum, GLenum, GLenum,
                                                   GLuint, GLint);
typedef void (GLAPIENTRY* FN_GenRenderbuffers)(GLsizei, GLuint*);
typedef void (GLAPIENTRY* FN_DeleteRenderbuffers)(GLsizei, const GLuint*);
typedef void (GLAPIENTRY* FN_BindRenderbuffer)(GLenum, GLuint);
typedef void (GLAPIENTRY* FN_RenderbufferStorage)(GLenum, GLenum, GLsizei,
                                                  GLsizei);
typedef void (GLAPIENTRY* FN_FramebufferRenderbuffer)(GLenum, GLenum, GLenum,
                                                      GLuint);
typedef GLenum (GLAPIENTRY* FN_CheckFramebufferStatus)(GLenum);
typedef void (GLAPIENTRY* FN_BlitFramebuffer)(GLint, GLint, GLint, GLint,
                                              GLint, GLint, GLint, GLint,
                                              GLbitfield, GLenum);
#ifndef GL_READ_FRAMEBUFFER
#define GL_READ_FRAMEBUFFER 0x8CA8
#define GL_DRAW_FRAMEBUFFER 0x8CA9
#endif

// Constantes de cubemap que pueden no estar definidas en headers GL modernos
// con carga por puntero. Valores de la especificación OpenGL 3.3 core.
#ifndef GL_TEXTURE_CUBE_MAP
#define GL_TEXTURE_CUBE_MAP 0x8513
#define GL_TEXTURE_CUBE_MAP_POSITIVE_X 0x8515
#define GL_TEXTURE_CUBE_MAP_NEGATIVE_X 0x8516
#define GL_TEXTURE_CUBE_MAP_POSITIVE_Y 0x8517
#define GL_TEXTURE_CUBE_MAP_NEGATIVE_Y 0x8518
#define GL_TEXTURE_CUBE_MAP_POSITIVE_Z 0x8519
#define GL_TEXTURE_CUBE_MAP_NEGATIVE_Z 0x851A
#define GL_TEXTURE_WRAP_R 0x8072
#endif
typedef void (GLAPIENTRY* FN_GenerateMipmap)(GLenum);
// Arreglos de texturas 2D (GL 3.0): glTexImage3D y glTexSubImage3D no estan
// en el gl.h de Windows (1.1), asi que tambien se cargan por puntero.
#ifndef GL_TEXTURE_2D_ARRAY
#define GL_TEXTURE_2D_ARRAY 0x8C1A
#endif
typedef void (GLAPIENTRY* FN_TexImage3D)(GLenum, GLint, GLint, GLsizei, GLsizei, GLsizei, GLint,
                                         GLenum, GLenum, const void*);
typedef void (GLAPIENTRY* FN_TexSubImage3D)(GLenum, GLint, GLint, GLint, GLint, GLsizei, GLsizei,
                                            GLsizei, GLenum, GLenum, const void*);
typedef void (GLAPIENTRY* FN_BlendFuncSeparate)(GLenum, GLenum, GLenum, GLenum);

// Punteros compartidos entre OpenGL3Backend.cpp, OpenGL3BackendTargets.cpp y
// OpenGL3BackendTexturas.cpp (inline en C++17 evita copias privadas nulas por TU).
inline FN_GenFramebuffers pfnGenFramebuffers = nullptr;
inline FN_DeleteFramebuffers pfnDeleteFramebuffers = nullptr;
inline FN_BindFramebuffer pfnBindFramebuffer = nullptr;
inline FN_FramebufferTexture2D pfnFramebufferTexture2D = nullptr;
inline FN_GenRenderbuffers pfnGenRenderbuffers = nullptr;
inline FN_DeleteRenderbuffers pfnDeleteRenderbuffers = nullptr;
inline FN_BindRenderbuffer pfnBindRenderbuffer = nullptr;
inline FN_RenderbufferStorage pfnRenderbufferStorage = nullptr;
inline FN_FramebufferRenderbuffer pfnFramebufferRenderbuffer = nullptr;
inline FN_CheckFramebufferStatus pfnCheckFramebufferStatus = nullptr;
inline FN_BlitFramebuffer pfnBlitFramebuffer = nullptr;
inline FN_GenerateMipmap pfnGenerateMipmap = nullptr;
inline FN_TexImage3D pfnTexImage3D = nullptr;
inline FN_TexSubImage3D pfnTexSubImage3D = nullptr;
inline FN_BlendFuncSeparate pfnBlendFuncSeparate = nullptr;

namespace {

template <typename T>
void cargar(const char* nombre, T& destino) {
#if defined(FUNSHI_GLES3) || defined(__ANDROID__)
    if (!destino) destino = reinterpret_cast<T>(eglGetProcAddress(nombre));
#else
    if (!destino) destino = reinterpret_cast<T>(glfwGetProcAddress(nombre));
#endif
}

// Vacia errores GL residuales previos antes de una operacion sensible
// para que no contaminen la comprobacion de estado del llamado actual.
void drenarErroresPrevios(const char* contexto) {
    GLenum err = glGetError();
    if (err == GL_NO_ERROR) return;
    std::cerr << "[OpenGL3Backend] error GL residual antes de " << contexto
              << ": " << err << std::endl;
    int limite = 16;
    while (glGetError() != GL_NO_ERROR && --limite > 0) {
    }
}

// Sube un buffer con N floats y lo enlaza como atributo si hay datos.
bool subirBuffer(GLenum target, GLuint buffer, const float* data,
                 std::size_t count) {
    if (!data || count == 0) return false;
    GLFuncs::pfnBindBuffer(target, buffer);
    GLFuncs::pfnBufferData(
        target, static_cast<GLsizeiptr>(count * sizeof(float)), data,
        GL_STATIC_DRAW);
    GLenum err = glGetError();
    if (err != GL_NO_ERROR) {
        std::cerr << "[OpenGL3Backend] subirBuffer error: " << err
                  << " target=" << target << " count=" << count << std::endl;
        return false;
    }
    return true;
}

// Lee el log del shader/programa sin reservar mas de lo que el driver reporta.
std::string infoLog(GLuint object, void (*getiv)(GLuint, GLenum, GLint*),
                    void (*getInfoLog)(GLuint, GLsizei, GLsizei*, GLchar*)) {
    GLint length = 0;
    getiv(object, GL_INFO_LOG_LENGTH, &length);
    if (length <= 1) return {};
    std::string log(static_cast<std::size_t>(length), '\0');
    GLsizei written = 0;
    getInfoLog(object, length, &written, log.data());
    log.resize(static_cast<std::size_t>(written));
    return log;
}

GLuint compilarEtapa(GLenum stage, const char* source) {
    const GLuint id = GLFuncs::pfnCreateShader(stage);
    if (!id) throw ShaderUnavailableException();

    GLFuncs::pfnShaderSource(id, 1, &source, nullptr);
    GLFuncs::pfnCompileShader(id);

    GLint estado = GL_FALSE;
    GLFuncs::pfnGetShaderiv(id, GL_COMPILE_STATUS, &estado);
    if (estado == GL_FALSE) {
        const std::string log = infoLog(id, GLFuncs::pfnGetShaderiv,
                                        GLFuncs::pfnGetShaderInfoLog);
        GLFuncs::pfnDeleteShader(id);
        throw ShaderCompileException(
            stage == GL_VERTEX_SHADER ? "vertex" : "fragment", log);
    }
    return id;
}

} // namespace

}  // namespace Rendering::Backend

#endif
