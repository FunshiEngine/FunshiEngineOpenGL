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
#ifndef VENTANA_RENDIMIENTO_GUI_H
#define VENTANA_RENDIMIENTO_GUI_H

#include <functional>
#include <string>

struct ConfigRendimiento;

// Ventana "Rendimiento del proyecto": perfil e interruptores de dibujado,
// calidad, sombras y fisica (Memory/Rendimiento.json).
namespace VentanaRendimientoGUI {

void dibujar(bool& abierta, ConfigRendimiento& config,
             const std::function<bool()>& guardar,
             const std::function<void(const std::string&)>& mostrarMensaje);

} // namespace VentanaRendimientoGUI

#endif // VENTANA_RENDIMIENTO_GUI_H
