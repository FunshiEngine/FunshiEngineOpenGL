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
#ifndef SHADEREFECTOS_H
#define SHADEREFECTOS_H

// Efectos de pantalla (postproceso). Los efectos son fragments del proyecto
// (.frag/.glsl): cada uno lee la imagen de la escena y escribe la imagen con
// el efecto. Todos comparten el vertice de pantalla completa y el fragmento
// "efecto_comun" (entradas, uniforms y ayudas), que el proyecto incluye con
// #include "efecto_comun" en la segunda linea.
// Parte de ShaderSources.h (ver ahi las convenciones comunes).

inline const char* const kEfectoVertexShader = R"GLSL(#version 330 core
// Triangulo que cubre toda la pantalla, sin buffer de vertices.
out vec2 vUv;
void main() {
    vec2 pos[3] = vec2[3](vec2(-1.0, -1.0), vec2(3.0, -1.0), vec2(-1.0, 3.0));
    vec2 p = pos[gl_VertexID];
    vUv = p * 0.5 + 0.5;
    gl_Position = vec4(p, 0.0, 1.0);
}
)GLSL";

inline const char* const kFragmentoEfectoComun = R"GLSL(// Comun a todos los efectos de pantalla de FunshiEngine.
// Cada efecto lo incluye en su segunda linea (include "efecto_comun").
//
// Lo que el motor le pasa a cada efecto:
//   uEscena        imagen de la escena (o del efecto anterior de la cadena)
//   uResolucion    tamano de la imagen en pixeles
//   uTiempo        segundos desde que empezo la partida
//   uTiempoEfecto  segundos desde que se prendio este efecto
//   uIntensidad    0 = apagado, 1 = completo (el script la fija o la funde)
//   uParametros    cuatro valores propios de cada efecto (ver cada archivo)

in vec2 vUv;
out vec4 FragColor;

uniform sampler2D uEscena;
// El motor manda el tamano como vec3 (no tiene setter de vec2): se lee con .xy.
uniform vec3 uTamanoPantalla;
#define uResolucion (uTamanoPantalla.xy)
uniform float uTiempo;
uniform float uTiempoEfecto;
uniform float uIntensidad;
uniform vec4 uParametros;

float luminancia(vec3 c) {
    return dot(c, vec3(0.2126, 0.7152, 0.0722));
}

// Ruido blanco estable (sin seno, no se repite en GPUs con poca precision).
float azar(vec2 p) {
    vec3 p3 = fract(vec3(p.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}

// Ruido suave de valor y su suma por octavas.
float ruido(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    vec2 u = f * f * (3.0 - 2.0 * f);
    float a = azar(i);
    float b = azar(i + vec2(1.0, 0.0));
    float c = azar(i + vec2(0.0, 1.0));
    float d = azar(i + vec2(1.0, 1.0));
    return mix(mix(a, b, u.x), mix(c, d, u.x), u.y);
}

float ruidoFractal(vec2 p) {
    float suma = 0.0;
    float amp = 0.5;
    for (int i = 0; i < 4; ++i) {
        suma += amp * ruido(p);
        p = p * 2.03 + vec2(17.0, 9.0);
        amp *= 0.5;
    }
    return suma;
}

// Color de la escena en uv, sin salirse del borde.
vec3 muestra(vec2 uv) {
    vec2 medio = 0.5 / uResolucion;
    return texture(uEscena, clamp(uv, medio, 1.0 - medio)).rgb;
}

// Desenfoque barato: 8 muestras en circulo de `radio` pixeles mas el centro.
vec3 desenfoque(vec2 uv, float radio) {
    vec2 px = radio / uResolucion;
    vec3 s = muestra(uv) * 2.0;
    s += muestra(uv + vec2( px.x, 0.0));
    s += muestra(uv + vec2(-px.x, 0.0));
    s += muestra(uv + vec2(0.0,  px.y));
    s += muestra(uv + vec2(0.0, -px.y));
    s += muestra(uv + px * 0.7071);
    s += muestra(uv - px * 0.7071);
    s += muestra(uv + vec2(px.x, -px.y) * 0.7071);
    s += muestra(uv + vec2(-px.x, px.y) * 0.7071);
    return s / 10.0;
}

// Distancia al centro corrigiendo el ancho de la pantalla (circulo, no ovalo).
float distanciaCentro(vec2 uv) {
    vec2 d = uv - 0.5;
    d.x *= uResolucion.x / uResolucion.y;
    return length(d);
}

// Oscurece los bordes: 1 en el centro, menos hacia afuera.
float vineta(vec2 uv, float fuerza) {
    float d = distanciaCentro(uv);
    return 1.0 - fuerza * smoothstep(0.35, 1.05, d);
}

// Cuadro de pelicula a 24 por segundo (para grano y temblores de cine).
float cuadroCine() {
    return floor(uTiempo * 24.0);
}
)GLSL";

// Efecto de paso: deja la imagen igual. Copia la escena cuando no hay
// ningun efecto que se pueda dibujar y sirve de plantilla para los del
// proyecto (y para validar "efecto_comun" en el CI).
inline const char* const kEfectoPasoFragmentShader = R"GLSL(#version 330 core
#include "efecto_comun"

void main() {
    vec3 original = muestra(vUv);
    // Un efecto real mezcla segun uIntensidad: mix(original, conEfecto, uIntensidad).
    FragColor = vec4(original, 1.0);
}
)GLSL";

#endif  // SHADEREFECTOS_H
