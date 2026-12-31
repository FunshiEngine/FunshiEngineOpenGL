# Flujo de Arranque, Bucle Principal, Estados, Entrada y GUI — FunshiEngineOpenGL

**Español** · [English](FlujoArranqueYBucle.en.md) · [Português](FlujoArranqueYBucle.pt.md) · [Русский](FlujoArranqueYBucle.ru.md) · [Deutsch](FlujoArranqueYBucle.de.md) · [日本語](FlujoArranqueYBucle.ja.md)

Documentación técnica paso a paso de los tres puntos de entrada del motor, el ciclo por cuadro, la máquina de estados, el procesamiento de entrada, el menú MVP, el bus de eventos del editor, la localización y el sistema de comandos Undo/Redo.

---

## 1. Secuencia de Arranque y Cierre del Editor (`main.cpp`)

Ubicación: `src/main.cpp`, `src/MainDetalle.h`, `src/MainArranque.cpp`, `src/MainGUI.cpp`, `src/MainBucle.cpp`, `src/Ventana.{h,cpp}`, `src/EngineTime.{h,cpp}`.

```mermaid
sequenceDiagram
    participant OS as "OS (main / WinMain)"
    participant ARR as "MainArranque.cpp"
    participant VEN as "Ventana + GLFuncs"
    participant GUI as "GUIManager"
    participant GS as "GameScene"
    participant INP as "EditorInput"
    participant CFG as "EditorConfig + GestorDeProyectos"
    participant MOD as "GestorMods + CargadorMods"
    participant MGUI as "MainGUI.cpp (ImGui)"
    participant BUC as "MainBucle.cpp"

    OS->>ARR: prepararArranque(argc, argv, argumentos)
    Note over ARR: 1. CEF ejecutarSubproceso() si FUNSHI_CEF (sale si >= 0)<br/>2. CEF inicializar(), set_terminate(), Hilos::fijarHiloPrincipal()<br/>3. Parsear --proyecto / --juego / --abrir / *.fnep / JuegoExportado.json<br/>4. redirigirSalidaALog() a logs/FunshiEngineGL_#lt;UTC#gt;.log<br/>5. UbicacionMotor::anotarEsteProceso()
    ARR-->>OS: ArgumentosEditor

    OS->>VEN: auxVentana->initVentana()
    Note over VEN: GLFW init -> GL 4.3 Core 4x MSAA -> fallback 3.3 Core 4x -> 3.3 Core 0x<br/>activeBackend().init() + diagnosticoGPU() + registrarCapacidadesGrafico()

    OS->>GUI: new GUIManager(window)
    Note over GUI: Crea FileManager, MenuGUI, DockSpace, paneles, IconosGUI,<br/>PortapapelesSistema, ReceptorDropGlfw y suscribe EditorEventBus

    OS->>GS: new GameScene(managerOfGUI, activeBackend())
    Note over GS: Crea SceneRegistry, PhysicsEngine, AssetManager, TextureManager,<br/>GestorShaders, SceneRenderer, EditorController, SceneSerializer, AudioEngine

    OS->>INP: new EditorInput(scene, &appStateMachine, &orquestadorDeGUI, estadoInterfaz)
    OS->>CFG: Time::start(), migrarDatosDesdeRutaOriginal(), cargarGeneral(), asegurarEstructuraBase()
    OS->>CFG: ProyectoInicial::resolver() -> GestorDeProyectos
    OS->>MOD: GestorMods::descubrir(Motor) -> CargadorMods::cargar()
    OS->>CFG: prepararProyectoAlArrancar() (si hay proyecto CLI/.fnep)
    OS->>INP: registrarCallbacks(window) + aplicarModoCursor(window)
    Note over INP: Precede a ImGui_ImplGlfw_InitForOpenGL, que encadena sus callbacks sobre los de EditorInput

    OS->>MGUI: configurarGUI(ContextoEditor)
    Note over MGUI: ImGui::CreateContext(), FuentesEditor::cargar(),<br/>suscribir EditorEventBus, DockingEnable, gestor.aplicarImguiIniDelProyectoActual(),<br/>TemaEditor::aplicarEstilo(), ImGui_ImplGlfw/OpenGL3_Init,<br/>loadScene() si hay proyecto activo

    OS->>BUC: ejecutarBucle(ContextoEditor)
    BUC-->>OS: glfwWindowShouldClose == true
    OS->>BUC: cerrarEditor(ContextoEditor)
```

