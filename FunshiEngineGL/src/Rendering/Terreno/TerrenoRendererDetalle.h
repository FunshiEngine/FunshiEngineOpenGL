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
// Partes internas de TerrenoRenderer que comparten TerrenoRenderer.cpp y
// TerrenoRendererCapas.cpp.
#ifndef RENDERING_TERRENO_TERRENORENDERERDETALLE_H
#define RENDERING_TERRENO_TERRENORENDERERDETALLE_H

#include <algorithm>
#include <cstdint>
#include <vector>

#include "TerrenoRenderer.h"

namespace Rendering {

namespace TerrenoDetalle {

using Backend::Handle;
using Backend::Image2D;
using Backend::kInvalidHandle;
using Backend::TextureFilter;
using Backend::TextureFormat;

constexpr int kUnidadAlturas = 0;
constexpr int kUnidadSplat = 1;
constexpr int kUnidadHuecos = 2;
// 4..11 son de las sombras.
constexpr int kUnidadTexturasCapas = 12;
constexpr int kUnidadDatosCapas = 13;
constexpr int kUnidadNormalesCapas = 14;
// Frames sin dibujarse tras los que se suelta la GPU de un terreno.
constexpr std::uint64_t kFramesSinUso = 120;

inline Image2D imagen(int ancho, int alto, const void* pixels, TextureFormat formato,
                      TextureFilter filtro) {
    Image2D img;
    img.width = ancho;
    img.height = alto;
    img.pixels = static_cast<const unsigned char*>(pixels);
    img.format = formato;
    img.filter = filtro;
    img.clampToEdge = true;
    return img;
}

// Copia el rectangulo [x0, x0 + ancho) x [z0, z0 + alto) de una imagen de
// "lado" pixels por fila.
template <typename T>
std::vector<T> recorte(const std::vector<T>& origen, int lado, int componentes, int x0,
                       int z0, int ancho, int alto) {
    std::vector<T> salida(static_cast<std::size_t>(ancho * alto * componentes));
    for (int z = 0; z < alto; ++z) {
        const auto* fila = origen.data() +
                           (static_cast<std::size_t>(z0 + z) * static_cast<std::size_t>(lado) +
                            static_cast<std::size_t>(x0)) * static_cast<std::size_t>(componentes);
        std::copy(fila, fila + ancho * componentes,
                  salida.data() + static_cast<std::size_t>(z * ancho * componentes));
    }
    return salida;
}

}  // namespace TerrenoDetalle

struct TerrenoRenderer::GpuTerreno {
    Backend::IRenderBackend* backend = nullptr;
    Backend::Handle alturas = Backend::kInvalidHandle;
    // Arreglo RGBA8: la capa g del arreglo lleva los pesos de las capas
    // 4g..4g+3 del terreno.
    Backend::Handle splat = Backend::kInvalidHandle;
    Backend::Handle huecos = Backend::kInvalidHandle;
    // Tabla de las capas (cantidad x 3 texels) y arreglos de sus texturas y normales.
    Backend::Handle datosCapas = Backend::kInvalidHandle;
    Backend::Handle texturasCapas = Backend::kInvalidHandle;
    Backend::Handle normalesCapas = Backend::kInvalidHandle;
    bool hayHuecos = false;
    int resolucion = 0;
    int resolucionSplat = 0;
    int gruposSplat = 0;
    int cantidadCapas = 0;
    std::uint64_t revisionAlturas = 0;
    std::uint64_t revisionPintura = 0;
    std::uint64_t revisionHuecos = 0;
    std::uint64_t revisionCapas = 0;
    std::uint64_t ultimoFrame = 0;
    Cdlod::QuadtreeTerreno quadtree;

    ~GpuTerreno() {
        if (!backend) return;
        for (Backend::Handle h : {alturas, huecos, datosCapas})
            if (h != Backend::kInvalidHandle) backend->destroyTexture2D(h);
        for (Backend::Handle h : {splat, texturasCapas, normalesCapas})
            if (h != Backend::kInvalidHandle) backend->destroyTexture2DArray(h);
    }

    void subir(Backend::Handle& textura, const Backend::Image2D& img) {
        if (textura == Backend::kInvalidHandle) textura = backend->createTexture2D(img);
        else backend->updateTexture2D(textura, img);
    }
};

}  // namespace Rendering

#endif  // RENDERING_TERRENO_TERRENORENDERERDETALLE_H
