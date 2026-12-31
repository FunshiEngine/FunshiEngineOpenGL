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
#ifndef RENDERING_LOTE_ESTATICO_H
#define RENDERING_LOTE_ESTATICO_H

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include <glm/glm.hpp>

struct Mesh;

namespace Rendering {

// Entrada de una sub-malla estatica candidata a combinarse en un lote.
// Pura (no depende de OpenGL ni de GameObject) para poder probarla headless.
struct PiezaLoteEstatico {
    std::size_t indiceOrigen = 0;  // indice en el arreglo de pendientes del llamador
    int idObjeto = 0;
    const Mesh* malla = nullptr;
    unsigned int indiceInicio = 0;
    unsigned int indiceCantidad = 0;
    std::string nombreMaterial;
    std::size_t firmaMaterial = 0;
    float modelo[16] = {};
    glm::vec3 centroMundo{0.0f};
    float distanciaLejana = -1.0f;
    int prioridadRender = 0;
};

struct ClaveLoteEstatico {
    int celdaX = 0;
    int celdaZ = 0;
    std::size_t firmaMaterial = 0;
    int prioridadRender = 0;
    std::uint8_t flagsAtributos = 0;  // bit 0: UVs, bit 1: tangentes, bit 2: UVs2
    int particion = 0;                // divide bloques que excedan kMaxVerticesLote

    bool operator==(const ClaveLoteEstatico& o) const noexcept {
        return celdaX == o.celdaX && celdaZ == o.celdaZ &&
               firmaMaterial == o.firmaMaterial &&
               prioridadRender == o.prioridadRender &&
               flagsAtributos == o.flagsAtributos &&
               particion == o.particion;
    }
};

struct HashClaveLoteEstatico {
    std::size_t operator()(const ClaveLoteEstatico& k) const noexcept;
};

struct LoteEstaticoHorneado {
    std::shared_ptr<Mesh> malla;
    std::size_t indiceRepresentante = 0;
    std::uint32_t cantidadObjetos = 0;
    float distanciaLejana = -1.0f;
};

// Construye una malla combinada en espacio mundo a partir de >= 2 piezas
// estaticas con el mismo material/atributos. Transforma vertices, normales y
// tangentes por cada matriz modelo (invirtiendo orden de triangulos cuando
// det(M) < 0 para conservar el frente correcto con uModel = Identidad).
std::shared_ptr<Mesh> hornearLoteEstatico(const std::vector<PiezaLoteEstatico>& piezas,
                                          const std::string& nombreSubMalla);

// Calcula una huella FNV-1a de la composicion exacta (objetos, mallas, rangos y
// matrices) de un grupo de piezas para detectar cambios sin reconstruir cada cuadro.
std::uint64_t huellaPiezasLote(const std::vector<PiezaLoteEstatico>& piezas) noexcept;

// Cache por escena de lotes estaticos horneados. Reutiliza los Mesh ya
// construidos mientras no cambie la huella de su celda/material y notifica al
// llamador cuando descarta una malla vieja para liberar su MeshGPU.
class CacheLotesEstaticos {
public:
    static constexpr float kTamCelda = 24.0f;
    static constexpr std::size_t kMaxTriangulosPieza = 8192;
    static constexpr std::size_t kMaxVerticesLote = 65535;

    struct Resultado {
        std::vector<LoteEstaticoHorneado> lotes;
        // Indices (indiceOrigen) de piezas que quedaron solas y deben dibujarse
        // de forma individual.
        std::vector<std::size_t> noAgrupados;
        std::uint32_t lotesReconstruidos = 0;
        std::uint32_t lotesReutilizados = 0;
    };

    Resultado construir(const std::vector<PiezaLoteEstatico>& piezas,
                        const std::function<void(std::uint64_t)>& alDescartarMalla = nullptr);

    void limpiar(const std::function<void(std::uint64_t)>& alDescartarMalla = nullptr);

    std::size_t cantidadEnCache() const noexcept { return entradas_.size(); }

    // Bytes de geometria de los lotes en cache tal como se suben a la GPU
    // (posiciones, normales, UV, UV2, tangentes, bitangentes e indices).
    std::size_t bytesEnCache() const noexcept;

private:
    struct Entrada {
        std::uint64_t huella = 0;
        std::shared_ptr<Mesh> malla;
        std::uint64_t ultimoUso = 0;
    };
    std::unordered_map<ClaveLoteEstatico, Entrada, HashClaveLoteEstatico> entradas_;
    std::uint64_t cuadro_ = 0;
};

// Caches de lotes estaticos por vista: la pasada principal y la vista previa
// de cada camara tienen la suya. Cada vista ve su propio conjunto de piezas
// (descarte por camara); con una cache por vista, dos vistas de la misma
// celda y material no se pisan la entrada ni vuelven a hornear el lote en
// cada cuadro. La memoria extra es la de los lotes de cada vista previa viva.
class CacheLotesPorVista {
public:
    // Identidad de la vista: nullptr es la pasada principal; una vista previa
    // se identifica con el objeto de su camara.
    using IdVista = const void*;

    // Cache de la vista; la crea la primera vez. La referencia sigue valida
    // mientras la vista no se desaloje.
    CacheLotesEstaticos& vista(IdVista id);

    // Desaloja las caches de las vistas previas que no estan en `vivas` (la
    // camara se borro, dejo de pintar o no hay interfaz que muestre la vista
    // previa) y avisa de cada malla que descarta. La pasada principal no se
    // desaloja.
    void conservarVistas(const std::vector<IdVista>& vivas,
                         const std::function<void(std::uint64_t)>& alDescartarMalla = nullptr);

    // Vacia todas las caches, la principal incluida.
    void limpiar(const std::function<void(std::uint64_t)>& alDescartarMalla = nullptr);

    // Vistas previas con cache (sin contar la principal).
    std::size_t cantidadVistasPrevias() const noexcept { return previas_.size(); }
    // Lotes en cache entre todas las vistas.
    std::size_t cantidadEnCache() const noexcept;
    // Bytes de geometria en cache entre todas las vistas.
    std::size_t bytesEnCache() const noexcept;

private:
    CacheLotesEstaticos principal_;
    std::unordered_map<IdVista, CacheLotesEstaticos> previas_;
};

}  // namespace Rendering

#endif  // RENDERING_LOTE_ESTATICO_H
