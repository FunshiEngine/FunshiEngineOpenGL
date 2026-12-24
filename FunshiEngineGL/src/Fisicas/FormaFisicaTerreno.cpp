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
#include "FormaFisicaTerreno.h"

#include <algorithm>

#include <BulletCollision/CollisionShapes/btHeightfieldTerrainShape.h>
#include <btBulletDynamicsCommon.h>
#include <funshi_assets/TerrenoAsset.h>

namespace fa = funshi::assets;

namespace {

constexpr int kChunkPorDefecto = 64;

constexpr int kPasoMaximo = 16;

bool esHuecoFino(const fa::DatosTerrenoAsset& datos, int cx, int cz) {
    const int celdas = datos.resolucion - 1;
    const std::size_t i = static_cast<std::size_t>(cz) * static_cast<std::size_t>(celdas) +
                          static_cast<std::size_t>(cx);
    return i < datos.holemap.size() && datos.holemap[i] < 128u;
}

// Una celda de la colision (paso x paso celdas finas) es hueco si la mayoria
// de sus celdas finas lo son.
bool esHueco(const fa::DatosTerrenoAsset& datos, int paso, int cx, int cz) {
    if (datos.holemap.empty()) return false;
    if (paso == 1) return esHuecoFino(datos, cx, cz);
    int huecos = 0;
    for (int z = cz * paso; z < (cz + 1) * paso; ++z)
        for (int x = cx * paso; x < (cx + 1) * paso; ++x) huecos += esHuecoFino(datos, x, z) ? 1 : 0;
    return huecos * 2 > paso * paso;
}

int pasoValido(int celdas, int paso) {
    int p = 1;
    while (p * 2 <= std::min(paso, kPasoMaximo) && celdas % (p * 2) == 0) p *= 2;
    return p;
}

}  // namespace

FormaFisicaTerreno::FormaFisicaTerreno() = default;
FormaFisicaTerreno::~FormaFisicaTerreno() = default;

int FormaFisicaTerreno::pasoSimplificado(const fa::DatosTerrenoAsset& datos, float celdaMaxima) {
    const int celdas = datos.resolucion - 1;
    if (celdas < 1) return 1;
    const float celda = std::max(datos.tamanoMundo[0], datos.tamanoMundo[2]) /
                        static_cast<float>(celdas);
    if (!(celda > 0.0f)) return 1;
    int paso = 1;
    while (paso * 2 <= kPasoMaximo && celda * static_cast<float>(paso * 2) <= celdaMaxima + 1e-6f)
        paso *= 2;
    return pasoValido(celdas, paso);
}

std::unique_ptr<btCompoundShape> FormaFisicaTerreno::construir(
    const fa::DatosTerrenoAsset& datos, int tamanoChunk, int paso) {
    bloques_.clear();
    bloquesPorLado_ = 0;
    const int celdasFinas = datos.resolucion - 1;
    const std::size_t vertices = static_cast<std::size_t>(datos.resolucion) *
                                 static_cast<std::size_t>(datos.resolucion);
    if (celdasFinas < 1 || datos.heightmap.size() != vertices) {
        return std::make_unique<btCompoundShape>();
    }
    paso_ = pasoValido(celdasFinas, std::max(1, paso));
    const int celdas = celdasFinas / paso_;
    // El tamano del bloque viene en celdas del terreno: los bloques cubren lo
    // mismo con cualquier paso (solo tienen menos alturas adentro).
    int chunk = tamanoChunk > 0 ? tamanoChunk
                                : (datos.tamanoChunk > 0 ? datos.tamanoChunk : kChunkPorDefecto);
    tamanoChunk_ = std::clamp(std::max(1, chunk / paso_), 1, celdas);
    bloquesPorLado_ = (celdas + tamanoChunk_ - 1) / tamanoChunk_;
    bloques_.resize(static_cast<std::size_t>(bloquesPorLado_) *
                    static_cast<std::size_t>(bloquesPorLado_));

    auto compuesta = std::make_unique<btCompoundShape>(
        true, bloquesPorLado_ * bloquesPorLado_);
    for (int bz = 0; bz < bloquesPorLado_; ++bz) {
        for (int bx = 0; bx < bloquesPorLado_; ++bx) {
            Bloque& bloque = bloques_[static_cast<std::size_t>(bz * bloquesPorLado_ + bx)];
            float origen[3] = {0.0f, 0.0f, 0.0f};
            armarBloque(bloque, datos, bx, bz, origen);
            if (!bloque.forma) continue;
            btTransform t;
            t.setIdentity();
            t.setOrigin(btVector3(origen[0], origen[1], origen[2]));
            compuesta->addChildShape(t, bloque.forma.get());
        }
    }
    return compuesta;
}

