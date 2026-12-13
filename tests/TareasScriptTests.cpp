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
// Pruebas headless de las tareas de scripts (Hilos/TareasScript):
//
//  - el trabajo corre fuera del hilo principal y alTerminar dentro de
//    procesar(), en el hilo principal,
//  - liberar se llama una sola vez, tambien si la tarea se cancela,
//  - cancelar antes de empezar evita el trabajo; durante, lo avisa,
//  - detenerDe espera lo que corre, no toca otros duenos y no deja nada,
//  - enHiloPrincipal desde otro hilo y despues con su espera,
//  - lo pedido dentro de un callback corre en el frame siguiente,
//  - detener al dueno desde su propio callback no rompe nada,
//  - un trabajo que lanza se registra y la tarea termina igual.

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <iostream>
#include <mutex>
#include <set>
#include <stdexcept>
#include <thread>

#include "../FunshiEngineGL/src/Hilos/HiloActual.h"
#include "../FunshiEngineGL/src/Hilos/TareasScript.h"

int total = 0;
int fallos = 0;

#define CHECK(cond, msg)                                                       \
    do {                                                                       \
        ++total;                                                               \
        if (!(cond)) {                                                         \
            ++fallos;                                                          \
            std::cout << "  [FALLO] " << msg << std::endl;                     \
        }                                                                      \
    } while (0)

