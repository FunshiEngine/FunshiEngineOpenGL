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
#ifndef FISICAS_FORMAFISICATERRENO_H
#define FISICAS_FORMAFISICATERRENO_H

#include <cstdint>
#include <memory>
#include <vector>

class btCollisionShape;
class btCompoundShape;
class btTriangleMesh;

namespace funshi::assets {
struct DatosTerrenoAsset;
}  // namespace funshi::assets

// Forma de colision de un terreno para Bullet, dividida en bloques (chunks).
//
// btHeightfieldTerrainShape es la forma ideal para un terreno (poca memoria,
// rapida), pero no admite huecos y no copia las alturas: lee el buffer que se
// le pasa mientras viva. Por eso:
//  - cada bloque sin huecos es un heightfield con su propio buffer de alturas,
//    que esta clase conserva vivo,
//  - cada bloque con algun hueco es una malla de triangulos
//    (btBvhTriangleMeshShape) sin las celdas perforadas; un bloque todo hueco
//    no aporta nada,
//  - todos van en una forma compuesta, en el espacio local del terreno
//    (x en [0, ancho], z en [0, largo]).
// Rehacer un bloque (despues de esculpir) no toca a los demas.
//
// La triangulacion de las dos formas es la misma: la diagonal de cada celda
// va de (x, z) a (x + 1, z + 1), igual que la grilla que dibuja el terreno.
//
// Con paso > 1 la forma toma una altura cada `paso` vertices (celdas mas
// grandes, muchos menos triangulos debajo de cada cuerpo): el detalle de la
// colision no tiene por que ser el del dibujo.
class FormaFisicaTerreno {
public:
    FormaFisicaTerreno();
    ~FormaFisicaTerreno();
    FormaFisicaTerreno(const FormaFisicaTerreno&) = delete;
    FormaFisicaTerreno& operator=(const FormaFisicaTerreno&) = delete;

    // Arma la forma con los datos del terreno. tamanoChunk son celdas por
    // lado de cada bloque (si es 0 se usa el del .ftern). Devuelve la forma
    // compuesta, que es de quien llama; esta clase conserva las formas hijas y
    // sus buffers, asi que tiene que vivir mientras viva la compuesta.
    // paso: una altura cada `paso` vertices (1 = todas). Si no divide a las
    // celdas del terreno se usa la mayor potencia de 2 menor que si lo hace.
    std::unique_ptr<btCompoundShape> construir(const funshi::assets::DatosTerrenoAsset& datos,
                                               int tamanoChunk = 0, int paso = 1);

    // Mayor potencia de 2 (hasta 16) que deja las celdas de la colision en
    // celdaMaxima o menos (1 si las del terreno ya miden eso o mas).
    static int pasoSimplificado(const funshi::assets::DatosTerrenoAsset& datos,
                                float celdaMaxima = 0.5f);

    // Rehace los bloques que tocan el rectangulo de celdas [x0, x1] x [z0, z1]
    // dentro de la compuesta que devolvio construir.
    void reconstruirRegion(btCompoundShape& compuesta,
                           const funshi::assets::DatosTerrenoAsset& datos, int x0, int z0,
                           int x1, int z1);

    int bloquesPorLado() const { return bloquesPorLado_; }
    int paso() const { return paso_; }
    int tamanoChunk() const { return tamanoChunk_; }
    int bloquesHeightfield() const;
    int bloquesMalla() const;
    int bloquesVacios() const;

private:
    struct Bloque {
        std::vector<float> alturas;             // heightfield
        std::unique_ptr<btTriangleMesh> triangulos;  // bloque con huecos
        std::unique_ptr<btCollisionShape> forma;     // null = todo hueco
    };

    int tamanoChunk_ = 64;  // en celdas de la colision (las del terreno / paso_)
    int paso_ = 1;
    int bloquesPorLado_ = 0;
    std::vector<Bloque> bloques_;

    void armarBloque(Bloque& bloque, const funshi::assets::DatosTerrenoAsset& datos,
                     int bx, int bz, float origen[3]) const;
};

#endif  // FISICAS_FORMAFISICATERRENO_H
