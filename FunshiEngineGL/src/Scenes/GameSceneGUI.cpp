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
#include "../GUI/SceneGUI/MenuCrearInterfaz.h"
#include "../Herramientas/IconosGUI/IconosGUI.h"
#include "../Comandos/Objetos/CrearObjetoComando.h"
#include "../Localizacion/Localizacion.h"
#include "../Mods/Api/RegistroPanelesMods.h"
#include "../Objetos/GameObjectFactory.h"
#include "../Objetos/Componentes/Interfaz/InterfazGrafica.h"
#include "Editor/RayoPantalla.h"
#include "Juego/Canvas3D.h"
#include <algorithm>
#include <glm/gtc/type_ptr.hpp>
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
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, menuActivo ? 1.0f : 0.0f);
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
    if (!managerGUI || modoJuego) {
        menuViewportPendiente_ = false;
        return;
    }

    if (menuViewportPendiente_) {
        ImGui::SetNextWindowPos(ImVec2(menuViewportX_, menuViewportY_),
                                ImGuiCond_Appearing);
        ImGui::OpenPopup("###MenuContextualViewport");
        menuViewportPendiente_ = false;
    }

    if (!ImGui::BeginPopup("###MenuContextualViewport")) return;

    if (ImGui::MenuItem(Localizacion::etiqueta(Texto::NuevoObjetoSimple).c_str())) {
        crearObjetoSimple();
    }
    if (ImGui::MenuItem(Localizacion::etiqueta(Texto::AgregarCamara).c_str())) {
        agregarCamaraEnVistaActiva();
    }
    MenuCrearInterfaz::dibujar(editorController.get(), sceneRegistry.get());

    ImGui::Separator();

    if (ImGui::BeginMenu(Localizacion::etiqueta(Texto::EstablecerPanel).c_str())) {
        const auto estados = managerGUI->obtenerEstadosVentanas();
        EditorEventBus* bus = managerGUI->getEditorEventBus();
        auto publicarPanel = [&](const char* nombre, bool abrir) {
            if (abrir && !menuActivo) menuActivo = true;
            if (bus) {
                EditorEvent ev;
                ev.type = EditorEventType::VentanaEstadoCambio;
                ev.nombreVentana = nombre;
                ev.abierta = abrir;
                bus->publish(ev);
            } else if (std::string(nombre) == WindowNames::CameraList) {
                ventanaCamarasAbierta = abrir;
            } else {
                managerGUI->setEstadoVentana(nombre, abrir);
            }
        };

        static const char* kPanelesViewport[] = {
            WindowNames::MenuBar,
            WindowNames::SelectedObjects,
            WindowNames::BrowseFile,
            WindowNames::ShowFolder,
            WindowNames::Terminal,
            WindowNames::EditorTexto,
            WindowNames::AnimacionesParticulas,
            WindowNames::CameraList};
        for (const char* nombre : kPanelesViewport) {
            const char* etiqueta = WindowNames::nombreVisible(nombre);
            if (!etiqueta) continue;
            bool abierta = true;
            if (std::string(nombre) == WindowNames::CameraList) {
                abierta = ventanaCamarasAbierta;
            } else {
                const auto it = estados.find(nombre);
                abierta = it != estados.end() ? it->second : true;
            }
            if (ImGui::MenuItem(etiqueta, nullptr, abierta)) {
                publicarPanel(nombre, !abierta);
            }
        }

        const auto& panelesMods =
            FunshiMods::RegistroPanelesMods::global().paneles();
        if (!panelesMods.empty()) {
            ImGui::Separator();
            ImGui::TextDisabled("%s", Localizacion::tr(Texto::PanelesDeMods));
            for (const FunshiMods::PanelMod& panel : panelesMods) {
                const auto it = estados.find(panel.nombreVentana);
                const bool abierta =
                    it != estados.end() ? it->second : panel.abierta;
                if (ImGui::MenuItem(panel.titulo.c_str(), nullptr, abierta)) {
                    publicarPanel(panel.nombreVentana.c_str(), !abierta);
                }
            }
        }

        ImGui::Separator();
        if (ImGui::MenuItem(Localizacion::etiqueta(Texto::RestaurarPaneles).c_str())) {
            static const char* kPanelesPorDefecto[] = {
                WindowNames::MenuBar,
                WindowNames::SelectedObjects,
                WindowNames::BrowseFile,
                WindowNames::ShowFolder,
                WindowNames::Terminal};
            for (const char* nombre : kPanelesPorDefecto) {
                publicarPanel(nombre, true);
            }
            menuActivo = true;
        }
        ImGui::EndMenu();
    }

    ImGui::Separator();
    if (ImGui::MenuItem(
            Localizacion::etiqueta(menuActivo ? Texto::OcultarInterfaz
                                              : Texto::MostrarInterfaz).c_str(),
            "E")) {
        menuActivo = !menuActivo;
    }

    ImGui::EndPopup();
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
    // HUD web: en el juego exportado siempre y en el editor durante el modo
    // juego (Play). La logica vive en OverlayInterfaces. Con el mouse sobre una
    // ventana del editor la interfaz se dibuja pero no recibe el input.
    const bool recibeInput = !managerGUI || !ImGui::GetIO().WantCaptureMouse;
    overlayInterfaces_.pintarHud(getGameObjectsScene(), &estadoInterfaces_, deltaTime,
                                 recibeInput);
}