namespace {

// Llama a procesar hasta que pase la condicion o se acabe el tiempo.
template <typename F>
bool procesarHasta(TareasScript& t, F condicion, float dt = 0.016f) {
    const auto fin = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (std::chrono::steady_clock::now() < fin) {
        t.procesar(dt);
        if (condicion()) return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    return false;
}

// Traba un hilo del pool hasta que se abra.
struct Compuerta {
    std::mutex m;
    std::condition_variable cv;
    bool abierta = false;
    void esperar() {
        std::unique_lock<std::mutex> l(m);
        cv.wait(l, [this] { return abierta; });
    }
    void abrir() {
        { std::lock_guard<std::mutex> l(m); abierta = true; }
        cv.notify_all();
    }
};

const int duenoA = 0, duenoB = 0;
const void* A = &duenoA;
const void* B = &duenoB;

}  // namespace

static void testSegundoPlanoYAlTerminar() {
    std::cout << "-- tareas: trabajo fuera del hilo principal" << std::endl;
    TareasScript t(2);
    std::atomic<bool> trabajoEnPrincipal{true};
    bool alTerminarEnPrincipal = false;
    int terminadas = 0, liberadas = 0;
    const int id = t.enSegundoPlano(
        A, [&] { trabajoEnPrincipal = Hilos::esHiloPrincipal(); },
        [&] { alTerminarEnPrincipal = Hilos::esHiloPrincipal(); ++terminadas; },
        [&] { ++liberadas; });
    CHECK(id > 0, "devuelve un id positivo");
    CHECK(procesarHasta(t, [&] { return terminadas == 1; }), "alTerminar corre");
    CHECK(!trabajoEnPrincipal, "el trabajo no corre en el hilo principal");
    CHECK(alTerminarEnPrincipal, "alTerminar corre en el hilo principal");
    CHECK(liberadas == 1, "liberar se llama una vez");
    CHECK(t.activas() == 0, "no queda nada");
}

static void testCancelarAntesYDurante() {
    std::cout << "-- tareas: cancelar antes y durante" << std::endl;
    TareasScript t(1);
    Compuerta compuerta;
    std::atomic<bool> empezo{false}, vioCancelada{false}, corrioSegundo{false};
    int terminadas = 0, liberadas = 0;
    const int primero = t.enSegundoPlano(
        A,
        [&] {
            empezo = true;
            compuerta.esperar();
            vioCancelada = TareasScript::canceladaActual();
        },
        [&] { ++terminadas; }, [&] { ++liberadas; });
    while (!empezo) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    const int segundo = t.enSegundoPlano(
        A, [&] { corrioSegundo = true; }, [&] { ++terminadas; }, [&] { ++liberadas; });
    CHECK(t.cancelar(segundo), "cancela la que espera");
    CHECK(t.cancelar(primero), "cancela la que corre");
    CHECK(!t.cancelar(primero), "cancelar dos veces devuelve false");
    CHECK(!t.cancelar(99999), "cancelar un id que no existe devuelve false");
    compuerta.abrir();
    CHECK(procesarHasta(t, [&] { return liberadas == 2; }), "las dos se liberan");
    CHECK(vioCancelada, "el trabajo ve que se cancelo");
    CHECK(!corrioSegundo, "la cancelada antes de empezar no corre");
    CHECK(terminadas == 0, "ninguna cancelada llama a alTerminar");
    CHECK(!TareasScript::canceladaActual(), "fuera de un trabajo no hay cancelacion");
}

static void testDetenerDe() {
    std::cout << "-- tareas: detener a un dueno" << std::endl;
    TareasScript t(2);
    std::atomic<bool> empezo{false}, termino{false};
    int liberadasA = 0, liberadasB = 0, terminadasB = 0, despuesA = 0;
    t.enSegundoPlano(
        A,
        [&] {
            empezo = true;
            std::this_thread::sleep_for(std::chrono::milliseconds(150));
            termino = true;
        },
        [&] { ++despuesA; }, [&] { ++liberadasA; });
    t.despues(A, 1.0f, [&] { ++despuesA; }, [&] { ++liberadasA; });
    t.enHiloPrincipal(A, [&] { ++despuesA; }, [&] { ++liberadasA; });
    t.despues(B, 0.0f, [&] { ++terminadasB; }, [&] { ++liberadasB; });
    while (!empezo) std::this_thread::sleep_for(std::chrono::milliseconds(1));
    t.detenerDe(A);
    CHECK(termino, "detenerDe espera el trabajo que corre");
    CHECK(liberadasA == 3, "libera todo lo del dueno");
    CHECK(t.activas(A) == 0, "no le queda nada al dueno");
    CHECK(t.activas(B) == 1, "otro dueno sigue");
    t.procesar(0.016f);
    CHECK(despuesA == 0, "nada del dueno detenido corre despues");
    CHECK(terminadasB == 1 && liberadasB == 1, "lo del otro dueno corre");
}

static void testHiloPrincipalYDespues() {
    std::cout << "-- tareas: hilo principal y espera" << std::endl;
    TareasScript t(2);
    int principal = 0, tarde = 0, enseguida = 0;
    bool principalEnPrincipal = false;
    std::thread otro([&] {
        t.enHiloPrincipal(A, [&] {
            principalEnPrincipal = Hilos::esHiloPrincipal();
            ++principal;
        });
    });
    otro.join();
    t.despues(A, 0.5f, [&] { ++tarde; });
    t.despues(A, 0.0f, [&] { ++enseguida; });
    t.procesar(0.3f);
    CHECK(principal == 1 && principalEnPrincipal,
          "lo pedido desde otro hilo corre en el principal");
    CHECK(enseguida == 1, "despues(0) corre en el proximo frame");
    CHECK(tarde == 0, "a los 0.3 s todavia no");
    t.procesar(0.3f);
    CHECK(tarde == 1, "a los 0.6 s ya corrio");
    t.procesar(0.3f);
    CHECK(tarde == 1, "corre una sola vez");
}

static void testPedidoDentroDeCallback() {
    std::cout << "-- tareas: pedidos dentro de un callback" << std::endl;
    TareasScript t(1);
    int segunda = 0;
    t.enHiloPrincipal(A, [&] { t.enHiloPrincipal(A, [&] { ++segunda; }); });
    t.procesar(0.016f);
    CHECK(segunda == 0, "lo pedido en un callback espera al frame siguiente");
    t.procesar(0.016f);
    CHECK(segunda == 1, "y corre en el siguiente");
}

static void testDetenerDesdeSuCallback() {
    std::cout << "-- tareas: el dueno se detiene en su callback" << std::endl;
    TareasScript t(1);
    int otra = 0, liberadas = 0;
    t.enHiloPrincipal(A, [&] { t.detenerDe(A); }, [&] { ++liberadas; });
    t.enHiloPrincipal(A, [&] { ++otra; }, [&] { ++liberadas; });
    t.procesar(0.016f);
    CHECK(otra == 0, "lo que seguia del dueno no corre");
    CHECK(liberadas == 2, "todo se libera una vez");
    CHECK(t.activas() == 0, "no queda nada");
}

static void testTrabajoQueLanza() {
    std::cout << "-- tareas: un trabajo que lanza" << std::endl;
    TareasScript t(1);
    int terminadas = 0, liberadas = 0;
    t.enSegundoPlano(
        A, [] { throw std::runtime_error("falla de prueba"); },
        [&] { ++terminadas; }, [&] { ++liberadas; });
    CHECK(procesarHasta(t, [&] { return liberadas == 1; }), "la tarea termina");
    CHECK(terminadas == 1, "alTerminar corre igual (el error queda registrado)");
}

static void testDestructorLibera() {
    std::cout << "-- tareas: el destructor libera todo" << std::endl;
    int liberadas = 0;
    std::atomic<int> trabajos{0};
    {
        TareasScript t(1);
        for (int i = 0; i < 5; ++i)
            t.enSegundoPlano(A, [&] { ++trabajos; }, {}, [&] { ++liberadas; });
        t.despues(B, 10.0f, [] {}, [&] { ++liberadas; });
    }
    CHECK(liberadas == 6, "cada tarea se libera una vez al destruir");
}

static void testDuenoActual() {
    std::cout << "-- tareas: dueno del codigo en curso" << std::endl;
    TareasScript t(1);
    CHECK(TareasScript::duenoActual() == nullptr, "sin dueno fuera de todo");
    std::atomic<const void*> enTrabajo{nullptr};
    const void* enPrincipal = nullptr;
    {
        TareasScript::DuenoEnCurso guardia(A);
        CHECK(TareasScript::duenoActual() == A, "el motor fija el dueno");
        t.enSegundoPlano(A, [&] { enTrabajo = TareasScript::duenoActual(); },
                         [&] { enPrincipal = TareasScript::duenoActual(); });
    }
    CHECK(TareasScript::duenoActual() == nullptr, "se restaura al salir");
    CHECK(procesarHasta(t, [&] { return enPrincipal != nullptr; }), "alTerminar corre");
    CHECK(enTrabajo == A && enPrincipal == A, "la tarea corre con su dueno");
    CHECK(TareasScript::duenoActual() == nullptr, "y lo suelta al terminar");
}

static void testIdsDistintos() {
    std::cout << "-- tareas: ids distintos" << std::endl;
    TareasScript t(1);
    std::set<int> ids;
    for (int i = 0; i < 100; ++i) ids.insert(t.despues(A, 1.0f, [] {}));
    CHECK(ids.size() == 100 && *ids.begin() > 0, "100 ids positivos distintos");
    CHECK(t.enSegundoPlano(A, {}) == 0, "sin trabajo devuelve 0");
}

int main() {
    Hilos::fijarHiloPrincipal();
    testSegundoPlanoYAlTerminar();
    testCancelarAntesYDurante();
    testDetenerDe();
    testHiloPrincipalYDespues();
    testPedidoDentroDeCallback();
    testDetenerDesdeSuCallback();
    testTrabajoQueLanza();
    testDestructorLibera();
    testDuenoActual();
    testIdsDistintos();
    std::cout << "\n" << total - fallos << "/" << total << " pruebas OK" << std::endl;
    return fallos == 0 ? 0 : 1;
}
