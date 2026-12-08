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
// Capas de pintura del terreno: la lista (nombre, color, textura) y su
// relacion con los canales del splatmap.

#include <algorithm>
#include <cmath>

#include <funshi_assets/TerrenoAsset.h>

#include "Terreno.h"

namespace fa = funshi::assets;

namespace {

// Capas iniciales, en el orden de los canales del splatmap que genera
// FunshiEngineAssets: pasto, roca, arena y nieve.
struct CapaPorDefecto {
    const char* nombre;
    float color[3];
    float tamano;
};
constexpr CapaPorDefecto kCapasPorDefecto[Terreno::kCapasIniciales] = {
    {"Pasto", {0.30f, 0.46f, 0.19f}, 6.0f},
    {"Roca", {0.43f, 0.41f, 0.38f}, 10.0f},
    {"Arena", {0.78f, 0.70f, 0.50f}, 5.0f},
    {"Nieve", {0.93f, 0.95f, 0.97f}, 8.0f},
};

// Colores de las capas que se agregan, en orden.
constexpr float kPaleta[][3] = {
    {0.55f, 0.36f, 0.22f},  // tierra
    {0.20f, 0.33f, 0.15f},  // pasto oscuro
    {0.62f, 0.58f, 0.36f},  // pasto seco
    {0.36f, 0.30f, 0.26f},  // barro
    {0.70f, 0.42f, 0.30f},  // arcilla
    {0.28f, 0.28f, 0.30f},  // roca oscura
    {0.52f, 0.60f, 0.38f},  // musgo
    {0.85f, 0.80f, 0.68f},  // grava
};
constexpr int kColoresPaleta = static_cast<int>(sizeof(kPaleta) / sizeof(kPaleta[0]));

constexpr float kTamanoTexturaMinimo = 0.01f;

}  // namespace

Terreno::Terreno() {
    capas_.resize(kCapasIniciales);
    for (int i = 0; i < kCapasIniciales; ++i) {
        capas_[i].nombre = kCapasPorDefecto[i].nombre;
        std::copy(kCapasPorDefecto[i].color, kCapasPorDefecto[i].color + 3, capas_[i].color);
        capas_[i].tamanoTextura = kCapasPorDefecto[i].tamano;
    }
}

int Terreno::capaDominanteEn(float x, float z) const {
    if (!tieneDatos() || datos_->splatmap.empty() || datos_->resolucionSplat <= 0) return -1;
    const int res = datos_->resolucionSplat;
    const int canales = datos_->canalesSplat;
    const float u = std::clamp(x / ancho(), 0.0f, 1.0f);
    const float v = std::clamp(z / largo(), 0.0f, 1.0f);
    const int sx = std::clamp(static_cast<int>(u * static_cast<float>(res)), 0, res - 1);
    const int sz = std::clamp(static_cast<int>(v * static_cast<float>(res)), 0, res - 1);
    const std::size_t i = (static_cast<std::size_t>(sz) * static_cast<std::size_t>(res) +
                           static_cast<std::size_t>(sx)) * static_cast<std::size_t>(canales);
    if (i + static_cast<std::size_t>(canales) > datos_->splatmap.size()) return -1;
    const int capas = std::min(cantidadCapas(), canales);
    int mejor = 0;
    for (int c = 1; c < capas; ++c)
        if (datos_->splatmap[i + static_cast<std::size_t>(c)] >
            datos_->splatmap[i + static_cast<std::size_t>(mejor)])
            mejor = c;
    return mejor;
}

const CapaTerreno& Terreno::capa(int indice) const {
    return capas_[static_cast<std::size_t>(std::clamp(indice, 0, cantidadCapas() - 1))];
}

