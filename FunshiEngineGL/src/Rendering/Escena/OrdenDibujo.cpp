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
#include "OrdenDibujo.h"

#include <algorithm>
#include <cmath>
#include <functional>

namespace Rendering {

namespace {

int tramo(float distancia) {
    // Hasta 1 unidad es el primer tramo; despues, uno por cada potencia de 2.
    return distancia <= 1.0f ? 0 : 1 + static_cast<int>(std::log2(distancia));
}

}  // namespace

void ordenarDibujos(std::vector<ClaveDibujo>& claves) {
    std::sort(claves.begin(), claves.end(),
              [](const ClaveDibujo& a, const ClaveDibujo& b) {
                  if (a.transparente != b.transparente) return !a.transparente;
                  if (a.transparente) {
                      if (a.distancia != b.distancia) return a.distancia > b.distancia;
                      return a.indice < b.indice;
                  }
                  const int ta = tramo(a.distancia);
                  const int tb = tramo(b.distancia);
                  if (ta != tb) return ta < tb;
                  if (a.material != b.material)
                      return std::less<const void*>()(a.material, b.material);
                  if (a.distancia != b.distancia) return a.distancia < b.distancia;
                  return a.indice < b.indice;
              });
}

}  // namespace Rendering
