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
#include "MainDetalle.h"
#include "VersionMotor.h"
#include "GUI/Escenas/PanelEscenas.h"
#include "GUI/Tema/Escala.h"
#include "Hilos/MotorHilos.h"
#include "Configuracion/UbicacionMotor.h"
#include "Control/AccionesControlEditor.h"
#include "Control/PuenteControlEditor.h"
#include "Diagnosticos/RegistroDiagnosticos.h"
#include "Rendering/Backend/IRenderBackend.h"
#include "Rendering/Estadisticas/EstadisticasCuadro.h"
#include <algorithm>
#include <chrono>

// Bucle principal del editor.
void ejecutarBucle(ContextoEditor& c) {
    // Estado del editor (vive en EjecutarMotor durante toda la ejecucion): los
    // nombres son referencias a sus campos, asi el codigo y las lambdas que
    // lo capturan siguen refiriendo a los mismos objetos.
    Ventana*& auxVentana = c.auxVentana;
    GLFWwindow*& window = c.window;
    GUIManager*& managerOfGUI = c.managerOfGUI;
    GameScene*& scene = c.scene;
    MenuGUI*& mainMenu = c.mainMenu;
    TreeFilesInterface*& treeFilesInterface = c.treeFilesInterface;
    ContentFolderInterface*& contentFolderInterface = c.contentFolderInterface;
    EditorInput*& input = c.input;
    EditorConfig& editorConfig = *c.editorConfig;
    GestorDeProyectos& gestor = *c.gestor;
    std::string& proyectoActual = *c.proyectoActual;
    const ProyectoInicial::Resolucion& arranque = *c.arranque;
    std::vector<ModCargado>& modsCargados = *c.modsCargados;
    bool& menuReflejadoEnFachada = *c.menuReflejadoEnFachada;
    float& FPS = c.FPS;
    bool& imguiGl3Listo = c.imguiGl3Listo;
    const std::string& proyectoCLI = c.argumentos->proyectoCLI;
    const bool& modoJuegoExportado = c.argumentos->modoJuegoExportado;
    (void)auxVentana; (void)window; (void)managerOfGUI; (void)scene; (void)mainMenu; (void)treeFilesInterface; (void)contentFolderInterface; (void)input; (void)editorConfig; (void)gestor; (void)proyectoActual; (void)arranque; (void)modsCargados; (void)menuReflejadoEnFachada; (void)FPS; (void)imguiGl3Listo; (void)proyectoCLI; (void)modoJuegoExportado;
    // Canal de control para herramientas locales (FunshiCLI: editor.play,
    // editor.keys, editor.screenshot...). Solo en el editor, no en un juego
    // exportado; FUNSHI_CONTROL_EDITOR=0 lo apaga.
    ControlEditor::AccionesControlEditor::Destinos destinosControl;
    destinosControl.orquestador = &orquestadorDeGUI;
    destinosControl.input = [&scene]() -> InputScripts* {
        return scene ? &scene->getInputScripts() : nullptr;
    };
    destinosControl.proyecto = [&gestor]() { return gestor.proyectoActual(); };
    destinosControl.escena = [&gestor]() {
        return gestor.proyectoActual().empty() ? std::string() : gestor.escenaActual().nombre;
    };
    destinosControl.diagnosticos = [](std::size_t limite) {
        return RegistroDiagnosticos::global().ultimos(limite);
    };
    destinosControl.moverMouseAbsoluto = [&window](float x, float y) {
        if (window) glfwSetCursorPos(window, static_cast<double>(x), static_cast<double>(y));
        if (ImGui::GetCurrentContext()) {
            ImGui::GetIO().AddMousePosEvent(x, y);
        }
    };
    destinosControl.botonMouseVentana = [](int boton, bool pulsado) {
        if (ImGui::GetCurrentContext() && boton >= 0 && boton < 5) {
            ImGui::GetIO().AddMouseButtonEvent(boton, pulsado);
        }
    };
    destinosControl.resolverCentroWidget = [&scene](const std::string& nombre,
                                                    float& outX, float& outY) {
        return scene && scene->resolverCentroWidgetCanvas(nombre, outX, outY);
    };
    ControlEditor::AccionesControlEditor accionesControl(std::move(destinosControl));
    ControlEditor::PuenteControlEditor puenteControl(accionesControl);
    {
        const char* apagado = std::getenv("FUNSHI_CONTROL_EDITOR");
        const bool habilitado = !(apagado && std::string(apagado) == "0");
        if (habilitado && !modoJuegoExportado) {
#ifdef FUNSHI_VERSION_STR
            const std::string versionMotor = FUNSHI_VERSION_STR;
#else
            const std::string versionMotor;
#endif
            std::string errorControl;
            if (puenteControl.abrir(UbicacionMotor::archivoRegistroHerramienta("engine-control"),
                                    versionMotor, errorControl)) {
                std::cout << "[control] canal de control en 127.0.0.1:" << puenteControl.puerto()
                          << std::endl;
            } else {
                std::cerr << "[control] sin canal de control: " << errorControl << std::endl;
            }
        }
    }
    const auto leerVentana = [&window](int& ancho, int& alto, std::vector<unsigned char>& rgba) {
        glfwGetFramebufferSize(window, &ancho, &alto);
        return Rendering::Backend::activeBackend().readWindowPixels(ancho, alto, rgba);
    };

    while (!glfwWindowShouldClose(window)) //BUCLE PRINCIPAL
    {
        // Se despachan los eventos primero: las callbacks (teclado/mouse, el
        // toggle de E/clic derecho, etc.) se ejecutan AL INICIO del frame en
        // vez de esperar el sleep de limitFPS, que antes iba primero y sumaba
        // hasta un frame (~16ms) de latencia a la reaccion del editor.
        glfwPollEvents();
        // Pedidos del canal de control: antes de reflejar el estado del
        // orquestador en la escena, asi un play o una tecla valen este cuadro.
        puenteControl.alComenzarCuadro();

#ifdef FUNSHI_CEF
        // Bucle de mensajes del motor web (external_message_pump): una vez por
        // frame, en el hilo principal. Sin CEF es no-op.
        WebUIRuntime::bombear();
#endif

        Time::limitFPS(FPS);
        deltaTime = Time::getDeltaTime();

        // Movimiento continuo de la camara solo cuando el espacio activo es Escena.
        if (managerOfGUI->espacioActivo() == EspacioTrabajoEditor::Escena) {
            input->aplicarMovimiento(deltaTime);
        }

        // La apariencia se aplica por eventos (EditorEventBus/AparienciaCambio)
        // cuando el usuario la cambia en Opciones; ya no se relee el menu y se
        // reaplica estilo/fondo cada frame.

        // El estado de simulacion de la escena es un reflejo del orquestador: lo
        // piden las teclas y los controles del menu, y aca se escribe una sola
        // vez por frame. La pausa y el modo se reflejan aparte porque
        // congela fisica y scripts sin tocar `start` (asi no se dispara la
        // limpieza de play->editor).
        scene->setStart(orquestadorDeGUI.enSimulacion());
        scene->setModoJuego(orquestadorDeGUI.enModoJuego());
        scene->setSimulacionPausada(orquestadorDeGUI.simulacionPausada());
        if (orquestadorDeGUI.consumirSolicitudOcultarEditor()) {
            if (managerOfGUI->espacioActivo() != EspacioTrabajoEditor::Escena) {
                managerOfGUI->setEspacioActivo(EspacioTrabajoEditor::Escena);
            }
            scene->setMenuActivo(false);
        }
        if (orquestadorDeGUI.consumirSolicitudMostrarEditor() && !modoJuegoExportado) {
            if (managerOfGUI->espacioActivo() != EspacioTrabajoEditor::Escena) {
                managerOfGUI->setEspacioActivo(EspacioTrabajoEditor::Escena);
            }
            scene->habilitarEditorInmediato();
            input->descartarDeltaLook();
        }
        input->aplicarModoCursor(window);
        if (orquestadorDeGUI.consumirSolicitudReset())
            scene->solicitarResetSimulacion();

        // GameScene::update() se llama siempre: adentro cada bloque se auto-gatea
        // por start (fisicas, scripts, cola de compilacion solo corren en play).
        // Gatearlo desde aca hacia afuera dejaba inalcanzable el bloque de
        // transicion play->editor (limpieza de audio, desconexion de servicios y
        // cola) porque ese bloque vive en el flanco de bajada, que solo se evalua
        // con update() corriendo; ademas previousStart quedaba pegado en true y
        // el segundo arranque no disparaba su flanco de subida.
        scene->update(deltaTime);

        // Cierre del juego pedido desde un script (servicios->cerrarJuego()):
        // en juego exportado cierra la ventana limpiamente; en editor detiene Play.
        if (MotorScript::consumirSolicitudCierreJuego()) {
            if (modoJuegoExportado) {
                glfwSetWindowShouldClose(window, GLFW_TRUE);
            } else if (orquestadorDeGUI.enSimulacion()) {
                orquestadorDeGUI.manejarTeclaSimulacion(
                    OrquestadorEstadoGUI::TeclaSimulacion::Stop);
            }
        }

        // Actualizacion de los mods cargados: una vez por frame, cada mod que
        // implemente update() recibe el delta del frame. El nombre del
        // proyecto se refresca aqui porque puede cambiar desde el menu de
        // inicio (los mods lo leen de la tabla de servicios).
        CargadorMods::actualizar(modsCargados, deltaTime);
        FunshiMods::fijarNombreProyecto(gestor.proyectoActual().c_str());

        // Limpieza del framebuffer de la ventana con el color de fondo vigente
        // (setClearColor). El backend lo limpia y queda el default framebuffer
        // listo para ImGui y la pasada de la escena. El color sale del perfil
        // de apariencia de la escena, el mismo que usa el juego exportado.
        {
            float fondo[3];
            scene->colorFondo(fondo);
            FondoEscena::limpiar(Rendering::Backend::activeBackend(), fondo);
        }

            // El frame del renderer solo si el backend arranco: con
            // ImGui_ImplOpenGL3_Init() fallido no hay backend data y en Release
            // (sin IM_ASSERT) NewFrame desreferencia un puntero nulo.
            if (imguiGl3Listo)
                ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplGlfw_NewFrame();
            // Escala nueva (otro monitor u Opciones): el estilo se rearma fuera
            // del frame, antes de NewFrame.
            if (EscalaInterfaz::tomarCambio()) TemaEditor::reaplicarEstilo();
            ImGui::NewFrame();

            // Carga diferida de imgui.ini: DESPUÉS de NewFrame para que g.Windows
            // contenga las ventanas del nuevo proyecto (con stateGUI restaurado).
            gestor.procesarCargaIniDiferida();
            // ConfiguracionProyecto.json y Escenas.json pueden cambiar fuera del editor.
            gestor.revisarArchivosExternosProyecto(deltaTime);

            //Obtenemos El tam del Frame De La ventana en X y Y
            glfwGetFramebufferSize(window, &ventanaWidthEjeX, &ventanaHeightEjeY);     

            auxVentana->redimension(ventanaWidthEjeX, ventanaHeightEjeY);                
            // Interfaz de inicio (paquete MenuGUI): main solo conversa con la
            // fachada. ApplicationStateMachine es la fuente de verdad del
            // estado (MainMenu = menu visible, Editing = editor) y los dos
            // flujos que la cambian son: Escape (callback, Editing -> MainMenu)
            // y el boton "Iniciar Estudio" (ConsultarCierre, MainMenu ->
            // Editing). Por frame: se consulta el cierre (consumo unico), se
            // transiciona y se refleja la decision de la maquina en la fachada.
            if (mainMenu->ConsultarCierre()) {  // "Iniciar Estudio"
                // main solo conversa con la fachada (pregunta si el menu pidio
                // cerrarse); la DECISION de transicion MainMenu -> Editing vive
                // en el orquestador, que ademas guarda el resultado por frame.
                if (orquestadorDeGUI.iniciarEstudio()) {
                    // Al entrar al editor se enciende el modo editor: los
                    // paneles (explorador, jerarquia, settings) quedan visibles
                    // en vez de esperar a apretar E o seleccionar un objeto
                    // (antes solo aparecia la vista 3D "navegacion libre" y el
                    // browser parecia no existir).
                    scene->setMenuActivo(true);
                    // El explorador se abre aunque la config del proyecto lo
                    // tenga persistido cerrado: sin el arbol no hay forma de
                    // navegar las carpetas ni de que muestre su contenido el
                    // panel "ShowFolder" (que se auto-oculta sin seleccion).
                    // Al salir, la config recoge el estado real y lo persiste.
                    managerOfGUI->setEstadoVentana(WindowNames::BrowseFile, true);
                    gestor.enfocarVistaEscenaAlEntrar();
                    // Actualizar proyecto actual en el menu bar para exportación
                    gestor.reflejarProyectoEnMenuBar();
                    // Se descarta el delta de look acumulado del clic en
                    // "Iniciar Estudio": sin esto el primer movimiento del
                    // mouse "teletransporta" el look y la camara queda mirando
                    // al cielo (la grilla nunca se ve).
                    input->descartarDeltaLook();
                    // Estado inicial del cursor al entrar al editor: visible
                    // (interfaces activas). E / clic derecho lo atrapan.
                    input->aplicarModoCursor(window);
                }
            }

            // Sincronizacion con guardia de cambio: SetMenuActivo(true) reinicia
            // la vista del menu a Principal, asi que solo se aplica cuando la
            // maquina efectivamente cambio de estado (evita sacar al usuario de
            // las sub-vistas Opciones/ConfigProyecto en cada frame). La decision
            // la da el orquestador de GUI (unica fuente de verdad), no un
            // appStateMachine.is() suelto aqui.
            // Reflejo por frame: main pregunta al ORQUESTADOR (no a la maquina
            // a pelo) que GUI este frame es la correcta. Esta es la unica
            // fuente de verdad para la fachada; la maquina interna no se filtra
            // al paquete MenuGUI.
            const bool menuDebeEstarAbierto =
                orquestadorDeGUI.menuDebeEstarVisible();
            if (menuDebeEstarAbierto != menuReflejadoEnFachada) {
                mainMenu->SetMenuActivo(menuDebeEstarAbierto);
                if (menuDebeEstarAbierto) mainMenu->invalidarCacheProyectos();
                menuReflejadoEnFachada = menuDebeEstarAbierto;
            }

            // La sensibilidad del mouse look se aplica por eventos
            // (EditorEventBus/SensibilidadCambio) cuando cambia en Opciones;
            // ya no se relee el menu y se escribe en la escena cada frame.

            // Ciclo de vida de proyectos confirmado desde el menu (editar
            // nombre, elegir/conmutar proyecto): el gestor guarda el estado del
            // activo, renombra en disco si corresponde y entra al destino.
            gestor.sincronizarProyectoDesdeMenu();

            // Eliminacion de proyecto confirmada desde el modal del menu.
            gestor.eliminarProyectoDesdeMenu();

            // Importacion pedida desde Configurar proyecto (copia en disco).
            gestor.importarProyectoDesdeMenu();

            if (mainMenu->ConsultarMenu()) {
                // Refresco acotado por tiempo y mtime para no escanear disco ni
                // parsear JSON en cada frame mientras el menu esta visible.
                mainMenu->refrescarProyectosSiCorresponde();
                mainMenu->Renderizar();             // la vista dibuja la vista activa del modelo
            }

            // La escena corre en Editing y en ambos modos de simulacion; el
            // menu visible la detiene y dibuja solo.
            const bool sceneRunning =
                orquestadorDeGUI.escenaDebeCorrer();

            // Estado actual de los paneles para las casillas del menu
            // "Ventanas" (incluye cierres con 'X' del frame anterior).
            managerOfGUI->sincronizarVentanasMenu(
                scene->getVentanaCamarasAbierta());

            // Guardado diferido de la config general: los cambios en vivo de
            // Opciones (apariencia/idioma/sensibilidades) quedaron encolados por
            // sus handlers y aca se vuelcan como maximo una vez cada
            // kIntervaloEscritura (la ultima edicion persiste al salir aunque
            // no llegue a volcarse, porque guardarProyectoCompleto() guarda).
            editorConfig.volcarGuardadoGeneral();

            if (sceneRunning) {
                // En modo juego siempre volvemos al espacio Escena.
                if (scene->isModoJuego() &&
                    managerOfGUI->espacioActivo() != EspacioTrabajoEditor::Escena) {
                    managerOfGUI->setEspacioActivo(EspacioTrabajoEditor::Escena);
                }

                // Atajos globales Ctrl+1 a Ctrl+4 para cambiar de espacio.
                const ImGuiIO& ioEspacio = ImGui::GetIO();
                if (!scene->isModoJuego() && ioEspacio.KeyCtrl && !ioEspacio.WantTextInput) {
                    if (ImGui::IsKeyPressed(ImGuiKey_1))
                        managerOfGUI->setEspacioActivo(EspacioTrabajoEditor::Escena);
                    else if (ImGui::IsKeyPressed(ImGuiKey_2))
                        managerOfGUI->setEspacioActivo(EspacioTrabajoEditor::Animaciones);
                    else if (ImGui::IsKeyPressed(ImGuiKey_3))
                        managerOfGUI->setEspacioActivo(EspacioTrabajoEditor::Sprites);
                    else if (ImGui::IsKeyPressed(ImGuiKey_4))
                        managerOfGUI->setEspacioActivo(EspacioTrabajoEditor::Efectos);
                }

                const EspacioTrabajoEditor espacioActual =
                    managerOfGUI->espacioActivo();
                if (espacioActual == EspacioTrabajoEditor::Escena) {
                    ImGui::PushStyleVar(
                        ImGuiStyleVar_Alpha,
                        scene->alphaEditorGUI());
                    managerOfGUI->getDockSpaceGUI()->printGUI();
                    ImGui::BeginDisabled(scene->isModoJuego() ||
                                         !scene->isEditorGUIVisible());
                    treeFilesInterface->printGUI();
                    contentFolderInterface->printGUI();
                    ImGui::EndDisabled();
                    ImGui::PopStyleVar();
                    scene->gameScene();
                    // Paneles que aportan los mods cargados: cada uno es una
                    // ventana propia que el motor dibuja alrededor del callback
                    // que entrego el mod.
                    managerOfGUI->getPanelesModsGUI()->printGUI();
                    managerOfGUI->getDockSpaceGUI()->repararVentanasFlotantes();
                    managerOfGUI->getDockSpaceGUI()
                        ->aplicarRestauracionTabsSiPendiente();
                    gestor.aplicarFocoVistaEscenaSiPendiente();
                } else {
                    // Espacios de trabajo a pantalla completa: ocultan el
                    // DockSpace y paneles de Escena, dejando las franjas fijas
                    // del editor (menu, herramientas, estado) y el editor
                    // elegido ocupando el area libre del viewport.
                    managerOfGUI->getMenuBarGUI()->printGUI();
                    const ImGuiViewport* vp = ImGui::GetMainViewport();
                    const float altoEspacio = std::max(100.0f, vp->WorkSize.y);
                    if (espacioActual == EspacioTrabajoEditor::Animaciones) {
                        managerOfGUI->getEditorAnimacionesGUI()
                            ->renderizarPantallaCompleta(
                                vp->WorkPos.x, vp->WorkPos.y, vp->WorkSize.x,
                                altoEspacio);
                    } else if (espacioActual == EspacioTrabajoEditor::Sprites) {
                        managerOfGUI->getEditorSpritesGUI()
                            ->renderizarPantallaCompleta(
                                vp->WorkPos.x, vp->WorkPos.y, vp->WorkSize.x,
                                altoEspacio);
                    } else if (espacioActual == EspacioTrabajoEditor::Efectos) {
                        managerOfGUI->getEditorEfectosGUI()
                            ->renderizarPantallaCompleta(
                                vp->WorkPos.x, vp->WorkPos.y, vp->WorkSize.x,
                                altoEspacio);
                    }
                }
                if (PanelEscenas* panelEscenas =
                        managerOfGUI->getPanelEscenasGUI()) {
                    panelEscenas->procesarOperacionDiferida();
                }
            }
            // El estado abierto/cerrado del menu de inicio lo gobierna el
            // modelo del paquete MenuGUI (MenuModel), no un bool suelto de main.

        // Sidebar de radio de orbita (editor oculto + clic derecho): solo en Escena.
        if (!scene->isModoJuego() &&
            managerOfGUI->espacioActivo() == EspacioTrabajoEditor::Escena)
            managerOfGUI->getSidebarOrbitaGUI()->dibujar(input->estadoOrbita());

        ImGui::Render();
        // Mismo guardia que NewFrame: sin backend, RenderDrawData tambien
        // desreferencia el puntero nulo del backend data.
        if (imguiGl3Listo)
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        // ImGui cambia el estado de GL por su cuenta (programa, mezcla,
        // texturas): el backend olvida lo que tenia anotado.
        Rendering::Backend::activeBackend().invalidarEstadoCacheado();

        // Capturas pendientes y avances de cuadros del canal de control: con el
        // cuadro ya dibujado y antes de mostrarlo.
        puenteControl.alTerminarCuadro(leerVentana);

        glfwSwapBuffers(window);
        {
            // Estadisticas: el cuadro termina al mostrarse.
            static auto finAnterior = std::chrono::steady_clock::now();
            const auto ahora = std::chrono::steady_clock::now();
            Rendering::Estadisticas::global().cerrarCuadro(
                std::chrono::duration<float, std::milli>(ahora - finAnterior).count());
            finAnterior = ahora;
        }    
    }
    puenteControl.cerrar();
}

