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
// Descarte de objetos de la pasada de escena: planos de la camara, caja en
// el mundo, distancia y tamano minimo en pantalla.
#include "SombrasTestsDetalle.h"
#include "../FunshiEngineGL/src/Rendering/Escena/DescarteObjetos.h"
#include "../FunshiEngineGL/src/Rendering/Escena/OrdenDibujo.h"

#include <glm/gtc/matrix_transform.hpp>

using namespace SombrasTestsDetalle;
using Rendering::DescarteObjetos;
using Rendering::MotivoDescarte;
using Rendering::ReglasDescarte;

namespace {

// Camara en (0, 0, 10) mirando a -Z, 60 grados, 16:9, de 0,1 a 100.
const glm::mat4 kVista = glm::lookAt(glm::vec3(0.f, 0.f, 10.f), glm::vec3(0.f), glm::vec3(0.f, 1.f, 0.f));
const glm::mat4 kProyeccion = glm::perspective(glm::radians(60.f), 16.f / 9.f, 0.1f, 100.f);

bool descarta(const DescarteObjetos& d, const glm::vec3& mn, const glm::vec3& mx,
              MotivoDescarte* motivo = nullptr) {
    MotivoDescarte m = MotivoDescarte::Cantidad;
    const bool r = d.descartar(mn, mx, m);
    if (motivo) *motivo = m;
    return r;
}

}  // namespace

void testFrustumDeLaCamara() {
    ReglasDescarte reglas;
    reglas.distancia = false;
    const DescarteObjetos d(kVista, kProyeccion, 720, reglas);
    MotivoDescarte m;
    CHECK(!descarta(d, glm::vec3(-1.f), glm::vec3(1.f)), "la caja frente a la camara se dibuja");
    CHECK(descarta(d, glm::vec3(-1.f, -1.f, 20.f), glm::vec3(1.f, 1.f, 22.f), &m) &&
              m == MotivoDescarte::Frustum,
          "la caja detras de la camara se descarta por frustum");
    CHECK(descarta(d, glm::vec3(40.f, -1.f, -1.f), glm::vec3(42.f, 1.f, 1.f)),
          "la caja muy a la derecha se descarta");
    CHECK(descarta(d, glm::vec3(-1.f, -1.f, -200.f), glm::vec3(1.f, 1.f, -150.f)),
          "la caja pasado el plano lejano se descarta");
    CHECK(!descarta(d, glm::vec3(-50.f, -1.f, -1.f), glm::vec3(50.f, 1.f, 1.f)),
          "la caja que cruza todo el campo se dibuja");
    CHECK(!descarta(d, glm::vec3(-1.f, -1.f, 9.f), glm::vec3(1.f, 1.f, 11.f)),
          "la caja que envuelve a la camara se dibuja");
    ReglasDescarte apagado;
    apagado.frustum = false;
    apagado.distancia = false;
    const DescarteObjetos sin(kVista, kProyeccion, 720, apagado);
    CHECK(!descarta(sin, glm::vec3(-1.f, -1.f, 20.f), glm::vec3(1.f, 1.f, 22.f)),
          "con el descarte apagado no se descarta nada");
}

void testCajaEnElMundo() {
    glm::vec3 mn, mx;
    Rendering::cajaEnMundo(glm::mat4(1.f), glm::vec3(-1.f), glm::vec3(1.f), mn, mx);
    CHECK(cercaDe(mn, glm::vec3(-1.f)) && cercaDe(mx, glm::vec3(1.f)), "identidad: la misma caja");
    const glm::mat4 m = glm::translate(glm::mat4(1.f), glm::vec3(5.f, 0.f, 0.f)) *
                        glm::rotate(glm::mat4(1.f), glm::radians(45.f), glm::vec3(0.f, 1.f, 0.f)) *
                        glm::scale(glm::mat4(1.f), glm::vec3(2.f, 1.f, 1.f));
    Rendering::cajaEnMundo(m, glm::vec3(-1.f), glm::vec3(1.f), mn, mx);
    const float e = 3.f * std::sqrt(0.5f);  // (2 + 1) * cos 45
    CHECK(cercaDe(mn, glm::vec3(5.f - e, -1.f, -e), 1e-4f) &&
              cercaDe(mx, glm::vec3(5.f + e, 1.f, e), 1e-4f),
          "rotada y escalada: la caja envuelve las 8 esquinas");
    const glm::mat4 espejo = glm::scale(glm::mat4(1.f), glm::vec3(-1.f, 1.f, 1.f));
    Rendering::cajaEnMundo(espejo, glm::vec3(0.f), glm::vec3(2.f), mn, mx);
    CHECK(cercaDe(mn, glm::vec3(-2.f, 0.f, 0.f)) && cercaDe(mx, glm::vec3(0.f, 2.f, 2.f)),
          "escala negativa: la caja sigue ordenada");
}