bool GameScene::interfazNativaHabilitada() const noexcept {
    // En el juego exportado (sin GUI del editor) la interfaz nativa se dibuja
    // siempre; en el editor, solo en modo juego, para no tapar los paneles
    // mientras se edita la escena.
    return managerGUI == nullptr || modoJuego;
}

void GameScene::actualizarInterfazNativa() {
    canvasesJuego_.clear();
    canvases3DJuego_.clear();
    interfacesGraficas_.clear();
    if (!interfazNativaHabilitada()) return;

    canvasesJuego_ = Canvas3D::recolectarPantalla(getGameObjectsScene());
    canvases3DJuego_ = Canvas3D::recolectar(getGameObjectsScene());
    interfacesGraficas_ =
        InterfacesJuego::recolectarInterfacesGraficas(getGameObjectsScene());
    if (canvasesJuego_.empty() && canvases3DJuego_.empty() &&
        interfacesGraficas_.empty())
        return;

    // El raton llega por el mismo canal que el resto de la GUI (el ImGuiIO).
    // Sin contexto de ImGui no hay puntero que mirar.
    if (ImGui::GetCurrentContext() == nullptr) return;

    const ImGuiIO& io = ImGui::GetIO();
    EntradaUI entrada;
    // La escena 3D ocupa toda la vista (sin los margenes seguros del HUD):
    // el rayo de los Canvas de Camara y Mundo sale de esa vista.
    Vec2UI raton3D{io.MousePos.x, io.MousePos.y};
    float ancho3D = io.DisplaySize.x;
    float alto3D = io.DisplaySize.y;
    float ancho = io.DisplaySize.x;
    float alto = io.DisplaySize.y;
    if (managerGUI != nullptr && simuladorTelefono_.activo() &&
        simuladorTelefono_.rectPantalla().valida()) {
        const ResolucionMovil res = simuladorTelefono_.resolucionActual();
        ancho = static_cast<float>(res.ancho);
        alto = static_cast<float>(res.alto);
        float lx = -1e6f;
        float ly = -1e6f;
        const bool dentro = SimuladorMovilUtil::mapearPuntoPantalla(
            io.MousePos.x, io.MousePos.y, simuladorTelefono_.rectPantalla(),
            res.ancho, res.alto, lx, ly);
        entrada.posicion.x = lx;
        entrada.posicion.y = ly;
        entrada.botonIzquierdo = dentro && io.MouseDown[0];
        entrada.clicIzquierdo = dentro && io.MouseClicked[0];
        raton3D = entrada.posicion;
        ancho3D = ancho;
        alto3D = alto;
    } else {
        const float mIzq = (managerGUI == nullptr) ? margenesSegurosUI_.izquierda : 0.0f;
        const float mDer = (managerGUI == nullptr) ? margenesSegurosUI_.derecha : 0.0f;
        const float mArr = (managerGUI == nullptr) ? margenesSegurosUI_.arriba : 0.0f;
        const float mAba = (managerGUI == nullptr) ? margenesSegurosUI_.abajo : 0.0f;
        ancho = std::max(1.0f, io.DisplaySize.x - mIzq - mDer);
        alto = std::max(1.0f, io.DisplaySize.y - mArr - mAba);
        entrada.posicion.x = io.MousePos.x - mIzq;
        entrada.posicion.y = io.MousePos.y - mArr;
        entrada.botonIzquierdo = io.MouseDown[0];
        entrada.clicIzquierdo = io.MouseClicked[0];
    }

    bool capturado = false;
    const EntradaUI entradaBloqueada{Vec2UI{-1e6f, -1e6f}, false, false};

    for (auto it = interfacesGraficas_.rbegin();
         it != interfacesGraficas_.rend(); ++it) {
        InterfazGrafica* ig = *it;
        if (!ig) continue;
        if (ig->actualizarInteraccion(capturado ? entradaBloqueada : entrada,
                                      ancho, alto)) {
            capturado = true;
        }
        // Sincronizar estado compartido hacia adaptadores Web de este componente.
        const std::string estadoJson = ig->estado().serializarJson();
        for (CapaInterfaz& capa : ig->capas()) {
            if (capa.tipo == TipoCapaInterfaz::Web && capa.activa &&
                !capa.web.rutaHtml.empty()) {
                if (InterfaceComponent* adapt =
                        capa.sincronizarAdaptadorWeb(true, ig->getZ())) {
                    estadoInterfaces_.establecerEstado(adapt, estadoJson);
                }
            }
        }
    }
    // Los widgets de cada Canvas se rehacen en cada frame con el tamano de la
    // pantalla; el de mas arriba recibe el raton primero.
    for (GameObject* objeto : canvasesJuego_) {
        if (Canvas* canvas = objeto ? objeto->getComponent<Canvas>() : nullptr) {
            RecolectorCanvas::construir(*objeto, ancho, alto, canvas->lienzo());
            canvas->lienzo().layout(ancho, alto);
        }
    }
    for (auto it = canvasesJuego_.rbegin(); it != canvasesJuego_.rend(); ++it) {
        Canvas* canvas = *it ? (*it)->getComponent<Canvas>() : nullptr;
        if (!canvas) continue;
        canvas->sistema().actualizar(canvas->lienzo(),
                                     capturado ? entradaBloqueada : entrada);
        if (canvas->sistema().ratonTapado()) capturado = true;
    }
    actualizarCanvas3D(entrada, raton3D, ancho3D, alto3D, capturado);
}

