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

MeshRenderer::MeshRenderer() = default;

MeshRenderer::~MeshRenderer() = default;

bool MeshRenderer::inicializar() {
    if (shader_) return true;
    // El fuente del shader va embebido: si el driver no lo compilo una vez, no
    // lo compila nunca. Recordar el fallo evita reintentar la compilacion y
    // releer el error en cada pasada de dibujo (el reintento por frame llego a
    // escribir 319.030 lineas de log en una sesion y compilar el programa una
    // vez por frame).
    if (falloShader_) return false;
    if (!backend_ || !backend_->init()) return false;
    // Sin gestor de shaders no hay de donde pedir el programa.
    if (!gestorShaders_) return false;
    try {
        shader_ = gestorShaders_->obtener("malla");
        // El programa del pase de profundidad es opcional: si no compila, el
        // motor dibuja sin sombras en vez de no dibujar nada.
        try {
            shaderSombra_ = gestorShaders_->obtener("profundidad");
            shaderSombraCubo_ = gestorShaders_->obtener("profundidad_cubo");
        } catch (const std::exception& e) {
            registrarExcepcionDiagnostica("Rendering/MeshRenderer", e,
                                          NivelDiagnostico::Advertencia);
            std::cerr << "[MeshRenderer] Programa de profundidad no disponible: "
                      << e.what() << '\n';
            shaderSombra_.reset();
            shaderSombraCubo_.reset();
        }
        configurarSamplers();
        aplicarLuces();
        // Los mapas de sombra tambien se suben aqui: el programa puede
        // aparecer despues de que la escena ya tuviera proyectores (el
        // renderer de la escena prepara las sombras antes del primer dibujado).
        aplicarSombras();
    } catch (const std::exception& e) {
        registrarExcepcionDiagnostica("Rendering/MeshRenderer", e,
                                      NivelDiagnostico::Error);
        // Sin shader no hay pipeline: available() queda en false y la pasada
        // dibuja menos, sin objeto que avise uno por uno. El error va al log
        // porque es la causa raiz de una escena vacia.
        std::cerr << "[MeshRenderer] Shader por defecto no disponible: "
                  << e.what() << '\n';
        shader_.reset();
        falloShader_ = true;
    }
    return shader_ != nullptr;
}

void MeshRenderer::clearCache() {
    gpu_.clear();
    revisionesGpu_.clear();
    nivelesGpu_.clear();
    clusteresGpu_.clear();
    clusteresUmbralGpu_.clear();
    gpuTexturas_.clear();
    texturasFallidas_.clear();
    texturasPorMaterial_.clear();
    ++generacionTexturas_;
    mallasSinNormales_.clear();
    cajasLocales_.clear();
    shadersMaterial_.limpiar();
}

void MeshRenderer::limpiarMallas() {
    gpu_.clear();
    revisionesGpu_.clear();
    nivelesGpu_.clear();
    clusteresGpu_.clear();
    clusteresUmbralGpu_.clear();
    mallasSinNormales_.clear();
    cajasLocales_.clear();
    texturasPorMaterial_.clear();
}

void MeshRenderer::descartarMallaGpu(std::uint64_t idInstancia) {
    gpu_.erase(idInstancia);
    revisionesGpu_.erase(idInstancia);
    nivelesGpu_.erase(idInstancia);
    clusteresGpu_.erase(idInstancia);
    clusteresUmbralGpu_.erase(idInstancia);
    mallasSinNormales_.erase(idInstancia);
    cajasLocales_.erase(idInstancia);
}

void MeshRenderer::purgarTexturasExpiradas() {
    for (auto it = gpuTexturas_.begin(); it != gpuTexturas_.end();) {
        if (it->second.ref.expired()) {
            it = gpuTexturas_.erase(it);
        } else {
            ++it;
        }
    }
    texturasFallidas_.clear();
    // Las texturas por material pueden apuntar a texturas GPU recien soltadas.
    ++generacionTexturas_;
    if (textureManager_) versionTexturas_ = textureManager_->version();
}

