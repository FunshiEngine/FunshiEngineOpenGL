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
#ifndef SHADERCIELO_H
#define SHADERCIELO_H

// Programas del cielo degradado y del skybox (cubemap).
// Parte de ShaderSources.h (ver ahi las convenciones comunes).

inline const char* const kSkyVertexShader = R"(#version 330 core
// Fullscreen triangle (no VBO needed): gl_VertexID 0..2 maps to the three
// corners of a triangle that covers the viewport. Solo emite la coordenada NDC
// del pixel: el color sale de la DIRECCION de vista de ese pixel, no de su
// posicion en pantalla.
out vec2 vNdc;
void main() {
    vec2 pos[3] = vec2[3](
        vec2(-1.0, -1.0),
        vec2( 3.0, -1.0),
        vec2(-1.0,  3.0)
    );
    vec2 p = pos[gl_VertexID];
    vNdc = p;
    gl_Position = vec4(p, 0.0, 1.0);
}
)";

inline const char* const kSkyFragmentShader = R"(#version 330 core
in vec2 vNdc;
out vec4 FragColor;
uniform vec3 uColorTop;       // color del cenit (mirando bien hacia arriba)
uniform vec3 uColorBottom;    // color del suelo (mirando bien hacia abajo)
uniform vec3 uColorHorizonte; // banda atmosferica en el horizonte
uniform vec3 uDirSol;         // direccion normalizada del sol/luna
uniform vec3 uColorSol;       // tinte del astro y halo
uniform int uModoCielo;       // 0=Personalizado, 1=Dia, 2=Atardecer, 3=Noche, 4=Nublado, 5=Estudio
uniform mat4 uInvViewProj;    // inversa de projection*view
uniform vec3 uCamPos;         // posicion de la camara en el mundo
uniform float uTransicion;    // media anchura de la transicion en unidades de dir.y

float hash31(vec3 p) {
    p = fract(p * 0.1031);
    p += dot(p, p.yzx + 33.33);
    return fract((p.x + p.y) * p.z);
}

