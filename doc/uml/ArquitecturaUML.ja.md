# UML アーキテクチャ — FunshiEngineOpenGL

[Español](ArquitecturaUML.md) · [English](ArquitecturaUML.en.md) · [Português](ArquitecturaUML.pt.md) · [Русский](ArquitecturaUML.ru.md) · [Deutsch](ArquitecturaUML.de.md) · **日本語**

`FunshiEngineGL/src/` のアーキテクチャを Mermaid ダイアグラムで示します。

---

## UML ドキュメント索引

| ドキュメント | ステップバイステップの技術範囲 |
|---|---|
| [ArquitecturaUML.ja.md](ArquitecturaUML.ja.md) | 全体レイヤー構成、エントリーポイント、ビルド、最上位 41 モジュールのマップ（サードパーティコードの `ImGui/` を含む）、Strategy 契約、依存関係およびデザインパターン |
| [DiagramaClases.ja.md](DiagramaClases.ja.md) | サブシステム別の完全な UML クラス図（インターフェース、継承、コンポジション、所有関係） |
| [FlujoArranqueYBucle.ja.md](FlujoArranqueYBucle.ja.md) | 起動・終了シーケンス（Editor、Desktop Runtime および Android）、フレーム単位ループ、状態 FSM、入力、GUI/MVP、`EditorEventBus`、ローカライズおよび `Comandos` |
| [PipelineRenderizado.ja.md](PipelineRenderizado.ja.md) | OpenGL 3.3/4.3/GLES3 バックエンド、シェーダー（21 プログラム・3 フラグメント）、フレームごとの正確な順序、シャドウ、カリング／LOD／クラスター／インスタンシング／`LoteEstatico`／Hi-Z、CDLOD テレイン、2D、パーティクル、3D SDF Canvas およびポストプロセス |
| [EscenaFisicaAudioAnimacion.ja.md](EscenaFisicaAudioAnimacion.ja.md) | `Entity`/`GameObject`/`SceneRegistry`、42 コンポーネントのカタログ、バイナリシリアライズ v2（`FOB2`）、`SceneAssets.json`、`Prefab` v3、`GameScene::update`、Bullet + センサー + レイヤー、2D／Transform／スケルタルアニメーション、`NavGrid2D`、パーティクル、オーディオ／音楽およびネイティブ／3D／Kotlin UI |
| [ScriptingEventosYExtension.ja.md](ScriptingEventosYExtension.ja.md) | `ScriptRuntime`、ABI v0.0.45（`ApiScriptGameObject` v19 および `ScriptServices` v32）、リフレクション、C++/Java/Kotlin/Rust バックエンド、推移的 `#include` キャッシュ、`EventosScript`、`DatosPartida`、`Hilos`/`TareasScript`、`.fmod` Mod、UDP ネットワーク（`Red`）および `WebUI`（CEF/Android） |
| [PersistenciaHerramientasYExportacion.ja.md](PersistenciaHerramientasYExportacion.ja.md) | `AssetManager`/`TextureManager`、`FileManager`/`Proceso`/ウォッチャー、`EditorConfig`/`ConfigPersistence`/`ConfigRendimiento`/`ProjectPaths`、`GestorDeProyectos`、`ControlVersiones`（Git）、UDP `Control` チャネル、`Inspeccion`（`IApiEscena`）、PTY `Terminal`、Desktop/Android `Exportador`、`Toolchains` および `Diagnosticos` |

API リファレンス（`FunshiEngineGL/src/` のすべてのクラス、struct、enum、関数をモジュール別に掲載）：[doc/api/README.ja.md](../api/README.ja.md)。

---

## 1. レイヤー構成とエントリーポイント

本エンジンは中央ライブラリ（`funshi_engine`）としてビルドされ、ビルドターゲットに応じて 3 つの異なるエントリーポイントから利用されます。

