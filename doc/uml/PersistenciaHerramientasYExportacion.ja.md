# 永続化、ツール、制御、インスペクションおよびエクスポート — FunshiEngineOpenGL

[Español](PersistenciaHerramientasYExportacion.md) · [English](PersistenciaHerramientasYExportacion.en.md) · [Português](PersistenciaHerramientasYExportacion.pt.md) · [Русский](PersistenciaHerramientasYExportacion.ru.md) · [Deutsch](PersistenciaHerramientasYExportacion.de.md) · **日本語**

アセット管理、ファイルシステムとプロセス、設定およびプロジェクト、Git 統合、エディタの UDP 制御チャネル、ヘッドレス・インスペクション API、PTY ターミナル、Desktop/Android エクスポートパイプライン、ツールチェーン管理および診断システムのステップバイステップ技術ドキュメントです。

---

## 1. アセット管理 (`Assets/`)

配置場所: `src/Assets/{AssetPath.h,AssetException.h}`、`Assets/Mallas/`、`Assets/Imagenes/`、`Assets/Tiles/`、`Assets/Tipos/`。

関係の表記規則: `<|--` 継承、`<|..` インターフェース実装、`*--` コンポジション（所有）、`o--` 集約、`-->` 関連／利用、`..>` 依存（所有を伴わない利用）。

```mermaid
classDiagram
    class AssetPath {
        <<namespace>>
        +normalize(path) string
    }
    class IMeshLoader {
        <<interface>>
        +load(path) shared_ptr~Mesh~
    }
    class AssimpMeshLoader
    class AssetManager {
        -meshes_: unordered_map~string, Mesh~
        -fallos_: unordered_map~string, string~
        -loader_: unique_ptr~IMeshLoader~
        +getMesh(path) shared_ptr~const Mesh~
    }
    class ITextureLoader {
        <<interface>>
        +load(path) shared_ptr~Image~
    }
    class StbImageLoader {
        +dimensiones(path, w, h) bool
    }
    class TextureManager {
        -textures_: unordered_map~string, Image~
        -loader_: unique_ptr~ITextureLoader~
        -version_: uint64_t
        +getTexture(path) shared_ptr~const Image~
    }

    AssetManager ..> AssetPath
    TextureManager ..> AssetPath
    AssetManager *-- IMeshLoader
    IMeshLoader <|.. AssimpMeshLoader
    TextureManager *-- ITextureLoader
    ITextureLoader <|.. StbImageLoader
```

- **`AssetPath::normalize()`**: 区切り文字を `/` に統一し、UNC およびドライブ（`C:/`）の接頭辞を維持します。
- **`AssetManager`**（Flyweight）: 正規化パスごとの `meshes_` キャッシュとネガティブキャッシュ `fallos_`。
- **`AssimpMeshLoader`**: `Triangulate | JoinIdenticalVertices | GenSmoothNormals | GenUVCoords | CalcTangentSpace | LimitBoneWeights`（最大 `kMaxHuesos` = 100 ボーン、頂点あたり `kMaxInfluenciasVertice` = 4 ウェイト）。メッシュにボーンがない場合は `PreTransformVertices` を適用し、面の 50 % 超が反転している場合は警告を出します。
- **`TextureManager`**（Flyweight）: `textures_` キャッシュと単調増加カウンター `version_`。
- **`StbImageLoader`**: スレッドセーフな上下反転を伴う RGBA の `stbi_load`。`dimensiones()` はデコードせずに `stbi_info` を使用します。

| クラスまたは関数 | 機能 |
|---|---|
| `LienzoSprite` | ピクセルアートエディタのキャンバス：1 辺最大 2048 px、50 段階の Undo、miniz による PNG 出力 |
| `Tileset` | Tiled の JSON 形式のタイルセット：1 始まりの ID、半テクセルのマージン付き `uvDeTile`、タイルごとのコリジョン |
| `TiposArchivo::clasificar()` | ファイルを拡張子で、4 MB 以下の JSON では内容でも判定し、15 種の `TipoArchivo` のいずれかに分類 |

---

## 2. ファイルシステム、ウォッチャー、ドロップ、クリップボードおよびプロセス (`FileManager/`, `GestorDeArchivos/`)

配置場所: `src/FileManager/`、`src/GestorDeArchivos/`。

