# API リファレンス — Exportador

[Español](Exportador.md) · [English](Exportador.en.md) · [Português](Exportador.pt.md) · [Русский](Exportador.ru.md) · [Deutsch](Exportador.de.md) · **日本語**

エディターのプロジェクトを、Linux、Windows（ネイティブまたは MinGW によるクロス）、Android 向けの独立したゲームとしてエクスポートする。エンジンのランタイムを含む CMake または Gradle のプロジェクトを生成してコンパイルし、プロジェクトのスクリプトを検出してプリコンパイルし、シーン、assets、依存関係をコピーし、アイコンとデジタル署名を適用し、ゲームの起動に使うマニフェスト `JuegoExportado.json` を書き込む。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## [`Exportador/ConfigJuegoExportado.h`](../../FunshiEngineGL/src/Exportador/ConfigJuegoExportado.h)

### `struct ConfigJuegoExportado::Datos`

エクスポートされた実行ファイルに付随するマニフェスト `JuegoExportado.json` の内容。プロジェクト名、ゲームモードで起動するかどうか、プロジェクトの次元（2D または 3D）、初期のアクティブカメラの識別子（自動選択の場合は -1）、実行ファイルからの相対パスで表した任意のアイコンのパスを持つ。

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline std::string rutaPorDefecto(const std::string & dirEjecutable)` | 指定された実行ファイルのフォルダ内にある `JuegoExportado.json` のパスを返す。末尾の区切り文字が欠けている場合は追加する。 |
| `inline bool leer(const std::string & ruta,Datos & datos)` | `ruta` のマニフェストを `datos` に読み込む。`modoJuego`、`dimension`、`camaraActivaId` がない場合はそれぞれ `true`、3D、-1 を使う。ファイルが存在しない場合、有効な JSON オブジェクトでない場合、または空でないプロジェクト名がない場合は `false` を返す。 |
| `inline bool leer(const std::string & ruta,std::string & proyecto,bool & modoJuego)` | マニフェストを読み込み、プロジェクト名とゲームモードのみを出力パラメーターで返す。`Datos` を受け取るバージョンと同じ場合に `false` を返す。 |
| `inline bool escribir(const std::string & ruta,const Datos & datos)` | マニフェスト（プロジェクト、ゲームモード、次元、アクティブカメラ、存在すればアイコン）をインデント付きの JSON として `ruta` に書き出す。プロジェクトが空の場合やファイルを書き込めない場合は `false` を返す。 |
| `inline bool escribir(const std::string & ruta,const std::string & proyecto,bool modoJuego)` | 指定したプロジェクトとゲームモード、その他のフィールドはデフォルトでマニフェストを書き出す。プロジェクトが空の場合や書き込めない場合は `false` を返す。 |

## [`Exportador/DescubrimientoScripts.h`](../../FunshiEngineGL/src/Exportador/DescubrimientoScripts.h)

### `struct ScriptDescubierto`

エクスポートのために検出されたプロジェクトのスクリプト。ソースの絶対パスと相対パス、クラス、言語（`cpp`、`java`、`kotlin` または `rust`）、コンパイルに使う CMake ターゲットの名前を持つ。

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string nombreTargetSeguro(const std::string & rutaRelativa,const std::string & clase)` | (相対パス, クラス) のペアに対して、有効で決定的な CMake ターゲット名を生成する。`funshi_script_` の後に、正規化したパスとクラスの FNV-1a ハッシュの 16 進数と、サニタイズしたファイル名が続く。 |
| `void extraerReferenciasBinarias(const std::string & rutaArchivo,std::vector<std::pair<std::string,std::string>> & salida)` | シーン（`.db`）またはプレハブのバイナリファイルを読み込み、スクリプトのバイナリマーカーを探してバージョン、長さ、印字可能文字、サポートされる拡張子を検証しながら、見つかった各 Script コンポーネントの (相対パス, クラス) のペアを `salida` に追加する。読み取り専用であり、ファイルを開けない場合や小さすぎる場合は何もしない。 |
| `std::vector<ScriptDescubierto> descubrirEnProyecto(const std::string & dirSrcProyecto,const std::string & dirBinariosEscenas)` | バイナリシーンとプレハブからの参照と、`Scripts/` 以下のソース（および `src` の他のフォルダで参照されているもの）を組み合わせて、プロジェクトのスクリプトを検出する。(パス, クラス) の組ごとに決定的なエントリを 1 つ返し、どのコンポーネントからも参照されていない場合はファイル名をクラスとして使う。プロジェクトフォルダが存在しない場合は空のリストを返す。 |
| `std::string generarBloqueCMakeScriptsCpp(const std::vector<ScriptDescubierto> & scripts,const std::string & engineSrcNorm,const std::string & dirSrcProyectoNorm,bool objetivoWindows)` | 検出された各 C++ スクリプトを、C++17、エンジンとプロジェクトのインクルードパス、定義 `FUNSHI_NOMBRE_CLASE` を指定して `scripts_bin_cpp/` に `MODULE` ライブラリとしてコンパイルする CMake ブロックと、集約ターゲット `funshi_scripts_export` を生成する。C++ スクリプトがない場合は空文字列を返す。 |

