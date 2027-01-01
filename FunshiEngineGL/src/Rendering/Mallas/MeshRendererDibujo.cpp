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
#include "MeshRendererDetalle.h"
#include "../Escena/OrdenDibujo.h"

#include <cstring>

#include <glm/matrix.hpp>

#include "../../Configuracion/ConfigRendimiento.h"

namespace {

// Alfa difuso con el que se dibuja una region: el del material o, sin
// material, el del Color del objeto o el del Material por defecto (los mismos
// valores que sube aplicarMaterial).
float alfaDifuso(GameObject* objeto, const IMaterial* material) {
    if (material) return material->getDiffuse()[3];
    if (objeto) {
        if (Color* color = objeto->getComponent<Color>()) return color->getColor()[3];
    }
    static const float kAlfaPorDefecto = Material().getDiffuse()[3];
    return kAlfaPorDefecto;
}

bool regionEsTransparente(GameObject* objeto, const IMaterial* material) {
    if (material) {
        const auto modo = material->modoTransparencia();
        if (modo == IMaterial::ModoTransparencia::Transparente) return true;
        if (modo == IMaterial::ModoTransparencia::RecorteAlfa) return false;
    }
    return alfaDifuso(objeto, material) < 0.999f;
}

bool matrizFinita(const glm::mat3& m) {
    const float* p = glm::value_ptr(m);
    for (int i = 0; i < 9; ++i)
        if (!std::isfinite(p[i])) return false;
    return true;
}

}  // namespace

bool MeshRenderer::intentarRenderMesh(GameObject* contexto, const Mesh* mesh,
                                      const float modelo[16],
                                      const float view[16],
                                      const float projection[16],
                                      float deltaTime, float distanciaLejana,
                                      int nivelDetalle,
                                      const IMaterial* const* materiales) {
    // El render NO simula: los scripts y la fisica se actualizan una sola vez
    // por frame en GameScene::update (y solo en play). Antes se llamaba aca a
    // objeto->update(), lo que corria los scripts tambien en el editor, los
    // duplicaba en play y reactivaba el loop al detener el play.
    (void)deltaTime;

    if (!contexto) return false;

    // Cada region de la malla se dibuja con el material que le corresponde: lo
    // decide el resolvedor con el objeto como contexto.
    return renderMesh(contexto, mesh, modelo, view, projection,
                      [this, contexto](const std::string& nombreRegion) {
                          return materialDeRegion(contexto, nombreRegion);
                      },
                      distanciaLejana, nullptr, 0, nivelDetalle, materiales);
}

void MeshRenderer::resolverMateriales(GameObject* contexto, const Mesh* mesh,
                                      std::vector<const IMaterial*>& salida) const {
    if (!mesh || mesh->subMallas.empty()) {
        salida.push_back(materialDeRegion(contexto, ""));
        return;
    }
    for (const SubMalla& region : mesh->subMallas)
        salida.push_back(materialDeRegion(contexto, region.nombreMaterial));
}

const IMaterial* MeshRenderer::materialDeRegion(GameObject* contexto,
                                                const std::string& nombreRegion) const {
    return resolvedorMateriales_
               ? resolvedorMateriales_->materialDeRegion(contexto, nombreRegion)
               : nullptr;
}

const IMaterial* MeshRenderer::materialPrincipal(GameObject* contexto,
                                                 const Mesh* mesh,
                                                 const IMaterial* const* materiales) const {
    if (materiales) return materiales[0];
    if (!mesh || mesh->subMallas.empty()) return materialDeRegion(contexto, "");
    return materialDeRegion(contexto, mesh->subMallas.front().nombreMaterial);
}

bool MeshRenderer::puedeInstanciar(const Mesh* mesh) const {
    return backend_ && backend_->soportaInstanciado() && mesh && !mesh->hasSkinning() &&
           mesh->revisionGeometria == 0u;
}

bool MeshRenderer::renderMeshInstanciada(GameObject* contexto, const Mesh* mesh,
                                         const float* modelos, unsigned int cantidad,
                                         const float view[16], const float projection[16],
                                         float distanciaLejana, int nivelDetalle,
                                         const IMaterial* const* materiales) {
    if (!puedeInstanciar(mesh) || !modelos || cantidad == 0) return false;
    // La primera matriz decide el frente (todas las copias tienen el mismo
    // signo de determinante: el agrupado las separa).
    return renderMesh(contexto, mesh, modelos, view, projection,
                      [this, contexto](const std::string& nombreRegion) {
                          return materialDeRegion(contexto, nombreRegion);
                      },
                      distanciaLejana, modelos, cantidad, nivelDetalle, materiales);
}

std::size_t MeshRenderer::firmaMaterialRegion(GameObject* contexto,
                                              const std::string& nombreRegion) const {
    return firmaMaterialResuelto(contexto, materialDeRegion(contexto, nombreRegion));
}

