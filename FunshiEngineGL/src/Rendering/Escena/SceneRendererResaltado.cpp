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
#include "SceneRendererDetalle.h"

#include "ProyeccionCamara.h"
#include "ResaltadoSeleccion.h"
#include "../../Objetos/Componentes/Efectos/AnimadorEsqueletico.h"

// Resaltado del objeto seleccionado en la vista de escena (ver
// ResaltadoSeleccion.h y ShaderResaltado.h).

namespace {

// true si "objeto" es "seleccionado" o cuelga de el en la jerarquia: al
// seleccionar un padre se resaltan tambien sus hijos.
bool esParteDeLaSeleccion(GameObject* objeto, GameObject* seleccionado) {
    const Entity* buscado = seleccionado;
    const Entity* actual = objeto;
    // Tope de profundidad: una jerarquia rota (un ciclo) no puede colgar la
    // pasada.
    for (int nivel = 0; actual && nivel < 1024; ++nivel) {
        if (actual == buscado) return true;
        actual = actual->getParentEntity();
    }
    return false;
}

}  // namespace

bool SceneRenderer::recogerResaltado(const FrameContext& ctx) {
    resaltadoMallas_.clear();
    resaltadoSprites_.clear();
    resaltadoTilemaps_.clear();
    GameObject* seleccionado = ctx.selectedObject;
    if (!seleccionado || !ctx.mostrarVisualesDepuracion || resaltadoFallado_)
        return false;
    if (!ctx.gameObjects || ctx.gameObjects->isEmpty()) return false;

    Position<GameObject*>* pos = ctx.gameObjects->first();
    while (pos && pos->getElement()) {
        GameObject* objeto = pos->getElement();
        pos = (pos != ctx.gameObjects->last()) ? ctx.gameObjects->next(pos) : nullptr;
        if (!objeto->estaActivoEnJerarquia()) continue;
        if (!esParteDeLaSeleccion(objeto, seleccionado)) continue;

        // Mallas: la misma malla y la misma matriz que el dibujo normal.
        if (objeto->getComponent<Model>() && ctx.assetManager) {
            const DibujoModelo dibujo = resolverDibujoModelo(objeto, *ctx.assetManager);
            if (dibujo.valido && dibujo.malla && !dibujo.malla->isEmpty()) {
                MallaResaltada malla;
                malla.malla = dibujo.malla;
                std::copy(dibujo.modelo, dibujo.modelo + 16, malla.modelo);
                if (const auto* anim = objeto->getComponent<AnimadorEsqueletico>();
                    anim && anim->tienePoseValida()) {
                    malla.huesos = anim->matricesHuesos().data();
                    malla.cantidadHuesos =
                        static_cast<int>(anim->matricesHuesos().size());
                }
                resaltadoMallas_.push_back(malla);
            }
        }

        // Sprites 2D.
        if (SpriteRenderer* sprite = objeto->getComponent<SpriteRenderer>()) {
            if (Transform* transform = objeto->getGlobalTransform()) {
                SpriteResaltado entrada;
                entrada.sprite = sprite;
                buildMatrixFromTransform(transform, entrada.modelo);
                resaltadoSprites_.push_back(entrada);
            }
        }

        // Tilemaps 2D: la malla horneada entera.
        Tilemap* tilemap = objeto->getComponent<Tilemap>();
        if (tilemap && !tilemap->mallaHorneada().isEmpty()) {
            if (Transform* transform = objeto->getGlobalTransform()) {
                TilemapResaltado entrada;
                entrada.tilemap = tilemap;
                buildMatrixFromTransform(transform, entrada.modelo);
                entrada.ruta = tilemap->rutaImagenTileset();
                resaltadoTilemaps_.push_back(std::move(entrada));
            }
        }
    }
    return !resaltadoMallas_.empty() || !resaltadoSprites_.empty() ||
           !resaltadoTilemaps_.empty();
}

