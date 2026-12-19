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
#ifndef BACKEND_RUST_H
#define BACKEND_RUST_H

#include "BackendScript.h"

// Backend Rust (.rs): compila scripts Rust a bibliotecas dinamicas cdylib
// (.so / .dll) enlazando contra libfunshi_sdk.rlib sobre la ABI C de
// ApiScriptGameObject y ScriptServices. Soporta hot reload y reflexion
// SerializeField via JSON.
class BackendRust : public BackendScript {
public:
    const char* lenguaje() const override;

    bool compilarYCargar(const std::string& fuente,
                         const std::string& nombreClase,
                         ComportamientoCargado& salida,
                         std::string& error) override;

    void descargar(ComportamientoCargado& comportamiento) override;
    void descargar(ComportamientoCargado& comportamiento,
                   GameObject* owner) override;

    void llamarInicio(ComportamientoCargado& comportamiento,
                      GameObject* owner) override;
    void llamarActivar(ComportamientoCargado& comportamiento,
                       GameObject* owner) override;
    void llamarDesactivar(ComportamientoCargado& comportamiento,
                          GameObject* owner) override;
    void llamarActualizar(ComportamientoCargado& comportamiento,
                          GameObject* owner, float deltaTime) override;
    void llamarDetener(ComportamientoCargado& comportamiento,
                       GameObject* owner) override;
    void llamarContacto(ComportamientoCargado& comportamiento,
                        GameObject* owner, Collider* propio, Collider* otro,
                        TipoContacto tipo) override;

    void inyectar(ComportamientoCargado& comportamiento,
                  const std::vector<ReflejoScripts::ValorCampo>& valores) override;
    std::vector<ReflejoScripts::ValorCampo> extraer(
        ComportamientoCargado& comportamiento) override;

    static std::string rustcRuta();
    static std::string cargoRuta();
    static std::string cacheDir();
    static bool disponible();
};

#endif  // BACKEND_RUST_H