std::size_t MeshRenderer::firmaMaterialResuelto(GameObject* contexto,
                                                const IMaterial* material) const {
    std::size_t firma = static_cast<std::size_t>(1469598103934665603ull);
    if (const IMaterial* m = material) {
        Rendering::mezclarFirma(firma, 1u);
        Rendering::mezclarFirmaMaterial(firma, *m);
    } else if (Color* color = contexto ? contexto->getComponent<Color>() : nullptr) {
        Rendering::mezclarFirma(firma, 2u);
        Rendering::mezclarFirma(firma, color->getColor(), 4);
    } else {
        Rendering::mezclarFirma(firma, 3u);
    }
    if (contexto) {
        if (const Model* modelo = contexto->getComponent<Model>()) {
            Rendering::mezclarFirma(
                firma, static_cast<std::size_t>(static_cast<int>(modelo->prioridadRender()) + 16));
        }
    }
    return firma;
}

std::size_t MeshRenderer::firmaMateriales(GameObject* contexto, const Mesh* mesh,
                                          const IMaterial* const* materiales) const {
    std::size_t firma = static_cast<std::size_t>(1469598103934665603ull);
    auto region = [&](std::size_t indice, const std::string& nombre) {
        const IMaterial* resuelto =
            materiales ? materiales[indice] : materialDeRegion(contexto, nombre);
        if (const IMaterial* m = resuelto) {
            Rendering::mezclarFirma(firma, 1u);
            Rendering::mezclarFirmaMaterial(firma, *m);
        } else if (Color* color = contexto ? contexto->getComponent<Color>() : nullptr) {
            Rendering::mezclarFirma(firma, 2u);
            Rendering::mezclarFirma(firma, color->getColor(), 4);
        } else {
            Rendering::mezclarFirma(firma, 3u);
        }
    };
    if (!mesh || mesh->subMallas.empty()) {
        region(0, "");
    } else {
        for (std::size_t i = 0; i < mesh->subMallas.size(); ++i) {
            const SubMalla& r = mesh->subMallas[i];
            if (r.indiceCantidad == 0) continue;
            region(i, r.nombreMaterial);
        }
    }
    if (contexto) {
        if (const Model* modelo = contexto->getComponent<Model>()) {
            Rendering::mezclarFirma(
                firma, static_cast<std::size_t>(static_cast<int>(modelo->prioridadRender()) + 16));
        }
    }
    return firma;
}

bool MeshRenderer::esTransparente(GameObject* contexto, const Mesh* mesh,
                                  const IMaterial* const* materiales) const {
    if (!mesh || mesh->subMallas.empty())
        return regionEsTransparente(contexto,
                                    materiales ? materiales[0] : materialDeRegion(contexto, ""));
    for (std::size_t i = 0; i < mesh->subMallas.size(); ++i) {
        const SubMalla& region = mesh->subMallas[i];
        if (region.indiceCantidad == 0) continue;
        const IMaterial* material =
            materiales ? materiales[i] : materialDeRegion(contexto, region.nombreMaterial);
        if (regionEsTransparente(contexto, material)) return true;
    }
    return false;
}

bool MeshRenderer::renderMeshConMaterial(const Mesh* mesh,
                                         const IMaterial* material,
                                         const float modelo[16],
                                         const float view[16],
                                         const float projection[16]) {
    // Un unico material para toda la malla: es la vista previa de un material
    // (la esfera de muestra), donde las regiones no aplican.
    return renderMesh(nullptr, mesh, modelo, view, projection,
                      [material](const std::string&) { return material; });
}