## [`Exportador/DescubrimientoScripts.cpp`](../../FunshiEngineGL/src/Exportador/DescubrimientoScripts.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string aMinusculas(std::string s)` | `s` の各 ASCII 文字を小文字にしたコピーを返す。 |
| `std::string lenguajePorExtension(const std::string & ext)` | 大文字と小文字を区別せずに、拡張子に応じてスクリプトの言語を返す。`.cpp`、`.cc`、`.cxx` には `"cpp"`、`"java"`、`.kt` には `"kotlin"`、`.rs` には `"rust"` を返し、サポートされたスクリプトでない場合は空文字列を返す。 |
| `std::string sanitizarIdentificador(const std::string & texto)` | 英数字と `_` 以外の各文字を `_` に置き換えてテキストを有効な識別子に変換し、空になった場合や数字で始まる場合は先頭に `_` を付ける。 |
| `std::string escaparCMake(std::string ruta)` | CMake で引用符内に書くためにパスを準備する。バックスラッシュを通常のスラッシュに変換し、`"` と `$` をバックスラッシュでエスケープする。 |
| `std::uint32_t fnv1a32(const std::string & texto)` | テキストの 32 ビット FNV-1a ハッシュを計算する。 |
| `bool esCadenaImprimible(const char * datos,std::size_t len)` | `datos` の `len` バイトが印字可能な文字（制御文字や DEL を含まない）であるかどうかを示す。 |
| `template<typename T> bool leerValor(const std::vector<char> & buf,std::size_t & pos,T & out)` | buffer の `pos` から `sizeof(T)` バイトを `out` にコピーし、`pos` を進める。十分なバイトが残っていない場合は `false` を返す。 |
| `void escanearArbolBinarios(const fs::path & raiz,const std::string & extensionEsperada,std::vector<std::pair<std::string,std::string>> & refs)` | `raiz` を再帰的に走査し、期待される拡張子を持つ各通常ファイルについて、`extraerReferenciasBinarias` で見つかったスクリプトの参照 (パス, クラス) を `refs` に追加する。`raiz` がディレクトリでない場合は何もしない。 |

## [`Exportador/EstadoExportacion.h`](../../FunshiEngineGL/src/Exportador/EstadoExportacion.h)

### `class EstadoExportacion`

エクスポートダイアログの状態。設定、エクスポート実行中、結果の各フェーズを経る。インターフェースが表示できるよう、進捗、現在の段階、ログの最後の行または最終メッセージ、結果（まだ結果なし、成功またはエラー）を保持する。

| 関数 | 説明 |
|---|---|
| `void iniciar()` | エクスポートを開始する。フェーズ `Exportando` に移行し、結果を結果なしの初期値に戻し、進捗を 0、段階を "Iniciando..." に設定し、メッセージを消去する。 |
| `void registrarProgreso(float progreso,const std::string & etapa)` | 進捗（0〜1）を記録し、空でなければ現在のステージも記録する。 |
| `void registrarLog(const std::string & mensaje)` | エクスポーターのログ行を表示用メッセージとして保存し、前のものを置き換える。 |
| `void finalizar(bool exito,const std::string & mensaje)` | 成功またはエラーで `Resultado` フェーズに移行する。成功の場合は進捗を 1 にして段階を「Completado」に、エラーの場合は段階を「Error」にし、メッセージが空でなければ保存する。 |
| `void reiniciar()` | 設定フェーズに戻り、進捗、ステージ、メッセージ、結果を破棄する。 |
| `Fase fase() const` | 現在のフェーズを返す。 |
| `Resultado resultado() const` | エクスポートの結果を返す。 |
| `bool exportando() const` | エクスポートが進行中かどうかを示す。 |
| `bool terminado() const` | エクスポートが終了し、結果フェーズにあるかどうかを示す。 |
| `bool hayMensaje() const` | 表示するメッセージがあるかどうかを示す。 |
| `const std::string & mensaje() const` | 現在のメッセージを返す。ログの最終行または最終メッセージである。 |
| `float progreso() const` | エクスポートの進捗を 0 から 1 で返す。 |
| `const std::string & etapa() const` | 進行中の段階のテキストを返す。 |

### `enum EstadoExportacion::Fase`

エクスポートダイアログのフェーズ：`Configuracion`（フォーム）、`Exportando`（実行中）、`Resultado`（完了、最終メッセージ付き）。

### `enum EstadoExportacion::Resultado`

エクスポートの結果：`Exito`、`Error`、またはまだ結果がないことを示す初期値。

## [`Exportador/ExportadorAndroid.h`](../../FunshiEngineGL/src/Exportador/ExportadorAndroid.h)

### `struct ConfigAndroidExportacion`

Android へのエクスポートオプション。パッケージ名、バージョンコードとバージョン名、最小 SDK とターゲット SDK、ABI、画面の向き、debug または release ビルド、APK または AAB、adb による任意のデバイスへのデプロイ、Gradle プロジェクトのみの生成、ランチャーアイコン、keystore による署名を持つ。

### `struct EntornoAndroid`

検出された Android ビルド環境のパス。SDK のルート、NDK のルート、Gradle の実行ファイルを持つ。

