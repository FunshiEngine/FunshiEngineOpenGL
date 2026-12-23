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
#include "GameExporterDetalle.h"
#include "ExportarEscenas.h"
#include "../Behaviour/Backends/ResolucionKotlin.h"
#include "../Herramientas/IconosGUI/RutasIconos.h"

namespace {

// La maquina donde corre el motor es Windows: el toolchain de MinGW es el
// nativo (no hace falta cruzar compilers) y el binario exportado lleva sus
// DLL al lado, no en lib/.
bool hostEsWindows() {
#ifdef _WIN32
    return true;
#else
    return false;
#endif
}

// Raiz de los fuentes del engine para el add_subdirectory del proyecto de
// exportacion: la horneada en el build (FUNSHI_ENGINE_SOURCE_DIR) y, si no
// esta o ya no existe (binario movido de maquina), subiendo desde la carpeta
// del ejecutable hasta un CMakeLists.txt con src/Runtime/main_juego.cpp.
std::string raizDelEngine() {
#ifdef FUNSHI_ENGINE_SOURCE_DIR
    {
        std::string horneada(FUNSHI_ENGINE_SOURCE_DIR);
        std::error_code ec;
        if (fs::exists(fs::path(horneada) / "CMakeLists.txt", ec)) {
            std::replace(horneada.begin(), horneada.end(), '\\', '/');
            return horneada;
        }
    }
#endif
    std::string encontrada = RaizEngine::buscar(
        ProjectPaths::directorioEjecutable(),
        [](const std::string& ruta) {
            std::error_code ec;
            return fs::exists(ruta, ec);
        });
    std::replace(encontrada.begin(), encontrada.end(), '\\', '/');
    return encontrada;
}

// Detecta si el proyecto exportado contiene archivos HTML de interfaz bajo src/.
bool proyectoUsaInterfazHtml(const std::string& nombreProyecto) {
    const std::string srcDir = EditorConfig::directorioSrc(nombreProyecto);
    std::error_code ec;
    if (!fs::is_directory(srcDir, ec) || ec) return false;
    fs::recursive_directory_iterator it(
        srcDir, fs::directory_options::skip_permission_denied, ec);
    const fs::recursive_directory_iterator fin;
    for (; !ec && it != fin; it.increment(ec)) {
        std::error_code ecTipo;
        if (!it->is_regular_file(ecTipo) || ecTipo) continue;
        std::string ext = it->path().extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        if (ext == ".html" || ext == ".htm") return true;
    }
    return false;
}

#ifdef FUNSHI_CEF
// Copia el runtime de CEF (libcef + recursos/locales) desde la carpeta del
// ejecutable del editor hacia la salida del juego exportado.
void copiarRuntimeCef(const std::string& salida) {
    const fs::path origen(ProjectPaths::directorioEjecutable());
    const fs::path destino(salida);
    std::error_code ec;
    static const char* kArchivosCef[] = {
        "libcef.so", "libcef.dll", "chrome_elf.dll",
        "libEGL.so", "libGLESv2.so", "libEGL.dll", "libGLESv2.dll",
        "libvk_swiftshader.so", "libvulkan.so.1", "vk_swiftshader_icd.json",
        "icudtl.dat", "v8_context_snapshot.bin", "snapshot_blob.bin",
        "resources.pak", "chrome_100_percent.pak", "chrome_200_percent.pak"};
    for (const char* nombre : kArchivosCef) {
        const fs::path src = origen / nombre;
        if (fs::is_regular_file(src, ec) && !ec) {
            fs::copy_file(src, destino / nombre,
                          fs::copy_options::overwrite_existing, ec);
            ec.clear();
        }
    }
    const fs::path localesOrigen = origen / "locales";
    if (fs::is_directory(localesOrigen, ec) && !ec) {
        fs::copy(localesOrigen, destino / "locales",
                 fs::copy_options::recursive |
                     fs::copy_options::overwrite_existing,
                 ec);
    }
}
#endif

// Copia un archivo solo si el destino no existe o difiere en tamano o mtime.
bool copiarArchivoIncremental(const fs::path& src, const fs::path& dst,
                              std::error_code& ec) {
    if (fs::is_regular_file(dst, ec) && !ec) {
        std::error_code ecStat;
        const auto tamSrc = fs::file_size(src, ecStat);
        const auto tamDst = fs::file_size(dst, ecStat);
        const auto tSrc = fs::last_write_time(src, ecStat);
        const auto tDst = fs::last_write_time(dst, ecStat);
        if (!ecStat && tamSrc == tamDst && tSrc == tDst) {
            return true;
        }
    }
    ec.clear();
    fs::create_directories(dst.parent_path(), ec);
    if (ec) return false;
    fs::copy_file(src, dst, fs::copy_options::overwrite_existing, ec);
    if (ec) return false;
    std::error_code ecTime;
    const auto tSrc = fs::last_write_time(src, ecTime);
    if (!ecTime) fs::last_write_time(dst, tSrc, ecTime);
    return true;
}

bool esNombreExcluidoExport(const std::string& nombre, bool omitirScriptsDir) {
    if (nombre.empty()) return true;
    if (nombre == ".git" || nombre == ".svn" || nombre == ".DS_Store") return true;
    if (nombre.rfind(".funshi-simulation-", 0) == 0) return true;
    if (omitirScriptsDir && (nombre == "Scripts" || nombre == "scripts")) return true;
    if (nombre.size() > 4 &&
        (nombre.compare(nombre.size() - 4, 4, ".tmp") == 0 ||
         nombre.compare(nombre.size() - 4, 4, ".bak") == 0)) {
        return true;
    }
    return false;
}

bool copiarArbolIncremental(const fs::path& raizSrc, const fs::path& raizDst,
                            bool omitirScriptsDir, std::string& errorOut) {
    std::error_code ec;
    if (!fs::is_directory(raizSrc, ec) || ec) return true;
    fs::create_directories(raizDst, ec);
    if (ec) {
        errorOut = ec.message();
        return false;
    }
    fs::recursive_directory_iterator it(
        raizSrc, fs::directory_options::skip_permission_denied, ec);
    const fs::recursive_directory_iterator fin;
    for (; !ec && it != fin; it.increment(ec)) {
        const fs::path rel = it->path().lexically_relative(raizSrc);
        const std::string nombre = it->path().filename().string();
        const bool esRaizNivel = !rel.has_parent_path();
        if (esNombreExcluidoExport(nombre, omitirScriptsDir && esRaizNivel)) {
            if (it->is_directory(ec)) it.disable_recursion_pending();
            ec.clear();
            continue;
        }
        const fs::path destino = raizDst / rel;
        if (it->is_directory(ec)) {
            fs::create_directories(destino, ec);
            ec.clear();
            continue;
        }
        if (it->is_regular_file(ec)) {
            if (!copiarArchivoIncremental(it->path(), destino, ec)) {
                errorOut = it->path().string() + ": " + ec.message();
                return false;
            }
        }
        ec.clear();
    }
    return true;
}

bool escribirSiCambio(const fs::path& ruta, const std::string& contenido) {
    std::error_code ec;
    if (fs::is_regular_file(ruta, ec) && !ec) {
        std::ifstream in(ruta, std::ios::binary);
        if (in) {
            std::string previo((std::istreambuf_iterator<char>(in)),
                               std::istreambuf_iterator<char>());
            if (previo == contenido) return true;
        }
    }
    std::ofstream out(ruta, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out.write(contenido.data(), static_cast<std::streamsize>(contenido.size()));
    return static_cast<bool>(out);
}

bool existeHerramientaEnPath(const char* nombre) {
    const char* pathEnv = std::getenv("PATH");
    if (!pathEnv || !*pathEnv) return false;
#ifdef _WIN32
    const char sep = ';';
#else
    const char sep = ':';
#endif
    std::string pathStr(pathEnv);
    std::size_t inicio = 0;
    std::error_code ec;
    while (inicio <= pathStr.size()) {
        const std::size_t pos = pathStr.find(sep, inicio);
        const std::string dir =
            (pos == std::string::npos) ? pathStr.substr(inicio)
                                       : pathStr.substr(inicio, pos - inicio);
        if (!dir.empty()) {
            const fs::path cand = fs::path(dir) / nombre;
            if (fs::is_regular_file(cand, ec) && !ec) return true;
#ifdef _WIN32
            const fs::path candExe = fs::path(dir) / (std::string(nombre) + ".exe");
            if (fs::is_regular_file(candExe, ec) && !ec) return true;
#endif
        }
        if (pos == std::string::npos) break;
        inicio = pos + 1;
    }
    return false;
}

std::string flagParalelismoBuild() {
    const unsigned int hilos = (std::max)(1u, std::thread::hardware_concurrency());
    return "-j" + std::to_string(hilos);
}

std::string directorioBuildPersistente(GameExporter::Plataforma plataforma,
                                       bool usaHtml, bool habilitarCef,
                                       bool usaJava) {
    const std::string plat =
        (plataforma == GameExporter::Plataforma::Windows) ? "windows" : "linux";
    const std::string clave = plat +
                              (usaHtml ? "_web" : "_noweb") +
                              (habilitarCef ? "_cef" : "_nocef") +
                              (usaJava ? "_java" : "_nojava");
    return (fs::path(ProjectPaths::directorioBase()) / "CacheExportacion" / clave)
        .string();
}

}  // namespace

// Sustituye TODAS las apariciones de `busqueda` en `texto` (marcadores del
// template de CMake).
void reemplazarTodo(std::string& texto, const std::string& busqueda,
                    const std::string& reemplazo) {
    if (busqueda.empty()) return;
    std::string::size_type pos = 0;
    while ((pos = texto.find(busqueda, pos)) != std::string::npos) {
        texto.replace(pos, busqueda.size(), reemplazo);
        pos += reemplazo.size();
    }
}

GameExporter::GameExporter(const Config& cfg) : cfg_(cfg) {
    // La disposicion del proyecto se resuelve por NOMBRE (RutasExportacion se
    // apoya en ProjectPaths). Si quien arma la configuracion solo paso la ruta,
    // el nombre es el de su carpeta; si no paso ruta pero si nombre, la ruta se
    // deduce de el. Asi ninguna de las dos se deja obligatoria.
    if (cfg_.nombreProyecto.empty() && !cfg_.proyectoOrigen.empty())
        cfg_.nombreProyecto = nombreProyectoDesdeRuta(cfg_.proyectoOrigen);
    if (cfg_.proyectoOrigen.empty())
        cfg_.proyectoOrigen = EditorConfig::directorioProyecto(cfg_.nombreProyecto);
}

GameExporter::~GameExporter() {
    if (hiloExportacion_.joinable()) {
        hiloExportacion_.join();
    } else if (enCurso_.load(std::memory_order_acquire)) {
        // La exportacion corre en el pool: se espera a que termine antes de
        // destruir el exportador (si no, la tarea usaria un objeto ya
        // destruido). Si nunca se llamo iniciar(), enCurso_ es false y no bloquea.
        std::unique_lock<std::mutex> bloqueo(mutexEstado_);
        cvEstado_.wait(bloqueo, [this] {
            return !enCurso_.load(std::memory_order_acquire);
        });
    }
}

void GameExporter::iniciar() {
    // Un exportador no puede tener dos exportaciones vivas: si la anterior
    // sigue en curso, se espera a que termine. Asignar a un std::thread que ya
    // es joinable termina el proceso.
    if (hiloExportacion_.joinable()) {
        hiloExportacion_.join();
    } else if (enCurso_.load(std::memory_order_acquire)) {
        std::unique_lock<std::mutex> bloqueo(mutexEstado_);
        cvEstado_.wait(bloqueo, [this] {
            return !enCurso_.load(std::memory_order_acquire);
        });
    }
    terminado_.store(false, std::memory_order_release);
    exito_.store(false, std::memory_order_release);
    {
        std::lock_guard<std::mutex> bloqueo(mutexEstado_);
        mensajeFinal_.clear();
        enCurso_.store(true, std::memory_order_release);
    }
    if (motorHilos_) {
        // El trabajo pesado va al pool de hilos del motor; el editor sigue
        // en su hilo y se entera por los callbacks.
        if (!motorHilos_->encolar([this] { runExportacion(); }))
            finalizar(false, "El motor de hilos no acepto la exportacion");
        return;
    }
    hiloExportacion_ = std::thread(&GameExporter::runExportacion, this);
}

bool GameExporter::haTerminado() const noexcept {
    return terminado_.load(std::memory_order_acquire);
}

std::string GameExporter::mensajeFinal() const {
    std::lock_guard<std::mutex> bloqueo(mutexEstado_);
    return mensajeFinal_;
}

void GameExporter::runExportacion() {
    try {
        runExportacionInterna();
    } catch (const std::exception& excepcion) {
        // La excepcion no puede escapar al hilo: dejaria el exportador sin
        // marcar como terminado y quien espera (el dialogo) no sabria
        // cuando acabar.
        finalizar(false, std::string("Error inesperado en la exportación: ") +
                             excepcion.what());
    } catch (...) {
        finalizar(false, "Error inesperado en la exportación");
    }
}

void GameExporter::runExportacionInterna() {
    // Traza propia de esta exportacion: la salida de la compilacion se
    // escribe ahi, para poder revisarla cuando algo salga raro.
    rutaLog_ = rutaLogExportacion();
    if (!rutaLog_.empty()) {
        std::ofstream cabecera(rutaLog_, std::ios::app);
        if (cabecera) {
            cabecera << "=== Exportacion de " << cfg_.nombreProyectoExportado
                     << " (proyecto: " << cfg_.nombreProyecto << ") ===\n";
        }
    }
    // La traza dice de que proyecto se exporta: es el dato que el dialogo
    // puede perder (o no tener) y el que hace falta para saber desde el log
    // que se exporto lo que el usuario pedia.
    log("Iniciando exportación de: " + cfg_.nombreProyectoExportado +
        " (proyecto: " + cfg_.nombreProyecto + ")");

    if (cfg_.plataforma == Plataforma::Android) {
        ConfigAndroidExportacion cfgAndroid = cfg_.android;
        if (cfgAndroid.icono.rutaIcono.empty() && !cfg_.icono.rutaIcono.empty())
            cfgAndroid.icono = cfg_.icono;
        if (!cfgAndroid.firma.habilitar && cfg_.firma.habilitar)
            cfgAndroid.firma = cfg_.firma;

        std::string errValidacion;
        if (!IconoYFirmaExportacion::validarIcono(cfgAndroid.icono, true, errValidacion)) {
            finalizar(false, errValidacion);
            return;
        }
        if (!IconoYFirmaExportacion::validarFirma(false, true, cfgAndroid.firma, errValidacion)) {
            finalizar(false, errValidacion);
            return;
        }

        std::string errAndroid;
        const std::string engineSrc = raizDelEngine();
        const bool ok = ExportadorAndroid::exportar(
            cfg_.nombreProyecto, cfg_.nombreEjecutable, cfg_.directorioSalida,
            engineSrc, cfgAndroid, rutaLog_,
            [this](const std::string& m) { log(m); },
            [this](float p, const std::string& e) { progreso(p, e); },
            errAndroid);
        if (!ok) {
            finalizar(false, errAndroid.empty() ? "Error exportando a Android"
                                                : errAndroid);
            return;
        }
        finalizar(true, "Exportación Android completada en: " +
                            cfg_.directorioSalida);
        return;
    }

    {
        std::string errValidacion;
        const bool esWin = (cfg_.plataforma == Plataforma::Windows);
        if (!IconoYFirmaExportacion::validarIcono(cfg_.icono, false, errValidacion)) {
            finalizar(false, errValidacion);
            return;
        }
        if (!IconoYFirmaExportacion::validarFirma(esWin, false, cfg_.firma, errValidacion)) {
            finalizar(false, errValidacion);
            return;
        }
    }

    progreso(0.05f, "Preparando directorio de build");

    scriptsDescubiertos_ = DescubrimientoScripts::descubrirEnProyecto(
        EditorConfig::directorioSrc(cfg_.nombreProyecto),
        EditorConfig::directorioMemory(cfg_.nombreProyecto) + "/Binarios");
    if (!scriptsDescubiertos_.empty()) {
        log("Scripts detectados en el proyecto: " +
            std::to_string(scriptsDescubiertos_.size()));
    }
    usaInterfazHtml_ = proyectoUsaInterfazHtml(cfg_.nombreProyecto);
    usaJavaOKotlin_ = std::any_of(
        scriptsDescubiertos_.begin(), scriptsDescubiertos_.end(),
        [](const ScriptDescubierto& s) {
            return s.lenguaje == "java" || s.lenguaje == "kotlin";
        });
    usaKotlin_ = std::any_of(
        scriptsDescubiertos_.begin(), scriptsDescubiertos_.end(),
        [](const ScriptDescubierto& s) { return s.lenguaje == "kotlin"; });
#ifdef FUNSHI_CEF
    const bool habilitarCef = usaInterfazHtml_;
#else
    const bool habilitarCef = false;
#endif

    // Cache de build persistente por configuracion (plataforma/webui/cef/java):
    // reutiliza libfunshi_engine.a y dependencias entre exportaciones sucesivas.
    std::string buildDir = directorioBuildPersistente(
        cfg_.plataforma, usaInterfazHtml_, habilitarCef, usaJavaOKotlin_);
    std::error_code ec;
    fs::create_directories(buildDir, ec);
    if (ec) {
        buildDir = directorioBuildTemporal();
        ec.clear();
        fs::create_directories(buildDir, ec);
    }

    if (!generarProyectoCMake(buildDir)) {
        finalizar(false, "Error generando CMake");
        return;
    }
    progreso(0.2f, "CMake generado");

    if (!compilarEngineRuntime(buildDir)) {
        finalizar(false, "Error compilando engine runtime");
        return;
    }
    progreso(0.55f, "Runtime del motor compilado");

    if (!compilarJuego(buildDir)) {
        finalizar(false, "Error compilando el juego o sus scripts C++");
        return;
    }
    progreso(0.85f, "Juego compilado");

    if (!copiarAssetsYDependencias(buildDir)) {
        finalizar(false, "Error copiando assets/dependencias");
        return;
    }
    progreso(0.95f, "Assets copiados");

    if (!empaquetarDistribucion(buildDir)) {
        finalizar(false, "Error empaquetando distribución");
        return;
    }

    finalizar(true, "Exportación completada en: " + cfg_.directorioSalida);
}

bool GameExporter::generarProyectoCMake(const std::string& buildDir) {
    // Raiz de los fuentes del engine: horneada en el build del editor; si el
    // binario no la trae (o el checkout cambio de lugar), se busca subiendo
    // desde la carpeta del ejecutable.
    const std::string engineSrc = raizDelEngine();
    if (engineSrc.empty()) {
        log("No se encontro la raiz de los fuentes del engine "
            "(CMakeLists.txt + src/main.cpp) junto al ejecutable");
        return false;
    }

    // CMakeLists.txt principal del proyecto de exportacion. El binario del
    // juego tiene su propio punto de entrada (main_juego.cpp): arranca con
    // JuegoExportado.json junto al ejecutable y no pasa por el menu.
    std::string cmakeContent = R"(
cmake_minimum_required(VERSION 3.15)
project(ExportedGame LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Sin build type la raiz del engine cae en Debug (compilacion lenta): la
# exportacion se compila en Release salvo que se pida otra cosa.
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

# Mismo CRT que el build del editor: el juego y los scripts C++ que compila en
# runtime tienen que compartir el heap (/MD), como en el propio motor.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")

# Runtime-only: la raiz del engine construye solo su libreria (sin ejecutable
# de editor ni pruebas). FUNSHI_JAVA ON incluye soporte de scripts Java via JNI; USE_ASSIMP
# queda ON porque el motor incluye AssimpMeshLoader sin guards.
set(BUILD_RUNTIME ON CACHE BOOL "" FORCE)
set(FUNSHI_JAVA @JAVA@ CACHE BOOL "" FORCE)
set(FUNSHI_WEBUI @WEBUI@ CACHE BOOL "" FORCE)
set(FUNSHI_CEF @CEF@ CACHE BOOL "" FORCE)

# Eliminacion de secciones no referenciadas en binarios exportados Release.
if(MSVC)
    add_compile_options($<$<CONFIG:Release>:/Gy>)
    add_link_options($<$<CONFIG:Release>:/OPT:REF> $<$<CONFIG:Release>:/OPT:ICF>)
else()
    add_compile_options($<$<CONFIG:Release>:-ffunction-sections> $<$<CONFIG:Release>:-fdata-sections>)
    add_link_options($<$<CONFIG:Release>:-Wl,--gc-sections>)
endif()

# Los sanitizadores (ASan/UBSan) son para el build de trabajo del motor: el
# toolchain de la exportacion (MinGW) no trae sus runtimes, asi que activarlos
# rompe el enlace del binario del juego. La exportacion se compila sin ellos.
set(ENABLE_ASAN OFF CACHE BOOL "" FORCE)

add_subdirectory("@ENGINE@" engine_build)

# El juego usa su propio punto de entrada (main_juego.cpp): NO incluye codigo
# del editor (GUIManager, MenuGUI, paneles, atajos de editor).
# JuegoExportado.json junto al binario fija proyecto y modo juego.
add_executable(@EXE@ "@ENGINE@/src/Runtime/main_juego.cpp" @WIN_RC@)
target_link_libraries(@EXE@ PRIVATE funshi_engine)
if(WIN32)
    set_target_properties(@EXE@ PROPERTIES WIN32_EXECUTABLE TRUE)
    target_link_libraries(@EXE@ PRIVATE shell32)
endif()
# El empaquetado deja las librerias de sistema en lib/ junto al binario; en
# Linux el binario las resuelve via $ORIGIN/lib (BUILD_RPATH).
set_target_properties(@EXE@ PROPERTIES BUILD_RPATH "$ORIGIN/lib")
)";
    // Icono embebido en el .exe de Windows mediante recurso .rc (windres/rc).
    std::string recursoWinRc;
    if (cfg_.plataforma == Plataforma::Windows && !cfg_.icono.rutaIcono.empty()) {
        const std::string rutaIco = buildDir + "/app_icon.ico";
        const std::string rutaRc = buildDir + "/app_icon.rc";
        std::string errIcono;
        if (!IconoYFirmaExportacion::generarArchivoIco(cfg_.icono.rutaIcono, rutaIco,
                                                       errIcono) ||
            !IconoYFirmaExportacion::generarArchivoRcIcono("app_icon.ico", rutaRc,
                                                           errIcono)) {
            log("Error preparando el icono Windows: " + errIcono);
            return false;
        }
        recursoWinRc = "\"app_icon.rc\"";
        log("Icono Windows preparado (app_icon.ico + app_icon.rc)");
    }

    const bool usaHtml = usaInterfazHtml_;
#ifdef FUNSHI_CEF
    const bool habilitarCef = usaHtml;
#else
    const bool habilitarCef = false;
#endif
    reemplazarTodo(cmakeContent, "@ENGINE@", engineSrc);
    reemplazarTodo(cmakeContent, "@EXE@", cfg_.nombreEjecutable);
    reemplazarTodo(cmakeContent, "@WIN_RC@", recursoWinRc);
    reemplazarTodo(cmakeContent, "@JAVA@", usaJavaOKotlin_ ? "ON" : "OFF");
    reemplazarTodo(cmakeContent, "@WEBUI@", usaHtml ? "ON" : "OFF");
    reemplazarTodo(cmakeContent, "@CEF@", habilitarCef ? "ON" : "OFF");

    std::string dirSrcProyectoNorm =
        EditorConfig::directorioSrc(cfg_.nombreProyecto);
    std::replace(dirSrcProyectoNorm.begin(), dirSrcProyectoNorm.end(), '\\', '/');
    cmakeContent += DescubrimientoScripts::generarBloqueCMakeScriptsCpp(
        scriptsDescubiertos_, engineSrc, dirSrcProyectoNorm,
        cfg_.plataforma == Plataforma::Windows);

    // Guardar CMakeLists.txt solo si cambio para no invalidar compilaciones
    // incrementales en el directorio de cache persistente.
    if (!escribirSiCambio(fs::path(buildDir) / "CMakeLists.txt", cmakeContent)) {
        return false;
    }

    // Cross-compile a Windows: el toolchain va en un archivo aparte que se
    // pasa con -DCMAKE_TOOLCHAIN_FILE en el configure. Declarar
    // CMAKE_SYSTEM_NAME dentro del CMakeLists (como hacia antes este
    // exportador) llega despues de project() y CMake no entra en modo cross.
    // Solo cuando la maquina NO es Windows: aqui el toolchain de MinGW ya es
    // el nativo y el archivo de toolchain (que busca el compilador cruzado
    // x86_64-w64-mingw32) no estaria disponible.
    if (cfg_.plataforma == Plataforma::Windows && !hostEsWindows()) {
        static const char* kToolchain = R"(
set(CMAKE_SYSTEM_NAME Windows)
set(CMAKE_SYSTEM_PROCESSOR x86_64)
set(CMAKE_C_COMPILER x86_64-w64-mingw32-gcc)
set(CMAKE_CXX_COMPILER x86_64-w64-mingw32-g++)
set(CMAKE_RC_COMPILER x86_64-w64-mingw32-windres)
set(CMAKE_FIND_LIBRARY_CUSTOM_LIB_SUFFIX ".dll.a")
set(CMAKE_FIND_LIBRARY_CUSTOM_PATH_SUFFIXES "/x86_64-w64-mingw32")
)";
        std::ofstream toolchain(buildDir + "/toolchain-mingw.cmake");
        if (!toolchain) return false;
        toolchain << kToolchain;
        toolchain.close();
    }

