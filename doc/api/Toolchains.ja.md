# API リファレンス — Toolchains

[Español](Toolchains.md) · [English](Toolchains.en.md) · [Português](Toolchains.pt.md) · [Русский](Toolchains.ru.md) · [Deutsch](Toolchains.de.md) · **日本語**

エンジンがエクスポート、スクリプトのコンパイル、Android でのテストに使う外部ツールの管理。JDK、Android の SDK と NDK、Gradle、Kotlin、Rust、エミュレーター、scrcpy をディスク上と `PATH` 上で検出し、ログと容量の検証を伴うバックグラウンドスレッドでエンジンのデータの `Toolchains` フォルダにダウンロードしてインストールし、エミュレーター、scrcpy、APK のデプロイを起動する。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## [`Toolchains/CatalogoToolchains.h`](../../FunshiEngineGL/src/Toolchains/CatalogoToolchains.h)

### `enum IdToolchain`

管理可能な各ツールチェーンの識別子：`AndroidExport`、`EscritorioNativo`、`ScriptingJava`、`ScriptingKotlin`、`ScriptingRust`、`AndroidEmulator`、`Scrcpy`。`Total` はその数を示す。

### `enum CategoriaToolchain`

インターフェースにおけるツールチェーンのカテゴリ：`Exportacion`、`Scripting` または `PruebasYEntorno`。

### `enum EstadoToolchain`

ツールチェーンのインストール状態：`NoInstalado`、`Incompleto` または `Listo`。

### `struct SubDependenciaToolchain`

ツールチェーンが必要とする個々のコンポーネント。名前、インストールされているかどうか、必須かどうか、見つかったパス、短い説明を持つ。

### `struct EstadoSistemaToolchain`

ツールチェーンのスキャン結果。識別子、キー、タイトル、説明、ライセンス、カテゴリ、状態、要約、ベースパス、ログのパス、MB 単位の必要容量、エンジンからインストールまたは更新できるかどうか、サブ依存関係のリストを持つ。

### `struct ResultadoEspacioDisco`

ディスク容量の確認結果。照会できたかどうか、十分かどうか、利用可能および必要な MB、照会したパス、ユーザー向けのメッセージを持つ。

### `struct DispositivoAndroid`