bool MeshRenderer::renderMesh(GameObject* contexto, const Mesh* mesh,
                              const float modelo[16], const float view[16],
                              const float projection[16],
                              const ProveedorMaterial& proveedor,
                              float distanciaLejana, const float* modelosInstancias,
                              unsigned int cantidadInstancias, int nivelDetalle,
                              const IMaterial* const* materialesRegion) {
    const bool instanciado = modelosInstancias && cantidadInstancias > 0;
    if (!inicializar()) return false;

    // Sin malla, vacia o sin normales no hay nada que pintar. Ya no existe el
    // modo inmediato de respaldo, asi que se avisa una vez por malla (el loader
    // rellena las normales que faltan, de modo que esto solo deberia tocar a
    // mallas construidas a mano).
    if (!mesh || mesh->isEmpty() || !mesh->hasNormals()) {
        if (mesh && mallasSinNormales_.insert(mesh->idInstancia).second) {
            std::cerr << "[MeshRenderer] Malla '" << mesh->name
                      << "' sin normales por vertice: no se dibuja. Use "
                         "Mesh::computeNormals() para generarlas."
                      << '\n';
        }
        return false;
    }

    const glm::mat4 model = glm::make_mat4(modelo);
    const glm::mat4 viewMat = glm::make_mat4(view);
    const glm::mat4 proj = glm::make_mat4(projection);
    const glm::mat4 modelView = viewMat * model;

    // Deja la matriz normal como transpose(inverse(model)) pero identidad si la
    // inversa degenero (fracciones no finitas); evita NaN en el shader.
    glm::mat3 normalMatrix =
        glm::mat3(glm::transpose(glm::inverse(model)));
    if (!matrizFinita(normalMatrix)) normalMatrix = glm::mat3(1.0f);

    if (!camaraValida_ || std::memcmp(vistaCamara_, view, sizeof(vistaCamara_)) != 0) {
        const glm::mat4 invView = glm::inverse(viewMat);
        std::memcpy(vistaCamara_, view, sizeof(vistaCamara_));
        posicionCamara_[0] = invView[3][0];
        posicionCamara_[1] = invView[3][1];
        posicionCamara_[2] = invView[3][2];
        camaraValida_ = true;
    }

    const AnimadorEsqueletico* animEsqueletico =
        contexto ? contexto->getComponent<AnimadorEsqueletico>() : nullptr;
    if (animEsqueletico) animEsqueletico->marcarDibujado();
    const bool conSkinning =
        mesh->hasSkinning() && animEsqueletico && animEsqueletico->tienePoseValida();

    // El relleno de poligonos es el unico estado valido en un contexto core
    // (no hay glPolygonMode) y el depth test ya lo activa applyBaseState().
    if (!backend_) return false;
    auto& backend = *backend_;

    const MeshGPU* gpu = obtenerGpu(mesh);
    if (!gpu) return false;

    float centroEsfera[3] = {0.0f, 0.0f, 0.0f};
    float radioEsfera = 0.0f;
    const bool tieneEsferaLuces =
        lucesPorDibujo() &&
        esferaDibujo(mesh, instanciado ? modelosInstancias : modelo,
                     instanciado ? cantidadInstancias : 1u, centroEsfera, radioEsfera);

    // Prepara el programa de la region (el estandar "malla" o un shader
    // personalizado del material si existe y compilo correctamente).
    ShaderProgram* programaActivo = nullptr;
    std::shared_ptr<ShaderProgram> customGuard;
    LucesSubidas lucesCustom;
    auto activarProgramaRegion = [&](const IMaterial* material) -> ShaderProgram* {
        ShaderProgram* elegido = shader_.get();
        bool esCustom = false;
        if (material && material->hasCustomShader()) {
            auto custom = shadersMaterial_.obtener(material->getShaderVertexPath(),
                                                   material->getShaderFragmentPath());
            if (custom) {
                customGuard = custom;
                elegido = custom.get();
                esCustom = true;
            }
        }
        if (elegido == programaActivo) return elegido;
        programaActivo = elegido;

        if (esCustom) {
            aplicarEntorno(*elegido);
            configurarSamplers(elegido);
            if (tieneEsferaLuces) {
                lucesCustom.cantidad = -1;
                aplicarLucesPara(*elegido, centroEsfera, radioEsfera, lucesCustom);
            }
        } else {
            elegido->use();
            elegido->setInt("uFogEnabled", nieblaActiva_ ? 1 : 0);
            elegido->setVec3("uFogColor",
                             glm::vec3(nieblaColor_[0], nieblaColor_[1], nieblaColor_[2]));
            elegido->setFloat("uFogStart", nieblaInicio_);
            elegido->setFloat("uFogEnd", nieblaFin_);
            if (tieneEsferaLuces) {
                aplicarLucesPara(*elegido, centroEsfera, radioEsfera, lucesMalla_);
            }
        }
        elegido->setMat4("uModel", model);
        elegido->setMat4("uView", viewMat);
        elegido->setMat4("uProjection", proj);
        elegido->setMat4("uModelView", modelView);
        elegido->setMat3("uNormalMatrix", normalMatrix);
        elegido->setVec3("uCameraPosition",
                         glm::vec3(posicionCamara_[0], posicionCamara_[1], posicionCamara_[2]));
        elegido->setFloat("uTime", tiempoAcumulado_);
        elegido->setFloat("uDistanceFadeStart", horizonteInicio_);
        elegido->setFloat("uDistanceFadeEnd", horizonteFin_);
        if (conSkinning) {
            const auto& huesos = animEsqueletico->matricesHuesos();
            const int cantidad = std::min<int>(
                static_cast<int>(huesos.size()), kMaxHuesos);
            elegido->setInt("uUseSkinning", 1);
            elegido->setMat4Array("uBones", huesos.data(), cantidad);
        } else {
            elegido->setInt("uUseSkinning", 0);
        }
        elegido->setInt("uInstanciado", instanciado ? 1 : 0);
        return elegido;
    };

    // Nivel de detalle: los rangos de indices de cada region en ese nivel (sin
    // niveles, o en el 0, los de la malla).
    const std::vector<Rendering::RangoIndices>* rangos = nullptr;
    if (nivelDetalle > 0) {
        const auto itNiveles = nivelesGpu_.find(mesh->idInstancia);
        if (itNiveles != nivelesGpu_.end() && itNiveles->second.size() > 1) {
            const std::size_t n =
                std::min<std::size_t>(static_cast<std::size_t>(nivelDetalle),
                                      itNiveles->second.size() - 1);
            rangos = &itNiveles->second[n].regiones;
        }
    }

    // Mezcla y escritura de profundidad:
    // - Regiones translucidas (Transparente o diffuse.a < 1): mezcla activa y
    //   depthMask desactivado (se ordenan atras->adelante).
    // - Regiones opacas / RecorteAlfa: depthMask activo; mezcla solo si llegan
    //   al fundido de horizonte.
    const bool llegaAlFundido = distanciaLejana < 0.0f || distanciaLejana > horizonteInicio_;
    auto estadoAlfaDe = [&backend, llegaAlFundido, contexto](const IMaterial* material) {
        const bool transp = regionEsTransparente(contexto, material);
        backend.setBlendEnabled(llegaAlFundido || transp);
        backend.setDepthMask(!transp);
    };

    // Caras traseras (Rendimiento.json: dibujado.descarteCarasTraseras): se
    // descartan salvo en un material doble cara. Con escala negativa el orden
    // de los vertices en pantalla se invierte y el frente pasa a ser horario.
    const bool descarteTraseras =
        ConfigRendimiento::actual().dibujado.descarteCarasTraseras;
    backend.setFrenteHorario(descarteTraseras &&
                             glm::determinant(glm::mat3(model)) < 0.0f);
    auto carasDe = [&backend, descarteTraseras](const IMaterial* material) {
        backend.setDescarteCarasTraseras(descarteTraseras &&
                                         !(material && material->esDobleCara()));
    };

    // Prioridad de render (sesgo de profundidad para desempatar mallas solapadas
    // o coplanares): valores positivos acercan la superficie a la camara.
    int prioRender = 0;
    if (contexto) {
        if (const Model* modeloComp = contexto->getComponent<Model>()) {
            prioRender = static_cast<int>(modeloComp->prioridadRender());
        }
    }
    if (prioRender != 0) {
        const float p = static_cast<float>(prioRender);
        backend.setPolygonOffset(true, -p * 1.25f, -p * 2.5f);
    }

    // Malla con regiones (materiales por parte): cada region se dibuja con su
    // material, en el rango de indices que le corresponde. Sin regiones, la
    // malla entera se dibuja de una vez con el material del objeto.
    if (mesh->subMallas.empty()) {
        const IMaterial* material = materialesRegion ? materialesRegion[0] : proveedor("");
        ShaderProgram* prog = activarProgramaRegion(material);
        aplicarMaterial(contexto, material, prog);
        aplicarTexturas(material, mesh, prog);
        enlazarTexturasSombra();
        carasDe(material);
        estadoAlfaDe(material);
        if (rangos && !rangos->empty()) {
            const Rendering::RangoIndices& r = rangos->front();
            if (instanciado)
                gpu->drawInstanciado(modelosInstancias, cantidadInstancias, r.inicio, r.cantidad);
            else
                gpu->draw(r.inicio, r.cantidad);
        } else if (instanciado) {
            gpu->drawInstanciado(modelosInstancias, cantidadInstancias);
        } else if (const auto* clusteres = clusteresDeRegion(mesh, 0)) {
            dibujarRecortado(*gpu, *clusteres, contexto, modelo, material, 0u,
                             static_cast<unsigned int>(mesh->indices.size()));
        } else {
            gpu->draw();
        }
    } else {
        for (std::size_t i = 0; i < mesh->subMallas.size(); ++i) {
            const SubMalla& subMalla = mesh->subMallas[i];
            if (subMalla.indiceCantidad == 0) continue;
            const Rendering::RangoIndices region =
                (rangos && i < rangos->size())
                    ? (*rangos)[i]
                    : Rendering::RangoIndices{subMalla.indiceInicio, subMalla.indiceCantidad};
            if (region.cantidad == 0) continue;
            const IMaterial* material =
                materialesRegion ? materialesRegion[i] : proveedor(subMalla.nombreMaterial);
            ShaderProgram* prog = activarProgramaRegion(material);
            aplicarMaterial(contexto, material, prog);
            aplicarTexturas(material, mesh, prog);
            enlazarTexturasSombra();
            carasDe(material);
            estadoAlfaDe(material);
            const std::vector<Rendering::Cluster>* clusteres =
                (instanciado || rangos) ? nullptr : clusteresDeRegion(mesh, i);
            if (instanciado)
                gpu->drawInstanciado(modelosInstancias, cantidadInstancias, region.inicio,
                                     region.cantidad);
            else if (clusteres)
                dibujarRecortado(*gpu, *clusteres, contexto, modelo, material, region.inicio,
                                 region.cantidad);
            else
                gpu->draw(region.inicio, region.cantidad);
        }
    }

    if (prioRender != 0) backend.setPolygonOffset(false);
    backend.setDepthMask(true);
    backend.setDescarteCarasTraseras(false);
    backend.setFrenteHorario(false);
    backend.setBlendEnabled(false);
    ShaderProgram::unbind(backend);
    return true;
}

