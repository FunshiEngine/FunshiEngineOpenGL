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
#ifndef SHADERIMPOSTOR_H
#define SHADERIMPOSTOR_H

// Programas de impostores 3D:
//   - horneado ortografico de albedo con fondo transparente (RGBA8),
//   - horneado ortografico del mapa de normales en espacio de tarjeta (RGBA8),
//   - dibujado en tiempo real de carteles instanciados iluminados con el
//     fragmento compartido "iluminacion" (luces, sombras y niebla).
// Parte de ShaderSources.h (ver ahi las convenciones comunes).

// Vertex compartido por los pases de horneado ortografico (albedo y normales).
// Proyecta la malla en su espacio local visto desde la camara ortografica y
// construye el marco TBN en espacio de vista (espacio tangente del cartel).
inline const char* const kImpostorHornearVertexShader = R"(#version 330 core
layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUv;
layout(location = 3) in vec3 aTangent;
layout(location = 4) in vec3 aBitangent;

uniform mat4 uView;
uniform mat4 uProjection;

out vec3 vNormalView;
out vec2 vUv;
out mat3 vTbnView;

void main() {
    mat3 rotVista = mat3(uView);
    vec3 n = rotVista * aNormal;
    float lenN = length(n);
    vec3 nNorm = (lenN > 1e-6) ? (n / lenN) : vec3(0.0, 0.0, 1.0);

    vec3 tRespaldo = (abs(nNorm.x) < 0.9) ? vec3(1.0, 0.0, 0.0) : vec3(0.0, 1.0, 0.0);
    vec3 t = rotVista * aTangent;
    float lenT = length(t);
    vec3 tNorm = (lenT > 1e-6) ? (t / lenT) : tRespaldo;
    tNorm = tNorm - dot(tNorm, nNorm) * nNorm;
    float lenTOrt = length(tNorm);
    tNorm = (lenTOrt > 1e-6) ? (tNorm / lenTOrt) : normalize(tRespaldo - dot(tRespaldo, nNorm) * nNorm);

    vec3 b = cross(nNorm, tNorm);
    if (dot(b, rotVista * aBitangent) < 0.0) b = -b;

    vNormalView = nNorm;
    vTbnView = mat3(tNorm, b, nNorm);
    vUv = aUv;
    gl_Position = uProjection * (uView * vec4(aPosition, 1.0));
}
)";

// Pase de horneado de albedo: escribe el color base sin iluminacion y alfa 1.0
// sobre los pixeles cubiertos (el fondo se limpio con alfa 0.0). Descarta
// texels transparentes de texturas difusas (p. ej. hojas de arboles).
inline const char* const kImpostorHornearAlbedoFragmentShader = R"(#version 330 core
in vec3 vNormalView;
in vec2 vUv;
in mat3 vTbnView;
out vec4 FragColor;

uniform vec4 uMaterialDiffuse;
uniform vec4 uMaterialEmission;
uniform vec4 uMaterialUvTransform;
uniform sampler2D uDiffuseTex;
uniform int uUseTexture;
uniform sampler2D uEmissionTex;
uniform int uUseEmissionMap;

void main() {
    vec2 uvScale = (uMaterialUvTransform.xy == vec2(0.0)) ? vec2(1.0) : uMaterialUvTransform.xy;
    vec2 uv = vUv * uvScale + uMaterialUvTransform.zw;

    vec3 albedo = uMaterialDiffuse.rgb;
    if (uUseTexture == 1) {
        vec4 tex = texture(uDiffuseTex, uv);
        if (tex.a < 0.5) discard;
        albedo *= tex.rgb;
    }
    vec3 emision = uMaterialEmission.rgb;
    if (uUseEmissionMap == 1) {
        emision *= texture(uEmissionTex, uv).rgb;
    }
    FragColor = vec4(clamp(albedo + emision, vec3(0.0), vec3(1.0)), 1.0);
}
)";

// Pase de horneado del mapa de normales: codifica la normal en espacio de la
// camara ortografica (espacio tangente del cartel) en [0, 1]^3 con alfa 1.0.
// Perturba con el normal map original del modelo si existe y corrige caras
// traseras en materiales doble cara.
inline const char* const kImpostorHornearNormalFragmentShader = R"(#version 330 core
in vec3 vNormalView;
in vec2 vUv;
in mat3 vTbnView;
out vec4 FragColor;

uniform vec4 uMaterialUvTransform;
uniform sampler2D uDiffuseTex;
uniform int uUseTexture;
uniform sampler2D uNormalTex;
uniform int uUseNormalMap;

void main() {
    vec2 uvScale = (uMaterialUvTransform.xy == vec2(0.0)) ? vec2(1.0) : uMaterialUvTransform.xy;
    vec2 uv = vUv * uvScale + uMaterialUvTransform.zw;

    if (uUseTexture == 1) {
        if (texture(uDiffuseTex, uv).a < 0.5) discard;
    }

    float lenN = length(vNormalView);
    vec3 N = (lenN > 1e-6) ? (vNormalView / lenN) : vec3(0.0, 0.0, 1.0);
    if (uUseNormalMap == 1) {
        vec3 tn = texture(uNormalTex, uv).rgb * 2.0 - 1.0;
        float lenTn = length(tn);
        if (lenTn > 1e-6) {
            vec3 pert = vTbnView * (tn / lenTn);
            float lenP = length(pert);
            if (lenP > 1e-6) N = pert / lenP;
        }
    }
    if (!gl_FrontFacing) N = -N;
    FragColor = vec4(N * 0.5 + 0.5, 1.0);
}
)";

