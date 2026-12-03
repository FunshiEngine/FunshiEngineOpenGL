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
// Pruebas de los idiomas del editor (Textos.inc): que cada idioma tenga todos
// sus textos traducidos, que los especificadores printf de cada traduccion
// sean los mismos que los del idioma 0 (un %s de mas o de menos rompe
// Localizacion::formato), y que las fuentes de Fuentes/ tengan un glifo para
// cada caracter de cada texto (si no, ImGui dibuja cajas vacias).

#include <imgui.h>
#include <imgui_internal.h>  // ImTextCharFromUtf8

#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include "../FunshiEngineGL/src/Localizacion/Localizacion.h"

using Localizacion::Texto;

namespace {
int total = 0;
int fallos = 0;

#define CHECK(cond, msg)                                                      \
    do {                                                                      \
        ++total;                                                              \
        if (!(cond)) {                                                        \
            ++fallos;                                                         \
            std::cout << "FALLO: " << msg << " (linea " << __LINE__ << ")"    \
                      << std::endl;                                           \
        }                                                                     \
    } while (0)

// Especificadores printf en orden ("%s", "%d", "%.1f", "%zu"...); "%%" no cuenta.
std::vector<std::string> especificadores(const std::string& s) {
    std::vector<std::string> out;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] != '%') continue;
        if (i + 1 < s.size() && s[i + 1] == '%') {
            ++i;
            continue;
        }
        std::size_t j = i + 1;
        while (j < s.size() && std::string("-+ #0123456789.").find(s[j]) != std::string::npos) ++j;
        while (j < s.size() && std::string("hlzjt").find(s[j]) != std::string::npos) ++j;
        if (j < s.size()) out.push_back(s.substr(i, j - i + 1));
        i = j;
    }
    return out;
}

// Puntos de codigo de un texto UTF-8.
std::vector<unsigned int> codigos(const char* s) {
    std::vector<unsigned int> out;
    while (*s) {
        unsigned int c = 0;
        const int n = ImTextCharFromUtf8(&c, s, nullptr);
        if (n <= 0) break;
        out.push_back(c);
        s += n;
    }
    return out;
}

const char* codigoIdioma(std::size_t n) { return Localizacion::idioma(n).codigo; }
}  // namespace

int main() {
    const std::size_t idiomas = Localizacion::cantidadIdiomas();
    const std::size_t textos = Localizacion::kCantidadTextos;

    // 1. Idiomas del editor, en orden, con el nombre en su propio idioma.
    {
        const char* esperados[] = {"es", "en", "pt", "ru", "de", "ja"};
        CHECK(idiomas == 6, "seis bloques de idioma");
        for (std::size_t n = 0; n < idiomas && n < 6; ++n)
            CHECK(std::string(codigoIdioma(n)) == esperados[n], "idioma " << n << " es " << esperados[n]);
        CHECK(Localizacion::nombreIdioma("es") == "Espa\xc3\xb1ol", "espanol con enie en el combo");
        CHECK(Localizacion::nombreIdioma("ja") == "\xe6\x97\xa5\xe6\x9c\xac\xe8\xaa\x9e", "japones en kanji");
        CHECK(Localizacion::normalizarIdioma("Deutsch") == "de", "el nombre del aleman se normaliza");
        CHECK(Localizacion::normalizarIdioma("Espa\xc3\xb1ol") == "es", "Espanol con enie se normaliza");
        CHECK(Localizacion::normalizarIdioma("Espanol") == "es", "Espanol sin enie (configuraciones viejas)");
    }

    // 2. Ningun idioma deja textos sin traducir.
    for (std::size_t n = 1; n < idiomas; ++n)
        CHECK(Localizacion::textosSinTraducir(n) == 0,
              "el idioma " << codigoIdioma(n) << " tiene " << Localizacion::textosSinTraducir(n)
                           << " textos sin traducir");

    // 3. Mismos especificadores printf que el idioma 0, en el mismo orden.
    for (std::size_t n = 1; n < idiomas; ++n) {
        for (std::size_t i = 0; i < textos; ++i) {
            const Texto t = static_cast<Texto>(i);
            if (especificadores(Localizacion::texto(n, t)) != especificadores(Localizacion::texto(0, t))) {
                CHECK(false, "los % de " << Localizacion::nombre(t) << " en " << codigoIdioma(n)
                                         << " no coinciden con el idioma 0");
            }
        }
    }

    // 4. Las fuentes del editor tienen un glifo para cada caracter de cada
    //    texto (las mismas que carga FuentesEditor, con el japones fusionado).
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    const std::string dir = FUNSHI_FUENTES_DIR;
    ImFont* fuente = io.Fonts->AddFontFromFileTTF((dir + "/NotoSans-Regular.ttf").c_str(), 15.0f);
    ImFontConfig fusion;
    fusion.MergeMode = true;
    io.Fonts->AddFontFromFileTTF((dir + "/NotoSansJP-Regular.otf").c_str(), 15.0f, &fusion);
    CHECK(fuente != nullptr, "se cargan las fuentes de " << dir);
    if (fuente) {
        // Control: un caracter tailandes no esta en Noto Sans ni en Noto Sans
        // JP; si diera true, la comprobacion de abajo no probaria nada.
        CHECK(!fuente->IsGlyphInFont(static_cast<ImWchar>(0x0E01)), "la consulta de glifos detecta faltantes");
        for (std::size_t n = 0; n < idiomas; ++n) {
            std::size_t sinGlifo = 0;
            unsigned int ejemplo = 0;
            for (std::size_t i = 0; i < textos; ++i) {
                for (unsigned int c : codigos(Localizacion::texto(n, static_cast<Texto>(i)))) {
                    if (c == '\n' || fuente->IsGlyphInFont(static_cast<ImWchar>(c))) continue;
                    ++sinGlifo;
                    ejemplo = c;
                }
            }
            CHECK(sinGlifo == 0, "el idioma " << codigoIdioma(n) << " tiene " << sinGlifo
                                              << " caracteres sin glifo (p. ej. U+" << std::hex << ejemplo
                                              << std::dec << ")");
        }
    }
    ImGui::DestroyContext();

    std::cout << (fallos == 0 ? "OK: " : "FALLOS: ") << (total - fallos) << "/" << total << " comprobaciones"
              << std::endl;
    return fallos == 0 ? 0 : 1;
}
