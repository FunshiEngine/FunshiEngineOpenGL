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
#ifndef CIELO_H
#define CIELO_H

#include "../../Configuracion/Apariencia.h"

// Modulo CPU puro para el cielo degradado del editor: dado el perfil de
// apariencia, expone los dos colores del degradado (superior/inferior) ya
// resueltos con la logica B/N y tema. Lo usan el renderer del cielo y las
// pruebas headless sin necesidad de OpenGL ni ImGui.
namespace Cielo {

// Colores efectivos del degradado (superior e inferior del viewport).
// En modo B/N ambas partes se fuerzan a blanco (tema claro) o negro (tema
// oscuro). En modo normal usan Apariencia::fondoSuperior/Inferior o la paleta
// representativa del preset activo.
inline void coloresEfectivos(const Apariencia& ap, float sup[3], float inf[3]) {
    AparienciaUtil::fondoEfectivoSuperior(ap, sup);
    AparienciaUtil::fondoEfectivoInferior(ap, inf);
}

struct ParametrosCielo {
    int modo = 0;  // 0=Personalizado, 1=DiaDespejado, 2=Atardecer, 3=NocheEstrellada, 4=Nublado, 5=Estudio
    float colorTop[3] = {0.10f, 0.10f, 0.10f};
    float colorBottom[3] = {0.10f, 0.10f, 0.10f};
    float colorHorizonte[3] = {0.10f, 0.10f, 0.10f};
    float dirSol[3] = {0.42f, 0.52f, -0.74f};
    float colorSol[3] = {1.0f, 0.96f, 0.86f};
    float transicion = 0.35f;
};

inline void normalizarVec3(float v[3]) {
    const float len = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    if (len > 1e-6f) {
        v[0] /= len;
        v[1] /= len;
        v[2] /= len;
    } else {
        v[0] = 0.0f;
        v[1] = 1.0f;
        v[2] = 0.0f;
    }
}

inline ParametrosCielo parametrosEfectivos(const Apariencia& ap,
                                           float transicionBase = 0.35f) {
    ParametrosCielo p;
    p.transicion = transicionBase;
    const SkyboxPreset efectivo = AparienciaUtil::skyboxPresetEfectivo(ap);
    p.modo = static_cast<int>(efectivo);
    coloresEfectivos(ap, p.colorTop, p.colorBottom);

    switch (efectivo) {
    case SkyboxPreset::DiaDespejado:
        p.colorHorizonte[0] = 0.66f;
        p.colorHorizonte[1] = 0.82f;
        p.colorHorizonte[2] = 0.96f;
        p.dirSol[0] = 0.45f;
        p.dirSol[1] = 0.50f;
        p.dirSol[2] = -0.74f;
        p.colorSol[0] = 1.0f;
        p.colorSol[1] = 0.97f;
        p.colorSol[2] = 0.88f;
        break;
    case SkyboxPreset::Atardecer:
        p.colorHorizonte[0] = 0.96f;
        p.colorHorizonte[1] = 0.45f;
        p.colorHorizonte[2] = 0.22f;
        p.dirSol[0] = 0.65f;
        p.dirSol[1] = 0.13f;
        p.dirSol[2] = -0.75f;
        p.colorSol[0] = 1.0f;
        p.colorSol[1] = 0.78f;
        p.colorSol[2] = 0.42f;
        break;
    case SkyboxPreset::NocheEstrellada:
        p.colorHorizonte[0] = 0.06f;
        p.colorHorizonte[1] = 0.09f;
        p.colorHorizonte[2] = 0.16f;
        p.dirSol[0] = -0.48f;
        p.dirSol[1] = 0.42f;
        p.dirSol[2] = -0.77f;
        p.colorSol[0] = 0.82f;
        p.colorSol[1] = 0.88f;
        p.colorSol[2] = 1.0f;
        break;
    case SkyboxPreset::Nublado:
        p.colorHorizonte[0] = 0.72f;
        p.colorHorizonte[1] = 0.75f;
        p.colorHorizonte[2] = 0.79f;
        p.dirSol[0] = 0.30f;
        p.dirSol[1] = 0.65f;
        p.dirSol[2] = -0.70f;
        p.colorSol[0] = 0.92f;
        p.colorSol[1] = 0.93f;
        p.colorSol[2] = 0.95f;
        break;
    case SkyboxPreset::Estudio:
        p.colorHorizonte[0] = 0.19f;
        p.colorHorizonte[1] = 0.20f;
        p.colorHorizonte[2] = 0.23f;
        p.dirSol[0] = 0.0f;
        p.dirSol[1] = 1.0f;
        p.dirSol[2] = 0.0f;
        p.colorSol[0] = 0.55f;
        p.colorSol[1] = 0.58f;
        p.colorSol[2] = 0.64f;
        break;
    case SkyboxPreset::Personalizado:
        for (int i = 0; i < 3; ++i)
            p.colorHorizonte[i] = (p.colorTop[i] + p.colorBottom[i]) * 0.5f;
        break;
    }

    normalizarVec3(p.dirSol);
    return p;
}

} // namespace Cielo

#endif // CIELO_H