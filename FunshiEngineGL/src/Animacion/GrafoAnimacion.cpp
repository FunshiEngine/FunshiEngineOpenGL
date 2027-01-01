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
#include <limits>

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
    indiceValores_.clear();
    valores_.clear();
    indicesValidos_ = false;
    estadoActualId_ = 0;
    if (!grafo_) return;
    for (const auto& p : grafo_->parametros) {
        ValoresParametro& v = valores_[static_cast<std::size_t>(indiceValores(p.nombre))];
        switch (p.tipo) {
            case TipoParametroAnimacion::Bool:
                v.tieneBool = true;
                v.valorBool = p.valorBool;
                break;
            case TipoParametroAnimacion::Int:
                v.tieneInt = true;
                v.valorInt = p.valorInt;
                break;
            case TipoParametroAnimacion::Float:
                v.tieneFloat = true;
                v.valorFloat = p.valorFloat;
                break;
            case TipoParametroAnimacion::Trigger:
                v.tieneTrigger = true;
                v.valorTrigger = false;
                break;
        }
    }
    if (const EstadoAnimacion* ini = grafo_->estadoInicial()) {
        estadoActualId_ = ini->id;
    }
}

void MaquinaEstadosAnimacion::actualizarReferenciaGrafo(const GrafoAnimacion* grafo) {
    grafo_ = grafo;
    indicesValidos_ = false;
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

// Indice en valores_ de los valores del nombre, creandolos (todos ausentes)
// si todavia no existen.
int MaquinaEstadosAnimacion::indiceValores(const std::string& nombre) {
    const auto it = indiceValores_.find(nombre);
    if (it != indiceValores_.end()) return it->second;
    const int indice = static_cast<int>(valores_.size());
    valores_.emplace_back();
    indiceValores_.emplace(nombre, indice);
    return indice;
}

const MaquinaEstadosAnimacion::ValoresParametro* MaquinaEstadosAnimacion::buscarValores(
    const std::string& nombre) const {
    const auto it = indiceValores_.find(nombre);
    return it != indiceValores_.end() ? &valores_[static_cast<std::size_t>(it->second)]
                                      : nullptr;
}

// Indice del primer parametro declarado con ese nombre, o -1.
int MaquinaEstadosAnimacion::indiceParametro(const std::string& nombre) const {
    const ParametroAnimacion* p = grafo_ ? grafo_->buscarParametro(nombre) : nullptr;
    return p ? static_cast<int>(p - grafo_->parametros.data()) : -1;
}

// Resuelve una condicion por nombre sin crear valores.
MaquinaEstadosAnimacion::CondicionResuelta MaquinaEstadosAnimacion::resolverCondicion(
    const CondicionTransicionAnim& cond) const {
    CondicionResuelta r;
    const auto it = indiceValores_.find(cond.parametro);
    if (it != indiceValores_.end()) r.valores = it->second;
    r.parametro = indiceParametro(cond.parametro);
    return r;
}

// Resuelve parametros y transiciones del grafo si los indices no son validos
// o si cambio la cantidad de parametros o transiciones.
void MaquinaEstadosAnimacion::asegurarIndices() {
    if (indicesValidos_ && parametrosResueltos_ == grafo_->parametros.size() &&
        transicionesResueltas_ == grafo_->transiciones.size())
        return;
    condiciones_.clear();
    primeraCondicion_.clear();
    transicionesPorOrigen_.clear();
    const auto& transiciones = grafo_->transiciones;
    for (std::size_t t = 0; t < transiciones.size(); ++t) {
        primeraCondicion_.push_back(condiciones_.size());
        for (const auto& c : transiciones[t].condiciones) {
            CondicionResuelta r;
            r.valores = indiceValores(c.parametro);
            r.parametro = indiceParametro(c.parametro);
            condiciones_.push_back(r);
        }
        transicionesPorOrigen_.emplace_back(transiciones[t].desdeId, static_cast<int>(t));
    }
    primeraCondicion_.push_back(condiciones_.size());
    std::sort(transicionesPorOrigen_.begin(), transicionesPorOrigen_.end());
    parametrosResueltos_ = grafo_->parametros.size();
    transicionesResueltas_ = transiciones.size();
    indicesValidos_ = true;
}

// Las condiciones resueltas de la transicion siguen correspondiendo a la
// cantidad de condiciones que tiene ahora.
bool MaquinaEstadosAnimacion::condicionesResueltas(std::size_t transicion) const {
    return primeraCondicion_[transicion + 1] - primeraCondicion_[transicion] ==
           grafo_->transiciones[transicion].condiciones.size();
}

void MaquinaEstadosAnimacion::setBool(const std::string& nombre, bool valor) {
    ValoresParametro& v = valores_[static_cast<std::size_t>(indiceValores(nombre))];
    v.tieneBool = true;
    v.valorBool = valor;
}

void MaquinaEstadosAnimacion::setInt(const std::string& nombre, int valor) {
    ValoresParametro& v = valores_[static_cast<std::size_t>(indiceValores(nombre))];
    v.tieneInt = true;
    v.valorInt = valor;
}

void MaquinaEstadosAnimacion::setFloat(const std::string& nombre, float valor) {
    if (!std::isfinite(valor)) return;
    ValoresParametro& v = valores_[static_cast<std::size_t>(indiceValores(nombre))];
    v.tieneFloat = true;
    v.valorFloat = valor;
}

void MaquinaEstadosAnimacion::dispararTrigger(const std::string& nombre) {
    ValoresParametro& v = valores_[static_cast<std::size_t>(indiceValores(nombre))];
    v.tieneTrigger = true;
    v.valorTrigger = true;
}

void MaquinaEstadosAnimacion::limpiarTriggers() {
    for (ValoresParametro& v : valores_) {
        if (v.tieneTrigger) v.valorTrigger = false;
    }
}

bool MaquinaEstadosAnimacion::getBool(const std::string& nombre, bool defecto) const {
    const ValoresParametro* v = buscarValores(nombre);
    return v && v->tieneBool ? v->valorBool : defecto;
}

int MaquinaEstadosAnimacion::getInt(const std::string& nombre, int defecto) const {
    const ValoresParametro* v = buscarValores(nombre);
    return v && v->tieneInt ? v->valorInt : defecto;
}

float MaquinaEstadosAnimacion::getFloat(const std::string& nombre, float defecto) const {
    const ValoresParametro* v = buscarValores(nombre);
    return v && v->tieneFloat ? v->valorFloat : defecto;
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

bool MaquinaEstadosAnimacion::cumpleCondicion(const CondicionTransicionAnim& cond,
                                              const CondicionResuelta& resuelta) const {
    if (!grafo_) return false;
    const ParametroAnimacion* param =
        resuelta.parametro >= 0
            ? &grafo_->parametros[static_cast<std::size_t>(resuelta.parametro)]
            : nullptr;
    const ValoresParametro* v =
        resuelta.valores >= 0 ? &valores_[static_cast<std::size_t>(resuelta.valores)]
                              : nullptr;
    const TipoParametroAnimacion tipo =
        param ? param->tipo : TipoParametroAnimacion::Bool;
    // Valor vivo de cada tipo o, si no hay, el inicial del parametro declarado.
    const bool valorBool =
        v && v->tieneBool ? v->valorBool : (param ? param->valorBool : false);
    const int valorInt = v && v->tieneInt ? v->valorInt : (param ? param->valorInt : 0);
    const float valorFloat =
        v && v->tieneFloat ? v->valorFloat : (param ? param->valorFloat : 0.0f);

    switch (cond.operador) {
        case OperadorCondicionAnim::EsTrue:
            return valorBool;
        case OperadorCondicionAnim::EsFalse:
            return !valorBool;
        case OperadorCondicionAnim::Disparado:
            return v && v->tieneTrigger && v->valorTrigger;
        case OperadorCondicionAnim::Igual:
            if (tipo == TipoParametroAnimacion::Int) return valorInt == cond.umbralInt;
            if (tipo == TipoParametroAnimacion::Bool) return valorBool == (cond.umbralInt != 0);
            return std::fabs(valorFloat - cond.umbralFloat) <= 1e-4f;
        case OperadorCondicionAnim::Distinto:
            if (tipo == TipoParametroAnimacion::Int) return valorInt != cond.umbralInt;
            if (tipo == TipoParametroAnimacion::Bool) return valorBool != (cond.umbralInt != 0);
            return std::fabs(valorFloat - cond.umbralFloat) > 1e-4f;
        case OperadorCondicionAnim::Mayor:
            if (tipo == TipoParametroAnimacion::Int) return valorInt > cond.umbralInt;
            return valorFloat > cond.umbralFloat;
        case OperadorCondicionAnim::MayorIgual:
            if (tipo == TipoParametroAnimacion::Int) return valorInt >= cond.umbralInt;
            return valorFloat >= cond.umbralFloat;
        case OperadorCondicionAnim::Menor:
            if (tipo == TipoParametroAnimacion::Int) return valorInt < cond.umbralInt;
            return valorFloat < cond.umbralFloat;
        case OperadorCondicionAnim::MenorIgual:
            if (tipo == TipoParametroAnimacion::Int) return valorInt <= cond.umbralInt;
            return valorFloat <= cond.umbralFloat;
    }
    return false;
}

void MaquinaEstadosAnimacion::consumirTriggersDe(std::size_t transicion) {
    const auto& condiciones = grafo_->transiciones[transicion].condiciones;
    const bool resueltas = condicionesResueltas(transicion);
    for (std::size_t i = 0; i < condiciones.size(); ++i) {
        if (condiciones[i].operador != OperadorCondicionAnim::Disparado) continue;
        const int indice = resueltas ? condiciones_[primeraCondicion_[transicion] + i].valores
                                     : indiceValores(condiciones[i].parametro);
        ValoresParametro& v = valores_[static_cast<std::size_t>(indice)];
        v.tieneTrigger = true;
        v.valorTrigger = false;
    }
}

bool MaquinaEstadosAnimacion::evaluarTransiciones(bool clipFinalizado, float* blendOut) {
    if (!grafo_ || estadoActualId_ <= 0) return false;
    asegurarIndices();

    auto probar = [&](std::size_t t) -> bool {
        const TransicionAnimacion& tr = grafo_->transiciones[t];
        if (tr.haciaId <= 0 || !grafo_->buscarEstado(tr.haciaId)) return false;
        if (tr.desdeId == kIdCualquierEstado && tr.haciaId == estadoActualId_) return false;
        if (tr.esperarFinClip && !clipFinalizado) return false;
        // Una transicion sin condiciones solo dispara si esperarFinClip=true y el clip termino.
        if (tr.condiciones.empty() && !tr.esperarFinClip) return false;
        const bool resueltas = condicionesResueltas(t);
        for (std::size_t i = 0; i < tr.condiciones.size(); ++i) {
            const CondicionResuelta r = resueltas ? condiciones_[primeraCondicion_[t] + i]
                                                  : resolverCondicion(tr.condiciones[i]);
            if (!cumpleCondicion(tr.condiciones[i], r)) return false;
        }
        consumirTriggersDe(t);
        estadoActualId_ = tr.haciaId;
        if (blendOut) *blendOut = tr.duracionBlend;
        return true;
    };
    // Transiciones de un origen en orden del grafo. Se vuelve a comprobar el
    // origen por si el grafo cambio sin invalidar los indices.
    auto probarDesde = [&](int origen) -> bool {
        const auto desde = std::lower_bound(
            transicionesPorOrigen_.begin(), transicionesPorOrigen_.end(),
            std::make_pair(origen, std::numeric_limits<int>::min()));
        for (auto it = desde; it != transicionesPorOrigen_.end() && it->first == origen; ++it) {
            const std::size_t t = static_cast<std::size_t>(it->second);
            if (grafo_->transiciones[t].desdeId == origen && probar(t)) return true;
        }
        return false;
    };

    // Prioridad 1: transiciones especificas desde el estado actual.
    if (probarDesde(estadoActualId_)) return true;
    // Prioridad 2: transiciones desde "Cualquier Estado" (Any State).
    return probarDesde(kIdCualquierEstado);
}
