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
#include "LoteEstatico.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <unordered_set>

#include <glm/gtc/type_ptr.hpp>

#include "../../Assets/Mallas/Mesh.h"

namespace Rendering {

namespace {

constexpr std::uint64_t kFnvOffset = 14695981039346656037ULL;
constexpr std::uint64_t kFnvPrime = 1099511628211ULL;

void mezclarBytes(std::uint64_t& h, const void* data, std::size_t len) noexcept {
    const auto* p = static_cast<const unsigned char*>(data);
    for (std::size_t i = 0; i < len; ++i) {
        h ^= static_cast<std::uint64_t>(p[i]);
        h *= kFnvPrime;
    }
}

template <typename T>
void mezclarPod(std::uint64_t& h, const T& v) noexcept {
    mezclarBytes(h, &v, sizeof(T));
}

bool mat3Finita(const glm::mat3& m) noexcept {
    const float* p = glm::value_ptr(m);
    for (int i = 0; i < 9; ++i) {
        if (!std::isfinite(p[i])) return false;
    }
    return true;
}

std::uint8_t flagsDeMalla(const Mesh* m) noexcept {
    if (!m) return 0u;
    std::uint8_t f = 0u;
    if (m->hasUvs()) f |= 1u;
    if (m->hasTangents()) f |= 2u;
    if (!m->uvs2.empty() && m->uvs2.size() == m->vertices.size()) f |= 4u;
    return f;
}

int celdaCoord(float v) noexcept {
    return static_cast<int>(std::floor(v / CacheLotesEstaticos::kTamCelda));
}

}  // namespace

std::size_t HashClaveLoteEstatico::operator()(const ClaveLoteEstatico& k) const noexcept {
    std::uint64_t h = kFnvOffset;
    mezclarPod(h, k.celdaX);
    mezclarPod(h, k.celdaZ);
    mezclarPod(h, k.firmaMaterial);
    mezclarPod(h, k.prioridadRender);
    mezclarPod(h, k.flagsAtributos);
    mezclarPod(h, k.particion);
    return static_cast<std::size_t>(h);
}

std::uint64_t huellaPiezasLote(const std::vector<PiezaLoteEstatico>& piezas) noexcept {
    std::uint64_t h = kFnvOffset;
    const std::size_t n = piezas.size();
    mezclarPod(h, n);
    for (const PiezaLoteEstatico& p : piezas) {
        mezclarPod(h, p.idObjeto);
        const std::uint64_t idMalla = p.malla ? p.malla->idInstancia : 0u;
        mezclarPod(h, idMalla);
        mezclarPod(h, p.indiceInicio);
        mezclarPod(h, p.indiceCantidad);
        mezclarPod(h, p.firmaMaterial);
        // Normalizar -0.0f a +0.0f para estabilidad del hash.
        float matNorm[16];
        for (int i = 0; i < 16; ++i) {
            matNorm[i] = (p.modelo[i] == 0.0f) ? 0.0f : p.modelo[i];
        }
        mezclarBytes(h, matNorm, sizeof(matNorm));
    }
    return h;
}

std::shared_ptr<Mesh> hornearLoteEstatico(const std::vector<PiezaLoteEstatico>& piezas,
                                          const std::string& nombreSubMalla) {
    auto out = std::make_shared<Mesh>();
    out->name = "LoteEstatico";
    if (piezas.empty()) return out;

    const std::uint8_t flags = flagsDeMalla(piezas.front().malla);
    const bool conUvs = (flags & 1u) != 0u;
    const bool conTangentes = (flags & 2u) != 0u;
    const bool conUvs2 = (flags & 4u) != 0u;

    std::size_t estIndices = 0;
    for (const PiezaLoteEstatico& p : piezas) estIndices += p.indiceCantidad;
    out->indices.reserve(estIndices);

    std::unordered_map<unsigned int, unsigned int> remap;
    for (const PiezaLoteEstatico& p : piezas) {
        const Mesh* src = p.malla;
        if (!src || !src->hasNormals() || p.indiceCantidad < 3) continue;
        if (static_cast<std::size_t>(p.indiceInicio) + p.indiceCantidad > src->indices.size()) {
            continue;
        }

        const glm::mat4 M = glm::make_mat4(p.modelo);
        const glm::mat3 M3(M);
        const bool espejada = glm::determinant(M3) < 0.0f;
        glm::mat3 N3 = glm::transpose(glm::inverse(M3));
        if (!mat3Finita(N3)) N3 = glm::mat3(1.0f);

        remap.clear();
        const unsigned int fin = p.indiceInicio + p.indiceCantidad;
        const unsigned int finTris = p.indiceInicio + (p.indiceCantidad / 3u) * 3u;
        for (unsigned int i = p.indiceInicio; i < finTris; i += 3u) {
            unsigned int tri[3] = {src->indices[i], src->indices[i + 1u], src->indices[i + 2u]};
            if (espejada) std::swap(tri[1], tri[2]);

            bool valido = true;
            for (int k = 0; k < 3; ++k) {
                if (tri[k] >= src->vertices.size()) {
                    valido = false;
                    break;
                }
            }
            if (!valido) continue;

            for (int k = 0; k < 3; ++k) {
                const unsigned int srcIdx = tri[k];
                auto it = remap.find(srcIdx);
                if (it != remap.end()) {
                    out->indices.push_back(it->second);
                    continue;
                }
                const unsigned int dstIdx = static_cast<unsigned int>(out->vertices.size());
                remap.emplace(srcIdx, dstIdx);

                const vec3& sv = src->vertices[srcIdx];
                const glm::vec4 wp = M * glm::vec4(sv.x, sv.y, sv.z, 1.0f);
                out->vertices.push_back({wp.x, wp.y, wp.z});

                const vec3& sn = src->normals[srcIdx];
                glm::vec3 wn = N3 * glm::vec3(sn.x, sn.y, sn.z);
                const float nLen = glm::length(wn);
                if (nLen > 1e-6f) wn /= nLen;
                else wn = glm::vec3(0.0f, 1.0f, 0.0f);
                out->normals.push_back({wn.x, wn.y, wn.z});

                if (conUvs) out->uvs.push_back(src->uvs[srcIdx]);
                if (conUvs2) out->uvs2.push_back(src->uvs2[srcIdx]);
                if (conTangentes) {
                    const vec3& st = src->tangents[srcIdx];
                    const vec3& sb = src->bitangents[srcIdx];
                    glm::vec3 wt = M3 * glm::vec3(st.x, st.y, st.z);
                    glm::vec3 wb = M3 * glm::vec3(sb.x, sb.y, sb.z);
                    const float tLen = glm::length(wt);
                    const float bLen = glm::length(wb);
                    if (tLen > 1e-6f) wt /= tLen;
                    if (bLen > 1e-6f) wb /= bLen;
                    out->tangents.push_back({wt.x, wt.y, wt.z});
                    out->bitangents.push_back({wb.x, wb.y, wb.z});
                }
                out->indices.push_back(dstIdx);
            }
        }
        (void)fin;
    }

    if (!out->indices.empty()) {
        SubMalla sub;
        sub.nombreMaterial = nombreSubMalla;
        sub.indiceInicio = 0;
        sub.indiceCantidad = static_cast<unsigned int>(out->indices.size());
        out->subMallas.push_back(std::move(sub));
    }
    return out;
}

CacheLotesEstaticos::Resultado CacheLotesEstaticos::construir(
    const std::vector<PiezaLoteEstatico>& piezas,
    const std::function<void(std::uint64_t)>& alDescartarMalla) {
    Resultado res;
    ++cuadro_;

    if (piezas.empty()) {
        // Purgar lotes obsoletos tras algunos cuadros sin uso.
        if (entradas_.size() > 64) limpiar(alDescartarMalla);
        return res;
    }

    // 1. Agrupar por (celdaXZ, material, prioridad, atributos) en orden estable.
    std::vector<ClaveLoteEstatico> ordenClaves;
    std::unordered_map<ClaveLoteEstatico, std::vector<PiezaLoteEstatico>, HashClaveLoteEstatico>
        gruposBase;

    for (const PiezaLoteEstatico& p : piezas) {
        if (!p.malla || !p.malla->hasNormals() || p.indiceCantidad < 3) {
            res.noAgrupados.push_back(p.indiceOrigen);
            continue;
        }
        ClaveLoteEstatico clave;
        clave.celdaX = celdaCoord(p.centroMundo.x);
        clave.celdaZ = celdaCoord(p.centroMundo.z);
        clave.firmaMaterial = p.firmaMaterial;
        clave.prioridadRender = p.prioridadRender;
        clave.flagsAtributos = flagsDeMalla(p.malla);
        clave.particion = 0;
        auto it = gruposBase.find(clave);
        if (it == gruposBase.end()) {
            ordenClaves.push_back(clave);
            gruposBase.emplace(clave, std::vector<PiezaLoteEstatico>{p});
        } else {
            it->second.push_back(p);
        }
    }

    // 2. Particionar grupos grandes para respetar kMaxVerticesLote y emitir
    //    solo lotes con >= 2 piezas (las solitarias se dibujan directo).
    for (const ClaveLoteEstatico& claveBase : ordenClaves) {
        const auto& lista = gruposBase[claveBase];
        if (lista.size() < 2) {
            res.noAgrupados.push_back(lista.front().indiceOrigen);
            continue;
        }

        int particion = 0;
        std::size_t idx = 0;
        while (idx < lista.size()) {
            std::vector<PiezaLoteEstatico> bloque;
            std::size_t vertsEst = 0;
            while (idx < lista.size()) {
                const std::size_t vPieza =
                    std::min<std::size_t>(lista[idx].malla->vertices.size(),
                                          static_cast<std::size_t>(lista[idx].indiceCantidad));
                if (!bloque.empty() && vertsEst + vPieza > kMaxVerticesLote) break;
                // Evitar dejar 1 sola pieza huerfana al final de una particion.
                if (bloque.size() >= 2 && idx + 2 == lista.size()) {
                    const std::size_t vUlt =
                        std::min<std::size_t>(lista[idx + 1].malla->vertices.size(),
                                              static_cast<std::size_t>(lista[idx + 1].indiceCantidad));
                    if (vertsEst + vPieza + vUlt > kMaxVerticesLote) break;
                }
                bloque.push_back(lista[idx]);
                vertsEst += vPieza;
                ++idx;
            }
            if (bloque.size() < 2) {
                for (const auto& p : bloque) res.noAgrupados.push_back(p.indiceOrigen);
                continue;
            }

            ClaveLoteEstatico clave = claveBase;
            clave.particion = particion++;
            const std::uint64_t huella = huellaPiezasLote(bloque);

            auto itCache = entradas_.find(clave);
            std::shared_ptr<Mesh> mallaHorneada;
            if (itCache != entradas_.end() && itCache->second.huella == huella &&
                itCache->second.malla && !itCache->second.malla->isEmpty()) {
                itCache->second.ultimoUso = cuadro_;
                mallaHorneada = itCache->second.malla;
                ++res.lotesReutilizados;
            } else {
                if (itCache != entradas_.end() && itCache->second.malla && alDescartarMalla) {
                    alDescartarMalla(itCache->second.malla->idInstancia);
                }
                mallaHorneada = hornearLoteEstatico(bloque, bloque.front().nombreMaterial);
                if (!mallaHorneada || mallaHorneada->isEmpty()) {
                    for (const auto& p : bloque) res.noAgrupados.push_back(p.indiceOrigen);
                    continue;
                }
                Entrada nueva;
                nueva.huella = huella;
                nueva.malla = mallaHorneada;
                nueva.ultimoUso = cuadro_;
                entradas_[clave] = std::move(nueva);
                ++res.lotesReconstruidos;
            }

            // Contar objetos distintos representados en este lote y distancia mas lejana.
            std::unordered_set<std::size_t> origenesUnicos;
            float distLejana = 0.0f;
            for (const auto& p : bloque) {
                origenesUnicos.insert(p.indiceOrigen);
                distLejana = (distLejana < 0.0f || p.distanciaLejana < 0.0f)
                                 ? -1.0f
                                 : std::max(distLejana, p.distanciaLejana);
            }

            LoteEstaticoHorneado lote;
            lote.malla = std::move(mallaHorneada);
            lote.indiceRepresentante = bloque.front().indiceOrigen;
            lote.cantidadObjetos = static_cast<std::uint32_t>(origenesUnicos.size());
            lote.distanciaLejana = distLejana;
            res.lotes.push_back(std::move(lote));
        }
    }

    // 3. Eviccion perezosa de entradas sin usar por > 120 cuadros (p.ej. al
    //    mover la camara lejos o al editar la escena).
    constexpr std::uint64_t kVidaSinUso = 120;
    for (auto it = entradas_.begin(); it != entradas_.end();) {
        if (cuadro_ > it->second.ultimoUso + kVidaSinUso) {
            if (it->second.malla && alDescartarMalla) {
                alDescartarMalla(it->second.malla->idInstancia);
            }
            it = entradas_.erase(it);
        } else {
            ++it;
        }
    }

    return res;
}

std::size_t CacheLotesEstaticos::bytesEnCache() const noexcept {
    std::size_t bytes = 0;
    for (const auto& kv : entradas_) {
        const Mesh* m = kv.second.malla.get();
        if (!m) continue;
        bytes += m->vertices.size() * sizeof(vec3) + m->normals.size() * sizeof(vec3) +
                 m->uvs.size() * sizeof(m->uvs[0]) + m->uvs2.size() * sizeof(m->uvs2[0]) +
                 m->tangents.size() * sizeof(vec3) + m->bitangents.size() * sizeof(vec3) +
                 m->indices.size() * sizeof(unsigned int);
    }
    return bytes;
}

void CacheLotesEstaticos::limpiar(const std::function<void(std::uint64_t)>& alDescartarMalla) {
    if (alDescartarMalla) {
        for (const auto& kv : entradas_) {
            if (kv.second.malla) alDescartarMalla(kv.second.malla->idInstancia);
        }
    }
    entradas_.clear();
}

CacheLotesEstaticos& CacheLotesPorVista::vista(IdVista id) {
    if (!id) return principal_;
    return previas_[id];
}

void CacheLotesPorVista::conservarVistas(
    const std::vector<IdVista>& vivas,
    const std::function<void(std::uint64_t)>& alDescartarMalla) {
    for (auto it = previas_.begin(); it != previas_.end();) {
        if (std::find(vivas.begin(), vivas.end(), it->first) == vivas.end()) {
            it->second.limpiar(alDescartarMalla);
            it = previas_.erase(it);
        } else {
            ++it;
        }
    }
}

void CacheLotesPorVista::limpiar(const std::function<void(std::uint64_t)>& alDescartarMalla) {
    principal_.limpiar(alDescartarMalla);
    for (auto& kv : previas_) kv.second.limpiar(alDescartarMalla);
    previas_.clear();
}

std::size_t CacheLotesPorVista::cantidadEnCache() const noexcept {
    std::size_t n = principal_.cantidadEnCache();
    for (const auto& kv : previas_) n += kv.second.cantidadEnCache();
    return n;
}

std::size_t CacheLotesPorVista::bytesEnCache() const noexcept {
    std::size_t n = principal_.bytesEnCache();
    for (const auto& kv : previas_) n += kv.second.bytesEnCache();
    return n;
}

}  // namespace Rendering
