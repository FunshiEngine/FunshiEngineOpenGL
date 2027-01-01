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
#include "Transform.h"

#include "../../../Scenes/Serializacion/AdaptadorFlujo.h"
#include "funshi/escena/Componentes.h"

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <ios>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/matrix_decompose.hpp>
#include <glm/gtc/type_ptr.hpp>


namespace {

// Contador de revisiones de todos los Transform del proceso. Es atomico
// porque hay Transforms fuera de la escena que se escriben en otros hilos
// (exportacion, tareas en segundo plano).
std::atomic<std::uint64_t> contadorRevisiones{0};

// true si los n floats de a y b difieren en algun bit.
bool difieren(const float* a, const float* b, std::size_t n) {
    return std::memcmp(a, b, n * sizeof(float)) != 0;
}

}  // namespace

void Transform::marcarCambio() noexcept {
    revision_ = contadorRevisiones.fetch_add(1, std::memory_order_relaxed) + 1;
}

std::uint64_t Transform::revisionGlobal() noexcept {
    return contadorRevisiones.load(std::memory_order_relaxed);
}

Transform::Transform() {
    // Inicializar arrays auxiliares
    for (int i = 0; i < 3; i++) {
        arrTranslatef[i] = objectTranslatef[i];
        arrScalef[i] = objectScalef[i];
    }
    for (int i = 0; i < 4; i++) {
        arrRotatef[i] = objectRotatef[i];
    }
}

void Transform::serializeComponent(std::ostream* fileNamePathContentObject) {
    funshi::escena::Escritor out;
    funshi::escena::escribirTransform(out, aDatosEscena());
    AdaptadorFlujo::escribir(fileNamePathContentObject, out);
}

void Transform::deserializeComponent(std::istream* fileNamePathContentObject) {
    // Formato nuevo (marca "TRF2" + datos + childsFreeze) y viejo (sin marca)
    // los resuelve el codec de FunshiEngineSceneSerialization.
    funshi::escena::Transform datos;
    AdaptadorFlujo::leer(fileNamePathContentObject, [&datos](funshi::escena::Lector& in) {
        datos = funshi::escena::leerTransform(in);
    });
    desdeDatosEscena(datos);
}

funshi::escena::Transform Transform::aDatosEscena() const {
    funshi::escena::Transform datos;
    for (int i = 0; i < 3; i++) {
        datos.posicion[i] = objectTranslatef[i];
        datos.escala[i] = objectScalef[i];
    }
    for (int i = 0; i < 4; i++) datos.rotacion[i] = objectRotatef[i];
    datos.congelarHijos = childsFreeze;
    return datos;
}

void Transform::desdeDatosEscena(const funshi::escena::Transform& datos) {
    const bool cambia = difieren(objectTranslatef, datos.posicion, 3) ||
                        difieren(objectScalef, datos.escala, 3) ||
                        difieren(objectRotatef, datos.rotacion, 4);
    for (int i = 0; i < 3; i++) {
        objectTranslatef[i] = datos.posicion[i];
        objectScalef[i] = datos.escala[i];
    }
    for (int i = 0; i < 4; i++) objectRotatef[i] = datos.rotacion[i];
    childsFreeze = datos.congelarHijos;

    // Actualizar los arrays auxiliares
    for (int i = 0; i < 3; i++) {
        arrTranslatef[i] = objectTranslatef[i];
        arrScalef[i] = objectScalef[i];
    }
    for (int i = 0; i < 4; i++) {
        arrRotatef[i] = objectRotatef[i];
    }
    if (cambia) marcarCambio();
}

void Transform::setTranslatef(float x, float y, float z) {
    const float nuevo[3] = {x, y, z};
    const bool cambia = difieren(objectTranslatef, nuevo, 3);
    objectTranslatef[0] = x;
    objectTranslatef[1] = y;
    objectTranslatef[2] = z;

    // Actualizar el array auxiliar
    for (int i = 0; i < 3; i++) {
        arrTranslatef[i] = objectTranslatef[i];
    }
    if (cambia) marcarCambio();
}

void Transform::setRotatef(float angle, float x, float y, float z) {
    const float nuevo[4] = {angle, x, y, z};
    const bool cambia = difieren(objectRotatef, nuevo, 4);
    objectRotatef[0] = angle;
    objectRotatef[1] = x;
    objectRotatef[2] = y;
    objectRotatef[3] = z;

    // Actualizar el array auxiliar
    for (int i = 0; i < 4; i++) {
        arrRotatef[i] = objectRotatef[i];
    }
    if (cambia) marcarCambio();
}