### Paso a paso técnico del arranque y cierre

1. **Punto de entrada (`main.cpp`)**: en Windows `WinMain` convierte `GetCommandLineW` mediante `CommandLineToArgvW` y `WideCharToMultiByte(CP_ACP)` antes de delegar en `EjecutarMotor(argc, argv)`.
2. **Pre-inicialización (`MainArranque.cpp::prepararArranque`)**:
   - Bajo `FUNSHI_CEF`, ejecuta `WebUIRuntime::ejecutarSubproceso(argc, argv)` antes de abrir ventana, logs o OpenGL; si el retorno es `>= 0` termina de inmediato (proceso hijo de Chromium).
   - Instala `std::set_terminate(registrarExcepcionNoCapturada)` y registra el hilo principal (`Hilos::fijarHiloPrincipal()`).
   - Resuelve argumentos (`--proyecto`, `--juego`, `--abrir`, `*.fnep`) y `JuegoExportado.json` si existe junto al ejecutable.
   - Redirige `stdout`/`stderr` mediante `freopen` hacia el primer directorio escribible de `RutasLog::candidatas()`.
3. **Creación de ventana y contexto (`Ventana::initVentana`)**:
   - Solicita OpenGL **4.3 Core** (`GLFW_OPENGL_FORWARD_COMPAT`, 4× MSAA). Si falla, reintenta **3.3 Core** con 4× MSAA y luego **3.3 Core** sin MSAA.
   - Carga los punteros GL vía `Rendering::Backend::activeBackend().init()` (`GLFuncs::init()`) y consulta `CapacidadesGrafico` (`registrarCapacidadesGrafico()`).
   - `Ventana::capturarEstado()` y `Ventana::restaurarEstado(EstadoVentana)` permiten guardar y restablecer resolución, posición, pantalla completa, estado maximizado y VSync al entrar y salir del modo Play en el editor.
4. **Encadenamiento de callbacks**: `EditorInput::registrarCallbacks(window)` se ejecuta **antes** de `ImGui_ImplGlfw_InitForOpenGL(window, true)`; ImGui instala sus wrappers encima de esos callbacks y reenvía cada evento a `EditorInput`.
5. **Cierre ordenado (`MainBucle.cpp::cerrarEditor`)**:
   1. `scene->cerrarSimulacionAntesDeGuardar()` y `gestor.guardarProyectoCompleto(false)` (solo guarda escena si hay cambios pendientes).
   2. `scene->descargarScripts()` y `ScriptRuntime::apagarScripts()` (cancela y espera `TareasScript` y cierra la JVM).
   3. `CargadorMods::descargar(modsCargados)` en orden inverso al de carga.
   4. Drenaje de guardados de usuario (`esperarGuardadosUsuarioPendientes()`) y `MotorHilos::apagarCompartido()`.
   5. Destrucción en orden inverso: `delete input` → `delete scene` → `delete managerOfGUI`.
   6. `WebUIRuntime::apagar()`, cierre de backends ImGui (`OpenGL3`, `Glfw`, `DestroyContext`), `backend.shutdown()`, `delete auxVentana`, `glfwTerminate()`.

---

## 2. Puntos de Entrada Standalone (`Runtime/`)

Ubicación: `src/Runtime/NucleoRuntimeJuego.{h,cpp}`, `src/Runtime/main_juego.cpp`, `src/Runtime/Android/MainAndroid.cpp`, `src/Runtime/Android/GestorAssetsAndroid.{h,cpp}`.

