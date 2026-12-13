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
// Servicios de tareas para scripts (v20) y la guardia del hilo principal.
// Cabecera liviana: la usan las tablas de servicios y las pruebas sin traer
// todo ScriptGameObjectDetalle.h.

#pragma once

namespace MotorScript {

int serviciosTareaEnSegundoPlano(void (*trabajo)(void*), void (*alTerminar)(void*),
                                 void (*liberar)(void*), void* datos);
int serviciosTareaEnHiloPrincipal(void (*funcion)(void*), void (*liberar)(void*),
                                  void* datos);
int serviciosTareaDespues(float segundos, void (*funcion)(void*),
                          void (*liberar)(void*), void* datos);
bool serviciosTareaCancelar(int id);
bool serviciosTareaCancelada();
bool serviciosEsHiloPrincipal();
// false (y un aviso, una vez) si se llama desde un hilo que no es el
// principal: los servicios y la api del objeto no son seguros ahi.
bool enHiloPrincipalScript(const char* servicio);

}  // namespace MotorScript
