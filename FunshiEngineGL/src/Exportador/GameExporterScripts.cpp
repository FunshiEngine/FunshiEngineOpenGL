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
#include "GameExporterDetalle.h"
#include "../Behaviour/ManifiestoScriptsPrecompilados.h"

bool GameExporter::empaquetarScriptsPrecompilados(const std::string& buildDir) {
    std::error_code ec;
    const fs::path dirBuildCpp = fs::path(buildDir) / "scripts_bin_cpp";
    const fs::path dirSalidaBin = fs::path(cfg_.directorioSalida) / "scripts_bin";
    const fs::path dirSalidaCpp = dirSalidaBin / "cpp";
    const std::string ext =
        (cfg_.plataforma == Plataforma::Windows) ? ".dll" : ".so";

    ManifiestoScriptsPrecompilados manifiesto;
    manifiesto.version = 1;
    manifiesto.runtimeVersion = MotorScript::versionRuntimeScript;
    manifiesto.plataforma =
        (cfg_.plataforma == Plataforma::Windows) ? "windows" : "linux";

    for (const ScriptDescubierto& s : scriptsDescubiertos_) {
        if (s.lenguaje != "cpp") continue;
        const std::string nombreBin = s.nombreTarget + ext;
        fs::path origen = dirBuildCpp / nombreBin;
        if (!fs::is_regular_file(origen, ec) || ec) {
            ec.clear();
            origen = dirBuildCpp / ("lib" + nombreBin);
        }
        if (!fs::is_regular_file(origen, ec) || ec) {
            log("No se encontro el binario precompilado del script C++: " +
                s.rutaRelativa);
            return false;
        }
        fs::create_directories(dirSalidaCpp, ec);
        const fs::path destino = dirSalidaCpp / nombreBin;
        fs::copy_file(origen, destino, fs::copy_options::overwrite_existing, ec);
        if (ec) {
            log("Error copiando script precompilado '" + nombreBin +
                "': " + ec.message());
            return false;
        }
        EntradaScriptPrecompilado entrada;
        entrada.rutaRelativa = s.rutaRelativa;
        entrada.clase = s.clase;
        entrada.lenguaje = "cpp";
        entrada.artefacto = "cpp/" + nombreBin;
        manifiesto.entradas.push_back(std::move(entrada));
    }

    if (!manifiesto.entradas.empty()) {
        const std::string rutaManifiesto =
            ManifiestoScriptsPrecompilados::rutaPorDefecto(cfg_.directorioSalida);
        if (!ManifiestoScriptsPrecompilados::escribir(rutaManifiesto,
                                                      manifiesto)) {
            log("No se pudo escribir scripts_bin/manifiesto.json");
            return false;
        }
        log("Scripts C++ precompilados empaquetados: " +
            std::to_string(manifiesto.entradas.size()));
    }
    return true;
}
