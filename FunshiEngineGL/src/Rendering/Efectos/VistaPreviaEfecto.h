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
#ifndef VISTAPREVIAEFECTO_H
#define VISTAPREVIAEFECTO_H

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "../Backend/IRenderBackend.h"
#include "funshi/escena/Componentes.h"

class RenderTarget;
class TextureGL;
class TextureManager;
struct Image;

namespace Rendering {
class GestorShaders;

// Vista previa del taller de efectos: compila un fragment (el texto del
// editor, aunque no este guardado) y lo aplica sobre una imagen de prueba o
// una imagen del proyecto, en un target propio que la interfaz muestra.
class VistaPreviaEfecto {
public:
    explicit VistaPreviaEfecto(Backend::IRenderBackend& backend);
    ~VistaPreviaEfecto();

    // Compila el fragment. Devuelve "" si compila o el mensaje de error.
    std::string compilar(const std::string& fuente);
    bool compilado() const noexcept { return compilado_; }

    // Imagen de origen: ruta de una imagen del proyecto ("" = patron de
    // prueba). Devuelve false si no se pudo cargar (queda el patron).
    bool fijarImagen(const std::string& ruta, TextureManager* texturas);

    struct Valores {
        float intensidad = 1.0f;
        float tiempo = 0.0f;
        float parametros[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        const std::vector<funshi::escena::ParametroEfecto>* uniformes = nullptr;
    };
    // Dibuja el efecto en un target de ese tamano. Devuelve el id de la
    // textura para ImGui (nullptr si no hay nada que mostrar).
    void* dibujar(int ancho, int alto, const Valores& valores, TextureManager* texturas);

    // Libera los recursos GL (con el contexto vivo).
    void destruir();

private:
    Backend::IRenderBackend& backend_;
    std::unique_ptr<GestorShaders> gestor_;
    std::unique_ptr<RenderTarget> salida_;
    Backend::Handle origen_ = Backend::kInvalidHandle;
    bool origenPropio_ = false;  // el patron es nuestro; la imagen es de TextureGL
    std::unique_ptr<TextureGL> imagen_;
    bool compilado_ = false;
    // Texturas de los parametros, por ruta.
    std::map<std::string, std::unique_ptr<TextureGL>> texturas_;

    void asegurarPatron();
};

}  // namespace Rendering

#endif  // VISTAPREVIAEFECTO_H
