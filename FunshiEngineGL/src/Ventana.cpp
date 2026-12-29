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

// Windows.h ANTES del header propio y de la stdlib, para que
// _HAS_STD_BYTE=0 surta efecto antes de que la stdlib defina std::byte.
#ifdef _WIN32
#define _HAS_STD_BYTE 0
#include <windows.h>
#else
#include <unistd.h>
#endif

#include "Ventana.h"

#include <fstream>
#include <iostream>
#include <vector>

#include "Rendering/Backend/IRenderBackend.h"
#include <stb_image/stb_image.h>

namespace {

// Directorio del ejecutable (mismo criterio que IconosGUI: no depende del cwd
// desde el que se lance el engine).
std::string directorioEjecutable() {
#ifdef _WIN32
    char exe[4096] = {};
    DWORD n = GetModuleFileNameA(nullptr, exe, sizeof(exe));
    if (n == 0 || n >= sizeof(exe)) return "";
    const std::string path(exe, static_cast<std::size_t>(n));
    const std::size_t sep = path.find_last_of("\\/");
    return (sep == std::string::npos) ? "" : path.substr(0, sep + 1);
#else
    char link[4096] = {};
    const ssize_t n = readlink("/proc/self/exe", link, sizeof(link) - 1);
    if (n <= 0) return "";
    link[n] = '\0';
    const std::string path(link);
    const std::size_t sep = path.find_last_of('/');
    return (sep == std::string::npos) ? "" : path.substr(0, sep + 1);
#endif
}

// Ruta del logo del motor (busqueda identica a IconosGUI: junto al ejecutable
// o un nivel arriba, y fallback relativo al cwd). El logo esta en
// Imagenes/Logo/.
std::string ubicarLogoVentana() {
    const char* nombres[] = {
        "Logo/FunshiEngineGL_Isotipo_Blanco.png",
        "FunshiEngineGL_Isotipo_Blanco.png",
        "logo_256.png",
        "Logo/logo_256.png",
    };
    const std::string exeDir = directorioEjecutable();
    std::vector<std::string> carpetas;
    if (!exeDir.empty()) {
        carpetas.push_back(exeDir + "Imagenes/");
        carpetas.push_back(exeDir + "../Imagenes/");
        carpetas.push_back(exeDir + "../FunshiEngineGL/Imagenes/");
        carpetas.push_back(exeDir + "../../Imagenes/");
        carpetas.push_back(exeDir + "../../../Imagenes/");
    }
    const char* rutasCwd[] = {
        "Imagenes/", "../Imagenes/", "../../Imagenes/", "../../../Imagenes/"
    };
    for (const char* carpeta : rutasCwd) carpetas.emplace_back(carpeta);
    for (const std::string& carpeta : carpetas) {
        for (const char* nombre : nombres) {
            const std::string ruta = carpeta + nombre;
            std::ifstream archivo(ruta.c_str(), std::ios::binary);
            if (archivo.good()) return ruta;
        }
    }
    return "";
}

// Logo en la barra de titulo de la ventana (el icono que muestra el sistema
// junto al nombre de la aplicacion). GLFW no soporta iconos en macOS, en el
// resto el WM lo escala solo; si el PNG no aparece (build sin Imagenes/) se
// omite sin romper el arranque.
#if !defined(__ANDROID__)
void aplicarIconoVentana(GLFWwindow* window) {
#ifdef __APPLE__
    (void)window;
    return;
#else
    const std::string ruta = ubicarLogoVentana();
    if (ruta.empty()) return;
    int ancho = 0, alto = 0, canales = 0;
    unsigned char* pixeles =
        stbi_load(ruta.c_str(), &ancho, &alto, &canales, 4);
    if (!pixeles || ancho < 1 || alto < 1) {
        if (pixeles) stbi_image_free(pixeles);
        return;
    }
    GLFWimage icono = {ancho, alto, pixeles};
    glfwSetWindowIcon(window, 1, &icono);
    stbi_image_free(pixeles);
#endif
}
#endif

} // namespace

Ventana* Ventana::instance = nullptr;

Ventana::Ventana() {
    instance = this;
}

Ventana::~Ventana() {
#if !defined(__ANDROID__)
    if (window) {
        glfwDestroyWindow(window);
        window = nullptr;
    }
#endif
    if (instance == this) {
        instance = nullptr;
    }
}

Ventana& Ventana::getInstance() {
    return *instance;
}

GLFWwindow* Ventana::getWindow() {
    return window;
}

int Ventana::getWidth() const {
    return width;
}

int Ventana::getHeight() const {
    return height;
}

