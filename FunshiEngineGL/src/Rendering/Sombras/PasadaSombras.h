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
#ifndef PASADASOMBRAS_H
#define PASADASOMBRAS_H

#include <glm/glm.hpp>
#include <map>
#include <utility>
#include <vector>

#include "CacheSombras.h"
#include "MapaSombras.h"

class AssetManager;
class GameObject;
struct Mesh;
class MeshRenderer;
class Terreno;
struct LightData;
template <typename T>
class ListaDE;

class AnimadorEsqueletico;

namespace Rendering {

class TerrenoRenderer;

// Pasada de sombras de un frame: elige las luces que proyectan sombra (las que
// tienen el componente Sombras activo), prepara sus mapas, dibuja la geometria
// desde cada luz y deja los proyectores listos para el shader de mallas.
//
// Se hace una vez por frame (el mapa depende de la luz, no de la camara) y
// antes de las vistas previas, para que todas las pasadas vean las mismas
// sombras. Proyectan los objetos con Model y los terrenos.
class PasadaSombras {
public:
    struct Entrada {
        const LightData* luces = nullptr;
        // Objeto duenio de cada luz (mismo indice que luces).
        GameObject* const* duenos = nullptr;
        int cantidadLuces = 0;
        ListaDE<GameObject*>* objetos = nullptr;
        // Resuelve la malla de un Model igual que el dibujo normal (puede
        // faltar: entonces solo cuenta la malla ya cargada en el Model).
        AssetManager* assets = nullptr;
        // Dibuja la profundidad de los terrenos (sin el, no proyectan).
        TerrenoRenderer* terrenos = nullptr;
        // Camara activa: la luz direccional se encuadra delante de ella.
        bool hayCamara = false;
        glm::vec3 posicionCamara{0.f};
        glm::vec3 frenteCamara{0.f, 0.f, -1.f};
        // Framebuffer de la ventana: se restaura al terminar.
        int framebufferAncho = 0;
        int framebufferAlto = 0;
    };

    explicit PasadaSombras(Backend::IRenderBackend& backend);

    // Ejecuta la pasada y entrega los proyectores al MeshRenderer.
    void ejecutar(const Entrada& entrada, MeshRenderer& meshRenderer);

    // Proyectores con mapa del ultimo frame (los que consulta el shader).
    const std::vector<ProyectorSombra>& proyectores() const { return conMapa_; }
    // Mallas dibujadas en los mapas del ultimo frame (sumando caras y luces):
    // lo que quedo fuera del volumen de cada luz no se dibuja.
    int mallasDibujadas() const { return mallasDibujadas_; }

private:
    // Malla de un objeto que proyecta sombra, ya en el mundo.
    struct Geometria {
        const Mesh* malla = nullptr;
        glm::mat4 modelo{1.f};
        glm::vec3 minimo{0.f};
        glm::vec3 maximo{0.f};
        // Con huesos la caja de la malla en reposo no vale: no se descarta.
        const glm::mat4* huesos = nullptr;
        int cantidadHuesos = 0;
        // Su animador: se marca dibujado si la caja toca el volumen de la luz
        // (animacionFueraDeCamara: una sombra visible lo mantiene animado).
        const AnimadorEsqueletico* animador = nullptr;
        // true si el objeto no tiene animacion, fisica dinamica ni scripts: su
        // sombra se hornea en el mapa estatico cacheado.
        bool estatica = true;
    };

    enum class FiltroGeometria { Todas, SoloEstaticas, SoloDinamicas };

    void recogerCandidatos(const Entrada& entrada);
    // Junta la geometria del frame y su caja; false si no hay nada.
    bool recogerGeometria(const Entrada& entrada);
    void dibujarGeometria(MeshRenderer& meshRenderer, const glm::mat4& matriz,
                          const ProyectorSombra& proyector,
                          FiltroGeometria filtro = FiltroGeometria::Todas);

    // Firma de lo que va en el mapa del proyector; dibujoCompleto_ dice si
    // el ultimo dibujo salio entero (si no, no se guarda).
    FirmaSombra firmaDe(const ProyectorSombra& proyector, const MapaSombras::Mapa& mapa,
                        FiltroGeometria filtro = FiltroGeometria::Todas) const;

    Backend::IRenderBackend& backend_;
    MapaSombras mapas_;
    CacheSombras cache_;
    // Mapas de profundidad cacheados solo para geometria estatica + terrenos:
    // cuando hay objetos animados en el frustum de la luz, se copia esta
    // profundidad al mapa final con copyDepthTarget y se dibujan solo dinamicos.
    MapaSombras mapasEstaticos_;
    CacheSombras cacheEstaticas_;
    bool dibujoCompleto_ = true;
    std::vector<CandidatoProyector> candidatos_;
    std::vector<ProyectorSombra> elegidos_;
    std::vector<ProyectorSombra> conMapa_;
    std::vector<Geometria> geometria_;
    // Terrenos que proyectan sombra, con su caja en el mundo.
    struct GeometriaTerreno {
        const Terreno* terreno = nullptr;
        glm::mat4 modelo{1.f};
        glm::vec3 minimo{0.f};
        glm::vec3 maximo{0.f};
    };
    std::vector<GeometriaTerreno> terrenos_;
    TerrenoRenderer* rendererTerrenos_ = nullptr;
    glm::vec3 camara_{0.f};
    // Caja local de cada malla (recorrer los vertices en cada frame cuesta):
    // guarda vertices y revisionGeometria para invalidar mallas dinamicas.
    struct CajaCacheMalla {
        std::size_t vertices = 0;
        std::uint64_t revision = 0;
        glm::vec3 minimo{0.0f};
        glm::vec3 maximo{0.0f};
    };
    std::map<const Mesh*, CajaCacheMalla> limitesMalla_;
    // Matrices de modelo por malla y LOD de las piezas que se dibujan
    // instanciadas en una cara. Se reutilizan entre caras y cuadros.
    std::map<std::pair<const Mesh*, int>, std::vector<float>> gruposInstanciados_;
    AvisoLimiteProyectores avisoLimite_;
    glm::vec3 escenaMin_{0.f};
    glm::vec3 escenaMax_{0.f};
    int mallasDibujadas_ = 0;
};

}  // namespace Rendering

#endif
