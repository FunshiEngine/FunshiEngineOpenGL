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
#ifndef MAPA_ACCIONES_JUEGO_H
#define MAPA_ACCIONES_JUEGO_H

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <nlohmann/json.hpp>
#include <string>
#include <unordered_map>
#include <vector>

// Motor de asignacion de entradas (Input Actions) para juegos.
// Permite desacoplar los scripts de teclas fisicas mediante acciones
// semanticas (Digital, Eje1D, Eje2D) con multiples bindings combinables
// (teclado, mouse, gamepad, tactil virtual), persistencia JSON por proyecto
// (<Proyecto>/Memory/InputActions.json) y perfiles de usuario en runtime.
//
// Modulo deliberadamente headless (sin GLFW ni OpenGL).

enum class TipoAccionJuego : std::uint8_t {
    Digital = 0,
    Eje1D = 1,
    Eje2D = 2,
};

enum class DispositivoEntrada : std::uint8_t {
    Teclado = 0,
    MouseBoton = 1,
    MouseEje = 2,
    GamepadBoton = 3,
    GamepadEje = 4,
    TactilVirtual = 5,
};

struct BindingEntrada {
    DispositivoEntrada dispositivo = DispositivoEntrada::Teclado;
    std::string codigo;     // "SPACE", "MOUSE_LEFT", "A", "LEFT_X", "TOUCH_JUMP"
    float escala = 1.0f;    // +1 / -1 para ejes compuestos (ej. A=-1, D=+1)
    int componente = 0;     // 0 = X (o digital/1D), 1 = Y (para Eje2D)
    float zonaMuerta = 0.15f;

    bool operator==(const BindingEntrada& otro) const {
        return dispositivo == otro.dispositivo && codigo == otro.codigo &&
               componente == otro.componente &&
               std::fabs(escala - otro.escala) < 1e-4f &&
               std::fabs(zonaMuerta - otro.zonaMuerta) < 1e-4f;
    }
};

struct AccionJuego {
    std::string nombre;
    TipoAccionJuego tipo = TipoAccionJuego::Digital;
    std::vector<BindingEntrada> bindings;
};

struct ValorAccionEvaluada {
    bool activa = false;
    float x = 0.0f;
    float y = 0.0f;
};

namespace AccionesJuegoDetalle {

inline std::string aMinusculas(const std::string& texto) {
    std::string res = texto;
    for (char& c : res) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return res;
}

inline std::string aMayusculas(const std::string& texto) {
    std::string res = texto;
    for (char& c : res) {
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    return res;
}

}  // namespace AccionesJuegoDetalle

inline const char* nombreTipoAccion(TipoAccionJuego tipo) {
    switch (tipo) {
        case TipoAccionJuego::Digital: return "digital";
        case TipoAccionJuego::Eje1D:   return "eje1d";
        case TipoAccionJuego::Eje2D:   return "eje2d";
    }
    return "digital";
}

inline bool tipoAccionDesdeNombre(const std::string& texto,
                                  TipoAccionJuego& out) {
    const std::string t = AccionesJuegoDetalle::aMinusculas(texto);
    if (t == "digital" || t == "button" || t == "boton") {
        out = TipoAccionJuego::Digital;
        return true;
    }
    if (t == "eje1d" || t == "axis1d" || t == "1d") {
        out = TipoAccionJuego::Eje1D;
        return true;
    }
    if (t == "eje2d" || t == "axis2d" || t == "2d") {
        out = TipoAccionJuego::Eje2D;
        return true;
    }
    return false;
}

inline const char* nombreDispositivoEntrada(DispositivoEntrada disp) {
    switch (disp) {
        case DispositivoEntrada::Teclado:       return "teclado";
        case DispositivoEntrada::MouseBoton:    return "mouse_boton";
        case DispositivoEntrada::MouseEje:      return "mouse_eje";
        case DispositivoEntrada::GamepadBoton:  return "gamepad_boton";
        case DispositivoEntrada::GamepadEje:    return "gamepad_eje";
        case DispositivoEntrada::TactilVirtual: return "tactil_virtual";
    }
    return "teclado";
}

inline bool dispositivoEntradaDesdeNombre(const std::string& texto,
                                          DispositivoEntrada& out) {
    const std::string d = AccionesJuegoDetalle::aMinusculas(texto);
    if (d == "teclado" || d == "keyboard" || d == "key") {
        out = DispositivoEntrada::Teclado;
        return true;
    }
    if (d == "mouse_boton" || d == "mouse_button" || d == "mouse") {
        out = DispositivoEntrada::MouseBoton;
        return true;
    }
    if (d == "mouse_eje" || d == "mouse_axis") {
        out = DispositivoEntrada::MouseEje;
        return true;
    }
    if (d == "gamepad_boton" || d == "gamepad_button" || d == "gamepad") {
        out = DispositivoEntrada::GamepadBoton;
        return true;
    }
    if (d == "gamepad_eje" || d == "gamepad_axis") {
        out = DispositivoEntrada::GamepadEje;
        return true;
    }
    if (d == "tactil_virtual" || d == "touch_virtual" || d == "touch" ||
        d == "tactil") {
        out = DispositivoEntrada::TactilVirtual;
        return true;
    }
    return false;
}

class MapaAccionesJuego {
public:
    static constexpr int kVersionFormato = 1;
    static constexpr const char* kNombreArchivoPorDefecto = "InputActions.json";

