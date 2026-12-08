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
// Pintura y capas del terreno en GPU: el splatmap repartido en grupos de 4
// canales, la tabla de las capas y el arreglo con sus texturas.

#include <cmath>
#include <exception>
#include <iostream>
#include <map>

#include <funshi_assets/TerrenoAsset.h>

#include "../../Assets/Imagenes/Image.h"
#include "../../Assets/Imagenes/TextureManager.h"
#include "../../Diagnosticos/RegistroDiagnosticos.h"
#include "../../Objetos/Componentes/Terreno/Terreno.h"
#include "TerrenoRendererDetalle.h"

namespace Rendering {

using namespace TerrenoDetalle;

namespace {

// Lado de las texturas de las capas en el arreglo: el de la mas grande, con
// este tope.
constexpr int kLadoTexturaMax = 2048;

// Canales 4g..4g+3 del rectangulo [x0, x1] x [z0, z1] del splatmap, como RGBA.
std::vector<std::uint8_t> grupo(const funshi::assets::DatosTerrenoAsset& datos, int g, int x0,
                                int z0, int x1, int z1) {
    const int resS = datos.resolucionSplat;
    const auto canales = static_cast<std::size_t>(datos.canalesSplat);
    const int ancho = x1 - x0 + 1, alto = z1 - z0 + 1;
    std::vector<std::uint8_t> salida(static_cast<std::size_t>(ancho * alto) * 4u);
    for (int z = 0; z < alto; ++z)
        for (int x = 0; x < ancho; ++x) {
            const std::size_t origen =
                (static_cast<std::size_t>(z0 + z) * static_cast<std::size_t>(resS) +
                 static_cast<std::size_t>(x0 + x)) * canales + static_cast<std::size_t>(g) * 4u;
            std::copy_n(datos.splatmap.begin() + static_cast<std::ptrdiff_t>(origen), 4,
                        salida.begin() + static_cast<std::ptrdiff_t>((z * ancho + x) * 4));
        }
    return salida;
}

// Remuestreo bilineal de una imagen RGBA a lado x lado, repitiendo los bordes
// como la textura en el terreno.
std::vector<std::uint8_t> remuestrear(const Image& img, int lado) {
    std::vector<std::uint8_t> salida(static_cast<std::size_t>(lado * lado) * 4u);
    if (img.width == lado && img.height == lado &&
        img.pixels.size() >= salida.size()) {
        std::copy_n(img.pixels.begin(), salida.size(), salida.begin());
        return salida;
    }
    auto pixel = [&](int x, int y, int c) {
        x = ((x % img.width) + img.width) % img.width;
        y = ((y % img.height) + img.height) % img.height;
        return static_cast<float>(
            img.pixels[(static_cast<std::size_t>(y) * static_cast<std::size_t>(img.width) +
                        static_cast<std::size_t>(x)) * 4u + static_cast<std::size_t>(c)]);
    };
    for (int y = 0; y < lado; ++y)
        for (int x = 0; x < lado; ++x) {
            const float fx = (static_cast<float>(x) + 0.5f) * img.width / lado - 0.5f;
            const float fy = (static_cast<float>(y) + 0.5f) * img.height / lado - 0.5f;
            const int x0 = static_cast<int>(std::floor(fx)), y0 = static_cast<int>(std::floor(fy));
            const float tx = fx - x0, ty = fy - y0;
            for (int c = 0; c < 4; ++c) {
                const float a = pixel(x0, y0, c) + (pixel(x0 + 1, y0, c) - pixel(x0, y0, c)) * tx;
                const float b =
                    pixel(x0, y0 + 1, c) + (pixel(x0 + 1, y0 + 1, c) - pixel(x0, y0 + 1, c)) * tx;
                salida[static_cast<std::size_t>((y * lado + x) * 4 + c)] =
                    static_cast<std::uint8_t>(std::lround(std::clamp(a + (b - a) * ty, 0.0f, 255.0f)));
            }
        }
    return salida;
}

}  // namespace

void TerrenoRenderer::subirPintura(GpuTerreno& gpu, const Terreno& terreno) {
    const auto& datos = *terreno.datos();
    const int resS = datos.resolucionSplat;
    const int grupos = datos.canalesSplat / 4;
    if (resS <= 0 || grupos <= 0 ||
        datos.splatmap.size() != static_cast<std::size_t>(resS) * static_cast<std::size_t>(resS) *
                                     static_cast<std::size_t>(datos.canalesSplat))
        return;
    if (gpu.splat == kInvalidHandle || gpu.resolucionSplat != resS || gpu.gruposSplat != grupos) {
        if (gpu.splat != kInvalidHandle) backend_->destroyTexture2DArray(gpu.splat);
        Backend::IRenderBackend::DescArregloTexturas2D desc;
        desc.width = resS;
        desc.height = resS;
        desc.layers = grupos;
        desc.clampToEdge = true;
        gpu.splat = backend_->createTexture2DArray(desc);
        gpu.resolucionSplat = resS;
        gpu.gruposSplat = grupos;
    }
    if (gpu.splat == kInvalidHandle) return;
    for (int g = 0; g < grupos; ++g) {
        const auto pixels = grupo(datos, g, 0, 0, resS - 1, resS - 1);
        backend_->updateTexture2DArray(
            gpu.splat, g, 0, 0,
            imagen(resS, resS, pixels.data(), TextureFormat::RGBA8, TextureFilter::Linear));
    }
}

void TerrenoRenderer::subirPinturaRegion(GpuTerreno& gpu, const Terreno& terreno, int x0,
                                         int z0, int x1, int z1) {
    if (x1 < x0 || z1 < z0) return;
    const auto& datos = *terreno.datos();
    for (int g = 0; g < gpu.gruposSplat; ++g) {
        const auto pixels = grupo(datos, g, x0, z0, x1, z1);
        backend_->updateTexture2DArray(gpu.splat, g, x0, z0,
                                       imagen(x1 - x0 + 1, z1 - z0 + 1, pixels.data(),
                                              TextureFormat::RGBA8, TextureFilter::Linear));
    }
}

std::shared_ptr<const Image> TerrenoRenderer::imagenCapa(const std::string& ruta) {
    if (ruta.empty() || !textureManager_ || texturasFallidas_.count(ruta) != 0) return nullptr;
    auto it = imagenesCapa_.find(ruta);
    if (it != imagenesCapa_.end()) return it->second;
    try {
        auto img = textureManager_->getTexture(ruta);
        if (!img || img->isEmpty() || img->width <= 0 || img->height <= 0)
            throw std::runtime_error("imagen vacia");
        return imagenesCapa_.emplace(ruta, std::move(img)).first->second;
    } catch (const std::exception& e) {
        texturasFallidas_.insert(ruta);
        registrarExcepcionDiagnostica("Rendering/TerrenoRenderer", e,
                                      NivelDiagnostico::Advertencia);
        std::cerr << "[TerrenoRenderer] Textura de capa '" << ruta << "': " << e.what() << '\n';
        return nullptr;
    }
}

void TerrenoRenderer::subirCapas(GpuTerreno& gpu, const Terreno& terreno) {
    const auto& capas = terreno.capas();
    const int cantidad = static_cast<int>(capas.size());

    // Una entrada del arreglo por textura difusa y otra para normales distintas.
    std::map<std::string, int> indiceTextura;
    std::vector<std::shared_ptr<const Image>> imagenes;
    int lado = 1;
    std::map<std::string, int> indiceNormal;
    std::vector<std::shared_ptr<const Image>> imagenesNormal;
    int ladoNormal = 1;
    for (const CapaTerreno& capa : capas) {
        if (indiceTextura.count(capa.rutaTextura) == 0) {
            auto img = imagenCapa(capa.rutaTextura);
            if (img && imagenes.size() < 255u) {
                indiceTextura.emplace(capa.rutaTextura, static_cast<int>(imagenes.size()));
                imagenes.push_back(img);
                lado = std::max({lado, img->width, img->height});
            }
        }
        if (indiceNormal.count(capa.rutaNormal) == 0) {
            auto imgN = imagenCapa(capa.rutaNormal);
            if (imgN && imagenesNormal.size() < 255u) {
                indiceNormal.emplace(capa.rutaNormal, static_cast<int>(imagenesNormal.size()));
                imagenesNormal.push_back(imgN);
                ladoNormal = std::max({ladoNormal, imgN->width, imgN->height});
            }
        }
    }
    lado = std::min(lado, kLadoTexturaMax);
    ladoNormal = std::min(ladoNormal, kLadoTexturaMax);

    auto subirArreglo = [&](Backend::Handle& destino,
                            const std::vector<std::shared_ptr<const Image>>& lista, int tam) {
        if (destino != kInvalidHandle) backend_->destroyTexture2DArray(destino);
        destino = kInvalidHandle;
        if (lista.empty()) return;
        Backend::IRenderBackend::DescArregloTexturas2D desc;
        desc.width = tam;
        desc.height = tam;
        desc.layers = static_cast<int>(lista.size());
        desc.generateMipmaps = true;
        destino = backend_->createTexture2DArray(desc);
        for (std::size_t i = 0; i < lista.size() && destino != kInvalidHandle; ++i) {
            const auto pixels = remuestrear(*lista[i], tam);
            backend_->updateTexture2DArray(
                destino, static_cast<int>(i), 0, 0,
                imagen(tam, tam, pixels.data(), TextureFormat::RGBA8, TextureFilter::Linear));
        }
        if (destino != kInvalidHandle) backend_->generateMipmaps2DArray(destino);
    };

    subirArreglo(gpu.texturasCapas, imagenes, lado);
    subirArreglo(gpu.normalesCapas, imagenesNormal, ladoNormal);

    // Tabla de capas (cantidad x 3 texels RGBA8):
    // - Fila 0: RGB = color, A = entrada de uTexturasCapas (255 = sin textura).
    // - Fila 1: RG = tamano en centesimas (16 bits), B = entrada de uNormalesCapas
    //           (255 = sin normal map), A = fuerza normal (0..255 -> 0.0..2.0).
    // - Fila 2: R = antiTiling (255 = activo, 0 = desactivado).
    std::vector<std::uint8_t> tabla(static_cast<std::size_t>(cantidad) * 12u, 0u);
    for (int i = 0; i < cantidad; ++i) {
        const CapaTerreno& capa = capas[static_cast<std::size_t>(i)];
        std::uint8_t* fila0 = &tabla[static_cast<std::size_t>(i) * 4u];
        for (int c = 0; c < 3; ++c)
            fila0[c] = static_cast<std::uint8_t>(std::lround(std::clamp(capa.color[c], 0.0f, 1.0f) * 255.0f));
        auto it = indiceTextura.find(capa.rutaTextura);
        fila0[3] = (gpu.texturasCapas != kInvalidHandle && it != indiceTextura.end())
                       ? static_cast<std::uint8_t>(it->second)
                       : 255u;

        const auto centesimas = static_cast<std::uint32_t>(
            std::clamp(std::lround(capa.tamanoTextura * 100.0f), 1L, 65535L));
        std::uint8_t* fila1 = &tabla[(static_cast<std::size_t>(cantidad + i)) * 4u];
        fila1[0] = static_cast<std::uint8_t>(centesimas & 0xFFu);
        fila1[1] = static_cast<std::uint8_t>(centesimas >> 8);
        auto itN = indiceNormal.find(capa.rutaNormal);
        fila1[2] = (gpu.normalesCapas != kInvalidHandle && itN != indiceNormal.end())
                       ? static_cast<std::uint8_t>(itN->second)
                       : 255u;
        fila1[3] = static_cast<std::uint8_t>(
            std::lround(std::clamp(capa.fuerzaNormal, 0.0f, 2.0f) * 127.5f));

        std::uint8_t* fila2 = &tabla[(static_cast<std::size_t>(cantidad * 2 + i)) * 4u];
        fila2[0] = capa.antiTiling ? 255u : 0u;
    }
    if (gpu.datosCapas != kInvalidHandle) backend_->destroyTexture2D(gpu.datosCapas);
    gpu.datosCapas = backend_->createTexture2D(
        imagen(cantidad, 3, tabla.data(), TextureFormat::RGBA8, TextureFilter::Nearest));
    gpu.cantidadCapas = cantidad;
}

}  // namespace Rendering
