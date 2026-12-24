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
#ifndef CONTROLVERSIONES_GITPROYECTO_H
#define CONTROLVERSIONES_GITPROYECTO_H

// Guardar un proyecto en git y subirlo a GitHub con el git del sistema (y
// el `gh` del usuario si esta). El motor no guarda credenciales: el push usa
// el ayudante de credenciales del sistema o las llaves SSH de siempre.
// Sin GUI ni hilos: el editor y la CLI lo llaman desde donde les convenga.

#include <string>
#include <vector>

namespace ControlVersiones {

struct EstadoGit {
    bool esRepositorio = false;
    bool sinCommits = false;
    std::string rama;
    // Rama del remoto que sigue ("origin/main"), vacia si no sigue ninguna.
    std::string ramaRemota;
    int adelante = 0;
    int atras = 0;
    // Archivos cambiados, nuevos o borrados sin guardar en git.
    std::vector<std::string> archivos;
    int cambios() const { return static_cast<int>(archivos.size()); }
};

// Lee la salida de `git status --porcelain=v1 -b`. Las lineas que no tienen
// ese formato (avisos de git en la salida de error) se ignoran.
EstadoGit parsearEstado(const std::string& salida);

enum class TipoUrl { Invalida, Https, Ssh, ConCredenciales };
// Una URL con usuario y clave adentro se rechaza: quedaria en texto plano en
// .git/config.
TipoUrl clasificarUrl(const std::string& url);

struct EntradaHistorial {
    std::string hash;
    std::string autor;
    std::string fecha;  // ISO 8601
    std::string mensaje;
};
// Lee la salida de `git log --format=%h%x1f%an%x1f%aI%x1f%s`.
std::vector<EntradaHistorial> parsearHistorial(const std::string& salida);

// Contenido inicial de .gitignore y .gitattributes de un proyecto.
const char* contenidoGitignore();
const char* contenidoGitattributes();

struct ResultadoGit {
    int codigo = -1;
    std::string salida;
    bool ok() const { return codigo == 0; }
};

class GitProyecto {
public:
    explicit GitProyecto(std::string carpeta, std::string git = "git", std::string gh = "gh");

    bool gitDisponible() const;
    bool ghDisponible() const;     // instalado y con sesion iniciada
    const std::string& carpeta() const { return carpeta_; }

    // `git -C <carpeta> <args...>` sin preguntar nada por la terminal.
    ResultadoGit git(const std::vector<std::string>& args) const;

    EstadoGit estado() const;
    // Raiz del repositorio que contiene la carpeta (vacia si no hay): sirve
    // para no crear un repo dentro de otro sin avisar.
    std::string raizRepositorio() const;
    bool tieneAutor() const;
    ResultadoGit fijarAutor(const std::string& nombre, const std::string& correo) const;

    // git init en la rama main, .gitignore/.gitattributes (si no existen) y
    // el primer commit.
    ResultadoGit iniciar(const std::string& mensaje) const;
    // git add -A y git commit. Sin cambios devuelve ok con salida vacia.
    ResultadoGit guardarVersion(const std::string& mensaje) const;
    ResultadoGit conectarRemoto(const std::string& url) const;
    ResultadoGit subir() const;
    // Solo avance rapido: si las ramas se separaron, falla y no mezcla nada.
    ResultadoGit traer() const;
    std::vector<EntradaHistorial> historial(int cantidad) const;
    // gh repo create <nombre> --private|--public --source <carpeta> --push.
    ResultadoGit crearEnGitHub(const std::string& nombre, bool privado) const;

private:
    ResultadoGit correr(const std::string& programa, const std::vector<std::string>& args) const;

    std::string carpeta_;
    std::string git_;
    std::string gh_;
};

}  // namespace ControlVersiones

#endif
