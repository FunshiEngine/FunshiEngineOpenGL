# Startablauf, Hauptschleife, Zustände, Eingabe und GUI — FunshiEngineOpenGL

[Español](FlujoArranqueYBucle.md) · [English](FlujoArranqueYBucle.en.md) · [Português](FlujoArranqueYBucle.pt.md) · [Русский](FlujoArranqueYBucle.ru.md) · **Deutsch** · [日本語](FlujoArranqueYBucle.ja.md)

Technische Schritt-für-Schritt-Dokumentation der drei Einstiegspunkte der Engine, des Frame-Zyklus, des Zustandsautomaten, der Eingabeverarbeitung, des MVP-Menüs, des Editor-Ereignisbusses, der Lokalisierung und des Undo/Redo-Befehlssystems.

---

## 1. Start- und Beendigungssequenz des Editors (`main.cpp`)

Speicherort: `src/main.cpp`, `src/MainDetalle.h`, `src/MainArranque.cpp`, `src/MainGUI.cpp`, `src/MainBucle.cpp`, `src/Ventana.{h,cpp}`, `src/EngineTime.{h,cpp}`.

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
    participant LOOP as "MainBucle.cpp"

    OS->>ARR: prepararArranque(argc, argv, argumentos)
    Note over ARR: 1. CEF ejecutarSubproceso() falls FUNSHI_CEF (beendet falls >= 0)<br/>2. CEF inicializar(), set_terminate(), Hilos::fijarHiloPrincipal()<br/>3. --proyecto / --juego / --abrir / *.fnep / JuegoExportado.json parsen<br/>4. redirigirSalidaALog() nach logs/FunshiEngineGL_UTC.log<br/>5. UbicacionMotor::anotarEsteProceso()
    ARR-->>OS: ArgumentosEditor

    OS->>VEN: auxVentana->initVentana()
    Note over VEN: GLFW init -> GL 4.3 Core 4x MSAA -> Fallback 3.3 Core 4x -> 3.3 Core 0x<br/>activeBackend().init() + diagnosticoGPU() + registrarCapacidadesGrafico()

    OS->>GUI: new GUIManager(window)
    Note over GUI: Erstellt FileManager, MenuGUI, DockSpace, Panels, IconosGUI,<br/>PortapapelesSistema, ReceptorDropGlfw und abonniert EditorEventBus

    OS->>GS: new GameScene(managerOfGUI, activeBackend())
    Note over GS: Erstellt SceneRegistry, PhysicsEngine, AssetManager, TextureManager,<br/>GestorShaders, SceneRenderer, EditorController, SceneSerializer, AudioEngine

    OS->>INP: new EditorInput(scene, &appStateMachine, &orquestadorDeGUI, estadoInterfaz)
    OS->>CFG: Time::start(), migrarDatosDesdeRutaOriginal(), cargarGeneral(), asegurarEstructuraBase()
    OS->>CFG: ProyectoInicial::resolver() -> GestorDeProyectos
    OS->>MOD: GestorMods::descubrir(Motor) -> CargadorMods::cargar()
    OS->>CFG: prepararProyectoAlArrancar() (falls CLI/.fnep-Projekt vorhanden)
    OS->>INP: registrarCallbacks(window) + aplicarModoCursor(window)
    Note over INP: Muss vor ImGui_ImplGlfw_InitForOpenGL für die Callback-Verkettung erfolgen

    OS->>MGUI: configurarGUI(ContextoEditor)
    Note over MGUI: ImGui::CreateContext(), FuentesEditor::cargar(),<br/>EditorEventBus abonnieren, DockingEnable, aplicarImguiIni,<br/>TemaEditor::aplicarEstilo(), ImGui_ImplGlfw/OpenGL3_Init,<br/>loadScene() falls ein Projekt aktiv ist

    OS->>LOOP: ejecutarBucle(ContextoEditor)
    LOOP-->>OS: glfwWindowShouldClose == true
    OS->>LOOP: cerrarEditor(ContextoEditor)
