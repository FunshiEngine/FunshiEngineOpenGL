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

#include <algorithm>
#include <atomic>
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

// Una caja (tramo fusionado de cajas completas o rectangulo recortado) en el
// espacio local del tilemap (1 tile = 1 unidad, fila 0 arriba).
struct Tramo {
    float centroX = 0.0f;
    float centroY = 0.0f;
    float centroZ = 0.0f;
    float mitadX = 0.0f;
    float mitadY = 0.5f;
    float rotacionZRad = 0.0f;
};

// Poligono 2D ya transformado al espacio local del tilemap (extruido en Z).
struct PoligonoLocal {
    float centroZ = 0.0f;
    std::vector<std::pair<float, float>> vertices;
};

struct FormasTilemap {
    std::vector<Tramo> cajas;
    std::vector<PoligonoLocal> poligonos;
};

// Recorre las capas con colision del tilemap y recolecta cajas y poligonos.
FormasTilemap recolectarFormas(const Tilemap& tilemap) {
    FormasTilemap formas;
    if (!tilemap.tilesetValido()) return formas;
    const Tileset& ts = tilemap.getTileset();

    const auto esCajaCompleta = [&ts](std::uint32_t id) {
        return ts.colisionDe(id).tipo == TipoColisionTile::CajaCompleta;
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
        auto aLocal = [&](float lx, float ly, float& ox, float& oy) {
            const float px = lx * sx;
            const float py = ly * sy;
            ox = c->posicion[0] + px * cs - py * sn;
            oy = c->posicion[1] + px * sn + py * cs;
        };

        for (int y = 0; y < c->alto; ++y) {
            int x = 0;
            while (x < c->ancho) {
                const std::uint32_t id =
                    c->tiles[static_cast<std::size_t>(y) * c->ancho + x];
                const ColisionTile col = ts.colisionDe(id);
                if (!col.tieneColision()) {
                    ++x;
                    continue;
                }
                if (col.tipo == TipoColisionTile::CajaCompleta) {
                    const int inicio = x;
                    while (x < c->ancho &&
                           esCajaCompleta(
                               c->tiles[static_cast<std::size_t>(y) * c->ancho + x]))
                        ++x;
                    const int largo = x - inicio;
                    const float lx =
                        static_cast<float>(inicio) + static_cast<float>(largo) * 0.5f;
                    const float ly = -(static_cast<float>(y) + 0.5f);
                    Tramo t;
                    aLocal(lx, ly, t.centroX, t.centroY);
                    t.centroZ = c->posicion[2];
                    t.mitadX = static_cast<float>(largo) * 0.5f * std::fabs(sx);
                    t.mitadY = 0.5f * std::fabs(sy);
                    t.rotacionZRad = rad;
                    formas.cajas.push_back(t);
                    continue;
                }
                if (col.tipo == TipoColisionTile::Rectangulo) {
                    const float lx = static_cast<float>(x) + (col.minX + col.maxX) * 0.5f;
                    const float ly = -(static_cast<float>(y) + (col.minY + col.maxY) * 0.5f);
                    Tramo t;
                    aLocal(lx, ly, t.centroX, t.centroY);
                    t.centroZ = c->posicion[2];
                    t.mitadX = (col.maxX - col.minX) * 0.5f * std::fabs(sx);
                    t.mitadY = (col.maxY - col.minY) * 0.5f * std::fabs(sy);
                    t.rotacionZRad = rad;
                    formas.cajas.push_back(t);
                } else if (col.tipo == TipoColisionTile::Poligono &&
                           col.vertices.size() >= 3) {
                    PoligonoLocal poly;
                    poly.centroZ = c->posicion[2];
                    poly.vertices.reserve(col.vertices.size());
                    for (const PuntoColisionTile& p : col.vertices) {
                        float vx = 0.0f;
                        float vy = 0.0f;
                        aLocal(static_cast<float>(x) + p.x,
                               -(static_cast<float>(y) + p.y), vx, vy);
                        poly.vertices.emplace_back(vx, vy);
                    }
                    formas.poligonos.push_back(std::move(poly));
                }
                ++x;
            }
        }
    }
    return formas;
}
// btCompoundShape no libera sus child shapes al destruirse: esta subclase
// retiene la propiedad de cada btBoxShape / btConvexHullShape para evitar fugas
// cada vez que se reconstruye o destruye el TilemapCollider.
class CompoundTilemapShape final : public btCompoundShape {
public:
    void agregarForma(const btTransform& transformada,
                      std::unique_ptr<btCollisionShape> hija) {
        if (!hija) return;
        addChildShape(transformada, hija.get());
        hijas_.push_back(std::move(hija));
    }

    ~CompoundTilemapShape() override {
        for (int i = getNumChildShapes() - 1; i >= 0; --i) {
            removeChildShapeByIndex(i);
        }
        hijas_.clear();
    }

private:
    std::vector<std::unique_ptr<btCollisionShape>> hijas_;
};

} // namespace

namespace {
// Collider no se puede copiar ni mover (tiene unique_ptr y destructor propio),
// asi que el constructor y el destructor son los unicos puntos de alta y baja.
std::atomic<int> g_tilemapCollidersVivos{0};
} // namespace

TilemapCollider::TilemapCollider(float radio, Transform* transformOfDadObject,
                                 GameObject* owner)
    : Collider(radio, transformOfDadObject, owner) {
    g_tilemapCollidersVivos.fetch_add(1, std::memory_order_relaxed);
}

TilemapCollider::~TilemapCollider() {
    g_tilemapCollidersVivos.fetch_sub(1, std::memory_order_relaxed);
}

