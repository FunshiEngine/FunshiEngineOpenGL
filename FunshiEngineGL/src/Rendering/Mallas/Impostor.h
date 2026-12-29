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
#ifndef RENDERING_IMPOSTOR_H
#define RENDERING_IMPOSTOR_H

#include <cstddef>
#include <cstdint>

#include <glm/glm.hpp>

struct Mesh;

// Reglas matematicas y de encuadre puro CPU para la optimizacion opcional de
// impostores 3D (carteles ortograficos con textura de color transparente y mapa
// de normales horneados en el propio motor, sin herramientas externas).
//
// Modulo libre de OpenGL, GLFW y GameObject para poder probarlo headless.
namespace Rendering {

// Cantidad minima de triangulos para cambiar automaticamente una malla a
// impostor en modo Automatico (evita reemplazar primitivas triviales como cubos
// salvo cuando el objeto fija modo Siempre).
inline constexpr std::size_t kTriangulosMinimosImpostor = 64;

// Margen alrededor de la caja proyectada en la camara ortografica (4%): evita
// recortes en el borde de la celda y deja pixels transparentes limpios para el
// filtrado bilineal.
inline constexpr float kMargenEncuadreImpostor = 1.04f;

// Limite de entradas horneadas retenidas en cache GPU por escena.
inline constexpr std::size_t kMaxImpostoresEnCache = 64;

// Distribucion de las vistas ortograficas en una textura atlas 2D.
struct AtlasImpostor {
    int vistas = 8;
    int columnas = 4;
    int filas = 2;
    int tamanoCelda = 256;
    int ancho = 1024;
    int alto = 512;
    // Medio texel en UV de celda para evitar sangrado entre celdas vecinas.
    float margenUv = 0.0f;
};

// Encuadre ortografico ajustado de una malla 3D en su espacio local.
struct EncuadreImpostor {
    bool valido = false;
    glm::vec3 centroLocal{0.0f};
    float semiAncho = 0.5f;
    float semiAlto = 0.5f;
    float profundidad = 0.5f;
};

// Camara ortografica de horneado para una vista azimutal alrededor de Y.
struct CamaraHorneadoImpostor {
    glm::mat4 vista{1.0f};
    glm::mat4 proyeccion{1.0f};
    glm::vec3 direccionCamara{0.0f, 0.0f, 1.0f};
    float anguloRad = 0.0f;
};

// Clave de cache de un impostor horneado: distingue malla, geometria, firma
// de materiales y parametros del atlas.
struct ClaveImpostor {
    std::uint64_t idMalla = 0;
    std::size_t cantidadVertices = 0;
    std::size_t cantidadIndices = 0;
    std::size_t firmaMaterial = 0;
    int resolucion = 256;
    int vistas = 8;

    bool operator==(const ClaveImpostor& o) const noexcept {
        return idMalla == o.idMalla && cantidadVertices == o.cantidadVertices &&
               cantidadIndices == o.cantidadIndices &&
               firmaMaterial == o.firmaMaterial &&
               resolucion == o.resolucion && vistas == o.vistas;
    }
};

struct HashClaveImpostor {
    std::size_t operator()(const ClaveImpostor& k) const noexcept;
};

// Matriz empaquetada para una instancia de cartel impostor (compatible con
// drawMeshInstanced / atributos 7..10):
//   col 0: (right * semiAnchoMundo, float(indiceVista))
//   col 1: (up    * semiAltoMundo,  0)
//   col 2: (forward unitario,       0)
//   col 3: (centroMundo,            1)
struct MatrizBillboardImpostor {
    float datos[16] = {};
    int indiceVista = 0;
    glm::vec3 centroMundo{0.0f};
    float radioMundo = 0.0f;
};

enum class ModoImpostorRegla : std::uint8_t {
    Automatico = 0,
    Siempre = 1,
    Nunca = 2,
};

struct ContextoDecisionImpostor {
    bool habilitadoGlobal = false;
    float fraccionUmbral = 0.08f;
    ModoImpostorRegla modoObjeto = ModoImpostorRegla::Automatico;
    bool tieneSkinning = false;
    bool esTransparente = false;
    bool fueraDeMundo = false;
    bool seleccionado = false;
    std::size_t triangulos = 0;
    float fraccionPantalla = 1.0f;
};

// Normaliza resolucion (potencia de dos 64..512) y vistas (1, 4, 8 o 16) y
// calcula la grilla 2D del atlas.
AtlasImpostor calcularAtlasImpostor(int resolucionCelda, int vistas) noexcept;

// Rectangulo en pixeles (viewport) correspondiente a la vista `indiceVista`.
void rectanguloCeldaImpostor(const AtlasImpostor& atlas, int indiceVista,
                             int& x, int& y, int& ancho, int& alto) noexcept;

// Calcula el encuadre ortografico desde los limites locales AABB de la malla.
EncuadreImpostor calcularEncuadreImpostor(const glm::vec3& minLocal,
                                          const glm::vec3& maxLocal) noexcept;

// Sobrecarga sobre Mesh CPU (calcula su AABB local).
EncuadreImpostor calcularEncuadreImpostor(const Mesh& malla) noexcept;

// Camara ortografica en espacio local del objeto para la vista azimutal k.
CamaraHorneadoImpostor calcularCamaraHorneado(const EncuadreImpostor& encuadre,
                                              int indiceVista,
                                              int totalVistas) noexcept;

// Selecciona la vista azimutal mas cercana a la direccion de la camara en el
// plano XZ local del objeto.
int elegirVistaImpostor(const glm::vec3& direccionHaciaCamaraMundo,
                        const glm::vec3& ejeXMundo,
                        const glm::vec3& ejeZMundo, int totalVistas) noexcept;

// Construye la matriz de cartel cilindrico (eje Y del objeto) y selecciona la
// celda del atlas correspondiente a la orientacion relativa camara-objeto.
MatrizBillboardImpostor calcularBillboardImpostor(
    const EncuadreImpostor& encuadre, const float modeloMundo[16],
    const glm::vec3& camaraMundo, int totalVistas) noexcept;

// Regla pura que decide si un objeto debe dibujarse como impostor en este
// cuadro.
bool debeUsarImpostor(const ContextoDecisionImpostor& ctx) noexcept;

// Construye la geometria CPU de un quad unitario [-1, +1] x [-1, +1] en Z = 0
// con UVs [0, 1] x [0, 1] y normal +Z.
Mesh construirQuadImpostor();

}  // namespace Rendering

#endif  // RENDERING_IMPOSTOR_H
