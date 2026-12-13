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
// Servicios de tareas para scripts (v20): trabajo en segundo plano, vuelta al
// hilo principal y esperas, sobre ScriptRuntime::tareas(). El dueno de cada
// tarea es el script cuyo codigo la pide (TareasScript::duenoActual).

#include "ScriptServiciosTareas.h"
#include "ScriptRuntime.h"
#include "../Hilos/HiloActual.h"
#include "../Hilos/TareasScript.h"

#include <iostream>
#include <mutex>
#include <set>
#include <string>

namespace MotorScript {

namespace {

using FuncionC = void (*)(void*);

TareasScript::Funcion envolver(FuncionC funcion, void* datos) {
    if (!funcion) return {};
    return [funcion, datos] { funcion(datos); };
}

}  // namespace

bool enHiloPrincipalScript(const char* servicio) {
    if (!Hilos::hiloPrincipalFijado() || Hilos::esHiloPrincipal()) return true;
    static std::mutex candado;
    static std::set<std::string> avisados;
    const std::string nombre = servicio ? servicio : "servicios";
    bool avisar = false;
    {
        std::lock_guard<std::mutex> lock(candado);
        avisar = avisados.insert(nombre).second;
    }
    if (avisar)
        std::cerr << "[scripts] un servicio del motor o del objeto se llamo "
                     "desde otro hilo y no hizo nada: se usan solo en el hilo "
                     "principal (en alTerminar o con enHiloPrincipal).\n";
    return false;
}

int serviciosTareaEnSegundoPlano(void (*trabajo)(void*), void (*alTerminar)(void*),
                                 void (*liberar)(void*), void* datos) {
    return ScriptRuntime::tareas().enSegundoPlano(
        TareasScript::duenoActual(), envolver(trabajo, datos),
        envolver(alTerminar, datos), envolver(liberar, datos));
}

int serviciosTareaEnHiloPrincipal(void (*funcion)(void*), void (*liberar)(void*),
                                  void* datos) {
    return ScriptRuntime::tareas().enHiloPrincipal(
        TareasScript::duenoActual(), envolver(funcion, datos), envolver(liberar, datos));
}

int serviciosTareaDespues(float segundos, void (*funcion)(void*),
                          void (*liberar)(void*), void* datos) {
    return ScriptRuntime::tareas().despues(TareasScript::duenoActual(), segundos,
                                           envolver(funcion, datos),
                                           envolver(liberar, datos));
}

bool serviciosTareaCancelar(int id) { return ScriptRuntime::tareas().cancelar(id); }

bool serviciosTareaCancelada() { return TareasScript::canceladaActual(); }

bool serviciosEsHiloPrincipal() {
    return !Hilos::hiloPrincipalFijado() || Hilos::esHiloPrincipal();
}

}  // namespace MotorScript
