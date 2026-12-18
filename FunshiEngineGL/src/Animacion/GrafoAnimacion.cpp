/*
    FunshiEngineGL - Motor de juegos 3D con OpenGL e ImGui
    Copyright 2026 Gianfranco Ivan Enrique
    SPDX-License-Identifier: Apache-2.0
*/
#include "GrafoAnimacion.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>

#include <nlohmann/json.hpp>

namespace {

const char* tipoParamATexto(TipoParametroAnimacion t) {
    switch (t) {
        case TipoParametroAnimacion::Bool: return "bool";
        case TipoParametroAnimacion::Int: return "int";
        case TipoParametroAnimacion::Float: return "float";
        case TipoParametroAnimacion::Trigger: return "trigger";
    }
    return "bool";
}

TipoParametroAnimacion tipoParamDesdeTexto(const std::string& s) {
    if (s == "int") return TipoParametroAnimacion::Int;
    if (s == "float") return TipoParametroAnimacion::Float;
    if (s == "trigger") return TipoParametroAnimacion::Trigger;
    return TipoParametroAnimacion::Bool;
}

const char* tipoEstadoATexto(TipoEstadoAnimacion t) {
    switch (t) {
        case TipoEstadoAnimacion::Sprite2D: return "sprite2d";
        case TipoEstadoAnimacion::Transform: return "transform";
        case TipoEstadoAnimacion::Esqueletico: return "esqueletico";
    }
    return "sprite2d";
}

TipoEstadoAnimacion tipoEstadoDesdeTexto(const std::string& s) {
    if (s == "transform") return TipoEstadoAnimacion::Transform;
    if (s == "esqueletico") return TipoEstadoAnimacion::Esqueletico;
    return TipoEstadoAnimacion::Sprite2D;
}

const char* operadorATexto(OperadorCondicionAnim op) {
    switch (op) {
        case OperadorCondicionAnim::EsTrue: return "es_true";
        case OperadorCondicionAnim::EsFalse: return "es_false";
        case OperadorCondicionAnim::Igual: return "==";
        case OperadorCondicionAnim::Distinto: return "!=";
        case OperadorCondicionAnim::Mayor: return ">";
        case OperadorCondicionAnim::MayorIgual: return ">=";
        case OperadorCondicionAnim::Menor: return "<";
        case OperadorCondicionAnim::MenorIgual: return "<=";
        case OperadorCondicionAnim::Disparado: return "disparado";
    }
    return "es_true";
}

OperadorCondicionAnim operadorDesdeTexto(const std::string& s) {
    if (s == "es_false") return OperadorCondicionAnim::EsFalse;
    if (s == "==") return OperadorCondicionAnim::Igual;
    if (s == "!=") return OperadorCondicionAnim::Distinto;
    if (s == ">") return OperadorCondicionAnim::Mayor;
    if (s == ">=") return OperadorCondicionAnim::MayorIgual;
    if (s == "<") return OperadorCondicionAnim::Menor;
    if (s == "<=") return OperadorCondicionAnim::MenorIgual;
    if (s == "disparado") return OperadorCondicionAnim::Disparado;
    return OperadorCondicionAnim::EsTrue;
}

}  // namespace

int GrafoAnimacion::siguienteIdEstado() const noexcept {
    int maxId = 0;
    for (const auto& e : estados) {
        if (e.id > maxId) maxId = e.id;
    }
    return maxId + 1;
}

int GrafoAnimacion::siguienteIdTransicion() const noexcept {
    int maxId = 0;
    for (const auto& t : transiciones) {
        if (t.id > maxId) maxId = t.id;
    }
    return maxId + 1;
}

const EstadoAnimacion* GrafoAnimacion::buscarEstado(int id) const noexcept {
    for (const auto& e : estados) {
        if (e.id == id) return &e;
    }
    return nullptr;
}

EstadoAnimacion* GrafoAnimacion::buscarEstado(int id) noexcept {
    for (auto& e : estados) {
        if (e.id == id) return &e;
    }
    return nullptr;
}

const EstadoAnimacion* GrafoAnimacion::buscarEstadoPorNombre(
    const std::string& nombre) const noexcept {
    for (const auto& e : estados) {
        if (e.nombre == nombre) return &e;
    }
    return nullptr;
}

const EstadoAnimacion* GrafoAnimacion::estadoInicial() const noexcept {
    for (const auto& e : estados) {
        if (e.esInicial) return &e;
    }
    return estados.empty() ? nullptr : &estados.front();
}