| 関数 | 説明 |
|---|---|
| `bool tieneSdk() const` | Android の SDK が検出されたかどうかを示す。 |
| `bool tieneNdk() const` | Android の NDK が検出されたかどうかを示す。 |
| `bool tieneGradle() const` | Gradle の実行ファイルが検出されたかどうかを示す。 |
| `bool listoParaCompilarApk() const` | APK をローカルでコンパイルするのに必要な SDK、NDK、Gradle が利用可能かどうかを示す。 |

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `EntornoAndroid detectarEntorno()` | Android 環境を検出する。SDK はエンジンの `Toolchains/android`、`ANDROID_SDK_ROOT` または `ANDROID_HOME`、ユーザーの `Android/Sdk` フォルダで、NDK は SDK 内または `ANDROID_NDK_HOME` か `ANDROID_NDK_ROOT` で、Gradle は `Toolchains/gradle` または `PATH` で探す。見つかったパスを返し、ないものは空にする。 |
| `bool validarPackageName(const std::string & pkg)` | パッケージ名がドットで区切られた 2 つ以上のセグメントを持ち、それぞれが有効な Java 識別子（文字または `_` で始まり、英数字または `_` のみを含む）であることを検証する。 |
| `std::string buscarApkGenerado(const std::string & directorioSalida,bool preferirDebug=true)` | Gradle プロジェクトの `app/build/outputs/apk` で生成された `.apk` を探す。`preferirDebug` に応じて debug または release のパスを先に試し、次にフォルダ内の任意の `.apk` を試す。そのパスを返すか空文字列を返す。 |
| `bool generarProyectoGradle(const std::string & nombreProyecto,const std::string & nombreApp,const std::string & directorioSalida,const std::string & raizEngine,const ConfigAndroidExportacion & cfg,const std::function<void (const std::string &)> & logFn,std::string & errorOut)` | `directorioSalida` に完全な Android プロジェクトを生成する。Gradle ファイル、プロパティ、任意の署名とアイコン、`AndroidManifest.xml`、`GameActivity` と WebView ブリッジを持つ `MainActivity.kt`、NDK の `CMakeLists.txt` を作成し、シーン、入力とパフォーマンスの設定、アセット、スクリプト、ゲームのマニフェスト、アセットインデックスをコピーする。パッケージが無効な場合やファイルを作成できない場合は、`errorOut` に理由を設定して `false` を返す。 |
| `bool exportar(const std::string & nombreProyecto,const std::string & nombreApp,const std::string & directorioSalida,const std::string & raizEngine,const ConfigAndroidExportacion & cfg,const std::string & rutaLog,const std::function<void (const std::string &)> & logFn,const std::function<void (float,const std::string &)> & progresoFn,std::string & errorOut)` | Android 向けにエクスポートする。Gradle プロジェクトを生成し、プロジェクトのみが要求されておらず、環境に SDK、NDK、Gradle があれば、対応する Gradle タスク（`assembleDebug`、`assembleRelease` または `bundleRelease`）を実行し、任意でデバイスに APK をインストールして起動する。コールバックで進捗を報告し、いずれかの手順が失敗した場合は `errorOut` に理由を設定して `false` を返す。 |

## [`Exportador/ExportadorAndroid.cpp`](../../FunshiEngineGL/src/Exportador/ExportadorAndroid.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string escaparRutaCMake(const std::string & ruta)` | CMake で使うために、バックスラッシュを通常のスラッシュに置き換えたパスを返す。 |
| `bool escribirArchivo(const fs::path & ruta,const std::string & contenido)` | 親フォルダを作成し、`contenido` をバイナリモードで `ruta` に書き込む。書き込みが正常に行われた場合は `true` を返す。 |
| `std::string rutaPaqueteJava(const std::string & pkg)` | Java のパッケージ名（`com.ejemplo.juego`）を、ドットを `/` に置き換えてフォルダパスに変換する。 |
| `std::string buscarNdkEnSdk(const fs::path & sdk)` | `<sdk>/ndk` 内でインストールされた NDK のバージョンを探し、アルファベット順で最後のもののパスを返す。ない場合は空文字列を返す。 |
| `std::string buscarGradleEnPath()` | 変数 `PATH` のフォルダで Gradle の実行ファイル（Windows では `gradle.bat`、`gradle.cmd` または `gradle.exe`、他のシステムでは `gradle`）を探し、そのパスを返す。見つからない場合は空文字列を返す。 |
| `std::string buscarGradleEnDir(const fs::path & raiz)` | `<raiz>/bin`、なければアルファベット順で最新のサブフォルダの `bin` で Gradle の実行ファイルを探す。そのパスを返すか空文字列を返す。 |
| `std::string buscarJdkEnDir(const fs::path & raiz)` | `raiz` またはその直接のサブフォルダのうち、JDK のフォルダ（`bin/javac` を含むもの）であるものを返す。見つからない場合は空文字列を返す。 |
| `std::string buscarJdkCompatibleGradle()` | Gradle と互換性のある JDK を探す。まずエンジンが `Toolchains/jdk` で管理しているものを、Windows 以外ではシステムの JDK 17 と 21 の一般的なパスを探す。JDK のフォルダを返すか空文字列を返す。 |
| `std::string orientacionManifest(const std::string & orientacion)` | 設定された向きを Android マニフェストの `screenOrientation` の値に変換する。`"portrait"`、`"sensor"` の場合は `"fullSensor"`、それ以外の場合は `"sensorLandscape"` である。 |

