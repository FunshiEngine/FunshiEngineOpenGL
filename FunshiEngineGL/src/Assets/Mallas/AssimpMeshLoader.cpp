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
#include "AssimpMeshLoader.h"

#ifdef FUNSHI_USE_ASSIMP
#include <assimp/Importer.hpp>
#include <assimp/cimport.h>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#endif

#include <cmath>

#include "../../Animacion/Esqueleto.h"
#include "../AssetException.h"
#include "../AssetPath.h"
#include "../../Diagnosticos/RegistroDiagnosticos.h"

#ifndef FUNSHI_USE_ASSIMP

bool AssimpMeshLoader::puedeLeerFormato(const std::string& /*path*/) {
    return false;
}

std::shared_ptr<Mesh> AssimpMeshLoader::load(const std::string& path) {
    throw AssetLoadException(path, "Assimp no esta habilitado en esta plataforma");
}

#else

bool AssimpMeshLoader::puedeLeerFormato(const std::string& path) {
    const std::string ext = AssetPath::extension(path);
    if (ext.empty()) return false;
    // aiIsExtensionSupported consulta los importers registrados en Assimp, asi
    // que acepta todo lo que la version enlazada sabe importar sin duplicar
    // una lista de extensiones aca.
    return aiIsExtensionSupported(("." + ext).c_str()) == AI_TRUE;
}

