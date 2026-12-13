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
#ifndef SHADERUI3D_H
#define SHADERUI3D_H

// Programa del Canvas en modo Camara y Mundo.
// Parte de ShaderSources.h (ver ahi las convenciones comunes).
//
// Los vertices llegan ya en el mundo con el layout del lote de particulas:
// posicion (0), uv (1) y color (2). uModo elige como se pinta el tramo:
//  0: color plano.
//  1: imagen RGBA por el color del vertice.
//  2: texto: el atlas guarda la distancia al contorno de cada glifo (SDF) en
//     el canal rojo, con el contorno en 0,5. El borde se suaviza segun cuanto
//     cambia la distancia entre pixeles vecinos, asi queda nitido tanto de
//     cerca como de lejos.
inline const char* const kUI3DVertexShader = R"(#version 330 core
layout(location = 0) in vec3 aPosicion;
layout(location = 1) in vec2 aUv;
layout(location = 2) in vec4 aColor;

uniform mat4 uView;
uniform mat4 uProjection;

out vec2 vUv;
out vec4 vColor;

void main() {
    vUv = aUv;
    vColor = aColor;
    gl_Position = uProjection * uView * vec4(aPosicion, 1.0);
}
)";

inline const char* const kUI3DFragmentShader = R"(#version 330 core
in vec2 vUv;
in vec4 vColor;
out vec4 FragColor;

uniform sampler2D uTexture;
uniform int uModo;

void main() {
    vec4 color = vColor;
    if (uModo == 1) {
        color *= texture(uTexture, vUv);
    } else if (uModo == 2) {
        float d = texture(uTexture, vUv).r;
        float w = max(fwidth(d) * 0.75, 0.0001);
        color.a *= smoothstep(0.5 - w, 0.5 + w, d);
    }
    if (color.a <= 0.0039) discard;
    FragColor = color;
}
)";

#endif
