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
#include "NavGrid2D.h"

#include "../Fisicas/PhysicsEngine.h"
#include "../Objetos/Componentes/Colliders/Collider.h"
#include "../Objetos/GameObject.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <functional>
#include <string>

namespace {

bool esObjetoDinamicoIgnorable(const Collider* col) {
    if (!col) return false;
    const GameObject* owner = col->getOwner();
    if (!owner) return false;
    const std::string tag = owner->getTag();
    return tag == "Enemigo" || tag == "EnemigoMuerto" ||
           tag == "Jugador" || tag == "Player" ||
           tag == "Fauna" || tag == "ZonaComunicacion";
}

bool esObjetoPuerta(const Collider* col) {
    if (!col) return false;
    const GameObject* owner = col->getOwner();
    return owner && owner->getTag() == "Puerta";
}

}  // namespace

void NavGrid2D::limpiar() noexcept {
    ancho_ = 0;
    alto_ = 0;
    celdas_.clear();
    alturas_.clear();
    costeExtra_.clear();
}

std::uint8_t NavGrid2D::estadoCelda(int gx, int gz) const noexcept {
    if (!enRango(gx, gz)) return Bloqueada;
    return celdas_[static_cast<std::size_t>(idx(gx, gz))];
}

void NavGrid2D::mundoAGrid(float wx, float wz, int& gx, int& gz) const noexcept {
    gx = static_cast<int>(std::floor((wx - minX_) / tamCelda_));
    gz = static_cast<int>(std::floor((wz - minZ_) / tamCelda_));
    gx = std::clamp(gx, 0, std::max(0, ancho_ - 1));
    gz = std::clamp(gz, 0, std::max(0, alto_ - 1));
}

void NavGrid2D::gridAMundo(int gx, int gz, float& wx, float& wy, float& wz) const noexcept {
    wx = minX_ + (static_cast<float>(gx) + 0.5f) * tamCelda_;
    wz = minZ_ + (static_cast<float>(gz) + 0.5f) * tamCelda_;
    wy = enRango(gx, gz) ? alturas_[static_cast<std::size_t>(idx(gx, gz))] : 0.0f;
}

void NavGrid2D::calcularCostesBorde() {
    costeExtra_.assign(static_cast<std::size_t>(ancho_ * alto_), 1.0f);
    for (int gz = 0; gz < alto_; ++gz) {
        for (int gx = 0; gx < ancho_; ++gx) {
            const std::size_t id = static_cast<std::size_t>(idx(gx, gz));
            if (celdas_[id] == Bloqueada) continue;
            float factor = (celdas_[id] == Puerta) ? 1.55f : 1.0f;
            bool juntoPared = false;
            for (int dz = -1; dz <= 1 && !juntoPared; ++dz) {
                for (int dx = -1; dx <= 1; ++dx) {
                    if (dx == 0 && dz == 0) continue;
                    if (!esTransitable(gx + dx, gz + dz)) {
                        juntoPared = true;
                        break;
                    }
                }
            }
            if (juntoPared) factor *= 1.25f;
            costeExtra_[id] = factor;
        }
    }
}

void NavGrid2D::configurarManual(float minX, float minZ, float tamCelda,
                                 int ancho, int alto,
                                 const std::vector<std::uint8_t>& estados,
                                 float altura) {
    limpiar();
    if (ancho <= 0 || alto <= 0 || tamCelda <= 1e-3f) return;
    if (static_cast<int>(estados.size()) < ancho * alto) return;
    minX_ = minX;
    minZ_ = minZ;
    tamCelda_ = tamCelda;
    ancho_ = ancho;
    alto_ = alto;
    celdas_.assign(estados.begin(), estados.begin() + ancho * alto);
    alturas_.assign(static_cast<std::size_t>(ancho * alto), altura);
    calcularCostesBorde();
}

