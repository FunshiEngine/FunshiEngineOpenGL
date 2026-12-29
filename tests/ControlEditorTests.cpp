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
// Pruebas del canal de control del editor (lo que usa FunshiCLI editor.*):
// protocolo, reglas de Play/Depuracion/Pausa/avance sobre el orquestador,
// teclas y mouse de los scripts, consola, y una ida y vuelta real por UDP en
// 127.0.0.1 con registro y captura a PNG. Sin ventana ni GL: la lectura de la
// ventana se reemplaza por una imagen fija.

#include "../FunshiEngineGL/src/Control/AccionesControlEditor.h"
#include "../FunshiEngineGL/src/Control/EstadisticasControl.h"
#include "../FunshiEngineGL/src/Rendering/Estadisticas/EstadisticasCuadro.h"
#include "../FunshiEngineGL/src/Control/ProtocoloControl.h"
#include "../FunshiEngineGL/src/Control/PuenteControlEditor.h"
#include "../FunshiEngineGL/src/Input/InputScripts.h"
#include "../FunshiEngineGL/src/Red/SocketUdp.h"
#include "../FunshiEngineGL/src/States/ApplicationStateMachine.h"
#include "../FunshiEngineGL/src/States/OrquestadorEstadoGUI.h"

#include <nlohmann/json.hpp>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

namespace fs = std::filesystem;
using nlohmann::json;
using namespace ControlEditor;

namespace {
int total = 0;
int fallos = 0;

#define CHECK(cond, msg)                                                      \
    do {                                                                      \
        ++total;                                                              \
        if (!(cond)) {                                                        \
            ++fallos;                                                         \
            std::cout << "FALLO: " << msg << " (linea " << __LINE__ << ")"  \
                      << std::endl;                                           \
        }                                                                     \
    } while (0)

// Editor de prueba: maquina de estados, orquestador e input de scripts.
struct EditorFalso {
    ApplicationStateMachine maquina;
    OrquestadorEstadoGUI orquestador{&maquina};
    InputScripts input;
    std::vector<EventoDiagnostico> eventos;
    std::string reloj = "2026-12-22T17:00:00.000Z";
    double ultimoMouseAbsX = -1.0;
    double ultimoMouseAbsY = -1.0;
    int ultimoBotonVentana = -1;
    bool ultimoBotonPresionado = false;
    int llamadasBotonVentana = 0;

