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
// Proyectos en git (ControlVersiones/GitProyecto): parseo de la salida de
// git, URLs aceptadas y, si hay git en la maquina, un recorrido real contra
// un remoto local (sin red ni GitHub).

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

#include "TempPruebas.h"
#include "../FunshiEngineGL/src/ControlVersiones/GitProyecto.h"

namespace fs = std::filesystem;
using namespace ControlVersiones;

static int total = 0;
static int fallos = 0;
#define CHECK(cond, msg)                                                       \
    do {                                                                       \
        ++total;                                                               \
        if (!(cond)) {                                                         \
            ++fallos;                                                          \
            std::cout << "FALLO: " << (msg) << std::endl;                      \
        }                                                                      \
    } while (0)

static void escribir(const fs::path& ruta, const std::string& texto) {
    fs::create_directories(ruta.parent_path());
    std::ofstream(ruta, std::ios::binary) << texto;
}

static void parseo() {
    EstadoGit limpio = parsearEstado("## main...origin/main\n");
    CHECK(limpio.esRepositorio && limpio.rama == "main" && limpio.ramaRemota == "origin/main" &&
              limpio.cambios() == 0 && limpio.adelante == 0,
          "estado limpio con rama remota");

    EstadoGit cambios = parsearEstado(
        "## main...origin/main [ahead 2, behind 1]\n M srcJuego/Scripts/A.cpp\n?? nuevo.txt\n"
        "R  viejo.png -> nuevo.png\r\nwarning: algo que git dijo\n D borrado.json\n");
    CHECK(cambios.adelante == 2 && cambios.atras == 1, "adelante y atras del remoto");
    CHECK(cambios.cambios() == 4 && cambios.archivos[2] == "nuevo.png",
          "cuatro cambios (el renombrado cuenta con su nombre nuevo) y se ignora el aviso");

    EstadoGit nuevo = parsearEstado("## No commits yet on main\n?? a.txt\n");
    CHECK(nuevo.sinCommits && nuevo.rama == "main" && nuevo.cambios() == 1, "repo sin commits");
    CHECK(!parsearEstado("fatal: not a git repository\n").esRepositorio, "sin repo");
    CHECK(parsearEstado("## main [gone]\n").ramaRemota.empty(), "rama sin remoto");

    const auto h = parsearHistorial("abc1234\x1f" "Ana\x1f" "2026-12-24T10:00:00-03:00\x1f" "Primer guardado\n"
                                    "roto\n");
    CHECK(h.size() == 1 && h[0].hash == "abc1234" && h[0].autor == "Ana" &&
              h[0].mensaje == "Primer guardado",
          "historial: una entrada valida y se ignora la linea rota");
}

static void urls() {
    CHECK(clasificarUrl("https://github.com/usuario/juego.git") == TipoUrl::Https, "https");
    CHECK(clasificarUrl("git@github.com:usuario/juego.git") == TipoUrl::Ssh, "ssh corta");
    CHECK(clasificarUrl("ssh://git@github.com/usuario/juego.git") == TipoUrl::Ssh, "ssh larga");
    CHECK(clasificarUrl("https://usuario:token@github.com/usuario/juego.git") ==
              TipoUrl::ConCredenciales,
          "con credenciales se rechaza");
    CHECK(clasificarUrl("https://github.com") == TipoUrl::Invalida, "sin repo");
    CHECK(clasificarUrl("cualquier cosa") == TipoUrl::Invalida, "texto suelto");
    CHECK(clasificarUrl("") == TipoUrl::Invalida, "vacia");
    CHECK(std::string(contenidoGitignore()).find("Memory/Diagnosticos/") != std::string::npos &&
              std::string(contenidoGitattributes()).find("*.db binary") != std::string::npos,
          "gitignore y gitattributes por defecto");
}

