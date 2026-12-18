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
#include "AplicadorPropiedadesEscena.h"

#include "../../Fisicas/PhysicsEngine.h"
#include "../../Iluminacion/LightSystem.h"
#include "../../Objetos/Componentes/Escena/PropiedadesEscena.h"
#include "../Registro/PropiedadesEscenaRaiz.h"
#include "../Registro/SceneRegistry.h"

PropiedadesEscena* AplicadorPropiedadesEscena::propiedades(
    SceneRegistry* registry) const {
    return PropiedadesEscenaRaiz::de(registry);
}

void AplicadorPropiedadesEscena::colorFondo(SceneRegistry* registry,
                                            DimensionProyecto dimension,
                                            const Apariencia& apariencia,
                                            float out[3]) const {
    const PropiedadesEscena* props = propiedades(registry);
    if (dimension == DimensionProyecto::DosD && props &&
        props->fondo2DPropio()) {
        out[0] = props->fondo2D()[0];
        out[1] = props->fondo2D()[1];
        out[2] = props->fondo2D()[2];
        return;
    }
    AparienciaUtil::fondoEfectivo(apariencia, out);
}

void AplicadorPropiedadesEscena::aplicar(SceneRegistry* registry,
                                         LightSystem& lightSystem,
                                         PhysicsEngine* physics) {
    const PropiedadesEscena* props = propiedades(registry);
    if (!props) return;

    const float* ambiente = props->luzAmbiente();
    lightSystem.setGlobalAmbient(ambiente[0], ambiente[1], ambiente[2]);

    if (!physics) return;
    const float* g = props->gravedad();
    const bool cambio = physics != fisicaSincronizada_ ||
                        props != propiedadesSincronizadas_ ||
                        g[0] != gravedadAplicada_[0] ||
                        g[1] != gravedadAplicada_[1] ||
                        g[2] != gravedadAplicada_[2];
    if (!cambio) return;
    physics->fijarGravedad(g[0], g[1], g[2]);
    fisicaSincronizada_ = physics;
    propiedadesSincronizadas_ = props;
    gravedadAplicada_[0] = g[0];
    gravedadAplicada_[1] = g[1];
    gravedadAplicada_[2] = g[2];
}

void AplicadorPropiedadesEscena::reiniciarCache() noexcept {
    fisicaSincronizada_ = nullptr;
    propiedadesSincronizadas_ = nullptr;
    gravedadAplicada_[0] = 0.0f;
    gravedadAplicada_[1] = 0.0f;
    gravedadAplicada_[2] = 0.0f;
}
