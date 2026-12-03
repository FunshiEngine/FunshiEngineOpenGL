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
#include "PincelTerreno.h"

#include <algorithm>
#include <cmath>

#include <funshi_assets/TerrenoAsset.h>

namespace fa = funshi::assets;

namespace {

// Mapa que modifica cada modo.
enum class MapaPincel { Alturas, Splat, Huecos };

MapaPincel mapaDe(ModoPincelTerreno modo) {
    switch (modo) {
        case ModoPincelTerreno::Pintar: return MapaPincel::Splat;
        case ModoPincelTerreno::Hueco:
        case ModoPincelTerreno::Tapar: return MapaPincel::Huecos;
        default: return MapaPincel::Alturas;
    }
}

void agregar(RectMapa& rect, int x, int z) { rect.unir(RectMapa{x, z, x, z}); }

// Rangos de indices [i0, i1] cuyas posiciones i * paso caen a menos de
// `radio` de `centro`, recortados a [0, maximo].
void rango(float centro, float radio, float paso, int maximo, int& i0, int& i1) {
    i0 = std::clamp(static_cast<int>(std::floor((centro - radio) / paso)), 0, maximo);
    i1 = std::clamp(static_cast<int>(std::ceil((centro + radio) / paso)), 0, maximo);
}

// Region de vertices del heightmap que cubre lo tocado en cada mapa.
RegionTerreno regionVertices(const fa::DatosTerrenoAsset& d, const ToquePincelTerreno& t) {
    const int res = d.resolucion;
    RegionTerreno region = t.alturas;
    if (!t.splat.vacia() && d.resolucionSplat > 1) {
        const float escala = static_cast<float>(res - 1) / static_cast<float>(d.resolucionSplat - 1);
        region.unir(RegionTerreno{
            std::clamp(static_cast<int>(std::floor(t.splat.x0 * escala)) - 1, 0, res - 1),
            std::clamp(static_cast<int>(std::floor(t.splat.z0 * escala)) - 1, 0, res - 1),
            std::clamp(static_cast<int>(std::ceil(t.splat.x1 * escala)) + 1, 0, res - 1),
            std::clamp(static_cast<int>(std::ceil(t.splat.z1 * escala)) + 1, 0, res - 1)});
    }
    if (!t.huecos.vacia())
        region.unir(RegionTerreno{t.huecos.x0, t.huecos.z0, std::min(t.huecos.x1 + 1, res - 1),
                                  std::min(t.huecos.z1 + 1, res - 1)});
    return region;
}

void marcar(Terreno& terreno, const ToquePincelTerreno& t) {
    if (t.vacio()) return;
    terreno.marcarRegion(regionVertices(*terreno.datos(), t), !t.alturas.vacia(),
                         !t.splat.vacia(), !t.huecos.vacia());
}

std::uint16_t aAltura(float valor) {
    return static_cast<std::uint16_t>(std::clamp(std::lround(valor), 0L, 65535L));
}

ToquePincelTerreno pincelAlturas(fa::DatosTerrenoAsset& d, const OpcionesPincelTerreno& o,
                                 float cx, float cz, float dt) {
    ToquePincelTerreno toque;
    const int res = d.resolucion;
    const float px = d.tamanoMundo[0] / static_cast<float>(res - 1);
    const float pz = d.tamanoMundo[2] / static_cast<float>(res - 1);
    int x0, x1, z0, z1;
    rango(cx, o.radio, px, res - 1, x0, x1);
    rango(cz, o.radio, pz, res - 1, z0, z1);
    const float fuerza = std::clamp(o.fuerza, 0.0f, 1.0f);
    const float paso = std::min(1.0f, fuerza * dt * 10.0f);

    // Suavizar lee los vecinos sin las alturas que ya cambio esta pasada.
    std::vector<std::uint16_t> copia;
    int cx0 = 0, cz0 = 0, anchoCopia = 0;
    if (o.modo == ModoPincelTerreno::Suavizar) {
        cx0 = std::max(x0 - 1, 0);
        cz0 = std::max(z0 - 1, 0);
        const int cx1 = std::min(x1 + 1, res - 1), cz1 = std::min(z1 + 1, res - 1);
        anchoCopia = cx1 - cx0 + 1;
        copia.resize(static_cast<std::size_t>(anchoCopia * (cz1 - cz0 + 1)));
        for (int z = cz0; z <= cz1; ++z)
            std::copy_n(d.heightmap.begin() + static_cast<std::ptrdiff_t>(z * res + cx0),
                        anchoCopia, copia.begin() + static_cast<std::ptrdiff_t>((z - cz0) * anchoCopia));
    }
    auto leerCopia = [&](int x, int z) {
        x = std::clamp(x, cx0, cx0 + anchoCopia - 1);
        z = std::clamp(z, cz0, cz0 + static_cast<int>(copia.size()) / anchoCopia - 1);
        return static_cast<float>(copia[static_cast<std::size_t>((z - cz0) * anchoCopia + (x - cx0))]);
    };
    const float destino =
        d.tamanoMundo[1] > 0.0f ? std::clamp(o.altura / d.tamanoMundo[1], 0.0f, 1.0f) * 65535.0f : 0.0f;

    for (int z = z0; z <= z1; ++z) {
        for (int x = x0; x <= x1; ++x) {
            const float dx = x * px - cx, dz = z * pz - cz;
            const float w = PincelTerreno::peso(std::sqrt(dx * dx + dz * dz) / o.radio, o.dureza);
            if (w <= 0.0f) continue;
            std::uint16_t& h = d.heightmap[static_cast<std::size_t>(z * res + x)];
            float nuevo = h;
            switch (o.modo) {
                case ModoPincelTerreno::Subir:
                    nuevo += fuerza * dt * 0.25f * 65535.0f * w;
                    break;
                case ModoPincelTerreno::Bajar:
                    nuevo -= fuerza * dt * 0.25f * 65535.0f * w;
                    break;
                case ModoPincelTerreno::Fijar:
                    nuevo += (destino - nuevo) * paso * w;
                    break;
                case ModoPincelTerreno::Suavizar: {
                    float suma = 0.0f;
                    for (int j = -1; j <= 1; ++j)
                        for (int i = -1; i <= 1; ++i) suma += leerCopia(x + i, z + j);
                    nuevo += (suma / 9.0f - nuevo) * paso * w;
                    break;
                }
                default: break;
            }
            const std::uint16_t valor = aAltura(nuevo);
            if (valor == h) continue;
            h = valor;
            agregar(toque.alturas, x, z);
        }
    }
    return toque;
}

ToquePincelTerreno pincelPintura(fa::DatosTerrenoAsset& d, const OpcionesPincelTerreno& o,
                                 float cx, float cz, float dt) {
    ToquePincelTerreno toque;
    const int resS = d.resolucionSplat;
    const int canales = d.canalesSplat;
    if (resS < 2 || canales < 4 ||
        d.splatmap.size() != static_cast<std::size_t>(resS) * static_cast<std::size_t>(resS) *
                                 static_cast<std::size_t>(canales))
        return toque;
    if (o.capa < 0 || o.capa >= canales) return toque;
    const int capa = o.capa;
    std::vector<std::uint8_t> nuevo(static_cast<std::size_t>(canales));
    // El texel s esta en u = s / (resS - 1).
    const float px = d.tamanoMundo[0] / static_cast<float>(resS - 1);
    const float pz = d.tamanoMundo[2] / static_cast<float>(resS - 1);
    int x0, x1, z0, z1;
    rango(cx, o.radio, px, resS - 1, x0, x1);
    rango(cz, o.radio, pz, resS - 1, z0, z1);
    const float paso = std::min(1.0f, std::clamp(o.fuerza, 0.0f, 1.0f) * dt * 5.0f);
    for (int z = z0; z <= z1; ++z) {
        for (int x = x0; x <= x1; ++x) {
            const float dx = x * px - cx, dz = z * pz - cz;
            const float k = paso * PincelTerreno::peso(std::sqrt(dx * dx + dz * dz) / o.radio, o.dureza);
            if (k <= 0.0f) continue;
            std::uint8_t* texel = &d.splatmap[static_cast<std::size_t>(z * resS + x) *
                                              static_cast<std::size_t>(canales)];
            // Los pesos de las otras capas bajan en la misma proporcion que
            // sube la elegida: la suma se mantiene en 255.
            int otros = 0;
            for (int c = 0; c < canales; ++c) {
                if (c == capa) continue;
                nuevo[c] = static_cast<std::uint8_t>(std::lround(texel[c] * (1.0f - k)));
                otros += nuevo[c];
            }
            nuevo[capa] = static_cast<std::uint8_t>(std::max(0, 255 - otros));
            if (std::equal(nuevo.begin(), nuevo.end(), texel)) continue;
            std::copy(nuevo.begin(), nuevo.end(), texel);
            agregar(toque.splat, x, z);
        }
    }
    return toque;
}

ToquePincelTerreno pincelHuecos(fa::DatosTerrenoAsset& d, const OpcionesPincelTerreno& o,
                                float cx, float cz) {
    ToquePincelTerreno toque;
    const int celdas = d.resolucion - 1;
    if (d.holemap.size() != static_cast<std::size_t>(celdas * celdas)) return toque;
    const float px = d.tamanoMundo[0] / static_cast<float>(celdas);
    const float pz = d.tamanoMundo[2] / static_cast<float>(celdas);
    const std::uint8_t valor = o.modo == ModoPincelTerreno::Hueco ? 0u : 255u;
    int x0, x1, z0, z1;
    rango(cx, o.radio, px, celdas - 1, x0, x1);
    rango(cz, o.radio, pz, celdas - 1, z0, z1);
    // Todo el disco, sin importar la dureza: una celda es hueco o no.
    for (int z = z0; z <= z1; ++z) {
        for (int x = x0; x <= x1; ++x) {
            const float dx = (x + 0.5f) * px - cx, dz = (z + 0.5f) * pz - cz;
            if (dx * dx + dz * dz > o.radio * o.radio) continue;
            std::uint8_t& h = d.holemap[static_cast<std::size_t>(z * celdas + x)];
            if ((h < 128u) == (valor < 128u)) continue;
            h = valor;
            agregar(toque.huecos, x, z);
        }
    }
    return toque;
}

template <typename T>
void copiarRect(const std::vector<T>& origen, int lado, int canales, const RectMapa& r,
                std::vector<T>& destino) {
    const int ancho = (r.x1 - r.x0 + 1) * canales;
    destino.resize(static_cast<std::size_t>(ancho * (r.z1 - r.z0 + 1)));
    for (int z = r.z0; z <= r.z1; ++z)
        std::copy_n(origen.begin() + static_cast<std::ptrdiff_t>((z * lado + r.x0) * canales), ancho,
                    destino.begin() + static_cast<std::ptrdiff_t>((z - r.z0) * ancho));
}

template <typename T>
void pegarRect(std::vector<T>& destino, int lado, int canales, const RectMapa& r,
               const std::vector<T>& origen) {
    const int ancho = (r.x1 - r.x0 + 1) * canales;
    for (int z = r.z0; z <= r.z1; ++z)
        std::copy_n(origen.begin() + static_cast<std::ptrdiff_t>((z - r.z0) * ancho), ancho,
                    destino.begin() + static_cast<std::ptrdiff_t>((z * lado + r.x0) * canales));
}

template <typename T>
ParcheMapa<T> armarParche(const std::vector<T>& antes, const std::vector<T>& despues, int lado,
                          int canales, const RectMapa& rect) {
    ParcheMapa<T> parche;
    if (rect.vacia()) return parche;
    parche.rect = rect;
    parche.lado = lado;
    parche.canales = canales;
    copiarRect(antes, lado, canales, rect, parche.antes);
    copiarRect(despues, lado, canales, rect, parche.despues);
    return parche;
}

template <typename T>
bool pegarParche(std::vector<T>& mapa, const ParcheMapa<T>& parche, bool antes) {
    if (parche.vacio()) return false;
    if (mapa.size() < static_cast<std::size_t>(parche.lado * (parche.rect.z1 + 1) * parche.canales))
        return false;
    pegarRect(mapa, parche.lado, parche.canales, parche.rect, antes ? parche.antes : parche.despues);
    return true;
}

}  // namespace

