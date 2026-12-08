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
#ifndef ADAPTADOR_GLSL_ES3_H
#define ADAPTADOR_GLSL_ES3_H

#include <sstream>
#include <string>

namespace Rendering {

// Adapta fuentes GLSL 330 core del motor al perfil OpenGL ES 3.00 es usado
// en Android (y cualquier build con FUNSHI_GLES3).
//
// Transformaciones:
//  - Reemplaza `#version 330 core` (o `#version 330`) por `#version 300 es`.
//  - Inyecta calificadores `precision highp` obligatorios en GLSL ES 3.00
//    (float, int, sampler2D, sampler2DArray, sampler2DShadow, samplerCube).
//  - Preserva directivas `#line` y codigo del shader intactos.
class AdaptadorGlslEs3 {
public:
    static std::string adaptar(const std::string& glsl330) {
        static constexpr const char* kPrecisiones =
            "precision highp float;\n"
            "precision highp int;\n"
            "precision highp sampler2D;\n"
            "precision highp sampler2DArray;\n"
            "precision highp sampler2DShadow;\n"
            "precision highp samplerCube;\n";

        std::istringstream entrada(glsl330);
        std::ostringstream salida;
        std::string linea;
        bool versionReemplazada = false;

        while (std::getline(entrada, linea)) {
            if (!linea.empty() && linea.back() == '\r') linea.pop_back();
            if (!versionReemplazada) {
                const std::size_t pos = linea.find_first_not_of(" \t");
                if (pos != std::string::npos &&
                    linea.compare(pos, 8, "#version") == 0) {
                    salida << "#version 300 es\n";
                    salida << kPrecisiones;
                    versionReemplazada = true;
                    continue;
                }
            }
            salida << linea << '\n';
        }

        if (!versionReemplazada) {
            return std::string("#version 300 es\n") + kPrecisiones + glsl330;
        }
        return salida.str();
    }

    static bool esValidoEs3(const std::string& fuente) {
        if (fuente.find("#version 300 es") == std::string::npos) return false;
        if (fuente.find("#version 330") != std::string::npos) return false;
        if (fuente.find("precision highp float;") == std::string::npos)
            return false;
        return true;
    }
};

}  // namespace Rendering

#endif  // ADAPTADOR_GLSL_ES3_H