## [`Exportador/ExportarEscenas.h`](../../FunshiEngineGL/src/Exportador/ExportarEscenas.h)

### `struct ExportarEscenas::Resultado`

エクスポートへシーンをコピーした結果。コピーしたシーンの数と、初期シーンのアクティブカメラ（不明な場合は -1）を持つ。

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool copiar(const std::string & nombreProyecto,const std::string & carpetaScenes,const std::function<void (const std::string &)> & log,Resultado & out,std::string & error)` | プロジェクトの保存済みの各シーンを `<carpetaScenes>/<id>/` にコピーし（`Scene.db` と `SceneDir` フォルダ）、アクティブカメラを含むエクスポート済みのシーンインデックスを書き出す。未保存のシーンは警告を出してスキップする。初期シーンにファイルがない場合や、いずれかのコピーや書き込みに失敗した場合は、`error` に理由を設定して `false` を返す。 |

## [`Exportador/ExportarEscenas.cpp`](../../FunshiEngineGL/src/Exportador/ExportarEscenas.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::map<std::string,int> camarasDelProyecto(const std::string & nombreProyecto)` | 保存されたプロジェクトの設定から、各シーンのアクティブなカメラを識別子ごとに返す。開いているシーンについてはそのシーンのフィールドを使用する。 |

## [`Exportador/GameExporter.h`](../../FunshiEngineGL/src/Exportador/GameExporter.h)

### `class GameExporter`

スタンドアロンゲームのエクスポーター。プラットフォームに応じて CMake プロジェクト（永続キャッシュ付き）を生成し、エンジンのランタイム、ゲームとその C++ スクリプトをビルドし、実行ファイル、asset、シーン、依存関係、アイコン、署名、マニフェストを出力フォルダにパッケージ化する。Android の場合は `ExportadorAndroid` に委譲する。エンジンのスレッドプールまたは専用スレッドで実行され、コールバックで通知する。

