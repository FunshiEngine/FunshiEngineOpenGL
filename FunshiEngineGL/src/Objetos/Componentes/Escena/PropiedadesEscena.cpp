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
#include "PropiedadesEscena.h"

#include "../Render/Skybox.h"
#include "../../../Scenes/Serializacion/AdaptadorFlujo.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <variant>

namespace {

float finito(float v, float porDefecto) { return std::isfinite(v) ? v : porDefecto; }

float color01(float v) { return std::clamp(finito(v, 0.0f), 0.0f, 1.0f); }

} // namespace

void PropiedadesEscena::serializeComponent(std::ofstream* file) {
    funshi::escena::Escritor out;
    funshi::escena::escribirDatos(out, datos_);
    AdaptadorFlujo::escribir(file, out);
}

void PropiedadesEscena::deserializeComponent(std::ifstream* file) {
    if (!file || !file->is_open()) return;
    funshi::escena::DatosComponente datos = funshi::escena::PropiedadesEscena{};
    if (!AdaptadorFlujo::leer(file, [&datos](funshi::escena::Lector& in) {
            funshi::escena::leerDatos(in, datos);
        })) {
        std::cerr << "[escena] PropiedadesEscena ilegible; se usan los valores "
                     "por defecto\n";
        datos_ = funshi::escena::PropiedadesEscena{};
        return;
    }
    datos_ = std::get<funshi::escena::PropiedadesEscena>(datos);
}

void PropiedadesEscena::fijarLuzAmbiente(float r, float g, float b) {
    datos_.luzAmbiente[0] = color01(r);
    datos_.luzAmbiente[1] = color01(g);
    datos_.luzAmbiente[2] = color01(b);
}

void PropiedadesEscena::fijarNieblaColor(float r, float g, float b) {
    datos_.nieblaColor[0] = color01(r);
    datos_.nieblaColor[1] = color01(g);
    datos_.nieblaColor[2] = color01(b);
}

void PropiedadesEscena::fijarNieblaDistancias(float inicio, float fin) {
    inicio = std::max(0.0f, finito(inicio, datos_.nieblaInicio));
    fin = finito(fin, datos_.nieblaFin);
    // El fin queda siempre detras del inicio: con el mismo valor la niebla
    // dividiria por cero en el shader.
    if (fin < inicio + 0.01f) fin = inicio + 0.01f;
    datos_.nieblaInicio = inicio;
    datos_.nieblaFin = fin;
}

void PropiedadesEscena::fijarGravedad(float x, float y, float z) {
    datos_.gravedad[0] = finito(x, 0.0f);
    datos_.gravedad[1] = finito(y, 0.0f);
    datos_.gravedad[2] = finito(z, 0.0f);
}

void PropiedadesEscena::fijarFondo2D(float r, float g, float b) {
    datos_.fondo2D[0] = color01(r);
    datos_.fondo2D[1] = color01(g);
    datos_.fondo2D[2] = color01(b);
}

void PropiedadesEscena::tomarNieblaDe(const Skybox& skybox) {
    datos_.nieblaActiva = skybox.getFogEnabled();
    const float* c = skybox.getFogColor();
    fijarNieblaColor(c[0], c[1], c[2]);
    fijarNieblaDistancias(skybox.getFogStart(), skybox.getFogEnd());
}
