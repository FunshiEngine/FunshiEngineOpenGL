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
#ifndef EVENTOS_SCRIPT_H
#define EVENTOS_SCRIPT_H

// Sistema global de eventos para scripts (C++, Java y Kotlin).
//
// Distribuye eventos internos del motor (colisiones y ciclo de escenas) y
// eventos personalizados definidos por scripts sin requerir asociacion directa
// con los GameObjects involucrados.
//
// Invariantes de ciclo de vida y concurrencia:
//   - Cada suscripcion se vincula a la instancia de script activa
//     (TareasScript::duenoActual) y se libera al detener, recargar o descargar
//     dicha instancia.
//   - El orden de despacho es determinista (FIFO segun identificador).
//   - La modificacion de suscripciones durante la emision es segura mediante
//     copia de la lista activa y contador de referencias en uso.
//   - La emision recursiva esta acotada por una profundidad maxima fija.
//   - publicarPersonalizado() rechaza identificadores reservados del motor.

#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>

class EventosScript {
public:
    using Dueno = const void*;

    enum class Origen : int {
        Motor = 1,
        Personalizado = 2,
    };

    struct DatosColision {
        int tipoContacto = 0;  // 1 Inicio, 2 Persistencia, 3 Fin
        void* objetoA = nullptr;
        void* objetoB = nullptr;
        void* colliderA = nullptr;
        void* colliderB = nullptr;
        int idObjetoA = 0;
        int idObjetoB = 0;
        std::string nombreA;
        std::string nombreB;
        std::string etiquetaA;
        std::string etiquetaB;
        float punto[3] = {0.0f, 0.0f, 0.0f};
        float normal[3] = {0.0f, 0.0f, 0.0f};
        float impulso = 0.0f;
        bool esSensor = false;
    };

    struct Datos {
        std::string nombre;
        Origen origen = Origen::Personalizado;
        std::string datos;
        void* emisor = nullptr;
        bool esColision = false;
        DatosColision colision;
    };

    struct Filtro {
        std::string nombreEvento;
        void* objeto = nullptr;
        std::string etiquetaA;
        std::string etiquetaB;
        std::string claveUnica;
    };

    using Oyente = std::function<void(const Datos&)>;
    using Funcion = std::function<void()>;

    static constexpr const char* kColisionInicio = "ColisionInicio";
    static constexpr const char* kColisionPersistencia = "ColisionPersistencia";
    static constexpr const char* kColisionFin = "ColisionFin";
    static constexpr const char* kEscenaCargada = "EscenaCargada";
    static constexpr const char* kEscenaDescargada = "EscenaDescargada";
    // Al empezar cada subpaso fijo de la fisica (1/hz del proyecto); datos =
    // duracion del subpaso en segundos ("0.0166667"). Para fuerzas y logica
    // que tiene que ir al ritmo de la simulacion y no al de los cuadros.
    static constexpr const char* kPasoFijo = "PasoFijo";

    static bool esEventoDelMotor(const std::string& nombre);
    static const char* nombreColision(int tipoContacto);

    // Devuelve un id > 0 (0 si falla; en ese caso ya llamo a liberar).
    // Si filtro.claveUnica no esta vacia y el mismo dueno ya tiene una
    // suscripcion activa para el mismo evento y clave, reemplaza el oyente sin
    // duplicar la suscripcion.
    std::int64_t suscribir(Dueno dueno, const Filtro& filtro, Oyente oyente,
                           Funcion liberar = {});
    bool desuscribir(std::int64_t id);
    // Quita todos los oyentes de `dueno` (nullptr: quita todos).
    void quitarDe(Dueno dueno);
    std::size_t oyentes(Dueno dueno = nullptr) const;
    std::size_t oyentesDeEvento(const std::string& nombreEvento) const;
    // true si alguna suscripcion escucha ColisionInicio, ColisionPersistencia
    // o ColisionFin. Sin oyentes, quien emite colisiones puede no armar los
    // datos del evento: emitirColision no le entregaria nada a nadie.
    bool hayOyentesDeColision() const;

    // Publica un evento personalizado del juego. Devuelve false si el nombre
    // esta vacio o corresponde a un evento interno reservado del motor.
    bool publicarPersonalizado(const std::string& nombre,
                               const std::string& datos,
                               void* emisor = nullptr);

    // Emision reservada a subsistemas internos del motor.
    void emitirMotor(const Datos& datos);
    void emitirColision(int tipoContacto, const DatosColision& colision);
    // Emite PasoFijo solo si alguien lo escucha (se llama a 60+ Hz).
    void emitirPasoFijo(float segundos);

    static EventosScript& global();

private:
    struct Suscripcion {
        std::int64_t id = 0;
        Dueno dueno = nullptr;
        Filtro filtro;
        Oyente oyente;
        Funcion liberar;
        bool activa = true;
        int enUso = 0;
    };

    std::map<std::int64_t, std::shared_ptr<Suscripcion>> suscripciones_;
    // Suscripciones registradas por nombre de evento. Se mantiene en cada alta
    // y baja de suscripciones_ (todas las registradas estan activas).
    std::map<std::string, std::size_t, std::less<>> conteoPorEvento_;
    std::int64_t proximoId_ = 1;
    int profundidadEmision_ = 0;

    static bool coincide(const Filtro& filtro, const Datos& datos);
    void emitirInterno(const Datos& datos);
    void soltar(const std::shared_ptr<Suscripcion>& s);
    void sumarAlConteo(const std::string& nombreEvento);
    void restarDelConteo(const std::string& nombreEvento);
};

#endif  // EVENTOS_SCRIPT_H