// Sube la malla a GPU si no estaba ya (la cache es por identidad de la malla
// CPU, que el AssetManager comparte entre objetos). Devuelve nullptr si la
// malla no se puede dibujar.
const MeshGPU* MeshRenderer::obtenerGpu(const Mesh* mesh) {
    if (!mesh) return nullptr;
    const std::uint64_t idMesh = mesh->idInstancia;
    const bool esDinamica = mesh->revisionGeometria > 0u;
    const auto& calidad = ConfigRendimiento::actual().calidad;
    const bool conNiveles = !esDinamica && calidad.lod && calidad.lodAutomatico;
    const auto& dibujadoCfg = ConfigRendimiento::actual().dibujado;
    const bool conClusteres = !esDinamica && dibujadoCfg.clusteres;
    const int minTrisClusteres = dibujadoCfg.clusteresMinTriangulos;
    auto it = gpu_.find(idMesh);
    if (it != gpu_.end()) {
        // Se re-sube si cambio la revision de una malla dinamica, o si se
        // prendieron los niveles automaticos / cambiaron los clusteres.
        const auto itRev = revisionesGpu_.find(idMesh);
        const bool revAlDia =
            itRev != revisionesGpu_.end() && itRev->second == mesh->revisionGeometria;
        const auto itUmbral = clusteresUmbralGpu_.find(idMesh);
        const bool clusteresAlDia =
            !conClusteres ||
            (clusteresGpu_.count(idMesh) && itUmbral != clusteresUmbralGpu_.end() &&
             itUmbral->second == minTrisClusteres);
        if (revAlDia && (!conNiveles || nivelesGpu_.count(idMesh)) && clusteresAlDia)
            return it->second.get();
        gpu_.erase(it);
        nivelesGpu_.erase(idMesh);
        clusteresGpu_.erase(idMesh);
        clusteresUmbralGpu_.erase(idMesh);
        cajasLocales_.erase(idMesh);
    }

    if (!backend_) return nullptr;
    auto gpu = std::make_unique<MeshGPU>(*backend_);
    std::vector<float> boneIdsFloat;
    const float* boneIdsPtr = nullptr;
    std::size_t boneIdCount = 0;
    const float* boneWeightsPtr = nullptr;
    std::size_t boneWeightCount = 0;
    if (mesh->hasSkinning()) {
        boneIdsFloat.resize(mesh->boneIds.size() * kMaxInfluenciasVertice);
        for (std::size_t i = 0; i < mesh->boneIds.size(); ++i) {
            for (int j = 0; j < kMaxInfluenciasVertice; ++j) {
                boneIdsFloat[i * kMaxInfluenciasVertice +
                             static_cast<std::size_t>(j)] =
                    static_cast<float>(mesh->boneIds[i][static_cast<std::size_t>(j)]);
            }
        }
        boneIdsPtr = boneIdsFloat.data();
        boneIdCount = mesh->boneIds.size();
        boneWeightsPtr = &mesh->boneWeights[0][0];
        boneWeightCount = mesh->boneWeights.size();
    }
    // Con niveles de detalle, sus indices van despues de los de la malla en el
    // mismo EBO (mismos vertices).
    // Con clusteres, los indices de la malla van en el orden de los
    // clusteres (los mismos triangulos de cada region, contiguos por pedazo).
    Rendering::ClusteresMalla clusteres;
    if (conClusteres) {
        clusteres = Rendering::armarClusteres(
            *mesh, static_cast<std::size_t>(std::max(64, minTrisClusteres)));
    }
    const std::vector<unsigned int>& indicesMalla =
        clusteres.vacio() ? mesh->indices : clusteres.indices;
    Rendering::NivelesDetalle niveles;
    std::vector<unsigned int> indicesConNiveles;
    const std::vector<unsigned int>* indices = &indicesMalla;
    if (conNiveles) {
        niveles = Rendering::generarNivelesDetalle(*mesh);
        if (!niveles.indicesExtra.empty()) {
            indicesConNiveles.reserve(mesh->indices.size() + niveles.indicesExtra.size());
            indicesConNiveles = indicesMalla;
            indicesConNiveles.insert(indicesConNiveles.end(), niveles.indicesExtra.begin(),
                                     niveles.indicesExtra.end());
            indices = &indicesConNiveles;
        }
    }
    gpu->upload(&mesh->vertices[0].x, mesh->vertices.size(),
                mesh->hasNormals() ? &mesh->normals[0].x : nullptr,
                mesh->normals.size(),
                mesh->hasUvs() ? &mesh->uvs[0].x : nullptr,
                mesh->uvs.size(),
                mesh->hasTangents() ? &mesh->tangents[0].x : nullptr,
                mesh->tangents.size(),
                mesh->hasTangents() ? &mesh->bitangents[0].x : nullptr,
                mesh->bitangents.size(),
                indices->empty() ? nullptr : indices->data(),
                indices->size(),
                boneIdsPtr, boneIdCount, boneWeightsPtr, boneWeightCount);
    gpu->fijarIndicesBase(mesh->indices.size());
    if (conNiveles) nivelesGpu_[idMesh] = std::move(niveles.niveles);
    if (conClusteres) {
        clusteresGpu_[idMesh] = std::move(clusteres.regiones);
        clusteresUmbralGpu_[idMesh] = minTrisClusteres;
    }
    revisionesGpu_[idMesh] = mesh->revisionGeometria;
    it = gpu_.emplace(idMesh, std::move(gpu)).first;
    return it->second.get();
}

