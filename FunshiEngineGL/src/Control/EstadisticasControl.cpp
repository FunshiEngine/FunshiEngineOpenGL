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
#include "EstadisticasControl.h"

#include "../Rendering/Estadisticas/EstadisticasCuadro.h"

namespace ControlEditor {

using Rendering::MotivoDescarte;

nlohmann::json cuadroJson(const Rendering::EstadisticasCuadro& c) {
    const auto descarte = [&c](MotivoDescarte m) {
        return c.descartados[static_cast<std::size_t>(m)];
    };
    return {{"drawCalls", c.llamadasDibujo},
            {"triangles", c.triangulos},
            {"objectsDrawn", c.objetosDibujados},
            {"culled",
             {{"frustum", descarte(MotivoDescarte::Frustum)},
              {"distance", descarte(MotivoDescarte::Distancia)},
              {"size", descarte(MotivoDescarte::Tamano)},
              {"occlusion", descarte(MotivoDescarte::Oclusion)},
              {"total", c.totalDescartados()}}},
            {"instances", c.instancias},
            {"staticBatches", c.lotesEstaticos},
            {"staticBatchedObjects", c.objetosEnLoteEstatico},
            {"impostorsDrawn", c.impostoresDibujados},
            {"impostorsBaked", c.impostoresHorneados},
            {"clusters", {{"drawn", c.clusteresDibujados}, {"culled", c.clusteresDescartados}}},
            {"shadowPasses", c.mapasSombra},
            {"shadowPassesReused", c.mapasSombraReutilizados},
            {"staticShadowPassesReused", c.mapasSombraEstaticosReutilizados},
            {"shadowMeshes", c.mallasEnSombra},
            {"otherDrawCalls", c.llamadasDibujoOtros},
            {"otherTriangles", c.triangulosOtros},
            {"msFrame", c.msCuadro},
            {"msDraw", c.msDibujo},
            {"msPhysics", c.msFisica},
            {"physics",
             {{"activeBodies", c.fisica.cuerposActivos},
              {"sleepingBodies", c.fisica.cuerposDormidos},
              {"broadphasePairs", c.fisica.paresFaseAncha},
              {"substepCapReached", c.fisica.alTopeSubpasos}}}};
}

nlohmann::json estadisticasJson(const Rendering::Estadisticas& e) {
    const Rendering::CapacidadesGrafico& g = e.capacidades();
    return {{"graphics",
             {{"version", std::to_string(g.versionMayor) + "." + std::to_string(g.versionMenor)},
              {"gles", g.esGLES},
              {"compute", g.compute},
              {"drawIndirect", g.drawIndirect},
              {"multiDraw", g.multiDraw},
              {"asyncReadback", g.lecturaAsincrona}}},
            {"frame", cuadroJson(e.ultimo())},
            {"average", cuadroJson(e.promedio())},
            {"averageFrames", e.cuadrosEnPromedio()},
            {"totalFrames", e.cuadrosTotales()}};
}

}  // namespace ControlEditor
