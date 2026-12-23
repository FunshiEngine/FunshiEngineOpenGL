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
#ifndef RENDERING_ORDEN_DIBUJO_H
#define RENDERING_ORDEN_DIBUJO_H

#include <cstddef>
#include <vector>

namespace Rendering {

// Una malla visible del cuadro, con lo que hace falta para ordenarla.
struct ClaveDibujo {
    bool transparente = false;
    // Distancia de la camara al centro de la caja del objeto.
    float distancia = 0.0f;
    // Material de la primera region (solo se compara la identidad).
    const void* material = nullptr;
    // Posicion en la jerarquia: desempata para que el orden sea estable.
    std::size_t indice = 0;
};

// Orden de dibujo del cuadro:
// - opacos primero, por tramos de distancia (cada tramo duplica al anterior),
//   dentro de cada tramo por material (menos cambios de estado) y despues de
//   adelante hacia atras (la profundidad descarta antes lo tapado);
// - transparentes al final, de atras hacia adelante, para que se mezclen
//   sobre lo que ya esta dibujado.
void ordenarDibujos(std::vector<ClaveDibujo>& claves);

}  // namespace Rendering

#endif