```mermaid
flowchart TD
    subgraph DESKTOP ["Runtime Desktop (main_juego.cpp)"]
        D1["WebUIRuntime::ejecutarSubproceso()"]
        D2["Log UTC + Hilos::fijarHiloPrincipal() + setHotReloadHabilitado(false)"]
        D3["ConfigJuegoExportado::leer(JuegoExportado.json)"]
        D4["Ventana (GL 4.3 Core / 3.3 Core) + ImGui (sin Docking, IniFilename=nullptr)"]
        D5["GameScene(nullptr, activeBackend())"]
        D6["CatalogoEscenasJuego::leerExportado() + InputActions.json + Rendimiento.json"]
        D7["ApplicationState::Playing + EditorInput + setModoSoloJuego(true) + registrarCallbacks()"]
        D8["WebUIRuntime::inicializar() (FUNSHI_CEF)"]
        D9["Bucle glfwPollEvents -> update -> gameScene -> swap"]
    end

    subgraph ANDROID ["Runtime Android (MainAndroid.cpp)"]
        A0["JNI_OnLoad -> BackendJava::adoptarJvmExterna(vm)"]
        A1["android_main -> FUNSHI_SAVE_DIR = internalDataPath"]
        A2["GestorAssetsAndroid::sincronizarAssetsADisco() vía funshi_manifest.txt + funshi_build_id.txt"]
        A3["APP_CMD_INIT_WINDOW -> EGL + OpenGL ES 3.0 + ImGui (#version 300 es)"]
        A4["NucleoRuntimeJuego::iniciar(directorioDatos)"]
        A5["ALooper_pollOnce + procesarEntradaTactil + actualizarMargenesSeguros"]
        A6["NucleoRuntimeJuego::pasoFrame(dt, w, h) + eglSwapBuffers"]
    end

    D1 --> D2 --> D3 --> D4 --> D5 --> D6 --> D7 --> D8 --> D9
    A0 --> A1 --> A2 --> A3 --> A4 --> A5 --> A6
```

- **`NucleoRuntimeJuego`** encapsula el núcleo portable del juego exportado: carga `JuegoExportado.json`, `CatalogoEscenasJuego`, `InputActions.json` (con perfil de usuario sobreescribible) y `Rendimiento.json`; traduce `AccionToque` multi-táctil (puntero 0 a ratón/UI y todos los punteros a `TOUCH_POINTER_<id>`) y aplica márgenes seguros de pantalla (`fijarMargenesSegurosUI`).

---

## 3. Bucle Principal por Cuadro (`MainBucle.cpp`)

Ubicación: `src/MainBucle.cpp::ejecutarBucle`, `src/EngineTime.{h,cpp}`.

```mermaid
flowchart TD
    S1["1. glfwPollEvents() — callbacks Input y Drop"]
    S2["2. puenteControl.alComenzarCuadro() — comandos UDP CLI (hasta 64)"]
    S3["3. WebUIRuntime::bombear() — CefDoMessageLoopWork si FUNSHI_CEF"]
    S4["4. Time::limitFPS(60) + deltaTime = Time::getDeltaTime()"]
    S5["5. input->aplicarMovimiento(deltaTime) si espacio == Escena"]
    S6["6. Sincronizar OrquestadorEstadoGUI -> GameScene (start, modoJuego, pausa, reset, cursor)"]
    S7["7. scene->update(deltaTime) — siempre corre para flancos Play/Stop"]
    S8["8. MotorScript::consumirSolicitudCierreJuego() + CargadorMods::actualizar(dt)"]
    S9["9. FondoEscena::limpiar(backend, fondo) — limpia color y profundidad"]
    S10["10. ImGui NewFrame (reaplica TemaEditor si EscalaInterfaz::tomarCambio)"]
    S11["11. gestor.procesarCargaIniDiferida() + revisarArchivosExternosProyecto(dt)"]
    S12["12. glfwGetFramebufferSize -> auxVentana->redimension(w, h)"]
    S13["13. Comprobar mainMenu->ConsultarCierre() + sincronizar visibilidad del menú"]
    S14["14. gestor.sincronizarProyectoDesdeMenu / eliminar / importar"]
    S15{"15. ¿Menú activo o Escena?"}
    S16["mainMenu->Renderizar()"]
    S17["Espacio Escena: DockSpace + TreeFiles + ContentFolder + scene->gameScene() + PanelesMods"]
    S18["Espacio Animaciones / Sprites / Efectos: MenuBar + renderizarPantallaCompleta()"]
    S19["16. sidebarOrbitaGUI->dibujar() + ImGui::Render() + RenderDrawData()"]
    S20["17. puenteControl.alTerminarCuadro(leerVentana) — capturas PNG y step"]
    S21["18. glfwSwapBuffers(window) + Estadisticas::global().cerrarCuadro(ms)"]

    S1 --> S2 --> S3 --> S4 --> S5 --> S6 --> S7 --> S8 --> S9 --> S10 --> S11 --> S12 --> S13 --> S14 --> S15
    S15 -->|"MainMenu"| S16 --> S19
    S15 -->|"Escena"| S17 --> S19
    S15 -->|"Otros espacios"| S18 --> S19
    S19 --> S20 --> S21 --> S1
```

