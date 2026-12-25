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
// Pruebas headless del modulo de red UDP nativa (src/Red):
// Host + 2 clientes en 127.0.0.1, handshake, envio unreliable-sequenced,
// envio reliable con ACK, broadcast y desconexion limpia.
#include "Red/SesionRed.h"
#include "Behaviour/ScriptGameObject.h"
#include "../../tests/DormirPruebas.h"

#include <chrono>
#include <cstring>
#include <iostream>
#include <string>
#include <thread>

namespace {

int total = 0;
int fallos = 0;

void check(bool cond, const char* msg, int linea) {
    ++total;
    if (!cond) {
        ++fallos;
        std::cerr << "FALLO (linea " << linea << "): " << msg << "\n";
    }
}

#define CHECK(c, m) check((c), (m), __LINE__)

void bombear(FunshiRed::SesionRed& a, FunshiRed::SesionRed& b,
             FunshiRed::SesionRed& c, int pasos = 15) {
    for (int i = 0; i < pasos; ++i) {
        a.actualizar(0.016f);
        b.actualizar(0.016f);
        c.actualizar(0.016f);
        DormirPruebas::ms(4);
    }
}

}  // namespace

int main() {
    using namespace FunshiRed;

    // 1. Verificar version de API de scripts v14 / runtime v19
    const auto* srv = MotorScript::tablaServicios();
    CHECK(MotorScript::versionRuntimeScript >= 19, "versionRuntimeScript >= 19");
    CHECK(srv != nullptr && srv->version >= 14, "ScriptServices v14 disponible");
    CHECK(srv->redIniciarHost && srv->redConectar && srv->redEnviar && srv->redRecibir,
          "Punteros de red en ScriptServices no nulos");

    // 2. Levantar Host en puerto efimero (0) y conectar 2 clientes locales
    SesionRed host;
    SesionRed cli1;
    SesionRed cli2;

    CHECK(host.iniciarHost(0, 10), "Host abre socket UDP en puerto efimero");
    const std::uint16_t puerto = host.puertoLocal();
    CHECK(puerto > 0, "Puerto local asignado > 0");
    CHECK(host.estado() == EstadoSesion::Host && host.miPeerId() == 0, "Host en estado Host peer 0");

    CHECK(cli1.conectarCliente("127.0.0.1", puerto), "Cliente 1 inicia conexion");
    CHECK(cli2.conectarCliente("127.0.0.1", puerto), "Cliente 2 inicia conexion");
    bombear(host, cli1, cli2, 20);

    CHECK(cli1.estado() == EstadoSesion::Conectado && cli1.miPeerId() > 0, "Cliente 1 conectado");
    CHECK(cli2.estado() == EstadoSesion::Conectado && cli2.miPeerId() > 0, "Cliente 2 conectado");
    CHECK(cli1.miPeerId() != cli2.miPeerId(), "Peers reciben IDs distintos");
    CHECK(host.cantidadPeers() == 2, "Host ve 2 clientes conectados");

    // 3. Envio unreliable Cliente 1 -> Host
    const char* msgUnrel = "POS:12.5,-4.0,1.8";
    CHECK(cli1.enviar(-1, msgUnrel, static_cast<int>(std::strlen(msgUnrel)), false),
          "Cliente 1 envia mensaje unreliable");
    bombear(host, cli1, cli2, 10);

    char buf[256] = {};
    int peerOrigen = -1;
    int n = host.recibir(&peerOrigen, buf, sizeof(buf) - 1);
    CHECK(n == static_cast<int>(std::strlen(msgUnrel)), "Host recibe bytes exactos unreliable");
    CHECK(peerOrigen == cli1.miPeerId(), "Peer origen coincide con Cliente 1");
    CHECK(std::string(buf, static_cast<std::size_t>(n)) == msgUnrel, "Payload unreliable intacto");

    // 4. Envio reliable con broadcast Host -> todos los clientes + confirmacion ACK
    const char* msgRel = "EVENTO_RONDA:START:MAPA=FORTALEZA";
    CHECK(host.enviar(-1, msgRel, static_cast<int>(std::strlen(msgRel)), true),
          "Host envia broadcast reliable");
    bombear(host, cli1, cli2, 15);

    std::memset(buf, 0, sizeof(buf));
    int n1 = cli1.recibir(&peerOrigen, buf, sizeof(buf) - 1);
    CHECK(n1 == static_cast<int>(std::strlen(msgRel)) && std::string(buf, n1) == msgRel && peerOrigen == 0,
          "Cliente 1 recibe broadcast reliable del host");

    std::memset(buf, 0, sizeof(buf));
    int n2 = cli2.recibir(&peerOrigen, buf, sizeof(buf) - 1);
    CHECK(n2 == static_cast<int>(std::strlen(msgRel)) && std::string(buf, n2) == msgRel && peerOrigen == 0,
          "Cliente 2 recibe broadcast reliable del host");

    CHECK(host.pendientesAck() == 0, "Todos los paquetes reliable fueron confirmados con ACK");

    // 5. Envio dirigido Host -> Cliente 2 solamente
    const char* msgDir = "PRIVADO_C2";
    CHECK(host.enviar(cli2.miPeerId(), msgDir, static_cast<int>(std::strlen(msgDir)), true),
          "Host envia mensaje dirigido a Cliente 2");
    bombear(host, cli1, cli2, 10);
    CHECK(cli1.recibir(&peerOrigen, buf, sizeof(buf) - 1) == 0, "Cliente 1 no recibe mensaje de Cliente 2");
    n2 = cli2.recibir(&peerOrigen, buf, sizeof(buf) - 1);
    CHECK(n2 == static_cast<int>(std::strlen(msgDir)) && std::string(buf, n2) == msgDir,
          "Cliente 2 recibe mensaje dirigido");

    // 6. Desconexion limpia Cliente 1 -> Host actualiza contador
    cli1.cerrar();
    bombear(host, cli1, cli2, 10);
    CHECK(host.cantidadPeers() == 1, "Host detecta desconexion limpia de Cliente 1");

    cli2.cerrar();
    host.cerrar();

    std::cout << (fallos == 0 ? "OK" : "FALLOS") << ": " << total
              << " comprobaciones, " << fallos << " fallos\n";
    return fallos == 0 ? 0 : 1;
}