- **デスクトップエディタ**: `src/main.cpp`（`MainArranque.cpp`、`MainGUI.cpp`、`MainBucle.cpp`）。
- **デスクトップ向けエクスポートゲーム**: `src/Runtime/main_juego.cpp`（`BUILD_RUNTIME=ON`、`GUIManager` および編集パネルなし）。
- **Android 向けエクスポートゲーム**: `src/Runtime/Android/MainAndroid.cpp`（`FUNSHI_GLES3=ON`、`GameActivity`、EGL および `NucleoRuntimeJuego` 上で動作）。

```mermaid
flowchart TD
    subgraph ENTRADA ["エントリーポイント"]
        E_ED["Desktop エディタ: main.cpp + MainArranque / MainGUI / MainBucle"]
        E_RT["Desktop ランタイム: Runtime/main_juego.cpp"]
        E_AN["Android ランタイム: Runtime/Android/MainAndroid.cpp + NucleoRuntimeJuego"]
    end

    subgraph ORQ ["アプリケーションおよび状態のオーケストレーション"]
        ASM["States: ApplicationStateMachine + OrquestadorEstadoGUI"]
        GP["Proyectos: GestorDeProyectos + LayoutInterfazProyecto"]
        EC["Configuracion: EditorConfig + ConfigPersistence + ConfigRendimiento + ProjectPaths"]
        INP["Input: EditorInput + InputScripts + MapaAccionesJuego"]
        CTL["Control: PuenteControlEditor + AccionesControlEditor"]
        INS["Inspeccion: InspeccionEscena (IApiEscena)"]
    end

    subgraph INTERFAZ ["エディタプレゼンテーション層"]
        GM["GUIManager + EditorEventBus"]
        MENU["GUI/MenusGUI (MVP): MenuGUI + StartMenuPresenter + MenuModel + MenuView"]
        PAN["GUI/*: DockSpaceInterface, SceneSelectedInterface, SettingsObjectInterface, ContentFolderInterface, TerminalInterface, Workspaces"]
        LOC["Localizacion: Textos.inc + Localizacion"]
    end

    subgraph DOMINIO ["シーンおよびシミュレーションドメイン"]
        GS["Scenes: GameScene + SceneRegistry + EditorController + SceneSerializer + EventBus"]
        ENT["Entity + Objetos: Entity, GameObject, CatalogoComponentes (42), Prefab"]
        CMD["Comandos: GestorComandos + 具象 IComando 16種"]
        ANI["Animacion: MaquinaEstadosAnimacion, EvaluadorEsqueleto, ClipAnimacion"]
        NAV["Navegacion: NavGrid2D"]
        PAR["Particulas: SistemaParticulas + PerfilParticula"]
        UI["UI: LienzoUI + SistemaUI + LayoutCanvas + MotorInterfazKotlin"]
    end

    subgraph SUBSISTEMAS ["技術サブシステムおよびファサード"]
        REN["Rendering + Iluminacion: SceneRenderer, MeshRenderer, LoteEstatico, PasadaSombras, TerrenoRenderer, PasadaEfectos, GestorShaders"]
        FIS["Fisicas: PhysicsEngine + BulletPhysicsAdapter + DetectorColisionesSinCuerpo"]
        AUD["Audio: AudioEngine + GestorMusica"]
        SCR["Behaviour + Hilos: ScriptRuntime, EventosScript, DatosPartida, MotorHilos, TareasScript"]
        MOD["Mods: GestorMods + CargadorMods + RegistroPanelesMods"]
        WEB["WebUI: WebUIRuntime + VistasWebUI + EstadoInterfaces"]
        RED["Red: SocketUdp + SesionRed + RedScripts"]
        ASS["Assets: AssetManager + TextureManager + Tileset"]
        EXP["Exportador + Toolchains: GameExporter + ExportadorAndroid + GestorToolchains"]
        FS["FileManager + GestorDeArchivos + ControlVersiones + Terminal"]
    end

    subgraph DRIVERS ["具象バックエンド (Strategy) および基盤"]
        OGL["OpenGL3Backend (GL 3.3/4.3 Core / GLES 3.0) + GLFuncs + Ventana"]
        BUL["Bullet Physics (btDiscreteDynamicsWorld)"]
        MA["MiniAudioBackend / NullAudioBackend"]
        SB["BackendCpp / BackendJava / BackendKotlin / BackendRust"]
        CEF["BackendCefWebUI / BackendAndroidWebView / BackendNullWebUI"]
        BASE["Estructuras + ExcepcionesCPP + Matematicas + Herramientas + Diagnosticos"]
    end

    E_ED --> ORQ
    E_ED --> INTERFAZ
    E_RT --> ORQ
    E_AN --> ORQ

    ORQ --> DOMINIO
    INTERFAZ --> DOMINIO
    CTL --> ORQ
    INS --> DOMINIO

    DOMINIO --> SUBSISTEMAS
    INTERFAZ --> FS
    INTERFAZ --> MOD
    INTERFAZ --> EXP

    REN --> OGL
    FIS --> BUL
    AUD --> MA
    SCR --> SB
    WEB --> CEF
    SUBSISTEMAS --> BASE
    DOMINIO --> BASE
```

