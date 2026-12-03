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
#include "Terreno.h"

#include <algorithm>
#include <cmath>

#include <funshi_assets/TerrenoAsset.h>

namespace fa = funshi::assets;

namespace {

// Capas por defecto, en el orden de los canales del splatmap que genera
// FunshiEngineAssets: R pasto, G roca, B arena, A nieve.
struct CapaPorDefecto {
    const char* nombre;
    float color[3];
    float tamano;
};
constexpr CapaPorDefecto kCapasPorDefecto[Terreno::kCapas] = {
    {"Pasto", {0.30f, 0.46f, 0.19f}, 6.0f},
    {"Roca", {0.43f, 0.41f, 0.38f}, 10.0f},
    {"Arena", {0.78f, 0.70f, 0.50f}, 5.0f},
    {"Nieve", {0.93f, 0.95f, 0.97f}, 8.0f},
};

constexpr float kTamanoMinimo = 0.01f;

}  // namespace

Terreno::Terreno() {
    for (int i = 0; i < kCapas; ++i) {
        capas_[i].nombre = kCapasPorDefecto[i].nombre;
        std::copy(kCapasPorDefecto[i].color, kCapasPorDefecto[i].color + 3,
                  capas_[i].color);
        capas_[i].tamanoTextura = kCapasPorDefecto[i].tamano;
    }
}

Terreno::~Terreno() = default;

void RegionTerreno::unir(const RegionTerreno& otra) {
    if (otra.vacia()) return;
    if (vacia()) {
        *this = otra;
        return;
    }
    x0 = std::min(x0, otra.x0);
    z0 = std::min(z0, otra.z0);
    x1 = std::max(x1, otra.x1);
    z1 = std::max(z1, otra.z1);
}

std::uint64_t& Terreno::revision(MapaTerreno mapa) {
    switch (mapa) {
        case MapaTerreno::Alturas: return revisionAlturas_;
        case MapaTerreno::Pintura: return revisionPintura_;
        case MapaTerreno::Huecos: break;
    }
    return revisionHuecos_;
}

std::uint64_t Terreno::revision(MapaTerreno mapa) const {
    return const_cast<Terreno*>(this)->revision(mapa);
}

void Terreno::cambioCompleto(MapaTerreno mapa) {
    RegistroCambios& registro = registros_[static_cast<int>(mapa)];
    registro.base = ++revision(mapa);
    registro.cambios.clear();
}

void Terreno::asignarDatos(std::unique_ptr<fa::DatosTerrenoAsset> datos,
                           const std::string& ruta) {
    datos_ = std::move(datos);
    rutaDatos_ = ruta;
    ultimoError_.clear();
    sinGuardar_ = false;
    cambioCompleto(MapaTerreno::Alturas);
    cambioCompleto(MapaTerreno::Pintura);
    cambioCompleto(MapaTerreno::Huecos);
}

bool Terreno::cargarDatos(const std::string& ruta) {
    rutaDatos_ = ruta;
    if (ruta.empty()) {
        datos_.reset();
        ultimoError_.clear();
        cambioCompleto(MapaTerreno::Alturas);
        return false;
    }
    auto datos = std::make_unique<fa::DatosTerrenoAsset>();
    std::string error;
    if (!fa::cargarTerrenoFtern(ruta, *datos, error)) {
        datos_.reset();
        ultimoError_ = error;
        cambioCompleto(MapaTerreno::Alturas);
        return false;
    }
    asignarDatos(std::move(datos), ruta);
    return true;
}

void Terreno::setRutaDatos(const std::string& ruta) {
    if (!datos_) {
        cargarDatos(ruta);
        return;
    }
    rutaDatos_ = ruta;
}

bool Terreno::guardarDatos() { return guardarDatosComo(rutaDatos_); }

bool Terreno::guardarDatosComo(const std::string& ruta) {
    if (!datos_) {
        ultimoError_ = "El terreno no tiene datos para guardar";
        return false;
    }
    if (ruta.empty()) {
        ultimoError_ = "Falta la ruta del archivo .ftern";
        return false;
    }
    std::string error;
    if (!fa::guardarTerrenoFtern(ruta, *datos_, error)) {
        ultimoError_ = error;
        return false;
    }
    rutaDatos_ = ruta;
    sinGuardar_ = false;
    ultimoError_.clear();
    return true;
}

