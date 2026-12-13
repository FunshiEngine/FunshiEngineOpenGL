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
#include "AvisosEscenaScript.h"

#include "../Hilos/TareasScript.h"

#include <exception>
#include <iostream>
#include <vector>

int AvisosEscenaScript::suscribir(Dueno dueno, Aviso aviso, Oyente oyente,
                                  Funcion liberar) {
    if (!oyente) {
        if (liberar) liberar();
        return 0;
    }
    auto s = std::make_shared<Suscripcion>();
    s->id = proximoId_++;
    s->dueno = dueno;
    s->aviso = aviso;
    s->oyente = std::move(oyente);
    s->liberar = std::move(liberar);
    suscripciones_[s->id] = s;
    return s->id;
}

void AvisosEscenaScript::soltar(const std::shared_ptr<Suscripcion>& s) {
    if (!s->activa) return;
    s->activa = false;
    if (s->enUso > 0) return;  // se libera al terminar la llamada en curso
    Funcion liberar = std::move(s->liberar);
    s->liberar = nullptr;
    s->oyente = nullptr;
    if (liberar) liberar();
}

bool AvisosEscenaScript::desuscribir(int id) {
    const auto it = suscripciones_.find(id);
    if (it == suscripciones_.end()) return false;
    std::shared_ptr<Suscripcion> s = it->second;
    suscripciones_.erase(it);
    soltar(s);
    return true;
}

void AvisosEscenaScript::quitarDe(Dueno dueno) {
    std::vector<std::shared_ptr<Suscripcion>> quitadas;
    for (auto it = suscripciones_.begin(); it != suscripciones_.end();) {
        if (!dueno || it->second->dueno == dueno) {
            quitadas.push_back(it->second);
            it = suscripciones_.erase(it);
        } else {
            ++it;
        }
    }
    for (const auto& s : quitadas) soltar(s);
}

std::size_t AvisosEscenaScript::oyentes(Dueno dueno) const {
    if (!dueno) return suscripciones_.size();
    std::size_t n = 0;
    for (const auto& par : suscripciones_)
        if (par.second->dueno == dueno) ++n;
    return n;
}

void AvisosEscenaScript::emitir(const Datos& datos) {
    std::vector<std::shared_ptr<Suscripcion>> foto;
    for (const auto& par : suscripciones_)
        if (par.second->aviso == datos.aviso) foto.push_back(par.second);
    for (const auto& s : foto) {
        if (!s->activa) continue;
        ++s->enUso;
        try {
            TareasScript::DuenoEnCurso dueno(s->dueno);
            s->oyente(datos);
        } catch (const std::exception& e) {
            std::cerr << "[escena] un oyente de escena fallo: " << e.what() << '\n';
        } catch (...) {
            std::cerr << "[escena] un oyente de escena fallo.\n";
        }
        --s->enUso;
        if (!s->activa && s->enUso == 0) {
            Funcion liberar = std::move(s->liberar);
            s->liberar = nullptr;
            s->oyente = nullptr;
            if (liberar) liberar();
        }
    }
}

AvisosEscenaScript& AvisosEscenaScript::global() {
    static AvisosEscenaScript avisos;
    return avisos;
}
