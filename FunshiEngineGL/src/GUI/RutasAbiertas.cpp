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
#include "RutasAbiertas.h"

#include <atomic>
#include <system_error>

namespace RutasAbiertas {

namespace {
std::atomic<std::size_t> formasCalculadas_{0};
}  // namespace

std::filesystem::path formaCanonica(const std::string& ruta) {
    formasCalculadas_.fetch_add(1, std::memory_order_relaxed);
    std::error_code ec;
    return std::filesystem::weakly_canonical(ruta, ec);
}

std::size_t formasCalculadas() noexcept {
    return formasCalculadas_.load(std::memory_order_relaxed);
}

const std::filesystem::path& FormaCacheada::de(const std::string& ruta) {
    if (!calculada_ || ruta != ruta_) {
        ruta_ = ruta;
        forma_ = formaCanonica(ruta);
        calculada_ = true;
    }
    return forma_;
}

bool coinciden(const std::string& ruta, const std::filesystem::path& formaRuta,
               const std::string& abierta, FormaCacheada& formaAbierta) {
    if (abierta.empty()) return false;
    if (ruta == abierta) return true;
    return formaRuta == formaAbierta.de(abierta);
}

void calcularFormas(const std::vector<std::string>& rutas,
                    std::vector<std::filesystem::path>& formas) {
    formas.clear();
    formas.reserve(rutas.size());
    for (const std::string& ruta : rutas) formas.push_back(formaCanonica(ruta));
}

bool Consulta::coincide(const std::string& abierta, FormaCacheada& formaAbierta) {
    if (abierta.empty()) return false;
    if (ruta_ == abierta) return true;
    if (!calculada_) {
        forma_ = formaCanonica(ruta_);
        calculada_ = true;
    }
    return forma_ == formaAbierta.de(abierta);
}

bool coinciden(const std::string& ruta, const std::string& abierta) {
    if (abierta.empty()) return false;
    if (ruta == abierta) return true;
    return formaCanonica(ruta) == formaCanonica(abierta);
}

}  // namespace RutasAbiertas