    return true;
}

bool GameExporter::compilarEngineRuntime(const std::string& buildDir) {
    // Compilar solo la libreria del motor. Sin shell (H-3 nivel 2): el
    // `cd X && ...` viejo pasaba la linea entera por cmd.exe/make; ahora el
    // directorio de trabajo es el parametro cwd del runner y cada token va
    // como argv. La salida del compilador va al archivo de traza de esta
    // exportacion (agregandose al final, para que las etapas se acumulen en
    // el mismo archivo); si no hay traza, el hijo hereda la salida del motor
    // (igual que con std::system).
    // `cmake .` (fuente = el propio buildDir, donde el generador dejo el
    // CMakeLists): el viejo `cmake ..` apuntaba al padre del buildDir, que no
    // contiene CMakeLists.txt y el configure fallaba siempre. El toolchain
    // MinGW (si la plataforma objetivo es Windows y la maquina no lo es) se
    // pasa en este configure: es lo unico que hace que CMake cruce compilers.
    std::vector<std::string> argvConfigure = {"cmake", "."};
    std::error_code ecCache;
    const bool cacheNueva = !fs::exists(fs::path(buildDir) / "CMakeCache.txt", ecCache);
    if (cacheNueva && existeHerramientaEnPath("ninja")) {
        argvConfigure.push_back("-G");
        argvConfigure.push_back("Ninja");
    }
    if (cacheNueva && existeHerramientaEnPath("ccache")) {
        argvConfigure.push_back("-DCMAKE_CXX_COMPILER_LAUNCHER=ccache");
    }
    const std::string cefCacheCompartido =
        (fs::path(ProjectPaths::directorioBase()) / "CacheExportacion" / "cef_cache")
            .string();
    argvConfigure.push_back("-DFUNSHI_CEF_CACHE_DIR=" + cefCacheCompartido);
    if (cfg_.plataforma == Plataforma::Windows && !hostEsWindows())
        argvConfigure.push_back("-DCMAKE_TOOLCHAIN_FILE=" + buildDir +
                                "/toolchain-mingw.cmake");
    if (Proceso::ejecutar(argvConfigure, rutaLog_, buildDir, {}, false) != 0)
        return false;
    return Proceso::ejecutar(
               {"cmake", "--build", ".", "--target", "funshi_engine",
                flagParalelismoBuild()},
               rutaLog_, buildDir, {}, false) == 0;
}

