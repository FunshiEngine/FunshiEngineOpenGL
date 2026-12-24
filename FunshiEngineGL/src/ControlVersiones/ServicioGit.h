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
#ifndef CONTROLVERSIONES_SERVICIOGIT_H
#define CONTROLVERSIONES_SERVICIOGIT_H

#include <atomic>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "GitProyecto.h"

namespace ControlVersiones {

// Lo que el editor sabe del repo del proyecto, leido en el ultimo refresco.
struct InfoGit {
    bool gitDisponible = false;
    bool ghDisponible = false;
    bool tieneAutor = false;
    std::string remoto;  // URL de origin, vacia si no hay
    EstadoGit estado;
    std::vector<EntradaHistorial> historial;
};

// Corre las operaciones de git en un hilo aparte (git puede tardar: red,
// repos grandes) y deja el resultado para el hilo del editor. Una operacion
// a la vez; pedir otra mientras trabaja no hace nada.
class ServicioGit {
public:
    ServicioGit() = default;
    ~ServicioGit();
    ServicioGit(const ServicioGit&) = delete;
    ServicioGit& operator=(const ServicioGit&) = delete;

    // Carpeta del proyecto. Cambiarla espera a que termine lo que corria.
    void fijarCarpeta(const std::string& carpeta);
    const std::string& carpeta() const { return carpeta_; }

    bool ocupado() const { return ocupado_.load(); }
    // Corre `operacion` (con el GitProyecto de la carpeta) y despues refresca
    // la informacion. El texto que devuelve queda como ultimo mensaje.
    bool pedir(std::function<ResultadoGit(const GitProyecto&)> operacion);
    bool refrescar();

    // Copias para el hilo del editor.
    InfoGit info() const;
    // Ultimo resultado: codigo y salida de git (vacio si no hubo operacion).
    ResultadoGit ultimoResultado() const;
    // Cuenta las operaciones terminadas: cambia cuando hay algo nuevo.
    unsigned terminadas() const { return terminadas_.load(); }

private:
    void esperar();
    static InfoGit leerInfo(const GitProyecto& git);

    std::string carpeta_;
    std::thread hilo_;
    std::atomic<bool> ocupado_{false};
    std::atomic<unsigned> terminadas_{0};
    mutable std::mutex mutex_;
    InfoGit info_;
    ResultadoGit ultimo_;
};

}  // namespace ControlVersiones

#endif
