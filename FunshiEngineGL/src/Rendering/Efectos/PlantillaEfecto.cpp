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
#include "PlantillaEfecto.h"

#include <algorithm>
#include <cctype>

namespace Rendering {

std::string plantillaEfecto() {
    return "#version 330 core\n"
           "#include \"efecto_comun\"\n"
           "\n"
           "// Efecto de pantalla. El motor pasa uEscena (la imagen), uResolucion,\n"
           "// uTiempo, uTiempoEfecto, uIntensidad y uParametros (ver efecto_comun).\n"
           "// Los uniforms que declares aca aparecen en el Inspector del componente\n"
           "// EfectoPantalla; un vec4 con \"color\" en el comentario se edita como color.\n"
           "uniform vec4 uTinte;  // color del tinte\n"
           "uniform float uVineta;\n"
           "\n"
           "void main() {\n"
           "    vec3 original = muestra(vUv);\n"
           "    vec3 conEfecto = original * uTinte.rgb;\n"
           "    conEfecto *= vineta(vUv, uVineta);\n"
           "    // uIntensidad: 0 deja la imagen igual, 1 el efecto completo.\n"
           "    FragColor = vec4(mix(original, conEfecto, uIntensidad * uTinte.a), 1.0);\n"
           "}\n";
}

std::string nombreArchivoEfecto(const std::string& nombre) {
    // Sin espacios en los bordes y sin la extension, si la escribieron.
    std::size_t inicio = nombre.find_first_not_of(" \t");
    std::size_t fin = nombre.find_last_not_of(" \t");
    if (inicio == std::string::npos) return std::string();
    std::string base = nombre.substr(inicio, fin - inicio + 1);
    if (base.size() > 5) {
        std::string ext = base.substr(base.size() - 5);
        std::transform(ext.begin(), ext.end(), ext.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        if (ext == ".frag" || ext == ".glsl") base.resize(base.size() - 5);
    }
    // Solo letras, numeros, '_' y '-': no se puede salir de la carpeta.
    std::string limpio;
    for (unsigned char c : base) {
        if (std::isalnum(c) || c == '_' || c == '-') limpio += static_cast<char>(c);
        else if (c == ' ') limpio += '_';
    }
    if (limpio.find_first_not_of("_-") == std::string::npos) return std::string();
    return limpio + ".frag";
}

std::vector<std::uint8_t> patronPruebaEfecto(int ancho, int alto) {
    std::vector<std::uint8_t> px(static_cast<std::size_t>(std::max(0, ancho)) *
                                 static_cast<std::size_t>(std::max(0, alto)) * 4u);
    struct Circulo {
        float x, y, r;
        std::uint8_t c[3];
    };
    const Circulo circulos[] = {{0.28f, 0.62f, 0.14f, {220, 60, 50}},
                                {0.50f, 0.38f, 0.14f, {60, 190, 80}},
                                {0.72f, 0.62f, 0.14f, {60, 110, 230}}};
    for (int y = 0; y < alto; ++y) {
        for (int x = 0; x < ancho; ++x) {
            const float u = (static_cast<float>(x) + 0.5f) / static_cast<float>(ancho);
            const float v = (static_cast<float>(y) + 0.5f) / static_cast<float>(alto);
            // Fondo: degrade de oscuro a claro con un damero suave encima.
            const bool damero = ((x / 32) + (y / 32)) % 2 == 0;
            float base = 30.0f + 180.0f * u;
            if (damero) base *= 0.82f;
            std::uint8_t r = static_cast<std::uint8_t>(base);
            std::uint8_t g = static_cast<std::uint8_t>(base * 0.95f);
            std::uint8_t b = static_cast<std::uint8_t>(std::min(255.0f, base * 1.05f));
            for (const Circulo& c : circulos) {
                const float dx = u - c.x, dy = v - c.y;
                if (dx * dx + dy * dy <= c.r * c.r) {
                    r = c.c[0];
                    g = c.c[1];
                    b = c.c[2];
                }
            }
            std::uint8_t* p = &px[(static_cast<std::size_t>(y) * ancho + x) * 4u];
            p[0] = r;
            p[1] = g;
            p[2] = b;
            p[3] = 255;
        }
    }
    return px;
}

}  // namespace Rendering