bool GameExporter::compilarJuego(const std::string& buildDir) {
    const bool hayCpp = std::any_of(
        scriptsDescubiertos_.begin(), scriptsDescubiertos_.end(),
        [](const ScriptDescubierto& s) { return s.lenguaje == "cpp"; });
    std::vector<std::string> argv = {
        "cmake", "--build", ".", "--target", cfg_.nombreEjecutable};
    if (hayCpp) {
        log("Precompilando scripts C++ del proyecto...");
        argv.push_back("funshi_scripts_export");
    }
    argv.push_back(flagParalelismoBuild());
    if (Proceso::ejecutar(argv, rutaLog_, buildDir, {}, false) != 0) {
        if (hayCpp) {
            log("Error compilando el juego o scripts C++ (revisar traza de exportacion)");
        }
        return false;
    }
    return true;
}

bool GameExporter::copiarAssetsYDependencias(const std::string& buildDir) {
    // En lugar de copiar todo el proyecto y luego limpiar, copiamos SOLO lo
    // necesario para el juego: escenas, binarios compilados de scripts y assets.
    // NO se copia la estructura FunshiEngine-DATA/Proyects: el juego exportado tiene
    // su propia estructura simplificada.

    std::error_code ec;

    // 1-2. Escenas del proyecto: cada una en scenes/<id>/ (Scene.db y la
    // carpeta SceneDir con sus objetos) y la lista en scenes/Escenas.json.
    {
        ExportarEscenas::Resultado escenas;
        std::string error;
        if (!ExportarEscenas::copiar(
                cfg_.nombreProyecto, cfg_.directorioSalida + "/scenes",
                [this](const std::string& m) { log(m); }, escenas, error)) {
            log("Error copiando las escenas: " + error);
            return false;
        }
        camaraEscenaInicial_ = escenas.camaraInicial;
        log("Escenas exportadas: " + std::to_string(escenas.copiadas));
    }

    // 3. Copiar mapa de acciones de entrada del juego (InputActions.json) si existe
    const std::string inputActionsOrigen =
        EditorConfig::directorioMemory(cfg_.nombreProyecto) + "/InputActions.json";
    const std::string inputActionsDestino =
        cfg_.directorioSalida + "/Data/InputActions.json";
    if (fs::exists(inputActionsOrigen, ec)) {
        fs::create_directories(fs::path(inputActionsDestino).parent_path(), ec);
        fs::copy_file(inputActionsOrigen, inputActionsDestino,
                      fs::copy_options::overwrite_existing, ec);
        if (ec) {
            log("Error copiando InputActions.json: " + ec.message());
        } else {
            log("InputActions.json copiado a Data/");
        }
    }

    // 4. Interruptores de rendimiento del proyecto (Rendimiento.json) si existe
    const std::string rendimientoOrigen =
        EditorConfig::directorioMemory(cfg_.nombreProyecto) + "/Rendimiento.json";
    if (fs::exists(rendimientoOrigen, ec)) {
        const std::string rendimientoDestino =
            cfg_.directorioSalida + "/Data/Rendimiento.json";
        fs::create_directories(fs::path(rendimientoDestino).parent_path(), ec);
        fs::copy_file(rendimientoOrigen, rendimientoDestino,
                      fs::copy_options::overwrite_existing, ec);
        log(ec ? "Error copiando Rendimiento.json: " + ec.message()
               : std::string("Rendimiento.json copiado a Data/"));
    }

    // 5. Copiar contenido de assets del proyecto (srcTest/Assets/ -> raíz del juego)
    // Las rutas en Scene.db son relativas a Assets/ (ej: "Assets/Modelos/Cube.obj")
    // Para que funcionen en el juego exportado, Assets/ debe estar en la raíz
    const std::string srcProyecto = EditorConfig::directorioSrc(cfg_.nombreProyecto);
    
    if (fs::exists(srcProyecto, ec)) {
        // Copia incremental filtrada: omite archivos sin cambios, .git/,
        // temporales y Scripts/ fuente cuando no hay scripts sin precompilar.
        const bool hayScriptsNoCpp = std::any_of(
            scriptsDescubiertos_.begin(), scriptsDescubiertos_.end(),
            [](const ScriptDescubierto& s) { return s.lenguaje != "cpp"; });
        std::string errCopia;
        if (!copiarArbolIncremental(fs::path(srcProyecto),
                                    fs::path(cfg_.directorioSalida),
                                    !hayScriptsNoCpp, errCopia)) {
            log("Error copiando assets: " + errCopia);
            return false;
        }
        log("Assets del proyecto copiados incrementalmente a la raiz");
    }

    // 5b. Fuente del texto de los Canvas en modo Camara y Mundo (se dibuja en
    // la escena, sin ImGui) y su licencia, que la acompana.
    {
        const fs::path destinoFuentes = fs::path(cfg_.directorioSalida) / "Fuentes";
        bool copiada = false;
        for (const char* nombre : {"NotoSans-Regular.ttf", "OFL-NotoSans.txt"}) {
            const std::string origen = RutasIconos::resolverRecurso("Fuentes", nombre);
            if (origen.empty()) continue;
            fs::create_directories(destinoFuentes, ec);
            fs::copy_file(origen, destinoFuentes / nombre,
                          fs::copy_options::overwrite_existing, ec);
            if (ec) {
                log(std::string("Error copiando Fuentes/") + nombre + ": " + ec.message());
                ec.clear();
            } else {
                copiada = true;
            }
        }
        if (copiada) log("Fuente de la interfaz copiada a Fuentes/");
    }

    // 6. Dependencias de sistema (.so/.dll) que el binario necesita para arrancar
    copiarDependenciasRuntime(buildDir);
    // Empaquetar kotlin-stdlib.jar en lib/ solo cuando el proyecto usa scripts Kotlin.
    if (usaKotlin_) {
        const auto hk = ResolucionKotlin::detectar(ProjectPaths::directorioEjecutable());
        if (!hk.stdlibJar.empty() && fs::exists(hk.stdlibJar, ec)) {
            const fs::path dst = fs::path(cfg_.directorioSalida) / "lib" / "kotlin-stdlib.jar";
            if (copiarArchivoIncremental(hk.stdlibJar, dst, ec)) {
                log("kotlin-stdlib.jar empaquetado en lib/");
            }
        }
    }
#ifdef FUNSHI_CEF
    if (usaInterfazHtml_) {
        copiarRuntimeCef(cfg_.directorioSalida);
    }
#endif

    log("Assets y dependencias copiados exitosamente");
    return true;
}
