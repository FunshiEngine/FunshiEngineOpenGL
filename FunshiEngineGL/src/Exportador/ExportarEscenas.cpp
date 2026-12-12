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
#include "ExportarEscenas.h"

#include <filesystem>
#include <fstream>
#include <map>

#include "../Configuracion/ConfigPersistence.h"
#include "../Configuracion/ProjectPaths.h"
#include "../Scenes/Indice/CatalogoEscenasJuego.h"
#include "../Scenes/Indice/IndiceEscenas.h"

namespace fs = std::filesystem;

namespace ExportarEscenas {

namespace {

// Camara activa de cada escena segun la configuracion del proyecto: la de la
// escena abierta va en los campos sueltos; las demas, en su estado guardado.
std::map<std::string, int> camarasDelProyecto(const std::string& nombreProyecto) {
    const ConfigPersistence::Proyecto config =
        ConfigPersistence::cargarProyecto(nombreProyecto);
    std::map<std::string, int> camaras;
    for (const auto& [id, estado] : config.escenas) camaras[id] = estado.camaraActivaId;
    const std::string abierta = config.escenaAbierta.empty()
                                    ? std::string(IndiceEscenas::kIdPrincipal)
                                    : config.escenaAbierta;
    camaras[abierta] = config.camaraActivaId;
    return camaras;
}

} // namespace

bool copiar(const std::string& nombreProyecto, const std::string& carpetaScenes,
            const std::function<void(const std::string&)>& log, Resultado& out,
            std::string& error) {
    out = {};
    IndiceEscenas::Indice indice;
    if (!IndiceEscenas::leer(ProjectPaths::rutaIndiceEscenas(nombreProyecto), indice, error))
        return false;
    const std::string idInicial = IndiceEscenas::inicial(indice).id;
    const std::map<std::string, int> camaras = camarasDelProyecto(nombreProyecto);

    std::error_code ec;
    fs::create_directories(carpetaScenes, ec);
    if (ec) {
        error = "no se pudo crear " + carpetaScenes + ": " + ec.message();
        return false;
    }

    IndiceEscenas::Indice exportado;
    exportado.inicial = idInicial;
    for (const IndiceEscenas::Entrada& e : indice.escenas) {
        const std::string prefijo = ProjectPaths::rutaEscena(nombreProyecto, e.prefijo);
        const fs::path bbdd = prefijo + "BBDDObjetos.txt";
        const fs::path dir = prefijo;
        if (!fs::is_regular_file(bbdd, ec)) {
            if (e.id == idInicial) {
                error = "la escena inicial '" + e.nombre + "' no tiene archivos guardados";
                return false;
            }
            if (log) log("Escena '" + e.nombre + "' sin guardar: no se exporta");
            continue;
        }
        const fs::path destino = fs::path(carpetaScenes) / e.id;
        fs::remove_all(destino, ec);
        fs::create_directories(destino, ec);
        ec.clear();
        fs::copy_file(bbdd, destino / "Scene.db", fs::copy_options::overwrite_existing, ec);
        if (ec) {
            error = "error copiando la escena '" + e.nombre + "': " + ec.message();
            return false;
        }
        if (fs::is_directory(dir, ec)) {
            fs::copy(dir, destino / "SceneDir",
                     fs::copy_options::recursive | fs::copy_options::overwrite_existing, ec);
            if (ec) {
                error = "error copiando los objetos de la escena '" + e.nombre +
                        "': " + ec.message();
                return false;
            }
        }
        exportado.escenas.push_back(e);
        ++out.copiadas;
    }

    std::ofstream archivo(fs::path(carpetaScenes) / CatalogoEscenasJuego::kArchivoExportado,
                          std::ios::trunc);
    archivo << CatalogoEscenasJuego::exportadoAJson(exportado, camaras).dump(2) << '\n';
    if (!archivo) {
        error = "no se pudo escribir Escenas.json";
        return false;
    }
    const auto it = camaras.find(idInicial);
    out.camaraInicial = it != camaras.end() ? it->second : -1;
    return true;
}

} // namespace ExportarEscenas
