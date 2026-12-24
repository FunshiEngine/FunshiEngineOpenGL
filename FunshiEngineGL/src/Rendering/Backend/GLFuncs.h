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
#ifndef GLFUNCS_H
#define GLFUNCS_H

// Punto unico de inclusion de las cabeceras OpenGL legacy (gl.h) junto con
// GLFW, homogeneo en Linux, macOS y Windows. Antes era GLCompat.h en la raiz
// de src/; al quedar como unico consumido en este backend, se integro aqui
// para que ningun header de GL viva fuera de la carpeta del backend.
//
// En Windows el gl.h del Windows SDK es el "antiguo" de OpenGL 1.1:
//  - depende de windows.h para compilar (WINGDIAPI, APIENTRY, CALLBACK);
//  - no declara constantes posteriores a GL 1.1 (GL_CLAMP_TO_EDGE).
// Ademas glfw3.h, si no se le indica lo contrario, incluye gl.h por su cuenta
// (GLFW_INCLUDE_NONE), arrastrando esos problemas de nuevo. Por eso aqui se
// incluye windows.h primero, se agregan las constantes que faltan y solo
// despues se trae GLFW.
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#if defined(FUNSHI_GLES3) || defined(__ANDROID__)
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#ifndef GLAPIENTRY
#define GLAPIENTRY GL_APIENTRY
#endif
#ifndef GL_CLAMP_TO_BORDER
#define GL_CLAMP_TO_BORDER GL_CLAMP_TO_EDGE
#endif
#ifndef GL_R16
#define GL_R16 0x822A
#endif
#ifndef GL_TEXTURE_BORDER_COLOR
#define GL_TEXTURE_BORDER_COLOR 0x1004
#endif
#ifndef GL_MULTISAMPLE
#define GL_MULTISAMPLE 0x809D
#endif
#else
#define GLFW_INCLUDE_NONE

#include <GL/gl.h>
#endif

// El gl.h legacy de Windows es OpenGL 1.1: no define GL_CLAMP_TO_EDGE (GL
// 1.2+), ni los tipos y constantes de GL 1.5/2.0/3.0 que el motor usa para los
// shaders (GL_VERTEX_SHADER, GL_ARRAY_BUFFER...) y FBO (GL_FRAMEBUFFER...).
// En Linux/macOS esas definiciones ya las trae gl.h/glext; en Windows se
// agregan aqui con guards para no pisar cabeceras que si las declaren.
#ifdef _WIN32
#include <cstddef>
#ifndef GL_VERSION_1_5
typedef std::ptrdiff_t GLintptr;
typedef std::ptrdiff_t GLsizeiptr;
#endif
#ifndef GL_VERSION_2_0
typedef char GLchar;
#endif

