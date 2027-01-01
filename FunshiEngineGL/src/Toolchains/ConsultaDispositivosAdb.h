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
#ifndef CONSULTA_DISPOSITIVOS_ADB_H
#define CONSULTA_DISPOSITIVOS_ADB_H

#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <vector>

#include "CatalogoToolchains.h"

class MotorHilos;

// Corre "adb devices" fuera del hilo de la GUI y deja el resultado para que la
// ventana lo recoja en un cuadro posterior. Un pedido hecho mientras otro
// corre no lanza una segunda consulta en paralelo: la que esta en curso se
// repite al terminar, de modo que el ultimo resultado recogido siempre es
// posterior al ultimo pedido. Si el pool no acepta la tarea (esta cerrando),
// la consulta corre en el hilo que la pide.
class ConsultaDispositivosAdb {
public:
    using Consulta = std::function<std::vector<DispositivoAndroid>()>;

    // hilos = nullptr usa MotorHilos::compartido().
    explicit ConsultaDispositivosAdb(Consulta consulta, MotorHilos* hilos = nullptr);

    ConsultaDispositivosAdb(const ConsultaDispositivosAdb&) = delete;
    ConsultaDispositivosAdb& operator=(const ConsultaDispositivosAdb&) = delete;

    // Pide una consulta nueva.
    void solicitar();
    // Si llego un resultado que todavia no se recogio, lo mueve a destino y
    // devuelve true; si no, deja destino como estaba.
    bool recoger(std::vector<DispositivoAndroid>& destino);
    // true mientras hay una consulta pedida sin terminar.
    bool enCurso() const;
    // true desde que se recogio el primer resultado.
    bool huboResultado() const;

private:
    struct Estado {
        mutable std::mutex mutex;
        bool enCurso = false;
        bool repetir = false;
        bool nuevo = false;
        bool recogidoAlguna = false;
        std::vector<DispositivoAndroid> dispositivos;
    };

    static void correr(const std::shared_ptr<Estado>& estado, const Consulta& consulta);

    std::shared_ptr<Estado> estado_ = std::make_shared<Estado>();
    Consulta consulta_;
    MotorHilos* hilos_;
};

#endif  // CONSULTA_DISPOSITIVOS_ADB_H