```mermaid
classDiagram
    class FileManager {
        -gestor: unique_ptr~GestorDeArchivos~
        -vigilante: unique_ptr~FileSystemWatcher~
        -selection: FileSelection
        -portapapeles: IServicioPortapapeles*
        -receptorDrop: IServicioDrop*
        +refrescar()
        +mover(origen, destino) bool
    }
    class GestorDeArchivos {
        -treeFilePath: ArbolEnlazado~File*~
        +mover(origen, destino) bool
        +compareTreesByPath(first, second) bool
    }
    class File
    class Carpeta
    class FileSystemWatcher {
        +huboCambiosYConsumir() bool
        +tieneVigilanciaNativa() bool
        +vigilaContenido() bool
    }
    class FileSelection {
        <<struct>>
        +contadorCambios: unsigned long
    }
    class IServicioDrop {
        <<interface>>
        +drenar() vector~string~
    }
    class ReceptorDropGlfw
    class IServicioPortapapeles {
        <<interface>>
        +archivosEnPortapapeles() vector~string~
    }
    class PortapapelesSistema
    class PortapapelesParsers {
        <<namespace>>
    }
    class GUIManager

    FileManager *-- GestorDeArchivos
    FileManager *-- FileSystemWatcher
    FileManager *-- FileSelection
    FileManager --> IServicioDrop
    FileManager --> IServicioPortapapeles
    GestorDeArchivos o-- File
    File <|-- Carpeta
    IServicioDrop <|.. ReceptorDropGlfw
    IServicioPortapapeles <|.. PortapapelesSistema
    PortapapelesSistema ..> PortapapelesParsers
    GUIManager *-- ReceptorDropGlfw
    GUIManager *-- PortapapelesSistema
```

- **`GestorDeArchivos`**: `ArbolEnlazado<File*>` ツリー（`File` / `Carpeta`）、CRUD、上書き防止・循環防止付きの `mover()`。
- **`FileSystemWatcher`**: Linux では、フォルダごとに 1 つの watch を持つ `inotify_init1(IN_NONBLOCK | IN_CLOEXEC)` を使用し、GUI スレッドからフレームごとに 1 回ドレインします。inotify のないプラットフォームでは、`huboCambiosYConsumir()` が 3000 ms ごと（`INTERVALO_POLLING_DEFECTO`）にルートの `std::filesystem::last_write_time` を `ultimoMtimeRaiz_` と比較します。このタイムスタンプの分解能は標準ライブラリに依存するため（MinGW の CRT では `stat` に由来し分解能は 1 秒）、同じ 1 秒内の複数の変更は 1 回の検出になります。 `vigilarContenido` が `false` のときはマスクから `IN_MODIFY` を外す。`FileManager` はパスしか表示しないエクスプローラー用にこの設定で作成し、`Memory` とシーンのバイナリの監視器は書き込みの通知を保つ。
- **`FileSelection`**: エクスプローラーのツリーとグリッド間の共有状態。`contadorCambios` はエディタのファイル操作ごとに増加し、`TreeFilesInterface` は `ultimoContadorVisto` と異なる場合にツリーを再構築します。
- **`ContentFolderInterface` のキャッシュ**: 表示中のフォルダの一覧をパスと `mtime` ごとに保持します（`cacheCarpeta`、`cacheMtime`）。`invalidarCache()` は、削除、貼り付け、インポート、ドラッグ、フォルダ変更のたびに同じフレーム内でキャッシュを空にし、ディレクトリの `mtime` の変化を待ちません。
- **ドロップ（`ReceptorDropGlfw`）**: GLFW のコールバックがパスを mutex 付きキューに投入し、ビューが GUI フレーム中にそれをドレインします（`drenar()`）。
- **クリップボード（`PortapapelesSistema`）**: `PortapapelesParsers` が `text/uri-list`（Linux）および UTF-16 の `CF_HDROP` を UTF-8 に変換します（Windows）。
- `GUIManager` は `ReceptorDropGlfw` と `PortapapelesSistema` を所有し、ポインタのみを保持する `FileManager` に注入します（`setReceptorDrop`、`setPortapapeles`）。

