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
#include "QuadtreeTerreno.h"

#include <algorithm>
#include <cmath>

namespace Rendering {
namespace Cdlod {

namespace {

// Fraccion del tramo de un nivel donde empieza a deslizarse hacia el de
// arriba (Strugar usa 2/3).
constexpr float kInicioMorph = 0.66f;
// Margen sobre el rango minimo teorico.
constexpr float kMargenRango = 1.05f;
constexpr float kSinMorph = 1.0e30f;

bool esPotenciaDeDos(int n) { return n > 0 && (n & (n - 1)) == 0; }

}  // namespace

bool QuadtreeTerreno::construir(int resolucion,
                                const std::vector<std::uint16_t>& alturas,
                                float escalaAltura, float pasoX, float pasoZ) {
    resolucion_ = 0;
    niveles_ = 0;
    limites_.clear();
    const int celdas = resolucion - 1;
    if (!esPotenciaDeDos(celdas) || celdas < kCeldasGrilla) return false;
    const std::size_t esperado =
        static_cast<std::size_t>(resolucion) * static_cast<std::size_t>(resolucion);
    if (alturas.size() != esperado) return false;

    resolucion_ = resolucion;
    escalaAltura_ = escalaAltura;
    pasoX_ = pasoX > 0.0f ? pasoX : 1.0f;
    pasoZ_ = pasoZ > 0.0f ? pasoZ : 1.0f;
    while ((kCeldasGrilla << niveles_) <= celdas) ++niveles_;

    limites_.resize(static_cast<std::size_t>(niveles_));
    for (int k = 0; k < niveles_; ++k) {
        const int n = nodosPorLado(k);
        limites_[static_cast<std::size_t>(k)].assign(
            static_cast<std::size_t>(n) * static_cast<std::size_t>(n), Limites{});
    }
    const int hojas = nodosPorLado(0);
    for (int iz = 0; iz < hojas; ++iz)
        for (int ix = 0; ix < hojas; ++ix) calcularHoja(ix, iz, alturas);
    for (int k = 1; k < niveles_; ++k) {
        const int n = nodosPorLado(k);
        for (int iz = 0; iz < n; ++iz)
            for (int ix = 0; ix < n; ++ix) combinar(k, ix, iz);
    }
    return true;
}

void QuadtreeTerreno::actualizarRegion(int x0, int z0, int x1, int z1,
                                       const std::vector<std::uint16_t>& alturas) {
    if (!valido()) return;
    const std::size_t esperado = static_cast<std::size_t>(resolucion_) *
                                 static_cast<std::size_t>(resolucion_);
    if (alturas.size() != esperado) return;
    const int hojas = nodosPorLado(0);
    // Un vertice del borde entre dos hojas pertenece a las dos.
    const int ixa = std::clamp((std::max(0, std::min(x0, x1)) - 1) / kCeldasGrilla, 0, hojas - 1);
    const int iza = std::clamp((std::max(0, std::min(z0, z1)) - 1) / kCeldasGrilla, 0, hojas - 1);
    const int ixb = std::clamp(std::max(x0, x1) / kCeldasGrilla, 0, hojas - 1);
    const int izb = std::clamp(std::max(z0, z1) / kCeldasGrilla, 0, hojas - 1);
    for (int iz = iza; iz <= izb; ++iz)
        for (int ix = ixa; ix <= ixb; ++ix) calcularHoja(ix, iz, alturas);
    for (int k = 1; k < niveles_; ++k)
        for (int iz = iza >> k; iz <= (izb >> k); ++iz)
            for (int ix = ixa >> k; ix <= (ixb >> k); ++ix) combinar(k, ix, iz);
}

int QuadtreeTerreno::nodosPorLado(int nivel) const {
    return (resolucion_ - 1) / tamanoNodo(nivel);
}

void QuadtreeTerreno::calcularHoja(int ix, int iz,
                                   const std::vector<std::uint16_t>& alturas) {
    std::uint16_t minimo = 0xFFFF;
    std::uint16_t maximo = 0;
    for (int z = iz * kCeldasGrilla; z <= (iz + 1) * kCeldasGrilla; ++z) {
        const std::size_t fila = static_cast<std::size_t>(z) * static_cast<std::size_t>(resolucion_);
        for (int x = ix * kCeldasGrilla; x <= (ix + 1) * kCeldasGrilla; ++x) {
            const std::uint16_t h = alturas[fila + static_cast<std::size_t>(x)];
            minimo = std::min(minimo, h);
            maximo = std::max(maximo, h);
        }
    }
    Limites& l = limites_[0][static_cast<std::size_t>(iz * nodosPorLado(0) + ix)];
    l.minY = static_cast<float>(minimo) / 65535.0f * escalaAltura_;
    l.maxY = static_cast<float>(maximo) / 65535.0f * escalaAltura_;
}

void QuadtreeTerreno::combinar(int nivel, int ix, int iz) {
    const int nHijos = nodosPorLado(nivel - 1);
    const auto& hijos = limites_[static_cast<std::size_t>(nivel - 1)];
    Limites l{1.0e30f, -1.0e30f};
    for (int q = 0; q < 4; ++q) {
        const int cx = ix * 2 + (q & 1);
        const int cz = iz * 2 + (q >> 1);
        const Limites& h = hijos[static_cast<std::size_t>(cz * nHijos + cx)];
        l.minY = std::min(l.minY, h.minY);
        l.maxY = std::max(l.maxY, h.maxY);
    }
    limites_[static_cast<std::size_t>(nivel)][static_cast<std::size_t>(iz * nodosPorLado(nivel) + ix)] = l;
}

float QuadtreeTerreno::rangoBaseMinimo() const {
    if (!valido()) return 1.0f;
    // El padre de un nodo del nivel 0 (nivel 1) toca el alcance del nivel 0 y
    // tiene que caber en el del nivel 1 (el doble): el alcance del nivel 0
    // tiene que cubrir la diagonal 3D del padre.
    const float ladoPadre = 2.0f * kCeldasGrilla * std::max(pasoX_, pasoZ_);
    const Limites& raiz = limites_.back().front();
    const float alto = raiz.maxY - raiz.minY;
    return std::sqrt(2.0f * ladoPadre * ladoPadre + alto * alto) * kMargenRango;
}

float QuadtreeTerreno::rango(int nivel, float rangoBase) const {
    const float base = std::max(rangoBase, rangoBaseMinimo());
    return base * static_cast<float>(1u << std::clamp(nivel, 0, 30));
}

void QuadtreeTerreno::morph(int nivel, float rangoBase, float& inicio,
                            float& fin) const {
    if (nivel >= niveles_ - 1) {
        inicio = kSinMorph;
        fin = kSinMorph * 2.0f;
        return;
    }
    fin = rango(nivel, rangoBase);
    const float previo = nivel == 0 ? 0.0f : rango(nivel - 1, rangoBase);
    inicio = previo + (fin - previo) * kInicioMorph;
}

void QuadtreeTerreno::cajaNodo(int nivel, int x0, int z0, glm::vec3& minimo,
                               glm::vec3& maximo) const {
    const int lado = tamanoNodo(nivel);
    const Limites& l = limites_[static_cast<std::size_t>(nivel)]
                               [static_cast<std::size_t>((z0 / lado) * nodosPorLado(nivel) + x0 / lado)];
    minimo = glm::vec3(static_cast<float>(x0) * pasoX_, l.minY, static_cast<float>(z0) * pasoZ_);
    maximo = glm::vec3(static_cast<float>(x0 + lado) * pasoX_, l.maxY,
                       static_cast<float>(z0 + lado) * pasoZ_);
}

bool QuadtreeTerreno::enFrustum(const ParametrosSeleccion& p, int nivel, int x0,
                                int z0) const {
    if (!p.usarFrustum) return true;
    glm::vec3 mn, mx;
    cajaNodo(nivel, x0, z0, mn, mx);
    for (const glm::vec4& plano : p.planos) {
        // Vertice de la caja mas adentro del plano: si ese queda afuera, la
        // caja entera queda afuera.
        const glm::vec3 v(plano.x >= 0.0f ? mx.x : mn.x, plano.y >= 0.0f ? mx.y : mn.y,
                          plano.z >= 0.0f ? mx.z : mn.z);
        if (glm::dot(glm::vec3(plano), v) + plano.w < 0.0f) return false;
    }
    return true;
}

bool QuadtreeTerreno::tocaEsfera(int nivel, int x0, int z0, const glm::vec3& centro,
                                 float radio) const {
    glm::vec3 mn, mx;
    cajaNodo(nivel, x0, z0, mn, mx);
    const glm::vec3 cercano = glm::clamp(centro, mn, mx);
    const glm::vec3 d = centro - cercano;
    return glm::dot(d, d) <= radio * radio;
}

void QuadtreeTerreno::seleccionar(const ParametrosSeleccion& parametros,
                                  std::vector<NodoSeleccionado>& salida) const {
    salida.clear();
    if (!valido()) return;
    const int raiz = niveles_ - 1;
    const int n = nodosPorLado(raiz);
    for (int iz = 0; iz < n; ++iz)
        for (int ix = 0; ix < n; ++ix)
            seleccionarNodo(parametros, parametros.rangoBase, raiz, ix, iz, salida);
}

void QuadtreeTerreno::seleccionarNodo(const ParametrosSeleccion& p, float rangoBase,
                                      int nivel, int ix, int iz,
                                      std::vector<NodoSeleccionado>& salida) const {
    const int lado = tamanoNodo(nivel);
    const int x0 = ix * lado;
    const int z0 = iz * lado;
    if (!enFrustum(p, nivel, x0, z0)) return;

    const float alcanceHijos = nivel > 0 ? rango(nivel - 1, rangoBase) : 0.0f;
    if (nivel == 0 || !tocaEsfera(nivel, x0, z0, p.camara, alcanceHijos)) {
        salida.push_back({x0, z0, lado, nivel, -1});
        return;
    }
    const int ladoHijo = lado / 2;
    for (int q = 0; q < 4; ++q) {
        const int cix = ix * 2 + (q & 1);
        const int ciz = iz * 2 + (q >> 1);
        const int cx0 = cix * ladoHijo;
        const int cz0 = ciz * ladoHijo;
        if (tocaEsfera(nivel - 1, cx0, cz0, p.camara, alcanceHijos)) {
            seleccionarNodo(p, rangoBase, nivel - 1, cix, ciz, salida);
        } else if (enFrustum(p, nivel - 1, cx0, cz0)) {
            // Fuera del alcance del nivel de abajo: ese cuarto se dibuja con
            // la grilla del padre.
            salida.push_back({x0, z0, lado, nivel, q});
        }
    }
}

void QuadtreeTerreno::extraerPlanos(const glm::mat4& m, glm::vec4 planos[6]) {
    const glm::vec4 fila0(m[0][0], m[1][0], m[2][0], m[3][0]);
    const glm::vec4 fila1(m[0][1], m[1][1], m[2][1], m[3][1]);
    const glm::vec4 fila2(m[0][2], m[1][2], m[2][2], m[3][2]);
    const glm::vec4 fila3(m[0][3], m[1][3], m[2][3], m[3][3]);
    planos[0] = fila3 + fila0;
    planos[1] = fila3 - fila0;
    planos[2] = fila3 + fila1;
    planos[3] = fila3 - fila1;
    planos[4] = fila3 + fila2;
    planos[5] = fila3 - fila2;
    for (int i = 0; i < 6; ++i) {
        const float largo = glm::length(glm::vec3(planos[i]));
        if (largo > 1e-8f) planos[i] /= largo;
    }
}

void construirGrilla(std::vector<float>& posiciones, std::vector<unsigned int>& indices) {
    constexpr int n = kCeldasGrilla;
    constexpr int mitad = n / 2;
    posiciones.clear();
    indices.clear();
    posiciones.reserve(static_cast<std::size_t>((n + 1) * (n + 1) * 3));
    for (int z = 0; z <= n; ++z) {
        for (int x = 0; x <= n; ++x) {
            posiciones.push_back(static_cast<float>(x) / n);
            posiciones.push_back(0.0f);
            posiciones.push_back(static_cast<float>(z) / n);
        }
    }
    indices.reserve(static_cast<std::size_t>(n * n * 6));
    for (int q = 0; q < 4; ++q) {
        const int xi = (q & 1) * mitad;
        const int zi = (q >> 1) * mitad;
        for (int z = zi; z < zi + mitad; ++z) {
            for (int x = xi; x < xi + mitad; ++x) {
                const unsigned int a = static_cast<unsigned int>(z * (n + 1) + x);
                const unsigned int b = a + 1;
                const unsigned int c = a + static_cast<unsigned int>(n + 1);
                const unsigned int d = c + 1;
                // Diagonal a-d; los dos triangulos miran hacia +Y (CCW).
                indices.insert(indices.end(), {a, c, d, a, d, b});
            }
        }
    }
}

void rangoCuadrante(int cuadrante, unsigned int& inicio, unsigned int& cantidad) {
    constexpr unsigned int porCuadrante = (kCeldasGrilla / 2) * (kCeldasGrilla / 2) * 6;
    if (cuadrante < 0 || cuadrante > 3) {
        inicio = 0;
        cantidad = porCuadrante * 4;
        return;
    }
    inicio = static_cast<unsigned int>(cuadrante) * porCuadrante;
    cantidad = porCuadrante;
}

}  // namespace Cdlod
}  // namespace Rendering
