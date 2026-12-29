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
// Luces de cada dibujo: con mas luces en la escena de las que ilumina un
// dibujo, cada malla (y cada nodo del terreno) sube las que mas la alcanzan.
#include "MeshRendererDetalle.h"
#include "../../Iluminacion/SeleccionLuces.h"
#include "../Escena/DescarteObjetos.h"

void MeshRenderer::subirSlotsLuces(ShaderProgram& programa, const int* indices,
                                   int cantidad) const {
    cantidad = std::min(cantidad, LightSystem::kMaxLights);
    programa.setInt("uLightCount", cantidad);
    char name[32];
    for (int i = 0; i < cantidad; ++i) {
        const LightData& l = luces_[static_cast<std::size_t>(indices[i])];

        std::snprintf(name, sizeof(name), "uLightTypes[%d]", i);
        programa.setInt(name, l.type);
        std::snprintf(name, sizeof(name), "uLightWorldPos[%d]", i);
        programa.setVec3(name, glm::vec3(l.worldPos[0], l.worldPos[1], l.worldPos[2]));
        std::snprintf(name, sizeof(name), "uLightDir[%d]", i);
        programa.setVec3(name, glm::vec3(l.direction[0], l.direction[1], l.direction[2]));
        // El ambiente de la luz ya esta en uGlobalAmbient.
        std::snprintf(name, sizeof(name), "uLightAmbient[%d]", i);
        programa.setVec3(name, glm::vec3(0.0f));
        std::snprintf(name, sizeof(name), "uLightDiffuse[%d]", i);
        programa.setVec3(name, glm::vec3(l.diffuse[0], l.diffuse[1], l.diffuse[2]));
        std::snprintf(name, sizeof(name), "uLightSpecular[%d]", i);
        programa.setVec3(name, glm::vec3(l.specular[0], l.specular[1], l.specular[2]));
        std::snprintf(name, sizeof(name), "uLightConstant[%d]", i);
        programa.setFloat(name, l.constant);
        std::snprintf(name, sizeof(name), "uLightLinear[%d]", i);
        programa.setFloat(name, l.linear);
        std::snprintf(name, sizeof(name), "uLightQuadratic[%d]", i);
        programa.setFloat(name, l.quadratic);
        std::snprintf(name, sizeof(name), "uSpotCutoffCos[%d]", i);
        programa.setFloat(name, std::cos(l.spotCutoffDegrees * 3.14159265358979f / 180.f));
    }

    // Cada sombra apunta al slot de su luz, o a ninguno si la luz no entro.
    const int slots =
        std::min(Rendering::kMaxProyectoresSombra, static_cast<int>(sombras_.size()));
    for (int s = 0; s < slots; ++s) {
        const int global = sombras_[static_cast<std::size_t>(s)].indiceLuz;
        int local = -1;
        for (int i = 0; i < cantidad; ++i) {
            if (indices[i] == global) {
                local = i;
                break;
            }
        }
        std::snprintf(name, sizeof(name), "uShadowLightIndex[%d]", s);
        programa.setInt(name, local);
    }
}

void MeshRenderer::aplicarLucesPara(ShaderProgram& programa, const float centro[3],
                                    float radio, LucesSubidas& subidas) const {
    if (!lucesPorDibujo()) return;
    int indices[LightSystem::kMaxLights];
    const int cantidad = SeleccionLuces::seleccionar(
        luces_.data(), static_cast<int>(luces_.size()), centro, radio, indices);
    if (cantidad == subidas.cantidad &&
        std::equal(indices, indices + cantidad, subidas.indices))
        return;
    subirSlotsLuces(programa, indices, cantidad);
    subidas.cantidad = cantidad;
    std::copy(indices, indices + cantidad, subidas.indices);
}

bool MeshRenderer::esferaDibujo(const Mesh* mesh, const float* modelos, unsigned int cantidad,
                                float centro[3], float& radio) {
    if (!mesh || !modelos || cantidad == 0) return false;
    CajaLocal& caja = cajasLocales_[mesh->idInstancia];
    if (caja.vertices != mesh->vertices.size() || caja.revision != mesh->revisionGeometria) {
        ::vec3 mn, mx;
        if (!mesh->computeBounds(mn, mx)) return false;
        caja.vertices = mesh->vertices.size();
        caja.revision = mesh->revisionGeometria;
        caja.minimo = glm::vec3(mn.x, mn.y, mn.z);
        caja.maximo = glm::vec3(mx.x, mx.y, mx.z);
        // Con huesos la pose cambia: la caja de reposo con margen alcanza
        // para elegir las luces.
        if (mesh->hasSkinning()) {
            const glm::vec3 margen = (caja.maximo - caja.minimo) * 0.25f;
            caja.minimo -= margen;
            caja.maximo += margen;
        }
    }
    glm::vec3 minimo(0.0f), maximo(0.0f);
    for (unsigned int i = 0; i < cantidad; ++i) {
        glm::vec3 mn, mx;
        Rendering::cajaEnMundo(glm::make_mat4(modelos + 16u * i), caja.minimo, caja.maximo, mn,
                               mx);
        minimo = i == 0 ? mn : glm::min(minimo, mn);
        maximo = i == 0 ? mx : glm::max(maximo, mx);
    }
    const glm::vec3 c = (minimo + maximo) * 0.5f;
    centro[0] = c.x;
    centro[1] = c.y;
    centro[2] = c.z;
    radio = glm::length(maximo - minimo) * 0.5f;
    return true;
}
