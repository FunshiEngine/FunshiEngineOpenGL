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
#ifndef DOCUMENTOTEXTO_H
#define DOCUMENTOTEXTO_H

// Un archivo abierto en el editor de texto, sin ImGui: leer, guardar de forma
// atomica (temporal + renombrado, como la configuracion) y saber si el archivo
// cambio en disco desde que se leyo o guardo. Header-only (como
// ImportarArchivos.h) para que los tests headless lo usen sin compilar la GUI.

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <system_error>

class DocumentoTexto {
public:
    enum class Lenguaje { Texto, Cpp, C, Glsl, Lua };

    // Extensiones que se abren en el editor del motor (el resto, con la app
    // del sistema).
    static bool esEditable(const std::string& ruta) {
        static const char* kExtensiones[] = {
            ".txt", ".md", ".json", ".cpp", ".cc", ".cxx", ".h", ".hpp", ".c", ".java",
            ".rs", ".kt", ".kts", ".toml",
            ".html", ".htm", ".css", ".js", ".glsl", ".vert", ".frag", ".xml", ".csv",
            ".ini", ".cfg", ".yml", ".yaml", ".lua", ".fnep", ".log"};
        const std::string ext = extension(ruta);
        return std::any_of(std::begin(kExtensiones), std::end(kExtensiones),
                           [&](const char* e) { return ext == e; });
    }

    static Lenguaje lenguajeDe(const std::string& ruta) {
        const std::string ext = extension(ruta);
        if (ext == ".cpp" || ext == ".cc" || ext == ".cxx" || ext == ".h" || ext == ".hpp" ||
            ext == ".java" || ext == ".js" || ext == ".rs" || ext == ".kt" || ext == ".kts")
            return Lenguaje::Cpp;
        if (ext == ".c") return Lenguaje::C;
        if (ext == ".glsl" || ext == ".vert" || ext == ".frag") return Lenguaje::Glsl;
        if (ext == ".lua") return Lenguaje::Lua;
        return Lenguaje::Texto;
    }

    bool abrir(const std::string& ruta, std::string& error) {
        std::ifstream entrada(ruta, std::ios::binary);
        if (!entrada) {
            error = ruta;
            return false;
        }
        std::ostringstream contenido;
        contenido << entrada.rdbuf();
        ruta_ = ruta;
        guardado_ = contenido.str();
        recordarFecha();
        return true;
    }

    // Escribe en un temporal y lo renombra: un corte a mitad no deja el
    // archivo original truncado.
    bool guardar(const std::string& texto, std::string& error) {
        const std::string temporal = ruta_ + ".tmp";
        {
            std::ofstream salida(temporal, std::ios::binary | std::ios::trunc);
            if (!salida || !(salida << texto)) {
                error = ruta_;
                return false;
            }
        }
        std::error_code ec;
        std::filesystem::rename(temporal, ruta_, ec);
        if (ec) {
            std::filesystem::remove(temporal, ec);
            error = ruta_;
            return false;
        }
        guardado_ = texto;
        recordarFecha();
        return true;
    }

    bool estaSucio(const std::string& textoActual) const { return textoActual != guardado_; }

    // true si el archivo en disco ya no es el que se leyo o guardo.
    bool cambioEnDisco() const {
        std::error_code ec;
        const auto fecha = std::filesystem::last_write_time(ruta_, ec);
        return !ec && fecha != fecha_;
    }

    const std::string& ruta() const noexcept { return ruta_; }
    const std::string& textoGuardado() const noexcept { return guardado_; }
    std::string nombre() const { return std::filesystem::path(ruta_).filename().string(); }

private:
    static std::string extension(const std::string& ruta) {
        std::string ext = std::filesystem::path(ruta).extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return ext;
    }

    void recordarFecha() {
        std::error_code ec;
        fecha_ = std::filesystem::last_write_time(ruta_, ec);
    }

    std::string ruta_;
    std::string guardado_;
    std::filesystem::file_time_type fecha_{};
};

#endif