void GameScene::actualizarCanvas3D(const EntradaUI& entrada, Vec2UI raton,
                                   float anchoVista, float altoVista,
                                   bool capturado) {
    if (canvases3DJuego_.empty()) return;
    const EntradaUI entradaBloqueada{Vec2UI{-1e6f, -1e6f}, false, false};

    // Cada Canvas arma sus widgets con el tamano de su superficie (la vista
    // en Camara, la resolucion de referencia en Mundo).
    for (GameObject* objeto : canvases3DJuego_) {
        Canvas* canvas = objeto ? objeto->getComponent<Canvas>() : nullptr;
        if (!canvas) continue;
        float ancho = 0.0f;
        float alto = 0.0f;
        Canvas3D::tamano(*objeto, anchoVista, altoVista, ancho, alto);
        RecolectorCanvas::construir(*objeto, ancho, alto, canvas->lienzo());
        canvas->lienzo().layout(ancho, alto);
    }

    // Rayo del raton con la camara del juego: la vista que se ve en Play.
    std::vector<Canvas3D::Impacto> impactos;
    CameraComponent* camara = getActiveCamera();
    if (!capturado && camara && anchoVista > 0.0f && altoVista > 0.0f) {
        float vista[16], proyeccion[16];
        camara->getViewMatrix(vista);
        camara->getProjectionMatrix(proyeccion, anchoVista / altoVista);
        Rayo rayo;
        if (RayoPantalla::desdePixel(raton.x, raton.y, anchoVista, altoVista,
                                     glm::make_mat4(vista),
                                     glm::make_mat4(proyeccion), rayo)) {
            impactos = Canvas3D::impactos(canvases3DJuego_, getGameObjectsScene(),
                                          activeCameraObject, activeCameraObject,
                                          rayo.origen,
                                          rayo.direccion, anchoVista, altoVista);
        }
    }

    // El raton entra al primer Canvas que corta; si ese no lo tapa (cae en
    // un hueco), pasa al siguiente. Los demas lo reciben bloqueado, para que
    // pierdan el hover.
    std::vector<GameObject*> atendidos;
    for (const Canvas3D::Impacto& impacto : impactos) {
        Canvas* canvas = impacto.canvas->getComponent<Canvas>();
        if (!canvas) continue;
        EntradaUI local = capturado ? entradaBloqueada : entrada;
        if (!capturado) local.posicion = Vec2UI{impacto.x, impacto.y};
        canvas->sistema().actualizar(canvas->lienzo(), local);
        if (canvas->sistema().ratonTapado()) capturado = true;
        atendidos.push_back(impacto.canvas);
    }
    for (GameObject* objeto : canvases3DJuego_) {
        if (std::find(atendidos.begin(), atendidos.end(), objeto) != atendidos.end())
            continue;
        if (Canvas* canvas = objeto ? objeto->getComponent<Canvas>() : nullptr)
            canvas->sistema().actualizar(canvas->lienzo(), entradaBloqueada);
    }
}

