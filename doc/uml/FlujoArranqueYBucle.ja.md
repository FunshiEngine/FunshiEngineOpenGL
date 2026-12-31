# 起動フロー、メインループ、状態遷移、入力および GUI — FunshiEngineOpenGL

[Español](FlujoArranqueYBucle.md) · [English](FlujoArranqueYBucle.en.md) · [Português](FlujoArranqueYBucle.pt.md) · [Русский](FlujoArranqueYBucle.ru.md) · [Deutsch](FlujoArranqueYBucle.de.md) · **日本語**

エンジンの 3 つのエントリーポイント、フレーム単位サイクル、ステートマシン、入力処理、MVP メニュー、エディタイベントバス、ローカライズおよび Undo/Redo コマンドシステムのステップバイステップ技術ドキュメントです。

---

## 1. エディタの起動および終了シーケンス (`main.cpp`)

配置場所: `src/main.cpp`、`src/MainDetalle.h`、`src/MainArranque.cpp`、`src/MainGUI.cpp`、`src/MainBucle.cpp`、`src/Ventana.{h,cpp}`、`src/EngineTime.{h,cpp}`。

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
    Note over ARR: 1. FUNSHI_CEF 時に CEF ejecutarSubproceso() を実行 (>= 0 なら終了)<br/>2. CEF inicializar(), set_terminate(), Hilos::fijarHiloPrincipal()<br/>3. --proyecto / --juego / --abrir / *.fnep / JuegoExportado.json を解析<br/>4. redirigirSalidaALog() で logs/FunshiEngineGL_#lt;UTC#gt;.log へ出力<br/>5. UbicacionMotor::anotarEsteProceso()
    ARR-->>OS: ArgumentosEditor

    OS->>VEN: auxVentana->initVentana()
    Note over VEN: GLFW 初期化 -> GL 4.3 Core 4x MSAA -> フォールバック 3.3 Core 4x -> 3.3 Core 0x<br/>activeBackend().init() + diagnosticoGPU() + registrarCapacidadesGrafico()

    OS->>GUI: new GUIManager(window)
    Note over GUI: FileManager, MenuGUI, DockSpace, パネル群, IconosGUI,<br/>PortapapelesSistema, ReceptorDropGlfw を生成し EditorEventBus を購読

    OS->>GS: new GameScene(managerOfGUI, activeBackend())
    Note over GS: SceneRegistry, PhysicsEngine, AssetManager, TextureManager,<br/>GestorShaders, SceneRenderer, EditorController, SceneSerializer, AudioEngine を生成

    OS->>INP: new EditorInput(scene, &appStateMachine, &orquestadorDeGUI, estadoInterfaz)
    OS->>CFG: Time::start(), migrarDatosDesdeRutaOriginal(), cargarGeneral(), asegurarEstructuraBase()
    OS->>CFG: ProyectoInicial::resolver() -> GestorDeProyectos
    OS->>MOD: GestorMods::descubrir(Motor) -> CargadorMods::cargar()
    OS->>CFG: prepararProyectoAlArrancar() (CLI/.fnep プロジェクト指定時)
    OS->>INP: registrarCallbacks(window) + aplicarModoCursor(window)
    Note over INP: ImGui_ImplGlfw_InitForOpenGL より前に実行 (同関数は EditorInput のコールバックの上に自身のコールバックを連鎖させる)

    OS->>MGUI: configurarGUI(ContextoEditor)
    Note over MGUI: ImGui::CreateContext(), FuentesEditor::cargar(),<br/>EditorEventBus 購読, DockingEnable, gestor.aplicarImguiIniDelProyectoActual(),<br/>TemaEditor::aplicarEstilo(), ImGui_ImplGlfw/OpenGL3_Init,<br/>アクティブプロジェクトがあれば loadScene()

    OS->>BUC: ejecutarBucle(ContextoEditor)
    BUC-->>OS: glfwWindowShouldClose == true
    OS->>BUC: cerrarEditor(ContextoEditor)
