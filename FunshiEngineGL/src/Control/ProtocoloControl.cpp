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
#include "ProtocoloControl.h"

#include <cstdint>
#include <random>

namespace ControlEditor {

namespace {

std::string idDe(const nlohmann::json& j) {
    if (!j.is_object() || !j.contains("id")) return std::string();
    const nlohmann::json& id = j["id"];
    if (id.is_string()) return id.get<std::string>();
    if (id.is_number_integer()) return std::to_string(id.get<long long>());
    return std::string();
}

nlohmann::json base(const std::string& id) {
    nlohmann::json j;
    j["version"] = kVersionProtocolo;
    j["id"] = id;
    return j;
}

}  // namespace

bool interpretarPedido(const std::string& texto, const std::string& tokenEsperado,
                       Pedido& pedido, std::string& codigo, std::string& mensaje) {
    pedido = Pedido{};
    codigo.clear();
    mensaje.clear();
    if (texto.size() > static_cast<std::size_t>(kTamanoMaximoMensaje)) {
        codigo = "invalid_request";
        mensaje = "el pedido supera el tamano maximo";
        return false;
    }
    const nlohmann::json j = nlohmann::json::parse(texto, nullptr, false);
    if (j.is_discarded() || !j.is_object()) {
        codigo = "invalid_json";
        mensaje = "el pedido no es un objeto JSON";
        return false;
    }
    pedido.id = idDe(j);
    const auto token = j.find("token");
    if (tokenEsperado.empty() || token == j.end() || !token->is_string() ||
        !tokensIguales(token->get<std::string>(), tokenEsperado)) {
        codigo = "unauthorized";
        mensaje = "falta el token o no coincide";
        return false;
    }
    const auto version = j.find("version");
    if (version != j.end() &&
        (!version->is_number_integer() || version->get<int>() != kVersionProtocolo)) {
        codigo = "unsupported_version";
        mensaje = "version de protocolo no soportada (el editor usa la " +
                  std::to_string(kVersionProtocolo) + ")";
        return false;
    }
    const auto cmd = j.find("cmd");
    if (cmd == j.end() || !cmd->is_string() || cmd->get<std::string>().empty()) {
        codigo = "invalid_request";
        mensaje = "falta el campo cmd";
        return false;
    }
    pedido.comando = cmd->get<std::string>();
    const auto args = j.find("args");
    if (args != j.end() && !args->is_null()) {
        if (!args->is_object()) {
            codigo = "invalid_request";
            mensaje = "args tiene que ser un objeto";
            return false;
        }
        pedido.args = *args;
    }
    return true;
}

std::string respuestaOk(const std::string& id, const nlohmann::json& resultado) {
    nlohmann::json j = base(id);
    j["ok"] = true;
    j["result"] = resultado.is_null() ? nlohmann::json::object() : resultado;
    return j.dump();
}

std::string respuestaError(const std::string& id, const std::string& codigo,
                           const std::string& mensaje) {
    nlohmann::json j = base(id);
    j["ok"] = false;
    j["error"] = {{"code", codigo}, {"message", mensaje}};
    return j.dump();
}

std::string generarToken() {
    std::random_device azar;
    static const char kHex[] = "0123456789abcdef";
    std::string token;
    token.reserve(32);
    for (int i = 0; i < 4; ++i) {
        std::uint32_t valor = azar();
        for (int k = 0; k < 8; ++k) {
            token.push_back(kHex[valor & 0xFu]);
            valor >>= 4;
        }
    }
    return token;
}

bool tokensIguales(const std::string& a, const std::string& b) noexcept {
    if (a.size() != b.size()) return false;
    unsigned char diferencia = 0;
    for (std::size_t i = 0; i < a.size(); ++i)
        diferencia |= static_cast<unsigned char>(a[i] ^ b[i]);
    return diferencia == 0;
}

}  // namespace ControlEditor
