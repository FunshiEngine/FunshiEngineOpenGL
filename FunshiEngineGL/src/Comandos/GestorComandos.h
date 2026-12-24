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
#ifndef GESTOR_COMANDOS_H
#define GESTOR_COMANDOS_H

#include <memory>
#include <vector>
#include <string>

#include "IComando.h"

class GestorComandos {
private:
    std::vector<std::unique_ptr<IComando>> historialDeshacer;
    std::vector<std::unique_ptr<IComando>> historialRehacer;
    size_t maxHistorial = 50;

public:
    GestorComandos() = default;
    ~GestorComandos() = default;

    void ejecutar(std::unique_ptr<IComando> comando) {
        comando->ejecutar();
        historialDeshacer.push_back(std::move(comando));
        if (historialDeshacer.size() > maxHistorial) {
            historialDeshacer.erase(historialDeshacer.begin());
        }
        historialRehacer.clear();
    }

    // Devuelven la descripcion del comando sobre el que se aplico, o cadena
    // vacia si la pila estaba vacia: permite que la UI avise (barra de estado)
    // que cambio tomo el estado, igual que hace Ctrl+S al guardar.
    std::string deshacer() {
        if (historialDeshacer.empty()) return std::string();
        auto cmd = std::move(historialDeshacer.back());
        historialDeshacer.pop_back();
        const std::string descripcion = cmd->descripcion();
        cmd->deshacer();
        historialRehacer.push_back(std::move(cmd));
        return descripcion;
    }

    std::string rehacer() {
        if (historialRehacer.empty()) return std::string();
        auto cmd = std::move(historialRehacer.back());
        historialRehacer.pop_back();
        const std::string descripcion = cmd->descripcion();
        cmd->ejecutar();
        historialDeshacer.push_back(std::move(cmd));
        return descripcion;
    }

    // Apila un comando cuyo efecto ya esta aplicado (no lo ejecuta). Lo usa
    // la edicion de varios objetos: la replica se hizo en vivo mientras se
    // arrastraba y al soltar solo falta poder deshacerla.
    void registrar(std::unique_ptr<IComando> comando) {
        if (!comando) return;
        historialDeshacer.push_back(std::move(comando));
        if (historialDeshacer.size() > maxHistorial) {
            historialDeshacer.erase(historialDeshacer.begin());
        }
        historialRehacer.clear();
    }

    // El ultimo comando de la pila de deshacer (nullptr si no hay).
    const IComando* ultimo() const noexcept {
        return historialDeshacer.empty() ? nullptr : historialDeshacer.back().get();
    }

    // Saca el ultimo comando de la pila sin deshacerlo, para agruparlo con
    // otro (ver ComandoAgrupado).
    std::unique_ptr<IComando> extraerUltimo() {
        if (historialDeshacer.empty()) return nullptr;
        auto cmd = std::move(historialDeshacer.back());
        historialDeshacer.pop_back();
        return cmd;
    }

    bool puedeDeshacer() const noexcept { return !historialDeshacer.empty(); }
    bool puedeRehacer() const noexcept { return !historialRehacer.empty(); }
    size_t cantidadDeshacer() const noexcept { return historialDeshacer.size(); }

    void limpiar() {
        historialDeshacer.clear();
        historialRehacer.clear();
    }

    // Descarta los comandos apilados durante una simulacion descartada al
    // restaurar el snapshot inicial. Si el usuario deshizo por debajo de la
    // marca previa o desplazo el tope de historial, limpia ambas pilas para
    // evitar comandos desfasados respecto al estado restaurado.
    void descartarHastaMarca(size_t cantidadPrevia,
                             const IComando* ultimoPrevio) {
        if (cantidadPrevia == 0) {
            limpiar();
            return;
        }
        if (historialDeshacer.size() >= cantidadPrevia &&
            historialDeshacer[cantidadPrevia - 1].get() == ultimoPrevio) {
            if (historialDeshacer.size() > cantidadPrevia) {
                historialDeshacer.resize(cantidadPrevia);
                historialRehacer.clear();
            }
            return;
        }
        limpiar();
    }

    size_t getMaxHistorial() const noexcept { return maxHistorial; }
    void setMaxHistorial(size_t max) noexcept { maxHistorial = max; }
};

#endif