```

### 起動・終了のステップバイステップ技術解説

1. **エントリーポイント（`main.cpp`）**: Windows では `WinMain` が `CommandLineToArgvW` と `WideCharToMultiByte(CP_ACP)` を用いて `GetCommandLineW` を変換してから `EjecutarMotor(argc, argv)` に委譲します。
2. **事前初期化（`MainArranque.cpp::prepararArranque`）**:
   - `FUNSHI_CEF` 有効時は、ウィンドウ・ログ・OpenGL を開く前に `WebUIRuntime::ejecutarSubproceso(argc, argv)` を実行し、戻り値が `>= 0` なら直ちに終了します（Chromium サブプロセス）。
   - `std::set_terminate(registrarExcepcionNoCapturada)` を設定し、メインスレッドを登録します（`Hilos::fijarHiloPrincipal()`）。
   - コマンドライン引数（`--proyecto`、`--juego`、`--abrir`、`*.fnep`）および実行ファイルと同階層の `JuegoExportado.json` を解決します。
   - `freopen` により `stdout`/`stderr` を `RutasLog::candidatas()` の最初の書き込み可能ディレクトリへリダイレクトします。
3. **ウィンドウとコンテキスト生成（`Ventana::initVentana`）**:
   - OpenGL **4.3 Core**（`GLFW_OPENGL_FORWARD_COMPAT`、4× MSAA）を要求します。失敗した場合は 4× MSAA 付き **3.3 Core**、次に MSAA なし **3.3 Core** で再試行します。
   - `Rendering::Backend::activeBackend().init()`（`GLFuncs::init()`）経由で GL 関数ポインタを読み込み、`CapacidadesGrafico` を問い合わせます（`registrarCapacidadesGrafico()`）。
   - `Ventana::capturarEstado()` および `Ventana::restaurarEstado(EstadoVentana)` により、エディタでの Play モード進入・離脱時に解像度、位置、フルスクリーン、最大化状態、VSync を保存・復元します。
4. **コールバックの連鎖**: `EditorInput::registrarCallbacks(window)` は `ImGui_ImplGlfw_InitForOpenGL(window, true)` の**前**に実行されます。ImGui はそれらのコールバックの上にラッパーを設定し、各イベントを `EditorInput` へ転送します。
5. **順序付き終了処理（`MainBucle.cpp::cerrarEditor`）**:
   1. `scene->cerrarSimulacionAntesDeGuardar()` および `gestor.guardarProyectoCompleto(false)`（未保存の変更がある場合のみシーンを保存）。
   2. `scene->descargarScripts()` および `ScriptRuntime::apagarScripts()`（`TareasScript` をキャンセル・待機して JVM をシャットダウン）。
   3. `CargadorMods::descargar(modsCargados)` を読み込み時と逆順で実行。
   4. 保留中のユーザー保存をドレイン（`esperarGuardadosUsuarioPendientes()`）し、`MotorHilos::apagarCompartido()` を実行。
   5. 逆順破棄: `delete input` → `delete scene` → `delete managerOfGUI`。
   6. `WebUIRuntime::apagar()`、ImGui バックエンド終了（`OpenGL3`、`Glfw`、`DestroyContext`）、`backend.shutdown()`、`delete auxVentana`、`glfwTerminate()`。

---

## 2. スタンドアロン・エントリーポイント (`Runtime/`)

配置場所: `src/Runtime/NucleoRuntimeJuego.{h,cpp}`、`src/Runtime/main_juego.cpp`、`src/Runtime/Android/MainAndroid.cpp`、`src/Runtime/Android/GestorAssetsAndroid.{h,cpp}`。

```mermaid
flowchart TD
    subgraph DESKTOP ["Desktop ランタイム (main_juego.cpp)"]
        D1["WebUIRuntime::ejecutarSubproceso()"]
        D2["UTC ログ + Hilos::fijarHiloPrincipal() + setHotReloadHabilitado(false)"]
        D3["ConfigJuegoExportado::leer(JuegoExportado.json)"]
        D4["Ventana (GL 4.3 Core / 3.3 Core) + ImGui (Docking なし, IniFilename=nullptr)"]
        D5["GameScene(nullptr, activeBackend())"]
        D6["CatalogoEscenasJuego::leerExportado() + InputActions.json + Rendimiento.json"]
        D7["ApplicationState::Playing + EditorInput + setModoSoloJuego(true) + registrarCallbacks()"]
        D8["WebUIRuntime::inicializar() (FUNSHI_CEF)"]
        D9["ループ glfwPollEvents -> update -> gameScene -> swap"]
    end

    subgraph ANDROID ["Android ランタイム (MainAndroid.cpp)"]
        A0["JNI_OnLoad -> BackendJava::adoptarJvmExterna(vm)"]
        A1["android_main -> FUNSHI_SAVE_DIR = internalDataPath"]
        A2["GestorAssetsAndroid::sincronizarAssetsADisco() (funshi_manifest.txt + funshi_build_id.txt 使用)"]
        A3["APP_CMD_INIT_WINDOW -> EGL + OpenGL ES 3.0 + ImGui (#version 300 es)"]
        A4["NucleoRuntimeJuego::iniciar(directorioDatos)"]
        A5["ALooper_pollOnce + procesarEntradaTactil + actualizarMargenesSeguros"]
        A6["NucleoRuntimeJuego::pasoFrame(dt, w, h) + eglSwapBuffers"]
    end

    D1 --> D2 --> D3 --> D4 --> D5 --> D6 --> D7 --> D8 --> D9
    A0 --> A1 --> A2 --> A3 --> A4 --> A5 --> A6
