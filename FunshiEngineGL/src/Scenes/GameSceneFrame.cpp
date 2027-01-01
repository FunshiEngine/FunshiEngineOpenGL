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
#include "GameSceneDetalle.h"
#include "Editor/TransicionViewport.h"
#include "../GUI/Tema/EscalaInterfaz.h"
#include "Juego/Canvas3D.h"
#include "Juego/RecolectorCanvas.h"
#include "../Rendering/Render2D/UIRenderer.h"

bool GameScene::resolverCentroWidgetCanvas(const std::string& nombreWidget,
                                           float& outX, float& outY) {
    if (nombreWidget.empty()) return false;
    auto* objetos = getGameObjectsScene();
    if (!objetos || objetos->isEmpty()) return false;
    const std::vector<GameObject*> canvases =
        Canvas3D::recolectarPantalla(objetos, sceneRegistry.get());
    if (canvases.empty()) return false;

    float ancho = 1280.0f;
    float alto = 720.0f;
    float origenX = 0.0f;
    float origenY = 0.0f;
    float escalaUi = 1.0f;
    if (ImGui::GetCurrentContext()) {
        const ImGuiIO& io = ImGui::GetIO();
        if (io.DisplaySize.x > 1.0f && io.DisplaySize.y > 1.0f) {
            ancho = io.DisplaySize.x;
            alto = io.DisplaySize.y;
        }
    }
    if (managerGUI != nullptr && simuladorTelefono_.activo() &&
        simuladorTelefono_.rectPantalla().valida()) {
        const ResolucionMovil res = simuladorTelefono_.resolucionActual();
        const RectPantallaSimulada& rp = simuladorTelefono_.rectPantalla();
        ancho = static_cast<float>(res.ancho);
        alto = static_cast<float>(res.alto);
        origenX = rp.x;
        origenY = rp.y;
        escalaUi = rp.escala;
    }

    for (auto it = canvases.rbegin(); it != canvases.rend(); ++it) {
        GameObject* cObj = *it;
        if (!cObj) continue;
        const std::vector<RecolectorCanvas::ElementoCanvas> elems =
            RecolectorCanvas::resolver(*cObj, ancho, alto);
        for (const auto& el : elems) {
            if (el.objeto && nombreWidget == el.objeto->inputName) {
                outX = origenX + (el.rect.x + el.rect.ancho * 0.5f) * escalaUi;
                outY = origenY + (el.rect.y + el.rect.alto * 0.5f) * escalaUi;
                return true;
            }
        }
    }
    return false;
}

GameObject* GameScene::pickObject(float mouseX, float mouseY) {
    if (!gizmoController_) return nullptr;
    return gizmoController_->pickObject(mouseX, mouseY, getViewportCamera(),
                                        getGameObjectsScene());
}

