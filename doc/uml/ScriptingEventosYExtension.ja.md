# スクリプティング、イベント、スレッド、Mod、ネットワークおよび WebUI — FunshiEngineOpenGL

[Español](ScriptingEventosYExtension.md) · [English](ScriptingEventosYExtension.en.md) · [Português](ScriptingEventosYExtension.pt.md) · [Русский](ScriptingEventosYExtension.ru.md) · [Deutsch](ScriptingEventosYExtension.de.md) · **日本語**

マルチ言語スクリプトランタイム（C++、Java、Kotlin、Rust）、`v0.0.45` ABI 契約、リフレクション、グローバルイベント、`DatosPartida`、スレッドシステム、ネイティブ `.fmod` Mod、UDP ネットワークサブシステムおよび `WebUI` エンジンのステップバイステップ技術ドキュメントです。

---

## 1. `ScriptRuntime` アーキテクチャおよび ABI 契約 (`Behaviour/`)

配置場所: `src/Behaviour/{IScriptBehaviour,ComportamientoCargado}.h`、`src/Behaviour/{ScriptRuntime,ScriptGameObject*,ManifiestoScriptsPrecompilados}.{h,cpp}`、`src/Objetos/Componentes/Scripting/Script.*`。

```mermaid
flowchart TD
    COMP["Script コンポーネント<br/>dllPath, nameClass, valores_, comportamiento_"]
    RT["ScriptRuntime (静的ディスパッチャー)<br/>拡張子別マップ: .cpp/.java/.kt/.rs<br/>TareasScript および alSoltarScript フックを所有"]
    ABI["POD C-ABI テーブル (append-only)<br/>versionApiTexto = '0.0.45' (versionRuntimeScript = 45)<br/>ApiScriptGameObject (version = 19)<br/>ScriptServices (version = 32)<br/>GuardiaHiloScript (SOLO_HILO_PRINCIPAL)"]
    MAN["ManifiestoScriptsPrecompilados<br/>scripts_bin/manifiesto.json (runtimeVersion を検証)"]

    subgraph BACKENDS ["BackendScript 実装群"]
        BCPP["BackendCpp + CacheArtefactosCpp (fnv1a64 + 推移的 #include)"]
        BJAVA["BackendJava + ResolucionJdk + JVM/JNI + child-first ローダー"]
        BKOT["BackendKotlin (共有 JVM 上の kotlinc + FunshiSdk.kt)"]
        BRUS["BackendRust (rustc rlib + cdylib, Rust ABI v1, JSON fields)"]
    end

    COMP --> RT
    RT --> ABI
    RT --> MAN
    RT --> BACKENDS
```

