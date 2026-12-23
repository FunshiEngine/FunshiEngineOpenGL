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
#ifndef EFECTO_PANTALLA_H
#define EFECTO_PANTALLA_H

#include "../Nucleo/Component.h"
#include "funshi/escena/Componentes.h"

// Efecto de pantalla (postproceso) con un shader del proyecto. Puede ir fijo
// en una camara (modo Camara) o en una zona del mundo (modo Zona: caja o
// esfera con el Transform del objeto, que se mezcla al acercarse). Un objeto
// puede tener varios.
//
// Los datos y el formato los define FunshiEngineSceneSerialization. En la
// escena las rutas (shader y texturas) van relativas a la raiz de assets y en
// memoria absolutas.
class EfectoPantalla : public Component {
public:
    const funshi::escena::EfectoPantalla& datos() const { return datos_; }
    funshi::escena::EfectoPantalla& datos() { return datos_; }
    void fijarDatos(const funshi::escena::EfectoPantalla& datos) { datos_ = datos; }

    // Estado del juego (no se guarda): peso actual del efecto (0 a 1, con los
    // fundidos ya aplicados), si ya se calculo alguna vez y segundos desde que
    // se empezo a ver.
    float peso = 0.0f;
    bool pesoIniciado = false;
    float tiempoVisible = 0.0f;

protected:
    void serializeComponent(std::ofstream* file) override;
    void deserializeComponent(std::ifstream* file) override;

private:
    funshi::escena::EfectoPantalla datos_;
};

#endif  // EFECTO_PANTALLA_H