void MeshRenderer::setLuces(const LightData* luces, int lucesCount,
                            const float* globalAmbient) {
    // El ambiente global puede no venir (el contexto de frame lo deja en
    // null por defecto): leerlo sin comprobar seria desreferenciar un
    // puntero nulo. Sin ambiente se usa el mismo valor por defecto que
    // declara el sistema de luces.
    static const float kAmbientePorDefecto[3] = {0.15f, 0.15f, 0.15f};
    const float* ambiente = globalAmbient ? globalAmbient : kAmbientePorDefecto;
    globalAmbient_[0] = ambiente[0];
    globalAmbient_[1] = ambiente[1];
    globalAmbient_[2] = ambiente[2];

    luces_.clear();
    if (luces && lucesCount > 0)
        luces_.assign(luces, luces + lucesCount);
    // El ambiente de cada luz no se atenua (el shader lo suma sin factor de
    // distancia): se pliega al global, asi ninguna luz lo pierde aunque no
    // entre en la seleccion de un dibujo.
    for (int k = 0; k < 3; ++k) {
        ambienteTotal_[k] = globalAmbient_[k];
        for (const LightData& l : luces_) ambienteTotal_[k] += l.ambient[k];
    }

    if (shader_) aplicarLuces();
}

void MeshRenderer::aplicarLuces() {
    // Los seters de ShaderProgram no hacen glUseProgram: sin este use() los
    // uniforms de luz se descartarian (no hay programa activo al venir desde
    // setLuces/prepararLucesFrame antes de dibujar).
    if (!shader_) return;
    shader_->use();
    subirLuces(*shader_);
    lucesMalla_.cantidad = -1;
}

void MeshRenderer::aplicarEntorno(ShaderProgram& programa) {
    programa.use();
    subirLuces(programa);
    Rendering::UniformsSombras::configurarSamplers(programa);
    Rendering::UniformsSombras::subir(programa, sombras_);
    programa.setInt("uFogEnabled", nieblaActiva_ ? 1 : 0);
    programa.setVec3("uFogColor",
                     glm::vec3(nieblaColor_[0], nieblaColor_[1], nieblaColor_[2]));
    programa.setFloat("uFogStart", nieblaInicio_);
    programa.setFloat("uFogEnd", nieblaFin_);
    if (backend_) Rendering::UniformsSombras::enlazarTexturas(*backend_, sombras_);
}

void MeshRenderer::subirLuces(ShaderProgram& programa) const {
    programa.setVec3("uGlobalAmbient",
                     glm::vec3(ambienteTotal_[0], ambienteTotal_[1], ambienteTotal_[2]));
    // Con mas luces de las que entran, cada dibujo sube las suyas
    // (aplicarLucesPara); hasta entonces el programa no ilumina con ninguna.
    if (lucesPorDibujo()) {
        programa.setInt("uLightCount", 0);
        return;
    }
    int indices[LightSystem::kMaxLights];
    const int count = static_cast<int>(luces_.size());
    for (int i = 0; i < count; ++i) indices[i] = i;
    subirSlotsLuces(programa, indices, count);
}

void MeshRenderer::setSombras(const Rendering::ProyectorSombra* proyectores,
                              int cantidad) {
    sombras_.clear();
    if (proyectores && cantidad > 0) {
        for (int i = 0; i < cantidad; ++i) {
            const Rendering::ProyectorSombra& proyector = proyectores[i];
            // Un proyector sin mapa (el backend no pudo crearlo) no sombrea:
            // dejarlo en la lista haria que el shader consultara una unidad de
            // textura sin mapa, con lo que la sombra saldria de otra escena.
            if (proyector.textura == Rendering::Backend::kInvalidHandle) continue;
            sombras_.push_back(proyector);
        }
    }

    if (shader_) aplicarSombras();
}

void MeshRenderer::configurarSamplers(ShaderProgram* programa) {
    ShaderProgram* destino = programa ? programa : shader_.get();
    if (!destino) return;
    destino->use();

    // 1. Texturas 2D del material (unidades 0..3)
    destino->setInt("uDiffuseTex", kUnidadTexturaDifusa);
    destino->setInt("uSpecularTex", kUnidadTexturaEspecular);
    destino->setInt("uEmissionTex", kUnidadTexturaEmision);
    destino->setInt("uNormalTex", kUnidadTexturaNormal);

    // Mapas de sombra (unidades 4..11).
    Rendering::UniformsSombras::configurarSamplers(*destino);
}