float hash21(vec2 p) {
    vec3 p3 = fract(vec3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}

float ruido2D(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    vec2 u = f * f * (3.0 - 2.0 * f);
    float a = hash21(i);
    float b = hash21(i + vec2(1.0, 0.0));
    float c = hash21(i + vec2(0.0, 1.0));
    float d = hash21(i + vec2(1.0, 1.0));
    return mix(mix(a, b, u.x), mix(c, d, u.x), u.y);
}

float fbmNubes(vec2 p) {
    float v = 0.0;
    float amp = 0.5;
    for (int i = 0; i < 4; ++i) {
        v += amp * ruido2D(p);
        p = p * 2.03 + vec2(13.7, 7.3);
        amp *= 0.5;
    }
    return v;
}

vec3 gradienteTresBandas(float y, vec3 suelo, vec3 horizonte, vec3 cenit, float expCielo) {
    if (y >= 0.0) {
        float t = pow(clamp(y, 0.0, 1.0), expCielo);
        return mix(horizonte, cenit, t);
    }
    float g = smoothstep(0.0, -0.35, y);
    return mix(horizonte, suelo, g);
}

void main() {
    // Rayo de vista de ESTE pixel en espacio de mundo: se des-proyecta el NDC
    // al plano lejano y se resta la camara. Asi el color depende de hacia donde
    // se mira y no de donde cae el pixel: el cielo va con la camara.
    vec4 lejano = uInvViewProj * vec4(vNdc, 1.0, 1.0);
    vec3 dir = normalize(lejano.xyz / lejano.w - uCamPos);

    if (uModoCielo == 0) {
        // dir.y va de -1 (suelo) a +1 (cenit) y vale 0 en el horizonte: el degradado
        // se reparte alrededor del horizonte y satura en los dos extremos.
        float t = clamp(dir.y / uTransicion * 0.5 + 0.5, 0.0, 1.0);
        FragColor = vec4(mix(uColorBottom, uColorTop, t), 1.0);
        return;
    }

    vec3 sol = normalize(uDirSol);
    float cosSol = max(dot(dir, sol), 0.0);
    vec3 color = uColorBottom;

    if (uModoCielo == 1) {
        // Dia despejado: gradiente atmosferico + sol + halo suave.
        color = gradienteTresBandas(dir.y, uColorBottom, uColorHorizonte, uColorTop, 0.55);
        float halo = pow(cosSol, 12.0) * 0.28 + pow(cosSol, 96.0) * 0.45;
        float disco = smoothstep(0.9990, 0.9997, cosSol);
        float sobreHorizonte = smoothstep(-0.04, 0.04, dir.y);
        color += uColorSol * (halo + disco * 1.15) * sobreHorizonte;
    } else if (uModoCielo == 2) {
        // Atardecer: banda calida intensa en horizonte + sol bajo.
        color = gradienteTresBandas(dir.y, uColorBottom, uColorHorizonte, uColorTop, 0.42);
        float banda = exp(-abs(dir.y) * 9.0) * (0.25 + 0.55 * pow(cosSol, 3.0));
        float halo = pow(cosSol, 10.0) * 0.42 + pow(cosSol, 72.0) * 0.55;
        float disco = smoothstep(0.9982, 0.9994, cosSol);
        float sobreHorizonte = smoothstep(-0.02, 0.05, dir.y);
        color += uColorSol * (banda * 0.45 + (halo + disco * 1.25) * sobreHorizonte);
    } else if (uModoCielo == 3) {
        // Noche estrellada: cielo nocturno + estrellas procedurales 3D + luna.
        color = gradienteTresBandas(dir.y, uColorBottom, uColorHorizonte, uColorTop, 0.50);
        float mascaraCielo = smoothstep(0.02, 0.20, dir.y);
        vec3 celdaA = floor(dir * 170.0);
        float hA = hash31(celdaA);
        float estrellaA = smoothstep(0.9945, 0.9995, hA) * 0.95;
        vec3 celdaB = floor(dir * 95.0);
        float hB = hash31(celdaB + vec3(19.1, 7.7, 3.3));
        float estrellaB = smoothstep(0.9965, 0.9998, hB) * 0.65;
        color += vec3(0.88, 0.93, 1.0) * (estrellaA + estrellaB) * mascaraCielo;
        float haloLuna = pow(cosSol, 24.0) * 0.14;
        float luna = smoothstep(0.9988, 0.9995, cosSol) * 0.85;
        color += uColorSol * (haloLuna + luna) * smoothstep(-0.02, 0.06, dir.y);
    } else if (uModoCielo == 4) {
        // Nublado: cielo difuso + capa suave de nubes proyectadas.
        color = gradienteTresBandas(dir.y, uColorBottom, uColorHorizonte, uColorTop, 0.60);
        if (dir.y > 0.0) {
            vec2 uvNube = dir.xz / (dir.y + 0.28) * 0.85;
            float n = fbmNubes(uvNube);
            float densidad = smoothstep(0.36, 0.78, n) * smoothstep(0.0, 0.22, dir.y);
            vec3 colorNube = mix(uColorHorizonte * 0.88, uColorSol, 0.45);
            color = mix(color, colorNube, densidad * 0.65);
        }
        color += uColorSol * pow(cosSol, 8.0) * 0.08 * smoothstep(-0.05, 0.10, dir.y);
    } else {
        // Estudio 3D: domo neutro con iluminacion cenital suave y horizonte limpio.
        color = gradienteTresBandas(dir.y, uColorBottom, uColorHorizonte, uColorTop, 0.70);
        float cenital = pow(max(dir.y, 0.0), 3.0) * 0.12;
        float aroHorizonte = exp(-abs(dir.y) * 18.0) * 0.05;
        color += uColorSol * (cenital + aroHorizonte);
    }

    FragColor = vec4(clamp(color, 0.0, 1.0), 1.0);
}
)";

// Cubemap del cielo (el cubo centrado en la camara, con las caras del
// Skybox). El vertice deja el cubo en el plano lejano (z = w).
inline const char* const kCubemapVertexShader = R"(#version 330 core
layout(location = 0) in vec3 aPos;
out vec3 vTexCoord;
uniform mat4 uView;
uniform mat4 uProjection;
void main() {
    vTexCoord = aPos;
    vec4 pos = uProjection * uView * vec4(aPos, 1.0);
    gl_Position = pos.xyww; // z = w para estar en el plano lejano
}
)";

inline const char* const kCubemapFragmentShader = R"(#version 330 core
in vec3 vTexCoord;
out vec4 FragColor;
uniform samplerCube uSkybox;
void main() {
    FragColor = texture(uSkybox, vTexCoord);
}
)";

#endif
