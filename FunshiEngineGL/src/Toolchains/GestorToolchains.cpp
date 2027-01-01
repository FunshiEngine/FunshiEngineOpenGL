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
#include "GestorToolchains.h"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>

#if defined(_WIN32)
#include <process.h>
#else
#include <unistd.h>
#endif

#include "../Behaviour/Backends/ResolucionKotlin.h"
#include "../Behaviour/Backends/ResolucionRust.h"
#include "../Configuracion/ProjectPaths.h"
#include "../Exportador/ExportadorAndroid.h"
#include "../FileManager/Procesos/Proceso.h"

namespace fs = std::filesystem;

namespace {

constexpr std::size_t kMaxLineasLog = 200;

long pidActualToolchains() noexcept {
#if defined(_WIN32)
    return static_cast<long>(_getpid());
#else
    return static_cast<long>(getpid());
#endif
}

std::string buscarEjecutableEnPath(const std::vector<const char*>& nombres) {
    const char* pathEnv = std::getenv("PATH");
    if (!pathEnv) return {};
    const char sep =
#if defined(_WIN32)
        ';';
#else
        ':';
#endif
    std::stringstream ss(pathEnv);
    std::string seg;
    std::error_code ec;
    while (std::getline(ss, seg, sep)) {
        if (seg.empty()) continue;
        for (const char* nm : nombres) {
            const fs::path cand = fs::path(seg) / nm;
            if (fs::is_regular_file(cand, ec)) return cand.string();
        }
    }
    return {};
}

std::string buscarBinarioRecursivo(const fs::path& raiz,
                                   const std::vector<const char*>& nombres,
                                   int maxProfundidad = 3) {
    std::error_code ec;
    if (!fs::is_directory(raiz, ec)) return {};
    for (const char* nm : nombres) {
        if (fs::is_regular_file(raiz / nm, ec)) return (raiz / nm).string();
        if (fs::is_regular_file(raiz / "bin" / nm, ec))
            return (raiz / "bin" / nm).string();
    }
    if (maxProfundidad <= 0) return {};
    for (const auto& entry : fs::directory_iterator(raiz, ec)) {
        if (!entry.is_directory(ec)) continue;
        std::string hallado =
            buscarBinarioRecursivo(entry.path(), nombres, maxProfundidad - 1);
        if (!hallado.empty()) return hallado;
    }
    return {};
}

std::string leerTextoArchivo(const fs::path& p) {
    std::ifstream f(p);
    if (!f.is_open()) return {};
    return std::string((std::istreambuf_iterator<char>(f)),
                       std::istreambuf_iterator<char>());
}

EstadoToolchain resumirEstado(const std::vector<SubDependenciaToolchain>& subs) {
    int reqTotal = 0;
    int reqOk = 0;
    for (const auto& s : subs) {
        if (!s.requerida) continue;
        ++reqTotal;
        if (s.instalada) ++reqOk;
    }
    if (reqTotal == 0 || reqOk == reqTotal) return EstadoToolchain::Listo;
    if (reqOk == 0) return EstadoToolchain::NoInstalado;
    return EstadoToolchain::Incompleto;
}

bool tieneImagenSistemaAndroid34(const std::string& sdk) {
    if (sdk.empty()) return false;
    std::error_code ec;
    const fs::path imgDir =
        fs::path(sdk) / "system-images" / "android-34" / "google_apis" / "x86_64";
    return fs::is_regular_file(imgDir / "source.properties", ec) ||
           fs::is_regular_file(imgDir / "package.xml", ec);
}

std::string buscarAndroidSdk(const fs::path& tcRoot) {
    std::error_code ec;
    const fs::path gestionado = tcRoot / "android";
    if (fs::is_directory(gestionado, ec) &&
        (fs::is_directory(gestionado / "platforms", ec) ||
         fs::is_directory(gestionado / "cmdline-tools", ec) ||
         fs::is_directory(gestionado / "platform-tools", ec))) {
        return gestionado.string();
    }
    const EntornoAndroid env = ExportadorAndroid::detectarEntorno();
    return env.sdkRoot;
}

std::string buscarNdkEn(const fs::path& sdk) {
    std::error_code ec;
    const fs::path ndkDir = sdk / "ndk";
    if (!fs::is_directory(ndkDir, ec)) return {};
    std::vector<fs::path> versiones;
    for (const auto& entry : fs::directory_iterator(ndkDir, ec)) {
        if (entry.is_directory(ec)) versiones.push_back(entry.path());
    }
    if (versiones.empty()) return {};
    std::sort(versiones.begin(), versiones.end());
    return versiones.back().string();
}

std::string buscarJdk(const fs::path& tcRoot) {
#if defined(_WIN32)
    const std::vector<const char*> nombres = {"javac.exe"};
#else
    const std::vector<const char*> nombres = {"javac"};
#endif
    if (std::string g = buscarBinarioRecursivo(tcRoot / "jdk", nombres, 2); !g.empty())
        return g;
    if (const char* jh = std::getenv("JAVA_HOME")) {
        if (*jh) {
            if (std::string e = buscarBinarioRecursivo(jh, nombres, 1); !e.empty())
                return e;
        }
    }
    return buscarEjecutableEnPath(nombres);
}

std::string buscarGradle(const fs::path& tcRoot) {
#if defined(_WIN32)
    const std::vector<const char*> nombres = {"gradle.bat", "gradle.cmd", "gradle.exe"};
#else
    const std::vector<const char*> nombres = {"gradle"};
#endif
    if (std::string g = buscarBinarioRecursivo(tcRoot / "gradle", nombres, 2); !g.empty())
        return g;
    return buscarEjecutableEnPath(nombres);
}

}  // namespace

