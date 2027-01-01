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
#include "../Estadisticas/EstadisticasCuadro.h"

namespace Rendering::Backend {

// ---------------------------------------------------------------------------
// Estado de la pasada y del framebuffer
// ---------------------------------------------------------------------------

void OpenGL3Backend::setViewport(int x, int y, int width, int height) {
    if (width <= 0 || height <= 0) return;
    glViewport(x, y, width, height);
}

void OpenGL3Backend::clearScreen(const float color[3]) {
    if (color) glClearColor(color[0], color[1], color[2], 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void OpenGL3Backend::clearScreenRgba(const float color[4]) {
    if (color) glClearColor(color[0], color[1], color[2], color[3]);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

void OpenGL3Backend::clearDepth() {
    glClear(GL_DEPTH_BUFFER_BIT);
}

void OpenGL3Backend::applyBaseState() {
    // Estado del contexto recien creado: solo lo que el pipeline moderno
    // necesita (profundidad y multisample del framebuffer de la ventana).
    // La iluminacion viaja como uniforms y la transformacion como matriz
    // modelo, asi que no hay estado fijo que dejar activo.
    cache_.invalidar();
    setDepthTestEnabled(true);
    setDepthFunc(kDepthFuncLess);
    // Caras: sin descarte y frente antihorario hasta que una malla lo pida.
    glCullFace(GL_BACK);
    descarteCaras_ = -1;
    frenteHorario_ = -1;
    setDescarteCarasTraseras(false);
    setFrenteHorario(false);
#if !defined(FUNSHI_GLES3) && !defined(__ANDROID__)
    // Activacion explicita del framebuffer multisampleado (se pidio 4x en la
    // creacion del contexto): suaviza los bordes de la geometria, incluidas las
    // lineas expandidas a quads, sin depender de glLineSmooth (que no existe en
    // un perfil core).
    glEnable(GL_MULTISAMPLE);
#endif
}

void OpenGL3Backend::invalidarEstadoCacheado() {
    cache_.invalidar();
    // El estado de caras tambien lo cambia quien dibuja por fuera del backend.
    descarteCaras_ = -1;
    frenteHorario_ = -1;
}

void OpenGL3Backend::setClearColor(const float color[3]) {
    glClearColor(color ? color[0] : 0.f, color ? color[1] : 0.f,
                 color ? color[2] : 0.f, 1.0f);
}

const char* OpenGL3Backend::diagnosticoGPU() const {
#ifndef GL_SHADING_LANGUAGE_VERSION
#define GL_SHADING_LANGUAGE_VERSION 0x8B30
#endif
#ifndef GL_CONTEXT_PROFILE_MASK
#define GL_CONTEXT_PROFILE_MASK 0x9126
#define GL_CONTEXT_CORE_PROFILE_BIT 0x00000001
#define GL_CONTEXT_COMPATIBILITY_PROFILE_BIT 0x00000002
#endif
    static thread_local char buffer[576];
    GLint perfil = 0;
    glGetIntegerv(GL_CONTEXT_PROFILE_MASK, &perfil);
    std::snprintf(
        buffer, sizeof(buffer),
        "[GPU] %s\n[GL_VERSION] %s\n[GLSL] %s\n[Perfil GL] %d (1=core, "
        "2=compatibilidad, 0=desconocido/legacy)",
        glGetString(GL_RENDERER)
            ? reinterpret_cast<const char*>(glGetString(GL_RENDERER))
            : "(no disponible)",
        glGetString(GL_VERSION)
            ? reinterpret_cast<const char*>(glGetString(GL_VERSION))
            : "(no disponible)",
        glGetString(GL_SHADING_LANGUAGE_VERSION)
            ? reinterpret_cast<const char*>(
                  glGetString(GL_SHADING_LANGUAGE_VERSION))
            : "(no disponible)",
        static_cast<int>(perfil));
    return buffer;
}

CapacidadesGrafico OpenGL3Backend::capacidades() const {
#ifndef GL_MAJOR_VERSION
#define GL_MAJOR_VERSION 0x821B
#define GL_MINOR_VERSION 0x821C
#endif
    CapacidadesGrafico c;
    GLint mayor = 0, menor = 0;
    glGetIntegerv(GL_MAJOR_VERSION, &mayor);
    glGetIntegerv(GL_MINOR_VERSION, &menor);
    if (mayor <= 0) return c;  // sin contexto
    c.versionMayor = mayor;
    c.versionMenor = menor;
    const int v = mayor * 10 + menor;
#if defined(FUNSHI_GLES3) || defined(__ANDROID__)
    c.esGLES = true;
    c.compute = v >= 31;
    c.drawIndirect = v >= 31;
    c.multiDraw = false;  // solo con extension; se dibuja rango por rango
    c.lecturaAsincrona = v >= 30 && GLFuncs::lecturaAsincronaDisponible();
#else
    c.compute = v >= 43;
    c.drawIndirect = v >= 40;
    c.multiDraw = GLFuncs::pfnMultiDrawElements != nullptr;  // GL 1.4
    c.lecturaAsincrona = v >= 32 && GLFuncs::lecturaAsincronaDisponible();
#endif
    return c;
}

void OpenGL3Backend::setBlendEnabled(bool enabled) {
    if (enabled) {
        if (cache_.mezcla(true)) glEnable(GL_BLEND);
        aplicarBlend();
    } else if (cache_.mezcla(false)) {
        glDisable(GL_BLEND);
    }
}

void OpenGL3Backend::setDescarteCarasTraseras(bool activo) {
    const int valor = activo ? 1 : 0;
    if (descarteCaras_ == valor) return;
    descarteCaras_ = valor;
    if (activo) glEnable(GL_CULL_FACE); else glDisable(GL_CULL_FACE);
}

void OpenGL3Backend::setFrenteHorario(bool horario) {
    const int valor = horario ? 1 : 0;
    if (frenteHorario_ == valor) return;
    frenteHorario_ = valor;
    glFrontFace(horario ? GL_CW : GL_CCW);
}

void OpenGL3Backend::setBlendMode(BlendMode mode) {
    modoBlend_ = mode;
    aplicarBlend();
}

void OpenGL3Backend::aplicarBlend() {
    // Usar glBlendFuncSeparate cuando este disponible para conservar el canal
    // alpha del FBO (SceneView) en 1.0 al mezclar sprites/elementos 2D con
    // transparencia; si no, ImGui vuelve a multiplicar por ese alpha y el
    // fondo del panel se transparenta a traves de los sprites.
    // La funcion solo cambia con el modo: si ya es la del modo vigente no se
    // vuelve a fijar.
    if (!cache_.funcionMezcla(static_cast<int>(modoBlend_))) return;
#if defined(FUNSHI_GLES3) || defined(__ANDROID__)
    if (modoBlend_ == BlendMode::Additive) {
        glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE, GL_ZERO, GL_ONE);
    } else {
        glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE,
                            GL_ONE_MINUS_SRC_ALPHA);
    }
#else
    cargar("glBlendFuncSeparate", pfnBlendFuncSeparate);
    if (pfnBlendFuncSeparate) {
        if (modoBlend_ == BlendMode::Additive) {
            pfnBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE, GL_ZERO, GL_ONE);
        } else {
            pfnBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE,
                                 GL_ONE_MINUS_SRC_ALPHA);
        }
        return;
    }
    if (modoBlend_ == BlendMode::Additive) {
        // Sumar el color: el fuego y las chispas brillan sobre el fondo.
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    } else {
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }
#endif
}

