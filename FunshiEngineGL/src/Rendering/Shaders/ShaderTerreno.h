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
// Instanciado: con uInstanciado == 1 cada copia trae su nodo en la columna 0
// y su deslizamiento en la columna 1 (atributos 7 a 10).
layout(location = 7) in mat4 aNodoInstancia;
uniform int uInstanciado;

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
    vec3 nodo = (uInstanciado == 1) ? aNodoInstancia[0].xyz : uNodo;
    vec4 morph = (uInstanciado == 1) ? aNodoInstancia[1] : uMorph;
    vec2 grilla = aPosition.xz;
    vec2 celda = nodo.xy + grilla * nodo.z;
    float distancia = distance(posicionLocal(celda), uCamaraLocal);
    float k = clamp((distancia - morph.x) / max(morph.y - morph.x, 1e-4), 0.0, 1.0);
    // 0 en los vertices pares, 1/kGrilla en los impares.
    vec2 impar = fract(grilla * kGrilla * 0.5) * 2.0 / kGrilla;
    celda = nodo.xy + (grilla - impar * k) * nodo.z;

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

// Tabla de las capas, una columna por capa (cantidad x 3 texels):
// - Fila 0: color y, en A, entrada de uTexturasCapas (255 = sin textura).
// - Fila 1: tamano en centesimas (RG), entrada de uNormalesCapas en B (255 = sin
//   normal map) y fuerza normal en A (0..255 -> 0..2).
// - Fila 2: R > 0.5 activa anti-repeticion estocastica (Heitz & Neyret 2018).
uniform sampler2D uDatosCapas;
uniform sampler2DArray uTexturasCapas;
uniform sampler2DArray uNormalesCapas;
uniform float uContrasteMezcla;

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

vec2 hashEstocastico(vec2 p) {
    return fract(sin(vec2(dot(p, vec2(127.1, 311.7)), dot(p, vec2(269.5, 183.3)))) * 43758.5453);
}

// Muestreo estocastico sobre grilla triangular (Heitz & Neyret 2018) usando
// textureGrad para preservar mipmaps sin discontinuidades.
vec4 muestrearArr(sampler2DArray arr, vec2 uv, float capa, vec2 dx, vec2 dy, bool antiTiling) {
    if (!antiTiling) return textureGrad(arr, vec3(uv, capa), dx, dy);
    vec2 skewed = mat2(1.0, 0.0, -0.57735027, 1.15470054) * uv;
    vec2 cell = floor(skewed);
    vec2 f = fract(skewed);
    vec3 bw;
    vec2 v0, v1, v2;
    if (f.x + f.y < 1.0) {
        bw = vec3(1.0 - f.x - f.y, f.x, f.y);
        v0 = cell;
        v1 = cell + vec2(1.0, 0.0);
        v2 = cell + vec2(0.0, 1.0);
    } else {
        bw = vec3(f.x + f.y - 1.0, 1.0 - f.y, 1.0 - f.x);
        v0 = cell + vec2(1.0, 1.0);
        v1 = cell + vec2(0.0, 1.0);
        v2 = cell + vec2(1.0, 0.0);
    }
    vec4 s0 = textureGrad(arr, vec3(uv + hashEstocastico(v0), capa), dx, dy);
    vec4 s1 = textureGrad(arr, vec3(uv + hashEstocastico(v1), capa), dx, dy);
    vec4 s2 = textureGrad(arr, vec3(uv + hashEstocastico(v2), capa), dx, dy);
    return s0 * bw.x + s1 * bw.y + s2 * bw.z;
}

vec4 muestrearTriplanar(sampler2DArray arr, float capa, float e, Proyeccion pr, bool antiTiling) {
    vec4 arriba = muestrearArr(arr, pr.p.xz * e, capa, pr.dxXZ * e, pr.dyXZ * e, antiTiling);
    if (pr.soloArriba) return arriba;
    vec4 costadoX = muestrearArr(arr, pr.p.zy * e, capa, pr.dxZY * e, pr.dyZY * e, antiTiling);
    vec4 costadoZ = muestrearArr(arr, pr.p.xy * e, capa, pr.dxXY * e, pr.dyXY * e, antiTiling);
    return costadoX * pr.w.x + arriba * pr.w.y + costadoZ * pr.w.z;
}

struct MuestraCapa {
    vec3 color;
    float altura;       // micro-altura [0..1] para height-based splatting
    vec3 normalTangente;
    float fuerzaNormal;
    bool tieneNormal;
};

