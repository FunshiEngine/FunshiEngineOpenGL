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
#ifndef FUNSHI_CONTROL_PROTOCOLO_CONTROL_H
#define FUNSHI_CONTROL_PROTOCOLO_CONTROL_H

// Protocolo del canal de control del editor: la CLI (u otra herramienta local)
// manda un pedido JSON por datagrama y el editor contesta con otro.
//
//   pedido:    {"version":1, "token":"...", "id":"7", "cmd":"play", "args":{...}}
//   respuesta: {"version":1, "id":"7", "ok":true,  "result":{...}}
//              {"version":1, "id":"7", "ok":false, "error":{"code":"...","message":"..."}}
//
// Sin dependencias de GL ni de la escena: se prueba headless.

#include <nlohmann/json.hpp>

#include <string>

namespace ControlEditor {

constexpr int kVersionProtocolo = 1;
// Un pedido o una respuesta entran en un datagrama UDP por loopback.
constexpr int kTamanoMaximoMensaje = 60 * 1024;

struct Pedido {
    std::string id;
    std::string comando;
    nlohmann::json args = nlohmann::json::object();
};

// Interpreta el texto recibido. Devuelve false con un codigo de error
// (invalid_json, invalid_request, unauthorized, unsupported_version) y un
// mensaje. Si el pedido trae id, queda en `pedido.id` aunque falle, para
// poder contestarle.
bool interpretarPedido(const std::string& texto, const std::string& tokenEsperado,
                       Pedido& pedido, std::string& codigo, std::string& mensaje);

std::string respuestaOk(const std::string& id, const nlohmann::json& resultado);
std::string respuestaError(const std::string& id, const std::string& codigo,
                           const std::string& mensaje);

// Token al azar de 128 bits en hexadecimal (32 caracteres).
std::string generarToken();

// Compara sin cortar en el primer byte distinto.
bool tokensIguales(const std::string& a, const std::string& b) noexcept;

}  // namespace ControlEditor

#endif  // FUNSHI_CONTROL_PROTOCOLO_CONTROL_H
