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
#ifndef TEMASGUARDADOS_H
#define TEMASGUARDADOS_H

#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "Apariencia.h"

// ============================================================================
// Temas guardados del editor.
//
// Un tema es la parte "de color" del perfil de apariencia: tema claro u
// oscuro, blanco y negro, acento, cielo del viewport y colores personalizados.
// El radio del difuminado no viaja con el tema, porque es una preferencia de
// la vista y no de los colores.
//
// Cada tema es un .json en la carpeta de temas del editor, con el formato
// {"version": 1, "nombre": "...", "apariencia": {...}} donde "apariencia"
// tiene el mismo formato que el de la configuracion general. Exportar escribe
// ese mismo archivo en otra ruta e importar lo valida: descarta lo que no
// conoce y acota los colores a [0, 1].
// ============================================================================
namespace TemasGuardados {

inline constexpr int kVersion = 1;

struct Tema {
    std::string nombre;
    Apariencia apariencia;
};

// Carpeta por defecto: <Configuraciones>/Temas.
std::string carpetaPorDefecto();

// Nombre de archivo seguro para un tema (sin separadores ni caracteres que
// los sistemas de archivos rechazan). Devuelve "" si no queda nada usable.
std::string nombreArchivo(const std::string& nombre);

// Serializa / lee un tema. desdeJson parte de 'base' (el perfil actual) y solo
// pisa lo que trae el tema, asi el radio del difuminado se conserva.
nlohmann::json aJson(const std::string& nombre, const Apariencia& ap);
bool desdeJson(const nlohmann::json& j, const Apariencia& base, Tema& out,
               std::string& error);

// Temas de la carpeta, ordenados por nombre. Los archivos invalidos se saltan.
std::vector<Tema> listar(const std::string& carpeta, const Apariencia& base);

// Guarda (o reemplaza) el tema 'nombre' en la carpeta.
bool guardar(const std::string& carpeta, const std::string& nombre,
             const Apariencia& ap, std::string& error);

// Borra el archivo del tema 'nombre'. Devuelve false si no existia.
bool eliminar(const std::string& carpeta, const std::string& nombre);

// Exportar a una ruta cualquiera / importar desde una ruta cualquiera.
bool exportar(const std::string& ruta, const std::string& nombre,
              const Apariencia& ap, std::string& error);
bool importar(const std::string& ruta, const Apariencia& base, Tema& out,
              std::string& error);

} // namespace TemasGuardados

#endif
