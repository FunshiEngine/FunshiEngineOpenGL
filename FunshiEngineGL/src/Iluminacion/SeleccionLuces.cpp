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
#include "SeleccionLuces.h"

#include <algorithm>
#include <cmath>

namespace SeleccionLuces {

namespace {

float maximo3(const float v[3]) { return std::max(v[0], std::max(v[1], v[2])); }

// La esfera queda entera fuera del cono de la spot: el angulo entre el eje y
// el centro supera la apertura mas el angulo que ocupa la esfera vista desde
// la luz. Con apertura de 90 grados o mas el cono no recorta nada.
bool fueraDelCono(const LightData& luz, const float centro[3], float radio) {
    if (luz.spotCutoffDegrees >= 90.0f) return false;
    const float v[3] = {centro[0] - luz.worldPos[0], centro[1] - luz.worldPos[1],
                        centro[2] - luz.worldPos[2]};
    const float distancia = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (distancia <= radio || distancia < 1e-6f) return false;
    const float* d = luz.direction;
    const float largo = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    if (largo < 1e-6f) return false;
    const float coseno =
        std::clamp((v[0] * d[0] + v[1] * d[1] + v[2] * d[2]) / (distancia * largo), -1.0f, 1.0f);
    const float angulo = std::acos(coseno);
    const float apertura = std::max(luz.spotCutoffDegrees, 0.0f) * 3.14159265358979f / 180.0f;
    const float ocupa = std::asin(std::min(radio / distancia, 1.0f));
    return angulo > apertura + ocupa;
}

}  // namespace

float intensidadA(const LightData& luz, float distancia) {
    const float intensidad = std::max(maximo3(luz.diffuse), maximo3(luz.specular));
    if (intensidad <= 0.0f) return 0.0f;
    if (luz.type == 0) return intensidad;
    const float d = std::max(distancia, 0.0f);
    const float atenuacion = luz.constant + luz.linear * d + luz.quadratic * d * d;
    return intensidad / std::max(atenuacion, 1e-5f);
}

int seleccionar(const LightData* luces, int cantidad, const float centro[3], float radio,
                int salida[LightSystem::kMaxLights]) {
    constexpr int kMax = LightSystem::kMaxLights;
    if (!luces || cantidad <= 0) return 0;
    radio = std::max(radio, 0.0f);

    int elegidas = 0;
    // Direccionales: entran siempre (en el orden de la escena).
    for (int i = 0; i < cantidad && elegidas < kMax; ++i) {
        if (luces[i].type == 0 && intensidadA(luces[i], 0.0f) >= kUmbralLuz)
            salida[elegidas++] = i;
    }

    // Puntuales y spot que llegan a la esfera, con su intensidad ahi.
    struct Candidata {
        float intensidad;
        int indice;
    };
    Candidata candidatas[64];
    int cuantas = 0;
    int peor = -1;  // con el arreglo lleno, el lugar de la mas debil
    for (int i = 0; i < cantidad && elegidas < kMax; ++i) {
        const LightData& luz = luces[i];
        if (luz.type == 0) continue;
        const float v[3] = {centro[0] - luz.worldPos[0], centro[1] - luz.worldPos[1],
                            centro[2] - luz.worldPos[2]};
        const float distancia = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
        const float intensidad = intensidadA(luz, distancia - radio);
        if (intensidad < kUmbralLuz) continue;
        if (luz.type == 2 && fueraDelCono(luz, centro, radio)) continue;
        const Candidata c{intensidad, i};
        if (cuantas < 64) {
            candidatas[cuantas++] = c;
            continue;
        }
        // Mas de 64 candidatas: se reemplaza la mas debil si esta es mejor.
        if (peor < 0) {
            peor = 0;
            for (int k = 1; k < cuantas; ++k)
                if (candidatas[k].intensidad < candidatas[peor].intensidad) peor = k;
        }
        if (c.intensidad > candidatas[peor].intensidad) {
            candidatas[peor] = c;
            peor = -1;
        }
    }

    const int lugares = std::min(kMax - elegidas, cuantas);
    std::partial_sort(candidatas, candidatas + lugares, candidatas + cuantas,
                      [](const Candidata& a, const Candidata& b) {
                          if (a.intensidad != b.intensidad) return a.intensidad > b.intensidad;
                          return a.indice < b.indice;
                      });
    for (int k = 0; k < lugares; ++k) salida[elegidas++] = candidatas[k].indice;
    std::sort(salida, salida + elegidas);
    return elegidas;
}

}  // namespace SeleccionLuces
