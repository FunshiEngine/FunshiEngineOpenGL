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
#ifndef SCENES_EDITOR_REGLAS_SIMULACION_H
#define SCENES_EDITOR_REGLAS_SIMULACION_H

// Reglas puras del ciclo de vida de la simulacion (Juego vs Depuracion).
namespace ReglasSimulacion {

// Decide si al detener la simulacion corresponde restaurar el snapshot previo:
// - Modo Juego: siempre se descartan los cambios y se restaura el baseline.
// - Modo Depuracion: se conservan las ediciones del usuario, salvo que durante
//   la simulacion un script haya cambiado a otra escena (para no sobrescribir
//   la escena equivocada al guardar).
inline bool debeRestaurarSnapshotAlDetener(bool eraModoJuego,
                                           bool cambioDeEscena) noexcept {
    return eraModoJuego || cambioDeEscena;
}

}  // namespace ReglasSimulacion

#endif  // SCENES_EDITOR_REGLAS_SIMULACION_H