void MeshRenderer::enlazarTexturasSombra() {
    if (!shader_ || !backend_) return;
    Rendering::UniformsSombras::enlazarTexturas(*backend_, sombras_);
}

bool MeshRenderer::intentarRenderSombra(const Mesh* mesh, const float modelo[16],
                                        const ParametrosProfundidad& pase,
                                        int nivelDetalle) {
    if (!mesh || mesh->isEmpty()) return false;
    if (!inicializar()) return false;
    // Sin programa de profundidad no hay pase de sombras, pero el resto de la
    // escena se dibuja igual.
    ShaderProgram* programa =
        pase.esCubo ? shaderSombraCubo_.get() : shaderSombra_.get();
    if (!programa || !backend_) return false;

    const glm::mat4 model = glm::make_mat4(modelo);
    if (!matrizFinita(glm::mat3(model))) return false;

    const MeshGPU* gpu = obtenerGpu(mesh);
    if (!gpu) return false;

    programa->use();
    programa->setInt("uInstanciado", 0);
    programa->setMat4("uModelLight", pase.matrizLuz * model);
    if (mesh->hasSkinning() && pase.huesos && pase.cantidadHuesos > 0) {
        programa->setInt("uUseSkinning", 1);
        programa->setMat4Array(
            "uBones", pase.huesos,
            std::min<int>(pase.cantidadHuesos, kMaxHuesos));
    } else {
        programa->setInt("uUseSkinning", 0);
    }
    if (pase.esCubo) {
        programa->setMat4("uModel", model);
        programa->setVec3("uPosLuz", pase.posicionLuz);
        programa->setFloat("uAlcance", pase.alcance > 0.f ? pase.alcance : 1.f);
    }

    // El pase de profundidad no escribe color: el blend se apaga.
    backend_->setBlendEnabled(false);

    const std::vector<Rendering::RangoIndices>* rangos = nullptr;
    if (nivelDetalle > 0 && !mesh->hasSkinning()) {
        const auto itNiveles = nivelesGpu_.find(mesh->idInstancia);
        if (itNiveles != nivelesGpu_.end() && itNiveles->second.size() > 1) {
            const std::size_t n = std::min<std::size_t>(
                static_cast<std::size_t>(nivelDetalle),
                itNiveles->second.size() - 1);
            if (!itNiveles->second[n].regiones.empty()) {
                rangos = &itNiveles->second[n].regiones;
            }
        }
    }

    if (rangos) {
        bool contiguo = true;
        unsigned int inicioTotal = 0;
        unsigned int cantidadTotal = 0;
        bool hay = false;
        for (const Rendering::RangoIndices& r : *rangos) {
            if (r.cantidad == 0) continue;
            if (!hay) {
                inicioTotal = r.inicio;
                cantidadTotal = r.cantidad;
                hay = true;
            } else if (r.inicio == inicioTotal + cantidadTotal) {
                cantidadTotal += r.cantidad;
            } else {
                contiguo = false;
                break;
            }
        }
        if (hay && contiguo) {
            gpu->draw(inicioTotal, cantidadTotal);
        } else if (hay) {
            for (const Rendering::RangoIndices& r : *rangos) {
                if (r.cantidad > 0) gpu->draw(r.inicio, r.cantidad);
            }
        } else {
            gpu->draw();
        }
    } else {
        gpu->draw();
    }

    ShaderProgram::unbind(*backend_);
    return true;
}

