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
#ifndef COMANDO_AGRUPADO_H
#define COMANDO_AGRUPADO_H

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "IComando.h"

// Varios comandos que se hacen y se deshacen como uno solo: ejecutar los
// aplica en orden y deshacer los revierte en el orden inverso.
class ComandoAgrupado : public IComando {
public:
    explicit ComandoAgrupado(std::string descripcion) : descripcion_(std::move(descripcion)) {}

    void agregar(std::unique_ptr<IComando> comando) {
        if (comando) comandos_.push_back(std::move(comando));
    }
    bool vacio() const noexcept { return comandos_.empty(); }
    std::size_t cantidad() const noexcept { return comandos_.size(); }

    void ejecutar() override {
        for (auto& c : comandos_) c->ejecutar();
    }
    void deshacer() override {
        for (auto it = comandos_.rbegin(); it != comandos_.rend(); ++it) (*it)->deshacer();
    }
    std::string descripcion() const override { return descripcion_; }

private:
    std::string descripcion_;
    std::vector<std::unique_ptr<IComando>> comandos_;
};

#endif