bool Terreno::generar(const fa::ParametrosGeneracionTerreno& parametros,
                      const std::string& rutaDestino) {
    auto datos = std::make_unique<fa::DatosTerrenoAsset>();
    fa::ResumenTerrenoGenerado resumen;
    std::string error;
    if (!fa::generarTerreno(parametros, *datos, resumen, error) ||
        !fa::guardarTerrenoFtern(rutaDestino, *datos, error)) {
        ultimoError_ = error;
        return false;
    }
    asignarDatos(std::move(datos), rutaDestino);
    return true;
}

bool Terreno::crearPlano(int resolucion, float ancho, float alto, float largo,
                         float alturaNormalizada, const std::string& rutaDestino) {
    if (!fa::esResolucionTerrenoValida(resolucion)) {
        ultimoError_ = "La resolucion tiene que ser 2^n + 1 entre " +
                       std::to_string(fa::kResolucionTerrenoMin) + " y " +
                       std::to_string(fa::kResolucionTerrenoMax);
        return false;
    }
    auto datos = std::make_unique<fa::DatosTerrenoAsset>();
    datos->resolucion = resolucion;
    datos->tamanoMundo[0] = std::max(ancho, kTamanoMinimo);
    datos->tamanoMundo[1] = std::max(alto, kTamanoMinimo);
    datos->tamanoMundo[2] = std::max(largo, kTamanoMinimo);
    datos->resolucionSplat = resolucion - 1;
    const std::size_t vertices =
        static_cast<std::size_t>(resolucion) * static_cast<std::size_t>(resolucion);
    const std::size_t celdas = static_cast<std::size_t>(resolucion - 1) *
                               static_cast<std::size_t>(resolucion - 1);
    const auto altura = static_cast<std::uint16_t>(
        std::clamp(alturaNormalizada, 0.0f, 1.0f) * 65535.0f + 0.5f);
    datos->heightmap.assign(vertices, altura);
    datos->splatmap.assign(celdas * 4u, 0u);
    for (std::size_t i = 0; i < celdas; ++i) datos->splatmap[i * 4u] = 255u;
    datos->holemap.assign(celdas, 255u);
    datos->mapaFlujo.assign(vertices, 0u);
    datos->mapaVegetacion.assign(vertices, 0u);
    std::string error;
    if (!fa::guardarTerrenoFtern(rutaDestino, *datos, error)) {
        ultimoError_ = error;
        return false;
    }
    asignarDatos(std::move(datos), rutaDestino);
    return true;
}

bool Terreno::tieneDatos() const {
    return datos_ && datos_->resolucion >= 2 && !datos_->heightmap.empty();
}

void Terreno::marcarModificado(bool alturas, bool pintura, bool huecos) {
    if (alturas) cambioCompleto(MapaTerreno::Alturas);
    if (pintura) cambioCompleto(MapaTerreno::Pintura);
    if (huecos) cambioCompleto(MapaTerreno::Huecos);
    if (alturas || pintura || huecos) sinGuardar_ = true;
}

void Terreno::marcarRegion(const RegionTerreno& region, bool alturas, bool pintura,
                           bool huecos) {
    if (region.vacia()) return;
    const bool marcar[3] = {alturas, pintura, huecos};
    for (int i = 0; i < 3; ++i) {
        if (!marcar[i]) continue;
        RegistroCambios& registro = registros_[i];
        registro.cambios.emplace_back(++revision(static_cast<MapaTerreno>(i)), region);
        if (registro.cambios.size() > kCambiosRegistrados) {
            // El que sale del registro ya no se puede reconstruir: quien no
            // lo vio tiene que rehacer todo.
            registro.base = registro.cambios.front().first;
            registro.cambios.pop_front();
        }
        sinGuardar_ = true;
    }
}

bool Terreno::regionDesde(MapaTerreno mapa, std::uint64_t vista,
                          RegionTerreno& region) const {
    const RegistroCambios& registro = registros_[static_cast<int>(mapa)];
    region = RegionTerreno{};
    if (vista < registro.base) return false;
    for (const auto& cambio : registro.cambios)
        if (cambio.first > vista) region.unir(cambio.second);
    return true;
}

float Terreno::ancho() const { return datos_ ? datos_->tamanoMundo[0] : 0.0f; }
float Terreno::alto() const { return datos_ ? datos_->tamanoMundo[1] : 0.0f; }
float Terreno::largo() const { return datos_ ? datos_->tamanoMundo[2] : 0.0f; }
int Terreno::resolucion() const { return datos_ ? datos_->resolucion : 0; }

void Terreno::setTamano(float ancho, float alto, float largo) {
    if (!datos_) return;
    datos_->tamanoMundo[0] = std::max(ancho, kTamanoMinimo);
    datos_->tamanoMundo[1] = std::max(alto, kTamanoMinimo);
    datos_->tamanoMundo[2] = std::max(largo, kTamanoMinimo);
    marcarModificado(true, false, false);
}