GestorToolchains::GestorToolchains()
    : GestorToolchains(ProjectPaths::directorioToolchains()) {}

GestorToolchains::GestorToolchains(std::string raizToolchains)
    : raizToolchains_(std::move(raizToolchains)) {
    for (std::size_t i = 0; i < kCantidadToolchains; ++i) {
        slots_[i].estado.objetivo = static_cast<IdToolchain>(i);
    }
}

GestorToolchains::~GestorToolchains() {
    cancelarTarea();
    unirTodosLosHilos();
}

GestorToolchains& GestorToolchains::global() {
    static GestorToolchains instancia;
    return instancia;
}

std::size_t GestorToolchains::indiceDe(IdToolchain id) noexcept {
    const std::size_t idx = static_cast<std::size_t>(id);
    return (idx < kCantidadToolchains) ? idx : 0;
}

void GestorToolchains::unirHilo(IdToolchain id) {
    std::thread hiloAUnir;
    {
        std::lock_guard<std::mutex> lock(mutexTareas_);
        const std::size_t idx = indiceDe(id);
        if (slots_[idx].hilo.joinable()) {
            hiloAUnir = std::move(slots_[idx].hilo);
        }
    }
    if (hiloAUnir.joinable()) {
        hiloAUnir.join();
    }
}

void GestorToolchains::unirTodosLosHilos() {
    std::vector<std::thread> hilos;
    {
        std::lock_guard<std::mutex> lock(mutexTareas_);
        for (auto& slot : slots_) {
            if (slot.hilo.joinable()) {
                hilos.push_back(std::move(slot.hilo));
            }
        }
    }
    for (auto& h : hilos) {
        if (h.joinable()) h.join();
    }
}

bool GestorToolchains::cancelado(IdToolchain id) const {
    return slots_[indiceDe(id)].cancelar.load(std::memory_order_acquire);
}

void GestorToolchains::registrarLog(IdToolchain id, const std::string& linea) {
    std::lock_guard<std::mutex> lock(mutexTareas_);
    auto& log = slots_[indiceDe(id)].estado.logLineas;
    log.push_back(linea);
    if (log.size() > kMaxLineasLog) {
        log.erase(log.begin());
    }
}

void GestorToolchains::registrarLogArchivo(IdToolchain id,
                                           const std::string& logPath,
                                           const std::string& linea) {
    registrarLog(id, linea);
    if (logPath.empty()) return;
    std::error_code ec;
    fs::create_directories(fs::path(logPath).parent_path(), ec);
    std::ofstream f(logPath, std::ios::out | std::ios::app);
    if (f.is_open()) {
        f << linea << '\n';
    }
}

void GestorToolchains::iniciarArchivoLog(const std::string& logPath,
                                         IdToolchain id,
                                         bool actualizar) {
    if (logPath.empty()) return;
    std::error_code ec;
    fs::create_directories(fs::path(logPath).parent_path(), ec);
    const auto ahora = std::chrono::system_clock::now();
    const std::time_t tt = std::chrono::system_clock::to_time_t(ahora);
    std::tm tmLocal{};
#if defined(_WIN32)
    localtime_s(&tmLocal, &tt);
#else
    localtime_r(&tt, &tmLocal);
#endif
    std::ostringstream ts;
    ts << std::put_time(&tmLocal, "%Y-%m-%d %H:%M:%S");
    std::ofstream f(logPath, std::ios::out | std::ios::app);
    if (f.is_open()) {
        f << "\n============================================================\n"
          << "[" << ts.str() << "] "
          << (actualizar ? "Actualizacion" : "Descarga/Instalacion")
          << " de toolchain: " << claveDeToolchain(id) << "\n"
          << "============================================================\n";
    }
}

std::string GestorToolchains::rutaLogDe(IdToolchain id) const {
    return (fs::path(raizToolchains_) / "logs" /
            (std::string("descarga_") + claveDeToolchain(id) + ".log"))
        .string();
}

std::string GestorToolchains::leerLogDe(IdToolchain id,
                                        std::size_t maxBytes) const {
    const std::string ruta = rutaLogDe(id);
    std::ifstream f(ruta, std::ios::binary);
    if (!f.is_open()) return {};
    f.seekg(0, std::ios::end);
    const std::streamoff tam = f.tellg();
    if (tam <= 0) return {};
    std::streamoff inicio = 0;
    if (static_cast<std::size_t>(tam) > maxBytes) {
        inicio = tam - static_cast<std::streamoff>(maxBytes);
    }
    f.seekg(inicio, std::ios::beg);
    std::string contenido(static_cast<std::size_t>(tam - inicio), '\0');
    f.read(contenido.data(), static_cast<std::streamsize>(contenido.size()));
    return contenido;
}

bool GestorToolchains::limpiarLogDe(IdToolchain id) const {
    std::error_code ec;
    const fs::path p(rutaLogDe(id));
    if (!fs::exists(p, ec)) return true;
    std::ofstream f(p, std::ios::out | std::ios::trunc);
    return f.good();
}

std::uint64_t GestorToolchains::espacioRequeridoMB(IdToolchain id) noexcept {
    return espacioRequeridoMBDeToolchain(id);
}

