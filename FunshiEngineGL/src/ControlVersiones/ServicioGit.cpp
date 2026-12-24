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
#include "ServicioGit.h"

#include <utility>

namespace ControlVersiones {

ServicioGit::~ServicioGit() { esperar(); }

void ServicioGit::esperar() {
    if (hilo_.joinable()) hilo_.join();
}

void ServicioGit::fijarCarpeta(const std::string& carpeta) {
    esperar();
    carpeta_ = carpeta;
    std::lock_guard<std::mutex> lock(mutex_);
    info_ = InfoGit();
    ultimo_ = ResultadoGit();
}

InfoGit ServicioGit::leerInfo(const GitProyecto& git) {
    InfoGit i;
    i.gitDisponible = git.gitDisponible();
    if (!i.gitDisponible) return i;
    i.ghDisponible = git.ghDisponible();
    i.estado = git.estado();
    if (!i.estado.esRepositorio) return i;
    i.tieneAutor = git.tieneAutor();
    const ResultadoGit remoto = git.git({"remote", "get-url", "origin"});
    if (remoto.ok()) {
        i.remoto = remoto.salida;
        while (!i.remoto.empty() && (i.remoto.back() == '\n' || i.remoto.back() == '\r'))
            i.remoto.pop_back();
    }
    if (!i.estado.sinCommits) i.historial = git.historial(20);
    return i;
}

bool ServicioGit::pedir(std::function<ResultadoGit(const GitProyecto&)> operacion) {
    if (carpeta_.empty() || ocupado_.exchange(true)) return false;
    esperar();
    hilo_ = std::thread([this, operacion = std::move(operacion)]() {
        const GitProyecto git(carpeta_);
        ResultadoGit r;
        bool hubo = false;
        if (operacion) {
            r = operacion(git);
            hubo = true;
        }
        InfoGit i = leerInfo(git);
        {
            std::lock_guard<std::mutex> lock(mutex_);
            info_ = std::move(i);
            if (hubo) ultimo_ = std::move(r);
        }
        ++terminadas_;
        ocupado_ = false;
    });
    return true;
}

bool ServicioGit::refrescar() { return pedir(nullptr); }

InfoGit ServicioGit::info() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return info_;
}

ResultadoGit ServicioGit::ultimoResultado() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return ultimo_;
}

}  // namespace ControlVersiones
