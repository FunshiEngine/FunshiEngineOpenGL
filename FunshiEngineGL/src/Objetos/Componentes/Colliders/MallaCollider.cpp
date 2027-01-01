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
#include "MallaCollider.h"

#include <algorithm>
#include <cstring>
#include <vector>
#include <btBulletDynamicsCommon.h>

#include "TiposShapeBullet.h"
#include "../../../Assets/Mallas/Mesh.h"
#include "../../../Configuracion/ConfigRendimiento.h"
#include "../../../Fisicas/CascoConvexo.h"
#include "../../../Objetos/GameObject.h"
#include "../Render/Model.h"
#include "../../../Rendering/Lineas/LineBuilder.h"
#include "../../../Rendering/Lineas/LineRenderer.h"

namespace {
// Ancho del wireframe del collider en pixeles (2 px: se ve al-redondeado sin
// tapar la geometria).
constexpr float kAnchoWire = 2.0f;
const char kMallaColliderMagicV2[4] = {'F', 'M', 'C', '2'};
} // namespace

MallaCollider::MallaCollider(float radio, Transform* transformOfDadObject,
                             GameObject* owner)
    : Collider(radio, transformOfDadObject, owner) {}

MallaCollider::~MallaCollider() {
    // btBvhTriangleMeshShape referencia a mallaTriangulos_: soltar la shape
    // ANTES de destruir la malla de triangulos.
    collisionShape.reset();
    mallaTriangulos_.reset();
}

void MallaCollider::setConcava(bool concava) {
    if (concava_ == concava) return;
    concava_ = concava;
    collisionShape.reset();
    mallaTriangulos_.reset();
}

void MallaCollider::serializeComponent(std::ostream* file) {
    if (!flujoSalidaValido(file)) return;
    // Retrocompatible byte a byte: solo se escribe cabecera FMC2 cuando la
    // malla es concava; las escenas existentes (convexas) conservan el formato
    // historico de Collider::serializeComponent.
    if (concava_) {
        file->write(kMallaColliderMagicV2, sizeof(kMallaColliderMagicV2));
        file->write(reinterpret_cast<const char*>(&concava_), sizeof(concava_));
    }
    Collider::serializeComponent(file);
}

void MallaCollider::deserializeComponent(std::istream* file) {
    if (!flujoEntradaValido(file)) return;
    concava_ = false;
    const std::streampos inicio = file->tellg();
    char magic[4] = {};
    file->read(magic, sizeof(magic));
    const bool esV2 =
        file->gcount() == static_cast<std::streamsize>(sizeof(magic)) &&
        std::memcmp(magic, kMallaColliderMagicV2, sizeof(kMallaColliderMagicV2)) == 0;
    if (esV2) {
        bool concavaLeida = false;
        file->read(reinterpret_cast<char*>(&concavaLeida), sizeof(concavaLeida));
        if (*file) concava_ = concavaLeida;
    } else {
        file->clear();
        file->seekg(inicio);
    }
    Collider::deserializeComponent(file);
    collisionShape.reset();
    mallaTriangulos_.reset();
}

std::unique_ptr<btCollisionShape> MallaCollider::createCollisionShape() {
    ++revisionForma_;
    collisionShape.reset();
    mallaTriangulos_.reset();

    if (!owner) return nullptr;
    auto* modelo = owner->getComponent<Model>();
    if (!modelo) return nullptr;

    if (concava_) {
        const Mesh* mesh = modelo->getMesh();
        if (!mesh || mesh->vertices.empty()) return nullptr;

        auto triMesh = std::make_unique<btTriangleMesh>();
        const auto& verts = mesh->vertices;
        auto agregarTriangulo = [&](const vec3& a, const vec3& b, const vec3& c) {
            const btVector3 v0(a.x, a.y, a.z);
            const btVector3 v1(b.x, b.y, b.z);
            const btVector3 v2(c.x, c.y, c.z);
            if ((v1 - v0).cross(v2 - v0).length2() <= btScalar(1e-10)) return;
            triMesh->addTriangle(v0, v1, v2, false);
        };

        if (mesh->indices.size() >= 3) {
            for (std::size_t i = 0; i + 2 < mesh->indices.size(); i += 3) {
                const unsigned int i0 = mesh->indices[i];
                const unsigned int i1 = mesh->indices[i + 1];
                const unsigned int i2 = mesh->indices[i + 2];
                if (i0 < verts.size() && i1 < verts.size() && i2 < verts.size()) {
                    agregarTriangulo(verts[i0], verts[i1], verts[i2]);
                }
            }
        } else if (verts.size() >= 3) {
            for (std::size_t i = 0; i + 2 < verts.size(); i += 3) {
                agregarTriangulo(verts[i], verts[i + 1], verts[i + 2]);
            }
        }

        if (triMesh->getNumTriangles() == 0) return nullptr;
        mallaTriangulos_ = std::move(triMesh);
        return std::make_unique<btBvhTriangleMeshShape>(
            mallaTriangulos_.get(), /*useQuantizedAabbCompression=*/true,
            /*buildBvh=*/true);
    }

    // Casco convexo de los vertices del modelo. Sin malla cargada se cae a la
    // shape de respaldo. Con fisica.cascoSimplificado, un casco de muchos
    // vertices se aproxima con pocas caras.
    return Fisicas::crearCascoConvexo(modelo->getVertices(),
                                      ConfigRendimiento::actual().fisica.cascoSimplificado);
}