```

- **`NucleoRuntimeJuego`** はエクスポートゲームのポータブルなコアをカプセル化します。`JuegoExportado.json`、`CatalogoEscenasJuego`、`InputActions.json`（上書き可能なユーザープロファイル対応）、`Rendimiento.json` を読み込み、マルチタッチ `AccionToque`（ポインタ 0 はマウス／UI、全ポインタは `TOUCH_POINTER_<id>`）を変換し、画面のセーフエリアマージンを適用します（`fijarMargenesSegurosUI`）。

---

## 3. フレーム単位のメインループ (`MainBucle.cpp`)

配置場所: `src/MainBucle.cpp::ejecutarBucle`、`src/EngineTime.{h,cpp}`。

```mermaid
flowchart TD
    S1["1. glfwPollEvents() — Input および Drop コールバック"]
    S2["2. puenteControl.alComenzarCuadro() — UDP CLI コマンド (最大 64 件)"]
    S3["3. WebUIRuntime::bombear() — FUNSHI_CEF 時に CefDoMessageLoopWork"]
    S4["4. Time::limitFPS(60) + deltaTime = Time::getDeltaTime()"]
    S5["5. ワークスペース == Escena の場合に input->aplicarMovimiento(deltaTime)"]
    S6["6. OrquestadorEstadoGUI -> GameScene を同期 (start, modoJuego, pausa, reset, cursor)"]
    S7["7. scene->update(deltaTime) — Play/Stop エッジ検出のため常に実行"]
    S8["8. MotorScript::consumirSolicitudCierreJuego() + CargadorMods::actualizar(dt)"]
    S9["9. FondoEscena::limpiar(backend, fondo) — カラーおよび深度をクリア"]
    S10["10. ImGui NewFrame (EscalaInterfaz::tomarCambio 時は TemaEditor を再適用)"]
    S11["11. gestor.procesarCargaIniDiferida() + revisarArchivosExternosProyecto(dt)"]
    S12["12. glfwGetFramebufferSize -> auxVentana->redimension(w, h)"]
    S13["13. mainMenu->ConsultarCierre() を確認 + メニュー可視性を同期"]
    S14["14. gestor.sincronizarProyectoDesdeMenu / 削除 / インポート"]
    S15{"15. メニュー表示中か Escena か?"}
    S16["mainMenu->Renderizar()"]
    S17["Escena ワークスペース: DockSpace + TreeFiles + ContentFolder + scene->gameScene() + PanelesMods"]
    S18["Animaciones / Sprites / Efectos ワークスペース: MenuBar + renderizarPantallaCompleta()"]
    S19["16. sidebarOrbitaGUI->dibujar() + ImGui::Render() + RenderDrawData()"]
    S20["17. puenteControl.alTerminarCuadro(leerVentana) — PNG キャプチャおよび step"]
    S21["18. glfwSwapBuffers(window) + Estadisticas::global().cerrarCuadro(ms)"]

    S1 --> S2 --> S3 --> S4 --> S5 --> S6 --> S7 --> S8 --> S9 --> S10 --> S11 --> S12 --> S13 --> S14 --> S15
    S15 -->|"MainMenu"| S16 --> S19
    S15 -->|"Escena"| S17 --> S19
    S15 -->|"その他のワークスペース"| S18 --> S19
    S19 --> S20 --> S21 --> S1