std::uint64_t GestorToolchains::espacioRequeridoParaInstalacionMB(
    IdToolchain id, bool actualizar) const {
    std::error_code ec;
    const fs::path tcRoot(raizToolchains_);

    switch (id) {
        case IdToolchain::AndroidExport: {
            if (actualizar) return 1500;
            std::uint64_t total = 0;
            if (buscarJdk(tcRoot).empty()) total += 600;
            if (rutaSdkManager().empty()) total += 250;
            const std::string sdk = buscarAndroidSdk(tcRoot);
            const bool tienePlatform34 =
                !sdk.empty() &&
                fs::is_directory(fs::path(sdk) / "platforms" / "android-34", ec);
            const bool tieneNdk = !sdk.empty() && !buscarNdkEn(sdk).empty();
            if (!tienePlatform34 || !tieneNdk) total += 3300;
            if (buscarGradle(tcRoot).empty()) total += 350;
            return total;
        }
        case IdToolchain::AndroidEmulator: {
            std::uint64_t total = 0;
            if (rutaSdkManager().empty()) {
                total += espacioRequeridoParaInstalacionMB(IdToolchain::AndroidExport, false);
            }
            const std::string sdk = buscarAndroidSdk(tcRoot);
            if (!tieneImagenSistemaAndroid34(sdk)) {
                total += 5500;
            } else if (actualizar) {
                total += 1500;
            } else if (rutaEmulator().empty()) {
                total += 1000;
            }
            return total;
        }
        case IdToolchain::ScriptingJava:
            return 600;
        case IdToolchain::ScriptingKotlin:
            return 300;
        case IdToolchain::ScriptingRust:
            return actualizar ? 800 : 1500;
        case IdToolchain::Scrcpy:
            return 80;
        case IdToolchain::EscritorioNativo:
        case IdToolchain::Total:
            return 0;
    }
    return 0;
}

std::uint64_t GestorToolchains::espacioLibreMB() const {
    const ResultadoEspacioDisco res = verificarEspacioEnRuta(raizToolchains_, 0);
    return res.verificado ? res.disponibleMB : 0;
}

ResultadoEspacioDisco GestorToolchains::verificarEspacioEnRuta(
    const std::string& ruta, std::uint64_t requeridoMB) {
    ResultadoEspacioDisco res;
    res.requeridoMB = requeridoMB;

    std::error_code ec;
    fs::path objetivo = ruta.empty() ? fs::current_path(ec) : fs::path(ruta);
    while (!objetivo.empty() && !fs::exists(objetivo, ec)) {
        const fs::path padre = objetivo.parent_path();
        if (padre == objetivo) break;
        objetivo = padre;
    }
    if (objetivo.empty() || !fs::exists(objetivo, ec)) {
        objetivo = fs::current_path(ec);
    }
    res.rutaConsultada = objetivo.string();

    const fs::space_info info = fs::space(objetivo, ec);
    if (ec || info.available == static_cast<std::uintmax_t>(-1)) {
        res.verificado = false;
        res.suficiente = true;
        res.mensaje = "No se pudo consultar el espacio libre en disco para: " +
                      res.rutaConsultada;
        return res;
    }

    constexpr std::uint64_t kBytesPorMB = 1024ULL * 1024ULL;
    res.verificado = true;
    res.disponibleMB = static_cast<std::uint64_t>(info.available / kBytesPorMB);
    res.suficiente = (res.disponibleMB >= requeridoMB);
    if (!res.suficiente) {
        res.mensaje = "Espacio insuficiente en disco en " + res.rutaConsultada +
                      ": disponibles " + formatearTamanoMB(res.disponibleMB) +
                      ", requeridos al menos " + formatearTamanoMB(requeridoMB) +
                      ". Libera espacio antes de reintentar.";
    } else {
        res.mensaje = "Espacio libre verificado: " + formatearTamanoMB(res.disponibleMB) +
                      " disponibles (requeridos " + formatearTamanoMB(requeridoMB) + ").";
    }
    return res;
}

ResultadoEspacioDisco GestorToolchains::verificarEspacioPara(
    IdToolchain id, bool actualizar) const {
    const std::uint64_t requeridoPropio =
        espacioRequeridoParaInstalacionMB(id, actualizar);
    std::uint64_t reservadoOtros = 0;
    {
        std::lock_guard<std::mutex> lock(mutexTareas_);
        const std::size_t idx = indiceDe(id);
        for (std::size_t i = 0; i < kCantidadToolchains; ++i) {
            if (i != idx && slots_[i].estado.activa) {
                reservadoOtros += slots_[i].espacioReservadoMB;
            }
        }
    }
    ResultadoEspacioDisco res =
        verificarEspacioEnRuta(raizToolchains_, requeridoPropio + reservadoOtros);
    if (res.verificado && !res.suficiente && reservadoOtros > 0) {
        res.mensaje = "Espacio insuficiente en disco en " + res.rutaConsultada +
                      ": disponibles " + formatearTamanoMB(res.disponibleMB) +
                      ", requeridos " + formatearTamanoMB(requeridoPropio) +
                      " + " + formatearTamanoMB(reservadoOtros) +
                      " reservados por otras descargas activas. Espera o libera espacio.";
    }
    return res;
}