```

### Technischer Ablauf von Start und Beendigung Schritt für Schritt

1. **Einstiegspunkt (`main.cpp`)**: Unter Windows konvertiert `WinMain` `GetCommandLineW` über `CommandLineToArgvW` und `WideCharToMultiByte(CP_ACP)`, bevor an `EjecutarMotor(argc, argv)` delegiert wird.
2. **Vorinitialisierung (`MainArranque.cpp::prepararArranque`)**:
   - Unter `FUNSHI_CEF` wird `WebUIRuntime::ejecutarSubproceso(argc, argv)` vor dem Öffnen von Fenster, Logs oder OpenGL ausgeführt; bei Rückgabewert `>= 0` wird sofort beendet (Chromium-Kindprozess).
   - Installiert `std::set_terminate(registrarExcepcionNoCapturada)` und registriert den Hauptthread (`Hilos::fijarHiloPrincipal()`).
   - Wertet Argumente (`--proyecto`, `--juego`, `--abrir`, `*.fnep`) sowie `JuegoExportado.json` aus, falls neben der ausführbaren Datei vorhanden.
   - Leitet `stdout`/`stderr` per `freopen` in das erste beschreibbare Verzeichnis aus `RutasLog::candidatas()` um.
3. **Fenster- und Kontexterstellung (`Ventana::initVentana`)**:
   - Fordert OpenGL **4.3 Core** (`GLFW_OPENGL_FORWARD_COMPAT`, 4× MSAA) an. Bei Fehlschlag erfolgt ein Fallback auf **3.3 Core** mit 4× MSAA und danach auf **3.3 Core** ohne MSAA.
   - Lädt die GL-Funktionszeiger über `Rendering::Backend::activeBackend().init()` (`GLFuncs::init()`) und fragt `CapacidadesGrafico` ab (`registrarCapacidadesGrafico()`).
   - `Ventana::capturarEstado()` und `Ventana::restaurarEstado(EstadoVentana)` sichern und stellen Auflösung, Position, Vollbild, maximierten Zustand und VSync beim Betreten und Verlassen des Play-Modus im Editor wieder her.
4. **Callback-Verkettung**: `EditorInput::registrarCallbacks(window)` wird **vor** `ImGui_ImplGlfw_InitForOpenGL(window, true)` ausgeführt, sodass ImGui seine Wrapper darüberlegt und Ereignisse an `EditorInput` weiterleitet.
5. **Geordnetes Beenden (`MainBucle.cpp::cerrarEditor`)**:
   1. `scene->cerrarSimulacionAntesDeGuardar()` und `gestor.guardarProyectoCompleto(false)` (speichert die Szene nur bei ausstehenden Änderungen).
   2. `scene->descargarScripts()` und `ScriptRuntime::apagarScripts()` (bricht `TareasScript` ab, wartet auf Abschluss und fährt die JVM herunter).
   3. `CargadorMods::descargar(modsCargados)` in umgekehrter Ladereihenfolge.
   4. Abwarten ausstehender Benutzerspeicherungen (`esperarGuardadosUsuarioPendientes()`) und `MotorHilos::apagarCompartido()`.
   5. Zerstörung in umgekehrter Reihenfolge: `delete input` → `delete scene` → `delete managerOfGUI`.
   6. `WebUIRuntime::apagar()`, Herunterfahren der ImGui-Backends (`OpenGL3`, `Glfw`, `DestroyContext`), `backend.shutdown()`, `delete auxVentana`, `glfwTerminate()`.

---

## 2. Eigenständige Einstiegspunkte (`Runtime/`)

Speicherort: `src/Runtime/NucleoRuntimeJuego.{h,cpp}`, `src/Runtime/main_juego.cpp`, `src/Runtime/Android/MainAndroid.cpp`, `src/Runtime/Android/GestorAssetsAndroid.{h,cpp}`.

```mermaid
graph TD
    subgraph DESKTOP ["Desktop-Runtime (main_juego.cpp)"]
        D1["WebUIRuntime::ejecutarSubproceso()"]
        D2["UTC-Log + Hilos::fijarHiloPrincipal() + setHotReloadHabilitado(false)"]
        D3["ConfigJuegoExportado::leer(JuegoExportado.json)"]
        D4["Ventana (GL 3.3/4.3 Core) + ImGui (ohne Docking, IniFilename=nullptr)"]
        D5["GameScene(nullptr, activeBackend()) + EditorInput(modoSoloJuego=true)"]
        D6["CatalogoEscenasJuego::leerExportado() + InputActions.json + Rendimiento.json"]
        D7["ApplicationState::Playing + Schleife glfwPollEvents -> update -> gameScene -> swap"]
    end

    subgraph ANDROID ["Android-Runtime (MainAndroid.cpp)"]
        A0["JNI_OnLoad -> BackendJava::adoptarJvmExterna(vm)"]
        A1["android_main -> FUNSHI_SAVE_DIR = internalDataPath"]
        A2["GestorAssetsAndroid::sincronizarAssetsADisco() via funshi_manifest.txt + funshi_build_id.txt"]
        A3["APP_CMD_INIT_WINDOW -> EGL + OpenGL ES 3.0 + ImGui (#version 300 es)"]
        A4["NucleoRuntimeJuego::iniciar(directorioDatos)"]
        A5["ALooper_pollOnce + procesarEntradaTactil + actualizarMargenesSeguros"]
        A6["NucleoRuntimeJuego::pasoFrame(dt, w, h) + eglSwapBuffers"]
    end

    D1 --> D2 --> D3 --> D4 --> D5 --> D6 --> D7
    A0 --> A1 --> A2 --> A3 --> A4 --> A5 --> A6
