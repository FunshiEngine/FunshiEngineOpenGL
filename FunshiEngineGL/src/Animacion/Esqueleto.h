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
#ifndef ANIMACION_ESQUELETO_H
#define ANIMACION_ESQUELETO_H

#include <string>
#include <unordered_map>
#include <vector>

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

// Limites de skinning en GPU: deben coincidir con ShaderMalla.h / ShaderSombras.h.
constexpr int kMaxHuesos = 100;
constexpr int kMaxInfluenciasVertice = 4;

// Hueso con su matriz inverse bind pose (offsetMatrix de Assimp).
struct Hueso {
    std::string nombre;
    glm::mat4 offsetMatrix{1.0f};
};

// Nodo de la jerarquia del esqueleto almacenado en preorden (el padre siempre
// tiene indice menor que sus hijos; -1 indica la raiz).
struct NodoEsqueleto {
    std::string nombre;
    glm::mat4 transformLocal{1.0f};
    int indiceHueso = -1;
    int indicePadre = -1;
};

struct ClaveVec3 {
    float tiempo = 0.0f;
    glm::vec3 valor{0.0f};
};

struct ClaveQuat {
    float tiempo = 0.0f;
    glm::quat valor{1.0f, 0.0f, 0.0f, 0.0f};
};

// Pista de animacion de un nodo/hueso dentro de un clip esquelético.
struct CanalHueso {
    std::string nombreNodo;
    std::vector<ClaveVec3> posiciones;
    std::vector<ClaveQuat> rotaciones;
    std::vector<ClaveVec3> escalas;
};

// Clip de animacion esquelética importado (aiAnimation en Assimp).
struct ClipEsqueletico {
    std::string nombre;
    float duracionTicks = 0.0f;
    float ticksPorSegundo = 25.0f;
    std::vector<CanalHueso> canales;

    float duracionSegundos() const noexcept {
        const float tps = ticksPorSegundo > 0.0f ? ticksPorSegundo : 25.0f;
        return duracionTicks > 0.0f ? (duracionTicks / tps) : 0.0f;
    }
};

// Esqueleto completo asociado a una Mesh con skinning: jerarquia de nodos,
// tabla de huesos y lista de clips importados.
struct DatosEsqueleto {
    glm::mat4 inversaRaizGlobal{1.0f};
    std::vector<Hueso> huesos;
    std::unordered_map<std::string, int> mapaHuesos;
    std::vector<NodoEsqueleto> nodos;
    std::vector<ClipEsqueletico> clips;

    int buscarClip(const std::string& nombre) const {
        for (std::size_t i = 0; i < clips.size(); ++i) {
            if (clips[i].nombre == nombre) return static_cast<int>(i);
        }
        return -1;
    }
};

#endif // ANIMACION_ESQUELETO_H