| 関数 | 説明 |
|---|---|
| `static std::vector<Plataforma> plataformasDisponibles()` | 現在のシステムからエクスポートできるプラットフォームを返す。Windows では Windows と Android、それ以外では Linux、Windows（MinGW によるクロスコンパイル）、Android である。 |
| `static const char * etiquetaPlataforma(Plataforma plataforma)` | ダイアログのメニュー用に、ホストシステムに応じて Linux と Windows 向けにローカライズしたプラットフォームのラベルを返す。 |
| `explicit GameExporter(const Config & cfg)` | コンストラクタ。設定をコピーし、プロジェクト名とパスのどちらかが欠けている場合は、パスから名前を、または名前からパスを補完する。 |
| `~GameExporter()` | デストラクター。進行中のエクスポートの終了を待つ。独自のスレッドであれば join し、スレッドプールで実行中であれば条件変数で待機する。 |
| `void iniciar()` | エディターをブロックせずにバックグラウンドでエクスポートを起動する。前回のエクスポートの終了を待ち、状態をリセットして、スレッドプールが設定されていれば `runExportacion` をキューに入れ（受け付けられない場合はエラーで終了する）、そうでなければ専用スレッドで実行する。 |
| `bool haTerminado() const` | エクスポートが終了したかどうかを示す。エディターから状態を問い合わせるのに使われる。 |
| `std::string mensajeFinal() const` | エクスポートの最終メッセージを返す。終了するまでは空である。状態の mutex を取得する。 |
| `void setMotorHilos(MotorHilos * motor)` | エクスポートを実行するエンジンのスレッドプールを割り当てる。プールがない場合は独自のスレッドを使う。 |
| `static std::vector<std::string> directoriosDeDependencias(const std::string & buildDir,bool windows)` | ゲームの DLL を探すフォルダを返す。エンジンのコンパイルに使ったコンパイラのフォルダ、`PATH` のフォルダ、ビルドディレクトリのフォルダ、および Linux の一般的なライブラリのフォルダである。 |
| `static bool esDllDelSistema(const std::string & dll)` | DLL が Windows の一部（システムライブラリのリスト、`opengl32.dll`、`dbghelp.dll`、`api-ms-win-*` セット）であり、したがってコピーしないものかどうかを示す。大文字小文字を区別せずに比較する。 |
| `static std::string buscarDependencia(const std::vector<std::string> & directorios,const std::string & dll)` | 指定されたフォルダのうち DLL が存在する最初のパスを返す。見つからない場合は空文字列を返す。 |
| `static std::vector<std::pair<std::string,std::string>> cierreDeDependencias(const std::string & rutaEjecutable,const BuscadorDll & buscador)` | 実行ファイルの依存関係の閉包を計算する。PE のインポートを読み込み、見つかった各 DLL のインポートも再帰的に読み込むが、システムのものと重複するものは除外する。(DLL 名、元のパス) のペアを返し、見つからなかった場合のパスは空になる。 |
| `static std::string rutaLogExportacion()` | このエクスポートのトレースファイル（`Exportacion_<fechaUTC>.log`、すでに存在する場合は数値の接尾辞付き）のパスをエンジンのログフォルダに確保して返し、空のファイルとして作成する。どのフォルダも作成できない場合は空文字列を返す。 |
| `static std::string directorioBuildTemporal()` | システムの一時フォルダに一意のビルドディレクトリ `funshi_export_<fechaUTC>_<n>` を作成して返す。アトミックな作成によって確保する。 |
| `void runExportacion()` | あらゆる例外を捕捉しながら `runExportacionInterna` を実行し、例外が発生した場合はエラーメッセージでエクスポートを終了する。 |
| `void runExportacionInterna()` | エクスポートを実行する。トレースを作成し、アイコンと署名を検証する。Android では `ExportadorAndroid::exportar` に委譲する。デスクトップではスクリプトを検出し、ビルドキャッシュを準備し、CMake プロジェクトを生成し、ランタイムとゲームをコンパイルし、assets と依存関係をコピーして配布物をパッケージ化する。その間、進捗を報告し、結果を伴って `finalizar` を呼び出す。 |
| `bool generarProyectoCMake(const std::string & buildDir)` | Release のエンジンランタイム、Java、Web インターフェース、CEF のオプション、アイコン付きの実行ファイル、C++ スクリプトを含むテンプレートからゲームの `CMakeLists.txt` を `buildDir` に書き出し（変更された場合のみ）、Windows へクロスコンパイルする場合は MinGW のツールチェーンファイルも書き出す。エンジンのルートが見つからない場合や書き込めない場合は `false` を返す。 |
| `bool compilarEngineRuntime(const std::string & buildDir)` | CMake でプロジェクトを構成し（Ninja と ccache が利用可能でキャッシュが新しい場合はそれらを使い、クロスコンパイル時は MinGW のツールチェーンを使う）、ターゲット `funshi_engine` をコンパイルして、出力をトレースに送る。両方のプロセスが正常に終了した場合は `true` を返す。 |
| `bool compilarJuego(const std::string & buildDir)` | ゲーム実行ファイルのターゲットと、C++ スクリプトがある場合はターゲット `funshi_scripts_export` を、並列に出力をトレースに送りながらコンパイルする。コンパイルに失敗した場合は `false` を返す。 |
| `bool copiarAssetsYDependencias(const std::string & buildDir)` | ゲームに必要なものを出力フォルダにコピーする。シーン、`InputActions.json`、`Rendimiento.json`、プロジェクトのアセット（増分）、Canvas のテキスト用フォントとそのライセンス、ランタイムの依存関係、および Kotlin スクリプトを使う場合は Kotlin 標準ライブラリである。シーンまたはアセットのコピーに失敗した場合は `false` を返す。 |
| `bool copiarDependenciasRuntime(const std::string & buildDir)` | ゲームに必要なライブラリをコピーする。Windows では実行ファイルと C++ スクリプトの依存関係の閉包を `.exe` の隣に、Linux では固定の `.so` 一式を `lib/` にコピーする。見つからないものやコピーできないものをトレースに報告し、`true` を返す。 |
| `bool empaquetarScriptsPrecompilados(const std::string & buildDir)` | プリコンパイル済みの C++ スクリプトのバイナリを出力の `scripts_bin/cpp/` にコピーし、ランタイムのバージョンとプラットフォームを含むプリコンパイル済みスクリプトのマニフェストを書き出す。バイナリが欠けている場合や、コピーまたは書き込みに失敗した場合は `false` を返す。 |
| `bool empaquetarDistribucion(const std::string & buildDir)` | 実行ファイルを出力フォルダにコピーし（Linux では `strip` でシンボルを削除する）、プリコンパイル済みスクリプトをパッケージ化し、アイコンをコピーして Linux では `.desktop` ランチャーを生成し、有効であれば実行ファイルに署名して、初期シーンの次元とカメラを含む `JuegoExportado.json` を書き出す。必須の手順のいずれかが失敗した場合は `false` を返す。 |
| `std::string obtenerExtensionEjecutable() const` | ゲームの実行ファイルのファイル名を返す。プラットフォームが Windows の場合は `.exe` を付ける。 |
| `void log(const std::string & msg)` | エクスポートのメッセージを記録する。コールバック `onLog` に送り、標準出力に表示し、トレースファイルが存在すればそこに追記する。 |
| `void progreso(float p,const std::string & etapa)` | コールバック `onProgreso` が存在すれば、進捗と現在の段階を報告する。 |
| `void finalizar(bool ok,const std::string & msg)` | エクスポートを終了する。成功と最終メッセージ（トレースのパス付き）を保存し、エクスポートを終了済みとしてマークし、`onFinalizado` を呼び出し、エクスポートを進行中でないとマークして、条件変数で待機している側に通知する。 |

### `enum GameExporter::Plataforma`

エクスポート先のプラットフォーム：`Linux`、`Windows` または `Android`。

### `struct GameExporter::Config`

