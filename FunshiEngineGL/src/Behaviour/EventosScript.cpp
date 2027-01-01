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
#include "EventosScript.h"

#include <cstdio>

#include "../Hilos/TareasScript.h"

#include <exception>
#include <initializer_list>
#include <iostream>
#include <string_view>
#include <vector>

namespace {

constexpr int kMaxProfundidadEmision = 16;

}  // namespace

bool EventosScript::esEventoDelMotor(const std::string& nombre) {
    return nombre == kColisionInicio || nombre == kColisionPersistencia ||
           nombre == kColisionFin || nombre == kEscenaCargada ||
           nombre == kEscenaDescargada || nombre == kPasoFijo;
}

const char* EventosScript::nombreColision(int tipoContacto) {
    switch (tipoContacto) {
    case 1:
        return kColisionInicio;
    case 2:
        return kColisionPersistencia;
    case 3:
        return kColisionFin;
    default:
        return "";
    }
}

bool EventosScript::coincide(const Filtro& filtro, const Datos& datos) {
    if (filtro.nombreEvento != datos.nombre) return false;

    if (filtro.objeto != nullptr) {
        const bool coincideEmisor = datos.emisor == filtro.objeto;
        const bool coincideColision =
            datos.esColision && (datos.colision.objetoA == filtro.objeto ||
                                 datos.colision.objetoB == filtro.objeto);
        if (!coincideEmisor && !coincideColision) return false;
    }

    if (!filtro.etiquetaA.empty() || !filtro.etiquetaB.empty()) {
        if (!datos.esColision) return false;
        const std::string& tagA = datos.colision.etiquetaA;
        const std::string& tagB = datos.colision.etiquetaB;
        if (!filtro.etiquetaA.empty() && !filtro.etiquetaB.empty()) {
            const bool directo =
                tagA == filtro.etiquetaA && tagB == filtro.etiquetaB;
            const bool cruzado =
                tagA == filtro.etiquetaB && tagB == filtro.etiquetaA;
            if (!directo && !cruzado) return false;
        } else {
            const std::string& buscada = !filtro.etiquetaA.empty()
                                             ? filtro.etiquetaA
                                             : filtro.etiquetaB;
            if (tagA != buscada && tagB != buscada) return false;
        }
    }

    return true;
}

std::int64_t EventosScript::suscribir(Dueno dueno, const Filtro& filtro,
                                      Oyente oyente, Funcion liberar) {
    if (!oyente || filtro.nombreEvento.empty()) {
        if (liberar) liberar();
        return 0;
    }

    // Evitar suscripciones duplicadas cuando se provee claveUnica (mismo
    // dueno + evento + clave): se retira la anterior de forma segura.
    if (!filtro.claveUnica.empty()) {
        for (auto it = suscripciones_.begin(); it != suscripciones_.end(); ++it) {
            const auto& existente = it->second;
            if (existente->activa && existente->dueno == dueno &&
                existente->filtro.nombreEvento == filtro.nombreEvento &&
                existente->filtro.claveUnica == filtro.claveUnica) {
                std::shared_ptr<Suscripcion> vieja = existente;
                suscripciones_.erase(it);
                restarDelConteo(vieja->filtro.nombreEvento);
                soltar(vieja);
                break;
            }
        }
    }

    auto s = std::make_shared<Suscripcion>();
    s->id = proximoId_++;
    s->dueno = dueno;
    s->filtro = filtro;
    s->oyente = std::move(oyente);
    s->liberar = std::move(liberar);
    suscripciones_[s->id] = s;
    sumarAlConteo(s->filtro.nombreEvento);
    return s->id;
}

void EventosScript::sumarAlConteo(const std::string& nombreEvento) {
    ++conteoPorEvento_[nombreEvento];
}

void EventosScript::restarDelConteo(const std::string& nombreEvento) {
    const auto it = conteoPorEvento_.find(nombreEvento);
    if (it == conteoPorEvento_.end()) return;
    if (--it->second == 0) conteoPorEvento_.erase(it);
}

void EventosScript::soltar(const std::shared_ptr<Suscripcion>& s) {
    if (!s || !s->activa) return;
    s->activa = false;
    if (s->enUso > 0) return;  // se libera al terminar el callback en curso
    Funcion liberar = std::move(s->liberar);
    s->liberar = nullptr;
    s->oyente = nullptr;
    if (liberar) liberar();
}

bool EventosScript::desuscribir(std::int64_t id) {
    if (id <= 0) return false;
    const auto it = suscripciones_.find(id);
    if (it == suscripciones_.end()) return false;
    std::shared_ptr<Suscripcion> s = it->second;
    suscripciones_.erase(it);
    restarDelConteo(s->filtro.nombreEvento);
    soltar(s);
    return true;
}