bool NavGrid2D::hornear(PhysicsEngine& fisica,
                        float minX, float minZ, float maxX, float maxZ,
                        float tamCelda, float radioAgente,
                        float alturaReferencia) {
    limpiar();
    if (!std::isfinite(minX) || !std::isfinite(minZ) ||
        !std::isfinite(maxX) || !std::isfinite(maxZ)) return false;
    if (maxX <= minX || maxZ <= minZ) return false;
    tamCelda = std::clamp(tamCelda, 0.25f, 4.0f);
    radioAgente = std::clamp(radioAgente, 0.15f, 1.5f);

    const int w = std::clamp(static_cast<int>(std::ceil((maxX - minX) / tamCelda)), 2, 256);
    const int h = std::clamp(static_cast<int>(std::ceil((maxZ - minZ) / tamCelda)), 2, 256);
    minX_ = minX;
    minZ_ = minZ;
    tamCelda_ = tamCelda;
    ancho_ = w;
    alto_ = h;
    celdas_.assign(static_cast<std::size_t>(w * h), Libre);
    alturas_.assign(static_cast<std::size_t>(w * h), alturaReferencia);

    static constexpr float kDirs[4][2] = {{1.0f, 0.0f}, {-1.0f, 0.0f}, {0.0f, 1.0f}, {0.0f, -1.0f}};
    const float alturasSondeo[2] = {0.52f, 1.42f};

    for (int gz = 0; gz < alto_; ++gz) {
        for (int gx = 0; gx < ancho_; ++gx) {
            const float wx = minX_ + (static_cast<float>(gx) + 0.5f) * tamCelda_;
            const float wz = minZ_ + (static_cast<float>(gz) + 0.5f) * tamCelda_;
            const std::size_t id = static_cast<std::size_t>(idx(gx, gz));

            // 1) Altura del suelo bajo la celda
            float ySuelo = alturaReferencia;
            const ResultadoRaycast sueloHit =
                fisica.raycast(wx, alturaReferencia + 5.5f, wz, 0.0f, -1.0f, 0.0f, 12.0f);
            if (sueloHit.impacto && !esObjetoDinamicoIgnorable(sueloHit.collider)) {
                if (sueloHit.normalY >= 0.55f) {
                    ySuelo = sueloHit.puntoY;
                }
            }
            alturas_[id] = ySuelo;

            // 2) Verificar obstaculos horizontales en cruz (desde fuera hacia dentro
            //    para detectar tambien celdas cuyo centro cae dentro de una caja solida)
            bool bloqueada = false;
            bool tienePuerta = false;
            for (float hRel : alturasSondeo) {
                const float yTest = ySuelo + hRel;
                for (const auto& d : kDirs) {
                    const float ox = wx - d[0] * radioAgente;
                    const float oz = wz - d[1] * radioAgente;
                    const ResultadoRaycast hit =
                        fisica.raycast(ox, yTest, oz, d[0], 0.0f, d[1], radioAgente * 2.0f);
                    if (!hit.impacto || esObjetoDinamicoIgnorable(hit.collider)) continue;
                    if (esObjetoPuerta(hit.collider)) {
                        tienePuerta = true;
                    } else {
                        bloqueada = true;
                        break;
                    }
                }
                if (bloqueada) break;
            }
            if (bloqueada) {
                celdas_[id] = Bloqueada;
            } else if (tienePuerta) {
                celdas_[id] = Puerta;
            } else {
                celdas_[id] = Libre;
            }
        }
    }

    calcularCostesBorde();
    return true;
}

bool NavGrid2D::celdaLibreMasCercana(int& gx, int& gz, int radioMax) const noexcept {
    if (esTransitable(gx, gz)) return true;
    int mejorX = gx, mejorZ = gz;
    int mejorDist2 = std::numeric_limits<int>::max();
    for (int r = 1; r <= radioMax; ++r) {
        for (int dz = -r; dz <= r; ++dz) {
            for (int dx = -r; dx <= r; ++dx) {
                if (std::abs(dx) != r && std::abs(dz) != r) continue;
                const int nx = gx + dx, nz = gz + dz;
                if (!esTransitable(nx, nz)) continue;
                const int d2 = dx * dx + dz * dz;
                if (d2 < mejorDist2) {
                    mejorDist2 = d2;
                    mejorX = nx;
                    mejorZ = nz;
                }
            }
        }
        if (mejorDist2 < std::numeric_limits<int>::max()) {
            gx = mejorX;
            gz = mejorZ;
            return true;
        }
    }
    return false;
}

