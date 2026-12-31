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
#ifndef TILEMAPCOLLIDER_H
#define TILEMAPCOLLIDER_H
#include <cstdint>
#include <memory>
#include "Collider.h"

class GameObject;
class LineBuilder;

// Collider de un Tilemap: arma una shape compuesta con cajas (tramos fusionados
// para tiles completos y cajas a medida para rectangulos) y cascos convexos
// extruidos para poligonos, derivados dinamicamente del Tilemap del dueno.
// sincronizar() detecta cualquier cambio de revision del Tilemap (pintado,
// capas, formas por tile) e invalida la shape automaticamente.
class TilemapCollider : public Collider {
public:
    TilemapCollider(float radio, Transform* transformOfDadObject,
                    GameObject* owner = nullptr);
    ~TilemapCollider() override;

    // Cantidad de TilemapCollider vivos en el proceso. Con 0 no hay tilemaps
    // que sincronizar y el recorrido de la escena se puede saltar.
    static int instanciasVivas() noexcept;

    std::unique_ptr<btCollisionShape> createCollisionShape() override;
    void dibujarCollider(const float color[4]) override;
    // Devuelve true si la revision del Tilemap cambio y se invalido la shape.
    bool sincronizar();

    // Lineas del wireframe armadas en el ultimo dibujarCollider (nullptr si
    // todavia no se dibujo).
    const LineBuilder* lineasDepuracion() const noexcept { return lineas_.get(); }

private:
    std::uint64_t ultimaRevision_ = 0;
    // Lineas de las formas del ultimo dibujo y su clave: el Tilemap (por su
    // identificador de instancia), su revision (la misma que mira
    // sincronizar) y el color del trazo. Con la misma clave las formas son
    // las mismas y no se vuelven a recolectar. Revision 0 = sin lineas.
    std::unique_ptr<LineBuilder> lineas_;
    std::uint64_t tilemapLineas_ = 0;
    std::uint64_t revisionLineas_ = 0;
    float colorLineas_[4] = {0.0f, 0.0f, 0.0f, 0.0f};
};
#endif
