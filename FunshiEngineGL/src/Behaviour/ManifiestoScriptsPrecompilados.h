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
#ifndef MANIFIESTO_SCRIPTS_PRECOMPILADOS_H
#define MANIFIESTO_SCRIPTS_PRECOMPILADOS_H

#include <string>
#include <vector>

#include "ScriptGameObject.h"

struct EntradaScriptPrecompilado {
    std::string rutaRelativa;
    std::string clase;
    std::string lenguaje;
    std::string artefacto;
};

struct ManifiestoScriptsPrecompilados {
    int version = 1;
    int runtimeVersion = MotorScript::versionRuntimeScript;
    std::string apiVersion = MotorScript::versionApiTexto;
    std::string plataforma;
    std::vector<EntradaScriptPrecompilado> entradas;

    static std::string normalizarRutaRelativa(const std::string& ruta);
    static std::string extraerClaveRelativa(const std::string& dirBase,
                                            const std::string& fuente);
    static std::string rutaPorDefecto(const std::string& dirBase);
    static std::string directorioBaseRuntime();

    static bool escribir(const std::string& rutaArchivo,
                         const ManifiestoScriptsPrecompilados& manifiesto);
    static bool leer(const std::string& rutaArchivo,
                     ManifiestoScriptsPrecompilados& salida);

    static bool buscarArtefacto(const std::string& dirBase,
                                const std::string& fuente,
                                const std::string& clase,
                                const std::string& lenguaje,
                                int runtimeEsperado,
                                std::string& rutaArtefactoOut,
                                std::string& errorOut);
};

#endif // MANIFIESTO_SCRIPTS_PRECOMPILADOS_H
