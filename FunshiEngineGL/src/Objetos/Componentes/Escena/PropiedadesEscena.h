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
#ifndef PROPIEDADES_ESCENA_H
#define PROPIEDADES_ESCENA_H

#include "../Nucleo/Component.h"
#include "funshi/escena/Componentes.h"

class Skybox;

// Propiedades de la escena: luz ambiente, niebla, gravedad y fondo 2D. Vive
// solo en la raiz ("Scene") y no se agrega desde el menu. El formato lo
// define FunshiEngineSceneSerialization y se guarda como el ultimo
// componente de la raiz, asi un motor que no lo conoce lee todo lo anterior.
class PropiedadesEscena : public Component {
private:
    funshi::escena::PropiedadesEscena datos_;

protected:
    void serializeComponent(std::ofstream* file) override;
    void deserializeComponent(std::ifstream* file) override;

public:
    PropiedadesEscena() = default;

    const funshi::escena::PropiedadesEscena& datos() const { return datos_; }
    void fijarDatos(const funshi::escena::PropiedadesEscena& datos) { datos_ = datos; }

    const float* luzAmbiente() const { return datos_.luzAmbiente; }
    void fijarLuzAmbiente(float r, float g, float b);

    bool nieblaActiva() const { return datos_.nieblaActiva; }
    void fijarNieblaActiva(bool activa) { datos_.nieblaActiva = activa; }
    const float* nieblaColor() const { return datos_.nieblaColor; }
    void fijarNieblaColor(float r, float g, float b);
    float nieblaInicio() const { return datos_.nieblaInicio; }
    float nieblaFin() const { return datos_.nieblaFin; }
    void fijarNieblaDistancias(float inicio, float fin);

    const float* gravedad() const { return datos_.gravedad; }
    void fijarGravedad(float x, float y, float z);

    bool fondo2DPropio() const { return datos_.fondo2DPropio; }
    void fijarFondo2DPropio(bool propio) { datos_.fondo2DPropio = propio; }
    const float* fondo2D() const { return datos_.fondo2D; }
    void fijarFondo2D(float r, float g, float b);

    // Escenas guardadas antes de este componente: la niebla salia del primer
    // Skybox visible. Se copia de ahi para que la escena se vea igual.
    void tomarNieblaDe(const Skybox& skybox);
};

#endif