`adb` が一覧表示する Android デバイス。シリアル番号、状態（`device`、`offline`、`unauthorized`）、モデル、エミュレータかどうかを持つ。

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline const char * claveDeToolchain(IdToolchain id)` | ツールチェーンのテキストキー（`android`、`desktop`、`java`、`kotlin`、`rust`、`emulator` または `scrcpy`）を返す。該当しない場合は `desconocido` を返す。 |
| `inline bool toolchainDesdeClave(const std::string & clave,IdToolchain & out)` | `android_export`、`jdk`、`kotlinc`、`rustc`、`avd` などのエイリアスを含む toolchain のキーを解釈し、`out` に書き込む。認識されない場合は `false` を返す。 |
| `inline const char * textoEstadoToolchain(EstadoToolchain e)` | 状態の可読なテキスト `No instalado`、`Incompleto`、または `Listo` を返す。 |
| `inline std::uint64_t espacioRequeridoMBDeToolchain(IdToolchain id)` | ツールチェーンのダウンロードと展開に推奨される最小空き容量を MB 単位で返す（デスクトップのものは 0）。 |
| `inline std::string formatearTamanoMB(std::uint64_t mb)` | MB 単位の量をテキストに整形する。1024 MB 以上は小数点以下 1 桁の GB で、それ未満は MB で表す。 |

## [`Toolchains/ConsultaDispositivosAdb.h`](../../FunshiEngineGL/src/Toolchains/ConsultaDispositivosAdb.h)

### `class ConsultaDispositivosAdb`

デバイスの問い合わせ（`adb devices`）を `MotorHilos` で実行し、ウィンドウが後のフレームで受け取れるように結果を残す。問い合わせの実行中に来た要求は並行して 2 つ目を起動せず、実行中のものを終了後に繰り返す。そのため最後に受け取った結果は最後の要求より後のものになる。プールがタスクを受け付けなければ、要求したスレッドで問い合わせを実行する。

| 関数 | 説明 |
|---|---|
| `explicit ConsultaDispositivosAdb(Consulta consulta,MotorHilos * hilos=nullptr)` | デバイスを列挙する関数と、それを実行するプールを保存する。`hilos` が null なら `MotorHilos::compartido()` を使う。 |
| `ConsultaDispositivosAdb(const ConsultaDispositivosAdb &) = delete` | 削除されたコピーコンストラクタ。`ConsultaDispositivosAdb` はコピーできない。 |
| `ConsultaDispositivosAdb & operator =(const ConsultaDispositivosAdb &) = delete` | 削除されたコピー代入演算子。`ConsultaDispositivosAdb` はコピーできない。 |
| `void solicitar()` | 新しい問い合わせを要求する。実行中のものがあれば終了後に繰り返すよう印を付け、なければプールに積む。積めなければその場で実行する。 |
| `bool recoger(std::vector<DispositivoAndroid> & destino)` | まだ受け取っていない結果が届いていれば `destino` に移して `true` を返す。なければ `destino` をそのままにして `false` を返す。 |
| `bool enCurso() const` | 要求した問い合わせがまだ終わっていないかどうかを示す。 |
| `bool huboResultado() const` | 少なくとも 1 つの結果をすでに受け取ったかどうかを示す。 |
| `static void correr(const std::shared_ptr<Estado> & estado,const Consulta & consulta)` | 問い合わせを実行し、状態の mutex の下で結果を公開する。その間に別の要求が来ていれば、実行中の印を外す前にもう一度実行する。 |

### `struct ConsultaDispositivosAdb::Estado`

`ConsultaDispositivosAdb` とプールのタスクが共有する状態。mutex、実行中・繰り返し待ち・新しい結果・受け取り済みの印、最後の結果のデバイス。

## [`Toolchains/GestorToolchains.h`](../../FunshiEngineGL/src/Toolchains/GestorToolchains.h)

### `class GestorToolchains`

ツールチェーンマネージャ。各ツールチェーンの状態を検出し、`adb`、エミュレータ、scrcpy、`sdkmanager`、`avdmanager` のパスを解決し、ディスク容量を確認し、各ツールチェーンを専用スレッドでインストールまたは更新する。ツールチェーンごとの進捗、キャンセル、ログを伴う複数の同時インストールが可能である。JDK と Android SDK の共有フォルダへのアクセスを mutex で直列化し、グローバルインスタンスを公開する。

| 関数 | 説明 |
|---|---|
| `GestorToolchains()` | `ProjectPaths` のツールチェーンディレクトリをルートとしてマネージャを作成する。 |
| `explicit GestorToolchains(std::string raizToolchains)` | 指定されたツールチェーンのルートでマネージャを作成し、各タスクスロットをそのツールチェーンで初期化する。 |
| `~GestorToolchains()` | すべてのタスクのキャンセルを要求し、そのスレッドの終了を待つ。 |
| `GestorToolchains(const GestorToolchains &) = delete` | 削除されたコピーコンストラクタ。`GestorToolchains` はコピーできない。 |
| `GestorToolchains & operator =(const GestorToolchains &) = delete` | 削除されたコピー代入演算子。`GestorToolchains` はコピーできない。 |
| `static GestorToolchains & global()` | マネージャーのグローバルインスタンスを返す。初回に作成される。 |
| `const std::string & raizToolchains() const` | ツールチェーンをインストールするルートフォルダーを返す。 |
| `std::vector<EstadoSistemaToolchain> escanearTodo() const` | 7 つのツールチェーンをスキャンし、その状態を返す。 |
| `EstadoSistemaToolchain escanear(IdToolchain id) const` | ツールチェーンのサブ依存関係をディスクと `PATH` で同期的に検出し、タイトル、説明、ライセンス、カテゴリ、パス、概要を埋め、状態と、インストールまたは更新に必要な容量を計算する。 |
| `std::string rutaAdb() const` | SDK の `platform-tools` 内または `PATH` 上の `adb` のパスを返す。なければ空文字列を返す。 |
| `std::string rutaEmulator() const` | SDK 内または `PATH` 上のエミュレーター実行ファイルのパスを返す。なければ空文字列を返す。 |
| `std::string rutaScrcpy() const` | 管理フォルダ `scrcpy` 内または `PATH` 上の scrcpy のパスを返す。なければ空文字列を返す。 |
| `std::string rutaSdkManager() const` | SDK の `cmdline-tools` 内または `PATH` 上の `sdkmanager` のパスを返す。なければ空文字列を返す。 |
| `std::string rutaAvdManager() const` | SDK の `cmdline-tools` 内または `PATH` 上の `avdmanager` のパスを返す。なければ空文字列を返す。 |
| `std::string rutaAvdHome() const` | toolchain のルート内にある仮想デバイスのフォルダ `android/avd` を返す。 |
| `std::string rutaLogDe(IdToolchain id) const` | toolchain のダウンロードログファイルのパス、すなわちルート内の `logs/descarga_<clave>.log` を返す。 |
| `std::string leerLogDe(IdToolchain id,std::size_t maxBytes=65536) const` | ツールチェーンのログの最大で末尾 `maxBytes` バイトを返す。存在しない場合は空文字列を返す。 |
| `bool limpiarLogDe(IdToolchain id) const` | ツールチェーンのログファイルが存在すれば空にする。切り詰められなかった場合は `false` を返す。 |
| `static std::uint64_t espacioRequeridoMB(IdToolchain id)` | カタログに基づき、ツールチェーンの推奨容量を MB 単位で返す。 |
| `std::uint64_t espacioRequeridoParaInstalacionMB(IdToolchain id,bool actualizar=false) const` | すでに存在するもの（JDK、ツール、プラットフォーム 34、NDK、Gradle、システムイメージ）に基づき、ツールチェーンのインストールまたは更新に必要な容量を MB 単位で見積もる。 |
| `std::uint64_t espacioLibreMB() const` | ツールチェーンのルートがあるディスクの空き容量を MB 単位で返す。照会できなかった場合は 0 を返す。 |
| `static ResultadoEspacioDisco verificarEspacioEnRuta(const std::string & ruta,std::uint64_t requeridoMB)` | `ruta`（または存在する最初の祖先）のディスクの空き容量を問い合わせて `requeridoMB` と比較し、対応するメッセージを組み立てる。問い合わせできない場合は、未検証かつ十分という結果を返す。 |
| `ResultadoEspacioDisco verificarEspacioPara(IdToolchain id,bool actualizar=false) const` | 他のアクティブなインストールが確保した容量を加算して、toolchain をインストールする容量があることを検証する。 |
| `static std::vector<DispositivoAndroid> parsearSalidaAdbDevices(const std::string & salida)` | `adb devices -l` の出力を解釈し、シリアル、状態、モデル、エミュレーターかどうかを持つデバイスを返す。ヘッダーとサービス行は無視する。 |
| `std::vector<DispositivoAndroid> listarDispositivosAdb() const` | 呼び出しごとの一時ファイル（`logs` 内、プロセス id と連番付き）に出力を書き出しながら `adb devices -l` を実行し、読み取った後にそのファイルを削除して、見つかったデバイスを返す。`adb` がない場合やコマンドが失敗した場合は空のリストを返す。 |
| `bool iniciarInstalacion(IdToolchain id,bool actualizar=false)` | 新しいスレッドでツールチェーンのインストールまたは更新を開始し、見積もった容量を確保して、結果をそのログと状態に記録する。識別子が無効な場合や、そのツールチェーンに対してすでにアクティブなタスクがある場合は `false` を返す。 |
| `bool instalarSincronico(IdToolchain id,bool actualizar,std::string & mensajeOut,std::vector<std::string> * logOut=nullptr)` | インストールを開始して終了を待ち、成功したかどうかを返す。最終メッセージは `mensajeOut` に、任意でログの行は `logOut` に格納する。 |
| `void cancelarTarea()` | すべてのタスクをキャンセルするようマークする。 |
| `void cancelarTarea(IdToolchain id)` | 指定されたツールチェーンのタスクをキャンセルするようマークする。 |
| `EstadoTarea estadoTarea(IdToolchain id) const` | mutex のもとで読み取った、ツールチェーンのタスクの状態のコピーを返す。 |
| `std::vector<EstadoTarea> estadosTareas() const` | アクティブなタスクまたは終了したタスクの状態を返す。 |
| `bool tieneTareaActiva(IdToolchain id) const` | toolchain にアクティブなタスクがある場合は `true` を返す。 |
| `bool tieneAlgunaTareaActiva() const` | アクティブなタスクがある場合は `true` を返す。 |
| `std::size_t cantidadTareasActivas() const` | アクティブなタスクの数を返す。 |
| `std::uint64_t espacioReservadoActivoMB() const` | アクティブなタスクが予約した容量の合計を MB 単位で返す。 |
| `bool lanzarEmulador(const std::string & avd=kNombreAvdPorDefecto,std::string * errorOut=nullptr)` | 指定した仮想デバイスでエミュレーターをバックグラウンドで起動する。事前にその `config.ini` を調整し（データパーティション 2048 MB、GPU 有効）、出力をログにリダイレクトする。エミュレーターがインストールされていない場合は `false` を返し、理由を `errorOut` に格納する。 |
| `bool lanzarScrcpy(const std::string & serial=std::string (),std::string * errorOut=nullptr)` | scrcpy をバックグラウンドで起動する。任意でデバイス `serial` を対象とし、環境変数に `adb` のパスを設定する。インストールされていない場合は `false` を返し、理由を `errorOut` に格納する。 |
| `bool desplegarApkEnDispositivo(const std::string & rutaApk,const std::string & packageName,const std::string & serial,std::string & mensajeOut)` | 指定したデバイスに `adb install -r` で APK をインストールし、パッケージ名があればその `MainActivity` を起動する。`adb` がない場合、APK が存在しない場合、またはインストールに失敗した場合は、`mensajeOut` に理由を設定して `false` を返す。 |
| `static std::string urlAndroidCmdlineTools()` | 現在のプラットフォーム向けの Android Command-Line Tools のダウンロード URL を返す。 |
| `static std::string urlGradlePortable()` | Gradle 8.7 のダウンロード URL を返す。 |
| `static std::string urlJdk17Portable()` | 現在のプラットフォーム向けの Adoptium の JDK 17 のダウンロード URL を返す。 |
| `static std::string urlKotlinPortable()` | Kotlin 2.0.21 コンパイラのダウンロード URL を返す。 |
| `static std::string urlScrcpyPortable()` | 現在のプラットフォーム向けの scrcpy 5.0.1 のダウンロード URL を返す。 |
| `static std::size_t indiceDe(IdToolchain id)` | ツールチェーンのスロットのインデックスを返す。範囲外の場合は 0 を返す。 |
| `void unirHilo(IdToolchain id)` | toolchain のスレッドが存在すれば、待機中に mutex を保持せずにその終了を待つ。 |
| `void unirTodosLosHilos()` | 待機中に mutex を保持せずに、すべてのインストールスレッドの終了を待つ。 |
| `bool cancelado(IdToolchain id) const` | ツールチェーンのタスクのキャンセルが要求された場合に `true` を返す。 |
| `void registrarLog(IdToolchain id,const std::string & linea)` | タスクのメモリ内ログに 1 行追加し、最新の 200 行を保持する。 |
| `void registrarLogArchivo(IdToolchain id,const std::string & logPath,const std::string & linea)` | 行をメモリ内ログに追加し、ログファイルに追記する。必要に応じてそのフォルダを作成する。 |
| `void iniciarArchivoLog(const std::string & logPath,IdToolchain id,bool actualizar)` | ローカルの日時、操作の種類、ツールチェーンのキーを含むヘッダーをログファイルに追記する。 |
| `void actualizarProgreso(IdToolchain id,float p,const std::string & etapa)` | mutex の下で、[0, 1] に制限した進捗とタスクの段階を更新する。 |
| `bool ejecutarReceta(IdToolchain id,bool actualizar,std::string & errorOut)` | ディスクの空き容量を確認し、ツールチェーンに対応するインストールを実行する。デスクトップのツールチェーン、未知のツールチェーン、または空き容量が不足している場合は、`errorOut` に理由を設定して `false` を返す。 |
| `bool instalarJdk17(IdToolchain origen,std::string & errorOut)` | JDK 17 をダウンロードしてフォルダー `jdk` に展開する。別の JDK インストールが mutex を保持している場合は待機する。前提条件として要求され、JDK がすでに利用可能な場合は何もしない。キャンセルされた場合やダウンロードまたは展開に失敗した場合は `false` と理由を返す。 |
| `bool instalarAndroidExport(IdToolchain origen,bool actualizar,std::string & errorOut)` | Android ツールチェーンをインストールする。JDK 17 を確保し、SDK の mutex の下で、Command-Line Tools がない場合や更新する場合はダウンロードし、プラットフォーム 34、build-tools、NDK、CMake、platform-tools を指定して（または `--update` で）`sdkmanager` を実行する。その後 Gradle 8.7 をインストールする。いずれかの段階で失敗した場合は `false` と理由を返す。 |
| `bool instalarKotlin(std::string & errorOut)` | Kotlin コンパイラーをダウンロードしてフォルダー `kotlin` に展開する。ダウンロードまたは展開に失敗した場合は `false` と理由を返す。 |
| `bool instalarRust(bool actualizar,std::string & errorOut)` | 更新時には `rustup update` を実行する。該当しない場合や失敗した場合は、公式の rustup インストーラーをダウンロードして stable ツールチェーンで実行する。インストールに失敗した場合は `false` と理由を返す。 |
| `bool instalarAndroidEmulator(bool actualizar,std::string & errorOut)` | SDK のベースがなければインストールし、SDK の mutex の下で platform-tools、エミュレーター、Android 34 のシステムイメージを指定して `sdkmanager` を実行し、デフォルトの仮想デバイスが存在しなければ `avdmanager` で作成する。いずれかの段階で失敗した場合は `false` と理由を返す。 |
| `bool instalarScrcpy(std::string & errorOut)` | scrcpy をダウンロードしてフォルダー `scrcpy` に展開する。ダウンロードまたは展開に失敗した場合は `false` と理由を返す。 |
| `bool descargarArchivo(IdToolchain id,const std::string & url,const std::string & destino,const std::string & logPath,std::string & errorOut)` | `curl` で `url` を `destino` にダウンロードし、進捗をログに記録する。失敗した場合は部分的なファイルを削除する。キャンセルされた場合やダウンロードに失敗した場合は、理由とログの末尾を設定して `false` を返す。 |
| `bool extraerArchivo(IdToolchain id,const std::string & archivo,const std::string & dirDestino,const std::string & logPath,std::string & errorOut)` | プラットフォームと拡張子に応じて `unzip` または `tar` でファイルを `dirDestino` に展開する。キャンセルされた場合や展開に失敗した場合は、理由を設定して `false` を返す。 |
| `bool ejecutarSdkManager(IdToolchain id,const std::vector<std::string> & paquetes,const std::string & logPath,std::string & errorOut)` | SDK のライセンスに同意し、`ANDROID_HOME` と `JAVA_HOME` を設定したうえで、管理対象の `android` フォルダに対して指定したパッケージで `sdkmanager` を実行する。キャンセルされた場合、`sdkmanager` がない場合、またはコマンドが失敗した場合は、理由を設定して `false` を返す。 |

### `struct GestorToolchains::EstadoTarea`

ツールチェーンのインストールタスクの状態。アクティブか完了したか、成功したかどうか、ツールチェーン、0 から 1 の進捗、現在の段階、最終メッセージ、ログの最新行を持つ。

### `struct GestorToolchains::SlotTarea`

ツールチェーンごとのタスク領域。その状態、キャンセルのアトミックフラグ、インストールスレッド、予約された領域を持つ。

## [`Toolchains/GestorToolchains.cpp`](../../FunshiEngineGL/src/Toolchains/GestorToolchains.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `long pidActualToolchains()` | 現在のプロセス ID を返す(Windows では `_getpid`、それ以外のシステムでは `getpid`)。 |
| `std::string buscarEjecutableEnPath(const std::vector<const char * > & nombres)` | 変数 `PATH` の各ディレクトリで、指定されたいずれかの名前を持つ最初のファイルを探し、そのパスを返す。見つからない場合は空文字列を返す。 |
| `std::string buscarBinarioRecursivo(const fs::path & raiz,const std::vector<const char * > & nombres,int maxProfundidad=3)` | `raiz` またはその `bin` フォルダでいずれかの名前のファイルを探し、なければサブフォルダを最大 `maxProfundidad` レベルまで再帰的に探す。パスを返すか空文字列を返す。 |
| `std::string leerTextoArchivo(const fs::path & p)` | テキストファイルの内容全体を返す。開けない場合は空文字列を返す。 |
| `EstadoToolchain resumirEstado(const std::vector<SubDependenciaToolchain> & subs)` | 必須のサブ依存関係から状態を要約する。すべて揃っている（または 1 つもない）場合は `Listo`、1 つもインストールされていない場合は `NoInstalado`、それ以外は `Incompleto` とする。 |
| `bool tieneImagenSistemaAndroid34(const std::string & sdk)` | SDK に Android 34 `google_apis` x86_64 のシステムイメージが含まれている場合は `true` を返す。 |
| `std::string buscarAndroidSdk(const fs::path & tcRoot)` | `tcRoot` 内の管理された `android` フォルダが SDK のプラットフォームまたはツールを含む場合はそれを返し、そうでなければ `ExportadorAndroid` が検出する SDK のルートを返す。 |
| `std::string buscarNdkEn(const fs::path & sdk)` | SDK の `ndk` フォルダ内で、アルファベット順で最も高いバージョンのフォルダを返す。ない場合は空文字列を返す。 |
| `std::string buscarJdk(const fs::path & tcRoot)` | 管理された `jdk` フォルダ、次に `JAVA_HOME`、最後に `PATH` で `javac` を探す。そのパスを返すか空文字列を返す。 |
| `std::string buscarGradle(const fs::path & tcRoot)` | 管理された `gradle` フォルダで、次に `PATH` で Gradle の実行ファイルを探す。そのパスを返すか空文字列を返す。 |

## [`Toolchains/InstaladorToolchains.cpp`](../../FunshiEngineGL/src/Toolchains/InstaladorToolchains.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string leerLogFinal(const fs::path & p)` | ログファイルの末尾 1200 文字を返す。開けない場合は空文字列を返す。 |
| `std::string detectarJdkGestionado(const fs::path & tcRoot)` | `bin/javac` を含む、`jdk`（またはその最初のサブフォルダ）内の管理対象 JDK のフォルダを返す。存在しない場合は空文字列を返す。 |