void OpenGL3Backend::setDepthTestEnabled(bool enabled) {
    if (!cache_.pruebaProfundidad(enabled)) return;
    if (enabled) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
}

void OpenGL3Backend::setDepthMask(bool enabled) {
    if (cache_.mascaraProfundidad(enabled)) glDepthMask(enabled ? GL_TRUE : GL_FALSE);
}

void OpenGL3Backend::setPolygonOffset(bool enabled, float factor, float units) {
    if (enabled) {
        if (cache_.desplazamiento(true)) glEnable(GL_POLYGON_OFFSET_FILL);
        if (cache_.valoresDesplazamiento(factor, units)) glPolygonOffset(factor, units);
    } else if (cache_.desplazamiento(false)) {
        glDisable(GL_POLYGON_OFFSET_FILL);
    }
}

void OpenGL3Backend::setDepthFunc(DepthFunc func) {
    glDepthFunc(func == DepthFunc::LessEqual ? GL_LEQUAL : GL_LESS);
}

bool OpenGL3Backend::supportsWireframe() const {
#if !defined(FUNSHI_GLES3) && !defined(__ANDROID__)
    return true;
#else
    return false;
#endif
}

void OpenGL3Backend::setWireframeEnabled(bool enabled) {
#if !defined(FUNSHI_GLES3) && !defined(__ANDROID__)
    glPolygonMode(GL_FRONT_AND_BACK, enabled ? GL_LINE : GL_FILL);
#else
    (void)enabled;
#endif
}