const ParametroAnimacion* GrafoAnimacion::buscarParametro(
    const std::string& nombre) const noexcept {
    for (const auto& p : parametros) {
        if (p.nombre == nombre) return &p;
    }
    return nullptr;
}

ParametroAnimacion* GrafoAnimacion::buscarParametro(const std::string& nombre) noexcept {
    for (auto& p : parametros) {
        if (p.nombre == nombre) return &p;
    }
    return nullptr;
}

GrafoAnimacion GrafoAnimacion::crearPorDefecto(const std::string& nombre) {
    GrafoAnimacion g;
    g.nombre = nombre.empty() ? "Controlador" : nombre;
    EstadoAnimacion idle;
    idle.id = 1;
    idle.nombre = "Idle";
    idle.posX = 240.0f;
    idle.posY = 160.0f;
    idle.esInicial = true;
    idle.tipo = TipoEstadoAnimacion::Sprite2D;
    idle.columnas = 1;
    idle.filas = 1;
    idle.primerFrame = 0;
    idle.ultimoFrame = -1;
    idle.fps = 8.0f;
    idle.bucle = true;
    g.estados.push_back(std::move(idle));
    return g;
}

bool cargarGrafoAnimacionDesdeJson(const std::string& rutaAbsoluta,
                                   GrafoAnimacion& out,
                                   std::string& error) {
    error.clear();
    std::ifstream in(rutaAbsoluta);
    if (!in.is_open()) {
        error = "No se pudo abrir el grafo de animacion '" + rutaAbsoluta + "'";
        return false;
    }
    nlohmann::json j = nlohmann::json::parse(in, nullptr, false);
    if (j.is_discarded() || !j.is_object()) {
        error = "El archivo '" + rutaAbsoluta + "' no es un JSON valido";
        return false;
    }

    GrafoAnimacion g;
    g.nombre = j.value("nombre", std::string("Controlador"));
    g.posCualquierEstadoX = j.value("posCualquierEstadoX", 40.0f);
    g.posCualquierEstadoY = j.value("posCualquierEstadoY", 40.0f);

    if (j.contains("parametros") && j["parametros"].is_array()) {
        for (const auto& pj : j["parametros"]) {
            if (!pj.is_object()) continue;
            ParametroAnimacion p;
            p.nombre = pj.value("nombre", std::string());
            if (p.nombre.empty()) continue;
            p.tipo = tipoParamDesdeTexto(pj.value("tipo", std::string("bool")));
            p.valorBool = pj.value("valorBool", false);
            p.valorInt = pj.value("valorInt", 0);
            p.valorFloat = pj.value("valorFloat", 0.0f);
            g.parametros.push_back(std::move(p));
        }
    }

    if (j.contains("estados") && j["estados"].is_array()) {
        for (const auto& ej : j["estados"]) {
            if (!ej.is_object()) continue;
            EstadoAnimacion e;
            e.id = ej.value("id", g.siguienteIdEstado());
            e.nombre = ej.value("nombre", std::string("Estado"));
            e.posX = ej.value("posX", 120.0f);
            e.posY = ej.value("posY", 120.0f);
            e.esInicial = ej.value("esInicial", false);
            e.tipo = tipoEstadoDesdeTexto(ej.value("tipo", std::string("sprite2d")));
            e.rutaTextura = ej.value("rutaTextura", std::string());
            e.columnas = std::max(1, ej.value("columnas", 1));
            e.filas = std::max(1, ej.value("filas", 1));
            e.primerFrame = std::max(0, ej.value("primerFrame", 0));
            e.ultimoFrame = ej.value("ultimoFrame", -1);
            e.fps = std::max(0.1f, ej.value("fps", 8.0f));
            e.rutaClip = ej.value("rutaClip", std::string());
            e.velocidad = std::max(0.0f, ej.value("velocidad", 1.0f));
            e.duracionBlend = std::max(0.0f, ej.value("duracionBlend", 0.2f));
            e.bucle = ej.value("bucle", true);
            g.estados.push_back(std::move(e));
        }
    }

    if (j.contains("transiciones") && j["transiciones"].is_array()) {
        for (const auto& tj : j["transiciones"]) {
            if (!tj.is_object()) continue;
            TransicionAnimacion t;
            t.id = tj.value("id", g.siguienteIdTransicion());
            t.desdeId = tj.value("desdeId", 0);
            t.haciaId = tj.value("haciaId", 0);
            t.esperarFinClip = tj.value("esperarFinClip", false);
            t.duracionBlend = std::max(0.0f, tj.value("duracionBlend", 0.15f));
            const bool manual = tj.value("controlManual", false);
            const float ox = tj.value("controlOffsetX", 0.0f);
            const float oy = tj.value("controlOffsetY", 0.0f);
            if (manual && std::isfinite(ox) && std::isfinite(oy)) {
                t.controlManual = true;
                t.controlOffsetX = ox;
                t.controlOffsetY = oy;
            }
            if (tj.contains("condiciones") && tj["condiciones"].is_array()) {
                for (const auto& cj : tj["condiciones"]) {
                    if (!cj.is_object()) continue;
                    CondicionTransicionAnim c;
                    c.parametro = cj.value("parametro", std::string());
                    c.operador = operadorDesdeTexto(cj.value("operador", std::string("es_true")));
                    c.umbralFloat = cj.value("umbralFloat", 0.0f);
                    c.umbralInt = cj.value("umbralInt", 0);
                    if (!c.parametro.empty()) t.condiciones.push_back(std::move(c));
                }
            }
            if (t.haciaId > 0) g.transiciones.push_back(std::move(t));
        }
    }

    out = std::move(g);
    return true;
}

