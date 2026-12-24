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
#ifndef SHADEROCLUSION_H
#define SHADEROCLUSION_H

// Oclusion Hi-Z: cada pixel de la imagen chica guarda la profundidad MAS
// LEJANA del bloque de la escena que cubre, empacada en 24 bits (RGB) para
// leerla como RGBA8 en cualquier GPU. Redondea hacia lejos (+1) para que la
// prueba en CPU nunca tape de mas (PiramideProfundidad::desempacar).
inline const char* const kHiZReducirFragmentShader = R"(#version 330 core
uniform sampler2D uProfundidad;
uniform vec2 uEscala;
out vec4 FragColor;
void main() {
    ivec2 tam = textureSize(uProfundidad, 0);
    ivec2 p = ivec2(gl_FragCoord.xy);
    ivec2 desde = ivec2(floor(vec2(p) * uEscala));
    ivec2 hasta = min(ivec2(ceil(vec2(p + ivec2(1)) * uEscala)), tam) - ivec2(1);
    float lejos = 0.0;
    for (int y = desde.y; y <= hasta.y; ++y)
        for (int x = desde.x; x <= hasta.x; ++x)
            lejos = max(lejos, texelFetch(uProfundidad, ivec2(x, y), 0).r);
    float q = min(ceil(lejos * 16777215.0) + 1.0, 16777215.0);
    float r = floor(q / 65536.0);
    float g = floor((q - r * 65536.0) / 256.0);
    float b = q - r * 65536.0 - g * 256.0;
    FragColor = vec4(r, g, b, 255.0) / 255.0;
}
)";

#endif
