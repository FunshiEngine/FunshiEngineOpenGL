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
#ifndef SHADERRESALTADO_H
#define SHADERRESALTADO_H

// Programas del resaltado del objeto seleccionado (ver
// Rendering/Escena/ResaltadoSeleccion.h, que tiene la version CPU de cada
// curva). Parte de ShaderSources.h (ver ahi las convenciones comunes).
//
// 1. Silueta: el objeto se dibuja en una mascara. Cada fragmento compara su
//    profundidad con la de la escena ya dibujada: rojo si se ve, verde si otro
//    objeto lo tapa. La comparacion es en distancia de vista (lineal) para que
//    el margen sea parejo cerca y lejos.
// 2. Distancia: dos pasadas separables (horizontal y vertical) dan, para cada
//    pixel, la distancia euclidea al pixel visible y al tapado mas cercanos,
//    con 2 x (2r + 1) lecturas en vez de (2r + 1)^2.
// 3. Borde: se pinta con el color de acento sobre la escena. Afuera de la
//    parte visible, un nucleo nitido y una caida suave; afuera de la parte
//    tapada, una linea fina punteada y mas tenue. Dentro de la silueta no se
//    pinta nada.

// Funcion que clasifica un fragmento del objeto contra la profundidad de la
// escena. La incluyen los dos programas de silueta (malla y sprite).
inline const char* const kFragmentoResaltadoMascara = R"(
uniform sampler2D uProfundidadEscena;
uniform int uHayProfundidad;
uniform float uProyeccion10;
uniform float uProyeccion14;
uniform int uOrtografica;

float distanciaVistaResaltado(float profundidad) {
    float ndc = profundidad * 2.0 - 1.0;
    if (uOrtografica == 1) return -(ndc - uProyeccion14) / uProyeccion10;
    return uProyeccion14 / (ndc + uProyeccion10);
}

vec4 mascaraResaltado() {
    if (uHayProfundidad == 0) return vec4(1.0, 0.0, 0.0, 1.0);
    float escena = texelFetch(uProfundidadEscena, ivec2(gl_FragCoord.xy), 0).r;
    float dEscena = distanciaVistaResaltado(escena);
    float dObjeto = distanciaVistaResaltado(gl_FragCoord.z);
    float margen = max(0.01, abs(dEscena) * 0.002);
    if (dObjeto <= dEscena + margen) return vec4(1.0, 0.0, 0.0, 1.0);
    return vec4(0.0, 1.0, 0.0, 1.0);
}
)";

// Silueta de una malla: el vertex es el del pase de profundidad
// (kDepthVertexShader, con skinning), con uModelLight = proyeccion * vista *
// modelo.
inline const char* const kResaltadoSiluetaFragmentShader = R"(#version 330 core
#include "resaltado_mascara"
out vec4 FragColor;
void main() {
    FragColor = mascaraResaltado();
}
)";

// Silueta de un sprite: el vertex es el de los sprites (kSpriteVertexShader).
// Los pixeles casi transparentes no son parte de la figura.
inline const char* const kResaltadoSilueta2DFragmentShader = R"(#version 330 core
in vec2 vUv;
uniform sampler2D uTexture;
uniform int uUseTexture;
uniform vec4 uTint;
#include "resaltado_mascara"
out vec4 FragColor;
void main() {
    vec4 color = uTint;
    if (uUseTexture == 1) color *= texture(uTexture, vUv);
    if (color.a <= 0.1) discard;
    FragColor = mascaraResaltado();
}
)";

// Triangulo a pantalla completa sin atributos (ver drawFullscreenTriangle).
// Las pasadas leen con texelFetch en gl_FragCoord, asi que no necesitan UV.
inline const char* const kPantallaCompletaVertexShader = R"(#version 330 core
void main() {
    vec2 pos[3] = vec2[3](vec2(-1.0, -1.0), vec2(3.0, -1.0), vec2(-1.0, 3.0));
    gl_Position = vec4(pos[gl_VertexID], 0.0, 1.0);
}
)";

