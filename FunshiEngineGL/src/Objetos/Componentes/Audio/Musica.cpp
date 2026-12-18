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
#include "Musica.h"

#include "../../../Audio/AudioEngine.h"
#include "../../../Configuracion/EditorConfig.h"
#include "Herramientas/LimitesSerializacion.h"

#include <cstdint>
#include <iostream>

namespace {
constexpr std::uint32_t kMusicaMagic = 0x3153554Du; // "MUS1"
constexpr std::uint32_t kMusicaVersion = 1u;
} // namespace

void Musica::serializeComponent(std::ofstream* file) {
    if (!file || !file->is_open()) return;
    std::vector<std::string> relativas;
    relativas.reserve(rutas.size());
    std::uint32_t payloadLen = sizeof(std::uint32_t) + 2u * sizeof(float) + 2u;
    for (const std::string& ruta : rutas) {
        std::string r = EditorConfig::relativizarRuta(ruta);
        payloadLen +=
            static_cast<std::uint32_t>(sizeof(std::uint32_t) + r.size());
        relativas.push_back(std::move(r));
    }

    file->write(reinterpret_cast<const char*>(&kMusicaMagic),
                sizeof(kMusicaMagic));
    file->write(reinterpret_cast<const char*>(&kMusicaVersion),
                sizeof(kMusicaVersion));
    file->write(reinterpret_cast<const char*>(&payloadLen), sizeof(payloadLen));

    const std::uint32_t cantidad = static_cast<std::uint32_t>(relativas.size());
    file->write(reinterpret_cast<const char*>(&cantidad), sizeof(cantidad));
    for (const std::string& rutaGuardada : relativas) {
        const std::uint32_t len =
            static_cast<std::uint32_t>(rutaGuardada.size());
        file->write(reinterpret_cast<const char*>(&len), sizeof(len));
        if (len > 0u) {
            file->write(rutaGuardada.data(), static_cast<std::streamsize>(len));
        }
    }
    file->write(reinterpret_cast<const char*>(&volume), sizeof(float));
    file->write(reinterpret_cast<const char*>(&duracionFundido), sizeof(float));
    const std::uint8_t autoPlay = reproduccionAutomatica ? 1u : 0u;
    const std::uint8_t repetir = repetirLista ? 1u : 0u;
    file->write(reinterpret_cast<const char*>(&autoPlay), sizeof(autoPlay));
    file->write(reinterpret_cast<const char*>(&repetir), sizeof(repetir));
}

void Musica::deserializeComponent(std::ifstream* file) {
    if (!file || !file->is_open()) return;
    rutas.clear();

    const std::streampos inicio = file->tellg();
    std::uint32_t magic = 0u;
    file->read(reinterpret_cast<char*>(&magic), sizeof(magic));
    if (*file && magic == kMusicaMagic) {
        std::uint32_t version = 0u;
        std::uint32_t payloadLen = 0u;
        file->read(reinterpret_cast<char*>(&version), sizeof(version));
        file->read(reinterpret_cast<char*>(&payloadLen), sizeof(payloadLen));
        if (!*file || version < 1u || payloadLen < sizeof(std::uint32_t)) {
            file->setstate(std::ios::failbit);
            return;
        }
        const std::streampos posDatos = file->tellg();
        std::uint32_t cantidad = 0u;
        file->read(reinterpret_cast<char*>(&cantidad), sizeof(cantidad));
        if (!*file || cantidad > LimitesSerializacion::kCantidad) {
            file->setstate(std::ios::failbit);
            return;
        }
        for (std::uint32_t i = 0; i < cantidad; ++i) {
            std::uint32_t len = 0u;
            file->read(reinterpret_cast<char*>(&len), sizeof(len));
            if (!*file || len > LimitesSerializacion::kRuta) {
                file->setstate(std::ios::failbit);
                return;
            }
            std::string ruta;
            if (len > 0u) {
                ruta.resize(len);
                file->read(ruta.data(), static_cast<std::streamsize>(len));
            }
            rutas.push_back(EditorConfig::absolutizarRuta(ruta));
        }
        file->read(reinterpret_cast<char*>(&volume), sizeof(float));
        file->read(reinterpret_cast<char*>(&duracionFundido), sizeof(float));
        std::uint8_t autoPlay = 0u;
        std::uint8_t repetir = 0u;
        file->read(reinterpret_cast<char*>(&autoPlay), sizeof(autoPlay));
        file->read(reinterpret_cast<char*>(&repetir), sizeof(repetir));
        reproduccionAutomatica = autoPlay != 0u;
        repetirLista = repetir != 0u;
        if (posDatos != std::streampos(-1)) {
            file->seekg(posDatos + static_cast<std::streamoff>(payloadLen));
        }
        return;
    }

    file->clear();
    file->seekg(inicio);
    std::size_t cantidad = 0;
    if (!LimitesSerializacion::leerLongitud(*file, cantidad,
                                            LimitesSerializacion::kCantidad, 1,
                                            0)) {
        std::cerr << "Cantidad de pistas de musica invalida en el binario ("
                  << cantidad << "); se corta la lectura del componente\n";
        file->setstate(std::ios::failbit);
        return;
    }

    for (std::size_t i = 0; i < cantidad; ++i) {
        std::size_t len = 0;
        if (!LimitesSerializacion::leerLongitud(*file, len,
                                                LimitesSerializacion::kRuta, 1,
                                                0)) {
            std::cerr << "Ruta de pista de musica invalida en el binario (len "
                      << len << "); se corta la lectura del componente\n";
            file->setstate(std::ios::failbit);
            return;
        }
        std::string ruta;
        if (len > 0) {
            ruta.resize(len);
            file->read(ruta.data(), static_cast<std::streamsize>(len));
        }
        rutas.push_back(EditorConfig::absolutizarRuta(ruta));
    }

    file->read(reinterpret_cast<char*>(&volume), sizeof(float));
    file->read(reinterpret_cast<char*>(&duracionFundido), sizeof(float));
    file->read(reinterpret_cast<char*>(&reproduccionAutomatica), sizeof(bool));
    file->read(reinterpret_cast<char*>(&repetirLista), sizeof(bool));
}

void Musica::anadirRuta(std::string ruta) {
    if (ruta.empty()) return;
    rutas.push_back(std::move(ruta));
}

void Musica::quitarRuta(std::size_t indice) {
    if (indice >= rutas.size()) return;
    rutas.erase(rutas.begin() + static_cast<std::ptrdiff_t>(indice));
}

void Musica::moverRuta(std::size_t desde, std::size_t hasta) {
    if (desde >= rutas.size() || hasta >= rutas.size()) return;
    if (desde == hasta) return;
    const std::string ruta = rutas[desde];
    rutas.erase(rutas.begin() + static_cast<std::ptrdiff_t>(desde));
    rutas.insert(rutas.begin() + static_cast<std::ptrdiff_t>(hasta),
                 std::move(ruta));
}

void Musica::reproducir() {
    if (!motor || rutas.empty()) return;
    // El motor recibe la lista entera (es la que se sigue al pasar a la pista
    // siguiente) y arranca por la primera.
    motor->establecerMusicas(rutas, repetirLista);
    motor->reproducirMusica(rutas.front(), volume, duracionFundido);
}

void Musica::detener() {
    if (!motor) return;
    motor->detenerMusica(duracionFundido);
}