```

---

## 4. ステートマシンおよびオーケストレーター (`States/`)

配置場所: `src/States/ApplicationStateMachine.{h,cpp}`、`src/States/OrquestadorEstadoGUI.{h,cpp}`。

```mermaid
stateDiagram-v2
    [*] --> MainMenu : 通常起動
    [*] --> Editing : --proyecto / *.fnep
    [*] --> Playing : --juego / JuegoExportado.json

    MainMenu --> Editing : iniciarEstudio()
    Editing --> MainMenu : manejarTeclaEscape()

    Editing --> Debugging : manejarTeclaSimulacion(Depuracion / F5)
    Editing --> Playing : manejarTeclaSimulacion(Juego) / iniciarJuego()

    Debugging --> Debugging : F6 (simulacionPausada_ を切替) / Reset (solicitudReset_)
    Playing --> Playing : F6 (simulacionPausada_ を切替) / Reset (solicitudReset_)

    Debugging --> Editing : manejarTeclaSimulacion(Stop / F7)
    Playing --> Editing : manejarTeclaSimulacion(Stop / F7)

    MainMenu --> Exiting : ウィンドウ終了
    Editing --> Exiting : ウィンドウ終了
    Debugging --> Exiting : ウィンドウ終了
    Playing --> Exiting : ウィンドウ終了
    Exiting --> [*]
```

### `OrquestadorEstadoGUI` の厳密なルール

| メソッド／クエリ | 動作 |
|---|---|
| `iniciarEstudio()` | `MainMenu -> Editing` へ遷移し、実際に状態変化が起きた場合のみ `true` を返す |
| `manejarTeclaEscape()` | `Debugging` または `Playing` 中は無効（`Escape` キーはゲーム側へ届く）。`Editing` からは `solicitudMostrarEditor_` をクリアして `MainMenu` へ遷移 |
| `manejarTeclaSimulacion(Depuracion \| Juego)` | `Editing` からのみ有効。`simulacionPausada_ = false`、`solicitudOcultarEditor_ = true` を設定し `Debugging` または `Playing` へ切り替え |
| `manejarTeclaSimulacion(Pausa)` | シミュレーション中（`Debugging` または `Playing`）に `ApplicationState` を変えず `simulacionPausada_` を反転 |
| `manejarTeclaSimulacion(Stop)` | シミュレーション中、一時停止を解除して `solicitudMostrarEditor_ = true` を立て、`Editing` へ戻る |
| `manejarTeclaSimulacion(Reset)` / `solicitarReset()` | シミュレーション中、1 回消費フラグ `solicitudReset_` を有効化 |
| `consumirSolicitud*()` | フレームあたり 1 回限りの消費（`Reset`、`OcultarEditor`、`MostrarEditor`） |
| `menuDebeEstarVisible()` / `escenaDebeCorrer()` | `is(MainMenu)` とその否定。`enSimulacion()` = `Debugging \|\| Playing`、`dentroDelEditor()` = `Editing \|\| Debugging \|\| Playing` |

---

## 5. 入力フロー (`Input/`)

配置場所: `src/Input/EditorInput.{h,cpp}`、`EditorInputTeclado.cpp`、`EditorInputRaton.cpp`、`IEstadoInterfaz.h`、`EstadoOrbita.h`、`AtajosEditor.h`、`InputScripts.{h,cpp}`、`Acciones/MapaAccionesJuego.h`。

```mermaid
flowchart TD
    GLFW["GLFW コールバック<br/>(Key / CursorPos / MouseBtn / Scroll)"]
    IMGUI["ImGui_ImplGlfw<br/>(WantCapture* を更新)"]
    EI["EditorInput"]
    EST["IEstadoInterfaz<br/>(EstadoInterfazImGui)"]
    ISC["InputScripts<br/>(キー、マウス、ゲームパッド、タッチ)"]
    MAP["MapaAccionesJuego<br/>(InputActions.json)"]
    ORQ["OrquestadorEstadoGUI"]
    CAM["CameraComponent"]
    CMD["EditorController / GestorComandos"]

    GLFW --> IMGUI --> EI
    EI -->|"常に転送"| ISC
    ISC --> MAP
    EI -->|"キャプチャ状態を参照"| EST
    EI -->|"Escape / F5 / F6 / F7"| ORQ
    EI -->|"aplicarMovimiento(dt) / look / pan / orbit / zoom2D"| CAM
    EI -->|"Ctrl+Z / Ctrl+Y / Ctrl+D / Ctrl+S"| CMD
