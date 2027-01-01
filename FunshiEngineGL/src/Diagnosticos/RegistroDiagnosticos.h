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
#ifndef REGISTRO_DIAGNOSTICOS_H
#define REGISTRO_DIAGNOSTICOS_H

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <chrono>
#include <deque>
#include <filesystem>
#include <exception>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include "EscritorDiagnosticos.h"

enum class NivelDiagnostico {
    Depuracion,
    Informacion,
    Advertencia,
    Error,
    Critico
};

struct EventoDiagnostico {
    std::string fechaUtc;
    NivelDiagnostico nivel = NivelDiagnostico::Informacion;
    std::string modulo;
    std::string mensaje;
    std::string proyecto;
    std::string tipoExcepcion;
    std::string traza;
};

// Almacena diagnósticos estructurados en memoria y en JSON Lines. Cada proyecto
// tiene su propio archivo (Proyects/<P>/Memory/Diagnosticos/); sin proyecto se
// usa el global de la raiz de datos del motor.
class RegistroDiagnosticos {
public:
    explicit RegistroDiagnosticos(std::filesystem::path archivo,
                                  std::size_t maximoEnMemoria = 2000);

    bool registrar(EventoDiagnostico evento);
    bool registrarUnaVez(EventoDiagnostico evento, const std::string& clave,
                         std::chrono::milliseconds intervaloMinimo =
                             std::chrono::seconds(3));
    std::vector<EventoDiagnostico> ultimos(std::size_t limite = 100) const;
    std::vector<EventoDiagnostico> todos() const;
    // Cuenta errores (incluye criticos) y advertencias y copia solo el ultimo
    // evento: la barra de estado lo pide en cada cuadro sin copiar la lista.
    struct Resumen {
        std::size_t errores = 0;
        std::size_t advertencias = 0;
        bool hayUltimo = false;
        EventoDiagnostico ultimo;
    };
    Resumen resumen() const;
    std::filesystem::path archivo() const;
    bool limpiarTodo();
    bool insertarAntes(std::vector<EventoDiagnostico> eventos);
    // Contador monotonico que avanza en cada cambio de eventos o archivo:
    // evita reconstruir vistas de consola cuando no hubo diagnosticos nuevos.
    std::uint64_t revision() const noexcept {
        return revision_.load(std::memory_order_acquire);
    }

    // Pasa a escribir y leer en otro archivo: recarga en memoria los eventos de
    // ese archivo. proyecto se anota en los eventos nuevos que no lo traen.
    void cambiarArchivo(std::filesystem::path archivo, std::string proyecto = std::string());
    // Atajo: el archivo del proyecto (o el global si nombre esta vacio).
    void usarProyecto(const std::string& nombre);
    std::string proyecto() const;

    static RegistroDiagnosticos& global();

    static std::filesystem::path archivoPorDefecto();
    // Proyects/<nombre>/Memory/Diagnosticos/diagnosticos.jsonl; vacio -> global.
    static std::filesystem::path archivoDeProyecto(const std::string& nombre);
    static std::vector<EventoDiagnostico> leerArchivo(
        const std::filesystem::path& archivo,
        std::size_t limite = 100);

    static std::string nombreNivel(NivelDiagnostico nivel);

private:
    std::filesystem::path archivo_;
    std::string proyecto_;
    std::size_t maximoEnMemoria_;
    mutable std::mutex mutex_;
    // Cola acotada a maximoEnMemoria_: los eventos nuevos entran por el final
    // y los mas viejos salen por el frente sin mover el resto.
    std::deque<EventoDiagnostico> eventos_;
    std::unordered_map<std::string, std::chrono::steady_clock::time_point>
        ultimoPorClave_;
    std::atomic<std::uint64_t> revision_{0};
    // Escribe en archivo_ bajo el mutex; cada evento llega al disco antes de
    // que registrar vuelva. Se suelta al cambiar de archivo y se reabre al
    // reescribirlo (limpiarTodo, insertarAntes).
    EscritorDiagnosticos escritor_;

    bool guardarBajoBloqueo(EventoDiagnostico evento);
};

void registrarExcepcionDiagnostica(
    RegistroDiagnosticos& registro, const std::string& modulo,
    const std::exception& excepcion,
    NivelDiagnostico nivel = NivelDiagnostico::Error,
    const std::string& clave = std::string()) noexcept;
void registrarExcepcionDiagnostica(
    const std::string& modulo, const std::exception& excepcion,
    NivelDiagnostico nivel = NivelDiagnostico::Error,
    const std::string& clave = std::string()) noexcept;
void registrarFalloDiagnostico(
    RegistroDiagnosticos& registro, const std::string& modulo,
    const std::string& codigo, const std::string& mensaje,
    NivelDiagnostico nivel = NivelDiagnostico::Error) noexcept;
void registrarFalloDiagnostico(
    const std::string& modulo, const std::string& codigo,
    const std::string& mensaje,
    NivelDiagnostico nivel = NivelDiagnostico::Error) noexcept;

#endif  // REGISTRO_DIAGNOSTICOS_H