void GestorToolchains::actualizarProgreso(IdToolchain id, float p,
                                          const std::string& etapa) {
    std::lock_guard<std::mutex> lock(mutexTareas_);
    auto& st = slots_[indiceDe(id)].estado;
    st.progreso = std::clamp(p, 0.0f, 1.0f);
    st.etapa = etapa;
}

void GestorToolchains::cancelarTarea() {
    for (auto& slot : slots_) {
        slot.cancelar.store(true, std::memory_order_release);
    }
}

void GestorToolchains::cancelarTarea(IdToolchain id) {
    slots_[indiceDe(id)].cancelar.store(true, std::memory_order_release);
}

GestorToolchains::EstadoTarea GestorToolchains::estadoTarea(IdToolchain id) const {
    std::lock_guard<std::mutex> lock(mutexTareas_);
    return slots_[indiceDe(id)].estado;
}

std::vector<GestorToolchains::EstadoTarea> GestorToolchains::estadosTareas() const {
    std::lock_guard<std::mutex> lock(mutexTareas_);
    std::vector<EstadoTarea> res;
    for (const auto& slot : slots_) {
        if (slot.estado.activa || slot.estado.terminada) {
            res.push_back(slot.estado);
        }
    }
    return res;
}

bool GestorToolchains::tieneTareaActiva(IdToolchain id) const {
    std::lock_guard<std::mutex> lock(mutexTareas_);
    return slots_[indiceDe(id)].estado.activa;
}

bool GestorToolchains::tieneAlgunaTareaActiva() const {
    std::lock_guard<std::mutex> lock(mutexTareas_);
    for (const auto& slot : slots_) {
        if (slot.estado.activa) return true;
    }
    return false;
}

std::size_t GestorToolchains::cantidadTareasActivas() const {
    std::lock_guard<std::mutex> lock(mutexTareas_);
    std::size_t n = 0;
    for (const auto& slot : slots_) {
        if (slot.estado.activa) ++n;
    }
    return n;
}

std::uint64_t GestorToolchains::espacioReservadoActivoMB() const {
    std::lock_guard<std::mutex> lock(mutexTareas_);
    std::uint64_t total = 0;
    for (const auto& slot : slots_) {
        if (slot.estado.activa) total += slot.espacioReservadoMB;
    }
    return total;
}

std::string GestorToolchains::rutaAvdHome() const {
    return (fs::path(raizToolchains_) / "android" / "avd").string();
}

std::string GestorToolchains::rutaAdb() const {
    const std::string sdk = buscarAndroidSdk(raizToolchains_);
#if defined(_WIN32)
    const std::vector<const char*> nombres = {"adb.exe"};
#else
    const std::vector<const char*> nombres = {"adb"};
#endif
    std::error_code ec;
    if (!sdk.empty()) {
        const fs::path p = fs::path(sdk) / "platform-tools" / nombres[0];
        if (fs::is_regular_file(p, ec)) return p.string();
    }
    return buscarEjecutableEnPath(nombres);
}

std::string GestorToolchains::rutaEmulator() const {
    const std::string sdk = buscarAndroidSdk(raizToolchains_);
#if defined(_WIN32)
    const std::vector<const char*> nombres = {"emulator.exe"};
#else
    const std::vector<const char*> nombres = {"emulator"};
#endif
    std::error_code ec;
    if (!sdk.empty()) {
        const fs::path p = fs::path(sdk) / "emulator" / nombres[0];
        if (fs::is_regular_file(p, ec)) return p.string();
    }
    return buscarEjecutableEnPath(nombres);
}

std::string GestorToolchains::rutaSdkManager() const {
    const std::string sdk = buscarAndroidSdk(raizToolchains_);
#if defined(_WIN32)
    const std::vector<const char*> nombres = {"sdkmanager.bat", "sdkmanager.exe"};
#else
    const std::vector<const char*> nombres = {"sdkmanager"};
#endif
    if (!sdk.empty()) {
        if (std::string p = buscarBinarioRecursivo(fs::path(sdk) / "cmdline-tools", nombres, 3);
            !p.empty()) {
            return p;
        }
    }
    return buscarEjecutableEnPath(nombres);
}

std::string GestorToolchains::rutaAvdManager() const {
    const std::string sdk = buscarAndroidSdk(raizToolchains_);
#if defined(_WIN32)
    const std::vector<const char*> nombres = {"avdmanager.bat", "avdmanager.exe"};
#else
    const std::vector<const char*> nombres = {"avdmanager"};
#endif
    if (!sdk.empty()) {
        if (std::string p = buscarBinarioRecursivo(fs::path(sdk) / "cmdline-tools", nombres, 3);
            !p.empty()) {
            return p;
        }
    }
    return buscarEjecutableEnPath(nombres);
}

std::string GestorToolchains::rutaScrcpy() const {
#if defined(_WIN32)
    const std::vector<const char*> nombres = {"scrcpy.exe"};
#else
    const std::vector<const char*> nombres = {"scrcpy"};
#endif
    if (std::string g = buscarBinarioRecursivo(fs::path(raizToolchains_) / "scrcpy", nombres, 2);
        !g.empty()) {
        return g;
    }
    return buscarEjecutableEnPath(nombres);
}

std::vector<EstadoSistemaToolchain> GestorToolchains::escanearTodo() const {
    return {
        escanear(IdToolchain::AndroidExport),
        escanear(IdToolchain::EscritorioNativo),
        escanear(IdToolchain::ScriptingJava),
        escanear(IdToolchain::ScriptingKotlin),
        escanear(IdToolchain::ScriptingRust),
        escanear(IdToolchain::AndroidEmulator),
        escanear(IdToolchain::Scrcpy),
    };
}

