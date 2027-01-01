# Startup Flow, Main Loop, States, Input, and GUI — FunshiEngineOpenGL

[Español](FlujoArranqueYBucle.md) · **English** · [Português](FlujoArranqueYBucle.pt.md) · [Русский](FlujoArranqueYBucle.ru.md) · [Deutsch](FlujoArranqueYBucle.de.md) · [日本語](FlujoArranqueYBucle.ja.md)

Step-by-step technical documentation of the engine's three entry points, the per-frame cycle, the state machine, input processing, the MVP menu, the editor event bus, localization, and the Undo/Redo command system.

---

## 1. Editor Startup and Shutdown Sequence (`main.cpp`)

Location: `src/main.cpp`, `src/MainDetalle.h`, `src/MainArranque.cpp`, `src/MainGUI.cpp`, `src/MainBucle.cpp`, `src/Ventana.{h,cpp}`, `src/EngineTime.{h,cpp}`.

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
    Note over ARR: 1. CEF ejecutarSubproceso() if FUNSHI_CEF (exits if >= 0)<br/>2. CEF inicializar(), set_terminate(), Hilos::fijarHiloPrincipal()<br/>3. Parse --proyecto / --juego / --abrir / *.fnep / JuegoExportado.json<br/>4. redirigirSalidaALog() to logs/FunshiEngineGL_#lt;UTC#gt;.log<br/>5. UbicacionMotor::anotarEsteProceso()
    ARR-->>OS: ArgumentosEditor

    OS->>VEN: auxVentana->initVentana()
    Note over VEN: GLFW init -> GL 4.3 Core 4x MSAA -> fallback 3.3 Core 4x -> 3.3 Core 0x<br/>activeBackend().init() + diagnosticoGPU() + registrarCapacidadesGrafico()

    OS->>GUI: new GUIManager(window)
    Note over GUI: Creates FileManager, MenuGUI, DockSpace, panels, IconosGUI,<br/>PortapapelesSistema, ReceptorDropGlfw and subscribes to EditorEventBus

    OS->>GS: new GameScene(managerOfGUI, activeBackend())
    Note over GS: Creates SceneRegistry, PhysicsEngine, AssetManager, TextureManager,<br/>GestorShaders, SceneRenderer, EditorController, SceneSerializer, AudioEngine

    OS->>INP: new EditorInput(scene, &appStateMachine, &orquestadorDeGUI, estadoInterfaz)
    OS->>CFG: Time::start(), migrarDatosDesdeRutaOriginal(), cargarGeneral(), asegurarEstructuraBase()
    OS->>CFG: ProyectoInicial::resolver() -> GestorDeProyectos
    OS->>MOD: GestorMods::descubrir(Motor) -> CargadorMods::cargar()
    OS->>CFG: prepararProyectoAlArrancar() (if CLI/.fnep project is specified)
    OS->>INP: registrarCallbacks(window) + aplicarModoCursor(window)
    Note over INP: Precedes ImGui_ImplGlfw_InitForOpenGL, which chains its callbacks on top of those of EditorInput

    OS->>MGUI: configurarGUI(ContextoEditor)
    Note over MGUI: ImGui::CreateContext(), FuentesEditor::cargar(),<br/>subscribe EditorEventBus, DockingEnable, gestor.aplicarImguiIniDelProyectoActual(),<br/>TemaEditor::aplicarEstilo(), ImGui_ImplGlfw/OpenGL3_Init,<br/>loadScene() if an active project exists

    OS->>BUC: ejecutarBucle(ContextoEditor)
    BUC-->>OS: glfwWindowShouldClose == true
    OS->>BUC: cerrarEditor(ContextoEditor)
