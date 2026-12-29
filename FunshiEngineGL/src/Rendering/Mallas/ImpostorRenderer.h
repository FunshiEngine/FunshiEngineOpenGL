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
#ifndef RENDERING_IMPOSTOR_RENDERER_H
#define RENDERING_IMPOSTOR_RENDERER_H

#include <cstddef>
#include <cstdint>
#include <memory>
#include <unordered_map>
#include <vector>

#include <glm/glm.hpp>

#include "Impostor.h"
#include "MeshRenderer.h"

class GameObject;
class MeshGPU;
class RenderTarget;
class ShaderProgram;
struct Mesh;

namespace Rendering {

class GestorShaders;

namespace Backend {
class IRenderBackend;
}  // namespace Backend

// Servicio GPU de horneado y dibujado de impostores 3D:
//   1. Toma cualquier malla 3D y su material/texturas, y la hornea en dos
//      RenderTarget ortograficos (albedo con fondo transparente y mapa de
//      normales en espacio de tarjeta) usando el propio backend grafico.
//   2. Cachea el atlas resultante por ClaveImpostor (malla + firmaMaterial +
//      resolucion + vistas) con politica LRU.
//   3. Dibuja todas las instancias del mismo impostor como carteles de 2
//      triangulos (instanciados cuando hay >= 2 copias) con iluminacion,
//      sombras, niebla y difuminado de horizonte del motor.
class ImpostorRenderer {
public:
    struct InstanciaPendiente {
        GameObject* objeto = nullptr;
        const Mesh* malla = nullptr;
        std::size_t firmaMaterial = 0;
        float modelo[16] = {};
        float distanciaLejana = -1.0f;
    };

    struct ContextoPasada {
        const float* view = nullptr;
        const float* projection = nullptr;
        glm::vec3 camaraMundo{0.0f};
        RenderTarget* destinoRestaurar = nullptr;
        int viewportAncho = 0;
        int viewportAlto = 0;
        bool instanciar = true;
        bool wireframeActivo = false;
        int resolucion = 256;
        int vistas = 8;
    };

    struct ResultadoDibujo {
        std::uint32_t impostoresDibujados = 0;
        std::uint32_t impostoresHorneados = 0;
    };

    explicit ImpostorRenderer(Backend::IRenderBackend& backend);
    ~ImpostorRenderer();

    void setGestorShaders(GestorShaders* gestorShaders) noexcept;
    bool disponible() const noexcept;

    // Hornea los impostores ausentes en cache y dibuja el lote completo.
    // Los indices de `instancias` que no pudieron dibujarse (p. ej. FBO o
    // malla invalida) se devuelven en `fallidos` si no es nulo, para que el
    // llamador pueda caer al dibujado 3D normal sin ocultar ningun objeto.
    ResultadoDibujo dibujarLote(const std::vector<InstanciaPendiente>& instancias,
                                const ContextoPasada& ctx,
                                MeshRenderer& meshRenderer,
                                std::vector<std::size_t>* fallidos = nullptr);

    void limpiarEscena();
    void destruir();

    std::size_t cantidadEnCache() const noexcept { return cache_.size(); }

private:
    struct EntradaCache {
        EncuadreImpostor encuadre;
        AtlasImpostor atlas;
        std::unique_ptr<RenderTarget> targetAlbedo;
        std::unique_ptr<RenderTarget> targetNormal;
        float ambient[3] = {0.4f, 0.4f, 0.4f};
        float specular[3] = {0.0f, 0.0f, 0.0f};
        float shininess = 0.0f;
        std::uint64_t ultimoUso = 0;
    };

    bool asegurarRecursos();
    EntradaCache* hornear(const ClaveImpostor& clave,
                          const InstanciaPendiente& representante,
                          MeshRenderer& meshRenderer,
                          bool wireframeActivo);
    void desalojarMasAntiguo();

    Backend::IRenderBackend& backend_;
    GestorShaders* gestorShaders_ = nullptr;
    std::shared_ptr<ShaderProgram> shaderHornearAlbedo_;
    std::shared_ptr<ShaderProgram> shaderHornearNormal_;
    std::shared_ptr<ShaderProgram> shaderImpostor_;
    bool shadersFallados_ = false;
    std::unique_ptr<MeshGPU> quadGpu_;
    std::unordered_map<ClaveImpostor, EntradaCache, HashClaveImpostor> cache_;
    std::uint64_t cuadro_ = 0;
    MeshRenderer::LucesSubidas lucesSubidas_;
};

}  // namespace Rendering

#endif  // RENDERING_IMPOSTOR_RENDERER_H