bool NavGrid2D::lineaLibreEnGrid(int x0, int z0, int x1, int z1) const noexcept {
    int dx = std::abs(x1 - x0);
    int dz = std::abs(z1 - z0);
    const int sx = (x0 < x1) ? 1 : -1;
    const int sz = (z0 < z1) ? 1 : -1;
    int err = dx - dz;
    int x = x0, z = z0;
    while (true) {
        if (!esTransitable(x, z)) return false;
        if (x == x1 && z == z1) break;
        const int e2 = 2 * err;
        const int prevX = x, prevZ = z;
        if (e2 > -dz) {
            err -= dz;
            x += sx;
        }
        if (e2 < dx) {
            err += dx;
            z += sz;
        }
        // Evitar cortar esquinas diagonales sobre paredes
        if (x != prevX && z != prevZ) {
            if (!esTransitable(x, prevZ) || !esTransitable(prevX, z)) return false;
        }
    }
    return true;
}

int NavGrid2D::buscarCamino(float ax, float ay, float az,
                            float bx, float by, float bz,
                            std::vector<std::array<float, 3>>& outPuntos,
                            int maxPuntos) const {
    outPuntos.clear();
    if (!valida() || maxPuntos <= 0) return 0;
    (void)ay;
    (void)by;

    int sx = 0, sz = 0, gx = 0, gz = 0;
    mundoAGrid(ax, az, sx, sz);
    mundoAGrid(bx, bz, gx, gz);
    if (!celdaLibreMasCercana(sx, sz, 6) || !celdaLibreMasCercana(gx, gz, 8)) {
        return 0;
    }

    const int n = ancho_ * alto_;
    const int inicio = idx(sx, sz);
    const int meta = idx(gx, gz);
    if (inicio == meta) {
        float wx = 0, wy = 0, wz = 0;
        gridAMundo(gx, gz, wx, wy, wz);
        outPuntos.push_back({wx, wy, wz});
        return 1;
    }

    constexpr float kInf = std::numeric_limits<float>::infinity();
    std::vector<float>& gScore = gScoreBusqueda_;
    std::vector<int>& padre = padreBusqueda_;
    std::vector<std::uint8_t>& cerrado = cerradoBusqueda_;
    gScore.assign(static_cast<std::size_t>(n), kInf);
    padre.assign(static_cast<std::size_t>(n), -1);
    cerrado.assign(static_cast<std::size_t>(n), 0);

    auto heuristica = [&](int x, int z) -> float {
        const float dx = static_cast<float>(std::abs(x - gx));
        const float dz = static_cast<float>(std::abs(z - gz));
        const float mn = std::min(dx, dz);
        const float mx = std::max(dx, dz);
        return mx + 0.41421356f * mn;
    };

    // Cola de prioridad sobre un vector reutilizado: push_heap/pop_heap con
    // std::greater, las mismas operaciones que hace std::priority_queue.
    std::vector<NodoAbierto>& abierta = abiertaBusqueda_;
    abierta.clear();
    const std::greater<NodoAbierto> menorF;
    auto empujar = [&abierta, &menorF](NodoAbierto nodo) {
        abierta.push_back(nodo);
        std::push_heap(abierta.begin(), abierta.end(), menorF);
    };
    gScore[static_cast<std::size_t>(inicio)] = 0.0f;
    empujar({heuristica(sx, sz), inicio});

    static constexpr int kVec[8][2] = {
        {1, 0}, {-1, 0}, {0, 1}, {0, -1},
        {1, 1}, {1, -1}, {-1, 1}, {-1, -1},
    };
    static constexpr float kPaso[8] = {
        1.0f, 1.0f, 1.0f, 1.0f,
        1.41421356f, 1.41421356f, 1.41421356f, 1.41421356f,
    };

    bool hallado = false;
    int mejorCercano = inicio;
    float mejorH = heuristica(sx, sz);

    while (!abierta.empty()) {
        std::pop_heap(abierta.begin(), abierta.end(), menorF);
        const NodoAbierto cur = abierta.back();
        abierta.pop_back();
        const int u = cur.id;
        if (cerrado[static_cast<std::size_t>(u)]) continue;
        cerrado[static_cast<std::size_t>(u)] = 1;
        if (u == meta) {
            hallado = true;
            break;
        }
        const int ux = u % ancho_;
        const int uz = u / ancho_;
        const float hCur = heuristica(ux, uz);
        if (hCur < mejorH) {
            mejorH = hCur;
            mejorCercano = u;
        }
        for (int k = 0; k < 8; ++k) {
            const int vx = ux + kVec[k][0];
            const int vz = uz + kVec[k][1];
            if (!esTransitable(vx, vz)) continue;
            // Impedir atajos diagonales rozando esquinas bloqueadas
            if (k >= 4 && (!esTransitable(vx, uz) || !esTransitable(ux, vz))) continue;
            // Bloquear escalones verticales imposibles (> 1.15m en una celda)
            const int v = idx(vx, vz);
            if (std::fabs(alturas_[static_cast<std::size_t>(v)] -
                          alturas_[static_cast<std::size_t>(u)]) > 1.15f) {
                continue;
            }
            if (cerrado[static_cast<std::size_t>(v)]) continue;
            const float tentG = gScore[static_cast<std::size_t>(u)] +
                                kPaso[k] * costeExtra_[static_cast<std::size_t>(v)];
            if (tentG < gScore[static_cast<std::size_t>(v)]) {
                gScore[static_cast<std::size_t>(v)] = tentG;
                padre[static_cast<std::size_t>(v)] = u;
                empujar({tentG + heuristica(vx, vz), v});
            }
        }
    }

    const int destinoFinal = hallado ? meta : mejorCercano;
    std::vector<std::pair<int, int>>& rutaCeldas = rutaCeldasBusqueda_;
    rutaCeldas.clear();
    for (int cur = destinoFinal; cur != -1; cur = padre[static_cast<std::size_t>(cur)]) {
        rutaCeldas.push_back({cur % ancho_, cur / ancho_});
        if (cur == inicio) break;
    }
    std::reverse(rutaCeldas.begin(), rutaCeldas.end());
    if (rutaCeldas.empty()) return 0;

    // Suavizado por linea de vista sobre la rejilla (string pulling)
    std::vector<std::pair<int, int>>& suavizada = suavizadaBusqueda_;
    suavizada.clear();
    suavizada.push_back(rutaCeldas.front());
    std::size_t ancla = 0;
    while (ancla + 1 < rutaCeldas.size()) {
        std::size_t mejorSig = ancla + 1;
        for (std::size_t j = rutaCeldas.size() - 1; j > ancla + 1; --j) {
            if (lineaLibreEnGrid(rutaCeldas[ancla].first, rutaCeldas[ancla].second,
                                 rutaCeldas[j].first, rutaCeldas[j].second)) {
                mejorSig = j;
                break;
            }
        }
        suavizada.push_back(rutaCeldas[mejorSig]);
        ancla = mejorSig;
    }

    // Omitir el punto de partida si hay mas de 1 punto para devolver directo el primer waypoint
    const std::size_t startIdx = (suavizada.size() > 1) ? 1 : 0;
    for (std::size_t i = startIdx; i < suavizada.size() && static_cast<int>(outPuntos.size()) < maxPuntos; ++i) {
        float wx = 0, wy = 0, wz = 0;
        gridAMundo(suavizada[i].first, suavizada[i].second, wx, wy, wz);
        outPuntos.push_back({wx, wy, wz});
    }
    return static_cast<int>(outPuntos.size());
}
