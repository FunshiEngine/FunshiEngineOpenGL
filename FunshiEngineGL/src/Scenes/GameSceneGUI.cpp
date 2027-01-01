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
#include "../GUI/Estadisticas/OverlayEstadisticas.h"
#include "Editor/MenuContextualViewportGUI.h"
#include "../Herramientas/IconosGUI/IconosGUI.h"
#include "../Comandos/Objetos/CrearObjetoComando.h"
#include "../Localizacion/Localizacion.h"
#include "../Objetos/GameObjectFactory.h"
#include <algorithm>
#include "../GUI/Tema/Escala.h"
#include "../GUI/Widgets/Widgets.h"
#include "../GUI/WindowNames.h"

using Localizacion::Texto;

void GameScene::solicitarMenuContextualViewport(float x, float y) noexcept {
    if (modoJuego) return;
    menuViewportX_ = x;
    menuViewportY_ = y;
    menuViewportPendiente_ = true;
}

void GameScene::GUI() {
    // En modo runtime (juego exportado sin editor), no hay GUI del editor
    if (!managerGUI) return;
    
    auto* gameObjects = getGameObjectsScene();
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alphaEditorGUI());
    ImGui::BeginDisabled(!menuActivo);
    ImGui::BeginDisabled(modoJuego);
    selecteableGUI->printGUI();
    // La raiz no esta en la lista de objetos, pero se inspecciona igual: el
    // inspector muestra las propiedades de la escena.
    GameObject* inspeccionado = selecteableGUI->getReturnableEntity();
    const bool esRaiz = inspeccionado && sceneRegistry &&
                        inspeccionado == sceneRegistry->getRoot();
    if (esRaiz || gameObjects->isElement(inspeccionado)) {
        SettingsObjectInterface* settings =
            managerGUI->getSettingGUI(selecteableGUI->getReturnableEntity());
        if (settings) {
            settings->setMostrarVisualesDepuracion(!modoJuego);
            settings->printGUI();
        }
    }
    pintarPanelSceneView();
    pintarViewportsGUI();
    pintarVentanaCamaras();
    pintarVentanaAccionesJuego();
    pintarVentanaRendimiento();
    pintarVentanaGit();
    pintarVistaInterfaz();
    if (managerGUI) managerGUI->getStatusBarGUI()->printGUI();
    // Escenas: no se cambia de escena con el juego corriendo.
    if (PanelEscenas* escenas = managerGUI->getPanelEscenasGUI()) {
        escenas->setBloqueado(start || previousStart);
        escenas->printGUI();
    }
    ImGui::EndDisabled();
    menuBarGUI->printGUI();
    if (TerminalInterface* terminal = managerGUI->getTerminalGUI())
        terminal->printGUI();
    if (EditorTextoInterface* editorTexto = managerGUI->getEditorTextoGUI())
        editorTexto->printGUI();
    // Taller de efectos (animaciones y particulas): como el terminal, queda
    // disponible mientras la GUI del editor este activa.
    if (AnimacionesParticulasInterface* tallerEfectos =
            managerGUI->getAnimacionesParticulasGUI())
        tallerEfectos->printGUI();
    // El overlay de las interfaces de juego (HUD) se dibuja aparte en
    // pintarInterfacesJuego(), porque tambien corre en el juego exportado,
    // donde no existe la GUI del editor.
    ImGui::EndDisabled();
    ImGui::PopStyleVar();
    // Simulando, los botones de simulacion se ven siempre: si la barra de
    // herramientas no se ve (paneles ocultos con E, o Juego, donde la GUI del
    // editor queda transparente) van en su propio panel arriba del todo.
    if (start && menuBarGUI && alphaEditorGUI() < 0.99f) menuBarGUI->dibujarPanelSimulacion();
    pintarMenuContextualViewport();
}

GameObject* GameScene::crearObjetoSimple() {
    if (!editorController || !sceneRegistry || modoJuego) return nullptr;
    // Pasa por el comando para que Ctrl+Z lo deshaga, como las demas acciones.
    auto comando = std::make_unique<CrearObjetoComando>(
        editorController.get(), sceneRegistry.get(),
        GameObjectFactory::createSimpleObject(sceneRegistry->getRoot()),
        sceneRegistry->getRoot());
    CrearObjetoComando* creado = comando.get();
    editorController->getGestorComandos()->ejecutar(std::move(comando));
    GameObject* objeto = sceneRegistry->getObjectByID(creado->idCreado());
    if (objeto) editorController->selectObject(objeto);
    return objeto;
}

