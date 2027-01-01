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
#include "../../Objetos/Componentes/Escena/PropiedadesEscena.h"
#include "../Efectos/EfectosPantalla.h"
#include "../Efectos/PasadaEfectos.h"
#include "../Estadisticas/EstadisticasCuadro.h"
#include "../../Configuracion/ConfigRendimiento.h"
#include "../Efectos/ResolucionEfectos.h"

SceneRenderer::SceneRenderer(Rendering::Backend::IRenderBackend& backend)
    : backend_(backend),
      meshRenderer_(std::make_unique<MeshRenderer>()),
      impostorRenderer_(backend),
      grillaRenderer_(backend),
      pasadaSombras_(backend),
      marcadoresBatch_(backend) {
    pasadaEfectos_ = std::make_unique<Rendering::PasadaEfectos>(backend);
    meshRenderer_->setBackend(backend);
    spriteRenderer_.setBackend(backend);
    tilemapRenderer_.setBackend(backend);
    terrenoRenderer_.setBackend(backend);
    particulasRenderer_.setBackend(&backend);
    canvasRenderer3D_.setBackend(backend);
}

SceneRenderer::~SceneRenderer() = default;

void SceneRenderer::setTextureManager(TextureManager* textureManager) noexcept {
    if (meshRenderer_) meshRenderer_->setTextureManager(textureManager);
    spriteRenderer_.setTextureManager(textureManager);
    tilemapRenderer_.setTextureManager(textureManager);
    terrenoRenderer_.setTextureManager(textureManager);
    particulasRenderer_.setTextureManager(textureManager);
    canvasRenderer3D_.setTextureManager(textureManager);
    if (pasadaEfectos_) pasadaEfectos_->setTextureManager(textureManager);
}

void SceneRenderer::setResolvedorMateriales(
    IResolutorMateriales* resolvedor) noexcept {
    if (meshRenderer_) meshRenderer_->setResolvedorMateriales(resolvedor);
}

void SceneRenderer::setGestorShaders(Rendering::GestorShaders* gestorShaders) noexcept {
    gestorShaders_ = gestorShaders;
    if (pasadaEfectos_) pasadaEfectos_->setGestorShaders(gestorShaders);
    if (meshRenderer_) meshRenderer_->setGestorShaders(gestorShaders);
    impostorRenderer_.setGestorShaders(gestorShaders);
    // El renderer de lineas es un unico para el motor (los gizmos de colision
    // lo usan sin recibirlo por parametro).
    lineRenderer().setGestorShaders(gestorShaders);
    spriteRenderer_.setGestorShaders(gestorShaders);
    tilemapRenderer_.setGestorShaders(gestorShaders);
    terrenoRenderer_.setGestorShaders(gestorShaders);
    particulasRenderer_.setGestorShaders(gestorShaders);
    canvasRenderer3D_.setGestorShaders(gestorShaders);
}

void SceneRenderer::limpiarCachesEscena() {
    lotesPorVista_.limpiar();
    impostorRenderer_.limpiarEscena();
    tilemapRenderer_.limpiarMallas();
    if (meshRenderer_) meshRenderer_->limpiarMallas();
    particulasRenderer_.limpiarEscena();
    canvasRenderer3D_.limpiarEscena();
    terrenoRenderer_.clearCache();
}

void SceneRenderer::purgarTexturasExpiradas() {
    if (meshRenderer_) meshRenderer_->purgarTexturasExpiradas();
}