bool OpenGL3Backend::readWindowPixels(int width, int height, std::vector<unsigned char>& rgba) {
    if (width <= 0 || height <= 0) return false;
    rgba.assign(static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 4, 0);
    // Errores previos de otros pasos no cuentan para esta lectura.
    for (int i = 0; i < 16 && glGetError() != GL_NO_ERROR; ++i) {
    }
    // Se lee del back buffer de la ventana (FBO 0) con filas sin relleno.
    if (pfnBindFramebuffer) pfnBindFramebuffer(GL_FRAMEBUFFER, 0);
    glReadBuffer(GL_BACK);
    GLint alineacion = 4;
    glGetIntegerv(GL_PACK_ALIGNMENT, &alineacion);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
    glPixelStorei(GL_PACK_ALIGNMENT, alineacion);
    return glGetError() == GL_NO_ERROR;
}

// ---------------------------------------------------------------------------
// Pasada a pantalla completa (sin atributos)
// ---------------------------------------------------------------------------

void OpenGL3Backend::shutdown() {
    if (vboInstancias_ != 0 && GLFuncs::pfnDeleteBuffers) {
        GLFuncs::pfnDeleteBuffers(1, &vboInstancias_);
        vboInstancias_ = 0;
    }
    if (vaoPantallaCompleta_ != 0) {
        if (GLFuncs::pfnDeleteVertexArrays) {
            GLFuncs::pfnDeleteVertexArrays(1, &vaoPantallaCompleta_);
        }
        vaoPantallaCompleta_ = 0;
    }
}

void OpenGL3Backend::drawFullscreenTriangle() {
    // El VAO se crea una sola vez y queda vacio a proposito: el shader de la
    // pasada no declara atributos (arma los tres vertices con gl_VertexID), pero
    // un contexto core exige un VAO ligado para CUALQUIER dibujo. Sin el, el
    // glDrawArrays se rechaza con GL_INVALID_OPERATION y no dibuja nada, que es
    // lo que dejaba el viewport con el color de limpieza del framebuffer.
    if (vaoPantallaCompleta_ == 0) {
        if (!GLFuncs::pfnGenVertexArrays) return;
        GLFuncs::pfnGenVertexArrays(1, &vaoPantallaCompleta_);
        if (vaoPantallaCompleta_ == 0) return;
    }
    GLFuncs::pfnBindVertexArray(vaoPantallaCompleta_);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    GLFuncs::pfnBindVertexArray(0);
    Rendering::Estadisticas::global().registrarDibujo(1);
}

// ---------------------------------------------------------------------------
// Backend activo (singleton del proceso con un solo contexto de OpenGL).
// ---------------------------------------------------------------------------

IRenderBackend& activeBackend() {
    static OpenGL3Backend backend;
    return backend;
}

void registrarCapacidadesGrafico() {
    const CapacidadesGrafico c = activeBackend().capacidades();
    Rendering::Estadisticas::global().fijarCapacidades(c);
    std::printf("[Capacidades] %s %d.%d: computo %s, dibujo indirecto %s, "
                "multidibujo %s, lectura asincrona %s\n",
                c.esGLES ? "GLES" : "GL", c.versionMayor, c.versionMenor,
                c.compute ? "si" : "no", c.drawIndirect ? "si" : "no",
                c.multiDraw ? "si" : "no", c.lecturaAsincrona ? "si" : "no");
}

}  // namespace Rendering::Backend
