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
#ifndef SHADERTERRENO_H
#define SHADERTERRENO_H

// Programa del terreno (CDLOD). Parte de ShaderSources.h.
//
// Cada nodo del quadtree se dibuja con la misma grilla de 32 x 32 celdas en
// [0, 1] (atributo 0, x y z). uNodo dice que parte del heightmap cubre:
// esquina (x0, z0) y lado, en celdas. La altura sale de una textura R16
// (uAlturas) con filtro lineal, en el vertex shader.
//
// Geomorphing (Strugar 2010): entre uMorph.x y uMorph.y de distancia a la
// camara, los vertices impares de la grilla se deslizan hasta el vertice par
// de abajo; al final del tramo el nodo tiene la forma exacta del nivel de
// arriba y el cambio de nivel no se nota.
//
// Unidades de textura: 0 alturas, 1 splatmap, 2 huecos, 4..11 sombras (ver
// UniformsSombras.h), 12..15 texturas de las capas.

inline const char* const kTerrenoVertexShader = R"(#version 330 core
layout(location = 0) in vec3 aPosition;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProjection;

uniform sampler2D uAlturas;
uniform float uResolucion;      // vertices por lado del heightmap
uniform vec3 uTamano;           // ancho, alto, largo (espacio local)
uniform vec3 uNodo;             // x0, z0, lado (en celdas)
uniform vec4 uMorph;            // x, y: distancia de inicio y fin del deslizamiento
uniform vec3 uCamaraLocal;

out vec3 vWorldPos;
out vec3 vPosLocal;
out vec2 vCelda;

const float kGrilla = 32.0;

float alturaCelda(vec2 celda) {
    vec2 uv = (celda + 0.5) / uResolucion;
    return textureLod(uAlturas, uv, 0.0).r * uTamano.y;
}

vec3 posicionLocal(vec2 celda) {
    vec2 paso = uTamano.xz / (uResolucion - 1.0);
    return vec3(celda.x * paso.x, alturaCelda(celda), celda.y * paso.y);
}

void main() {
    vec2 grilla = aPosition.xz;
    vec2 celda = uNodo.xy + grilla * uNodo.z;
    float distancia = distance(posicionLocal(celda), uCamaraLocal);
    float k = clamp((distancia - uMorph.x) / max(uMorph.y - uMorph.x, 1e-4), 0.0, 1.0);
    // 0 en los vertices pares, 1/kGrilla en los impares.
    vec2 impar = fract(grilla * kGrilla * 0.5) * 2.0 / kGrilla;
    celda = uNodo.xy + (grilla - impar * k) * uNodo.z;

    vec3 local = posicionLocal(celda);
    vPosLocal = local;
    vCelda = celda;
    vec4 mundo = uModel * vec4(local, 1.0);
    vWorldPos = mundo.xyz;
    gl_Position = uProjection * uView * mundo;
}
)";

inline const char* const kTerrenoFragmentShader = R"(#version 330 core
in vec3 vWorldPos;
in vec3 vPosLocal;
in vec2 vCelda;
out vec4 FragColor;

uniform vec3 uCameraPosition;
uniform mat3 uNormalMatrix;

uniform sampler2D uAlturas;
uniform float uResolucion;
uniform vec3 uTamano;

uniform sampler2D uSplat;
uniform float uResolucionSplat;
uniform sampler2D uHuecos;
uniform int uUsarHuecos;

// Capas: R, G, B y A del splatmap. Sin textura pinta su color; con textura,
// el color la tine. uCapaTamano son las unidades que cubre una repeticion.
uniform sampler2D uCapa0;
uniform sampler2D uCapa1;
uniform sampler2D uCapa2;
uniform sampler2D uCapa3;
uniform int uCapaTextura[4];
uniform vec3 uCapaColor[4];
uniform float uCapaTamano[4];

// Pincel del editor: anillo sobre el terreno (radio 0 = sin pincel).
uniform vec3 uPincelCentro;     // espacio local
uniform float uPincelRadio;
uniform vec3 uPincelColor;

#include "iluminacion"

float alturaCelda(vec2 celda) {
    vec2 uv = (celda + 0.5) / uResolucion;
    return textureLod(uAlturas, uv, 0.0).r * uTamano.y;
}