void SceneRenderer::dibujarResaltado(const FrameContext& ctx, const float view[16],
                                     const float projection[16], RenderTarget& destino,
                                     int ancho, int alto) {
    if (resaltadoMallas_.empty() && resaltadoSprites_.empty() &&
        resaltadoTilemaps_.empty())
        return;
    if (ancho <= 0 || alto <= 0 || !gestorShaders_ || resaltadoFallado_) return;
    auto& backend = backend_;

    if (!resaltadoSilueta_) {
        try {
            resaltadoSilueta_ = gestorShaders_->obtener("resaltado_silueta");
            resaltadoSilueta2D_ = gestorShaders_->obtener("resaltado_silueta2d");
            resaltadoDistancia_ = gestorShaders_->obtener("resaltado_distancia");
            resaltadoBorde_ = gestorShaders_->obtener("resaltado_borde");
        } catch (const std::exception& e) {
            // Un shader embebido que no compila no va a compilar en el frame
            // siguiente: se marca y la escena se sigue viendo sin resaltado.
            registrarExcepcionDiagnostica("Rendering/SceneRenderer", e,
                                          NivelDiagnostico::Error);
            std::cerr << "[Resaltado] Shader no disponible: " << e.what() << '\n';
            resaltadoFallado_ = true;
            resaltadoSilueta_.reset();
            resaltadoSilueta2D_.reset();
            resaltadoDistancia_.reset();
            resaltadoBorde_.reset();
            return;
        }
    }

    if (!resaltadoMascara_) resaltadoMascara_ = std::make_unique<RenderTarget>(backend);
    if (!resaltadoDistancias_)
        resaltadoDistancias_ = std::make_unique<RenderTarget>(backend);
    resaltadoMascara_->resize(ancho, alto);
    resaltadoDistancias_->resize(ancho, alto);
    if (resaltadoMascara_->getColorTexture() == Rendering::Backend::kInvalidHandle ||
        resaltadoDistancias_->getColorTexture() == Rendering::Backend::kInvalidHandle)
        return;

    const ResaltadoSeleccion::Parametros p =
        ResaltadoSeleccion::resolver(ctx.apariencia, ctx.escalaInterfaz);
    const Rendering::Backend::Handle profundidadEscena = destino.getDepthTexture();
    const bool hayProfundidad = profundidadEscena != Rendering::Backend::kInvalidHandle;
    const bool ortografica = ProyeccionCamara::esOrtografica(projection);
    const float negro[3] = {0.f, 0.f, 0.f};

    // 1. Silueta en la mascara: con su propia profundidad, para que cada pixel
    // quede con la superficie del objeto mas cercana a la camara.
    resaltadoMascara_->bind();
    backend.setViewport(0, 0, ancho, alto);
    backend.setBlendEnabled(false);
    backend.setDepthTestEnabled(true);
    backend.setDepthMask(true);
    backend.setDepthFunc(Rendering::Backend::kDepthFuncLess);
    backend.clearScreen(negro);
    backend.bindTexture2D(profundidadEscena, 1);
    for (ShaderProgram* programa : {resaltadoSilueta_.get(), resaltadoSilueta2D_.get()}) {
        programa->use();
        programa->setInt("uProfundidadEscena", 1);
        programa->setInt("uHayProfundidad", hayProfundidad ? 1 : 0);
        programa->setFloat("uProyeccion10", projection[10]);
        programa->setFloat("uProyeccion14", projection[14]);
        programa->setInt("uOrtografica", ortografica ? 1 : 0);
    }
    if (meshRenderer_ && !resaltadoMallas_.empty()) {
        const glm::mat4 vistaProyeccion =
            glm::make_mat4(projection) * glm::make_mat4(view);
        for (const MallaResaltada& m : resaltadoMallas_)
            meshRenderer_->intentarRenderSilueta(m.malla, m.modelo, vistaProyeccion,
                                                 *resaltadoSilueta_, m.huesos,
                                                 m.cantidadHuesos);
    }
    for (const SpriteResaltado& s : resaltadoSprites_) {
        const std::string& ruta = s.sprite->getRutaTextura();
        Rendering::SpriteDraw draw;
        draw.model = s.modelo;
        draw.view = view;
        draw.projection = projection;
        draw.rutaTextura = ruta.empty() ? nullptr : ruta.c_str();
        draw.tint = s.sprite->getTint();
        draw.tamano = s.sprite->getTamano();
        const float* uv = s.sprite->getUvRect();
        const float uvVolteado[4] = {uv[2], uv[1], uv[0], uv[3]};
        draw.uvRect = s.sprite->getFlipX() ? uvVolteado : uv;
        draw.filtroCercano = s.sprite->getFiltroCercano();
        spriteRenderer_.dibujarSilueta(draw, *resaltadoSilueta2D_);
    }
    for (const TilemapResaltado& t : resaltadoTilemaps_) {
        Rendering::TilemapDraw draw;
        draw.id = t.tilemap->idInstancia();
        draw.revision = t.tilemap->revision();
        draw.malla = &t.tilemap->mallaHorneada();
        draw.rutaTextura = t.ruta.empty() ? nullptr : t.ruta.c_str();
        draw.model = t.modelo;
        draw.view = view;
        draw.projection = projection;
        tilemapRenderer_.dibujarSilueta(draw, *resaltadoSilueta2D_);
    }
        // La profundidad de la escena ya no se lee: se suelta antes de volver a
    // dibujar en el target que la tiene adjunta.
    backend.bindTexture2D(Rendering::Backend::kInvalidHandle, 1);

    // 2. Distancia horizontal a la mascara.
    resaltadoDistancias_->bind();
    backend.setViewport(0, 0, ancho, alto);
    backend.setDepthTestEnabled(false);
    resaltadoDistancia_->use();
    backend.bindTexture2D(resaltadoMascara_->getColorTexture(), 0);
    resaltadoDistancia_->setInt("uMascara", 0);
    resaltadoDistancia_->setInt("uRadio", p.radio);
    backend.drawFullscreenTriangle();

    // 3. Borde sobre la escena.
    destino.bind();
    backend.setViewport(0, 0, ancho, alto);
    backend.setBlendMode(Rendering::Backend::kBlendModeAlpha);
    backend.setBlendEnabled(true);
    resaltadoBorde_->use();
    backend.bindTexture2D(resaltadoDistancias_->getColorTexture(), 0);
    resaltadoBorde_->setInt("uDistancias", 0);
    resaltadoBorde_->setInt("uRadio", p.radio);
    resaltadoBorde_->setVec3("uColor", glm::vec3(p.color[0], p.color[1], p.color[2]));
    resaltadoBorde_->setFloat("uNucleo", p.nucleo);
    resaltadoBorde_->setFloat("uCaida", p.caida);
    resaltadoBorde_->setFloat("uGrosorOculto", p.grosorOculto);
    resaltadoBorde_->setFloat("uPeriodo", p.periodoPunteado);
    resaltadoBorde_->setFloat("uAlfaOculto", p.alfaOculto);
    backend.drawFullscreenTriangle();

    // Estado base de la pasada (el que deja applyBaseState).
    backend.bindTexture2D(Rendering::Backend::kInvalidHandle, 0);
    backend.setBlendEnabled(false);
    backend.setDepthTestEnabled(true);
    backend.setDepthMask(true);
    ShaderProgram::unbind(backend);
}

