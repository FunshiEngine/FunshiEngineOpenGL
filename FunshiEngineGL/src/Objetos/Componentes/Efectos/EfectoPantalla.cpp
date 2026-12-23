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
#include "EfectoPantalla.h"

#include <iostream>
#include <variant>

#include "../../../Configuracion/EditorConfig.h"
#include "../../../Scenes/Serializacion/AdaptadorFlujo.h"

namespace {

using Datos = funshi::escena::EfectoPantalla;

void rutasParaGuardar(Datos& d) {
    d.shader = EditorConfig::relativizarRuta(d.shader);
    for (auto& p : d.parametros)
        if (p.tipo == funshi::escena::ParametroEfecto::Textura)
            p.ruta = EditorConfig::relativizarRuta(p.ruta);
}

void rutasAlCargar(Datos& d) {
    if (!d.shader.empty()) d.shader = EditorConfig::absolutizarRuta(d.shader);
    for (auto& p : d.parametros)
        if (p.tipo == funshi::escena::ParametroEfecto::Textura && !p.ruta.empty())
            p.ruta = EditorConfig::absolutizarRuta(p.ruta);
}

}  // namespace

void EfectoPantalla::serializeComponent(std::ofstream* file) {
    Datos copia = datos_;
    rutasParaGuardar(copia);
    funshi::escena::Escritor out;
    funshi::escena::escribirDatos(out, copia);
    AdaptadorFlujo::escribir(file, out);
}

void EfectoPantalla::deserializeComponent(std::ifstream* file) {
    if (!file || !file->is_open()) return;
    funshi::escena::DatosComponente datos = Datos{};
    if (!AdaptadorFlujo::leer(file, [&datos](funshi::escena::Lector& in) {
            funshi::escena::leerDatos(in, datos);
        })) {
        std::cerr << "[escena] EfectoPantalla ilegible; se usan los valores por "
                     "defecto\n";
        datos_ = Datos{};
        return;
    }
    datos_ = std::get<Datos>(datos);
    rutasAlCargar(datos_);
    peso = 0.0f;
    pesoIniciado = false;
    tiempoVisible = 0.0f;
}
