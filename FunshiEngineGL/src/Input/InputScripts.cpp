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
#include "InputScripts.h"

#include <algorithm>
#include <cctype>

namespace {

const std::unordered_map<std::string, int>& tablaTeclas() {
    static const std::unordered_map<std::string, int> nombres = {
        {"A", 65}, {"B", 66}, {"C", 67}, {"D", 68}, {"E", 69}, {"F", 70},
        {"G", 71}, {"H", 72}, {"I", 73}, {"J", 74}, {"K", 75}, {"L", 76},
        {"M", 77}, {"N", 78}, {"O", 79}, {"P", 80}, {"Q", 81}, {"R", 82},
        {"S", 83}, {"T", 84}, {"U", 85}, {"V", 86}, {"W", 87}, {"X", 88},
        {"Y", 89}, {"Z", 90},
        {"SPACE", 32},
        {"APOSTROPHE", 39}, {"COMMA", 44}, {"MINUS", 45}, {"PERIOD", 46},
        {"SLASH", 47}, {"SEMICOLON", 59}, {"EQUAL", 61},
        {"LEFT_BRACKET", 91}, {"BACKSLASH", 92}, {"RIGHT_BRACKET", 93},
        {"GRAVE_ACCENT", 96},
        {"WORLD_1", 161}, {"WORLD_2", 162},
        {"ESCAPE", 256}, {"ENTER", 257}, {"TAB", 258}, {"BACKSPACE", 259},
        {"INSERT", 260}, {"DELETE", 261},
        {"RIGHT", 262}, {"LEFT", 263}, {"DOWN", 264}, {"UP", 265},
        {"PAGE_UP", 266}, {"PAGE_DOWN", 267}, {"HOME", 268}, {"END", 269},
        {"CAPS_LOCK", 280},
        {"SCROLL_LOCK", 281}, {"NUM_LOCK", 282}, {"PRINT_SCREEN", 283},
        {"PAUSE", 284},
        {"F1", 290}, {"F2", 291}, {"F3", 292}, {"F4", 293}, {"F5", 294},
        {"F6", 295}, {"F7", 296}, {"F8", 297}, {"F9", 298}, {"F10", 299},
        {"F11", 300}, {"F12", 301}, {"F13", 302}, {"F14", 303}, {"F15", 304},
        {"F16", 305}, {"F17", 306}, {"F18", 307}, {"F19", 308}, {"F20", 309},
        {"F21", 310}, {"F22", 311}, {"F23", 312}, {"F24", 313}, {"F25", 314},
        {"KP_0", 320}, {"KP_1", 321}, {"KP_2", 322}, {"KP_3", 323},
        {"KP_4", 324}, {"KP_5", 325}, {"KP_6", 326}, {"KP_7", 327},
        {"KP_8", 328}, {"KP_9", 329},
        {"KP_DECIMAL", 330}, {"KP_DIVIDE", 331}, {"KP_MULTIPLY", 332},
        {"KP_SUBTRACT", 333}, {"KP_ADD", 334}, {"KP_ENTER", 335},
        {"KP_EQUAL", 336},
        {"LEFT_SHIFT", 340}, {"LEFT_CONTROL", 341}, {"LEFT_ALT", 342},
        {"LEFT_SUPER", 343},
        {"RIGHT_SHIFT", 344}, {"RIGHT_CONTROL", 345}, {"RIGHT_ALT", 346},
        {"RIGHT_SUPER", 347}, {"MENU", 348},
        {"D0", 48}, {"D1", 49}, {"D2", 50}, {"D3", 51}, {"D4", 52},
        {"D5", 53}, {"D6", 54}, {"D7", 55}, {"D8", 56}, {"D9", 57},
    };
    return nombres;
}

const std::unordered_map<int, std::string>& tablaCodigosATecla() {
    static const std::unordered_map<int, std::string> inversa = [] {
        std::unordered_map<int, std::string> mapa;
        for (const auto& par : tablaTeclas()) {
            mapa[par.second] = par.first;
        }
        return mapa;
    }();
    return inversa;
}

constexpr const char* kNombresGamepadBotones[15] = {
    "A",          "B",           "X",          "Y",          "LEFT_BUMPER",
    "RIGHT_BUMPER", "BACK",      "START",      "GUIDE",      "LEFT_THUMB",
    "RIGHT_THUMB",  "DPAD_UP",   "DPAD_RIGHT", "DPAD_DOWN",  "DPAD_LEFT",
};

constexpr const char* kNombresGamepadEjes[6] = {
    "LEFT_X", "LEFT_Y", "RIGHT_X", "RIGHT_Y", "LEFT_TRIGGER", "RIGHT_TRIGGER",
};

std::string normalizarCodigo(const std::string& codigo) {
    std::string res = codigo;
    for (char& c : res) {
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    return res;
}

std::string nombreBotonMouse(int button) {
    if (button == 0) return "MOUSE_LEFT";
    if (button == 1) return "MOUSE_RIGHT";
    if (button == 2) return "MOUSE_MIDDLE";
    return "MOUSE_" + std::to_string(button);
}

}  // namespace

void InputScripts::onKey(int key, int action) {
    if (key < 0) return;
    EstadoBoton& e = estadosTeclas_[key];
    if (action == 1) {  // GLFW_PRESS
        if (!e.down) {
            e.pressEdge = true;
            const std::string nombre = nombreDe(key);
            if (!nombre.empty()) ultimaTeclaPresionada_ = nombre;
        }
        e.down = true;
    } else if (action == 0) {  // GLFW_RELEASE
        if (e.down) e.releaseEdge = true;
        e.down = false;
    }
}

void InputScripts::onMouseMove(double x, double y) {
    if (framesIgnorarDelta_ > 0) {
        ultimaPosicionMouseX_ = x;
        ultimaPosicionMouseY_ = y;
        posicionMouseInicializada_ = true;
        return;
    }
    if (!posicionMouseInicializada_) {
        ultimaPosicionMouseX_ = x;
        ultimaPosicionMouseY_ = y;
        posicionMouseInicializada_ = true;
        return;
    }
    deltaMouseX_ += static_cast<float>(x - ultimaPosicionMouseX_);
    deltaMouseY_ += static_cast<float>(y - ultimaPosicionMouseY_);
    ultimaPosicionMouseX_ = x;
    ultimaPosicionMouseY_ = y;
}

void InputScripts::inyectarDeltaMouse(float dx, float dy) {
    deltaMouseX_ += dx;
    deltaMouseY_ += dy;
}

void InputScripts::onMouseButton(int button, int action) {
    if (button < 0 || button >= kMaxBotonesMouse) return;
    EstadoBoton& b = botonesMouse_[static_cast<std::size_t>(button)];
    if (action == 1) {  // GLFW_PRESS
        if (!b.down) {
            b.pressEdge = true;
            ultimaTeclaPresionada_ = nombreBotonMouse(button);
        }
        b.down = true;
    } else if (action == 0) {  // GLFW_RELEASE
        if (b.down) b.releaseEdge = true;
        b.down = false;
    }
}

void InputScripts::actualizarGamepad(const unsigned char* botones,
                                     int numBotones, const float* ejes,
                                     int numEjes) {
    if (botones && numBotones > 0) {
        const int n = std::min(numBotones, kMaxBotonesGamepad);
        for (int i = 0; i < n; ++i) {
            EstadoBoton& b = botonesGamepad_[static_cast<std::size_t>(i)];
            const bool activo = (botones[i] != 0);
            if (activo && !b.down) {
                b.pressEdge = true;
                ultimaTeclaPresionada_ =
                    std::string("GP_") + kNombresGamepadBotones[i];
            } else if (!activo && b.down) {
                b.releaseEdge = true;
            }
            b.down = activo;
        }
    }
    if (ejes && numEjes > 0) {
        const int n = std::min(numEjes, kMaxEjesGamepad);
        for (int i = 0; i < n; ++i) {
            ejesGamepad_[static_cast<std::size_t>(i)] = ejes[i];
        }
    }
}

void InputScripts::inyectarTactilVirtual(const std::string& id, float valor) {
    if (id.empty()) return;
    const float prev = tactilVirtual(id);
    if (valor == 0.0f) {
        tactilVirtual_.erase(id);
    } else {
        tactilVirtual_[id] = valor;
        if (prev == 0.0f) ultimaTeclaPresionada_ = id;
    }
}

void InputScripts::limpiarTactilVirtual() { tactilVirtual_.clear(); }

void InputScripts::onToque(int pointerId, int accion, float x, float y) {
    auto it = std::find_if(toquesActivos_.begin(), toquesActivos_.end(),
                           [pointerId](const ToqueUI& t) {
                               return t.id == pointerId;
                           });
    if (accion == 0) {  // Presionar
        if (it == toquesActivos_.end()) {
            ToqueUI t;
            t.id = pointerId;
            t.x = x;
            t.y = y;
            t.mantenido = true;
            t.presionadoEsteFrame = true;
            t.soltadoEsteFrame = false;
            toquesActivos_.push_back(t);
        } else {
            it->x = x;
            it->y = y;
            it->mantenido = true;
            it->presionadoEsteFrame = true;
            it->soltadoEsteFrame = false;
        }
    } else if (accion == 1) {  // Mover
        if (it != toquesActivos_.end()) {
            it->x = x;
            it->y = y;
            if (!it->soltadoEsteFrame) it->mantenido = true;
        }
    } else if (accion == 2 || accion == 3) {  // Soltar / Cancelar
        if (it != toquesActivos_.end()) {
            it->x = x;
            it->y = y;
            it->mantenido = false;
            // Si el toque se presiono y solto en el mismo frame (tap rapido),
            // se conserva hasta avanzarFrame() para que fuePulsado() dispare.
            if (accion == 2 && it->presionadoEsteFrame) {
                it->soltadoEsteFrame = true;
            } else {
                toquesActivos_.erase(it);
            }
        }
    }
}

void InputScripts::inyectarAccionSimulada(const std::string& nombre,
                                          bool activa, float valorX,
                                          float valorY) {
    if (nombre.empty()) return;
    if (!activa && valorX == 0.0f && valorY == 0.0f) {
        accionesSimuladas_.erase(nombre);
        return;
    }
    AccionSimulada s;
    s.activa = activa;
    s.x = valorX;
    s.y = valorY;
    accionesSimuladas_[nombre] = s;
}

void InputScripts::limpiarAccionesSimuladas() { accionesSimuladas_.clear(); }

void InputScripts::descartarDeltaMouse() {
    posicionMouseInicializada_ = false;
    deltaMouseX_ = 0.0f;
    deltaMouseY_ = 0.0f;
}

void InputScripts::avanzarFrame() {
    // Primero registrar estado activo actual de cada accion para calcular
    // flancos en el frame siguiente.
    for (const AccionJuego& a : mapaAcciones_.acciones()) {
        accionPrevActiva_[a.nombre] = evaluarAccionInterna(a.nombre).activa;
    }
    for (const auto& par : accionesSimuladas_) {
        accionPrevActiva_[par.first] = evaluarAccionInterna(par.first).activa;
    }
    // Si una accion simulada desaparecio en este frame, actualizar su prev.
    for (auto& par : accionPrevActiva_) {
        if (!mapaAcciones_.buscar(par.first) &&
            accionesSimuladas_.find(par.first) == accionesSimuladas_.end()) {
            par.second = false;
        }
    }

    for (auto& par : estadosTeclas_) {
        par.second.pressEdge = false;
        par.second.releaseEdge = false;
    }
    for (EstadoBoton& b : botonesMouse_) {
        b.pressEdge = false;
        b.releaseEdge = false;
    }
    for (EstadoBoton& b : botonesGamepad_) {
        b.pressEdge = false;
        b.releaseEdge = false;
    }
    toquesActivos_.erase(
        std::remove_if(toquesActivos_.begin(), toquesActivos_.end(),
                       [](const ToqueUI& t) {
                           return t.soltadoEsteFrame || !t.mantenido;
                       }),
        toquesActivos_.end());
    for (ToqueUI& t : toquesActivos_) {
        t.presionadoEsteFrame = false;
    }
    deltaMouseX_ = 0.0f;
    deltaMouseY_ = 0.0f;
    if (framesIgnorarDelta_ > 0) --framesIgnorarDelta_;
    ultimaTeclaPresionada_.clear();
}

bool InputScripts::sostiene(const std::string& tecla) const {
    const int codigo = codigoDe(tecla);
    if (codigo < 0) return false;
    const auto it = estadosTeclas_.find(codigo);
    return it != estadosTeclas_.end() && it->second.down;
}

bool InputScripts::presionada(const std::string& tecla) const {
    const int codigo = codigoDe(tecla);
    if (codigo < 0) return false;
    const auto it = estadosTeclas_.find(codigo);
    return it != estadosTeclas_.end() && it->second.pressEdge;
}

bool InputScripts::soltada(const std::string& tecla) const {
    const int codigo = codigoDe(tecla);
    if (codigo < 0) return false;
    const auto it = estadosTeclas_.find(codigo);
    return it != estadosTeclas_.end() && it->second.releaseEdge;
}

bool InputScripts::botonMouseSostiene(int boton) const {
    if (boton < 0 || boton >= kMaxBotonesMouse) return false;
    return botonesMouse_[static_cast<std::size_t>(boton)].down;
}

bool InputScripts::botonMousePresionado(int boton) const {
    if (boton < 0 || boton >= kMaxBotonesMouse) return false;
    return botonesMouse_[static_cast<std::size_t>(boton)].pressEdge;
}

bool InputScripts::botonMouseSoltado(int boton) const {
    if (boton < 0 || boton >= kMaxBotonesMouse) return false;
    return botonesMouse_[static_cast<std::size_t>(boton)].releaseEdge;
}

float InputScripts::deltaMouseX() const { return deltaMouseX_; }

float InputScripts::deltaMouseY() const { return deltaMouseY_; }

bool InputScripts::gamepadBotonSostiene(const std::string& nombre) const {
    const int idx = indiceGamepadBoton(nombre);
    if (idx < 0 || idx >= kMaxBotonesGamepad) return false;
    return botonesGamepad_[static_cast<std::size_t>(idx)].down;
}

float InputScripts::gamepadEje(const std::string& nombre) const {
    const int idx = indiceGamepadEje(nombre);
    if (idx < 0 || idx >= kMaxEjesGamepad) return 0.0f;
    return ejesGamepad_[static_cast<std::size_t>(idx)];
}

float InputScripts::tactilVirtual(const std::string& id) const {
    const auto it = tactilVirtual_.find(id);
    return it != tactilVirtual_.end() ? it->second : 0.0f;
}

const std::string& InputScripts::ultimaTeclaPresionada() const noexcept {
    return ultimaTeclaPresionada_;
}

int InputScripts::indiceMouseBoton(const std::string& codigo) {
    const std::string u = normalizarCodigo(codigo);
    if (u == "MOUSE_LEFT" || u == "LEFT" || u == "0") return 0;
    if (u == "MOUSE_RIGHT" || u == "RIGHT" || u == "1") return 1;
    if (u == "MOUSE_MIDDLE" || u == "MIDDLE" || u == "2") return 2;
    if (u.rfind("MOUSE_", 0) == 0) {
        try {
            const int v = std::stoi(u.substr(6));
            return (v >= 0 && v < kMaxBotonesMouse) ? v : -1;
        } catch (...) {
            return -1;
        }
    }
    return -1;
}

int InputScripts::indiceGamepadBoton(const std::string& codigo) {
    std::string u = normalizarCodigo(codigo);
    if (u.rfind("GP_", 0) == 0) u = u.substr(3);
    if (u == "RB") u = "RIGHT_BUMPER";
    if (u == "LB") u = "LEFT_BUMPER";
    if (u == "L3") u = "LEFT_THUMB";
    if (u == "R3") u = "RIGHT_THUMB";
    for (int i = 0; i < kMaxBotonesGamepad; ++i) {
        if (u == kNombresGamepadBotones[i]) return i;
    }
    return -1;
}

int InputScripts::indiceGamepadEje(const std::string& codigo) {
    std::string u = normalizarCodigo(codigo);
    if (u.rfind("GP_", 0) == 0) u = u.substr(3);
    if (u == "LX") u = "LEFT_X";
    if (u == "LY") u = "LEFT_Y";
    if (u == "RX") u = "RIGHT_X";
    if (u == "RY") u = "RIGHT_Y";
    if (u == "LT") u = "LEFT_TRIGGER";
    if (u == "RT") u = "RIGHT_TRIGGER";
    for (int i = 0; i < kMaxEjesGamepad; ++i) {
        if (u == kNombresGamepadEjes[i]) return i;
    }
    return -1;
}

ValorAccionEvaluada InputScripts::evaluarAccionInterna(
    const std::string& nombre) const {
    const auto itSim = accionesSimuladas_.find(nombre);
    if (itSim != accionesSimuladas_.end() && itSim->second.activa) {
        ValorAccionEvaluada v;
        v.activa = true;
        v.x = itSim->second.x;
        v.y = itSim->second.y;
        return v;
    }
    const AccionJuego* accion = mapaAcciones_.buscar(nombre);
    if (!accion) return ValorAccionEvaluada{};

    struct FuenteInput {
        const InputScripts* self;
        bool teclaActiva(const std::string& codigo) const {
            return self->sostiene(codigo);
        }
        bool mouseBotonActivo(const std::string& codigo) const {
            return self->botonMouseSostiene(indiceMouseBoton(codigo));
        }
        float mouseEjeValor(const std::string& codigo) const {
            const std::string u = normalizarCodigo(codigo);
            if (u == "MOUSE_X" || u == "DELTA_X" || u == "X")
                return self->deltaMouseX();
            if (u == "MOUSE_Y" || u == "DELTA_Y" || u == "Y")
                return self->deltaMouseY();
            return 0.0f;
        }
        bool gamepadBotonActivo(const std::string& codigo) const {
            return self->gamepadBotonSostiene(codigo);
        }
        float gamepadEjeValor(const std::string& codigo) const {
            return self->gamepadEje(codigo);
        }
        float tactilVirtualValor(const std::string& codigo) const {
            return self->tactilVirtual(codigo);
        }
    };

    const FuenteInput fuente{this};
    return mapaAcciones_.evaluar(*accion, fuente);
}

bool InputScripts::accionActiva(const std::string& nombre) const {
    return evaluarAccionInterna(nombre).activa;
}

bool InputScripts::accionPresionada(const std::string& nombre) const {
    const bool ahora = evaluarAccionInterna(nombre).activa;
    const auto it = accionPrevActiva_.find(nombre);
    const bool antes = (it != accionPrevActiva_.end()) && it->second;
    return ahora && !antes;
}

bool InputScripts::accionSoltada(const std::string& nombre) const {
    const bool ahora = evaluarAccionInterna(nombre).activa;
    const auto it = accionPrevActiva_.find(nombre);
    const bool antes = (it != accionPrevActiva_.end()) && it->second;
    return !ahora && antes;
}

float InputScripts::accionValor(const std::string& nombre) const {
    return evaluarAccionInterna(nombre).x;
}

void InputScripts::accionEje2D(const std::string& nombre, float& outX,
                               float& outY) const {
    const ValorAccionEvaluada v = evaluarAccionInterna(nombre);
    outX = v.x;
    outY = v.y;
}

void InputScripts::fijarCursorBloqueado(bool bloqueado) noexcept {
    if (bloqueado && !cursorBloqueado_) {
        // Descarta los primeros frames tras capturar el cursor (en X11/GLFW
        // el cambio a GLFW_CURSOR_DISABLED puede disparar warps sinteticos).
        framesIgnorarDelta_ = 3;
        posicionMouseInicializada_ = false;
        deltaMouseX_ = 0.0f;
        deltaMouseY_ = 0.0f;
    }
    cursorBloqueado_ = bloqueado;
}

bool InputScripts::cursorBloqueado() const noexcept {
    return cursorBloqueado_;
}

int InputScripts::codigoDe(const std::string& tecla) {
    if (tecla.size() == 1 && tecla[0] >= '0' && tecla[0] <= '9') {
        return 48 + (tecla[0] - '0');
    }
    const auto& nombres = tablaTeclas();
    const auto it = nombres.find(tecla);
    return it != nombres.end() ? it->second : -1;
}

std::string InputScripts::nombreDe(int codigo) {
    const auto& inversa = tablaCodigosATecla();
    const auto it = inversa.find(codigo);
    return it != inversa.end() ? it->second : std::string();
}

void InputScripts::reset() {
    estadosTeclas_.clear();
    for (EstadoBoton& b : botonesMouse_) b = EstadoBoton{};
    for (EstadoBoton& b : botonesGamepad_) b = EstadoBoton{};
    ejesGamepad_.fill(0.0f);
    tactilVirtual_.clear();
    toquesActivos_.clear();
    accionesSimuladas_.clear();
    accionPrevActiva_.clear();
    ultimaTeclaPresionada_.clear();
    cursorBloqueado_ = false;
    framesIgnorarDelta_ = 0;
    ultimaPosicionMouseX_ = 0.0;
    ultimaPosicionMouseY_ = 0.0;
    posicionMouseInicializada_ = false;
    deltaMouseX_ = 0.0f;
    deltaMouseY_ = 0.0f;
}