#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif
// Recorte al borde: lo usa la textura de profundidad del mapa de sombras (lo
// que hay fuera del mapa no esta en sombra).
#ifndef GL_CLAMP_TO_BORDER
#define GL_CLAMP_TO_BORDER 0x812D
#endif
// Modo de comparacion de la textura de profundidad: es lo que permite leerla
// con un sampler2DShadow (el hardware compara y devuelve la cobertura).
#ifndef GL_TEXTURE_COMPARE_MODE
#define GL_TEXTURE_COMPARE_MODE 0x884C
#endif
#ifndef GL_TEXTURE_COMPARE_FUNC
#define GL_TEXTURE_COMPARE_FUNC 0x884D
#endif
#ifndef GL_COMPARE_REF_TO_TEXTURE
#define GL_COMPARE_REF_TO_TEXTURE 0x884E
#endif
#ifndef GL_TEXTURE0
#define GL_TEXTURE0 0x84C0
#endif
#ifndef GL_ARRAY_BUFFER
#define GL_ARRAY_BUFFER 0x8892
#endif
#ifndef GL_ELEMENT_ARRAY_BUFFER
#define GL_ELEMENT_ARRAY_BUFFER 0x8893
#endif
#ifndef GL_STATIC_DRAW
#define GL_STATIC_DRAW 0x88E4
#endif
// Hint de uso para buffers que se re-suben cada frame (batch de lineas).
#ifndef GL_DYNAMIC_DRAW
#define GL_DYNAMIC_DRAW 0x88E8
#endif
// Hint de uso para las matrices de instancias (se re-suben en cada dibujo).
#ifndef GL_STREAM_DRAW
#define GL_STREAM_DRAW 0x88E0
#endif
#ifndef GL_VERTEX_SHADER
#define GL_VERTEX_SHADER 0x8B31
#endif
#ifndef GL_FRAGMENT_SHADER
#define GL_FRAGMENT_SHADER 0x8B30
#endif
#ifndef GL_COMPILE_STATUS
#define GL_COMPILE_STATUS 0x8B81
#endif
#ifndef GL_LINK_STATUS
#define GL_LINK_STATUS 0x8B82
#endif
#ifndef GL_INFO_LOG_LENGTH
#define GL_INFO_LOG_LENGTH 0x8B84
#endif
#ifndef GL_CURRENT_PROGRAM
#define GL_CURRENT_PROGRAM 0x8B8D
#endif
#ifndef GL_RGBA8
#define GL_RGBA8 0x8058
#endif
#ifndef GL_R8
#define GL_R8 0x8229
#endif
#ifndef GL_R16
#define GL_R16 0x822A
#endif
#ifndef GL_RED
#define GL_RED 0x1903
#endif
#ifndef GL_UNSIGNED_SHORT
#define GL_UNSIGNED_SHORT 0x1403
#endif
#ifndef GL_RENDERBUFFER
#define GL_RENDERBUFFER 0x8D41
#endif
#ifndef GL_FRAMEBUFFER
#define GL_FRAMEBUFFER 0x8D40
#endif
#ifndef GL_COLOR_ATTACHMENT0
#define GL_COLOR_ATTACHMENT0 0x8CE0
#endif
#ifndef GL_DEPTH_ATTACHMENT
#define GL_DEPTH_ATTACHMENT 0x8D00
#endif
#ifndef GL_FRAMEBUFFER_COMPLETE
#define GL_FRAMEBUFFER_COMPLETE 0x8CD5
#endif
#ifndef GL_DEPTH_COMPONENT24
#define GL_DEPTH_COMPONENT24 0x81A6
#endif
#ifndef GL_MULTISAMPLE
#define GL_MULTISAMPLE 0x809D
#endif
#endif

#if !defined(FUNSHI_GLES3) && !defined(__ANDROID__)
#include <GLFW/glfw3.h>
#endif
#include <type_traits>