```

### Step-by-step technical startup and shutdown

1. **Entry point (`main.cpp`)**: on Windows, `WinMain` converts `GetCommandLineW` via `CommandLineToArgvW` and `WideCharToMultiByte(CP_ACP)` before delegating to `EjecutarMotor(argc, argv)`.
2. **Pre-initialization (`MainArranque.cpp::prepararArranque`)**:
   - Under `FUNSHI_CEF`, executes `WebUIRuntime::ejecutarSubproceso(argc, argv)` before opening any window, logs, or OpenGL; if the return value is `>= 0`, it terminates immediately (Chromium child process).
   - Installs `std::set_terminate(registrarExcepcionNoCapturada)` and registers the main thread (`Hilos::fijarHiloPrincipal()`).
   - Resolves arguments (`--proyecto`, `--juego`, `--abrir`, `*.fnep`) and `JuegoExportado.json` if present next to the executable.
   - Redirects `stdout`/`stderr` via `freopen` to the first writable directory from `RutasLog::candidatas()`.
3. **Window and context creation (`Ventana::initVentana`)**:
   - Requests OpenGL **4.3 Core** (`GLFW_OPENGL_FORWARD_COMPAT`, 4× MSAA). On failure, retries **3.3 Core** with 4× MSAA and then **3.3 Core** without MSAA.
   - Loads GL pointers via `Rendering::Backend::activeBackend().init()` (`GLFuncs::init()`) and queries `CapacidadesGrafico` (`registrarCapacidadesGrafico()`).
   - `Ventana::capturarEstado()` and `Ventana::restaurarEstado(EstadoVentana)` allow saving and restoring resolution, position, fullscreen, maximized state, and VSync when entering and exiting Play mode in the editor.
4. **Callback chaining**: `EditorInput::registrarCallbacks(window)` runs **before** `ImGui_ImplGlfw_InitForOpenGL(window, true)`; ImGui installs its wrappers on top of those callbacks and forwards each event to `EditorInput`.
5. **Orderly shutdown (`MainBucle.cpp::cerrarEditor`)**:
   1. `scene->cerrarSimulacionAntesDeGuardar()` and `gestor.guardarProyectoCompleto(false)` (only saves the scene if there are pending changes).
   2. `scene->descargarScripts()` and `ScriptRuntime::apagarScripts()` (cancels and awaits `TareasScript` and shuts down the JVM).
   3. `CargadorMods::descargar(modsCargados)` in reverse load order.
   4. Drains pending user saves (`esperarGuardadosUsuarioPendientes()`) and calls `MotorHilos::apagarCompartido()`.
   5. Reverse-order destruction: `delete input` → `delete scene` → `delete managerOfGUI`.
   6. `WebUIRuntime::apagar()`, ImGui backend teardown (`OpenGL3`, `Glfw`, `DestroyContext`), `backend.shutdown()`, `delete auxVentana`, `glfwTerminate()`.

---

## 2. Standalone Entry Points (`Runtime/`)

Location: `src/Runtime/NucleoRuntimeJuego.{h,cpp}`, `src/Runtime/main_juego.cpp`, `src/Runtime/Android/MainAndroid.cpp`, `src/Runtime/Android/GestorAssetsAndroid.{h,cpp}`.

```mermaid
flowchart TD
    subgraph DESKTOP ["Desktop Runtime (main_juego.cpp)"]
        D1["WebUIRuntime::ejecutarSubproceso()"]
        D2["UTC log + Hilos::fijarHiloPrincipal() + setHotReloadHabilitado(false)"]
        D3["ConfigJuegoExportado::leer(JuegoExportado.json)"]
        D4["Ventana (GL 4.3 Core / 3.3 Core) + ImGui (no Docking, IniFilename=nullptr)"]
        D5["GameScene(nullptr, activeBackend())"]
        D6["CatalogoEscenasJuego::leerExportado() + InputActions.json + Rendimiento.json"]
        D7["ApplicationState::Playing + EditorInput + setModoSoloJuego(true) + registrarCallbacks()"]
        D8["WebUIRuntime::inicializar() (FUNSHI_CEF)"]
        D9["Loop glfwPollEvents -> update -> gameScene -> swap"]
    end

    subgraph ANDROID ["Android Runtime (MainAndroid.cpp)"]
        A0["JNI_OnLoad -> BackendJava::adoptarJvmExterna(vm)"]
        A1["android_main -> FUNSHI_SAVE_DIR = internalDataPath"]
        A2["GestorAssetsAndroid::sincronizarAssetsADisco() via funshi_manifest.txt + funshi_build_id.txt"]
        A3["APP_CMD_INIT_WINDOW -> EGL + OpenGL ES 3.0 + ImGui (#version 300 es)"]
        A4["NucleoRuntimeJuego::iniciar(directorioDatos)"]
        A5["ALooper_pollOnce + procesarEntradaTactil + actualizarMargenesSeguros"]
        A6["NucleoRuntimeJuego::pasoFrame(dt, w, h) + eglSwapBuffers"]
    end

    D1 --> D2 --> D3 --> D4 --> D5 --> D6 --> D7 --> D8 --> D9
    A0 --> A1 --> A2 --> A3 --> A4 --> A5 --> A6