int Ventana::initVentana(const std::string& titulo, bool cargarIconoEditor) {
#if defined(__ANDROID__)
    (void)titulo;
    (void)cargarIconoEditor;
    // En Android la ventana y el contexto EGL los gestiona GameActivity/MainAndroid.
    return Rendering::Backend::activeBackend().init() ? 0 : -1;
#else
    if (!glfwInit()) return -1;

    // El engine pide un contexto 3.3 core: todo el render es moderno (shaders,
    // VBO/VAO, FBO) y no queda ninguna llamada a estado fijo, asi que el perfil
    // de compatibilidad no aporta nada y solo suma funciones deprecated que
    // podrian tapar un camino moderno mal migrado. 3.3 es el piso que exige
    // GLSL 330 (layout in/out). Si el driver no puede darlo, glfwCreateWindow
    // devuelve null y se aborta con un mensaje claro en vez de seguir hasta que
    // falle el primer dibujo.
    //
    // Primero se intenta 4.3 core (shaders de computo, dibujo indirecto) para
    // saber con certeza que caminos opcionales hay; si el driver no llega
    // (macOS se queda en 4.1, GPUs viejas en 3.3), se vuelve a 3.3 core. El
    // render es el mismo en los dos: lo extra solo se usa si esta.
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    // Forward compatible: descarta el codigo deprecated que un driver podria
    // exponer por extensions y mantiene el contexto en 3.3 core puro.
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);

    // Identificador estable en X11/Wayland para que el dock/barra de tareas
    // asocie la ventana al .desktop y muestre el icono de FunshiEngineGL.
#ifdef GLFW_X11_CLASS_NAME
    glfwWindowHintString(GLFW_X11_CLASS_NAME, "FunshiEngineGL");
    glfwWindowHintString(GLFW_X11_INSTANCE_NAME, "FunshiEngineGL");
#endif
#ifdef GLFW_WAYLAND_APP_ID
    glfwWindowHintString(GLFW_WAYLAND_APP_ID, "FunshiEngineGL");
#endif

    // Antialiasing por multisampling (4x): el contexto por defecto de GLFW se
    // crea sin samples y las lineas (grilla, ejes, wireframes) se ven
    // escalonadas ("a dientes"). Con MSAA el framebuffer se suaviza entero.
    const char* tituloEfectivo =
        titulo.empty() ? "FunshiEngineGL" : titulo.c_str();
    glfwWindowHint(GLFW_SAMPLES, 4);
    {
        // Que no haya 4.3 no es un error: se calla el aviso de GLFW de este
        // intento y se sigue con 3.3.
        GLFWerrorfun avisoPrevio = glfwSetErrorCallback(nullptr);
        window = glfwCreateWindow(width, height, tituloEfectivo, nullptr, nullptr);
        glfwSetErrorCallback(avisoPrevio);
    }
    if (!window) {
        // Sin 4.3: el piso de siempre, 3.3 core.
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        window = glfwCreateWindow(width, height, tituloEfectivo, nullptr, nullptr);
    }
    if (!window) {
        // Driver sin framebuffer multisampleado: se reintenta sin MSAA antes
        // de abortar (la escena se dibuja igual, solo sin suavizado de lineas).
        glfwWindowHint(GLFW_SAMPLES, 0);
        window = glfwCreateWindow(width, height, tituloEfectivo, nullptr, nullptr);
        if (!window) {
            std::cerr << "[Ventana] No se pudo crear un contexto OpenGL 3.3 core."
                      << " El driver de la GPU no lo soporta o esta actualizado."
                      << std::endl;
            glfwTerminate();
            return -1;
        }
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(vsync_ ? 1 : 0);
    anchoVentana_ = width;
    altoVentana_ = height;
    // El icono de la barra de titulo del editor solo se busca cuando corre el
    // editor; el juego exportado aplica su propio icono desde JuegoExportado.json.
    if (cargarIconoEditor) aplicarIconoVentana(window);
    // Carga de las funciones modernas de GL por puntero. Se hace aqui, con el
    // contexto ya activo, y no es opcional: si falta alguna, el engine no sabe
    // dibujar. Los renderers igual la consultan por available() antes de su
    // primer uso, pero llegar hasta aca sin las funciones seria un fallo
    // silencioso en pantalla negra.
    if (!Rendering::Backend::activeBackend().init()) {
        std::cerr << "[Ventana] El driver no expone las funciones de OpenGL 3.3 "
                     "que el engine necesita (shaders, VBO/VAO, uniforms)."
                  << std::endl;
        glfwDestroyWindow(window);
        window = nullptr;
        glfwTerminate();
        return -1;
    }
    // Info del contexto (GPU, versiones, perfil): lo reporta el backend; aca
    // solo se imprime para los logs de arranque.
    std::cout << Rendering::Backend::activeBackend().diagnosticoGPU()
              << std::endl;
    Rendering::Backend::registrarCapacidadesGrafico();
    return 0;
#endif
}

void Ventana::redimension(int ventanaWidthEjeX, int ventanaHeightEjeY) {
    width = ventanaWidthEjeX;
    height = ventanaHeightEjeY;
    if (!pantallaCompleta_ && width > 0 && height > 0) {
        anchoVentana_ = width;
        altoVentana_ = height;
    }
    // El viewport del framebuffer lo fija el backend; las matrices de proyec-
    // cion se establecen cada frame en la pasada de la escena (no viven aca).
    Rendering::Backend::activeBackend().setViewport(0, 0, width, height);
}