エクスポートの設定。プロジェクトのパスと名前、実行ファイルとエクスポートフォルダの名前、プラットフォーム、出力ディレクトリ、アイコン、署名、Android オプション、およびログ・進捗・完了のコールバックを持つ。

## [`Exportador/GameExporter.cpp`](../../FunshiEngineGL/src/Exportador/GameExporter.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool hostEsWindows()` | エンジンが Windows 向けにコンパイルされているかどうかを示す。Windows が実行先のホストシステムである。 |
| `std::string raizDelEngine()` | エクスポートプロジェクト用のエンジンソースのルートを、スラッシュを通常の向きにして返す。ビルド時に定義されたもの（`FUNSHI_ENGINE_SOURCE_DIR`）が `CMakeLists.txt` を含めばそれを、そうでなければ実行ファイルのフォルダーから上にたどって `RaizEngine::buscar` が見つけたものを返す。 |
| `bool proyectoUsaInterfazHtml(const std::string & nombreProyecto)` | プロジェクトのフォルダー `src` に `.html` または `.htm` ファイルが含まれているかどうか、すなわちゲームが HTML インターフェースを使うかどうかを示す。 |
| `void copiarRuntimeCef(const std::string & salida)` | エディターの実行ファイルの隣にある CEF ランタイムのファイル（ライブラリ、データ、リソースパック）と `locales` フォルダを出力フォルダにコピーする。 |
| `bool copiarArchivoIncremental(const fs::path & src,const fs::path & dst,std::error_code & ec)` | コピー先が存在しないか、サイズや更新日時が異なる場合にのみ `src` を `dst` にコピーし、フォルダを作成して元の日時を保持する。コピーに失敗した場合は `false` を返す。 |
| `bool esNombreExcluidoExport(const std::string & nombre,bool omitirScriptsDir)` | ファイルまたはフォルダをエクスポートから除外すべきかどうかを示す。空の名前、`.git`、`.svn`、`.DS_Store`、シミュレーションのフォルダ、`.tmp` と `.bak` のファイル、および `omitirScriptsDir` が `true` の場合は `Scripts` が対象である。 |
| `bool copiarArbolIncremental(const fs::path & raizSrc,const fs::path & raizDst,bool omitirScriptsDir,std::string & errorOut)` | 除外する名前（要求があれば最上位のみの `Scripts` フォルダ）をスキップしながら、ツリー `raizSrc` を `raizDst` に増分コピーする。コピー元がない場合やすべてのファイルがコピーされた場合は `true` を返し、コピーに失敗した場合は `errorOut` に理由を設定して `false` を返す。 |
| `bool escribirSiCambio(const fs::path & ruta,const std::string & contenido)` | 更新日時を変えないように、ファイルが存在しないか内容が異なる場合にのみ `contenido` を `ruta` に書き込む。書き込めない場合は `false` を返す。 |
| `bool existeHerramientaEnPath(const char * nombre)` | `PATH` のいずれかのフォルダに、その名前（Windows では `.exe` 付き）の実行ファイルが存在するかどうかを示す。 |
| `std::string flagParalelismoBuild()` | ハードウェアスレッド数（少なくとも 1）と同数のジョブで並列コンパイルするためのオプション `-j<n>` を返す。 |
| `std::string directorioBuildPersistente(GameExporter::Plataforma plataforma,bool usaHtml,bool habilitarCef,bool usaJava)` | `CacheExportacion` 内の永続的なビルドキャッシュのフォルダを返す。その名前はプラットフォームと、Web インターフェース、CEF、Java を使うかどうかを組み合わせたものである。 |
| `void reemplazarTodo(std::string & texto,const std::string & busqueda,const std::string & reemplazo)` | `texto` 内の `busqueda` のすべての出現を `reemplazo` に置き換える。`busqueda` が空の場合は何もしない。 |

## [`Exportador/IconoYFirmaExportacion.h`](../../FunshiEngineGL/src/Exportador/IconoYFirmaExportacion.h)

### `struct ConfigIconoExportacion`

エクスポートされたゲームのアイコン設定。`.png`、`.ico`、`.jpg` または `.bmp` 画像へのパス（アイコンを使わない場合は空）を持つ。Windows では `.exe` に埋め込まれ、Linux ではバイナリの隣に `.desktop` ランチャーとともにコピーされ、Android では `mipmap` リソースにインストールされる。

### `struct ConfigFirmaExportacion`

