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
#ifndef CACHEARTEFACTOSCPP_H
#define CACHEARTEFACTOSCPP_H

#include <atomic>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace CacheArtefactosCpp {

inline std::uint64_t fnv1a64(const void* datos, std::size_t bytes,
                             std::uint64_t semilla = 14695981039346656037ULL) noexcept {
    constexpr std::uint64_t kPrimo = 1099511628211ULL;
    const auto* p = static_cast<const unsigned char*>(datos);
    std::uint64_t h = semilla;
    for (std::size_t i = 0; i < bytes; ++i) {
        h ^= static_cast<std::uint64_t>(p[i]);
        h *= kPrimo;
    }
    return h;
}

inline std::uint64_t fnv1a64Texto(const std::string& texto,
                                  std::uint64_t semilla = 14695981039346656037ULL) noexcept {
    return fnv1a64(texto.data(), texto.size(), semilla);
}

inline std::string hex64(std::uint64_t valor) {
    std::ostringstream oss;
    oss << std::hex << std::setfill('0') << std::setw(16) << valor;
    return oss.str();
}

namespace detalle {

inline bool extraerIncludeDeLinea(const std::string& linea, std::string& rutaOut,
                                  bool& esComillasOut) {
    std::size_t i = 0;
    const std::size_t n = linea.size();
    while (i < n && (linea[i] == ' ' || linea[i] == '\t' || linea[i] == '\r')) ++i;
    if (i >= n || linea[i] != '#') return false;
    ++i;
    while (i < n && (linea[i] == ' ' || linea[i] == '\t')) ++i;
    if (n - i < 7 || linea.compare(i, 7, "include") != 0) return false;
    i += 7;
    if (i < n && (linea[i] != ' ' && linea[i] != '\t' && linea[i] != '"' && linea[i] != '<')) {
        return false;
    }
    while (i < n && (linea[i] == ' ' || linea[i] == '\t')) ++i;
    if (i >= n) return false;
    const char apertura = linea[i];
    if (apertura != '"' && apertura != '<') return false;
    const char cierre = (apertura == '"') ? '"' : '>';
    const std::size_t fin = linea.find(cierre, i + 1);
    if (fin == std::string::npos || fin <= i + 1) return false;
    rutaOut = linea.substr(i + 1, fin - (i + 1));
    esComillasOut = (apertura == '"');
    return !rutaOut.empty();
}

inline void acumularHuellaArchivoRec(const std::filesystem::path& archivo,
                                     const std::vector<std::string>& dirsInclude,
                                     std::unordered_set<std::string>& visitados,
                                     std::uint64_t& h, int profundidad) {
    namespace fs = std::filesystem;
    if (profundidad > 32 || visitados.size() >= 256) return;

    std::error_code ec;
    const fs::path canon = fs::weakly_canonical(archivo, ec);
    const std::string clave = ec ? archivo.lexically_normal().string() : canon.string();
    if (!visitados.insert(clave).second) return;

    ec.clear();
    const std::uint64_t tam =
        fs::is_regular_file(archivo, ec) && !ec
            ? static_cast<std::uint64_t>(fs::file_size(archivo, ec))
            : 0u;

    // Separador entre archivos para evitar colisiones por concatenacion.
    constexpr std::uint64_t kSep = 0x9e3779b97f4a7c15ULL;
    h = fnv1a64(&kSep, sizeof(kSep), h);
    h = fnv1a64(&tam, sizeof(tam), h);

    std::ifstream in(archivo, std::ios::binary);
    if (!in.is_open()) return;

    std::string contenido((std::istreambuf_iterator<char>(in)),
                          std::istreambuf_iterator<char>());
    if (!contenido.empty()) {
        h = fnv1a64(contenido.data(), contenido.size(), h);
    }

    // Escanear directivas #include "..." y #include <...> de forma determinista.
    const fs::path dirActual = archivo.parent_path();
    std::size_t pos = 0;
    while (pos < contenido.size()) {
        const std::size_t salto = contenido.find('\n', pos);
        const std::string linea =
            (salto == std::string::npos)
                ? contenido.substr(pos)
                : contenido.substr(pos, salto - pos);
        pos = (salto == std::string::npos) ? contenido.size() : salto + 1;

        std::string inc;
        bool esComillas = false;
        if (!extraerIncludeDeLinea(linea, inc, esComillas)) continue;

        fs::path resuelto;
        auto probar = [&](const fs::path& base) -> bool {
            if (base.empty()) return false;
            std::error_code ecLocal;
            const fs::path cand = base / inc;
            if (fs::is_regular_file(cand, ecLocal) && !ecLocal) {
                resuelto = cand;
                return true;
            }
            return false;
        };

        bool encontrado = false;
        if (esComillas) {
            encontrado = probar(dirActual);
        }
        if (!encontrado) {
            for (const std::string& dir : dirsInclude) {
                if (probar(fs::path(dir))) {
                    encontrado = true;
                    break;
                }
            }
        }
        if (encontrado) {
            h = fnv1a64Texto(inc, h);
            acumularHuellaArchivoRec(resuelto, dirsInclude, visitados, h, profundidad + 1);
        }
    }
}

}  // namespace detalle