void SceneRenderer::destruir() {
    lotesPorVista_.limpiar();
    impostorRenderer_.destruir();
    grillaRenderer_.destruir();
    if (pasadaEfectos_) pasadaEfectos_->destruir();
    // Recursos GPU del Skybox cacheados (malla del cubo y textura del cubemap).
    // Se libera aca con el contexto vivo y se vacia la clave, para que si la
    // escena vuelve a dibujar la pasada suba el cubemap de nuevo en lugar de
    // dar por buena una textura ya borrada.
    auto& backend = backend_;
    if (skyboxCubemap_ != Rendering::Backend::kInvalidHandle) {
        backend.destroyTextureCube(skyboxCubemap_);
        skyboxCubemap_ = Rendering::Backend::kInvalidHandle;
    }
    if (skyboxCuboMalla_ != Rendering::Backend::kInvalidHandle) {
        backend.destroyMesh(skyboxCuboMalla_);
        skyboxCuboMalla_ = Rendering::Backend::kInvalidHandle;
    }
    skyboxClave_.clear();
    // Malla, shader y texturas del renderer de sprites (mismo criterio: el
    // contexto GL todavia vive).
    spriteRenderer_.destruir();
    particulasRenderer_.destruir();
    canvasRenderer3D_.destruir();
    // Mallas horneadas por tilemap, su shader y sus texturas de atlas.
    tilemapRenderer_.destruir();
    // Texturas, quadtrees y grilla de los terrenos.
    terrenoRenderer_.clearCache();
    // Libera el shader cacheado por el singleton de lineas con el contexto GL activo.
    lineRenderer().reset();
    // Targets y programas del resaltado de la seleccion.
    resaltadoMascara_.reset();
    resaltadoDistancias_.reset();
    destinoVentana_.reset();
    resaltadoSilueta_.reset();
    resaltadoSilueta2D_.reset();
    resaltadoDistancia_.reset();
    resaltadoBorde_.reset();
    copiaPantalla_.reset();
    resaltadoMallas_.clear();
    resaltadoSprites_.clear();
    resaltadoTilemaps_.clear();
}

// ---------------------------------------------------------------------------
// Pasada principal
// ---------------------------------------------------------------------------

bool SceneRenderer::oclusionPedida() const {
    const auto& d = ConfigRendimiento::actual().dibujado;
    return d.oclusion && backend_.capacidades().lecturaAsincrona;
}

void SceneRenderer::colorFondo(const FrameContext& ctx, float out[3]) {
    if (ctx.fondo) {
        out[0] = ctx.fondo[0];
        out[1] = ctx.fondo[1];
        out[2] = ctx.fondo[2];
        return;
    }
    out[0] = out[1] = out[2] = 0.0f;
    if (ctx.apariencia) AparienciaUtil::fondoEfectivo(*ctx.apariencia, out);
}