```

- **`NucleoRuntimeJuego`** kapselt den portablen Kern des exportierten Spiels: lädt `JuegoExportado.json`, `CatalogoEscenasJuego`, `InputActions.json` (mit überschreibbarem Benutzerprofil) und `Rendimiento.json`; übersetzt Multi-Touch-`AccionToque` (Zeiger 0 auf Maus/UI und alle Zeiger auf `TOUCH_POINTER_<id>`) und wendet sichere Bildschirmränder an (`fijarMargenesSegurosUI`).

---

## 3. Hauptschleife pro Frame (`MainBucle.cpp`)

Speicherort: `src/MainBucle.cpp::ejecutarBucle`, `src/EngineTime.{h,cpp}`.

```mermaid
flowchart TD
    S1["1. glfwPollEvents() — Input- und Drop-Callbacks"]
    S2["2. puenteControl.alComenzarCuadro() — UDP-CLI-Befehle (bis zu 64)"]
    S3["3. WebUIRuntime::bombear() — CefDoMessageLoopWork falls FUNSHI_CEF"]
    S4["4. Time::limitFPS(60) + deltaTime = Time::getDeltaTime()"]
    S5["5. input->aplicarMovimiento(deltaTime) falls Arbeitsbereich == Escena"]
    S6["6. OrquestadorEstadoGUI -> GameScene synchronisieren (start, modoJuego, pausa, reset, cursor)"]
    S7["7. scene->update(deltaTime) — läuft immer für Play/Stop-Flanken"]
    S8["8. MotorScript::consumirSolicitudCierreJuego() + CargadorMods::actualizar(dt)"]
    S9["9. FondoEscena::limpiar(backend, fondo) — löscht Farb- und Tiefenpuffer"]
    S10["10. ImGui NewFrame (wendet TemaEditor erneut an bei EscalaInterfaz::tomarCambio)"]
    S11["11. gestor.procesarCargaIniDiferida() + revisarArchivosExternosProyecto(dt)"]
    S12["12. glfwGetFramebufferSize -> auxVentana->redimension(w, h)"]
    S13["13. mainMenu->ConsultarCierre() prüfen + Menüsichtbarkeit synchronisieren"]
    S14["14. gestor.sincronizarProyectoDesdeMenu / eliminar / importar"]
    S15{"15. Menü aktiv oder Szene?"}
    S16["mainMenu->Renderizar()"]
    S17["Arbeitsbereich Escena: DockSpace + TreeFiles + ContentFolder + scene->gameScene() + PanelesMods"]
    S18["Arbeitsbereich Animaciones / Sprites / Efectos: MenuBar + renderizarPantallaCompleta()"]
    S19["16. sidebarOrbitaGUI->dibujar() + ImGui::Render() + RenderDrawData()"]
    S20["17. puenteControl.alTerminarCuadro(leerVentana) — PNG-Screenshots und step"]
    S21["18. glfwSwapBuffers(window) + Estadisticas::global().cerrarCuadro(ms)"]

    S1 --> S2 --> S3 --> S4 --> S5 --> S6 --> S7 --> S8 --> S9 --> S10 --> S11 --> S12 --> S13 --> S14 --> S15
    S15 -->|MainMenu| S16 --> S19
    S15 -->|Escena| S17 --> S19
    S15 -->|Andere Arbeitsbereiche| S18 --> S19
    S19 --> S20 --> S21 --> S1
