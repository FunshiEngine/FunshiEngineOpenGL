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
#include "PropiedadesComponentesDetalle.h"

namespace MotorInspeccion {

namespace {

template <typename T>
void agregarVisualesCollider(std::vector<DefPropiedad>& props) {
    props.push_back(propiedadVec3<T>(
        "offset", "Desplazamiento local",
        [](T* c) -> std::array<float, 3> {
            const float* p = c->getTransform() ? c->getTransform()->getTranslatef() : nullptr;
            if (!p) return {0.0f, 0.0f, 0.0f};
            return {p[0], p[1], p[2]};
        },
        [](T* c, float x, float y, float z) {
            if (Transform* t = c->getTransform()) {
                t->setTranslatef(x, y, z);
            }
        }));
    props.push_back(propiedadBooleana<T>(
        "visibleInScene", "Visible en la escena",
        [](T* c) { return c->estaVisibleEnEscena(); },
        [](T* c, bool v) { c->setVisibleEnEscena(v); }));
    props.push_back(propiedadBooleana<T>(
        "customColor", "Color personalizado",
        [](T* c) { return c->tieneColorPersonalizado(); },
        [](T* c, bool v) { c->setColorPersonalizado(v); }));
    props.push_back(propiedadVec4<T>(
        "color", "Color del colisionador",
        [](T* c) -> std::array<float, 4> {
            const float* col = c->getColor();
            return {col[0], col[1], col[2], col[3]};
        },
        [](T* c, float r, float g, float b, float a) {
            c->setColor(r, g, b, a);
        }));
}

}  // namespace

// Propiedades de cuerpo rigido y colliders.
void CatalogoPropiedades::registrarFisica() {
    // --- RigidBody -------------------------------------------------------
    registrar("RigidBody", {
        propiedadFlotanteValidado<RigidBody>(
            "mass", "Masa (0 = estatico)",
            [](RigidBody* r) { return r->masa(); },
            [](RigidBody* r, float v) { return r->fijarMasa(v); }),
        propiedadBooleana<RigidBody>(
            "active", "Activo",
            [](RigidBody* r) { return r->estaActivo(); },
            [](RigidBody* r, bool v) { r->setActivo(v); }),
        propiedadBooleana<RigidBody>(
            "useGravity", "Usa gravedad",
            [](RigidBody* r) { return r->usaGravedad(); },
            [](RigidBody* r, bool v) { r->fijarUsoGravedad(v); }),
        propiedadFlotanteValidado<RigidBody>(
            "gravityScale", "Escala de gravedad",
            [](RigidBody* r) { return r->escalaGravedad(); },
            [](RigidBody* r, float v) { return r->fijarEscalaGravedad(v); }),
        propiedadFlotanteValidado<RigidBody>(
            "friction", "Friccion",
            [](RigidBody* r) { return r->friccion(); },
            [](RigidBody* r, float v) { return r->fijarFriccion(v); }),
        propiedadBooleana<RigidBody>(
            "sensor", "Sensor (trigger)",
            [](RigidBody* r) { return r->esSensor(); },
            [](RigidBody* r, bool v) { r->fijarSensor(v); }),
        // Capa de colision (0..31): que capas chocan entre si se define en
        // el proyecto (Rendimiento.json, fisica.noChocan).
        propiedadEntera<RigidBody>(
            "layer", "Capa de colision",
            [](RigidBody* r) { return r->capaColision(); },
            [](RigidBody* r, int v) { r->fijarCapaColision(v); }),
        propiedadEnumeracion<RigidBody>(
            "ccd", "Colision continua (CCD)", {"Apagado", "Siempre", "Automatico"},
            [](RigidBody* r) { return r->modoCcd(); },
            [](RigidBody* r, int v) { r->fijarModoCcd(v); }),
        propiedadBooleana<RigidBody>(
            "canSleep", "Puede dormir",
            [](RigidBody* r) { return r->puedeDormirCuerpo(); },
            [](RigidBody* r, bool v) { r->fijarPuedeDormir(v); }),
        // Los freeze son por eje: al escribir uno se releen los otros dos para
        // no borrar los que ya estaban puestos.
        propiedadBooleana<RigidBody>(
            "freezePositionX", "Congelar posicion X",
            [](RigidBody* r) { return r->posicionCongelada(0); },
            [](RigidBody* r, bool v) {
                r->fijarFreezePosicion(v, r->posicionCongelada(1),
                                       r->posicionCongelada(2));
            }),
        propiedadBooleana<RigidBody>(
            "freezePositionY", "Congelar posicion Y",
            [](RigidBody* r) { return r->posicionCongelada(1); },
            [](RigidBody* r, bool v) {
                r->fijarFreezePosicion(r->posicionCongelada(0), v,
                                       r->posicionCongelada(2));
            }),
        propiedadBooleana<RigidBody>(
            "freezePositionZ", "Congelar posicion Z",
            [](RigidBody* r) { return r->posicionCongelada(2); },
            [](RigidBody* r, bool v) {
                r->fijarFreezePosicion(r->posicionCongelada(0),
                                       r->posicionCongelada(1), v);
            }),
        propiedadBooleana<RigidBody>(
            "freezeRotationX", "Congelar rotacion X",
            [](RigidBody* r) { return r->rotacionCongelada(0); },
            [](RigidBody* r, bool v) {
                r->fijarFreezeRotacion(v, r->rotacionCongelada(1),
                                       r->rotacionCongelada(2));
            }),
        propiedadBooleana<RigidBody>(
            "freezeRotationY", "Congelar rotacion Y",
            [](RigidBody* r) { return r->rotacionCongelada(1); },
            [](RigidBody* r, bool v) {
                r->fijarFreezeRotacion(r->rotacionCongelada(0), v,
                                       r->rotacionCongelada(2));
            }),
        propiedadBooleana<RigidBody>(
            "freezeRotationZ", "Congelar rotacion Z",
            [](RigidBody* r) { return r->rotacionCongelada(2); },
            [](RigidBody* r, bool v) {
                r->fijarFreezeRotacion(r->rotacionCongelada(0),
                                       r->rotacionCongelada(1), v);
            }),
    });

    // --- Colliders -------------------------------------------------------
    // El radio solo existe en la esfera y en el cubo: en la malla y en el
    // tilemap la forma la define la malla o el mapa, no un radio.
    {
        std::vector<DefPropiedad> props = {
            propiedadFlotanteValidado<EsfereCollider>(
                "radius", "Radio",
                [](EsfereCollider* c) { return c->getRadio(); },
                [](EsfereCollider* c, float v) {
                    if (v <= 0.0f) return false;
                    c->setRadio(v);
                    return true;
                }),
        };
        agregarVisualesCollider<EsfereCollider>(props);
        registrar("EsfereCollider", std::move(props));
    }
    {
        std::vector<DefPropiedad> props = {
            propiedadFlotanteValidado<CubeCollider>(
                "radius", "Semilado del cubo",
                [](CubeCollider* c) { return c->getRadio(); },
                [](CubeCollider* c, float v) {
                    if (v <= 0.0f) return false;
                    c->setRadio(v);
                    return true;
                }),
            propiedadVec3<CubeCollider>(
                "halfExtents", "Semiejes (X, Y, Z)",
                [](CubeCollider* c) -> std::array<float, 3> {
                    const float* h = c->getHalfExtents();
                    return {h[0], h[1], h[2]};
                },
                [](CubeCollider* c, float x, float y, float z) {
                    if (x > 0.0f && y > 0.0f && z > 0.0f) {
                        c->setHalfExtents(x, y, z);
                    }
                }),
        };
        agregarVisualesCollider<CubeCollider>(props);
        registrar("CubeCollider", std::move(props));
    }
    {
        std::vector<DefPropiedad> props = {
            propiedadFlotanteValidado<CapsuleCollider>(
                "radius", "Radio de la capsula",
                [](CapsuleCollider* c) { return c->getRadio(); },
                [](CapsuleCollider* c, float v) {
                    if (v <= 0.0f) return false;
                    c->setRadio(v);
                    return true;
                }),
            propiedadFlotanteValidado<CapsuleCollider>(
                "height", "Altura del cilindro",
                [](CapsuleCollider* c) { return c->getAltura(); },
                [](CapsuleCollider* c, float v) {
                    if (v < 0.0f) return false;
                    c->setAltura(v);
                    return true;
                }),
            propiedadEnumeracion<CapsuleCollider>(
                "axis", "Eje", {"X", "Y", "Z"},
                [](CapsuleCollider* c) { return c->getEje(); },
                [](CapsuleCollider* c, int v) { c->setEje(v); }),
        };
        agregarVisualesCollider<CapsuleCollider>(props);
        registrar("CapsuleCollider", std::move(props));
    }
    {
        std::vector<DefPropiedad> props = {
            propiedadBooleana<MallaCollider>(
                "concave", "Malla concava (solo estatica)",
                [](MallaCollider* c) { return c->esConcava(); },
                [](MallaCollider* c, bool v) { c->setConcava(v); }),
        };
        agregarVisualesCollider<MallaCollider>(props);
        registrar("MallaCollider", std::move(props));
    }
    {
        std::vector<DefPropiedad> props;
        agregarVisualesCollider<TilemapCollider>(props);
        registrar("TilemapCollider", std::move(props));
    }
    {
        std::vector<DefPropiedad> props;
        agregarVisualesCollider<TerrenoCollider>(props);
        registrar("TerrenoCollider", std::move(props));
    }
}

}  // namespace MotorInspeccion
