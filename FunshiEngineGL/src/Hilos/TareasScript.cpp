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
#include "TareasScript.h"

#include "Diagnosticos/RegistroDiagnosticos.h"
#include "MotorHilos.h"

#include <algorithm>
#include <chrono>
#include <exception>
#include <iostream>
#include <string>

namespace {

thread_local std::atomic<bool>* g_canceladaActual = nullptr;
thread_local TareasScript::Dueno g_duenoActual = nullptr;

// Los scripts suelen tener pocas tareas en segundo plano: dos hilos alcanzan y
// dejan nucleos libres para el motor (fisica, audio, exportacion).
constexpr std::size_t kHilosPorDefecto = 2;

}  // namespace

TareasScript::TareasScript(std::size_t numHilos, RegistroDiagnosticos* registro)
    : registro_(registro),
      pool_(std::make_unique<MotorHilos>(numHilos > 0 ? numHilos : kHilosPorDefecto,
                                         registro)) {}

TareasScript::~TareasScript() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        cerrando_ = true;
    }
    detenerTodo();
    pool_->cerrar();
}

int TareasScript::alta(Ptr entrada) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (cerrando_) return 0;
    int id = proximoId_;
    // Ids siempre positivos; al dar la vuelta se saltan los que siguen vivos.
    while (id <= 0 || tareas_.count(id)) id = id <= 0 ? 1 : id + 1;
    proximoId_ = id + 1;
    entrada->id = id;
    tareas_[id] = entrada;
    orden_.push_back(entrada);
    return id;
}

int TareasScript::enSegundoPlano(Dueno dueno, Funcion trabajo, Funcion alTerminar,
                                 Funcion liberar) {
    if (!trabajo) {
        if (liberar) ejecutarSeguro(liberar, "liberar");
        return 0;
    }
    auto entrada = std::make_shared<Entrada>();
    entrada->dueno = dueno;
    entrada->tipo = Tipo::SegundoPlano;
    entrada->trabajo = std::move(trabajo);
    entrada->alTerminar = std::move(alTerminar);
    entrada->liberar = std::move(liberar);
    const int id = alta(entrada);
    if (id == 0) {
        if (entrada->liberar) ejecutarSeguro(entrada->liberar, "liberar");
        return 0;
    }
    if (!pool_->encolar([this, entrada] { correrTrabajo(entrada); })) {
        // El pool ya cerro: la tarea queda cancelada y se retira en procesar.
        std::lock_guard<std::mutex> lock(mutex_);
        entrada->cancelada = true;
        entrada->estado = Estado::Lista;
    }
    return id;
}

int TareasScript::enHiloPrincipal(Dueno dueno, Funcion funcion, Funcion liberar) {
    if (!funcion) {
        if (liberar) ejecutarSeguro(liberar, "liberar");
        return 0;
    }
    auto entrada = std::make_shared<Entrada>();
    entrada->dueno = dueno;
    entrada->tipo = Tipo::HiloPrincipal;
    entrada->alTerminar = std::move(funcion);
    entrada->liberar = std::move(liberar);
    const int id = alta(entrada);
    if (id == 0 && entrada->liberar) ejecutarSeguro(entrada->liberar, "liberar");
    return id;
}

int TareasScript::despues(Dueno dueno, float segundos, Funcion funcion,
                          Funcion liberar) {
    if (!funcion) {
        if (liberar) ejecutarSeguro(liberar, "liberar");
        return 0;
    }
    auto entrada = std::make_shared<Entrada>();
    entrada->dueno = dueno;
    entrada->tipo = Tipo::Despues;
    entrada->restante = segundos > 0.0f ? segundos : 0.0f;
    entrada->alTerminar = std::move(funcion);
    entrada->liberar = std::move(liberar);
    const int id = alta(entrada);
    if (id == 0 && entrada->liberar) ejecutarSeguro(entrada->liberar, "liberar");
    return id;
}

bool TareasScript::cancelar(int id) {
    std::lock_guard<std::mutex> lock(mutex_);
    auto it = tareas_.find(id);
    if (it == tareas_.end() || it->second->cancelada) return false;
    it->second->cancelada = true;
    return true;
}

bool TareasScript::canceladaActual() noexcept {
    return g_canceladaActual && g_canceladaActual->load();
}

TareasScript::Dueno TareasScript::duenoActual() noexcept { return g_duenoActual; }

TareasScript::DuenoEnCurso::DuenoEnCurso(Dueno dueno) noexcept
    : anterior_(g_duenoActual) {
    g_duenoActual = dueno;
}

TareasScript::DuenoEnCurso::~DuenoEnCurso() { g_duenoActual = anterior_; }

void TareasScript::correrTrabajo(const Ptr& entrada) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (entrada->cancelada || entrada->estado != Estado::Pendiente) {
            entrada->estado = Estado::Lista;
            cvTerminada_.notify_all();
            return;
        }
        entrada->estado = Estado::Corriendo;
    }
    g_canceladaActual = &entrada->cancelada;
    {
        DuenoEnCurso dueno(entrada->dueno);
        ejecutarSeguro(entrada->trabajo, "trabajo en segundo plano");
    }
    g_canceladaActual = nullptr;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        entrada->estado = Estado::Lista;
    }
    cvTerminada_.notify_all();
}