bool MeshRenderer::intentarRenderSombraInstanciada(const Mesh* mesh,
                                                   const float* modelos,
                                                   unsigned int cantidad,
                                                   const ParametrosProfundidad& pase,
                                                   int nivelDetalle) {
    if (!puedeInstanciar(mesh) || !modelos || cantidad == 0) return false;
    if (!mesh || mesh->isEmpty()) return false;
    if (!inicializar()) return false;
    ShaderProgram* programa =
        pase.esCubo ? shaderSombraCubo_.get() : shaderSombra_.get();
    if (!programa || !backend_) return false;

    const MeshGPU* gpu = obtenerGpu(mesh);
    if (!gpu) return false;

    programa->use();
    programa->setInt("uInstanciado", 1);
    programa->setInt("uUseSkinning", 0);
    programa->setMat4("uLightMatrix", pase.matrizLuz);
    if (pase.esCubo) {
        programa->setVec3("uPosLuz", pase.posicionLuz);
        programa->setFloat("uAlcance", pase.alcance > 0.f ? pase.alcance : 1.f);
    }

    backend_->setBlendEnabled(false);

    const std::vector<Rendering::RangoIndices>* rangos = nullptr;
    if (nivelDetalle > 0) {
        const auto itNiveles = nivelesGpu_.find(mesh->idInstancia);
        if (itNiveles != nivelesGpu_.end() && itNiveles->second.size() > 1) {
            const std::size_t n = std::min<std::size_t>(
                static_cast<std::size_t>(nivelDetalle),
                itNiveles->second.size() - 1);
            if (!itNiveles->second[n].regiones.empty()) {
                rangos = &itNiveles->second[n].regiones;
            }
        }
    }

    if (rangos) {
        bool contiguo = true;
        unsigned int inicioTotal = 0;
        unsigned int cantidadTotal = 0;
        bool hay = false;
        for (const Rendering::RangoIndices& r : *rangos) {
            if (r.cantidad == 0) continue;
            if (!hay) {
                inicioTotal = r.inicio;
                cantidadTotal = r.cantidad;
                hay = true;
            } else if (r.inicio == inicioTotal + cantidadTotal) {
                cantidadTotal += r.cantidad;
            } else {
                contiguo = false;
                break;
            }
        }
        if (hay && contiguo) {
            gpu->drawInstanciado(modelos, cantidad, inicioTotal, cantidadTotal);
        } else if (hay) {
            for (const Rendering::RangoIndices& r : *rangos) {
                if (r.cantidad > 0)
                    gpu->drawInstanciado(modelos, cantidad, r.inicio, r.cantidad);
            }
        } else {
            gpu->drawInstanciado(modelos, cantidad);
        }
    } else {
        gpu->drawInstanciado(modelos, cantidad);
    }

    ShaderProgram::unbind(*backend_);
    return true;
}

