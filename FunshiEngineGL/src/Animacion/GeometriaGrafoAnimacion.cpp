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
#include "GeometriaGrafoAnimacion.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <unordered_map>

namespace GeometriaGrafoAnimacion {

namespace {

Vec2Anim normalizar(Vec2Anim v, Vec2Anim respaldo) noexcept {
    const float len = std::hypot(v.x, v.y);
    if (len < 1e-4f) return respaldo;
    return {v.x / len, v.y / len};
}

float distanciaPuntoRect(float px, float py, const RectNodoAnim& r) noexcept {
    const float cx = std::clamp(px, r.minX, r.maxX);
    const float cy = std::clamp(py, r.minY, r.maxY);
    return std::hypot(px - cx, py - cy);
}

struct ClavePar {
    int desde = 0;
    int hacia = 0;
    bool operator==(const ClavePar& o) const noexcept {
        return desde == o.desde && hacia == o.hacia;
    }
};

struct HashClavePar {
    std::size_t operator()(const ClavePar& k) const noexcept {
        return (static_cast<std::size_t>(static_cast<unsigned int>(k.desde)) << 32) ^
               static_cast<std::size_t>(static_cast<unsigned int>(k.hacia));
    }
};

bool obtenerRectMundo(const GrafoAnimacion& grafo, int id, float anchoNodo,
                      float altoNodo, float anchoAny, float altoAny,
                      RectNodoAnim& out) noexcept {
    if (id == kIdCualquierEstado) {
        out.id = kIdCualquierEstado;
        out.minX = grafo.posCualquierEstadoX;
        out.minY = grafo.posCualquierEstadoY;
        out.maxX = out.minX + anchoAny;
        out.maxY = out.minY + altoAny;
        return true;
    }
    if (const EstadoAnimacion* est = grafo.buscarEstado(id)) {
        out.id = est->id;
        out.minX = est->posX;
        out.minY = est->posY;
        out.maxX = out.minX + anchoNodo;
        out.maxY = out.minY + altoNodo;
        return true;
    }
    return false;
}

} // namespace

Vec2Anim anclajeBordeRect(const RectNodoAnim& rect,
                          Vec2Anim objetivo) noexcept {
    const Vec2Anim c = rect.centro();
    const float dx = objetivo.x - c.x;
    const float dy = objetivo.y - c.y;
    const float halfW = (rect.maxX - rect.minX) * 0.5f;
    const float halfH = (rect.maxY - rect.minY) * 0.5f;
    if (halfW <= 1e-4f || halfH <= 1e-4f) return c;
    if (std::fabs(dx) < 1e-4f && std::fabs(dy) < 1e-4f) {
        return {rect.maxX, c.y};
    }

    const float tx = (std::fabs(dx) > 1e-5f) ? (halfW / std::fabs(dx))
                                             : std::numeric_limits<float>::max();
    const float ty = (std::fabs(dy) > 1e-5f) ? (halfH / std::fabs(dy))
                                             : std::numeric_limits<float>::max();
    const float t = std::min(tx, ty);
    return {c.x + dx * t, c.y + dy * t};
}

Vec2Anim evaluarCuadratica(Vec2Anim p0, Vec2Anim q, Vec2Anim p2,
                           float t) noexcept {
    const float u = 1.0f - t;
    return {u * u * p0.x + 2.0f * u * t * q.x + t * t * p2.x,
            u * u * p0.y + 2.0f * u * t * q.y + t * t * p2.y};
}

float distanciaPuntoSegmento(Vec2Anim p, Vec2Anim a, Vec2Anim b) noexcept {
    const float abx = b.x - a.x;
    const float aby = b.y - a.y;
    const float len2 = abx * abx + aby * aby;
    if (len2 < 1e-5f) return std::hypot(p.x - a.x, p.y - a.y);
    const float t =
        std::clamp(((p.x - a.x) * abx + (p.y - a.y) * aby) / len2, 0.0f, 1.0f);
    return std::hypot(p.x - (a.x + abx * t), p.y - (a.y + aby * t));
}

int hitPuertoSalida(const std::vector<RectNodoAnim>& nodosPantalla,
                    float mouseX, float mouseY, float zoom) noexcept {
    const float r = std::max(18.0f, 18.0f * zoom);
    const float r2 = r * r;
    const float lateralIzq = std::max(10.0f, 10.0f * zoom);
    const float lateralDer = std::max(22.0f, 20.0f * zoom);
    const float lateralY = std::max(22.0f, 20.0f * zoom);

    for (auto it = nodosPantalla.rbegin(); it != nodosPantalla.rend(); ++it) {
        const RectNodoAnim& n = *it;
        const float midY = (n.minY + n.maxY) * 0.5f;
        const float dx = mouseX - n.maxX;
        const float dy = mouseY - midY;
        if (dx * dx + dy * dy <= r2) return n.id;

        const float yMin = std::max(n.minY - 6.0f, midY - lateralY);
        const float yMax = std::min(n.maxY + 6.0f, midY + lateralY);
        if (mouseX >= n.maxX - lateralIzq && mouseX <= n.maxX + lateralDer &&
            mouseY >= yMin && mouseY <= yMax) {
            return n.id;
        }
    }
    return 0;
}

int buscarDestinoTransicion(const std::vector<RectNodoAnim>& nodosPantalla,
                            int desdeId, float mouseX, float mouseY, float zoom,
                            bool permitirAutoTransicion) noexcept {
    // Prioridad 1: interior directo del rectangulo del nodo (z-order inverso).
    for (auto it = nodosPantalla.rbegin(); it != nodosPantalla.rend(); ++it) {
        const RectNodoAnim& n = *it;
        if (n.id == kIdCualquierEstado) continue;
        if (!permitirAutoTransicion && n.id == desdeId) continue;
        if (mouseX >= n.minX && mouseX <= n.maxX && mouseY >= n.minY &&
            mouseY <= n.maxY) {
            return n.id;
        }
    }

    // Prioridad 2: margen magnetico alrededor del nodo y radio ampliado del
    // puerto de entrada izquierdo (cubre todo el hemisferio izquierdo del pin).
    const float padNodo = std::max(18.0f, 16.0f * zoom);
    const float rEntrada = std::max(26.0f, 24.0f * zoom);
    int mejorId = 0;
    float mejorDist = std::numeric_limits<float>::max();

    for (auto it = nodosPantalla.rbegin(); it != nodosPantalla.rend(); ++it) {
        const RectNodoAnim& n = *it;
        if (n.id == kIdCualquierEstado) continue;
        if (!permitirAutoTransicion && n.id == desdeId) continue;

        const float dRect = distanciaPuntoRect(mouseX, mouseY, n);
        const float midY = (n.minY + n.maxY) * 0.5f;
        const float dPin = std::hypot(mouseX - n.minX, mouseY - midY);

        const bool enMargen = dRect <= padNodo;
        const bool enPin = dPin <= rEntrada;
        if (!enMargen && !enPin) continue;

        const float score = std::min(enMargen ? dRect : std::numeric_limits<float>::max(),
                                     enPin ? dPin : std::numeric_limits<float>::max());
        if (score < mejorDist) {
            mejorDist = score;
            mejorId = n.id;
        }
    }
    return mejorId;
}

std::vector<GeometriaArcoAnim> calcularGeometriasTransiciones(
    const GrafoAnimacion& grafo, float anchoNodo, float altoNodo,
    float anchoAny, float altoAny) {
    std::vector<GeometriaArcoAnim> resultado;
    resultado.reserve(grafo.transiciones.size());

    std::unordered_map<ClavePar, int, HashClavePar> conteoPar;
    for (const TransicionAnimacion& tr : grafo.transiciones) {
        ++conteoPar[{tr.desdeId, tr.haciaId}];
    }
    std::unordered_map<ClavePar, int, HashClavePar> indicePar;

    for (const TransicionAnimacion& tr : grafo.transiciones) {
        RectNodoAnim rectA, rectB;
        if (!obtenerRectMundo(grafo, tr.desdeId, anchoNodo, altoNodo, anchoAny,
                              altoAny, rectA) ||
            !obtenerRectMundo(grafo, tr.haciaId, anchoNodo, altoNodo, anchoAny,
                              altoAny, rectB)) {
            continue;
        }

        const ClavePar clave{tr.desdeId, tr.haciaId};
        const int idxDir = indicePar[clave]++;
        const int cantMismaDir = conteoPar[clave];
        const bool tieneReversa =
            (tr.desdeId != tr.haciaId) &&
            (conteoPar.find({tr.haciaId, tr.desdeId}) != conteoPar.end());

        GeometriaArcoAnim arco;
        arco.transicionId = tr.id;
        arco.desdeId = tr.desdeId;
        arco.haciaId = tr.haciaId;
        arco.controlManual = tr.controlManual;

        const Vec2Anim cA = rectA.centro();
        const Vec2Anim cB = rectB.centro();
        arco.medioCentros = {(cA.x + cB.x) * 0.5f, (cA.y + cB.y) * 0.5f};

        if (tr.desdeId == tr.haciaId) {
            const float w = rectA.maxX - rectA.minX;
            arco.pIni = {rectA.minX + w * 0.72f, rectA.minY};
            arco.pFin = {rectA.minX + w * 0.28f, rectA.minY};
            if (tr.controlManual) {
                arco.control = {arco.medioCentros.x + tr.controlOffsetX,
                                arco.medioCentros.y + tr.controlOffsetY};
            } else {
                arco.control = {cA.x, rectA.minY - (75.0f + idxDir * 30.0f)};
            }
        } else {
            const Vec2Anim dir = normalizar({cB.x - cA.x, cB.y - cA.y}, {1.0f, 0.0f});
            const Vec2Anim perp = {-dir.y, dir.x};

            if (tr.controlManual) {
                arco.control = {arco.medioCentros.x + tr.controlOffsetX,
                                arco.medioCentros.y + tr.controlOffsetY};
            } else if (tieneReversa) {
                const float offset = 46.0f + static_cast<float>(idxDir) * 34.0f;
                arco.control = {arco.medioCentros.x + perp.x * offset,
                                arco.medioCentros.y + perp.y * offset};
            } else if (cantMismaDir > 1) {
                const float centrado =
                    static_cast<float>(idxDir) -
                    static_cast<float>(cantMismaDir - 1) * 0.5f;
                const float offset = centrado * 38.0f;
                arco.control = {arco.medioCentros.x + perp.x * offset,
                                arco.medioCentros.y + perp.y * offset};
            } else {
                arco.control = arco.medioCentros;
            }

            const float distCtrl = std::hypot(arco.control.x - arco.medioCentros.x,
                                              arco.control.y - arco.medioCentros.y);
            const Vec2Anim objA = (distCtrl > 1e-2f) ? arco.control : cB;
            const Vec2Anim objB = (distCtrl > 1e-2f) ? arco.control : cA;
            arco.pIni = anclajeBordeRect(rectA, objA);
            arco.pFin = anclajeBordeRect(rectB, objB);
        }

        arco.puntoMedio = evaluarCuadratica(arco.pIni, arco.control, arco.pFin, 0.5f);
        arco.tangenteMedio = normalizar(
            {arco.pFin.x - arco.pIni.x, arco.pFin.y - arco.pIni.y}, {1.0f, 0.0f});
        arco.tangenteFin = normalizar(
            {arco.pFin.x - arco.control.x, arco.pFin.y - arco.control.y},
            arco.tangenteMedio);

        resultado.push_back(arco);
    }

    return resultado;
}

void calcularOffsetDesdePuntoMedio(const RectNodoAnim& rectA,
                                   const RectNodoAnim& rectB,
                                   Vec2Anim puntoMedioObjetivoMundo,
                                   float& outOffsetX,
                                   float& outOffsetY) noexcept {
    const Vec2Anim cA = rectA.centro();
    const Vec2Anim cB = rectB.centro();
    const Vec2Anim medioCentros = {(cA.x + cB.x) * 0.5f, (cA.y + cB.y) * 0.5f};

    if (rectA.id == rectB.id) {
        const float w = rectA.maxX - rectA.minX;
        const Vec2Anim pIni = {rectA.minX + w * 0.72f, rectA.minY};
        const Vec2Anim pFin = {rectA.minX + w * 0.28f, rectA.minY};
        const Vec2Anim q = {2.0f * puntoMedioObjetivoMundo.x - 0.5f * (pIni.x + pFin.x),
                            2.0f * puntoMedioObjetivoMundo.y - 0.5f * (pIni.y + pFin.y)};
        outOffsetX = q.x - medioCentros.x;
        outOffsetY = q.y - medioCentros.y;
        return;
    }

    Vec2Anim q = puntoMedioObjetivoMundo;
    for (int iter = 0; iter < 4; ++iter) {
        const float distCtrl =
            std::hypot(q.x - medioCentros.x, q.y - medioCentros.y);
        const Vec2Anim pIni = anclajeBordeRect(rectA, distCtrl > 1e-2f ? q : cB);
        const Vec2Anim pFin = anclajeBordeRect(rectB, distCtrl > 1e-2f ? q : cA);
        q = {2.0f * puntoMedioObjetivoMundo.x - 0.5f * (pIni.x + pFin.x),
             2.0f * puntoMedioObjetivoMundo.y - 0.5f * (pIni.y + pFin.y)};
    }
    outOffsetX = q.x - medioCentros.x;
    outOffsetY = q.y - medioCentros.y;
}

int hitTransicionPantalla(const std::vector<GeometriaArcoAnim>& arcosMundo,
                          float origenX, float origenY, float zoom,
                          float mouseX, float mouseY,
                          float umbralPx) noexcept {
    constexpr int kSegmentos = 20;
    const Vec2Anim raton{mouseX, mouseY};
    int mejorId = 0;
    float mejorDist = umbralPx;

    auto aPantalla = [&](Vec2Anim m) -> Vec2Anim {
        return {origenX + m.x * zoom, origenY + m.y * zoom};
    };

    for (const GeometriaArcoAnim& arco : arcosMundo) {
        const Vec2Anim p0 = aPantalla(arco.pIni);
        const Vec2Anim q = aPantalla(arco.control);
        const Vec2Anim p2 = aPantalla(arco.pFin);

        Vec2Anim prev = p0;
        for (int s = 1; s <= kSegmentos; ++s) {
            const float t =
                static_cast<float>(s) / static_cast<float>(kSegmentos);
            const Vec2Anim cur = evaluarCuadratica(p0, q, p2, t);
            const float d = distanciaPuntoSegmento(raton, prev, cur);
            if (d < mejorDist) {
                mejorDist = d;
                mejorId = arco.transicionId;
            }
            prev = cur;
        }
    }
    return mejorId;
}

} // namespace GeometriaGrafoAnimacion