### ビルド（`FunshiEngineGL/CMakeLists.txt`）

- **一貫した class-key**：コンパイラが対応している場合、`-Werror=mismatched-tags`（GCC/Clang）または `/we4099`（MSVC）が追加されます。定義と異なる class-key（`class`/`struct`）を持つ前方宣言はコンパイルエラーになります。
- **`runtime-compile-check`**：`src/Runtime/main_juego.cpp` を含み `funshi_engine` と `glfw` にリンクされる `OBJECT` ライブラリです（`NOT BUILD_RUNTIME AND NOT ANDROID` の場合のみ）。エディターの各ビルドで、エクスポートされたゲームのエントリーポイントをリンクせずにコンパイルします。
- **構成ごとに生成されるヘッダー**：`file(GENERATE)` が `mods-test-plugin-*` プラグインの `$<TARGET_FILE:...>` パスを含む `generated/$<CONFIG>/RutasPluginsMods.h` をジェネレーターの構成ごとに 1 回書き出し、`mods-tests` は自身の構成のフォルダーをインクルードパスに追加します。

---

## 2. 全モジュールマップ (`FunshiEngineGL/src/`)

ソースツリーは 41 の機能ディレクトリとアプリケーションルート単位で構成されています。

| モジュール | `FunshiEngineGL/src/` 内のパス | 主な責務 |
|---|---|---|
| アプリケーションルート | `main.cpp`, `MainArranque.cpp`, `MainGUI.cpp`, `MainBucle.cpp`, `MainDetalle.h`, `Ventana.*`, `EngineTime.*` | エディタのコンポジションルート、GLFW/OpenGL 4.3→3.3 Core コンテキスト、`Time` クロック、ライフサイクルおよび順序付き終了処理 |
| `Animacion` | `Animacion/` | スケルトン（`Hueso`、`NodoEsqueleto`、`ClipEsqueletico`、`CanalHueso` を持つ `DatosEsqueleto`）、`EvaluadorEsqueleto`、`ClipAnimacion`、`GrafoAnimacion`（`ParametroAnimacion`、`EstadoAnimacion`、`TransicionAnimacion`、`CondicionTransicionAnim`）および `MaquinaEstadosAnimacion`（純粋 CPU） |
| `Assets` | `Assets/{Imagenes,Mallas,Tiles,Tipos}` | Flyweight キャッシュ（`AssetManager`、`TextureManager`）、`Mesh`、`Image`、`AssimpMeshLoader`、`StbImageLoader`、`LienzoSprite`、`Tileset`、`TiposArchivo` |
| `Audio` | `Audio/` | コマンドキュー付き並行ファサード `AudioEngine`、`MiniAudioBackend`（デコード済み SFX + 3D + ストリーミング）、`NullAudioBackend`、`GestorMusica` |
| `Behaviour` | `Behaviour/{Backends,Reflection}` | `ScriptRuntime`、`IScriptBehaviour`、ABI `ApiScriptGameObject` v19 / `ScriptServices` v32（`v0.0.45`）、リフレクション、`EventosScript`、`DatosPartida`、`ManifiestoScriptsPrecompilados` および 4 バックエンド（C++/Java/Kotlin/Rust） |
| `Comandos` | `Comandos/{Componentes,Objetos,Terreno,Tilemap,Transform}` | Command パターン（`IComando`、`GestorComandos`、`ComandoAgrupado`）および 16 種の取り消し可能な具象コマンド |
| `Configuracion` | `Configuracion/{Proyecto}` | `EditorConfig`、`ConfigPersistence`（アトミック書き込み + 3-way マージ）、`ConfigRendimiento`、`ProjectPaths`、`ProjectManager`、`ArchivoProyecto`（`.fnep`）、`RegistroProyectos`、`ImportarProyecto`、`Apariencia`、`AtajosTecladoEditor` |
| `Control` | `Control/` | ローカル UDP（`127.0.0.1`）自動化チャネル（`PuenteControlEditor`、`ProtocoloControl` v1、`AccionesControlEditor`、`EstadisticasControl`） |
| `ControlVersiones` | `ControlVersiones/` | シェル非依存の Git/GitHub 統合（`GitProyecto`、非同期 `ServicioGit`） |
| `Diagnosticos` | `Diagnosticos/` | `RegistroDiagnosticos`（2000 イベントのリングバッファ、プロジェクト別／グローバル JSONL 永続化、キー重複排除） |
| `Entity` | `Entity/` | 基底クラス `Entity`（コンポーネント所有、階層、グローバル `Transform` キャッシュ、`SocketHueso`、v2 `FOB2` シリアライズ） |
| `Estructuras` | `Estructuras/{ListasEnlazadas,MetodosDeOrdenamiento,Nodos,Position,Trees}` | ヘッダーオンリー汎用コンテナ（`ListaDE`、`PriorityListaDE`、`ListMergeSort`、`ArbolEnlazado`、`ArbolBinarioEnlazado`、`MinHeap`、`MaxHeap`） |
| `Events` | `Events/` | トークンと再入保護付き Pub/Sub バス（`ObjetoHandle` を用いるシーン用 `EventBus` および 15 イベントの GUI 用 `EditorEventBus`） |
| `ExcepcionesCPP` | `ExcepcionesCPP/{ExcepcionesEstructuras}` | `Throwable`、`RuntimeException`（ネイティブバックトレース付き）、`InvalidOperationException`、`InvalidPositionException`、`EmptyTreeException`、`EmptyListException` |
| `Exportador` | `Exportador/` | Linux/Windows スタンドアロンエクスポート（`GameExporter`、`ImportacionesPE`、`DescubrimientoScripts`、`ExportarEscenas`、`IconoYFirmaExportacion`、`EstadoExportacion`）および Android（`ExportadorAndroid`） |
| `FileManager` | `FileManager/{Drop,Portapapeles,Procesos}` | `FileManager` ファサード、`FileSelection`、`FileSystemWatcher`（`inotify`/ポーリング）、`ReceptorDropGlfw`、`PortapapelesSistema`、`Proceso`（シェル非依存） |
| `Fisicas` | `Fisicas/` | `PhysicsEngine`（Facade）、`IPhysicsBackend`、`BulletPhysicsAdapter`、`FiltroCapasFisica`、`DetectorColisionesSinCuerpo`、`CascoConvexo`、`FormaFisicaTerreno` |
| `GestorDeArchivos` | `GestorDeArchivos/` | ファイルツリーモデル（`File`、`Carpeta`、`GestorDeArchivos`）およびバイナリストリーム（`Binario`） |
| `GUI` | `GUI/*`（18 サブフォルダと `GeneralUserInterface.{h,cpp}`、`WindowNames.{h,cpp}`） | 基底クラス `GeneralUserInterface`、タイトル `WindowNames`、およびサブフォルダ `DockSpaceGUI`（`DockSpaceInterface`）、`MenusGUI`（MVP）、`ObjetosGUI`（42 種の `Settings*` パネル）、`SceneGUI`、`FileManagerGUI`、`EditorTexto`、`Terminal`、`ModsGUI`、`EfectosGUI`、`Escenas`、`EspaciosTrabajo`（4 ワークスペース）、`Estadisticas`、`Estado`、`Export`、`Navegacion`、`SimuladorMovil`、`Tema`、`Widgets` |
| `GUIManager` | `GUIManager/` | エディタウィンドウの中央ファクトリ兼レジストリ。`EditorEventBus`、`FileManager` およびドロップ／クリップボードサービスを所有 |
| `Herramientas` | `Herramientas/{IconosGUI,TreeGUI}` | `LimitesSerializacion`、`MaterialPresets`、`PathUtils`、`TypeUtils`（`nombreSimpleTipo`）、`TreeIG`、`IconosGUI`、`CatalogoIconos` |
| `Hilos` | `Hilos/` | メインスレッドアフィニティ（`HiloActual`）、ワーカープール（`MotorHilos`）およびスクリプト所有者別タスク（`TareasScript`） |
| `Iluminacion` | `Iluminacion/` | ライト収集（`LightSystem`）、影響度別選択（`SeleccionLuces`、描画あたり最大 16 灯、`LightSystem::kMaxLights`）およびシャドウ行列（`MatrizLuz`） |
| `ImGui` | `ImGui/` | `imgui_impl_glfw` および `imgui_impl_opengl3` バックエンド付き統合 Dear ImGui |
| `Input` | `Input/{Acciones}` | `EditorInput`、`IEstadoInterfaz`、`EstadoOrbita`、`AtajosEditor`、`InputScripts`、`MapaAccionesJuego`（`InputActions.json`） |
| `Inspeccion` | `Inspeccion/` | 取り消し可能なヘッドレスインスペクション／変更 API（`IApiEscena` v1、`InspeccionEscena`、31 コンポーネントの `CatalogoPropiedades`、`TextoValor`） |
| `Localizacion` | `Localizacion/` | 位置テーブル `Textos.inc`（6 言語 × `Localizacion::kCantidadTextos` エントリ。1 言語あたり 968 エントリで 5808 テキスト）、O(1) 参照およびコンパイル時 `static_assert` |
| `Matematicas` | `Matematicas/` | `StructVec3.h`（C++ スクリプト互換のヘッダーオンリー `vec3` および `vec2`） |
| `Mods` | `Mods/{Api,Carga,Formato}` | `.fmod` ネイティブ Mod システム（`ApiMod` v2、`ManifiestoMod`、Zip-slip 防止 `LectorZip`、Kahn トポロジカルソート `GestorMods`、`CargadorMods`、`RegistroPanelesMods`） |
| `Navegacion` | `Navegacion/` | `NavGrid2D`（レイキャストによる 2.5D ベイク、エッジコスト、8 方向 A*、ストリングプリング平滑化） |
| `Objetos` | `Objetos/{Componentes/*}` | `GameObject`、`ObjetoHandle`、`SimpleObject`、`ObjetoEscena`、`GameObjectFactory`、`ClonadorObjetos`、`PortapapelesComponente`、`Prefab`、`PrefabLibrary`、`TagRegistry`、`CatalogoComponentes`（42 記述子）および 12 カテゴリのコンポーネント |
| `Particulas` | `Particulas/{Perfil}` | 決定論的 `SistemaParticulas`（純粋 CPU）、`Particula`、`ParametrosEmisor`、`ParticulasBuilder`、`PerfilParticula`、`LectorPerfil`、`EscritorPerfil` |
| `Proyectos` | `Proyectos/` | `GestorDeProyectos`（アクティブプロジェクトおよびマルチシーンのライフサイクル）、`LayoutInterfazProyecto`（`imgui.ini`）、`VigilanteArchivosMemory` |
| `Red` | `Red/` | ノンブロッキング `SocketUdp`、`ProtocoloRed` v3（`"FNSH"`、SipHash-2-4）、`SesionRed`（2 段階ハンドシェイク + 信頼性配送 + RTT/パケットロス計測）、`RedScripts`（フラグメンテーション、非同期 DNS、シーン同期） |
| `Rendering` | `Rendering/*`（15 サブフォルダ） | `Backend`、`Cielo`、`Efectos`、`Escena`（`SceneRenderer`、`LoteEstatico`、`OclusionHiZ`、`DescarteObjetos`、`OrdenDibujo`、`RenderTarget`）、`Estadisticas`、`Lineas`、`LuzHorneada`（`xatlas`）、`Mallas`（`MeshRenderer`、`Clusteres`、`NivelesDetalle`）、`Preview`、`Render2D`、`Shaders`、`Sombras`、`Terreno`（CDLOD）、`Texturas`、`UI`（`AtlasFuente`、`CanvasRenderer3D`） |
| `Runtime` | `Runtime/{Android}` | `NucleoRuntimeJuego`、デスクトップスタンドアロン・エントリーポイント（`main_juego.cpp`）および Android（`MainAndroid.cpp`、`GestorAssetsAndroid`） |
| `Scenes` | `Scenes/{Editor,Indice,Juego,Registro,Serializacion}` | `GameScene`、`SceneRegistry`、`VistasComponentes`、`EditorController`、`GizmoController`、ビュー内編集ツール（`HerramientaCanvas`、`HerramientaCanvas3D`、`HerramientaTerreno`、`HerramientaTilemap`）、`AplicadorPropiedadesEscena`、`RastreadorCambiosEscena`、`VigilanteEscenaExterna`、`SceneSerializer`、`ManifiestoAssets`、`RutasReescritura`、`CatalogoEscenasJuego`、`CambioEscenaJuego`、`CompiladorScriptsEscena`、`GestorCamarasEscena`、`CapaInterfazJuego`、`Canvas3D`、`RecolectorCanvas` |
| `States` | `States/` | `ApplicationStateMachine`（`MainMenu`、`Editing`、`Debugging`、`Playing`、`Exiting`）および `OrquestadorEstadoGUI` |
| `Terminal` | `Terminal/` | `TerminalSession`（Windows では ConPTY / POSIX では `openpty`+`fork`）および `TerminalEmulator`（VT/ANSI/256/RGB/DEC-2026 エミュレータ） |
| `Toolchains` | `Toolchains/` | `CatalogoToolchains`、`GestorToolchains`（検出、並行インストール、ADB、エミュレータ、scrcpy） |
| `UI` | `UI/{KotlinUI}` | 純粋 CPU ネイティブ UI エンジン（`LienzoUI`、`SistemaUI`、`LayoutCanvas`、`EdicionRectUI`）および JVM ブリッジ `MotorInterfazKotlin` |
| `WebUI` | `WebUI/` | `WebUIRuntime`、`IWebUIBackend`、`BackendCefWebUI`（C++20 pimpl + OSR）、`BackendAndroidWebView`、`BackendNullWebUI`、`VistasWebUI`、`EstadoInterfaces` |

