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

class IMaterial;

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

// Mezcla en `firma` los valores con que se dibuja un material: colores,
// brillo, UV, rutas de textura y doble cara. Dos materiales distintos con los
// mismos valores dan la misma firma (se pueden dibujar juntos).
void mezclarFirmaMaterial(std::size_t& firma, const IMaterial& material);
// Mezcla un valor cualquiera en la firma.
void mezclarFirma(std::size_t& firma, std::size_t valor);
void mezclarFirma(std::size_t& firma, const float* valores, int cantidad);

// Una malla visible, ya en orden de dibujo, vista desde el instanciado.
struct ClaveInstancia {
    // false: se dibuja sola (transparente, con huesos, seleccionada...).
    bool candidata = false;
    const void* malla = nullptr;
    // Firma de los valores de material de cada region.
    std::size_t firmaMaterial = 0;
    // Matriz con determinante negativo: el frente de las caras cambia.
    bool espejada = false;
    // Nivel de detalle: cada nivel dibuja otros indices.
    int nivelDetalle = 0;
};

// Junta las mallas que se pueden dibujar en una sola llamada: candidatas con
// la misma malla, firma, espejado y nivel de detalle. Devuelve los grupos (posiciones en
// `claves`) en el orden de su primer miembro; cada grupo conserva el orden de
// sus miembros. Las que no se juntan con ninguna quedan en un grupo propio.
std::vector<std::vector<std::size_t>> agruparInstancias(
    const std::vector<ClaveInstancia>& claves);

// Tramo de dibujos consecutivos: posiciones [inicio, inicio + cantidad).
struct TramoDibujo {
    std::size_t inicio = 0;
    std::size_t cantidad = 0;
};

// Un sprite ya en orden de dibujo, visto desde el lote: lo que comparten los
// sprites de un mismo dibujo instanciado (todo menos la matriz mundo).
struct ClaveSprite {
    const char* rutaTextura = nullptr;  // null o vacia: color plano
    bool filtroCercano = false;
    float uvRect[4] = {0.0f, 0.0f, 1.0f, 1.0f};
    float tinte[4] = {1.0f, 1.0f, 1.0f, 1.0f};
};

// Parte la secuencia de sprites en tramos de sprites consecutivos con la
// misma ruta de textura, filtro, region y tinte. No reordena: los tramos
// cubren la secuencia en orden y cada uno conserva el de sus sprites, asi que
// dibujar cada tramo en una llamada rasteriza lo mismo en el mismo orden.
std::vector<TramoDibujo> agruparSpritesContiguos(const std::vector<ClaveSprite>& claves);

// Parte una secuencia de clases en tramos consecutivos de la misma clase
// (por ejemplo, el rango de indices de cada nodo del terreno). No reordena.
std::vector<TramoDibujo> agruparTramosIguales(const std::vector<int>& clases);

}  // namespace Rendering

#endif
