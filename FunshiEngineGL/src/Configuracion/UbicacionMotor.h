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
#include <vector>

// Donde esta el editor y registro compartido de herramientas del ecosistema.
//
// Cada herramienta publica su propio archivo atomico en
// <FUNSHI_HOME>/registry/<tool>.json (engine, cli, assets, ai, mcp) para
// evitar colisiones entre procesos. Ademas el editor mantiene el archivo
// legacy ubicacion-motor.json por retrocompatibilidad con versiones previas.
namespace UbicacionMotor {

struct Datos {
    std::string raizDatos;   // FunshiEngine-DATA del editor
    std::string ejecutable;  // ruta del ejecutable del editor
};

struct RegistroHerramienta {
    std::string tool;        // engine | cli | assets | ai | mcp
    std::string version;     // version de la herramienta (opcional)
    std::string ejecutable;  // ruta al ejecutable o binario principal
    std::string raizDatos;   // raiz de datos efectiva (si aplica)
    std::string comando;     // comando de lanzamiento (ej. servidor MCP stdio)
    std::vector<std::string> args;
    std::string transporte;  // ej. "stdio" para MCP
};

// <carpeta de datos por usuario>/ubicacion-motor.json; vacia si el proceso no
// tiene carpeta de usuario.
std::string archivoPorDefecto();

// <FUNSHI_HOME>/registry y <FUNSHI_HOME>/registry/<tool>.json.
std::string directorioRegistro();
std::string archivoRegistroHerramienta(const std::string& tool);

// Escribe el archivo de forma atomica (temporal + renombrar). false con el
// motivo en `error` si no se pudo.
bool anotar(const std::string& archivo, const Datos& datos, std::string& error);

// Lee el archivo (acepta tanto el formato legacy ubicacion-motor.json como
// registry/engine.json). false si no existe, no se entiende o su carpeta de
// datos ya no existe.
bool leer(const std::string& archivo, Datos& datos);

// Registra o lee una herramienta en el registro del ecosistema (escritura atomica).
bool anotarHerramienta(const std::string& archivo, const RegistroHerramienta& reg, std::string& error);
bool leerHerramienta(const std::string& archivo, RegistroHerramienta& reg);

// Anota la carpeta de datos y el ejecutable de este proceso en
// <FUNSHI_HOME>/registry/engine.json y en el archivo legacy ubicacion-motor.json.
// Lo llama solo el editor al arrancar.
bool anotarEsteProceso(std::string& error);

}  // namespace UbicacionMotor

#endif  // CONFIGURACION_UBICACIONMOTOR_H
