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
#include "HiloActual.h"

#include <atomic>
#include <thread>

namespace {
std::atomic<bool> g_hiloPrincipalFijado{false};
std::thread::id g_hiloPrincipal;
}  // namespace

void Hilos::fijarHiloPrincipal() {
    g_hiloPrincipal = std::this_thread::get_id();
    g_hiloPrincipalFijado.store(true, std::memory_order_release);
}

bool Hilos::esHiloPrincipal() {
    if (!g_hiloPrincipalFijado.load(std::memory_order_acquire)) return false;
    return g_hiloPrincipal == std::this_thread::get_id();
}

bool Hilos::hiloPrincipalFijado() {
    return g_hiloPrincipalFijado.load(std::memory_order_acquire);
}
