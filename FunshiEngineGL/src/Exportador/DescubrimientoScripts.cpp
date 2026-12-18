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
#include "DescubrimientoScripts.h"

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <map>
#include <set>
#include <sstream>

#include "../Behaviour/ManifiestoScriptsPrecompilados.h"

namespace fs = std::filesystem;

namespace {

constexpr std::uint32_t kMagicScript = 0x31535346u; // "FSS1"
constexpr std::size_t kMaxRutaScript = 4096;
constexpr std::size_t kMaxNombreClase = 256;

std::string aMinusculas(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return s;
}

std::string lenguajePorExtension(const std::string& ext) {
    const std::string low = aMinusculas(ext);
    if (low == ".cpp" || low == ".cc" || low == ".cxx") return "cpp";
    if (low == ".java") return "java";
    if (low == ".kt") return "kotlin";
    if (low == ".rs") return "rust";
    return {};
}

std::string sanitizarIdentificador(const std::string& texto) {
    std::string out;
    out.reserve(texto.size());
    for (unsigned char c : texto) {
        if (std::isalnum(c) || c == '_') out.push_back(static_cast<char>(c));
        else out.push_back('_');
    }
    if (out.empty() || std::isdigit(static_cast<unsigned char>(out.front())))
        out.insert(out.begin(), '_');
    return out;
}

std::string escaparCMake(std::string ruta) {
    std::replace(ruta.begin(), ruta.end(), '\\', '/');
    std::string out;
    out.reserve(ruta.size());
    for (char c : ruta) {
        if (c == '"' || c == '$') out.push_back('\\');
        out.push_back(c);
    }
    return out;
}

std::uint32_t fnv1a32(const std::string& texto) {
    std::uint32_t h = 2166136261u;
    for (unsigned char c : texto) {
        h ^= static_cast<std::uint32_t>(c);
        h *= 16777619u;
    }
    return h;
}

bool esCadenaImprimible(const char* datos, std::size_t len) {
    for (std::size_t i = 0; i < len; ++i) {
        const unsigned char c = static_cast<unsigned char>(datos[i]);
        if (c < 0x20 || c == 0x7F) return false;
    }
    return true;
}

template <typename T>
bool leerValor(const std::vector<char>& buf, std::size_t& pos, T& out) {
    if (pos + sizeof(T) > buf.size()) return false;
    std::memcpy(&out, buf.data() + pos, sizeof(T));
    pos += sizeof(T);
    return true;
}

void escanearArbolBinarios(
    const fs::path& raiz, const std::string& extensionEsperada,
    std::vector<std::pair<std::string, std::string>>& refs) {
    std::error_code ec;
    if (!fs::is_directory(raiz, ec) || ec) return;
    fs::recursive_directory_iterator it(
        raiz, fs::directory_options::skip_permission_denied, ec);
    const fs::recursive_directory_iterator fin;
    for (; !ec && it != fin; it.increment(ec)) {
        std::error_code ecTipo;
        if (!it->is_regular_file(ecTipo) || ecTipo) continue;
        if (aMinusculas(it->path().extension().string()) != extensionEsperada)
            continue;
        DescubrimientoScripts::extraerReferenciasBinarias(it->path().string(),
                                                          refs);
    }
}

} // namespace