```

---

## 4. Zustandsautomat und Orchestrator (`States/`)

Speicherort: `src/States/ApplicationStateMachine.{h,cpp}`, `src/States/OrquestadorEstadoGUI.{h,cpp}`.

```mermaid
stateDiagram-v2
    [*] --> MainMenu : Normaler Start
    [*] --> Editing : "--proyecto / *.fnep"
    [*] --> Playing : "--juego / JuegoExportado.json"

    MainMenu --> Editing : "iniciarEstudio()"
    Editing --> MainMenu : "manejarTeclaEscape()"

    Editing --> Debugging : "manejarTeclaSimulacion(Depuracion / F5)"
    Editing --> Playing : "manejarTeclaSimulacion(Juego) / iniciarJuego()"

    Debugging --> Debugging : "F6 (schaltet simulacionPausada_ um) / Reset (solicitudReset_)"
    Playing --> Playing : "F6 (schaltet simulacionPausada_ um) / Reset (solicitudReset_)"

    Debugging --> Editing : "manejarTeclaSimulacion(Stop / F7)"
    Playing --> Editing : "manejarTeclaSimulacion(Stop / F7)"

    MainMenu --> Exiting : "Fenster schließen"
    Editing --> Exiting : "Fenster schließen"
    Debugging --> Exiting : "Fenster schließen"
    Playing --> Exiting : "Fenster schließen"
    Exiting --> [*]
```

### Genaue Regeln von `OrquestadorEstadoGUI`

| Methode / Abfrage | Verhalten |
|---|---|
| `iniciarEstudio()` | Übergang `MainMenu -> Editing`; gibt nur dann `true` zurück, wenn tatsächlich ein Zustandswechsel stattfand |
| `manejarTeclaEscape()` | Ohne Wirkung während `Debugging` oder `Playing` (die `Escape`-Taste gelangt ins Spiel); aus `Editing` wird `solicitudMostrarEditor_` geleert und zu `MainMenu` gewechselt |
| `manejarTeclaSimulacion(Depuracion \| Juego)` | Nur aus `Editing`: setzt `simulacionPausada_ = false`, aktiviert `solicitudOcultarEditor_ = true` und wechselt zu `Debugging` oder `Playing` |
| `manejarTeclaSimulacion(Pausa)` | Während der Simulation (`Debugging` oder `Playing`) wird `simulacionPausada_` invertiert, ohne `ApplicationState` zu ändern |
| `manejarTeclaSimulacion(Stop)` | Während der Simulation wird die Pause aufgehoben, `solicitudMostrarEditor_ = true` aktiviert und zu `Editing` zurückgekehrt |
| `manejarTeclaSimulacion(Reset)` / `solicitarReset()` | Während der Simulation wird das einmalig konsumierte Flag `solicitudReset_` gesetzt |
| `consumirSolicitud*()` | Einmaliger Verbrauch pro Frame (`Reset`, `OcultarEditor`, `MostrarEditor`) |
| `menuDebeEstarVisible()` / `escenaDebeCorrer()` | `is(MainMenu)` und dessen Negation; `enSimulacion()` = `Debugging \|\| Playing`; `dentroDelEditor()` = `Editing \|\| Debugging \|\| Playing` |

---

## 5. Eingabefluss (`Input/`)

Speicherort: `src/Input/EditorInput.{h,cpp}`, `EditorInputTeclado.cpp`, `EditorInputRaton.cpp`, `IEstadoInterfaz.h`, `EstadoOrbita.h`, `AtajosEditor.h`, `InputScripts.{h,cpp}`, `Acciones/MapaAccionesJuego.h`.

```mermaid
flowchart LR
    GLFW["GLFW-Callbacks<br/>(Key / CursorPos / MouseBtn / Scroll)"]
    IMGUI["ImGui_ImplGlfw<br/>(aktualisiert WantCapture*)"]
    EI["EditorInput"]
    EST["IEstadoInterfaz<br/>(EstadoInterfazImGui)"]
    ISC["InputScripts<br/>(Tasten, Maus, Gamepad, Touch)"]
    MAP["MapaAccionesJuego<br/>(InputActions.json)"]
    ORQ["OrquestadorEstadoGUI"]
    CAM["CameraComponent"]
    CMD["EditorController / GestorComandos"]

    GLFW --> IMGUI --> EI
    EI -->|"leitet immer weiter"| ISC
    ISC --> MAP
    EI -->|"fragt Capture ab"| EST
    EI -->|"Escape / F5 / F6 / F7"| ORQ
    EI -->|"aplicarMovimiento(dt) / look / pan / orbit / zoom2D"| CAM
    EI -->|"Ctrl+Z / Ctrl+Y / Ctrl+D / Ctrl+S"| CMD
