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
#ifndef RESALTADOSELECCION_H
#define RESALTADOSELECCION_H

struct Apariencia;

// Resaltado del objeto seleccionado en la vista de escena: un borde que brilla
// con el color de resaltado de la interfaz (el acento mientras no se
// personalice en Opciones > Apariencia), un poco difuminado hacia afuera para
// que se lea como resaltado y no como una linea mas de la escena.
//
// La pasada (SceneRenderer::dibujarResaltado) tiene tres pasos: dibuja la
// silueta del objeto en una mascara (rojo = parte visible, verde = parte
// tapada por otro objeto), mide en dos pasadas separables la distancia de cada
// pixel a la mascara y pinta el borde sobre la escena. La parte tapada no se
// rellena: solo lleva una linea fina, punteada y mas tenue en su contorno, para
// que se note que esta detras sin superponerse a lo que la tapa.
//
// Este modulo es la parte CPU de esa pasada (nada de OpenGL ni glm): resuelve
// los parametros desde el perfil de apariencia y la escala de la interfaz, y
// replica las curvas que usan los shaders, para poder probarlas en los targets
// headless.
namespace ResaltadoSeleccion {

// Anchos de referencia a escala 1, en pixeles de la vista.
inline constexpr float kNucleo = 1.5f;        // tramo nitido, alpha 1
inline constexpr float kCaida = 3.0f;         // difuminado hasta alpha 0
inline constexpr float kGrosorOculto = 1.0f;  // linea de la parte tapada
inline constexpr float kPeriodoPunteado = 6.0f;
inline constexpr float kAlfaOculto = 0.5f;
// Radio maximo que recorren los shaders de distancia. Acota el costo por pixel
// (2 x (2r + 1) lecturas) y el ancho del borde con escalas muy grandes.
inline constexpr int kRadioMaximo = 20;
inline constexpr float kEscalaMinima = 0.5f;
inline constexpr float kEscalaMaxima = 4.0f;

struct Parametros {
    float color[3] = {0.26f, 0.59f, 0.98f};
    float nucleo = kNucleo;
    float caida = kCaida;
    float grosorOculto = kGrosorOculto;
    float periodoPunteado = kPeriodoPunteado;
    float alfaOculto = kAlfaOculto;
    // Pixeles que tienen que recorrer los shaders de distancia (entero, ya
    // acotado a kRadioMaximo).
    int radio = 5;
};

// Parametros para el perfil dado (null = valores por defecto) y la escala de
// la interfaz (la misma que usa ImGui; fuera de rango se acota, no finita cae
// a 1). El color es el de resaltado personalizado o, si no lo hay, el acento;
// en modo blanco y negro es el opuesto al fondo, igual que la grilla, para que
// siempre se vea.
Parametros resolver(const Apariencia* apariencia, float escalaInterfaz);

// Alpha del borde a "distancia" pixeles del pixel visible mas cercano de la
// silueta: 1 en el nucleo, cae suave (smoothstep) hasta 0 al final de la caida.
float alfaHalo(float distancia, const Parametros& p);

// Alpha de la linea de la parte tapada en el pixel (x, y) a "distancia" del
// pixel tapado mas cercano: punteada en diagonal de pantalla, 0 fuera del
// grosor.
float alfaOculto(float distancia, float x, float y, const Parametros& p);

// Distancia a la camara (en unidades de vista, positiva hacia adelante) de una
// profundidad del z-buffer en [0, 1], a partir de los dos terminos de la
// matriz de proyeccion que la definen (col-major: [10] y [14]). Sirve para
// perspectiva y ortografica (ProyeccionCamara::esOrtografica dice cual); asi
// no hace falta conocer near/far.
float distanciaVista(float profundidad, float p10, float p14, bool ortografica);

// Margen con el que un fragmento del objeto todavia cuenta como visible frente
// a la profundidad de la escena: el propio objeto escribio esa profundidad, y
// la precision del z-buffer empeora con la distancia.
float margen(float distancia);

// true si el fragmento del objeto a "distanciaObjeto" queda delante (o es) lo
// que se ve en ese pixel de la escena, a "distanciaEscena".
bool esVisible(float distanciaObjeto, float distanciaEscena);

}  // namespace ResaltadoSeleccion

#endif  // RESALTADOSELECCION_H
