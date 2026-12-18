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
#ifndef DESCUBRIMIENTO_SCRIPTS_H
#define DESCUBRIMIENTO_SCRIPTS_H

#include <string>
#include <vector>

struct ScriptDescubierto {
    std::string rutaAbsoluta;
    std::string rutaRelativa;
    std::string clase;
    std::string lenguaje;
    std::string nombreTarget;
};

namespace DescubrimientoScripts {

// Genera un nombre de target CMake valido, determinista y libre de colisiones
// para una combinacion (rutaRelativa, clase).
std::string nombreTargetSeguro(const std::string& rutaRelativa,
                               const std::string& clase);

// Extrae pares (rutaRelativa, clase) de componentes Script presentes en
// archivos binarios ObjectN*.db y *.prefab mediante escaneo de solo lectura.
void extraerReferenciasBinarias(
    const std::string& rutaArchivo,
    std::vector<std::pair<std::string, std::string>>& salida);

// Descubre todos los scripts del proyecto (.cpp, .java, .kt, .rs) combinando
// el arbol de src<Proyecto>/Scripts/, las escenas y los prefabs.
std::vector<ScriptDescubierto> descubrirEnProyecto(
    const std::string& dirSrcProyecto,
    const std::string& dirBinariosEscenas);

// Genera el bloque CMake que compila cada script C++ descubierto como biblioteca
// dinamica MODULE en <buildDir>/scripts_bin_cpp/ con la misma ABI/CRT del motor.
std::string generarBloqueCMakeScriptsCpp(
    const std::vector<ScriptDescubierto>& scripts,
    const std::string& engineSrcNorm,
    const std::string& dirSrcProyectoNorm,
    bool objetivoWindows);

} // namespace DescubrimientoScripts

#endif // DESCUBRIMIENTO_SCRIPTS_H
