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
#ifndef RENDERING_TERRENO_QUADTREETERRENO_H
#define RENDERING_TERRENO_QUADTREETERRENO_H

#include <cstdint>
#include <vector>

#include <glm/glm.hpp>

namespace Rendering {
namespace Cdlod {

// Nivel de detalle continuo por distancia (CDLOD, Strugar 2010).
//
// El heightmap (resolucion 2^n + 1) se cubre con un quadtree de nodos
// cuadrados. Todos los nodos se dibujan con la misma grilla de
// kCeldasGrilla x kCeldasGrilla celdas, estirada al tamano del nodo: un nodo
// del nivel k mide kCeldasGrilla * 2^k celdas del heightmap, asi que su
// separacion entre vertices es 2^k celdas (el nivel 0 es el mas fino).
//
// Cada nivel tiene un alcance: rango(k) = rangoBase * 2^k. Un nodo se dibuja
// entero en su nivel si la camara no llega al alcance del nivel de abajo; si
// llega, se baja a los hijos, y los hijos que quedan fuera se dibujan como un
// cuarto del padre (cuadrante). Cerca del final de su alcance, el vertex
// shader desliza los vertices impares hacia la grilla del nivel de arriba
// (geomorphing), asi no hay saltos ni grietas entre niveles.
//
// Todo esta en el espacio local del terreno: x en [0, ancho], z en [0, largo]
// e y la altura en las mismas unidades. Esta clase no toca la GPU: se prueba
// sin contexto grafico.

constexpr int kCeldasGrilla = 32;

struct NodoSeleccionado {
    int x0 = 0;          // esquina del nodo, en celdas del heightmap
    int z0 = 0;
    int tamano = 0;      // lado del nodo, en celdas
    int nivel = 0;       // 0 = el mas fino
    // -1 = el nodo entero; 0..3 = un cuarto: 0 (-x,-z), 1 (+x,-z), 2 (-x,+z),
    // 3 (+x,+z). La grilla ordena sus indices por cuadrante para esto.
    int cuadrante = -1;
};

struct ParametrosSeleccion {
    glm::vec3 camara{0.0f};      // posicion de la camara, espacio local
    bool usarFrustum = false;
    glm::vec4 planos[6];         // ax + by + cz + d >= 0 es adentro
    float rangoBase = 0.0f;      // 0 = el minimo seguro (ver rangoBaseMinimo)
};

class QuadtreeTerreno {
public:
    // alturas: resolucion x resolucion valores de 16 bits (fila z, columna x),
    // escalaAltura los pasa a unidades (65535 = escalaAltura). pasoX/pasoZ son
    // las unidades por celda. Devuelve false si la resolucion no es 2^n + 1
    // con al menos kCeldasGrilla celdas o si faltan alturas.
    bool construir(int resolucion, const std::vector<std::uint16_t>& alturas,
                   float escalaAltura, float pasoX, float pasoZ);

    // Recalcula los limites de altura de los nodos que tocan el rectangulo de
    // vertices [x0, x1] x [z0, z1] (despues de esculpir).
    void actualizarRegion(int x0, int z0, int x1, int z1,
                          const std::vector<std::uint16_t>& alturas);

    bool valido() const { return niveles_ > 0; }
    int niveles() const { return niveles_; }
    int resolucion() const { return resolucion_; }

    // Menor rangoBase con el que los niveles empalman bien: un nodo tiene que
    // caber entero dentro del alcance del nivel de arriba.
    float rangoBaseMinimo() const;

    // Alcance del nivel con el rangoBase dado (0 = el minimo).
    float rango(int nivel, float rangoBase) const;
    // Distancias donde empieza y termina el geomorphing del nivel. El nivel
    // mas alto no se desliza (no tiene nivel de arriba).
    void morph(int nivel, float rangoBase, float& inicio, float& fin) const;

    void seleccionar(const ParametrosSeleccion& parametros,
                     std::vector<NodoSeleccionado>& salida) const;

    // Caja del nodo del nivel dado que empieza en (x0, z0) celdas.
    void cajaNodo(int nivel, int x0, int z0, glm::vec3& minimo,
                  glm::vec3& maximo) const;

    // Planos del frustum (espacio local) desde proyeccion * vista * modelo.
    static void extraerPlanos(const glm::mat4& clipDesdeLocal, glm::vec4 planos[6]);

private:
    struct Limites {
        float minY = 0.0f;
        float maxY = 0.0f;
    };

    int resolucion_ = 0;
    int niveles_ = 0;
    float escalaAltura_ = 1.0f;
    float pasoX_ = 1.0f;
    float pasoZ_ = 1.0f;
    // limites_[k] es la grilla de nodos del nivel k (nodosPorLado(k)^2).
    std::vector<std::vector<Limites>> limites_;

    int nodosPorLado(int nivel) const;
    int tamanoNodo(int nivel) const { return kCeldasGrilla << nivel; }
    void calcularHoja(int ix, int iz, const std::vector<std::uint16_t>& alturas);
    void combinar(int nivel, int ix, int iz);
    void seleccionarNodo(const ParametrosSeleccion& p, float rangoBase, int nivel,
                         int ix, int iz, std::vector<NodoSeleccionado>& salida) const;
    bool enFrustum(const ParametrosSeleccion& p, int nivel, int x0, int z0) const;
    bool tocaEsfera(int nivel, int x0, int z0, const glm::vec3& centro,
                    float radio) const;
};

// Grilla que se dibuja en cada nodo: (kCeldasGrilla + 1)^2 vertices en
// [0, 1] x [0, 1] (x, 0, z) y sus triangulos, ordenados por cuadrante para
// poder dibujar un cuarto con un rango de indices. La diagonal de cada celda
// va de (x, z) a (x + 1, z + 1), igual que la triangulacion de Bullet.
void construirGrilla(std::vector<float>& posiciones,
                     std::vector<unsigned int>& indices);
// Rango de indices de la grilla para un cuadrante (-1 = toda la grilla).
void rangoCuadrante(int cuadrante, unsigned int& inicio, unsigned int& cantidad);

}  // namespace Cdlod
}  // namespace Rendering

#endif  // RENDERING_TERRENO_QUADTREETERRENO_H