namespace PincelTerreno {

float peso(float t, float dureza) {
    if (!(t < 1.0f)) return 0.0f;
    const float pleno = std::clamp(dureza, 0.0f, 0.99f);
    if (t <= pleno) return 1.0f;
    const float s = (t - pleno) / (1.0f - pleno);
    return 1.0f - s * s * (3.0f - 2.0f * s);
}

ToquePincelTerreno aplicar(Terreno& terreno, const OpcionesPincelTerreno& opciones, float x,
                           float z, float dt) {
    ToquePincelTerreno toque;
    fa::DatosTerrenoAsset* d = terreno.datosEditables();
    if (!terreno.tieneDatos() || !d || !(opciones.radio > 0.0f) || !(dt > 0.0f)) return toque;
    switch (mapaDe(opciones.modo)) {
        case MapaPincel::Alturas: toque = pincelAlturas(*d, opciones, x, z, dt); break;
        case MapaPincel::Splat: toque = pincelPintura(*d, opciones, x, z, dt); break;
        case MapaPincel::Huecos: toque = pincelHuecos(*d, opciones, x, z); break;
    }
    marcar(terreno, toque);
    return toque;
}

bool cortarRayo(const Terreno& terreno, const glm::vec3& origen, const glm::vec3& direccion,
                glm::vec3& punto, const std::vector<std::uint16_t>* alturas) {
    if (!terreno.tieneDatos()) return false;
    const int resolucion = terreno.resolucion();
    if (alturas && alturas->size() != static_cast<std::size_t>(resolucion) *
                                          static_cast<std::size_t>(resolucion))
        alturas = nullptr;
    // Altura (bilineal) en (x, z) del heightmap pedido.
    auto altura = [&](float x, float z) {
        if (!alturas) return terreno.alturaEn(x, z);
        const float celdas = static_cast<float>(resolucion - 1);
        const float fx = std::clamp(x / terreno.ancho(), 0.0f, 1.0f) * celdas;
        const float fz = std::clamp(z / terreno.largo(), 0.0f, 1.0f) * celdas;
        const int x0 = std::min(static_cast<int>(fx), resolucion - 2);
        const int z0 = std::min(static_cast<int>(fz), resolucion - 2);
        const float tx = fx - static_cast<float>(x0), tz = fz - static_cast<float>(z0);
        auto h = [&](int ix, int iz) {
            return static_cast<float>((*alturas)[static_cast<std::size_t>(iz) *
                                                     static_cast<std::size_t>(resolucion) +
                                                 static_cast<std::size_t>(ix)]);
        };
        const float a = h(x0, z0) + (h(x0 + 1, z0) - h(x0, z0)) * tx;
        const float b = h(x0, z0 + 1) + (h(x0 + 1, z0 + 1) - h(x0, z0 + 1)) * tx;
        return (a + (b - a) * tz) / 65535.0f * terreno.alto();
    };
    const glm::vec3 minimo(0.0f), maximo(terreno.ancho(), terreno.alto(), terreno.largo());
    // Tramo del rayo dentro de la caja del terreno.
    float t0 = 0.0f, t1 = 1.0e30f;
    for (int i = 0; i < 3; ++i) {
        if (std::fabs(direccion[i]) < 1.0e-8f) {
            if (origen[i] < minimo[i] || origen[i] > maximo[i]) return false;
            continue;
        }
        float a = (minimo[i] - origen[i]) / direccion[i];
        float b = (maximo[i] - origen[i]) / direccion[i];
        if (a > b) std::swap(a, b);
        t0 = std::max(t0, a);
        t1 = std::min(t1, b);
        if (t0 > t1) return false;
    }
    auto sobre = [&](float t) {
        const glm::vec3 p = origen + direccion * t;
        return p.y - altura(p.x, p.z);
    };
    // Se avanza de a media celda hasta pasar por debajo del suelo y se afina
    // por biseccion.
    const float celda =
        std::min(terreno.ancho(), terreno.largo()) / static_cast<float>(resolucion - 1);
    const float largoRayo = glm::length(direccion);
    float paso = 0.5f * celda / std::max(largoRayo, 1.0e-6f);
    const float maximoPasos = 20000.0f;
    if ((t1 - t0) / paso > maximoPasos) paso = (t1 - t0) / maximoPasos;
    float anterior = t0;
    if (sobre(anterior) < 0.0f) return false;  // el rayo nace bajo el suelo
    for (float t = t0 + paso;; t += paso) {
        const float actual = std::min(t, t1);
        if (sobre(actual) <= 0.0f) {
            float a = anterior, b = actual;
            for (int i = 0; i < 24; ++i) {
                const float m = 0.5f * (a + b);
                (sobre(m) > 0.0f ? a : b) = m;
            }
            punto = origen + direccion * b;
            return true;
        }
        if (actual >= t1) return false;
        anterior = actual;
    }
}

}  // namespace PincelTerreno