| コンポーネント | 機能 |
|---|---|
| `Proceso::ejecutar` / `ejecutarConBloque`（`FileManager/Procesos/`） | シェルを介さずにプロセスを起動。Windows：`CREATE_NO_WINDOW` 付きの `CreateProcessW`。UTF-16 の環境ブロックを受け取る内部関数 `lanzar()` は、ブロックがある場合に `CREATE_UNICODE_ENVIRONMENT` を追加。POSIX：`fork` 前に準備した `argv`/`envp`、`dup2`、`execvp`、`waitpid` |
| `Binario`（`GestorDeArchivos/`） | バイナリ `ofstream`/`ifstream`、またはすでに開いている外部ストリームのコピー不可ラッパー |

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
    P5["5. フォールバック: 書き込み可能なら &lt;exeDir&gt;/FunshiEngine-DATA、そうでなければ &lt;directorioDatosPorUsuario()&gt;/FunshiEngine-DATA<br/>(Win: %APPDATA%/FunshiEngineGL · Linux: $XDG_DATA_HOME/FunshiEngineGL または ~/.local/share/FunshiEngineGL)"]

    P1 -->|"はい"| USE1["環境変数を使用"]
    P1 -->|"いいえ"| P2
    P2 -->|"はい"| USE2["FUNSHI_HOME/FunshiEngine-DATA"]
    P2 -->|"いいえ"| P3
    P3 -->|"はい"| USE3["&lt;exeDir&gt;/FunshiEngine-DATA"]
    P3 -->|"いいえ"| P4 --> P5
```

- **データルートの予約名**: `ProjectPaths::esNombreValido()` は、`esReservado()`（`ProjectPaths.cpp`）が予約名と宣言する名前を拒否します：`Proyects`、`Configuraciones`、`Exportaciones`、`Binarios`、`Memory`、`Interfaces`、`Sonidos`、`Configuracion.json`、`imgui.ini`、`logs`、`Mods`、`cache`、`Toolchains`、および `src` で始まる名前。`ProjectManager::migrarProyectosAntiguosEn()` は有効な名前を持つルート直下のフォルダのみを `Proyects/` へ移動するため、エンジンのフォルダはルートに残ります。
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
    GP->>CFG: EditorConfig::fijarRaizAssets(src#lt;Proyecto#gt;/)
    GP->>GS: TagRegistry, PrefabLibrary, AudioEngine のキャッシュをクリアし、GUI とシーンを構成
    GP->>LAY: 離脱側の imgui.ini を保存し新しい Memory/imgui.ini の遅延読込をキュー投入
    GP->>CFG: cargarProyecto() + cargarIndiceEscenas(Memory/Escenas.json)
    GP->>GS: restaurarEstadosVentanas() -> enfocarVistaEscenaAlEntrar() -> cargarEscenaActual()
    GP->>VIG: Memory/ を監視 (デバウンス 0.15s、Play 中のディスク変更は Stop 時に適用)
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
        Note over PTE: 定数時間比較 (tokensIguales) でトークンを検証、<br/>無効トークンは黙って破棄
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
- **`CatalogoPropiedades`**: 5 ファミリー（`Escena`、`Fisica`、`Render`、`Interfaz`、`Efectos`）にわたり 31 種のコンポーネントを登録し、常に各コンポーネントの公開 getter/setter を通じてアクセスします。

### 5.2 統合ターミナル (`Terminal/`)

配置場所: `src/Terminal/{BufferSalidaTerminal.*,TerminalSession.*,TerminalEmulator.*,TerminalUnicode.h}`。

- **`TerminalSession`**:
  - **Windows**: `CreatePseudoConsole`（ConPTY）+ `EXTENDED_STARTUPINFO_PRESENT | CREATE_UNICODE_ENVIRONMENT` 付き `CreateProcessW` + `JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE` 設定の Job Object。
  - **POSIX**: `openpty()` + `FD_CLOEXEC`、`fork()` 前の `argv`/`envp` 事前構築、子プロセス側での `SYS_close_range` による `>= 3` ディスクリプタ閉鎖、`poll()` で読み取る `O_NONBLOCK` マスター、`SIGHUP` + `350 ms` ドレイン猶予 + 未終了時 `SIGKILL` による順序付き終了。
  - 未読の出力は `BufferSalidaTerminal` に保持する。`1 MiB` 上限のリングで、新しいブロックは残りをずらさずに最も古いバイトを上書きし、切る位置は直前の UTF-8 継続バイトの上に戻る。
- **`TerminalEmulator`**: 10 状態マシン（`Texto`、`Escape`、`EscapeIntermedio`、`Csi`、`Osc`、`OscEscape`、`Dcs`、`DcsEscape`、`Apc`、`ApcEscape`）、`2000` 行スクロールバック、完全な SGR 属性（256 色パレットおよび 24-bit RGB `38;2`/`48;2`）、代替スクリーンバッファ、DEC 1006（SGR マウス）、DEC 2026（同期出力）、および Unicode カラム幅計算（`TerminalUnicode`）。

---

## 6. Desktop / Android エクスポートパイプラインおよびツールチェーン (`Exportador/`, `Toolchains/`)

配置場所: `src/Exportador/`、`src/Toolchains/`。

```mermaid
flowchart TD
    EXP["GameExporter::exportar(Config)<br/>EstadoExportacion: Configuracion -> Exportando -> Resultado<br/>専用ログ: logs/Exportacion_&lt;UTC&gt;.log"]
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
        A3["3. assets/Data/ + funshi_manifest.txt + funshi_build_id.txt (FNV-1a 64) を同梱<br/>.java/.kt スクリプトを src/main/java/ へコピー (ART/DEX)"]
        A4["4. Gradle 実行 (assembleDebug / assembleRelease / bundleRelease)<br/>+ 任意で GestorToolchains::desplegarApkEnDispositivo() により配備"]
    end

    EXP --> PLAT
    PLAT -->|"Linux / Windows"| D1 --> D2 --> D3 --> D4 --> D5
    PLAT -->|"Android"| A1 --> A2 --> A3 --> A4
