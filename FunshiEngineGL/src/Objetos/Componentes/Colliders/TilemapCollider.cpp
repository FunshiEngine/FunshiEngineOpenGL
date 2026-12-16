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
#include "TilemapCollider.h"

#include <cmath>
#include <vector>

#include <btBulletDynamicsCommon.h>

#include "../../../Rendering/Lineas/LineBuilder.h"
#include "../../../Rendering/Lineas/LineRenderer.h"
#include "../../GameObject.h"
#include "../Juego2D/Tilemap.h"

namespace {
// Ancho del wireframe del collider en pixeles (mismo criterio que los demas
// colliders).
constexpr float kAnchoWire = 2.0f;
// Media profundidad (Z) de las cajas: el tilemap es 2D, las cajas son finas.
constexpr float kMediaProfundidad = 0.5f;

// Un tramo horizontal de tiles solidos, en el espacio local del tilemap
// (1 tile = 1 unidad, fila 0 arriba). Se fusionan celdas contiguas para reducir
// el numero de cajas de la shape compuesta.
struct Tramo {
    float centroX = 0.0f;
    float centroY = 0.0f;
    float centroZ = 0.0f;
    float mitadX = 0.0f;
    float mitadY = 0.5f;
    float rotacionZRad = 0.0f;
};

// Recorre las capas con colision del tilemap y devuelve sus tramos solidos.
std::vector<Tramo> recolectarTramos(const Tilemap& tilemap) {
    std::vector<Tramo> tramos;
    if (!tilemap.tilesetValido()) return tramos;
    const Tileset& ts = tilemap.getTileset();

    const auto esSolido = [&ts](std::uint32_t id) {
        return ts.esSolido(id);
    };
    constexpr float kGradosARad = 3.14159265358979323846f / 180.0f;

    for (int capa = 0; capa < tilemap.cantidadCapas(); ++capa) {
        const CapaTilemap* c = tilemap.capa(capa);
        if (!c || !c->colision) continue;
        const float rad = c->rotacionZ * kGradosARad;
        const float cs = std::cos(rad);
        const float sn = std::sin(rad);
        const float sx = c->escala[0];
        const float sy = c->escala[1];
        for (int y = 0; y < c->alto; ++y) {
            int x = 0;
            while (x < c->ancho) {
                const std::uint32_t id =
                    c->tiles[static_cast<std::size_t>(y) * c->ancho + x];
                if (!esSolido(id)) {
                    ++x;
                    continue;
                }
                const int inicio = x;
                while (x < c->ancho &&
                       esSolido(c->tiles[static_cast<std::size_t>(y) * c->ancho +
                                         x]))
                    ++x;
                const int largo = x - inicio;
                const float lx = (static_cast<float>(inicio) +
                                  static_cast<float>(largo) * 0.5f) * sx;
                const float ly = -(static_cast<float>(y) + 0.5f) * sy;
                Tramo t;
                t.centroX = c->posicion[0] + lx * cs - ly * sn;
                t.centroY = c->posicion[1] + lx * sn + ly * cs;
                t.centroZ = c->posicion[2];
                t.mitadX = static_cast<float>(largo) * 0.5f * std::fabs(sx);
                t.mitadY = 0.5f * std::fabs(sy);
                t.rotacionZRad = rad;
                tramos.push_back(t);
            }
        }
    }
    return tramos;
}
} // namespace

TilemapCollider::TilemapCollider(float radio, Transform* transformOfDadObject,
                                 GameObject* owner)
    : Collider(radio, transformOfDadObject, owner) {}

std::unique_ptr<btCollisionShape> TilemapCollider::createCollisionShape() {
    auto* compound = new btCompoundShape();

    Tilemap* tilemap = owner ? owner->getComponent<Tilemap>() : nullptr;
    if (tilemap) {
        for (const Tramo& tramo : recolectarTramos(*tilemap)) {
            auto* caja = new btBoxShape(
                btVector3(tramo.mitadX, tramo.mitadY, kMediaProfundidad));
            btTransform transformada;
            transformada.setIdentity();
            transformada.setOrigin(
                btVector3(tramo.centroX, tramo.centroY, tramo.centroZ));
            if (std::fabs(tramo.rotacionZRad) > 1e-6f) {
                transformada.setRotation(
                    btQuaternion(btVector3(0.0f, 0.0f, 1.0f), tramo.rotacionZRad));
            }
            compound->addChildShape(transformada, caja);
        }
    }
    return std::unique_ptr<btCollisionShape>(compound);
}

void TilemapCollider::dibujarCollider(const float color[4]) {
    if (!owner) return;
    const Tilemap* tilemap = owner->getComponent<Tilemap>();
    if (!tilemap) return;

    Transform myT = getGlobalTransform();
    float modelArr[16];
    buildMatrixFromTransform(&myT, modelArr);

    static constexpr float kVerde[4] = {0.0f, 1.0f, 0.0f, 1.0f};
    const float* trazo = color ? color : kVerde;
    LineBuilder builder;
    static constexpr int kAristasCaja[12][2] = {
        {0, 1}, {1, 2}, {2, 3}, {3, 0},
        {4, 5}, {5, 6}, {6, 7}, {7, 4},
        {0, 4}, {1, 5}, {2, 6}, {3, 7},
    };
    for (const Tramo& t : recolectarTramos(*tilemap)) {
        const float cs = std::cos(t.rotacionZRad);
        const float sn = std::sin(t.rotacionZRad);
        const float corners[4][2] = {
            {-t.mitadX, -t.mitadY},
            { t.mitadX, -t.mitadY},
            { t.mitadX,  t.mitadY},
            {-t.mitadX,  t.mitadY},
        };
        float v[8][3];
        for (int i = 0; i < 4; ++i) {
            const float rx = t.centroX + corners[i][0] * cs - corners[i][1] * sn;
            const float ry = t.centroY + corners[i][0] * sn + corners[i][1] * cs;
            v[i][0] = rx;
            v[i][1] = ry;
            v[i][2] = t.centroZ - kMediaProfundidad;
            v[i + 4][0] = rx;
            v[i + 4][1] = ry;
            v[i + 4][2] = t.centroZ + kMediaProfundidad;
        }
        builder.agregarAristas(&v[0][0], 8, &kAristasCaja[0][0], 12, trazo);
    }
    lineRenderer().dibujar(builder, obtenerWireBatch(), modelArr, kAnchoWire);
}
