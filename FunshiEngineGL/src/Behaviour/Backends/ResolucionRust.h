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
#ifndef RESOLUCION_RUST_H
#define RESOLUCION_RUST_H

#include <cstdlib>
#include <filesystem>
#include <sstream>
#include <string>
#include <vector>

// Deteccion multiplataforma del toolchain Rust (rustc y cargo) para BackendRust.
namespace ResolucionRust {

struct Herramientas {
    std::string rustc;
    std::string cargo;
};

inline std::string nombreExe(const char* base) {
#if defined(_WIN32)
    return std::string(base) + ".exe";
#else
    return std::string(base);
#endif
}

inline std::vector<std::filesystem::path> directoriosCandidatos() {
    namespace fs = std::filesystem;
    std::vector<fs::path> dirs;
    auto agregar = [&dirs](const fs::path& p) {
        if (p.empty()) return;
        for (const auto& d : dirs) {
            if (d == p) return;
        }
        dirs.push_back(p);
    };

    if (const char* cargoHome = std::getenv("CARGO_HOME")) {
        if (*cargoHome) agregar(fs::path(cargoHome) / "bin");
    }
#if defined(_WIN32)
    if (const char* profile = std::getenv("USERPROFILE")) {
        if (*profile) agregar(fs::path(profile) / ".cargo" / "bin");
    }
#else
    if (const char* home = std::getenv("HOME")) {
        if (*home) agregar(fs::path(home) / ".cargo" / "bin");
    }
    agregar("/usr/bin");
    agregar("/usr/local/bin");
#endif
    if (const char* pathEnv = std::getenv("PATH")) {
        const char sep =
#if defined(_WIN32)
            ';';
#else
            ':';
#endif
        std::stringstream ss(pathEnv);
        std::string seg;
        while (std::getline(ss, seg, sep)) {
            if (!seg.empty()) agregar(fs::path(seg));
        }
    }
    return dirs;
}

inline Herramientas detectar() {
    namespace fs = std::filesystem;
    Herramientas h;
    std::error_code ec;

    if (const char* envRustc = std::getenv("FUNSHI_RUSTC")) {
        if (*envRustc) {
            h.rustc = envRustc;
            const fs::path pCargo =
                fs::path(envRustc).parent_path() / nombreExe("cargo");
            if (fs::is_regular_file(pCargo, ec)) h.cargo = pCargo.string();
            return h;
        }
    }

    const std::string rustcName = nombreExe("rustc");
    const std::string cargoName = nombreExe("cargo");
    for (const fs::path& dir : directoriosCandidatos()) {
        if (h.rustc.empty()) {
            const fs::path cand = dir / rustcName;
            if (fs::is_regular_file(cand, ec)) h.rustc = cand.string();
        }
        if (h.cargo.empty()) {
            const fs::path cand = dir / cargoName;
            if (fs::is_regular_file(cand, ec)) h.cargo = cand.string();
        }
        if (!h.rustc.empty() && !h.cargo.empty()) break;
    }
    return h;
}

inline bool compiladorEjecutable(const std::string& rustc) {
    if (rustc.empty()) return false;
    std::error_code ec;
    if (std::filesystem::path(rustc).filename().string() == rustc)
        return true;
    return std::filesystem::is_regular_file(rustc, ec);
}

}  // namespace ResolucionRust

#endif  // RESOLUCION_RUST_H
