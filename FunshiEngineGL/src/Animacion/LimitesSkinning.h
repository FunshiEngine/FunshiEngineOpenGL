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
#ifndef ANIMACION_LIMITES_SKINNING_H
#define ANIMACION_LIMITES_SKINNING_H

// Limites de skinning en GPU: deben coincidir con ShaderMalla.h / ShaderSombras.h.
// Viven aparte de Esqueleto.h para que Mesh.h no dependa de glm: las pruebas
// headless compilan Mesh sin glm.
constexpr int kMaxHuesos = 100;
constexpr int kMaxInfluenciasVertice = 4;

// Definido en Esqueleto.h; Mesh solo guarda un puntero compartido.
struct DatosEsqueleto;

#endif // ANIMACION_LIMITES_SKINNING_H
