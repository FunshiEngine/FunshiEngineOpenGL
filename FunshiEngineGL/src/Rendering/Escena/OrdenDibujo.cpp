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
#include "OrdenDibujo.h"

#include "../../Objetos/Componentes/Render/IMaterial.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <map>
#include <tuple>

namespace Rendering {

namespace {

int tramo(float distancia) {
    // Hasta 1 unidad es el primer tramo; despues, uno por cada potencia de 2.
    return distancia <= 1.0f ? 0 : 1 + static_cast<int>(std::log2(distancia));
}

}  // namespace

void ordenarDibujos(std::vector<ClaveDibujo>& claves) {
    std::sort(claves.begin(), claves.end(),
              [](const ClaveDibujo& a, const ClaveDibujo& b) {
                  if (a.transparente != b.transparente) return !a.transparente;
                  if (a.transparente) {
                      if (a.distancia != b.distancia) return a.distancia > b.distancia;
                      return a.indice < b.indice;
                  }
                  const int ta = tramo(a.distancia);
                  const int tb = tramo(b.distancia);
                  if (ta != tb) return ta < tb;
                  if (a.material != b.material)
                      return std::less<const void*>()(a.material, b.material);
                  if (a.distancia != b.distancia) return a.distancia < b.distancia;
                  return a.indice < b.indice;
              });
}

void mezclarFirma(std::size_t& firma, std::size_t valor) {
    firma ^= valor + static_cast<std::size_t>(0x9e3779b97f4a7c15ull) + (firma << 6) +
             (firma >> 2);
}

void mezclarFirma(std::size_t& firma, const float* valores, int cantidad) {
    for (int i = 0; i < cantidad; ++i) {
        std::uint32_t bits = 0;
        std::memcpy(&bits, &valores[i], sizeof(bits));
        mezclarFirma(firma, bits);
    }
}

void mezclarFirmaMaterial(std::size_t& firma, const IMaterial& m) {
    mezclarFirma(firma, m.getAmbient(), 4);
    mezclarFirma(firma, m.getDiffuse(), 4);
    mezclarFirma(firma, m.getSpecular(), 4);
    mezclarFirma(firma, m.getEmission(), 4);
    const float brillo = m.getShininess();
    mezclarFirma(firma, &brillo, 1);
    mezclarFirma(firma, m.getUvScale(), 2);
    mezclarFirma(firma, m.getUvOffset(), 2);
    const std::hash<std::string> h;
    mezclarFirma(firma, h(m.getDiffuseMapPath()));
    mezclarFirma(firma, h(m.getSpecularMapPath()));
    mezclarFirma(firma, h(m.getNormalMapPath()));
    mezclarFirma(firma, h(m.getEmissionMapPath()));
    mezclarFirma(firma, m.esDobleCara() ? 1u : 0u);
    mezclarFirma(firma, static_cast<std::size_t>(m.modoTransparencia()));
    const float umbral = m.umbralRecorteAlfa();
    mezclarFirma(firma, &umbral, 1);
    mezclarFirma(firma, h(m.getShaderFragmentPath()));
    mezclarFirma(firma, h(m.getShaderVertexPath()));
}

std::vector<std::vector<std::size_t>> agruparInstancias(
    const std::vector<ClaveInstancia>& claves) {
    std::vector<std::vector<std::size_t>> grupos;
    grupos.reserve(claves.size());
    // Posicion del grupo abierto para cada (malla, firma, espejado).
    std::map<std::tuple<const void*, std::size_t, bool, int>, std::size_t> abiertos;
    for (std::size_t i = 0; i < claves.size(); ++i) {
        const ClaveInstancia& c = claves[i];
        if (!c.candidata) {
            grupos.push_back({i});
            continue;
        }
        const auto clave = std::make_tuple(c.malla, c.firmaMaterial, c.espejada, c.nivelDetalle);
        const auto it = abiertos.find(clave);
        if (it == abiertos.end()) {
            abiertos.emplace(clave, grupos.size());
            grupos.push_back({i});
        } else {
            grupos[it->second].push_back(i);
        }
    }
    return grupos;
}

namespace {

bool mismaRuta(const char* a, const char* b) {
    const bool vaciaA = !a || a[0] == '\0';
    const bool vaciaB = !b || b[0] == '\0';
    if (vaciaA || vaciaB) return vaciaA == vaciaB;
    return std::strcmp(a, b) == 0;
}

bool spritesCompatibles(const ClaveSprite& a, const ClaveSprite& b) {
    if (!mismaRuta(a.rutaTextura, b.rutaTextura) || a.filtroCercano != b.filtroCercano)
        return false;
    for (int i = 0; i < 4; ++i) {
        if (!(a.uvRect[i] == b.uvRect[i]) || !(a.tinte[i] == b.tinte[i])) return false;
    }
    return true;
}

}  // namespace

std::vector<TramoDibujo> agruparSpritesContiguos(const std::vector<ClaveSprite>& claves) {
    std::vector<TramoDibujo> tramos;
    for (std::size_t i = 0; i < claves.size(); ++i) {
        if (!tramos.empty() && spritesCompatibles(claves[tramos.back().inicio], claves[i])) {
            ++tramos.back().cantidad;
        } else {
            tramos.push_back({i, 1});
        }
    }
    return tramos;
}

std::vector<TramoDibujo> agruparTramosIguales(const std::vector<int>& clases) {
    std::vector<TramoDibujo> tramos;
    for (std::size_t i = 0; i < clases.size(); ++i) {
        if (!tramos.empty() && clases[tramos.back().inicio] == clases[i]) {
            ++tramos.back().cantidad;
        } else {
            tramos.push_back({i, 1});
        }
    }
    return tramos;
}

}  // namespace Rendering
