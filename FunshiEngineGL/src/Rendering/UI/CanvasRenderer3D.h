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
#ifndef CANVAS_RENDERER_3D_H
#define CANVAS_RENDERER_3D_H

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "AtlasFuente.h"
#include "GeometriaCanvas.h"
#include "../Backend/IRenderBackend.h"

class ShaderProgram;
class TextureGL;
class TextureManager;

namespace Rendering {
class GestorShaders;

// Dibuja en la escena 3D los Canvas en modo Camara y Mundo.
//
// Recibe la geometria ya armada (GeometriaCanvas) y la sube a lotes del
// backend (el mismo formato que las particulas). Cada Canvas guarda sus lotes
// entre frames y solo los vuelve a subir cuando la geometria cambio: un Canvas
// quieto no toca la GPU. El atlas del texto se arma una vez con la fuente del
// motor.
//
// Se dibuja con mezcla, prueba de profundidad y sin escribir profundidad: un
// objeto delante tapa al Canvas, y los elementos se apilan en su orden.
class CanvasRenderer3D {
public:
    CanvasRenderer3D();
    ~CanvasRenderer3D();
    CanvasRenderer3D(const CanvasRenderer3D&) = delete;
    CanvasRenderer3D& operator=(const CanvasRenderer3D&) = delete;

    void setBackend(Backend::IRenderBackend& backend) noexcept { backend_ = &backend; }
    void setGestorShaders(GestorShaders* gestor) noexcept { gestorShaders_ = gestor; }
    void setTextureManager(TextureManager* manager) noexcept { textureManager_ = manager; }

    // Atlas del texto. Lo arma la primera vez (puede tardar un momento) y
    // devuelve nulo si no encontro la fuente.
    const AtlasFuente* atlas();

    // Dibuja la geometria de un Canvas. `clave` y `vista` (la camara que lo
    // mira) lo identifican entre frames: un Canvas en modo Camara se ve
    // distinto desde su camara que desde la del editor.
    void dibujar(const void* clave, const void* vista,
                 const std::vector<GeometriaCanvas::Tramo>& tramos,
                 const float view[16], const float projection[16]);

    // Cierra el frame: libera los lotes de los Canvas que ya no se dibujan.
    void finFrame();

    // Libera lotes y cache de imagenes al cambiar de escena conservando el
    // shader y el atlas de la fuente.
    void limpiarEscena();

    void destruir();

private:
    struct Lote {
        Backend::Handle handle = Backend::kInvalidHandle;
        std::size_t vertices = 0;
        std::vector<float> datos;
    };
    struct Entrada {
        std::vector<Lote> lotes;
        std::uint64_t ultimoFrame = 0;
    };

    bool inicializar();
    bool enlazarImagen(const std::string& ruta);
    bool enlazarAtlas();
    void liberar(Entrada& entrada);

    Backend::IRenderBackend* backend_ = nullptr;
    GestorShaders* gestorShaders_ = nullptr;
    TextureManager* textureManager_ = nullptr;
    std::shared_ptr<ShaderProgram> shader_;
    bool shaderFallado_ = false;

    AtlasFuente atlas_;
    bool atlasIntentado_ = false;
    Backend::Handle texturaAtlas_ = Backend::kInvalidHandle;

    std::unordered_map<std::uint64_t, std::unique_ptr<TextureGL>> imagenes_;
    std::unordered_set<std::string> imagenesFallidas_;
    std::map<std::pair<const void*, const void*>, Entrada> canvas_;
    std::uint64_t frame_ = 1;
};

} // namespace Rendering

#endif // CANVAS_RENDERER_3D_H
