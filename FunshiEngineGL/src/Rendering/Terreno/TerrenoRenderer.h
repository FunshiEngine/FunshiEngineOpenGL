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
#ifndef RENDERING_TERRENO_TERRENORENDERER_H
#define RENDERING_TERRENO_TERRENORENDERER_H

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <glm/glm.hpp>

#include "../Backend/IRenderBackend.h"
#include "QuadtreeTerreno.h"

struct Image;
class MeshRenderer;
class ShaderProgram;
class Terreno;
enum class MapaTerreno;
struct RegionTerreno;
class TextureManager;

namespace Rendering {

class GestorShaders;

// Dibuja los componentes Terreno con CDLOD.
//
// Por terreno guarda en GPU el heightmap (R16), el splatmap (un arreglo de
// texturas RGBA8, una por grupo de 4 capas), la mascara de huecos (R8), las
// texturas de las capas (otro arreglo) y una tabla con el color, la textura y
// el tamano de cada capa; en CPU, su quadtree. Asi la cantidad de capas no
// depende de las unidades de textura. Los rehace cuando cambia la
// revision correspondiente del Terreno, asi que dibujar un terreno quieto no
// sube nada. Las luces, sombras y niebla son las de MeshRenderer: el shader
// del terreno incluye el mismo fragmento de iluminacion.
class TerrenoRenderer {
public:
    TerrenoRenderer();
    ~TerrenoRenderer();
    TerrenoRenderer(const TerrenoRenderer&) = delete;
    TerrenoRenderer& operator=(const TerrenoRenderer&) = delete;

    void setBackend(Backend::IRenderBackend& backend) noexcept { backend_ = &backend; }
    void setGestorShaders(GestorShaders* gestor) noexcept { gestorShaders_ = gestor; }
    void setTextureManager(TextureManager* manager) noexcept { textureManager_ = manager; }

    // Llamar una vez por frame antes de dibujar: suelta la GPU de los terrenos
    // que hace un rato no se dibujan (borrados o desactivados).
    void iniciarFrame();

    // Dibuja el terreno con la matriz de modelo del objeto. entorno aporta las
    // luces, sombras y niebla del frame. Devuelve false si no se pudo.
    bool dibujar(const Terreno& terreno, const float modelo[16], const float view[16],
                 const float projection[16], MeshRenderer& entorno);

    // Profundidad del terreno en el mapa de sombra que esta enlazado.
    // matrizLuz lleva del mundo al recorte de la luz (o de la cara del cubo).
    // camaraMundo fija el nivel de detalle, el mismo que en la vista, para
    // que la sombra caiga sobre la misma superficie que se dibuja. En el
    // cubo de una puntual guarda distancia / alcance a posicionLuz.
    bool dibujarProfundidad(const Terreno& terreno, const float modelo[16],
                            const glm::mat4& matrizLuz, const glm::vec3& camaraMundo,
                            bool esCubo, const glm::vec3& posicionLuz, float alcance);
    // Anillo del pincel del editor sobre un terreno (radio 0 lo apaga).
    void setPincel(const Terreno* terreno, const glm::vec3& centroLocal, float radio,
                   const glm::vec3& color);


    // Nodos que se dibujaron en el ultimo llamado a dibujar (diagnostico).
    std::size_t nodosDibujados() const { return seleccion_.size(); }

    void clearCache();

private:
    struct GpuTerreno;

    Backend::IRenderBackend* backend_ = nullptr;
    GestorShaders* gestorShaders_ = nullptr;
    TextureManager* textureManager_ = nullptr;
    std::shared_ptr<ShaderProgram> shader_;
    std::shared_ptr<ShaderProgram> shaderProfundidad_;
    bool falloProfundidad_ = false;
    bool falloShader_ = false;
    Backend::Handle grilla_ = Backend::kInvalidHandle;

    std::unordered_map<const Terreno*, std::unique_ptr<GpuTerreno>> terrenos_;
    std::uint64_t frame_ = 0;

    // Imagenes de las texturas de las capas, por ruta (las comparten los
    // terrenos que usan la misma).
    std::unordered_map<std::string, std::shared_ptr<const Image>> imagenesCapa_;
    std::unordered_set<std::string> texturasFallidas_;

    const Terreno* pincelTerreno_ = nullptr;
    glm::vec3 pincelCentro_{0.0f};
    float pincelRadio_ = 0.0f;
    glm::vec3 pincelColor_{1.0f};

    std::vector<Cdlod::NodoSeleccionado> seleccion_;
    std::vector<Cdlod::NodoSeleccionado> seleccionSombra_;
    // Clase de rango de indices de cada nodo (su cuarto, -1 el entero) y los
    // datos de las copias de un dibujo instanciado (se reutilizan).
    std::vector<int> clasesNodos_;
    std::vector<float> instanciasNodos_;

    bool inicializar();
    // Pone la copia en GPU al dia con el terreno. Lo que cambio por region
    // (pinceles, deshacer) se sube por region; el resto, entero.
    GpuTerreno* sincronizar(const Terreno& terreno);
    void subirRegion(GpuTerreno& gpu, const Terreno& terreno, MapaTerreno mapa,
                     const RegionTerreno& region);
    // TerrenoRendererCapas.cpp: la pintura (entera o un rectangulo de
    // texels), la tabla de las capas y el arreglo con sus texturas.
    void subirPintura(GpuTerreno& gpu, const Terreno& terreno);
    void subirPinturaRegion(GpuTerreno& gpu, const Terreno& terreno, int x0, int z0, int x1,
                            int z1);
    void subirCapas(GpuTerreno& gpu, const Terreno& terreno);
    std::shared_ptr<const Image> imagenCapa(const std::string& ruta);
    // Dibuja los nodos con el programa `s` (ya en uso, con los uniforms de la
    // pasada). Los nodos consecutivos con el mismo rango de indices van en un
    // dibujo instanciado: columna 0 de la matriz de cada copia = uNodo,
    // columna 1 = uMorph. Las copias se rasterizan en el orden de `nodos`.
    // Un nodo suelto se dibuja con los uniforms, como sin instanciado.
    void dibujarNodosInstanciados(ShaderProgram& s, const Cdlod::QuadtreeTerreno& quadtree,
                                  const std::vector<Cdlod::NodoSeleccionado>& nodos,
                                  float rangoBase);
};

}  // namespace Rendering

#endif  // RENDERING_TERRENO_TERRENORENDERER_H
