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
#ifndef GUI_TEMA_ESCALAINTERFAZ_H
#define GUI_TEMA_ESCALAINTERFAZ_H

// Escala de la interfaz del editor: la del monitor (DPI del sistema) o la que
// el usuario elige en Opciones. TemaEditor la aplica al armar el estilo
// (tamanos con ScaleAllSizes y fuente con FontScaleDpi), asi la GUI no queda
// aplastada en pantallas de alta densidad ni gigante en las chicas.
namespace EscalaInterfaz {

// Preferencia de Opciones: 0 = automatica (la del monitor); otro valor es el
// factor elegido (1.0 = 100 %).
void fijarPreferencia(float factor);
float preferencia();

// Escala que informa el sistema para el monitor de la ventana.
void fijarEscalaDelMonitor(float escala);

// Escala en uso, acotada a [0.5, 4].
float vigente();

// true si la escala vigente cambio desde la ultima consulta (para reaplicar el
// estilo una sola vez, fuera de un frame de ImGui).
bool tomarCambio();

}  // namespace EscalaInterfaz

#endif
