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
#ifndef SHADERSOMBRAS_H
#define SHADERSOMBRAS_H

// Programas de profundidad de los mapas de sombra (2D y cubemap).
// Parte de ShaderSources.h (ver ahi las convenciones comunes).

// Pases de profundidad del mapa de sombras.
//
// Mapas 2D (direccional/spot): el vertex shader proyecta la geometria con la
// matriz de la luz y la profundidad de hardware es lo que queda en el mapa. No
// hay colores ni materiales: solo se usa el atributo de posicion.
inline const char* const kDepthVertexShader = R"(#version 330 core
layout(location = 0) in vec3 aPosition;
layout(location = 5) in vec4 aBoneIds;
layout(location = 6) in vec4 aBoneWeights;
layout(location = 7) in mat4 aModeloInstancia;
uniform mat4 uModelLight;
uniform mat4 uLightMatrix;
uniform int uInstanciado;
const int MAX_BONES = 100;
uniform int uUseSkinning;
uniform mat4 uBones[MAX_BONES];
void main() {
    vec4 posLocal = vec4(aPosition, 1.0);
    if (uUseSkinning == 1) {
        mat4 skin = mat4(0.0);
        float suma = 0.0;
        for (int i = 0; i < 4; ++i) {
            float w = aBoneWeights[i];
            int id = int(aBoneIds[i] + 0.5);
            if (w > 0.0 && id >= 0 && id < MAX_BONES) {
                skin += uBones[id] * w;
                suma += w;
            }
        }
        if (suma > 0.0001) posLocal = skin * posLocal;
    }
    if (uInstanciado == 1) {
        gl_Position = uLightMatrix * (aModeloInstancia * posLocal);
    } else {
        gl_Position = uModelLight * posLocal;
    }
}
)";

// El destino no tiene buffer de color (glDrawBuffer(GL_NONE)); la salida se
// declara igual para no depender de que el driver acepte un fragment shader
// sin color.
inline const char* const kDepthFragmentShader = R"(#version 330 core
out vec4 FragColor;
void main() {
    FragColor = vec4(1.0);
}
)";

// Cubemap de una luz puntual: en vez de la profundidad de la perspectiva (que
// no es lineal y depende de la cara) se guarda distancia(luz, fragmento) /
// alcance. Es lo que compara el shader de mallas en coberturaCubo.
inline const char* const kDepthCuboVertexShader = R"(#version 330 core
layout(location = 0) in vec3 aPosition;
layout(location = 5) in vec4 aBoneIds;
layout(location = 6) in vec4 aBoneWeights;
layout(location = 7) in mat4 aModeloInstancia;
uniform mat4 uModel;
uniform mat4 uModelLight;
uniform mat4 uLightMatrix;
uniform int uInstanciado;
const int MAX_BONES = 100;
uniform int uUseSkinning;
uniform mat4 uBones[MAX_BONES];
out vec3 vWorldPos;
void main() {
    vec4 posLocal = vec4(aPosition, 1.0);
    if (uUseSkinning == 1) {
        mat4 skin = mat4(0.0);
        float suma = 0.0;
        for (int i = 0; i < 4; ++i) {
            float w = aBoneWeights[i];
            int id = int(aBoneIds[i] + 0.5);
            if (w > 0.0 && id >= 0 && id < MAX_BONES) {
                skin += uBones[id] * w;
                suma += w;
            }
        }
        if (suma > 0.0001) posLocal = skin * posLocal;
    }
    if (uInstanciado == 1) {
        vec4 posMundo = aModeloInstancia * posLocal;
        vWorldPos = vec3(posMundo);
        gl_Position = uLightMatrix * posMundo;
    } else {
        vWorldPos = vec3(uModel * posLocal);
        gl_Position = uModelLight * posLocal;
    }
}
)";

inline const char* const kDepthCuboFragmentShader = R"(#version 330 core
in vec3 vWorldPos;
uniform vec3 uPosLuz;
uniform float uAlcance;
out vec4 FragColor;
void main() {
    gl_FragDepth = clamp(length(vWorldPos - uPosLuz) / uAlcance, 0.0, 1.0);
    FragColor = vec4(1.0);
}
)";

#endif
