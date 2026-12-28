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
#ifndef RENDERING_MALLAS_CLUSTERES_H
#define RENDERING_MALLAS_CLUSTERES_H

#include <cstddef>
#include <vector>

#include "NivelesDetalle.h"

struct Mesh;

namespace Rendering {

// Un pedazo de una malla grande (como mucho 124 triangulos) con sus limites en
// el espacio del modelo, para descartarlo solo. Sus indices son contiguos en
// el EBO.
struct Cluster {
    float centro[3] = {0.0f, 0.0f, 0.0f};
    float radio = 0.0f;
    // Cono de normales: el cluster mira para otro lado si la camara cae dentro
    // del cono opuesto. corte = 1 significa que el cono no sirve (normales muy
    // abiertas) y nunca se descarta por caras de atras.
    float eje[3] = {0.0f, 0.0f, 1.0f};
    float corte = 1.0f;
    unsigned int inicio = 0;
    unsigned int cantidad = 0;
};

struct ClusteresMalla {
    // Por region (en el mismo orden que Mesh::subMallas, o una sola si la
    // malla no tiene regiones). Una region vacia no se recorta.
    std::vector<std::vector<Cluster>> regiones;
    // Indices de la malla en el orden de los clusteres: reemplazan a los de la
    // malla en el EBO (mismos rangos por region, mismos triangulos).
    std::vector<unsigned int> indices;

    bool vacio() const {
        for (const auto& r : regiones)
            if (!r.empty()) return false;
        return true;
    }
};

constexpr std::size_t kTriangulosMinimosClusteres = 8192;
// Mas rangos que estos en una region: se dibuja la region entera, porque
// tantas llamadas cuestan mas que los triangulos que se ahorran.
constexpr std::size_t kMaxRangosClusteres = 32;

// Arma los clusteres de una malla grande sin huesos (meshoptimizer). Una malla
// chica, con huesos o con indices fuera de rango devuelve un resultado vacio.
// `minimoTriangulos` existe para las pruebas.
ClusteresMalla armarClusteres(const Mesh& malla,
                              std::size_t minimoTriangulos = kTriangulosMinimosClusteres);

// Junta en rangos los clusteres visibles que quedan seguidos en el EBO.
std::vector<RangoIndices> juntarRangos(const std::vector<Cluster>& clusteres,
                                       const std::vector<bool>& visibles);

// Igual que juntarRangos, pero si los rangos visibles superan `maxRangos`
// fusiona iterativamente las brechas mas pequenas en vez de descartar todo el
// recorte y dibujar la malla entera.
std::vector<RangoIndices> juntarRangosAcotados(
    const std::vector<Cluster>& clusteres,
    const std::vector<bool>& visibles,
    std::size_t maxRangos = kMaxRangosClusteres);

// Evalua si un cluster en espacio de mundo entra en el frustum expandido por
// un margen de precarga (guard band) o cae dentro del radio cercano al jugador
// (para evitar popping o clipping al girar rapido la camara).
bool clusterVisibleEnFrustumConMargen(const float planos[6][4],
                                      const float centro[3], float radio,
                                      const float camara[3],
                                      float margenFrustum,
                                      float radioCercano,
                                      bool* enZonaCercanaOut = nullptr);

// Un cluster (en espacio de mundo) que mira para el otro lado desde la camara:
// con perspectiva usa la posicion de la camara; ortografica, la direccion de
// la vista (de la camara hacia la escena).
bool clusterDeEspaldas(const float centro[3], float radio, const float eje[3], float corte,
                       const float camara[3]);
bool clusterDeEspaldasOrto(const float eje[3], float corte, const float direccionVista[3]);

}  // namespace Rendering

#endif
