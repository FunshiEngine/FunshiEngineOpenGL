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
#include "EditorConfigTestsDetalle.h"

#include "Configuracion/UbicacionMotor.h"

// Ubicacion del editor anotada para la CLI: ida y vuelta, reemplazo,
// archivos rotos y carpetas que ya no existen.
void seccion26(const fs::path& base) {
    const fs::path raiz = base / "ubicacion" / "FunshiEngine-DATA";
    fs::create_directories(raiz);
    const std::string archivo = (base / "ubicacion" / "usuario" / "ubicacion-motor.json").string();

    UbicacionMotor::Datos datos;
    datos.raizDatos = raiz.string();
    datos.ejecutable = (base / "bin" / "FunshiEngineGL").string();
    std::string error;
    CHECK(UbicacionMotor::anotar(archivo, datos, error),
          "anota la ubicacion y crea la carpeta del archivo");
    UbicacionMotor::Datos leidos;
    CHECK(UbicacionMotor::leer(archivo, leidos) &&
              fs::equivalent(leidos.raizDatos, raiz) && leidos.ejecutable == datos.ejecutable,
          "lee la misma carpeta de datos y el mismo ejecutable");
    CHECK(!fs::exists(archivo + ".tmp"), "no deja el temporal");

    const fs::path otra = base / "ubicacion" / "Otra-DATA";
    fs::create_directories(otra);
    datos.raizDatos = otra.string();
    CHECK(UbicacionMotor::anotar(archivo, datos, error), "reemplaza una ubicacion anterior");
    CHECK(UbicacionMotor::leer(archivo, leidos) && fs::equivalent(leidos.raizDatos, otra),
          "lee la ubicacion nueva");

    fs::remove_all(otra);
    CHECK(!UbicacionMotor::leer(archivo, leidos),
          "una carpeta de datos que ya no existe no cuenta");
    {
        std::ofstream roto(archivo, std::ios::trunc);
        roto << "{ esto no es json";
    }
    CHECK(!UbicacionMotor::leer(archivo, leidos), "un archivo roto no cuenta");
    CHECK(!UbicacionMotor::leer((base / "no-existe.json").string(), leidos),
          "sin archivo no hay ubicacion");
    CHECK(!UbicacionMotor::anotar("", datos, error) && !error.empty(),
          "sin archivo no se anota y se dice por que");
    const std::string porDefecto = UbicacionMotor::archivoPorDefecto();
    CHECK(porDefecto.empty() ||
              fs::path(porDefecto).filename() == "ubicacion-motor.json",
          "el archivo por defecto vive en la carpeta de datos por usuario");
}