---

## 3. Strategy 契約：インターフェースと実現

関係の表記規則: `<|--` 継承、`<|..` インターフェース実装、`*--` コンポジション（所有）、`o--` 集約、`-->` 関連／利用、`..>` 依存（所有を伴わない利用）。

`IRenderBackend`、`IPhysicsBackend`、`IAudioBackend`、`IMusicaBackend`、`BackendScript`、`IWebUIBackend`、`IMeshLoader`、`ITextureLoader`、`IEstadoInterfaz`、`IResolutorMateriales`、`IComando`、`IApiEscena` のメンバーは [DiagramaClases.ja.md](DiagramaClases.ja.md) に記載されています。このダイアグラムには、ここにのみ登場するインターフェースのメンバーを示します。

```mermaid
classDiagram
    class IRenderBackend {
        <<interface>>
    }
    class IPhysicsBackend {
        <<interface>>
    }
    class IAudioBackend {
        <<interface>>
    }
    class IMusicaBackend {
        <<interface>>
    }
    class BackendScript {
        <<abstract>>
    }
    class IWebUIBackend {
        <<interface>>
    }
    class IMeshLoader {
        <<interface>>
    }
    class ITextureLoader {
        <<interface>>
    }
    class IEstadoInterfaz {
        <<interface>>
    }
    class IResolutorMateriales {
        <<interface>>
    }
    class IComando {
        <<interface>>
    }
    class IApiEscena {
        <<interface>>
    }
    class IServicioDrop {
        <<interface>>
        +registrar(ventana)
        +drenar() vector~string~
        +desregistrar()
    }
    class IServicioPortapapeles {
        <<interface>>
        +archivosEnPortapapeles() vector~string~
        +disponible(motivo) bool
    }
    class IPreviewMaterial {
        <<interface>>
        +disponible() bool
        +lado() int
        +descriptorTextura(clave) const void*
        +renderizar(clave, material) bool
        +sucia(clave) bool
        +invalidar(clave)
    }
    class IResolutorIconos {
        <<interface>>
        +iconoPara(tipo) ImTextureID
    }
    class IReglaIcono {
        <<interface>>
        +rutaIconoPara(tipo) string
    }

    IRenderBackend <|.. OpenGL3Backend
    IPhysicsBackend <|.. BulletPhysicsAdapter
    IAudioBackend <|.. MiniAudioBackend
    IAudioBackend <|.. NullAudioBackend
    IMusicaBackend <|.. MiniAudioBackend
    IMusicaBackend <|.. NullAudioBackend
    BackendScript <|-- BackendCpp
    BackendScript <|-- BackendJava
    BackendScript <|-- BackendKotlin
    BackendScript <|-- BackendRust
    IWebUIBackend <|.. BackendCefWebUI
    IWebUIBackend <|.. BackendAndroidWebView
    IWebUIBackend <|.. BackendNullWebUI
    IMeshLoader <|.. AssimpMeshLoader
    ITextureLoader <|.. StbImageLoader
    IEstadoInterfaz <|.. EstadoInterfazImGui
    IServicioDrop <|.. ReceptorDropGlfw
    IServicioPortapapeles <|.. PortapapelesSistema
    IResolutorMateriales <|.. ResolvedorMateriales
    IPreviewMaterial <|.. PreviewMaterial
    IApiEscena <|.. InspeccionEscena
    IResolutorIconos <|.. CatalogoIconos
    IReglaIcono <|.. ReglaIconoCatalogo
    CatalogoIconos --> IReglaIcono : regla_
```

