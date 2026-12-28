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

// Calcula una huella determinista de version del fuente combinando tamano
// y contenido del archivo .cpp (sin depender del mtime: reescribir o copiar
// un archivo identico en distintas escenas o builds reutiliza el .so cacheado).
inline std::string huellaVersionFuente(const std::string& fuente) {
    namespace fs = std::filesystem;
    std::error_code ec;
    const std::uint64_t tam =
        fs::is_regular_file(fuente, ec) && !ec
            ? static_cast<std::uint64_t>(fs::file_size(fuente, ec))
            : 0u;

    std::uint64_t h = fnv1a64(&tam, sizeof(tam));

    std::ifstream in(fuente, std::ios::binary);
    if (in.is_open()) {
        char buf[8192];
        while (in.read(buf, sizeof(buf)) || in.gcount() > 0) {
            h = fnv1a64(buf, static_cast<std::size_t>(in.gcount()), h);
        }
    }
    return hex64(h);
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
