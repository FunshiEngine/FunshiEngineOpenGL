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
#include "GitProyecto.h"

#include <atomic>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <system_error>
#include <utility>

#include "../FileManager/Procesos/Proceso.h"

namespace fs = std::filesystem;

namespace ControlVersiones {

namespace {

std::string sinFinDeLinea(std::string s) {
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) s.pop_back();
    return s;
}

bool empiezaCon(const std::string& s, const char* prefijo) {
    return s.rfind(prefijo, 0) == 0;
}

int numeroTras(const std::string& s, const char* clave) {
    const std::size_t p = s.find(clave);
    if (p == std::string::npos) return 0;
    std::size_t i = p + std::char_traits<char>::length(clave);
    int n = 0;
    while (i < s.size() && s[i] >= '0' && s[i] <= '9') n = n * 10 + (s[i++] - '0');
    return n;
}

void leerCabecera(const std::string& linea, EstadoGit& e) {
    std::string resto = linea.substr(3);
    for (const char* prefijo : {"No commits yet on ", "Initial commit on "}) {
        if (empiezaCon(resto, prefijo)) {
            e.sinCommits = true;
            e.rama = resto.substr(std::char_traits<char>::length(prefijo));
            return;
        }
    }
    if (empiezaCon(resto, "HEAD (no branch)")) {
        e.rama = "HEAD";
        return;
    }
    std::string corchete;
    const std::size_t abre = resto.find(" [");
    if (abre != std::string::npos) {
        corchete = resto.substr(abre);
        resto = resto.substr(0, abre);
    }
    const std::size_t puntos = resto.find("...");
    if (puntos == std::string::npos) {
        e.rama = resto;
    } else {
        e.rama = resto.substr(0, puntos);
        e.ramaRemota = resto.substr(puntos + 3);
    }
    e.adelante = numeroTras(corchete, "ahead ");
    e.atras = numeroTras(corchete, "behind ");
}

std::string archivoTemporal() {
    static std::atomic<unsigned> contador{0};
    std::error_code ec;
    fs::path base = fs::temp_directory_path(ec);
    if (ec) base = ".";
    std::ostringstream nombre;
    nombre << "funshi-git-" << reinterpret_cast<std::uintptr_t>(&contador) << '-' << contador++
           << ".log";
    return (base / nombre.str()).string();
}

std::string leerArchivo(const std::string& ruta) {
    std::ifstream in(ruta, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

bool escribirSiFalta(const fs::path& ruta, const char* contenido) {
    std::error_code ec;
    if (fs::exists(ruta, ec)) return true;
    std::ofstream out(ruta, std::ios::binary);
    out << contenido;
    return static_cast<bool>(out);
}

std::string canonica(const std::string& ruta) {
    std::error_code ec;
    const fs::path p = fs::weakly_canonical(fs::path(ruta), ec);
    std::string s = (ec ? fs::path(ruta) : p).lexically_normal().generic_string();
    while (s.size() > 1 && s.back() == '/') s.pop_back();
    return s;
}

}  // namespace

EstadoGit parsearEstado(const std::string& salida) {
    EstadoGit e;
    std::istringstream in(salida);
    std::string linea;
    while (std::getline(in, linea)) {
        if (!linea.empty() && linea.back() == '\r') linea.pop_back();
        if (empiezaCon(linea, "## ")) {
            e.esRepositorio = true;
            leerCabecera(linea, e);
            continue;
        }
        // "XY ruta": dos letras de estado y un espacio.
        if (linea.size() < 4 || linea[2] != ' ') continue;
        const char x = linea[0], y = linea[1];
        const std::string estados = " MADRCU?!T";
        if (estados.find(x) == std::string::npos || estados.find(y) == std::string::npos) continue;
        if (x == '!' && y == '!') continue;
        std::string ruta = linea.substr(3);
        const std::size_t flecha = ruta.find(" -> ");
        if (flecha != std::string::npos) ruta = ruta.substr(flecha + 4);
        e.archivos.push_back(ruta);
    }
    return e;
}

TipoUrl clasificarUrl(const std::string& url) {
    if (url.empty() || url.find_first_of(" \t\r\n") != std::string::npos) return TipoUrl::Invalida;
    if (empiezaCon(url, "https://") || empiezaCon(url, "http://")) {
        const std::size_t inicio = url.find("://") + 3;
        const std::size_t barra = url.find('/', inicio);
        const std::string anfitrion = url.substr(inicio, barra == std::string::npos ? std::string::npos
                                                                                    : barra - inicio);
        if (anfitrion.find('@') != std::string::npos) return TipoUrl::ConCredenciales;
        if (anfitrion.empty() || barra == std::string::npos || barra + 1 >= url.size())
            return TipoUrl::Invalida;
        return TipoUrl::Https;
    }
    if (empiezaCon(url, "ssh://")) return url.size() > 6 ? TipoUrl::Ssh : TipoUrl::Invalida;
    // usuario@anfitrion:ruta (la forma corta de SSH).
    const std::size_t arroba = url.find('@');
    const std::size_t dosPuntos = url.find(':');
    if (arroba != std::string::npos && dosPuntos != std::string::npos && arroba < dosPuntos &&
        arroba > 0 && dosPuntos + 1 < url.size())
        return TipoUrl::Ssh;
    return TipoUrl::Invalida;
}

std::vector<EntradaHistorial> parsearHistorial(const std::string& salida) {
    std::vector<EntradaHistorial> h;
    std::istringstream in(salida);
    std::string linea;
    while (std::getline(in, linea)) {
        if (!linea.empty() && linea.back() == '\r') linea.pop_back();
        std::vector<std::string> campos;
        std::size_t inicio = 0;
        for (std::size_t i = 0; i <= linea.size(); ++i) {
            if (i == linea.size() || linea[i] == '\x1f') {
                campos.push_back(linea.substr(inicio, i - inicio));
                inicio = i + 1;
            }
        }
        if (campos.size() != 4) continue;
        h.push_back({campos[0], campos[1], campos[2], campos[3]});
    }
    return h;
}

const char* contenidoGitignore() {
    return "# Lo de la sesion del editor no se guarda en git.\n"
           "Memory/Diagnosticos/\n"
           "Memory/papelera/\n"
           "Memory/imgui.ini\n"
           "Memory/undo_history.json\n"
           "Memory/*.png\n"
           "*.tmp\n";
}

const char* contenidoGitattributes() {
    return "# Escenas y assets binarios: git no intenta mezclarlos ni cambiar fines de linea.\n"
           "*.db binary\n"
           "*.png binary\n"
           "*.jpg binary\n"
           "*.jpeg binary\n"
           "*.wav binary\n"
           "*.ogg binary\n"
           "*.mp3 binary\n"
           "*.fbx binary\n"
           "*.glb binary\n"
           "*.ttf binary\n"
           "*.fnep text eol=lf\n";
}

GitProyecto::GitProyecto(std::string carpeta, std::string git, std::string gh)
    : carpeta_(std::move(carpeta)), git_(std::move(git)), gh_(std::move(gh)) {}

ResultadoGit GitProyecto::correr(const std::string& programa,
                                 const std::vector<std::string>& args) const {
    std::vector<std::string> argv;
    argv.reserve(args.size() + 1);
    argv.push_back(programa);
    argv.insert(argv.end(), args.begin(), args.end());
    const std::string log = archivoTemporal();
    ResultadoGit r;
    // Sin terminal: git y gh no deben quedarse esperando una clave.
    r.codigo = Proceso::ejecutar(argv, log, carpeta_,
                                 {{"GIT_TERMINAL_PROMPT", "0"}, {"GH_PROMPT_DISABLED", "1"}});
    r.salida = leerArchivo(log);
    std::error_code ec;
    fs::remove(log, ec);
    return r;
}

ResultadoGit GitProyecto::git(const std::vector<std::string>& args) const {
    std::vector<std::string> conCarpeta = {"-C", carpeta_};
    conCarpeta.insert(conCarpeta.end(), args.begin(), args.end());
    return correr(git_, conCarpeta);
}

bool GitProyecto::gitDisponible() const {
    return correr(git_, {"--version"}).ok();
}

bool GitProyecto::ghDisponible() const {
    return correr(gh_, {"auth", "status"}).ok();
}

EstadoGit GitProyecto::estado() const {
    const ResultadoGit r = git({"status", "--porcelain=v1", "-b"});
    if (!r.ok()) return {};
    return parsearEstado(r.salida);
}

std::string GitProyecto::raizRepositorio() const {
    const ResultadoGit r = git({"rev-parse", "--show-toplevel"});
    if (!r.ok()) return {};
    return sinFinDeLinea(r.salida);
}

bool GitProyecto::tieneAutor() const {
    const ResultadoGit nombre = git({"config", "user.name"});
    const ResultadoGit correo = git({"config", "user.email"});
    return nombre.ok() && correo.ok() && !sinFinDeLinea(nombre.salida).empty() &&
           !sinFinDeLinea(correo.salida).empty();
}

ResultadoGit GitProyecto::fijarAutor(const std::string& nombre, const std::string& correo) const {
    ResultadoGit r = git({"config", "user.name", nombre});
    if (!r.ok()) return r;
    return git({"config", "user.email", correo});
}

ResultadoGit GitProyecto::iniciar(const std::string& mensaje) const {
    const std::string raiz = raizRepositorio();
    if (!raiz.empty() && canonica(raiz) != canonica(carpeta_)) {
        ResultadoGit r;
        r.codigo = 2;
        r.salida = "La carpeta ya esta dentro del repositorio " + raiz;
        return r;
    }
    if (raiz.empty()) {
        const ResultadoGit r = git({"init", "-q"});
        if (!r.ok()) return r;
    }
    // Sin commits todavia, la rama se llama main en cualquier version de git
    // y con cualquier configuracion de la maquina.
    if (estado().sinCommits) {
        const ResultadoGit r = git({"symbolic-ref", "HEAD", "refs/heads/main"});
        if (!r.ok()) return r;
    }
    const fs::path base(carpeta_);
    if (!escribirSiFalta(base / ".gitignore", contenidoGitignore()) ||
        !escribirSiFalta(base / ".gitattributes", contenidoGitattributes())) {
        ResultadoGit r;
        r.codigo = 3;
        r.salida = "No se pudo escribir .gitignore o .gitattributes";
        return r;
    }
    return guardarVersion(mensaje);
}

ResultadoGit GitProyecto::guardarVersion(const std::string& mensaje) const {
    ResultadoGit r = git({"add", "-A"});
    if (!r.ok()) return r;
    if (estado().cambios() == 0) return {0, std::string()};
    return git({"commit", "-q", "-m", mensaje.empty() ? std::string("Guardado desde el editor")
                                                      : mensaje});
}

ResultadoGit GitProyecto::conectarRemoto(const std::string& url) const {
    const TipoUrl tipo = clasificarUrl(url);
    if (tipo == TipoUrl::Invalida || tipo == TipoUrl::ConCredenciales) {
        ResultadoGit r;
        r.codigo = 2;
        r.salida = tipo == TipoUrl::ConCredenciales
                       ? "La URL lleva usuario y clave: quedarian guardados en texto plano"
                       : "La URL no es de un repositorio (https://... o git@...:...)";
        return r;
    }
    if (git({"remote", "get-url", "origin"}).ok()) return git({"remote", "set-url", "origin", url});
    return git({"remote", "add", "origin", url});
}

ResultadoGit GitProyecto::subir() const {
    const EstadoGit e = estado();
    if (e.rama.empty() || e.rama == "HEAD") {
        ResultadoGit r;
        r.codigo = 2;
        r.salida = "No hay una rama para subir";
        return r;
    }
    return git({"push", "-u", "origin", e.rama});
}

ResultadoGit GitProyecto::traer() const {
    return git({"pull", "--ff-only"});
}

std::vector<EntradaHistorial> GitProyecto::historial(int cantidad) const {
    const ResultadoGit r = git({"log", "-n", std::to_string(cantidad > 0 ? cantidad : 20),
                                "--format=%h%x1f%an%x1f%aI%x1f%s"});
    if (!r.ok()) return {};
    return parsearHistorial(r.salida);
}

ResultadoGit GitProyecto::crearEnGitHub(const std::string& nombre, bool privado) const {
    return correr(gh_, {"repo", "create", nombre, privado ? "--private" : "--public", "--source",
                        carpeta_, "--remote", "origin", "--push"});
}

}  // namespace ControlVersiones