void GameScene::pintarInterfazNativa() {
    if (!interfazNativaHabilitada()) return;
    if (!uiRenderer_) return;

    bool canvasesSinConstruir = false;
    if (canvasesJuego_.empty() && interfacesGraficas_.empty()) {
        canvasesJuego_ = Canvas3D::recolectarPantalla(getGameObjectsScene());
        interfacesGraficas_ =
            InterfacesJuego::recolectarInterfacesGraficas(getGameObjectsScene());
        canvasesSinConstruir = true;
    }
    if (canvasesJuego_.empty() && interfacesGraficas_.empty()) return;

    const ImGuiIO& io = ImGui::GetIO();
    ImDrawList* dibujo = ImGui::GetForegroundDrawList();
    float anchoLayout = io.DisplaySize.x;
    float altoLayout = io.DisplaySize.y;
    float origenX = 0.0f;
    float origenY = 0.0f;
    float escalaUi = 1.0f;
    bool enTelefono = false;

    if (managerGUI != nullptr && simuladorTelefono_.activo() &&
        simuladorTelefono_.rectPantalla().valida()) {
        const ResolucionMovil res = simuladorTelefono_.resolucionActual();
        const RectPantallaSimulada& rp = simuladorTelefono_.rectPantalla();
        anchoLayout = static_cast<float>(res.ancho);
        altoLayout = static_cast<float>(res.alto);
        origenX = rp.x;
        origenY = rp.y;
        escalaUi = rp.escala;
        enTelefono = true;
        dibujo->PushClipRect(ImVec2(rp.x, rp.y),
                             ImVec2(rp.x + rp.ancho, rp.y + rp.alto), true);
    } else if (managerGUI == nullptr) {
        origenX = margenesSegurosUI_.izquierda;
        origenY = margenesSegurosUI_.arriba;
        anchoLayout = std::max(
            1.0f, io.DisplaySize.x - margenesSegurosUI_.izquierda -
                      margenesSegurosUI_.derecha);
        altoLayout = std::max(
            1.0f, io.DisplaySize.y - margenesSegurosUI_.arriba -
                      margenesSegurosUI_.abajo);
    }

    for (GameObject* objeto : canvasesJuego_) {
        Canvas* canvas = objeto ? objeto->getComponent<Canvas>() : nullptr;
        if (!canvas) continue;
        if (canvasesSinConstruir) {
            RecolectorCanvas::construir(*objeto, anchoLayout, altoLayout,
                                        canvas->lienzo());
        }
        canvas->lienzo().layout(anchoLayout, altoLayout);
        uiRenderer_->dibujar(canvas->lienzo(), canvas->sistema(), dibujo,
                             origenX, origenY, escalaUi);
    }
    for (InterfazGrafica* ig : interfacesGraficas_) {
        if (!ig || !ig->estaActiva()) continue;
        const bool hayEstado = !ig->estado().entradas().empty();
        for (CapaInterfaz* capa : ig->capasActivasOrdenadas()) {
            if (!capa) continue;
            if (capa->tipo != TipoCapaInterfaz::Nativa &&
                capa->tipo != TipoCapaInterfaz::Kotlin) {
                continue;
            }
            if (hayEstado) {
                LienzoUI copia = capa->lienzoNativo;
                for (WidgetUI& w : copia.widgets()) {
                    if (!w.texto.empty() && w.texto.find("{{") != std::string::npos) {
                        w.texto = ig->estado().resolverPlaceholders(w.texto);
                    }
                }
                copia.layout(anchoLayout, altoLayout);
                uiRenderer_->dibujar(copia, capa->sistemaNativo, dibujo,
                                     origenX, origenY, escalaUi);
            } else {
                capa->lienzoNativo.layout(anchoLayout, altoLayout);
                uiRenderer_->dibujar(capa->lienzoNativo, capa->sistemaNativo, dibujo,
                                     origenX, origenY, escalaUi);
            }
        }
    }

    if (enTelefono) {
        dibujo->PopClipRect();
        simuladorTelefono_.dibujarIndicadorTactil(dibujo);
    }
}