// Calcula una huella determinista de version del fuente combinando tamano y
// contenido del archivo .cpp y de todos los headers (.h/.hpp/.inc) incluidos
// transitivamente desde rutas locales o dirsInclude (sin depender del mtime:
// copiar un archivo identico en distintas escenas o builds sigue reutilizando
// el .so/.dll cacheado, pero editar solo un .h invalida la cache).
inline std::string huellaVersionFuente(const std::string& fuente,
                                       const std::vector<std::string>& dirsInclude = {}) {
    std::uint64_t h = 14695981039346656037ULL;
    std::unordered_set<std::string> visitados;
    detalle::acumularHuellaArchivoRec(std::filesystem::path(fuente), dirsInclude, visitados, h, 0);
    return hex64(h);
}

// Memo de huellas por sesion de carga de scripts. Mientras hay al menos una
// sesion abierta, huellaVersionFuenteMemo devuelve la huella ya calculada para
// el mismo fuente y los mismos directorios de include en lugar de volver a
// leer el .cpp y sus headers. Al cerrarse la ultima sesion el memo se vacia:
// la carga siguiente vuelve a leer los archivos y ve las ediciones.
struct MemoHuellas {
    std::mutex mtx;
    int sesionesAbiertas = 0;
    // Cambia al abrir la primera sesion y al cerrar la ultima: una huella
    // calculada en una sesion anterior no se guarda en la siguiente.
    std::uint64_t generacion = 0;
    std::unordered_map<std::string, std::string> huellas;
};

inline MemoHuellas& memoHuellas() {
    static MemoHuellas inst;
    return inst;
}

inline void abrirSesionHuellas() {
    MemoHuellas& memo = memoHuellas();
    std::lock_guard<std::mutex> g(memo.mtx);
    if (memo.sesionesAbiertas++ == 0) {
        memo.huellas.clear();
        ++memo.generacion;
    }
}

inline void cerrarSesionHuellas() {
    MemoHuellas& memo = memoHuellas();
    std::lock_guard<std::mutex> g(memo.mtx);
    if (memo.sesionesAbiertas > 0 && --memo.sesionesAbiertas == 0) {
        memo.huellas.clear();
        ++memo.generacion;
    }
}

// Abre una sesion del memo de huellas al construirse y la cierra al
// destruirse. Las sesiones se pueden anidar.
class SesionHuellas {
public:
    SesionHuellas() { abrirSesionHuellas(); }
    ~SesionHuellas() { cerrarSesionHuellas(); }
    SesionHuellas(const SesionHuellas&) = delete;
    SesionHuellas& operator=(const SesionHuellas&) = delete;
};

// Igual que huellaVersionFuente, pero dentro de una sesion abierta calcula la
// huella de cada fuente una sola vez. Sin sesion abierta la calcula siempre.
inline std::string huellaVersionFuenteMemo(const std::string& fuente,
                                           const std::vector<std::string>& dirsInclude = {}) {
    MemoHuellas& memo = memoHuellas();
    std::string clave = fuente;
    for (const std::string& dir : dirsInclude) {
        clave.push_back('\0');
        clave += dir;
    }
    std::uint64_t generacion = 0;
    {
        std::lock_guard<std::mutex> g(memo.mtx);
        if (memo.sesionesAbiertas == 0) {
            generacion = 0;
        } else {
            const auto it = memo.huellas.find(clave);
            if (it != memo.huellas.end()) return it->second;
            generacion = memo.generacion;
        }
    }
    // El calculo lee archivos: se hace sin el mutex tomado.
    std::string huella = huellaVersionFuente(fuente, dirsInclude);
    if (generacion != 0) {
        std::lock_guard<std::mutex> g(memo.mtx);
        if (memo.sesionesAbiertas > 0 && memo.generacion == generacion) {
            memo.huellas.emplace(std::move(clave), huella);
        }
    }
    return huella;
}