```

- **`NucleoRuntimeJuego`** encapsulates the portable core of the exported game: it loads `JuegoExportado.json`, `CatalogoEscenasJuego`, `InputActions.json` (with an overridable user profile), and `Rendimiento.json`; translates multi-touch `AccionToque` events (pointer 0 to mouse/UI and all pointers to `TOUCH_POINTER_<id>`); and applies screen safe-area margins (`fijarMargenesSegurosUI`).

---

## 3. Per-Frame Main Loop (`MainBucle.cpp`)

Location: `src/MainBucle.cpp::ejecutarBucle`, `src/EngineTime.{h,cpp}`.

```mermaid
flowchart TD
    S1["1. glfwPollEvents() — Input and Drop callbacks"]
    S2["2. puenteControl.alComenzarCuadro() — UDP CLI commands (up to 64)"]
    S3["3. WebUIRuntime::bombear() — CefDoMessageLoopWork if FUNSHI_CEF"]
    S4["4. Time::limitFPS(60) + deltaTime = Time::getDeltaTime()"]
    S5["5. input->aplicarMovimiento(deltaTime) if workspace == Escena"]
    S6["6. Sync OrquestadorEstadoGUI -> GameScene (start, modoJuego, pausa, reset, cursor)"]
    S7["7. scene->update(deltaTime) — always runs for Play/Stop edges"]
    S8["8. MotorScript::consumirSolicitudCierreJuego() + CargadorMods::actualizar(dt)"]
    S9["9. FondoEscena::limpiar(backend, fondo) — clears color and depth"]
    S10["10. ImGui NewFrame (reapplies TemaEditor if EscalaInterfaz::tomarCambio)"]
    S11["11. gestor.procesarCargaIniDiferida() + revisarArchivosExternosProyecto(dt)"]
    S12["12. glfwGetFramebufferSize -> auxVentana->redimension(w, h)"]
    S13["13. Check mainMenu->ConsultarCierre() + sync menu visibility"]
    S14["14. gestor.sincronizarProyectoDesdeMenu / eliminar / importar"]
    S15{"15. Menu active or Scene?"}
    S16["mainMenu->Renderizar()"]
    S17["Escena workspace: DockSpace + TreeFiles + ContentFolder + scene->gameScene() + PanelesMods"]
    S18["Animaciones / Sprites / Efectos workspace: MenuBar + renderizarPantallaCompleta()"]
    S19["16. sidebarOrbitaGUI->dibujar() + ImGui::Render() + RenderDrawData()"]
    S20["17. puenteControl.alTerminarCuadro(leerVentana) — PNG captures and step"]
    S21["18. glfwSwapBuffers(window) + Estadisticas::global().cerrarCuadro(ms)"]

    S1 --> S2 --> S3 --> S4 --> S5 --> S6 --> S7 --> S8 --> S9 --> S10 --> S11 --> S12 --> S13 --> S14 --> S15
    S15 -->|"MainMenu"| S16 --> S19
    S15 -->|"Escena"| S17 --> S19
    S15 -->|"Other workspaces"| S18 --> S19
    S19 --> S20 --> S21 --> S1