bool MeshRenderer::intentarRenderSilueta(const Mesh* mesh, const float modelo[16],
                                         const glm::mat4& vistaProyeccion,
                                         ShaderProgram& programa,
                                         const glm::mat4* huesos,
                                         int cantidadHuesos) {
    if (!mesh || mesh->isEmpty() || !backend_) return false;
    const glm::mat4 model = glm::make_mat4(modelo);
    if (!matrizFinita(glm::mat3(model))) return false;
    const MeshGPU* gpu = obtenerGpu(mesh);
    if (!gpu) return false;

    programa.use();
    programa.setInt("uInstanciado", 0);
    programa.setMat4("uModelLight", vistaProyeccion * model);
    if (mesh->hasSkinning() && huesos && cantidadHuesos > 0) {
        programa.setInt("uUseSkinning", 1);
        programa.setMat4Array("uBones", huesos,
                              std::min<int>(cantidadHuesos, kMaxHuesos));
    } else {
        programa.setInt("uUseSkinning", 0);
    }
    gpu->draw();
    return true;
}

bool MeshRenderer::intentarRenderHornearImpostor(GameObject* contexto,
                                                 const Mesh* mesh,
                                                 const float view[16],
                                                 const float projection[16],
                                                 ShaderProgram& programa,
                                                 bool incluirEmision,
                                                 bool incluirNormalMap) {
    if (!mesh || mesh->isEmpty() || !mesh->hasNormals() || !backend_) return false;
    const MeshGPU* gpu = obtenerGpu(mesh);
    if (!gpu) return false;

    const glm::mat4 viewMat = glm::make_mat4(view);
    const glm::mat4 projMat = glm::make_mat4(projection);
    const bool descarteTraseras =
        ConfigRendimiento::actual().dibujado.descarteCarasTraseras;

    programa.use();
    programa.setMat4("uView", viewMat);
    programa.setMat4("uProjection", projMat);
    backend_->setBlendEnabled(false);
    backend_->setFrenteHorario(false);

    auto configurarRegion = [&](const IMaterial* material) {
        if (material) {
            const float* uvS = material->getUvScale();
            const float* uvO = material->getUvOffset();
            const float uvTransform[4] = {uvS[0], uvS[1], uvO[0], uvO[1]};
            programa.setVec4("uMaterialUvTransform", uvTransform);
            if (incluirEmision) {
                programa.setVec4("uMaterialDiffuse", material->getDiffuse());
                programa.setVec4("uMaterialEmission", material->getEmission());
            }
        } else {
            const float uvIdentidad[4] = {1.0f, 1.0f, 0.0f, 0.0f};
            programa.setVec4("uMaterialUvTransform", uvIdentidad);
            if (incluirEmision) {
                if (Color* color = contexto ? contexto->getComponent<Color>() : nullptr) {
                    const float cero[4] = {0.0f, 0.0f, 0.0f, 1.0f};
                    programa.setVec4("uMaterialDiffuse", color->getColor());
                    programa.setVec4("uMaterialEmission", cero);
                } else {
                    const Material defaults;
                    programa.setVec4("uMaterialDiffuse", defaults.getDiffuse());
                    programa.setVec4("uMaterialEmission", defaults.getEmission());
                }
            }
        }

        const bool puedeUvs = textureManager_ != nullptr && mesh->hasUvs() && material != nullptr;
        programa.setInt(
            "uUseTexture",
            (puedeUvs &&
             enlazarSlotTextura(material->getDiffuseMapPath(), kUnidadTexturaDifusa,
                                "uDiffuseTex", &programa))
                ? 1
                : 0);
        if (incluirEmision) {
            programa.setInt(
                "uUseEmissionMap",
                (puedeUvs &&
                 enlazarSlotTextura(material->getEmissionMapPath(), kUnidadTexturaEmision,
                                    "uEmissionTex", &programa))
                    ? 1
                    : 0);
        }
        if (incluirNormalMap) {
            programa.setInt(
                "uUseNormalMap",
                (puedeUvs && mesh->hasTangents() &&
                 enlazarSlotTextura(material->getNormalMapPath(), kUnidadTexturaNormal,
                                    "uNormalTex", &programa))
                    ? 1
                    : 0);
        }
        backend_->setDescarteCarasTraseras(descarteTraseras &&
                                           !(material && material->esDobleCara()));
    };

    if (mesh->subMallas.empty()) {
        configurarRegion(materialDeRegion(contexto, ""));
        gpu->draw();
    } else {
        for (const SubMalla& subMalla : mesh->subMallas) {
            if (subMalla.indiceCantidad == 0) continue;
            configurarRegion(materialDeRegion(contexto, subMalla.nombreMaterial));
            gpu->draw(subMalla.indiceInicio, subMalla.indiceCantidad);
        }
    }

    backend_->setDescarteCarasTraseras(false);
    ShaderProgram::unbind(*backend_);
    return true;
}

