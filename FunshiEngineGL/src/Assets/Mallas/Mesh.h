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
#ifndef MESH_H
#define MESH_H

#include <array>
#include <atomic>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "../../Animacion/LimitesSkinning.h"
#include "../../Matematicas/StructVec3.h"

// Region de la malla con material propio: un rango contiguo de indices y el
// nombre del material que traia el archivo. Un archivo con varios materiales
// (un .obj con varios "usemtl", un .fbx con materiales por malla) produce una
// sub-malla por region: el motor las dibuja por separado, asi cada una puede
// llevar su propio material y sus propias texturas.
struct SubMalla {
    // Nombre del material en el archivo (el que se puede emparejar con el
    // material del motor). Vacio si el archivo no lo declara.
    std::string nombreMaterial;
    // Rango de indices (en la lista global de la malla) que dibuja la region.
    unsigned int indiceInicio = 0;
    unsigned int indiceCantidad = 0;
};

// Geometria de una malla en CPU, independiente de OpenGL. Es el asset que
// comparte AssetManager entre objetos: lo genera el loader (Assimp en la
// integracion con Modelos3D) o procedimentalmente, y el renderer moderno lo
// sube a VBO/VAO. Ademas de vertices/normales/UVs, guarda el marco tangente
// (tangente + bitangente por vertice) para normal mapping en el shader.
struct Mesh {
    static std::uint64_t generarIdInstancia() noexcept {
        static std::atomic<std::uint64_t> contador{1};
        return contador.fetch_add(1, std::memory_order_relaxed);
    }

    std::uint64_t idInstancia = generarIdInstancia();
    // 0 en mallas estaticas compartidas; > 0 en mallas dinamicas editables en
    // runtime (se incrementa al modificar vertices para re-subir GPU y bounds).
    std::uint64_t revisionGeometria = 0;
    std::string name;
    std::vector<vec3> vertices;
    std::vector<vec3> normals;
    std::vector<vec3> tangents;
    std::vector<vec3> bitangents;
    std::vector<vec2> uvs;
    // Segundo juego de UV, sin solapes, para el lightmap de la luz horneada
    // (vacio salvo en las mallas derivadas de Rendering/LuzHorneada).
    std::vector<vec2> uvs2;
    std::vector<unsigned int> indices;
    // Regiones con material propio (vacio si el archivo trae una sola).
    std::vector<SubMalla> subMallas;
    // Skinning esqueletico opcional (hasta 4 huesos por vertice).
    std::vector<std::array<int, kMaxInfluenciasVertice>> boneIds;
    std::vector<std::array<float, kMaxInfluenciasVertice>> boneWeights;
    std::shared_ptr<DatosEsqueleto> esqueleto;

    bool isEmpty() const { return vertices.empty(); }

    // Las normales valen solo si hay una por vertice (compatibilidad con tests:
    // computeNormals puede devolver true aunque las normales queden en cero).
    bool hasNormals() const {
        return !normals.empty() && normals.size() == vertices.size();
    }

    // Normales validas: hay una por vertice Y al menos una es no-nula.
    bool hasValidNormals() const {
        if (!hasNormals()) return false;
        for (const vec3& n : normals) {
            if (n.magnitude() > 1e-6f) return true;
        }
        return false;
    }

    // El marco tangente vale solo si hay tangente Y bitangente por vertice.
    bool hasTangents() const {
        return !tangents.empty() && tangents.size() == vertices.size() &&
               !bitangents.empty() && bitangents.size() == vertices.size();
    }

    // Las UVs valen solo si hay una por vertice.
    bool hasUvs() const {
        return !uvs.empty() && uvs.size() == vertices.size();
    }

    // Skinning valido: esqueleto con huesos e influencias alineadas a vertices.
    // Definida en MeshSkinning.cpp (necesita Esqueleto.h, que depende de glm).
    bool hasSkinning() const;

    // Calcula una normal por vertice a partir de las caras: acumula la normal
    // de cada triángulo (producto cruz, que ya viene ponderado por el area) en
    // sus tres vertices y normaliza al final, promediando por area. Es el mismo
    // criterio que computeTangents(). Requiere vertices e indices triangulados.
    // Los vertices que no pertenecen a ninguna cara conservan la normal nula en
    // vez de un NaN. Devuelve false si no hay indices triangulados.
    //
    // "soloFaltantes" recalcula SOLO los vertices cuya normal es nula y respeta
    // las que ya traen normal (no nula). Es el modo para assets que mezclan
    // sub-mallas con y sin normales: recomputar todas las dejaria planas
    // (promediando aristas duras) y se perderia el suavizado que dio el
    // importador.
    bool computeNormals(bool soloFaltantes = false);

    // Calcula tangente/bitangente por vertice a partir de vertices+UVs
    // (algoritmo de cara estandar de Lengyel/iMDesmarais), acumulando por
    // vertice y normalizando. Requiere hasUvs() y hasNormals(). Las caras con
    // area de UV degenerada se omiten. Devuelve false si no hay UVs/normales.
    bool computeTangents();

    // AABB en espacio local. Devuelve false si la malla no tiene vertices.
    bool computeBounds(vec3& outMin, vec3& outMax) const;

    // Proporcion (0..1) de triangulos cuyo frente, segun el orden de sus
    // vertices (antihorario), apunta al lado contrario de sus normales. Un
    // modelo exportado con las caras invertidas da cerca de 1: con el descarte
    // de caras traseras se veria por dentro. Se ignoran los triangulos
    // degenerados o con normales nulas. 0 si no hay triangulos que medir.
    float proporcionCarasInvertidas() const;

    // Region que contiene un indice dado (nullptr si el indice no pertenece a
    // ninguna region). Con una sola region (el caso de una malla sin
    // materiales) devuelve esa region.
    const SubMalla* regionDeIndice(unsigned int indice) const;
};

#endif