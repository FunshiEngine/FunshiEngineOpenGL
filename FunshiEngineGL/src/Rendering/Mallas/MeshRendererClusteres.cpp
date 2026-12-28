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
// Recorte por pedazos de las mallas grandes (dibujado.clusteres): de cada
// region se dibujan solo los clusteres que quedan dentro de la camara, de
// frente y sin tapar.
#include "MeshRendererDetalle.h"

#include <glm/gtc/type_ptr.hpp>

#include "../../Configuracion/ConfigRendimiento.h"
#include "../Escena/OclusionHiZ.h"
#include "../Estadisticas/EstadisticasCuadro.h"
#include "VistaClusteres.h"

const std::vector<Rendering::Cluster>* MeshRenderer::clusteresDeRegion(const Mesh* mesh,
                                                                       std::size_t region) const {
    if (!vistaClusteres_ || !mesh || !ConfigRendimiento::actual().dibujado.clusteres)
        return nullptr;
    const auto it = clusteresGpu_.find(mesh->idInstancia);
    if (it == clusteresGpu_.end() || region >= it->second.size() || it->second[region].empty())
        return nullptr;
    return &it->second[region];
}

void MeshRenderer::dibujarRecortado(const MeshGPU& gpu,
                                    const std::vector<Rendering::Cluster>& clusteres,
                                    const GameObject* contexto, const float modelo[16],
                                    const IMaterial* material, unsigned int inicio,
                                    unsigned int cantidad) {
    const Rendering::VistaClusteres& vista = *vistaClusteres_;
    const glm::mat4 m = glm::make_mat4(modelo);
    const glm::mat3 lineal(m);
    const float sx = glm::length(lineal[0]), sy = glm::length(lineal[1]),
                sz = glm::length(lineal[2]);
    const float escala = std::max({sx, sy, sz});
    if (!(escala > 0.0f) || !std::isfinite(escala)) {
        gpu.draw(inicio, cantidad);
        return;
    }
    // El cono de normales solo vale con caras de atras descartadas, un
    // material de una cara y una escala uniforme sin espejo.
    const bool uniforme = escala - std::min({sx, sy, sz}) <= 0.01f * escala;
    const bool conCono = vista.carasTraseras && !(material && material->esDobleCara()) &&
                         uniforme && glm::determinant(lineal) > 0.0f;
    const glm::mat3 rotacion = lineal / escala;
    const Rendering::OclusionHiZ* oclusion =
        (vista.oclusion && vista.oclusion->activa() && contexto != vista.seleccionado)
            ? vista.oclusion
            : nullptr;

    float planos[6][4];
    for (int k = 0; k < 6; ++k) {
        planos[k][0] = vista.frustum.planos[k].x;
        planos[k][1] = vista.frustum.planos[k].y;
        planos[k][2] = vista.frustum.planos[k].z;
        planos[k][3] = vista.frustum.planos[k].w;
    }

    visiblesClusteres_.assign(clusteres.size(), false);
    std::uint32_t visibles = 0;
    for (std::size_t i = 0; i < clusteres.size(); ++i) {
        const Rendering::Cluster& c = clusteres[i];
        const glm::vec3 centro(m * glm::vec4(c.centro[0], c.centro[1], c.centro[2], 1.0f));
        const float radio = c.radio * escala;
        bool enZonaCercana = false;
        if (!Rendering::clusterVisibleEnFrustumConMargen(
                planos, &centro.x, radio, &vista.camara.x,
                vista.margenFrustum, vista.radioCercano, &enZonaCercana)) {
            continue;
        }
        if (conCono && c.corte < 1.0f) {
            const glm::vec3 eje = rotacion * glm::vec3(c.eje[0], c.eje[1], c.eje[2]);
            const float e[3] = {eje.x, eje.y, eje.z};
            // En zona cercana abrir ligeramente el cono para que superficies a
            // ras del jugador nunca clipen por imprecision angular.
            const float corteEfectivo =
                enZonaCercana ? std::min(1.0f, c.corte + 0.05f) : c.corte;
            const bool espaldas =
                vista.perspectiva
                    ? Rendering::clusterDeEspaldas(&centro.x, radio, e, corteEfectivo, &vista.camara.x)
                    : Rendering::clusterDeEspaldasOrto(e, corteEfectivo, &vista.direccionVista.x);
            if (espaldas) continue;
        }
        // No aplicar oclusion Hi-Z (que usa el cuadro anterior) a clusteres en
        // la zona cercana de precarga: evita popping al girar rapido cerca de muros.
        if (oclusion && !enZonaCercana &&
            oclusion->tapada(centro - glm::vec3(radio), centro + glm::vec3(radio)))
            continue;
        visiblesClusteres_[i] = true;
        ++visibles;
    }
    Rendering::Estadisticas::global().registrarClusteres(
        visibles, static_cast<std::uint32_t>(clusteres.size()) - visibles);
    if (visibles == 0) return;
    if (visibles == clusteres.size()) {
        gpu.draw(inicio, cantidad);
        return;
    }
    const std::vector<Rendering::RangoIndices> rangos =
        Rendering::juntarRangosAcotados(clusteres, visiblesClusteres_,
                                       Rendering::kMaxRangosClusteres);
    unsigned int totalIndices = 0;
    for (const auto& r : rangos) totalIndices += r.cantidad;
    if (totalIndices >= (cantidad * 95u) / 100u) {
        gpu.draw(inicio, cantidad);
        return;
    }
    std::vector<unsigned int> inicios(rangos.size()), cantidades(rangos.size());
    for (std::size_t i = 0; i < rangos.size(); ++i) {
        inicios[i] = rangos[i].inicio;
        cantidades[i] = rangos[i].cantidad;
    }
    gpu.drawRangos(inicios.data(), cantidades.data(), static_cast<unsigned int>(rangos.size()));
}