```

---

## 4. State Machine and Orchestrator (`States/`)

Location: `src/States/ApplicationStateMachine.{h,cpp}`, `src/States/OrquestadorEstadoGUI.{h,cpp}`.

```mermaid
stateDiagram-v2
    [*] --> MainMenu : Normal startup
    [*] --> Editing : --proyecto / *.fnep
    [*] --> Playing : --juego / JuegoExportado.json

    MainMenu --> Editing : iniciarEstudio()
    Editing --> MainMenu : manejarTeclaEscape()

    Editing --> Debugging : manejarTeclaSimulacion(Depuracion / F5)
    Editing --> Playing : manejarTeclaSimulacion(Juego) / iniciarJuego()

    Debugging --> Debugging : F6 (toggles simulacionPausada_) / Reset (solicitudReset_)
    Playing --> Playing : F6 (toggles simulacionPausada_) / Reset (solicitudReset_)

    Debugging --> Editing : manejarTeclaSimulacion(Stop / F7)
    Playing --> Editing : manejarTeclaSimulacion(Stop / F7)

    MainMenu --> Exiting : Window close
    Editing --> Exiting : Window close
    Debugging --> Exiting : Window close
    Playing --> Exiting : Window close
    Exiting --> [*]
```

### Exact rules of `OrquestadorEstadoGUI`

| Method / Query | Behavior |
|---|---|
| `iniciarEstudio()` | Transitions `MainMenu -> Editing`; returns `true` only when a state change occurred |
| `manejarTeclaEscape()` | No effect during `Debugging` or `Playing` (the `Escape` key reaches the game); from `Editing`, clears `solicitudMostrarEditor_` and transitions to `MainMenu` |
| `manejarTeclaSimulacion(Depuracion \| Juego)` | Only from `Editing`: sets `simulacionPausada_ = false`, sets `solicitudOcultarEditor_ = true`, and switches to `Debugging` or `Playing` |
| `manejarTeclaSimulacion(Pausa)` | While in simulation (`Debugging` or `Playing`), flips `simulacionPausada_` without changing `ApplicationState` |
| `manejarTeclaSimulacion(Stop)` | While in simulation, clears pause, sets `solicitudMostrarEditor_ = true`, and returns to `Editing` |
| `manejarTeclaSimulacion(Reset)` / `solicitarReset()` | While in simulation, sets the single-consumption flag `solicitudReset_` |
| `consumirSolicitud*()` | Single consumption per frame (`Reset`, `OcultarEditor`, `MostrarEditor`) |
| `menuDebeEstarVisible()` / `escenaDebeCorrer()` | `is(MainMenu)` and its negation; `enSimulacion()` = `Debugging \|\| Playing`; `dentroDelEditor()` = `Editing \|\| Debugging \|\| Playing` |

---

## 5. Input Flow (`Input/`)

Location: `src/Input/EditorInput.{h,cpp}`, `EditorInputTeclado.cpp`, `EditorInputRaton.cpp`, `IEstadoInterfaz.h`, `EstadoOrbita.h`, `AtajosEditor.h`, `InputScripts.{h,cpp}`, `Acciones/MapaAccionesJuego.h`.

```mermaid
flowchart TD
    GLFW["GLFW Callbacks<br/>(Key / CursorPos / MouseBtn / Scroll)"]
    IMGUI["ImGui_ImplGlfw<br/>(updates WantCapture*)"]
    EI["EditorInput"]
    EST["IEstadoInterfaz<br/>(EstadoInterfazImGui)"]
    ISC["InputScripts<br/>(keys, mouse, gamepad, touch)"]
    MAP["MapaAccionesJuego<br/>(InputActions.json)"]
    ORQ["OrquestadorEstadoGUI"]
    CAM["CameraComponent"]
    CMD["EditorController / GestorComandos"]

    GLFW --> IMGUI --> EI
    EI -->|"always forwards"| ISC
    ISC --> MAP
    EI -->|"queries capture"| EST
    EI -->|"Escape / F5 / F6 / F7"| ORQ
    EI -->|"aplicarMovimiento(dt) / look / pan / orbit / zoom2D"| CAM
    EI -->|"Ctrl+Z / Ctrl+Y / Ctrl+D / Ctrl+S"| CMD
