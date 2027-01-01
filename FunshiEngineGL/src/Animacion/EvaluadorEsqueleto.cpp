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
#include "EvaluadorEsqueleto.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>

#include <glm/gtc/matrix_transform.hpp>

namespace {

struct TrsLocal {
    glm::vec3 pos{0.0f};
    glm::quat rot{1.0f, 0.0f, 0.0f, 0.0f};
    glm::vec3 esc{1.0f};
};

float tiempoEnTicks(const ClipEsqueletico& clip, float tiempoSegundos,
                    bool bucle) {
    if (clip.duracionTicks <= 0.0f) return 0.0f;
    const float tps = clip.ticksPorSegundo > 0.0f ? clip.ticksPorSegundo : 25.0f;
    float ticks = tiempoSegundos * tps;
    if (bucle) {
        ticks = std::fmod(ticks, clip.duracionTicks);
        if (ticks < 0.0f) ticks += clip.duracionTicks;
    } else {
        ticks = std::min(std::max(ticks, 0.0f), clip.duracionTicks);
    }
    return ticks;
}

constexpr std::uint8_t kPosicionesOrdenadas = 1;
constexpr std::uint8_t kRotacionesOrdenadas = 2;
constexpr std::uint8_t kEscalasOrdenadas = 4;

// true si los tiempos de las claves no decrecen y ninguno es NaN.
template <class Clave>
bool clavesOrdenadas(const std::vector<Clave>& claves) {
    float previo = -std::numeric_limits<float>::infinity();
    for (const Clave& c : claves) {
        if (!(c.tiempo >= previo)) return false;
        previo = c.tiempo;
    }
    return true;
}

// Desde esta cantidad de claves conviene la busqueda binaria.
constexpr std::size_t kMinClavesBusquedaBinaria = 8;

// Primer tramo [i, i + 1] con ticks < claves[i + 1].tiempo, o
// claves.size() - 1 si no hay ninguno. Con claves ordenadas (y suficientes)
// lo busca por busqueda binaria, con el mismo resultado que el recorrido
// lineal.
template <class Clave>
std::size_t buscarTramo(const std::vector<Clave>& claves, float ticks, bool ordenadas) {
    if (ordenadas && claves.size() >= kMinClavesBusquedaBinaria) {
        const auto it = std::upper_bound(
            claves.begin() + 1, claves.end(), ticks,
            [](float t, const Clave& c) { return t < c.tiempo; });
        return static_cast<std::size_t>(it - claves.begin()) - 1;
    }
    for (std::size_t i = 0; i + 1 < claves.size(); ++i) {
        if (ticks < claves[i + 1].tiempo) return i;
    }
    return claves.size() - 1;
}

glm::vec3 muestrearVec3(const std::vector<ClaveVec3>& claves, float ticks,
                        const glm::vec3& porDefecto, bool ordenadas) {
    if (claves.empty()) return porDefecto;
    if (claves.size() == 1 || ticks <= claves.front().tiempo)
        return claves.front().valor;
    if (ticks >= claves.back().tiempo) return claves.back().valor;
    const std::size_t i = buscarTramo(claves, ticks, ordenadas);
    if (i + 1 >= claves.size()) return claves.back().valor;
    const float span = claves[i + 1].tiempo - claves[i].tiempo;
    const float f = span > 1e-6f ? (ticks - claves[i].tiempo) / span : 0.0f;
    return glm::mix(claves[i].valor, claves[i + 1].valor, f);
}

glm::quat muestrearQuat(const std::vector<ClaveQuat>& claves, float ticks,
                        bool ordenadas) {
    if (claves.empty()) return glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
    if (claves.size() == 1 || ticks <= claves.front().tiempo)
        return glm::normalize(claves.front().valor);
    if (ticks >= claves.back().tiempo)
        return glm::normalize(claves.back().valor);
    const std::size_t i = buscarTramo(claves, ticks, ordenadas);
    if (i + 1 >= claves.size()) return glm::normalize(claves.back().valor);
    const float span = claves[i + 1].tiempo - claves[i].tiempo;
    const float f = span > 1e-6f ? (ticks - claves[i].tiempo) / span : 0.0f;
    return glm::normalize(
        glm::slerp(glm::normalize(claves[i].valor),
                   glm::normalize(claves[i + 1].valor), f));
}

TrsLocal descomponerMat4(const glm::mat4& m) {
    TrsLocal trs;
    trs.pos = glm::vec3(m[3]);
    glm::vec3 col0(m[0]);
    glm::vec3 col1(m[1]);
    glm::vec3 col2(m[2]);
    trs.esc.x = glm::length(col0);
    trs.esc.y = glm::length(col1);
    trs.esc.z = glm::length(col2);
    if (trs.esc.x > 1e-6f) col0 /= trs.esc.x;
    if (trs.esc.y > 1e-6f) col1 /= trs.esc.y;
    if (trs.esc.z > 1e-6f) col2 /= trs.esc.z;
    glm::mat3 rotMat(col0, col1, col2);
    trs.rot = glm::normalize(glm::quat_cast(rotMat));
    return trs;
}

glm::mat4 componerMat4(const TrsLocal& trs) {
    const glm::mat4 t = glm::translate(glm::mat4(1.0f), trs.pos);
    const glm::mat4 r = glm::mat4_cast(trs.rot);
    const glm::mat4 s = glm::scale(glm::mat4(1.0f), trs.esc);
    return t * r * s;
}

// `ordenadas` indica con los bits k*Ordenadas que listas de claves estan
// ordenadas por tiempo.
TrsLocal muestrearCanal(const CanalHueso& canal, float ticks, std::uint8_t ordenadas) {
    TrsLocal trs;
    trs.pos = muestrearVec3(canal.posiciones, ticks, glm::vec3(0.0f),
                            (ordenadas & kPosicionesOrdenadas) != 0);
    trs.rot = muestrearQuat(canal.rotaciones, ticks,
                            (ordenadas & kRotacionesOrdenadas) != 0);
    trs.esc = muestrearVec3(canal.escalas, ticks, glm::vec3(1.0f),
                            (ordenadas & kEscalasOrdenadas) != 0);
    return trs;
}

// Canales del clip ordenados por nombre de nodo y, entre nombres iguales, por
// posicion en el clip. Reutiliza la capacidad de `indice`.
void indexarCanales(const ClipEsqueletico* clip,
                    std::vector<std::pair<const std::string*, const CanalHueso*>>& indice) {
    indice.clear();
    if (!clip) return;
    indice.reserve(clip->canales.size());
    for (const CanalHueso& c : clip->canales) indice.emplace_back(&c.nombreNodo, &c);
    // Los canales viven en el mismo vector: comparar sus direcciones es
    // comparar su posicion en el clip.
    std::sort(indice.begin(), indice.end(), [](const auto& a, const auto& b) {
        const int cmp = a.first->compare(*b.first);
        return cmp < 0 || (cmp == 0 && a.second < b.second);
    });
}

// Canal del nodo `nombre`: si el clip trae varios para el mismo nodo, el
// ultimo (como al indexarlos en un mapa donde cada uno pisa al anterior).
const CanalHueso* buscarCanal(
    const std::vector<std::pair<const std::string*, const CanalHueso*>>& indice,
    const std::string& nombre) {
    auto it = std::upper_bound(
        indice.begin(), indice.end(), nombre,
        [](const std::string& n, const auto& e) { return n < *e.first; });
    if (it == indice.begin()) return nullptr;
    --it;
    return *it->first == nombre ? it->second : nullptr;
}

int encontrarIndiceNodoRaizHueso(const DatosEsqueleto& esqueleto) {
    for (std::size_t i = 0; i < esqueleto.nodos.size(); ++i) {
        const NodoEsqueleto& nodo = esqueleto.nodos[i];
        if (nodo.indiceHueso < 0) continue;
        bool padreEsHueso = false;
        int p = nodo.indicePadre;
        while (p >= 0 && static_cast<std::size_t>(p) < esqueleto.nodos.size()) {
            if (esqueleto.nodos[static_cast<std::size_t>(p)].indiceHueso >= 0) {
                padreEsHueso = true;
                break;
            }
            p = esqueleto.nodos[static_cast<std::size_t>(p)].indicePadre;
        }
        if (!padreEsHueso) return static_cast<int>(i);
    }
    return -1;
}

using IndiceCanales = std::vector<std::pair<const std::string*, const CanalHueso*>>;

// Canal de cada nodo para un clip: sale de la tabla de la cache o, sin cache,
// de buscar por nombre en el indice de canales ordenado.
struct CanalesDeClip {
    const ClipEsqueletico* clip = nullptr;
    const std::vector<int>* porNodo = nullptr;
    const std::vector<std::uint8_t>* ordenadas = nullptr;
    const IndiceCanales* indice = nullptr;

