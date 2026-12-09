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
#ifndef RESOLUCION_KOTLIN_H
#define RESOLUCION_KOTLIN_H

#include <cstdlib>
#include <filesystem>
#include <sstream>
#include <string>
#include <vector>

// Deteccion multiplataforma del toolchain Kotlin (kotlinc y kotlin-stdlib.jar)
// para BackendKotlin y la capa Kotlin UI.
namespace ResolucionKotlin {

struct Herramientas {
    std::string kotlinc;
    std::string stdlibJar;
    std::string raiz;
};

inline std::filesystem::path kotlincEnRaiz(const std::filesystem::path& raiz) {
    namespace fs = std::filesystem;
    std::error_code ec;
    if (raiz.empty() || !fs::is_directory(raiz, ec)) return {};
#if defined(_WIN32)
    for (const char* nombre : {"kotlinc.bat", "kotlinc.exe", "kotlinc.cmd"}) {
        const fs::path p = raiz / "bin" / nombre;
        if (fs::is_regular_file(p, ec)) return p;
    }
#else
    const fs::path p = raiz / "bin" / "kotlinc";
    if (fs::is_regular_file(p, ec)) return p;
#endif
    return {};
}

inline std::filesystem::path stdlibEnRaiz(const std::filesystem::path& raiz) {
    namespace fs = std::filesystem;
    std::error_code ec;
    if (raiz.empty()) return {};
    const fs::path directa = raiz / "lib" / "kotlin-stdlib.jar";
    if (fs::is_regular_file(directa, ec)) return directa;
    const fs::path libexec = raiz / "libexec" / "lib" / "kotlin-stdlib.jar";
    if (fs::is_regular_file(libexec, ec)) return libexec;
    return {};
}

inline std::filesystem::path raizDesdeKotlinc(const std::filesystem::path& exe) {
    namespace fs = std::filesystem;
    std::error_code ec;
    fs::path real = exe;
    if (fs::exists(exe, ec)) {
        const fs::path canon = fs::canonical(exe, ec);
        if (!ec && !canon.empty()) real = canon;
    }
    fs::path dir = real.parent_path();
    if (dir.filename() == "bin") dir = dir.parent_path();
    return dir;
}

inline std::vector<std::filesystem::path> raicesCandidatas(
    const std::string& exeDir = std::string()) {
    namespace fs = std::filesystem;
    std::vector<fs::path> raices;
    auto agregar = [&raices](const fs::path& p) {
        if (p.empty()) return;
        for (const auto& r : raices) {
            if (r == p) return;
        }
        raices.push_back(p);
    };

    if (!exeDir.empty()) {
        agregar(fs::path(exeDir) / "kotlin");
        agregar(fs::path(exeDir) / "FunshiEngine-DATA" / "Toolchains" / "kotlin" / "kotlinc");
        agregar(fs::path(exeDir) / "FunshiEngine-DATA" / "Toolchains" / "kotlin");
    }
    if (const char* dataDir = std::getenv("FUNSHI_DATA_DIR")) {
        if (*dataDir) {
            agregar(fs::path(dataDir) / "Toolchains" / "kotlin" / "kotlinc");
            agregar(fs::path(dataDir) / "Toolchains" / "kotlin");
        }
    }
    if (const char* home = std::getenv("KOTLIN_HOME")) {
        if (*home) agregar(fs::path(home));
    }
#if defined(_WIN32)
    if (const char* profile = std::getenv("USERPROFILE")) {
        if (*profile) {
            agregar(fs::path(profile) / "scoop" / "apps" / "kotlin" / "current");
            agregar(fs::path(profile) / ".sdkman" / "candidates" / "kotlin" / "current");
        }
    }
    agregar("C:/Program Files/Kotlin/kotlinc");
    agregar("C:/ProgramData/chocolatey/lib/kotlinc/tools/kotlinc");
#else
    if (const char* home = std::getenv("HOME")) {
        if (*home) {
            agregar(fs::path(home) / ".sdkman" / "candidates" / "kotlin" / "current");
        }
    }
    agregar("/usr/share/kotlin");
    agregar("/snap/kotlin/current");
    agregar("/opt/kotlin");
    agregar("/opt/homebrew/opt/kotlin");
    agregar("/usr/local/opt/kotlin");
#endif
    return raices;
}

inline Herramientas detectar(const std::string& exeDir = std::string()) {
    namespace fs = std::filesystem;
    Herramientas h;
    std::error_code ec;

    if (const char* envKotlinc = std::getenv("FUNSHI_KOTLINC")) {
        if (*envKotlinc) {
            h.kotlinc = envKotlinc;
            const fs::path r = raizDesdeKotlinc(envKotlinc);
            h.raiz = r.string();
            const fs::path jar = stdlibEnRaiz(r);
            if (!jar.empty()) h.stdlibJar = jar.string();
        }
    }

    if (h.kotlinc.empty()) {
        for (const fs::path& raiz : raicesCandidatas(exeDir)) {
            const fs::path exe = kotlincEnRaiz(raiz);
            if (!exe.empty()) {
                h.kotlinc = exe.string();
                h.raiz = raiz.string();
                const fs::path jar = stdlibEnRaiz(raiz);
                if (!jar.empty()) h.stdlibJar = jar.string();
                break;
            }
        }
    }

    // Buscar tambien en PATH (resolviendo symlinks para hallar lib/kotlin-stdlib.jar).
    if (h.kotlinc.empty()) {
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
                if (seg.empty()) continue;
#if defined(_WIN32)
                for (const char* nm : {"kotlinc.bat", "kotlinc.exe", "kotlinc.cmd"}) {
                    const fs::path cand = fs::path(seg) / nm;
                    if (fs::is_regular_file(cand, ec)) {
                        h.kotlinc = cand.string();
                        const fs::path r = raizDesdeKotlinc(cand);
                        h.raiz = r.string();
                        const fs::path jar = stdlibEnRaiz(r);
                        if (!jar.empty()) h.stdlibJar = jar.string();
                        break;
                    }
                }
#else
                const fs::path cand = fs::path(seg) / "kotlinc";
                if (fs::is_regular_file(cand, ec)) {
                    h.kotlinc = cand.string();
                    const fs::path r = raizDesdeKotlinc(cand);
                    h.raiz = r.string();
                    const fs::path jar = stdlibEnRaiz(r);
                    if (!jar.empty()) h.stdlibJar = jar.string();
                    break;
                }
#endif
                if (!h.kotlinc.empty()) break;
            }
        }
    }

    if (const char* envStdlib = std::getenv("FUNSHI_KOTLIN_STDLIB")) {
        if (*envStdlib && fs::is_regular_file(envStdlib, ec)) {
            h.stdlibJar = envStdlib;
        }
    }
    return h;
}

inline bool compiladorEjecutable(const std::string& kotlinc) {
    if (kotlinc.empty()) return false;
    std::error_code ec;
    if (std::filesystem::path(kotlinc).filename().string() == kotlinc)
        return true;
    return std::filesystem::is_regular_file(kotlinc, ec);
}

}  // namespace ResolucionKotlin

#endif  // RESOLUCION_KOTLIN_H
