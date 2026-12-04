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
#ifndef SOMBRAS_H
#define SOMBRAS_H
#include "../Nucleo/Component.h"

// Ajustes de la sombra que proyecta una luz.
//
// Es un componente aparte y no una propiedad de Light a proposito: el formato
// binario de los componentes no tiene versionado general, asi que anadir
// campos a Light invalidaria las escenas guardadas. Sombras lleva su propia
// marca de version (ver serializeComponent).
//
// Se adjunta al mismo objeto que la luz: el motor busca el componente
// Sombras del dueno de cada luz para leer sus ajustes.
class Sombras : public Component {
private:
    // Si esta apagado, la luz no proyecta sombra (pero el resto de sus
    // ajustes se conservan).
    bool activado = true;
    // Lado del mapa de sombras en pixeles (potencia de dos). Un mapa mas
    // grande da bordes mas nitidos a cambio de mas memoria y mas tiempo de
    // dibujado en la pasada de sombras.
    int resolucion = 1024;
    // Cuanto se acerca a la luz el punto que se consulta, en unidades del
    // mundo: sin el, la propia superficie se auto-sombrea (acne); demasiado
    // despega la sombra del objeto. Es el mismo para los tres tipos de luz.
    float sesgo = kSesgoPorDefecto;
    // Cuanto se oscurece la zona en sombra: 0 deja la sombra sin efecto y 1
    // la deja completa.
    float fuerza = 1.f;
    // Semi-lado del frustum ortografico de la luz (la sombra abarca una caja
    // de lado 2*radio alrededor del foco).
    float radio = 20.f;
    // Alcance de la sombra: hasta que distancia desde la luz se dibujan los
    // proyectores.
    float distancia = 60.f;

protected:
    void serializeComponent(std::ofstream* file) override;
    void deserializeComponent(std::ifstream* file) override;

public:
    // Sesgo por defecto en unidades del mundo. Tambien es el que reciben las
    // escenas guardadas antes de que el sesgo se midiera en el mundo (su
    // valor viejo no tiene un equivalente unico).
    static constexpr float kSesgoPorDefecto = 0.03f;
    static constexpr float kSesgoMaximo = 2.0f;

    Sombras();

    bool estaActivado() const { return activado; }
    void setActivado(bool valor) { activado = valor; }

    int getResolucion() const { return resolucion; }
    // La resolucion se acota al rango util y se ajusta a una potencia de dos
    // (las texturas de profundidad lo son mucho mejor asi).
    void setResolucion(int valor);

    float getSesgo() const { return sesgo; }
    void setSesgo(float valor);

    float getFuerza() const { return fuerza; }
    void setFuerza(float valor);

    float getRadio() const { return radio; }
    void setRadio(float valor);

    float getDistancia() const { return distancia; }
    void setDistancia(float valor);
};
#endif