CapaTerreno Terreno::capaNueva() const {
    CapaTerreno capa;
    // "Capa N" con el primer N libre.
    for (int n = cantidadCapas() + 1;; ++n) {
        const std::string nombre = "Capa " + std::to_string(n);
        if (std::none_of(capas_.begin(), capas_.end(),
                         [&](const CapaTerreno& c) { return c.nombre == nombre; })) {
            capa.nombre = nombre;
            break;
        }
    }
    const int color = std::max(cantidadCapas() - kCapasIniciales, 0) % kColoresPaleta;
    std::copy(kPaleta[color], kPaleta[color] + 3, capa.color);
    return capa;
}

int Terreno::agregarCapa(const CapaTerreno& capa) {
    if (cantidadCapas() >= kCapasMax) return -1;
    capas_.push_back(capa);
    CapaTerreno& nueva = capas_.back();
    for (float& c : nueva.color) c = std::clamp(c, 0.0f, 1.0f);
    nueva.tamanoTextura = std::max(nueva.tamanoTextura, kTamanoTexturaMinimo);
    if (ajustarCanales()) sinGuardar_ = true;
    ++revisionCapas_;
    return cantidadCapas() - 1;
}

bool Terreno::quitarCapa(int indice) {
    if (indice < 0 || indice >= cantidadCapas() || cantidadCapas() <= 1) return false;
    capas_.erase(capas_.begin() + indice);
    const int restantes = cantidadCapas();
    if (datos_ && !datos_->splatmap.empty()) {
        const auto canales = static_cast<std::size_t>(datos_->canalesSplat);
        const auto quitado = static_cast<std::size_t>(indice);
        const std::size_t texels = datos_->splatmap.size() / canales;
        for (std::size_t t = 0; t < texels; ++t) {
            std::uint8_t* texel = &datos_->splatmap[t * canales];
            const int peso = texel[quitado];
            // Los canales siguientes bajan un lugar.
            std::copy(texel + quitado + 1, texel + canales, texel + quitado);
            texel[canales - 1] = 0;
            if (peso == 0) continue;
            // El peso de la capa quitada se reparte entre las que quedan en
            // proporcion a lo que ya tenian; si no tenian nada va a la primera.
            int resto = 0, mayor = 0;
            for (int c = 0; c < restantes; ++c) {
                resto += texel[c];
                if (texel[c] > texel[mayor]) mayor = c;
            }
            if (resto == 0) {
                texel[0] = static_cast<std::uint8_t>(std::min(255, texel[0] + peso));
                continue;
            }
            int repartido = 0;
            for (int c = 0; c < restantes; ++c) {
                const int extra = peso * texel[c] / resto;
                texel[c] = static_cast<std::uint8_t>(texel[c] + extra);
                repartido += extra;
            }
            texel[mayor] = static_cast<std::uint8_t>(std::min(255, texel[mayor] + peso - repartido));
        }
        if (canalesPara(restantes) < datos_->canalesSplat) reacomodarCanales(canalesPara(restantes));
        cambioCompleto(MapaTerreno::Pintura);
        sinGuardar_ = true;
    }
    ++revisionCapas_;
    return true;
}

void Terreno::setCantidadCapas(int cantidad) {
    cantidad = std::clamp(cantidad, 1, kCapasMax);
    while (cantidadCapas() < cantidad) agregarCapa(capaNueva());
    while (cantidadCapas() > cantidad) quitarCapa(cantidadCapas() - 1);
}

void Terreno::setCapaNombre(int indice, const std::string& nombre) {
    if (indice < 0 || indice >= cantidadCapas()) return;
    capas_[static_cast<std::size_t>(indice)].nombre = nombre;
    ++revisionCapas_;
}

void Terreno::setCapaColor(int indice, float r, float g, float b) {
    if (indice < 0 || indice >= cantidadCapas()) return;
    CapaTerreno& c = capas_[static_cast<std::size_t>(indice)];
    c.color[0] = std::clamp(r, 0.0f, 1.0f);
    c.color[1] = std::clamp(g, 0.0f, 1.0f);
    c.color[2] = std::clamp(b, 0.0f, 1.0f);
    ++revisionCapas_;
}