void MeshRenderer::propiedadesIluminacionImpostor(GameObject* contexto,
                                                  const Mesh* mesh,
                                                  float ambientOut[3],
                                                  float specularOut[3],
                                                  float& shininessOut) const {
    const IMaterial* material = materialPrincipal(contexto, mesh);
    if (material) {
        const float* a = material->getAmbient();
        const float* s = material->getSpecular();
        for (int k = 0; k < 3; ++k) {
            ambientOut[k] = std::clamp(a[k] * 2.0f, 0.0f, 1.0f);
            specularOut[k] = std::clamp(s[k], 0.0f, 1.0f);
        }
        shininessOut = std::clamp(material->getShininess(), 0.0f, 128.0f);
        return;
    }
    if (contexto && contexto->getComponent<Color>()) {
        ambientOut[0] = ambientOut[1] = ambientOut[2] = 0.4f;
        specularOut[0] = specularOut[1] = specularOut[2] = 0.0f;
        shininessOut = 0.0f;
        return;
    }
    const Material defaults;
    const float* a = defaults.getAmbient();
    const float* s = defaults.getSpecular();
    for (int k = 0; k < 3; ++k) {
        ambientOut[k] = std::clamp(a[k] * 2.0f, 0.0f, 1.0f);
        specularOut[k] = std::clamp(s[k], 0.0f, 1.0f);
    }
    shininessOut = std::clamp(defaults.getShininess(), 0.0f, 128.0f);
}
