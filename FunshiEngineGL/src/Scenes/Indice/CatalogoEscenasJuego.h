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
#ifndef CATALOGO_ESCENAS_JUEGO_H
#define CATALOGO_ESCENAS_JUEGO_H

#include <map>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "IndiceEscenas.h"

// ============================================================================
// Escenas que puede abrir un juego en marcha (Play del editor o juego
// exportado): nombre, archivos y camara activa de cada una, y cual esta
// abierta. Los scripts cambian de escena por nombre a traves de este catalogo.
//
// El juego exportado guarda cada escena en scenes/<id>/Scene.db y
// scenes/<id>/SceneDir, con la lista en scenes/Escenas.json. Un juego
// exportado antes de las escenas tiene solo scenes/Scene.db y scenes/SceneDir.
// Modulo puro: sin GL ni editor.
// ============================================================================
namespace CatalogoEscenasJuego {

inline constexpr int kVersion = 1;
inline constexpr const char* kArchivoExportado = "Escenas.json";

struct Escena {
    std::string id;
    std::string nombre;
    std::string rutaBBDD;  // indice de objetos de la escena
    std::string rutaDir;   // carpeta con un .db por objeto
    int camaraActivaId = -1;
};

struct Catalogo {
    std::string actual;  // id de la escena abierta
    std::vector<Escena> escenas;
};

const Escena* porId(const Catalogo& catalogo, const std::string& id);
// La escena abierta (actual), o nullptr.
const Escena* actual(const Catalogo& catalogo);

// Busca por nombre sin distinguir mayusculas y, si no hay, por id.
const Escena* buscar(const Catalogo& catalogo, const std::string& nombreOId);

// Catalogo de un proyecto del editor: prefijoAbsoluto da la ruta absoluta del
// prefijo relativo a Memory de cada escena.
Catalogo desdeIndice(const IndiceEscenas::Indice& indice,
                     const std::string& actual,
                     const std::map<std::string, int>& camaras,
                     std::string (*prefijoAbsoluto)(const std::string& proyecto,
                                                    const std::string& relativo),
                     const std::string& proyecto);

// scenes/Escenas.json de un juego exportado.
nlohmann::json exportadoAJson(const IndiceEscenas::Indice& indice,
                              const std::map<std::string, int>& camaras);

// Lee las escenas de un juego exportado desde la carpeta scenes/. Sin
// Escenas.json usa scenes/Scene.db si existe. actual queda en la escena
// inicial. Devuelve false (con el motivo) si no hay ninguna escena usable.
bool leerExportado(const std::string& carpetaScenes, Catalogo& out,
                   std::string& error);

} // namespace CatalogoEscenasJuego

#endif
