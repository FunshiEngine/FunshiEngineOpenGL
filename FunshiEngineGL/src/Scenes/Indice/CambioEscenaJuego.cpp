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
#include "CambioEscenaJuego.h"

#include <iostream>

namespace {
const std::string kVacio;
}

void CambioEscenaJuego::iniciar(CatalogoEscenasJuego::Catalogo catalogo) {
    catalogo_ = std::move(catalogo);
    inicio_ = catalogo_.actual;
    actual_ = catalogo_.actual;
    pendiente_.clear();
    enJuego_ = true;
}

void CambioEscenaJuego::terminar() {
    catalogo_ = {};
    inicio_.clear();
    actual_.clear();
    pendiente_.clear();
    enJuego_ = false;
}

bool CambioEscenaJuego::solicitar(const std::string& nombreOId) {
    if (!enJuego_ || actual_.empty()) return false;
    const CatalogoEscenasJuego::Escena* escena =
        CatalogoEscenasJuego::buscar(catalogo_, nombreOId);
    if (!escena) {
        std::cerr << "[escena] no hay ninguna escena '" << nombreOId << "'\n";
        return false;
    }
    if (!pendiente_.empty()) {
        std::cerr << "[escena] ya se pidio pasar a '" << nombreDe(pendiente_)
                  << "' en este frame; se ignora el pedido de '" << escena->nombre
                  << "'\n";
        return false;
    }
    if (disponible_ && !disponible_(*escena)) {
        std::cerr << "[escena] la escena '" << escena->nombre
                  << "' no tiene archivos guardados\n";
        return false;
    }
    pendiente_ = escena->id;
    return true;
}

bool CambioEscenaJuego::solicitarIndice(int indice) {
    if (indice < 0 || indice >= cantidad()) {
        if (enJuego_)
            std::cerr << "[escena] no hay escena en la posicion " << indice << '\n';
        return false;
    }
    return solicitar(catalogo_.escenas[static_cast<std::size_t>(indice)].id);
}

bool CambioEscenaJuego::recargar() {
    if (actual_.empty()) return false;
    return solicitar(actual_);
}

std::string CambioEscenaJuego::tomarPendiente() {
    std::string id = std::move(pendiente_);
    pendiente_.clear();
    return id;
}

const std::string& CambioEscenaJuego::actualNombre() const { return nombreDe(actual_); }

int CambioEscenaJuego::actualIndice() const {
    for (std::size_t i = 0; i < catalogo_.escenas.size(); ++i)
        if (catalogo_.escenas[i].id == actual_) return static_cast<int>(i);
    return -1;
}

const std::string& CambioEscenaJuego::nombre(int indice) const {
    if (indice < 0 || indice >= cantidad()) return kVacio;
    return catalogo_.escenas[static_cast<std::size_t>(indice)].nombre;
}

const std::string& CambioEscenaJuego::nombreDe(const std::string& id) const {
    if (id.empty()) return kVacio;
    const CatalogoEscenasJuego::Escena* e = CatalogoEscenasJuego::porId(catalogo_, id);
    return e ? e->nombre : kVacio;
}

bool CambioEscenaJuego::existe(const std::string& nombreOId) const {
    return !nombreOId.empty() && CatalogoEscenasJuego::buscar(catalogo_, nombreOId) != nullptr;
}