```

### Step-by-step dispatch rules

1. **Keyboard (`EditorInput::onKey`)**:
   - **Always** forwards the event to `InputScripts::onKey` (updates `estadosTeclas_`, `pressEdge`, and `releaseEdge`).
   - If `modoSoloJuego_` is active, returns without processing editor shortcuts.
   - `GuardarProyecto` (`Ctrl+S`): governed by `AtajosEditor::debeGuardar()`, executes `accionGuardar()` **even** when an ImGui text field has focus (except in `Playing` mode).
   - `Deshacer` (`Ctrl+Z`), `Rehacer` (`Ctrl+Y`), `EliminarSeleccion` (`Ctrl+D`/`Delete`), `SeleccionarAnterior` (`Alt+Up`), `SeleccionarTodo` (`Ctrl+A`): yield to active text fields (`AtajosEditor::cedeAlCampoDeTexto()`).
   - Movement keys (`CamaraAdelante..Bajar`): only update boolean state flags (`teclaAdelante..teclaAbajo`).
2. **Per-frame movement (`EditorInput::aplicarMovimiento(dt)`)**:
   - Runs only in the `Escena` workspace, when `!modoJuegoActivo()`, `!capturaTeclado()`, `!orbitando`, and (`!scene->isEditorActivo() || mouseDerechoParaNavegar`).
   - In 2D projects (`DimensionProyecto::DosD`), forward/backward maps to `+Y`/`-Y`. If the combined vector magnitude exceeds `1.0f`, it is normalized before calling `camara->moverDireccion(dir, dt * sensibilidadMovimiento)`.
3. **Mouse and Gamepad**:
   - **Game Mode**: `Ctrl + right-click` enables `cursorLiberadoDelJuego_` to release a cursor locked by scripts; clicking outside the GUI returns it to the game. `aplicarModoCursor()` polls `glfwGetGamepadState(GLFW_JOYSTICK_1)` into `InputScripts`.
   - **Left-click (`ModoViewport::Pan`)**: dragging pans the camera (`camara->desplazarPlanoVista`); releasing below the threshold requests picking (`solicitarSeleccionClic`).
   - **Right-click**: with GUI hidden and `cursorOcultoPorC` in 3D, activates orbit (`camara->orbitAround` with radius in `[3, 50]`); otherwise activates free look (`updateYaw`), and a short click without movement (`<= 6 px`) opens the viewport context menu.
4. **Game actions (`MapaAccionesJuego`)**: evaluates `TipoAccionJuego` (`Digital`, `Eje1D`, `Eje2D`) combining `DispositivoEntrada` (`Teclado`, `MouseBoton`, `MouseEje`, `GamepadBoton`, `GamepadEje`, `TactilVirtual`) atomically persisted in `InputActions.json`.

---

## 6. `MenusGUI` Architecture (MVP) and Editor Event Bus (`EditorEventBus`)

Location: `src/GUI/MenusGUI/`, `src/Events/EditorEventBus.{h,cpp}`, `src/GUIManager/GUIManager.{h,cpp}`, `src/MainGUI.cpp`.

- **`GUI/MenusGUI` package (MVP + Facade)**: `MenuGUI` (facade) owns `MenuModel`, `StartMenuPresenter`, and `MenuView` (see [DiagramaClases.en.md §8](DiagramaClases.en.md)). `MenuModel` does not depend on ImGui or GLFW and defines the active view (`Vista::Principal`, `Opciones`, `ConfigProyecto`, `Ninguna`); `StartMenuPresenter` connects the engine to the model; `MenuView` draws with ImGui (implementation split across `MenuViewProyectos.cpp`, `MenuViewOpciones.cpp`, and `MenuViewImportar.cpp`). Each change to a model field reaches `MenuGUI` through `MenuModel::OnCampoCambio`, and `MenuGUI::publicarCambio()` publishes it on `EditorEventBus`.

```mermaid
flowchart TD
    MG["MenuGUI::publicarCambio()<br/>(from MenuModel::OnCampoCambio)"]
    PUB["Other publishers<br/>SceneMenuBarInterface, MenuContextualViewportGUI,<br/>RenombrarElemento, SoltarEnCarpeta,<br/>ContentFolderInterface, Settings*, GameSceneGUI"]
    BUS["EditorEventBus (owned by GUIManager)<br/>15 EditorEventType · maximum depth 16"]
    MAIN["Subscribers in MainGUI.cpp"]
    GM["Subscribers in GUIManager.cpp"]

    MG -->|"publish(EditorEvent)"| BUS
    PUB -->|"publish(EditorEvent)"| BUS
    BUS --> MAIN
    BUS --> GM