void MeshRenderer::aplicarSombras() {
    if (!shader_) return;
    Rendering::UniformsSombras::subir(*shader_, sombras_);
    // subir apunta cada sombra al indice global de su luz: el proximo dibujo
    // vuelve a subir su seleccion para apuntarlas a sus slots.
    lucesMalla_.cantidad = -1;
}

void MeshRenderer::aplicarMaterial(GameObject* objeto, const IMaterial* material,
                                   ShaderProgram* programa) {
    ShaderProgram* destino = programa ? programa : shader_.get();
    if (!destino) return;
    if (material) {
        const float* uvS = material->getUvScale();
        const float* uvO = material->getUvOffset();
        const float uvTransform[4] = {uvS[0], uvS[1], uvO[0], uvO[1]};
        const auto modo = material->modoTransparencia();
        destino->setVec4("uMaterialAmbient", material->getAmbient());
        destino->setVec4("uMaterialDiffuse", material->getDiffuse());
        destino->setVec4("uMaterialSpecular", material->getSpecular());
        destino->setVec4("uMaterialEmission", material->getEmission());
        destino->setFloat("uMaterialShininess", material->getShininess());
        destino->setVec4("uMaterialUvTransform", uvTransform);
        destino->setInt("uUseTextureAlpha",
                        modo != IMaterial::ModoTransparencia::Opaco ? 1 : 0);
        destino->setFloat("uAlphaCutoff",
                          modo == IMaterial::ModoTransparencia::RecorteAlfa
                              ? material->umbralRecorteAlfa()
                              : 0.0f);
        return;
    }

    const float uvIdentidad[4] = {1.f, 1.f, 0.f, 0.f};
    if (objeto) {
        if (Color* color = objeto->getComponent<Color>()) {
            // El pipeline inmediato solo seteaba GL_DIFFUSE al color; el resto
            // quedaba con el default GL (ambiente gris tenue, sin especular).
            const float* c = color->getColor();
            const float ambient[4] = {0.2f, 0.2f, 0.2f, 1.f};
            const float specular[4] = {0.f, 0.f, 0.f, 1.f};
            const float emission[4] = {0.f, 0.f, 0.f, 1.f};
            destino->setVec4("uMaterialAmbient", ambient);
            destino->setVec4("uMaterialDiffuse", c);
            destino->setVec4("uMaterialSpecular", specular);
            destino->setVec4("uMaterialEmission", emission);
            destino->setFloat("uMaterialShininess", 0.f);
            destino->setVec4("uMaterialUvTransform", uvIdentidad);
            destino->setInt("uUseTextureAlpha", 0);
            destino->setFloat("uAlphaCutoff", 0.0f);
            return;
        }
    }

    // Sin material ni color: defaults del componente Material.
    const Material defaults;
    destino->setVec4("uMaterialAmbient", defaults.getAmbient());
    destino->setVec4("uMaterialDiffuse", defaults.getDiffuse());
    destino->setVec4("uMaterialSpecular", defaults.getSpecular());
    destino->setVec4("uMaterialEmission", defaults.getEmission());
    destino->setFloat("uMaterialShininess", defaults.getShininess());
    destino->setVec4("uMaterialUvTransform", uvIdentidad);
    destino->setInt("uUseTextureAlpha", 0);
    destino->setFloat("uAlphaCutoff", 0.0f);
}