void GameScene::pintarMenuContextualViewport() {
    MenuContextualViewportGUI::Contexto ctx;
    ctx.managerGUI = managerGUI;
    ctx.editorController = editorController.get();
    ctx.sceneRegistry = sceneRegistry.get();
    ctx.modoJuego = modoJuego;
    ctx.menuActivo = &menuActivo;
    ctx.ventanaCamarasAbierta = &ventanaCamarasAbierta;
    ctx.menuPendiente = &menuViewportPendiente_;
    ctx.x = menuViewportX_;
    ctx.y = menuViewportY_;
    ctx.crearObjetoSimple = [this]() { crearObjetoSimple(); };
    ctx.agregarCamara = [this]() { agregarCamaraEnVistaActiva(); };
    MenuContextualViewportGUI::dibujar(ctx);
}

void GameScene::pintarInterfacesJuego() {
    if (managerGUI != nullptr && modoJuego && simuladorTelefono_.activo()) {
        // En Play con Vista Telefono: dibujar marco del telefono centrado en la
        // ventana principal (funciona incluso en escenas sin HUD nativo).
        const ImGuiIO& io = ImGui::GetIO();
        ImTextureID tex = ImTextureID_Invalid;
        if (sceneViewTarget_ &&
            sceneViewTarget_->getColorTexture() != Rendering::Backend::kInvalidHandle) {
            tex = reinterpret_cast<ImTextureID>(
                backend_.imguiTextureId(sceneViewTarget_->getColorTexture()));
        }
        const float barraH = 44.0f;
        simuladorTelefono_.dibujarMarcoYTextura(
            ImGui::GetBackgroundDrawList(), tex,
            0.0f, barraH, io.DisplaySize.x, std::max(1.0f, io.DisplaySize.y - barraH));
    }
    if (!interfazJuego_) return;
    const bool recibeInput = !managerGUI || !ImGui::GetIO().WantCaptureMouse;
    interfazJuego_->pintarWebHud(getGameObjectsScene(), deltaTime, recibeInput);
}

bool GameScene::interfazNativaHabilitada() const noexcept {
    return managerGUI == nullptr || modoJuego;
}

void GameScene::actualizarInterfazNativa() {
    if (!interfazJuego_) return;
    CameraComponent* camara = getActiveCamera();
    GameObject* objetoCamara =
        camaras_ ? camaras_->getActiveCameraObject() : nullptr;
    interfazJuego_->actualizarNativa(
        getGameObjectsScene(), interfazNativaHabilitada(),
        managerGUI != nullptr, &simuladorTelefono_, camara, objetoCamara,
        &inputScripts, sceneRegistry.get());
}

void GameScene::actualizarCanvas3D(const EntradaUI& entrada, Vec2UI raton,
                                   float anchoVista, float altoVista,
                                   bool capturado) {
    if (!interfazJuego_) return;
    CameraComponent* camara = getActiveCamera();
    GameObject* objetoCamara =
        camaras_ ? camaras_->getActiveCameraObject() : nullptr;
    interfazJuego_->actualizarCanvas3D(getGameObjectsScene(), entrada, raton,
                                       anchoVista, altoVista, capturado, camara,
                                       objetoCamara);
}

void GameScene::pintarInterfazNativa() {
    if (!interfazJuego_) return;
    interfazJuego_->pintarNativa(getGameObjectsScene(),
                                 interfazNativaHabilitada(),
                                 managerGUI != nullptr, &simuladorTelefono_,
                                 sceneRegistry.get());
}

bool GameScene::ratonSobreInterfazNativa() const noexcept {
    return interfazJuego_ && interfazJuego_->ratonSobreInterfazNativa();
}

void GameScene::pintarVistaInterfaz() {
    if (!interfazJuego_) return;
    GameObject* seleccionado =
        editorController ? editorController->getSelectedObject() : nullptr;
    interfazJuego_->pintarVistaPreviaEditor(seleccionado, modoJuego, deltaTime,
                                            WindowNames::VistaInterfaz);
}

void GameScene::setMargenesSegurosUI(float izquierda, float derecha,
                                     float arriba, float abajo) noexcept {
    if (interfazJuego_) {
        interfazJuego_->setMargenesSeguros(izquierda, derecha, arriba, abajo);
    }
}