void SceneRenderer::render(const FrameContext& ctx, GameObject* activeCameraObject,
                           CameraComponent* camara) {
    if (meshRenderer_ && ctx.deltaTime > 0.0f) {
        meshRenderer_->avanzarTiempo(ctx.deltaTime);
    }
    // Estadisticas: lo que se dibuja hasta salir es de la escena.
    struct PasadaEscena {
        Rendering::CronometroEstadisticas tiempo{Rendering::CronometroEstadisticas::Destino::Dibujo};
        PasadaEscena() { Rendering::Estadisticas::global().abrirPasadaEscena(); }
        ~PasadaEscena() { Rendering::Estadisticas::global().cerrarPasadaEscena(); }
    } pasadaEscena;
    // Sombras: el mapa se calcula una vez por frame y lo usan todas las
    // pasadas (el mapa depende de la luz, no de la camara). Va antes que las
    // vistas previas para que estas tambien vean la sombra.
    prepararSombras(ctx, camara);
    // Los lotes de los Canvas que no se dibujen en este frame se liberan al
    // salir, sea cual sea el camino.
    struct FinFrameCanvas {
        Rendering::CanvasRenderer3D& r;
        ~FinFrameCanvas() { r.finFrame(); }
    } finFrameCanvas{canvasRenderer3D_};

    dibujarViewportsPrevios(ctx);

    // Lo que se resalta (seleccion y sus hijos) no depende de la camara: se
    // junta una vez y lo usa la pasada principal, sea al panel o a la ventana.
    const bool hayResaltado = recogerResaltado(ctx);

    auto& backend = backend_;

    // Efectos de pantalla: los de componente (fijos en una camara o en una
    // zona) y los que prenden los scripts. En la vista del editor solo los de
    // componente que piden previsualizarse. Los fundidos avanzan con el
    // tiempo del frame aunque no haya nada prendido.
    static Rendering::EfectosPantalla sinScripts;
    auto& efectos =
        ctx.vistaEditor ? sinScripts : Rendering::EfectosPantalla::global();
    std::vector<Rendering::EfectoResuelto> efectosComponentes;
    if (pasadaEfectos_) {
        if (!ctx.vistaEditor) efectos.avanzar(ctx.deltaTime);
        pasadaEfectos_->revisarArchivos(efectos);
        efectosComponentes = resolverEfectosComponentes(ctx, activeCameraObject, camara);
    }
    const bool conEfectos =
        pasadaEfectos_ &&
        Rendering::PasadaEfectos::hayQueDibujar(efectos, efectosComponentes);

    // Pass principal: si hay destinoPrincipal (panel "Scene view"), renderiza al FBO
    // con el tamano exacto del panel; si no, dibuja directo al framebuffer principal.
    if (ctx.destinoPrincipal && ctx.destinoAncho > 0 && ctx.destinoAlto > 0 &&
        backend.available()) {
        if (ctx.destinoReservaAncho > 0 && ctx.destinoReservaAlto > 0)
            ctx.destinoPrincipal->resizeReservando(ctx.destinoAncho, ctx.destinoAlto,
                                                   ctx.destinoReservaAncho,
                                                   ctx.destinoReservaAlto);
        else
            ctx.destinoPrincipal->resize(ctx.destinoAncho, ctx.destinoAlto);
        if (ctx.destinoPrincipal->getColorTexture() !=
            Rendering::Backend::kInvalidHandle) {
            // Con efectos la escena va a una imagen aparte y el ultimo efecto
            // escribe en el panel.
            const bool efectosPanel =
                conEfectos &&
                pasadaEfectos_->preparar(ctx.destinoAncho, ctx.destinoAlto);
            if (!efectosPanel) ctx.destinoPrincipal->bind();
            backend.setViewport(0, 0, ctx.destinoAncho, ctx.destinoAlto);
            float fondoPanel[3] = {0.f, 0.f, 0.f};
            colorFondo(ctx, fondoPanel);
            backend.clearScreen(fondoPanel);

            float view[16], projection[16];
            camara->getViewMatrix(view);
            camara->getProjectionMatrix(
                projection,
                static_cast<float>(ctx.destinoAncho) /
                    static_cast<float>(ctx.destinoAlto),
                radioDifuminado(ctx));

            RenderTarget& imagen =
                efectosPanel ? *pasadaEfectos_->imagenEscena() : *ctx.destinoPrincipal;
            destinoPasada_ = &imagen;
            destinoActual_ = &imagen;
            anchoPasada_ = ctx.destinoAncho;
            altoPasada_ = ctx.destinoAlto;
            dibujarEscena(ctx, view, projection, activeCameraObject,
                          ctx.destinoAncho, ctx.destinoAlto, true);
            destinoPasada_ = nullptr;
            destinoActual_ = nullptr;
            if (hayResaltado)
                dibujarResaltado(ctx, view, projection, imagen, ctx.destinoAncho,
                                 ctx.destinoAlto);
            if (efectosPanel)
                pasadaEfectos_->aplicar(efectos, efectosComponentes,
                                        ctx.destinoPrincipal, ctx.destinoAncho,
                                        ctx.destinoAlto);

            backend.bindDefaultFramebuffer();
            if (ctx.framebufferWidth > 0 && ctx.framebufferHeight > 0) {
                backend.setViewport(0, 0, ctx.framebufferWidth,
                                    ctx.framebufferHeight);
            }
            return;
        }
    }

    // Pass principal: vuelve al framebuffer de la ventana con su viewport.
    backend.bindDefaultFramebuffer();
    if (ctx.framebufferWidth <= 0 || ctx.framebufferHeight <= 0) {
        viewportsCamaras_.clear();
        viewportsObjetos_.clear();
        return;
    }
    backend.setViewport(0, 0, ctx.framebufferWidth, ctx.framebufferHeight);

    // Con resaltado, la escena pasa por un target propio (hace falta leer su
    // profundidad) y despues se copia a la ventana.
    // Con efectos la escena va primero a una imagen aparte (limpia con el
    // fondo de la escena, como hace el llamador con la ventana).
    const bool efectosVentana =
        conEfectos &&
        pasadaEfectos_->preparar(ctx.framebufferWidth, ctx.framebufferHeight);
    if (efectosVentana) {
        float fondoVentana[3] = {0.f, 0.f, 0.f};
        colorFondo(ctx, fondoVentana);
        backend.clearScreen(fondoVentana);
    }

    // Con oclusion la escena tambien pasa por un target propio: hace falta
    // leer su profundidad.
    if (!efectosVentana && (hayResaltado || oclusionPedida()) && backend.available() &&
        dibujarVentanaConResaltado(ctx, activeCameraObject, camara))
        return;

    float view[16], projection[16];
    camara->getViewMatrix(view);
    camara->getProjectionMatrix(
        projection,
        static_cast<float>(ctx.framebufferWidth) /
            static_cast<float>(ctx.framebufferHeight),
        radioDifuminado(ctx));

    if (efectosVentana) {
        destinoPasada_ = pasadaEfectos_->imagenEscena();
        destinoActual_ = destinoPasada_;
        anchoPasada_ = ctx.framebufferWidth;
        altoPasada_ = ctx.framebufferHeight;
    } else {
        destinoActual_ = nullptr;
    }
    dibujarEscena(ctx, view, projection, activeCameraObject, ctx.framebufferWidth,
                  ctx.framebufferHeight, true);
    destinoPasada_ = nullptr;
    destinoActual_ = nullptr;
    if (efectosVentana) {
        if (hayResaltado)
            dibujarResaltado(ctx, view, projection, *pasadaEfectos_->imagenEscena(),
                             ctx.framebufferWidth, ctx.framebufferHeight);
        pasadaEfectos_->aplicar(efectos, efectosComponentes, nullptr,
                                ctx.framebufferWidth, ctx.framebufferHeight);
    }
}

