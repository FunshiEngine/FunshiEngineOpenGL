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
#include "VigilanteEscenaExterna.h"

#include "../FileManager/FileSystemWatcher.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>

#if defined(_WIN32)
#include <process.h>
#include <windows.h>
#else
#include <cerrno>
#include <csignal>
#include <unistd.h>
#endif

namespace fs = std::filesystem;

namespace {

int pidActual() noexcept {
#if defined(_WIN32)
    return static_cast<int>(_getpid());
#else
    return static_cast<int>(getpid());
#endif
}

bool procesoEstaVivo(int pid) noexcept {
    if (pid <= 0) return false;
#if defined(_WIN32)
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE,
                           static_cast<DWORD>(pid));
    if (!h) return false;
    DWORD code = 0;
    const bool vivo = GetExitCodeProcess(h, &code) && code == STILL_ACTIVE;
    CloseHandle(h);
    return vivo;
#else
    if (kill(static_cast<pid_t>(pid), 0) == 0) return true;
    return errno == EPERM;
#endif
}

void acumularArchivo(const fs::path& ruta,
                     VigilanteEscenaExterna::SelloEscena& sello) {
    std::error_code ec;
    if (!fs::is_regular_file(ruta, ec) || ec) return;
    const auto wt = fs::last_write_time(ruta, ec);
    if (!ec) {
        const auto ns = std::chrono::duration_cast<std::chrono::nanoseconds>(
                            wt.time_since_epoch())
                            .count();
        if (ns > sello.maxMtimeNs) sello.maxMtimeNs = ns;
    }
    const auto sz = fs::file_size(ruta, ec);
    if (!ec) sello.bytesTotales += static_cast<std::uint64_t>(sz);
    ++sello.cantidadArchivos;
}

std::string rutaManifiestoDesdeTxt(const std::string& pathTxt) {
    const std::string sufijo = "BBDDObjetos.txt";
    if (pathTxt.size() >= sufijo.size() &&
        pathTxt.compare(pathTxt.size() - sufijo.size(), sufijo.size(),
                        sufijo) == 0) {
        return pathTxt.substr(0, pathTxt.size() - sufijo.size()) +
               "SceneAssets.json";
    }
    return {};
}

}  // namespace

VigilanteEscenaExterna::VigilanteEscenaExterna() = default;

VigilanteEscenaExterna::~VigilanteEscenaExterna() { limpiarBanderaDirty(); }

std::string VigilanteEscenaExterna::rutaBanderaDirty(
    const std::string& directorioMemory) {
    if (directorioMemory.empty()) return {};
    return (fs::path(directorioMemory) / ".editor_dirty").string();
}

VigilanteEscenaExterna::SelloEscena VigilanteEscenaExterna::calcularSelloDisco(
    const std::string& pathTxt, const std::string& semiPath) {
    SelloEscena sello;
    if (!pathTxt.empty()) {
        acumularArchivo(fs::path(pathTxt), sello);
        const std::string manifiesto = rutaManifiestoDesdeTxt(pathTxt);
        if (!manifiesto.empty()) acumularArchivo(fs::path(manifiesto), sello);
    }
    if (!semiPath.empty()) {
        std::error_code ec;
        const fs::path dirScene(semiPath);
        if (fs::is_directory(dirScene, ec) && !ec) {
            for (const auto& entry : fs::directory_iterator(dirScene, ec)) {
                if (ec) break;
                if (entry.is_regular_file(ec) &&
                    entry.path().extension() == ".db") {
                    acumularArchivo(entry.path(), sello);
                }
            }
        }
    }
    return sello;
}

void VigilanteEscenaExterna::configurar(const std::string& directorioMemory,
                                        const std::string& pathTxt,
                                        const std::string& semiPath,
                                        float debounceSegundos) {
    if (directorioMemory_ != directorioMemory) {
        limpiarBanderaDirty();
    }
    directorioMemory_ = directorioMemory;
    pathTxt_ = pathTxt;
    semiPath_ = semiPath;
    debounceSegundos_ = debounceSegundos > 0.0f ? debounceSegundos : 0.0f;
    acumuladorDebounce_ = 0.0f;
    acumuladorPoll_ = 0.0f;
    cambioPendienteDebounce_ = false;
    cambiosSinGuardar_ = false;
    configurado_ = !pathTxt_.empty() || !semiPath_.empty();

    vigilanteBinarios_.reset();
    if (!directorioMemory_.empty()) {
        const fs::path dirBin = fs::path(directorioMemory_) / "Binarios";
        std::error_code ec;
        if (fs::is_directory(dirBin, ec) && !ec) {
            vigilanteBinarios_ = std::make_unique<FileSystemWatcher>(
                dirBin.string(), std::chrono::milliseconds(150));
        }
    }
    marcarSincronizadoConDisco();
}