bool guardarGrafoAnimacionAJson(const std::string& rutaAbsoluta,
                                const GrafoAnimacion& grafo,
                                std::string& error) {
    error.clear();
    nlohmann::json raiz;
    raiz["version"] = 1;
    raiz["nombre"] = grafo.nombre;
    raiz["posCualquierEstadoX"] = grafo.posCualquierEstadoX;
    raiz["posCualquierEstadoY"] = grafo.posCualquierEstadoY;

    nlohmann::json params = nlohmann::json::array();
    for (const auto& p : grafo.parametros) {
        params.push_back({
            {"nombre", p.nombre},
            {"tipo", tipoParamATexto(p.tipo)},
            {"valorBool", p.valorBool},
            {"valorInt", p.valorInt},
            {"valorFloat", p.valorFloat},
        });
    }
    raiz["parametros"] = std::move(params);

    nlohmann::json estados = nlohmann::json::array();
    for (const auto& e : grafo.estados) {
        estados.push_back({
            {"id", e.id},
            {"nombre", e.nombre},
            {"posX", e.posX},
            {"posY", e.posY},
            {"esInicial", e.esInicial},
            {"tipo", tipoEstadoATexto(e.tipo)},
            {"rutaTextura", e.rutaTextura},
            {"columnas", e.columnas},
            {"filas", e.filas},
            {"primerFrame", e.primerFrame},
            {"ultimoFrame", e.ultimoFrame},
            {"fps", e.fps},
            {"rutaClip", e.rutaClip},
            {"velocidad", e.velocidad},
            {"duracionBlend", e.duracionBlend},
            {"bucle", e.bucle},
        });
    }
    raiz["estados"] = std::move(estados);

    nlohmann::json trans = nlohmann::json::array();
    for (const auto& t : grafo.transiciones) {
        nlohmann::json conds = nlohmann::json::array();
        for (const auto& c : t.condiciones) {
            conds.push_back({
                {"parametro", c.parametro},
                {"operador", operadorATexto(c.operador)},
                {"umbralFloat", c.umbralFloat},
                {"umbralInt", c.umbralInt},
            });
        }
        nlohmann::json tj = {
            {"id", t.id},
            {"desdeId", t.desdeId},
            {"haciaId", t.haciaId},
            {"esperarFinClip", t.esperarFinClip},
            {"duracionBlend", t.duracionBlend},
            {"condiciones", std::move(conds)},
        };
        if (t.controlManual && std::isfinite(t.controlOffsetX) &&
            std::isfinite(t.controlOffsetY)) {
            tj["controlManual"] = true;
            tj["controlOffsetX"] = t.controlOffsetX;
            tj["controlOffsetY"] = t.controlOffsetY;
        }
        trans.push_back(std::move(tj));
    }
    raiz["transiciones"] = std::move(trans);

    std::error_code ec;
    const std::filesystem::path p(rutaAbsoluta);
    if (p.has_parent_path()) std::filesystem::create_directories(p.parent_path(), ec);
    if (ec) {
        error = "No se pudo preparar la carpeta para '" + rutaAbsoluta + "'";
        return false;
    }
    std::ofstream out(rutaAbsoluta, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) {
        error = "No se pudo escribir el grafo '" + rutaAbsoluta + "'";
        return false;
    }
    out << raiz.dump(2) << '\n';
    out.close();
    if (out.fail()) {
        error = "Fallo al guardar el grafo '" + rutaAbsoluta + "'";
        return false;
    }
    return true;
}

