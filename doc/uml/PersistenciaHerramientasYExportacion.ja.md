# 永続化、ツール、制御、インスペクションおよびエクスポート — FunshiEngineOpenGL

[Español](PersistenciaHerramientasYExportacion.md) · [English](PersistenciaHerramientasYExportacion.en.md) · [Português](PersistenciaHerramientasYExportacion.pt.md) · [Русский](PersistenciaHerramientasYExportacion.ru.md) · [Deutsch](PersistenciaHerramientasYExportacion.de.md) · **日本語**

アセット管理、ファイルシステムとプロセス、設定およびプロジェクト、Git 統合、エディタの UDP 制御チャネル、ヘッドレス・インスペクション API、PTY ターミナル、Desktop/Android エクスポートパイプライン、ツールチェーン管理および診断システムのステップバイステップ技術ドキュメントです。

---

## 1. アセット管理 (`Assets/`)

配置場所: `src/Assets/{AssetPath.h,AssetException.h}`、`Assets/Mallas/`、`Assets/Imagenes/`、`Assets/Tiles/`、`Assets/Tipos/`。

```mermaid
graph LR
    PATH["AssetPath::normalize()<br/>UNC と C:/ を維持しつつ / に統一"]
    AM["AssetManager (Flyweight)<br/>meshes_ + ネガティブキャッシュ fallos_"]
    ASS["AssimpMeshLoader (IMeshLoader)<br/>Triangulate | JoinIdentical | GenSmoothNormals<br/>CalcTangentSpace | LimitBoneWeights (100 ボーン, 4 ウェイト)<br/>ボーンなし時は PreTransformVertices · 裏面 >50% で警告"]
    TM["TextureManager (Flyweight)<br/>textures_ + 単調増加 version_"]
    STB["StbImageLoader (ITextureLoader)<br/>stbi_load RGBA + スレッドセーフな voltearVertical<br/>デコードなしで stbi_info による dimensiones()"]
    SPR["LienzoSprite (ピクセルアートエディタ)<br/>最大 2048px · 50 Undo · miniz による PNG 出力"]
    TIL["Tileset (Tiled JSON)<br/>1 始まり ID · half-texel inset 付き uvDeTile · コリジョン"]
    TIP["TiposArchivo::clasificar()<br/>拡張子と JSON (<=4MB) を検査 -> 15 種の TipoArchivo"]

    PATH --> AM --> ASS
    PATH --> TM --> STB
```

---

## 2. ファイルシステム、ウォッチャー、ドロップ、クリップボードおよびプロセス (`FileManager/`, `GestorDeArchivos/`)

配置場所: `src/FileManager/`、`src/GestorDeArchivos/`。

```mermaid
graph TD
    FM["FileManager (ファサード)"] --> GA["GestorDeArchivos<br/>ArbolEnlazado~File*~ (File / Carpeta)<br/>CRUD + 上書き防止・循環防止付き mover()"]
    FM --> FSW["FileSystemWatcher<br/>Linux: 再帰的 inotify_init1(NONBLOCK|CLOEXEC)<br/>その他 OS: 3000 ms ごとの mtime ポーリング"]
    FM --> SEL["FileSelection (Tree と Grid 間の共有状態)"]
    FM --> DROP["IServicioDrop -> ReceptorDropGlfw<br/>GLFW コールバックで mutex キューに投入し GUI フレームでドレイン"]
    FM --> CLIP["IServicioPortapapeles -> PortapapelesSistema<br/>PortapapelesParsers: text/uri-list (Linux) および CF_HDROP UTF-16->UTF-8 (Windows)"]
    PROC["Proceso::ejecutar / ejecutarConBloque (シェル非依存)<br/>Windows: CreateProcessW (CREATE_NO_WINDOW + UTF-16 ブロック)<br/>POSIX: fork 前 argv/envp 構築 + dup2 + execvp + waitpid"]
    BIN["Binario (コピー不可のバイナリ ofstream/ifstream ラッパー)"]
```

---