```

- **エクスポートログ**: `GameExporter::rutaLogExportacion()` は UTC の `%Y%m%d_%H%M%S` タイムスタンプを付けて `logs/Exportacion_<UTC>.log` を作成し、名前が既に存在する場合は `_2`、`_3`… を付加します。
- **ビルドディレクトリ**: `GameExporter::directorioBuildTemporal()` はアトミックな `std::filesystem::create_directory` で `<temp>/funshi_export_<UTC>_<n>` を確保します。各エクスポートは専用の使い捨てディレクトリを得ます（`n` は最大 1000 回試行）。C++ スクリプトのコンパイルも同様に、コンパイルごとに専用の `tmp_<id>` を使用します（`CacheArtefactosCpp::siguienteIdTemporal()`）。
- **CEF ランタイム**: `FUNSHI_CEF` 有効時、`copiarRuntimeCef()` はエディタの実行ファイルのフォルダから `libcef.so`/`libcef.dll`、`chrome_elf.dll`、存在する EGL/GLES/SwiftShader ライブラリ、`icudtl.dat`、`v8_context_snapshot.bin`、`snapshot_blob.bin`、`resources.pak`、`chrome_100_percent.pak`、`chrome_200_percent.pak`、`locales/` を、エクスポートされた実行ファイルと並べてゲームの出力先へコピーします。
- **`GestorToolchains`**（`src/Toolchains/`）: `AndroidExport`、`EscritorioNativo`、`ScriptingJava`、`ScriptingKotlin`、`ScriptingRust`、`AndroidEmulator`、`Scrcpy` のために `<FunshiEngine-DATA>/Toolchains/` を管理します。独立した `SlotTarea` での並行インストールを可能にしつつ共有ディレクトリのみを直列化（`mutexJdk_`、`mutexAndroidSdk_`）し、インストール前にディスク空き容量を検証して `adb`、`emulator`（`FunshiPhone_API34`）、`scrcpy` を統合します。

---

## 7. 診断システム (`Diagnosticos/`)

配置場所: `src/Diagnosticos/{RegistroDiagnosticos,EscritorDiagnosticos}.{h,cpp}`。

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
- 行は mutex の下で `EscritorDiagnosticos` によって書き込まれ、`registrar()` が戻る前にディスクに届く。POSIX ではイベント間もファイルを開いたままにし（`O_APPEND`）、パスが同じファイルを指さなくなれば開き直す。`limpiarTodo()` と `insertarAntes()` は切り詰めて書き直し、`cambiarArchivo()` はファイルを手放す。Windows ではイベントごとに開いて閉じる。