bool GameScene::ratonSobreInterfazNativa() const noexcept {
    for (GameObject* objeto : canvasesJuego_) {
        const Canvas* canvas = objeto ? objeto->getComponent<Canvas>() : nullptr;
        if (canvas && canvas->sistema().ratonTapado()) return true;
    }
    for (GameObject* objeto : canvases3DJuego_) {
        const Canvas* canvas = objeto ? objeto->getComponent<Canvas>() : nullptr;
        if (canvas && canvas->sistema().ratonTapado()) return true;
    }
    for (const InterfazGrafica* ig : interfacesGraficas_) {
        if (ig && ig->hayInteractivoSobre()) return true;
    }
    return false;
}

void GameScene::pintarVistaInterfaz() {
    // Vista previa en la ventana dockable. En el modo juego el estado de los
    // scripts lo consume el HUD; fuera de el, la previa lo recibe (asi se ve lo
    // que fijan los scripts sin entrar en Play).
    GameObject* seleccionado =
        editorController ? editorController->getSelectedObject() : nullptr;
    overlayInterfaces_.pintarVistaPrevia(seleccionado, modoJuego ? nullptr : &estadoInterfaces_,
                                         deltaTime, WindowNames::VistaInterfaz);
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
            ImGuiHoveredFlags_AllowWhenBlockedByActiveItem |
            ImGuiHoveredFlags_AllowWhenBlockedByPopup);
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
                ImGui::Image(tex, avail, ImVec2(0.0f, 1.0f), ImVec2(1.0f, 0.0f));
            }
        }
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

        char title[96];
        // "##<id camara>" oculta el sufijo del id de la ventana (el titulo se
        // ve "Vista previa: <nombre>") y da un ID ESTABLE a ImGui: renombrar la
        // camara o tener dos con el mismo nombre ya no crea una ventana nueva
        // ni pierde la posicion/dock guardados en el imgui.ini del proyecto
        // (antes, "Vista previa: %s" hacia que cada rename mudara el id y la
        // ventana saltara de lugar).
        // El titulo se traduce y el ID ("###vistaPrevia<id>") no depende ni
        // del idioma ni del nombre de la camara.
        char visible[80];
        std::snprintf(visible, sizeof(visible), Localizacion::tr(Texto::VistaPreviaCamara),
                      objeto->inputName[0] != '\0' ? objeto->inputName
                                                   : Localizacion::tr(Texto::CamaraSinNombre));
        std::snprintf(title, sizeof(title), "%s###vistaPrevia%d", visible,
                      static_cast<int>(objeto->getId()));

        ImGui::SetNextWindowSize(
            ImVec2(static_cast<float>(target->getWidth()) + 16.f,
                   static_cast<float>(target->getHeight()) + 38.f),
            ImGuiCond_Once);
        ImGui::Begin(title);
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
        ImGui::End();
    }
}

