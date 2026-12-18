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

// Windows.h ANTES del header propio y de la stdlib, para que
// _HAS_STD_BYTE=0 surta efecto antes de que la stdlib defina std::byte.
#ifdef _WIN32
#define _HAS_STD_BYTE 0
#include <windows.h>
#else
#include <unistd.h>
#endif

#include "IconosGUI.h"
#include "RutasIconos.h"
#include <fstream>
#include <iostream>
#include <cctype>
#include <cstring>
#include <string>
#include <vector>

// Solo las declaraciones: la implementacion de stb_image vive en su propia
// unidad (External/stb_image/stb_image_impl.cpp).
#include <stb_image/stb_image.h>

IconosGUI::IconosGUI() {}

IconosGUI::~IconosGUI() {
    if (iconoLogo != Rendering::Backend::kInvalidHandle) {
        Rendering::Backend::activeBackend().destroyTexture2D(iconoLogo);
        iconoLogo = Rendering::Backend::kInvalidHandle;
    }
    for (auto& par : cacheIconos_) {
        if (par.second != Rendering::Backend::kInvalidHandle) {
            Rendering::Backend::activeBackend().destroyTexture2D(par.second);
        }
    }
    cacheIconos_.clear();
    iconosFallidos_.clear();
}

void IconosGUI::init() {
    if (inicializado) return;
    // En arranque frio solo se carga el logo (necesario desde el primer frame
    // del menu). El resto de los iconos se decodifica y sube a GPU a demanda.
    iconoLogo = cargarPNG("Logo/FunshiEngineGL_Isotipo_Blanco.png", &anchoLogo,
                          &altoLogo);
    if (altoLogo < 1) altoLogo = 1;
    inicializado = true;
}

ImTextureID IconosGUI::obtenerIcono(const std::string& rutaRelativa) const {
    if (rutaRelativa.empty()) return ImTextureID_Invalid;
    auto it = cacheIconos_.find(rutaRelativa);
    if (it != cacheIconos_.end()) {
        return aImTexture(it->second);
    }
    if (iconosFallidos_.find(rutaRelativa) != iconosFallidos_.end()) {
        return ImTextureID_Invalid;
    }
    const Rendering::Backend::Handle handle = cargarPNG(rutaRelativa.c_str());
    if (handle == Rendering::Backend::kInvalidHandle) {
        iconosFallidos_.insert(rutaRelativa);
        return ImTextureID_Invalid;
    }
    cacheIconos_.emplace(rutaRelativa, handle);
    return aImTexture(handle);
}

ImTextureID IconosGUI::aImTexture(Rendering::Backend::Handle handle) {
    if (handle == Rendering::Backend::kInvalidHandle) return ImTextureID_Invalid;
    const void* descriptor =
        Rendering::Backend::activeBackend().imguiTextureId(handle);
    return descriptor
               ? static_cast<ImTextureID>(reinterpret_cast<std::intptr_t>(
                     descriptor))
               : ImTextureID_Invalid;
}

Rendering::Backend::Handle IconosGUI::cargarPNG(const char* nombrePNG) {
    int ancho = 0, alto = 0;
    return cargarPNG(nombrePNG, &ancho, &alto);
}

Rendering::Backend::Handle IconosGUI::cargarPNG(const char* nombrePNG,
                                                int* ancho, int* alto) {
    // El orden de busqueda vive en RutasIconos (compartido con las pruebas
    // headless, que comprueban que cada icono declarado exista en disco).
    const std::string rutaEncontrada = RutasIconos::resolverRuta(nombrePNG);
    if (rutaEncontrada.empty()) {
        std::cerr << "[IconosGUI] No se encontro la imagen '" << nombrePNG
                  << "' (se probaron varias rutas relativas al ejecutable y al "
                     "directorio de trabajo).\n";
        return Rendering::Backend::kInvalidHandle;
    }

    int anchoLocal = 0, altoLocal = 0, canales = 0;
    unsigned char* pixeles =
        stbi_load(rutaEncontrada.c_str(), &anchoLocal, &altoLocal, &canales, 4);
    if (!pixeles) {
        std::cerr << "[IconosGUI] stbi_load fallo en: " << rutaEncontrada << "\n";
        return Rendering::Backend::kInvalidHandle;
    }
    if (ancho) *ancho = anchoLocal;
    if (alto) *alto = altoLocal;

    // La textura se crea por el backend (con mipmaps trilineales para que la
    // minificacion a tamanos chicos no produzca "dientes"/alias) y la GUI
    // recibe el descriptor opaco cuando la pinta. Ningun GL aca.
    Rendering::Backend::Image2D gpuImage;
    gpuImage.width = anchoLocal;
    gpuImage.height = altoLocal;
    gpuImage.pixels = pixeles;
    gpuImage.generateMipmaps = true;
    const Rendering::Backend::Handle textura =
        Rendering::Backend::activeBackend().createTexture2D(gpuImage);

    stbi_image_free(pixeles);
    if (textura == Rendering::Backend::kInvalidHandle) {
        std::cerr << "[IconosGUI] createTexture2D fallo en: " << rutaEncontrada
                  << "\n";
        return Rendering::Backend::kInvalidHandle;
    }
    std::cout << "[IconosGUI] Textura cargada: " << rutaEncontrada
              << " (" << anchoLocal << "x" << altoLocal << ")\n";
    return textura;
}

