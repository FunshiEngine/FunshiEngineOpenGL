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
#include "EventBus.h"

#include <utility>
#include <vector>

namespace {
struct GuardProfundidad {
    int& contador;
    explicit GuardProfundidad(int& c) noexcept : contador(c) { ++contador; }
    ~GuardProfundidad() { --contador; }
};
} // namespace

std::size_t EventBus::subscribe(Callback callback) {
    const std::size_t token = nextToken_++;
    auto entrada = std::make_shared<Entrada>();
    entrada->callback = std::move(callback);
    listeners_.emplace(token, std::move(entrada));
    return token;
}

void EventBus::unsubscribe(std::size_t token) {
    auto it = listeners_.find(token);
    if (it == listeners_.end()) return;
    if (it->second) it->second->activa = false;
    listeners_.erase(it);
}

void EventBus::publish(const SceneEvent& event) {
    if (profundidadEmision_ >= kMaxProfundidadEmision) return;
    GuardProfundidad guard(profundidadEmision_);

    std::vector<std::shared_ptr<Entrada>> snapshot;
    snapshot.reserve(listeners_.size());
    for (const auto& par : listeners_) {
        if (par.second && par.second->activa) snapshot.push_back(par.second);
    }

    for (const auto& entrada : snapshot) {
        if (entrada && entrada->activa && entrada->callback) {
            entrada->callback(event);
        }
    }
}
