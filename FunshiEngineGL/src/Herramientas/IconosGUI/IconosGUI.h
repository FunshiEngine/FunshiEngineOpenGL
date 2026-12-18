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
#ifndef ICONOSGUI_H
#define ICONOSGUI_H

// _HAS_STD_BYTE=0 DEBE ir ANTES de cualquier include de stdlib en Windows
// para evitar colision con typedef 'byte' de rpcndr.h vs std::byte (C++17)
#ifdef _WIN32
#define _HAS_STD_BYTE 0
#endif

#include <string>
#include <unordered_map>
#include <unordered_set>
#include <imgui.h>

#include "../../Rendering/Backend/IRenderBackend.h"

class IconosGUI {
public:
    IconosGUI();
    ~IconosGUI();

    void init();

    bool estaInicializado() const { return inicializado; }

    ImTextureID getIconoCarpeta() const { return obtenerIcono("File-Image/folder.png"); }
    ImTextureID getIconoArchivo() const { return obtenerIcono("File-Image/file.png"); }
    ImTextureID getIconoCpp() const { return obtenerIcono("File-Image/cpp.png"); }
    ImTextureID getIconoHpp() const { return obtenerIcono("File-Image/hpp.png"); }
    ImTextureID getIconoJava() const { return obtenerIcono("File-Image/java.png"); }
    ImTextureID getIconoGameObject() const { return obtenerIcono("GUI-Image/Inspector/cubo.png"); }
    ImTextureID getIconoEscena() const { return obtenerIcono("GUI-Image/Inspector/scene-white.png"); }
    ImTextureID getIconoLogo() const { return aImTexture(iconoLogo); }
    ImTextureID getIconoDepuracion() const { return obtenerIcono("GUI-Image/MenuBar/debug-button-white.png"); }
    ImTextureID getIconoPlay() const { return obtenerIcono("GUI-Image/MenuBar/play-button-triangle-white.png"); }
    ImTextureID getIconoPausa() const { return obtenerIcono("GUI-Image/MenuBar/pause-button-white.png"); }
    ImTextureID getIconoReset() const { return obtenerIcono("GUI-Image/MenuBar/restart-button-white.png"); }
    ImTextureID getIconoStop() const { return obtenerIcono("GUI-Image/MenuBar/stop-button-white.png"); }
    // Proporcion ancho/alto del logo (1 si no cargo): util para dibujarlo
    // con un alto dado manteniendo el aspecto del asset.
    float aspectoLogo() const {
        return altoLogo > 0 ? static_cast<float>(anchoLogo) / altoLogo : 1.f;
    }
    ImTextureID getIconoPorExtension(const std::string& extension) const;

    // Icono de un componente, por su ruta relativa a la carpeta de imagenes
    // (la que declara el catalogo de componentes). Se carga la primera vez que
    // se pide y se queda en cache.
    ImTextureID getIconoComponente(const std::string& rutaRelativa);

private:
    // La GUI nunca ve handles: los convierte el backend a ImTextureID.
    static ImTextureID aImTexture(Rendering::Backend::Handle handle);
    static Rendering::Backend::Handle cargarPNG(const char* nombrePNG);
    static Rendering::Backend::Handle cargarPNG(const char* nombrePNG, int* ancho,
                                                int* alto);
    ImTextureID obtenerIcono(const std::string& rutaRelativa) const;

    // Logo del motor (cargado en init() porque el menu de inicio lo muestra
    // desde el primer frame y necesita sus dimensiones para el aspecto).
    Rendering::Backend::Handle iconoLogo = Rendering::Backend::kInvalidHandle;
    int anchoLogo = 0;
    int altoLogo = 0;

    // Todos los demas iconos (explorador, barra, extensiones y componentes) se
    // cargan bajo demanda la primera vez que la interfaz los dibuja.
    mutable std::unordered_map<std::string, Rendering::Backend::Handle> cacheIconos_;
    mutable std::unordered_set<std::string> iconosFallidos_;
    bool inicializado = false;
};

#endif