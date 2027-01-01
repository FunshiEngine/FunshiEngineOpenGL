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
#include "ConsultaDispositivosAdb.h"

#include <utility>

#include "../Hilos/MotorHilos.h"

ConsultaDispositivosAdb::ConsultaDispositivosAdb(Consulta consulta, MotorHilos* hilos)
    : consulta_(std::move(consulta)), hilos_(hilos) {}

// Corre la consulta y publica el resultado; si mientras tanto llego otro
// pedido, la vuelve a correr antes de soltar la marca de "en curso".
void ConsultaDispositivosAdb::correr(const std::shared_ptr<Estado>& estado,
                                     const Consulta& consulta) {
    for (;;) {
        std::vector<DispositivoAndroid> resultado = consulta ? consulta()
                                                             : std::vector<DispositivoAndroid>{};
        std::lock_guard<std::mutex> bloqueo(estado->mutex);
        estado->dispositivos = std::move(resultado);
        estado->nuevo = true;
        if (!estado->repetir) {
            estado->enCurso = false;
            return;
        }
        estado->repetir = false;
    }
}

void ConsultaDispositivosAdb::solicitar() {
    {
        std::lock_guard<std::mutex> bloqueo(estado_->mutex);
        if (estado_->enCurso) {
            estado_->repetir = true;
            return;
        }
        estado_->enCurso = true;
    }
    MotorHilos& hilos = hilos_ ? *hilos_ : MotorHilos::compartido();
    auto estado = estado_;
    Consulta consulta = consulta_;
    if (!hilos.encolar([estado, consulta]() { correr(estado, consulta); }))
        correr(estado_, consulta_);
}

bool ConsultaDispositivosAdb::recoger(std::vector<DispositivoAndroid>& destino) {
    std::lock_guard<std::mutex> bloqueo(estado_->mutex);
    if (!estado_->nuevo) return false;
    destino = std::move(estado_->dispositivos);
    estado_->dispositivos.clear();
    estado_->nuevo = false;
    estado_->recogidoAlguna = true;
    return true;
}

bool ConsultaDispositivosAdb::enCurso() const {
    std::lock_guard<std::mutex> bloqueo(estado_->mutex);
    return estado_->enCurso;
}

bool ConsultaDispositivosAdb::huboResultado() const {
    std::lock_guard<std::mutex> bloqueo(estado_->mutex);
    return estado_->recogidoAlguna;
}
