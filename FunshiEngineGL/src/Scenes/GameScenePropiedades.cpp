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
#include "GameSceneDetalle.h"

#include "../Objetos/Componentes/Escena/PropiedadesEscena.h"
#include "Registro/PropiedadesEscenaRaiz.h"

PropiedadesEscena* GameScene::propiedadesEscena() const {
    return PropiedadesEscenaRaiz::de(sceneRegistry.get());
}

void GameScene::colorFondo(float out[3]) const {
    const PropiedadesEscena* props = propiedadesEscena();
    if (dimensionProyecto == DimensionProyecto::DosD && props &&
        props->fondo2DPropio()) {
        out[0] = props->fondo2D()[0];
        out[1] = props->fondo2D()[1];
        out[2] = props->fondo2D()[2];
        return;
    }
    AparienciaUtil::fondoEfectivo(apariencia, out);
}

void GameScene::aplicarPropiedadesEscena() {
    const PropiedadesEscena* props = propiedadesEscena();
    if (!props) return;

    const float* ambiente = props->luzAmbiente();
    lightSystem.setGlobalAmbient(ambiente[0], ambiente[1], ambiente[2]);

    if (!phisics) return;
    const float* g = props->gravedad();
    const bool cambio = phisics.get() != fisicaSincronizada_ ||
                        props != propiedadesSincronizadas_ ||
                        g[0] != gravedadAplicada_[0] ||
                        g[1] != gravedadAplicada_[1] ||
                        g[2] != gravedadAplicada_[2];
    if (!cambio) return;
    phisics->fijarGravedad(g[0], g[1], g[2]);
    fisicaSincronizada_ = phisics.get();
    propiedadesSincronizadas_ = props;
    gravedadAplicada_[0] = g[0];
    gravedadAplicada_[1] = g[1];
    gravedadAplicada_[2] = g[2];
}