### ABI 契約、スレッドアフィニティおよび遅延ミューテーション
- **バージョニング**: `versionApiMayor = 0`、`versionApiMenor = 0`、`versionApiParche = 45`（`versionRuntimeScript = mayor*10000 + menor*100 + parche = 45`）。すべてのキャッシュキーおよび `ManifiestoScriptsPrecompilados` に含まれます。
- **`ApiScriptGameObject`（v19）**: 名前、ローカル／グローバル Transform、コンソール（スレッドセーフ）、`RigidBody`（水平／線形／角速度、ジャンプ、インパルス、トルク、質量、重力、摩擦、フリーズ、アクティブ）、`EmisorParticulas`、`Animador2D`/`SpriteRenderer`、`Material`/`Materiales`（拡散色、発光、不透明度、透過モード＋アルファカットオフ、`uvOffset`、`uvScale`、マテリアル単位のカスタム `.frag`/`.vert` シェーダー）、`AnimadorTransform`、`AnimadorEsqueletico`（ルートモーション、非表示ボーン、シャドウ、ボーン Transform）、`SocketHueso`、`CameraComponent`（FOV、手前レイヤーの near/FOV）、`Model`（描画レイヤー、ローカルバウンズ、ランタイム動的頂点の読み書き）、`Terreno`（高さ、法線、穴、主要レイヤー）、アニメーションステートマシン（`animSetBool/Int/Float`、`animTrigger`、`animEstadoActual`）。
- **`ScriptServices`（v32）**: SFX オーディオ（バス、音量、ハンドルごとの減衰対応）、音楽、オブジェクト検索（`objetoPorNombre/Id/Etiqueta`、上限なしの `objetosPorNombre/Etiqueta`）、キーボード／マウス／ゲームパッド／`MapaAccionesJuego`、グローバル重力、遅延ミューテーション（`crearObjeto`、`destruirObjeto`、`clonarObjeto`、`agregarCollider*`、`agregarRigidBody`、`instanciarPrefab`）、レイヤーおよび無視対象付きレイキャスト、WebUI、ネイティブ UI（ボタン、スライダー、チェックボックス、ドロップダウン）、`InterfazGrafica`、UDP ネットワークおよび `RedScripts`、シーン遷移および `DatosPartida`（ポータブルなユーザーフォルダへの同期／非同期保存を含む）、`EventosScript`、`TareasScript`、`EfectosPantalla`、品質プロファイル、`NavGrid2D`（`navHornear`、`navBuscarCamino`）、`Ventana`（解像度、フルスクリーン、VSync）、タイムスケール（`fijarEscalaTiempo`、`deltaTimeSinEscala`）、`EstadoPantallaCarga` および `cerrarJuego`。
- **スレッドガード（`GuardiaHiloScript`）**: `imprimirConsola` と `tarea*`/`esHiloPrincipal` 関数を除く `ApiScriptGameObject` および `ScriptServices` のほぼすべてのエントリを保護します。メインスレッド外からの呼び出しは 1 回だけ記録され、中立値を返します。
- **遅延ミューテーション**: オブジェクトの生成、メモリ内複製（`ClonadorObjetos` の `std::stringstream`）、プレハブ生成（`Prefab::deserializarNodos`）、コンポーネント追加および削除は `altasPendientes_`、`componentesPendientes_`、`bajasPendientes_` にキュー投入され、`GameScene::update` のイテレーション完了時に適用されます（`procesarPeticionesObjetos()`）。

---

## 2. リフレクションおよびフィールドシリアライズ (`Behaviour/Reflection/`)

配置場所: `src/Behaviour/Reflection/BehaviourReflection.{h,cpp}`、`BehaviourReflectionValores.cpp`。

- **17 種の型（`TagTipo`）**: `Entero`、`Flotante`、`Doble`、`Booleano`、`Texto`、`Vec3`、それらの配列バリアント 6 種（`Enteros..Vec3s`）、`Grupo`、`Grupos`、`Objeto`、`Objetos`、`Componente`。
- **C++ マクロ**: `REFLECT_INICIO(CLASE)`、`REFLECT_CAMPO(M)`、`REFLECT_RANGO(M, MIN, MAX)`、`REFLECT_ARRAY(M)`、`REFLECT_COMPONENTE(M, TIPO)`、`REFLECT_GRUPO(M)`、`REFLECT_GRUPOS(M)`、`REFLECT_FIN`。
- **シリアライズと整合化**: `guardarValoresCampos` / `cargarValoresCampos` は `LimitesSerializacion` を用いてすべての長さおよび深度を検証します。スクリプト再読込時、`alinearValores()` は以前の値を名前で現在の `DefCampo` と照合し、数値スカラー間または `Texto -> Objeto` の安全な型変換を適用し、型が変わった場合はデフォルト値を復元します。`Objeto` および `Componente` 参照は所有者名で永続化され、`GameScene` から注入されたフックにより解決されます。

---

## 3. 4 つのスクリプティングバックエンドのステップバイステップフロー

### 3.1 `BackendCpp` および推移的 `#include` キャッシュ (`CacheArtefactosCpp.h`)