bool Ventana::setResolucion(int ancho, int alto) {
    if (ancho < 320 || alto < 240) return false;
    width = ancho;
    height = alto;
    if (!pantallaCompleta_) {
        anchoVentana_ = ancho;
        altoVentana_ = alto;
    }
#if !defined(__ANDROID__)
    if (!window) return true;
    if (pantallaCompleta_) {
        if (GLFWmonitor* mon = glfwGetPrimaryMonitor()) {
            const GLFWvidmode* mode = glfwGetVideoMode(mon);
            const int hz = mode ? mode->refreshRate : GLFW_DONT_CARE;
            glfwSetWindowMonitor(window, mon, 0, 0, ancho, alto, hz);
        }
    } else {
        glfwSetWindowSize(window, ancho, alto);
    }
#endif
    return true;
}

bool Ventana::setPantallaCompleta(bool activo) {
    if (pantallaCompleta_ == activo) return true;
#if !defined(__ANDROID__)
    if (window) {
        if (activo) {
            glfwGetWindowPos(window, &posXVentana_, &posYVentana_);
            glfwGetWindowSize(window, &anchoVentana_, &altoVentana_);
            if (anchoVentana_ < 320) anchoVentana_ = 800;
            if (altoVentana_ < 240) altoVentana_ = 600;
            if (GLFWmonitor* mon = glfwGetPrimaryMonitor()) {
                const GLFWvidmode* mode = glfwGetVideoMode(mon);
                if (mode) {
                    glfwSetWindowMonitor(window, mon, 0, 0, mode->width,
                                         mode->height, mode->refreshRate);
                    width = mode->width;
                    height = mode->height;
                }
            }
        } else {
            glfwSetWindowMonitor(window, nullptr, posXVentana_, posYVentana_,
                                 anchoVentana_, altoVentana_, 0);
            width = anchoVentana_;
            height = altoVentana_;
        }
    }
#endif
    pantallaCompleta_ = activo;
    return true;
}

bool Ventana::setVsync(bool activo) {
    vsync_ = activo;
#if !defined(__ANDROID__)
    if (window) {
        glfwSwapInterval(activo ? 1 : 0);
    }
#endif
    return true;
}

Ventana::EstadoVentana Ventana::capturarEstado() const {
    EstadoVentana est;
    est.ancho = width;
    est.alto = height;
    est.posX = posXVentana_;
    est.posY = posYVentana_;
    est.anchoVentana = anchoVentana_;
    est.altoVentana = altoVentana_;
    est.pantallaCompleta = pantallaCompleta_;
    est.vsync = vsync_;
#if !defined(__ANDROID__)
    if (window) {
        est.maximizada = (glfwGetWindowAttrib(window, GLFW_MAXIMIZED) == GLFW_TRUE);
        if (!pantallaCompleta_) {
            int wx = est.posX, wy = est.posY, ww = est.ancho, wh = est.alto;
            glfwGetWindowPos(window, &wx, &wy);
            glfwGetWindowSize(window, &ww, &wh);
            if (ww >= 320 && wh >= 240) {
                est.ancho = ww;
                est.alto = wh;
                est.anchoVentana = ww;
                est.altoVentana = wh;
                est.posX = wx;
                est.posY = wy;
            }
        }
    }
#endif
    est.valido = true;
    return est;
}

void Ventana::restaurarEstado(const EstadoVentana& estado) {
    if (!estado.valido) return;
    posXVentana_ = estado.posX;
    posYVentana_ = estado.posY;
    anchoVentana_ = (estado.anchoVentana >= 320) ? estado.anchoVentana : 800;
    altoVentana_ = (estado.altoVentana >= 240) ? estado.altoVentana : 600;
    if (pantallaCompleta_ != estado.pantallaCompleta) {
        setPantallaCompleta(estado.pantallaCompleta);
    }
#if !defined(__ANDROID__)
    if (window) {
        if (!estado.pantallaCompleta) {
            if (estado.maximizada) {
                glfwMaximizeWindow(window);
            } else {
                if (glfwGetWindowAttrib(window, GLFW_MAXIMIZED) == GLFW_TRUE) {
                    glfwRestoreWindow(window);
                }
                glfwSetWindowPos(window, posXVentana_, posYVentana_);
                glfwSetWindowSize(window, anchoVentana_, altoVentana_);
            }
            int ww = anchoVentana_, wh = altoVentana_;
            glfwGetWindowSize(window, &ww, &wh);
            if (ww >= 320 && wh >= 240) {
                width = ww;
                height = wh;
            }
        } else if (estado.ancho >= 320 && estado.alto >= 240 &&
                   (width != estado.ancho || height != estado.alto)) {
            setResolucion(estado.ancho, estado.alto);
        }
    } else
#endif
    {
        width = (estado.ancho >= 320) ? estado.ancho : anchoVentana_;
        height = (estado.alto >= 240) ? estado.alto : altoVentana_;
        pantallaCompleta_ = estado.pantallaCompleta;
    }
    setVsync(estado.vsync);
}
