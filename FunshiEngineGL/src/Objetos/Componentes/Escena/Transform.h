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
#ifndef TRANSFORM_H
#define TRANSFORM_H

#include <cstdint>

#include "../Nucleo/Component.h"

// Solo se declara: Transform.h lo incluyen targets que no enlazan la
// biblioteca (scripts-tests y otros), asi que el encabezado de
// FunshiEngineSceneSerialization se incluye en Transform.cpp.
namespace funshi::escena {
struct Transform;
}

// Las funciones libres de matrices se declaran aqui y se definen en
// Transform.cpp (evitan exponer glm en el header).
void buildMatrixFromTransform(const class Transform* t, float outMatrix[16]);
void decomposeMatrixToTransform(float inMatrix[16], class Transform* t);

// Posicion, rotacion (angulo en grados + eje) y escala locales de un objeto.
// Solo se escriben con los setters o con la lectura del binario; los getters
// devuelven arreglos de solo lectura.
class Transform : public Component {
private:
    float objectTranslatef[3] = { 0.0f, 0.0f, 0.0f };
    float objectScalef[3] = { 1.0f, 1.0f, 1.0f };
    float objectRotatef[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    float arrTranslatef[3], arrScalef[3], arrRotatef[4];
    // Revision de la posicion, la rotacion y la escala (ver getRevision).
    std::uint64_t revision_ = 0;

    // Toma una revision nueva del contador global.
    void marcarCambio() noexcept;

    void serializeComponent(std::ostream* fileNamePathContentObject) override;
    void deserializeComponent(std::istream* fileNamePathContentObject) override;

    // Conversion con el Transform de FunshiEngineSceneSerialization.
    funshi::escena::Transform aDatosEscena() const;
    void desdeDatosEscena(const funshi::escena::Transform& datos);

public:
    Transform();

    bool childsFreeze = false;

    // Gizmo "activo/dormido" (solo editor, NO se serializa: cambia el formato
    // binario de las escenas guardadas). true = el gizmo edita este transform
    // cuando corresponde (objeto seleccionado u offset de collider habilitado);
    // false = el gizmo se duerme y no aparece para este transform.
    bool gizmoHabilitado = true;

    void setTranslatef(float x, float y, float z);
    void setRotatef(float angle, float x, float y, float z);
    void setScalef(float x, float y, float z);

    const float* getTranslatef() const { return arrTranslatef; }
    const float* getScalef() const { return arrScalef; }
    const float* getRotatef() const { return arrRotatef; }

    // Revision de la posicion, la rotacion y la escala. Cada setter o lectura
    // del binario que cambia algun valor (comparado bit a bit) toma un numero
    // nuevo de un contador global del proceso, asi que dos Transforms con la
    // misma revision tienen los mismos valores (la copia de un Transform
    // copia su revision). 0 es un Transform con los valores por defecto que
    // nunca cambio. Escribir los mismos valores no cambia la revision.
    std::uint64_t getRevision() const noexcept { return revision_; }

    // Ultima revision entregada por el contador global: cambia cada vez que
    // cambia cualquier Transform del proceso.
    static std::uint64_t revisionGlobal() noexcept;

};
#endif