bool SceneRenderer::dibujarVentanaConResaltado(const FrameContext& ctx,
                                               GameObject* activeCameraObject,
                                               CameraComponent* camara) {
    auto& backend = backend_;
    const int ancho = ctx.framebufferWidth;
    const int alto = ctx.framebufferHeight;
    if (!gestorShaders_ || ancho <= 0 || alto <= 0) return false;
    if (!copiaPantalla_) {
        try {
            copiaPantalla_ = gestorShaders_->obtener("copia_pantalla");
        } catch (const std::exception& e) {
            registrarExcepcionDiagnostica("Rendering/SceneRenderer", e,
                                          NivelDiagnostico::Error);
            std::cerr << "[Resaltado] Shader de copia no disponible: " << e.what()
                      << '\n';
            resaltadoFallado_ = true;
            return false;
        }
    }
    if (!destinoVentana_) destinoVentana_ = std::make_unique<RenderTarget>(backend);
    destinoVentana_->resize(ancho, alto);
    if (destinoVentana_->getColorTexture() == Rendering::Backend::kInvalidHandle)
        return false;

    destinoVentana_->bind();
    backend.setViewport(0, 0, ancho, alto);
    float fondo[3] = {0.f, 0.f, 0.f};
    colorFondo(ctx, fondo);
    backend.clearScreen(fondo);

    float view[16], projection[16];
    camara->getViewMatrix(view);
    camara->getProjectionMatrix(
        projection, static_cast<float>(ancho) / static_cast<float>(alto),
        radioDifuminado(ctx));
    destinoPasada_ = destinoVentana_.get();
    destinoActual_ = destinoVentana_.get();
    anchoPasada_ = ancho;
    altoPasada_ = alto;
    dibujarEscena(ctx, view, projection, activeCameraObject, ancho, alto, true);
    destinoPasada_ = nullptr;
    destinoActual_ = nullptr;
    dibujarResaltado(ctx, view, projection, *destinoVentana_, ancho, alto);

    // Copia a la ventana: un triangulo a pantalla completa, sin mezcla ni
    // profundidad.
    backend.bindDefaultFramebuffer();
    backend.setViewport(0, 0, ancho, alto);
    backend.setDepthTestEnabled(false);
    backend.setBlendEnabled(false);
    copiaPantalla_->use();
    backend.bindTexture2D(destinoVentana_->getColorTexture(), 0);
    copiaPantalla_->setInt("uColor", 0);
    backend.drawFullscreenTriangle();
    backend.bindTexture2D(Rendering::Backend::kInvalidHandle, 0);
    backend.setDepthTestEnabled(true);
    ShaderProgram::unbind(backend);
    return true;
}