MuestraCapa evaluarCapa(int i, Proyeccion pr) {
    MuestraCapa m;
    m.normalTangente = vec3(0.0, 0.0, 1.0);
    m.fuerzaNormal = 0.0;
    m.tieneNormal = false;

    vec4 d0 = texelFetch(uDatosCapas, ivec2(i, 0), 0);
    vec4 d1 = texelFetch(uDatosCapas, ivec2(i, 1), 0);
    vec4 d2 = texelFetch(uDatosCapas, ivec2(i, 2), 0);
    int entrada = int(d0.a * 255.0 + 0.5);
    float tamano = (d1.r * 255.0 + d1.g * 255.0 * 256.0) / 100.0;
    float e = 1.0 / max(tamano, 0.01);
    bool antiTiling = d2.r > 0.5;

    if (entrada == 255) {
        m.color = d0.rgb;
        m.altura = dot(d0.rgb, vec3(0.299, 0.587, 0.114));
    } else {
        vec4 tex = muestrearTriplanar(uTexturasCapas, float(entrada), e, pr, antiTiling);
        m.color = tex.rgb * d0.rgb;
        // Si el canal alfa trae mapa de altura (< 0.99), usarlo; si no, luminancia.
        m.altura = (tex.a < 0.99) ? tex.a : dot(tex.rgb, vec3(0.299, 0.587, 0.114));
    }

    int entradaN = int(d1.b * 255.0 + 0.5);
    float fuerzaN = d1.a * 2.0;
    if (entradaN != 255 && fuerzaN > 0.001) {
        vec3 nTex = muestrearTriplanar(uNormalesCapas, float(entradaN), e, pr, antiTiling).rgb;
        vec3 tn = nTex * 2.0 - 1.0;
        tn.xy *= fuerzaN;
        m.normalTangente = normalizarSeguro(tn);
        m.fuerzaNormal = fuerzaN;
        m.tieneNormal = true;
    }
    return m;
}

void main() {
    float celdas = uResolucion - 1.0;
    if (uUsarHuecos == 1) {
        vec2 uvHueco = clamp(vCelda / celdas, 0.0, 1.0);
        if (texture(uHuecos, uvHueco).r < 0.5) discard;
    }

    vec3 nLocal = normalLocal(vCelda);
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

    // Suma de las capas con peso en el pixel. Con uContrasteMezcla > 0 se usa
    // height-based texture splatting para transiciones nitidas entre materiales.
    vec3 base = vec3(0.0);
    vec3 normalTangenteMezclada = vec3(0.0);
    float pesoNormal = 0.0;
    float total = 0.0;
    int grupos = (uNumCapas + 3) / 4;
    for (int g = 0; g < grupos; ++g) {
        vec4 pesos = textureLod(uSplat, vec3(uvSplat, float(g)), 0.0);
        for (int k = 0; k < 4; ++k) {
            int i = g * 4 + k;
            float peso = pesos[k];
            if (i >= uNumCapas || peso < 0.002) continue;
            MuestraCapa mc = evaluarCapa(i, pr);
            float wEfectivo = peso;
            if (uContrasteMezcla > 0.01) {
                wEfectivo = peso * exp(uContrasteMezcla * (peso + mc.altura * 0.5 - 1.0));
            }
            base += wEfectivo * mc.color;
            if (mc.tieneNormal) {
                normalTangenteMezclada += wEfectivo * mc.normalTangente;
                pesoNormal += wEfectivo;
            }
            total += wEfectivo;
        }
    }
    if (total > 1e-4) {
        base /= total;
        if (pesoNormal > 1e-4) {
            vec3 nTan = normalizarSeguro(mix(vec3(0.0, 0.0, 1.0), normalTangenteMezclada / pesoNormal,
                                             clamp(pesoNormal / total, 0.0, 1.0)));
            // Marco tangente local derivado de nLocal (eje X hacia +X, bitangente hacia +Z).
            vec3 T = normalizarSeguro(vec3(1.0, 0.0, 0.0) - nLocal * nLocal.x);
            vec3 B = normalizarSeguro(cross(nLocal, T));
            nLocal = normalizarSeguro(T * nTan.x + B * nTan.y + nLocal * nTan.z);
        }
    } else if (uNumCapas > 0) {
        base = evaluarCapa(0, pr).color;
    } else {
        base = vec3(0.5);
    }

    vec3 N = normalizarSeguro(uNormalMatrix * nLocal);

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
