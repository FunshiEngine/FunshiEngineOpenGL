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
#include "CameraComponent.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

#include "../../GameObject.h"
#include "Transform.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

namespace {

constexpr float kPi = 3.14159265358979f;
constexpr float kGradosARadianes = kPi / 180.f;

// Marca y version del bloque binario de la camara. Las escenas previas a la
// proyeccion guardaban los campos directamente, sin cabecera: al leer se
// reconoce esta marca para distinguir el formato nuevo y, si no esta, se
// retrocede el cursor y se interpreta el layout historico (perspectiva).
constexpr std::uint32_t kCameraMagic = 0x43414D32; // "CAM2"
constexpr std::uint32_t kCameraVersion = 2;

// Tope del pitch de la camara (mouse look): sin esto la camara se "da vuelta"
// al mirar hacia arriba/abajo y el vector "left" degenere (m_up fijo y
// m_left ortogonal a dir apuntando casi vertical) y la vista hace cosas raras.
constexpr float kPitchMaxGrados = 89.0f;

// Rota el vector "vec" (0,0,-1) o (0,1,0) segun angulo/eje del Transform;
// mismo helper que usa LightSystem para derivar la direccion de las luces.
void rotarVector(const float* vec, float anguloGrados, const float* eje,
                 float out[3]) {
    out[0] = vec[0]; out[1] = vec[1]; out[2] = vec[2];

    if (anguloGrados == 0.f) return;

    float k[3] = {eje[0], eje[1], eje[2]};
    const float norma = std::sqrt(k[0] * k[0] + k[1] * k[1] + k[2] * k[2]);
    if (norma < 1e-6f) return;

    k[0] /= norma; k[1] /= norma; k[2] /= norma;

    const float radianes = anguloGrados * kGradosARadianes;
    const float c = std::cos(radianes);
    const float s = std::sin(radianes);
    const float dot = vec[0] * k[0] + vec[1] * k[1] + vec[2] * k[2];
    const float cross[3] = {
        k[1] * vec[2] - k[2] * vec[1],
        k[2] * vec[0] - k[0] * vec[2],
        k[0] * vec[1] - k[1] * vec[0]};

    out[0] = vec[0] * c + cross[0] * s + k[0] * dot * (1.f - c);
    out[1] = vec[1] * c + cross[1] * s + k[1] * dot * (1.f - c);
    out[2] = vec[2] * c + cross[2] * s + k[2] * dot * (1.f - c);
}

} // namespace

CameraComponent::CameraComponent() {
    m_dir[0] = 0.f; m_dir[1] = 0.f; m_dir[2] = -1.f;
    m_left[0] = -1.f; m_left[1] = 0.f; m_left[2] = 0.f;
    m_up[0] = 0.f; m_up[1] = 1.f; m_up[2] = 0.f;
}

void CameraComponent::serializeComponent(std::ofstream* file) {
    if (!file || !file->is_open()) return;
    const std::uint32_t magic = kCameraMagic;
    const std::uint32_t version = kCameraVersion;
    file->write(reinterpret_cast<const char*>(&magic), sizeof(magic));
    file->write(reinterpret_cast<const char*>(&version), sizeof(version));
    file->write(reinterpret_cast<const char*>(&fov), sizeof(float));
    file->write(reinterpret_cast<const char*>(&nearPlane), sizeof(float));
    file->write(reinterpret_cast<const char*>(&farPlane), sizeof(float));
    file->write(reinterpret_cast<const char*>(&speed), sizeof(float));
    file->write(reinterpret_cast<const char*>(&pintar), sizeof(bool));
    const std::int32_t proyeccion = static_cast<std::int32_t>(projection);
    file->write(reinterpret_cast<const char*>(&proyeccion), sizeof(proyeccion));
    file->write(reinterpret_cast<const char*>(&orthoSize), sizeof(float));
}