---

## 4. Máquina de Estados y Orquestador (`States/`)

Ubicación: `src/States/ApplicationStateMachine.{h,cpp}`, `src/States/OrquestadorEstadoGUI.{h,cpp}`.

```mermaid
stateDiagram-v2
    [*] --> MainMenu : Inicio normal
    [*] --> Editing : --proyecto / *.fnep
    [*] --> Playing : --juego / JuegoExportado.json

    MainMenu --> Editing : iniciarEstudio()
    Editing --> MainMenu : manejarTeclaEscape()

    Editing --> Debugging : manejarTeclaSimulacion(Depuracion / F5)
    Editing --> Playing : manejarTeclaSimulacion(Juego) / iniciarJuego()

    Debugging --> Debugging : F6 (alterna simulacionPausada_) / Reset (solicitudReset_)
    Playing --> Playing : F6 (alterna simulacionPausada_) / Reset (solicitudReset_)

    Debugging --> Editing : manejarTeclaSimulacion(Stop / F7)
    Playing --> Editing : manejarTeclaSimulacion(Stop / F7)

    MainMenu --> Exiting : Cierre de ventana
    Editing --> Exiting : Cierre de ventana
    Debugging --> Exiting : Cierre de ventana
    Playing --> Exiting : Cierre de ventana
    Exiting --> [*]
```

### Reglas exactas de `OrquestadorEstadoGUI`

| Método / Consulta | Comportamiento |
|---|---|
| `iniciarEstudio()` | Transiciona `MainMenu -> Editing`; devuelve `true` solo cuando hubo cambio de estado |
| `manejarTeclaEscape()` | Sin efecto durante `Debugging` o `Playing` (la tecla `Escape` llega al juego); desde `Editing` limpia `solicitudMostrarEditor_` y transiciona a `MainMenu` |
| `manejarTeclaSimulacion(Depuracion \| Juego)` | Solo desde `Editing`: pone `simulacionPausada_ = false`, activa `solicitudOcultarEditor_ = true` y cambia a `Debugging` o `Playing` |
| `manejarTeclaSimulacion(Pausa)` | En simulación (`Debugging` o `Playing`), invierte `simulacionPausada_` sin cambiar `ApplicationState` |
| `manejarTeclaSimulacion(Stop)` | En simulación, limpia pausa, activa `solicitudMostrarEditor_ = true` y regresa a `Editing` |
| `manejarTeclaSimulacion(Reset)` / `solicitarReset()` | En simulación, activa bandera de consumo único `solicitudReset_` |
| `consumirSolicitud*()` | Consumo único por cuadro (`Reset`, `OcultarEditor`, `MostrarEditor`) |
| `menuDebeEstarVisible()` / `escenaDebeCorrer()` | `is(MainMenu)` y su negación; `enSimulacion()` = `Debugging \|\| Playing`; `dentroDelEditor()` = `Editing \|\| Debugging \|\| Playing` |

---

## 5. Flujo de Entrada (`Input/`)

Ubicación: `src/Input/EditorInput.{h,cpp}`, `EditorInputTeclado.cpp`, `EditorInputRaton.cpp`, `IEstadoInterfaz.h`, `EstadoOrbita.h`, `AtajosEditor.h`, `InputScripts.{h,cpp}`, `Acciones/MapaAccionesJuego.h`.