## 3. 設定、プロジェクトライフサイクルおよび Git (`Configuracion/`, `Proyectos/`, `ControlVersiones/`)

配置場所: `src/Configuracion/`、`src/Proyectos/`、`src/ControlVersiones/`。

### 3.1 データルート解決 (`ProjectPaths::directorioBase()`) およびアトミック永続化 (`ConfigPersistence`)

```mermaid
flowchart TD
    P1{"1. FUNSHI_DATA_DIR / FUNSHI_PROJECTS_DATA_DIR?"}
    P2{"2. FUNSHI_HOME が定義されている?"}
    P3{"3. 実行ファイルと同階層に .funshi-portable があり<br/>書き込みテスト (.funshi_prueba_escritura) に合格?"}
    P4["4. &lt;directorioFunshiHome()&gt;/FunshiEngine-DATA<br/>(Win: %LOCALAPPDATA%/FunshiEngine · Linux: $XDG_DATA_HOME または ~/.local/share/FunshiEngine)"]
    P5["5. フォールバック: &lt;exeDir&gt;/FunshiEngine-DATA またはレガシーユーザーデータ"]

    P1 -->|はい| USE1["環境変数を使用"]
    P1 -->|いいえ| P2
    P2 -->|はい| USE2["FUNSHI_HOME/FunshiEngine-DATA"]
    P2 -->|いいえ| P3
    P3 -->|はい| USE3["&lt;exeDir&gt;/FunshiEngine-DATA"]
    P3 -->|いいえ| P4 --> P5
```

- **アトミック書き込み（`ConfigPersistence::escribirJson`）**: 整形済み JSON を `<ruta>.tmp.<pid>.<seq>` に書き込み、`flush()` と `out.good()` を確認した上で `std::filesystem::rename` により置換します（未知のキーも保持します）。
- **3-way マージ（`guardarProyectoFusionado` / `EditorConfig::recargarProyectoExterno`）**: メモリ上のローカル状態をスナップショット `baseProyectoDisco_` およびディスク上のファイルと比較し、フィールド単位かつマップ（`escenas`、`estadoVentanas`、`mods`）のキー単位でマージすることで、エディタが変更していない外部編集（CLI 等）を保持します。
- **遅延保存（`EditorConfig`）**: `solicitarGuardadoGeneral()` がライブ変更を集約し、`volcarGuardadoGeneral()` が最大 `250 ms` に 1 回の頻度で書き出します。
- **パフォーマンス設定（`ConfigRendimiento`）**: `Memory/Rendimiento.json`（`kVersion = 1`）。プロファイル（`Bajo`、`Medio`、`Alto`、`Personalizado`）および `Dibujado`、`Calidad`、`Sombras`、`Fisica`（32 レイヤー衝突除外行列 `noChocan` を含む）ブロックを持ちます。

### 3.2 プロジェクトライフサイクル (`GestorDeProyectos`) およびバージョン管理 (`ControlVersiones/`)

```mermaid
sequenceDiagram
    participant MENU as "MenuGUI / 起動処理"
    participant GP as "GestorDeProyectos"
    participant CFG as "EditorConfig + ProjectManager"
    participant LAY as "LayoutInterfazProyecto"
    participant VIG as "VigilanteArchivosMemory"
    participant GS as "GameScene + GUIManager"

    MENU->>GP: sincronizarProyectoDesdeMenu() / prepararProyectoAlArrancar()
    GP->>GP: 離脱プロジェクトの guardarEstadoActivo() (存在する場合)
    GP->>CFG: RegistroProyectos::marcarAcceso() + RegistroDiagnosticos::usarProyecto()
    GP->>CFG: EditorConfig::fijarRaizAssets(src&lt;Proyecto&gt;/)
    GP->>GS: TagRegistry, PrefabLibrary, AudioEngine キャッシュをクリアし GUI とシーンを構成
    GP->>LAY: 離脱側の imgui.ini を保存し新しい Memory/imgui.ini の遅延読込をキュー投入
    GP->>CFG: cargarProyecto() + cargarIndiceEscenas(Memory/Escenas.json)
    GP->>GS: restaurarEstadosVentanas() -> enfocarVistaEscenaAlEntrar() -> cargarEscenaActual()
    GP->>VIG: Memory/ を監視 (デバウンス 0.15s。Play 中のディスク変更は Stop まで遅延)
```