```mermaid
flowchart TD
    S1["1. Android? -> nativeLibraryDir から libfunshi_script_&lt;stem&gt;.so を直接 dlopen"]
    S2["2. Desktop: ManifiestoScriptsPrecompilados::buscarArtefacto('cpp', versionRuntimeScript)<br/>存在すればコンパイルせず modulosPrecompilados のハンドルを再利用"]
    S3["3. キャッシュキー (CacheArtefactosCpp):<br/>hashBase = hex64(fnv1a64Texto(canonical(fuente) | コンパイラ | フラグ | runtime=versionRuntimeScript))<br/>version = huellaVersionFuenteMemo(fuente, dirsInclude)<br/>(CompiladorScriptsEscena の各ステップでソースごとに 1 回、SesionHuellas で)<br/>(.cpp + 全ローカル/SDK #include の再帰 fnv1a64、最大深度 32、最大 256 ファイル)"]
    S4["4. アーティファクト別 Mutex lockCompilacion(ruta):<br/>artefactoDisponible + サイドカー (.strict_ok/.warnings) が条件を満たせばコンパイルをスキップ"]
    S5["5. Proceso::ejecutar / ejecutarConBloque(vcvars64 UTF-16) で tmp_&lt;id&gt;/modulo.&lt;ext&gt; にコンパイル<br/>GCC/Clang: -std=c++17 -shared -fPIC -O2 -fno-gnu-unique<br/>MSVC: /LD /std:c++17 /O2 /MD[d] /EHsc /EXPORT:FUNSHI_CREAR_COMPORTAMIENTO"]
    S6["6. &lt;tmp&gt;/funshi_scripts/script_&lt;hashBase&gt;_&lt;version&gt;.&lt;ext&gt; へアトミックにリネーム"]
    S7["7. 動的ロード (mtxCargaDinamica): dlopen(RTLD_NOW|RTLD_LOCAL) / LoadLibraryA<br/>FUNSHI_CREAR_COMPORTAMIENTO を解決 -> API とサービスを接続 -> camposReflejados()<br/>registrarCarga(): 参照カウントを加算し未参照の旧アーティファクトを削除"]
    S8["8. 安全なアンロード:<br/>soltarScript() (TareasScript をキャンセル/待機 + 購読解除) -> onStop -> インスタンス delete<br/>-> ComportamientoCargado を破棄 (DefCampo の std::function) -> dlclose/FreeLibrary -> registrarDescarga()"]

    S1 --> S2 --> S3 --> S4 --> S5 --> S6 --> S7 --> S8
```

- **再コンパイルの基準**: ファイルのみに依存します。`BackendCpp::tieneArtefactoVigente()` と `compilarYCargar()` のステップ 4 は、パス `script_<hashBase>_<version>` に空でないアーティファクトが存在するか（`artefactoDisponible()`）、または `ManifiestoScriptsPrecompilados` にプリコンパイル済みアーティファクトがあるかを確認します。`version` はソースとその `#include` の内容のフィンガープリントであるため、変更されたソースは別のパスとなり、既存のものを上書きせずに新しいアーティファクトへコンパイルされます。

### 3.2 `BackendJava`、`BackendKotlin` および `BackendRust`

