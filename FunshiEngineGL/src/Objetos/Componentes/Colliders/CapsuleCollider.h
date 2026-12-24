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
#ifndef CAPSULECOLLIDER_H
#define CAPSULECOLLIDER_H
#include <cstdint>

#include "Collider.h"

// Capsula: un cilindro de `altura` con media esfera de `radio` en cada punta
// (alto total = altura + 2 * radio), a lo largo de un eje local. Es la forma
// tipica de un personaje: no se traba en los bordes y su contacto es barato.
class CapsuleCollider : public Collider {
public:
    enum Eje : std::uint8_t { EjeX = 0, EjeY = 1, EjeZ = 2 };

    CapsuleCollider(float radio, float altura, Transform* transformOfDadObject,
                    GameObject* owner = nullptr);

    float getAltura() const { return altura_; }
    // Cambian la forma e invalidan la shape: como con setRadio, el que llama
    // reconstruye el cuerpo si lo hay.
    void setAltura(float altura);
    int getEje() const { return eje_; }
    void setEje(int eje);
    // Mitad de la caja que la contiene, en ejes locales.
    void mediaCaja(float salida[3]) const;

    std::unique_ptr<btCollisionShape> createCollisionShape() override;
    void dibujarCollider(const float color[4]) override;

protected:
    // Collider base (radio, transforms) y despues un bloque propio con marca
    // y version: altura y eje.
    void serializeComponent(std::ofstream* fileNamePathContentObject) override;
    void deserializeComponent(std::ifstream* fileNamePathContentObject) override;

private:
    float altura_ = 1.0f;
    std::uint8_t eje_ = EjeY;
};
#endif
