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
#include "EfectosPantalla.h"

#include <algorithm>
#include <cctype>
#include <cmath>

namespace Rendering {

namespace {

bool terminaEn(const std::string& texto, const char* fin) {
    const std::string f(fin);
    if (texto.size() < f.size()) return false;
    std::string cola = texto.substr(texto.size() - f.size());
    std::transform(cola.begin(), cola.end(), cola.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return cola == f;
}

float acotar01(float v) {
    if (!(v == v)) return 0.0f;  // NaN
    return std::min(1.0f, std::max(0.0f, v));
}

constexpr float kApagado = 0.0005f;

}  // namespace

EfectosPantalla& EfectosPantalla::global() {
    static EfectosPantalla estado;
    return estado;
}

bool EfectosPantalla::esArchivo(const std::string& nombre) {
    return terminaEn(nombre, ".frag") || terminaEn(nombre, ".glsl");
}

EfectosPantalla::Efecto* EfectosPantalla::buscar(const std::string& nombre) {
    for (auto& e : efectos_)
        if (e.nombre == nombre) return &e;
    return nullptr;
}

const EfectosPantalla::Efecto* EfectosPantalla::buscar(
    const std::string& nombre) const {
    for (const auto& e : efectos_)
        if (e.nombre == nombre) return &e;
    return nullptr;
}

bool EfectosPantalla::fijar(const std::string& nombre, float intensidad,
                            float segundos, const std::string& archivo) {
    if (!esArchivo(nombre)) return false;
    const float objetivo = acotar01(intensidad);
    Efecto* e = buscar(nombre);
    if (!e) {
        if (objetivo <= kApagado) return true;  // apagar algo apagado
        Efecto nuevo;
        nuevo.nombre = nombre;
        nuevo.archivo = archivo.empty() ? nombre : archivo;
        for (auto it = pendientes_.begin(); it != pendientes_.end();) {
            if (it->first == nombre) {
                for (int i = 0; i < 4; ++i)
                    if (!std::isnan(it->second[i])) nuevo.parametros[i] = it->second[i];
                it = pendientes_.erase(it);
            } else {
                ++it;
            }
        }
        nuevo.orden = siguienteOrden_++;
        efectos_.push_back(nuevo);
        e = &efectos_.back();
    } else if (!archivo.empty()) {
        e->archivo = archivo;
    }
    e->objetivo = objetivo;
    if (segundos > 0.0f && std::isfinite(segundos)) {
        e->velocidad = std::fabs(objetivo - e->intensidad) / segundos;
    } else {
        e->intensidad = objetivo;
        e->velocidad = 0.0f;
    }
    if (e->intensidad <= kApagado && e->objetivo <= kApagado) {
        const std::string borrar = e->nombre;
        efectos_.erase(std::remove_if(efectos_.begin(), efectos_.end(),
                                      [&](const Efecto& x) { return x.nombre == borrar; }),
                       efectos_.end());
    }
    return true;
}

float EfectosPantalla::intensidad(const std::string& nombre) const {
    const Efecto* e = buscar(nombre);
    return e ? e->intensidad : 0.0f;
}

bool EfectosPantalla::fijarParametro(const std::string& nombre, int indice,
                                     float valor) {
    if (indice < 0 || indice > 3) return false;
    if (!esArchivo(nombre)) return false;
    if (Efecto* e = buscar(nombre)) {
        e->parametros[indice] = valor;
        return true;
    }
    for (auto& p : pendientes_) {
        if (p.first == nombre) {
            p.second[indice] = valor;
            return true;
        }
    }
    std::vector<float> valores(4, std::nanf(""));
    valores[indice] = valor;
    pendientes_.emplace_back(nombre, std::move(valores));
    return true;
}

float EfectosPantalla::parametro(const std::string& nombre, int indice) const {
    if (indice < 0 || indice > 3) return 0.0f;
    if (const Efecto* e = buscar(nombre)) return e->parametros[indice];
    for (const auto& p : pendientes_)
        if (p.first == nombre && !std::isnan(p.second[indice])) return p.second[indice];
    return 0.0f;
}

void EfectosPantalla::quitarTodos() {
    efectos_.clear();
    pendientes_.clear();
    tiempo_ = 0.0f;
    siguienteOrden_ = 0;
}

void EfectosPantalla::avanzar(float dt) {
    if (!(dt > 0.0f) || !std::isfinite(dt)) return;
    // Un frame muy largo (carga, depurador) no salta los fundidos de golpe.
    dt = std::min(dt, 0.25f);
    tiempo_ += dt;
    for (auto& e : efectos_) {
        e.tiempoEfecto += dt;
        if (e.velocidad > 0.0f && e.intensidad != e.objetivo) {
            const float paso = e.velocidad * dt;
            if (std::fabs(e.objetivo - e.intensidad) <= paso) {
                e.intensidad = e.objetivo;
                e.velocidad = 0.0f;
            } else {
                e.intensidad += (e.objetivo > e.intensidad) ? paso : -paso;
            }
        }
    }
    efectos_.erase(std::remove_if(efectos_.begin(), efectos_.end(),
                                  [](const Efecto& e) {
                                      return e.intensidad <= kApagado &&
                                             e.objetivo <= kApagado;
                                  }),
                   efectos_.end());
}

std::vector<const EfectosPantalla::Efecto*> EfectosPantalla::activos() const {
    std::vector<const Efecto*> salida;
    for (const auto& e : efectos_)
        if (e.intensidad > kApagado && !e.fallo) salida.push_back(&e);
    std::stable_sort(salida.begin(), salida.end(),
                     [](const Efecto* a, const Efecto* b) { return a->orden < b->orden; });
    return salida;
}

bool EfectosPantalla::hayActivos() const {
    for (const auto& e : efectos_)
        if (e.intensidad > kApagado && !e.fallo) return true;
    return false;
}

void EfectosPantalla::marcarFallo(const std::string& nombre) {
    if (Efecto* e = buscar(nombre)) e->fallo = true;
}

void EfectosPantalla::quitarFallo(const std::string& archivo) {
    for (auto& e : efectos_)
        if (e.archivo == archivo) e.fallo = false;
}

}  // namespace Rendering
