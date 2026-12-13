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
#include <cstring>
#include <filesystem>
#include <functional>
#include <fstream>
#include <iostream>
#include <chrono>
#include <string>
#include <thread>

#include "../FunshiEngineGL/src/Assets/Tipos/TiposArchivo.h"
#include "../FunshiEngineGL/src/Behaviour/Backends/BackendRust.h"
#include "../FunshiEngineGL/src/Behaviour/Backends/ResolucionRust.h"
#include "../FunshiEngineGL/src/Behaviour/Backends/SdkRustEmbebido.h"
#include "../FunshiEngineGL/src/Behaviour/ScriptGameObject.h"
#include "../FunshiEngineGL/src/Behaviour/ScriptRuntime.h"
#include "../FunshiEngineGL/src/Hilos/HiloActual.h"
#include "../FunshiEngineGL/src/Hilos/TareasScript.h"
#include "../FunshiEngineGL/src/Input/InputScripts.h"
#include "../FunshiEngineGL/src/Red/RedScripts.h"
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


// Tareas desde Rust: el trabajo corre en un hilo del pool, al_terminar y
// despues vuelven al principal en procesar(), y descargar cancela lo pendiente.
void probarTareasRustSiDisponible() {
    if (!BackendRust::disponible()) return;
    Hilos::fijarHiloPrincipal();
    const fs::path tmpDir =
        fs::temp_directory_path() / "funshi_test_scripts_rust_tareas";
    std::error_code ec;
    fs::create_directories(tmpDir, ec);
    const fs::path scriptPath = tmpDir / "TareasRust.rs";
    {
        std::ofstream f(scriptPath, std::ios::out | std::ios::trunc);
        f << R"RUST(
use funshi_sdk::*;
use std::cell::Cell;
use std::rc::Rc;

#[derive(Default)]
pub struct TareasRust {
    pub resultado: i32,
    pub esperas: i32,
    res: Rc<Cell<i32>>,
    esp: Rc<Cell<i32>>,
}

impl Comportamiento for TareasRust {
    fn iniciar(&mut self, ctx: &Contexto) {
        let t = ctx.tareas();
        let res = self.res.clone();
        t.en_segundo_plano(
            move || ((1..=100).sum::<i32>(), !t.es_hilo_principal()),
            move |(suma, otro_hilo)| {
                let principal = t.es_hilo_principal();
                res.set(suma + if otro_hilo { 10000 } else { 0 }
                             + if principal { 100000 } else { 0 });
            },
        );
        let esp = self.esp.clone();
        t.despues(0.05, move || esp.set(esp.get() + 1));
        let esp = self.esp.clone();
        t.despues(1000.0, move || esp.set(esp.get() + 100));
    }

    fn actualizar(&mut self, _ctx: &Contexto, _dt: f32) {
        self.resultado = self.res.get();
        self.esperas = self.esp.get();
    }
}

funshi_script!(TareasRust {
    resultado: i32,
    esperas: i32,
});
)RUST";
    }

    ComportamientoCargado comp;
    std::string error;
    check(ScriptRuntime::compilarYCargar(scriptPath.string(), "TareasRust", comp,
                                         error),
          "BackendRust compila y carga TareasRust.rs");
    if (!error.empty()) std::cerr << "Error Rust: " << error << '\n';
    if (comp.valido()) {
        auto campo = [&](const char* nombre) {
            ScriptRuntime::llamarActualizar(comp, nullptr, 0.0f);
            for (const auto& c : ScriptRuntime::extraer(comp))
                if (c.nombre == nombre) return c.como<int>();
            return -999;
        };
        ScriptRuntime::llamarInicio(comp, nullptr);
        check(ScriptRuntime::tareas().activas(comp.instancia) == 3,
              "iniciar dejo 3 tareas del script Rust");
        for (int i = 0; i < 400 && campo("resultado") == 0; ++i) {
            ScriptRuntime::tareas().procesar(0.0f);
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        // 5050 de la suma + 10000 si el trabajo corrio en otro hilo + 100000
        // si al_terminar corrio en el principal.
        check(campo("resultado") == 115050,
              "Rust: el trabajo corre en otro hilo y al_terminar en el principal "
              "con el resultado (5050)");
        ScriptRuntime::tareas().procesar(0.06f);
        check(campo("esperas") == 1, "Rust: despues corre a tiempo");
        ScriptRuntime::descargar(comp, nullptr);
        check(ScriptRuntime::tareas().activas() == 0,
              "Rust: descargar cancela las tareas del script");
    }
    fs::remove_all(tmpDir, ec);
}

