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
#ifndef MOTOR_INTERFAZ_KOTLIN_H
#define MOTOR_INTERFAZ_KOTLIN_H

#include <cstdint>
#include <string>

struct CapaInterfaz;
class EstadoInterfazCompartido;

// Runtime de capas Kotlin UI (InterfazKotlin DSL): compila el .kt via
// BackendKotlin, instancia la subclase en la JVM/ART compartida con Cargador
// child-first (hot reload), reconcilia los widgets hacia CapaInterfaz::lienzoNativo
// solo cuando hay cambios (dirty tracking) y despacha eventos onClick/onHover.
namespace MotorInterfazKotlin {

bool sincronizarCapa(CapaInterfaz& capa,
                     EstadoInterfazCompartido& estadoCompartido,
                     float anchoPantalla, float altoPantalla);

bool despacharEvento(CapaInterfaz& capa,
                     EstadoInterfazCompartido& estadoCompartido,
                     const std::string& idWidget,
                     const std::string& tipoEvento);

void destruirInstancia(std::uint64_t handle);

void limpiarTodas();

}  // namespace MotorInterfazKotlin

#endif  // MOTOR_INTERFAZ_KOTLIN_H