void TareasScript::ejecutarSeguro(const Funcion& funcion, const char* que) {
    std::string error;
    try {
        funcion();
        return;
    } catch (const std::exception& e) {
        error = e.what();
    } catch (...) {
        error = "excepcion desconocida";
    }
    const std::string mensaje =
        std::string("Una tarea de script fallo (") + que + "): " + error;
    if (registro_)
        registrarFalloDiagnostico(*registro_, "Tareas", "tarea-script", mensaje);
    else
        std::cerr << "[tareas] " << mensaje << '\n';
}

void TareasScript::retirar(const std::vector<Ptr>& entradas) {
    std::vector<Ptr> aLiberar;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        for (const Ptr& e : entradas) {
            if (e->retirada) continue;
            e->retirada = true;
            e->cancelada = true;
            tareas_.erase(e->id);
            aLiberar.push_back(e);
        }
        orden_.erase(std::remove_if(orden_.begin(), orden_.end(),
                                    [](const Ptr& e) { return e->retirada; }),
                     orden_.end());
    }
    for (const Ptr& e : aLiberar) {
        if (e->liberar) ejecutarSeguro(e->liberar, "liberar");
        // Las funciones se destruyen aca, en el hilo principal y antes de
        // que se pueda descargar el codigo del script.
        e->trabajo = nullptr;
        e->alTerminar = nullptr;
        e->liberar = nullptr;
    }
}

void TareasScript::procesar(float segundos) {
    // Foto de lo que hay al empezar: lo que se pida dentro de un callback
    // espera al proximo frame.
    std::vector<Ptr> foto;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        foto = orden_;
    }
    for (const Ptr& e : foto) {
        bool correr = false;
        bool quitar = false;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (e->retirada) continue;
            switch (e->tipo) {
            case Tipo::SegundoPlano:
                if (e->estado != Estado::Lista) break;
                quitar = true;
                correr = !e->cancelada && e->alTerminar;
                break;
            case Tipo::HiloPrincipal:
                quitar = true;
                correr = !e->cancelada;
                break;
            case Tipo::Despues:
                if (e->cancelada) { quitar = true; break; }
                e->restante -= segundos;
                if (e->restante <= 0.0f) { quitar = true; correr = true; }
                break;
            }
            // Marcada como corriendo: un detenerDe desde el callback no
            // destruye la funcion que se esta ejecutando.
            if (correr) e->estado = Estado::Corriendo;
        }
        if (correr) {
            DuenoEnCurso dueno(e->dueno);
            ejecutarSeguro(e->alTerminar, "hilo principal");
            std::lock_guard<std::mutex> lock(mutex_);
            e->estado = Estado::Lista;
        }
        if (quitar) retirar({e});
    }
}

void TareasScript::detenerSi(const std::function<bool(const Entrada&)>& condicion) {
    std::vector<Ptr> propias;
    {
        std::unique_lock<std::mutex> lock(mutex_);
        for (const Ptr& e : orden_)
            if (condicion(*e)) {
                e->cancelada = true;
                propias.push_back(e);
            }
        // Se espera a los trabajos en segundo plano que ya estan corriendo.
        // Una funcion del hilo principal que esta corriendo es la que llamo
        // a detener: se deja, y procesar la retira al volver.
        auto corriendoEnPool = [&] {
            for (const Ptr& e : propias)
                if (e->tipo == Tipo::SegundoPlano && e->estado == Estado::Corriendo)
                    return true;
            return false;
        };
        const auto inicio = std::chrono::steady_clock::now();
        bool avisado = false;
        while (corriendoEnPool()) {
            cvTerminada_.wait_for(lock, std::chrono::milliseconds(100));
            const float espera = std::chrono::duration<float>(
                                     std::chrono::steady_clock::now() - inicio)
                                     .count();
            if (!avisado && espera >= avisoEspera_) {
                avisado = true;
                const std::string mensaje =
                    "Un trabajo en segundo plano de un script sigue corriendo al "
                    "detenerlo; se espera a que termine. Un trabajo largo puede "
                    "mirar si se cancelo para cortar antes.";
                lock.unlock();
                if (registro_)
                    registrarFalloDiagnostico(*registro_, "Tareas",
                                              "tarea-script-espera", mensaje);
                else
                    std::cerr << "[tareas] " << mensaje << '\n';
                lock.lock();
            }
        }
        propias.erase(std::remove_if(propias.begin(), propias.end(),
                                     [](const Ptr& e) {
                                         return e->tipo != Tipo::SegundoPlano &&
                                                e->estado == Estado::Corriendo;
                                     }),
                      propias.end());
    }
    retirar(propias);
}

void TareasScript::detenerDe(Dueno dueno) {
    detenerSi([dueno](const Entrada& e) { return e.dueno == dueno; });
}

void TareasScript::detenerTodo() {
    detenerSi([](const Entrada&) { return true; });
}

std::size_t TareasScript::activas(Dueno dueno) const {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!dueno) return tareas_.size();
    return static_cast<std::size_t>(std::count_if(
        orden_.begin(), orden_.end(), [dueno](const Ptr& e) { return e->dueno == dueno; }));
}