void MaquinaEstadosAnimacion::reiniciarConGrafo(const GrafoAnimacion* grafo) {
    grafo_ = grafo;
    bools_.clear();
    ints_.clear();
    floats_.clear();
    triggers_.clear();
    estadoActualId_ = 0;
    if (!grafo_) return;
    for (const auto& p : grafo_->parametros) {
        switch (p.tipo) {
            case TipoParametroAnimacion::Bool: bools_[p.nombre] = p.valorBool; break;
            case TipoParametroAnimacion::Int: ints_[p.nombre] = p.valorInt; break;
            case TipoParametroAnimacion::Float: floats_[p.nombre] = p.valorFloat; break;
            case TipoParametroAnimacion::Trigger: triggers_[p.nombre] = false; break;
        }
    }
    if (const EstadoAnimacion* ini = grafo_->estadoInicial()) {
        estadoActualId_ = ini->id;
    }
}

void MaquinaEstadosAnimacion::actualizarReferenciaGrafo(const GrafoAnimacion* grafo) {
    grafo_ = grafo;
    if (!grafo_) {
        estadoActualId_ = 0;
        return;
    }
    if (!grafo_->buscarEstado(estadoActualId_)) {
        if (const EstadoAnimacion* ini = grafo_->estadoInicial()) {
            estadoActualId_ = ini->id;
        } else {
            estadoActualId_ = 0;
        }
    }
}

void MaquinaEstadosAnimacion::setBool(const std::string& nombre, bool valor) {
    bools_[nombre] = valor;
}

void MaquinaEstadosAnimacion::setInt(const std::string& nombre, int valor) {
    ints_[nombre] = valor;
}

void MaquinaEstadosAnimacion::setFloat(const std::string& nombre, float valor) {
    if (std::isfinite(valor)) floats_[nombre] = valor;
}

void MaquinaEstadosAnimacion::dispararTrigger(const std::string& nombre) {
    triggers_[nombre] = true;
}

void MaquinaEstadosAnimacion::limpiarTriggers() {
    for (auto& kv : triggers_) kv.second = false;
}

bool MaquinaEstadosAnimacion::getBool(const std::string& nombre, bool defecto) const {
    auto it = bools_.find(nombre);
    return it != bools_.end() ? it->second : defecto;
}

int MaquinaEstadosAnimacion::getInt(const std::string& nombre, int defecto) const {
    auto it = ints_.find(nombre);
    return it != ints_.end() ? it->second : defecto;
}

float MaquinaEstadosAnimacion::getFloat(const std::string& nombre, float defecto) const {
    auto it = floats_.find(nombre);
    return it != floats_.end() ? it->second : defecto;
}

const EstadoAnimacion* MaquinaEstadosAnimacion::estadoActual() const noexcept {
    if (!grafo_ || estadoActualId_ <= 0) return nullptr;
    return grafo_->buscarEstado(estadoActualId_);
}

std::string MaquinaEstadosAnimacion::nombreEstadoActual() const {
    const EstadoAnimacion* e = estadoActual();
    return e ? e->nombre : std::string();
}

bool MaquinaEstadosAnimacion::forzarEstadoPorId(int id) {
    if (!grafo_ || !grafo_->buscarEstado(id)) return false;
    estadoActualId_ = id;
    return true;
}

bool MaquinaEstadosAnimacion::forzarEstadoPorNombre(const std::string& nombre) {
    if (!grafo_) return false;
    const EstadoAnimacion* e = grafo_->buscarEstadoPorNombre(nombre);
    if (!e) return false;
    estadoActualId_ = e->id;
    return true;
}

