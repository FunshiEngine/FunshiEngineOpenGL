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
#ifndef IPHYSICS_BACKEND_H
#define IPHYSICS_BACKEND_H

#include <cstdint>
#include <functional>
#include <vector>

#include "ContactoFisico.h"

class RigidBody;

// Gravedad del mundo con la que arranca todo backend (m/s^2, eje Y hacia
// arriba): la de la Tierra. Antes era -1, diez veces menor, y los objetos
// caian como en camara lenta.
constexpr float kGravedadPorDefectoY = -9.81f;

struct ResultadoRaycast {
    bool  impacto = false;
    float distancia = 0.0f;
    float puntoX = 0.0f, puntoY = 0.0f, puntoZ = 0.0f;
    float normalX = 0.0f, normalY = 1.0f, normalZ = 0.0f;
    Collider* collider = nullptr;
};

// Cuantos cuerpos simula el mundo y cuantos pares de colision revisa la fase
// ancha, para las estadisticas de rendimiento.
struct EstadisticasMundoFisico {
    int cuerposActivos = 0;
    int cuerposDormidos = 0;
    int paresFaseAncha = 0;
    // El ultimo paso necesito mas subpasos que el tope: se perdio tiempo de
    // simulacion (el juego va mas lento que el reloj).
    bool alTopeSubpasos = false;
};

class IPhysicsBackend {
public:
    virtual ~IPhysicsBackend() = default;
    virtual void stepSimulation(float deltaTime) = 0;
    virtual void addRigidBody(RigidBody* body) = 0;
    virtual void removeRigidBody(RigidBody* body) = 0;
    // Sin comportamiento por defecto: cada backend declara que hace con los
    // contactos y con la gravedad global. Un backend que no implemente esto
    // no compila, en vez de heredar un valor silencioso.
    virtual std::vector<EventoContacto> tomarEventosContacto() = 0;
    // Igual que tomarEventosContacto(), pero deja los eventos en `salida`
    // (reemplaza su contenido) para que quien llama cada cuadro conserve la
    // capacidad del vector. Por defecto copia el resultado de la otra forma.
    virtual void tomarEventosContacto(std::vector<EventoContacto>& salida) {
        const std::vector<EventoContacto> eventos = tomarEventosContacto();
        salida.assign(eventos.begin(), eventos.end());
    }
    // Gravedad global del mundo (el backend fija su valor inicial).
    virtual void fijarGravedad(float x, float y, float z) = 0;
    virtual void gravedad(float& x, float& y, float& z) const = 0;
    // Raycast / hitscan: dispara un rayo desde origen hacia direccion con
    // un alcance dado. Devuelve si hubo impacto, su distancia, punto y
    // normal, y el collider golpeado. Default: sin impacto.
    // mascaraCapas: bits de las capas de colision que puede tocar (bit 0 =
    // capa 0); todas por defecto.
    virtual ResultadoRaycast raycast(float ox, float oy, float oz,
                                     float dx, float dy, float dz,
                                     float alcance,
                                     std::uint32_t mascaraCapas) = 0;
    // Raycast excluyendo un GameObject concreto (por ejemplo, el propio
    // tirador o agente cuyo collider envuelve el punto de origen).
    virtual ResultadoRaycast raycastIgnorando(float ox, float oy, float oz,
                                              float dx, float dy, float dz,
                                              float alcance,
                                              std::uint32_t mascaraCapas,
                                              const void* ignorarObjeto) {
        (void)ignorarObjeto;
        return raycast(ox, oy, oz, dx, dy, dz, alcance, mascaraCapas);
    }
    // Solo diagnostico: un backend sin contadores devuelve ceros.
    virtual EstadisticasMundoFisico estadisticas() const { return {}; }
    // Funcion que el backend llama al empezar cada subpaso fijo (1/hz), con
    // la duracion del subpaso: para la logica de fisica de los scripts.
    // Vacia: no avisa.
    virtual void fijarAvisoPasoFijo(std::function<void(float)> aviso) = 0;
};

#endif
