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
#include "EngineTime.h"

#include <chrono>
#include <thread>
#if !defined(__ANDROID__)
// glfwGetTime: solo el reloj de GLFW, sin ningun estado de GL encima.
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#endif

namespace {

double tiempoActualSegundos() {
#if defined(__ANDROID__)
    using Clock = std::chrono::steady_clock;
    static const auto inicio = Clock::now();
    return std::chrono::duration<double>(Clock::now() - inicio).count();
#else
    return glfwGetTime();
#endif
}

}  // namespace

void RelojCuadros::iniciar(double ahora) {
    ultimoCuadro = static_cast<float>(ahora);
    inicioVentanaFps = ultimoCuadro;
    cuadrosEnVentana = 0;
    fps = 0.0f;
}

void RelojCuadros::avanzar(double ahora) {
    const float actual = static_cast<float>(ahora);
    delta = actual - ultimoCuadro;
    ultimoCuadro = actual;
    ++cuadrosEnVentana;
    if (actual - inicioVentanaFps >= 1.0f) {
        fps = cuadrosEnVentana / (actual - inicioVentanaFps);
        cuadrosEnVentana = 0;
        inicioVentanaFps = actual;
    }
}

float RelojCuadros::restante(int fpsObjetivo, double ahora) const {
    const float duracionCuadro = 1.0f / fpsObjetivo;
    const float transcurrido = static_cast<float>(ahora) - ultimoCuadro;
    return duracionCuadro - transcurrido;
}

RelojCuadros Time::reloj;

void Time::start() {
    reloj.iniciar(tiempoActualSegundos());
}

void Time::update() {
    reloj.avanzar(tiempoActualSegundos());
}

float Time::getDeltaTime() {
    return (reloj.delta > 0.0001f) ? reloj.delta : 0.0001f;
}

float Time::getFPS() {
    return reloj.fps;
}

void Time::limitFPS(int targetFPS) {
    if (targetFPS <= 0) return;
    const float remainingTime = reloj.restante(targetFPS, tiempoActualSegundos());
    if (remainingTime > 0.0f) {
        std::this_thread::sleep_for(
            std::chrono::microseconds(static_cast<int>(remainingTime * 1000000 - 500)));
    }
    update();
}