エクスポートされたゲームのデジタル署名の設定。Windows ではパスワード付きの PKCS#12 証明書と Authenticode 用のタイムスタンプサーバー、Linux では分離署名用の GPG 鍵、Android では release 署名用のパスワードとエイリアス付きの keystore を持つ。

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool validarIcono(const ConfigIconoExportacion & icono,bool esAndroid,std::string & errorOut)` | アイコンを検証する。空のパスは有効である。それ以外の場合、ファイルが存在し、Android では読み取り可能な PNG、デスクトップでは有効な `.ico` または読み取り可能な画像である必要がある。満たさない場合は理由を `errorOut` に入れて `false` を返す。 |
| `bool validarFirma(bool esWindows,bool esAndroid,const ConfigFirmaExportacion & firma,std::string & errorOut)` | 署名の設定が有効な場合はそれを検証する。Android では既存の keystore とエイリアスを要求し、Windows では既存の証明書を要求し、Linux では何も要求しない。何か欠けている場合は理由を `errorOut` に入れて `false` を返す。 |
| `bool esArchivoIcoValido(const std::string & ruta)` | ファイルが有効な Windows アイコンのヘッダー（予約 0、種類 1、少なくとも 1 つの画像）で始まるかどうかを示す。 |
| `bool generarArchivoIco(const std::string & rutaOrigen,const std::string & rutaDestinoIco,std::string & errorOut)` | 画像から 32 ビット BGRA の Windows 用 `.ico` を、256 × 256 を超えないようスケーリングして生成する。すでに有効な `.ico` であればファイルをコピーする。画像が存在しない場合、読み込めない場合、または結果を書き込めない場合は、`errorOut` に理由を設定して `false` を返す。 |
| `bool generarArchivoRcIcono(const std::string & nombreArchivoIco,const std::string & rutaRcDestino,std::string & errorOut)` | 指定したアイコンを実行ファイルにリンクする Windows のリソーススクリプト（`.rc`）を書き出す。ファイルを作成できない場合は `errorOut` に理由を設定して `false` を返す。 |
| `bool escribirLanzadorLinuxDesktop(const std::string & directorioSalida,const std::string & nombreApp,const std::string & nombreEjecutable,const std::string & nombreArchivoIcono,std::string & errorOut)` | 出力フォルダに、アプリケーション名、バイナリ、作業フォルダ、アイコンの絶対パスを含むランチャー `<ejecutable>.desktop` を書き出し、実行権限を与える。書き出せない場合は `errorOut` に理由を設定して `false` を返す。 |
| `bool instalarIconoAndroid(const std::string & rutaIconoPng,const std::string & directorioRes,std::string & errorOut)` | PNG アイコンを `ic_launcher.png` と `ic_launcher_round.png` として、`directorioRes` 内の各密度の `mipmap-*` フォルダーにコピーする。アイコンが存在しない場合やコピーに失敗した場合は `false` を返し、理由を `errorOut` に格納する。 |
| `bool firmarEjecutableWindows(const std::string & rutaExe,const ConfigFirmaExportacion & firma,const std::string & rutaLog,std::string & errorOut)` | 設定された証明書、パスワード、タイムスタンプを使い、Windows では `signtool`、その他のシステムでは `osslsigncode`（一時ファイルに署名した後で元のファイルを置き換える）で、Windows の実行ファイルに Authenticode 署名を行う。署名が無効な場合、ツールがない場合、またはプロセスが失敗した場合は、`errorOut` に理由を設定して `false` を返す。 |
| `bool firmarEjecutableLinux(const std::string & rutaExe,const ConfigFirmaExportacion & firma,const std::string & rutaLog,std::string & errorOut)` | Linux の実行ファイルに署名し、SHA-256 ダイジェストを含む `<exe>.sha256` と、設定されたキーまたはデフォルトのキーによる分離 GPG 署名を含む `<exe>.asc` を書き出す。実行ファイルや `gpg` がない場合、またはいずれかの手順が失敗した場合は、`errorOut` に理由を設定して `false` を返す。 |
| `bool calcularSha256Archivo(const std::string & rutaArchivo,std::string & hexOut,std::string & errorOut)` | ファイルを 8 KiB のブロック単位で読み込んで SHA-256 を計算し、小文字の 16 進数で `hexOut` に返す。ファイルを開けない場合は、`errorOut` に理由を設定して `false` を返す。 |

## [`Exportador/IconoYFirmaExportacion.cpp`](../../FunshiEngineGL/src/Exportador/IconoYFirmaExportacion.cpp)

### `class IconoYFirmaExportacion::(無名)::Sha256`

64 バイトのブロック単位でデータを処理し、ダイジェストを 16 進数で生成する SHA-256（FIPS 180-4）の実装。外部ツールなしで `.sha256` ファイルを生成するのに使用される。

| 関数 | 説明 |
|---|---|
| `void actualizar(const std::uint8_t * datos,std::size_t largo)` | 現在のブロックにバイトを追加し、64 バイトのブロックが満たされるたびに圧縮し、処理済みのビット総数を更新する。 |
| `std::string finalizarHex()` | ビット単位の全長で最終パディングを適用し、最後のブロックを圧縮して、256 ビットのダイジェストを小文字の 16 進数 64 文字で返す。 |
| `static std::uint32_t rotr(std::uint32_t x,std::uint32_t n)` | `x` を右に `n` ビット回転した値を返す。 |
| `void comprimir(const std::uint8_t * b)` | 64 バイトのブロックに SHA-256 の圧縮関数を適用する。ブロックを 64 ワードに拡張し、64 ラウンドを実行して、結果を状態に加算する。 |

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string extensionMinusculas(const std::string & ruta)` | パスの拡張子を、ドットを含む小文字で返す。 |
| `void escribirU16LE(std::vector<std::uint8_t> & out,std::uint16_t v)` | リトルエンディアンの 16 ビット整数をベクターに追加する。 |
| `void escribirU32LE(std::vector<std::uint8_t> & out,std::uint32_t v)` | リトルエンディアンの 32 ビット整数をベクターに追加する。 |
| `std::string buscarEnPath(const std::vector<std::string> & nombres)` | `PATH` のフォルダで、指定されたいずれかの名前に一致する最初のファイルを探し、そのパスを返す。見つからない場合は空文字列を返す。 |