```

### Dispatch-Regeln Schritt für Schritt

1. **Tastatur (`EditorInput::onKey`)**:
   - Leitet das Ereignis **immer** an `InputScripts::onKey` weiter (aktualisiert `estadosTeclas_`, `pressEdge` und `releaseEdge`).
   - Ist `modoSoloJuego_` aktiv, wird ohne Verarbeitung von Editor-Tastenkürzeln zurückgekehrt.
   - `GuardarProyecto` (`Ctrl+S`): gesteuert durch `AtajosEditor::debeGuardar()`, führt `accionGuardar()` **auch dann** aus, wenn ein ImGui-Textfeld den Fokus hat (außer im Modus `Playing`).
   - `Deshacer` (`Ctrl+Z`), `Rehacer` (`Ctrl+Y`), `EliminarSeleccion` (`Ctrl+D`/`Delete`), `SeleccionarAnterior` (`Alt+Up`), `SeleccionarTodo` (`Ctrl+A`): treten hinter aktiven Textfeldern zurück (`AtajosEditor::cedeAlCampoDeTexto()`).
   - Bewegungstasten (`CamaraAdelante..Bajar`): aktualisieren lediglich boolesche Zustandsflags (`teclaAdelante..teclaAbajo`).
2. **Bewegung pro Frame (`EditorInput::aplicarMovimiento(dt)`)**:
   - Wird nur im Arbeitsbereich `Escena` ausgeführt, wenn `!modoJuegoActivo()`, `!capturaTeclado()`, `!orbitando` und (`!scene->isEditorActivo() || mouseDerechoParaNavegar`) gelten.
   - In 2D-Projekten (`DimensionProyecto::DosD`) werden Vorwärts/Rückwärts auf `+Y`/`-Y` abgebildet. Überschreitet die Länge des kombinierten Vektors `1.0f`, wird er vor dem Aufruf von `camara->moverDireccion(dir, dt * sensibilidadMovimiento)` normalisiert.
3. **Maus und Gamepad**:
   - **Spielmodus**: `Ctrl + Rechtsklick` aktiviert `cursorLiberadoDelJuego_`, um einen von Skripten gesperrten Cursor freizugeben; ein Klick außerhalb der GUI gibt ihn wieder an das Spiel zurück. `aplicarModoCursor()` fragt `glfwGetGamepadState(GLFW_JOYSTICK_1)` ab und leitet es an `InputScripts` weiter.
   - **Linksklick (`ModoViewport::Pan`)**: Ziehen verschiebt die Kamera (`camara->desplazarPlanoVista`); Loslassen unterhalb der Schwelle fordert eine Auswahl an (`solicitarSeleccionClic`).
   - **Rechtsklick**: Bei ausgeblendeter GUI und `cursorOcultoPorC` in 3D wird der Orbit-Modus aktiviert (`camara->orbitAround` mit Radius in `[3, 50]`); andernfalls wird die freie Navigation aktiviert (`updateYaw`), und ein kurzer Klick ohne Bewegung (`<= 6 px`) öffnet das Kontextmenü des Viewports.
4. **Spielaktionen (`MapaAccionesJuego`)**: wertet `TipoAccionJuego` (`Digital`, `Eje1D`, `Eje2D`) aus, indem `DispositivoEntrada` (`Teclado`, `MouseBoton`, `MouseEje`, `GamepadBoton`, `GamepadEje`, `TactilVirtual`) kombiniert und atomar in `InputActions.json` gespeichert werden.

---

## 6. `MenusGUI`-Architektur (MVP) und Editor-Ereignisbus (`EditorEventBus`)

Speicherort: `src/GUI/MenusGUI/`, `src/Events/EditorEventBus.{h,cpp}`, `src/GUIManager/GUIManager.{h,cpp}`, `src/MainGUI.cpp`.

```mermaid
graph TD
    subgraph MVP ["Paket GUI/MenusGUI (MVP + Fassade)"]
        MG["MenuGUI (Fassade)<br/>Eigentümer von Model, Presenter und View"]
        PR["StartMenuPresenter<br/>Brücke Engine <-> Model"]
        MM["MenuModel (rein, ohne ImGui/GLFW)<br/>Vista: Principal | Opciones | ConfigProyecto | Ninguna"]
        MV["MenuView (ImGui)<br/>MenuViewProyectos / Opciones / Importar"]
    end

    BUS["EditorEventBus (Eigentum von GUIManager)<br/>15 EditorEventType · max. Tiefe 16"]
    MAIN["Abonnenten in MainGUI.cpp"]
    GM["Abonnenten in GUIManager.cpp"]
    PUB["Weitere Herausgeber<br/>SceneMenuBarInterface, RenombrarElemento,<br/>SoltarEnCarpeta, ContentFolderInterface, GameSceneGUI"]

    MG --> PR
    MG --> MM
    MG --> MV
    PR --> MM
    MV --> MM
    MV --> PR
    MM -->|"OnCampoCambio"| MG
    MG -->|"publicarCambio()"| BUS
    PUB -->|"publish(EditorEvent)"| BUS
    BUS --> MAIN
    BUS --> GM