| バックエンド | ツールチェーン検出 | コンパイルおよびキャッシュ | ロードおよびリフレクション |
|---|---|---|---|
| **`BackendJava`**（`FUNSHI_JAVA`） | `ResolucionJdk`: **同一 JDK ルート**から `libjvm` と `javac` を対応付け（`FUNSHI_LIBJVM`、`<exe>/jre`、`Toolchains/jdk`、`JAVA_HOME`、レジストリ／システム） | 組み込み SDK（`Comportamiento`、`Nativo`、`Cargador`、`Red`、`Escena`、`Partida`、`Eventos*`）を `<tmp>/funshi_scripts/java/runtime_<ver>/clases` にコンパイル | `JNI_CreateJavaVM`（Android ART では `adoptarJvmExterna`）、`RegisterNatives`（`Nativo` の 223 メソッド、`BackendJavaRegistro.cpp`）、`Cargador`（`ClassLoader` の匿名サブクラスで child-first。`findClass` は `clasesDir` から `.class` を読み込んで `defineClass` で定義し、`loadClass` は SDK および標準ライブラリのクラスと `clasesDir` にないクラスを親に委譲する。`clasesDir + clase + ソースの mtime` でキャッシュ）、`Class.getFields()` によるリフレクション |
| **`BackendKotlin`**（`FUNSHI_JAVA`） | `ResolucionKotlin`: `kotlinc` と `kotlin-stdlib.jar` を探索（`FUNSHI_KOTLINC`、`Toolchains/kotlin`、`KOTLIN_HOME`、`PATH`） | Java SDK の後に `FunshiSdk.kt` をコンパイルし、続けて `.kt` を `kotlinc -cp <clasesDir> -d <clasesDir>` でコンパイル | `BackendJava` 経由で JVM と `Cargador` を共有。リフレクションは非合成プライベートフィールドも対象（`Class.getDeclaredFields()`、`static` と `$` は除外） |
| **`BackendRust`** | `ResolucionRust`: `FUNSHI_RUSTC`、`CARGO_HOME/bin`、`~/.cargo/bin`、`PATH` | `SdkRustEmbebido`（`kVersionAbiRust = 1`）を 1 回だけ `libfunshi_sdk.rlib` へコンパイルし、各 `.rs` を `cdylib`（`--extern funshi_sdk=...`）へコンパイル | `FUNSHI_DLOPEN` でロードし `funshi_rs_version_abi() == 1` を検証、`funshi_rs_{crear,destruir,iniciar,activar,desactivar,actualizar,detener,contacto,campos_json,inyectar_json}` を解決 |

- **実行時のツール解決**: CMake が埋め込んだパスは、環境変数による上書きとマシン上の配置場所の後に、最後の手段としてのみ使用されます。C++ コンパイラ（`BackendCpp.cpp` の `compilador()`、`BackendCpp::compiladorRuta()` で公開）は `CompilacionCpp::elegirCompilador()` を適用します：`FUNSHI_CXX`、次にディスク上に存在すれば埋め込みの `FUNSHI_CXX_COMPILER`、次に `vcvars64EnRaices(raicesVisualStudio())` が Visual Studio のツールセットを見つければ `cl`、それ以外は `g++`。`RutaCabecerasScript::resolver()` は、`FUNSHI_SRC_DIR` または埋め込み値を、絶対パス、作業ディレクトリからの相対パス、または実行ファイルからの相対パス（インストール済みパッケージでは `include`）として存在する場合にのみ受け入れます。`ResolucionJdk::conBibliotecaHorneada()` は、埋め込まれた JVM ライブラリのファイルが存在し、それ以前にシステム上で JDK ルートが見つからなかった場合にのみ、そこから JDK ルートを導出します。

---

## 4. グローバルイベント、`DatosPartida` および `Hilos` / `TareasScript`

配置場所: `src/Behaviour/{EventosScript,AvisosEscenaScript,DatosPartida}.{h,cpp}`、`src/Hilos/{HiloActual,MotorHilos,TareasScript}.{h,cpp}`。

```mermaid
sequenceDiagram
    participant SCR as "Script (C++/Java/Kotlin/Rust)"
    participant EV as "EventosScript::global()"
    participant TS as "TareasScript (ワーカー 2 基)"
    participant DP as "DatosPartida"
    participant GS as "GameScene::update (メインスレッド)"

    SCR->>EV: suscribir / alColisionInicio / alPasoFijo (dueño = TareasScript::duenoActual())
    Note over EV: エンジン予約イベント:<br/>ColisionInicio, ColisionPersistencia, ColisionFin,<br/>EscenaCargada, EscenaDescargada, PasoFijo<br/>スナップショットによる FIFO ディスパッチ · 再帰上限 16

    SCR->>TS: enSegundoPlano(trabajo, alTerminar) / despues(seg, fn)
    TS->>TS: ワーカーが g_canceladaActual 下で trabajo() を実行
    GS->>TS: メインスレッドで procesar(dtJuego)
    TS->>SCR: DuenoEnCurso 下で alTerminar / Despues / HiloPrincipal を発火

    SCR->>DP: partidaGuardarEnUsuarioAsincrono(archivo)
    Note over DP: メインスレッドで JSON シリアライズ -> MotorHilos::compartido() 上で<br/>アトミック書き込み (.tmp + rename) -> TareasScript 経由でメインスレッドへ通知

    Note over GS,TS: スクリプト停止・再読込時: ScriptRuntime::soltarScript(instancia)<br/>1. tareas.detenerDe(instancia) が実行中ワーカーを待機し liberar() を実行<br/>2. EventosScript, AvisosEscenaScript, DatosPartida, RedScripts の購読を解除
```