```mermaid
flowchart TD
    GLFW["Callbacks GLFW<br/>(Key / CursorPos / MouseBtn / Scroll)"]
    IMGUI["ImGui_ImplGlfw<br/>(actualiza WantCapture*)"]
    EI["EditorInput"]
    EST["IEstadoInterfaz<br/>(EstadoInterfazImGui)"]
    ISC["InputScripts<br/>(teclas, mouse, gamepad, táctil)"]
    MAP["MapaAccionesJuego<br/>(InputActions.json)"]
    ORQ["OrquestadorEstadoGUI"]
    CAM["CameraComponent"]
    CMD["EditorController / GestorComandos"]

    GLFW --> IMGUI --> EI
    EI -->|"siempre reenvía"| ISC
    ISC --> MAP
    EI -->|"consulta captura"| EST
    EI -->|"Escape / F5 / F6 / F7"| ORQ
    EI -->|"aplicarMovimiento(dt) / look / pan / orbit / zoom2D"| CAM
    EI -->|"Ctrl+Z / Ctrl+Y / Ctrl+D / Ctrl+S"| CMD
```

### Reglas de despacho paso a paso

1. **Teclado (`EditorInput::onKey`)**:
   - Reenvía **siempre** el evento a `InputScripts::onKey` (actualiza `estadosTeclas_`, `pressEdge` y `releaseEdge`).
   - Si `modoSoloJuego_` está activo, retorna sin procesar atajos del editor.
   - `GuardarProyecto` (`Ctrl+S`): regido por `AtajosEditor::debeGuardar()`, ejecuta `accionGuardar()` **incluso** cuando un campo de texto ImGui tiene foco (excepto en modo `Playing`).
   - `Deshacer` (`Ctrl+Z`), `Rehacer` (`Ctrl+Y`), `EliminarSeleccion` (`Ctrl+D`/`Delete`), `SeleccionarAnterior` (`Alt+Up`), `SeleccionarTodo` (`Ctrl+A`): ceden ante campos de texto activos (`AtajosEditor::cedeAlCampoDeTexto()`).
   - Teclas de movimiento (`CamaraAdelante..Bajar`): solo actualizan banderas booleanas de estado (`teclaAdelante..teclaAbajo`).
2. **Movimiento por cuadro (`EditorInput::aplicarMovimiento(dt)`)**:
   - Se ejecuta solo en espacio `Escena`, cuando `!modoJuegoActivo()`, `!capturaTeclado()`, `!orbitando` y (`!scene->isEditorActivo() || mouseDerechoParaNavegar`).
   - En proyectos 2D (`DimensionProyecto::DosD`), adelante/atrás mapea a `+Y`/`-Y`. Si la magnitud del vector combinado excede `1.0f`, se normaliza antes de llamar `camara->moverDireccion(dir, dt * sensibilidadMovimiento)`.
3. **Ratón y Gamepad**:
   - **Modo Juego**: `Ctrl + clic derecho` activa `cursorLiberadoDelJuego_` para liberar un cursor bloqueado por scripts; un clic fuera de la GUI lo devuelve al juego. `aplicarModoCursor()` sondea `glfwGetGamepadState(GLFW_JOYSTICK_1)` hacia `InputScripts`.
   - **Clic izquierdo (`ModoViewport::Pan`)**: arrastre desplaza la cámara (`camara->desplazarPlanoVista`); soltar debajo del umbral solicita selección (`solicitarSeleccionClic`).
   - **Clic derecho**: con GUI oculta y `cursorOcultoPorC` en 3D activa órbita (`camara->orbitAround` con radio en `[3, 50]`); en otro caso activa navegación libre (`updateYaw`), y un clic corto sin desplazamiento (`<= 6 px`) abre el menú contextual del viewport.
4. **Acciones de juego (`MapaAccionesJuego`)**: evalúa `TipoAccionJuego` (`Digital`, `Eje1D`, `Eje2D`) combinando `DispositivoEntrada` (`Teclado`, `MouseBoton`, `MouseEje`, `GamepadBoton`, `GamepadEje`, `TactilVirtual`) persistidos atómicamente en `InputActions.json`.

---

## 6. Arquitectura `MenusGUI` (MVP) y Bus de Eventos del Editor (`EditorEventBus`)

Ubicación: `src/GUI/MenusGUI/`, `src/Events/EditorEventBus.{h,cpp}`, `src/GUIManager/GUIManager.{h,cpp}`, `src/MainGUI.cpp`.