    const std::vector<AccionJuego>& acciones() const noexcept {
        return acciones_;
    }

    bool vacio() const noexcept { return acciones_.empty(); }

    void limpiar() {
        acciones_.clear();
        accionesBase_.clear();
    }

    AccionJuego* buscar(const std::string& nombre) {
        for (AccionJuego& a : acciones_) {
            if (a.nombre == nombre) return &a;
        }
        return nullptr;
    }

    const AccionJuego* buscar(const std::string& nombre) const {
        for (const AccionJuego& a : acciones_) {
            if (a.nombre == nombre) return &a;
        }
        return nullptr;
    }

    bool definirAccion(const std::string& nombre, TipoAccionJuego tipo) {
        if (nombre.empty()) return false;
        if (AccionJuego* existente = buscar(nombre)) {
            existente->tipo = tipo;
            return true;
        }
        AccionJuego nueva;
        nueva.nombre = nombre;
        nueva.tipo = tipo;
        acciones_.push_back(std::move(nueva));
        return true;
    }

    bool eliminarAccion(const std::string& nombre) {
        const auto it = std::remove_if(
            acciones_.begin(), acciones_.end(),
            [&nombre](const AccionJuego& a) { return a.nombre == nombre; });
        if (it == acciones_.end()) return false;
        acciones_.erase(it, acciones_.end());
        return true;
    }

    bool agregarBinding(const std::string& nombre,
                        const BindingEntrada& binding) {
        if (nombre.empty() || binding.codigo.empty()) return false;
        AccionJuego* accion = buscar(nombre);
        if (!accion) {
            definirAccion(nombre, TipoAccionJuego::Digital);
            accion = buscar(nombre);
        }
        if (!accion) return false;
        for (const BindingEntrada& b : accion->bindings) {
            if (b == binding) return true;
        }
        accion->bindings.push_back(binding);
        return true;
    }

    bool eliminarBinding(const std::string& nombre, std::size_t indice) {
        AccionJuego* accion = buscar(nombre);
        if (!accion || indice >= accion->bindings.size()) return false;
        accion->bindings.erase(accion->bindings.begin() +
                               static_cast<std::ptrdiff_t>(indice));
        return true;
    }

    bool eliminarBindingPorCodigo(const std::string& nombre,
                                  DispositivoEntrada disp,
                                  const std::string& codigo) {
        AccionJuego* accion = buscar(nombre);
        if (!accion) return false;
        const auto it = std::remove_if(
            accion->bindings.begin(), accion->bindings.end(),
            [disp, &codigo](const BindingEntrada& b) {
                return b.dispositivo == disp && b.codigo == codigo;
            });
        if (it == accion->bindings.end()) return false;
        accion->bindings.erase(it, accion->bindings.end());
        return true;
    }

    bool reemplazarBindings(const std::string& nombre,
                            const BindingEntrada& binding) {
        if (nombre.empty() || binding.codigo.empty()) return false;
        AccionJuego* accion = buscar(nombre);
        if (!accion) {
            definirAccion(nombre, TipoAccionJuego::Digital);
            accion = buscar(nombre);
        }
        if (!accion) return false;
        accion->bindings.clear();
        accion->bindings.push_back(binding);
        return true;
    }

    void fijarComoBase() { accionesBase_ = acciones_; }

    bool restablecer() {
        if (accionesBase_.empty()) return false;
        acciones_ = accionesBase_;
        return true;
    }

    void fijarRutaArchivoBase(const std::string& ruta) {
        rutaArchivoBase_ = ruta;
    }
    const std::string& rutaArchivoBase() const noexcept {
        return rutaArchivoBase_;
    }