void GameScene::pintarPanelSceneView() {
    if (!managerGUI || modoJuego || !menuActivo) {
        sceneViewHovered_ = false;
        sceneViewDrawList_ = nullptr;
        return;
    }

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    const ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse;
    const bool visible =
        ImGui::Begin(WindowNames::titulo(WindowNames::SceneView).c_str(), nullptr, flags);
    if (visible) {
        ImGui::SetCursorPos(ImVec2(ImGui::GetCursorPosX() + 6.0f,
                                   ImGui::GetCursorPosY() + 4.0f));
        IconosGUI* iconos = managerGUI->getIconosGUI();
        simuladorTelefono_.renderBarraControles(
            iconos ? iconos->getIconoComponente(
                         "GUI-Image/Component-Image/Camara/camera-white.png")
                   : ImTextureID_Invalid,
            iconos ? iconos->getIconoComponente("GUI-Image/gamepad-white.png")
                   : ImTextureID_Invalid,
            &opcionesVistaEscena_, backend_.supportsWireframe());

        const ImVec2 pos = ImGui::GetCursorScreenPos();
        const ImVec2 avail = ImGui::GetContentRegionAvail();
        sceneViewHovered_ = ImGui::IsWindowHovered(
            ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);
        sceneViewDrawList_ = ImGui::GetWindowDrawList();

        ImTextureID tex = ImTextureID_Invalid;
        if (sceneViewTarget_ &&
            sceneViewTarget_->getColorTexture() != Rendering::Backend::kInvalidHandle) {
            tex = reinterpret_cast<ImTextureID>(
                backend_.imguiTextureId(sceneViewTarget_->getColorTexture()));
        }

        if (simuladorTelefono_.activo()) {
            const RectPantallaSimulada rp = simuladorTelefono_.dibujarMarcoYTextura(
                sceneViewDrawList_, tex, pos.x, pos.y, avail.x, avail.y);
            sceneViewX_ = rp.x;
            sceneViewY_ = rp.y;
            sceneViewW_ = rp.ancho;
            sceneViewH_ = rp.alto;
            simuladorTelefono_.dibujarIndicadorTactil(sceneViewDrawList_);
        } else {
            simuladorTelefono_.limpiarRectPantalla();
            sceneViewX_ = pos.x;
            sceneViewY_ = pos.y;
            sceneViewW_ = avail.x;
            sceneViewH_ = avail.y;
            if (tex != ImTextureID_Invalid && avail.x > 1.0f && avail.y > 1.0f) {
                // Solo la parte en uso del objetivo: durante la transicion de
                // viewport esta reservado mas grande que la imagen.
                ImGui::Image(tex, avail, ImVec2(0.0f, sceneViewTarget_->getUvMaxV()),
                             ImVec2(sceneViewTarget_->getUvMaxU(), 0.0f));
            }
        }
        if (opcionesVistaEscena_.estadisticas)
            OverlayEstadisticas::dibujar(sceneViewDrawList_, sceneViewX_, sceneViewY_,
                                         sceneViewW_, sceneViewH_);
    } else {
        sceneViewHovered_ = false;
        sceneViewDrawList_ = nullptr;
        simuladorTelefono_.limpiarRectPantalla();
    }
    ImGui::End();
    ImGui::PopStyleVar();
}