- **Paquete `GUI/MenusGUI` (MVP + Fachada)**: `MenuGUI` (fachada) posee `MenuModel`, `StartMenuPresenter` y `MenuView` (ver [DiagramaClases.md §8](DiagramaClases.md)). `MenuModel` no depende de ImGui ni de GLFW y define la vista activa (`Vista::Principal`, `Opciones`, `ConfigProyecto`, `Ninguna`); `StartMenuPresenter` conecta el motor con el modelo; `MenuView` dibuja con ImGui (implementación repartida en `MenuViewProyectos.cpp`, `MenuViewOpciones.cpp` y `MenuViewImportar.cpp`). Cada cambio de un campo del modelo llega a `MenuGUI` por `MenuModel::OnCampoCambio`, y `MenuGUI::publicarCambio()` lo publica en `EditorEventBus`.

```mermaid
flowchart TD
    MG["MenuGUI::publicarCambio()<br/>(desde MenuModel::OnCampoCambio)"]
    PUB["Otros publicadores<br/>SceneMenuBarInterface, MenuContextualViewportGUI,<br/>RenombrarElemento, SoltarEnCarpeta,<br/>ContentFolderInterface, Settings*, GameSceneGUI"]
    BUS["EditorEventBus (propiedad de GUIManager)<br/>15 EditorEventType · profundidad máxima 16"]
    MAIN["Suscriptores en MainGUI.cpp"]
    GM["Suscriptores en GUIManager.cpp"]

    MG -->|"publish(EditorEvent)"| BUS
    PUB -->|"publish(EditorEvent)"| BUS
    BUS --> MAIN
    BUS --> GM
```

### Tabla completa de canales de `EditorEventBus`

| `EditorEventType` | Publicadores | Suscriptor y efecto técnico |
|---|---|---|
| `AparienciaCambio` | `MenuGUI` | `MainGUI`: actualiza `scene->setApariencia()`, `TemaEditor::aplicarEstilo()`, `backend.setClearColor()` y `editorConfig.solicitarGuardadoGeneral()` |
| `EscalaInterfazCambio` | `MenuGUI` | `MainGUI`: `EscalaInterfaz::fijarPreferencia()` (reaplicado antes del siguiente `ImGui::NewFrame()`) + guardado general |
| `IdiomaCambio` | `MenuGUI` | `MainGUI`: `Localizacion::fijarIdiomaActual()` + guardado general |
| `SensibilidadCambio` | `MenuGUI` | `MainGUI`: `scene->setSensibilidadCamara()` + guardado general |
| `SensibilidadMovimientoCambio` | `MenuGUI` | `MainGUI`: `scene->setSensibilidadMovimientoCamara()` + guardado general |
| `VolumenCambio` | `MenuGUI` | `MainGUI`: `audioEngine->setVolumenMaestro()` + guardado general |
| `AtajosEditorCambio` | `MenuGUI` | `MainGUI`: `input->setMapaAtajos(editorConfig.resolverAtajosActivos())` + guardado general |
| `ReiniciarConfiguracion` | `MenuGUI` | `MainGUI`: `editorConfig.restablecer()` conservando proyecto/dimensión/escena, reaplica defaults y guarda config |
| `VentanaEstadoCambio` | `SceneMenuBarInterface`, `MenuContextualViewportGUI` | `MainGUI`: alterna visibilidad de ventanas (`CameraList`, `InputActions`, `Rendimiento`, `Git` o `GUIManager::setEstadoVentana`) y persiste config de proyecto |
| `ArchivosReubicados` | `RenombrarElemento`, `soltarEnCarpeta` | `MainGUI`: `gestor.manejarArchivosReubicados()` reescribe referencias de assets en escena y guarda |
| `CamaraActivaCambio` | `GameSceneGUI` | `GUIManager`: resuelve `ObjetoHandle` y selecciona objeto en `EditorController` |
| `AbrirEnEditorTexto` | `ContentFolderInterface` | `GUIManager`: cancela restauración de tabs y abre pestaña en `EditorTextoInterface` |
| `AbrirEnAnimaciones` | `ContentFolderInterface`, `Settings*` | `GUIManager`: carga archivo/objeto en `EditorAnimaciones` y cambia espacio activo a `Animaciones` |
| `AbrirEnEditorSprites` | `ContentFolderInterface` | `GUIManager`: abre imagen en `EditorSprites` y cambia espacio activo a `Sprites` |
| `VentanaActivaCambio` | Sin publicadores | Sin suscriptores |