bool MaquinaEstadosAnimacion::cumpleCondicion(const CondicionTransicionAnim& cond) const {
    if (!grafo_) return false;
    const ParametroAnimacion* param = grafo_->buscarParametro(cond.parametro);
    const TipoParametroAnimacion tipo =
        param ? param->tipo : TipoParametroAnimacion::Bool;

    switch (cond.operador) {
        case OperadorCondicionAnim::EsTrue:
            return getBool(cond.parametro, param ? param->valorBool : false);
        case OperadorCondicionAnim::EsFalse:
            return !getBool(cond.parametro, param ? param->valorBool : false);
        case OperadorCondicionAnim::Disparado: {
            auto it = triggers_.find(cond.parametro);
            return it != triggers_.end() && it->second;
        }
        case OperadorCondicionAnim::Igual:
            if (tipo == TipoParametroAnimacion::Int)
                return getInt(cond.parametro, param ? param->valorInt : 0) == cond.umbralInt;
            if (tipo == TipoParametroAnimacion::Bool)
                return getBool(cond.parametro, param ? param->valorBool : false) == (cond.umbralInt != 0);
            return std::fabs(getFloat(cond.parametro, param ? param->valorFloat : 0.0f) - cond.umbralFloat) <= 1e-4f;
        case OperadorCondicionAnim::Distinto:
            if (tipo == TipoParametroAnimacion::Int)
                return getInt(cond.parametro, param ? param->valorInt : 0) != cond.umbralInt;
            if (tipo == TipoParametroAnimacion::Bool)
                return getBool(cond.parametro, param ? param->valorBool : false) != (cond.umbralInt != 0);
            return std::fabs(getFloat(cond.parametro, param ? param->valorFloat : 0.0f) - cond.umbralFloat) > 1e-4f;
        case OperadorCondicionAnim::Mayor:
            if (tipo == TipoParametroAnimacion::Int)
                return getInt(cond.parametro, param ? param->valorInt : 0) > cond.umbralInt;
            return getFloat(cond.parametro, param ? param->valorFloat : 0.0f) > cond.umbralFloat;
        case OperadorCondicionAnim::MayorIgual:
            if (tipo == TipoParametroAnimacion::Int)
                return getInt(cond.parametro, param ? param->valorInt : 0) >= cond.umbralInt;
            return getFloat(cond.parametro, param ? param->valorFloat : 0.0f) >= cond.umbralFloat;
        case OperadorCondicionAnim::Menor:
            if (tipo == TipoParametroAnimacion::Int)
                return getInt(cond.parametro, param ? param->valorInt : 0) < cond.umbralInt;
            return getFloat(cond.parametro, param ? param->valorFloat : 0.0f) < cond.umbralFloat;
        case OperadorCondicionAnim::MenorIgual:
            if (tipo == TipoParametroAnimacion::Int)
                return getInt(cond.parametro, param ? param->valorInt : 0) <= cond.umbralInt;
            return getFloat(cond.parametro, param ? param->valorFloat : 0.0f) <= cond.umbralFloat;
    }
    return false;
}

void MaquinaEstadosAnimacion::consumirTriggersDe(const TransicionAnimacion& tr) {
    for (const auto& c : tr.condiciones) {
        if (c.operador == OperadorCondicionAnim::Disparado) {
            triggers_[c.parametro] = false;
        }
    }
}

bool MaquinaEstadosAnimacion::evaluarTransiciones(bool clipFinalizado, float* blendOut) {
    if (!grafo_ || estadoActualId_ <= 0) return false;

    auto probar = [&](const TransicionAnimacion& tr) -> bool {
        if (tr.haciaId <= 0 || !grafo_->buscarEstado(tr.haciaId)) return false;
        if (tr.desdeId == kIdCualquierEstado && tr.haciaId == estadoActualId_) return false;
        if (tr.esperarFinClip && !clipFinalizado) return false;
        // Una transicion sin condiciones solo dispara si esperarFinClip=true y el clip termino.
        if (tr.condiciones.empty() && !tr.esperarFinClip) return false;
        for (const auto& c : tr.condiciones) {
            if (!cumpleCondicion(c)) return false;
        }
        consumirTriggersDe(tr);
        estadoActualId_ = tr.haciaId;
        if (blendOut) *blendOut = tr.duracionBlend;
        return true;
    };

    // Prioridad 1: transiciones especificas desde el estado actual.
    for (const auto& tr : grafo_->transiciones) {
        if (tr.desdeId == estadoActualId_ && probar(tr)) return true;
    }
    // Prioridad 2: transiciones desde "Cualquier Estado" (Any State).
    for (const auto& tr : grafo_->transiciones) {
        if (tr.desdeId == kIdCualquierEstado && probar(tr)) return true;
    }
    return false;
}