    AccionesControlEditor::Destinos destinos() {
        AccionesControlEditor::Destinos d;
        d.orquestador = &orquestador;
        d.input = [this]() { return &input; };
        d.proyecto = []() { return std::string("PruebaMecanicas"); };
        d.escena = []() { return std::string("Principal"); };
        d.diagnosticos = [this](std::size_t) { return eventos; };
        d.ahoraUtc = [this]() { return reloj; };
        d.moverMouseAbsoluto = [this](float x, float y) {
            ultimoMouseAbsX = x;
            ultimoMouseAbsY = y;
        };
        d.botonMouseVentana = [this](int boton, bool presionar) {
            ultimoBotonVentana = boton;
            ultimoBotonPresionado = presionar;
            ++llamadasBotonVentana;
        };
        d.resolverCentroWidget = [](const std::string& nombre, float& x, float& y) {
            if (nombre == "BtnOpciones") {
                x = 640.0f;
                y = 360.0f;
                return true;
            }
            return false;
        };
        return d;
    }
};

Pedido pedido(const std::string& cmd, json args = json::object()) {
    Pedido p;
    p.id = "1";
    p.comando = cmd;
    p.args = std::move(args);
    return p;
}

using R = AccionesControlEditor::Resultado;

R correr(AccionesControlEditor& a, const std::string& cmd, json args, json& res,
         std::string& codigo) {
    std::string mensaje;
    return a.ejecutar(pedido(cmd, std::move(args)), res, codigo, mensaje);
}

// Cierra el cuadro actual y abre el siguiente, en el orden del bucle del
// editor: fin del cuadro (avances), avance del input de los scripts e inicio
// del cuadro siguiente (sueltas pendientes). Los pedidos que se hacen despues
// corresponden al cuadro nuevo, como los que lee el puente al comenzar.
bool cuadro(AccionesControlEditor& a, InputScripts& input, json* resultadoAvance = nullptr,
            bool* ok = nullptr) {
    bool okLocal = false;
    json res;
    std::string codigo, mensaje;
    const bool termino = a.alTerminarCuadro(okLocal, res, codigo, mensaje);
    input.avanzarFrame();
    a.alComenzarCuadro();
    if (resultadoAvance) *resultadoAvance = res;
    if (ok) *ok = okLocal;
    return termino;
}

void protocolo() {
    const std::string token = generarToken();
    CHECK(token.size() == 32, "el token tiene 32 caracteres hexadecimales");
    CHECK(token != generarToken(), "dos tokens seguidos son distintos");
    CHECK(tokensIguales("abc", "abc") && !tokensIguales("abc", "abd") &&
              !tokensIguales("abc", "abcd"),
          "comparacion de tokens");

    Pedido p;
    std::string codigo, mensaje;
    CHECK(!interpretarPedido("no es json", token, p, codigo, mensaje) && codigo == "invalid_json",
          "texto que no es JSON -> invalid_json");
    CHECK(!interpretarPedido(R"({"id":"3","cmd":"play"})", token, p, codigo, mensaje) &&
              codigo == "unauthorized" && p.id == "3",
          "sin token -> unauthorized (conserva el id)");
    CHECK(!interpretarPedido(json({{"token", "otro"}, {"cmd", "play"}}).dump(), token, p, codigo,
                             mensaje) &&
              codigo == "unauthorized",
          "token distinto -> unauthorized");
    CHECK(!interpretarPedido(json({{"token", token}, {"version", 99}, {"cmd", "play"}}).dump(),
                             token, p, codigo, mensaje) &&
              codigo == "unsupported_version",
          "version desconocida -> unsupported_version");
    CHECK(!interpretarPedido(json({{"token", token}}).dump(), token, p, codigo, mensaje) &&
              codigo == "invalid_request",
          "sin cmd -> invalid_request");
    CHECK(!interpretarPedido(json({{"token", token}, {"cmd", "keys"}, {"args", 5}}).dump(), token,
                             p, codigo, mensaje) &&
              codigo == "invalid_request",
          "args que no es objeto -> invalid_request");
    CHECK(interpretarPedido(json({{"token", token},
                                  {"version", kVersionProtocolo},
                                  {"id", 42},
                                  {"cmd", "keys"},
                                  {"args", {{"hold", {"W"}}}}})
                                .dump(),
                            token, p, codigo, mensaje) &&
              p.id == "42" && p.comando == "keys" && p.args["hold"][0] == "W",
          "pedido valido con id numerico y args");
    CHECK(!interpretarPedido(R"({"token":"x","cmd":"play"})", "", p, codigo, mensaje),
          "sin token esperado (canal cerrado) no se acepta nada");

    const json ok = json::parse(respuestaOk("7", {{"a", 1}}));
    CHECK(ok["ok"] == true && ok["id"] == "7" && ok["result"]["a"] == 1 &&
              ok["version"] == kVersionProtocolo,
          "respuesta ok");
    const json error = json::parse(respuestaError("8", "busy", "ocupado"));
    CHECK(error["ok"] == false && error["error"]["code"] == "busy" &&
              error["error"]["message"] == "ocupado",
          "respuesta de error");
}

void reglasDeEstado() {
    EditorFalso ed;
    AccionesControlEditor a(ed.destinos());
    json res;
    std::string codigo;

    CHECK(correr(a, "status", {}, res, codigo) == R::Listo && res["state"] == "menu",
          "status en el menu");
    CHECK(correr(a, "play", {}, res, codigo) == R::Error && codigo == "not_in_editor",
          "play sin proyecto abierto -> not_in_editor");
    CHECK(correr(a, "nada", {}, res, codigo) == R::Error && codigo == "unknown_command",
          "comando desconocido");

    ed.orquestador.iniciarEstudio();
    CHECK(correr(a, "status", {}, res, codigo) == R::Listo && res["state"] == "editing" &&
              res["project"] == "PruebaMecanicas" && res["scene"] == "Principal",
          "status en el editor con proyecto y escena");
    CHECK(correr(a, "pause", {}, res, codigo) == R::Error && codigo == "not_simulating",
          "pause fuera de la simulacion -> not_simulating");
    CHECK(correr(a, "step", {}, res, codigo) == R::Error && codigo == "not_simulating",
          "step fuera de la simulacion -> not_simulating");

    CHECK(correr(a, "play", {}, res, codigo) == R::Listo && res["changed"] == true &&
              ed.orquestador.enModoJuego(),
          "play arranca el modo juego");
    CHECK(correr(a, "play", {}, res, codigo) == R::Listo && res["changed"] == false,
          "play con la simulacion corriendo no cambia nada");
    CHECK(correr(a, "debug", {}, res, codigo) == R::Listo && res["changed"] == false &&
              ed.orquestador.enModoJuego(),
          "debug con el juego corriendo no cambia de modo");

    CHECK(correr(a, "pause", {}, res, codigo) == R::Listo && res["paused"] == true &&
              ed.orquestador.simulacionPausada(),
          "pause pausa");
    CHECK(correr(a, "pause", {}, res, codigo) == R::Listo && res["changed"] == false,
          "pause dos veces no despausa");
    CHECK(correr(a, "resume", {}, res, codigo) == R::Listo && res["paused"] == false,
          "resume reanuda");
    CHECK(correr(a, "reset", {}, res, codigo) == R::Listo && ed.orquestador.consumirSolicitudReset(),
          "reset pide reiniciar la simulacion");

    CHECK(correr(a, "stop", {}, res, codigo) == R::Listo && res["state"] == "editing" &&
              res["changed"] == true,
          "stop vuelve al editor");
    CHECK(correr(a, "stop", {}, res, codigo) == R::Listo && res["changed"] == false,
          "stop en el editor no cambia nada");
    CHECK(correr(a, "debug", {}, res, codigo) == R::Listo && ed.orquestador.enDepuracion() &&
              res["state"] == "debugging",
          "debug arranca la depuracion");
}

void avanceDeCuadros() {
    EditorFalso ed;
    AccionesControlEditor a(ed.destinos());
    json res;
    std::string codigo;
    ed.orquestador.iniciarEstudio();
    correr(a, "play", {}, res, codigo);
    correr(a, "pause", {}, res, codigo);

    CHECK(correr(a, "step", {{"frames", 0}}, res, codigo) == R::Error && codigo == "invalid_args",
          "step con 0 cuadros -> invalid_args");
    CHECK(correr(a, "step", {{"frames", 3}}, res, codigo) == R::Diferido &&
              !ed.orquestador.simulacionPausada() && a.avanceEnCurso(),
          "step pausado despausa y queda diferido");
    CHECK(correr(a, "play", {}, res, codigo) == R::Error && codigo == "busy",
          "otro comando durante el avance -> busy");
    CHECK(correr(a, "status", {}, res, codigo) == R::Listo && res["stepping"] == true,
          "status se puede pedir durante el avance");

    json fin;
    bool ok = false;
    CHECK(!cuadro(a, ed.input) && !cuadro(a, ed.input), "el avance sigue en los cuadros 1 y 2");
    CHECK(cuadro(a, ed.input, &fin, &ok) && ok && fin["framesRun"] == 3 &&
              ed.orquestador.simulacionPausada() && !a.avanceEnCurso(),
          "al tercer cuadro termina y vuelve a pausar");

    correr(a, "resume", {}, res, codigo);
    CHECK(correr(a, "step", {{"frames", 2}}, res, codigo) == R::Diferido, "step corriendo");
    cuadro(a, ed.input);
    CHECK(cuadro(a, ed.input, &fin, &ok) && ok && !ed.orquestador.simulacionPausada(),
          "step sin pausa espera N cuadros y deja la simulacion corriendo");

    correr(a, "pause", {}, res, codigo);
    correr(a, "step", {{"frames", 5}}, res, codigo);
    ed.orquestador.manejarTeclaSimulacion(OrquestadorEstadoGUI::TeclaSimulacion::Stop);
    CHECK(cuadro(a, ed.input, &fin, &ok) && !ok && !a.avanceEnCurso(),
          "un stop durante el avance lo corta con error");
}

void tecladoYMouse() {
    EditorFalso ed;
    AccionesControlEditor a(ed.destinos());
    json res;
    std::string codigo;
    ed.orquestador.iniciarEstudio();
    CHECK(correr(a, "keys", {{"hold", {"W"}}}, res, codigo) == R::Error && codigo == "not_simulating",
          "teclas fuera de la simulacion -> not_simulating");
    correr(a, "play", {}, res, codigo);

    CHECK(correr(a, "keys", {}, res, codigo) == R::Error && codigo == "invalid_args",
          "keys sin listas -> invalid_args");
    CHECK(correr(a, "keys", {{"hold", {"W", "NO_EXISTE"}}}, res, codigo) == R::Error &&
              codigo == "invalid_key" && !ed.input.sostiene("W"),
          "una tecla desconocida no aplica nada del pedido");
    CHECK(correr(a, "keys", {{"hold", {"w", "LEFT_SHIFT"}}}, res, codigo) == R::Listo &&
              ed.input.sostiene("W") && ed.input.presionada("W") && ed.input.sostiene("LEFT_SHIFT") &&
              res["heldKeys"].size() == 2,
          "hold mantiene las teclas (acepta minusculas)");
    cuadro(a, ed.input);
    CHECK(ed.input.sostiene("W") && !ed.input.presionada("W"),
          "la tecla mantenida sigue abajo en el cuadro siguiente");

    CHECK(correr(a, "keys", {{"tap", "SPACE"}}, res, codigo) == R::Listo &&
              ed.input.presionada("SPACE"),
          "tap presiona la tecla");
    cuadro(a, ed.input);  // el script la vio presionada en el cuadro anterior
    CHECK(!ed.input.sostiene("SPACE") && ed.input.soltada("SPACE"),
          "tap la suelta al cuadro siguiente");

    correr(a, "pause", {}, res, codigo);
    correr(a, "keys", {{"tap", "E"}}, res, codigo);
    cuadro(a, ed.input);
    CHECK(ed.input.sostiene("E"), "con la simulacion pausada el tap espera a un cuadro que corra");
    correr(a, "resume", {}, res, codigo);
    cuadro(a, ed.input);
    CHECK(!ed.input.sostiene("E"), "despues de un cuadro corriendo el tap se suelta");

    CHECK(correr(a, "keys", {{"release", {"W"}}}, res, codigo) == R::Listo &&
              !ed.input.sostiene("W") && res["heldKeys"].size() == 1,
          "release suelta una tecla mantenida");
    CHECK(correr(a, "keys", {{"releaseAll", true}}, res, codigo) == R::Listo &&
              !ed.input.sostiene("LEFT_SHIFT") && res["heldKeys"].empty(),
          "releaseAll suelta todo");

    ed.input.avanzarFrame();
    CHECK(correr(a, "mouse", {{"dx", 12.5}, {"dy", -4}}, res, codigo) == R::Listo &&
              ed.input.deltaMouseX() == 12.5f && ed.input.deltaMouseY() == -4.0f,
          "mouse suma el delta");
    CHECK(correr(a, "mouse", {{"button", "right"}, {"action", "press"}}, res, codigo) == R::Listo &&
              ed.input.botonMouseSostiene(1),
          "press del boton derecho");
    CHECK(correr(a, "mouse", {{"button", 1}, {"action", "release"}}, res, codigo) == R::Listo &&
              !ed.input.botonMouseSostiene(1),
          "release del boton derecho");
    CHECK(correr(a, "mouse", {{"button", "left"}}, res, codigo) == R::Listo &&
              ed.input.botonMouseSostiene(0),
          "click del boton izquierdo (por defecto)");
    cuadro(a, ed.input);
    CHECK(!ed.input.botonMouseSostiene(0), "el click se suelta al cuadro siguiente");
    CHECK(correr(a, "mouse", {{"button", "otro"}}, res, codigo) == R::Error &&
              codigo == "invalid_args",
          "boton desconocido -> invalid_args");

    // C-2: dos taps consecutivos de la misma tecla se encolan 1 por ciclo y
    // generan dos flancos presionada("E") separados sin perder el segundo toque.
    CHECK(correr(a, "keys", {{"tap", {"E", "E"}}}, res, codigo) == R::Listo &&
              ed.input.presionada("E"),
          "primer tap de E genera flanco inmediato");
    cuadro(a, ed.input);
    CHECK(!ed.input.sostiene("E") && ed.input.soltada("E"),
          "cuadro intermedio suelta el primer tap de E");
    cuadro(a, ed.input);
    CHECK(ed.input.presionada("E") && ed.input.sostiene("E"),
          "el segundo tap encolado de E genera su propio flanco presionada()");
    cuadro(a, ed.input);
    CHECK(!ed.input.sostiene("E"), "el segundo tap de E se suelta al cuadro siguiente");

    // C-1: mouse absoluto (x, y) y clic por nombre de widget.
    CHECK(correr(a, "mouse", {{"x", 320.0}, {"y", 180.0}}, res, codigo) == R::Listo &&
              ed.ultimoMouseAbsX == 320.0 && ed.ultimoMouseAbsY == 180.0,
          "mouse con x/y mueve el cursor a posicion absoluta");
    CHECK(correr(a, "mouse", {{"x", 100.0}}, res, codigo) == R::Error &&
              codigo == "invalid_args",
          "mouse con solo x sin y -> invalid_args");
    const int antesVentana = ed.llamadasBotonVentana;
    CHECK(correr(a, "mouse", {{"widget", "BtnOpciones"}}, res, codigo) == R::Listo &&
              ed.ultimoMouseAbsX == 640.0 && ed.ultimoMouseAbsY == 360.0 &&
              ed.input.botonMouseSostiene(0) &&
              ed.llamadasBotonVentana == antesVentana + 1 &&
              ed.ultimoBotonVentana == 0 && ed.ultimoBotonPresionado &&
              res["x"] == 640.0 && res["y"] == 360.0,
          "mouse con widget resuelve centro, mueve cursor y hace clic izquierdo");
    cuadro(a, ed.input);
    CHECK(!ed.input.botonMouseSostiene(0) && !ed.ultimoBotonPresionado,
          "clic sobre widget se suelta al cuadro siguiente");
    CHECK(correr(a, "mouse", {{"widget", "NoExiste"}}, res, codigo) == R::Error &&
              codigo == "widget_not_found",
          "mouse con widget inexistente -> widget_not_found");

    correr(a, "keys", {{"hold", {"D"}}}, res, codigo);
    correr(a, "stop", {}, res, codigo);
    CHECK(correr(a, "status", {}, res, codigo) == R::Listo && res["heldKeys"].empty(),
          "stop olvida las teclas mantenidas");
}

void consola() {
    EditorFalso ed;
    auto evento = [](const std::string& modulo, const std::string& texto) {
        EventoDiagnostico e;
        e.modulo = modulo;
        e.mensaje = texto;
        e.fechaUtc = "2026-12-22T18:00:00Z";
        return e;
    };
    ed.eventos = {evento("Script", "[Prueba] uno"), evento("main", "Editor iniciado"),
                  evento("Script", "otra cosa"), evento("Script", "[Prueba] dos")};
    AccionesControlEditor a(ed.destinos());
    json res;
    std::string codigo;
    CHECK(correr(a, "console", {}, res, codigo) == R::Listo && res["lines"].size() == 3 &&
              res["lines"][0]["message"] == "[Prueba] uno" &&
              res["lines"][2]["message"] == "[Prueba] dos",
          "console devuelve las lineas de los scripts en orden");
    CHECK(correr(a, "console", {{"contains", "[Prueba]"}, {"limit", 1}}, res, codigo) == R::Listo &&
              res["lines"].size() == 1 && res["lines"][0]["message"] == "[Prueba] dos",
          "console filtra por texto y se queda con las mas nuevas");
    CHECK(correr(a, "console", {{"module", ""}}, res, codigo) == R::Listo &&
              res["lines"].size() == 4,
          "module vacio trae todos los modulos");
    CHECK(correr(a, "console", {{"limit", -1}}, res, codigo) == R::Error && codigo == "invalid_args",
          "limit invalido");
    CHECK(correr(a, "console", {{"since", "ayer"}}, res, codigo) == R::Error && codigo == "invalid_args",
          "since invalido");

    // Lineas de una sesion anterior (antes de abrir el editor) y de una simulacion.
    EditorFalso ed2;
    EventoDiagnostico vieja = evento("Script", "[Prueba] de ayer");
    vieja.fechaUtc = "2026-12-21T10:00:00.000Z";
    ed2.eventos = {vieja};
    ed2.reloj = "2026-12-22T17:00:00.000Z";
    AccionesControlEditor b(ed2.destinos());
    ed2.orquestador.iniciarEstudio();
    EventoDiagnostico editando = evento("Script", "[Prueba] editando");
    editando.fechaUtc = "2026-12-22T17:10:00.000Z";
    ed2.eventos.push_back(editando);
    CHECK(correr(b, "console", {}, res, codigo) == R::Listo && res["lines"].size() == 1 &&
              res["lines"][0]["message"] == "[Prueba] editando",
          "sin simulacion, since=play muestra desde la apertura del editor");
    ed2.reloj = "2026-12-22T17:20:00.000Z";
    cuadro(b, ed2.input);
    CHECK(correr(b, "play", {}, res, codigo) == R::Listo, "play para la consola");
    EventoDiagnostico enJuego = evento("Script", "[Prueba] en juego");
    enJuego.fechaUtc = "2026-12-22T17:20:00.500Z";
    ed2.eventos.push_back(enJuego);
    ed2.reloj = "2026-12-22T17:20:01.000Z";
    cuadro(b, ed2.input);
    CHECK(correr(b, "console", {}, res, codigo) == R::Listo && res["lines"].size() == 1 &&
              res["lines"][0]["message"] == "[Prueba] en juego" && res["since"] == "play",
          "since=play muestra solo lo de la simulacion actual");
    CHECK(correr(b, "console", {{"since", "session"}}, res, codigo) == R::Listo &&
              res["lines"].size() == 2,
          "since=session excluye sesiones anteriores");
    CHECK(correr(b, "console", {{"since", "all"}}, res, codigo) == R::Listo &&
              res["lines"].size() == 3 && res["lines"][0]["message"] == "[Prueba] de ayer",
          "since=all trae todo");
    CHECK(correr(b, "stop", {}, res, codigo) == R::Listo, "stop para la consola");
    ed2.reloj = "2026-12-22T17:30:00.000Z";
    cuadro(b, ed2.input);
    CHECK(correr(b, "console", {}, res, codigo) == R::Listo && res["lines"].size() == 1 &&
              res["lines"][0]["message"] == "[Prueba] en juego",
          "despues de stop, since=play sigue mostrando la ultima simulacion");
}

// Cliente UDP minimo: manda un pedido y espera la respuesta mientras el
// "editor" corre cuadros.
json pedir(FunshiRed::SocketUdp& cliente, const FunshiRed::DireccionUdp& editor,
           PuenteControlEditor& puente, const json& pedidoJson, int cuadrosMaximos = 50,
           const PuenteControlEditor::LectorVentana& lector = {}) {
    const std::string texto = pedidoJson.dump();
    cliente.enviar(editor, texto.data(), static_cast<int>(texto.size()));
    std::vector<char> buffer(64 * 1024);
    for (int i = 0; i < cuadrosMaximos; ++i) {
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
        puente.alComenzarCuadro();
        puente.alTerminarCuadro(lector);
        FunshiRed::DireccionUdp origen;
        const int n = cliente.recibir(origen, buffer.data(), static_cast<int>(buffer.size()));
        if (n > 0) return json::parse(std::string(buffer.data(), static_cast<std::size_t>(n)));
    }
    return json();
}

void idaYVueltaPorUdp() {
    const fs::path tmp = fs::temp_directory_path() / "funshi-control-editor-tests";
    std::error_code ec;
    fs::remove_all(tmp, ec);
    fs::create_directories(tmp, ec);
    const std::string registro = (tmp / "registry" / "engine-control.json").string();

    EditorFalso ed;
    ed.orquestador.iniciarEstudio();
    AccionesControlEditor a(ed.destinos());
    PuenteControlEditor puente(a);
    std::string error;
    CHECK(puente.abrir(registro, "0.0.0-test", error), "el puente abre el socket: " + error);
    CHECK(puente.puerto() != 0, "el sistema elige un puerto");

    std::ifstream entrada(registro);
    const json reg = json::parse(entrada, nullptr, false);
    entrada.close();
    CHECK(!reg.is_discarded() && reg["port"] == puente.puerto() && reg["token"] == puente.token() &&
              reg["host"] == "127.0.0.1" && reg["protocol"] == kVersionProtocolo,
          "el registro publica host, puerto, token y protocolo");
#ifndef _WIN32
    const auto permisos = fs::status(registro).permissions();
    CHECK((permisos & (fs::perms::group_read | fs::perms::others_read)) == fs::perms::none,
          "el registro solo lo lee el usuario");
#endif

    FunshiRed::SocketUdp cliente;
    CHECK(cliente.abrirCliente(), "socket del cliente");
    FunshiRed::DireccionUdp editor;
    FunshiRed::DireccionUdp::desdeTexto("127.0.0.1", puente.puerto(), editor);

    json r = pedir(cliente, editor, puente,
                   {{"token", puente.token()}, {"id", "a"}, {"cmd", "status"}});
    CHECK(r["ok"] == true && r["id"] == "a" && r["result"]["state"] == "editing",
          "status por UDP");
    r = pedir(cliente, editor, puente, {{"token", "malo"}, {"id", "b"}, {"cmd", "status"}}, 5);
    CHECK(r.is_null(), "sin token valido el editor no contesta");
    r = pedir(cliente, editor, puente, {{"token", puente.token()}, {"id", "c"}, {"cmd", "play"}});
    CHECK(r["ok"] == true && r["result"]["state"] == "playing", "play por UDP");
    r = pedir(cliente, editor, puente,
              {{"token", puente.token()}, {"id", "d"}, {"cmd", "keys"}, {"args", {{"hold", {"W"}}}}});
    CHECK(r["ok"] == true && ed.input.sostiene("W"), "keys por UDP llega al input de los scripts");
    r = pedir(cliente, editor, puente,
              {{"token", puente.token()}, {"id", "e"}, {"cmd", "step"}, {"args", {{"frames", 4}}}});
    CHECK(r["ok"] == true && r["id"] == "e" && r["result"]["framesRun"] == 4,
          "step por UDP contesta al terminar los cuadros");

    // Captura: imagen de 2x2 con la fila 0 abajo (roja) y la de arriba azul.
    const PuenteControlEditor::LectorVentana lector = [](int& w, int& h,
                                                         std::vector<unsigned char>& rgba) {
        w = 2;
        h = 2;
        rgba = {255, 0, 0, 255, 255, 0, 0, 255, 0, 0, 255, 255, 0, 0, 255, 255};
        return true;
    };
    const std::string png = (tmp / "capturas" / "ventana.png").string();
    r = pedir(cliente, editor, puente,
              {{"token", puente.token()}, {"id", "f"}, {"cmd", "screenshot"}, {"args", {{"path", png}}}},
              50, lector);
    CHECK(r["ok"] == true && r["result"]["width"] == 2 && r["result"]["height"] == 2 &&
              fs::exists(png) && fs::file_size(png) > 8,
          "screenshot por UDP escribe el PNG");
    r = pedir(cliente, editor, puente,
              {{"token", puente.token()}, {"id", "g"}, {"cmd", "screenshot"},
               {"args", {{"path", "relativa.png"}}}});
    CHECK(r["ok"] == false && r["error"]["code"] == "invalid_args",
          "screenshot con ruta relativa -> invalid_args");
    r = pedir(cliente, editor, puente,
              {{"token", puente.token()}, {"id", "h"}, {"cmd", "screenshot"}, {"args", {{"path", png}}}},
              50, [](int&, int&, std::vector<unsigned char>&) { return false; });
    CHECK(r["ok"] == false && r["error"]["code"] == "capture_failed",
          "screenshot sin ventana legible -> capture_failed");

    puente.cerrar();
    CHECK(!fs::exists(registro), "al cerrar se borra el registro");
    CHECK(!puente.abierto(), "al cerrar se cierra el socket");
    fs::remove_all(tmp, ec);
}

void estadisticas() {
    using Rendering::Estadisticas;
    using Rendering::MotivoDescarte;
    Estadisticas e;
    // Cuadro 1: dos dibujos de la escena, uno de una vista previa.
    e.abrirPasadaEscena();
    e.registrarDibujo(100);
    e.registrarDibujo(20);
    e.registrarObjetoDibujado(2);
    e.registrarImpostores(4, 1);
    e.registrarDescarte(MotivoDescarte::Frustum);
    e.registrarMapaSombra();
    e.sumarMallasEnSombra(3);
    e.cerrarPasadaEscena();
    e.registrarDibujo(2);
    e.fijarFisica({4, 6, 9});
    e.sumarMsFisica(1.5f);
    e.cerrarCuadro(16.0f);
    const auto& u = e.ultimo();
    CHECK(u.llamadasDibujo == 2 && u.triangulos == 120 && u.llamadasDibujoOtros == 1 &&
              u.triangulosOtros == 2,
          "los dibujos de la escena y de las vistas previas van por separado");
    CHECK(u.objetosDibujados == 2 && u.totalDescartados() == 1 && u.mapasSombra == 1 &&
              u.mallasEnSombra == 3,
          "objetos, descartes y sombras del cuadro");
    CHECK(u.msCuadro == 16.0f && u.msFisica == 1.5f && u.fisica.cuerposDormidos == 6,
          "tiempos y fisica del cuadro");

    // Cuadro 2: sin dibujos; el promedio queda a mitad de camino y la fisica
    // (que no corre en todos los cuadros) conserva el ultimo estado.
    e.cerrarCuadro(8.0f);
    const auto p = e.promedio();
    CHECK(e.ultimo().llamadasDibujo == 0 && e.ultimo().fisica.cuerposActivos == 4,
          "el cuadro nuevo arranca en cero salvo la fisica");
    CHECK(p.llamadasDibujo == 1 && p.triangulos == 60 && p.msCuadro == 12.0f &&
              e.cuadrosEnPromedio() == 2,
          "promedio de los cuadros");

    const json j = ControlEditor::estadisticasJson(e);
    CHECK(j["frame"]["drawCalls"] == 0 && j["average"]["triangles"] == 60 &&
              j["average"]["impostorsDrawn"] == 2 && j["average"]["impostorsBaked"] == 1 &&
              j["average"]["culled"]["frustum"] == 1 && j["average"]["culled"]["total"] == 1 &&
              j["frame"]["physics"]["broadphasePairs"] == 9 && j["averageFrames"] == 2 &&
              j["totalFrames"] == 2,
          "stats en JSON");
    CHECK(j["graphics"]["version"] == "0.0" && j["graphics"]["compute"] == false,
          "sin contexto las capacidades graficas van apagadas");
    {
        Rendering::CapacidadesGrafico c;
        c.versionMayor = 4;
        c.versionMenor = 6;
        c.compute = c.drawIndirect = c.multiDraw = c.lecturaAsincrona = true;
        e.fijarCapacidades(c);
        const json g = ControlEditor::estadisticasJson(e)["graphics"];
        CHECK(g["version"] == "4.6" && g["compute"] == true && g["gles"] == false &&
                  g["asyncReadback"] == true,
              "las capacidades del contexto salen en stats");
        e.reiniciar();
        CHECK(e.capacidades().versionMayor == 4, "reiniciar las estadisticas no borra las capacidades");
    }

    for (int i = 0; i < Estadisticas::kVentana + 5; ++i) e.cerrarCuadro(10.0f);
    CHECK(e.cuadrosEnPromedio() == Estadisticas::kVentana && e.promedio().msCuadro == 10.0f,
          "el promedio usa solo los ultimos cuadros");

    EditorFalso ed;
    AccionesControlEditor a(ed.destinos());
    json res;
    std::string codigo;
    CHECK(correr(a, "stats", {}, res, codigo) == R::Listo && res.contains("frame") &&
              res.contains("average"),
          "el comando stats responde en el menu");
}

}  // namespace

int main() {
    protocolo();
    reglasDeEstado();
    avanceDeCuadros();
    tecladoYMouse();
    consola();
    idaYVueltaPorUdp();
    estadisticas();
    if (fallos == 0) {
        std::cout << "OK: " << total << " comprobaciones, 0 fallos" << std::endl;
        return 0;
    }
    std::cout << fallos << " de " << total << " comprobaciones fallaron" << std::endl;
    return 1;
}