```

### ステップバイステップのディスパッチルール

1. **キーボード（`EditorInput::onKey`）**:
   - イベントを**常に** `InputScripts::onKey` へ転送します（`estadosTeclas_`、`pressEdge`、`releaseEdge` を更新）。
   - `modoSoloJuego_` が有効な場合はエディタショートカットを処理せず返ります。
   - `GuardarProyecto`（`Ctrl+S`）: `AtajosEditor::debeGuardar()` により制御され、ImGui のテキスト入力欄にフォーカスがある場合**でも** `accionGuardar()` を実行します（`Playing` モード時を除く）。
   - `Deshacer`（`Ctrl+Z`）、`Rehacer`（`Ctrl+Y`）、`EliminarSeleccion`（`Ctrl+D`/`Delete`）、`SeleccionarAnterior`（`Alt+Up`）、`SeleccionarTodo`（`Ctrl+A`）: アクティブなテキストフィールドへ譲ります（`AtajosEditor::cedeAlCampoDeTexto()`）。
   - 移動キー（`CamaraAdelante..Bajar`）: 状態ブールフラグ（`teclaAdelante..teclaAbajo`）のみを更新します。
2. **フレーム単位移動（`EditorInput::aplicarMovimiento(dt)`）**:
   - `Escena` ワークスペースで `!modoJuegoActivo()`、`!capturaTeclado()`、`!orbitando`、かつ（`!scene->isEditorActivo() || mouseDerechoParaNavegar`）のときのみ実行されます。
   - 2D プロジェクト（`DimensionProyecto::DosD`）では前後移動が `+Y`/`-Y` にマップされます。合成ベクトルの大きさが `1.0f` を超える場合は正規化してから `camara->moverDireccion(dir, dt * sensibilidadMovimiento)` を呼び出します。
3. **マウスおよびゲームパッド**:
   - **ゲームモード**: `Ctrl + 右クリック` で `cursorLiberadoDelJuego_` を有効化し、スクリプトによってロックされたカーソルを解放します。GUI 外をクリックするとゲームへ戻します。`aplicarModoCursor()` は `glfwGetGamepadState(GLFW_JOYSTICK_1)` をポーリングして `InputScripts` へ反映します。
   - **左クリック（`ModoViewport::Pan`）**: ドラッグでカメラを移動（`camara->desplazarPlanoVista`）し、しきい値以下で離すと選択を要求します（`solicitarSeleccionClic`）。
   - **右クリック**: GUI 非表示かつ 3D で `cursorOcultoPorC` の場合はオービット回転（半径 `[3, 50]` の `camara->orbitAround`）を有効化し、それ以外は自由視点操作（`updateYaw`）を行います。移動量が `<= 6 px` の短いクリックではビューポートのコンテキストメニューを開きます。
4. **ゲームアクション（`MapaAccionesJuego`）**: `InputActions.json` にアトミック永続化された `DispositivoEntrada`（`Teclado`、`MouseBoton`、`MouseEje`、`GamepadBoton`、`GamepadEje`、`TactilVirtual`）を組み合わせて `TipoAccionJuego`（`Digital`、`Eje1D`、`Eje2D`）を評価します。

---

## 6. `MenusGUI` (MVP) アーキテクチャおよびエディタイベントバス (`EditorEventBus`)

配置場所: `src/GUI/MenusGUI/`、`src/Events/EditorEventBus.{h,cpp}`、`src/GUIManager/GUIManager.{h,cpp}`、`src/MainGUI.cpp`。

- **`GUI/MenusGUI` パッケージ（MVP + ファサード）**: `MenuGUI`（ファサード）は `MenuModel`、`StartMenuPresenter`、`MenuView` を所有します（[DiagramaClases.ja.md §8](DiagramaClases.ja.md) を参照）。`MenuModel` は ImGui にも GLFW にも依存せず、アクティブなビュー（`Vista::Principal`、`Opciones`、`ConfigProyecto`、`Ninguna`）を定義します。`StartMenuPresenter` はエンジンとモデルを接続し、`MenuView` は ImGui で描画します（実装は `MenuViewProyectos.cpp`、`MenuViewOpciones.cpp`、`MenuViewImportar.cpp` に分割）。モデルのフィールドの各変更は `MenuModel::OnCampoCambio` を通じて `MenuGUI` に届き、`MenuGUI::publicarCambio()` がそれを `EditorEventBus` に発行します。

```mermaid
flowchart TD
    MG["MenuGUI::publicarCambio()<br/>(MenuModel::OnCampoCambio から)"]
    PUB["その他の発行者<br/>SceneMenuBarInterface, MenuContextualViewportGUI,<br/>RenombrarElemento, SoltarEnCarpeta,<br/>ContentFolderInterface, Settings*, GameSceneGUI"]
    BUS["EditorEventBus (GUIManager が所有)<br/>15 種の EditorEventType · 最大深度 16"]
    MAIN["MainGUI.cpp 内の購読者"]
    GM["GUIManager.cpp 内の購読者"]

    MG -->|"publish(EditorEvent)"| BUS
    PUB -->|"publish(EditorEvent)"| BUS
    BUS --> MAIN
    BUS --> GM