EstadoSistemaToolchain GestorToolchains::escanear(IdToolchain id) const {
    EstadoSistemaToolchain st;
    st.id = id;
    st.clave = claveDeToolchain(id);
    st.rutaLog = rutaLogDe(id);
    std::error_code ec;
    const fs::path tcRoot(raizToolchains_);

    switch (id) {
        case IdToolchain::AndroidExport: {
            st.titulo = "Android (APK / AAB - Gradle + NDK)";
            st.descripcion = "Compilacion completa de juegos Android (OpenGL ES 3.0 + GameActivity) dentro del motor.";
            st.licencia = "Android SDK / Apache-2.0";
            st.categoria = CategoriaToolchain::Exportacion;
            st.instalableEnMotor = true;
            st.actualizableEnMotor = true;

            const std::string jdk = buscarJdk(tcRoot);
            const std::string sdk = buscarAndroidSdk(tcRoot);
            const std::string sdkMgr = rutaSdkManager();
            const std::string ndk = sdk.empty() ? std::string() : buscarNdkEn(sdk);
            const std::string gradle = buscarGradle(tcRoot);
            const bool tienePlatform34 =
                !sdk.empty() && fs::is_directory(fs::path(sdk) / "platforms" / "android-34", ec);

            st.rutaBase = sdk.empty() ? (tcRoot / "android").string() : sdk;
            st.subdependencias = {
                {"JDK 17+ (javac)", !jdk.empty(), true, jdk, "Compila Java/Kotlin y Gradle"},
                {"Android Command-Line Tools", !sdkMgr.empty(), true, sdkMgr, "Gestiona paquetes SDK/NDK"},
                {"Android SDK Platform 34", tienePlatform34, true,
                 tienePlatform34 ? (fs::path(sdk) / "platforms" / "android-34").string() : "",
                 "API destino Android 14"},
                {"Android NDK (C++ nativo)", !ndk.empty(), true, ndk, "Compila motor y scripts C++"},
                {"Gradle 8.7", !gradle.empty(), true, gradle, "Empaqueta APK y AAB"},
            };
            st.estado = resumirEstado(st.subdependencias);
            st.resumen = (st.estado == EstadoToolchain::Listo)
                             ? "Listo para compilar APK y AAB directamente."
                             : "Faltan componentes para compilar APK/AAB en local.";
            break;
        }
        case IdToolchain::EscritorioNativo: {
            st.titulo = "Escritorio (Linux / Windows C++)";
            st.descripcion = "Compilacion de ejecutables nativos de escritorio y scripts C++.";
            st.licencia = "Toolchain del sistema";
            st.categoria = CategoriaToolchain::Exportacion;
            st.instalableEnMotor = false;
            st.actualizableEnMotor = false;

#if defined(_WIN32)
            const std::string cmake = buscarEjecutableEnPath({"cmake.exe"});
            const std::string cxx = buscarEjecutableEnPath({"g++.exe", "clang++.exe", "cl.exe"});
            const std::string gen = buscarEjecutableEnPath({"ninja.exe", "mingw32-make.exe"});
#else
            const std::string cmake = buscarEjecutableEnPath({"cmake"});
            const std::string cxx = buscarEjecutableEnPath({"g++", "clang++"});
            const std::string gen = buscarEjecutableEnPath({"ninja", "make"});
            const std::string mingw = buscarEjecutableEnPath({"x86_64-w64-mingw32-g++"});
#endif
            st.subdependencias = {
                {"CMake", !cmake.empty(), true, cmake, "Configura el proyecto exportado"},
                {"Compilador C++17", !cxx.empty(), true, cxx, "Compila el runtime del juego"},
                {"Ninja / Make", !gen.empty(), true, gen, "Sistema de construccion"},
            };
#if !defined(_WIN32)
            st.subdependencias.push_back(
                {"MinGW-w64 (cross Windows)", !mingw.empty(), false, mingw,
                 "Opcional: exportar .exe desde Linux"});
#endif
            st.estado = resumirEstado(st.subdependencias);
            st.resumen = (st.estado == EstadoToolchain::Listo)
                             ? "Toolchain de escritorio listo."
                             : "Instala cmake y un compilador C++17 en el sistema.";
            break;
        }
        case IdToolchain::ScriptingJava: {
            st.titulo = "Scripting Java (JDK 17)";
            st.descripcion = "Compila y ejecuta scripts .java en JVM/ART.";
            st.licencia = "GPLv2+CPE (Temurin)";
            st.categoria = CategoriaToolchain::Scripting;
            st.instalableEnMotor = true;
            st.actualizableEnMotor = true;

            const std::string jdk = buscarJdk(tcRoot);
            st.rutaBase = jdk.empty() ? (tcRoot / "jdk").string() : jdk;
            st.subdependencias = {
                {"JDK (javac + JVM)", !jdk.empty(), true, jdk, "Requerido para scripts .java y .kt"},
            };
            st.estado = resumirEstado(st.subdependencias);
            st.resumen = !jdk.empty() ? "JDK disponible." : "JDK no encontrado.";
            break;
        }
        case IdToolchain::ScriptingKotlin: {
            st.titulo = "Scripting y UI en Kotlin (kotlinc)";
            st.descripcion = "Compila scripts .kt y capas declarativas InterfazKotlin.";
            st.licencia = "Apache-2.0";
            st.categoria = CategoriaToolchain::Scripting;
            st.instalableEnMotor = true;
            st.actualizableEnMotor = true;

#if defined(_WIN32)
            const std::vector<const char*> nombresKt = {"kotlinc.bat", "kotlinc.exe", "kotlinc.cmd"};
#else
            const std::vector<const char*> nombresKt = {"kotlinc"};
#endif
            std::string kotlinc = buscarBinarioRecursivo(tcRoot / "kotlin", nombresKt, 2);
            std::string stdlib;
            if (!kotlinc.empty()) {
                const fs::path raizKt = ResolucionKotlin::raizDesdeKotlinc(kotlinc);
                stdlib = ResolucionKotlin::stdlibEnRaiz(raizKt).string();
            } else {
                const auto det = ResolucionKotlin::detectar(ProjectPaths::directorioEjecutable());
                kotlinc = det.kotlinc;
                stdlib = det.stdlibJar;
            }
            st.rutaBase = kotlinc.empty() ? (tcRoot / "kotlin").string() : kotlinc;
            st.subdependencias = {
                {"kotlinc", !kotlinc.empty(), true, kotlinc, "Compilador Kotlin"},
                {"kotlin-stdlib.jar", !stdlib.empty(), true, stdlib, "Biblioteca estandar JVM"},
            };
            st.estado = resumirEstado(st.subdependencias);
            st.resumen = (st.estado == EstadoToolchain::Listo)
                             ? "Kotlin listo para scripts e InterfazKotlin."
                             : "Kotlin no instalado.";
            break;
        }
        case IdToolchain::ScriptingRust: {
            st.titulo = "Scripting Rust (rustc)";
            st.descripcion = "Compila scripts .rs a bibliotecas nativas cdylib sobre ABI C.";
            st.licencia = "MIT / Apache-2.0";
            st.categoria = CategoriaToolchain::Scripting;
            st.instalableEnMotor = true;
            st.actualizableEnMotor = true;

            const auto det = ResolucionRust::detectar();
            st.rutaBase = det.rustc;
            st.subdependencias = {
                {"rustc", !det.rustc.empty(), true, det.rustc, "Compilador Rust"},
                {"cargo", !det.cargo.empty(), false, det.cargo, "Gestor de paquetes Rust (opcional)"},
            };
            st.estado = resumirEstado(st.subdependencias);
            st.resumen = (st.estado == EstadoToolchain::Listo)
                             ? "Rust listo para scripts .rs."
                             : "rustc no encontrado (instalable via rustup).";
            break;
        }
        case IdToolchain::AndroidEmulator: {
            st.titulo = "Android Emulator + AVD (Pruebas en telefono virtual)";
            st.descripcion = "Ejecuta un telefono Android API 34 real para probar tus APK sin dispositivo fisico.";
            st.licencia = "Android SDK / Apache-2.0";
            st.categoria = CategoriaToolchain::PruebasYEntorno;
            st.instalableEnMotor = true;
            st.actualizableEnMotor = true;

            const std::string sdk = buscarAndroidSdk(tcRoot);
            const std::string adb = rutaAdb();
            const std::string emu = rutaEmulator();
            const bool tieneImagen = tieneImagenSistemaAndroid34(sdk);
            const bool tieneAvd =
                fs::exists(fs::path(rutaAvdHome()) / (std::string(kNombreAvdPorDefecto) + ".ini"),
                           ec);

            st.rutaBase = sdk.empty() ? (tcRoot / "android").string() : sdk;
            st.subdependencias = {
                {"adb (platform-tools)", !adb.empty(), true, adb, "Instala y lanza APK en dispositivos"},
                {"Android Emulator", !emu.empty(), true, emu, "Motor de emulacion Android"},
                {"Imagen sistema API 34 (x86_64)", tieneImagen, true,
                 tieneImagen ? (fs::path(sdk) / "system-images" / "android-34").string() : "",
                 "SO Android para el telefono virtual"},
                {"Dispositivo virtual FunshiPhone_API34", tieneAvd, false,
                 tieneAvd ? rutaAvdHome() : "", "Se crea automaticamente al instalar o lanzar"},
            };
            st.estado = resumirEstado(st.subdependencias);
            st.resumen = (st.estado == EstadoToolchain::Listo)
                             ? "Emulador Android listo para iniciar."
                             : "Instala el emulador e imagen Android API 34.";
            break;
        }
        case IdToolchain::Scrcpy: {
            st.titulo = "scrcpy (Genymobile - Espejo de telefono real)";
            st.descripcion = "Visualiza y controla un telefono Android conectado por USB/Wi-Fi en tiempo real.";
            st.licencia = "Apache-2.0";
            st.categoria = CategoriaToolchain::PruebasYEntorno;
            st.instalableEnMotor = true;
            st.actualizableEnMotor = true;

            const std::string scrcpy = rutaScrcpy();
            const std::string adb = rutaAdb();
            st.rutaBase = scrcpy.empty() ? (tcRoot / "scrcpy").string() : scrcpy;
            st.subdependencias = {
                {"scrcpy (Genymobile/scrcpy)", !scrcpy.empty(), true, scrcpy,
                 "Binario portable Apache-2.0"},
                {"adb", !adb.empty(), false, adb,
                 "Incluido con scrcpy o Android platform-tools"},
            };
            st.estado = resumirEstado(st.subdependencias);
            st.resumen = (st.estado == EstadoToolchain::Listo)
                             ? "scrcpy listo para espejar dispositivos Android."
                             : "Descarga scrcpy (Apache-2.0) en 1 clic.";
            break;
        }
        case IdToolchain::Total:
            break;
    }
    st.espacioRequeridoMB =
        st.instalableEnMotor
            ? espacioRequeridoParaInstalacionMB(id, st.estado == EstadoToolchain::Listo)
            : 0;
    return st;
}