// Pasada horizontal: distancia en X al pixel visible (r) y al tapado (g) mas
// cercanos, normalizada por (radio + 1); b y a dicen si el pixel mismo es
// visible o tapado.
inline const char* const kResaltadoDistanciaFragmentShader = R"(#version 330 core
uniform sampler2D uMascara;
uniform int uRadio;
out vec4 FragColor;
void main() {
    ivec2 p = ivec2(gl_FragCoord.xy);
    ivec2 tam = textureSize(uMascara, 0);
    vec2 centro = texelFetch(uMascara, p, 0).rg;
    float tope = float(uRadio) + 1.0;
    float dVisible = tope;
    float dOculto = tope;
    for (int dx = -uRadio; dx <= uRadio; ++dx) {
        int x = p.x + dx;
        if (x < 0 || x >= tam.x) continue;
        vec2 m = texelFetch(uMascara, ivec2(x, p.y), 0).rg;
        float d = abs(float(dx));
        if (m.r > 0.5) dVisible = min(dVisible, d);
        if (m.g > 0.5) dOculto = min(dOculto, d);
    }
    FragColor = vec4(dVisible / tope, dOculto / tope,
                     centro.r > 0.5 ? 1.0 : 0.0, centro.g > 0.5 ? 1.0 : 0.0);
}
)";

// Pasada vertical y borde: completa la distancia euclidea con las distancias
// horizontales de la columna y pinta con alpha. Las curvas son las de
// ResaltadoSeleccion::alfaHalo y ResaltadoSeleccion::alfaOculto.
inline const char* const kResaltadoBordeFragmentShader = R"(#version 330 core
uniform sampler2D uDistancias;
uniform int uRadio;
uniform vec3 uColor;
uniform float uNucleo;
uniform float uCaida;
uniform float uGrosorOculto;
uniform float uPeriodo;
uniform float uAlfaOculto;
out vec4 FragColor;
void main() {
    ivec2 p = ivec2(gl_FragCoord.xy);
    ivec2 tam = textureSize(uDistancias, 0);
    vec4 centro = texelFetch(uDistancias, p, 0);
    // Dentro de la silueta (visible o tapada) no se pinta: el objeto se sigue
    // viendo tal cual y la parte tapada no tapa a lo que tiene delante.
    if (centro.b > 0.5 || centro.a > 0.5) discard;
    float tope = float(uRadio) + 1.0;
    float limite = float(uRadio) + 0.5;
    float dVisible = tope;
    float dOculto = tope;
    for (int dy = -uRadio; dy <= uRadio; ++dy) {
        int y = p.y + dy;
        if (y < 0 || y >= tam.y) continue;
        vec2 h = texelFetch(uDistancias, ivec2(p.x, y), 0).rg * tope;
        float fy = float(dy);
        if (h.x < limite) dVisible = min(dVisible, sqrt(h.x * h.x + fy * fy));
        if (h.y < limite) dOculto = min(dOculto, sqrt(h.y * h.y + fy * fy));
    }
    float alfa = 0.0;
    if (dVisible <= uNucleo) {
        alfa = 1.0;
    } else if (dVisible < tope) {
        alfa = 1.0 - smoothstep(uNucleo, uNucleo + uCaida, dVisible);
    }
    if (alfa <= 0.0 && dOculto <= uGrosorOculto) {
        float t = (gl_FragCoord.x + gl_FragCoord.y) / max(uPeriodo, 1.0);
        alfa = fract(t) >= 0.5 ? uAlfaOculto : 0.0;
    }
    if (alfa <= 0.0) discard;
    FragColor = vec4(uColor, alfa);
}
)";

// Copia de un target a la ventana (vista a pantalla completa con el
// resaltado activo: la escena se dibuja en un target para poder leer su
// profundidad y despues se copia).
inline const char* const kCopiaPantallaFragmentShader = R"(#version 330 core
uniform sampler2D uColor;
out vec4 FragColor;
void main() {
    FragColor = vec4(texelFetch(uColor, ivec2(gl_FragCoord.xy), 0).rgb, 1.0);
}
)";

#endif  // SHADERRESALTADO_H