```

### `EditorEventBus` の全チャネル一覧

| `EditorEventType` | 発行者 | 購読者および技術的効果 |
|---|---|---|
| `AparienciaCambio` | `MenuGUI` | `MainGUI`: `scene->setApariencia()`、`TemaEditor::aplicarEstilo()`、`backend.setClearColor()` および `editorConfig.solicitarGuardadoGeneral()` を更新 |
| `EscalaInterfazCambio` | `MenuGUI` | `MainGUI`: `EscalaInterfaz::fijarPreferencia()`（次回の `ImGui::NewFrame()` 前に再適用）+ 一般設定保存 |
| `IdiomaCambio` | `MenuGUI` | `MainGUI`: `Localizacion::fijarIdiomaActual()` + 一般設定保存 |
| `SensibilidadCambio` | `MenuGUI` | `MainGUI`: `scene->setSensibilidadCamara()` + 一般設定保存 |
| `SensibilidadMovimientoCambio` | `MenuGUI` | `MainGUI`: `scene->setSensibilidadMovimientoCamara()` + 一般設定保存 |
| `VolumenCambio` | `MenuGUI` | `MainGUI`: `audioEngine->setVolumenMaestro()` + 一般設定保存 |
| `AtajosEditorCambio` | `MenuGUI` | `MainGUI`: `input->setMapaAtajos(editorConfig.resolverAtajosActivos())` + 一般設定保存 |
| `ReiniciarConfiguracion` | `MenuGUI` | `MainGUI`: プロジェクト／次元／シーンを保持しつつ `editorConfig.restablecer()` を実行し、デフォルト値を再適用して設定を保存 |
| `VentanaEstadoCambio` | `SceneMenuBarInterface`, `MenuContextualViewportGUI` | `MainGUI`: ウィンドウ表示を切り替え（`CameraList`、`InputActions`、`Rendimiento`、`Git` または `GUIManager::setEstadoVentana`）、プロジェクト設定を永続化 |
| `ArchivosReubicados` | `RenombrarElemento`, `soltarEnCarpeta` | `MainGUI`: `gestor.manejarArchivosReubicados()` でシーン内のアセット参照を書き換えて保存 |
| `CamaraActivaCambio` | `GameSceneGUI` | `GUIManager`: `ObjetoHandle` を解決して `EditorController` 上でオブジェクトを選択 |
| `AbrirEnEditorTexto` | `ContentFolderInterface` | `GUIManager`: タブ復元をキャンセルし `EditorTextoInterface` でタブを開く |
| `AbrirEnAnimaciones` | `ContentFolderInterface`, `Settings*` | `GUIManager`: `EditorAnimaciones` にファイル／オブジェクトを読み込み、アクティブワークスペースを `Animaciones` へ切り替え |
| `AbrirEnEditorSprites` | `ContentFolderInterface` | `GUIManager`: `EditorSprites` で画像を開き、アクティブワークスペースを `Sprites` へ切り替え |
| `VentanaActivaCambio` | 発行者なし | 購読者なし |

---

## 7. エディタパネル、ワークスペース、テーマおよびローカライズ

配置場所: `src/GUIManager/`、`src/GUI/{DockSpaceGUI,ObjetosGUI,EspaciosTrabajo,Tema,Widgets}`、`src/Localizacion/`。

### `GUIManager` および `DockSpaceInterface` の構造
- **初期 DockSpace**: 左上（`SelectedObjects` + `Escenas`）、左下（`BrowseFile`）、右（`Settings` + `CameraList`）、下（`ShowFolder` + `Terminal`）、中央（`ImGuiDockNodeFlags_PassthruCentralNode` 付き `SceneView`）。
- **4 つのワークスペース（`EspacioTrabajoEditor`）**: `Escena`（0）、`Animaciones`（1、ステートグラフ `EditorAnimaciones`）、`Sprites`（2、`LienzoSprite` 上の `EditorSprites`）、`Efectos`（3、`VistaPreviaEfecto` 付き `EditorEfectos`）。`Escena` から切り替えて戻ると、`DockSpaceInterface` が 2 フレームかけてタブ状態をキャプチャ・復元します（`capturarEstadoTabs()` / `aplicarRestauracionTabsSiPendiente()`）。
- **インスペクター（`SettingsObjectInterface`）**: `ListaDE<SettingsComponent*>` を保持し、`SceneEventType::ComponentStructureChanged`、`ObjectDeleted`、`SceneCleared` 発生時のみ再調整します。パネルは `CatalogoComponentes::crearPanel`（具象クラス `Settings*` 42 種）で生成します。複数選択時は `EdicionMultiple::Replicador` を用い、編集されたプロパティのみを選択中の全オブジェクトへ伝播します。
- **テーマとスケーリング（`GUI/Tema/` + `GUI/Widgets/`）**: `FuentesEditor::cargar()` は `NotoSans-Regular.ttf` と `NotoSansJP-Regular.otf` をマージし、さらに `NotoSans-Bold.ttf`（`negrita()`）および `NotoSansMono-Regular.ttf`（`monoespaciada()`）を読み込みます。`EscalaInterfaz::vigente()` は倍率を `[0.5, 4.0]` に制限し、`Ui::px(n)` は設計フォントサイズ `13.0f` px を基準にスケーリングします。`Widgets` は標準コントロール（`comenzarCaja`/`terminarCaja`、38% 幅の行、X/Y/Z ベクトル、ドラッグ操作を単一コマンドにまとめる `Edicion{cambio, empezo, termino}`）を提供します。

### 位置ベースローカライズ (`Localizacion/`)

```mermaid
flowchart TD
    INC["Localizacion/Textos.inc<br/>6 ブロック x kCantidadTextos エントリ (967; 5802 リテラル)"]
    ENUM["enum class Texto (0..kCantidadTextos-1)<br/>ブロック 0 (es) から生成"]
    TAB["constexpr const char* kTextos[]<br/>(kCantidadIdiomas x kCantidadTextos)<br/>4 つの static_assert で順序と一致を検証"]
    ATOM["std::atomic&lt;size_t&gt; gIdiomaActual"]
    API["Localizacion::tr(Texto) / texto(n, t)<br/>インデックス = n * kCantidadTextos + t (O(1))<br/>テキストが空の場合はブロック 0 へフォールバック"]
    ID["Localizacion::etiqueta(t) / WindowNames::titulo(id)<br/>形式: '&lt;テキスト&gt;###&lt;固定ID&gt;'"]

    INC --> ENUM
    INC --> TAB
    ATOM --> API
    ENUM --> API
    TAB --> API
    API --> ID