```

### Complete table of `EditorEventBus` channels

| `EditorEventType` | Publishers | Subscriber and technical effect |
|---|---|---|
| `AparienciaCambio` | `MenuGUI` | `MainGUI`: updates `scene->setApariencia()`, `TemaEditor::aplicarEstilo()`, `backend.setClearColor()`, and `editorConfig.solicitarGuardadoGeneral()` |
| `EscalaInterfazCambio` | `MenuGUI` | `MainGUI`: `EscalaInterfaz::fijarPreferencia()` (reapplied before the next `ImGui::NewFrame()`) + general save |
| `IdiomaCambio` | `MenuGUI` | `MainGUI`: `Localizacion::fijarIdiomaActual()` + general save |
| `SensibilidadCambio` | `MenuGUI` | `MainGUI`: `scene->setSensibilidadCamara()` + general save |
| `SensibilidadMovimientoCambio` | `MenuGUI` | `MainGUI`: `scene->setSensibilidadMovimientoCamara()` + general save |
| `VolumenCambio` | `MenuGUI` | `MainGUI`: `audioEngine->setVolumenMaestro()` + general save |
| `AtajosEditorCambio` | `MenuGUI` | `MainGUI`: `input->setMapaAtajos(editorConfig.resolverAtajosActivos())` + general save |
| `ReiniciarConfiguracion` | `MenuGUI` | `MainGUI`: `editorConfig.restablecer()` preserving project/dimension/scene, reapplies defaults, and saves config |
| `VentanaEstadoCambio` | `SceneMenuBarInterface`, `MenuContextualViewportGUI` | `MainGUI`: toggles window visibility (`CameraList`, `InputActions`, `Rendimiento`, `Git`, or `GUIManager::setEstadoVentana`) and persists project config |
| `ArchivosReubicados` | `RenombrarElemento`, `soltarEnCarpeta` | `MainGUI`: `gestor.manejarArchivosReubicados()` rewrites asset references in the scene and saves |
| `CamaraActivaCambio` | `GameSceneGUI` | `GUIManager`: resolves `ObjetoHandle` and selects object in `EditorController` |
| `AbrirEnEditorTexto` | `ContentFolderInterface` | `GUIManager`: cancels tab restoration and opens a tab in `EditorTextoInterface` |
| `AbrirEnAnimaciones` | `ContentFolderInterface`, `Settings*` | `GUIManager`: loads file/object into `EditorAnimaciones` and switches active workspace to `Animaciones` |
| `AbrirEnEditorSprites` | `ContentFolderInterface` | `GUIManager`: opens image in `EditorSprites` and switches active workspace to `Sprites` |
| `VentanaActivaCambio` | No publishers | No subscribers |

---

## 7. Editor Panels, Workspaces, Theme, and Localization

Location: `src/GUIManager/`, `src/GUI/{DockSpaceGUI,ObjetosGUI,EspaciosTrabajo,Tema,Widgets}`, `src/Localizacion/`.

### Structure of `GUIManager` and `DockSpaceInterface`
- **Initial DockSpace**: Upper-left (`SelectedObjects` + `Escenas`), Lower-left (`BrowseFile`), Right (`Settings` + `CameraList`), Bottom (`ShowFolder` + `Terminal`), Center (`SceneView` with `ImGuiDockNodeFlags_PassthruCentralNode`).
- **4 Workspaces (`EspacioTrabajoEditor`)**: `Escena` (0), `Animaciones` (1, `EditorAnimaciones` state graph), `Sprites` (2, `EditorSprites` on top of `LienzoSprite`), `Efectos` (3, `EditorEfectos` with `VistaPreviaEfecto`). When switching away from `Escena` and returning, `DockSpaceInterface` captures and restores tab state over 2 frames (`capturarEstadoTabs()` / `aplicarRestauracionTabsSiPendiente()`).
- **Inspector (`SettingsObjectInterface`)**: maintains `ListaDE<SettingsComponent*>` reconciled only upon `SceneEventType::ComponentStructureChanged`, `ObjectDeleted`, and `SceneCleared`. Creates panels via `CatalogoComponentes::crearPanel` (42 concrete `Settings*` classes). For multi-selection, uses `EdicionMultiple::Replicador` to propagate only the edited property to all selected objects.
- **Theme and scaling (`GUI/Tema/` + `GUI/Widgets/`)**: `FuentesEditor::cargar()` merges `NotoSans-Regular.ttf` + `NotoSansJP-Regular.otf`, plus `NotoSans-Bold.ttf` (`negrita()`) and `NotoSansMono-Regular.ttf` (`monoespaciada()`). `EscalaInterfaz::vigente()` clamps the factor to `[0.5, 4.0]`; `Ui::px(n)` scales relative to the `13.0f` px design font. `Widgets` exposes standardized controls (`comenzarCaja`/`terminarCaja`, 38% rows, X/Y/Z vectors, `Edicion{cambio, empezo, termino}` to batch drags into a single command).

### Positional Localization (`Localizacion/`)

```mermaid
flowchart TD
    INC["Localizacion/Textos.inc<br/>6 blocks x kCantidadTextos entries (968; 5808 literals)"]
    ENUM["enum class Texto (0..kCantidadTextos-1)<br/>generated from block 0 (es)"]
    TAB["constexpr const char* kTextos[]<br/>(kCantidadIdiomas x kCantidadTextos)<br/>4 static_assert verify order and parity"]
    ATOM["std::atomic&lt;size_t&gt; gIdiomaActual"]
    API["Localizacion::tr(Texto) / texto(n, t)<br/>index = n * kCantidadTextos + t (O(1))<br/>fallback to block 0 if the text is empty"]
    ID["Localizacion::etiqueta(t) / WindowNames::titulo(id)<br/>format: '&lt;text&gt;###&lt;fixedId&gt;'"]

    INC --> ENUM
    INC --> TAB
    ATOM --> API
    ENUM --> API
    TAB --> API
    API --> ID