- **`.fnep` ファイル（`ArchivoProyecto`）および `RegistroProyectos`**: 各プロジェクトは `<Proyecto>.fnep`（`formato: "fnep"`、バージョン 1）を持ち、`<Proyects>/proyectos.json` に索引付けされます。`ImportarProyecto::importarEn()` はまず隠しフォルダ `.importando-<Nombre>` へコピーし、`src<Origen>` と `.fnep` をリネームしてから最終配置先へアトミックに移動します。
- **Git（`GitProyecto` + `ServicioGit`）**: `GIT_TERMINAL_PROMPT=0` と `GH_PROMPT_DISABLED=1` を指定して `Proceso::ejecutar` 経由で `git` と `gh` を呼び出します（プロンプトでブロックせず認証情報も保存しません。埋め込み認証情報を含む URL は拒否します）。`ServicioGit` は単一のバックグラウンドスレッドで操作を実行し、`InfoGit` を自動更新します。

---

## 4. エディタ UDP 制御チャネル (`Control/`)

配置場所: `src/Control/{ProtocoloControl,PuenteControlEditor,AccionesControlEditor,EstadisticasControl}.{h,cpp}`。

```mermaid
sequenceDiagram
    participant CLI as "外部ツール (FunshiCLI / スクリプト)"
    participant REG as "FUNSHI_HOME/registry/engine-control.json (0600)"
    participant PTE as "PuenteControlEditor (127.0.0.1:エフェメラルポート)"
    participant ACC as "AccionesControlEditor"
    participant ED as "MainBucle / OrquestadorEstadoGUI / GameScene"

    ED->>PTE: abrir() -> UDP 127.0.0.1:0 バインド + 128-bit ランダムトークン生成
    PTE->>REG: port, token, pid, version をアトミック書き込み (.tmp -> chmod 0600 -> rename)
    CLI->>REG: host, port, token を読み取り pid を確認

    loop エディタの各フレーム
        ED->>PTE: alComenzarCuadro() -> 最大 64 データグラムをドレイン (<= 60 KiB JSON)
        CLI->>PTE: {"version":1,"token":"...","id":"7","cmd":"step","args":{"frames":30}}
        Note over PTE: 定数時間比較 (tokensIguales) でトークンを検証。<br/>無効トークンは黙って破棄
        PTE->>ACC: ejecutar(pedido)
        alt 即時コマンド (status, stats, play, debug, pause, resume, stop, reset, keys, mouse, console)
            ACC-->>PTE: Listo / Error
            PTE-->>CLI: {"version":1,"id":"7","ok":true,"result":{...}}
        else 遅延コマンド (step または screenshot)
            PTE->>PTE: avance_ または capturas_ へキュー投入 (status/stats/console 以外の他コマンドは busy)
        end
        ED->>PTE: alTerminarCuadro(leerVentana) (SwapBuffers 直前)
        Note over PTE: screenshot: glReadPixels RGBA8 -> miniz で上下反転 PNG 生成 -> 応答<br/>step: 指定フレーム完了または simulation_stopped 時に応答
    end
```

- **対応コマンド（`AccionesControlEditor`）**: `status`、`stats`（`EstadisticasControl::estadisticasJson`）、`play`、`debug`、`pause`、`resume`、`stop`、`reset`、`step`（`1..10000` フレーム）、`keys`（`hold`/`release`/`tap`/`releaseAll`）、`mouse`（`dx`/`dy`/`x`/`y`/`widget`/`button`/`action`）、`screenshot`（絶対 `path`）、`console`（`limit 1..500`、`since: play|session|all`、`module`、`contains`）。
- `FUNSHI_CONTROL_EDITOR=0` で無効化可能であり、エクスポートゲームでは決して開かれません。

