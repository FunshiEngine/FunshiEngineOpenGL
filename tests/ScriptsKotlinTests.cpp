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
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>

#include "../FunshiEngineGL/src/Assets/Tipos/TiposArchivo.h"
#include "../FunshiEngineGL/src/Behaviour/Backends/BackendKotlin.h"
#include "../FunshiEngineGL/src/Behaviour/Backends/ResolucionKotlin.h"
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

void probarRegistroYMetadatosKotlin() {
    check(std::string(ScriptRuntime::lenguajeDeFuente("Scripts/Heroe.kt")) ==
              "kotlin",
          "ScriptRuntime reconoce extension .kt como kotlin");
    check(ScriptRuntime::backendPara("kotlin") != nullptr,
          "BackendKotlin esta registrado en ScriptRuntime");
    check(TiposArchivo::clasificar("Scripts/Heroe.kt") ==
              TipoArchivo::ScriptKotlin,
          "TiposArchivo clasifica .kt como ScriptKotlin");
}

void probarCompilacionEjecucionYHotReloadKotlin() {
    if (!BackendKotlin::disponible()) {
        std::cout << "[INFO] kotlinc no instalado en este entorno; omitiendo "
                     "compilacion JVM en vivo.\n";
        return;
    }

    const fs::path tmpDir =
        fs::temp_directory_path() / "funshi_test_scripts_kotlin";
    std::error_code ec;
    fs::remove_all(tmpDir, ec);
    fs::create_directories(tmpDir, ec);
    const fs::path scriptPath = tmpDir / "HeroeKotlin.kt";
    {
        std::ofstream f(scriptPath, std::ios::out | std::ios::trunc);
        f << R"KOTLIN(
class HeroeKotlin : ScriptFunshi() {
    var velocidad: Float = 6.0f
    var vidas: Int = 3

    override fun iniciar(objeto: Entidad) {
        objeto.fijarPosicion(2.0f, 0.0f, 0.0f)
    }

    override fun actualizar(objeto: Entidad, dt: Float) {
        val (mx, _) = Input.eje2D("Mover")
        objeto.trasladar(mx * velocidad * dt, 0.0f, 0.0f)
        if (Input.accionPresionada("Saltar")) {
            vidas += 1
        }
    }
}
)KOTLIN";
    }

    GameObject obj;
    std::snprintf(obj.inputName, sizeof(obj.inputName), "JugadorKotlin");
    if (!obj.getComponent<Transform>())
        obj.addComponent(std::make_unique<Transform>());
    InputScripts input;
    input.mapaAcciones().aplicarPreset("fps");
    MotorScript::inyectarServiciosScript(nullptr, nullptr, &input);

    ComportamientoCargado comp;
    std::string error;
    const bool ok = ScriptRuntime::compilarYCargar(
        scriptPath.string(), "HeroeKotlin", comp, error);
    if (!ok) std::cerr << "Error Kotlin: " << error << '\n';
    check(ok, "BackendKotlin compila y carga HeroeKotlin.kt");

    if (comp.valido()) {
        check(comp.lenguaje == "kotlin", "lenguaje cargado es kotlin");
        check(comp.campos.size() >= 2,
              "SerializeField Kotlin detecta propiedades var (velocidad, vidas)");

        // Inyectar velocidad = 8.0f y verificar reflejo.
        std::vector<ReflejoScripts::ValorCampo> iny;
        ReflejoScripts::ValorCampo vVel;
        vVel.nombre = "velocidad";
        vVel.tag = ReflejoScripts::TagTipo::Flotante;
        vVel.contenido = 8.0f;
        iny.push_back(vVel);
        ScriptRuntime::inyectar(comp, iny);

        ScriptRuntime::llamarInicio(comp, &obj);
        input.onKey(68, 1);  // D -> Mover +X
        input.onKey(32, 1);  // SPACE -> Saltar
        ScriptRuntime::llamarActualizar(comp, &obj, 0.5f);

        const float* pos = obj.getComponent<Transform>()->getTranslatef();
        check(std::fabs(pos[0] - 6.0f) < 1e-2f,
              "script Kotlin movio objeto via Input.eje2D (2 + 8*0.5 = 6)");

        int vidasFinal = 0;
        for (const auto& c : ScriptRuntime::extraer(comp)) {
            if (c.nombre == "vidas") vidasFinal = c.como<int>();
        }
        check(vidasFinal == 4,
              "script Kotlin incremento vidas=4 al detectar Input.accionPresionada(Saltar)");

        // Hot reload: modificar el .kt para multiplicar por 2 y recargar.
        std::this_thread::sleep_for(std::chrono::milliseconds(1100));
        {
            std::ofstream f(scriptPath, std::ios::out | std::ios::trunc);
            f << R"KOTLIN(
class HeroeKotlin : ScriptFunshi() {
    var velocidad: Float = 20.0f
    var vidas: Int = 99

    override fun iniciar(objeto: Entidad) {
        objeto.fijarPosicion(100.0f, 0.0f, 0.0f)
    }

    override fun actualizar(objeto: Entidad, dt: Float) {}
}
)KOTLIN";
        }
        check(ScriptRuntime::cambioElFuente(comp),
              "ScriptRuntime::cambioElFuente detecta edicion de .kt");
        ScriptRuntime::descargar(comp, &obj);

        ComportamientoCargado comp2;
        std::string err2;
        const bool ok2 = ScriptRuntime::compilarYCargar(
            scriptPath.string(), "HeroeKotlin", comp2, err2);
        if (!ok2) std::cerr << "Error Kotlin hot reload: " << err2 << '\n';
        check(ok2, "hot reload recompila y recarga HeroeKotlin.kt");
        if (comp2.valido()) {
            ScriptRuntime::llamarInicio(comp2, &obj);
            const float* pos2 = obj.getComponent<Transform>()->getTranslatef();
            check(std::fabs(pos2[0] - 100.0f) < 1e-2f,
                  "hot reload Kotlin aplico nueva posicion X=100");
            ScriptRuntime::descargar(comp2, &obj);
        }
    }

    MotorScript::inyectarServiciosScript(nullptr, nullptr, nullptr);
    ScriptRuntime::apagarScripts();
    fs::remove_all(tmpDir, ec);
}

}  // namespace

int main() {
    probarRegistroYMetadatosKotlin();
    probarCompilacionEjecucionYHotReloadKotlin();
    if (fallos > 0) {
        std::cerr << fallos << " pruebas fallaron en scripts-kotlin-tests\n";
        return 1;
    }
    std::cout << "[OK] scripts-kotlin-tests\n";
    return 0;
}
