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
#include "NivelesDetalle.h"

#include <meshoptimizer.h>

#include <algorithm>

#include "../../Assets/Mallas/Mesh.h"

namespace Rendering {

namespace {

// Porcion de triangulos y error permitido (relativo al tamano de la malla)
// de cada nivel simplificado.
struct ObjetivoNivel {
    float proporcion;
    float error;
};
constexpr ObjetivoNivel kObjetivos[kMaxNivelesDetalle - 1] = {
    {0.5f, 0.01f}, {0.25f, 0.02f}, {0.125f, 0.04f}};

}  // namespace

NivelesDetalle generarNivelesDetalle(const Mesh& malla) {
    NivelesDetalle resultado;
    // Nivel 0: la malla tal cual.
    NivelDetalle original;
    if (malla.subMallas.empty()) {
        original.regiones.push_back({0u, static_cast<unsigned int>(malla.indices.size())});
    } else {
        for (const SubMalla& r : malla.subMallas)
            original.regiones.push_back({r.indiceInicio, r.indiceCantidad});
    }
    original.triangulos = malla.indices.size() / 3;
    resultado.niveles.push_back(original);

    if (malla.vertices.empty() || malla.indices.size() / 3 < kTriangulosMinimosLod ||
        malla.hasSkinning())
        return resultado;
    for (const RangoIndices& r : original.regiones)
        if (static_cast<std::size_t>(r.inicio) + r.cantidad > malla.indices.size())
            return resultado;

    const float* posiciones = &malla.vertices[0].x;
    const std::size_t paso = sizeof(malla.vertices[0]);
    const std::size_t baseExtra = malla.indices.size();
    std::vector<unsigned int> destino;
    for (const ObjetivoNivel& objetivo : kObjetivos) {
        const NivelDetalle& anterior = resultado.niveles.back();
        NivelDetalle nivel;
        std::vector<unsigned int> indicesNivel;
        for (std::size_t i = 0; i < original.regiones.size(); ++i) {
            const RangoIndices& r = original.regiones[i];
            const unsigned int* fuente = malla.indices.data() + r.inicio;
            const std::size_t meta =
                std::max<std::size_t>(3, static_cast<std::size_t>(r.cantidad * objetivo.proporcion) /
                                             3 * 3);
            destino.resize(r.cantidad);
            std::size_t cantidad = r.cantidad;
            if (r.cantidad >= 3) {
                cantidad = meshopt_simplify(destino.data(), fuente, r.cantidad, posiciones,
                                            malla.vertices.size(), paso, meta, objetivo.error,
                                            meshopt_SimplifyLockBorder, nullptr);
            } else {
                std::copy(fuente, fuente + r.cantidad, destino.begin());
            }
            RangoIndices rango;
            rango.inicio = static_cast<unsigned int>(baseExtra + resultado.indicesExtra.size() +
                                                     indicesNivel.size());
            rango.cantidad = static_cast<unsigned int>(cantidad);
            indicesNivel.insert(indicesNivel.end(), destino.begin(),
                                destino.begin() + static_cast<std::ptrdiff_t>(cantidad));
            nivel.regiones.push_back(rango);
        }
        nivel.triangulos = indicesNivel.size() / 3;
        // Un nivel que casi no baja triangulos solo ocupa memoria.
        if (nivel.triangulos * 10 > anterior.triangulos * 9) break;
        resultado.indicesExtra.insert(resultado.indicesExtra.end(), indicesNivel.begin(),
                                      indicesNivel.end());
        resultado.niveles.push_back(std::move(nivel));
    }
    return resultado;
}

int elegirNivelDetalle(float fraccionPantalla, float sesgo, int cantidadNiveles) {
    if (cantidadNiveles <= 1) return 0;
    const float f = fraccionPantalla / std::max(sesgo, 0.01f);
    int nivel = 3;
    if (f >= 0.25f)
        nivel = 0;
    else if (f >= 0.12f)
        nivel = 1;
    else if (f >= 0.06f)
        nivel = 2;
    return std::min(nivel, cantidadNiveles - 1);
}

}  // namespace Rendering