std::size_t ParcheTerreno::bytes() const {
    return (alturas.antes.size() + alturas.despues.size()) * sizeof(std::uint16_t) +
           splat.antes.size() + splat.despues.size() + huecos.antes.size() + huecos.despues.size();
}

void TrazoTerreno::empezar(const Terreno& terreno) {
    cancelar();
    activo_ = terreno.tieneDatos();
    resolucion_ = terreno.resolucion();
}

void TrazoTerreno::cancelar() {
    activo_ = false;
    copiaAlturas_ = copiaSplat_ = copiaHuecos_ = false;
    alturas_ = {};
    splat_ = {};
    huecos_ = {};
    tocado_ = ToquePincelTerreno{};
}

ToquePincelTerreno TrazoTerreno::aplicar(Terreno& terreno, const OpcionesPincelTerreno& opciones,
                                         float x, float z, float dt) {
    if (!activo_ || !terreno.tieneDatos() || terreno.resolucion() != resolucion_) {
        // Los datos cambiaron por fuera a mitad del trazo: no se puede deshacer.
        cancelar();
        return {};
    }
    const fa::DatosTerrenoAsset& d = *terreno.datos();
    switch (mapaDe(opciones.modo)) {
        case MapaPincel::Alturas:
            if (!copiaAlturas_) alturas_ = d.heightmap, copiaAlturas_ = true;
            break;
        case MapaPincel::Splat:
            // Las capas cambiaron a mitad del trazo (los canales se movieron):
            // la copia ya no sirve para deshacer.
            if (copiaSplat_ && splat_.size() != d.splatmap.size()) {
                cancelar();
                return {};
            }
            if (!copiaSplat_) splat_ = d.splatmap, copiaSplat_ = true;
            break;
        case MapaPincel::Huecos:
            if (!copiaHuecos_) huecos_ = d.holemap, copiaHuecos_ = true;
            break;
    }
    const ToquePincelTerreno toque = PincelTerreno::aplicar(terreno, opciones, x, z, dt);
    tocado_.alturas.unir(toque.alturas);
    tocado_.splat.unir(toque.splat);
    tocado_.huecos.unir(toque.huecos);
    return toque;
}

