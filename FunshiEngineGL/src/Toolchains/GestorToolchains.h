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
#ifndef GESTOR_TOOLCHAINS_H
#define GESTOR_TOOLCHAINS_H

#include <array>
#include <atomic>
#include <cstdint>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "CatalogoToolchains.h"

// Gestiona la deteccion, instalacion y actualizacion de dependencias de
// exportacion, scripting y entorno de pruebas moviles (Android Emulator y
// Genymobile/scrcpy) dentro de <FunshiEngine-DATA>/Toolchains/.
class GestorToolchains {
public:
    static constexpr const char* kNombreAvdPorDefecto = "FunshiPhone_API34";

    struct EstadoTarea {
        bool activa = false;
        bool terminada = false;
        bool exito = false;
        IdToolchain objetivo = IdToolchain::AndroidExport;
        float progreso = 0.0f;
        std::string etapa;
        std::string mensajeFinal;
        std::vector<std::string> logLineas;
    };

    GestorToolchains();
    explicit GestorToolchains(std::string raizToolchains);
    ~GestorToolchains();

    GestorToolchains(const GestorToolchains&) = delete;
    GestorToolchains& operator=(const GestorToolchains&) = delete;

    // Instancia compartida para Opciones -> Proyectos, ExportDialog y el
    // Simulador de Telefono.
    static GestorToolchains& global();

    const std::string& raizToolchains() const noexcept { return raizToolchains_; }

    // Deteccion sincronica (rapida, solo verifica disco y PATH).
    std::vector<EstadoSistemaToolchain> escanearTodo() const;
    EstadoSistemaToolchain escanear(IdToolchain id) const;

    // Rutas resueltas para herramientas de Pruebas y Entorno.
    std::string rutaAdb() const;
    std::string rutaEmulator() const;
    std::string rutaScrcpy() const;
    std::string rutaSdkManager() const;
    std::string rutaAvdManager() const;
    std::string rutaAvdHome() const;

    // Registro de descargas: un archivo de log persistente por cada opcion.
    std::string rutaLogDe(IdToolchain id) const;
    std::string leerLogDe(IdToolchain id, std::size_t maxBytes = 65536) const;
    bool limpiarLogDe(IdToolchain id) const;

    // Verificacion previa de espacio libre en disco antes de descargar.
    static std::uint64_t espacioRequeridoMB(IdToolchain id) noexcept;
    std::uint64_t espacioRequeridoParaInstalacionMB(IdToolchain id,
                                                    bool actualizar = false) const;
    std::uint64_t espacioLibreMB() const;
    static ResultadoEspacioDisco verificarEspacioEnRuta(const std::string& ruta,
                                                        std::uint64_t requeridoMB);
    ResultadoEspacioDisco verificarEspacioPara(IdToolchain id,
                                               bool actualizar = false) const;

    // Parseo puro de `adb devices -l` (expuesto para pruebas unitarias).
    static std::vector<DispositivoAndroid> parsearSalidaAdbDevices(
        const std::string& salida);

    // Consulta dispositivos conectados via `adb devices -l`.
    std::vector<DispositivoAndroid> listarDispositivosAdb() const;

    // Ejecuta instalacion o actualizacion en segundo plano (permite multiples
    // descargas simultaneas de distintos toolchains sin bloquear la UI).
    bool iniciarInstalacion(IdToolchain id, bool actualizar = false);
    // Ejecucion sincronica (util para FunshiEngineCLI).
    bool instalarSincronico(IdToolchain id, bool actualizar,
                            std::string& mensajeOut,
                            std::vector<std::string>* logOut = nullptr);
    void cancelarTarea();
    void cancelarTarea(IdToolchain id);
    EstadoTarea estadoTarea() const;
    EstadoTarea estadoTarea(IdToolchain id) const;
    std::vector<EstadoTarea> estadosTareas() const;
    bool tieneTareaActiva(IdToolchain id) const;
    bool tieneAlgunaTareaActiva() const;
    std::size_t cantidadTareasActivas() const;
    std::uint64_t espacioReservadoActivoMB() const;

    // Acciones de Pruebas y Entorno (no bloquean el editor).
    bool lanzarEmulador(const std::string& avd = kNombreAvdPorDefecto,
                        std::string* errorOut = nullptr);
    bool lanzarScrcpy(const std::string& serial = std::string(),
                      std::string* errorOut = nullptr);
    bool desplegarApkEnDispositivo(const std::string& rutaApk,
                                   const std::string& packageName,
                                   const std::string& serial,
                                   std::string& mensajeOut);

    // URLs oficiales parametrizables por plataforma (expuestas para tests).
    static std::string urlAndroidCmdlineTools();
    static std::string urlGradlePortable();
    static std::string urlJdk17Portable();
    static std::string urlKotlinPortable();
    static std::string urlScrcpyPortable();

private:
    static constexpr std::size_t kCantidadToolchains =
        static_cast<std::size_t>(IdToolchain::Total);

    struct SlotTarea {
        EstadoTarea estado;
        std::atomic<bool> cancelar{false};
        std::thread hilo;
        std::uint64_t espacioReservadoMB = 0;
    };

    std::string raizToolchains_;

    mutable std::mutex mutexTareas_;
    std::array<SlotTarea, kCantidadToolchains> slots_;
    IdToolchain ultimaTareaIniciada_ = IdToolchain::AndroidExport;

    // Serializa solo recursos compartidos en disco (Toolchains/jdk y
    // Toolchains/android) mientras las demas descargas corren en paralelo.
    std::mutex mutexJdk_;
    std::mutex mutexAndroidSdk_;

    static std::size_t indiceDe(IdToolchain id) noexcept;
    void unirHilo(IdToolchain id);
    void unirTodosLosHilos();
    bool cancelado(IdToolchain id) const;
    void registrarLog(IdToolchain id, const std::string& linea);
    void registrarLogArchivo(IdToolchain id, const std::string& logPath,
                             const std::string& linea);
    void iniciarArchivoLog(const std::string& logPath, IdToolchain id, bool actualizar);
    void actualizarProgreso(IdToolchain id, float p, const std::string& etapa);

    bool ejecutarReceta(IdToolchain id, bool actualizar, std::string& errorOut);
    bool instalarJdk17(IdToolchain origen, std::string& errorOut);
    bool instalarAndroidExport(IdToolchain origen, bool actualizar, std::string& errorOut);
    bool instalarKotlin(std::string& errorOut);
    bool instalarRust(bool actualizar, std::string& errorOut);
    bool instalarAndroidEmulator(bool actualizar, std::string& errorOut);
    bool instalarScrcpy(std::string& errorOut);

    bool descargarArchivo(IdToolchain id, const std::string& url,
                          const std::string& destino, const std::string& logPath,
                          std::string& errorOut);
    bool extraerArchivo(IdToolchain id, const std::string& archivo,
                        const std::string& dirDestino, const std::string& logPath,
                        std::string& errorOut);
    bool ejecutarSdkManager(IdToolchain id, const std::vector<std::string>& paquetes,
                            const std::string& logPath,
                            std::string& errorOut);
};

#endif  // GESTOR_TOOLCHAINS_H