// Cierre ordenado: guardado, scripts, motor web, mods, ImGui y GLFW.
int cerrarEditor(ContextoEditor& c) {
    // Estado del editor (vive en EjecutarMotor durante toda la ejecucion): los
    // nombres son referencias a sus campos, asi el codigo y las lambdas que
    // lo capturan siguen refiriendo a los mismos objetos.
    Ventana*& auxVentana = c.auxVentana;
    GLFWwindow*& window = c.window;
    GUIManager*& managerOfGUI = c.managerOfGUI;
    GameScene*& scene = c.scene;
    MenuGUI*& mainMenu = c.mainMenu;
    TreeFilesInterface*& treeFilesInterface = c.treeFilesInterface;
    ContentFolderInterface*& contentFolderInterface = c.contentFolderInterface;
    EditorInput*& input = c.input;
    EditorConfig& editorConfig = *c.editorConfig;
    GestorDeProyectos& gestor = *c.gestor;
    std::string& proyectoActual = *c.proyectoActual;
    const ProyectoInicial::Resolucion& arranque = *c.arranque;
    std::vector<ModCargado>& modsCargados = *c.modsCargados;
    bool& menuReflejadoEnFachada = *c.menuReflejadoEnFachada;
    float& FPS = c.FPS;
    bool& imguiGl3Listo = c.imguiGl3Listo;
    const std::string& proyectoCLI = c.argumentos->proyectoCLI;
    const bool& modoJuegoExportado = c.argumentos->modoJuegoExportado;
    (void)auxVentana; (void)window; (void)managerOfGUI; (void)scene; (void)mainMenu; (void)treeFilesInterface; (void)contentFolderInterface; (void)input; (void)editorConfig; (void)gestor; (void)proyectoActual; (void)arranque; (void)modsCargados; (void)menuReflejadoEnFachada; (void)FPS; (void)imguiGl3Listo; (void)proyectoCLI; (void)modoJuegoExportado;

    // Sin proyecto elegido (primer arranque cerrado desde el menu sin entrar
    // al estudio) ninguna ruta debe escribir bajo un "Nuevo Proyecto" fantasma:
    // el gestor no toca nada con proyecto vacio. Con proyecto, guarda
    // escena + manifiesto + config del proyecto (misma rutina que Ctrl+S).
    scene->cerrarSimulacionAntesDeGuardar();
    gestor.guardarProyectoCompleto(/*forzarGuardarEscena=*/false);

    // Apagado ordenado de los scripts antes de salir: primero se liberan las
    // referencias globales JNI de las instancias y luego se apaga el JVM
    // (DestroyJavaVM). Sin esto LeakSanitizer reporta cientos de bloques
    // internos del JVM (nmethods, oopmaps, metaspace) como fugas al cerrar.
    scene->descargarScripts();
    ScriptRuntime::apagarScripts();

    // Apagado de los mods antes de destruir escena, GUI e ImGui: cada mod
    // recibe shutdown() mientras los recursos que pudo consultar siguen vivos.
    CargadorMods::descargar(modsCargados);
    FunshiMods::inyectarEscenaMods(nullptr);
    FunshiMods::fijarContextoImGui(nullptr);

    // Drenar escrituras asincronas de guardado y cerrar el pool compartido
    // antes de destruir escena/GUI.
    MotorScript::esperarGuardadosUsuarioPendientes();
    MotorHilos::apagarCompartido();

    // Liberacion en orden inverso a la construccion mientras el contexto GL
    // sigue activo: primero entrada, luego escena (renderer, audio, vigilante
    // de cambios y vistas web) y por ultimo GUI (terminal PTY, exportador,
    // vigilante de archivos e iconos).
    delete input;
    input = nullptr;

    delete scene;
    scene = nullptr;

    delete managerOfGUI;
    managerOfGUI = nullptr;
    mainMenu = nullptr;
    treeFilesInterface = nullptr;
    contentFolderInterface = nullptr;

    // Apagado del motor web (CefShutdown): despues de destruir GameScene
    // (que libera las vistas) y antes de cerrar ImGui y la ventana GL.
#ifdef FUNSHI_CEF
    WebUIRuntime::apagar();
#endif

    // Shutdown solo con backend vivo: ImGui_ImplOpenGL3_Shutdown() desreferencia
    // el backend data y en Release no hay assert que lo frene.
    if (imguiGl3Listo)
        ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    // Liberar recursos internos del backend grafico antes de destruir el contexto GL.
    Rendering::Backend::activeBackend().shutdown();

    delete auxVentana;
    auxVentana = nullptr;
    window = nullptr;

    glfwTerminate();
#if FUNSHI_ASAN_ACTIVO
    std::cout << std::flush;
    std::cerr << std::flush;
    std::_Exit(0);
#else
    return 0;
#endif
}
