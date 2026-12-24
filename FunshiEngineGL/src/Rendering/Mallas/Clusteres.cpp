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
#include "Clusteres.h"

#include <meshoptimizer.h>

#include <cmath>

#include "../../Assets/Mallas/Mesh.h"

namespace Rendering {

namespace {

constexpr std::size_t kVerticesPorCluster = 64;
constexpr std::size_t kTriangulosPorCluster = 124;
constexpr float kPesoCono = 0.25f;

}  // namespace

ClusteresMalla armarClusteres(const Mesh& malla, std::size_t minimoTriangulos) {
    ClusteresMalla resultado;
    const std::size_t totalIndices = malla.indices.size();
    if (malla.vertices.empty() || totalIndices / 3 < minimoTriangulos || malla.hasSkinning())
        return resultado;

    std::vector<RangoIndices> regiones;
    if (malla.subMallas.empty()) {
        regiones.push_back({0u, static_cast<unsigned int>(totalIndices)});
    } else {
        for (const SubMalla& r : malla.subMallas) regiones.push_back({r.indiceInicio, r.indiceCantidad});
    }
    for (const RangoIndices& r : regiones)
        if (static_cast<std::size_t>(r.inicio) + r.cantidad > totalIndices) return resultado;
    for (unsigned int i : malla.indices)
        if (i >= malla.vertices.size()) return resultado;

    const float* posiciones = &malla.vertices[0].x;
    const std::size_t paso = sizeof(malla.vertices[0]);
    resultado.indices = malla.indices;
    resultado.regiones.resize(regiones.size());

    std::vector<meshopt_Meshlet> meshlets;
    std::vector<unsigned int> verticesMeshlet;
    std::vector<unsigned char> triangulosMeshlet;
    for (std::size_t ri = 0; ri < regiones.size(); ++ri) {
        const RangoIndices& r = regiones[ri];
        // Una region de menos de dos clusteres no gana nada recortandola.
        if (r.cantidad / 3 < 2 * kTriangulosPorCluster) continue;
        const unsigned int* fuente = malla.indices.data() + r.inicio;
        const std::size_t maximo =
            meshopt_buildMeshletsBound(r.cantidad, kVerticesPorCluster, kTriangulosPorCluster);
        meshlets.resize(maximo);
        verticesMeshlet.resize(maximo * kVerticesPorCluster);
        triangulosMeshlet.resize(maximo * kTriangulosPorCluster * 3);
        const std::size_t cantidad = meshopt_buildMeshlets(
            meshlets.data(), verticesMeshlet.data(), triangulosMeshlet.data(), fuente, r.cantidad,
            posiciones, malla.vertices.size(), paso, kVerticesPorCluster, kTriangulosPorCluster,
            kPesoCono);

        std::vector<Cluster>& destino = resultado.regiones[ri];
        destino.reserve(cantidad);
        unsigned int escrito = r.inicio;
        for (std::size_t m = 0; m < cantidad; ++m) {
            const meshopt_Meshlet& ml = meshlets[m];
            const unsigned int* vs = verticesMeshlet.data() + ml.vertex_offset;
            const unsigned char* ts = triangulosMeshlet.data() + ml.triangle_offset;
            const meshopt_Bounds b = meshopt_computeMeshletBounds(
                vs, ts, ml.triangle_count, posiciones, malla.vertices.size(), paso);
            Cluster c;
            for (int k = 0; k < 3; ++k) {
                c.centro[k] = b.center[k];
                c.eje[k] = b.cone_axis[k];
            }
            c.radio = b.radius;
            c.corte = b.cone_cutoff;
            c.inicio = escrito;
            c.cantidad = ml.triangle_count * 3u;
            for (unsigned int t = 0; t < ml.triangle_count * 3u; ++t)
                resultado.indices[escrito++] = vs[ts[t]];
            destino.push_back(c);
        }
        // meshoptimizer usa todos los triangulos; si faltara alguno, la region
        // vuelve a sus indices originales y no se recorta.
        if (escrito != r.inicio + r.cantidad) {
            std::copy(fuente, fuente + r.cantidad, resultado.indices.begin() + r.inicio);
            destino.clear();
        }
    }
    if (resultado.vacio()) return {};
    return resultado;
}

std::vector<RangoIndices> juntarRangos(const std::vector<Cluster>& clusteres,
                                       const std::vector<bool>& visibles) {
    std::vector<RangoIndices> rangos;
    const std::size_t n = std::min(clusteres.size(), visibles.size());
    for (std::size_t i = 0; i < n; ++i) {
        if (!visibles[i]) continue;
        const Cluster& c = clusteres[i];
        if (!rangos.empty() && rangos.back().inicio + rangos.back().cantidad == c.inicio)
            rangos.back().cantidad += c.cantidad;
        else
            rangos.push_back({c.inicio, c.cantidad});
    }
    return rangos;
}

bool clusterDeEspaldas(const float centro[3], float radio, const float eje[3], float corte,
                       const float camara[3]) {
    if (corte >= 1.0f) return false;
    const float d[3] = {centro[0] - camara[0], centro[1] - camara[1], centro[2] - camara[2]};
    const float largo = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    return d[0] * eje[0] + d[1] * eje[1] + d[2] * eje[2] >= corte * largo + radio;
}

bool clusterDeEspaldasOrto(const float eje[3], float corte, const float direccionVista[3]) {
    if (corte >= 1.0f) return false;
    return direccionVista[0] * eje[0] + direccionVista[1] * eje[1] +
               direccionVista[2] * eje[2] >=
           corte;
}

}  // namespace Rendering