std::vector<DispositivoAndroid> GestorToolchains::parsearSalidaAdbDevices(
    const std::string& salida) {
    std::vector<DispositivoAndroid> dispositivos;
    std::istringstream iss(salida);
    std::string linea;
    while (std::getline(iss, linea)) {
        if (!linea.empty() && linea.back() == '\r') linea.pop_back();
        if (linea.empty() || linea.rfind("List of devices", 0) == 0 ||
            linea[0] == '*') {
            continue;
        }
        std::istringstream ls(linea);
        DispositivoAndroid d;
        if (!(ls >> d.serial >> d.estadoAdb)) continue;
        d.esEmulador = (d.serial.rfind("emulator-", 0) == 0);
        std::string token;
        while (ls >> token) {
            if (token.rfind("model:", 0) == 0) {
                d.modelo = token.substr(6);
            }
        }
        if (d.modelo.empty()) {
            d.modelo = d.esEmulador ? "Emulador Android" : d.serial;
        }
        dispositivos.push_back(std::move(d));
    }
    return dispositivos;
}

std::vector<DispositivoAndroid> GestorToolchains::listarDispositivosAdb() const {
    const std::string adb = rutaAdb();
    if (adb.empty()) return {};
    std::error_code ec;
    const fs::path logDir = fs::path(raizToolchains_) / "logs";
    fs::create_directories(logDir, ec);
    // Temporal propio de cada consulta (proceso y secuencia): la exportacion y
    // la ventana de toolchains pueden listar a la vez desde hilos distintos, y
    // otro editor puede compartir la misma carpeta de toolchains. Se borra al
    // terminar de leerlo.
    static std::atomic<std::uint64_t> secuenciaConsulta{1};
    const fs::path tmpOut =
        logDir / ("adb_devices_" + std::to_string(pidActualToolchains()) + "_" +
                  std::to_string(secuenciaConsulta.fetch_add(1, std::memory_order_relaxed)) +
                  ".log");
    std::vector<DispositivoAndroid> dispositivos;
    if (Proceso::ejecutar({adb, "devices", "-l"}, tmpOut.string()) == 0) {
        dispositivos = parsearSalidaAdbDevices(leerTextoArchivo(tmpOut));
    }
    fs::remove(tmpOut, ec);
    return dispositivos;
}

