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
#ifndef SELECTORARCHIVOCUBEMAP_H
#define SELECTORARCHIVOCUBEMAP_H

// Utilidades puras para validar las seis caras de un cubemap del componente
// Skybox (extensiones soportadas, caras faltantes y coherencia de dimensiones).
// Sin dependencias de ImGui ni de disco, para ejercitarlas en targets headless.

#include <string>

#include "../../../Assets/AssetPath.h"

namespace SelectorArchivoCubemap {

// Orden de las caras, el mismo que usa la pasada que dibuja el cubemap.
constexpr int kCaras = 6;

// Extensiones que el motor de imagenes puede decodificar como cara.
inline bool esImagenCubemap(const std::string& ruta) {
    static const char* kAceptadas[] = {"png", "jpg", "jpeg", "tga",
                                       "bmp", "psd", "hdr"};
    for (const char* ext : kAceptadas) {
        if (AssetPath::hasExtension(ruta, ext)) return true;
    }
    return false;
}

// Cuantas caras quedan sin asignar. Con seis asignadas y de igual tamano el
// cubemap se dibuja; en caso contrario el motor cae al degradado.
inline int carasSinAsignar(const std::string rutas[kCaras]) {
    int sinAsignar = 0;
    for (int i = 0; i < kCaras; ++i) {
        if (rutas[i].empty()) ++sinAsignar;
    }
    return sinAsignar;
}

// Dimensiones en pixeles de una cara. ancho/alto en 0 significan que el archivo
// no se pudo sondear y queda fuera de la comparacion.
struct Dimensiones {
    int ancho = 0;
    int alto = 0;
};

// Devuelve el indice de la primera cara que no mide lo mismo que la +X, o -1 si
// todas coinciden (o si alguna no se pudo medir).
inline int caraConDimensionDistinta(const Dimensiones d[kCaras]) {
    if (d[0].ancho <= 0 || d[0].alto <= 0) return -1;
    for (int i = 1; i < kCaras; ++i) {
        if (d[i].ancho <= 0 || d[i].alto <= 0) continue;
        if (d[i].ancho != d[0].ancho || d[i].alto != d[0].alto) return i;
    }
    return -1;
}

}  // namespace SelectorArchivoCubemap

#endif  // SELECTORARCHIVOCUBEMAP_H