// Las funciones modernas (shaders + VAO/VBO) no estan declaradas en el gl.h
// del sistema en todas las plataformas. Se cargan por puntero con el mismo
// mecanismo que usa el resto del backend de GPU ("same fashion as GLFW"): todos
// los accesos a estas funciones pasan por este namespace, que es INTERNO del
// backend concreto (OpenGL3Backend). Si alguna no existe en el driver,
// available() == false y el renderer degrada al modo inmediato.
namespace GLFuncs {

typedef GLuint (GLAPIENTRY* FN_CreateShader)(GLenum);
typedef void (GLAPIENTRY* FN_ShaderSource)(GLuint, GLsizei, const GLchar* const*,
                                           const GLint*);
typedef void (GLAPIENTRY* FN_CompileShader)(GLuint);
typedef void (GLAPIENTRY* FN_GetShaderiv)(GLuint, GLenum, GLint*);
typedef void (GLAPIENTRY* FN_GetShaderInfoLog)(GLuint, GLsizei, GLsizei*,
                                               GLchar*);
typedef void (GLAPIENTRY* FN_DeleteShader)(GLuint);
typedef GLuint (GLAPIENTRY* FN_CreateProgram)(void);
typedef void (GLAPIENTRY* FN_AttachShader)(GLuint, GLuint);
typedef void (GLAPIENTRY* FN_LinkProgram)(GLuint);
typedef void (GLAPIENTRY* FN_GetProgramiv)(GLuint, GLenum, GLint*);
typedef void (GLAPIENTRY* FN_GetProgramInfoLog)(GLuint, GLsizei, GLsizei*,
                                                GLchar*);
typedef void (GLAPIENTRY* FN_DeleteProgram)(GLuint);
typedef void (GLAPIENTRY* FN_UseProgram)(GLuint);
typedef GLint (GLAPIENTRY* FN_GetUniformLocation)(GLuint, const GLchar*);
typedef GLint (GLAPIENTRY* FN_GetAttribLocation)(GLuint, const GLchar*);
typedef void (GLAPIENTRY* FN_UniformMatrix4fv)(GLint, GLsizei, GLboolean,
                                               const GLfloat*);
typedef void (GLAPIENTRY* FN_UniformMatrix3fv)(GLint, GLsizei, GLboolean,
                                               const GLfloat*);
typedef void (GLAPIENTRY* FN_Uniform2fv)(GLint, GLsizei, const GLfloat*);
typedef void (GLAPIENTRY* FN_Uniform3fv)(GLint, GLsizei, const GLfloat*);
typedef void (GLAPIENTRY* FN_Uniform4fv)(GLint, GLsizei, const GLfloat*);
typedef void (GLAPIENTRY* FN_Uniform1f)(GLint, GLfloat);
typedef void (GLAPIENTRY* FN_Uniform1i)(GLint, GLint);
typedef void (GLAPIENTRY* FN_ActiveTexture)(GLenum);
typedef void (GLAPIENTRY* FN_GenVertexArrays)(GLsizei, GLuint*);
typedef void (GLAPIENTRY* FN_DeleteVertexArrays)(GLsizei, const GLuint*);
typedef void (GLAPIENTRY* FN_BindVertexArray)(GLuint);
typedef void (GLAPIENTRY* FN_EnableVertexAttribArray)(GLuint);
typedef void (GLAPIENTRY* FN_VertexAttribPointer)(GLuint, GLint, GLenum,
                                                  GLboolean, GLsizei,
                                                  const void*);
typedef void (GLAPIENTRY* FN_GenBuffers)(GLsizei, GLuint*);
typedef void (GLAPIENTRY* FN_DeleteBuffers)(GLsizei, const GLuint*);
typedef void (GLAPIENTRY* FN_BindBuffer)(GLenum, GLuint);
typedef void (GLAPIENTRY* FN_BufferData)(GLenum, GLsizeiptr, const void*,
                                         GLenum);
// Instanciado (GL 3.3 core / GLES 3.0). Opcionales: si faltan, el backend
// sigue disponible y dibuja cada copia por separado.
typedef void (GLAPIENTRY* FN_VertexAttribDivisor)(GLuint, GLuint);
typedef void (GLAPIENTRY* FN_DrawElementsInstanced)(GLenum, GLsizei, GLenum,
                                                    const void*, GLsizei);
typedef void (GLAPIENTRY* FN_DisableVertexAttribArray)(GLuint);
// Lectura asincrona (GL 3.2 / GLES 3.0): fences y buffers de lectura (PBO).
// Opcionales: sin ellas no hay oclusion Hi-Z. El fence se maneja como void*
// (GLsync es un puntero opaco) para no depender de que gl.h lo declare.
typedef void* (GLAPIENTRY* FN_FenceSync)(GLenum, GLbitfield);
typedef GLenum (GLAPIENTRY* FN_ClientWaitSync)(void*, GLbitfield, unsigned long long);
typedef void (GLAPIENTRY* FN_DeleteSync)(void*);
typedef void* (GLAPIENTRY* FN_MapBufferRange)(GLenum, GLintptr, GLsizeiptr, GLbitfield);
typedef GLboolean (GLAPIENTRY* FN_UnmapBuffer)(GLenum);
// Varios rangos de indices en una llamada (GL 1.4; GLES 3.0 no la tiene).
// Opcional: sin ella los rangos se dibujan de a uno.
typedef void (GLAPIENTRY* FN_MultiDrawElements)(GLenum, const GLsizei*, GLenum,
                                                const void* const*, GLsizei);

inline FN_CreateShader pfnCreateShader = nullptr;
inline FN_ShaderSource pfnShaderSource = nullptr;
inline FN_CompileShader pfnCompileShader = nullptr;
inline FN_GetShaderiv pfnGetShaderiv = nullptr;
inline FN_GetShaderInfoLog pfnGetShaderInfoLog = nullptr;
inline FN_DeleteShader pfnDeleteShader = nullptr;
inline FN_CreateProgram pfnCreateProgram = nullptr;
inline FN_AttachShader pfnAttachShader = nullptr;
inline FN_LinkProgram pfnLinkProgram = nullptr;
inline FN_GetProgramiv pfnGetProgramiv = nullptr;
inline FN_GetProgramInfoLog pfnGetProgramInfoLog = nullptr;
inline FN_DeleteProgram pfnDeleteProgram = nullptr;
inline FN_UseProgram pfnUseProgram = nullptr;
inline FN_GetUniformLocation pfnGetUniformLocation = nullptr;
inline FN_GetAttribLocation pfnGetAttribLocation = nullptr;
inline FN_UniformMatrix4fv pfnUniformMatrix4fv = nullptr;
inline FN_UniformMatrix3fv pfnUniformMatrix3fv = nullptr;
inline FN_Uniform2fv pfnUniform2fv = nullptr;
inline FN_Uniform3fv pfnUniform3fv = nullptr;
inline FN_Uniform4fv pfnUniform4fv = nullptr;
inline FN_Uniform1f pfnUniform1f = nullptr;
inline FN_Uniform1i pfnUniform1i = nullptr;
inline FN_ActiveTexture pfnActiveTexture = nullptr;
inline FN_GenVertexArrays pfnGenVertexArrays = nullptr;
inline FN_DeleteVertexArrays pfnDeleteVertexArrays = nullptr;
inline FN_BindVertexArray pfnBindVertexArray = nullptr;
inline FN_EnableVertexAttribArray pfnEnableVertexAttribArray = nullptr;
inline FN_VertexAttribPointer pfnVertexAttribPointer = nullptr;
inline FN_GenBuffers pfnGenBuffers = nullptr;
inline FN_DeleteBuffers pfnDeleteBuffers = nullptr;
inline FN_BindBuffer pfnBindBuffer = nullptr;
inline FN_BufferData pfnBufferData = nullptr;
inline FN_VertexAttribDivisor pfnVertexAttribDivisor = nullptr;
inline FN_DrawElementsInstanced pfnDrawElementsInstanced = nullptr;
inline FN_DisableVertexAttribArray pfnDisableVertexAttribArray = nullptr;
inline FN_FenceSync pfnFenceSync = nullptr;
inline FN_ClientWaitSync pfnClientWaitSync = nullptr;
inline FN_DeleteSync pfnDeleteSync = nullptr;
inline FN_MapBufferRange pfnMapBufferRange = nullptr;
inline FN_UnmapBuffer pfnUnmapBuffer = nullptr;
inline FN_MultiDrawElements pfnMultiDrawElements = nullptr;

// true solo si `init()` pudo resolver todas las funciones de OpenGL que el
// backend usa. Lo consultan los renderers antes de dibujar.
inline bool inicializado = false;

template <typename T>
inline void cargarFuncion(const char* nombre, T& destino) {
#if defined(FUNSHI_GLES3) || defined(__ANDROID__)
    if (!destino) destino = reinterpret_cast<T>(eglGetProcAddress(nombre));
#else
    if (!destino) destino = reinterpret_cast<T>(glfwGetProcAddress(nombre));
#endif
}

inline bool init() {
#if defined(FUNSHI_GLES3) || defined(__ANDROID__)
    // En OpenGL ES 3.0 todas las funciones core estan enlazadas en libGLESv3.
    pfnCreateShader = &glCreateShader;
    pfnShaderSource = &glShaderSource;
    pfnCompileShader = &glCompileShader;
    pfnGetShaderiv = &glGetShaderiv;
    pfnGetShaderInfoLog = &glGetShaderInfoLog;
    pfnDeleteShader = &glDeleteShader;
    pfnCreateProgram = &glCreateProgram;
    pfnAttachShader = &glAttachShader;
    pfnLinkProgram = &glLinkProgram;
    pfnGetProgramiv = &glGetProgramiv;
    pfnGetProgramInfoLog = &glGetProgramInfoLog;
    pfnDeleteProgram = &glDeleteProgram;
    pfnUseProgram = &glUseProgram;
    pfnGetUniformLocation = &glGetUniformLocation;
    pfnGetAttribLocation = &glGetAttribLocation;
    pfnUniformMatrix4fv = &glUniformMatrix4fv;
    pfnUniformMatrix3fv = &glUniformMatrix3fv;
    pfnUniform2fv = &glUniform2fv;
    pfnUniform3fv = &glUniform3fv;
    pfnUniform4fv = &glUniform4fv;
    pfnUniform1f = &glUniform1f;
    pfnUniform1i = &glUniform1i;
    pfnActiveTexture = &glActiveTexture;
    pfnGenVertexArrays = &glGenVertexArrays;
    pfnDeleteVertexArrays = &glDeleteVertexArrays;
    pfnBindVertexArray = &glBindVertexArray;
    pfnEnableVertexAttribArray = &glEnableVertexAttribArray;
    pfnVertexAttribPointer = &glVertexAttribPointer;
    pfnGenBuffers = &glGenBuffers;
    pfnDeleteBuffers = &glDeleteBuffers;
    pfnBindBuffer = &glBindBuffer;
    pfnBufferData = &glBufferData;
    pfnVertexAttribDivisor = &glVertexAttribDivisor;
    pfnDrawElementsInstanced = &glDrawElementsInstanced;
    pfnDisableVertexAttribArray = &glDisableVertexAttribArray;
    pfnFenceSync = reinterpret_cast<FN_FenceSync>(&glFenceSync);
    pfnClientWaitSync = reinterpret_cast<FN_ClientWaitSync>(&glClientWaitSync);
    pfnDeleteSync = reinterpret_cast<FN_DeleteSync>(&glDeleteSync);
    pfnMapBufferRange = &glMapBufferRange;
    pfnUnmapBuffer = &glUnmapBuffer;
#else
    cargarFuncion("glCreateShader", pfnCreateShader);
    cargarFuncion("glShaderSource", pfnShaderSource);
    cargarFuncion("glCompileShader", pfnCompileShader);
    cargarFuncion("glGetShaderiv", pfnGetShaderiv);
    cargarFuncion("glGetShaderInfoLog", pfnGetShaderInfoLog);
    cargarFuncion("glDeleteShader", pfnDeleteShader);
    cargarFuncion("glCreateProgram", pfnCreateProgram);
    cargarFuncion("glAttachShader", pfnAttachShader);
    cargarFuncion("glLinkProgram", pfnLinkProgram);
    cargarFuncion("glGetProgramiv", pfnGetProgramiv);
    cargarFuncion("glGetProgramInfoLog", pfnGetProgramInfoLog);
    cargarFuncion("glDeleteProgram", pfnDeleteProgram);
    cargarFuncion("glUseProgram", pfnUseProgram);
    cargarFuncion("glGetUniformLocation", pfnGetUniformLocation);
    cargarFuncion("glGetAttribLocation", pfnGetAttribLocation);
    cargarFuncion("glUniformMatrix4fv", pfnUniformMatrix4fv);
    cargarFuncion("glUniformMatrix3fv", pfnUniformMatrix3fv);
    cargarFuncion("glUniform2fv", pfnUniform2fv);
    cargarFuncion("glUniform3fv", pfnUniform3fv);
    cargarFuncion("glUniform4fv", pfnUniform4fv);
    cargarFuncion("glUniform1f", pfnUniform1f);
    cargarFuncion("glUniform1i", pfnUniform1i);
    cargarFuncion("glActiveTexture", pfnActiveTexture);
    cargarFuncion("glGenVertexArrays", pfnGenVertexArrays);
    cargarFuncion("glDeleteVertexArrays", pfnDeleteVertexArrays);
    cargarFuncion("glBindVertexArray", pfnBindVertexArray);
    cargarFuncion("glEnableVertexAttribArray", pfnEnableVertexAttribArray);
    cargarFuncion("glVertexAttribPointer", pfnVertexAttribPointer);
    cargarFuncion("glGenBuffers", pfnGenBuffers);
    cargarFuncion("glDeleteBuffers", pfnDeleteBuffers);
    cargarFuncion("glBindBuffer", pfnBindBuffer);
    cargarFuncion("glBufferData", pfnBufferData);
    cargarFuncion("glVertexAttribDivisor", pfnVertexAttribDivisor);
    cargarFuncion("glDrawElementsInstanced", pfnDrawElementsInstanced);
    cargarFuncion("glDisableVertexAttribArray", pfnDisableVertexAttribArray);
    cargarFuncion("glFenceSync", pfnFenceSync);
    cargarFuncion("glClientWaitSync", pfnClientWaitSync);
    cargarFuncion("glDeleteSync", pfnDeleteSync);
    cargarFuncion("glMapBufferRange", pfnMapBufferRange);
    cargarFuncion("glUnmapBuffer", pfnUnmapBuffer);
    cargarFuncion("glMultiDrawElements", pfnMultiDrawElements);
#endif

    // Resultado de la carga: el backend esta disponible solo si se pudieron
    // resolver TODAS las funciones que usa. Queda en una variable para que
    // `available()` no pueda discrepar con el retorno de `init()`.
    inicializado = pfnCreateShader && pfnShaderSource && pfnCompileShader &&
                   pfnGetShaderiv && pfnGetShaderInfoLog && pfnDeleteShader &&
                   pfnCreateProgram && pfnAttachShader && pfnLinkProgram &&
                   pfnGetProgramiv && pfnGetProgramInfoLog &&
                   pfnDeleteProgram && pfnUseProgram && pfnGetUniformLocation &&
                   pfnGetAttribLocation && pfnUniformMatrix4fv &&
                   pfnUniformMatrix3fv && pfnUniform2fv && pfnUniform3fv && pfnUniform4fv &&
                   pfnUniform1f && pfnUniform1i && pfnActiveTexture &&
                   pfnGenVertexArrays && pfnDeleteVertexArrays &&
                   pfnBindVertexArray && pfnEnableVertexAttribArray &&
                   pfnVertexAttribPointer && pfnGenBuffers &&
                   pfnDeleteBuffers && pfnBindBuffer && pfnBufferData;
    return inicializado;
}

// El backend esta disponible si la carga fue completa y exitosa. Comprobar
// una sola funcion dejaria pasar el caso en que falte cualquiera de las
// demas: los renderers avanzarian y llamarian un puntero de funcion nulo.
inline bool available() { return inicializado; }

// Instanciado disponible: las tres funciones opcionales se resolvieron.
inline bool instanciadoDisponible() {
    return inicializado && pfnVertexAttribDivisor && pfnDrawElementsInstanced &&
           pfnDisableVertexAttribArray;
}

// Lectura asincrona disponible: fences y mapeo de buffers resueltos.
inline bool lecturaAsincronaDisponible() {
    return inicializado && pfnFenceSync && pfnClientWaitSync && pfnDeleteSync &&
           pfnMapBufferRange && pfnUnmapBuffer;
}

} // namespace GLFuncs

#endif