    // Bits de claves ordenadas del canal (0 sin cache: busqueda lineal).
    std::uint8_t ordenDe(const CanalHueso& canal) const {
        return ordenadas ? (*ordenadas)[static_cast<std::size_t>(&canal - clip->canales.data())]
                         : std::uint8_t{0};
    }

    const CanalHueso* canalDe(std::size_t nodo, const std::string& nombre) const {
        if (porNodo) {
            const int c = (*porNodo)[nodo];
            return c >= 0 ? &clip->canales[static_cast<std::size_t>(c)] : nullptr;
        }
        return indice ? buscarCanal(*indice, nombre) : nullptr;
    }
};

// Prepara la busqueda de canales del clip `indiceClip` (`clip` es nullptr si
// el indice no es valido). Con cache, calcula una sola vez por clip el canal
// de cada nodo usando `indice` como memoria de trabajo; sin cache, deja en
// `indice` los canales ordenados por nombre.
CanalesDeClip prepararCanales(const DatosEsqueleto& esqueleto, int indiceClip,
                              const ClipEsqueletico* clip, IndiceCanales& indice,
                              EvaluadorEsqueleto::CacheEsqueleto* cache) {
    CanalesDeClip canales;
    canales.clip = clip;
    if (!cache || !clip) {
        indexarCanales(clip, indice);
        canales.indice = &indice;
        return canales;
    }
    if (cache->clips.size() < esqueleto.clips.size())
        cache->clips.resize(esqueleto.clips.size());
    EvaluadorEsqueleto::CacheEsqueleto::Clip& entrada =
        cache->clips[static_cast<std::size_t>(indiceClip)];
    if (!entrada.calculado) {
        indexarCanales(clip, indice);
        entrada.canalPorNodo.assign(esqueleto.nodos.size(), -1);
        for (std::size_t i = 0; i < esqueleto.nodos.size(); ++i) {
            if (const CanalHueso* c = buscarCanal(indice, esqueleto.nodos[i].nombre))
                entrada.canalPorNodo[i] = static_cast<int>(c - clip->canales.data());
        }
        entrada.clavesOrdenadas.assign(clip->canales.size(), 0);
        for (std::size_t c = 0; c < clip->canales.size(); ++c) {
            const CanalHueso& canal = clip->canales[c];
            std::uint8_t bits = 0;
            if (clavesOrdenadas(canal.posiciones)) bits |= kPosicionesOrdenadas;
            if (clavesOrdenadas(canal.rotaciones)) bits |= kRotacionesOrdenadas;
            if (clavesOrdenadas(canal.escalas)) bits |= kEscalasOrdenadas;
            entrada.clavesOrdenadas[c] = bits;
        }
        entrada.calculado = true;
    }
    canales.porNodo = &entrada.canalPorNodo;
    canales.ordenadas = &entrada.clavesOrdenadas;
    return canales;
}

// Nodo raiz de los huesos, tomado de la cache (y guardado en ella) si la hay.
int indiceNodoRaiz(const DatosEsqueleto& esqueleto,
                   EvaluadorEsqueleto::CacheEsqueleto* cache) {
    if (!cache) return encontrarIndiceNodoRaizHueso(esqueleto);
    if (!cache->raizCalculada) {
        cache->indiceNodoRaiz = encontrarIndiceNodoRaizHueso(esqueleto);
        cache->raizCalculada = true;
    }
    return cache->indiceNodoRaiz;
}

}  // namespace