// Red desde Rust: el script abre la partida, decide quien entra, recibe un
// mensaje armado con Escritor y contesta; al descargarlo se quitan sus oyentes.
void probarRedRustSiDisponible() {
    if (!BackendRust::disponible()) return;
    const fs::path tmpDir = fs::temp_directory_path() / "funshi_test_scripts_rust_red";
    std::error_code ec;
    fs::create_directories(tmpDir, ec);
    const fs::path scriptPath = tmpDir / "RedRust.rs";
    {
        std::ofstream f(scriptPath, std::ios::out | std::ios::trunc);
        f << R"RUST(
use funshi_sdk::*;
use std::cell::Cell;
use std::rc::Rc;

#[derive(Default)]
pub struct RedRust {
    pub conectados: i32,
    pub ultimo: i32,
    pub rechazados: i32,
    con: Rc<Cell<i32>>,
    ult: Rc<Cell<i32>>,
    rec: Rc<Cell<i32>>,
}

impl Comportamiento for RedRust {
    fn iniciar(&mut self, ctx: &Contexto) {
        let red = ctx.red();
        let rec = self.rec.clone();
        red.al_pedir_entrada(move |_j, texto| {
            if texto == "malo" { rec.set(rec.get() + 1); false } else { true }
        });
        let con = self.con.clone();
        red.al_conectar_jugador(move |_j| con.set(con.get() + 1));
        let ult = self.ult.clone();
        red.al_recibir("hola", move |jugador, m| {
            let x = m.entero();
            let nombre = m.texto();
            ult.set(x);
            let mut r = Escritor::new();
            r.entero(x * 2).texto(&format!("eco {}", nombre));
            red.enviar(jugador, "eco", r.datos(), Canal::EnOrden);
        });
        red.iniciar_servidor(0, 4, "sala");
    }

    fn actualizar(&mut self, _ctx: &Contexto, _dt: f32) {
        self.conectados = self.con.get();
        self.ultimo = self.ult.get();
        self.rechazados = self.rec.get();
    }
}

funshi_script!(RedRust {
    conectados: i32,
    ultimo: i32,
    rechazados: i32,
});
)RUST";
    }

    ComportamientoCargado comp;
    std::string error;
    check(ScriptRuntime::compilarYCargar(scriptPath.string(), "RedRust", comp, error),
          "BackendRust compila y carga RedRust.rs");
    if (!error.empty()) std::cerr << "Error Rust: " << error << '\n';
    if (comp.valido()) {
        using namespace FunshiRed;
        auto campo = [&](const char* nombre) {
            ScriptRuntime::llamarActualizar(comp, nullptr, 0.0f);
            for (const auto& c : ScriptRuntime::extraer(comp))
                if (c.nombre == nombre) return c.como<int>();
            return -999;
        };
        RedScripts& global = RedScripts::global();
        ScriptRuntime::llamarInicio(comp, nullptr);
        check(global.esServidor(), "Rust: el script abrio la partida");
        check(global.oyentes(comp.instancia) == 3, "Rust: el script dejo 3 oyentes");
        SesionRed sesionCliente;
        RedScripts cliente(sesionCliente);
        int eco = 0;
        std::string textoEco;
        int dc = 0;
        cliente.suscribir(&dc, AvisoRed::Recibir, "eco", [&](DatosAvisoRed& d) {
            if (d.tam >= 6) {
                std::memcpy(&eco, d.datos, 4);
                const int n = d.datos[4] | (d.datos[5] << 8);
                if (6 + n <= d.tam)
                    textoEco.assign(reinterpret_cast<const char*>(d.datos + 6),
                                    static_cast<std::size_t>(n));
            }
        });
        auto bombear = [&](const std::function<bool()>& listo) {
            for (int i = 0; i < 600 && !listo(); ++i) {
                global.actualizar(0.016f);
                cliente.actualizar(0.016f);
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
            }
            return listo();
        };
        const int puerto = global.sesion().puertoLocal();
        OpcionesConexionRed oc;
        oc.clave = "sala";
        oc.datosEntrada = "malo";
        cliente.conectar("127.0.0.1", puerto, oc);
        bombear([&] { return cliente.estado() == EstadoRed::Desconectado; });
        check(campo("rechazados") == 1 &&
                  cliente.ultimoMotivo() == MotivoRed::RechazadoPorServidor,
              "Rust: al_pedir_entrada deja afuera a 'malo'");
        oc.datosEntrada = "Ivan";
        cliente.conectar("127.0.0.1", puerto, oc);
        check(bombear([&] { return campo("conectados") == 1; }),
              "Rust: al_conectar_jugador se entera");
        const unsigned char hola[] = {21, 0, 0, 0, 3, 0, 'A', 'n', 'a'};
        cliente.enviar(-1, "hola", hola, sizeof(hola), CanalRed::EnOrden);
        check(bombear([&] { return eco != 0; }), "Rust: el script contesta");
        check(campo("ultimo") == 21 && eco == 42 && textoEco == "eco Ana",
              "Rust: Lector y Escritor arman y leen el mensaje");
        ScriptRuntime::descargar(comp, nullptr);
        check(global.oyentes() == 0, "Rust: descargar quita los oyentes del script");
        global.desconectar();
    }
    fs::remove_all(tmpDir, ec);
}
}  // namespace

int main() {
    probarRegistroYMetadatosRust();
    probarCompilacionYEjecucionRustSiDisponible();
    probarTareasRustSiDisponible();
    probarRedRustSiDisponible();
    if (fallos > 0) {
        std::cerr << fallos << " pruebas fallaron en scripts-rust-tests\n";
        return 1;
    }
    std::cout << "[OK] scripts-rust-tests\n";
    return 0;
}
