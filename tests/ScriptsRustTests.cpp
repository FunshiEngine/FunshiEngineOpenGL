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
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

#include "../FunshiEngineGL/src/Assets/Tipos/TiposArchivo.h"
#include "../FunshiEngineGL/src/Behaviour/Backends/BackendRust.h"
#include "../FunshiEngineGL/src/Behaviour/Backends/ResolucionRust.h"
#include "../FunshiEngineGL/src/Behaviour/Backends/SdkRustEmbebido.h"
#include "../FunshiEngineGL/src/Behaviour/ScriptGameObject.h"
#include "../FunshiEngineGL/src/Behaviour/ScriptRuntime.h"
#include "../FunshiEngineGL/src/Input/InputScripts.h"
#include "../FunshiEngineGL/src/Objetos/Componentes/Escena/Transform.h"
#include "../FunshiEngineGL/src/Objetos/GameObject.h"

namespace fs = std::filesystem;

namespace {

int fallos = 0;

void check(bool cond, const char* msg) {
    if (!cond) {
        std::cerr << "[FAIL] " << msg << '\n';
        ++fallos;
    }
}

void probarRegistroYMetadatosRust() {
    check(std::string(ScriptRuntime::lenguajeDeFuente("Scripts/Jugador.rs")) ==
              "rust",
          "ScriptRuntime reconoce extension .rs como rust");
    check(ScriptRuntime::backendPara("rust") != nullptr,
          "BackendRust esta registrado en ScriptRuntime");
    check(TiposArchivo::clasificar("Scripts/Jugador.rs") ==
              TipoArchivo::ScriptRust,
          "TiposArchivo clasifica .rs como ScriptRust");
    check(std::string(SdkRustEmbebido::kCodigoSdk).find("funshi_rs_crear") !=
              std::string::npos,
          "SDK Rust embebido exporta contrato ABI C funshi_rs_crear");

    ComportamientoCargado comp;
    std::string error;
    check(!ScriptRuntime::compilarYCargar("/ruta/que/no/existe/Foo.rs", "Foo",
                                          comp, error),
          "compilarYCargar falla limpiamente si el .rs no existe");
    check(!error.empty(), "mensaje de error no vacio al fallar .rs inexistente");
}

void probarCompilacionYEjecucionRustSiDisponible() {
    if (!BackendRust::disponible()) {
        std::cout << "[INFO] rustc no instalado en este entorno; omitiendo "
                     "compilacion cdylib en vivo.\n";
        return;
    }

    const fs::path tmpDir =
        fs::temp_directory_path() / "funshi_test_scripts_rust";
    std::error_code ec;
    fs::create_directories(tmpDir, ec);
    const fs::path scriptPath = tmpDir / "MoverRust.rs";
    {
        std::ofstream f(scriptPath, std::ios::out | std::ios::trunc);
        f << R"RUST(
use funshi_sdk::*;

#[derive(Default)]
pub struct MoverRust {
    pub velocidad: f32,
    pub vidas: i32,
}

impl Comportamiento for MoverRust {
    fn iniciar(&mut self, ctx: &Contexto) {
        if self.velocidad == 0.0 { self.velocidad = 4.0; }
        ctx.propio().fijar_posicion(1.0, 2.0, 3.0);
    }

    fn actualizar(&mut self, ctx: &Contexto, dt: f32) {
        let (mx, _) = ctx.input().eje2d("Mover");
        ctx.propio().trasladar(mx * self.velocidad * dt, 0.0, 0.0);
    }
}

funshi_script!(MoverRust {
    velocidad: f32,
    vidas: i32,
});
)RUST";
    }

    GameObject obj;
    std::snprintf(obj.inputName, sizeof(obj.inputName), "JugadorRust");
    if (!obj.getComponent<Transform>())
        obj.addComponent(std::make_unique<Transform>());
    InputScripts input;
    input.mapaAcciones().aplicarPreset("fps");
    MotorScript::inyectarServiciosScript(nullptr, nullptr, &input);

    ComportamientoCargado comp;
    std::string error;
    check(ScriptRuntime::compilarYCargar(scriptPath.string(), "MoverRust", comp,
                                         error),
          "BackendRust compila y carga MoverRust.rs");
    if (!error.empty()) std::cerr << "Error Rust: " << error << '\n';

    if (comp.valido()) {
        check(comp.lenguaje == "rust", "lenguaje cargado es rust");
        check(comp.campos.size() == 2,
              "SerializeField Rust detecta 2 campos (velocidad, vidas)");

        std::vector<ReflejoScripts::ValorCampo> iny;
        ReflejoScripts::ValorCampo vVel;
        vVel.nombre = "velocidad";
        vVel.tag = ReflejoScripts::TagTipo::Flotante;
        vVel.contenido = 10.0f;
        iny.push_back(vVel);
        ScriptRuntime::inyectar(comp, iny);

        const auto extraidos = ScriptRuntime::extraer(comp);
        bool velOk = false;
        for (const auto& c : extraidos) {
            if (c.nombre == "velocidad" && std::fabs(c.como<float>() - 10.0f) < 1e-3f)
                velOk = true;
        }
        check(velOk, "inyectar/extraer SerializeField en Rust preserva velocidad=10");

        ScriptRuntime::llamarInicio(comp, &obj);
        input.onKey(68, 1);  // D -> Mover +X
        ScriptRuntime::llamarActualizar(comp, &obj, 0.5f);
        const float* pos = obj.getComponent<Transform>()->getTranslatef();
        check(std::fabs(pos[0] - 6.0f) < 1e-2f,
              "script Rust movio el objeto usando Input Actions (1 + 10*0.5 = 6)");

        ScriptRuntime::descargar(comp, &obj);
    }

    MotorScript::inyectarServiciosScript(nullptr, nullptr, nullptr);
    fs::remove_all(tmpDir, ec);
}

}  // namespace

int main() {
    probarRegistroYMetadatosRust();
    probarCompilacionYEjecucionRustSiDisponible();
    if (fallos > 0) {
        std::cerr << fallos << " pruebas fallaron en scripts-rust-tests\n";
        return 1;
    }
    std::cout << "[OK] scripts-rust-tests\n";
    return 0;
}