// ---------------------------------------------------------------------------
// Dibujo de la escena (grilla + luces + objetos) desde una vista/proyeccion.
// ---------------------------------------------------------------------------

void SceneRenderer::dibujarEscena(const FrameContext& ctx,
                                  const float view[16],
                                  const float projection[16],
                                  GameObject* camaraOjo, int viewportAncho,
                                  int viewportAlto, bool esPasadaPrincipal) {
    auto& backend = backend_;

    // Estado de la pasada de lineas: el shader de lineas grosses necesita las
    // matrices de la camara y el tamano del viewport para pasar el ancho de
    // pixeles a NDC. Se fija aca porque TODA pasada (principal y vistas previas)
    // entra por esta funcion.
    lineRenderer().setVista(view, projection);
    lineRenderer().setViewport(viewportAncho, viewportAlto);
    const Difuminado horizonte =
        Difuminado::desdeRadio(radioDifuminado(ctx), 1);
    if (ctx.modo2D) {
        // En 2D la vista es ortografica y mira el plano XY de frente: no hay
        // horizonte de piso que difuminar. Se fija el rango completo para que
        // la grilla/lineas no se apaguen por distancia.
        lineRenderer().setHorizonteVisual(0.0f, 1.0e9f);
    } else {
        lineRenderer().setHorizonteVisual(horizonte.inicio, horizonte.fin);
    }

    // Posicion de la camara en el mundo a partir de su matriz de vista:
    // view = [R | t] (column-major), ojo = -(R^T * t). La usa la grilla para
    // extender el plano hasta el horizonte y difuminarlo por distancia.
    float camaraMundo[3];
    camaraMundo[0] =
        -(view[0] * view[12] + view[1] * view[13] + view[2] * view[14]);
    camaraMundo[1] =
        -(view[4] * view[12] + view[5] * view[13] + view[6] * view[14]);
    camaraMundo[2] =
        -(view[8] * view[12] + view[9] * view[13] + view[10] * view[14]);

    // Cielo degradado: primera pasada, con depth test on + depth mask off para
    // que quede "detras" de todo sin escribir en el z-buffer. Recibe la
    // posicion de camara en el mundo (ya calculada arriba) porque el color del
    // cielo sale de la direccion de vista, no de la posicion del pixel. En 2D
    // se omite: el fondo del plano de juego es el color de limpieza.
    if (!ctx.modo2D) dibujarCielo(ctx, view, projection, camaraMundo);

    // La grilla se dibuja como una pasada independiente del renderer de
    // modelos: no depende de Modelos3D ni del recorrido normal de las
    // entidades.
    dibujarGrillaEditor(ctx, camaraMundo, projection);
    if (meshRenderer_) {
        if (ctx.modo2D) {
            meshRenderer_->setHorizonteVisual(0.0f, 1.0e9f);
            meshRenderer_->setNiebla(false, nullptr, 0.0f, 1.0f);
        } else {
            meshRenderer_->setHorizonteVisual(horizonte.inicio, horizonte.fin);
            bool nieblaActiva = false;
            float colorNiebla[3] = {0.78f, 0.72f, 0.60f};
            float inicioNiebla = 22.0f;
            float finNiebla = 95.0f;
            if (const PropiedadesEscena* props = ctx.propiedadesEscena) {
                nieblaActiva = props->nieblaActiva();
                colorNiebla[0] = props->nieblaColor()[0];
                colorNiebla[1] = props->nieblaColor()[1];
                colorNiebla[2] = props->nieblaColor()[2];
                inicioNiebla = props->nieblaInicio();
                finNiebla = props->nieblaFin();
            } else if (ctx.gameObjects && !ctx.gameObjects->isEmpty()) {
                Position<GameObject*>* pos = ctx.gameObjects->first();
                while (pos && pos->getElement()) {
                    Skybox* sb = pos->getElement()->getComponent<Skybox>();
                    if (sb && sb->getVisible()) {
                        nieblaActiva = sb->getFogEnabled();
                        const float* fc = sb->getFogColor();
                        colorNiebla[0] = fc[0];
                        colorNiebla[1] = fc[1];
                        colorNiebla[2] = fc[2];
                        inicioNiebla = sb->getFogStart();
                        finNiebla = sb->getFogEnd();
                        break;
                    }
                    pos = (pos != ctx.gameObjects->last())
                              ? ctx.gameObjects->next(pos)
                              : nullptr;
                }
            }
            meshRenderer_->setNiebla(nieblaActiva, colorNiebla, inicioNiebla,
                                     finNiebla);
        }
    }

    // Luces de la pasada: van como uniforms del shader (MeshRenderer), que es
    // la unica via de iluminacion que queda.
    prepararLucesFrame(ctx);

    // Vista "Malla": objetos, terrenos, tilemaps y sprites con solo sus
    // aristas. El cielo y la grilla ya se dibujaron y las particulas y la
    // guia de eje quedan como siempre.
    const bool enMalla = esPasadaPrincipal && ctx.modoMalla;
    wireframePasada_ = enMalla;
    if (enMalla) backend.setWireframeEnabled(true);

    // Cada vista tiene su cache de lotes estaticos: la principal y la vista
    // previa de cada camara (identificada por el objeto de la camara).
    lotesPasada_ = &lotesPorVista_.vista(esPasadaPrincipal ? nullptr : camaraOjo);
    dibujarGameObjectsConOjo(ctx, camaraOjo, view, projection, viewportAncho, viewportAlto);
    lotesPasada_ = nullptr;

    // Terrenos: opacos, con el entorno de luces que acaba de usar la pasada
    // de objetos.
    if (!ctx.modo2D) dibujarTerrenos(ctx, view, projection);

    // Tilemaps 2D: fondo del plano de juego; van antes que los sprites para
    // que estos queden por encima.
    dibujarTilemaps(ctx, view, projection);

    // Sprites 2D: despues de las mallas (que ya escribieron profundidad) y
    // antes de la guia de eje, para que la recta del editor quede por encima.
    dibujarSprites(ctx, view, projection);
    if (enMalla) backend.setWireframeEnabled(false);
    wireframePasada_ = false;

    // Particululas: despues de los sprites, para que el humo y las chispas
    // queden por encima del plano de juego.
    dibujarParticulas(ctx, view, projection);

    // Canvas en modo Camara y Mundo: despues de todo lo opaco y lo
    // transparente de la escena, para mezclarse encima de lo que tapan.
    dibujarCanvas3D(ctx, view, projection, camaraOjo, viewportAncho,
                    viewportAlto, esPasadaPrincipal);

    // Guia de eje: despues de los objetos para que la recta se vea por encima
    // de la malla, y solo en la pasada principal.
    if (esPasadaPrincipal) dibujarGuiaEje(ctx, camaraMundo);

    ShaderProgram::unbind(backend);
}