---

## 5. ヘッドレス・インスペクション API (`Inspeccion/`) および統合ターミナル (`Terminal/`)

### 5.1 `IApiEscena` (`Inspeccion/`)

配置場所: `src/Inspeccion/{ApiEscena.h,InspeccionEscena.*,PropiedadesComponentes*,TextoValor.*}`。

- GUI や OpenGL に依存しない契約 `versionApiEscena = 1`。
- **ルート規約（`idObjeto == 0`）**: `SceneRegistry::getRoot()` を指し、`descriptor->soloRaiz` を持つコンポーネント（`PropiedadesEscena`）のみの読み取り・編集に制限されます。
- **安全なミューテーション**: `InspeccionEscena` は、`GestorComandos` へ `CrearObjetoComando`、`EstablecerTagComando`、`AgregarComponenteComando`、`QuitarComponenteComando`、`AjustarVariableComando` をディスパッチする**前**に、存在確認、`CatalogoComponentes` の正規名、一意性／前提条件、および `DefPropiedad::validar()`（`TextoValor` は NaN/Inf を拒否）を検証します。
- **`CatalogoPropiedades`**: 5 ファミリー（`Escena`、`Fisica`、`Render`、`Interfaz`、`Efectos`）にわたり 28 種のコンポーネントを登録し、常に各コンポーネントの公開 getter/setter を通じてアクセスします。

### 5.2 統合ターミナル (`Terminal/`)

配置場所: `src/Terminal/{TerminalSession.*,TerminalEmulator.*,TerminalUnicode.h}`。

- **`TerminalSession`**:
  - **Windows**: `CreatePseudoConsole`（ConPTY）+ `EXTENDED_STARTUPINFO_PRESENT | CREATE_UNICODE_ENVIRONMENT` 付き `CreateProcessW` + `JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE` 設定の Job Object。
  - **POSIX**: `openpty()` + `FD_CLOEXEC`、`fork()` 前の `argv`/`envp` 事前構築、子プロセス側での `SYS_close_range` による `>= 3` ディスクリプタ閉鎖、`poll()` で読み取る `O_NONBLOCK` マスター、`SIGHUP` + `350 ms` ドレイン猶予 + 未終了時 `SIGKILL` による順序付き終了。
  - 出力バッファは UTF-8 コードポイント境界に揃えた `1 MiB` 上限。
- **`TerminalEmulator`**: 10 状態マシン（`Texto`、`Escape`、`EscapeIntermedio`、`Csi`、`Osc`、`OscEscape`、`Dcs`、`DcsEscape`、`Apc`、`ApcEscape`）、`2000` 行スクロールバック、完全な SGR 属性（256 色パレットおよび 24-bit RGB `38;2`/`48;2`）、代替スクリーンバッファ、DEC 1006（SGR マウス）、DEC 2026（同期出力）、および Unicode カラム幅計算（`TerminalUnicode`）。

---

## 6. Desktop / Android エクスポートパイプラインおよびツールチェーン (`Exportador/`, `Toolchains/`)

配置場所: `src/Exportador/`、`src/Toolchains/`。