int TilemapCollider::instanciasVivas() noexcept {
    return g_tilemapCollidersVivos.load(std::memory_order_relaxed);
}

bool TilemapCollider::sincronizar() {
    const Tilemap* tilemap = owner ? owner->getComponent<Tilemap>() : nullptr;
    const std::uint64_t rev = tilemap ? tilemap->revision() : 0;
    if (rev == ultimaRevision_) return false;
    invalidateCollisionShape();
    ultimaRevision_ = rev;
    return true;
}

std::unique_ptr<btCollisionShape> TilemapCollider::createCollisionShape() {
    auto compound = std::make_unique<CompoundTilemapShape>();

    Tilemap* tilemap = owner ? owner->getComponent<Tilemap>() : nullptr;
    if (tilemap) {
        ultimaRevision_ = tilemap->revision();
        const FormasTilemap formas = recolectarFormas(*tilemap);
        for (const Tramo& tramo : formas.cajas) {
            auto caja = std::make_unique<btBoxShape>(
                btVector3(tramo.mitadX, tramo.mitadY, kMediaProfundidad));
            btTransform transformada;
            transformada.setIdentity();
            transformada.setOrigin(
                btVector3(tramo.centroX, tramo.centroY, tramo.centroZ));
            if (std::fabs(tramo.rotacionZRad) > 1e-6f) {
                transformada.setRotation(
                    btQuaternion(btVector3(0.0f, 0.0f, 1.0f), tramo.rotacionZRad));
            }
            compound->agregarForma(transformada, std::move(caja));
        }
        for (const PoligonoLocal& poly : formas.poligonos) {
            auto hull = std::make_unique<btConvexHullShape>();
            for (const auto& v : poly.vertices) {
                hull->addPoint(
                    btVector3(v.first, v.second, poly.centroZ - kMediaProfundidad),
                    false);
                hull->addPoint(
                    btVector3(v.first, v.second, poly.centroZ + kMediaProfundidad),
                    false);
            }
            hull->recalcLocalAabb();
            btTransform identidad;
            identidad.setIdentity();
            compound->agregarForma(identidad, std::move(hull));
        }
    }
    return compound;
}

namespace {

// Wireframe de las formas de colision del tilemap (cajas y poligonos
// extruidos en Z), en el espacio local del tilemap.
void armarLineasFormas(const Tilemap& tilemap, const float trazo[4],
                       LineBuilder& builder) {
    builder.limpiar();
    static constexpr int kAristasCaja[12][2] = {
        {0, 1}, {1, 2}, {2, 3}, {3, 0},
        {4, 5}, {5, 6}, {6, 7}, {7, 4},
        {0, 4}, {1, 5}, {2, 6}, {3, 7},
    };
    const FormasTilemap formas = recolectarFormas(tilemap);
    for (const Tramo& t : formas.cajas) {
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
    for (const PoligonoLocal& poly : formas.poligonos) {
        const int n = static_cast<int>(poly.vertices.size());
        if (n < 3) continue;
        std::vector<float> verts(static_cast<std::size_t>(n) * 2 * 3, 0.0f);
        std::vector<int> aristas;
        aristas.reserve(static_cast<std::size_t>(n) * 6);
        for (int i = 0; i < n; ++i) {
            const float vx = poly.vertices[static_cast<std::size_t>(i)].first;
            const float vy = poly.vertices[static_cast<std::size_t>(i)].second;
            verts[static_cast<std::size_t>(i) * 3 + 0] = vx;
            verts[static_cast<std::size_t>(i) * 3 + 1] = vy;
            verts[static_cast<std::size_t>(i) * 3 + 2] = poly.centroZ - kMediaProfundidad;
            verts[static_cast<std::size_t>(i + n) * 3 + 0] = vx;
            verts[static_cast<std::size_t>(i + n) * 3 + 1] = vy;
            verts[static_cast<std::size_t>(i + n) * 3 + 2] = poly.centroZ + kMediaProfundidad;
            const int sig = (i + 1) % n;
            aristas.push_back(i);
            aristas.push_back(sig);
            aristas.push_back(i + n);
            aristas.push_back(sig + n);
            aristas.push_back(i);
            aristas.push_back(i + n);
        }
        builder.agregarAristas(verts.data(), n * 2, aristas.data(), n * 3, trazo);
    }
}

} // namespace

void TilemapCollider::dibujarCollider(const float color[4]) {
    if (!owner) return;
    const Tilemap* tilemap = owner->getComponent<Tilemap>();
    if (!tilemap) return;

    Transform myT = getGlobalTransform();
    float modelArr[16];
    buildMatrixFromTransform(&myT, modelArr);

    static constexpr float kVerde[4] = {0.0f, 1.0f, 0.0f, 1.0f};
    const float* trazo = color ? color : kVerde;
    if (!lineas_) lineas_ = std::make_unique<LineBuilder>();
    // Las formas solo cambian con la revision del Tilemap (la misma clave que
    // usa sincronizar): con el mismo Tilemap, la misma revision y el mismo
    // color, las lineas del dibujo anterior valen.
    const bool vigentes = tilemapLineas_ == tilemap->idInstancia() &&
                          revisionLineas_ == tilemap->revision() &&
                          std::equal(trazo, trazo + 4, colorLineas_);
    if (!vigentes) {
        armarLineasFormas(*tilemap, trazo, *lineas_);
        tilemapLineas_ = tilemap->idInstancia();
        revisionLineas_ = tilemap->revision();
        std::copy(trazo, trazo + 4, colorLineas_);
    }
    lineRenderer().dibujar(*lineas_, obtenerWireBatch(), modelArr, kAnchoWire);
}