void GameScene::pintarViewportsGUI() {
    if (!sceneRenderer) return;
    const auto& targets = sceneRenderer->viewportTargets();
    const auto& objetos = sceneRenderer->viewportObjects();
    for (size_t index = 0; index < targets.size(); ++index) {
        RenderTarget* target = targets[index].get();
        GameObject* objeto = objetos[index];
        if (!target || !objeto) continue;

        const char* nombreCamara =
            objeto->inputName[0] != '\0' ? objeto->inputName
                                         : Localizacion::tr(Texto::CamaraSinNombre);
        const char* plantilla = Localizacion::tr(Texto::VistaPreviaCamara);
        const int tamVisible = std::snprintf(nullptr, 0, plantilla, nombreCamara);
        std::string visible(tamVisible > 0 ? static_cast<std::size_t>(tamVisible) : 0u, '\0');
        if (tamVisible > 0) {
            std::snprintf(visible.data(), visible.size() + 1, plantilla, nombreCamara);
        }
        const std::string title =
            visible + "###vistaPrevia" + std::to_string(static_cast<int>(objeto->getId()));

        Widgets::comenzarEstilo();
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        ImGui::SetNextWindowSize(
            ImVec2(static_cast<float>(target->getWidth()) + Ui::px(4.0f),
                   static_cast<float>(target->getHeight()) + Ui::px(28.0f)),
            ImGuiCond_Once);
        if (ImGui::Begin(title.c_str())) {
            // La textura del FBO tiene origen abajo-izquierda; se voltea el UV
            // vertical ("v" invertida) para que la vista previa no quede dada
            // vuelta. La GUI no ve handles concretos: pide al backend el descriptor
            // opaco (en GL el GLuint viaja como puntero = ImTextureID).
            const void* imguiTex =
                backend_.imguiTextureId(target->getColorTexture());
            ImGui::Image(
                static_cast<ImTextureID>(reinterpret_cast<std::intptr_t>(imguiTex)),
                ImVec2(static_cast<float>(target->getWidth()),
                       static_cast<float>(target->getHeight())),
                ImVec2(0.f, 1.f), ImVec2(1.f, 0.f));

            // Soltar un archivo sobre la vista previa crea su objeto (sin
            // posicion: la vista previa no es la camara con la que se edita).
            ImGui::InvisibleButton(("##ViewportDropTarget" + std::to_string(index)).c_str(),
                                   ImVec2(static_cast<float>(target->getWidth()),
                                          static_cast<float>(target->getHeight())));
            if (ImGui::BeginDragDropTarget()) {
                if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ARCHIVO_PATH")) {
                    const char* ruta = static_cast<const char*>(payload->Data);
                    if (ruta && editorController) {
                        const ArrastreArchivos::Resultado r = ArrastreArchivos::crearDesdeArchivo(
                            *editorController, ruta, ArrastreArchivos::Destino());
                        if (r.ok && r.objeto) editorController->selectObject(r.objeto);
                        else std::cerr << "[Escena] " << ruta << ": " << r.mensaje << '\n';
                    }
                }
                ImGui::EndDragDropTarget();
            }
        }
        ImGui::End();
        ImGui::PopStyleVar();
        Widgets::terminarEstilo();
    }
}