struct EstadoRegistro {
    std::mutex mtx;
    std::unordered_map<std::string, std::shared_ptr<std::mutex>> locksCompilacion;
    std::unordered_map<std::string, int> activosPorArtefacto;
    std::unordered_map<std::string, std::string> ultimoPorBase;
    std::unordered_map<std::string, std::string> basePorArtefacto;
};

inline EstadoRegistro& registro() {
    static EstadoRegistro inst;
    return inst;
}

// Mutex dedicado por ruta de artefacto (single-flight): dos hilos que compilan
// el mismo .cpp se serializan sin bloquear scripts distintos.
inline std::shared_ptr<std::mutex> lockCompilacion(const std::string& artefactoPath) {
    auto& reg = registro();
    std::lock_guard<std::mutex> g(reg.mtx);
    auto& ptr = reg.locksCompilacion[artefactoPath];
    if (!ptr) ptr = std::make_shared<std::mutex>();
    return ptr;
}

inline void registrarCarga(const std::string& hashBase,
                           const std::string& artefactoPath,
                           const std::string& dirCache) {
    namespace fs = std::filesystem;
    auto& reg = registro();
    std::vector<fs::path> candidatosBorrar;
    {
        std::lock_guard<std::mutex> g(reg.mtx);
        reg.activosPorArtefacto[artefactoPath] += 1;
        reg.basePorArtefacto[artefactoPath] = hashBase;
        reg.ultimoPorBase[hashBase] = artefactoPath;

        const std::string prefijo = "script_" + hashBase + "_";
        std::error_code ec;
        if (fs::is_directory(dirCache, ec) && !ec) {
            for (const auto& entry : fs::directory_iterator(dirCache, ec)) {
                if (ec) break;
                if (!entry.is_regular_file(ec) || ec) continue;
                const std::string nombre = entry.path().filename().string();
                if (nombre.rfind(prefijo, 0) != 0) continue;
                const std::string ruta = entry.path().string();
                if (ruta == artefactoPath ||
                    ruta == artefactoPath + ".strict_ok" ||
                    ruta == artefactoPath + ".warnings")
                    continue;
                const auto itAct = reg.activosPorArtefacto.find(ruta);
                if (itAct != reg.activosPorArtefacto.end() && itAct->second > 0)
                    continue;
                candidatosBorrar.push_back(entry.path());
            }
        }
    }
    for (const auto& viejo : candidatosBorrar) {
        std::error_code ec;
        fs::remove(viejo, ec);
    }
}

inline void registrarDescarga(const std::string& artefactoPath) {
    if (artefactoPath.empty()) return;
    namespace fs = std::filesystem;
    bool borrarObsoleto = false;
    {
        auto& reg = registro();
        std::lock_guard<std::mutex> g(reg.mtx);
        auto itAct = reg.activosPorArtefacto.find(artefactoPath);
        if (itAct != reg.activosPorArtefacto.end()) {
            itAct->second -= 1;
            if (itAct->second <= 0) {
                reg.activosPorArtefacto.erase(itAct);
                const auto itBase = reg.basePorArtefacto.find(artefactoPath);
                if (itBase != reg.basePorArtefacto.end()) {
                    const auto itUlt = reg.ultimoPorBase.find(itBase->second);
                    if (itUlt != reg.ultimoPorBase.end() &&
                        itUlt->second != artefactoPath) {
                        borrarObsoleto = true;
                        reg.basePorArtefacto.erase(itBase);
                    }
                }
            }
        }
    }
    if (borrarObsoleto) {
        std::error_code ec;
        fs::remove(artefactoPath, ec);
        fs::remove(artefactoPath + ".strict_ok", ec);
        fs::remove(artefactoPath + ".warnings", ec);
    }
}

inline std::uint64_t siguienteIdTemporal() noexcept {
    static std::atomic<std::uint64_t> contador{1};
    return contador.fetch_add(1, std::memory_order_relaxed);
}

}  // namespace CacheArtefactosCpp

#endif  // CACHEARTEFACTOSCPP_H