void testDistanciaYTamano() {
    ReglasDescarte reglas;
    reglas.distanciaMaxima = 30.f;
    const DescarteObjetos d(kVista, kProyeccion, 720, reglas);
    MotivoDescarte m;
    CHECK(!descarta(d, glm::vec3(-1.f, -1.f, -15.f), glm::vec3(1.f, 1.f, -13.f)),
          "a 23 de la camara se dibuja");
    CHECK(descarta(d, glm::vec3(-1.f, -1.f, -25.f), glm::vec3(1.f, 1.f, -21.f), &m) &&
              m == MotivoDescarte::Distancia,
          "a 31 de la camara se descarta por distancia");
    CHECK(!descarta(d, glm::vec3(-1.f, -1.f, -30.f), glm::vec3(1.f, 1.f, -19.f)),
          "una caja larga con la punta cerca se dibuja");
    ReglasDescarte sinLimite;
    sinLimite.distanciaMaxima = 0.f;
    const DescarteObjetos d2(kVista, kProyeccion, 720, sinLimite);
    CHECK(!descarta(d2, glm::vec3(-1.f, -1.f, -60.f), glm::vec3(1.f, 1.f, -58.f)),
          "sin distancia maxima no se descarta por distancia");

    ReglasDescarte tamano;
    tamano.distancia = false;
    tamano.tamanoMinimoPx = 4;
    const DescarteObjetos d3(kVista, kProyeccion, 720, tamano);
    // Caja de 0,02 a 80 de distancia: menos de 1 pixel con 720 de alto.
    CHECK(descarta(d3, glm::vec3(-0.01f, -0.01f, -70.01f), glm::vec3(0.01f, 0.01f, -69.99f), &m) &&
              m == MotivoDescarte::Tamano,
          "una caja de menos de 4 pixeles se descarta por tamano");
    CHECK(!descarta(d3, glm::vec3(-1.f, -1.f, -71.f), glm::vec3(1.f, 1.f, -69.f)),
          "una caja de 2 a 80 de distancia (unos 20 pixeles) se dibuja");
    const glm::mat4 orto = glm::ortho(-10.f, 10.f, -10.f, 10.f, 0.1f, 100.f);
    const DescarteObjetos d4(kVista, orto, 720, tamano);
    CHECK(!descarta(d4, glm::vec3(-0.01f, -0.01f, -0.01f), glm::vec3(0.01f, 0.01f, 0.01f)),
          "en ortografica no se descarta por tamano");
}

// Orden del cuadro: opacos por tramo de distancia, material y de adelante
// hacia atras; transparentes al final, de atras hacia adelante.
void testOrdenDeDibujo() {
    using Rendering::ClaveDibujo;
    int matA = 0, matB = 0;
    std::vector<ClaveDibujo> claves = {
        {true, 5.0f, &matA, 0},   // transparente cerca
        {false, 9.0f, &matA, 1},  // opaco lejos (tramo 8-16)
        {false, 3.0f, &matB, 2},  // opaco cerca (tramo 2-4)
        {true, 20.0f, &matA, 3},  // transparente lejos
        {false, 2.5f, &matA, 4},  // mismo tramo que el 2, otro material
        {false, 3.5f, &matA, 5},  // mismo tramo y material que el 4
    };
    Rendering::ordenarDibujos(claves);
    std::vector<std::size_t> orden;
    for (const ClaveDibujo& c : claves) orden.push_back(c.indice);

    CHECK(!claves[0].transparente && !claves[3].transparente && claves[4].transparente &&
              claves[5].transparente,
          "los opacos van antes que todos los transparentes");
    CHECK(orden[4] == 3 && orden[5] == 0,
          "los transparentes van de atras hacia adelante");
    CHECK(orden[3] == 1, "un opaco de un tramo mas lejano va despues");
    const bool aJuntos = (orden[0] == 4 && orden[1] == 5) || (orden[1] == 4 && orden[2] == 5);
    CHECK(aJuntos, "dentro del tramo, los del mismo material van juntos y de adelante hacia atras");

    std::vector<ClaveDibujo> iguales = {{false, 1.0f, &matA, 2}, {false, 1.0f, &matA, 0},
                                        {false, 1.0f, &matA, 1}};
    Rendering::ordenarDibujos(iguales);
    CHECK(iguales[0].indice == 0 && iguales[1].indice == 1 && iguales[2].indice == 2,
          "con todo igual se respeta el orden de la jerarquia");

    CHECK(std::fabs(Rendering::distanciaMasLejana(glm::vec3(0.f), glm::vec3(-1.f, 0.f, 0.f),
                                                  glm::vec3(3.f, 4.f, 0.f)) -
                    5.0f) < 1e-5f,
          "la esquina mas lejana de la caja");
}
