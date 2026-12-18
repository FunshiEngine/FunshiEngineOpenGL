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
    GameObject* camaraOjo =
        usandoCamaraJuego ? activeCameraObject : getViewportCameraObject();
    if (!camara) return;

    if (!ImGui::GetCurrentContext()) return;
    ImGuiIO& io = ImGui::GetIO();
    const int fbW = static_cast<int>(io.DisplaySize.x);
    const int fbH = static_cast<int>(io.DisplaySize.y);
    if (fbW <= 0 || fbH <= 0) return;

    // Luces CPU de la pasada (misma semantica que GL_LIGHT0..7): la escena
    // recoge y el SceneRenderer las aplica al backend y a los uniforms.
    LightData luces[LightSystem::kMaxLights];
    // Dueno de cada luz, en el mismo orden que las luces: lo necesita el pase
    // de sombras para leer los ajustes que tiene adjuntos la luz.
    GameObject* duenosLuces[LightSystem::kMaxLights] = {};
    int numLuces = 0;
    lightSystem.collectLights(getGameObjectsScene(), luces, numLuces,
                              duenosLuces);

    SceneRenderer::FrameContext ctx;
    ctx.gameObjects = getGameObjectsScene();
    ctx.apariencia = &apariencia;
    ctx.deltaTime = deltaTime;
    // Ayudas del editor segun la barra de la vista de escena (en Juego no hay
    // ninguna): Gizmos apaga los marcadores, la guia de eje y las flechas.
    const AyudasVistaEscena ayudas = resolverAyudasVistaEscena(
        opcionesVistaEscena_, modoJuego, backend_.supportsWireframe());
    ctx.mostrarVisualesDepuracion = ayudas.gizmos;
    ctx.mostrarGrilla = ayudas.grilla && !vistaPreviaEscenaCompleta;
    ctx.modoMalla = ayudas.malla;
    ctx.selectedObject = objetoSeleccionado;
    ctx.lights = luces;
    ctx.lightCount = numLuces;
    ctx.lightOwners = duenosLuces;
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
    ctx.camaraJuego = activeCameraObject;
    ctx.vistaEditor = managerGUI != nullptr && !modoJuego;

    // Audio 3D: el listener vive en la camara del viewport actual.
    if (audioEngine && camaraOjo) {
        if (Transform* t = camaraOjo->getGlobalTransform()) {
            const float* p = t->getTranslatef();
            audioEngine->setListenerPosition(p[0], p[1], p[2]);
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
        herramienta.procesar(camara, seleccionado, sceneRegistry.get(),
                             editorController->getGestorComandos(), vista);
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
                getGameObjectsScene(), activeCameraObject);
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
            ImGui::GetBackgroundDrawList()->AddImage(
                tex,
                ImVec2(rectTransicion.x, rectTransicion.y),
                ImVec2(rectTransicion.x + rectTransicion.w,
                       rectTransicion.y + rectTransicion.h),
                ImVec2(0.0f, 1.0f), ImVec2(1.0f, 0.0f));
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
    else
        overlayInterfaces_.descargarHud();
    // El HUD nativo (widgets del motor) se dibuja encima de todo: es la
    // interfaz del juego y no depende de la GUI del editor.
    pintarInterfazNativa();
    if (!modoJuego && editorController && !pintandoTiles) {
        ImDrawList* dibujo = usarPanelSceneView ? sceneViewDrawList_
                                                : ImGui::GetBackgroundDrawList();
        GameObject* seleccionado = editorController->getSelectedObject();
        const VistaEscena vista = vistaEscenaEditor(usarPanelSceneView);
        const PantallaCanvasEditor pantalla = pantallaCanvasEditor();
        if (HerramientaCanvas::mostrarTodoEnRaiz(
                seleccionado, sceneRegistry ? sceneRegistry->getRoot() : nullptr)) {
            herramientaCanvas_.dibujarEscenaCompleta(
                dibujo, uiRenderer_.get(), getGameObjectsScene(), vista, pantalla);
        } else {
            herramientaCanvas_.dibujar(dibujo, uiRenderer_.get(), seleccionado,
                                       vista, pantalla, getApariencia().acento);
        }
    }

    if (usandoCamaraJuego &&
        !CameraFrameSafety::validarCamara(sceneRegistry.get(),
                                          activeCameraObject, camara)) {
        activeCamera = nullptr;
        activeCameraObject = nullptr;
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

void GameScene::mostrarMensaje(const std::string& mensaje) {
    if (!managerGUI) return;
    if (StatusBarInterface* barra = managerGUI->getStatusBarGUI())
        barra->mostrarMensaje(mensaje);
}

void GameScene::setGizmoOperation(OperacionGizmo operation) {
    if (gizmoController_) gizmoController_->setGizmoOperation(operation);
}

OperacionGizmo GameScene::getGizmoOperation() const {
    if (!gizmoController_) return OperacionGizmo::Trasladar;
    return gizmoController_->getGizmoOperation();
}

bool GameScene::isGizmoGlobal() const noexcept {
    return gizmoController_ && gizmoController_->isGizmoGlobal();
}

void GameScene::setGizmoGlobal(bool global) noexcept {
    if (gizmoController_) gizmoController_->setGizmoGlobal(global);
}

bool GameScene::isGizmoCapturingInput() const {
    return gizmoController_ && gizmoController_->isCapturingInput();
}

bool GameScene::gizmoInUse() const {
    return gizmoController_ && gizmoController_->gizmoInUse();
}

void GameScene::alternarGuiaEje(int eje) {
    if (!editorController) return;
    // Sin objeto seleccionado no hay guia que dibujar: la tecla se ignora en
    // lugar de dejar prendido un estado invisible que el usuario no puede ver
    // ni apagar.
    if (!editorController->getSelectedObject()) {
        editorController->clearGuiaEje();
        return;
    }
    editorController->alternarGuiaEje(eje);
}

int GameScene::getGuiaEje() const noexcept {
    return editorController ? editorController->getGuiaEje() : -1;
}

bool GameScene::hayGuiaEje() const noexcept {
    return editorController && editorController->hayGuiaEje();
}

void GameScene::clearGuiaEje() {
    if (editorController) editorController->clearGuiaEje();
}

void GameScene::toggleEditorInterfaces() {
    menuActivo = !menuActivo;
}

float GameScene::getSensibilidadCamara() const noexcept {
    return sensibilidadCamara;
}

void GameScene::setSensibilidadCamara(float sensibilidad) noexcept {
    if (sensibilidad > 0.0f) sensibilidadCamara = sensibilidad;
}

float GameScene::getSensibilidadMovimientoCamara() const noexcept {
    return sensibilidadMovimientoCamara;
}

void GameScene::setSensibilidadMovimientoCamara(float sensibilidad) noexcept {
    if (sensibilidad > 0.0f) sensibilidadMovimientoCamara = sensibilidad;
}

const Apariencia& GameScene::getApariencia() const noexcept {
    return apariencia;
}

void GameScene::setApariencia(const Apariencia& valor) noexcept {
    apariencia = valor;
}

bool GameScene::getVentanaCamarasAbierta() const noexcept {
    return ventanaCamarasAbierta;
}

void GameScene::setVentanaCamarasAbierta(bool abierta) noexcept {
    ventanaCamarasAbierta = abierta;
}

void GameScene::setMenuActivo(bool activo) noexcept { menuActivo = activo; }

bool GameScene::isEditorActivo() const {
    return menuActivo;
}

ModoViewport GameScene::getModoViewport() const noexcept {
    return editorController ? editorController->getModoViewport()
                            : ModoViewport::Seleccion;
}

void GameScene::setModoViewport(ModoViewport modo) noexcept {
    if (editorController) editorController->setModoViewport(modo);
}

bool GameScene::viewportPanBloqueado() const noexcept {
    if (isGizmoCapturingInput() || canvasUsaRatonUltimoFrame_) return true;
    if (editorController) {
        if (editorController->getHerramientaTerreno().activa()) return true;
        GameObject* sel = editorController->getSelectedObject();
        if (editorController->getHerramientaTilemap().activa() && sel &&
            sel->getComponent<Tilemap>() != nullptr) {
            return true;
        }
    }
    return false;
}

float GameScene::alphaEditorGUI() const noexcept {
    if (!managerGUI || modoJuego) return 0.0f;
    if (TransicionViewport::enCurso(transicionViewport_)) {
        return 1.0f - TransicionViewport::smoothstep(transicionViewport_);
    }
    return menuActivo ? 1.0f : 0.0f;
}

void GameScene::clearSelection() {
    if (selecteableGUI) selecteableGUI->setReturnableEntity(nullptr);
}

std::vector<GameObject*> GameScene::objetosVisiblesArbol() const {
    std::vector<GameObject*> out;
    if (!sceneRegistry) return out;
    GameObject* raiz = sceneRegistry->getRoot();
    if (selecteableGUI) {
        const auto& visibles = selecteableGUI->arbolObjetos().ordenVisible();
        for (GameObject* obj : visibles) {
            if (obj && obj != raiz && sceneRegistry->contains(obj))
                out.push_back(obj);
        }
        if (!out.empty()) return out;
    }
    auto* lista = sceneRegistry->getGameObjects();
    if (!lista || lista->isEmpty()) return out;
    for (auto* p = lista->first(); p != nullptr;
         p = (p != lista->last()) ? lista->next(p) : nullptr) {
        GameObject* obj = p->getElement();
        if (obj && obj != raiz) out.push_back(obj);
    }
    return out;
}

VistaEscena GameScene::vistaEscenaEditor(bool usarPanelSceneView) const {
    const ImGuiIO& io = ImGui::GetIO();
    VistaEscena vista;
    if (usarPanelSceneView) {
        vista.x = sceneViewX_;
        vista.y = sceneViewY_;
        vista.ancho = sceneViewW_;
        vista.alto = sceneViewH_;
        vista.mouseEncima = sceneViewHovered_;
    } else {
        vista.ancho = io.DisplaySize.x;
        vista.alto = io.DisplaySize.y;
        vista.mouseEncima = !io.WantCaptureMouse;
    }
    return vista;
}

PantallaCanvasEditor GameScene::pantallaCanvasEditor() const {
    PantallaCanvasEditor pantalla;
    if (managerGUI != nullptr && simuladorTelefono_.activo() &&
        simuladorTelefono_.rectPantalla().valida()) {
        const ResolucionMovil res = simuladorTelefono_.resolucionActual();
        const RectPantallaSimulada& rp = simuladorTelefono_.rectPantalla();
        pantalla.fija = true;
        pantalla.x = rp.x;
        pantalla.y = rp.y;
        pantalla.escala = rp.escala;
        pantalla.ancho = static_cast<float>(res.ancho);
        pantalla.alto = static_cast<float>(res.alto);
    }
    return pantalla;
}