void Terreno::setCapaTextura(int indice, const std::string& ruta) {
    if (indice < 0 || indice >= cantidadCapas()) return;
    capas_[static_cast<std::size_t>(indice)].rutaTextura = ruta;
    ++revisionCapas_;
}

void Terreno::setCapaTamanoTextura(int indice, float tamano) {
    if (indice < 0 || indice >= cantidadCapas() || !std::isfinite(tamano)) return;
    capas_[static_cast<std::size_t>(indice)].tamanoTextura =
        std::max(tamano, kTamanoTexturaMinimo);
    ++revisionCapas_;
}

void Terreno::setCapaNormal(int indice, const std::string& ruta) {
    if (indice < 0 || indice >= cantidadCapas()) return;
    capas_[static_cast<std::size_t>(indice)].rutaNormal = ruta;
    ++revisionCapas_;
}

void Terreno::setCapaFuerzaNormal(int indice, float fuerza) {
    if (indice < 0 || indice >= cantidadCapas() || !std::isfinite(fuerza)) return;
    capas_[static_cast<std::size_t>(indice)].fuerzaNormal = std::clamp(fuerza, 0.0f, 2.0f);
    ++revisionCapas_;
}

void Terreno::setCapaAntiTiling(int indice, bool activar) {
    if (indice < 0 || indice >= cantidadCapas()) return;
    capas_[static_cast<std::size_t>(indice)].antiTiling = activar;
    ++revisionCapas_;
}

void Terreno::setContrasteMezcla(float contraste) {
    if (!std::isfinite(contraste)) return;
    contrasteMezcla_ = std::clamp(contraste, 0.0f, 8.0f);
}

EstadoCapasTerreno Terreno::estadoCapas(bool conPintura) const {
    EstadoCapasTerreno estado;
    estado.capas = capas_;
    if (conPintura && datos_) {
        estado.conPintura = true;
        estado.canalesSplat = datos_->canalesSplat;
        estado.splatmap = datos_->splatmap;
    }
    return estado;
}

void Terreno::restaurarCapas(const EstadoCapasTerreno& estado) {
    if (!estado.capas.empty()) capas_ = estado.capas;
    if (estado.conPintura && datos_) {
        const std::size_t texels = static_cast<std::size_t>(datos_->resolucionSplat) *
                                   static_cast<std::size_t>(datos_->resolucionSplat);
        if (estado.splatmap.size() == texels * static_cast<std::size_t>(estado.canalesSplat)) {
            datos_->canalesSplat = estado.canalesSplat;
            datos_->splatmap = estado.splatmap;
            cambioCompleto(MapaTerreno::Pintura);
            sinGuardar_ = true;
        }
    }
    ajustarCanales();
    ++revisionCapas_;
}

bool Terreno::ajustarCanales() {
    if (!datos_ || datos_->splatmap.empty()) return false;
    const int necesarios = canalesPara(cantidadCapas());
    if (datos_->canalesSplat >= necesarios) return false;
    reacomodarCanales(necesarios);
    cambioCompleto(MapaTerreno::Pintura);
    return true;
}

void Terreno::reacomodarCanales(int canales) {
    if (!datos_ || canales == datos_->canalesSplat || canales < 4 || canales % 4 != 0) return;
    const auto antes = static_cast<std::size_t>(datos_->canalesSplat);
    const auto despues = static_cast<std::size_t>(canales);
    const std::size_t texels = datos_->splatmap.size() / antes;
    std::vector<std::uint8_t> nuevo(texels * despues, 0u);
    const std::size_t copiar = std::min(antes, despues);
    for (std::size_t t = 0; t < texels; ++t)
        std::copy_n(datos_->splatmap.begin() + static_cast<std::ptrdiff_t>(t * antes), copiar,
                    nuevo.begin() + static_cast<std::ptrdiff_t>(t * despues));
    datos_->splatmap = std::move(nuevo);
    datos_->canalesSplat = canales;
}