void VigilanteEscenaExterna::marcarSincronizadoConDisco() {
    if (vigilanteBinarios_) {
        (void)vigilanteBinarios_->huboCambiosYConsumir();
    }
    selloSincronizado_ = calcularSelloDisco(pathTxt_, semiPath_);
    selloObservado_ = selloSincronizado_;
    cambioPendienteDebounce_ = false;
    acumuladorDebounce_ = 0.0f;
}

void VigilanteEscenaExterna::fijarCambiosSinGuardar(bool sucia) {
    if (cambiosSinGuardar_ == sucia) return;
    cambiosSinGuardar_ = sucia;
    const std::string ruta = rutaBanderaDirty(directorioMemory_);
    if (ruta.empty()) return;

    std::error_code ec;
    if (sucia) {
        fs::create_directories(fs::path(ruta).parent_path(), ec);
        std::ofstream out(ruta, std::ios::trunc);
        if (out.is_open()) {
            out << "pid=" << pidActual() << "\n";
        }
    } else {
        fs::remove(ruta, ec);
    }
}

void VigilanteEscenaExterna::limpiarBanderaDirty() {
    cambiosSinGuardar_ = false;
    const std::string ruta = rutaBanderaDirty(directorioMemory_);
    if (ruta.empty()) return;
    std::error_code ec;
    fs::remove(ruta, ec);
}

bool VigilanteEscenaExterna::actualizarYDetectarCambioExterno(float dt) {
    if (!configurado_) return false;
    if (dt < 0.0f) dt = 0.0f;

    bool revisarSello = false;
    const bool vigilanciaNativa =
        vigilanteBinarios_ && vigilanteBinarios_->tieneVigilanciaNativa();
    if (vigilanteBinarios_ && vigilanteBinarios_->huboCambiosYConsumir()) {
        revisarSello = true;
    }
    const float intervaloPoll = vigilanciaNativa ? 2.5f : 0.35f;
    acumuladorPoll_ += dt;
    if (acumuladorPoll_ >= intervaloPoll) {
        acumuladorPoll_ = 0.0f;
        revisarSello = true;
    }

    if (revisarSello) {
        const SelloEscena actual = calcularSelloDisco(pathTxt_, semiPath_);
        if (actual != selloSincronizado_) {
            if (!cambioPendienteDebounce_ || actual != selloObservado_) {
                selloObservado_ = actual;
                cambioPendienteDebounce_ = true;
                acumuladorDebounce_ = 0.0f;
            }
        } else {
            cambioPendienteDebounce_ = false;
            acumuladorDebounce_ = 0.0f;
        }
    }

    if (cambioPendienteDebounce_) {
        acumuladorDebounce_ += dt;
        if (acumuladorDebounce_ >= debounceSegundos_) {
            const SelloEscena actual = calcularSelloDisco(pathTxt_, semiPath_);
            if (actual != selloObservado_) {
                // Todavia se esta escribiendo un lote en disco: reiniciar ventana.
                selloObservado_ = actual;
                acumuladorDebounce_ = 0.0f;
                return false;
            }
            cambioPendienteDebounce_ = false;
            acumuladorDebounce_ = 0.0f;
            return actual != selloSincronizado_;
        }
    }
    return false;
}

bool VigilanteEscenaExterna::hayCambiosSinGuardarEnDisco(
    const std::string& directorioMemory, int* outPid) {
    if (outPid) *outPid = 0;
    const std::string ruta = rutaBanderaDirty(directorioMemory);
    if (ruta.empty()) return false;

    std::error_code ec;
    if (!fs::exists(ruta, ec) || ec) return false;

    std::ifstream in(ruta);
    if (!in.is_open()) return false;
    int pid = 0;
    std::string linea;
    while (std::getline(in, linea)) {
        if (linea.rfind("pid=", 0) == 0) {
            try {
                pid = std::stoi(linea.substr(4));
            } catch (...) {
                pid = 0;
            }
            break;
        }
    }
    in.close();

    if (pid > 0 && !procesoEstaVivo(pid)) {
        // Bandera huerfana de una sesion que crasheo: limpiar automaticamente.
        fs::remove(ruta, ec);
        return false;
    }
    if (outPid) *outPid = pid;
    return true;
}