---

## 4. 外部依存関係と統合ライブラリ

```mermaid
flowchart LR
    MOTOR["libfunshi_engine (C++17)"]

    subgraph INTERNAS ["プロジェクト内部ライブラリ"]
        DIAG["funshi_diagnostics_core"]
        PROJ["funshi_project_core"]
        LOC["funshi_localizacion"]
        FASS["External/FunshiEngineAssets"]
        FESC["External/FunshiEngineSceneSerialization"]
    end

    subgraph GRAFICOS ["グラフィックス、ウィンドウおよびジオメトリ"]
        GL["OpenGL 3.3 / 4.3 Core (Desktop) · OpenGL ES 3.0 (Android)"]
        GLFW["GLFW 3 (Desktop) / GameActivity + EGL (Android)"]
        IMGUI["Dear ImGui + ImGuizmo + ImGuiColorTextEdit"]
        GLM["GLM"]
        ASSIMP["Assimp (USE_ASSIMP)"]
        MESHOPT["meshoptimizer (LOD + Clústeres)"]
        XATLAS["xatlas (UvLightmap UV2)"]
        STB["stb_image + stb_truetype"]
    end

    subgraph SIM ["シミュレーション、オーディオおよびユーティリティ"]
        BULLET["Bullet Physics (Dynamics, Collision, LinearMath)"]
        MINIAUDIO["miniaudio (SFX + ストリーミング + 3D + AAudio)"]
        JSON["nlohmann/json"]
        MINIZ["miniz (External/miniz: ZIP .fmod + PNG エンコーダ)"]
    end

    subgraph OPC ["コンパイルオプション"]
        JDK["JDK 17+ / JNI (FUNSHI_JAVA)"]
        KOT["kotlinc + kotlin-stdlib.jar"]
        RUST["rustc (cdylib + rlib)"]
        CEF["CEF 154 Chromium OSR (FUNSHI_WEBUI + FUNSHI_CEF, C++20)"]
    end

    MOTOR --> INTERNAS
    MOTOR --> GRAFICOS
    MOTOR --> SIM
    MOTOR -.-> OPC
```