// Ventana unica para colocar camaras: crear una nueva (en la vista activa),
// elegir cual se usa para navegar/ver, prender o apagar su vista previa y
// eliminar.
void GameScene::pintarVentanaCamaras() {
    if (!ventanaCamarasAbierta) return;
    Widgets::comenzarEstilo();
    if (!ImGui::Begin(WindowNames::titulo(WindowNames::CameraList).c_str(),
                      &ventanaCamarasAbierta)) {
        ImGui::End();
        Widgets::terminarEstilo();
        return;
    }

    Widgets::comenzarBarraPanel();
    if (Widgets::botonMas("##agregarCamara", Localizacion::tr(Texto::CreaUnaCamaraEnLa))) {
        agregarCamaraEnVistaActiva();
    }
    ImGui::SameLine(0.0f, Ui::px(8.0f));
    ImGui::AlignTextToFramePadding();
    ImGui::TextDisabled("%s", Localizacion::tr(Texto::AgregarCamara));
    Widgets::terminarBarraPanel();

    ImGui::BeginChild("##listaCamaras", ImVec2(0.0f, 0.0f));
    Widgets::OpcionesCaja opCaja;
    opCaja.sinMenu = true;
    opCaja.hastaAbajo = true;
    const ImTextureID iconoCamara =
        (managerGUI && managerGUI->getIconosGUI())
            ? managerGUI->getIconosGUI()->getIconoComponente(
                  "GUI-Image/Component-Image/Camara/camera-white.png")
            : ImTextureID_Invalid;
    if (Widgets::comenzarCaja(Localizacion::tr(Texto::VentanaCamaras), "cajaCamaras", opCaja)
            .abierta) {
        auto* gameObjects = getGameObjectsScene();
        int cantidadCamaras = 0;
        const float altoFila = Widgets::altoFila();
        const float altoCtrl = ImGui::GetFrameHeight();
        const float anchoDel = altoCtrl;
        const float anchoPrev = altoCtrl;
        const float anchoControles = anchoPrev + anchoDel + Ui::px(8.0f);

        if (gameObjects && !gameObjects->isEmpty()) {
            ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,
                                ImVec2(ImGui::GetStyle().ItemSpacing.x, Ui::px(2.0f)));
            Position<GameObject*>* pos = gameObjects->first();
            while (pos && pos->getElement()) {
                GameObject* objeto = pos->getElement();
                if (CameraComponent* camara = objeto->getComponent<CameraComponent>()) {
                    ++cantidadCamaras;
                    const std::string nombre =
                        objeto->inputName[0] ? objeto->inputName : "Camara";
                    GameObject* solicitada =
                        camaras_ ? camaras_->getRequestedActiveCamera() : nullptr;
                    GameObject* activaObj =
                        camaras_ ? camaras_->getActiveCameraObject() : nullptr;
                    const bool esActiva =
                        objeto == solicitada ||
                        (solicitada == nullptr && objeto == activaObj);

                    ImGui::PushID(static_cast<int>(objeto->getId()));
                    const ImVec2 inicio = ImGui::GetCursorScreenPos();
                    const float anchoFila = std::max(1.0f, Widgets::anchoValor());
                    const float anchoSel = std::max(1.0f, anchoFila - anchoControles - Ui::px(4.0f));
                    const ImVec2 fin(inicio.x + anchoFila, inicio.y + altoFila);

                    if (ImGui::InvisibleButton("##selCam", ImVec2(anchoSel, altoFila))) {
                        setActiveCamera(objeto);
                        if (managerGUI) {
                            EditorEvent ev;
                            ev.type = EditorEventType::CamaraActivaCambio;
                            ev.camara = objeto ? objeto->getHandle() : ObjetoHandle{};
                            managerGUI->getEditorEventBus()->publish(ev);
                        }
                    }
                    const bool encima = ImGui::IsItemHovered();
                    if (encima) {
                        ImGui::SetTooltip("%s",
                                          Localizacion::tr(Texto::UsarEstaCamaraNavegacionVista));
                    }

                    Widgets::fondoFila(inicio, fin, esActiva, encima);
                    Widgets::contenidoFila(ImVec2(inicio.x + Ui::px(6.0f), inicio.y), altoFila,
                                           iconoCamara, nombre.c_str(), nullptr,
                                           inicio.x + anchoSel);

                    const float yCtrl = inicio.y + std::max(0.0f, (altoFila - altoCtrl) * 0.5f);
                    ImGui::SetCursorScreenPos(ImVec2(fin.x - anchoControles, yCtrl));
                    bool pintar = camara->getPintar();
                    if (ImGui::Checkbox("##prevCam", &pintar)) camara->setPintar(pintar);
                    if (ImGui::IsItemHovered())
                        ImGui::SetTooltip("%s", Localizacion::tr(Texto::VistaPrevia));

                    ImGui::SameLine(0.0f, Ui::px(4.0f));
                    const bool eliminar = ImGui::Button("x##delCam", ImVec2(anchoDel, altoCtrl));
                    if (ImGui::IsItemHovered())
                        ImGui::SetTooltip("%s", Localizacion::tr(Texto::Eliminar));

                    ImGui::SetCursorScreenPos(ImVec2(inicio.x, fin.y + Ui::px(2.0f)));
                    ImGui::Dummy(ImVec2(0.0f, 0.0f));
                    ImGui::PopID();

                    if (eliminar) {
                        GameObject* objetivo = objeto;
                        if (camaras_) camaras_->limpiarSiEsSolicitada(objetivo);
                        if (editorController) editorController->deleteGameObject(objetivo);
                        break;
                    }
                }
                pos = (pos != gameObjects->last()) ? gameObjects->next(pos) : nullptr;
            }
            ImGui::PopStyleVar();
        }
        if (cantidadCamaras == 0) {
            Widgets::nota("%s", Localizacion::tr(Texto::CamarasSinCamaras));
        }
    }
    Widgets::terminarCaja();
    ImGui::EndChild();

    ImGui::End();
    Widgets::terminarEstilo();
}

void GameScene::pintarVentanaAccionesJuego() {
    VentanaAccionesJuegoGUI::dibujar(
        ventanaAccionesAbierta_, inputScripts.mapaAcciones(),
        [this]() { return guardarAccionesJuego(); },
        [this](const std::string& mensaje) { mostrarMensaje(mensaje); });
}

void GameScene::pintarVentanaGit() {
    if (!ventanaGit_) return;
    ventanaGit_->dibujar(ventanaGitAbierta_, start || previousStart,
                         [this](const std::string& mensaje) { mostrarMensaje(mensaje); });
}

void GameScene::fijarGuardarProyecto(std::function<void()> guardar) {
    if (!ventanaGit_) ventanaGit_ = std::make_unique<VentanaGit>();
    ventanaGit_->fijarGuardarProyecto(std::move(guardar));
}

void GameScene::pintarVentanaRendimiento() {
    VentanaRendimientoGUI::dibujar(
        ventanaRendimientoAbierta_, ConfigRendimiento::actual(),
        [this]() { return guardarRendimiento(); },
        [this](const std::string& mensaje) { mostrarMensaje(mensaje); });
}
