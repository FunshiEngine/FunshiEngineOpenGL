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
#include "CascoConvexo.h"

#include <btBulletCollisionCommon.h>
#include <BulletCollision/CollisionShapes/btShapeHull.h>

namespace Fisicas {

std::unique_ptr<btConvexHullShape> crearCascoConvexo(const std::vector<vec3>& vertices,
                                                     bool simplificar) {
    if (vertices.size() < 4) return nullptr;
    auto casco = std::make_unique<btConvexHullShape>();
    for (const vec3& v : vertices) casco->addPoint(btVector3(v.x, v.y, v.z), false);
    casco->recalcLocalAabb();
    // Solo los vertices del casco: misma forma, menos puntos por consulta.
    casco->optimizeConvexHull();
    if (casco->getNumPoints() < 4) {
        // Puntos casi coplanares: el casco exacto se degenera. Se usan los
        // vertices tal cual, como antes.
        casco = std::make_unique<btConvexHullShape>();
        for (const vec3& v : vertices) casco->addPoint(btVector3(v.x, v.y, v.z), false);
        casco->recalcLocalAabb();
        return casco;
    }
    if (!simplificar || casco->getNumPoints() <= kMaxPuntosCasco) return casco;

    // Casco aproximado: los puntos de soporte en las direcciones de muestreo
    // de Bullet (btShapeHull), mas el margen de la shape.
    btShapeHull aproximado(casco.get());
    if (!aproximado.buildHull(casco->getMargin()) || aproximado.numVertices() < 4) return casco;
    auto simple = std::make_unique<btConvexHullShape>(
        reinterpret_cast<const btScalar*>(aproximado.getVertexPointer()),
        aproximado.numVertices(), sizeof(btVector3));
    return simple;
}

}  // namespace Fisicas