---

## 7. Paneles del Editor, Espacios de Trabajo, Tema y Localización

Ubicación: `src/GUIManager/`, `src/GUI/{DockSpaceGUI,ObjetosGUI,EspaciosTrabajo,Tema,Widgets}`, `src/Localizacion/`.

### Estructura de `GUIManager` y `DockSpaceInterface`
- **DockSpace inicial**: Izquierda superior (`SelectedObjects` + `Escenas`), Izquierda inferior (`BrowseFile`), Derecha (`Settings` + `CameraList`), Inferior (`ShowFolder` + `Terminal`), Centro (`SceneView` con `ImGuiDockNodeFlags_PassthruCentralNode`).
- **4 Espacios de trabajo (`EspacioTrabajoEditor`)**: `Escena` (0), `Animaciones` (1, `EditorAnimaciones` grafo de estados), `Sprites` (2, `EditorSprites` sobre `LienzoSprite`), `Efectos` (3, `EditorEfectos` con `VistaPreviaEfecto`). Al cambiar desde `Escena` y volver, `DockSpaceInterface` captura y restaura el estado de pestañas en 2 cuadros (`capturarEstadoTabs()` / `aplicarRestauracionTabsSiPendiente()`).
- **Inspector (`SettingsObjectInterface`)**: mantiene `ListaDE<SettingsComponent*>` reconciliado solo ante `SceneEventType::ComponentStructureChanged`, `ObjectDeleted` y `SceneCleared`. Crea paneles mediante `CatalogoComponentes::crearPanel` (42 clases concretas `Settings*`). Para selección múltiple utiliza `EdicionMultiple::Replicador` para propagar únicamente la propiedad editada a todos los objetos seleccionados.
- **Tema y escalado (`GUI/Tema/` + `GUI/Widgets/`)**: `FuentesEditor::cargar()` fusiona `NotoSans-Regular.ttf` + `NotoSansJP-Regular.otf`, más `NotoSans-Bold.ttf` (`negrita()`) y `NotoSansMono-Regular.ttf` (`monoespaciada()`). `EscalaInterfaz::vigente()` acota el factor a `[0.5, 4.0]`; `Ui::px(n)` escala respecto a la fuente de diseño de `13.0f` px. `Widgets` expone controles estandarizados (`comenzarCaja`/`terminarCaja`, filas al 38%, vectores X/Y/Z, `Edicion{cambio, empezo, termino}` para agrupar arrastres en un solo comando).

### Localización Posicional (`Localizacion/`)

```mermaid
flowchart TD
    INC["Localizacion/Textos.inc<br/>6 bloques x kCantidadTextos entradas (967; 5802 literales)"]
    ENUM["enum class Texto (0..kCantidadTextos-1)<br/>generado del bloque 0 (es)"]
    TAB["constexpr const char* kTextos[]<br/>(kCantidadIdiomas x kCantidadTextos)<br/>4 static_assert verifican orden y paridad"]
    ATOM["std::atomic&lt;size_t&gt; gIdiomaActual"]
    API["Localizacion::tr(Texto) / texto(n, t)<br/>índice = n * kCantidadTextos + t (O(1))<br/>respaldo al bloque 0 si el texto está vacío"]
    ID["Localizacion::etiqueta(t) / WindowNames::titulo(id)<br/>formato: '&lt;texto&gt;###&lt;idFijo&gt;'"]

    INC --> ENUM
    INC --> TAB
    ATOM --> API
    ENUM --> API
    TAB --> API
    API --> ID
```

- `Localizacion::kCantidadTextos` (`Localizacion.h`) cuenta las entradas `TEXTO(...)` de un bloque y es la distancia entre bloques en `kTextos` (967 entradas por idioma en `Textos.inc`, 5802 literales en total con 6 idiomas).
- Idiomas numerados en orden estricto: `0` `"es"` (`Español`), `1` `"en"` (`English`), `2` `"pt"` (`Português`), `3` `"ru"` (`Русский`), `4` `"de"` (`Deutsch`), `5` `"ja"` (`日本語`).
- Con el sufijo `###<idFijo>`, ImGui conserva el mismo ID interno de ventana, modal y control al cambiar de idioma en vivo.

