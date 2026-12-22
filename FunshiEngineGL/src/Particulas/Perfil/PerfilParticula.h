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
#ifndef PERFILPARTICULA_H
#define PERFILPARTICULA_H

#include <array>
#include <string>
#include <vector>

// Perfil de efecto: el guion de una particula a lo largo de su vida.
//
// Es un efecto completo (textura, vida, velocidad, gravedad y las curvas de
// tamano y color). Un emisor puede usarlo en vez de sus propios parametros:
// con perfil, la particula nace con los datos del perfil y sus curvas
// mandan sobre el tamano y el color; sin perfil, valen los parametros del
// emisor.
//
// Las curvas se muestrean por la fraccion de vida (0 al nacer, 1 al morir) y se
// interpolan de forma lineal entre sus puntos.
struct PerfilParticula {
    // Solo para identificar el efecto en el inspector.
    std::string nombre;
    // Ruta de la textura, relativa a la raiz de assets del proyecto.
    std::string textura;
    // Rango de vida de la particula, en segundos.
    float vidaMinima = 0.6f;
    float vidaMaxima = 1.2f;
    // Rango de velocidad inicial, en unidades de mundo por segundo.
    float velocidadMinima = 1.0f;
    float velocidadMaxima = 2.0f;
    // Aceleracion constante.
    float aceleracion[3] = {0.0f, -1.0f, 0.0f};
    // Fraccion de velocidad que se pierde por segundo.
    float rozamiento = 0.0f;
    // Multiplicadores de tamano por punto de la curva (1 = el tamano del
    // emisor). El primero corresponde al nacimiento y el ultimo a la muerte.
    std::vector<float> tamanos;
    // Colores RGBA por punto de la curva, con la misma convencion.
    std::vector<std::array<float, 4>> colores;
    // Mezcla al dibujar: false = alfa normal (humo, sangre, polvo); true =
    // aditiva, el color se suma al fondo (fuego, chispas, fogonazos).
    bool aditiva = false;
    // Giro al azar de cada particula (radianes), que se suma al del emisor:
    // giro inicial entre giroMinimo y giroMaximo y velocidad de giro entre
    // velocidadGiroMinima y velocidadGiroMaxima. Sin rango, todas las
    // particulas nacen con el mismo giro y se ven calcadas.
    float giroMinimo = 0.0f;
    float giroMaximo = 0.0f;
    float velocidadGiroMinima = 0.0f;
    float velocidadGiroMaxima = 0.0f;
    // Atlas de cuadros: la textura es una grilla de columnas x filas (el
    // primer cuadro arriba a la izquierda, por filas). Con 1 x 1 no hay atlas.
    int atlasColumnas = 1;
    int atlasFilas = 1;
    // Como elige el cuadro cada particula:
    //   Vida  = recorre todos los cuadros de su nacimiento a su muerte;
    //   Azar  = uno fijo al azar (variedad: humo, escombros);
    //   Bucle = arranca en uno al azar y avanza a cuadrosPorSegundo.
    enum class ModoAtlas { Vida, Azar, Bucle };
    ModoAtlas modoAtlas = ModoAtlas::Vida;
    float cuadrosPorSegundo = 0.0f;

    int cuadros() const { return atlasColumnas * atlasFilas; }
    // Cuadro que corresponde a una particula con esa fraccion de vida, esa
    // edad (segundos vividos) y ese cuadro inicial.
    int cuadroEn(float fraccion, float edad, int cuadroInicial) const;
    // Region uv (u0, v0, u1, v1) del cuadro, con v hacia arriba como el quad.
    void regionCuadro(int cuadro, float uv[4]) const;

    // Un perfil sin curvas no cambia el tamano ni el color: es valido, pero
    // se comporta como un emisor sin perfil.
    bool tieneCurvas() const { return !tamanos.empty() || !colores.empty(); }

    // Multiplicador de tamano en la fraccion de vida f (0..1). Sin curva de
    // tamanos devuelve 1.
    float multiplicadorTamano(float f) const;

    // Color RGBA en la fraccion de vida f (0..1). Sin curva de colores
    // devuelve blanco opaco.
    void colorEn(float f, float salida[4]) const;
};

#endif
