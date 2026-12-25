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
#ifndef DORMIRPRUEBAS_H
#define DORMIRPRUEBAS_H

// Pausa corta y precisa para las pruebas que bombean la red por loopback.
//
// En Windows, std::this_thread::sleep_for redondea hacia arriba al tic del
// temporizador del sistema (hasta 15,6 ms): un bombeo de "2 ms" por paso
// tardaba 5-8 veces mas que en Linux y las suites de red llegaban a 26 s. El
// temporizador de alta resolucion (Windows 10 1803+) espera lo pedido sin
// cambiar la resolucion global del sistema. Si no existe, se usa sleep_for.
// Incluir despues de los encabezados de red (winsock2.h antes que windows.h).

#include <chrono>
#include <thread>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 0x00000002
#endif
#endif

namespace DormirPruebas {

inline void ms(int milisegundos) {
#ifdef _WIN32
    struct Temporizador {
        HANDLE h = CreateWaitableTimerExW(nullptr, nullptr,
                                          CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
                                          TIMER_ALL_ACCESS);
        ~Temporizador() {
            if (h) CloseHandle(h);
        }
    };
    thread_local Temporizador temporizador;
    if (temporizador.h) {
        LARGE_INTEGER vence;
        // Negativo = relativo, en unidades de 100 ns.
        vence.QuadPart = -static_cast<LONGLONG>(milisegundos) * 10000;
        if (SetWaitableTimer(temporizador.h, &vence, 0, nullptr, nullptr, FALSE) &&
            WaitForSingleObject(temporizador.h, INFINITE) == WAIT_OBJECT_0)
            return;
    }
#endif
    std::this_thread::sleep_for(std::chrono::milliseconds(milisegundos));
}

}  // namespace DormirPruebas

#endif