void FormaFisicaTerreno::reconstruirRegion(btCompoundShape& compuesta,
                                           const fa::DatosTerrenoAsset& datos, int x0,
                                           int z0, int x1, int z1) {
    if (bloquesPorLado_ == 0) return;
    // Las formas hijas nuevas no heredan la escala que la compuesta ya aplico
    // (la del Transform): se les aplica a mano, igual que a su posicion.
    const btVector3 escala = compuesta.getLocalScaling();
    const int ultimo = bloquesPorLado_ - 1;
    // Una celda del borde de un bloque comparte vertices con el vecino.
    // Las celdas llegan en la grilla del terreno; los bloques, en la de la
    // colision (paso_ celdas finas por celda).
    const int bloqueFino = tamanoChunk_ * paso_;
    const int bxa = std::clamp((std::min(x0, x1) - 1) / bloqueFino, 0, ultimo);
    const int bza = std::clamp((std::min(z0, z1) - 1) / bloqueFino, 0, ultimo);
    const int bxb = std::clamp((std::max(x0, x1) + 1) / bloqueFino, 0, ultimo);
    const int bzb = std::clamp((std::max(z0, z1) + 1) / bloqueFino, 0, ultimo);
    for (int bz = bza; bz <= bzb; ++bz) {
        for (int bx = bxa; bx <= bxb; ++bx) {
            Bloque& bloque = bloques_[static_cast<std::size_t>(bz * bloquesPorLado_ + bx)];
            if (bloque.forma) compuesta.removeChildShape(bloque.forma.get());
            float origen[3] = {0.0f, 0.0f, 0.0f};
            armarBloque(bloque, datos, bx, bz, origen);
            if (!bloque.forma) continue;
            bloque.forma->setLocalScaling(bloque.forma->getLocalScaling() * escala);
            btTransform t;
            t.setIdentity();
            t.setOrigin(btVector3(origen[0], origen[1], origen[2]) * escala);
            compuesta.addChildShape(t, bloque.forma.get());
        }
    }
    compuesta.recalculateLocalAabb();
}

void FormaFisicaTerreno::armarBloque(Bloque& bloque, const fa::DatosTerrenoAsset& datos,
                                     int bx, int bz, float origen[3]) const {
    // La forma vieja se suelta antes que sus buffers.
    bloque.forma.reset();
    bloque.triangulos.reset();
    bloque.alturas.clear();

    const int paso = paso_;
    const int celdas = (datos.resolucion - 1) / paso;
    const float pasoX = datos.tamanoMundo[0] / static_cast<float>(celdas);
    const float pasoZ = datos.tamanoMundo[2] / static_cast<float>(celdas);
    const auto altura = [&](int x, int z) { return datos.alturaMundo(x * paso, z * paso); };
    const int x0 = bx * tamanoChunk_;
    const int z0 = bz * tamanoChunk_;
    const int ancho = std::min(tamanoChunk_, celdas - x0);
    const int largo = std::min(tamanoChunk_, celdas - z0);

    int huecos = 0;
    for (int z = z0; z < z0 + largo; ++z)
        for (int x = x0; x < x0 + ancho; ++x) huecos += esHueco(datos, paso, x, z) ? 1 : 0;

    if (huecos == 0) {
        bloque.alturas.resize(static_cast<std::size_t>((ancho + 1) * (largo + 1)));
        float minimo = 1.0e30f;
        float maximo = -1.0e30f;
        for (int z = 0; z <= largo; ++z) {
            for (int x = 0; x <= ancho; ++x) {
                const float h = altura(x0 + x, z0 + z);
                bloque.alturas[static_cast<std::size_t>(z * (ancho + 1) + x)] = h;
                minimo = std::min(minimo, h);
                maximo = std::max(maximo, h);
            }
        }
        auto forma = std::make_unique<btHeightfieldTerrainShape>(
            ancho + 1, largo + 1, bloque.alturas.data(), btScalar(1), minimo, maximo, 1,
            PHY_FLOAT, false);
        forma->setLocalScaling(btVector3(pasoX, 1.0f, pasoZ));
        bloque.forma = std::move(forma);
        // Bullet centra el heightfield en su caja: el origen del hijo es el
        // centro del bloque.
        origen[0] = (static_cast<float>(x0) + static_cast<float>(ancho) * 0.5f) * pasoX;
        origen[1] = (minimo + maximo) * 0.5f;
        origen[2] = (static_cast<float>(z0) + static_cast<float>(largo) * 0.5f) * pasoZ;
        return;
    }
    if (huecos == ancho * largo) return;  // todo hueco: nada que chocar

    auto triangulos = std::make_unique<btTriangleMesh>(true, false);
    const auto vertice = [&](int x, int z) {
        return btVector3(static_cast<float>(x) * pasoX, altura(x, z),
                         static_cast<float>(z) * pasoZ);
    };
    for (int z = z0; z < z0 + largo; ++z) {
        for (int x = x0; x < x0 + ancho; ++x) {
            if (esHueco(datos, paso, x, z)) continue;
            const btVector3 a = vertice(x, z);
            const btVector3 b = vertice(x + 1, z);
            const btVector3 c = vertice(x, z + 1);
            const btVector3 d = vertice(x + 1, z + 1);
            triangulos->addTriangle(a, c, d);
            triangulos->addTriangle(a, d, b);
        }
    }
    bloque.forma = std::make_unique<btBvhTriangleMeshShape>(triangulos.get(), true);
    bloque.triangulos = std::move(triangulos);
    origen[0] = origen[1] = origen[2] = 0.0f;
}

int FormaFisicaTerreno::bloquesHeightfield() const {
    return static_cast<int>(std::count_if(bloques_.begin(), bloques_.end(), [](const Bloque& b) {
        return b.forma && !b.triangulos;
    }));
}

int FormaFisicaTerreno::bloquesMalla() const {
    return static_cast<int>(std::count_if(bloques_.begin(), bloques_.end(),
                                          [](const Bloque& b) { return b.triangulos != nullptr; }));
}

int FormaFisicaTerreno::bloquesVacios() const {
    return static_cast<int>(std::count_if(bloques_.begin(), bloques_.end(),
                                          [](const Bloque& b) { return !b.forma; }));
}