```

- `Localizacion::kCantidadTextos`（`Localizacion.h`）は 1 ブロック内の `TEXTO(...)` エントリ数を数え、`kTextos` におけるブロック間の距離となります（`Textos.inc` では 1 言語あたり 967 エントリ、6 言語で合計 5802 リテラル）。
- 言語は厳密な順序で採番されます: `0` `"es"`（`Español`）、`1` `"en"`（`English`）、`2` `"pt"`（`Português`）、`3` `"ru"`（`Русский`）、`4` `"de"`（`Deutsch`）、`5` `"ja"`（`日本語`）。
- 接尾辞 `###<idFijo>` により、実行中に言語を切り替えても ImGui はウィンドウ、モーダルおよびコントロールの同一内部 ID を維持します。

---

## 8. Undo/Redo コマンドパイプライン (`Comandos/`)

配置場所: `src/Comandos/`、`src/GUI/ObjetosGUI/CambioPanel.{h,cpp}`。

```mermaid
sequenceDiagram
    participant UI as "GUI / EditorInput / IApiEscena"
    participant GC as "GestorComandos (maxHistorial=50)"
    participant CMD as "具象 IComando"
    participant EC as "EditorController"
    participant REG as "SceneRegistry"

    UI->>GC: ejecutar(unique_ptr#lt;IComando#gt;)
    GC->>CMD: ejecutar()
    CMD->>REG: getObjectByID(idObjeto)
    CMD->>EC: シーン / 物理 / コンポーネントを変更
    EC->>REG: 変更適用 + EventBus::publish()
    GC->>GC: historialDeshacer へ push (> 50 なら先頭を破棄) + historialRehacer をクリア

    Note over UI,REG: 元に戻す (Ctrl+Z)
    UI->>GC: deshacer()
    GC->>CMD: deshacer()
    CMD->>REG: getObjectByID(idObjeto)
    CMD->>EC: 変更を戻す / 所有中のサブツリーやコンポーネントを復元
    GC->>GC: コマンドを historialRehacer へ移動

    Note over UI,REG: やり直す (Ctrl+Y)
    UI->>GC: rehacer()
    GC->>CMD: ejecutar()
    GC->>GC: コマンドを historialDeshacer へ戻す
```