```

- `Localizacion::kCantidadTextos` (`Localizacion.h`) counts the `TEXTO(...)` entries in one block and is the stride between blocks in `kTextos` (968 entries per language in `Textos.inc`, 5808 literals in total with 6 languages).
- Languages numbered in strict order: `0` `"es"` (`Español`), `1` `"en"` (`English`), `2` `"pt"` (`Português`), `3` `"ru"` (`Русский`), `4` `"de"` (`Deutsch`), `5` `"ja"` (`日本語`).
- With the `###<fixedId>` suffix, ImGui keeps the same internal window, modal, and control ID when switching languages live.

---

## 8. Undo/Redo Command Pipeline (`Comandos/`)

Location: `src/Comandos/`, `src/GUI/ObjetosGUI/CambioPanel.{h,cpp}`.

```mermaid
sequenceDiagram
    participant UI as "GUI / EditorInput / IApiEscena"
    participant GC as "GestorComandos (maxHistorial=50)"
    participant CMD as "Concrete IComando"
    participant EC as "EditorController"
    participant REG as "SceneRegistry"

    UI->>GC: ejecutar(unique_ptr#lt;IComando#gt;)
    GC->>CMD: ejecutar()
    CMD->>REG: getObjectByID(idObjeto)
    CMD->>EC: scene / physics / component mutation
    EC->>REG: applies change + EventBus::publish()
    GC->>GC: push historialDeshacer (drops oldest if > 50) + clear historialRehacer

    Note over UI,REG: Undo (Ctrl+Z)
    UI->>GC: deshacer()
    GC->>CMD: deshacer()
    CMD->>REG: getObjectByID(idObjeto)
    CMD->>EC: reverts change / restores owned subtree or component
    GC->>GC: moves command to historialRehacer

    Note over UI,REG: Redo (Ctrl+Y)
    UI->>GC: rehacer()
    GC->>CMD: ejecutar()
    GC->>GC: moves command back to historialDeshacer
```