---

## 5. ネイティブ Mod システム (`.fmod`) (`Mods/`)

配置場所: `src/Mods/Api/{ApiMod.h,RegistroPanelesMods.*,ServiciosMods.*,DatosEscenaMods.*}`、`src/Mods/Formato/{ModVersion.*,ManifiestoMod.*,LectorZip.*}`、`src/Mods/Carga/{CargaDinamica.h,GestorMods.*,CargadorMods.*}`。

```mermaid
flowchart TD
    M1["1. GestorMods::descubrir(Motor および Proyecto フォルダ)<br/>パス順にソートして *.fmod を走査"]
    M2["2. LectorZip::leerEntrada('ManifiestoMod.json') -> ManifiestoMod::parsear()<br/>esquemaVersion==1, id='Autor.Nombre', semver バージョン, tipo='nativo', puntoEntrada"]
    M3["3. 集合検証:<br/>- 重複 id はすべて拒否<br/>- versionMotor (RangoVersion) を FUNSHI_VERSION_STR と照合<br/>- 宣言済み競合を拒否<br/>- 必須依存関係および versionMin の不動点検証"]
    M4["4. 決定論的 Kahn トポロジカルソート<br/>(Antes/必須: dep -> mod、Despues: mod -> dep、同順位は id アルファベット順)<br/>残余ノードは循環依存として拒否"]
    M5["5. CargadorMods::cargar():<br/>スタンプ (.funshi_sello = size:mtime:entry) 変更時に cache/mods/&lt;id&gt; へ展開<br/>LectorZip::extraerTodo() が 2 パスの zip-slip 対策 (パス検証 + 正規化プレフィックス) を適用"]
    M6["6. FUNSHI_DLOPEN + dlsym('funshi_mod_api')<br/>0 &lt; versionApi &lt;= versionApiMod (2) および ApiModServicios の offset 0 にある version を検証"]
    M7["7. fijarModEnEjecucion(id) -> IMod::init(tablaServicios()) -> limpiarModEnEjecucion()<br/>IMod::dibujar != nullptr の場合 RegistroPanelesMods に 'Mod:&lt;id&gt;:__propio' パネルを登録"]
    M8["8. 逆順アンロード: パネル除去 -> IMod::shutdown() -> FUNSHI_DLOPENCERRAR"]

    M1 --> M2 --> M3 --> M4 --> M5 --> M6 --> M7 --> M8
```

---

## 6. UDP ネットワークサブシステムおよび `RedScripts` (`Red/`)

配置場所: `src/Red/{SocketUdp,ProtocoloRed,SesionRed,RedScripts}.{h,cpp}`。

```mermaid
sequenceDiagram
    participant CLI as "クライアント (RedScripts + SesionRed)"
    participant SRV as "サーバー (SesionRed + RedScripts)"

    Note over CLI,SRV: ProtocoloRed v3: Magic 'FNSH' (0x464E5348), ヘッダー 14B, 最大ペイロード 1180B (計 1194B)
    CLI->>SRV: 1. HandshakeReq (version=3, idJuego)
    SRV-->>CLI: 2. Desafio (IP/ポートと 10 秒ウィンドウに紐づくステートレス SipHash-2-4 トークン)
    CLI->>SRV: 3. Respuesta (version, idJuego, desafio)
    SRV-->>CLI: 4. HandshakeAck (peerId 割当, 最大 16 クライアント, 64-bit 切断トークン)

    Note over CLI,SRV: RedScripts アプリケーション層 (チャネル bit 1)
    SRV-->>CLI: 5. kBienvenida (u64 nonce)
    CLI->>SRV: 6. kEntrada (SipHash-2-4(clave, nonce) + 最大 256B datosEntrada)
    Note over SRV: パスワード検証 + 同期発火 AvisoRed::PedirEntrada (6 秒で期限切れ -> SinEntrada)
    SRV-->>CLI: 7. kAceptado -> ConectarJugador を発火

    Note over CLI,SRV: データ配送: NoConfiable (<=1100B), Confiable および EnOrden (1100B チャンクで最大 64KB)<br/>再送 0.14s · Ping 1.5s · タイムアウト 8s · EWMA RTT (0.875/0.125) およびパケットロス計測<br/>シーン遷移: SRV が kEscena 送信 -> CLI が kEscenaLista 返信 -> EscenaListaEnTodos<br/>ホスト名 DNS 解決は別スレッドで実行、一時停止・読込中はメッセージを保留 (最大 4096)
```

