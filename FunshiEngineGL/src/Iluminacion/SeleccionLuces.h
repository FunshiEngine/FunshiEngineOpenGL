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
#ifndef SELECCIONLUCES_H
#define SELECCIONLUCES_H

#include "LightSystem.h"

// Seleccion de las luces de cada dibujo (solo CPU). La escena puede tener
// cualquier cantidad de luces, pero el shader ilumina cada dibujo con hasta
// LightSystem::kMaxLights. Cada dibujo se queda con las que mas lo alcanzan:
//  - las direccionales entran siempre;
//  - una puntual o spot entra si en el punto de la esfera mas cercano a ella
//    todavia aporta al menos kUmbralLuz (por debajo no se ve en 8 bits), y la
//    spot ademas tiene que tocar la esfera con su cono;
//  - si sobran candidatas, quedan las de mayor intensidad en ese punto.
// El ambiente de las luces no entra en la cuenta: no se atenua con la
// distancia y el renderer lo suma al ambiente global para todos los dibujos.
namespace SeleccionLuces {

constexpr float kUmbralLuz = 1.0f / 256.0f;

// Intensidad (difuso o especular, el mayor componente) que aporta la luz a
// una distancia dada, con la misma atenuacion que el shader. En la
// direccional no depende de la distancia.
float intensidadA(const LightData& luz, float distancia);

// Llena 'salida' con los indices (en 'luces') de las luces del dibujo cuya
// esfera es (centro, radio), ordenados de menor a mayor para que dos dibujos
// con la misma seleccion den el mismo arreglo. Devuelve cuantas son (como
// mucho LightSystem::kMaxLights).
int seleccionar(const LightData* luces, int cantidad, const float centro[3],
                float radio, int salida[LightSystem::kMaxLights]);

}  // namespace SeleccionLuces

#endif
