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
// Terreno en la escena: la ruta de su .ftern, las capas y la distancia de
// detalle. Las alturas y la pintura no van en la escena: viven en el .ftern.

#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iostream>

#include <funshi_assets/TerrenoAsset.h>

#include "../../../Configuracion/EditorConfig.h"
#include "Terreno.h"

namespace {

// Marcador y version del payload binario del componente.
// v1: ruta del .ftern, distancia de detalle y, por capa (siempre 4), nombre,
// color, ruta de la textura y tamano de la textura.
// v2: igual, con la cantidad de capas antes de la lista.
// v3: agrega contrasteMezcla y, por capa, rutaNormal, fuerzaNormal y antiTiling.
const char kTerrenoMagic[4] = {'F', 'T', 'E', '1'};
const std::uint32_t kTerrenoVersion = 3;
const std::size_t kMaxCadena = 4096;

void escribirCadena(std::ofstream* file, const std::string& texto) {
    const auto len = static_cast<std::uint32_t>(texto.size());
    file->write(reinterpret_cast<const char*>(&len), sizeof(len));
    if (len > 0) file->write(texto.data(), static_cast<std::streamsize>(len));
}

// Lee una cadena acotada; si supera la cota la salta entera para no desalinear.
void leerCadena(std::ifstream* file, std::string& texto) {
    std::uint32_t len = 0;
    file->read(reinterpret_cast<char*>(&len), sizeof(len));
    if (len > kMaxCadena) {
        file->seekg(static_cast<std::streamoff>(len), std::ios::cur);
        texto.clear();
        return;
    }
    texto.assign(len, '\0');
    if (len > 0) file->read(texto.data(), static_cast<std::streamsize>(len));
}

void escribirFloat(std::ofstream* file, float valor) {
    file->write(reinterpret_cast<const char*>(&valor), sizeof(valor));
}

float leerFloat(std::ifstream* file, float porDefecto) {
    float valor = porDefecto;
    file->read(reinterpret_cast<char*>(&valor), sizeof(valor));
    return std::isfinite(valor) ? valor : porDefecto;
}

std::string relativa(const std::string& ruta) {
    return ruta.empty() ? ruta : EditorConfig::relativizarRuta(ruta);
}

std::string absoluta(const std::string& ruta) {
    return ruta.empty() ? ruta : EditorConfig::absolutizarRuta(ruta);
}

}  // namespace

void Terreno::serializeComponent(std::ofstream* file) {
    if (!file || !file->is_open()) return;
    // Guardar la escena guarda tambien lo que se esculpio o pinto: si no, al
    // reabrirla el .ftern tendria el terreno de antes.
    if (sinGuardar_ && !guardarDatos())
        std::cerr << "[Terreno] No se pudo guardar " << rutaDatos_ << ": "
                  << ultimoError_ << '\n';

    file->write(kTerrenoMagic, sizeof(kTerrenoMagic));
    file->write(reinterpret_cast<const char*>(&kTerrenoVersion), sizeof(kTerrenoVersion));
    escribirCadena(file, relativa(rutaDatos_));
    escribirFloat(file, distanciaDetalle_);
    escribirFloat(file, contrasteMezcla_);
    const auto cantidad = static_cast<std::uint32_t>(capas_.size());
    file->write(reinterpret_cast<const char*>(&cantidad), sizeof(cantidad));
    for (const CapaTerreno& c : capas_) {
        escribirCadena(file, c.nombre);
        for (float componente : c.color) escribirFloat(file, componente);
        escribirCadena(file, relativa(c.rutaTextura));
        escribirFloat(file, c.tamanoTextura);
        escribirCadena(file, relativa(c.rutaNormal));
        escribirFloat(file, c.fuerzaNormal);
        const std::uint8_t anti = c.antiTiling ? 1u : 0u;
        file->write(reinterpret_cast<const char*>(&anti), sizeof(anti));
    }
}

void Terreno::deserializeComponent(std::ifstream* file) {
    if (!file || !file->is_open()) return;
    char magic[4] = {};
    file->read(magic, sizeof(magic));
    if (file->gcount() != static_cast<std::streamsize>(sizeof(magic)) ||
        std::memcmp(magic, kTerrenoMagic, sizeof(magic)) != 0) {
        file->clear();
        file->seekg(-static_cast<std::streamoff>(file->gcount()), std::ios::cur);
        return;
    }
    std::uint32_t version = 0;
    file->read(reinterpret_cast<char*>(&version), sizeof(version));
    if (version < 1 || version > kTerrenoVersion) return;

    std::string ruta;
    leerCadena(file, ruta);
    setDistanciaDetalle(leerFloat(file, 0.0f));
    setContrasteMezcla(version >= 3 ? leerFloat(file, 0.0f) : 0.0f);
    std::uint32_t cantidad = kCapasIniciales;
    if (version >= 2) file->read(reinterpret_cast<char*>(&cantidad), sizeof(cantidad));
    if (!*file || cantidad < 1 || cantidad > static_cast<std::uint32_t>(kCapasMax)) return;
    // Las capas que faltan arrancan como las de un terreno nuevo.
    if (capas_.size() > cantidad) capas_.resize(cantidad);
    while (capas_.size() < cantidad) capas_.push_back(capaNueva());
    for (CapaTerreno& c : capas_) {
        leerCadena(file, c.nombre);
        for (float& componente : c.color)
            componente = std::clamp(leerFloat(file, componente), 0.0f, 1.0f);
        std::string textura;
        leerCadena(file, textura);
        c.rutaTextura = absoluta(textura);
        c.tamanoTextura = std::max(leerFloat(file, c.tamanoTextura), 0.01f);
        if (version >= 3) {
            std::string normal;
            leerCadena(file, normal);
            c.rutaNormal = absoluta(normal);
            c.fuerzaNormal = std::clamp(leerFloat(file, 1.0f), 0.0f, 2.0f);
            std::uint8_t anti = 0u;
            file->read(reinterpret_cast<char*>(&anti), sizeof(anti));
            c.antiTiling = (anti != 0u);
        } else {
            c.rutaNormal.clear();
            c.fuerzaNormal = 1.0f;
            c.antiTiling = false;
        }
    }
    ++revisionCapas_;
    // Los datos se leen en onLoaded, cuando la escena termina de cargar el
    // objeto.
    rutaDatos_ = absoluta(ruta);
    datos_.reset();
}