ImTextureID IconosGUI::getIconoPorExtension(const std::string& extension) const {
    std::string ext = extension;
    for (auto& c : ext) c = (char)tolower((unsigned char)c);

    if (ext == ".cpp" || ext == ".cc" || ext == ".cxx" || ext == ".c") return obtenerIcono("File-Image/cpp.png");
    if (ext == ".h" || ext == ".hpp" || ext == ".hh" || ext == ".hxx") return obtenerIcono("File-Image/hpp.png");
    if (ext == ".java") return obtenerIcono("File-Image/java.png");

    // Assets y formatos: modelos, imagenes, audio, fuentes y datos.
    if (ext == ".blend" || ext == ".blend1") return obtenerIcono("File-Image/blend.png");
    if (ext == ".max" || ext == ".3ds") return obtenerIcono("File-Image/max.png");
    if (ext == ".ma" || ext == ".mb") return obtenerIcono("File-Image/maya.png");
    if (ext == ".fbx") return obtenerIcono("File-Image/fbx.png");
    if (ext == ".obj") return obtenerIcono("File-Image/obj.png");
    if (ext == ".prefab") return obtenerIcono("File-Image/prefab.png");
    if (ext == ".fnep") return aImTexture(iconoLogo);
    if (ext == ".png") return obtenerIcono("File-Image/png.png");
    if (ext == ".jpg" || ext == ".jpe") return obtenerIcono("File-Image/jpg.png");
    if (ext == ".jpeg") return obtenerIcono("File-Image/jpeg.png");
    if (ext == ".tga") return obtenerIcono("File-Image/tga.png");
    if (ext == ".hdr") return obtenerIcono("File-Image/hdr.png");
    if (ext == ".exr") return obtenerIcono("File-Image/exr.png");
    if (ext == ".psd") return obtenerIcono("File-Image/psd.png");
    if (ext == ".mp3") return obtenerIcono("File-Image/mp3.png");
    if (ext == ".wav") return obtenerIcono("File-Image/wav.png");
    if (ext == ".ogg") return obtenerIcono("File-Image/ogg.png");
    if (ext == ".ttf") return obtenerIcono("File-Image/ttf.png");
    if (ext == ".otf") return obtenerIcono("File-Image/otf.png");
    if (ext == ".json") return obtenerIcono("File-Image/json.png");
    if (ext == ".xml") return obtenerIcono("File-Image/xml.png");
    if (ext == ".csv") return obtenerIcono("File-Image/csv.png");
    if (ext == ".rs") return obtenerIcono("File-Image/rs.png");
    if (ext == ".db" || ext == ".sqlite" || ext == ".sqlite3") return obtenerIcono("File-Image/db.png");
    if (ext == ".mtl") return obtenerIcono("File-Image/mtl.png");
    if (ext == ".rar" || ext == ".7z" || ext == ".tar" || ext == ".gz") return obtenerIcono("File-Image/rar.png");
    if (ext == ".zip") return obtenerIcono("File-Image/zip.png");
    return obtenerIcono("File-Image/file.png");
}

ImTextureID IconosGUI::getIconoComponente(const std::string& rutaRelativa) {
    return obtenerIcono(rutaRelativa);
}