void GameScene::gameScene() {
    // Asegura que la escena siempre tenga su camara de juego sembrada.
    getActiveCamera();
    GameObject* objetoSeleccionado =
        editorController ? editorController->getSelectedObject() : nullptr;
    const bool vistaPreviaEscenaCompleta =
        !modoJuego && managerGUI != nullptr &&
        HerramientaCanvas::mostrarTodoEnRaiz(
            objetoSeleccionado,
            sceneRegistry ? sceneRegistry->getRoot() : nullptr);
    const bool usandoCamaraJuego =
        (modoJuego || !managerGUI || vistaPreviaEscenaCompleta);
    CameraComponent* camara =
        usandoCamaraJuego ? getActiveCamera() : getViewportCamera();
    GameObject* camaraActivaObj =
        camaras_ ? camaras_->getActiveCameraObject() : nullptr;
    GameObject* camaraOjo =
        usandoCamaraJuego ? camaraActivaObj : getViewportCameraObject();
    if (!camara) return;

    if (!ImGui::GetCurrentContext()) return;
    ImGuiIO& io = ImGui::GetIO();
    const int fbW = static_cast<int>(io.DisplaySize.x);
    const int fbH = static_cast<int>(io.DisplaySize.y);
    if (fbW <= 0 || fbH <= 0) return;

    // Luces CPU de la pasada: todas las de la escena. Cada dibujo usa las
    // que mas lo alcanzan (hasta LightSystem::kMaxLights).
    // Los vectores son de la escena y conservan su capacidad entre cuadros;
    // collectLights los vacia antes de llenarlos y recorre la vista de luces
    // del registro.
    std::vector<LightData>& luces = lucesCuadro_;
    // Dueno de cada luz, en el mismo orden que las luces: lo necesita el pase
    // de sombras para leer los ajustes que tiene adjuntos la luz.
    std::vector<GameObject*>& duenosLuces = duenosLucesCuadro_;
    // Transforms globales en preorden antes de la pasada de render: la
    // recoleccion de luces y el dibujo los consultan sin subir por los
    // padres mientras ningun Transform cambie.
    sceneRegistry->actualizarTransformsGlobales();
    lightSystem.collectLights(*sceneRegistry, luces, &duenosLuces);
    const int numLuces = static_cast<int>(luces.size());

    SceneRenderer::FrameContext ctx;
    ctx.gameObjects = getGameObjectsScene();
    ctx.registro = sceneRegistry.get();
    ctx.apariencia = &apariencia;
    ctx.deltaTime = (start && !simulacionPausada)
                        ? (deltaTime * MotorScript::obtenerEscalaTiempo())
                        : deltaTime;
    // Ayudas del editor segun la barra de la vista de escena (en Juego no hay
    // ninguna): Gizmos apaga los marcadores, la guia de eje y las flechas.
    const AyudasVistaEscena ayudas = resolverAyudasVistaEscena(
        opcionesVistaEscena_, modoJuego, backend_.supportsWireframe());
    ctx.mostrarVisualesDepuracion = ayudas.gizmos;
    ctx.mostrarGrilla = ayudas.grilla && !vistaPreviaEscenaCompleta;
    ctx.modoMalla = ayudas.malla;
    ctx.selectedObject = objetoSeleccionado;
    // Sin luces se pasan punteros nulos, como un vector recien creado.
    ctx.lights = luces.empty() ? nullptr : luces.data();
    ctx.lightCount = numLuces;
    ctx.lightOwners = duenosLuces.empty() ? nullptr : duenosLuces.data();
    ctx.globalAmbient = lightSystem.getGlobalAmbient();
    ctx.framebufferWidth = fbW;
    ctx.framebufferHeight = fbH;
    ultimoFbH_ = fbH;
    // En el editor con GUI visible, renderiza la escena 3D al FBO del panel "Scene view".
    // En modo juego (Play) o con GUI oculta (E), dibuja a pantalla completa, con
    // una transicion suave entre el rect del panel y toda la ventana.
    const bool quierePanelSceneView =
        (managerGUI != nullptr && menuActivo && !modoJuego);
    const float objetivoTransicion = quierePanelSceneView ? 0.0f : 1.0f;
    const bool puedeTransicionar =
        managerGUI != nullptr && !simuladorTelefono_.activo() &&
        sceneViewW_ > 4.0f && sceneViewH_ > 4.0f;
    if (!transicionViewportInicializada_ || !puedeTransicionar) {
        transicionViewport_ = objetivoTransicion;
        transicionViewportInicializada_ = true;
    } else {
        transicionViewport_ = TransicionViewport::avanzar(
            transicionViewport_, objetivoTransicion, deltaTime);
    }
    const bool transicionandoViewport =
        puedeTransicionar && TransicionViewport::enCurso(transicionViewport_);
    const TransicionViewport::RectViewport rectCompleto{
        0.0f, 0.0f, static_cast<float>(fbW), static_cast<float>(fbH)};
    const TransicionViewport::RectViewport rectPanel{
        sceneViewX_, sceneViewY_, sceneViewW_, sceneViewH_};
    const TransicionViewport::RectViewport rectTransicion =
        transicionandoViewport
            ? TransicionViewport::interpolar(rectPanel, rectCompleto,
                                             transicionViewport_)
            : rectPanel;

    const bool usarPanelSceneView = quierePanelSceneView;
    const bool usarFboSceneView = usarPanelSceneView || transicionandoViewport;
    const bool usarSimuladorTelefonoEnPlay =
        (managerGUI != nullptr && modoJuego && simuladorTelefono_.activo());
    sceneViewActivo_ = usarPanelSceneView;
    if (usarFboSceneView || usarSimuladorTelefonoEnPlay) {
        if (!sceneViewTarget_) {
            sceneViewTarget_ = std::make_unique<RenderTarget>(backend_);
        }
        ctx.destinoPrincipal = sceneViewTarget_.get();
        if (simuladorTelefono_.activo()) {
            const ResolucionMovil res = simuladorTelefono_.resolucionActual();
            ctx.destinoAncho = res.ancho;
            ctx.destinoAlto = res.alto;
        } else if (transicionandoViewport) {
            ctx.destinoAncho = std::max(4, static_cast<int>(rectTransicion.w));
            ctx.destinoAlto = std::max(4, static_cast<int>(rectTransicion.h));
            // El tamano cambia en cada cuadro de la transicion: el objetivo se
            // reserva del tamano de la ventana y se dibuja en un subrectangulo,
            // en lugar de recrearlo en cada cuadro.
            ctx.destinoReservaAncho = fbW;
            ctx.destinoReservaAlto = fbH;
        } else {
            ctx.destinoAncho = (sceneViewW_ > 4.0f) ? static_cast<int>(sceneViewW_) : fbW;
            ctx.destinoAlto = (sceneViewH_ > 4.0f) ? static_cast<int>(sceneViewH_) : fbH;
        }
    } else {
        sceneViewHovered_ = false;
        sceneViewDrawList_ = nullptr;
    }
    // Guia de eje: el estado vive en EditorController y la recta se dibuja con
    // el mismo sistema de referencia que el gizmo. Depuracion conserva el
    // overlay aunque E oculte los paneles; Juego lo omite junto con los demas
    // visuales auxiliares.
    ctx.guiaEje = ayudas.gizmos ? getGuiaEje() : GuiaEje::kSinGuia;
    ctx.guiaCoordenadasGlobales = isGizmoGlobal();
    ctx.assetManager = assetManager.get();
    // Proyecto 2D: la pasada omite el cielo y el difuminado por distancia.
    ctx.modo2D = dimensionProyecto == DimensionProyecto::DosD;
    ctx.sistemaParticulas = &sistemaParticulas;
    ctx.propiedadesEscena = propiedadesEscena();
    float fondo[3];
    colorFondo(fondo);
    ctx.fondo = fondo;
    ctx.camaraJuego = camaraActivaObj;
    ctx.vistaEditor = managerGUI != nullptr && !modoJuego;
    // Las vistas previas de camara solo se muestran en ventanas del editor.
    ctx.hayInterfazEditor = managerGUI != nullptr;
    ctx.escalaInterfaz = EscalaInterfaz::vigente();

    // Audio 3D: el listener vive en la camara del viewport actual.
    hayOjoUltimoCuadro_ = false;
    if (camaraOjo) {
        if (Transform* t = camaraOjo->getGlobalTransform()) {
            const float* p = t->getTranslatef();
            if (audioEngine) {
                audioEngine->setListenerPosition(p[0], p[1], p[2]);
                // Frente y arriba salen de la vista de la camara (filas 3 y 2
                // de la parte de rotacion de la matriz, columna mayor).
                if (auto* cam = camaraOjo->getComponent<CameraComponent>()) {
                    float vista[16];
                    cam->getViewMatrix(vista);
                    const float frente[3] = {-vista[2], -vista[6], -vista[10]};
                    const float arriba[3] = {vista[1], vista[5], vista[9]};
                    audioEngine->setListenerOrientacion(frente, arriba);
                }
            }
            for (int i = 0; i < 3; ++i) ojoUltimoCuadro_[i] = p[i];
            hayOjoUltimoCuadro_ = true;
        }
    }

    // Pasada de la escena (vistas previas + pasada principal + diag) en la
    // capa de Rendering.
    sceneRenderer->render(ctx, camaraOjo, camara);

    // La seleccion y el gizmo son herramientas de Depuracion, independientes
    // de la visibilidad de los paneles y ausentes en Juego.
    // Pintado de tiles en la escena: si la herramienta usa el clic, la escena
    // no selecciona ni mueve el gizmo con el.
    bool pintandoTiles = false;
    // El Canvas seleccionado se edita sobre la vista: el clic que usa no
    // selecciona objetos de la escena.
    bool canvasUsaRaton = false;
    // Un panel desplegado que retiene el foco (p. ej. Tilemap) bloquea el cambio
    // de seleccion por clic mientras siga desplegado.
    const bool focoRetenido = editorController && editorController->tomarFocoRetenido();
    if (gizmoController_) gizmoController_->setCambioSeleccionBloqueado(focoRetenido);
    const bool sceneViewOcultaAntesGui =
        usarPanelSceneView && sceneViewDrawList_ == nullptr;
    if (!modoJuego && editorController && !sceneViewOcultaAntesGui) {
        // Donde se ve la escena: el panel Scene view (con el editor visible)
        // o la ventana entera. Los pinceles llevan el mouse a esa zona.
        const VistaEscena vista = vistaEscenaEditor(usarPanelSceneView);
        HerramientaTilemap& herramienta = editorController->getHerramientaTilemap();
        GameObject* seleccionado = editorController->getSelectedObject();
        ImDrawList* dibujoTilemap =
            usarPanelSceneView ? sceneViewDrawList_ : ImGui::GetBackgroundDrawList();
        herramienta.procesar(camara, seleccionado, sceneRegistry.get(),
                             editorController->getGestorComandos(), vista, dibujoTilemap);
        pintandoTiles = herramienta.activa() && seleccionado &&
                        seleccionado->getComponent<Tilemap>() != nullptr;
        // Pinceles del terreno: igual que los tiles, el clic es del pincel.
        HerramientaTerreno& pincel = editorController->getHerramientaTerreno();
        pincel.procesar(camara, seleccionado, sceneRegistry.get(),
                        editorController->getGestorComandos(),
                        sceneRenderer ? &sceneRenderer->getTerrenoRenderer() : nullptr, vista);
        pintandoTiles = pintandoTiles || pincel.activa();
        if (!pintandoTiles)
            canvasUsaRaton = herramientaCanvas_.procesar(
                *editorController, sceneRegistry.get(), vista, pantallaCanvasEditor());
        // Canvas en modo Camara y Mundo: clic y arrastre sobre su plano. El
        // gizmo, si esta bajo el raton, tiene prioridad.
        if (!pintandoTiles && !canvasUsaRaton && !isGizmoCapturingInput())
            canvasUsaRaton = herramientaCanvas3D_.procesar(
                *editorController, sceneRegistry.get(), vista, camara,
                getGameObjectsScene(), camaraActivaObj);
    } else {
        herramientaCanvas_.reiniciar();
        herramientaCanvas3D_.reiniciar();
    }
    canvasUsaRatonUltimoFrame_ = canvasUsaRaton;
    if ((modoJuego || !editorController) && sceneRenderer) {
        // En Juego no hay pincel: se borra el anillo.
        sceneRenderer->getTerrenoRenderer().setPincel(nullptr, glm::vec3(0.0f), 0.0f,
                                                      glm::vec3(0.0f));
    }
    // La colision de terrenos y tilemaps sigue a sus datos (pinceles, deshacer, CLI).
    if (editorController) {
        editorController->sincronizarTerrenos(getGameObjectsScene());
        editorController->sincronizarTilemaps(getGameObjectsScene());
    }
    if (!modoJuego && gizmoController_ && !pintandoTiles && !sceneViewOcultaAntesGui) {
        gizmoController_->setViewportRect(sceneViewX_, sceneViewY_, sceneViewW_,
                                          sceneViewH_, usarPanelSceneView,
                                          sceneViewHovered_, sceneViewDrawList_);
        const bool enModoPan =
            ModoViewportUtil::esPan(getModoViewport());
        gizmoController_->setCambioSeleccionBloqueado(
            focoRetenido || canvasUsaRaton || enModoPan);
        gizmoController_->procesarSeleccion(io, camara, getGameObjectsScene());
        // En modo Pan, un clic izquierdo sin arrastre (< 6 px) delega aca al
        // soltar el boton para conservar la seleccion por clic.
        if (seleccionClicPendiente_) {
            seleccionClicPendiente_ = false;
            if (!focoRetenido && !canvasUsaRaton) {
                gizmoController_->setCambioSeleccionBloqueado(false);
                gizmoController_->seleccionarEnPosicion(
                    seleccionClicX_, seleccionClicY_, seleccionClicShift_,
                    camara, getGameObjectsScene());
            }
        }
    } else {
        seleccionClicPendiente_ = false;
    }

    /*
     * Navegación libre (sin E y sin objeto seleccionado): el sistema de
     * ventanas y el gizmo no se dibujan, solo la escena 3D.
     */
    if (modoJuego && gizmoController_) {
        gizmoController_->apagar();
    }

    GUI();
    // Durante la transicion suave panel <-> pantalla completa, dibujamos el FBO
    // en el rect interpolado sobre el fondo (bajo los paneles que se desvanecen).
    if (transicionandoViewport && sceneViewTarget_ &&
        sceneViewTarget_->getColorTexture() != Rendering::Backend::kInvalidHandle &&
        rectTransicion.valido()) {
        ImTextureID tex = reinterpret_cast<ImTextureID>(
            backend_.imguiTextureId(sceneViewTarget_->getColorTexture()));
        if (tex != ImTextureID_Invalid) {
            // Solo la parte en uso del objetivo (puede estar reservado mas
            // grande), con la v invertida.
            ImGui::GetBackgroundDrawList()->AddImage(
                tex,
                ImVec2(rectTransicion.x, rectTransicion.y),
                ImVec2(rectTransicion.x + rectTransicion.w,
                       rectTransicion.y + rectTransicion.h),
                ImVec2(0.0f, sceneViewTarget_->getUvMaxV()),
                ImVec2(sceneViewTarget_->getUvMaxU(), 0.0f));
        }
    }
    // Archivos del explorador soltados sobre la escena (viewport): crean el
    // objeto que corresponde a su tipo donde apunta el mouse.
    if (!modoJuego && managerGUI && editorController)
        DropEscena::procesar(*editorController, camara, getGameObjectsScene(),
                             gizmoController_.get(),
                             dimensionProyecto == DimensionProyecto::DosD,
                             usarPanelSceneView, sceneViewHovered_,
                             sceneViewX_, sceneViewY_, sceneViewW_, sceneViewH_);
    // El overlay HUD de las interfaces de juego solo se dibuja en el juego
    // exportado (sin GUI del editor). En el editor, cada interfaz se previsualiza
    // unicamente en la ventana dockable "Vista de interfaz" (pintarVistaInterfaz)
    // para no tapar la GUI del editor con un overlay a pantalla completa.
    if (!managerGUI || modoJuego)
        pintarInterfacesJuego();
    else if (interfazJuego_)
        interfazJuego_->descargarHud();
    // El HUD nativo (widgets del motor) se dibuja encima de todo: es la
    // interfaz del juego y no depende de la GUI del editor.
    pintarInterfazNativa();
    // Pantalla de carga nativa mientras compilan los scripts de la escena nueva
    // (hasta dispararse alCargarEscena), tapando cuadros crudos sin preparar.
    if (start && modoJuego && MotorScript::estadoPantallaCarga().habilitada &&
        (compiladorScripts_.enCurso() || avisoCargaPendiente_)) {
        const auto& pc = MotorScript::estadoPantallaCarga();
        ImDrawList* dl = ImGui::GetForegroundDrawList();
        const ImVec2 pMin(0.0f, 0.0f);
        const ImVec2 pMax(static_cast<float>(fbW), static_cast<float>(fbH));
        const auto ch = [](float v) -> int {
            return static_cast<int>(std::clamp(v, 0.0f, 1.0f) * 255.0f + 0.5f);
        };
        dl->AddRectFilled(pMin, pMax,
                          IM_COL32(ch(pc.colorFondo[0]), ch(pc.colorFondo[1]),
                                   ch(pc.colorFondo[2]), ch(pc.colorFondo[3])));
        if (pc.rutaImagen[0] != '\0' && interfazJuego_ && interfazJuego_->uiRenderer()) {
            const ImTextureID tex = interfazJuego_->uiRenderer()->texturaDe(pc.rutaImagen);
            if (tex != ImTextureID_Invalid) {
                dl->AddImage(ImTextureRef(tex), pMin, pMax,
                             ImVec2(0.0f, 1.0f), ImVec2(1.0f, 0.0f));
            }
        }
        const char* txt = pc.texto[0] != '\0' ? pc.texto : "Cargando...";
        ImFont* font = ImGui::GetFont();
        const float fontSize = 24.0f;
        const ImVec2 sz = font ? font->CalcTextSizeA(fontSize, FLT_MAX, 0.0f, txt)
                               : ImVec2(120.0f, 24.0f);
        const float cx = pMax.x * 0.5f;
        const float cy = pMax.y * 0.5f;
        dl->AddText(font, fontSize, ImVec2(cx - sz.x * 0.5f, cy - sz.y * 0.5f - 18.0f),
                    IM_COL32(238, 242, 248, 255), txt);
        const float barW = std::min(360.0f, pMax.x * 0.45f);
        const float barH = 8.0f;
        const float frac = (compiladorScripts_.cargaTotal() > 0)
                               ? std::clamp(
                                     static_cast<float>(compiladorScripts_.cargaHecha()) /
                                         static_cast<float>(compiladorScripts_.cargaTotal()),
                                     0.0f, 1.0f)
                               : 0.25f;
        dl->AddRectFilled(ImVec2(cx - barW * 0.5f, cy + 12.0f),
                          ImVec2(cx + barW * 0.5f, cy + 12.0f + barH),
                          IM_COL32(45, 52, 64, 230), 4.0f);
        dl->AddRectFilled(ImVec2(cx - barW * 0.5f, cy + 12.0f),
                          ImVec2(cx - barW * 0.5f + barW * frac, cy + 12.0f + barH),
                          IM_COL32(72, 148, 235, 255), 4.0f);
    }
    if (!modoJuego && editorController && !pintandoTiles) {
        ImDrawList* dibujo = usarPanelSceneView ? sceneViewDrawList_
                                                : ImGui::GetBackgroundDrawList();
        GameObject* seleccionado = editorController->getSelectedObject();
        const VistaEscena vista = vistaEscenaEditor(usarPanelSceneView);
        const PantallaCanvasEditor pantalla = pantallaCanvasEditor();
        UIRenderer* rendererUI =
            interfazJuego_ ? interfazJuego_->uiRenderer() : nullptr;
        if (HerramientaCanvas::mostrarTodoEnRaiz(
                seleccionado, sceneRegistry ? sceneRegistry->getRoot() : nullptr)) {
            herramientaCanvas_.dibujarEscenaCompleta(
                dibujo, rendererUI, getGameObjectsScene(), vista, pantalla);
        } else {
            herramientaCanvas_.dibujar(dibujo, rendererUI, seleccionado,
                                       vista, pantalla, getApariencia().acento);
        }
    }

    GameObject* camaraPostGui =
        camaras_ ? camaras_->getActiveCameraObject() : nullptr;
    if (usandoCamaraJuego &&
        !CameraFrameSafety::validarCamara(sceneRegistry.get(),
                                          camaraPostGui, camara)) {
        if (camaras_) camaras_->limpiarCacheCamaraActiva();
        camara = getActiveCamera();
    }
    if (!camara) {
        if (gizmoController_) gizmoController_->apagar();
        return;
    }

    // Los elementos de un Canvas en modo Pantalla se editan con su
    // rectangulo, no con el gizmo 3D.
    // Tampoco los de los Canvas en modo Camara y Mundo (el Canvas de Mundo
    // si: se coloca en la escena con su transformacion).
    GameObject* seleccionCanvas =
        editorController ? editorController->getSelectedObject() : nullptr;
    const bool sinGizmoPorCanvas =
        herramientaCanvas_.activa() ||
        (seleccionCanvas && RecolectorCanvas::sinTransformacion(*seleccionCanvas));
    const bool sceneViewOculta =
        usarPanelSceneView && sceneViewDrawList_ == nullptr;
    // Con Gizmos apagado o con la vista de escena oculta tras otra pestana
    // (p. ej. Editor de texto) no se dibujan ejes ni flechas.
    if (gizmoController_ && (!ayudas.gizmos || sinGizmoPorCanvas || sceneViewOculta))
        gizmoController_->apagar();
    if (ayudas.gizmos && gizmoController_ && !pintandoTiles &&
        !sinGizmoPorCanvas && !sceneViewOculta) {
        gizmoController_->setViewportRect(sceneViewX_, sceneViewY_, sceneViewW_,
                                          sceneViewH_, usarPanelSceneView,
                                          sceneViewHovered_, sceneViewDrawList_);
        gizmoController_->dibujarYRastrear(
            io, camara, getDimensionProyecto() == DimensionProyecto::DosD);
    }
}