bool GestorToolchains::iniciarInstalacion(IdToolchain id, bool actualizar) {
    const std::size_t idx = indiceDe(id);
    if (static_cast<std::size_t>(id) >= kCantidadToolchains) return false;

    const std::uint64_t espacioEstimado =
        espacioRequeridoParaInstalacionMB(id, actualizar);
    std::thread hiloPrevio;
    {
        std::lock_guard<std::mutex> lock(mutexTareas_);
        if (slots_[idx].estado.activa) return false;
        if (slots_[idx].hilo.joinable()) {
            hiloPrevio = std::move(slots_[idx].hilo);
        }
        slots_[idx].cancelar.store(false, std::memory_order_release);
        slots_[idx].espacioReservadoMB = espacioEstimado;
        slots_[idx].estado = EstadoTarea{};
        slots_[idx].estado.activa = true;
        slots_[idx].estado.objetivo = id;
        slots_[idx].estado.etapa =
            actualizar ? "Actualizando dependencias..." : "Iniciando instalacion...";
    }
    if (hiloPrevio.joinable()) {
        hiloPrevio.join();
    }

    std::thread nuevoHilo([this, id, idx, actualizar]() {
        const std::string logPath = rutaLogDe(id);
        iniciarArchivoLog(logPath, id, actualizar);
        std::string err;
        const bool ok = ejecutarReceta(id, actualizar, err);
        if (ok) {
            registrarLogArchivo(id, logPath, "[OK] Operacion completada correctamente.");
        } else {
            registrarLogArchivo(id, logPath,
                                "[ERROR] " + (err.empty() ? "Fallo desconocido." : err));
        }
        std::lock_guard<std::mutex> lock(mutexTareas_);
        auto& slot = slots_[idx];
        slot.espacioReservadoMB = 0;
        slot.estado.activa = false;
        slot.estado.terminada = true;
        slot.estado.exito = ok;
        slot.estado.progreso = ok ? 1.0f : slot.estado.progreso;
        slot.estado.mensajeFinal =
            ok ? "Operacion completada correctamente."
               : (err.empty() ? "La instalacion no pudo completarse." : err);
    });

    {
        std::lock_guard<std::mutex> lock(mutexTareas_);
        slots_[idx].hilo = std::move(nuevoHilo);
    }
    return true;
}

bool GestorToolchains::instalarSincronico(IdToolchain id, bool actualizar,
                                          std::string& mensajeOut,
                                          std::vector<std::string>* logOut) {
    if (!iniciarInstalacion(id, actualizar)) {
        mensajeOut = std::string("Ya hay una instalacion en curso para ") +
                     claveDeToolchain(id) + ".";
        return false;
    }
    unirHilo(id);
    const EstadoTarea st = estadoTarea(id);
    mensajeOut = st.mensajeFinal;
    if (logOut) *logOut = st.logLineas;
    return st.exito;
}