// Normal del terreno en el pixel, por diferencias centrales del heightmap: no
// depende del nivel de detalle con que se dibujo el nodo.
vec3 normalLocal(vec2 celda) {
    vec2 paso = uTamano.xz / (uResolucion - 1.0);
    float hx = alturaCelda(celda + vec2(1.0, 0.0)) - alturaCelda(celda - vec2(1.0, 0.0));
    float hz = alturaCelda(celda + vec2(0.0, 1.0)) - alturaCelda(celda - vec2(0.0, 1.0));
    return normalize(vec3(-hx / (2.0 * paso.x), 1.0, -hz / (2.0 * paso.y)));
}

// Color de una capa. En lo plano se proyecta desde arriba (XZ); en las
// pendientes se mezcla la proyeccion desde los costados (triplanar) para que
// la textura no se estire en los acantilados.
vec3 colorCapa(sampler2D tex, int conTextura, vec3 color, float tamano, vec3 p, vec3 n) {
    if (conTextura == 0) return color;
    float escala = 1.0 / max(tamano, 0.01);
    vec3 arriba = texture(tex, p.xz * escala).rgb;
    if (n.y > 0.8) return arriba * color;
    vec3 w = pow(abs(n), vec3(4.0));
    w /= max(w.x + w.y + w.z, 1e-5);
    vec3 costadoX = texture(tex, p.zy * escala).rgb;
    vec3 costadoZ = texture(tex, p.xy * escala).rgb;
    return (costadoX * w.x + arriba * w.y + costadoZ * w.z) * color;
}

void main() {
    float celdas = uResolucion - 1.0;
    if (uUsarHuecos == 1) {
        vec2 uvHueco = clamp(vCelda / celdas, 0.0, 1.0);
        if (texture(uHuecos, uvHueco).r < 0.5) discard;
    }

    vec3 nLocal = normalLocal(vCelda);
    vec3 N = normalizarSeguro(uNormalMatrix * nLocal);
    vec3 V = normalizarSeguro(uCameraPosition - vWorldPos);

    // El texel s del splatmap corresponde a u = s / (resolucionSplat - 1).
    vec2 u = clamp(vCelda / celdas, 0.0, 1.0);
    vec2 uvSplat = (u * (uResolucionSplat - 1.0) + 0.5) / uResolucionSplat;
    vec4 pesos = texture(uSplat, uvSplat);
    pesos /= max(pesos.r + pesos.g + pesos.b + pesos.a, 1e-4);

    vec3 base = vec3(0.0);
    base += pesos.r * colorCapa(uCapa0, uCapaTextura[0], uCapaColor[0], uCapaTamano[0], vPosLocal, nLocal);
    base += pesos.g * colorCapa(uCapa1, uCapaTextura[1], uCapaColor[1], uCapaTamano[1], vPosLocal, nLocal);
    base += pesos.b * colorCapa(uCapa2, uCapaTextura[2], uCapaColor[2], uCapaTamano[2], vPosLocal, nLocal);
    base += pesos.a * colorCapa(uCapa3, uCapaTextura[3], uCapaColor[3], uCapaTamano[3], vPosLocal, nLocal);

    vec3 color = uGlobalAmbient * base;
    for (int i = 0; i < MAX_LIGHTS; ++i) {
        if (i >= uLightCount) break;
        color += contribucionLuz(i, N, V, vWorldPos, base, base, vec3(0.0), 0.0);
    }

    if (uPincelRadio > 0.0) {
        float d = distance(vPosLocal.xz, uPincelCentro.xz);
        // Linea de ~2 pixeles en pantalla, con un pixel de antialias: nitida a
        // cualquier distancia y con cualquier radio.
        float px = max(fwidth(d), 1e-5);
        float borde = abs(d - uPincelRadio) / px;
        float anillo = 1.0 - smoothstep(1.0, 2.0, borde);
        float interior = d < uPincelRadio ? 0.12 : 0.0;
        color = mix(color, uPincelColor, max(anillo, interior));
    }

    color = aplicarNiebla(color, length(vWorldPos - uCameraPosition));
    FragColor = vec4(color, 1.0);
}
)";

#endif  // SHADERTERRENO_H