void EvaluadorEsqueleto::evaluarPose(const DatosEsqueleto& esqueleto,
                                     int indiceClip, float tiempoSegundos,
                                     bool bucle,
                                     std::vector<glm::mat4>& outMatrices,
                                     std::vector<glm::mat4>* outGlobalesHuesos,
                                     bool ignorarRootMotion,
                                     Memoria* memoria,
                                     CacheEsqueleto* cache) {
    const std::size_t numHuesos =
        std::min<std::size_t>(esqueleto.huesos.size(), kMaxHuesos);
    outMatrices.assign(numHuesos, glm::mat4(1.0f));
    if (outGlobalesHuesos) outGlobalesHuesos->assign(numHuesos, glm::mat4(1.0f));
    if (numHuesos == 0 || esqueleto.nodos.empty()) return;

    const ClipEsqueletico* clip =
        (indiceClip >= 0 &&
         static_cast<std::size_t>(indiceClip) < esqueleto.clips.size())
            ? &esqueleto.clips[static_cast<std::size_t>(indiceClip)]
            : nullptr;
    const float ticks = clip ? tiempoEnTicks(*clip, tiempoSegundos, bucle) : 0.0f;
    Memoria memoriaPropia;
    Memoria& mem = memoria ? *memoria : memoriaPropia;
    const CanalesDeClip canales =
        prepararCanales(esqueleto, indiceClip, clip, mem.canalesA, cache);
    const int idxRaiz = ignorarRootMotion ? indiceNodoRaiz(esqueleto, cache) : -1;

    std::vector<glm::mat4>& globales = mem.globales;
    globales.assign(esqueleto.nodos.size(), glm::mat4(1.0f));
    for (std::size_t i = 0; i < esqueleto.nodos.size(); ++i) {
        const NodoEsqueleto& nodo = esqueleto.nodos[i];
        glm::mat4 local = nodo.transformLocal;
        if (const CanalHueso* canal = canales.canalDe(i, nodo.nombre)) {
            TrsLocal trs = muestrearCanal(*canal, ticks, canales.ordenDe(*canal));
            if (ignorarRootMotion && static_cast<int>(i) == idxRaiz) {
                trs.pos = glm::vec3(nodo.transformLocal[3]);
            }
            local = componerMat4(trs);
        }

        const glm::mat4 padre =
            (nodo.indicePadre >= 0 &&
             static_cast<std::size_t>(nodo.indicePadre) < i)
                ? globales[static_cast<std::size_t>(nodo.indicePadre)]
                : glm::mat4(1.0f);
        globales[i] = padre * local;

        if (nodo.indiceHueso >= 0 &&
            static_cast<std::size_t>(nodo.indiceHueso) < numHuesos) {
            const glm::mat4 poseHueso = esqueleto.inversaRaizGlobal * globales[i];
            if (outGlobalesHuesos) {
                (*outGlobalesHuesos)[static_cast<std::size_t>(nodo.indiceHueso)] = poseHueso;
            }
            outMatrices[static_cast<std::size_t>(nodo.indiceHueso)] =
                poseHueso *
                esqueleto.huesos[static_cast<std::size_t>(nodo.indiceHueso)]
                    .offsetMatrix;
        }
    }
}