void Transform::setScalef(float x, float y, float z) {
    const float nuevo[3] = {x, y, z};
    const bool cambia = difieren(objectScalef, nuevo, 3);
    objectScalef[0] = x;
    objectScalef[1] = y;
    objectScalef[2] = z;

    // Actualizar el array auxiliar
    for (int i = 0; i < 3; i++) {
        arrScalef[i] = objectScalef[i];
    }
    if (cambia) marcarCambio();
}

void buildMatrixFromTransform(const Transform* t, float outMatrix[16]) {
    glm::mat4 mat(1.0f);
    mat = glm::translate(
        mat, glm::vec3(t->getTranslatef()[0], t->getTranslatef()[1],
                       t->getTranslatef()[2]));

    float angle = t->getRotatef()[0];
    glm::vec3 axis(t->getRotatef()[1], t->getRotatef()[2], t->getRotatef()[3]);
    if (glm::length(axis) > 0.0001f)
        mat = glm::rotate(mat, glm::radians(angle), glm::normalize(axis));

    mat = glm::scale(
        mat, glm::vec3(t->getScalef()[0], t->getScalef()[1], t->getScalef()[2]));

    const float* ptr = glm::value_ptr(mat);
    for (int i = 0; i < 16; i++) outMatrix[i] = ptr[i];
}

void decomposeMatrixToTransform(float inMatrix[16], Transform* t) {
    glm::mat4 mat = glm::make_mat4(inMatrix);

    // Defensa contra NaN/Inf: si la matriz de entrada tiene valores no
    // finitos (p.ej. por glm::inverse de un padre singular, o un drag del
    // gizmo sobre datos corruptos), glm::decompose los propaga y el objeto
    // queda en -nan -> desaparece de la escena. Ante eso se ABORTA sin tocar
    // el transform (se conserva el valor anterior en vez de corromperlo).
    const float* M = inMatrix;
    for (int i = 0; i < 16; ++i) {
        if (!std::isfinite(M[i])) return;
    }

    // Caso degenerado (escala colapsada a 0 en al menos un eje): glm::decompose
    // divide por la norma de cada columna y devuelve NaN, lo que antes abortaba
    // dejando el cache global congelado en valores viejos. Aca se extraen
    // traslacion y longitudes de columna de forma segura y finita.
    const float colX = glm::length(glm::vec3(mat[0]));
    const float colY = glm::length(glm::vec3(mat[1]));
    const float colZ = glm::length(glm::vec3(mat[2]));
    if (colX < 1e-6f || colY < 1e-6f || colZ < 1e-6f) {
        t->setTranslatef(mat[3][0], mat[3][1], mat[3][2]);
        t->setRotatef(0.0f, 0.0f, 1.0f, 0.0f);
        t->setScalef(colX < 1e-6f ? 0.0f : colX,
                     colY < 1e-6f ? 0.0f : colY,
                     colZ < 1e-6f ? 0.0f : colZ);
        return;
    }

    glm::vec3 scale;
    glm::quat rotation;
    glm::vec3 translation;
    glm::vec3 skew;
    glm::vec4 perspective;

    glm::decompose(mat, scale, rotation, translation, skew, perspective);

    // Cualquier componente no finito en el resultado: abortar sin tocar.
    if (!std::isfinite(translation.x) || !std::isfinite(translation.y) ||
        !std::isfinite(translation.z) || !std::isfinite(scale.x) ||
        !std::isfinite(scale.y) || !std::isfinite(scale.z))
        return;

    t->setTranslatef(translation.x, translation.y, translation.z);

    rotation = glm::normalize(rotation);
    float angle = glm::degrees(glm::angle(rotation));
    glm::vec3 axis = glm::axis(rotation);
    if (std::isnan(angle) || !std::isfinite(angle) ||
        glm::length(axis) < 0.0001f || !std::isfinite(axis.x) ||
        !std::isfinite(axis.y) || !std::isfinite(axis.z)) {
        angle = 0.0f;
        axis = glm::vec3(0, 1, 0);
    }
    t->setRotatef(angle, axis.x, axis.y, axis.z);

    // No se admite escala no finita: 0 (ejes aplanados) y NaN/Inf corrompen
    // toda la cadena de matrices posterior.
    if (std::isfinite(scale.x) && std::isfinite(scale.y) &&
        std::isfinite(scale.z))
        t->setScalef(scale.x, scale.y, scale.z);
}