```

### Vollständige Tabelle der Kanäle von `EditorEventBus`

| `EditorEventType` | Herausgeber | Abonnent und technische Wirkung |
|---|---|---|
| `AparienciaCambio` | `MenuGUI` | `MainGUI`: aktualisiert `scene->setApariencia()`, `TemaEditor::aplicarEstilo()`, `backend.setClearColor()` und `editorConfig.solicitarGuardadoGeneral()` |
| `EscalaInterfazCambio` | `MenuGUI` | `MainGUI`: `EscalaInterfaz::fijarPreferencia()` (vor dem nächsten `ImGui::NewFrame()` erneut angewendet) + allgemeines Speichern |
| `IdiomaCambio` | `MenuGUI` | `MainGUI`: `Localizacion::fijarIdiomaActual()` + allgemeines Speichern |
| `SensibilidadCambio` | `MenuGUI` | `MainGUI`: `scene->setSensibilidadCamara()` + allgemeines Speichern |
| `SensibilidadMovimientoCambio` | `MenuGUI` | `MainGUI`: `scene->setSensibilidadMovimientoCamara()` + allgemeines Speichern |
| `VolumenCambio` | `MenuGUI` | `MainGUI`: `audioEngine->setVolumenMaestro()` + allgemeines Speichern |
| `AtajosEditorCambio` | `MenuGUI` | `MainGUI`: `input->setMapaAtajos(editorConfig.resolverAtajosActivos())` + allgemeines Speichern |
| `ReiniciarConfiguracion` | `MenuGUI` | `MainGUI`: `editorConfig.restablecer()` unter Beibehaltung von Projekt/Dimension/Szene, wendet Standardwerte erneut an und speichert Konfiguration |
| `VentanaEstadoCambio` | `SceneMenuBarInterface`, `MenuContextualViewportGUI` | `MainGUI`: schaltet Fenstersichtbarkeit um (`CameraList`, `InputActions`, `Rendimiento`, `Git` oder `GUIManager::setEstadoVentana`) und persistiert Projektkonfiguration |
| `ArchivosReubicados` | `RenombrarElemento`, `soltarEnCarpeta` | `MainGUI`: `gestor.manejarArchivosReubicados()` schreibt Asset-Referenzen in der Szene um und speichert |
| `CamaraActivaCambio` | `GameSceneGUI` | `GUIManager`: löst `ObjetoHandle` auf und wählt das Objekt in `EditorController` aus |
| `AbrirEnEditorTexto` | `ContentFolderInterface` | `GUIManager`: bricht Tab-Wiederherstellung ab und öffnet einen Tab in `EditorTextoInterface` |
| `AbrirEnAnimaciones` | `ContentFolderInterface`, `Settings*` | `GUIManager`: lädt Datei/Objekt in `EditorAnimaciones` und wechselt den aktiven Arbeitsbereich zu `Animaciones` |
| `AbrirEnEditorSprites` | `ContentFolderInterface` | `GUIManager`: öffnet Bild in `EditorSprites` und wechselt den aktiven Arbeitsbereich zu `Sprites` |
| `VentanaActivaCambio` | Reserviert | Im Enum reserviert |

---

## 7. Editor-Panels, Arbeitsbereiche, Thema und Lokalisierung

Speicherort: `src/GUIManager/`, `src/GUI/{DockSpaceGUI,ObjetosGUI,EspaciosTrabajo,Tema,Widgets}`, `src/Localizacion/`.

### Struktur von `GUIManager` und `DockSpaceInterface`
- **Anfänglicher DockSpace**: Links oben (`SelectedObjects` + `Escenas`), links unten (`BrowseFile`), rechts (`Settings` + `CameraList`), unten (`ShowFolder` + `Terminal`), Mitte (`SceneView` mit `ImGuiDockNodeFlags_PassthruCentralNode`).
- **4 Arbeitsbereiche (`EspacioTrabajoEditor`)**: `Escena` (0), `Animaciones` (1, `EditorAnimaciones` Zustandsgraph), `Sprites` (2, `EditorSprites` auf `LienzoSprite`), `Efectos` (3, `EditorEfectos` mit `VistaPreviaEfecto`). Beim Wechsel weg von `Escena` und zurück erfasst und restauriert `DockSpaceInterface` den Tab-Zustand in 2 Frames (`capturarEstadoTabs()` / `aplicarRestauracionTabsSiPendiente()`).
- **Inspektor (`SettingsObjectInterface`)**: verwaltet `ListaDE<SettingsComponent*>` und gleicht diese nur bei `SceneEventType::ComponentStructureChanged`, `ObjectDeleted` und `SceneCleared` ab. Erstellt Panels über `CatalogoComponentes::crearPanel` (42 konkrete `Settings*`-Klassen). Bei Mehrfachauswahl nutzt es `EdicionMultiple::Replicador`, um ausschließlich die geänderte Eigenschaft auf alle ausgewählten Objekte zu übertragen.
- **Thema und Skalierung (`GUI/Tema/` + `GUI/Widgets/`)**: `FuentesEditor::cargar()` kombiniert `NotoSans-Regular.ttf` + `NotoSansJP-Regular.otf` sowie `NotoSans-Bold.ttf` (`negrita()`) und `NotoSansMono-Regular.ttf` (`monoespaciada()`). `EscalaInterfaz::vigente()` begrenzt den Faktor auf `[0.5, 4.0]`; `Ui::px(n)` skaliert relativ zur Design-Schriftgröße von `13.0f` px. `Widgets` stellt standardisierte Steuerelemente bereit (`comenzarCaja`/`terminarCaja`, Zeilen bei 38 %, X/Y/Z-Vektoren, `Edicion{cambio, empezo, termino}` zur Bündelung von Drag-Vorgängen in einem einzelnen Befehl).

### Positionsbasierte Lokalisierung (`Localizacion/`)

```mermaid
flowchart LR
    INC["Localizacion/Textos.inc<br/>6 Blöcke x 962 Einträge = 5772 Literale"]
    ENUM["enum class Texto (0..961)<br/>erzeugt aus Block 0 (es)"]
    TAB["constexpr const char* kTextos[5772]<br/>4 static_assert prüfen Reihenfolge und Parität"]
    ATOM["std::atomic&lt;size_t&gt; gIdiomaActual"]
    API["Localizacion::tr(Texto) / texto(n, t)<br/>Index = n * 962 + t (O(1))<br/>Fallback auf Block 0 falls leer"]
    ID["Localizacion::etiqueta(t) / WindowNames::titulo(id)<br/>Format: '<text>###<idFijo>'"]

    INC --> ENUM
    INC --> TAB
    ATOM --> API
    ENUM --> API
    TAB --> API
    API --> ID
