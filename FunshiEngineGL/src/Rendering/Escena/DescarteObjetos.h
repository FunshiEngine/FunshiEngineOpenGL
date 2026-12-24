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
#ifndef RENDERING_DESCARTE_OBJETOS_H
#define RENDERING_DESCARTE_OBJETOS_H

#include <glm/glm.hpp>

#include "../Estadisticas/EstadisticasCuadro.h"

// Descarte de objetos antes de dibujarlos: fuera de la camara, demasiado
// lejos o demasiado chicos en pantalla. Sin GL: solo matrices y cajas.
namespace Rendering {

// Los seis planos de la camara (izquierda, derecha, abajo, arriba, cerca,
// lejos) sacados de proyeccion * vista. Cada plano apunta hacia adentro.
struct Frustum {
    glm::vec4 planos[6];

    static Frustum desdeMatriz(const glm::mat4& proyeccionPorVista);
    // La caja (en el mundo) toca el volumen de la camara. Conservadora: una
    // caja muy grande cerca de una esquina puede dar visible sin serlo.
    bool cajaVisible(const glm::vec3& minimo, const glm::vec3& maximo) const;
};

// Caja en el mundo de una caja local transformada por `modelo` (las 8
// esquinas), para objetos rotados o escalados.
void cajaEnMundo(const glm::mat4& modelo, const glm::vec3& minimoLocal,
                 const glm::vec3& maximoLocal, glm::vec3& minimo, glm::vec3& maximo);

// Distancia de `punto` a la esquina mas lejana de la caja.
float distanciaMasLejana(const glm::vec3& punto, const glm::vec3& minimo,
                         const glm::vec3& maximo);

struct ReglasDescarte {
    bool frustum = true;
    bool distancia = true;
    // Mas alla de esta distancia (al punto mas cercano de la caja) no se
    // dibuja. <= 0: sin limite.
    float distanciaMaxima = 0.0f;
    // Tamano minimo en pantalla, en pixeles (alto de la esfera que envuelve
    // la caja). 0 = sin minimo. Solo con proyeccion en perspectiva.
    int tamanoMinimoPx = 0;
};

class DescarteObjetos {
public:
    // `vista` y `proyeccion` de la pasada; `altoPx` el alto del destino.
    DescarteObjetos(const glm::mat4& vista, const glm::mat4& proyeccion, int altoPx,
                    const ReglasDescarte& reglas);

    // true si el objeto con esa caja (en el mundo) no se dibuja; en `motivo`
    // queda por que.
    bool descartar(const glm::vec3& minimo, const glm::vec3& maximo,
                   MotivoDescarte& motivo) const;

    const glm::vec3& camara() const noexcept { return camara_; }

    // Fraccion del alto de la pantalla que ocupa el diametro de la esfera que
    // envuelve la caja (para elegir el nivel de detalle).
    float fraccionPantalla(const glm::vec3& minimo, const glm::vec3& maximo) const;

private:
    Frustum frustum_;
    ReglasDescarte reglas_;
    glm::vec3 camara_{0.f};
    bool perspectiva_ = true;
    // proyeccion[1][1] * alto / 2: pasa de (radio / distancia) a pixeles.
    float escalaPx_ = 0.f;
    // proyeccion[1][1]: pasa de (radio / distancia) a fraccion de medio alto.
    float escalaFraccion_ = 0.f;
};

}  // namespace Rendering

#endif