TextureGL* MeshRenderer::texturaGpu(const std::string& path) {
    if (path.empty() || !textureManager_) return nullptr;
    if (textureManager_->version() != versionTexturas_) {
        purgarTexturasExpiradas();
    }
    if (texturasFallidas_.count(path) != 0) return nullptr;
    try {
        std::shared_ptr<const Image> image = textureManager_->getTexture(path);
        const std::uint64_t idImg = image->idInstancia;
        auto it = gpuTexturas_.find(idImg);
        if (it == gpuTexturas_.end()) {
            if (!backend_) return nullptr;
            auto gpu = std::make_unique<TextureGL>(*backend_);
            gpu->upload(*image, Rendering::Backend::TextureFilter::Linear, false,
                        true);
            it = gpuTexturas_.emplace(idImg, TexturaCache{std::move(gpu), image}).first;
        }
        return it->second.tex.get();
    } catch (const std::exception& e) {
        texturasFallidas_.insert(path); // no reintentar por frame
        registrarExcepcionDiagnostica("Rendering/MeshRenderer", e,
                                      NivelDiagnostico::Advertencia);
        std::cerr << "[MeshRenderer] Textura '" << path << "': " << e.what()
                  << '\n';
        return nullptr;
    }
}

bool MeshRenderer::enlazarSlotTextura(const std::string& path, int unit,
                                      const char* samplerUniform,
                                      ShaderProgram* programa) {
    ShaderProgram* destino = programa ? programa : shader_.get();
    if (!destino) return false;
    TextureGL* textura = texturaGpu(path);
    if (!textura) return false;
    textura->bindUnit(unit);
    destino->setInt(samplerUniform, unit);
    return true;
}

void MeshRenderer::aplicarTexturas(const IMaterial* material, const Mesh* mesh,
                                   ShaderProgram* programa) {
    ShaderProgram* destino = programa ? programa : shader_.get();
    if (!destino) return;
    // Cada bandera se sube una sola vez por dibujo, con su valor final: 1 si
    // el slot quedo enlazado, 0 si no hay textura (sin texturas, sin UV, sin
    // material o sin el marco tangente que pide el normal map).
    const bool conTexturas = textureManager_ && mesh && mesh->hasUvs() && material;

    // Un material con revision guarda la textura GPU de cada slot: el dibujo
    // siguiente con el mismo contenido no vuelve a resolver las rutas. Un
    // cambio de version del TextureManager purga antes de mirar la cache.
    TexturasMaterial* cache = nullptr;
    if (conTexturas && material->revision() != 0) {
        if (textureManager_->version() != versionTexturas_) purgarTexturasExpiradas();
        // Acota las entradas de materiales que ya no se dibujan.
        if (texturasPorMaterial_.size() > 4096) texturasPorMaterial_.clear();
        TexturasMaterial& entrada = texturasPorMaterial_[material];
        if (entrada.revision != material->revision() ||
            entrada.generacion != generacionTexturas_) {
            entrada = TexturasMaterial{};
            entrada.revision = material->revision();
            entrada.generacion = generacionTexturas_;
        }
        cache = &entrada;
    }
    auto enlazar = [&](int slot, const std::string& path, int unidad,
                       const char* sampler) -> bool {
        if (!cache) return enlazarSlotTextura(path, unidad, sampler, destino);
        if (!cache->resuelta[slot]) {
            cache->textura[slot] = texturaGpu(path);
            cache->resuelta[slot] = true;
        }
        TextureGL* textura = cache->textura[slot];
        if (!textura) return false;
        textura->bindUnit(unidad);
        destino->setInt(sampler, unidad);
        return true;
    };

    destino->setInt("uUseTexture",
                    conTexturas && enlazar(0, material->getDiffuseMapPath(),
                                           kUnidadTexturaDifusa, "uDiffuseTex")
                        ? 1
                        : 0);
    destino->setInt("uUseSpecularMap",
                    conTexturas && enlazar(1, material->getSpecularMapPath(),
                                           kUnidadTexturaEspecular, "uSpecularTex")
                        ? 1
                        : 0);
    destino->setInt("uUseEmissionMap",
                    conTexturas && enlazar(2, material->getEmissionMapPath(),
                                           kUnidadTexturaEmision, "uEmissionTex")
                        ? 1
                        : 0);
    // El normal map ademas exige el marco tangente de la malla.
    destino->setInt("uUseNormalMap",
                    conTexturas && mesh->hasTangents() &&
                            enlazar(3, material->getNormalMapPath(), kUnidadTexturaNormal,
                                    "uNormalTex")
                        ? 1
                        : 0);
}