ParcheTerreno TrazoTerreno::terminar(const Terreno& terreno) {
    ParcheTerreno parche;
    if (activo_ && terreno.tieneDatos() && terreno.resolucion() == resolucion_) {
        const fa::DatosTerrenoAsset& d = *terreno.datos();
        parche.resolucion = resolucion_;
        if (copiaAlturas_)
            parche.alturas = armarParche(alturas_, d.heightmap, d.resolucion, 1, tocado_.alturas);
        if (copiaSplat_ && splat_.size() == d.splatmap.size())
            parche.splat = armarParche(splat_, d.splatmap, d.resolucionSplat, d.canalesSplat,
                                       tocado_.splat);
        if (copiaHuecos_)
            parche.huecos = armarParche(huecos_, d.holemap, d.resolucion - 1, 1, tocado_.huecos);
    }
    cancelar();
    return parche;
}

bool aplicarParche(Terreno& terreno, const ParcheTerreno& parche, bool antes) {
    fa::DatosTerrenoAsset* d = terreno.datosEditables();
    if (!d || !terreno.tieneDatos() || terreno.resolucion() != parche.resolucion) return false;
    ToquePincelTerreno toque;
    if (pegarParche(d->heightmap, parche.alturas, antes)) toque.alturas = parche.alturas.rect;
    // La pintura solo si el splatmap tiene los canales de cuando se pinto
    // (agregar o quitar capas los cambia).
    if (parche.splat.canales == d->canalesSplat && pegarParche(d->splatmap, parche.splat, antes))
        toque.splat = parche.splat.rect;
    if (pegarParche(d->holemap, parche.huecos, antes)) toque.huecos = parche.huecos.rect;
    marcar(terreno, toque);
    return !toque.vacio();
}
