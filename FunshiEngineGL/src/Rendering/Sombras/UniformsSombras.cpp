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
#include "UniformsSombras.h"

#include <algorithm>

#include "../Shaders/ShaderProgram.h"

namespace Rendering {
namespace UniformsSombras {

namespace {

int cantidadSlots(const std::vector<ProyectorSombra>& proyectores) {
    return std::min(kMaxProyectoresSombra, static_cast<int>(proyectores.size()));
}

}  // namespace

void configurarSamplers(ShaderProgram& shader) {
    shader.use();
    // Las locations de cada slot se resuelven una vez por programa.
    const int* mapas = shader.ubicacionesIndexadas("uShadowMap%d", kMaxProyectoresSombra);
    const int* cubos = shader.ubicacionesIndexadas("uShadowCube%d", kMaxProyectoresSombra);
    for (int s = 0; s < kMaxProyectoresSombra; ++s) {
        shader.setIntEn(mapas[s], kUnidadSombra2D + s);
        shader.setIntEn(cubos[s], kUnidadSombraCubo + s);
    }
}

void subir(ShaderProgram& shader, const std::vector<ProyectorSombra>& proyectores) {
    // Los uniforms se suben con el programa activo: sin use() se descartan.
    shader.use();
    const int cantidad = cantidadSlots(proyectores);
    shader.setInt("uShadowCount", cantidad);

    constexpr int kSlots = kMaxProyectoresSombra;
    const int* matrices = shader.ubicacionesIndexadas("uShadowMatrix[%d]", kSlots);
    const int* esCubo = shader.ubicacionesIndexadas("uShadowEsCubo[%d]", kSlots);
    const int* indiceLuz = shader.ubicacionesIndexadas("uShadowLightIndex[%d]", kSlots);
    const int* sesgos = shader.ubicacionesIndexadas("uShadowBias[%d]", kSlots);
    const int* fuerzas = shader.ubicacionesIndexadas("uShadowStrength[%d]", kSlots);
    const int* texeles = shader.ubicacionesIndexadas("uShadowTexel[%d]", kSlots);
    const int* texelesMundo = shader.ubicacionesIndexadas("uShadowTexelMundo[%d]", kSlots);
    const int* tanCampos = shader.ubicacionesIndexadas("uShadowTanCampo[%d]", kSlots);
    const int* posLuces = shader.ubicacionesIndexadas("uShadowPosLuz[%d]", kSlots);
    const int* distancias = shader.ubicacionesIndexadas("uShadowDistancia[%d]", kSlots);
    for (int s = 0; s < cantidad; ++s) {
        const ProyectorSombra& p = proyectores[static_cast<std::size_t>(s)];
        shader.setMat4En(matrices[s], p.matrizLuz);
        shader.setIntEn(esCubo[s], p.esCubemap ? 1 : 0);
        shader.setIntEn(indiceLuz[s], p.indiceLuz);
        shader.setFloatEn(sesgos[s], p.sesgo);
        shader.setFloatEn(fuerzas[s], p.fuerza);
        shader.setFloatEn(texeles[s],
                          1.f / static_cast<float>(p.resolucion > 0 ? p.resolucion : 1));
        shader.setFloatEn(texelesMundo[s], p.tamanoTexelMundo);
        shader.setFloatEn(tanCampos[s], p.tanCampo);
        shader.setVec3En(posLuces[s], p.posicionLuz);
        shader.setFloatEn(distancias[s], p.distancia > 0.f ? p.distancia : 1.f);
    }
}

void enlazarTexturas(Backend::IRenderBackend& backend,
                     const std::vector<ProyectorSombra>& proyectores) {
    const int cantidad = cantidadSlots(proyectores);
    for (int s = 0; s < cantidad; ++s) {
        const ProyectorSombra& p = proyectores[static_cast<std::size_t>(s)];
        if (p.textura == Backend::kInvalidHandle) continue;
        if (p.esCubemap)
            backend.bindTextureCube(p.textura, kUnidadSombraCubo + s);
        else
            backend.bindTexture2D(p.textura, kUnidadSombra2D + s);
    }
}

}  // namespace UniformsSombras
}  // namespace Rendering
