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
#include <filesystem>
#include <fstream>
#include <iostream>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "../FunshiEngineGL/src/Hilos/MotorHilos.h"
#include "../FunshiEngineGL/src/Toolchains/ConsultaDispositivosAdb.h"
#include "../FunshiEngineGL/src/Toolchains/GestorToolchains.h"

namespace fs = std::filesystem;

namespace {

int fallos = 0;

void check(bool cond, const char* msg) {
    if (!cond) {
        std::cerr << "[FAIL] " << msg << '\n';
        ++fallos;
    }
}

void crearArchivoFicticio(const fs::path& p) {
    std::error_code ec;
    fs::create_directories(p.parent_path(), ec);
    std::ofstream f(p);
    f << "#!/bin/sh\n";
}

void probarClavesYUrls() {
    IdToolchain id = IdToolchain::Total;
    check(toolchainDesdeClave("android", id) && id == IdToolchain::AndroidExport,
          "clave android resuelve AndroidExport");
    check(toolchainDesdeClave("scrcpy", id) && id == IdToolchain::Scrcpy,
          "clave scrcpy resuelve Scrcpy");
    check(toolchainDesdeClave("emulator", id) && id == IdToolchain::AndroidEmulator,
          "clave emulator resuelve AndroidEmulator");
    check(toolchainDesdeClave("kotlin", id) && id == IdToolchain::ScriptingKotlin,
          "clave kotlin resuelve ScriptingKotlin");
    check(toolchainDesdeClave("rust", id) && id == IdToolchain::ScriptingRust,
          "clave rust resuelve ScriptingRust");
    check(!toolchainDesdeClave("inexistente", id),
          "clave inexistente rechazada");

    check(GestorToolchains::urlAndroidCmdlineTools().find("dl.google.com") != std::string::npos,
          "URL oficial de Android cmdline-tools valida");
    check(GestorToolchains::urlGradlePortable().find("services.gradle.org") != std::string::npos,
          "URL oficial de Gradle portable valida");
    check(GestorToolchains::urlScrcpyPortable().find("Genymobile/scrcpy") != std::string::npos &&
              GestorToolchains::urlScrcpyPortable().find("v5.0.1") != std::string::npos,
          "URL oficial de Genymobile/scrcpy v5.0.1 (Apache-2.0) valida");
    check(GestorToolchains::urlKotlinPortable().find("JetBrains/kotlin") != std::string::npos,
          "URL oficial de Kotlin compiler valida");
}

void probarParseoAdbDevices() {
    const std::string salida =
        "* daemon started successfully\n"
        "List of devices attached\n"
        "emulator-5554          device product:sdk_gphone64_x86_64 model:Pixel_7 transport_id:1\n"
        "R58M123456A            device usb:1-2 product:dm1q model:SM_S911B transport_id:2\n"
        "192.168.1.50:5555      unauthorized transport_id:3\n";
    const auto devs = GestorToolchains::parsearSalidaAdbDevices(salida);
    check(devs.size() == 3, "parsea 3 dispositivos de salida adb devices -l");
    if (devs.size() == 3) {
        check(devs[0].serial == "emulator-5554" && devs[0].esEmulador &&
                  devs[0].modelo == "Pixel_7" && devs[0].estadoAdb == "device",
              "detecta emulador y modelo correctamente");
        check(devs[1].serial == "R58M123456A" && !devs[1].esEmulador &&
                  devs[1].modelo == "SM_S911B",
              "detecta dispositivo fisico y modelo correctamente");
        check(devs[2].serial == "192.168.1.50:5555" &&
                  devs[2].estadoAdb == "unauthorized",
              "detecta estado unauthorized correctamente");
    }
}

void probarDeteccionEnCarpetaToolchainsSimulada() {
    const fs::path tmpRoot = fs::temp_directory_path() / "funshi_test_toolchains";
    std::error_code ec;
    fs::remove_all(tmpRoot, ec);
    fs::create_directories(tmpRoot, ec);

    // Poblar Toolchains/ simulado con JDK, Android SDK+NDK+Emulator+AVD, Gradle, Kotlin y scrcpy.
#if defined(_WIN32)
    crearArchivoFicticio(tmpRoot / "jdk" / "jdk-17" / "bin" / "javac.exe");
    crearArchivoFicticio(tmpRoot / "android" / "cmdline-tools" / "latest" / "bin" / "sdkmanager.bat");
    crearArchivoFicticio(tmpRoot / "android" / "platform-tools" / "adb.exe");
    crearArchivoFicticio(tmpRoot / "android" / "emulator" / "emulator.exe");
    crearArchivoFicticio(tmpRoot / "gradle" / "gradle-8.7" / "bin" / "gradle.bat");
    crearArchivoFicticio(tmpRoot / "kotlin" / "kotlinc" / "bin" / "kotlinc.bat");
    crearArchivoFicticio(tmpRoot / "scrcpy" / "scrcpy-win64" / "scrcpy.exe");
#else
    crearArchivoFicticio(tmpRoot / "jdk" / "jdk-17" / "bin" / "javac");
    crearArchivoFicticio(tmpRoot / "android" / "cmdline-tools" / "latest" / "bin" / "sdkmanager");
    crearArchivoFicticio(tmpRoot / "android" / "platform-tools" / "adb");
    crearArchivoFicticio(tmpRoot / "android" / "emulator" / "emulator");
    crearArchivoFicticio(tmpRoot / "gradle" / "gradle-8.7" / "bin" / "gradle");
    crearArchivoFicticio(tmpRoot / "kotlin" / "kotlinc" / "bin" / "kotlinc");
    crearArchivoFicticio(tmpRoot / "scrcpy" / "scrcpy-linux" / "scrcpy");
#endif
    fs::create_directories(tmpRoot / "android" / "platforms" / "android-34", ec);
    fs::create_directories(tmpRoot / "android" / "ndk" / "26.3.11579264", ec);
    crearArchivoFicticio(tmpRoot / "android" / "system-images" / "android-34" /
                         "google_apis" / "x86_64" / "source.properties");
    crearArchivoFicticio(tmpRoot / "android" / "avd" / "FunshiPhone_API34.ini");
    crearArchivoFicticio(tmpRoot / "kotlin" / "kotlinc" / "lib" / "kotlin-stdlib.jar");

    GestorToolchains gestor(tmpRoot.string());
    const auto stAndroid = gestor.escanear(IdToolchain::AndroidExport);
    check(stAndroid.estado == EstadoToolchain::Listo,
          "AndroidExport detectado como Listo en Toolchains/ gestionado");
    const auto stKotlin = gestor.escanear(IdToolchain::ScriptingKotlin);
    check(stKotlin.estado == EstadoToolchain::Listo,
          "ScriptingKotlin detectado como Listo en Toolchains/ gestionado");
    const auto stEmu = gestor.escanear(IdToolchain::AndroidEmulator);
    check(stEmu.estado == EstadoToolchain::Listo,
          "AndroidEmulator detectado como Listo con AVD en Toolchains/ gestionado");
    const auto stScrcpy = gestor.escanear(IdToolchain::Scrcpy);
    check(stScrcpy.estado == EstadoToolchain::Listo,
          "scrcpy detectado como Listo en Toolchains/ gestionado");
    check(!gestor.rutaAdb().empty() && !gestor.rutaEmulator().empty() &&
              !gestor.rutaScrcpy().empty(),
          "rutas de adb, emulator y scrcpy resueltas dentro de Toolchains/");

    const auto todos = gestor.escanearTodo();
    check(todos.size() == 7, "escanearTodo devuelve los 7 sistemas configurados");

    // Registro de log independiente por cada opcion de descarga.
    const std::string logAndroid = gestor.rutaLogDe(IdToolchain::AndroidExport);
    const std::string logScrcpy = gestor.rutaLogDe(IdToolchain::Scrcpy);
    check(logAndroid != logScrcpy &&
              logAndroid.find("descarga_android.log") != std::string::npos &&
              logScrcpy.find("descarga_scrcpy.log") != std::string::npos,
          "cada opcion de descarga tiene su propio archivo de log");
    {
        fs::create_directories(fs::path(logScrcpy).parent_path(), ec);
        std::ofstream f(logScrcpy);
        f << "[ERROR] prueba 404\n";
    }
    check(gestor.leerLogDe(IdToolchain::Scrcpy).find("prueba 404") != std::string::npos,
          "leerLogDe lee el registro de descarga de la opcion");
    check(gestor.limpiarLogDe(IdToolchain::Scrcpy) &&
              gestor.leerLogDe(IdToolchain::Scrcpy).empty(),
          "limpiarLogDe vacia el log de esa opcion");

    fs::remove_all(tmpRoot, ec);
}

void probarVerificacionEspacioLibre() {
    check(GestorToolchains::espacioRequeridoMB(IdToolchain::AndroidExport) >= 4000,
          "AndroidExport requiere al menos 4 GB estimados");
    check(GestorToolchains::espacioRequeridoMB(IdToolchain::AndroidEmulator) >= 5000,
          "AndroidEmulator requiere al menos 5 GB estimados");
    check(GestorToolchains::espacioRequeridoMB(IdToolchain::Scrcpy) > 0,
          "Scrcpy tiene requisito minimo de espacio positivo");
    check(GestorToolchains::espacioRequeridoMB(IdToolchain::EscritorioNativo) == 0,
          "EscritorioNativo no requiere descarga en motor");
    check(formatearTamanoMB(680) == "680 MB", "formatearTamanoMB formatea MB");
    check(formatearTamanoMB(2048) == "2.0 GB", "formatearTamanoMB formatea GB");

    const fs::path tmpRoot = fs::temp_directory_path() / "funshi_test_espacio_tc";
    std::error_code ec;
    fs::remove_all(tmpRoot, ec);
    fs::create_directories(tmpRoot, ec);

    // Subcarpeta aun inexistente debe resolver el ancestro existente.
    const auto resOk = GestorToolchains::verificarEspacioEnRuta(
        (tmpRoot / "sub" / "nueva").string(), 1);
    check(resOk.verificado && resOk.suficiente && resOk.disponibleMB >= 1,
          "verificarEspacioEnRuta aprueba requisito minimo de 1 MB");

    // Requisito imposible (1000 TB) debe rechazar con mensaje claro.
    constexpr std::uint64_t kMilTerabytesMB = 1000ULL * 1024ULL * 1024ULL;
    const auto resInsuf = GestorToolchains::verificarEspacioEnRuta(
        tmpRoot.string(), kMilTerabytesMB);
    check(resInsuf.verificado && !resInsuf.suficiente &&
              resInsuf.mensaje.find("Espacio insuficiente") != std::string::npos,
          "verificarEspacioEnRuta rechaza cuando falta espacio libre");

    // Calculo dinamico independiente del SDK instalado en el host.
    GestorToolchains gestorVacio(tmpRoot.string());
    check(gestorVacio.espacioRequeridoParaInstalacionMB(IdToolchain::ScriptingKotlin, false) >= 300 &&
              gestorVacio.espacioRequeridoParaInstalacionMB(IdToolchain::Scrcpy, false) >= 80,
          "espacioRequeridoParaInstalacionMB calcula requisitos por toolchain");
    check(gestorVacio.espacioLibreMB() >= 1,
          "espacioLibreMB reporta espacio disponible de la particion");

    fs::remove_all(tmpRoot, ec);
}

void probarDescargasConcurrentes() {
    const fs::path tmpRoot = fs::temp_directory_path() / "funshi_test_concurrent_tc";
    std::error_code ec;
    fs::remove_all(tmpRoot, ec);
    fs::create_directories(tmpRoot, ec);

    GestorToolchains gestor(tmpRoot.string());
    check(!gestor.tieneAlgunaTareaActiva() && gestor.cantidadTareasActivas() == 0,
          "sin tareas activas al inicializar");

    // Ejecutar tarea no instalable en paralelo/rapido y verificar estado por id.
    std::string msgDesk;
    const bool okDesk =
        gestor.instalarSincronico(IdToolchain::EscritorioNativo, false, msgDesk);
    check(!okDesk && !msgDesk.empty(),
          "EscritorioNativo reporta fallo controlado en su propio slot");

    const auto stDesk = gestor.estadoTarea(IdToolchain::EscritorioNativo);
    const auto stScrcpy = gestor.estadoTarea(IdToolchain::Scrcpy);
    check(stDesk.terminada && !stDesk.activa &&
              stDesk.objetivo == IdToolchain::EscritorioNativo,
          "estadoTarea(id) conserva estado independiente por opcion");
    check(!stScrcpy.terminada && !stScrcpy.activa &&
              stScrcpy.objetivo == IdToolchain::Scrcpy,
          "otras opciones mantienen su slot limpio e independiente");

    // cancelarTarea(id) no debe fallar y espacioReservadoActivoMB vuelve a 0.
    gestor.cancelarTarea(IdToolchain::Scrcpy);
    check(gestor.espacioReservadoActivoMB() == 0,
          "espacio reservado vuelve a 0 al finalizar tareas");

    const auto todas = gestor.estadosTareas();
    check(todas.size() == 1 && todas[0].objetivo == IdToolchain::EscritorioNativo,
          "estadosTareas devuelve las tareas activas o terminadas registradas");

    fs::remove_all(tmpRoot, ec);
}

#if !defined(_WIN32)
// adb ficticio: un script que imprime la salida de "adb devices -l". El
// listado corre el ejecutable, lo parsea y no deja temporales en logs/.
fs::path prepararAdbFicticio(const fs::path& raiz) {
    const fs::path adb = raiz / "android" / "platform-tools" / "adb";
    std::error_code ec;
    fs::create_directories(adb.parent_path(), ec);
    {
        std::ofstream f(adb);
        f << "#!/bin/sh\n"
             "echo 'List of devices attached'\n"
             "echo 'emulator-5554          device product:sdk model:Pixel_7 device:emu64x'\n"
             "echo 'R58M123ABC             unauthorized usb:1-1'\n";
    }
    fs::permissions(adb, fs::perms::owner_all | fs::perms::group_read | fs::perms::group_exec,
                    fs::perm_options::replace, ec);
    return adb;
}

bool sinTemporalesAdb(const fs::path& raiz) {
    std::error_code ec;
    for (fs::directory_iterator it(raiz / "logs", ec), fin; !ec && it != fin; it.increment(ec)) {
        if (it->path().filename().string().rfind("adb_devices", 0) == 0) return false;
    }
    return true;
}

void probarListadoAdbFicticio() {
    const fs::path tmpRoot = fs::temp_directory_path() / "funshi_test_toolchains_adb";
    std::error_code ec;
    fs::remove_all(tmpRoot, ec);
    prepararAdbFicticio(tmpRoot);
    GestorToolchains gestor(tmpRoot.string());
    const auto devs = gestor.listarDispositivosAdb();
    check(devs.size() == 2, "listarDispositivosAdb corre adb y devuelve los dos dispositivos");
    check(devs.size() == 2 && devs[0].serial == "emulator-5554" && devs[0].esEmulador &&
              devs[0].modelo == "Pixel_7" && devs[0].estadoAdb == "device" &&
              devs[1].serial == "R58M123ABC" && devs[1].estadoAdb == "unauthorized",
          "listarDispositivosAdb conserva serial, estado y modelo en orden");
    check(sinTemporalesAdb(tmpRoot), "listarDispositivosAdb no deja temporales en logs/");

    // La consulta asincrona muestra lo mismo que el listado directo.
    {
        MotorHilos hilos(1);
        ConsultaDispositivosAdb consulta([&gestor] { return gestor.listarDispositivosAdb(); },
                                         &hilos);
        consulta.solicitar();
        std::vector<DispositivoAndroid> recibidos;
        const auto limite = std::chrono::steady_clock::now() + std::chrono::seconds(10);
        while (!consulta.recoger(recibidos) && std::chrono::steady_clock::now() < limite)
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        check(recibidos.size() == devs.size() && recibidos.size() == 2 &&
                  recibidos[0].serial == devs[0].serial && recibidos[0].modelo == devs[0].modelo &&
                  recibidos[1].serial == devs[1].serial &&
                  recibidos[1].estadoAdb == devs[1].estadoAdb,
              "la consulta asincrona de adb devuelve el mismo listado");
        hilos.cerrar();
        check(sinTemporalesAdb(tmpRoot), "la consulta asincrona no deja temporales en logs/");
    }
    fs::remove_all(tmpRoot, ec);
}
#endif

DispositivoAndroid dispositivoNumero(int n) {
    DispositivoAndroid d;
    d.serial = "serie-" + std::to_string(n);
    d.estadoAdb = "device";
    d.modelo = "modelo-" + std::to_string(n);
    return d;
}

// Contrato de ConsultaDispositivosAdb sin adb: el resultado llega en un
// cuadro posterior, los pedidos hechos durante una consulta se juntan en una
// sola repeticion y sin pool la consulta corre en el hilo que la pide.
void probarConsultaAsincrona() {
    std::mutex m;
    std::condition_variable cv;
    bool liberar = false;
    int llamadas = 0;
    auto consultaBloqueada = [&]() {
        std::unique_lock<std::mutex> bloqueo(m);
        const int numero = ++llamadas;
        cv.wait(bloqueo, [&] { return liberar; });
        return std::vector<DispositivoAndroid>{dispositivoNumero(numero)};
    };
    {
        MotorHilos hilos(2);
        ConsultaDispositivosAdb consulta(consultaBloqueada, &hilos);
        std::vector<DispositivoAndroid> destino = {dispositivoNumero(99)};
        check(!consulta.enCurso() && !consulta.huboResultado(),
              "la consulta nueva no esta en curso ni tiene resultado");
        consulta.solicitar();
        check(consulta.enCurso(), "solicitar deja la consulta en curso");
        check(!consulta.recoger(destino) && destino.size() == 1 &&
                  destino[0].serial == "serie-99",
              "sin resultado recoger no toca el destino");
        // Tres pedidos mas mientras la primera corre: una sola repeticion.
        consulta.solicitar();
        consulta.solicitar();
        consulta.solicitar();
        {
            std::lock_guard<std::mutex> bloqueo(m);
            liberar = true;
        }
        cv.notify_all();
        const auto limite = std::chrono::steady_clock::now() + std::chrono::seconds(10);
        while (consulta.enCurso() && std::chrono::steady_clock::now() < limite)
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        check(!consulta.enCurso(), "la consulta termina");
        hilos.esperar();
        check(llamadas == 2, "los pedidos durante una consulta se juntan en una repeticion");
        check(consulta.recoger(destino) && destino.size() == 1 && destino[0].serial == "serie-2",
              "se recoge el resultado de la ultima consulta");
        check(consulta.huboResultado(), "tras recoger hay resultado");
        check(!consulta.recoger(destino) && destino[0].serial == "serie-2",
              "un resultado se recoge una sola vez");
        hilos.cerrar();
    }
    {
        // Pool cerrado: la consulta corre en el hilo que la pide.
        MotorHilos hilos(1);
        hilos.cerrar();
        int sincronas = 0;
        ConsultaDispositivosAdb consulta(
            [&sincronas] {
                ++sincronas;
                return std::vector<DispositivoAndroid>{dispositivoNumero(7)};
            },
            &hilos);
        consulta.solicitar();
        std::vector<DispositivoAndroid> destino;
        check(sincronas == 1 && !consulta.enCurso() && consulta.recoger(destino) &&
                  destino.size() == 1 && destino[0].serial == "serie-7",
              "sin pool la consulta corre al pedirla");
    }
}

}  // namespace

int main() {
    probarClavesYUrls();
    probarParseoAdbDevices();
    probarDeteccionEnCarpetaToolchainsSimulada();
    probarVerificacionEspacioLibre();
    probarDescargasConcurrentes();
#if !defined(_WIN32)
    probarListadoAdbFicticio();
#endif
    probarConsultaAsincrona();
    if (fallos > 0) {
        std::cerr << fallos << " pruebas fallaron en toolchains-tests\n";
        return 1;
    }
    std::cout << "[OK] toolchains-tests\n";
    return 0;
}
