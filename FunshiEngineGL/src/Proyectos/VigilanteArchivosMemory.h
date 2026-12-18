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
#ifndef VIGILANTEARCHIVOSMEMORY_H
#define VIGILANTEARCHIVOSMEMORY_H

#include <cstdint>
#include <memory>
#include <string>

class FileSystemWatcher;

// Vigila cambios externos sobre los archivos de metadatos del proyecto dentro
// de <Proyecto>/Memory/ (ConfiguracionProyecto.json y Escenas.json) usando
// FileSystemWatcher (inotify en Linux) con respaldo espaciado y debounce.
class VigilanteArchivosMemory {
public:
    struct SelloArchivo {
        bool existe = false;
        std::int64_t mtimeNs = 0;
        std::uint64_t bytes = 0;

        bool operator==(const SelloArchivo& otro) const noexcept {
            return existe == otro.existe &&
                   mtimeNs == otro.mtimeNs &&
                   bytes == otro.bytes;
        }
        bool operator!=(const SelloArchivo& otro) const noexcept {
            return !(*this == otro);
        }
    };

    VigilanteArchivosMemory();
    ~VigilanteArchivosMemory();

    VigilanteArchivosMemory(const VigilanteArchivosMemory&) = delete;
    VigilanteArchivosMemory& operator=(const VigilanteArchivosMemory&) = delete;

    void configurar(const std::string& directorioMemory,
                    const std::string& rutaConfig,
                    const std::string& rutaIndice,
                    float debounceSegundos = 0.15f);
    void limpiar();

    void marcarConfigSincronizada();
    void marcarIndiceSincronizado();

    // Evalua cambios en disco. Solo consulta stat cuando inotify notifico
    // actividad o vence el intervalo de respaldo.
    void actualizar(float dt, bool& outCambioConfig, bool& outCambioIndice);

    // Consultas puntuales (usadas antes de mutaciones o al entrar en Play).
    bool configCambioEnDisco() const;
    bool indiceCambioEnDisco() const;

    static SelloArchivo calcularSello(const std::string& ruta);

private:
    struct EstadoArchivo {
        std::string ruta;
        SelloArchivo sincronizado;
        SelloArchivo observado;
        float acumuladorDebounce = 0.0f;
        bool pendienteDebounce = false;
    };

    bool evaluarArchivo(EstadoArchivo& estado, float dt, bool revisarSello);

    std::string directorioMemory_;
    std::unique_ptr<FileSystemWatcher> vigilanteMemory_;
    EstadoArchivo config_;
    EstadoArchivo indice_;
    float debounceSegundos_ = 0.15f;
    float acumuladorPoll_ = 0.0f;
    bool configurado_ = false;
};

#endif  // VIGILANTEARCHIVOSMEMORY_H
