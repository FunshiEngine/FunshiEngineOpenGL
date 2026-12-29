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
#include "Impostor.h"

#include <algorithm>
#include <cmath>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "../../Assets/Mallas/Mesh.h"

namespace Rendering {

namespace {

constexpr float kDosPi = 6.28318530717958647692f;

int normalizarResolucion(int r) noexcept {
    const int acotada = std::clamp(r, 64, 512);
    int p = 64;
    while (p * 2 <= acotada) p *= 2;
    return p;
}

int normalizarVistas(int v) noexcept {
    if (v >= 16) return 16;
    if (v >= 8) return 8;
    if (v >= 4) return 4;
    return 1;
}

void mezclarHash(std::size_t& h, std::uint64_t v) noexcept {
    h ^= static_cast<std::size_t>(v);
    h *= static_cast<std::size_t>(1099511628211ull);
}

glm::vec3 normalizarSeguroVec(const glm::vec3& v, const glm::vec3& respaldo) noexcept {
    const float len = glm::length(v);
    if (!std::isfinite(len) || len < 1e-6f) return respaldo;
    return v / len;
}

}  // namespace

std::size_t HashClaveImpostor::operator()(const ClaveImpostor& k) const noexcept {
    std::size_t h = static_cast<std::size_t>(1469598103934665603ull);
    mezclarHash(h, k.idMalla);
    mezclarHash(h, static_cast<std::uint64_t>(k.cantidadVertices));
    mezclarHash(h, static_cast<std::uint64_t>(k.cantidadIndices));
    mezclarHash(h, static_cast<std::uint64_t>(k.firmaMaterial));
    mezclarHash(h, static_cast<std::uint64_t>(k.resolucion));
    mezclarHash(h, static_cast<std::uint64_t>(k.vistas));
    return h;
}

AtlasImpostor calcularAtlasImpostor(int resolucionCelda, int vistas) noexcept {
    AtlasImpostor a;
    a.tamanoCelda = normalizarResolucion(resolucionCelda);
    a.vistas = normalizarVistas(vistas);
    switch (a.vistas) {
        case 1:
            a.columnas = 1;
            a.filas = 1;
            break;
        case 4:
            a.columnas = 2;
            a.filas = 2;
            break;
        case 16:
            a.columnas = 4;
            a.filas = 4;
            break;
        default:  // 8
            a.columnas = 4;
            a.filas = 2;
            break;
    }
    a.ancho = a.columnas * a.tamanoCelda;
    a.alto = a.filas * a.tamanoCelda;
    a.margenUv = 0.5f / static_cast<float>(a.tamanoCelda);
    return a;
}

void rectanguloCeldaImpostor(const AtlasImpostor& atlas, int indiceVista,
                             int& x, int& y, int& ancho, int& alto) noexcept {
    const int total = std::max(1, atlas.vistas);
    int idx = indiceVista % total;
    if (idx < 0) idx += total;
    const int cols = std::max(1, atlas.columnas);
    const int col = idx % cols;
    const int fila = idx / cols;
    x = col * atlas.tamanoCelda;
    y = fila * atlas.tamanoCelda;
    ancho = atlas.tamanoCelda;
    alto = atlas.tamanoCelda;
}

EncuadreImpostor calcularEncuadreImpostor(const glm::vec3& minLocal,
                                          const glm::vec3& maxLocal) noexcept {
    EncuadreImpostor e;
    for (int i = 0; i < 3; ++i) {
        if (!std::isfinite(minLocal[i]) || !std::isfinite(maxLocal[i]) ||
            maxLocal[i] < minLocal[i]) {
            return e;
        }
    }
    const glm::vec3 ext = 0.5f * (maxLocal - minLocal);
    const float radioHorizontal = std::sqrt(ext.x * ext.x + ext.z * ext.z);
    if (radioHorizontal < 1e-6f && ext.y < 1e-6f) return e;

    e.valido = true;
    e.centroLocal = 0.5f * (minLocal + maxLocal);
    e.semiAncho = std::max(radioHorizontal * kMargenEncuadreImpostor, 1e-4f);
    e.semiAlto = std::max(ext.y * kMargenEncuadreImpostor, 1e-4f);
    e.profundidad = std::max(radioHorizontal * 1.1f, 0.01f);
    return e;
}

EncuadreImpostor calcularEncuadreImpostor(const Mesh& malla) noexcept {
    if (malla.isEmpty()) return {};
    ::vec3 mn{}, mx{};
    if (!malla.computeBounds(mn, mx)) return {};
    return calcularEncuadreImpostor(glm::vec3(mn.x, mn.y, mn.z),
                                    glm::vec3(mx.x, mx.y, mx.z));
}

CamaraHorneadoImpostor calcularCamaraHorneado(const EncuadreImpostor& encuadre,
                                              int indiceVista,
                                              int totalVistas) noexcept {
    CamaraHorneadoImpostor cam;
    const int n = normalizarVistas(totalVistas);
    int idx = indiceVista % n;
    if (idx < 0) idx += n;
    cam.anguloRad = kDosPi * (static_cast<float>(idx) / static_cast<float>(n));
    cam.direccionCamara = glm::vec3(std::sin(cam.anguloRad), 0.0f, std::cos(cam.anguloRad));

    const float prof = std::max(encuadre.profundidad, 0.01f);
    const glm::vec3 ojo = encuadre.centroLocal + cam.direccionCamara * (prof * 2.0f);
    cam.vista = glm::lookAt(ojo, encuadre.centroLocal, glm::vec3(0.0f, 1.0f, 0.0f));
    cam.proyeccion = glm::ortho(-encuadre.semiAncho, encuadre.semiAncho,
                                -encuadre.semiAlto, encuadre.semiAlto,
                                0.01f, prof * 4.0f);
    return cam;
}

int elegirVistaImpostor(const glm::vec3& direccionHaciaCamaraMundo,
                        const glm::vec3& ejeXMundo,
                        const glm::vec3& ejeZMundo, int totalVistas) noexcept {
    const int n = normalizarVistas(totalVistas);
    if (n <= 1) return 0;
    const float localX = glm::dot(direccionHaciaCamaraMundo, ejeXMundo);
    const float localZ = glm::dot(direccionHaciaCamaraMundo, ejeZMundo);
    if (!std::isfinite(localX) || !std::isfinite(localZ) ||
        (std::fabs(localX) < 1e-6f && std::fabs(localZ) < 1e-6f)) {
        return 0;
    }
    float theta = std::atan2(localX, localZ);
    if (theta < 0.0f) theta += kDosPi;
    const int idx =
        static_cast<int>(std::floor((theta / kDosPi) * static_cast<float>(n) + 0.5f)) % n;
    return (idx < 0) ? (idx + n) : idx;
}

MatrizBillboardImpostor calcularBillboardImpostor(
    const EncuadreImpostor& encuadre, const float modeloMundo[16],
    const glm::vec3& camaraMundo, int totalVistas) noexcept {
    MatrizBillboardImpostor res;
    const glm::mat4 m = glm::make_mat4(modeloMundo);

    const glm::vec3 colX(m[0]);
    const glm::vec3 colY(m[1]);
    const glm::vec3 colZ(m[2]);

    const float escalaX = glm::length(colX);
    const float escalaY = glm::length(colY);
    const float escalaZ = glm::length(colZ);
    const float escalaH = std::max(escalaX, escalaZ);

    const glm::vec3 ejeX = normalizarSeguroVec(colX, glm::vec3(1.0f, 0.0f, 0.0f));
    const glm::vec3 ejeUp = normalizarSeguroVec(colY, glm::vec3(0.0f, 1.0f, 0.0f));
    const glm::vec3 ejeZ = normalizarSeguroVec(colZ, glm::vec3(0.0f, 0.0f, 1.0f));

    res.centroMundo = glm::vec3(m * glm::vec4(encuadre.centroLocal, 1.0f));
    const float anchoMundo = encuadre.semiAncho * escalaH;
    const float altoMundo = encuadre.semiAlto * escalaY;
    res.radioMundo = std::sqrt(anchoMundo * anchoMundo + altoMundo * altoMundo);

    // Proyectar la direccion hacia la camara en el plano perpendicular a ejeUp
    // (billboard cilindrico: el objeto no se tumba al mirarlo desde arriba).
    const glm::vec3 haciaCam = camaraMundo - res.centroMundo;
    glm::vec3 frente = haciaCam - glm::dot(haciaCam, ejeUp) * ejeUp;
    if (glm::length(frente) < 1e-5f) {
        // Respaldo estable cuando la camara mira exactamente desde arriba/abajo.
        frente = ejeZ - glm::dot(ejeZ, ejeUp) * ejeUp;
        if (glm::length(frente) < 1e-5f) {
            frente = glm::vec3(0.0f, 0.0f, 1.0f) -
                     glm::dot(glm::vec3(0.0f, 0.0f, 1.0f), ejeUp) * ejeUp;
        }
    }
    const glm::vec3 forward = normalizarSeguroVec(frente, glm::vec3(0.0f, 0.0f, 1.0f));
    const glm::vec3 right = normalizarSeguroVec(glm::cross(ejeUp, forward), ejeX);

    res.indiceVista = elegirVistaImpostor(forward, ejeX, ejeZ, totalVistas);

    // Empaquetado column-major compatible con mat4 en atributos 7..10.
    const glm::vec3 derEscalado = right * anchoMundo;
    const glm::vec3 arrEscalado = ejeUp * altoMundo;

    res.datos[0] = derEscalado.x;
    res.datos[1] = derEscalado.y;
    res.datos[2] = derEscalado.z;
    res.datos[3] = static_cast<float>(res.indiceVista);

    res.datos[4] = arrEscalado.x;
    res.datos[5] = arrEscalado.y;
    res.datos[6] = arrEscalado.z;
    res.datos[7] = 0.0f;

    res.datos[8] = forward.x;
    res.datos[9] = forward.y;
    res.datos[10] = forward.z;
    res.datos[11] = 0.0f;

    res.datos[12] = res.centroMundo.x;
    res.datos[13] = res.centroMundo.y;
    res.datos[14] = res.centroMundo.z;
    res.datos[15] = 1.0f;
    return res;
}

bool debeUsarImpostor(const ContextoDecisionImpostor& ctx) noexcept {
    if (ctx.fueraDeMundo || ctx.tieneSkinning || ctx.esTransparente) return false;
    if (ctx.triangulos == 0) return false;
    if (ctx.modoObjeto == ModoImpostorRegla::Nunca) return false;
    if (ctx.modoObjeto == ModoImpostorRegla::Siempre) return true;
    // Modo Automatico: requiere interruptor global, objeto no seleccionado,
    // geometria suficientemente densa y tamano en pantalla bajo el umbral.
    if (!ctx.habilitadoGlobal) return false;
    if (ctx.seleccionado) return false;
    if (ctx.triangulos < kTriangulosMinimosImpostor) return false;
    if (!std::isfinite(ctx.fraccionPantalla)) return false;
    return ctx.fraccionPantalla <= ctx.fraccionUmbral;
}

Mesh construirQuadImpostor() {
    Mesh q;
    q.name = "ImpostorQuad";
    q.vertices = {
        {-1.0f, -1.0f, 0.0f},
        { 1.0f, -1.0f, 0.0f},
        { 1.0f,  1.0f, 0.0f},
        {-1.0f,  1.0f, 0.0f},
    };
    q.normals = {
        {0.0f, 0.0f, 1.0f},
        {0.0f, 0.0f, 1.0f},
        {0.0f, 0.0f, 1.0f},
        {0.0f, 0.0f, 1.0f},
    };
    q.uvs = {
        {0.0f, 0.0f},
        {1.0f, 0.0f},
        {1.0f, 1.0f},
        {0.0f, 1.0f},
    };
    q.indices = {0u, 1u, 2u, 0u, 2u, 3u};
    return q;
}

}  // namespace Rendering