void CameraComponent::deserializeComponent(std::ifstream* file) {
    if (!file || !file->is_open()) return;

    std::uint32_t magic = 0;
    file->read(reinterpret_cast<char*>(&magic), sizeof(magic));

    if (*file && magic == kCameraMagic) {
        std::uint32_t version = 0;
        file->read(reinterpret_cast<char*>(&version), sizeof(version));
        file->read(reinterpret_cast<char*>(&fov), sizeof(float));
        file->read(reinterpret_cast<char*>(&nearPlane), sizeof(float));
        file->read(reinterpret_cast<char*>(&farPlane), sizeof(float));
        file->read(reinterpret_cast<char*>(&speed), sizeof(float));
        file->read(reinterpret_cast<char*>(&pintar), sizeof(bool));
        std::int32_t proyeccion = 0;
        file->read(reinterpret_cast<char*>(&proyeccion), sizeof(proyeccion));
        file->read(reinterpret_cast<char*>(&orthoSize), sizeof(float));
        projection = proyeccion == static_cast<std::int32_t>(
                                      Projection::Orthographic)
                         ? Projection::Orthographic
                         : Projection::Perspective;
        return;
    }

    // Sin marca: bloque historico (fov, near, far, speed, vista previa). Se
    // retrocede lo que se leyo de mas y se completa con los valores por
    // defecto de la proyeccion, que por entonces siempre era perspectiva.
    file->clear();
    file->seekg(-static_cast<std::streamoff>(sizeof(magic)), std::ios::cur);
    file->read(reinterpret_cast<char*>(&fov), sizeof(float));
    file->read(reinterpret_cast<char*>(&nearPlane), sizeof(float));
    file->read(reinterpret_cast<char*>(&farPlane), sizeof(float));
    file->read(reinterpret_cast<char*>(&speed), sizeof(float));
    file->read(reinterpret_cast<char*>(&pintar), sizeof(bool));
    projection = Projection::Perspective;
    orthoSize = 5.0f;
}

void CameraComponent::onLoaded(GameObject& owner) {
    setUp(&owner);
    sincronizarConTransform();
}

Transform* CameraComponent::getLocalTransform() const {
    if (!owner) return nullptr;
    return owner->getComponent<Transform>();
}

void CameraComponent::leerDesdeTransform() {
    Transform* transform = owner ? owner->getGlobalTransform() : nullptr;
    if (!transform) {
        m_pos[0] = 0.f; m_pos[1] = 0.f; m_pos[2] = 0.f;
        m_dir[0] = 0.f; m_dir[1] = 0.f; m_dir[2] = -1.f;
        m_up[0] = 0.f; m_up[1] = 1.f; m_up[2] = 0.f;
        yawX = 0.f; yawY = 0.f;
        m_left[0] = -1.f; m_left[1] = 0.f; m_left[2] = 0.f;
        return;
    }

    const float* t = transform->getTranslatef();
    m_pos[0] = t[0]; m_pos[1] = t[1]; m_pos[2] = t[2];

    const float adelante[3] = {0.f, 0.f, -1.f};
    const float arriba[3] = {0.f, 1.f, 0.f};
    rotarVector(adelante, transform->getRotatef()[0],
                &transform->getRotatef()[1], m_dir);
    rotarVector(arriba, transform->getRotatef()[0],
                &transform->getRotatef()[1], m_up);

    // Reconstruir yaw/pitch desde la direccion actual del Transform para que
    // la navegacion continue donde dejo el gizmo o el inspector. TODO se
    // maneja en GRADOS (el mouse y su tope usan grados); los atan2/asin de
    // abajo salen en radianes y se convierten.
    yawX = std::atan2(m_dir[0], -m_dir[2]) / kGradosARadianes;
    float yDir = m_dir[1] > 1.f ? 1.f : m_dir[1];
    yDir = yDir < -1.f ? -1.f : yDir;
    yawY = std::asin(-yDir) / kGradosARadianes;
    if (yawY > kPitchMaxGrados) yawY = kPitchMaxGrados;
    if (yawY < -kPitchMaxGrados) yawY = -kPitchMaxGrados;

    m_left[0] = m_up[1] * m_dir[2] - m_up[2] * m_dir[1];
    m_left[1] = m_up[2] * m_dir[0] - m_up[0] * m_dir[2];
    m_left[2] = m_up[0] * m_dir[1] - m_up[1] * m_dir[0];
    const float len = std::sqrt(m_left[0] * m_left[0] +
                                m_left[1] * m_left[1] +
                                m_left[2] * m_left[2]);
    if (len > 0.f) {
        m_left[0] /= len; m_left[1] /= len; m_left[2] /= len;
    }
}