```

- Sprachen in strikter Reihenfolge nummeriert: `0` `"es"` (`Español`), `1` `"en"` (`English`), `2` `"pt"` (`Português`), `3` `"ru"` (`Русский`), `4` `"de"` (`Deutsch`), `5` `"ja"` (`日本語`).
- Das Suffix `###<idFijo>` stellt sicher, dass ImGui beim Live-Sprachwechsel dieselbe interne ID für Fenster, Modals und Steuerelemente beibehält.

---

## 8. Undo/Redo-Befehlspipeline (`Comandos/`)

Speicherort: `src/Comandos/`, `src/GUI/ObjetosGUI/CambioPanel.{h,cpp}`.

```mermaid
sequenceDiagram
    participant UI as "GUI / EditorInput / IApiEscena"
    participant GC as "GestorComandos (maxHistorial=50)"
    participant CMD as "Konkretes IComando"
    participant EC as "EditorController"
    participant REG as "SceneRegistry"

    UI->>GC: ejecutar(unique_ptr~IComando~)
    GC->>CMD: ejecutar()
    CMD->>REG: getObjectByID(idObjeto)
    CMD->>EC: Szenen- / Physik- / Komponenten-Mutation
    EC->>REG: wendet Änderung an + EventBus::publish()
    GC->>GC: push historialDeshacer (verwirft Anfang falls > 50) + clear historialRehacer

    Note over UI,REG: Rückgängig (Ctrl+Z)
    UI->>GC: deshacer()
    GC->>CMD: deshacer()
    CMD->>REG: getObjectByID(idObjeto)
    CMD->>EC: macht Änderung rückgängig / stellt besessenen Teilbaum oder Komponente wieder her
    GC->>GC: verschiebt Befehl nach historialRehacer

    Note over UI,REG: Wiederherstellen (Ctrl+Y)
    UI->>GC: rehacer()
    GC->>CMD: ejecutar()
    GC->>GC: verschiebt Befehl zurück nach historialDeshacer
```