---

## 8. Pipeline de Comandos Undo/Redo (`Comandos/`)

Ubicación: `src/Comandos/`, `src/GUI/ObjetosGUI/CambioPanel.{h,cpp}`.

```mermaid
sequenceDiagram
    participant UI as "GUI / EditorInput / IApiEscena"
    participant GC as "GestorComandos (maxHistorial=50)"
    participant CMD as "IComando concreto"
    participant EC as "EditorController"
    participant REG as "SceneRegistry"

    UI->>GC: ejecutar(unique_ptr#lt;IComando#gt;)
    GC->>CMD: ejecutar()
    CMD->>REG: getObjectByID(idObjeto)
    CMD->>EC: mutación de escena / física / componente
    EC->>REG: aplica cambio + EventBus::publish()
    GC->>GC: push historialDeshacer (descarta inicio si > 50) + clear historialRehacer

    Note over UI,REG: Deshacer (Ctrl+Z)
    UI->>GC: deshacer()
    GC->>CMD: deshacer()
    CMD->>REG: getObjectByID(idObjeto)
    CMD->>EC: revierte cambio / restaura subárbol o componente poseído
    GC->>GC: mueve comando a historialRehacer

    Note over UI,REG: Rehacer (Ctrl+Y)
    UI->>GC: rehacer()
    GC->>CMD: ejecutar()
    GC->>GC: mueve comando de vuelta a historialDeshacer
```

### Catálogo completo de comandos (`Comandos/`)

| Categoría | Clases concretas (`: public IComando`) | Estrategia de propiedad y reversión |
|---|---|---|
| Compuesto | `ComandoAgrupado` | Ejecuta sub-comandos en orden directo y deshace en orden inverso |
| `Componentes/` | `AgregarComponenteComando`, `QuitarComponenteComando`, `AjustarPropiedadesEscenaComando`, `AjustarRectUIComando`, `AjustarVariableComando` | Extrae/posee `unique_ptr<Component>` cuando está deshecho/eliminado; snapshots `antes_`/`despues_` para propiedades y variables |
| `Objetos/` | `CrearObjetoComando`, `BorrarObjetoComando`, `DuplicarObjetoComando`, `EstablecerTagComando`, `LimpiarEscenaComando`, `ReparentarComando` | Extrae y posee subárboles enteros (`vector<unique_ptr<GameObject>>`) vía `extraerSubarbol`/`restaurarSubarbol`; `LimpiarEscenaComando` preserva la cámara principal y su posición de hermano |
| `Terreno/` | `CapasTerrenoComando`, `PincelTerrenoComando`, `ResolucionTerrenoComando` | Creados post-edición con `yaAplicado_ = true`; aplican `ParcheTerreno` o `DatosTerrenoAsset` compartidos |
| `Tilemap/` | `PintarTilesComando` | Lista de `CambioTile` aplicada mediante `PincelTilemap::rehacer`/`deshacer` |
| `Transform/` | `TransformComando` | Instantánea de traslación, rotación (ángulo+eje) y escala |
| Inspector | `CambioPanel::ComandoFuncion` | Envuelve lambdas `(descripcion, hacer, deshacer)` para controles del Inspector resolviendo por ID |
| Selección múltiple | `ComandoReplica` (`Scenes/Editor/EdicionMultiple.cpp`, creado por `EdicionMultiple::Replicador::cerrar()`) | Guarda por objeto, componente y variable el valor original y el final de la propiedad replicada; `ejecutar()` escribe los finales y `deshacer()` los originales en orden inverso, mediante `DefPropiedad::escribir` de `CatalogoPropiedades` y resolviendo cada objeto por ID |

- **Seguridad de punteros**: ningún comando conserva punteros crudos `GameObject*`; todos resuelven mediante `SceneRegistry::getObjectByID(id)` en cada `ejecutar()`/`deshacer()`.
- **Reversión de simulación**: al iniciar Play/Depuración, `GameScene` registra `(cantidadDeshacer(), ultimo())` y al detener o reiniciar ejecuta `GestorComandos::descartarHastaMarca(...)` para descartar ediciones efímeras de la simulación.
