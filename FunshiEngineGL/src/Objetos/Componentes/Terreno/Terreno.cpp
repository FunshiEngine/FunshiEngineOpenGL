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

constexpr float kTamanoMinimo = 0.01f;

}  // namespace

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
    ajustarCanales();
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
    // Un canal por capa, en grupos de 4.
    datos->canalesSplat = canalesPara(cantidadCapas());
    const std::size_t vertices =
        static_cast<std::size_t>(resolucion) * static_cast<std::size_t>(resolucion);
    const std::size_t celdas = static_cast<std::size_t>(resolucion - 1) *
                               static_cast<std::size_t>(resolucion - 1);
    const auto altura = static_cast<std::uint16_t>(
        std::clamp(alturaNormalizada, 0.0f, 1.0f) * 65535.0f + 0.5f);
    datos->heightmap.assign(vertices, altura);
    const auto canales = static_cast<std::size_t>(datos->canalesSplat);
    datos->splatmap.assign(celdas * canales, 0u);
    for (std::size_t i = 0; i < celdas; ++i) datos->splatmap[i * canales] = 255u;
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

bool Terreno::cambiarResolucion(int resolucion) {
    if (!tieneDatos()) {
        ultimoError_ = "El terreno no tiene datos";
        return false;
    }
    if (resolucion == datos_->resolucion) return true;
    auto nuevos = std::make_unique<fa::DatosTerrenoAsset>();
    std::string error;
    if (!fa::redimensionarTerreno(*datos_, resolucion, *nuevos, error)) {
        ultimoError_ = error;
        return false;
    }
    datos_ = std::move(nuevos);
    ultimoError_.clear();
    marcarModificado(true, true, true);
    return true;
}

std::shared_ptr<const fa::DatosTerrenoAsset> Terreno::copiaDatos() const {
    if (!datos_) return nullptr;
    return std::make_shared<const fa::DatosTerrenoAsset>(*datos_);
}

void Terreno::restaurarDatos(const fa::DatosTerrenoAsset& datos) {
    datos_ = std::make_unique<fa::DatosTerrenoAsset>(datos);
    ultimoError_.clear();
    // Las capas pudieron cambiar despues de la copia.
    ajustarCanales();
    marcarModificado(true, true, true);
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

void Terreno::setDistanciaDetalle(float distancia) {
    if (!std::isfinite(distancia)) return;
    distanciaDetalle_ = std::max(distancia, 0.0f);
}

void Terreno::onLoaded(GameObject& /*dueno*/) {
    if (!rutaDatos_.empty() && !datos_) cargarDatos(rutaDatos_);
}
