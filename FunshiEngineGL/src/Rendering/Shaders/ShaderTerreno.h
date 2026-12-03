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

// Pesos de las capas: la entrada g del arreglo lleva en R, G, B y A los de
// las capas 4g..4g+3.
uniform sampler2DArray uSplat;
uniform float uResolucionSplat;
uniform int uNumCapas;
uniform sampler2D uHuecos;
uniform int uUsarHuecos;

// Tabla de las capas, una columna por capa. Fila 0: color y, en A, la entrada
// de uTexturasCapas (255 = sin textura: pinta el color; con textura, el
// color la tine). Fila 1: unidades que cubre una repeticion de la textura,
// en centesimas (R + G * 256).
uniform sampler2D uDatosCapas;
uniform sampler2DArray uTexturasCapas;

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

// Coordenadas de las tres proyecciones del pixel y sus derivadas. Se toman
// fuera del bucle de las capas: dentro, el muestreo depende del peso de cada
// capa en el pixel y las derivadas implicitas no estarian definidas.
struct Proyeccion {
    vec3 p;
    vec3 w;           // peso de cada proyeccion (triplanar)
    bool soloArriba;  // casi plano: basta la proyeccion desde arriba
    vec2 dxXZ, dyXZ, dxZY, dyZY, dxXY, dyXY;
};

// Color de la capa i. En lo plano la textura se proyecta desde arriba (XZ);
// en las pendientes se mezcla la proyeccion desde los costados para que no se
// estire en los acantilados.
vec3 colorCapa(int i, Proyeccion pr) {
    vec4 d0 = texelFetch(uDatosCapas, ivec2(i, 0), 0);
    int entrada = int(d0.a * 255.0 + 0.5);
    if (entrada == 255) return d0.rgb;
    vec4 d1 = texelFetch(uDatosCapas, ivec2(i, 1), 0);
    float tamano = (d1.r * 255.0 + d1.g * 255.0 * 256.0) / 100.0;
    float e = 1.0 / max(tamano, 0.01);
    float capa = float(entrada);
    vec3 arriba = textureGrad(uTexturasCapas, vec3(pr.p.xz * e, capa), pr.dxXZ * e, pr.dyXZ * e).rgb;
    if (pr.soloArriba) return arriba * d0.rgb;
    vec3 costadoX = textureGrad(uTexturasCapas, vec3(pr.p.zy * e, capa), pr.dxZY * e, pr.dyZY * e).rgb;
    vec3 costadoZ = textureGrad(uTexturasCapas, vec3(pr.p.xy * e, capa), pr.dxXY * e, pr.dyXY * e).rgb;
    return (costadoX * pr.w.x + arriba * pr.w.y + costadoZ * pr.w.z) * d0.rgb;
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

    Proyeccion pr;
    pr.p = vPosLocal;
    pr.soloArriba = nLocal.y > 0.8;
    pr.w = pow(abs(nLocal), vec3(4.0));
    pr.w /= max(pr.w.x + pr.w.y + pr.w.z, 1e-5);
    pr.dxXZ = dFdx(vPosLocal.xz);
    pr.dyXZ = dFdy(vPosLocal.xz);
    pr.dxZY = dFdx(vPosLocal.zy);
    pr.dyZY = dFdy(vPosLocal.zy);
    pr.dxXY = dFdx(vPosLocal.xy);
    pr.dyXY = dFdy(vPosLocal.xy);

    // Suma de las capas con peso en el pixel. Los pesos se normalizan sobre
    // las capas que existen: si solo tiene peso un canal sin capa, se ve la
    // primera.
    vec3 base = vec3(0.0);
    float total = 0.0;
    int grupos = (uNumCapas + 3) / 4;
    for (int g = 0; g < grupos; ++g) {
        vec4 pesos = textureLod(uSplat, vec3(uvSplat, float(g)), 0.0);
        for (int k = 0; k < 4; ++k) {
            int i = g * 4 + k;
            float peso = pesos[k];
            if (i >= uNumCapas || peso < 0.002) continue;
            base += peso * colorCapa(i, pr);
            total += peso;
        }
    }
    if (total > 1e-4) base /= total;
    else if (uNumCapas > 0) base = colorCapa(0, pr);
    else base = vec3(0.5);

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

// Profundidad del terreno para los mapas de sombra. Usa el mismo vertex
// shader (alturas, CDLOD y morph con la camara del frame, asi la geometria
// es la que se ve) con uView en identidad y uProjection = matriz de la luz.
// Las celdas con hueco no tapan la luz. En el cubemap de una puntual guarda
// distancia / alcance, como kDepthCuboFragmentShader.
inline const char* const kTerrenoProfundidadFragmentShader = R"(#version 330 core
in vec3 vWorldPos;
in vec2 vCelda;
out vec4 FragColor;

uniform float uResolucion;
uniform sampler2D uHuecos;
uniform int uUsarHuecos;
uniform int uEsCubo;
uniform vec3 uPosLuz;
uniform float uAlcance;

void main() {
    if (uUsarHuecos == 1) {
        vec2 uvHueco = clamp(vCelda / (uResolucion - 1.0), 0.0, 1.0);
        if (texture(uHuecos, uvHueco).r < 0.5) discard;
    }
    gl_FragDepth = (uEsCubo == 1) ? clamp(length(vWorldPos - uPosLuz) / uAlcance, 0.0, 1.0)
                                  : gl_FragCoord.z;
    FragColor = vec4(1.0);
}
)";

#endif  // SHADERTERRENO_H