    void fijarRutaPerfil(const std::string& ruta) { rutaPerfil_ = ruta; }
    const std::string& rutaPerfil() const noexcept { return rutaPerfil_; }

    bool aplicarPreset(const std::string& preset) {
        const std::string p = AccionesJuegoDetalle::aMinusculas(preset);
        auto b = [](DispositivoEntrada d, const char* c, float esc = 1.0f,
                    int comp = 0, float zm = 0.15f) {
            BindingEntrada res;
            res.dispositivo = d;
            res.codigo = c;
            res.escala = esc;
            res.componente = comp;
            res.zonaMuerta = zm;
            return res;
        };

        if (p == "fps") {
            acciones_.clear();
            definirAccion("Mover", TipoAccionJuego::Eje2D);
            agregarBinding("Mover", b(DispositivoEntrada::Teclado, "A", -1.0f, 0));
            agregarBinding("Mover", b(DispositivoEntrada::Teclado, "D", 1.0f, 0));
            agregarBinding("Mover", b(DispositivoEntrada::Teclado, "W", 1.0f, 1));
            agregarBinding("Mover", b(DispositivoEntrada::Teclado, "S", -1.0f, 1));
            agregarBinding("Mover", b(DispositivoEntrada::GamepadEje, "LEFT_X", 1.0f, 0, 0.18f));
            agregarBinding("Mover", b(DispositivoEntrada::GamepadEje, "LEFT_Y", -1.0f, 1, 0.18f));
            agregarBinding("Mover", b(DispositivoEntrada::TactilVirtual, "TOUCH_MOVE_X", 1.0f, 0, 0.05f));
            agregarBinding("Mover", b(DispositivoEntrada::TactilVirtual, "TOUCH_MOVE_Y", 1.0f, 1, 0.05f));

            definirAccion("Saltar", TipoAccionJuego::Digital);
            agregarBinding("Saltar", b(DispositivoEntrada::Teclado, "SPACE"));
            agregarBinding("Saltar", b(DispositivoEntrada::GamepadBoton, "A"));
            agregarBinding("Saltar", b(DispositivoEntrada::TactilVirtual, "TOUCH_JUMP"));

            definirAccion("Disparar", TipoAccionJuego::Digital);
            agregarBinding("Disparar", b(DispositivoEntrada::MouseBoton, "MOUSE_LEFT"));
            agregarBinding("Disparar", b(DispositivoEntrada::GamepadBoton, "RIGHT_BUMPER"));
            agregarBinding("Disparar", b(DispositivoEntrada::TactilVirtual, "TOUCH_FIRE"));

            definirAccion("Apuntar", TipoAccionJuego::Digital);
            agregarBinding("Apuntar", b(DispositivoEntrada::MouseBoton, "MOUSE_RIGHT"));
            agregarBinding("Apuntar", b(DispositivoEntrada::GamepadBoton, "LEFT_BUMPER"));

            definirAccion("Correr", TipoAccionJuego::Digital);
            agregarBinding("Correr", b(DispositivoEntrada::Teclado, "LEFT_SHIFT"));
            agregarBinding("Correr", b(DispositivoEntrada::GamepadBoton, "LEFT_THUMB"));

            definirAccion("Interactuar", TipoAccionJuego::Digital);
            agregarBinding("Interactuar", b(DispositivoEntrada::Teclado, "E"));
            agregarBinding("Interactuar", b(DispositivoEntrada::GamepadBoton, "X"));
            agregarBinding("Interactuar", b(DispositivoEntrada::TactilVirtual, "TOUCH_INTERACT"));

            definirAccion("Pausa", TipoAccionJuego::Digital);
            agregarBinding("Pausa", b(DispositivoEntrada::Teclado, "ESCAPE"));
            agregarBinding("Pausa", b(DispositivoEntrada::GamepadBoton, "START"));
            fijarComoBase();
            return true;
        }
        if (p == "platformer2d" || p == "plataformas2d" || p == "2d") {
            acciones_.clear();
            definirAccion("MoverX", TipoAccionJuego::Eje1D);
            agregarBinding("MoverX", b(DispositivoEntrada::Teclado, "A", -1.0f, 0));
            agregarBinding("MoverX", b(DispositivoEntrada::Teclado, "LEFT", -1.0f, 0));
            agregarBinding("MoverX", b(DispositivoEntrada::Teclado, "D", 1.0f, 0));
            agregarBinding("MoverX", b(DispositivoEntrada::Teclado, "RIGHT", 1.0f, 0));
            agregarBinding("MoverX", b(DispositivoEntrada::GamepadEje, "LEFT_X", 1.0f, 0, 0.18f));
            agregarBinding("MoverX", b(DispositivoEntrada::TactilVirtual, "TOUCH_LEFT", -1.0f, 0));
            agregarBinding("MoverX", b(DispositivoEntrada::TactilVirtual, "TOUCH_RIGHT", 1.0f, 0));

            definirAccion("Saltar", TipoAccionJuego::Digital);
            agregarBinding("Saltar", b(DispositivoEntrada::Teclado, "SPACE"));
            agregarBinding("Saltar", b(DispositivoEntrada::Teclado, "W"));
            agregarBinding("Saltar", b(DispositivoEntrada::Teclado, "UP"));
            agregarBinding("Saltar", b(DispositivoEntrada::GamepadBoton, "A"));
            agregarBinding("Saltar", b(DispositivoEntrada::TactilVirtual, "TOUCH_JUMP"));

            definirAccion("Atacar", TipoAccionJuego::Digital);
            agregarBinding("Atacar", b(DispositivoEntrada::Teclado, "J"));
            agregarBinding("Atacar", b(DispositivoEntrada::MouseBoton, "MOUSE_LEFT"));
            agregarBinding("Atacar", b(DispositivoEntrada::GamepadBoton, "X"));
            agregarBinding("Atacar", b(DispositivoEntrada::TactilVirtual, "TOUCH_ATTACK"));

            definirAccion("Pausa", TipoAccionJuego::Digital);
            agregarBinding("Pausa", b(DispositivoEntrada::Teclado, "ESCAPE"));
            agregarBinding("Pausa", b(DispositivoEntrada::GamepadBoton, "START"));
            fijarComoBase();
            return true;
        }
        if (p == "topdown" || p == "top_down") {
            acciones_.clear();
            definirAccion("Mover", TipoAccionJuego::Eje2D);
            agregarBinding("Mover", b(DispositivoEntrada::Teclado, "A", -1.0f, 0));
            agregarBinding("Mover", b(DispositivoEntrada::Teclado, "LEFT", -1.0f, 0));
            agregarBinding("Mover", b(DispositivoEntrada::Teclado, "D", 1.0f, 0));
            agregarBinding("Mover", b(DispositivoEntrada::Teclado, "RIGHT", 1.0f, 0));
            agregarBinding("Mover", b(DispositivoEntrada::Teclado, "W", 1.0f, 1));
            agregarBinding("Mover", b(DispositivoEntrada::Teclado, "UP", 1.0f, 1));
            agregarBinding("Mover", b(DispositivoEntrada::Teclado, "S", -1.0f, 1));
            agregarBinding("Mover", b(DispositivoEntrada::Teclado, "DOWN", -1.0f, 1));
            agregarBinding("Mover", b(DispositivoEntrada::GamepadEje, "LEFT_X", 1.0f, 0, 0.18f));
            agregarBinding("Mover", b(DispositivoEntrada::GamepadEje, "LEFT_Y", -1.0f, 1, 0.18f));
            agregarBinding("Mover", b(DispositivoEntrada::TactilVirtual, "TOUCH_MOVE_X", 1.0f, 0, 0.05f));
            agregarBinding("Mover", b(DispositivoEntrada::TactilVirtual, "TOUCH_MOVE_Y", 1.0f, 1, 0.05f));

            definirAccion("Accion", TipoAccionJuego::Digital);
            agregarBinding("Accion", b(DispositivoEntrada::Teclado, "SPACE"));
            agregarBinding("Accion", b(DispositivoEntrada::Teclado, "E"));
            agregarBinding("Accion", b(DispositivoEntrada::MouseBoton, "MOUSE_LEFT"));
            agregarBinding("Accion", b(DispositivoEntrada::GamepadBoton, "A"));
            agregarBinding("Accion", b(DispositivoEntrada::TactilVirtual, "TOUCH_ACTION"));

            definirAccion("Correr", TipoAccionJuego::Digital);
            agregarBinding("Correr", b(DispositivoEntrada::Teclado, "LEFT_SHIFT"));
            agregarBinding("Correr", b(DispositivoEntrada::GamepadBoton, "B"));

            definirAccion("Pausa", TipoAccionJuego::Digital);
            agregarBinding("Pausa", b(DispositivoEntrada::Teclado, "ESCAPE"));
            agregarBinding("Pausa", b(DispositivoEntrada::GamepadBoton, "START"));
            fijarComoBase();
            return true;
        }
        return false;
    }

