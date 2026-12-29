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
#ifndef VENTANA_H
#define VENTANA_H

// _HAS_STD_BYTE=0 DEBE ir ANTES de cualquier include de stdlib en Windows
// para evitar colision con typedef 'byte' de rpcndr.h vs std::byte (C++17)
#ifdef _WIN32
#define _HAS_STD_BYTE 0
#endif

#if defined(__ANDROID__)
struct GLFWwindow;
#else
// Solo el tipo GLFWwindow; el contexto/estado GL vive en el backend.
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#endif

#include <string>

class Ventana {
private:
    static Ventana* instance;
    GLFWwindow* window = nullptr;
    int width = 800;
    int height = 600;
    bool pantallaCompleta_ = false;
    bool vsync_ = true;
    int posXVentana_ = 100;
    int posYVentana_ = 100;
    int anchoVentana_ = 800;
    int altoVentana_ = 600;

public:
    struct EstadoVentana {
        int ancho = 800;
        int alto = 600;
        int posX = 100;
        int posY = 100;
        int anchoVentana = 800;
        int altoVentana = 600;
        bool pantallaCompleta = false;
        bool maximizada = false;
        bool vsync = true;
        bool valido = false;
    };

    Ventana();
    ~Ventana();
    static Ventana& getInstance();
    static Ventana* getInstanceOrNull() noexcept { return instance; }
    GLFWwindow* getWindow();
    int getWidth() const;
    int getHeight() const;
    bool setResolucion(int ancho, int alto);
    bool setPantallaCompleta(bool activo);
    bool esPantallaCompleta() const noexcept { return pantallaCompleta_; }
    bool setVsync(bool activo);
    bool esVsync() const noexcept { return vsync_; }
    EstadoVentana capturarEstado() const;
    void restaurarEstado(const EstadoVentana& estado);
    int initVentana(const std::string& titulo = "FunshiEngineGL",
                    bool cargarIconoEditor = true);
    void redimension(int ventanaWidthEjeX, int ventanaHeightEjeY);
};

#endif