---

## 7. 組み込み `WebUI` エンジン (`WebUI/`)

配置場所: `src/WebUI/{IWebUIBackend.h,VistaWebUI.h,BackendNull.h,WebUIRuntime.*,BackendCef.*,BackendAndroidWebView.*,VistasWebUI.*,EstadoInterfaces.*,ColocacionInterfaz.*}`。

```mermaid
sequenceDiagram
    participant MAIN as "MainArranque.cpp (エディタ) / main_juego.cpp (エクスポートゲーム)"
    participant RT as "WebUIRuntime"
    participant CEF as "BackendCefWebUI (C++20 pimpl)"
    participant VIS as "VistasWebUI + EstadoInterfaces"
    participant GPU as "OpenGL3Backend"

    MAIN->>RT: 1. ejecutarSubproceso(argc, argv) (起動の最初のステップ、ログ・ウィンドウ・GL より前)
    RT->>CEF: CefExecuteProcess() -> >= 0 なら Chromium サブプロセスとして終了
    MAIN->>RT: 2. inicializar(argc, argv) (エディタ: prepararArranque() 内でウィンドウより前 · エクスポートゲーム: GL コンテキスト作成後)
    RT->>CEF: CefInitialize (windowless_rendering=true, external_message_pump=true)

    loop メインスレッドの各フレーム
        MAIN->>RT: 3. bombear() -> CefDoMessageLoopWork()
        MAIN->>VIS: 4. sincronizar(interfaces, ...)
        Note over VIS: 新規ビュー生成、HTML パスまたは mtime 変化時に再読込、<br/>ExecuteJavaScript(FunshiUI.actualizar) で EstadoInterfaces (JSON Pointer RFC 6901) を送信
        VIS->>CEF: actualizar() -> console.log('__funshi_salida__' + JSON) を読み取り -> EstadoInterfaces::definirSalida
        VIS->>CEF: render(vista)
        CEF->>GPU: OnPaint で frameNuevo が立っていれば BGRA->RGBA8 スウィズル -> updateTexture2D()
    end

    MAIN->>RT: 5. ビュー破棄 -> apagar() -> CefShutdown() (ImGui/GL 破棄前)
```

- **CEF リソース**: エディタのビルド（`CMakeLists.txt`、`POST_BUILD`）では、`libcef.so`/`libcef.dll`、`icudtl.dat`、`resources.pak`、`chrome_100_percent.pak`、`chrome_200_percent.pak`、`locales/` が実行ファイルのディレクトリにコピーされ、CEF ライブラリとそのリソースが同じフォルダを共有します。`GameExporter`（`copiarRuntimeCef()`）は、このセットに加えて `v8_context_snapshot.bin`、`snapshot_blob.bin` および存在する EGL/GLES/SwiftShader ライブラリを、エディタのフォルダからエクスポートゲームの出力先へコピーします。
- **フォールバックおよび Android**: `FUNSHI_CEF` 無効時または `CefInitialize` 失敗時、`WebUIRuntime` は自動的に `BackendNullWebUI`（`"null"`）へ切り替わります。Android では `BackendAndroidWebView`（`"android_webview"`）が `MainActivity.kt` のネイティブ `WebView` へ委譲し、`registrarSalidaDesdeJni()` 経由で JS 出力を受け取ります。