    nlohmann::json aJson() const {
        nlohmann::json raiz;
        raiz["version"] = kVersionFormato;
        nlohmann::json arr = nlohmann::json::array();
        for (const AccionJuego& a : acciones_) {
            nlohmann::json ja;
            ja["nombre"] = a.nombre;
            ja["tipo"] = nombreTipoAccion(a.tipo);
            nlohmann::json jbs = nlohmann::json::array();
            for (const BindingEntrada& b : a.bindings) {
                nlohmann::json jb;
                jb["dispositivo"] = nombreDispositivoEntrada(b.dispositivo);
                jb["codigo"] = b.codigo;
                jb["escala"] = b.escala;
                jb["componente"] = b.componente;
                jb["zonaMuerta"] = b.zonaMuerta;
                jbs.push_back(std::move(jb));
            }
            ja["bindings"] = std::move(jbs);
            arr.push_back(std::move(ja));
        }
        raiz["acciones"] = std::move(arr);
        return raiz;
    }

    bool desdeJson(const nlohmann::json& j, bool actualizarBase = false) {
        if (!j.is_object() || !j.contains("acciones") ||
            !j["acciones"].is_array()) {
            return false;
        }
        std::vector<AccionJuego> cargadas;
        for (const auto& ja : j["acciones"]) {
            if (!ja.is_object()) continue;
            if (!ja.contains("nombre") || !ja["nombre"].is_string()) continue;
            AccionJuego accion;
            accion.nombre = ja["nombre"].get<std::string>();
            if (accion.nombre.empty()) continue;
            if (ja.contains("tipo") && ja["tipo"].is_string()) {
                TipoAccionJuego tipo = TipoAccionJuego::Digital;
                if (tipoAccionDesdeNombre(ja["tipo"].get<std::string>(), tipo)) {
                    accion.tipo = tipo;
                }
            }
            if (ja.contains("bindings") && ja["bindings"].is_array()) {
                for (const auto& jb : ja["bindings"]) {
                    if (!jb.is_object()) continue;
                    if (!jb.contains("codigo") || !jb["codigo"].is_string())
                        continue;
                    BindingEntrada binding;
                    binding.codigo = jb["codigo"].get<std::string>();
                    if (binding.codigo.empty()) continue;
                    if (jb.contains("dispositivo") &&
                        jb["dispositivo"].is_string()) {
                        DispositivoEntrada disp = DispositivoEntrada::Teclado;
                        if (dispositivoEntradaDesdeNombre(
                                jb["dispositivo"].get<std::string>(), disp)) {
                            binding.dispositivo = disp;
                        }
                    }
                    if (jb.contains("escala") && jb["escala"].is_number()) {
                        binding.escala = jb["escala"].get<float>();
                    }
                    if (jb.contains("componente") &&
                        jb["componente"].is_number_integer()) {
                        binding.componente = jb["componente"].get<int>();
                    }
                    if (jb.contains("zonaMuerta") &&
                        jb["zonaMuerta"].is_number()) {
                        binding.zonaMuerta = jb["zonaMuerta"].get<float>();
                    }
                    accion.bindings.push_back(std::move(binding));
                }
            }
            cargadas.push_back(std::move(accion));
        }
        acciones_ = std::move(cargadas);
        if (actualizarBase) accionesBase_ = acciones_;
        return true;
    }