// Escribe posicion y orientacion FPS (yaw/pitch) de vuelta al Transform local.
void CameraComponent::escribirATransform() {
    Transform* transform = getLocalTransform();
    if (!transform) return;

    const float* scale = transform->getScalef();
    const float axisY[3] = {0.f, 1.f, 0.f};
    const float axisX[3] = {1.f, 0.f, 0.f};

    // Construir matriz mundo: T(m_pos) * RY(-yawX) * RX(-yawY) * S(scaleLocal)
    glm::mat4 matMundo(1.0f);
    matMundo = glm::translate(matMundo, glm::vec3(m_pos[0], m_pos[1], m_pos[2]));
    matMundo = glm::rotate(matMundo, -yawX * kGradosARadianes,
                           glm::vec3(axisY[0], axisY[1], axisY[2]));
    matMundo = glm::rotate(matMundo, -yawY * kGradosARadianes,
                           glm::vec3(axisX[0], axisX[1], axisX[2]));
    matMundo = glm::scale(matMundo, glm::vec3(scale[0], scale[1], scale[2]));

    glm::mat4 matLocal = matMundo;
    if (owner) {
        Transform* parentGlobal = nullptr;
        GameObject* parentObj = dynamic_cast<GameObject*>(owner->getParentEntity());
        if (parentObj) {
            parentGlobal = parentObj->getGlobalTransform();
        } else {
            Entity* pe = owner->getParentEntity();
            if (pe && pe->getOriginTransform()) {
                parentGlobal = pe->getOriginTransform();
            }
        }
        if (parentGlobal) {
            float parentMatArr[16];
            buildMatrixFromTransform(parentGlobal, parentMatArr);
            bool parentFinito = true;
            for (int i = 0; i < 16; ++i) {
                if (!std::isfinite(parentMatArr[i])) { parentFinito = false; break; }
            }
            if (parentFinito) {
                glm::mat4 mParent = glm::make_mat4(parentMatArr);
                // Skip compensation if parent is effectively identity
                bool isIdentity = true;
                for (int i = 0; i < 4 && isIdentity; ++i) {
                    for (int j = 0; j < 4 && isIdentity; ++j) {
                        float v = parentMatArr[i*4+j];
                        float expect = (i==j) ? 1.0f : 0.0f;
                        if (std::fabs(v - expect) > 1e-5f) isIdentity = false;
                    }
                }
                if (!isIdentity) {
                    glm::mat4 invParent = glm::inverse(mParent);
                    const float* invp = glm::value_ptr(invParent);
                    bool invFinito = true;
                    for (int i = 0; i < 16; ++i) {
                        if (!std::isfinite(invp[i])) { invFinito = false; break; }
                    }
                    if (invFinito) {
                        matLocal = invParent * matMundo;
                    }
                }
            }
        }
    }

    float arr[16];
    const float* ptrLocal = glm::value_ptr(matLocal);
    std::memcpy(arr, ptrLocal, sizeof(float) * 16);
    decomposeMatrixToTransform(arr, transform);
}