// Ventana unica para colocar camaras: crear una nueva (en la vista activa),
// elegir cual se usa para navegar/ver, prender o apagar su vista previa y
// eliminar. Ventana de inicio de la Fase 2: con "Agregar camara" aparece
// automaticamente la vista previa de cada camara.
void GameScene::pintarVentanaCamaras() {
    if (!ventanaCamarasAbierta) return;
    if (!ImGui::Begin(WindowNames::titulo(WindowNames::CameraList).c_str(), &ventanaCamarasAbierta)) {
        ImGui::End();
        return;
    }

    if (ImGui::Button(Localizacion::etiqueta(Texto::AgregarCamara).c_str())) {
        agregarCamaraEnVistaActiva();
    }
    ImGui::SameLine();
    ImGui::TextUnformatted(
        Localizacion::tr(Texto::CreaUnaCamaraEnLa));

    ImGui::Separator();

    auto* gameObjects = getGameObjectsScene();
    if (gameObjects && !gameObjects->isEmpty()) {
        Position<GameObject*>* pos = gameObjects->first();
        while (pos && pos->getElement()) {
            GameObject* objeto = pos->getElement();
            if (CameraComponent* camara =
                    objeto->getComponent<CameraComponent>()) {
                const std::string nombre =
                    objeto->inputName[0] ? objeto->inputName : "Camara";
                const bool esActiva =
                    objeto == requestedActiveCamera ||
                    (requestedActiveCamera == nullptr &&
                     objeto == activeCameraObject);

                ImGui::PushID(static_cast<int>(objeto->getId()));
                if (ImGui::Selectable(nombre.c_str(), esActiva)) {
                    setActiveCamera(objeto);
                    // "Usar" una camara publica el cambio en el bus de GUI: la
                    // fachada (GUIManager) selecciona el objeto para el
                    // inspector y los demas suscriptores reaccionan sin que la
                    // escena conozca a las ventanas.
                    if (managerGUI) {
                        EditorEvent ev;
                        ev.type = EditorEventType::CamaraActivaCambio;
                        ev.camara = objeto;
                        managerGUI->getEditorEventBus()->publish(ev);
                    }
                }
                if (ImGui::IsItemHovered()) {
                    ImGui::SetTooltip("%s", Localizacion::tr(Texto::UsarEstaCamaraNavegacionVista));
                }

                bool pintar = camara->getPintar();
                if (ImGui::Checkbox(Localizacion::etiqueta(Texto::VistaPrevia).c_str(), &pintar)) {
                    camara->setPintar(pintar);
                }
                ImGui::SameLine();
                if (ImGui::SmallButton(Localizacion::etiqueta(Texto::Eliminar).c_str())) {
                    GameObject* objetivo = objeto;
                    if (objetivo == requestedActiveCamera)
                        requestedActiveCamera = nullptr;
                    if (editorController) editorController->deleteGameObject(objetivo);
                    ImGui::PopID();
                    break; // la lista se muto; se cierra el paso por el frame
                }
                ImGui::PopID();
            }
            pos = (pos != gameObjects->last()) ? gameObjects->next(pos)
                                               : nullptr;
        }
    }

    ImGui::End();
}