void MallaCollider::dibujarCollider(const float color[4]) {
    Transform globalT = getGlobalTransform();
    float modelArr[16];
    buildMatrixFromTransform(&globalT, modelArr);

    static constexpr float kVerde[4] = {0.0f, 1.0f, 0.0f, 1.0f};
    const float* trazo = color ? color : kVerde;

    if (!lineas_) lineas_ = std::make_unique<LineBuilder>();

    // Dibujo el hull real (bordes del convex hull) en vez de la caja
    // aproximada. getCollisionShape() construye la shape de forma lazy si
    // todavia no existe; es lo que permite ver el hull apenas se crea el
    // collider, sin esperar a que la fisica lo genere.
    btConvexHullShape* hull =
        TiposShapeBullet::comoCascoConvexo(getCollisionShape());
    if (hull && hull->getNumPoints() > 0) {
        // Los puntos del casco solo cambian cuando se rehace la shape: con la
        // misma shape y el mismo color, las lineas del dibujo anterior valen.
        const bool vigentes = revisionLineas_ == revisionForma_ &&
                              std::equal(trazo, trazo + 4, colorLineas_);
        if (!vigentes) {
            const btVector3* points = hull->getUnscaledPoints();
            const int numPoints = hull->getNumPoints();
            // Puntos del hull, en coordenadas locales, para la polilinea cerrada.
            std::vector<float> anillo(static_cast<size_t>(numPoints) * 3);
            for (int i = 0; i < numPoints; ++i) {
                anillo[3 * i + 0] = points[i].x();
                anillo[3 * i + 1] = points[i].y();
                anillo[3 * i + 2] = points[i].z();
            }
            lineas_->limpiar();
            lineas_->agregarPolilinea(anillo.data(),
                                      static_cast<std::size_t>(numPoints), true,
                                      trazo);
            revisionLineas_ = revisionForma_;
            std::copy(trazo, trazo + 4, colorLineas_);
        }
    } else {
        // La caja depende del modelo y del radio: se arma en cada dibujo.
        revisionLineas_ = 0;
        lineas_->limpiar();
        vec3 bmin{0.0f, 0.0f, 0.0f}, bmax{0.0f, 0.0f, 0.0f};
        auto* modelo = owner ? owner->getComponent<Model>() : nullptr;
        if (modelo && modelo->getBoundingBox(bmin, bmax)) {
            const float centro[3] = {(bmin.x + bmax.x) * 0.5f,
                                     (bmin.y + bmax.y) * 0.5f,
                                     (bmin.z + bmax.z) * 0.5f};
            const float semilado[3] = {(bmax.x - bmin.x) * 0.5f,
                                       (bmax.y - bmin.y) * 0.5f,
                                       (bmax.z - bmin.z) * 0.5f};
            lineas_->agregarCaja(centro, semilado, trazo);
        } else {
            // Respaldo grafico: caja envolvente rapida al radio.
            const float origen[3] = {0.0f, 0.0f, 0.0f};
            const float semilado[3] = {getRadio(), getRadio(), getRadio()};
            lineas_->agregarCaja(origen, semilado, trazo);
        }
    }

    lineRenderer().dibujar(*lineas_, obtenerWireBatch(), modelArr, kAnchoWire);
}