void EvaluadorEsqueleto::evaluarPoseConBlend(
    const DatosEsqueleto& esqueleto, int indiceClipA, float tiempoA,
    bool bucleA, int indiceClipB, float tiempoB, bool bucleB, float factorBlend,
    std::vector<glm::mat4>& outMatrices,
    std::vector<glm::mat4>* outGlobalesHuesos,
    bool ignorarRootMotion,
    Memoria* memoria,
    CacheEsqueleto* cache) {
    const float f = std::min(std::max(factorBlend, 0.0f), 1.0f);
    if (f <= 1e-5f || indiceClipB < 0) {
        evaluarPose(esqueleto, indiceClipA, tiempoA, bucleA, outMatrices,
                    outGlobalesHuesos, ignorarRootMotion, memoria, cache);
        return;
    }
    if (f >= 1.0f - 1e-5f || indiceClipA < 0) {
        evaluarPose(esqueleto, indiceClipB, tiempoB, bucleB, outMatrices,
                    outGlobalesHuesos, ignorarRootMotion, memoria, cache);
        return;
    }

    const std::size_t numHuesos =
        std::min<std::size_t>(esqueleto.huesos.size(), kMaxHuesos);
    outMatrices.assign(numHuesos, glm::mat4(1.0f));
    if (outGlobalesHuesos) outGlobalesHuesos->assign(numHuesos, glm::mat4(1.0f));
    if (numHuesos == 0 || esqueleto.nodos.empty()) return;

    const ClipEsqueletico* clipA =
        static_cast<std::size_t>(indiceClipA) < esqueleto.clips.size()
            ? &esqueleto.clips[static_cast<std::size_t>(indiceClipA)]
            : nullptr;
    const ClipEsqueletico* clipB =
        static_cast<std::size_t>(indiceClipB) < esqueleto.clips.size()
            ? &esqueleto.clips[static_cast<std::size_t>(indiceClipB)]
            : nullptr;
    const float ticksA = clipA ? tiempoEnTicks(*clipA, tiempoA, bucleA) : 0.0f;
    const float ticksB = clipB ? tiempoEnTicks(*clipB, tiempoB, bucleB) : 0.0f;
    Memoria memoriaPropia;
    Memoria& mem = memoria ? *memoria : memoriaPropia;
    const CanalesDeClip canalesA =
        prepararCanales(esqueleto, indiceClipA, clipA, mem.canalesA, cache);
    const CanalesDeClip canalesB =
        prepararCanales(esqueleto, indiceClipB, clipB, mem.canalesB, cache);
    const int idxRaiz = ignorarRootMotion ? indiceNodoRaiz(esqueleto, cache) : -1;

    std::vector<glm::mat4>& globales = mem.globales;
    globales.assign(esqueleto.nodos.size(), glm::mat4(1.0f));
    for (std::size_t i = 0; i < esqueleto.nodos.size(); ++i) {
        const NodoEsqueleto& nodo = esqueleto.nodos[i];
        const CanalHueso* canalA = canalesA.canalDe(i, nodo.nombre);
        const CanalHueso* canalB = canalesB.canalDe(i, nodo.nombre);

        glm::mat4 local = nodo.transformLocal;
        if (canalA || canalB) {
            const TrsLocal trsA = canalA ? muestrearCanal(*canalA, ticksA,
                                                          canalesA.ordenDe(*canalA))
                                         : descomponerMat4(nodo.transformLocal);
            const TrsLocal trsB = canalB ? muestrearCanal(*canalB, ticksB,
                                                          canalesB.ordenDe(*canalB))
                                         : descomponerMat4(nodo.transformLocal);
            TrsLocal mezclado;
            mezclado.pos = (ignorarRootMotion && static_cast<int>(i) == idxRaiz)
                               ? glm::vec3(nodo.transformLocal[3])
                               : glm::mix(trsA.pos, trsB.pos, f);
            mezclado.rot = glm::normalize(glm::slerp(trsA.rot, trsB.rot, f));
            mezclado.esc = glm::mix(trsA.esc, trsB.esc, f);
            local = componerMat4(mezclado);
        }

        const glm::mat4 padre =
            (nodo.indicePadre >= 0 &&
             static_cast<std::size_t>(nodo.indicePadre) < i)
                ? globales[static_cast<std::size_t>(nodo.indicePadre)]
                : glm::mat4(1.0f);
        globales[i] = padre * local;

        if (nodo.indiceHueso >= 0 &&
            static_cast<std::size_t>(nodo.indiceHueso) < numHuesos) {
            const glm::mat4 poseHueso = esqueleto.inversaRaizGlobal * globales[i];
            if (outGlobalesHuesos) {
                (*outGlobalesHuesos)[static_cast<std::size_t>(nodo.indiceHueso)] = poseHueso;
            }
            outMatrices[static_cast<std::size_t>(nodo.indiceHueso)] =
                poseHueso *
                esqueleto.huesos[static_cast<std::size_t>(nodo.indiceHueso)]
                    .offsetMatrix;
        }
    }
}