```mermaid
flowchart TD
    EXP["GameExporter::exportar(Config)<br/>EstadoExportacion: Configuracion -> Exportando -> Resultado<br/>専用ログ: logs/Exportacion_UTC.log"]
    PLAT{"プラットフォーム?"}

    subgraph DESK ["Desktop (Linux / Windows MinGW または MSVC)"]
        D1["1. DescubrimientoScripts::descubrirEnProyecto()<br/>バイナリ内のマジック 'FSS1' および Scripts/ を走査"]
        D2["2. generarProyectoCMake(CacheExportacion/...)<br/>BUILD_RUNTIME=ON, ENABLE_ASAN=OFF, エントリ main_juego.cpp<br/>+ MODULE ターゲット funshi_script_* + クロスコンパイル時は toolchain-mingw.cmake"]
        D3["3. compilarEngineRuntime() -> funshi_engine (利用可能なら Ninja + ccache)<br/>4. compilarJuego() -> 実行ファイル + funshi_scripts_export"]
        D4["5. copiarAssetsYDependencias():<br/>ExportarEscenas -> scenes/ · Data/{InputActions,Rendimiento}.json<br/>Windows: PE32/PE32+ 推移閉包 (ImportacionesPE::leer)<br/>Linux: lib/ にランタイム .so · 使用時は kotlin-stdlib / CEF"]
        D5["6. empaquetarDistribucion():<br/>strip (Linux) · scripts_bin/cpp/ + scripts_bin/manifiesto.json<br/>IconoYFirmaExportacion (.ico/.rc, .desktop, Authenticode/GPG) · JuegoExportado.json"]
    end

    subgraph AND ["Android (ExportadorAndroid)"]
        A1["1. detectarEntorno(): Android SDK, 最新 NDK, Gradle, JDK 17/21"]
        A2["2. generarProyectoGradle(): Gradle 8.5.2 + Kotlin 1.9.24 + GameActivity 3.0.5<br/>CMakeLists.txt (FUNSHI_GLES3=ON, BUILD_RUNTIME=ON, c++_shared)<br/>libfunshi_game.so + libfunshi_script_&lt;stem&gt;.so"]
        A3["3. assets/Data/ + funshi_manifest.txt + funshi_build_id.txt (FNV1a64) を同梱<br/>.java/.kt スクリプトを src/main/java/ へコピー (ART/DEX)"]
        A4["4. Gradle 実行 (assembleDebug / assembleRelease / bundleRelease)<br/>+ 任意で GestorToolchains::desplegarApkEnDispositivo() により配備"]
    end

    EXP --> PLAT
    PLAT -->|Linux / Windows| D1 --> D2 --> D3 --> D4 --> D5
    PLAT -->|Android| A1 --> A2 --> A3 --> A4
```

- **`GestorToolchains`**（`src/Toolchains/`）: `AndroidExport`、`EscritorioNativo`、`ScriptingJava`、`ScriptingKotlin`、`ScriptingRust`、`AndroidEmulator`、`Scrcpy` のために `<FunshiEngine-DATA>/Toolchains/` を管理します。独立した `SlotTarea` での並行インストールを可能にしつつ共有ディレクトリのみを直列化（`mutexJdk_`、`mutexAndroidSdk_`）し、インストール前にディスク空き容量を検証して `adb`、`emulator`（`FunshiPhone_API34`）、`scrcpy` を統合します。

---

## 7. 診断システム (`Diagnosticos/`)

配置場所: `src/Diagnosticos/RegistroDiagnosticos.{h,cpp}`。

```mermaid
flowchart LR
    PUB["発行者 (SceneSerializer, Model, Script,<br/>GestorMods, MotorHilos, main terminate)"]
    REG["RegistroDiagnosticos (mutex_ + atomic revision_)<br/>registrar() · registrarUnaVez(clave, 3s)<br/>メモリ上有界バッファ (最大 2000 イベント)"]
    JSONL["JSON Lines (.jsonl) 永続化<br/>グローバル: logs/FunshiEngineGL_diagnosticos.jsonl<br/>プロジェクト: Proyects/&lt;P&gt;/Memory/Diagnosticos/diagnosticos.jsonl"]
    CONS["不要なロックを避ける消費者:<br/>StatusBarInterface / TerminalInterface / Control (console)<br/>再構築前に revision() を確認"]

    PUB --> REG --> JSONL
    REG --> CONS
```

- 各 JSONL 行は `nlohmann::json::error_handler_t::replace` を用いて `{"timestamp","level","module","message","project","exception","stack"}` を記録します。
- `registrarExcepcionDiagnostica()` は該当時に `RuntimeException` の型とスタックトレースを捕捉します。プロジェクト切替時には `usarProyecto(nombre)` がファイルを切り替え、破損・途切れ行を許容しつつ直近最大 `2000` 行の有効行を再読み込みします。
