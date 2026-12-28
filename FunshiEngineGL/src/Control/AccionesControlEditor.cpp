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
#include "AccionesControlEditor.h"
#include "EstadisticasControl.h"
#include "../Rendering/Estadisticas/EstadisticasCuadro.h"

#include "../Input/InputScripts.h"
#include "../States/OrquestadorEstadoGUI.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <ctime>
#include <utility>

namespace ControlEditor {

namespace {

using Tecla = OrquestadorEstadoGUI::TeclaSimulacion;

constexpr int kAccionSoltar = 0;   // GLFW_RELEASE
constexpr int kAccionPulsar = 1;   // GLFW_PRESS
constexpr int kMaximoCuadrosAvance = 10000;
constexpr std::size_t kMaximoLineasConsola = 500;

std::string enMayusculas(std::string texto) {
    std::transform(texto.begin(), texto.end(), texto.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return texto;
}

std::string nombreNivel(NivelDiagnostico nivel) {
    switch (nivel) {
        case NivelDiagnostico::Depuracion: return "debug";
        case NivelDiagnostico::Informacion: return "info";
        case NivelDiagnostico::Advertencia: return "warning";
        case NivelDiagnostico::Error: return "error";
        case NivelDiagnostico::Critico: return "critical";
    }
    return "info";
}

// Lista de nombres de tecla de un argumento: acepta un texto o un arreglo de
// textos. Devuelve false si algun elemento no es texto.
bool leerNombres(const nlohmann::json& args, const char* campo, std::vector<std::string>& salida) {
    salida.clear();
    const auto it = args.find(campo);
    if (it == args.end() || it->is_null()) return true;
    if (it->is_string()) {
        salida.push_back(it->get<std::string>());
        return true;
    }
    if (!it->is_array()) return false;
    for (const auto& valor : *it) {
        if (!valor.is_string()) return false;
        salida.push_back(valor.get<std::string>());
    }
    return true;
}

// Boton del mouse: 0/1/2 o left/right/middle (tambien en espanol).
int botonDe(const nlohmann::json& valor) {
    if (valor.is_number_integer()) {
        const int b = valor.get<int>();
        return (b >= 0 && b <= 7) ? b : -1;
    }
    if (!valor.is_string()) return -1;
    const std::string n = enMayusculas(valor.get<std::string>());
    if (n == "LEFT" || n == "IZQUIERDO") return 0;
    if (n == "RIGHT" || n == "DERECHO") return 1;
    if (n == "MIDDLE" || n == "MEDIO") return 2;
    return -1;
}

}  // namespace

AccionesControlEditor::AccionesControlEditor(Destinos destinos)
    : destinos_(std::move(destinos)) {
    inicioSesion_ = ahora();
}

// Mismo formato que RegistroDiagnosticos (2026-12-22T18:00:00.123Z), para
// comparar como texto con la fecha de cada evento.
std::string AccionesControlEditor::ahora() const {
    if (destinos_.ahoraUtc) return destinos_.ahoraUtc();
    using namespace std::chrono;
    const system_clock::time_point t = system_clock::now();
    const auto ms = duration_cast<milliseconds>(t.time_since_epoch()) % 1000;
    const std::time_t segundos = system_clock::to_time_t(t);
    std::tm utc{};
#ifdef _WIN32
    if (gmtime_s(&utc, &segundos) != 0) return {};
#else
    if (!gmtime_r(&segundos, &utc)) return {};
#endif
    char base[32] = {};
    std::strftime(base, sizeof(base), "%Y-%m-%dT%H:%M:%S", &utc);
    char texto[40] = {};
    std::snprintf(texto, sizeof(texto), "%s.%03lldZ", base, static_cast<long long>(ms.count()));
    return texto;
}

bool AccionesControlEditor::enSimulacion() const {
    return destinos_.orquestador && destinos_.orquestador->enSimulacion();
}

bool AccionesControlEditor::pausada() const {
    return destinos_.orquestador && destinos_.orquestador->simulacionPausada();
}

InputScripts* AccionesControlEditor::input() const {
    return destinos_.input ? destinos_.input() : nullptr;
}

void AccionesControlEditor::olvidarInput() {
    teclasMantenidas_.clear();
    teclasPorSoltar_.clear();
    teclasTapCola_.clear();
    teclaTapActiva_ = -1;
    botonesPorSoltar_.clear();
}

std::string AccionesControlEditor::estado() const {
    if (!destinos_.orquestador) return "menu";
    if (destinos_.orquestador->menuDebeEstarVisible()) return "menu";
    if (destinos_.orquestador->enModoJuego()) return "playing";
    if (destinos_.orquestador->enDepuracion()) return "debugging";
    return "editing";
}

nlohmann::json AccionesControlEditor::resumenEstado() const {
    nlohmann::json j;
    j["state"] = estado();
    j["paused"] = enSimulacion() && pausada();
    j["project"] = destinos_.proyecto ? destinos_.proyecto() : std::string();
    j["scene"] = destinos_.escena ? destinos_.escena() : std::string();
    j["frame"] = cuadro_;
    j["stepping"] = avanceEnCurso();
    nlohmann::json teclas = nlohmann::json::array();
    for (int codigo : teclasMantenidas_) teclas.push_back(InputScripts::nombreDe(codigo));
    j["heldKeys"] = std::move(teclas);
    return j;
}

AccionesControlEditor::Resultado AccionesControlEditor::ejecutar(const Pedido& pedido,
                                                                 nlohmann::json& resultado,
                                                                 std::string& codigo,
                                                                 std::string& mensaje) {
    resultado = nlohmann::json::object();
    codigo.clear();
    mensaje.clear();
    if (!destinos_.orquestador) {
        codigo = "unavailable";
        mensaje = "el editor todavia no termino de arrancar";
        return Resultado::Error;
    }
    const std::string& cmd = pedido.comando;
    // args siempre es un objeto (un pedido armado a mano puede traer null).
    const nlohmann::json args =
        pedido.args.is_object() ? pedido.args : nlohmann::json::object();
    if (cmd == "status") {
        resultado = resumenEstado();
        return Resultado::Listo;
    }
    if (cmd == "stats") {
        resultado = estadisticasJson(Rendering::Estadisticas::global());
        return Resultado::Listo;
    }
    if (avanceEnCurso() && cmd != "console") {
        codigo = "busy";
        mensaje = "hay un avance de cuadros en curso";
        return Resultado::Error;
    }
    if (cmd == "play") return iniciar(true, resultado, codigo, mensaje);
    if (cmd == "debug") return iniciar(false, resultado, codigo, mensaje);
    if (cmd == "pause") return fijarPausa(true, resultado, codigo, mensaje);
    if (cmd == "resume") return fijarPausa(false, resultado, codigo, mensaje);
    if (cmd == "stop") return detener(resultado);
    if (cmd == "reset") return reiniciar(resultado, codigo, mensaje);
    if (cmd == "step") return avanzar(args, codigo, mensaje);
    if (cmd == "keys") return teclas(args, resultado, codigo, mensaje);
    if (cmd == "mouse") return mouse(args, resultado, codigo, mensaje);
    if (cmd == "console") return consola(args, resultado, codigo, mensaje);
    codigo = "unknown_command";
    mensaje = "comando desconocido: " + cmd;
    return Resultado::Error;
}

AccionesControlEditor::Resultado AccionesControlEditor::iniciar(bool juego,
                                                                nlohmann::json& resultado,
                                                                std::string& codigo,
                                                                std::string& mensaje) {
    OrquestadorEstadoGUI& o = *destinos_.orquestador;
    if (o.menuDebeEstarVisible()) {
        codigo = "not_in_editor";
        mensaje = "no hay un proyecto abierto en el editor";
        return Resultado::Error;
    }
    const bool cambio = !o.enSimulacion();
    if (cambio) {
        olvidarInput();
        o.manejarTeclaSimulacion(juego ? Tecla::Juego : Tecla::Depuracion);
    }
    resultado = resumenEstado();
    resultado["changed"] = cambio;
    return Resultado::Listo;
}

AccionesControlEditor::Resultado AccionesControlEditor::fijarPausa(bool pausar,
                                                                   nlohmann::json& resultado,
                                                                   std::string& codigo,
                                                                   std::string& mensaje) {
    if (!enSimulacion()) {
        codigo = "not_simulating";
        mensaje = "la simulacion no esta corriendo (usar play o debug)";
        return Resultado::Error;
    }
    const bool cambio = pausada() != pausar;
    if (cambio) destinos_.orquestador->manejarTeclaSimulacion(Tecla::Pausa);
    resultado = resumenEstado();
    resultado["changed"] = cambio;
    return Resultado::Listo;
}

AccionesControlEditor::Resultado AccionesControlEditor::detener(nlohmann::json& resultado) {
    const bool cambio = enSimulacion();
    if (cambio) destinos_.orquestador->manejarTeclaSimulacion(Tecla::Stop);
    olvidarInput();
    resultado = resumenEstado();
    resultado["changed"] = cambio;
    return Resultado::Listo;
}

AccionesControlEditor::Resultado AccionesControlEditor::reiniciar(nlohmann::json& resultado,
                                                                  std::string& codigo,
                                                                  std::string& mensaje) {
    if (!enSimulacion()) {
        codigo = "not_simulating";
        mensaje = "la simulacion no esta corriendo (usar play o debug)";
        return Resultado::Error;
    }
    destinos_.orquestador->manejarTeclaSimulacion(Tecla::Reset);
    olvidarInput();
    resultado = resumenEstado();
    return Resultado::Listo;
}

AccionesControlEditor::Resultado AccionesControlEditor::avanzar(const nlohmann::json& args,
                                                                std::string& codigo,
                                                                std::string& mensaje) {
    if (!enSimulacion()) {
        codigo = "not_simulating";
        mensaje = "la simulacion no esta corriendo (usar play o debug)";
        return Resultado::Error;
    }
    int cuadros = 1;
    const auto it = args.find("frames");
    if (it != args.end() && !it->is_null()) {
        if (!it->is_number_integer() || it->get<int>() < 1 ||
            it->get<int>() > kMaximoCuadrosAvance) {
            codigo = "invalid_args";
            mensaje = "frames tiene que ser un entero entre 1 y " +
                      std::to_string(kMaximoCuadrosAvance);
            return Resultado::Error;
        }
        cuadros = it->get<int>();
    }
    cuadrosPedidos_ = cuadros;
    cuadrosRestantes_ = cuadros;
    // Pausada: se despausa por N cuadros y se vuelve a pausar. Corriendo: solo
    // se esperan N cuadros.
    repausarAlTerminar_ = pausada();
    if (repausarAlTerminar_) destinos_.orquestador->manejarTeclaSimulacion(Tecla::Pausa);
    return Resultado::Diferido;
}

AccionesControlEditor::Resultado AccionesControlEditor::teclas(const nlohmann::json& args,
                                                               nlohmann::json& resultado,
                                                               std::string& codigo,
                                                               std::string& mensaje) {
    if (!enSimulacion()) {
        codigo = "not_simulating";
        mensaje = "las teclas llegan a los scripts solo con la simulacion corriendo";
        return Resultado::Error;
    }
    InputScripts* in = input();
    if (!in) {
        codigo = "unavailable";
        mensaje = "la escena no tiene input de scripts";
        return Resultado::Error;
    }
    std::vector<std::string> mantener, soltar, pulsar;
    if (!leerNombres(args, "hold", mantener) || !leerNombres(args, "release", soltar) ||
        !leerNombres(args, "tap", pulsar)) {
        codigo = "invalid_args";
        mensaje = "hold, release y tap son listas de nombres de tecla";
        return Resultado::Error;
    }
    if (mantener.empty() && soltar.empty() && pulsar.empty() &&
        !args.value("releaseAll", false)) {
        codigo = "invalid_args";
        mensaje = "falta hold, release, tap o releaseAll";
        return Resultado::Error;
    }
    // Se valida todo antes de tocar el input: un nombre malo no deja medio
    // pedido aplicado.
    auto codigosDe = [&](const std::vector<std::string>& nombres, std::vector<int>& codigos) {
        codigos.clear();
        for (const std::string& nombre : nombres) {
            const int c = InputScripts::codigoDe(enMayusculas(nombre));
            if (c < 0) {
                codigo = "invalid_key";
                mensaje = "tecla desconocida: " + nombre +
                          " (usar los nombres de los scripts: W, SPACE, LEFT_SHIFT, ESCAPE...)";
                return false;
            }
            codigos.push_back(c);
        }
        return true;
    };
    std::vector<int> cMantener, cSoltar, cPulsar;
    if (!codigosDe(mantener, cMantener) || !codigosDe(soltar, cSoltar) ||
        !codigosDe(pulsar, cPulsar))
        return Resultado::Error;

    if (args.value("releaseAll", false)) {
        for (int c : teclasMantenidas_) in->onKey(c, kAccionSoltar);
        teclasMantenidas_.clear();
    }
    for (int c : cSoltar) {
        in->onKey(c, kAccionSoltar);
        teclasMantenidas_.erase(c);
    }
    for (int c : cMantener) {
        in->onKey(c, kAccionPulsar);
        teclasMantenidas_.insert(c);
    }
    // Los taps se encolan de a uno por ciclo (pulsar en un cuadro, soltar en el
    // siguiente) para que dos toques seguidos (ej. tap=["E","E"]) generen dos
    // flancos distintos y nunca se pierda el segundo.
    for (int c : cPulsar) {
        teclasTapCola_.push_back(c);
    }
    if (teclaTapActiva_ < 0 && !teclasTapCola_.empty()) {
        const int primero = teclasTapCola_.front();
        teclasTapCola_.pop_front();
        in->onKey(primero, kAccionPulsar);
        teclaTapActiva_ = primero;
    }
    resultado = resumenEstado();
    resultado["queuedTaps"] = teclasTapCola_.size();
    return Resultado::Listo;
}

AccionesControlEditor::Resultado AccionesControlEditor::mouse(const nlohmann::json& args,
                                                              nlohmann::json& resultado,
                                                              std::string& codigo,
                                                              std::string& mensaje) {
    if (!enSimulacion()) {
        codigo = "not_simulating";
        mensaje = "el mouse llega a los scripts solo con la simulacion corriendo";
        return Resultado::Error;
    }
    InputScripts* in = input();
    if (!in) {
        codigo = "unavailable";
        mensaje = "la escena no tiene input de scripts";
        return Resultado::Error;
    }
    const auto dx = args.find("dx");
    const auto dy = args.find("dy");
    const auto ax = args.find("x");
    const auto ay = args.find("y");
    const auto widgetIt = args.find("widget");
    if ((dx != args.end() && !dx->is_number()) || (dy != args.end() && !dy->is_number())) {
        codigo = "invalid_args";
        mensaje = "dx y dy tienen que ser numeros";
        return Resultado::Error;
    }
    if ((ax != args.end() && !ax->is_number()) || (ay != args.end() && !ay->is_number())) {
        codigo = "invalid_args";
        mensaje = "x e y tienen que ser numeros";
        return Resultado::Error;
    }
    if ((ax != args.end()) != (ay != args.end())) {
        codigo = "invalid_args";
        mensaje = "para posicion absoluta hay que pasar x e y juntos";
        return Resultado::Error;
    }
    if (widgetIt != args.end() && (!widgetIt->is_string() || widgetIt->get<std::string>().empty())) {
        codigo = "invalid_args";
        mensaje = "widget tiene que ser el nombre no vacio de un elemento del Canvas";
        return Resultado::Error;
    }

    bool moverAbsoluto = false;
    float absX = 0.0f;
    float absY = 0.0f;
    std::string widgetNombre;
    if (widgetIt != args.end()) {
        widgetNombre = widgetIt->get<std::string>();
        if (!destinos_.resolverCentroWidget ||
            !destinos_.resolverCentroWidget(widgetNombre, absX, absY)) {
            codigo = "widget_not_found";
            mensaje = "no se encontro el widget visible '" + widgetNombre + "' en los Canvas activos";
            return Resultado::Error;
        }
        moverAbsoluto = true;
    } else if (ax != args.end() && ay != args.end()) {
        absX = ax->get<float>();
        absY = ay->get<float>();
        moverAbsoluto = true;
    }

    int boton = -1;
    std::string accion;
    if (args.contains("button")) {
        boton = botonDe(args["button"]);
        accion = args.value("action", std::string("click"));
        if (boton < 0 || (accion != "press" && accion != "release" && accion != "click")) {
            codigo = "invalid_args";
            mensaje = "button es left|right|middle (o 0..7) y action press|release|click";
            return Resultado::Error;
        }
    } else if (!widgetNombre.empty()) {
        // Al pedir widget sin button explicito, se hace clic izquierdo por defecto.
        boton = 0;
        accion = args.value("action", std::string("click"));
        if (accion != "press" && accion != "release" && accion != "click" && accion != "hover") {
            codigo = "invalid_args";
            mensaje = "action tiene que ser press|release|click|hover";
            return Resultado::Error;
        }
        if (accion == "hover") boton = -1;
    }

    if (dx == args.end() && dy == args.end() && !moverAbsoluto && boton < 0) {
        codigo = "invalid_args";
        mensaje = "falta dx/dy, x/y, widget o button";
        return Resultado::Error;
    }

    if (moverAbsoluto) {
        if (destinos_.moverMouseAbsoluto) {
            destinos_.moverMouseAbsoluto(absX, absY);
        }
        in->onMouseMove(static_cast<double>(absX), static_cast<double>(absY));
    }
    const float mx = dx != args.end() ? dx->get<float>() : 0.0f;
    const float my = dy != args.end() ? dy->get<float>() : 0.0f;
    if (mx != 0.0f || my != 0.0f) in->inyectarDeltaMouse(mx, my);
    if (boton >= 0) {
        if (accion == "release") {
            in->onMouseButton(boton, kAccionSoltar);
            if (destinos_.botonMouseVentana) destinos_.botonMouseVentana(boton, false);
        } else {
            in->onMouseButton(boton, kAccionPulsar);
            if (destinos_.botonMouseVentana) destinos_.botonMouseVentana(boton, true);
            if (accion == "click") botonesPorSoltar_.push_back(boton);
        }
    }
    resultado = resumenEstado();
    if (moverAbsoluto) {
        resultado["x"] = absX;
        resultado["y"] = absY;
    }
    if (!widgetNombre.empty()) resultado["widget"] = widgetNombre;
    return Resultado::Listo;
}

AccionesControlEditor::Resultado AccionesControlEditor::consola(const nlohmann::json& args,
                                                                nlohmann::json& resultado,
                                                                std::string& codigo,
                                                                std::string& mensaje) {
    std::size_t limite = 50;
    const auto it = args.find("limit");
    if (it != args.end() && !it->is_null()) {
        if (!it->is_number_integer() || it->get<long long>() < 1) {
            codigo = "invalid_args";
            mensaje = "limit tiene que ser un entero positivo";
            return Resultado::Error;
        }
        limite = std::min<std::size_t>(static_cast<std::size_t>(it->get<long long>()),
                                       kMaximoLineasConsola);
    }
    // since: play (default) = desde que empezo la ultima simulacion, o desde
    // la apertura si todavia no hubo ninguna; session = desde la apertura del
    // editor; all = todo lo guardado (incluye sesiones anteriores).
    const std::string desdeCuando = args.value("since", std::string("play"));
    std::string desde;
    if (desdeCuando == "play") {
        desde = inicioUltimaSimulacion_.empty() ? inicioSesion_ : inicioUltimaSimulacion_;
    } else if (desdeCuando == "session") {
        desde = inicioSesion_;
    } else if (desdeCuando != "all") {
        codigo = "invalid_args";
        mensaje = "since tiene que ser play, session o all";
        return Resultado::Error;
    }
    // Por defecto, la consola de los scripts; module "" = todos los modulos.
    const std::string modulo = args.value("module", std::string("Script"));
    const std::string contiene = args.value("contains", std::string());
    std::vector<EventoDiagnostico> eventos;
    if (destinos_.diagnosticos) eventos = destinos_.diagnosticos(2000);
    nlohmann::json lineas = nlohmann::json::array();
    std::vector<const EventoDiagnostico*> elegidos;
    for (auto e = eventos.rbegin(); e != eventos.rend() && elegidos.size() < limite; ++e) {
        if (!desde.empty() && e->fechaUtc < desde) continue;
        if (!modulo.empty() && e->modulo != modulo) continue;
        if (!contiene.empty() && e->mensaje.find(contiene) == std::string::npos) continue;
        elegidos.push_back(&*e);
    }
    for (auto e = elegidos.rbegin(); e != elegidos.rend(); ++e) {
        lineas.push_back({{"time", (*e)->fechaUtc},
                          {"level", nombreNivel((*e)->nivel)},
                          {"module", (*e)->modulo},
                          {"message", (*e)->mensaje}});
    }
    resultado["lines"] = std::move(lineas);
    resultado["since"] = desdeCuando;
    if (!desde.empty()) resultado["from"] = desde;
    resultado["frame"] = cuadro_;
    return Resultado::Listo;
}

void AccionesControlEditor::alComenzarCuadro() {
    if (!cuadroAnteriorCorrio_) return;
    InputScripts* in = input();
    if (teclaTapActiva_ >= 0) {
        if (in && teclasMantenidas_.count(teclaTapActiva_) == 0) {
            in->onKey(teclaTapActiva_, kAccionSoltar);
        }
        teclaTapActiva_ = -1;
    } else if (!teclasTapCola_.empty()) {
        const int siguiente = teclasTapCola_.front();
        teclasTapCola_.pop_front();
        if (in) in->onKey(siguiente, kAccionPulsar);
        teclaTapActiva_ = siguiente;
    }
    if (teclasPorSoltar_.empty() && botonesPorSoltar_.empty()) return;
    if (in) {
        for (int c : teclasPorSoltar_) {
            if (teclasMantenidas_.count(c) == 0) in->onKey(c, kAccionSoltar);
        }
        for (int b : botonesPorSoltar_) {
            in->onMouseButton(b, kAccionSoltar);
            if (destinos_.botonMouseVentana) destinos_.botonMouseVentana(b, false);
        }
    }
    teclasPorSoltar_.clear();
    botonesPorSoltar_.clear();
}

bool AccionesControlEditor::alTerminarCuadro(bool& ok, nlohmann::json& resultado,
                                             std::string& codigo, std::string& mensaje) {
    ++cuadro_;
    const bool simulando = enSimulacion();
    cuadroAnteriorCorrio_ = simulando && !pausada();
    if (!simulando) olvidarInput();
    // La simulacion pudo empezar en cualquier momento de este cuadro (F5, el
    // boton o un pedido): sus lineas son posteriores al fin del ultimo cuadro
    // sin simulacion.
    if (simulando && !simulabaAntes_)
        inicioUltimaSimulacion_ = ultimoSinSimular_.empty() ? inicioSesion_ : ultimoSinSimular_;
    if (!simulando) ultimoSinSimular_ = ahora();
    simulabaAntes_ = simulando;
    if (!avanceEnCurso()) return false;

    if (!simulando) {
        cuadrosRestantes_ = 0;
        ok = false;
        codigo = "simulation_stopped";
        mensaje = "la simulacion se detuvo durante el avance";
        resultado = nlohmann::json::object();
        return true;
    }
    if (cuadroAnteriorCorrio_) --cuadrosRestantes_;
    if (cuadrosRestantes_ > 0) return false;
    if (repausarAlTerminar_ && !pausada())
        destinos_.orquestador->manejarTeclaSimulacion(Tecla::Pausa);
    ok = true;
    resultado = resumenEstado();
    resultado["framesRun"] = cuadrosPedidos_;
    return true;
}

}  // namespace ControlEditor