## [`Exportador/ImportacionesPE.h`](../../FunshiEngineGL/src/Exportador/ImportacionesPE.h)

### `class ImportacionesPE`

Windows の PE 実行ファイルのインポートテーブルのリーダー。エクスポーターがゲームの隣にコピーできるよう、依存する DLL の名前を取得する。ファイルを読み取るだけで、プラットフォームに依存しない。

| 関数 | 説明 |
|---|---|
| `static std::vector<std::string> leer(const std::string & rutaEjecutable)` | ファイル全体を読み込み、インポートしている DLL の名前を重複なしでファイル内の順序で返す。読み込めない場合は空のリストを返す。 |
| `static std::vector<std::string> leer(const std::vector<unsigned char> & datos)` | PE32 または PE32+ 実行ファイルのバイト列（DOS ヘッダー、PE ヘッダー、オプションヘッダー、セクション、インポート記述子）を解釈し、インポートされた DLL の名前を重複なしで返す。有効な PE でない場合やインポートテーブルがない場合は空のリストを返す。 |

## [`Exportador/ImportacionesPE.cpp`](../../FunshiEngineGL/src/Exportador/ImportacionesPE.cpp)

### `struct (無名)::Seccion`

仮想アドレスをオフセットに変換するために使用される PE 実行ファイルのセクション。仮想アドレスと仮想サイズ、ファイル内の位置とサイズを持つ。

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::uint16_t leerU16(const std::vector<unsigned char> & datos,std::size_t offset,bool & ok)` | `offset` からリトルエンディアンの 16 ビット整数を読み込む。buffer の範囲外になる場合は `ok` を `false` にして 0 を返す。 |
| `std::uint32_t leerU32(const std::vector<unsigned char> & datos,std::size_t offset,bool & ok)` | `offset` からリトルエンディアンの 32 ビット整数を読み込む。buffer の範囲外になる場合は `ok` を `false` にして 0 を返す。 |
| `bool rvaAOficio(const std::vector<Seccion> & secciones,std::uint32_t rva,std::size_t & offset)` | 相対仮想アドレス（RVA）を、それを含むセクションを使ってファイル内オフセットに変換する。RVA がどのセクションにも含まれない場合やディスク上のデータの範囲外になる場合は `false` を返す。 |
| `std::string leerCadena(const std::vector<unsigned char> & datos,std::size_t offset)` | `offset` から始まる null 終端の ASCII 文字列、またはデータの末尾までの文字列を返す。 |

## [`Exportador/PrecondicionesExportacion.h`](../../FunshiEngineGL/src/Exportador/PrecondicionesExportacion.h)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool comprobar(const std::string & nombreProyecto,const std::string & rutaProyecto,std::string & error)` | エクスポートを開始できることを確認する。プロジェクト名があり、そのフォルダが存在する必要がある。条件を満たさない場合は `error` に理由を設定して `false` を返す。 |

## [`Exportador/RaizEngine.h`](../../FunshiEngineGL/src/Exportador/RaizEngine.h)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline bool esRaiz(const std::string & dir,const std::function<bool (const std::string &)> & existe)` | 受け取った関数 `existe` に基づき、ディレクトリがエンジンのソースのルートであるかどうか、すなわち `CMakeLists.txt` と `src/main.cpp` を含むかどうかを示す。 |
| `inline std::string buscar(const std::string & dirInicial,const std::function<bool (const std::string &)> & existe)` | `dirInicial` から親ディレクトリを最大 32 レベルさかのぼり、エンジンのルートを探す。そのパスを返し、見つからない場合は空文字列を返す。 |

## [`Exportador/RutasExportacion.h`](../../FunshiEngineGL/src/Exportador/RutasExportacion.h)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline bool esSoloEditor(const std::string & rutaRelativa)` | 相対パスがエディター専用でエクスポートすべきでないものかどうかを示す。`Memory/Interfaces/`、`Memory/ConfiguracionProyecto.json`、`Memory/imgui.ini` が該当する。 |
| `inline std::vector<std::pair<std::string,std::string>> rutasDatosProyecto(const std::string & nombreProyecto,const std::string & directorioSalida)` | エクスポートにコピーされるプロジェクトデータの（コピー元、コピー先）ペアを返す。プロジェクトフォルダを `<salida>/FunshiEngine-DATA/Proyects/<nombre>` へコピーする。 |
| `inline std::string directorioScriptsProyecto(const std::string & nombreProyecto)` | `EditorConfig::directorioScripts` に委譲して、プロジェクトのスクリプトソースのフォルダを返す。 |
| `inline std::string nombreProyectoDesdeRuta(const std::string & rutaProyecto)` | パスからプロジェクト名を返す。最後の区切り文字の後の最後の要素であり、区切り文字がない場合はパス全体である。 |