void CameraComponent::calculardireccion() {
    const float radX = yawX * kGradosARadianes;
    const float radY = yawY * kGradosARadianes;
    m_dir[0] = std::sin(radX) * std::cos(radY);
    m_dir[1] = -std::sin(radY);
    m_dir[2] = -std::cos(radX) * std::cos(radY);
    float length = std::sqrt(m_dir[0] * m_dir[0] + m_dir[1] * m_dir[1] +
                             m_dir[2] * m_dir[2]);
    if (length > 0.f) {
        m_dir[0] /= length; m_dir[1] /= length; m_dir[2] /= length;
    }
    m_left[0] = m_up[1] * m_dir[2] - m_up[2] * m_dir[1];
    m_left[1] = m_up[2] * m_dir[0] - m_up[0] * m_dir[2];
    m_left[2] = m_up[0] * m_dir[1] - m_up[1] * m_dir[0];
    length = std::sqrt(m_left[0] * m_left[0] + m_left[1] * m_left[1] +
                       m_left[2] * m_left[2]);
    if (length > 0.f) {
        m_left[0] /= length; m_left[1] /= length; m_left[2] /= length;
    }
}

void CameraComponent::move(const float direction[3], float velocity) {
    m_pos[0] += direction[0] * velocity;
    m_pos[1] += direction[1] * velocity;
    m_pos[2] += direction[2] * velocity;
}

void CameraComponent::forward(float dt) {
    leerDesdeTransform(); move(m_dir, speed * dt); escribirATransform();
}
void CameraComponent::back(float dt) {
    leerDesdeTransform(); move(m_dir, -speed * dt); escribirATransform();
}
void CameraComponent::left(float dt) {
    leerDesdeTransform(); move(m_left, speed * dt); escribirATransform();
}
void CameraComponent::right(float dt) {
    leerDesdeTransform(); move(m_left, -speed * dt); escribirATransform();
}
void CameraComponent::up(float dt) {
    leerDesdeTransform(); move(m_up, speed * dt); escribirATransform();
}
void CameraComponent::down(float dt) {
    leerDesdeTransform(); move(m_up, -speed * dt); escribirATransform();
}

void CameraComponent::forwardRight(float dt) {
    leerDesdeTransform();
    const float v = speed * dt;
    m_pos[0] += (m_dir[0] - m_left[0]) * v;
    m_pos[1] += (m_dir[1] - m_left[1]) * v;
    m_pos[2] += (m_dir[2] - m_left[2]) * v;
    escribirATransform();
}
void CameraComponent::forwardLeft(float dt) {
    leerDesdeTransform();
    const float v = speed * dt;
    m_pos[0] += (m_dir[0] + m_left[0]) * v;
    m_pos[1] += (m_dir[1] + m_left[1]) * v;
    m_pos[2] += (m_dir[2] + m_left[2]) * v;
    escribirATransform();
}
void CameraComponent::backRight(float dt) {
    leerDesdeTransform();
    const float v = speed * dt;
    m_pos[0] += (-m_dir[0] - m_left[0]) * v;
    m_pos[1] += (-m_dir[1] - m_left[1]) * v;
    m_pos[2] += (-m_dir[2] - m_left[2]) * v;
    escribirATransform();
}
void CameraComponent::backLeft(float dt) {
    leerDesdeTransform();
    const float v = speed * dt;
    m_pos[0] += (-m_dir[0] + m_left[0]) * v;
    m_pos[1] += (-m_dir[1] + m_left[1]) * v;
    m_pos[2] += (-m_dir[2] + m_left[2]) * v;
    escribirATransform();
}

void CameraComponent::moverDireccion(const float direccion[3], float dt) {
    leerDesdeTransform();
    // direccion = [x: derecho, y: arriba, z: adelante]; "derecho" = -left.
    const float v = speed * dt;
    m_pos[0] += (-m_left[0] * direccion[0] + m_up[0] * direccion[1] +
                 m_dir[0] * direccion[2]) * v;
    m_pos[1] += (-m_left[1] * direccion[0] + m_up[1] * direccion[1] +
                 m_dir[1] * direccion[2]) * v;
    m_pos[2] += (-m_left[2] * direccion[0] + m_up[2] * direccion[1] +
                 m_dir[2] * direccion[2]) * v;
    escribirATransform();
}