    std::string serializarJson() const { return aJson().dump(2); }

    bool deserializarJson(const std::string& texto,
                          bool actualizarBase = false) {
        try {
            const nlohmann::json j = nlohmann::json::parse(texto);
            return desdeJson(j, actualizarBase);
        } catch (...) {
            return false;
        }
    }

    bool cargarDesdeArchivo(const std::string& ruta, bool esBase = true) {
        std::ifstream f(ruta, std::ios::in | std::ios::binary);
        if (!f.is_open()) return false;
        try {
            nlohmann::json j;
            f >> j;
            if (!desdeJson(j, esBase)) return false;
            if (esBase) rutaArchivoBase_ = ruta;
            return true;
        } catch (...) {
            return false;
        }
    }

    bool guardarEnArchivo(const std::string& ruta) const {
        if (ruta.empty()) return false;
        namespace fs = std::filesystem;
        std::error_code ec;
        const fs::path destino(ruta);
        if (destino.has_parent_path()) {
            fs::create_directories(destino.parent_path(), ec);
        }
        const fs::path temporal = ruta + ".tmp";
        {
            std::ofstream out(temporal,
                              std::ios::out | std::ios::binary | std::ios::trunc);
            if (!out.is_open()) return false;
            out << aJson().dump(2) << '\n';
            out.flush();
            if (!out.good()) return false;
        }
        ec.clear();
        fs::rename(temporal, destino, ec);
        if (ec) {
            std::error_code ec2;
            fs::copy_file(temporal, destino,
                          fs::copy_options::overwrite_existing, ec2);
            fs::remove(temporal, ec2);
            return !ec2;
        }
        return true;
    }

