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
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <iostream>
#include <string>

#include "../FunshiEngineGL/src/Behaviour/ScriptGameObject.h"
#include "../FunshiEngineGL/src/Input/Acciones/MapaAccionesJuego.h"
#include "../FunshiEngineGL/src/Input/InputScripts.h"

namespace fs = std::filesystem;

namespace {

int fallos = 0;

void check(bool condicion, const char* msg) {
    if (!condicion) {
        std::cerr << "[FAIL] " << msg << '\n';
        ++fallos;
    }
}

bool cerca(float a, float b, float eps = 1e-3f) {
    return std::fabs(a - b) <= eps;
}

void probarPresetsYPersistencia() {
    MapaAccionesJuego mapa;
    check(mapa.aplicarPreset("fps"), "preset fps se aplica");
    check(mapa.buscar("Mover") != nullptr, "preset fps contiene Mover");
    check(mapa.buscar("Saltar") != nullptr, "preset fps contiene Saltar");
    check(mapa.buscar("Disparar") != nullptr, "preset fps contiene Disparar");

    const fs::path tmp =
        fs::temp_directory_path() / "funshi_test_input_actions.json";
    std::error_code ec;
    fs::remove(tmp, ec);

    check(mapa.guardarEnArchivo(tmp.string()), "guardado atomico JSON");
    check(fs::exists(tmp, ec), "archivo InputActions.json existe");

    MapaAccionesJuego recargado;
    check(recargado.cargarDesdeArchivo(tmp.string(), true),
          "carga desde InputActions.json");
    check(recargado.acciones().size() == mapa.acciones().size(),
          "cantidad de acciones preservada en round-trip");
    check(recargado.buscar("Mover") != nullptr &&
              recargado.buscar("Mover")->tipo == TipoAccionJuego::Eje2D,
          "tipo Eje2D preservado en round-trip");

    // Reasignar en runtime y luego restablecer al valor base del proyecto.
    BindingEntrada nuevo;
    nuevo.dispositivo = DispositivoEntrada::Teclado;
    nuevo.codigo = "K";
    check(recargado.reemplazarBindings("Saltar", nuevo),
          "reemplazarBindings reemplaza bindings de Saltar");
    check(recargado.buscar("Saltar")->bindings.size() == 1 &&
              recargado.buscar("Saltar")->bindings[0].codigo == "K",
          "Saltar quedo solo en K");
    check(recargado.restablecer(), "restablecer vuelve a bindings base");
    check(recargado.buscar("Saltar")->bindings.size() == 3,
          "Saltar recupero sus 3 bindings base tras restablecer");

    fs::remove(tmp, ec);
}

void probarEvaluacionDigitalEjesYFlancos() {
    InputScripts input;
    check(input.mapaAcciones().aplicarPreset("fps"), "preset fps en InputScripts");

    // Frame 1: presionar SPACE -> Saltar activa y presionada, no soltada.
    input.onKey(32, 1);  // SPACE press
    check(input.accionActiva("Saltar"), "Saltar activa al pulsar SPACE");
    check(input.accionPresionada("Saltar"), "Saltar flanco presionada en frame 1");
    check(!input.accionSoltada("Saltar"), "Saltar no soltada en frame 1");
    check(input.ultimaTeclaPresionada() == "SPACE",
          "ultimaTeclaPresionada registra SPACE");

    // Frame 2: SPACE sostenida -> activa, ni presionada ni soltada.
    input.avanzarFrame();
    check(input.accionActiva("Saltar"), "Saltar sigue activa en frame 2");
    check(!input.accionPresionada("Saltar"), "Saltar sin flanco presionada en frame 2");
    check(!input.accionSoltada("Saltar"), "Saltar sin flanco soltada en frame 2");
    check(input.ultimaTeclaPresionada().empty(),
          "ultimaTeclaPresionada se limpia al avanzar frame");

    // Frame 3: soltar SPACE -> no activa, soltada = true.
    input.onKey(32, 0);  // SPACE release
    check(!input.accionActiva("Saltar"), "Saltar inactiva al soltar SPACE");
    check(input.accionSoltada("Saltar"), "Saltar flanco soltada en frame 3");

    input.avanzarFrame();
    check(!input.accionSoltada("Saltar"), "Saltar flanco soltada limpio en frame 4");

    // Eje 2D diagonal (W + D) normalizado a magnitud <= 1.
    input.onKey(87, 1);  // W (+Y)
    input.onKey(68, 1);  // D (+X)
    float x = 0.0f;
    float y = 0.0f;
    input.accionEje2D("Mover", x, y);
    check(cerca(x, 0.7071f, 0.01f) && cerca(y, 0.7071f, 0.01f),
          "Mover diagonal W+D normalizado a longitud 1");
    input.onKey(87, 0);
    input.onKey(68, 0);
    input.avanzarFrame();

    // Gamepad con zona muerta + boton A.
    unsigned char botones[15] = {};
    float ejes[6] = {};
    ejes[0] = 0.05f;  // dentro de zona muerta (0.18) -> 0
    input.actualizarGamepad(botones, 15, ejes, 6);
    input.accionEje2D("Mover", x, y);
    check(cerca(x, 0.0f), "eje gamepad dentro de zona muerta devuelve 0");

    ejes[0] = 1.0f;
    botones[0] = 1;  // GP A -> Saltar
    input.actualizarGamepad(botones, 15, ejes, 6);
    input.accionEje2D("Mover", x, y);
    check(cerca(x, 1.0f), "eje gamepad al maximo devuelve 1.0");
    check(input.accionActiva("Saltar") && input.accionPresionada("Saltar"),
          "gamepad boton A dispara accion Saltar");
    check(input.ultimaTeclaPresionada() == "GP_A",
          "ultimaTeclaPresionada registra GP_A");

    // Tactil virtual (Android / UI).
    input.avanzarFrame();
    botones[0] = 0;
    ejes[0] = 0.0f;
    input.actualizarGamepad(botones, 15, ejes, 6);
    input.avanzarFrame();
    input.inyectarTactilVirtual("TOUCH_FIRE", 1.0f);
    check(input.accionActiva("Disparar") && input.accionPresionada("Disparar"),
          "tactil virtual TOUCH_FIRE dispara Disparar");
    input.inyectarTactilVirtual("TOUCH_FIRE", 0.0f);

    // Eje 1D (preset platformer2d).
    check(input.mapaAcciones().aplicarPreset("platformer2d"),
          "preset platformer2d se aplica");
    input.onKey(65, 1);  // A (-1)
    check(cerca(input.accionValor("MoverX"), -1.0f),
          "MoverX con A devuelve -1.0");
    input.onKey(68, 1);  // D (+1) -> se cancelan a 0
    check(cerca(input.accionValor("MoverX"), 0.0f),
          "MoverX con A+D se cancelan a 0.0");
}

void probarApiScriptServicesV16() {
    const MotorScript::ScriptServices* srv = MotorScript::tablaServicios();
    check(srv != nullptr && srv->version >= 16 &&
              MotorScript::versionRuntimeScript >= 21,
          "ScriptServices expone version >= 16 y versionRuntimeScript >= 21");

    InputScripts input;
    MotorScript::inyectarServiciosScript(nullptr, nullptr, &input);

    check(srv->accionDefinir("Dash", 0), "accionDefinir crea Dash digital");
    check(srv->accionAgregarBinding("Dash", "teclado", "LEFT_SHIFT", 1.0f, 0),
          "accionAgregarBinding agrega LEFT_SHIFT a Dash");
    input.mapaAcciones().fijarComoBase();

    input.onKey(340, 1);  // LEFT_SHIFT
    check(srv->accionActiva("Dash"), "srv->accionActiva detecta Dash");
    check(srv->accionPresionada("Dash"), "srv->accionPresionada detecta Dash");
    check(std::string(srv->accionUltimaTeclaPresionada()) == "LEFT_SHIFT",
          "srv->accionUltimaTeclaPresionada reporta LEFT_SHIFT");

    const std::string jsonStr = srv->accionListarJson();
    check(jsonStr.find("\"Dash\"") != std::string::npos,
          "srv->accionListarJson contiene Dash");

    // Reemplazar binding a "Q" en runtime.
    check(srv->accionReemplazarBindings("Dash", "teclado", "Q"),
          "srv->accionReemplazarBindings cambia Dash a Q");
    check(!srv->accionActiva("Dash"), "LEFT_SHIFT ya no activa Dash");
    input.onKey(81, 1);  // Q
    check(srv->accionActiva("Dash"), "Q ahora activa Dash");

    // Guardar perfil y restablecer.
    const fs::path perfil =
        fs::temp_directory_path() / "funshi_test_perfil_input.json";
    std::error_code ec;
    fs::remove(perfil, ec);
    check(srv->accionGuardarPerfil(perfil.string().c_str()),
          "srv->accionGuardarPerfil guarda override del jugador");
    check(fs::exists(perfil, ec), "archivo de perfil existe");
    check(srv->accionRestablecer(), "srv->accionRestablecer vuelve a LEFT_SHIFT");
    check(srv->accionActiva("Dash"),
          "LEFT_SHIFT vuelve a activar Dash tras restablecer");

    fs::remove(perfil, ec);
    MotorScript::inyectarServiciosScript(nullptr, nullptr, nullptr);
}

}  // namespace

int main() {
    probarPresetsYPersistencia();
    probarEvaluacionDigitalEjesYFlancos();
    probarApiScriptServicesV16();
    if (fallos > 0) {
        std::cerr << fallos << " pruebas fallaron en input-actions-tests\n";
        return 1;
    }
    std::cout << "[OK] input-actions-tests\n";
    return 0;
}
