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
// Punto de entrada nativo Android (GameActivity + EGL + OpenGL ES 3.0 + ART).
#ifdef __ANDROID__

#include <EGL/egl.h>
#include "VersionMotor.h"
#include <GLES3/gl3.h>
#include <android/log.h>
#include <game-activity/native_app_glue/android_native_app_glue.h>
#include <imgui.h>
#include <imgui_impl_opengl3.h>
#include <jni.h>

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <memory>
#include <string>

#include "../../Rendering/Backend/IRenderBackend.h"
#include "../NucleoRuntimeJuego.h"
#include "GestorAssetsAndroid.h"
#if defined(FUNSHI_JAVA)
#include "../../Behaviour/Backends/BackendJava.h"
#endif

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "FunshiEngine", __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "FunshiEngine", __VA_ARGS__)
#ifndef FUNSHI_VERSION_STR
#define FUNSHI_VERSION_STR "0.5.6"
#endif

namespace {

struct EstadoAndroid {
    EGLDisplay display = EGL_NO_DISPLAY;
    EGLSurface surface = EGL_NO_SURFACE;
    EGLContext context = EGL_NO_CONTEXT;
    int ancho = 0;
    int alto = 0;
    bool activo = false;
    bool imguiActivo = false;
    int punteroPrimarioImgui = -1;
    NucleoRuntimeJuego nucleo;
    std::string directorioDatos;
};

bool iniciarEgl(EstadoAndroid& st, ANativeWindow* ventana) {
    st.display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (st.display == EGL_NO_DISPLAY) return false;
    if (!eglInitialize(st.display, nullptr, nullptr)) return false;

    const EGLint attribs[] = {
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_DEPTH_SIZE, 24, EGL_NONE
    };
    EGLConfig cfg = nullptr;
    EGLint numCfg = 0;
    if (!eglChooseConfig(st.display, attribs, &cfg, 1, &numCfg) || numCfg < 1) {
        return false;
    }
    const EGLint ctxAttribs[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
    st.surface = eglCreateWindowSurface(st.display, cfg, ventana, nullptr);
    st.context = eglCreateContext(st.display, cfg, EGL_NO_CONTEXT, ctxAttribs);
    if (st.surface == EGL_NO_SURFACE || st.context == EGL_NO_CONTEXT) {
        return false;
    }
    if (!eglMakeCurrent(st.display, st.surface, st.surface, st.context)) {
        return false;
    }
    eglQuerySurface(st.display, st.surface, EGL_WIDTH, &st.ancho);
    eglQuerySurface(st.display, st.surface, EGL_HEIGHT, &st.alto);
    return true;
}

void iniciarImGuiAndroid(EstadoAndroid& st) {
    if (st.imguiActivo) return;
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    io.DisplaySize = ImVec2(static_cast<float>(st.ancho),
                            static_cast<float>(st.alto));
    ImGui::StyleColorsDark();
    ImGui_ImplOpenGL3_Init("#version 300 es");
    st.imguiActivo = true;
}

void apagarImGuiAndroid(EstadoAndroid& st) {
    if (!st.imguiActivo) return;
    ImGui_ImplOpenGL3_Shutdown();
    ImGui::DestroyContext();
    st.imguiActivo = false;
}

void apagarEgl(EstadoAndroid& st) {
    apagarImGuiAndroid(st);
    if (st.display != EGL_NO_DISPLAY) {
        eglMakeCurrent(st.display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        if (st.context != EGL_NO_CONTEXT) eglDestroyContext(st.display, st.context);
        if (st.surface != EGL_NO_SURFACE) eglDestroySurface(st.display, st.surface);
        eglTerminate(st.display);
    }
    st.display = EGL_NO_DISPLAY;
    st.surface = EGL_NO_SURFACE;
    st.context = EGL_NO_CONTEXT;
}

void actualizarMargenesSeguros(android_app* app, EstadoAndroid& st) {
    if (!app || !app->activity) return;
    ARect cutout{0, 0, 0, 0};
    ARect sysBars{0, 0, 0, 0};
    GameActivity_getWindowInsets(
        app->activity, GAMECOMMON_INSETS_TYPE_DISPLAY_CUTOUT, &cutout);
    GameActivity_getWindowInsets(
        app->activity, GAMECOMMON_INSETS_TYPE_SYSTEM_BARS, &sysBars);

    // En pantalla completa inmersiva solo respetamos el cutout fisico (camara)
    // y barras del sistema realmente visibles; aplicamos simetria horizontal
    // para que los elementos centrados (menus) queden en el centro exacto.
    const float izqRaw = static_cast<float>(std::max({0, cutout.left, sysBars.left}));
    const float derRaw = static_cast<float>(std::max({0, cutout.right, sysBars.right}));
    const float horiz = std::max(izqRaw, derRaw);
    const float arr = static_cast<float>(std::max({0, cutout.top, sysBars.top}));
    const float aba = static_cast<float>(std::max({0, cutout.bottom, sysBars.bottom}));
    st.nucleo.fijarMargenesSegurosUI(horiz, horiz, arr, aba);
}

void manejarComando(android_app* app, int32_t cmd) {
    auto* st = static_cast<EstadoAndroid*>(app->userData);
    if (!st) return;
    switch (cmd) {
        case APP_CMD_INIT_WINDOW:
            if (app->window) {
                if (iniciarEgl(*st, app->window)) {
                    Rendering::Backend::activeBackend().init();
                    Rendering::Backend::registrarCapacidadesGrafico();
                    iniciarImGuiAndroid(*st);
                    st->nucleo.iniciar(st->directorioDatos);
                    st->activo = true;
                    LOGI("FunshiEngine Android iniciado (%dx%d)", st->ancho, st->alto);
                } else {
                    LOGE("No se pudo inicializar EGL OpenGL ES 3.0");
                }
            }
            break;
        case APP_CMD_TERM_WINDOW:
            st->activo = false;
            apagarEgl(*st);
            break;
        case APP_CMD_PAUSE:
            st->nucleo.pausar();
            break;
        case APP_CMD_RESUME:
            st->nucleo.reanudar();
            break;
        default:
            break;
    }
}

void procesarEntradaTactil(android_app* app, EstadoAndroid& st) {
    android_input_buffer* ib = android_app_swap_input_buffers(app);
    if (!ib) return;
    ImGuiIO* io = st.imguiActivo ? &ImGui::GetIO() : nullptr;
    for (uint64_t i = 0; i < ib->motionEventsCount; ++i) {
        const GameActivityMotionEvent& ev = ib->motionEvents[i];
        const int action = ev.action & AMOTION_EVENT_ACTION_MASK;
        const uint32_t actionIndex = static_cast<uint32_t>(
            (ev.action & AMOTION_EVENT_ACTION_POINTER_INDEX_MASK) >>
            AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT);
        const bool esEventoDeUnPuntero =
            action == AMOTION_EVENT_ACTION_POINTER_DOWN ||
            action == AMOTION_EVENT_ACTION_POINTER_UP;

        for (uint32_t p = 0; p < ev.pointerCount; ++p) {
            const auto& ptr = ev.pointers[p];
            const float x = GameActivityPointerAxes_getX(&ptr);
            const float y = GameActivityPointerAxes_getY(&ptr);

            NucleoRuntimeJuego::AccionToque tipo =
                NucleoRuntimeJuego::AccionToque::Mover;
            if (action == AMOTION_EVENT_ACTION_CANCEL) {
                tipo = NucleoRuntimeJuego::AccionToque::Cancelar;
            } else if (action == AMOTION_EVENT_ACTION_DOWN ||
                       (action == AMOTION_EVENT_ACTION_POINTER_DOWN &&
                        p == actionIndex)) {
                tipo = NucleoRuntimeJuego::AccionToque::Presionar;
            } else if (action == AMOTION_EVENT_ACTION_UP ||
                       (action == AMOTION_EVENT_ACTION_POINTER_UP &&
                        p == actionIndex)) {
                tipo = NucleoRuntimeJuego::AccionToque::Soltar;
            } else if (esEventoDeUnPuntero) {
                tipo = NucleoRuntimeJuego::AccionToque::Mover;
            }

            st.nucleo.inyectarToque(ptr.id, tipo, x, y);

            if (io) {
                if (tipo == NucleoRuntimeJuego::AccionToque::Presionar &&
                    st.punteroPrimarioImgui < 0) {
                    st.punteroPrimarioImgui = ptr.id;
                }
                if (ptr.id == st.punteroPrimarioImgui) {
                    if (tipo == NucleoRuntimeJuego::AccionToque::Soltar ||
                        tipo == NucleoRuntimeJuego::AccionToque::Cancelar) {
                        io->AddMouseButtonEvent(0, false);
                        io->AddMousePosEvent(-1e6f, -1e6f);
                        st.punteroPrimarioImgui = -1;
                    } else {
                        io->AddMousePosEvent(x, y);
                        if (tipo == NucleoRuntimeJuego::AccionToque::Presionar) {
                            io->AddMouseButtonEvent(0, true);
                        }
                    }
                }
            }
        }
        if (action == AMOTION_EVENT_ACTION_CANCEL) {
            st.punteroPrimarioImgui = -1;
        }
    }
    android_app_clear_motion_events(ib);
}

}  // namespace

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM* vm, void*) {
#if defined(FUNSHI_JAVA)
    BackendJava::adoptarJvmExterna(vm);
#endif
    return JNI_VERSION_1_6;
}

extern "C" void android_main(android_app* app) {
    EstadoAndroid st;
    app->userData = &st;
    app->onAppCmd = manejarComando;

    if (app->activity && app->activity->internalDataPath &&
        app->activity->internalDataPath[0] != '\0') {
        setenv("FUNSHI_SAVE_DIR", app->activity->internalDataPath, 1);
    }
    if (app->activity && app->activity->assetManager && app->activity->internalDataPath) {
        GestorAssetsAndroid::sincronizarAssetsADisco(
            app->activity->assetManager,
            app->activity->internalDataPath,
            FUNSHI_VERSION_STR " " __DATE__ " " __TIME__,
            st.directorioDatos);
    }

    auto ultimo = std::chrono::steady_clock::now();
    while (!app->destroyRequested) {
        int events = 0;
        android_poll_source* source = nullptr;
        while (ALooper_pollOnce(st.activo ? 0 : -1, nullptr, &events,
                                reinterpret_cast<void**>(&source)) >= 0) {
            if (source) source->process(app, source);
            if (app->destroyRequested) break;
        }
        if (app->destroyRequested) break;

        procesarEntradaTactil(app, st);

        const auto ahora = std::chrono::steady_clock::now();
        const float dt = std::chrono::duration<float>(ahora - ultimo).count();
        ultimo = ahora;

        if (st.activo && st.display != EGL_NO_DISPLAY && st.surface != EGL_NO_SURFACE) {
            eglQuerySurface(st.display, st.surface, EGL_WIDTH, &st.ancho);
            eglQuerySurface(st.display, st.surface, EGL_HEIGHT, &st.alto);
            actualizarMargenesSeguros(app, st);
            if (st.imguiActivo && st.ancho > 0 && st.alto > 0) {
                ImGuiIO& io = ImGui::GetIO();
                io.DisplaySize = ImVec2(static_cast<float>(st.ancho),
                                        static_cast<float>(st.alto));
                io.DeltaTime = (dt > 0.0001f) ? dt : (1.0f / 60.0f);
                ImGui_ImplOpenGL3_NewFrame();
                ImGui::NewFrame();
            }
            st.nucleo.pasoFrame(dt, st.ancho, st.alto);
            if (st.imguiActivo) {
                ImGui::Render();
                ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
                // ImGui cambia el estado de GL por su cuenta (programa,
                // mezcla, texturas): el backend olvida lo que tenia anotado.
                Rendering::Backend::activeBackend().invalidarEstadoCacheado();
            }
            eglSwapBuffers(st.display, st.surface);
        }
    }

    st.nucleo.apagar();
    apagarEgl(st);
}

#endif  // __ANDROID__