bool Terreno::celdaEn(float x, float z, float& fx, float& fz) const {
    if (!tieneDatos() || ancho() <= 0.0f || largo() <= 0.0f) return false;
    const float celdas = static_cast<float>(datos_->resolucion - 1);
    fx = std::clamp(x / ancho(), 0.0f, 1.0f) * celdas;
    fz = std::clamp(z / largo(), 0.0f, 1.0f) * celdas;
    return true;
}

float Terreno::alturaEn(float x, float z) const {
    if (!tieneDatos() || ancho() <= 0.0f || largo() <= 0.0f) return 0.0f;
    return datos_->alturaMundoBilineal(x / ancho(), z / largo());
}

std::array<float, 3> Terreno::normalEn(float x, float z) const {
    if (!tieneDatos()) return {0.0f, 1.0f, 0.0f};
    const float celdas = static_cast<float>(datos_->resolucion - 1);
    const float dx = ancho() / celdas;
    const float dz = largo() / celdas;
    const float hx = alturaEn(x + dx, z) - alturaEn(x - dx, z);
    const float hz = alturaEn(x, z + dz) - alturaEn(x, z - dz);
    float n[3] = {-hx / (2.0f * dx), 1.0f, -hz / (2.0f * dz)};
    const float largoN = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
    return {n[0] / largoN, n[1] / largoN, n[2] / largoN};
}

bool Terreno::esHuecoEn(float x, float z) const {
    float fx = 0.0f, fz = 0.0f;
    if (!celdaEn(x, z, fx, fz) || datos_->holemap.empty()) return false;
    const int celdas = datos_->resolucion - 1;
    const int cx = std::clamp(static_cast<int>(fx), 0, celdas - 1);
    const int cz = std::clamp(static_cast<int>(fz), 0, celdas - 1);
    const std::size_t i = static_cast<std::size_t>(cz) * static_cast<std::size_t>(celdas) +
                          static_cast<std::size_t>(cx);
    return i < datos_->holemap.size() && datos_->holemap[i] < 128u;
}

int Terreno::capaDominanteEn(float x, float z) const {
    if (!tieneDatos() || datos_->splatmap.empty() || datos_->resolucionSplat <= 0) return -1;
    const int res = datos_->resolucionSplat;
    const float u = std::clamp(x / ancho(), 0.0f, 1.0f);
    const float v = std::clamp(z / largo(), 0.0f, 1.0f);
    const int sx = std::clamp(static_cast<int>(u * static_cast<float>(res)), 0, res - 1);
    const int sz = std::clamp(static_cast<int>(v * static_cast<float>(res)), 0, res - 1);
    const std::size_t i = (static_cast<std::size_t>(sz) * static_cast<std::size_t>(res) +
                           static_cast<std::size_t>(sx)) * 4u;
    if (i + 3 >= datos_->splatmap.size()) return -1;
    int mejor = 0;
    for (int c = 1; c < kCapas; ++c)
        if (datos_->splatmap[i + static_cast<std::size_t>(c)] >
            datos_->splatmap[i + static_cast<std::size_t>(mejor)])
            mejor = c;
    return mejor;
}

const CapaTerreno& Terreno::capa(int indice) const {
    return capas_[std::clamp(indice, 0, kCapas - 1)];
}

void Terreno::setCapaColor(int indice, float r, float g, float b) {
    if (indice < 0 || indice >= kCapas) return;
    CapaTerreno& c = capas_[indice];
    c.color[0] = std::clamp(r, 0.0f, 1.0f);
    c.color[1] = std::clamp(g, 0.0f, 1.0f);
    c.color[2] = std::clamp(b, 0.0f, 1.0f);
    ++revisionCapas_;
}

void Terreno::setCapaTextura(int indice, const std::string& ruta) {
    if (indice < 0 || indice >= kCapas) return;
    capas_[indice].rutaTextura = ruta;
    ++revisionCapas_;
}

void Terreno::setCapaTamanoTextura(int indice, float tamano) {
    if (indice < 0 || indice >= kCapas || !std::isfinite(tamano)) return;
    capas_[indice].tamanoTextura = std::max(tamano, kTamanoMinimo);
    ++revisionCapas_;
}

void Terreno::setDistanciaDetalle(float distancia) {
    if (!std::isfinite(distancia)) return;
    distanciaDetalle_ = std::max(distancia, 0.0f);
}

void Terreno::onLoaded(GameObject& /*dueno*/) {
    if (!rutaDatos_.empty() && !datos_) cargarDatos(rutaDatos_);
}