    bool guardarPerfil(const std::string& rutaOpcional = "") const {
        const std::string destino =
            !rutaOpcional.empty()
                ? rutaOpcional
                : (!rutaPerfil_.empty() ? rutaPerfil_ : rutaArchivoBase_);
        if (destino.empty()) return false;
        return guardarEnArchivo(destino);
    }

    template <typename Fuente>
    ValorAccionEvaluada evaluar(const AccionJuego& accion,
                                const Fuente& fuente) const {
        ValorAccionEvaluada res;
        float acumX = 0.0f;
        float acumY = 0.0f;
        bool algunDigital = false;

        for (const BindingEntrada& b : accion.bindings) {
            float v = 0.0f;
            bool digital = false;
            switch (b.dispositivo) {
                case DispositivoEntrada::Teclado:
                    digital = fuente.teclaActiva(b.codigo);
                    v = digital ? 1.0f : 0.0f;
                    break;
                case DispositivoEntrada::MouseBoton:
                    digital = fuente.mouseBotonActivo(b.codigo);
                    v = digital ? 1.0f : 0.0f;
                    break;
                case DispositivoEntrada::MouseEje: {
                    const float raw = fuente.mouseEjeValor(b.codigo);
                    if (std::fabs(raw) > b.zonaMuerta) v = raw;
                    digital = std::fabs(v) > 0.5f;
                    break;
                }
                case DispositivoEntrada::GamepadBoton:
                    digital = fuente.gamepadBotonActivo(b.codigo);
                    v = digital ? 1.0f : 0.0f;
                    break;
                case DispositivoEntrada::GamepadEje: {
                    const float raw = fuente.gamepadEjeValor(b.codigo);
                    if (std::fabs(raw) > b.zonaMuerta) {
                        const float signo = raw >= 0.0f ? 1.0f : -1.0f;
                        const float norm =
                            (std::fabs(raw) - b.zonaMuerta) /
                            std::max(1e-4f, 1.0f - b.zonaMuerta);
                        v = signo * std::clamp(norm, 0.0f, 1.0f);
                    }
                    digital = std::fabs(v) > 0.5f;
                    break;
                }
                case DispositivoEntrada::TactilVirtual: {
                    const float raw = fuente.tactilVirtualValor(b.codigo);
                    if (std::fabs(raw) > b.zonaMuerta) v = raw;
                    digital = std::fabs(v) > 0.5f;
                    break;
                }
            }

            if (digital) algunDigital = true;
            const float escalado = v * b.escala;
            if (accion.tipo == TipoAccionJuego::Eje2D && b.componente == 1) {
                acumY += escalado;
            } else {
                acumX += escalado;
            }
        }

        if (accion.tipo == TipoAccionJuego::Digital) {
            res.activa = algunDigital || std::fabs(acumX) > 0.5f;
            res.x = res.activa ? 1.0f : 0.0f;
            res.y = 0.0f;
        } else if (accion.tipo == TipoAccionJuego::Eje1D) {
            res.x = std::clamp(acumX, -1.0f, 1.0f);
            res.y = 0.0f;
            res.activa = std::fabs(res.x) > 0.01f;
        } else {
            const float magSq = acumX * acumX + acumY * acumY;
            if (magSq > 1.0f) {
                const float inv = 1.0f / std::sqrt(magSq);
                acumX *= inv;
                acumY *= inv;
            }
            res.x = acumX;
            res.y = acumY;
            res.activa = (std::fabs(res.x) > 0.01f || std::fabs(res.y) > 0.01f);
        }
        return res;
    }

private:
    std::vector<AccionJuego> acciones_;
    std::vector<AccionJuego> accionesBase_;
    std::string rutaArchivoBase_;
    std::string rutaPerfil_;
};

#endif  // MAPA_ACCIONES_JUEGO_H
