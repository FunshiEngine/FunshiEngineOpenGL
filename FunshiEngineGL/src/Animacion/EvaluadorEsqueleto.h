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
#ifndef ANIMACION_EVALUADORESQUELETO_H
#define ANIMACION_EVALUADORESQUELETO_H

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include <glm/glm.hpp>

#include "Esqueleto.h"

// Evaluador de pose esquelética CPU: calcula las matrices finales de skinning
// (`uBones[i] = inversaRaiz * globalNodo * offsetMatrix`) para un clip o para
// una transicion con blending entre dos clips. Logica pura sin OpenGL.
class EvaluadorEsqueleto {
public:
    // Memoria de trabajo que un llamador frecuente (un animador por cuadro)
    // puede pasar para que las evaluaciones reutilicen la capacidad de sus
    // vectores. No guarda resultados entre llamadas: cada evaluacion la
    // rellena desde cero.
    struct Memoria {
        // Transform global de cada nodo del esqueleto.
        std::vector<glm::mat4> globales;
        // Canales del clip ordenados por nombre de nodo (y por posicion en
        // el clip entre nombres iguales), para los clips A y B del blend.
        std::vector<std::pair<const std::string*, const CanalHueso*>> canalesA;
        std::vector<std::pair<const std::string*, const CanalHueso*>> canalesB;
    };

    // Datos derivados de un esqueleto que no cambian entre evaluaciones: el
    // canal de cada nodo en cada clip, si las claves de cada canal estan
    // ordenadas por tiempo (entonces se buscan por busqueda binaria) y el
    // nodo raiz de los huesos. Se
    // calculan la primera vez que una evaluacion los necesita. Quien la pasa
    // garantiza que corresponde al esqueleto evaluado y que este no cambio
    // desde que se lleno; para usarla con otro esqueleto se vacia con
    // reiniciar().
    struct CacheEsqueleto {
        struct Clip {
            bool calculado = false;
            // Indice en `ClipEsqueletico::canales` del canal de cada nodo (el
            // ultimo si el clip trae varios para el mismo nodo) o -1.
            std::vector<int> canalPorNodo;
            // Por canal del clip: bit 1 si las claves de posicion estan
            // ordenadas por tiempo, bit 2 las de rotacion y bit 4 las de
            // escala (tiempos sin NaN y no decrecientes).
            std::vector<std::uint8_t> clavesOrdenadas;
        };
        // Una entrada por clip del esqueleto, en el mismo orden.
        std::vector<Clip> clips;
        bool raizCalculada = false;
        int indiceNodoRaiz = -1;

        void reiniciar() {
            clips.clear();
            raizCalculada = false;
            indiceNodoRaiz = -1;
        }
    };

    // Evalua un unico clip en `tiempoSegundos` y rellena `outMatrices` (una
    // matriz por hueso, hasta kMaxHuesos). Si `indiceClip` es invalido, evalua
    // la jerarquia en pose de reposo. Con `cache`, toma de ella (y la
    // completa si falta) el canal de cada nodo y el nodo raiz de los huesos.
    static void evaluarPose(const DatosEsqueleto& esqueleto, int indiceClip,
                            float tiempoSegundos, bool bucle,
                            std::vector<glm::mat4>& outMatrices,
                            std::vector<glm::mat4>* outGlobalesHuesos = nullptr,
                            bool ignorarRootMotion = false,
                            Memoria* memoria = nullptr,
                            CacheEsqueleto* cache = nullptr);

    // Evalua dos clips mezclando sus canales locales por TRS (mix en posicion y
    // escala, slerp en rotacion) segun `factorBlend` en [0, 1] (0 = solo A,
    // 1 = solo B).
    static void evaluarPoseConBlend(const DatosEsqueleto& esqueleto,
                                    int indiceClipA, float tiempoA, bool bucleA,
                                    int indiceClipB, float tiempoB, bool bucleB,
                                    float factorBlend,
                                    std::vector<glm::mat4>& outMatrices,
                                    std::vector<glm::mat4>* outGlobalesHuesos = nullptr,
                                    bool ignorarRootMotion = false,
                                    Memoria* memoria = nullptr,
                                    CacheEsqueleto* cache = nullptr);
};

#endif // ANIMACION_EVALUADORESQUELETO_H