### Complete catalog of commands (`Comandos/`)

| Category | Concrete classes (`: public IComando`) | Ownership and reversion strategy |
|---|---|---|
| Composite | `ComandoAgrupado` | Executes sub-commands in forward order and undoes in reverse order |
| `Componentes/` | `AgregarComponenteComando`, `QuitarComponenteComando`, `AjustarPropiedadesEscenaComando`, `AjustarRectUIComando`, `AjustarVariableComando` | Extracts/owns `unique_ptr<Component>` while undone/removed; `antes_`/`despues_` snapshots for properties and variables |
| `Objetos/` | `CrearObjetoComando`, `BorrarObjetoComando`, `DuplicarObjetoComando`, `EstablecerTagComando`, `LimpiarEscenaComando`, `ReparentarComando` | Extracts and owns entire subtrees (`vector<unique_ptr<GameObject>>`) via `extraerSubarbol`/`restaurarSubarbol`; `LimpiarEscenaComando` preserves the main camera and its sibling position |
| `Terreno/` | `CapasTerrenoComando`, `PincelTerrenoComando`, `ResolucionTerrenoComando` | Created post-edit with `yaAplicado_ = true`; apply shared `ParcheTerreno` or `DatosTerrenoAsset` |
| `Tilemap/` | `PintarTilesComando` | List of `CambioTile` applied via `PincelTilemap::rehacer`/`deshacer` |
| `Transform/` | `TransformComando` | Snapshot of translation, rotation (angle+axis), and scale |
| Inspector | `CambioPanel::ComandoFuncion` | Wraps `(descripcion, hacer, deshacer)` lambdas for Inspector controls resolving by ID |
| Multi-selection | `ComandoReplica` (`Scenes/Editor/EdicionMultiple.cpp`, created by `EdicionMultiple::Replicador::cerrar()`) | Stores, per object, component, and variable, the original and final value of the replicated property; `ejecutar()` writes the final values and `deshacer()` the original ones in reverse order, through `DefPropiedad::escribir` from `CatalogoPropiedades` and resolving each object by ID |

- **Pointer safety**: no command stores raw `GameObject*` pointers; all resolve via `SceneRegistry::getObjectByID(id)` on each `ejecutar()`/`deshacer()`.
- **Simulation reversion**: upon starting Play/Debugging, `GameScene` records `(cantidadDeshacer(), ultimo())` and upon stopping or resetting runs `GestorComandos::descartarHastaMarca(...)` to discard ephemeral edits made during simulation.