### 全コマンドカタログ (`Comandos/`)

| カテゴリ | 具象クラス（`: public IComando`） | 所有権および取り消し戦略 |
|---|---|---|
| 複合 | `ComandoAgrupado` | サブコマンドを正順で実行し、逆順で取り消す |
| `Componentes/` | `AgregarComponenteComando`, `QuitarComponenteComando`, `AjustarPropiedadesEscenaComando`, `AjustarRectUIComando`, `AjustarVariableComando` | 取り消し／削除時に `unique_ptr<Component>` を抽出・所有。プロパティおよび変数は `antes_`/`despues_` スナップショットを保持 |
| `Objetos/` | `CrearObjetoComando`, `BorrarObjetoComando`, `DuplicarObjetoComando`, `EstablecerTagComando`, `LimpiarEscenaComando`, `ReparentarComando` | `extraerSubarbol`/`restaurarSubarbol` 経由でサブツリー全体（`vector<unique_ptr<GameObject>>`）を抽出・所有。`LimpiarEscenaComando` はメインカメラとその兄弟順を保持 |
| `Terreno/` | `CapasTerrenoComando`, `PincelTerrenoComando`, `ResolucionTerrenoComando` | 編集後に `yaAplicado_ = true` で生成され、共有の `ParcheTerreno` または `DatosTerrenoAsset` を適用 |
| `Tilemap/` | `PintarTilesComando` | `CambioTile` リストを `PincelTilemap::rehacer`/`deshacer` で適用 |
| `Transform/` | `TransformComando` | 平行移動、回転（角度+軸）およびスケールのスナップショット |
| インスペクター | `CambioPanel::ComandoFuncion` | ID 解決を行いつつインスペクター操作向けに `(descripcion, hacer, deshacer)` ラムダをラップ |
| 複数選択 | `ComandoReplica`（`Scenes/Editor/EdicionMultiple.cpp`、`EdicionMultiple::Replicador::cerrar()` が生成） | 複製対象プロパティの元の値と最終値をオブジェクト、コンポーネント、変数ごとに保存。`ejecutar()` は最終値を、`deshacer()` は元の値を逆順で書き込み、`CatalogoPropiedades` の `DefPropiedad::escribir` を使用して各オブジェクトを ID で解決 |

- **ポインタ安全性**: いずれのコマンドも生の `GameObject*` ポインタを保持せず、`ejecutar()`/`deshacer()` のたびに `SceneRegistry::getObjectByID(id)` で解決します。
- **シミュレーション巻き戻し**: Play／デバッグ開始時に `GameScene` は `(cantidadDeshacer(), ultimo())` を記録し、停止またはリセット時に `GestorComandos::descartarHastaMarca(...)` を実行してシミュレーション中の一時的な編集を破棄します。