bool GestorToolchains::lanzarEmulador(const std::string& avd, std::string* errorOut) {
    const std::string emu = rutaEmulator();
    if (emu.empty()) {
        if (errorOut) *errorOut = "Android Emulator no esta instalado. Instalalo desde Pruebas y Entorno.";
        return false;
    }
    const std::string sdk = buscarAndroidSdk(raizToolchains_);
    const std::string avdHome = rutaAvdHome();
    std::error_code ec;
    fs::create_directories(avdHome, ec);

    // Ajustar config.ini del AVD para no exigir 7+ GB de userdata y habilitar GPU.
    const fs::path avdConfig = fs::path(avdHome) / (avd + ".avd") / "config.ini";
    if (fs::is_regular_file(avdConfig, ec)) {
        std::ifstream in(avdConfig);
        std::vector<std::string> lineas;
        std::string l;
        bool tieneDataPart = false;
        bool tieneGpu = false;
        while (std::getline(in, l)) {
            if (l.rfind("disk.dataPartition.size", 0) == 0) {
                lineas.push_back("disk.dataPartition.size = 2048M");
                tieneDataPart = true;
            } else if (l.rfind("hw.gpu.enabled", 0) == 0) {
                lineas.push_back("hw.gpu.enabled = yes");
                tieneGpu = true;
            } else {
                lineas.push_back(l);
            }
        }
        in.close();
        if (!tieneDataPart) lineas.push_back("disk.dataPartition.size = 2048M");
        if (!tieneGpu) lineas.push_back("hw.gpu.enabled = yes");
        std::ofstream out(avdConfig, std::ios::trunc);
        for (const auto& line : lineas) out << line << '\n';
    }

    const std::string logPath = (fs::path(raizToolchains_) / "logs" / "emulator.log").string();
    fs::create_directories(fs::path(logPath).parent_path(), ec);

    std::thread([emu, avd, sdk, avdHome, logPath]() {
        std::vector<std::pair<std::string, std::string>> env = {
            {"ANDROID_HOME", sdk},
            {"ANDROID_SDK_ROOT", sdk},
            {"ANDROID_AVD_HOME", avdHome},
        };
        Proceso::ejecutar({emu, "-avd", avd, "-gpu", "auto", "-no-metrics"},
                          logPath, {}, env, true);
    }).detach();
    return true;
}

bool GestorToolchains::lanzarScrcpy(const std::string& serial, std::string* errorOut) {
    const std::string scrcpy = rutaScrcpy();
    if (scrcpy.empty()) {
        if (errorOut) *errorOut = "scrcpy no esta instalado. Instalalo desde Pruebas y Entorno.";
        return false;
    }
    const std::string adb = rutaAdb();
    std::error_code ec;
    const std::string logPath = (fs::path(raizToolchains_) / "logs" / "scrcpy.log").string();
    fs::create_directories(fs::path(logPath).parent_path(), ec);

    std::vector<std::string> argv = {scrcpy, "--window-title", "FunshiEngine - Telefono"};
    if (!serial.empty()) {
        argv.push_back("-s");
        argv.push_back(serial);
    }
    std::vector<std::pair<std::string, std::string>> env;
    if (!adb.empty()) env.push_back({"ADB", adb});

    std::thread([argv, logPath, env]() {
        Proceso::ejecutar(argv, logPath, {}, env, true);
    }).detach();
    return true;
}

bool GestorToolchains::desplegarApkEnDispositivo(const std::string& rutaApk,
                                                 const std::string& packageName,
                                                 const std::string& serial,
                                                 std::string& mensajeOut) {
    const std::string adb = rutaAdb();
    if (adb.empty()) {
        mensajeOut = "adb no encontrado. Instala Android SDK / Pruebas y Entorno.";
        return false;
    }
    std::error_code ec;
    if (!fs::is_regular_file(rutaApk, ec)) {
        mensajeOut = "No se encontro el APK: " + rutaApk;
        return false;
    }
    const std::string logPath = (fs::path(raizToolchains_) / "logs" / "adb_deploy.log").string();
    fs::create_directories(fs::path(logPath).parent_path(), ec);

    std::vector<std::string> argvInst = {adb};
    if (!serial.empty()) {
        argvInst.push_back("-s");
        argvInst.push_back(serial);
    }
    argvInst.push_back("install");
    argvInst.push_back("-r");
    argvInst.push_back(rutaApk);
    if (Proceso::ejecutar(argvInst, logPath, {}, {}, true) != 0) {
        mensajeOut = "adb install fallo:\n" + leerTextoArchivo(logPath);
        return false;
    }

    if (!packageName.empty()) {
        std::vector<std::string> argvRun = {adb};
        if (!serial.empty()) {
            argvRun.push_back("-s");
            argvRun.push_back(serial);
        }
        argvRun.push_back("shell");
        argvRun.push_back("am");
        argvRun.push_back("start");
        argvRun.push_back("-n");
        argvRun.push_back(packageName + "/.MainActivity");
        Proceso::ejecutar(argvRun, logPath, {}, {}, false);
    }
    mensajeOut = "APK instalado y lanzado correctamente.";
    return true;
}