### Vollständiger Befehlskatalog (`Comandos/`)

| Kategorie | Konkrete Klassen (`: public IComando`) | Eigentums- und Rückgängig-Strategie |
|---|---|---|
| Zusammengesetzt | `ComandoAgrupado` | Führt Unterbefehle in Vorwärtsrichtung aus und macht sie in umgekehrter Reihenfolge rückgängig |
| `Componentes/` | `AgregarComponenteComando`, `QuitarComponenteComando`, `AjustarPropiedadesEscenaComando`, `AjustarRectUIComando`, `AjustarVariableComando` | Extrahiert/besitzt `unique_ptr<Component>`, solange rückgängig gemacht/entfernt; `antes_`/`despues_`-Snapshots für Eigenschaften und Variablen |
| `Objetos/` | `CrearObjetoComando`, `BorrarObjetoComando`, `DuplicarObjetoComando`, `EstablecerTagComando`, `LimpiarEscenaComando`, `ReparentarComando` | Extrahiert und besitzt ganze Teilbäume (`vector<unique_ptr<GameObject>>`) über `extraerSubarbol`/`restaurarSubarbol`; `LimpiarEscenaComando` bewahrt die Hauptkamera und ihre Geschwisterposition |
| `Terreno/` | `CapasTerrenoComando`, `PincelTerrenoComando`, `ResolucionTerrenoComando` | Nach der Bearbeitung mit `yaAplicado_ = true` erzeugt; wenden geteilte `ParcheTerreno` oder `DatosTerrenoAsset` an |
| `Tilemap/` | `PintarTilesComando` | Liste von `CambioTile`, angewendet über `PincelTilemap::rehacer`/`deshacer` |
| `Transform/` | `TransformComando` | Momentaufnahme von Translation, Rotation (Winkel+Achse) und Skalierung |
| Inspektor | `CambioPanel::ComandoFuncion` | Kapselt Lambdas `(descripcion, hacer, deshacer)` für Inspektor-Steuerelemente mit ID-Auflösung |

- **Zeigersicherheit**: Kein Befehl speichert rohe `GameObject*`-Zeiger; alle lösen bei jedem `ejecutar()`/`deshacer()` über `SceneRegistry::getObjectByID(id)` auf.
- **Simulations-Rücksetzung**: Beim Start von Play/Debugging merkt sich `GameScene` `(cantidadDeshacer(), ultimo())` und ruft beim Stoppen oder Zurücksetzen `GestorComandos::descartarHastaMarca(...)` auf, um flüchtige Bearbeitungen aus der Simulation zu verwerfen.