namespace DescubrimientoScripts {

std::string nombreTargetSeguro(const std::string& rutaRelativa,
                               const std::string& clase) {
    const std::string clave =
        ManifiestoScriptsPrecompilados::normalizarRutaRelativa(rutaRelativa) +
        "|" + clase;
    std::ostringstream hex;
    hex << std::hex << std::setw(8) << std::setfill('0') << fnv1a32(clave);
    const std::string stem =
        sanitizarIdentificador(fs::path(rutaRelativa).stem().string());
    return "funshi_script_" + hex.str() + "_" + stem;
}

void extraerReferenciasBinarias(
    const std::string& rutaArchivo,
    std::vector<std::pair<std::string, std::string>>& salida) {
    std::ifstream in(rutaArchivo, std::ios::binary | std::ios::ate);
    if (!in.is_open()) return;
    const std::streamsize tam = in.tellg();
    if (tam < 16) return;
    std::vector<char> buf(static_cast<std::size_t>(tam));
    in.seekg(0, std::ios::beg);
    if (!in.read(buf.data(), tam)) return;

    // Busca el marcador binario de Script (MAGIC_SCRIPT "FSS1") con validacion
    // estricta de version, longitudes y extension soportada.
    for (std::size_t i = 0; i + sizeof(std::uint32_t) * 2 <= buf.size(); ++i) {
        std::uint32_t magic = 0;
        std::memcpy(&magic, buf.data() + i, sizeof(magic));
        if (magic != kMagicScript) continue;

        std::size_t pos = i + sizeof(magic);
        std::uint32_t version = 0;
        if (!leerValor(buf, pos, version) || version < 1 || version > 16)
            continue;

        std::size_t pathLen = 0;
        if (!leerValor(buf, pos, pathLen) || pathLen == 0 ||
            pathLen > kMaxRutaScript || pos + pathLen > buf.size())
            continue;
        if (!esCadenaImprimible(buf.data() + pos, pathLen)) continue;
        std::string ruta(buf.data() + pos, pathLen);
        pos += pathLen;

        std::size_t classLen = 0;
        if (!leerValor(buf, pos, classLen) || classLen == 0 ||
            classLen > kMaxNombreClase || pos + classLen > buf.size())
            continue;
        if (!esCadenaImprimible(buf.data() + pos, classLen)) continue;
        std::string clase(buf.data() + pos, classLen);
        pos += classLen;

        const std::string ext = fs::path(ruta).extension().string();
        if (lenguajePorExtension(ext).empty()) continue;

        salida.emplace_back(std::move(ruta), std::move(clase));
        i = pos - 1;
    }
}

std::vector<ScriptDescubierto> descubrirEnProyecto(
    const std::string& dirSrcProyecto,
    const std::string& dirBinariosEscenas) {
    std::vector<ScriptDescubierto> resultado;
    if (dirSrcProyecto.empty()) return resultado;

    const fs::path raizSrc(dirSrcProyecto);
    std::error_code ec;
    if (!fs::is_directory(raizSrc, ec) || ec) return resultado;

    // 1. Recolectar referencias (ruta, clase) desde escenas y prefabs.
    std::vector<std::pair<std::string, std::string>> refs;
    if (!dirBinariosEscenas.empty())
        escanearArbolBinarios(fs::path(dirBinariosEscenas), ".db", refs);
    escanearArbolBinarios(raizSrc / "Prefabs", ".prefab", refs);

    // Mapa rutaRelativa -> conjunto ordenado de clases declaradas.
    std::map<std::string, std::set<std::string>> clasesPorRuta;
    for (const auto& par : refs) {
        const std::string clave =
            ManifiestoScriptsPrecompilados::extraerClaveRelativa(dirSrcProyecto,
                                                                 par.first);
        if (clave.empty()) continue;
        const std::string claseLimpia = sanitizarIdentificador(par.second);
        if (!claseLimpia.empty()) clasesPorRuta[clave].insert(claseLimpia);
    }

    // 2. Recorrer archivos fuente bajo src<Proyecto>/Scripts/ (y subcarpetas).
    std::map<std::string, fs::path> fuentesPorRel;
    const fs::path dirScripts = raizSrc / "Scripts";
    if (fs::is_directory(dirScripts, ec) && !ec) {
        fs::recursive_directory_iterator it(
            dirScripts, fs::directory_options::skip_permission_denied, ec);
        const fs::recursive_directory_iterator fin;
        for (; !ec && it != fin; it.increment(ec)) {
            std::error_code ecTipo;
            if (!it->is_regular_file(ecTipo) || ecTipo) continue;
            if (lenguajePorExtension(it->path().extension().string()).empty())
                continue;
            const std::string rel =
                ManifiestoScriptsPrecompilados::normalizarRutaRelativa(
                    it->path().lexically_relative(raizSrc).generic_string());
            fuentesPorRel[rel] = it->path();
        }
    }

    // Incluir tambien scripts referenciados fuera de Scripts/ pero dentro de src/.
    for (const auto& kv : clasesPorRuta) {
        if (fuentesPorRel.count(kv.first)) continue;
        const fs::path abs = raizSrc / fs::path(kv.first);
        if (fs::is_regular_file(abs, ec) && !ec) fuentesPorRel[kv.first] = abs;
    }

    // 3. Emitir una entrada determinista por cada par (rutaRelativa, clase).
    for (const auto& kv : fuentesPorRel) {
        const std::string& rel = kv.first;
        const fs::path& abs = kv.second;
        const std::string lang = lenguajePorExtension(abs.extension().string());
        if (lang.empty()) continue;

        auto itClases = clasesPorRuta.find(rel);
        std::vector<std::string> clases;
        if (itClases != clasesPorRuta.end() && !itClases->second.empty()) {
            clases.assign(itClases->second.begin(), itClases->second.end());
        } else {
            clases.push_back(sanitizarIdentificador(abs.stem().string()));
        }

        for (const std::string& clase : clases) {
            ScriptDescubierto s;
            s.rutaAbsoluta = abs.string();
            s.rutaRelativa = rel;
            s.clase = clase;
            s.lenguaje = lang;
            s.nombreTarget = nombreTargetSeguro(rel, clase);
            resultado.push_back(std::move(s));
        }
    }

    return resultado;
}

std::string generarBloqueCMakeScriptsCpp(
    const std::vector<ScriptDescubierto>& scripts,
    const std::string& engineSrcNorm,
    const std::string& dirSrcProyectoNorm,
    bool objetivoWindows) {
    std::vector<const ScriptDescubierto*> cppScripts;
    for (const auto& s : scripts) {
        if (s.lenguaje == "cpp") cppScripts.push_back(&s);
    }
    if (cppScripts.empty()) return {};

    std::ostringstream cm;
    cm << "\n# Scripts C++ precompilados del proyecto (misma ABI/CRT que funshi_engine)\n";
    cm << "set(FUNSHI_SCRIPTS_CPP_TARGETS)\n";
    const std::string dirScriptsNorm =
        dirSrcProyectoNorm.empty() ? std::string() : (dirSrcProyectoNorm + "/Scripts");

    for (const ScriptDescubierto* s : cppScripts) {
        const std::string srcEsc = escaparCMake(s->rutaAbsoluta);
        const std::string dirPadreEsc =
            escaparCMake(fs::path(s->rutaAbsoluta).parent_path().string());
        cm << "add_library(" << s->nombreTarget << " MODULE \"" << srcEsc << "\")\n";
        cm << "target_include_directories(" << s->nombreTarget << " PRIVATE\n"
           << "    \"" << escaparCMake(engineSrcNorm) << "/src\"\n"
           << "    \"" << dirPadreEsc << "\"\n";
        if (!dirScriptsNorm.empty())
            cm << "    \"" << escaparCMake(dirScriptsNorm) << "\"\n";
        cm << ")\n";
        cm << "target_compile_definitions(" << s->nombreTarget
           << " PRIVATE FUNSHI_NOMBRE_CLASE=" << s->clase << ")\n";
        cm << "set_target_properties(" << s->nombreTarget << " PROPERTIES\n"
           << "    PREFIX \"\"\n"
           << "    CXX_STANDARD 17\n"
           << "    CXX_STANDARD_REQUIRED ON\n"
           << "    CXX_EXTENSIONS OFF\n"
           << "    LIBRARY_OUTPUT_DIRECTORY \"${CMAKE_BINARY_DIR}/scripts_bin_cpp\"\n"
           << "    RUNTIME_OUTPUT_DIRECTORY \"${CMAKE_BINARY_DIR}/scripts_bin_cpp\"\n"
           << "    LIBRARY_OUTPUT_DIRECTORY_RELEASE \"${CMAKE_BINARY_DIR}/scripts_bin_cpp\"\n"
           << "    RUNTIME_OUTPUT_DIRECTORY_RELEASE \"${CMAKE_BINARY_DIR}/scripts_bin_cpp\"\n"
           << "    LIBRARY_OUTPUT_DIRECTORY_DEBUG \"${CMAKE_BINARY_DIR}/scripts_bin_cpp\"\n"
           << "    RUNTIME_OUTPUT_DIRECTORY_DEBUG \"${CMAKE_BINARY_DIR}/scripts_bin_cpp\"\n";
        if (!objetivoWindows) {
            cm << "    BUILD_RPATH \"$ORIGIN/../../lib:$ORIGIN/../lib\"\n";
        }
        cm << ")\n";
        cm << "if(MSVC)\n"
           << "    target_link_options(" << s->nombreTarget
           << " PRIVATE \"/EXPORT:FUNSHI_CREAR_COMPORTAMIENTO\")\n"
           << "endif()\n";
        cm << "list(APPEND FUNSHI_SCRIPTS_CPP_TARGETS " << s->nombreTarget << ")\n";
    }
    cm << "add_custom_target(funshi_scripts_export DEPENDS ${FUNSHI_SCRIPTS_CPP_TARGETS})\n";
    return cm.str();
}

} // namespace DescubrimientoScripts
