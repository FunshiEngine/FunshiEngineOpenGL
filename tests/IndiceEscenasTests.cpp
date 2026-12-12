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
// Pruebas headless del indice de escenas (varias escenas por proyecto).

#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <string>

#include "TempPruebas.h"
#include "../FunshiEngineGL/src/Configuracion/ProjectPaths.h"
#include "../FunshiEngineGL/src/Scenes/Indice/IndiceEscenas.h"

namespace fs = std::filesystem;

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

void escribirTexto(const fs::path& ruta, const std::string& texto) {
    std::ofstream f(ruta, std::ios::trunc);
    f << texto;
}
} // namespace

int main() {
    using namespace IndiceEscenas;
    std::string error;

    // Indice por defecto: la escena de siempre, sin mover archivos.
    {
        const Indice i = porDefecto();
        CHECK(i.escenas.size() == 1 && i.escenas[0].prefijo == "Binarios/Scene" &&
                  i.inicial == i.escenas[0].id,
              "el indice por defecto apunta a la escena de siempre");
        CHECK(ProjectPaths::rutaEscena("P", i.escenas[0].prefijo) ==
                  ProjectPaths::rutaScenePrefijo("P"),
              "la escena principal usa la misma ruta que hoy");
        CHECK(ProjectPaths::rutaIndiceEscenas("P") ==
                  ProjectPaths::directorioMemory("P") + "/Escenas.json",
              "el indice vive en Memory");
    }

    // Crear, renombrar, marcar inicial, borrar.
    {
        Indice i = porDefecto();
        Entrada nivel;
        CHECK(crear(i, "  Nivel 2 ", nivel, error) && nivel.nombre == "Nivel 2" &&
                  nivel.prefijo == "Binarios/Escenas/" + nivel.id + "/Scene",
              "una escena nueva va a su carpeta por id");
        CHECK(ProjectPaths::rutaEscena("P", nivel.prefijo) !=
                  ProjectPaths::rutaScenePrefijo("P"),
              "la escena nueva no comparte archivos con la principal");
        Entrada repetida;
        CHECK(!crear(i, "nivel 2", repetida, error) && !error.empty(),
              "un nombre repetido (sin distinguir mayusculas) se rechaza");
        CHECK(!crear(i, "a/b", repetida, error), "un nombre con barras se rechaza");
        CHECK(!crear(i, "   ", repetida, error), "un nombre vacio se rechaza");
        CHECK(buscarPorNombre(i, "NIVEL 2") && buscarPorNombre(i, "NIVEL 2")->id == nivel.id,
              "se busca por nombre sin distinguir mayusculas");
        CHECK(renombrar(i, nivel.id, "Nivel 2", error), "renombrar a su propio nombre vale");
        CHECK(!renombrar(i, nivel.id, "Principal", error), "renombrar a un nombre ajeno no vale");
        CHECK(renombrar(i, nivel.id, "Cueva", error) && buscarPorId(i, nivel.id)->nombre == "Cueva" &&
                  buscarPorId(i, nivel.id)->prefijo == nivel.prefijo,
              "renombrar no cambia la carpeta");
        CHECK(marcarInicial(i, nivel.id, error) && inicial(i).id == nivel.id,
              "se marca la escena inicial");
        CHECK(borrar(i, nivel.id, error) && i.inicial == kIdPrincipal,
              "borrar la inicial pasa la inicial a la primera");
        CHECK(!borrar(i, kIdPrincipal, error) && !error.empty(),
              "no se puede borrar la ultima escena");
        CHECK(!borrar(i, "noexiste", error), "borrar una escena que no existe falla");

        std::set<std::string> ids;
        for (int n = 0; n < 200; ++n) ids.insert(generarId(i));
        CHECK(ids.size() > 190 && !ids.count(kIdPrincipal), "los ids nuevos no se repiten");
    }

    // Ida y vuelta por disco, archivo ausente, roto e invalido.
    {
        const fs::path base = TempPruebas::rutaUnica("indice-escenas");
        fs::create_directories(base);
        const std::string ruta = (base / "Memory" / "Escenas.json").string();

        Indice leido;
        CHECK(leer(ruta, leido, error) && leido.escenas.size() == 1 &&
                  leido.escenas[0].prefijo == kPrefijoPrincipal,
              "sin archivo se usa el indice por defecto");

        Indice i = porDefecto();
        Entrada nueva;
        crear(i, "Menu", nueva, error);
        marcarInicial(i, nueva.id, error);
        CHECK(escribir(ruta, i, error), "escribe el indice y crea la carpeta");
        CHECK(!fs::exists(ruta + ".tmp"), "no deja el temporal");
        CHECK(leer(ruta, leido, error) && leido.escenas.size() == 2 &&
                  leido.inicial == nueva.id && leido.escenas[1].nombre == "Menu" &&
                  leido.escenas[1].prefijo == nueva.prefijo,
              "ida y vuelta del indice");

        escribirTexto(ruta, "{ roto");
        CHECK(!leer(ruta, leido, error) && !error.empty(), "un archivo roto se rechaza");
        escribirTexto(ruta, R"({"version": 9, "escenas": [{"id":"a","nombre":"A","prefijo":"Binarios/Scene"}]})");
        CHECK(!leer(ruta, leido, error), "una version mas nueva se rechaza");
        escribirTexto(ruta, R"({"version": 1, "escenas": []})");
        CHECK(!leer(ruta, leido, error), "un indice sin escenas se rechaza");
        escribirTexto(ruta, R"({"version": 1, "escenas": [
            {"id":"a","nombre":"A","prefijo":"Binarios/Scene"},
            {"id":"a","nombre":"B","prefijo":"Binarios/Escenas/a/Scene"}]})");
        CHECK(!leer(ruta, leido, error), "ids repetidos se rechazan");
        escribirTexto(ruta, R"({"version": 1, "escenas": [
            {"id":"a","nombre":"A","prefijo":"../../fuera/Scene"}]})");
        CHECK(!leer(ruta, leido, error), "un prefijo que sale de Memory se rechaza");
        escribirTexto(ruta, R"({"version": 1, "escenas": [
            {"id":"a","nombre":"A","prefijo":"/etc/Scene"}]})");
        CHECK(!leer(ruta, leido, error), "un prefijo absoluto se rechaza");
        escribirTexto(ruta, R"({"version": 1, "inicial": "zzz", "escenas": [
            {"id":"a","nombre":"A","prefijo":"Binarios/Scene"}]})");
        CHECK(leer(ruta, leido, error) && leido.inicial == "a",
              "una inicial que no existe pasa a la primera escena");
        fs::remove_all(base);
    }

    std::cout << (fallos == 0 ? "OK: " : "FALLOS: ") << (total - fallos) << "/" << total
              << " comprobaciones" << std::endl;
    return fallos == 0 ? 0 : 1;
}
