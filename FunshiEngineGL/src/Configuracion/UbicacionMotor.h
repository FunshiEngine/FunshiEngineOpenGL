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
#ifndef CONFIGURACION_UBICACIONMOTOR_H
#define CONFIGURACION_UBICACIONMOTOR_H

#include <string>

// Donde esta el editor y cual es su carpeta de datos.
//
// Cada ejecutable resuelve su carpeta de datos junto a si mismo, asi que la
// CLI (compilada en otra carpeta) y el editor terminaban con carpetas de
// proyectos distintas. El editor anota la suya al arrancar en un archivo fijo
// por usuario; la CLI la lee y, si nadie configuro otra, usa la misma.
namespace UbicacionMotor {

struct Datos {
    std::string raizDatos;   // FunshiEngine-DATA del editor
    std::string ejecutable;  // ruta del ejecutable del editor
};

// <carpeta de datos por usuario>/ubicacion-motor.json; vacia si el proceso no
// tiene carpeta de usuario.
std::string archivoPorDefecto();

// Escribe el archivo de forma atomica (temporal + renombrar). false con el
// motivo en `error` si no se pudo.
bool anotar(const std::string& archivo, const Datos& datos, std::string& error);

// Lee el archivo. false si no existe, no se entiende o su carpeta de datos ya
// no existe (un editor borrado o movido no cuenta).
bool leer(const std::string& archivo, Datos& datos);

// Anota la carpeta de datos y el ejecutable de este proceso en el archivo por
// defecto. Lo llama solo el editor al arrancar.
bool anotarEsteProceso(std::string& error);

}  // namespace UbicacionMotor

#endif  // CONFIGURACION_UBICACIONMOTOR_H