namespace {

// Nombre del material de una sub-malla. El archivo puede no declararlo (o
// declarar un material sin nombre): en ese caso se devuelve una cadena vacia
// y el motor usa el material por defecto del objeto.
std::string nombreMaterial(const aiScene* scene, unsigned int indice) {
    if (!scene || indice >= scene->mNumMaterials) return std::string();
    const aiMaterial* material = scene->mMaterials[indice];
    if (!material) return std::string();
    const aiString nombre = material->GetName();
    const char* texto = nombre.C_Str();
    if (!texto) return std::string();
    return std::string(texto);
}

glm::mat4 aGlmMat4(const aiMatrix4x4& m) {
    glm::mat4 r;
    r[0][0] = m.a1; r[1][0] = m.a2; r[2][0] = m.a3; r[3][0] = m.a4;
    r[0][1] = m.b1; r[1][1] = m.b2; r[2][1] = m.b3; r[3][1] = m.b4;
    r[0][2] = m.c1; r[1][2] = m.c2; r[2][2] = m.c3; r[3][2] = m.c4;
    r[0][3] = m.d1; r[1][3] = m.d2; r[2][3] = m.d3; r[3][3] = m.d4;
    return r;
}

void agregarInfluencia(std::array<int, kMaxInfluenciasVertice>& ids,
                       std::array<float, kMaxInfluenciasVertice>& pesos,
                       int boneId, float peso) {
    if (peso <= 0.0f) return;
    int indiceMenor = 0;
    for (int i = 0; i < kMaxInfluenciasVertice; ++i) {
        if (pesos[static_cast<std::size_t>(i)] == 0.0f) {
            ids[static_cast<std::size_t>(i)] = boneId;
            pesos[static_cast<std::size_t>(i)] = peso;
            return;
        }
        if (pesos[static_cast<std::size_t>(i)] <
            pesos[static_cast<std::size_t>(indiceMenor)]) {
            indiceMenor = i;
        }
    }
    if (peso > pesos[static_cast<std::size_t>(indiceMenor)]) {
        ids[static_cast<std::size_t>(indiceMenor)] = boneId;
        pesos[static_cast<std::size_t>(indiceMenor)] = peso;
    }
}

void construirJerarquiaNodos(const aiNode* nodo, int indicePadre,
                             DatosEsqueleto& esqueleto) {
    if (!nodo) return;
    NodoEsqueleto destino;
    destino.nombre = nodo->mName.C_Str();
    destino.transformLocal = aGlmMat4(nodo->mTransformation);
    destino.indicePadre = indicePadre;
    const auto it = esqueleto.mapaHuesos.find(destino.nombre);
    if (it != esqueleto.mapaHuesos.end()) destino.indiceHueso = it->second;

    const int indicePropio = static_cast<int>(esqueleto.nodos.size());
    esqueleto.nodos.push_back(std::move(destino));
    for (unsigned int i = 0; i < nodo->mNumChildren; ++i) {
        construirJerarquiaNodos(nodo->mChildren[i], indicePropio, esqueleto);
    }
}

void cargarAnimaciones(const aiScene* scene, DatosEsqueleto& esqueleto) {
    if (!scene || scene->mNumAnimations == 0) return;
    esqueleto.clips.reserve(scene->mNumAnimations);
    for (unsigned int a = 0; a < scene->mNumAnimations; ++a) {
        const aiAnimation* srcAnim = scene->mAnimations[a];
        if (!srcAnim) continue;
        ClipEsqueletico clip;
        clip.nombre = srcAnim->mName.C_Str();
        if (clip.nombre.empty()) clip.nombre = "Animacion_" + std::to_string(a);
        clip.duracionTicks = static_cast<float>(srcAnim->mDuration);
        clip.ticksPorSegundo = srcAnim->mTicksPerSecond > 0.0
                                   ? static_cast<float>(srcAnim->mTicksPerSecond)
                                   : 25.0f;
        clip.canales.reserve(srcAnim->mNumChannels);
        for (unsigned int c = 0; c < srcAnim->mNumChannels; ++c) {
            const aiNodeAnim* srcCanal = srcAnim->mChannels[c];
            if (!srcCanal) continue;
            CanalHueso canal;
            canal.nombreNodo = srcCanal->mNodeName.C_Str();
            canal.posiciones.reserve(srcCanal->mNumPositionKeys);
            for (unsigned int i = 0; i < srcCanal->mNumPositionKeys; ++i) {
                const aiVectorKey& k = srcCanal->mPositionKeys[i];
                canal.posiciones.push_back(
                    {static_cast<float>(k.mTime),
                     glm::vec3(k.mValue.x, k.mValue.y, k.mValue.z)});
            }
            canal.rotaciones.reserve(srcCanal->mNumRotationKeys);
            for (unsigned int i = 0; i < srcCanal->mNumRotationKeys; ++i) {
                const aiQuatKey& k = srcCanal->mRotationKeys[i];
                canal.rotaciones.push_back(
                    {static_cast<float>(k.mTime),
                     glm::quat(k.mValue.w, k.mValue.x, k.mValue.y, k.mValue.z)});
            }
            canal.escalas.reserve(srcCanal->mNumScalingKeys);
            for (unsigned int i = 0; i < srcCanal->mNumScalingKeys; ++i) {
                const aiVectorKey& k = srcCanal->mScalingKeys[i];
                canal.escalas.push_back(
                    {static_cast<float>(k.mTime),
                     glm::vec3(k.mValue.x, k.mValue.y, k.mValue.z)});
            }
            clip.canales.push_back(std::move(canal));
        }
        esqueleto.clips.push_back(std::move(clip));
    }
}

} // namespace

