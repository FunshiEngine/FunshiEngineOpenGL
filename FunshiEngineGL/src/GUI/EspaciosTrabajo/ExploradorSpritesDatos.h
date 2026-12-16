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
#ifndef GUI_ESPACIOS_TRABAJO_EXPLORADOR_SPRITES_DATOS_H
#define GUI_ESPACIOS_TRABAJO_EXPLORADOR_SPRITES_DATOS_H

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

#include "../../Scenes/Editor/SeleccionMultiple.h"

// Logica pura (sin ImGui ni OpenGL) del explorador visual de sprites para el
// editor de animaciones: clasificacion de carpetas/imagenes, filtro de texto,
// migas de navegacion y seleccion simple/multiple (clic, Ctrl+clic, Shift+clic).
namespace ExploradorSpritesDatos {

struct Entrada {
    std::string nombre;
    std::string rutaRelativa;  // relativa a la raiz de assets (con '/')
    std::string rutaAbsoluta;
    bool esCarpeta = false;
};

struct Resultado {
    bool confirmado = false;
    bool comoSpritesheet = false;
    int columnas = 1;
    int filas = 1;
    std::vector<std::string> rutasRelativas;
};

inline std::string aMinusculas(std::string texto) {
    std::transform(texto.begin(), texto.end(), texto.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return texto;
}

inline bool esImagenSprite(const std::string& ruta) {
    if (ruta.empty()) return false;
    const std::string ext =
        aMinusculas(std::filesystem::path(ruta).extension().string());
    return ext == ".png" || ext == ".jpg" || ext == ".jpeg" ||
           ext == ".tga" || ext == ".bmp";
}

inline bool coincideFiltro(const std::string& nombre, const std::string& filtro) {
    if (filtro.empty()) return true;
    return aMinusculas(nombre).find(aMinusculas(filtro)) != std::string::npos;
}

// Acota `carpeta` para que siempre quede dentro de `raizAssets` (si no existe
// o intenta escapar por encima, devuelve `raizAssets`).
inline std::filesystem::path acotarACarpetaRaiz(const std::string& raizAssets,
                                                const std::string& carpeta) {
    namespace fs = std::filesystem;
    if (raizAssets.empty()) return {};
    std::error_code ec;
    const fs::path raiz = fs::weakly_canonical(fs::path(raizAssets), ec);
    const fs::path base = ec ? fs::path(raizAssets) : raiz;
    if (carpeta.empty()) return base;

    ec.clear();
    fs::path objetivo = fs::weakly_canonical(fs::path(carpeta), ec);
    if (ec || !fs::is_directory(objetivo, ec)) return base;

    ec.clear();
    const fs::path rel = fs::relative(objetivo, base, ec);
    if (ec) return base;
    const std::string relStr = rel.generic_string();
    if (relStr == ".." || relStr.rfind("../", 0) == 0) return base;
    return objetivo;
}

// Lista subcarpetas e imagenes de `carpetaActual` (primero carpetas ordenadas,
// luego imagenes ordenadas). Si hay filtro de texto, filtra por nombre.
inline std::vector<Entrada> listarCarpeta(const std::string& raizAssets,
                                          const std::string& carpetaActual,
                                          const std::string& filtro = "") {
    namespace fs = std::filesystem;
    std::vector<Entrada> carpetas;
    std::vector<Entrada> imagenes;
    if (raizAssets.empty()) return {};

    std::error_code ec;
    const fs::path raiz = acotarACarpetaRaiz(raizAssets, raizAssets);
    const fs::path dir = acotarACarpetaRaiz(raizAssets, carpetaActual);
    if (dir.empty() || !fs::is_directory(dir, ec)) return {};

    fs::directory_iterator it(dir, fs::directory_options::skip_permission_denied, ec);
    const fs::directory_iterator fin;
    for (; !ec && it != fin; it.increment(ec)) {
        std::error_code ecTipo;
        const fs::path p = it->path();
        const std::string nombre = p.filename().string();
        if (nombre.empty() || nombre[0] == '.') continue;
        if (it->is_directory(ecTipo) && !ecTipo) {
            if (!coincideFiltro(nombre, filtro)) continue;
            Entrada e;
            e.nombre = nombre;
            e.rutaAbsoluta = p.string();
            ecTipo.clear();
            const fs::path rel = fs::relative(p, raiz, ecTipo);
            e.rutaRelativa = ecTipo ? nombre : rel.generic_string();
            e.esCarpeta = true;
            carpetas.push_back(std::move(e));
        } else if (it->is_regular_file(ecTipo) && !ecTipo) {
            if (!esImagenSprite(nombre) || !coincideFiltro(nombre, filtro)) continue;
            Entrada e;
            e.nombre = nombre;
            e.rutaAbsoluta = p.string();
            ecTipo.clear();
            const fs::path rel = fs::relative(p, raiz, ecTipo);
            e.rutaRelativa = ecTipo ? nombre : rel.generic_string();
            e.esCarpeta = false;
            imagenes.push_back(std::move(e));
        }
    }

    auto porNombre = [](const Entrada& a, const Entrada& b) {
        return aMinusculas(a.nombre) < aMinusculas(b.nombre);
    };
    std::sort(carpetas.begin(), carpetas.end(), porNombre);
    std::sort(imagenes.begin(), imagenes.end(), porNombre);

    carpetas.insert(carpetas.end(),
                    std::make_move_iterator(imagenes.begin()),
                    std::make_move_iterator(imagenes.end()));
    return carpetas;
}

// Partes de la ruta para Widgets::migas ("Assets", "Sprites", "Heroe"...).
inline std::vector<std::string> partesMigas(const std::string& raizAssets,
                                            const std::string& carpetaActual) {
    namespace fs = std::filesystem;
    std::vector<std::string> partes;
    if (raizAssets.empty()) return partes;
    const fs::path raiz = acotarACarpetaRaiz(raizAssets, raizAssets);
    const fs::path dir = acotarACarpetaRaiz(raizAssets, carpetaActual);
    std::string nombreRaiz = raiz.filename().string();
    if (nombreRaiz.empty()) nombreRaiz = "Assets";
    partes.push_back(nombreRaiz);

    std::error_code ec;
    const fs::path rel = fs::relative(dir, raiz, ec);
    if (!ec) {
        for (const fs::path& comp : rel) {
            const std::string s = comp.string();
            if (s.empty() || s == "." || s == "..") continue;
            partes.push_back(s);
        }
    }
    return partes;
}

inline std::string rutaDesdeMiga(const std::string& raizAssets,
                                 const std::vector<std::string>& partes,
                                 int indice) {
    namespace fs = std::filesystem;
    fs::path ruta = acotarACarpetaRaiz(raizAssets, raizAssets);
    if (indice <= 0) return ruta.string();
    const int limite = std::min(indice, static_cast<int>(partes.size()) - 1);
    for (int i = 1; i <= limite; ++i) {
        ruta /= partes[static_cast<std::size_t>(i)];
    }
    return ruta.string();
}

// Aplica un clic sobre una imagen en la grilla: simple, Ctrl (alternar) o Shift (rango).
inline void aplicarSeleccionClick(std::vector<std::string>& seleccion,
                                  std::string& ancla,
                                  const std::vector<std::string>& ordenImagenes,
                                  const std::string& ruta,
                                  bool conCtrl,
                                  bool conShift) {
    if (ruta.empty()) return;
    if (conShift && !ancla.empty()) {
        auto rango = SeleccionMultiple::calcularRango(ordenImagenes, ancla, ruta);
        if (!rango.empty()) {
            seleccion = std::move(rango);
        } else {
            seleccion = {ruta};
            ancla = ruta;
        }
    } else if (conCtrl) {
        SeleccionMultiple::alternar(seleccion, ruta);
        ancla = ruta;
    } else {
        seleccion = {ruta};
        ancla = ruta;
    }
}

}  // namespace ExploradorSpritesDatos

#endif  // GUI_ESPACIOS_TRABAJO_EXPLORADOR_SPRITES_DATOS_H