---

## 5. デザインパターンおよび技術契約カタログ

| パターン | コード内のクラス・インターフェース | 技術的目的 |
|---|---|---|
| **Strategy** | `IRenderBackend`, `IPhysicsBackend`, `IAudioBackend`, `IMusicaBackend`, `BackendScript`, `IWebUIBackend`, `IMeshLoader`, `ITextureLoader`, `IEstadoInterfaz`, `IServicioDrop`, `IServicioPortapapeles`, `IResolutorMateriales`, `IPreviewMaterial`, `IApiEscena`, `IResolutorIconos`, `IReglaIcono` | テスト時のヘッドレスダブルへの差し替えおよびプラットフォーム API の分離 |
| **Facade** | `GameScene`, `PhysicsEngine`, `AudioEngine`, `GUIManager`, `MenuGUI`, `FileManager`, `EditorConfig`, `GestorDeProyectos`, `WebUIRuntime`, `ScriptRuntime` | 内部構成、スレッドおよびサードパーティ依存を隠蔽する安定した入口 |
| **Command** | `IComando`、`GestorComandos`（上限 50）、`ComandoAgrupado`、`Comandos/` 内の具象コマンド 16 種、`CambioPanel::ComandoFuncion` および `ComandoReplica`（`Scenes/Editor/EdicionMultiple.cpp`） | 横断的な Undo/Redo、オブジェクト ID による安全な解決、GUI ↔ `IApiEscena` 間のパリティ |
| **Observer / Pub-Sub** | `EventBus`（シーン、`ObjetoHandle`）、`EditorEventBus`（GUI、15 種）、`EventosScript`（スクリプト）、`AvisosEscenaScript`、`DatosPartida::suscribirCambio` | スナップショットコピーと再帰深度上限（`16`）を備えた疎結合通信 |
| **State** | `ApplicationStateMachine` + `OrquestadorEstadoGUI`、`EstadoExportacion`、`MaquinaEstadosAnimacion`、`TerminalEmulator::Estado` | GUI 非依存で単体テスト可能な明示的状態遷移 |
| **MVP** | `GUI/MenusGUI/`: `MenuModel`（純粋）← `StartMenuPresenter` / `MenuView` ← `MenuGUI` | ImGui/GLFW から分離されたスタートメニューロジック |
| **Flyweight / Cache** | `AssetManager`, `TextureManager`, `GestorShaders`, `PrefabLibrary`, `CacheLotesEstaticos`, `CacheSombras`, `CacheArtefactosCpp` | シグネチャまたは `revision` による無効化を備えた CPU/GPU/ディスク上の重いリソース再利用 |
| **Factory + Registry** | `CatalogoComponentes`（42 記述子）、`ComponentFactory`、`GameObjectFactory`、`CatalogoPropiedades`（31 コンポーネント） | 単一テーブル駆動の生成、前提条件検証、アイコンおよびパネル管理 |
| **Pimpl** | `AudioEngine::Impl`, `MiniAudioBackend::Impl`, `TerminalSession::Impl`, `EstadoInterfaces::Impl`, `BackendCefImpl` | 重いヘッダーや C++20 依存（`miniaudio`、`CEF`、`Win32`/`ConPTY`）の隔離 |
| **RAII** | `MeshGPU`, `TextureGL`, `LineBatch`, `RenderTarget`, `ShaderProgram`, `LectorZip`, `GuardCargaLote`, `TareasScript::DuenoEnCurso`, `CronometroEstadisticas` | GPU リソース、ディスクリプタおよび一時状態の決定論的解放 |
| **POD C-ABI Append-Only** | `MotorScript::ApiScriptGameObject`（v19）、`MotorScript::ScriptServices`（v32）、`FunshiMods::ApiModServicios`（v2、offset 0 に `version`） | エンジンとスクリプト／Mod の動的ライブラリ間の安定したバイナリ境界 |
| **Template Method** | `Entity::serializeEntity`/`deserializeEntity` → `serializeLocalAtributes`/`deserializeLocalAtributes`、`Component::saveComponent`/`loadComponent` → `serializeComponent`/`deserializeComponent` | 各サブクラス固有のペイロードのみを委譲する統一バイナリ形式 |