void CameraComponent::desplazarPlanoVista(float deltaDerecha, float deltaArriba) {
    leerDesdeTransform();
    m_pos[0] += -m_left[0] * deltaDerecha + m_up[0] * deltaArriba;
    m_pos[1] += -m_left[1] * deltaDerecha + m_up[1] * deltaArriba;
    m_pos[2] += -m_left[2] * deltaDerecha + m_up[2] * deltaArriba;
    escribirATransform();
}

void CameraComponent::updateYaw(float dYawX, float dYawY) {
    leerDesdeTransform();
    yawX += dYawX;
    yawY += dYawY;
    if (yawY > kPitchMaxGrados) yawY = kPitchMaxGrados;
    if (yawY < -kPitchMaxGrados) yawY = -kPitchMaxGrados;
    calculardireccion();
    escribirATransform();
}

float CameraComponent::orbitAround(const float* origen, float radio, float dYawX, float dYawY) {
    leerDesdeTransform();

    // Clamp radio a limites.
    if (radio < radioMin) radio = radioMin;
    if (radio > radioMax) radio = radioMax;

    // Orbita horizontal: solo yawX (rotacion en plano XZ).
    // La altura (Y) se mantiene fija; el radio se pasa como parametro
    // (ajustable con la rueda del mouse durante la orbita).
    yawX += dYawX;
    // yawY NO cambia: orbita puramente horizontal, sin pitch.
    calculardireccion();

    // Direccion horizontal pura (yawY=0) para posicionar en el circulo XZ.
    const float radX = yawX * kGradosARadianes;
    float horizDir[3] = {
        std::sin(radX),
        0.f,
        -std::cos(radX)
    };

    // Nueva posicion en el circulo horizontal (misma Y, radio constante).
    // Usamos origen - horizDir * radio para que la camara mire HACIA el origen.
    m_pos[0] = origen[0] - horizDir[0] * radio;
    // m_pos[1] se mantiene igual (altura fija)
    m_pos[2] = origen[2] - horizDir[2] * radio;

    escribirATransform();
    return radio;
}

void CameraComponent::getViewMatrix(float* outMatrix) const {
    const_cast<CameraComponent*>(this)->leerDesdeTransform();
    glm::vec3 eye(m_pos[0], m_pos[1], m_pos[2]);
    glm::vec3 center(m_pos[0] + m_dir[0], m_pos[1] + m_dir[1],
                     m_pos[2] + m_dir[2]);
    glm::vec3 up(m_up[0], m_up[1], m_up[2]);
    glm::mat4 v = glm::lookAt(eye, center, up);
    const float* ptr = glm::value_ptr(v);
    std::memcpy(outMatrix, ptr, sizeof(float) * 16);
}

void CameraComponent::getProjectionMatrix(float* outMatrix, float aspect) const {
    getProjectionMatrix(outMatrix, aspect, farPlane);
}

void CameraComponent::getProjectionMatrix(float* outMatrix, float aspect,
                                          float limiteFarPlane) const {
    glm::mat4 p(1.0f);
    if (projection == Projection::Orthographic) {
        // La ortografica no converge: el volumen es una caja de media altura
        // orthoSize y media anchura orthoSize*aspect. El limite de far plane
        // (que la perspectiva usa para no recortar el difuminado del piso) no
        // aplica aqui, asi que se ignora.
        const float mediaAltura = orthoSize;
        const float mediaAnchura = orthoSize * aspect;
        p = glm::ortho(-mediaAnchura, mediaAnchura, -mediaAltura, mediaAltura,
                       nearPlane, farPlane);
    } else {
        const float maxFar = std::max(nearPlane + 0.01f, limiteFarPlane);
        const float farEfectivo = std::min(farPlane, maxFar);
        p = glm::perspective(glm::radians(fov), aspect, nearPlane, farEfectivo);
    }
    const float* ptr = glm::value_ptr(p);
    std::memcpy(outMatrix, ptr, sizeof(float) * 16);
}