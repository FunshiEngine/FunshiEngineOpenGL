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
#ifndef TAREASSCRIPT_H
#define TAREASSCRIPT_H

// Tareas de los scripts: trabajo en segundo plano, llamadas al hilo
// principal y esperas. Cada tarea tiene un dueno (el comportamiento que la
// pidio); al detener, recargar o destruir ese comportamiento el motor llama
// a detenerDe(), que cancela lo que no empezo, espera lo que esta corriendo
// y suelta las funciones antes de que se descargue el codigo del script.
//
// Reglas:
// - trabajo corre en un hilo del pool; nunca en el hilo principal.
// - alTerminar, enHiloPrincipal y despues corren en el hilo principal, dentro
//   de procesar(), una vez por frame.
// - liberar se llama una sola vez por tarea, siempre, aunque se cancele: es
//   para soltar los datos que la tarea lleva.
// - Una tarea cancelada no llama a alTerminar. Un trabajo largo puede mirar
//   canceladaActual() para cortar antes.

#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <functional>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <vector>

class MotorHilos;
class RegistroDiagnosticos;

class TareasScript {
public:
    using Dueno = const void*;
    using Funcion = std::function<void()>;

    explicit TareasScript(std::size_t numHilos = 0,
                          RegistroDiagnosticos* registro = nullptr);
    // Cancela todo y espera los trabajos en curso.
    ~TareasScript();
    TareasScript(const TareasScript&) = delete;
    TareasScript& operator=(const TareasScript&) = delete;

    // Desde cualquier hilo. Devuelven el id (> 0) o 0 si no se pudo.
    int enSegundoPlano(Dueno dueno, Funcion trabajo, Funcion alTerminar = {},
                       Funcion liberar = {});
    int enHiloPrincipal(Dueno dueno, Funcion funcion, Funcion liberar = {});
    // segundos de juego (los que avanza procesar); 0 = el proximo frame.
    int despues(Dueno dueno, float segundos, Funcion funcion,
                Funcion liberar = {});

    // true si la tarea existia y todavia no habia terminado. Un trabajo que
    // ya esta corriendo sigue hasta el final (o hasta que mire
    // canceladaActual), pero su alTerminar no se llama.
    bool cancelar(int id);

    // Dentro de un trabajo: true si su tarea se cancelo. Fuera, false.
    static bool canceladaActual() noexcept;

    // Dueno del codigo que corre ahora en este hilo: el de la tarea en curso,
    // o el que fijo un DuenoEnCurso (el motor lo fija al llamar a onStart,
    // onUpdate, etc.). nullptr si no se sabe.
    static Dueno duenoActual() noexcept;
    class DuenoEnCurso {
    public:
        explicit DuenoEnCurso(Dueno dueno) noexcept;
        ~DuenoEnCurso();
        DuenoEnCurso(const DuenoEnCurso&) = delete;
        DuenoEnCurso& operator=(const DuenoEnCurso&) = delete;
    private:
        Dueno anterior_;
    };

    // Hilo principal, una vez por frame: corre los alTerminar listos, lo
    // pedido para el hilo principal y las esperas cumplidas.
    void procesar(float segundos);

    // Hilo principal. Cancela todo lo del dueno, espera sus trabajos en
    // curso y llama a sus liberar. Al volver no queda nada que ejecute ni
    // destruya codigo del dueno.
    void detenerDe(Dueno dueno);
    // Lo mismo para todos los duenos.
    void detenerTodo();

    // Tareas sin terminar (de ese dueno, o todas con nullptr).
    std::size_t activas(Dueno dueno = nullptr) const;

    // Avisa en el registro (o en std::cerr) cuando un trabajo tarda mas que
    // esto en terminar al detener su dueno. Para pruebas.
    void fijarAvisoEspera(float segundos) noexcept { avisoEspera_ = segundos; }

private:
    enum class Tipo { SegundoPlano, HiloPrincipal, Despues };
    enum class Estado { Pendiente, Corriendo, Lista };

    struct Entrada {
        int id = 0;
        Dueno dueno = nullptr;
        Tipo tipo = Tipo::SegundoPlano;
        Estado estado = Estado::Pendiente;
        std::atomic<bool> cancelada{false};
        bool retirada = false;
        float restante = 0.0f;
        Funcion trabajo;
        Funcion alTerminar;
        Funcion liberar;
    };
    using Ptr = std::shared_ptr<Entrada>;

    mutable std::mutex mutex_;
    std::condition_variable cvTerminada_;
    std::unordered_map<int, Ptr> tareas_;
    std::vector<Ptr> orden_;  // en orden de alta, para procesar en orden
    int proximoId_ = 1;
    bool cerrando_ = false;
    float avisoEspera_ = 2.0f;
    RegistroDiagnosticos* registro_ = nullptr;
    std::unique_ptr<MotorHilos> pool_;

    int alta(Ptr entrada);
    void correrTrabajo(const Ptr& entrada);
    void ejecutarSeguro(const Funcion& funcion, const char* que);
    // Saca la entrada de las listas y suelta sus funciones (con liberar).
    void retirar(const std::vector<Ptr>& entradas);
    void detenerSi(const std::function<bool(const Entrada&)>& condicion);
};

#endif  // TAREASSCRIPT_H
