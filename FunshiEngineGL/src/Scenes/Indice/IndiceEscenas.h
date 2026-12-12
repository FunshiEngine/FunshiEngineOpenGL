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
#ifndef INDICE_ESCENAS_H
#define INDICE_ESCENAS_H

#include <string>
#include <vector>

#include <nlohmann/json.hpp>

// ============================================================================
// Indice de escenas de un proyecto (Memory/Escenas.json).
//
// Cada escena tiene un id corto y estable (las carpetas usan el id, nunca el
// nombre, asi renombrar no mueve archivos), un nombre unico en el proyecto y
// el prefijo de sus archivos relativo a Memory. La escena de los proyectos de
// siempre es "Binarios/Scene"; las nuevas van a "Binarios/Escenas/<id>/Scene".
//
// Sin archivo, el indice por defecto tiene solo esa escena, asi un proyecto
// viejo abre igual y nada se mueve de lugar. Modulo puro: sin GL ni editor.
// ============================================================================
namespace IndiceEscenas {

inline constexpr int kVersion = 1;
inline constexpr const char* kIdPrincipal = "principal";
inline constexpr const char* kNombrePrincipal = "Principal";
inline constexpr const char* kPrefijoPrincipal = "Binarios/Scene";

struct Entrada {
    std::string id;
    std::string nombre;
    std::string prefijo;  // relativo a Memory, sin "/" final
};

struct Indice {
    std::string inicial;  // id de la escena con la que arranca el juego
    std::vector<Entrada> escenas;
};

// Indice de un proyecto que todavia no tiene Escenas.json.
Indice porDefecto();

// Prefijo de una escena nueva con ese id.
std::string prefijoPara(const std::string& id);

nlohmann::json aJson(const Indice& indice);
// Valida version, ids y nombres unicos y prefijos relativos sin "..". Si la
// inicial no existe, pasa a ser la primera escena.
bool desdeJson(const nlohmann::json& j, Indice& out, std::string& error);

// Lee el indice. Sin archivo devuelve porDefecto() y true; con un archivo roto
// o invalido devuelve false y el motivo.
bool leer(const std::string& ruta, Indice& out, std::string& error);
// Escribe con un temporal y rename, para no dejar el indice a medias.
bool escribir(const std::string& ruta, const Indice& indice, std::string& error);

const Entrada* buscarPorId(const Indice& indice, const std::string& id);
// Sin distinguir mayusculas, como los nombres que ve el usuario.
const Entrada* buscarPorNombre(const Indice& indice, const std::string& nombre);
const Entrada& inicial(const Indice& indice);

// Nombre usable: no vacio, sin caracteres que rompen rutas y sin repetir el de
// otra escena (idIgnorar permite renombrar una escena a su propio nombre).
bool nombreValido(const Indice& indice, const std::string& nombre,
                  const std::string& idIgnorar, std::string& error);

// Id nuevo de 6 caracteres hexadecimales que no esta en el indice.
std::string generarId(const Indice& indice);

// Operaciones sobre el indice en memoria. No tocan disco.
bool crear(Indice& indice, const std::string& nombre, Entrada& out, std::string& error);
bool renombrar(Indice& indice, const std::string& id, const std::string& nombre,
               std::string& error);
// No deja borrar la ultima escena. Si se borra la inicial, pasa a la primera.
bool borrar(Indice& indice, const std::string& id, std::string& error);
bool marcarInicial(Indice& indice, const std::string& id, std::string& error);

} // namespace IndiceEscenas

#endif