std::shared_ptr<Mesh> AssimpMeshLoader::load(const std::string& path) {
    Assimp::Importer importer;
    const unsigned int flagsBase =
        aiProcess_Triangulate | aiProcess_JoinIdenticalVertices |
        aiProcess_GenSmoothNormals | aiProcess_GenUVCoords |
        aiProcess_CalcTangentSpace | aiProcess_LimitBoneWeights;
    const aiScene* scene = importer.ReadFile(path, flagsBase);

    if (!scene || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) ||
        !scene->mRootNode) {
        throw AssetLoadException(path, importer.GetErrorString());
    }
    if (scene->mNumMeshes == 0)
        throw AssetLoadException(path, "el archivo no contiene mallas");

    bool tieneHuesos = false;
    for (unsigned int m = 0; m < scene->mNumMeshes; ++m) {
        if (scene->mMeshes[m] && scene->mMeshes[m]->HasBones()) {
            tieneHuesos = true;
            break;
        }
    }

    // aiProcess_PreTransformVertices colapsa nodos estaticos pero elimina los
    // huesos y animaciones; se aplica en RAM sobre la escena ya parseada sin
    // reabrir ni volver a leer el archivo desde disco.
    if (!tieneHuesos) {
        scene = importer.ApplyPostProcessing(aiProcess_PreTransformVertices);
        if (!scene || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) ||
            !scene->mRootNode || scene->mNumMeshes == 0) {
            throw AssetLoadException(path, importer.GetErrorString());
        }
    }

    auto mesh = std::make_shared<Mesh>();
    mesh->name = AssetPath::basename(path);
    std::shared_ptr<DatosEsqueleto> esqueleto;
    if (tieneHuesos) {
        esqueleto = std::make_shared<DatosEsqueleto>();
        esqueleto->inversaRaizGlobal =
            glm::inverse(aGlmMat4(scene->mRootNode->mTransformation));
    }

    // Indice global del primer indice de la sub-malla en curso: cada region
    // ocupa un rango contiguo de la lista de indices.
    unsigned int inicioIndices = 0;

    // El importador pide aiProcess_GenSmoothNormals, pero no siempre puede
    // generarlas (mallas no manifoldes, caras degeneradas): las sub-mallas que
    // llegan sin ellas dejan ceros, y hasNormals() solo mira el tamano, asi que
    // pasarian por validas y el shader las dibujaria apagadas. La deteccion es
    // por vertice y no por sub-malla porque un asset puede mezclar unas con
    // normales y otras sin ellas.
    for (unsigned int m = 0; m < scene->mNumMeshes; ++m) {
        const aiMesh* src = scene->mMeshes[m];
        if (!src) continue;

        const unsigned int base = static_cast<unsigned int>(mesh->vertices.size());
        mesh->vertices.reserve(mesh->vertices.size() + src->mNumVertices);
        mesh->normals.reserve(mesh->normals.size() + src->mNumVertices);
        mesh->uvs.reserve(mesh->uvs.size() + src->mNumVertices);
        mesh->indices.reserve(mesh->indices.size() + src->mNumFaces * 3);

        const bool hasNormals = src->HasNormals();
        const bool hasUvs = src->HasTextureCoords(0);
        const bool hasTangentes = src->HasTangentsAndBitangents();
        if (hasTangentes) {
            // El marco tangente se copia en paralelo a vertices (una fila por
            // vertice); sin el, la malla no tiene normal mapping.
            mesh->tangents.reserve(mesh->tangents.size() + src->mNumVertices);
            mesh->bitangents.reserve(mesh->bitangents.size() + src->mNumVertices);
        }

        for (unsigned int v = 0; v < src->mNumVertices; ++v) {
            const aiVector3D& p = src->mVertices[v];
            mesh->vertices.emplace_back(p.x, p.y, p.z);
            if (hasNormals) {
                const aiVector3D& n = src->mNormals[v];
                mesh->normals.emplace_back(n.x, n.y, n.z);
            } else {
                // Sin normales: ceros para mantener una por vertice (el
                // renderer las regenera si hace falta).
                mesh->normals.emplace_back(0.f, 0.f, 0.f);
            }
            if (hasTangentes) {
                const aiVector3D& t = src->mTangents[v];
                const aiVector3D& b = src->mBitangents[v];
                mesh->tangents.emplace_back(t.x, t.y, t.z);
                mesh->bitangents.emplace_back(b.x, b.y, b.z);
            } else {
                mesh->tangents.emplace_back(0.f, 0.f, 0.f);
                mesh->bitangents.emplace_back(0.f, 0.f, 0.f);
            }
            if (hasUvs) {
                const aiVector3D& uv = src->mTextureCoords[0][v];
                mesh->uvs.emplace_back(uv.x, uv.y);
            } else {
                mesh->uvs.emplace_back(0.f, 0.f);
            }
            if (tieneHuesos) {
                mesh->boneIds.push_back({0, 0, 0, 0});
                mesh->boneWeights.push_back({0.0f, 0.0f, 0.0f, 0.0f});
            }
        }

        if (tieneHuesos && src->HasBones()) {
            for (unsigned int b = 0; b < src->mNumBones; ++b) {
                const aiBone* huesoSrc = src->mBones[b];
                if (!huesoSrc) continue;
                const std::string nombreHueso = huesoSrc->mName.C_Str();
                int boneId = -1;
                const auto it = esqueleto->mapaHuesos.find(nombreHueso);
                if (it != esqueleto->mapaHuesos.end()) {
                    boneId = it->second;
                } else if (static_cast<int>(esqueleto->huesos.size()) <
                           kMaxHuesos) {
                    boneId = static_cast<int>(esqueleto->huesos.size());
                    esqueleto->mapaHuesos[nombreHueso] = boneId;
                    Hueso h;
                    h.nombre = nombreHueso;
                    h.offsetMatrix = aGlmMat4(huesoSrc->mOffsetMatrix);
                    esqueleto->huesos.push_back(std::move(h));
                }
                if (boneId < 0) continue;
                for (unsigned int w = 0; w < huesoSrc->mNumWeights; ++w) {
                    const aiVertexWeight& vw = huesoSrc->mWeights[w];
                    const std::size_t idx = base + vw.mVertexId;
                    if (idx < mesh->boneIds.size()) {
                        agregarInfluencia(mesh->boneIds[idx],
                                          mesh->boneWeights[idx], boneId,
                                          vw.mWeight);
                    }
                }
            }
        }

        for (unsigned int f = 0; f < src->mNumFaces; ++f) {
            const aiFace& face = src->mFaces[f];
            if (face.mNumIndices == 3) {
                mesh->indices.push_back(base + face.mIndices[0]);
                mesh->indices.push_back(base + face.mIndices[1]);
                mesh->indices.push_back(base + face.mIndices[2]);
            }
        }

        // La region de esta sub-malla: el rango de indices que se acaba de
        // escribir y el nombre del material que el archivo declara. Antes el
        // cargador concatenaba todas las sub-mallas y perdia esa informacion
        // (mMaterialIndex y el nombre del material nunca se leian), asi que un
        // modelo con varios materiales llegaba al motor como uno solo.
        if (mesh->indices.size() > inicioIndices) {
            SubMalla region;
            region.nombreMaterial = nombreMaterial(scene, src->mMaterialIndex);
            region.indiceInicio = inicioIndices;
            region.indiceCantidad =
                static_cast<unsigned int>(mesh->indices.size() - inicioIndices);
            mesh->subMallas.push_back(std::move(region));
        }
        inicioIndices = static_cast<unsigned int>(mesh->indices.size());
    }

    if (mesh->vertices.empty())
        throw AssetLoadException(path, "la malla resultante no tiene vertices");

    if (tieneHuesos && esqueleto) {
        // Normalizar los pesos por vertice para que la deformacion preserve
        // escala y no dependa de la precision del exportador.
        for (std::size_t i = 0; i < mesh->boneWeights.size(); ++i) {
            auto& pesos = mesh->boneWeights[i];
            const float suma = pesos[0] + pesos[1] + pesos[2] + pesos[3];
            if (suma > 1e-6f) {
                for (float& p : pesos) p /= suma;
            }
        }
        construirJerarquiaNodos(scene->mRootNode, -1, *esqueleto);
        cargarAnimaciones(scene, *esqueleto);
        mesh->esqueleto = std::move(esqueleto);
    }

    // Si quedo algun vertice con normal nula, se le recalcula por cara
    // (area-weighted) solo a el: el asset entra al shader iluminado en vez de
    // caer al dibujado legacy de cara plana. Con "soloFaltantes" se respetan las
    // normales que si trajo el importador, que son las que definen las aristas
    // duras del modelo.
    for (const vec3& n : mesh->normals) {
        if (n.magnitude() > 1e-8f) continue;
        mesh->computeNormals(true);
        break;
    }

    // Caras invertidas (orden de vertices contra las normales del archivo):
    // con el descarte de caras traseras, prendido en los proyectos nuevos, el
    // modelo se veria por dentro. Se avisa una vez por carga.
    if (mesh->proporcionCarasInvertidas() > 0.5f) {
        registrarFalloDiagnostico(
            "Modelos", "caras_invertidas",
            "El modelo '" + path +
                "' parece tener las caras invertidas: con el descarte de caras "
                "traseras se veria por dentro. Marca su material como Doble cara "
                "o da vuelta las caras en el programa de modelado.",
            NivelDiagnostico::Advertencia);
    }

    return mesh;
}
#endif  // FUNSHI_USE_ASSIMP