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
// Servicios v29 (runtime v35): raycast por capas, cuerpos dormidos y perfil
// de calidad desde el juego.
#include "ScriptGameObjectDetalle.h"

#include <cstring>

#include "../Configuracion/ConfigRendimiento.h"
#include "../Navegacion/NavGrid2D.h"
#include "../Objetos/Componentes/RigidBody/RigidBody.h"

#include <btBulletDynamicsCommon.h>

namespace MotorScript {

unsigned int serviciosMascaraDeCapa(const char* nombre) {
    if (!nombre) return 0u;
    const auto& capas = ConfigRendimiento::actual().fisica.capas;
    for (std::size_t i = 0; i < capas.size() && i < static_cast<std::size_t>(ConfigRendimiento::Fisica::kMaxCapas); ++i)
        if (capas[i] == nombre) return 1u << i;
    return 0u;
}

namespace {

btRigidBody* cuerpoDe(const void* objeto) {
    GameObject* o = const_cast<GameObject*>(static_cast<const GameObject*>(objeto));
    RigidBody* rb = o ? o->getComponent<RigidBody>() : nullptr;
    return rb ? rb->getRigidBody() : nullptr;
}

}  // namespace

bool serviciosCuerpoDormido(const void* objeto) {
    btRigidBody* cuerpo = cuerpoDe(objeto);
    return cuerpo && cuerpo->getActivationState() == ISLAND_SLEEPING;
}

bool serviciosDespertarCuerpo(void* objeto) {
    btRigidBody* cuerpo = cuerpoDe(objeto);
    if (!cuerpo) return false;
    cuerpo->activate(true);
    return true;
}

const char* serviciosCalidadPerfil() {
    return ConfigRendimiento::nombre(ConfigRendimiento::actual().perfil);
}

bool serviciosCalidadFijarPerfil(const char* perfil) {
    ConfigRendimiento::Perfil p;
    if (!perfil || !ConfigRendimiento::perfilDesdeNombre(perfil, p)) return false;
    ConfigRendimiento::actual().aplicarPerfil(p);
    return true;
}

namespace {
NavGrid2D g_navGridServicios;
}  // namespace

void limpiarNavGridServicios() {
    g_navGridServicios.limpiar();
}

bool serviciosNavHornear(float minX, float minZ, float maxX, float maxZ,
                         float tamCelda) {
    if (!g_fisica) return false;
    return g_navGridServicios.hornear(*g_fisica, minX, minZ, maxX, maxZ,
                                      tamCelda);
}

int serviciosNavBuscarCamino(float ax, float ay, float az,
                             float bx, float by, float bz,
                             float* outPuntosXYZ, int maxPuntos) {
    if (!outPuntosXYZ || maxPuntos <= 0 || !g_navGridServicios.valida()) return 0;
    std::vector<std::array<float, 3>> puntos;
    const int n = g_navGridServicios.buscarCamino(ax, ay, az, bx, by, bz,
                                                  puntos, maxPuntos);
    for (int i = 0; i < n; ++i) {
        outPuntosXYZ[i * 3 + 0] = puntos[static_cast<std::size_t>(i)][0];
        outPuntosXYZ[i * 3 + 1] = puntos[static_cast<std::size_t>(i)][1];
        outPuntosXYZ[i * 3 + 2] = puntos[static_cast<std::size_t>(i)][2];
    }
    return n;
}

}  // namespace MotorScript
