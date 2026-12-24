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
#ifndef RENDERING_LUZHORNEADA_UVLIGHTMAP_H
#define RENDERING_LUZHORNEADA_UVLIGHTMAP_H

// Segundo juego de UV (sin solapes) para el lightmap de la luz horneada. La
// malla que sale es otra: los vertices se duplican en las costuras de las
// islas, con los mismos triangulos y las mismas regiones.

#include <cstdint>
#include <string>

#include "../../Assets/Mallas/Mesh.h"

namespace Rendering {

struct OpcionesUv2 {
    // Texels del lightmap por unidad de mundo (en el espacio del modelo).
    float texelesPorUnidad = 16.0f;
    // Texels libres entre islas, para que el filtrado no mezcle vecinas.
    unsigned int relleno = 2;
};

struct ResultadoUv2 {
    bool ok = false;
    Mesh malla;               // con uvs2 en [0, 1]
    unsigned int ancho = 0;   // tamano sugerido del lightmap de esta malla
    unsigned int alto = 0;
    std::uint64_t firma = 0;  // firma de la malla de origen
};

// Firma de la geometria (posiciones, normales, UV e indices): si cambia, la
// UV2 guardada ya no sirve.
std::uint64_t firmaMalla(const Mesh& malla);

// Una malla vacia, con huesos o con indices fuera de rango devuelve ok = false.
ResultadoUv2 generarUv2(const Mesh& malla, const OpcionesUv2& opciones = {});

// Cache en disco (formato propio "FUV2", version 1). cargarUv2 falla si la
// firma no es la esperada.
bool guardarUv2(const std::string& ruta, const ResultadoUv2& r);
bool cargarUv2(const std::string& ruta, std::uint64_t firmaEsperada, ResultadoUv2& r);

}  // namespace Rendering

#endif
