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
#ifndef MALLACOLLIDER_H
#define MALLACOLLIDER_H
#include <cstdint>
#include <memory>
#include "Collider.h"

class GameObject;
class btTriangleMesh;
class LineBuilder;

class MallaCollider : public Collider {
private:
    bool concava_ = false;
    std::unique_ptr<btTriangleMesh> mallaTriangulos_;
    // Sube cada vez que se arma la shape: identifica el casco convexo que se
    // dibuja como wireframe.
    std::uint64_t revisionForma_ = 0;
    // Lineas del wireframe del ultimo dibujo. Las del casco se conservan
    // mientras no cambien la shape (revisionLineas_) ni el color del trazo;
    // con 0 en revisionLineas_ se arman de nuevo en el proximo dibujo.
    std::unique_ptr<LineBuilder> lineas_;
    std::uint64_t revisionLineas_ = 0;
    float colorLineas_[4] = {0.0f, 0.0f, 0.0f, 0.0f};

protected:
    void serializeComponent(std::ostream* file) override;
    void deserializeComponent(std::istream* file) override;

public:
    MallaCollider(float radio, Transform* transformOfDadObject,
                  GameObject* owner = nullptr);
    ~MallaCollider() override;

    bool esConcava() const noexcept { return concava_; }
    void setConcava(bool concava);
    bool soloEstatico() const override { return concava_; }

    std::unique_ptr<btCollisionShape> createCollisionShape() override;
    void dibujarCollider(const float color[4]) override;

    // Lineas del wireframe armadas en el ultimo dibujarCollider (nullptr si
    // todavia no se dibujo).
    const LineBuilder* lineasDepuracion() const noexcept { return lineas_.get(); }
};
#endif