void EventosScript::quitarDe(Dueno dueno) {
    std::vector<std::shared_ptr<Suscripcion>> quitadas;
    for (auto it = suscripciones_.begin(); it != suscripciones_.end();) {
        if (!dueno || it->second->dueno == dueno) {
            quitadas.push_back(it->second);
            restarDelConteo(it->second->filtro.nombreEvento);
            it = suscripciones_.erase(it);
        } else {
            ++it;
        }
    }
    for (const auto& s : quitadas) soltar(s);
}

std::size_t EventosScript::oyentes(Dueno dueno) const {
    if (!dueno) return suscripciones_.size();
    std::size_t n = 0;
    for (const auto& par : suscripciones_)
        if (par.second->dueno == dueno) ++n;
    return n;
}

std::size_t EventosScript::oyentesDeEvento(const std::string& nombreEvento) const {
    if (nombreEvento.empty()) return suscripciones_.size();
    const auto it = conteoPorEvento_.find(nombreEvento);
    return it != conteoPorEvento_.end() ? it->second : 0;
}

bool EventosScript::hayOyentesDeColision() const {
    for (const char* nombre : {kColisionInicio, kColisionPersistencia, kColisionFin}) {
        if (conteoPorEvento_.find(std::string_view(nombre)) != conteoPorEvento_.end())
            return true;
    }
    return false;
}

bool EventosScript::publicarPersonalizado(const std::string& nombre,
                                          const std::string& datos,
                                          void* emisor) {
    if (nombre.empty() || esEventoDelMotor(nombre)) return false;
    Datos evento;
    evento.nombre = nombre;
    evento.origen = Origen::Personalizado;
    evento.datos = datos;
    evento.emisor = emisor;
    evento.esColision = false;
    emitirInterno(evento);
    return true;
}

void EventosScript::emitirMotor(const Datos& datos) {
    if (datos.nombre.empty()) return;
    Datos copia = datos;
    copia.origen = Origen::Motor;
    emitirInterno(copia);
}

void EventosScript::emitirColision(int tipoContacto,
                                   const DatosColision& colision) {
    const char* nombre = nombreColision(tipoContacto);
    if (!nombre || nombre[0] == '\0') return;
    Datos evento;
    evento.nombre = nombre;
    evento.origen = Origen::Motor;
    evento.esColision = true;
    evento.colision = colision;
    evento.colision.tipoContacto = tipoContacto;
    emitirInterno(evento);
}

void EventosScript::emitirInterno(const Datos& datos) {
    if (profundidadEmision_ >= kMaxProfundidadEmision) {
        std::cerr << "[eventos] se alcanzo el limite de recursion ("
                  << kMaxProfundidadEmision << ") publicando '" << datos.nombre
                  << "'; emision descartada.\n";
        return;
    }

    // Fotografia ordenada por ID ascendente (orden determinista FIFO).
    std::vector<std::shared_ptr<Suscripcion>> foto;
    for (const auto& par : suscripciones_) {
        if (par.second->activa && coincide(par.second->filtro, datos)) {
            foto.push_back(par.second);
        }
    }
    if (foto.empty()) return;

    ++profundidadEmision_;
    for (const auto& s : foto) {
        if (!s->activa) continue;
        ++s->enUso;
        try {
            TareasScript::DuenoEnCurso dueno(s->dueno);
            s->oyente(datos);
        } catch (const std::exception& e) {
            std::cerr << "[eventos] un oyente de '" << datos.nombre
                      << "' fallo: " << e.what() << '\n';
        } catch (...) {
            std::cerr << "[eventos] un oyente de '" << datos.nombre
                      << "' fallo.\n";
        }
        --s->enUso;
        if (!s->activa && s->enUso == 0) {
            Funcion liberar = std::move(s->liberar);
            s->liberar = nullptr;
            s->oyente = nullptr;
            if (liberar) liberar();
        }
    }
    --profundidadEmision_;
}

EventosScript& EventosScript::global() {
    static EventosScript bus;
    return bus;
}

void EventosScript::emitirPasoFijo(float segundos) {
    if (oyentesDeEvento(kPasoFijo) == 0) return;
    char texto[32];
    std::snprintf(texto, sizeof(texto), "%.7g", static_cast<double>(segundos));
    Datos datos;
    datos.nombre = kPasoFijo;
    datos.origen = Origen::Motor;
    datos.datos = texto;
    emitirMotor(datos);
}
