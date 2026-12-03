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
#include "EscalaInterfaz.h"

#include <algorithm>

namespace EscalaInterfaz {
namespace {
float gPreferencia = 0.0f;
float gMonitor = 1.0f;
float gUltimaInformada = -1.0f;
}  // namespace

void fijarPreferencia(float factor) { gPreferencia = factor < 0.0f ? 0.0f : factor; }

float preferencia() { return gPreferencia; }

void fijarEscalaDelMonitor(float escala) {
    if (escala > 0.0f) gMonitor = escala;
}

float vigente() {
    const float escala = gPreferencia > 0.0f ? gPreferencia : gMonitor;
    return std::clamp(escala, 0.5f, 4.0f);
}

bool tomarCambio() {
    const float actual = vigente();
    if (actual == gUltimaInformada) return false;
    gUltimaInformada = actual;
    return true;
}

}  // namespace EscalaInterfaz