static void recorridoReal() {
    TempPruebas::CarpetaPrueba carpeta("git-proyecto");
    const fs::path base = carpeta.ruta();
    const fs::path proyecto = base / "Mi Juego";
    const fs::path remoto = base / "remoto.git";
    fs::create_directories(proyecto);
    GitProyecto git(proyecto.string());
    if (!git.gitDisponible()) {
        std::cout << "git no esta instalado: se saltea el recorrido real" << std::endl;
        return;
    }
    escribir(proyecto / "MiJuego.fnep", "{}\n");
    escribir(proyecto / "srcMi Juego" / "Scripts" / "Jugador.cpp", "// jugador\n");
    escribir(proyecto / "Memory" / "Binarios" / "Scene" / "ObjectN0.db", std::string("\0\1\2", 3));
    escribir(proyecto / "Memory" / "Diagnosticos" / "diagnosticos.jsonl", "{}\n");
    escribir(proyecto / "Memory" / "imgui.ini", "[ventana]\n");

    CHECK(git.raizRepositorio().empty(), "antes de iniciar no hay repo");
    // El autor va en el repo para no depender de la configuracion de la maquina.
    GitProyecto(proyecto.string()).git({"init", "-q"});
    CHECK(git.fijarAutor("Prueba", "prueba@ejemplo.invalid").ok(), "fijar autor");
    const ResultadoGit inicio = git.iniciar("Primer guardado");
    CHECK(inicio.ok(), "iniciar: " + inicio.salida);
    const EstadoGit e = git.estado();
    CHECK(e.esRepositorio && e.rama == "main" && !e.sinCommits && e.cambios() == 0,
          "despues de iniciar queda limpio en main");
    CHECK(fs::exists(proyecto / ".gitignore") && fs::exists(proyecto / ".gitattributes"),
          "se escriben .gitignore y .gitattributes");
    const ResultadoGit ignorados =
        git.git({"ls-files", "Memory/Diagnosticos", "Memory/imgui.ini"});
    CHECK(ignorados.ok() && ignorados.salida.empty(), "lo de la sesion no entra al repo");
    const ResultadoGit escena = git.git({"ls-files", "Memory/Binarios/Scene/ObjectN0.db"});
    CHECK(escena.ok() && !escena.salida.empty(), "la escena si entra al repo");

    CHECK(git.guardarVersion("nada").ok() && git.historial(10).size() == 1,
          "guardar sin cambios no crea un commit");
    escribir(proyecto / "srcMi Juego" / "Scripts" / "Enemigo.cpp", "// enemigo\n");
    CHECK(git.estado().cambios() == 1, "un archivo nuevo es un cambio");
    CHECK(git.guardarVersion("Enemigo").ok(), "guardar version");
    const auto h = git.historial(10);
    CHECK(h.size() == 2 && h[0].mensaje == "Enemigo" && h[1].mensaje == "Primer guardado",
          "historial con los dos guardados, el ultimo primero");

    // Remoto local: conectar, subir y traer.
    GitProyecto(base.string()).git({"init", "-q", "--bare", remoto.string()});
    CHECK(!git.conectarRemoto("https://u:clave@github.com/u/r.git").ok(),
          "no conecta una URL con clave");
    CHECK(git.git({"remote", "add", "origin", remoto.string()}).ok(), "remoto local");
    const ResultadoGit subida = git.subir();
    CHECK(subida.ok(), "subir: " + subida.salida);
    const EstadoGit trasSubir = git.estado();
    CHECK(trasSubir.ramaRemota == "origin/main" && trasSubir.adelante == 0,
          "despues de subir sigue a origin/main sin nada adelante");
    CHECK(git.traer().ok(), "traer sin cambios remotos");

    // Un proyecto dentro de otro repo no crea uno anidado.
    fs::create_directories(proyecto / "Sub");
    GitProyecto anidado((proyecto / "Sub").string());
    CHECK(anidado.iniciar("x").codigo == 2, "no crea un repo dentro de otro");
}

int main() {
    parseo();
    urls();
    recorridoReal();
    std::cout << (fallos == 0 ? "OK" : "FALLOS") << ": " << total << " comprobaciones" << std::endl;
    return fallos == 0 ? 0 : 1;
}
