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
#include "ReflexionUniforms.h"

#include <algorithm>
#include <cctype>
#include <sstream>

namespace Rendering {

namespace {

using funshi::escena::ParametroEfecto;

const char* const kDelMotor[] = {"uEscena", "uResolucion", "uTiempo",
                                 "uTiempoEfecto", "uIntensidad", "uParametros"};

bool esIdentificador(const std::string& s) {
    if (s.empty() || !(std::isalpha(static_cast<unsigned char>(s[0])) || s[0] == '_'))
        return false;
    return std::all_of(s.begin(), s.end(), [](char c) {
        return std::isalnum(static_cast<unsigned char>(c)) || c == '_';
    });
}

}  // namespace

std::vector<UniformEfecto> reflejarUniforms(const std::string& fuente) {
    std::vector<UniformEfecto> salida;
    std::istringstream lineas(fuente);
    std::string linea;
    bool enComentario = false;
    while (std::getline(lineas, linea)) {
        // Comentarios de bloque: se ignora lo que esta adentro.
        if (enComentario) {
            const auto fin = linea.find("*/");
            if (fin == std::string::npos) continue;
            linea = linea.substr(fin + 2);
            enComentario = false;
        }
        const auto bloque = linea.find("/*");
        if (bloque != std::string::npos && linea.find("*/", bloque) == std::string::npos) {
            linea = linea.substr(0, bloque);
            enComentario = true;
        }
        std::string comentario;
        const auto barra = linea.find("//");
        if (barra != std::string::npos) {
            comentario = linea.substr(barra + 2);
            linea = linea.substr(0, barra);
        }
        std::istringstream palabras(linea);
        std::string uniform, tipo, nombre;
        if (!(palabras >> uniform) || uniform != "uniform") continue;
        if (!(palabras >> tipo)) continue;
        // Calificadores de precision (GLSL ES).
        if (tipo == "lowp" || tipo == "mediump" || tipo == "highp") {
            if (!(palabras >> tipo)) continue;
        }
        if (!(palabras >> nombre)) continue;
        const auto puntoYComa = nombre.find(';');
        if (puntoYComa != std::string::npos) nombre = nombre.substr(0, puntoYComa);
        // Arreglos (uniform float u[4]) y declaraciones con varios nombres
        // no se editan desde el panel.
        if (!esIdentificador(nombre) || linea.find(',') != std::string::npos) continue;
        if (std::find(std::begin(kDelMotor), std::end(kDelMotor), nombre) != std::end(kDelMotor))
            continue;

        UniformEfecto u;
        u.nombre = nombre;
        if (tipo == "float") u.tipo = ParametroEfecto::Flotante;
        else if (tipo == "vec2") u.tipo = ParametroEfecto::Vec2;
        else if (tipo == "vec3") u.tipo = ParametroEfecto::Vec3;
        else if (tipo == "vec4") {
            std::string c = comentario;
            std::transform(c.begin(), c.end(), c.begin(),
                           [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
            u.tipo = c.find("color") != std::string::npos ? ParametroEfecto::ColorRGBA
                                                          : ParametroEfecto::Vec4;
        } else if (tipo == "sampler2D") u.tipo = ParametroEfecto::Textura;
        else continue;
        const bool repetido = std::any_of(salida.begin(), salida.end(),
                                          [&](const UniformEfecto& x) { return x.nombre == nombre; });
        if (!repetido) salida.push_back(u);
    }
    return salida;
}

bool sincronizarParametros(const std::vector<UniformEfecto>& uniforms,
                           std::vector<ParametroEfecto>& parametros) {
    std::vector<ParametroEfecto> nuevos;
    nuevos.reserve(uniforms.size());
    for (const UniformEfecto& u : uniforms) {
        auto it = std::find_if(parametros.begin(), parametros.end(), [&](const ParametroEfecto& p) {
            return p.nombre == u.nombre && p.tipo == u.tipo;
        });
        if (it != parametros.end()) {
            nuevos.push_back(*it);
            continue;
        }
        ParametroEfecto p;
        p.nombre = u.nombre;
        p.tipo = u.tipo;
        if (u.tipo == ParametroEfecto::ColorRGBA)
            p.valor[0] = p.valor[1] = p.valor[2] = p.valor[3] = 1.0f;
        nuevos.push_back(p);
    }
    const bool igual =
        nuevos.size() == parametros.size() &&
        std::equal(nuevos.begin(), nuevos.end(), parametros.begin(),
                   [](const ParametroEfecto& a, const ParametroEfecto& b) {
                       return a.nombre == b.nombre && a.tipo == b.tipo && a.ruta == b.ruta &&
                              std::equal(a.valor, a.valor + 4, b.valor);
                   });
    if (igual) return false;
    parametros = std::move(nuevos);
    return true;
}

}  // namespace Rendering