void GameScene::pintarVentanaAccionesJuego() {
    if (!ventanaAccionesAbierta_) return;
    ImGui::SetNextWindowSize(ImVec2(560.0f, 420.0f), ImGuiCond_FirstUseEver);
    if (!ImGui::Begin("Controles del juego (Input Actions)###ControlesJuego",
                      &ventanaAccionesAbierta_)) {
        ImGui::End();
        return;
    }

    MapaAccionesJuego& mapa = inputScripts.mapaAcciones();

    ImGui::TextDisabled("Presets:");
    ImGui::SameLine();
    if (ImGui::SmallButton("FPS")) {
        mapa.aplicarPreset("fps");
        guardarAccionesJuego();
        mostrarMensaje("Preset FPS aplicado a InputActions.json");
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Plataformas 2D")) {
        mapa.aplicarPreset("platformer2d");
        guardarAccionesJuego();
        mostrarMensaje("Preset Plataformas 2D aplicado");
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Top-Down")) {
        mapa.aplicarPreset("topdown");
        guardarAccionesJuego();
        mostrarMensaje("Preset Top-Down aplicado");
    }
    ImGui::SameLine();
    if (ImGui::SmallButton("Guardar")) {
        if (guardarAccionesJuego()) {
            mostrarMensaje("InputActions.json guardado");
        }
    }

    ImGui::Separator();

    // Formulario para crear nueva accion.
    static char nuevaNombre[64] = "";
    static int nuevoTipo = 0;
    const char* kTipos[] = {"Digital", "Eje1D", "Eje2D"};
    ImGui::SetNextItemWidth(180.0f);
    ImGui::InputTextWithHint("##NuevaAccionNombre", "Nombre (ej. Saltar)",
                             nuevaNombre, sizeof(nuevaNombre));
    ImGui::SameLine();
    ImGui::SetNextItemWidth(100.0f);
    ImGui::Combo("##NuevaAccionTipo", &nuevoTipo, kTipos, 3);
    ImGui::SameLine();
    if (ImGui::Button("+ Accion") && nuevaNombre[0] != '\0') {
        const TipoAccionJuego t =
            nuevoTipo == 1 ? TipoAccionJuego::Eje1D
                           : (nuevoTipo == 2 ? TipoAccionJuego::Eje2D
                                             : TipoAccionJuego::Digital);
        if (mapa.definirAccion(nuevaNombre, t)) {
            nuevaNombre[0] = '\0';
            guardarAccionesJuego();
        }
    }

    ImGui::Separator();

    // Captura de tecla para un binding en edicion.
    static std::string capturandoAccion;
    static char nuevoCodigo[64] = "SPACE";
    static int nuevoDisp = 0;
    static float nuevaEscala = 1.0f;
    static int nuevoComp = 0;
    const char* kDispositivos[] = {"teclado",       "mouse_boton",
                                   "mouse_eje",     "gamepad_boton",
                                   "gamepad_eje",   "tactil_virtual"};

    if (ImGui::BeginChild("##ListaAccionesJuego", ImVec2(0.0f, 0.0f), true)) {
        const auto accionesCopia = mapa.acciones();
        for (std::size_t idx = 0; idx < accionesCopia.size(); ++idx) {
            const AccionJuego& acc = accionesCopia[idx];
            ImGui::PushID(static_cast<int>(idx));
            const std::string header =
                acc.nombre + "  [" + nombreTipoAccion(acc.tipo) + "] (" +
                std::to_string(acc.bindings.size()) + ")###Acc_" + acc.nombre;
            bool abierto = ImGui::CollapsingHeader(
                header.c_str(), ImGuiTreeNodeFlags_DefaultOpen);
            ImGui::SameLine(ImGui::GetWindowContentRegionMax().x - 75.0f);
            if (ImGui::SmallButton("Eliminar")) {
                mapa.eliminarAccion(acc.nombre);
                guardarAccionesJuego();
                ImGui::PopID();
                break;
            }
            if (abierto) {
                for (std::size_t bIdx = 0; bIdx < acc.bindings.size(); ++bIdx) {
                    const BindingEntrada& b = acc.bindings[bIdx];
                    ImGui::PushID(static_cast<int>(bIdx));
                    ImGui::BulletText(
                        "%s : %s (escala=%.2f, comp=%d, zm=%.2f)",
                        nombreDispositivoEntrada(b.dispositivo),
                        b.codigo.c_str(), b.escala, b.componente, b.zonaMuerta);
                    ImGui::SameLine();
                    if (ImGui::SmallButton("X")) {
                        mapa.eliminarBinding(acc.nombre, bIdx);
                        guardarAccionesJuego();
                        ImGui::PopID();
                        break;
                    }
                    ImGui::PopID();
                }

                // Fila para agregar un binding a esta accion.
                ImGui::Indent();
                ImGui::SetNextItemWidth(120.0f);
                ImGui::Combo("##Disp", &nuevoDisp, kDispositivos, 6);
                ImGui::SameLine();
                ImGui::SetNextItemWidth(110.0f);
                ImGui::InputText("##Cod", nuevoCodigo, sizeof(nuevoCodigo));
                ImGui::SameLine();
                if (capturandoAccion == acc.nombre) {
                    ImGui::SmallButton("Pulsa tecla...");
                    if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) {
                        capturandoAccion.clear();
                    } else {
                        for (int k = ImGuiKey_NamedKey_BEGIN;
                             k < ImGuiKey_NamedKey_END; ++k) {
                            const ImGuiKey ik = static_cast<ImGuiKey>(k);
                            if (ik == ImGuiKey_MouseLeft ||
                                ik == ImGuiKey_MouseRight ||
                                ik == ImGuiKey_MouseMiddle)
                                continue;
                            if (ImGui::IsKeyPressed(ik, false)) {
                                const char* kn = ImGui::GetKeyName(ik);
                                if (kn && kn[0] != '\0') {
                                    std::string cod = kn;
                                    for (char& c : cod) {
                                        c = static_cast<char>(std::toupper(
                                            static_cast<unsigned char>(c)));
                                    }
                                    if (cod == "SPACE") cod = "SPACE";
                                    std::snprintf(nuevoCodigo,
                                                  sizeof(nuevoCodigo), "%s",
                                                  cod.c_str());
                                    nuevoDisp = 0;
                                    capturandoAccion.clear();
                                }
                                break;
                            }
                        }
                    }
                } else if (ImGui::SmallButton("Capturar")) {
                    capturandoAccion = acc.nombre;
                }
                ImGui::SameLine();
                ImGui::SetNextItemWidth(55.0f);
                ImGui::InputFloat("##Esc", &nuevaEscala, 0.0f, 0.0f, "%.1f");
                ImGui::SameLine();
                ImGui::SetNextItemWidth(45.0f);
                ImGui::InputInt("##Comp", &nuevoComp, 0);
                ImGui::SameLine();
                if (ImGui::SmallButton("+ Binding") && nuevoCodigo[0] != '\0') {
                    BindingEntrada nb;
                    dispositivoEntradaDesdeNombre(kDispositivos[nuevoDisp],
                                                  nb.dispositivo);
                    nb.codigo = nuevoCodigo;
                    nb.escala = nuevaEscala;
                    nb.componente = std::clamp(nuevoComp, 0, 1);
                    mapa.agregarBinding(acc.nombre, nb);
                    guardarAccionesJuego();
                }
                ImGui::Unindent();
            }
            ImGui::PopID();
        }
    }
    ImGui::EndChild();
    ImGui::End();
}
