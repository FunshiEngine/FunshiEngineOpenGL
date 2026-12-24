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
#include "TerrenoCollider.h"

#include <algorithm>

#include <btBulletDynamicsCommon.h>
#include <funshi_assets/TerrenoAsset.h>

#include "../../../Fisicas/FormaFisicaTerreno.h"
#include "../../../Rendering/Lineas/LineBuilder.h"
#include "../../../Rendering/Lineas/LineRenderer.h"
#include "../../GameObject.h"
#include "../Terreno/Terreno.h"

namespace {

constexpr float kAnchoWire = 2.0f;

const Terreno* terrenoDe(GameObject* owner) {
    return owner ? owner->getComponent<Terreno>() : nullptr;
}

}  // namespace

TerrenoCollider::TerrenoCollider(float radio, Transform* transformOfDadObject,
                                 GameObject* owner)
    : Collider(radio, transformOfDadObject, owner),
      forma_(std::make_unique<FormaFisicaTerreno>()) {}

// La compuesta (en la base) se destruye despues que las formas hijas, pero no
// las toca al destruirse.
TerrenoCollider::~TerrenoCollider() = default;

std::unique_ptr<btCollisionShape> TerrenoCollider::createCollisionShape() {
    compuesta_ = nullptr;
    const Terreno* terreno = terrenoDe(owner);
    if (!terreno || !terreno->tieneDatos()) {
        auto vacia = std::make_unique<btCompoundShape>();
        compuesta_ = vacia.get();
        return vacia;
    }
    revisionAlturas_ = terreno->revisionAlturas();
    revisionHuecos_ = terreno->revisionHuecos();
    // La colision no necesita el detalle del dibujo: celdas de hasta 0,5 m.
    const auto& datos = *terreno->datos();
    auto compuesta = forma_->construir(datos, 0, FormaFisicaTerreno::pasoSimplificado(datos));
    compuesta_ = compuesta.get();
    return compuesta;
}

TerrenoCollider::Sincronizacion TerrenoCollider::sincronizar() {
    const Terreno* terreno = terrenoDe(owner);
    if (!terreno || !compuesta_ || !collisionShape) return Sincronizacion::AlDia;
    if (terreno->revisionAlturas() == revisionAlturas_ &&
        terreno->revisionHuecos() == revisionHuecos_)
        return Sincronizacion::AlDia;
    RegionTerreno alturas, huecos;
    if (!terreno->tieneDatos() || forma_->bloquesPorLado() == 0 ||
        !terreno->regionDesde(MapaTerreno::Alturas, revisionAlturas_, alturas) ||
        !terreno->regionDesde(MapaTerreno::Huecos, revisionHuecos_, huecos))
        return Sincronizacion::Completa;
    RegionTerreno region = alturas;
    region.unir(huecos);
    revisionAlturas_ = terreno->revisionAlturas();
    revisionHuecos_ = terreno->revisionHuecos();
    if (region.vacia()) return Sincronizacion::AlDia;
    // Un vertice toca las celdas de los dos lados.
    const int celdas = terreno->resolucion() - 1;
    forma_->reconstruirRegion(*compuesta_, *terreno->datos(),
                              std::clamp(region.x0 - 1, 0, celdas - 1),
                              std::clamp(region.z0 - 1, 0, celdas - 1),
                              std::clamp(region.x1, 0, celdas - 1),
                              std::clamp(region.z1, 0, celdas - 1));
    revisionCajas_ = 0;
    return Sincronizacion::Region;
}

void TerrenoCollider::dibujarCollider(const float color[4]) {
    const Terreno* terreno = terrenoDe(owner);
    if (!terreno || !terreno->tieneDatos()) return;
    const auto* datos = terreno->datos();

    // Una caja por bloque de colision, con la altura minima y maxima del
    // bloque. Se recalculan solo cuando cambian las alturas.
    if (revisionCajas_ != terreno->revisionAlturas()) {
        revisionCajas_ = terreno->revisionAlturas();
        cajas_.clear();
        const int celdas = datos->resolucion - 1;
        // Los bloques reales de la forma (en celdas del terreno); sin forma
        // armada, los que armaria.
        const int paso = forma_->bloquesPorLado() > 0 ? forma_->paso()
                                                      : FormaFisicaTerreno::pasoSimplificado(*datos);
        const int chunkColision = forma_->bloquesPorLado() > 0
                                      ? forma_->tamanoChunk()
                                      : (datos->tamanoChunk > 0 ? datos->tamanoChunk : 64);
        const int chunk = std::clamp(chunkColision * paso, 1, celdas);
        const float pasoX = datos->tamanoMundo[0] / static_cast<float>(celdas);
        const float pasoZ = datos->tamanoMundo[2] / static_cast<float>(celdas);
        for (int z0 = 0; z0 < celdas; z0 += chunk) {
            for (int x0 = 0; x0 < celdas; x0 += chunk) {
                const int x1 = std::min(x0 + chunk, celdas);
                const int z1 = std::min(z0 + chunk, celdas);
                float minimo = 1.0e30f, maximo = -1.0e30f;
                for (int z = z0; z <= z1; ++z)
                    for (int x = x0; x <= x1; ++x) {
                        const float h = datos->alturaMundo(x, z);
                        minimo = std::min(minimo, h);
                        maximo = std::max(maximo, h);
                    }
                CajaBloque caja{};
                caja.centro[0] = (x0 + x1) * 0.5f * pasoX;
                caja.centro[1] = (minimo + maximo) * 0.5f;
                caja.centro[2] = (z0 + z1) * 0.5f * pasoZ;
                caja.semilado[0] = (x1 - x0) * 0.5f * pasoX;
                caja.semilado[1] = std::max((maximo - minimo) * 0.5f, 0.01f);
                caja.semilado[2] = (z1 - z0) * 0.5f * pasoZ;
                cajas_.push_back(caja);
            }
        }
    }

    Transform myT = getGlobalTransform();
    float modelArr[16];
    buildMatrixFromTransform(&myT, modelArr);
    static constexpr float kVerde[4] = {0.0f, 1.0f, 0.0f, 1.0f};
    const float* trazo = color ? color : kVerde;
    LineBuilder builder;
    for (const CajaBloque& caja : cajas_) builder.agregarCaja(caja.centro, caja.semilado, trazo);
    lineRenderer().dibujar(builder, obtenerWireBatch(), modelArr, kAnchoWire);
}
