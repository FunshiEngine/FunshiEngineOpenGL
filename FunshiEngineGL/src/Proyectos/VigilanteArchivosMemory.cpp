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
#include "VigilanteArchivosMemory.h"

#include "../FileManager/FileSystemWatcher.h"

#include <chrono>
#include <filesystem>

namespace fs = std::filesystem;

VigilanteArchivosMemory::VigilanteArchivosMemory() = default;
VigilanteArchivosMemory::~VigilanteArchivosMemory() = default;

VigilanteArchivosMemory::SelloArchivo VigilanteArchivosMemory::calcularSello(
    const std::string& ruta) {
    SelloArchivo sello;
    if (ruta.empty()) return sello;
    std::error_code ec;
    const fs::path p(ruta);
    if (!fs::is_regular_file(p, ec) || ec) return sello;
    sello.existe = true;
    const auto ft = fs::last_write_time(p, ec);
    if (!ec) {
        sello.mtimeNs = std::chrono::duration_cast<std::chrono::nanoseconds>(
                            ft.time_since_epoch())
                            .count();
    }
    ec.clear();
    const auto tam = fs::file_size(p, ec);
    if (!ec) sello.bytes = static_cast<std::uint64_t>(tam);
    return sello;
}

void VigilanteArchivosMemory::configurar(const std::string& directorioMemory,
                                         const std::string& rutaConfig,
                                         const std::string& rutaIndice,
                                         float debounceSegundos) {
    directorioMemory_ = directorioMemory;
    config_ = EstadoArchivo{};
    config_.ruta = rutaConfig;
    indice_ = EstadoArchivo{};
    indice_.ruta = rutaIndice;
    debounceSegundos_ = debounceSegundos > 0.0f ? debounceSegundos : 0.0f;
    acumuladorPoll_ = 0.0f;
    configurado_ = !rutaConfig.empty() || !rutaIndice.empty();

    vigilanteMemory_.reset();
    if (!directorioMemory_.empty()) {
        std::error_code ec;
        if (fs::is_directory(directorioMemory_, ec) && !ec) {
            vigilanteMemory_ = std::make_unique<FileSystemWatcher>(
                directorioMemory_, std::chrono::milliseconds(150));
        }
    }
    marcarConfigSincronizada();
    marcarIndiceSincronizado();
}

void VigilanteArchivosMemory::limpiar() {
    vigilanteMemory_.reset();
    directorioMemory_.clear();
    config_ = EstadoArchivo{};
    indice_ = EstadoArchivo{};
    acumuladorPoll_ = 0.0f;
    configurado_ = false;
}

void VigilanteArchivosMemory::marcarConfigSincronizada() {
    if (vigilanteMemory_) (void)vigilanteMemory_->huboCambiosYConsumir();
    config_.sincronizado = calcularSello(config_.ruta);
    config_.observado = config_.sincronizado;
    config_.pendienteDebounce = false;
    config_.acumuladorDebounce = 0.0f;
}

void VigilanteArchivosMemory::marcarIndiceSincronizado() {
    if (vigilanteMemory_) (void)vigilanteMemory_->huboCambiosYConsumir();
    indice_.sincronizado = calcularSello(indice_.ruta);
    indice_.observado = indice_.sincronizado;
    indice_.pendienteDebounce = false;
    indice_.acumuladorDebounce = 0.0f;
}

bool VigilanteArchivosMemory::evaluarArchivo(EstadoArchivo& estado, float dt,
                                             bool revisarSello) {
    if (estado.ruta.empty()) return false;
    if (revisarSello) {
        const SelloArchivo actual = calcularSello(estado.ruta);
        if (actual != estado.sincronizado) {
            if (!estado.pendienteDebounce || actual != estado.observado) {
                estado.observado = actual;
                estado.pendienteDebounce = true;
                estado.acumuladorDebounce = 0.0f;
            }
        } else {
            estado.pendienteDebounce = false;
            estado.acumuladorDebounce = 0.0f;
        }
    }
    if (estado.pendienteDebounce) {
        estado.acumuladorDebounce += dt;
        if (estado.acumuladorDebounce >= debounceSegundos_) {
            const SelloArchivo actual = calcularSello(estado.ruta);
            if (actual != estado.observado) {
                estado.observado = actual;
                estado.acumuladorDebounce = 0.0f;
                return false;
            }
            estado.pendienteDebounce = false;
            estado.acumuladorDebounce = 0.0f;
            return actual != estado.sincronizado;
        }
    }
    return false;
}

void VigilanteArchivosMemory::actualizar(float dt, bool& outCambioConfig,
                                         bool& outCambioIndice) {
    outCambioConfig = false;
    outCambioIndice = false;
    if (!configurado_) return;
    if (dt < 0.0f) dt = 0.0f;

    bool revisarSello = false;
    const bool vigilanciaNativa =
        vigilanteMemory_ && vigilanteMemory_->tieneVigilanciaNativa();
    if (vigilanteMemory_ && vigilanteMemory_->huboCambiosYConsumir()) {
        revisarSello = true;
    }
    const float intervaloPoll = vigilanciaNativa ? 2.5f : 0.5f;
    acumuladorPoll_ += dt;
    if (acumuladorPoll_ >= intervaloPoll) {
        acumuladorPoll_ = 0.0f;
        revisarSello = true;
    }

    outCambioConfig = evaluarArchivo(config_, dt, revisarSello);
    outCambioIndice = evaluarArchivo(indice_, dt, revisarSello);
}

bool VigilanteArchivosMemory::configCambioEnDisco() const {
    if (config_.ruta.empty()) return false;
    return calcularSello(config_.ruta) != config_.sincronizado;
}

bool VigilanteArchivosMemory::indiceCambioEnDisco() const {
    if (indice_.ruta.empty()) return false;
    return calcularSello(indice_.ruta) != indice_.sincronizado;
}