// Vertex de dibujado del cartel impostor (individual o instanciado en atributos
// 7..10). Cada matriz empaqueta los ejes del cartel en mundo y el indice de
// vista azimutal en la componente w de la primera columna.
inline const char* const kImpostorVertexShader = R"(#version 330 core
layout(location = 0) in vec3 aPosition;
layout(location = 2) in vec2 aUv;
layout(location = 7) in mat4 aModeloInstancia;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProjection;
uniform int uInstanciado;

out vec3 vWorldPos;
out vec2 vUv;
out mat3 vTbn;
out float vVista;

vec3 normalizarSeguroV(vec3 v, vec3 respaldo) {
    float len = length(v);
    return (len > 1e-6) ? (v / len) : respaldo;
}

void main() {
    mat4 datos = (uInstanciado == 1) ? aModeloInstancia : uModel;
    vec3 ejeDerecha = datos[0].xyz;
    vec3 ejeArriba = datos[1].xyz;
    vec3 ejeFrente = normalizarSeguroV(datos[2].xyz, vec3(0.0, 0.0, 1.0));
    vec3 centro = datos[3].xyz;

    vec3 worldPos = centro + ejeDerecha * aPosition.x + ejeArriba * aPosition.y;
    vWorldPos = worldPos;
    vUv = aUv;
    vVista = datos[0].w;

    vec3 T = normalizarSeguroV(ejeDerecha, vec3(1.0, 0.0, 0.0));
    vec3 B = normalizarSeguroV(ejeArriba, vec3(0.0, 1.0, 0.0));
    vTbn = mat3(T, B, ejeFrente);

    gl_Position = uProjection * (uView * vec4(worldPos, 1.0));
}
)";

// Fragment de dibujado del cartel impostor: recorta por alfa la silueta
// horneada, reconstruye el color sin halo oscuro, transforma la normal
// horneada al espacio mundo con la base del cartel y evalua todas las luces,
// sombras y niebla del motor.
inline const char* const kImpostorFragmentShader = R"(#version 330 core
in vec3 vWorldPos;
in vec2 vUv;
in mat3 vTbn;
in float vVista;
out vec4 FragColor;

uniform vec3 uCameraPosition;
uniform float uDistanceFadeStart;
uniform float uDistanceFadeEnd;

uniform sampler2D uImpostorAlbedo;
uniform sampler2D uImpostorNormal;
uniform int uAtlasColumnas;
uniform int uAtlasFilas;
uniform int uAtlasVistas;
uniform float uMargenUv;

uniform vec3 uImpostorAmbient;
uniform vec3 uImpostorSpecular;
uniform float uImpostorShininess;

#include "iluminacion"

void main() {
    float distanciaCamara = length(vWorldPos - uCameraPosition);
    if (distanciaCamara >= uDistanceFadeEnd) discard;
    float rangoDifuminado = max(0.0001, uDistanceFadeEnd - uDistanceFadeStart);
    float t = clamp((distanciaCamara - uDistanceFadeStart) / rangoDifuminado,
                    0.0, 1.0);
    float opacidadDistancia = 1.0 - t * t;

    int totalVistas = max(1, uAtlasVistas);
    int idx = int(floor(vVista + 0.5));
    idx = idx - (idx / totalVistas) * totalVistas;
    if (idx < 0) idx += totalVistas;
    int cols = max(1, uAtlasColumnas);
    int filas = max(1, uAtlasFilas);
    int col = idx - (idx / cols) * cols;
    int fila = idx / cols;

    vec2 uvLocal = clamp(vUv, vec2(uMargenUv), vec2(1.0 - uMargenUv));
    vec2 uvAtlas = (vec2(float(col), float(fila)) + uvLocal) /
                   vec2(float(cols), float(filas));

    vec4 texAlbedo = texture(uImpostorAlbedo, uvAtlas);
    if (texAlbedo.a < 0.5) discard;
    vec3 baseDiffuse = clamp(texAlbedo.rgb / max(texAlbedo.a, 0.5),
                             vec3(0.0), vec3(1.0));

    vec3 nCard = texture(uImpostorNormal, uvAtlas).rgb * 2.0 - 1.0;
    vec3 N = normalizarSeguro(vTbn * nCard);
    if (length(N) < 1e-5) N = normalizarSeguro(vTbn[2]);
    vec3 V = normalizarSeguro(uCameraPosition - vWorldPos);

    vec3 baseAmbient = baseDiffuse * uImpostorAmbient;
    vec3 color = uGlobalAmbient * baseAmbient;
    for (int i = 0; i < MAX_LIGHTS; ++i) {
        if (i >= uLightCount) break;
        color += contribucionLuz(i, N, V, vWorldPos, baseAmbient,
                                 baseDiffuse, uImpostorSpecular,
                                 uImpostorShininess);
    }
    color = aplicarNiebla(color, distanciaCamara);

    FragColor = vec4(color, opacidadDistancia);
}
)";

#endif
