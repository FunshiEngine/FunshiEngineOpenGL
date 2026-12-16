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
#ifndef TERRENOCOLLIDER_H
#define TERRENOCOLLIDER_H

#include <cstdint>
#include <memory>
#include <vector>

#include "Collider.h"

class FormaFisicaTerreno;
class btCompoundShape;

// Collider de un Terreno: la forma sale de los datos del Terreno del mismo
// objeto, dividida en bloques (ver FormaFisicaTerreno). Los bloques con huecos
// no chocan en las celdas perforadas.
//
// Solo sirve para un cuerpo estatico: el RigidBody del terreno se simula con
// masa 0 aunque tenga otra configurada.
class TerrenoCollider : public Collider {
public:
    TerrenoCollider(float radio, Transform* transformOfDadObject,
                    GameObject* owner = nullptr);
    ~TerrenoCollider() override;

    std::unique_ptr<btCollisionShape> createCollisionShape() override;
    void dibujarCollider(const float color[4]) override;
    bool soloEstatico() const override { return true; }

    enum class Sincronizacion {
        AlDia,     // nada que hacer
        Region,    // se rehicieron los bloques tocados en la misma forma: el
                   // cuerpo tiene que volver a entrar al mundo (su caja cambio)
        Completa,  // hay que recrear la forma (EditorController::refreshRigidBody)
    };
    // Pone la forma al dia con las alturas y los huecos del terreno. Los
    // cambios por region (pinceles, deshacer) rehacen solo sus bloques.
    Sincronizacion sincronizar();

    const FormaFisicaTerreno* forma() const { return forma_.get(); }

private:
    std::unique_ptr<FormaFisicaTerreno> forma_;
    btCompoundShape* compuesta_ = nullptr;  // la shape de la base, no duenio
    std::uint64_t revisionAlturas_ = 0;
    std::uint64_t revisionHuecos_ = 0;

    // Cajas de los bloques para el wireframe, cacheadas por revision.
    struct CajaBloque {
        float centro[3];
        float semilado[3];
    };
    std::vector<CajaBloque> cajas_;
    std::uint64_t revisionCajas_ = 0;
};

#endif  // TERRENOCOLLIDER_H
