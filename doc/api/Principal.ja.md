# API リファレンス — Principal

[Español](Principal.md) · [English](Principal.en.md) · [Português](Principal.pt.md) · [Русский](Principal.ru.md) · [Deutsch](Principal.de.md) · **日本語**

ソースコードのルートにあるファイル。実行ファイルのエントリポイントと、エディターの起動、インターフェース設定、メインループ、終了の各フェーズ、および OpenGL コンテキストを持つ GLFW ウィンドウとフレームのグローバルな時計を含む。ウィンドウ、GUI、シーン、スクリプト、mod の秩序立った作成と破棄を統括する。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## [`EngineTime.h`](../../FunshiEngineGL/src/EngineTime.h)

### `struct RelojCuadros`

秒単位の時刻からフレームごとのクロックを計算する。選んだ時刻でテストできるようにシステムクロックから分離している。最後のフレームの時刻と FPS ウィンドウの開始時刻を `double` で保持して長時間のセッションでもデルタの分解能を保ち、デルタと FPS は `float` で渡す。

| 関数 | 説明 |
|---|---|
| `void iniciar(double ahora)` | `ahora` を最後のフレームと FPS ウィンドウの開始時刻とし、フレームカウンターと FPS を 0 にする。 |
| `void avanzar(double ahora)` | 1 フレーム進める。デルタは `ahora` から最後のフレームを引いた値で、FPS ウィンドウが 1 秒以上続いたら FPS をフレーム数÷その長さとして再計算し、ウィンドウを始め直す。 |
| `double restante(int fpsObjetivo,double ahora) const` | 最後のフレームから数えて長さ `1/fpsObjetivo` のフレームを完了するまでに、`ahora` の時点で残っている秒数を返す。既に過ぎていれば負の値になる。 |

### `class Time`

静的な状態を持つエンジンのグローバルクロック。フレーム間の時間を計測し、1 秒ごとに平均した FPS を計算し、スレッドをスリープさせてフレームレートを制限する。エディタとエクスポートされたゲームのメインループが使用する。状態は静的な `RelojCuadros` に保持される。

| 関数 | 説明 |
|---|---|
| `static void start()` | 現在時刻を直前のフレームと FPS 測定の基準として時計を初期化し、フレームカウンタと FPS を 0 にする。 |
| `static void update()` | `RelojCuadros::avanzar` を通じて現在時刻で時計を 1 フレーム進める。デルタは前のフレームからの経過時間で、FPS ウィンドウが 1 秒以上続いたら、フレーム数をその長さで割って FPS を再計算する。 |
| `static float getDeltaTime()` | ゼロ除算を避けるため最小値を 0.0001 として、最後のフレームの時間を秒単位で返す。 |
| `static float getFPS()` | 直近 1 秒間のウィンドウで計算した FPS を返す。 |
| `static void limitFPS(int targetFPS)` | `targetFPS` が正の場合、目標とするフレーム時間に達するまでの残り時間（0.5 ミリ秒の余裕を持たせる）だけ現在のスレッドをスリープさせ、その後 `update` を呼び出す。`targetFPS` が正でない場合は何もしない。 |

## [`EngineTime.cpp`](../../FunshiEngineGL/src/EngineTime.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `double tiempoActualSegundos()` | 現在時刻を秒単位で返す。Android では最初の呼び出しからの時間を `std::chrono::steady_clock` で測定し、その他のプラットフォームでは `glfwGetTime()` を返す。 |

## [`MainArranque.cpp`](../../FunshiEngineGL/src/MainArranque.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `static std::string redirigirSalidaALog(char * argv0)` | `stdout` と `stderr` を追記モードで開いたファイル `FunshiEngineGL_<fechaUTC>.log` にリダイレクトする。`RutasLog` の候補フォルダー（データルート、実行ファイルのフォルダー、一時フォルダー）を順に試し、なければ作成する。起動ヘッダーを書き込んでログのパスを返す。どこにも作成できなかった場合は空文字列を返す。 |
| `static void registrarExcepcionNoCapturada()` | `std::terminate` のハンドラ。処理中の例外（型、メッセージ、`RuntimeException` の場合はトレース）を取得し、`RegistroDiagnosticos` にクリティカルイベントとして一度だけ記録し、最後のログ行を失わないよう `std::cout` と `stdout` をフラッシュし、`stderr` に出力してから `std::abort` でプロセスを中止する。 |

## [`MainDetalle.h`](../../FunshiEngineGL/src/MainDetalle.h)

### `struct ArgumentosEditor`

ウィンドウ作成前のフェーズの引数と結果。コマンドラインで要求されたプロジェクト、開いた `.fnep` のパス、その解決時のエラー、ログファイルのパス、プロセスがエクスポートされたゲームとして起動するかどうかを持つ。

### `struct ContextoEditor`

エディタのフェーズ（`configurarGUI`、`ejecutarBucle`、`cerrarEditor`）間で共有されるコンテキスト。ウィンドウ、`GUIManager`、シーン、メニュー、ファイルパネル、入力、設定、プロジェクトマネージャ、現在のプロジェクト、読み込まれた mod、起動引数へのポインタと、FPS の上限、ImGui の OpenGL バックエンドが初期化されたかどうかを持つ。

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `int prepararArranque(int argc,char * argv[],ArgumentosEditor & a)` | 起動の第 1 段階。CEF ではサブプロセスの役割を実行するか Web エンジンを初期化し、キャッチされない例外のハンドラーをインストールし、メインスレッドを登録し、`--proyecto`、`--juego`、または `.fnep` のパスを解釈し、マニフェスト `JuegoExportado.json` を検出して、出力をログにリダイレクトする。プロセスをそこで終了すべき場合は 0 以上の終了コードを、起動を続ける場合は -1 を返す。 |
| `void configurarGUI(ContextoEditor & c)` | インターフェースの設定フェーズ。ImGui のコンテキストを作成し、フォントとスケールを読み込み、外観、言語、スケール、ウィンドウ、感度、音量、ショートカット、設定のリセット、移動されたファイルの各ハンドラーをエディターのイベントバスに登録し、ImGui の GLFW と OpenGL のバックエンドを初期化し、シーンパネルをプロジェクトマネージャーに接続して、開いているプロジェクトのシーンを読み込む。 |
| `void ejecutarBucle(ContextoEditor & c)` | ウィンドウが閉じられるまで続くエディターのメインループ。イベントとローカル制御チャネルを処理し、FPS を制限し、カメラの移動を適用し、オーケストレーターの状態をシーンに反映し、シーンと mod を更新し、開始メニューとエディターの間の遷移を管理し、ImGui でパネルとワークスペースを描画し、フレームをレンダリングして表示する。 |
| `int cerrarEditor(ContextoEditor & c)` | 終了フェーズ。プロジェクトを保存し、スクリプトをアンロードして JVM を停止し、mod をアンロードし、非同期の保存を待ってスレッドプールを停止し、入力、シーン、GUI を作成と逆の順序で破棄し、CEF、ImGui、グラフィックスバックエンドを停止し、GLFW を終了して、`std::_Exit(0)` でプロセスを終了する。 |

## [`Ventana.h`](../../FunshiEngineGL/src/Ventana.h)

### `class Ventana`

GLFW 上に実装されたエンジンのメインウィンドウ（Android ではグラフィックスバックエンドに委譲する）。OpenGL コンテキストを作成し、解像度、全画面、vsync を管理し、その状態の取得と復元を行う。コンストラクタで登録される唯一のインスタンスとしてアクセスされる。

| 関数 | 説明 |
|---|---|
| `Ventana()` | コンストラクタ。このインスタンスを `Ventana` のグローバルインスタンスとして登録する。 |
| `~Ventana()` | デストラクター。GLFW ウィンドウが存在すれば破棄し（Android 以外）、グローバルインスタンスがこのオブジェクトを指している場合は無効化する。 |
| `static Ventana & getInstance()` | `Ventana` のグローバルインスタンスへの参照を返す。インスタンスは事前に作成されている必要がある。 |
| `static Ventana * getInstanceOrNull()` | `Ventana` のグローバルインスタンスへのポインターを返す。存在しない場合は `nullptr` を返す。 |
| `GLFWwindow * getWindow()` | GLFW ウィンドウへのポインターを返す。まだ作成されていない場合は `nullptr` を返す。 |
| `int getWidth() const` | ウィンドウのフレームバッファの現在の幅をピクセル単位で返す。 |
| `int getHeight() const` | ウィンドウのフレームバッファの現在の高さをピクセル単位で返す。 |
| `bool setResolucion(int ancho,int alto)` | 解像度を `ancho` × `alto` に変更する。フルスクリーンではプライマリモニターをその解像度で再設定し、ウィンドウモードではウィンドウのサイズを変更する。解像度が 320 × 240 未満の場合は `false` を返す。 |
| `bool setPantallaCompleta(bool activo)` | プライマリモニターでフルスクリーンを有効または無効にする。有効にするときはウィンドウの位置とサイズを保存してモニターのビデオモードを使い、無効にするときはそれらを復元する。`true` を返す。 |
| `bool esPantallaCompleta() const` | ウィンドウが全画面表示かどうかを示す。 |
| `bool setVsync(bool activo)` | 垂直同期の設定を保存し、ウィンドウが存在すれば `glfwSwapInterval` で適用する。`true` を返す。 |
| `bool esVsync() const` | 垂直同期が有効かどうかを示す。 |
| `EstadoVentana capturarEstado() const` | 解像度、モード、vsync、およびウィンドウが存在する場合は最大化されているかどうかとウィンドウモードでの実際の位置とサイズを持つ、有効な `EstadoVentana` を返す。 |
| `void restaurarEstado(const EstadoVentana & estado)` | 有効な `EstadoVentana` を適用する。ウィンドウの位置とサイズを復元し（または最大化し）、異なる場合はフルスクリーンモードと解像度を変更し、vsync を適用する。無効な状態は無視する。 |
| `int initVentana(const std::string & titulo="FunshiEngineGL",bool cargarIconoEditor=true)` | GLFW を初期化し、OpenGL core コンテキストでウィンドウを作成する。4.3、次に 3.3、最後に MSAA なしの 3.3 を試す。コンテキストをアクティブにし、vsync と任意でエディターのアイコンを適用し、OpenGL 関数を読み込んでグラフィックス機能を記録する。成功した場合は 0、失敗した場合は -1 を返す。Android ではグラフィックスバックエンドの初期化のみを行う。 |
| `void redimension(int ventanaWidthEjeX,int ventanaHeightEjeY)` | 保存されている幅と高さ（全画面でない場合はウィンドウモードのサイズも）を更新し、グラフィックスバックエンドのビューポートを全体のサイズに設定する。 |

### `struct Ventana::EstadoVentana`

ウィンドウの状態のシリアライズ可能なスナップショット。解像度、ウィンドウモードでの位置とサイズ、全画面、最大化、vsync、有効性フラグを持つ。

## [`Ventana.cpp`](../../FunshiEngineGL/src/Ventana.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string directorioEjecutable()` | 末尾に区切り文字を付けた実行ファイルのフォルダを返す（Windows では `GetModuleFileNameA`、Linux では `/proc/self/exe` を使う）。特定できない場合は空文字列を返す。 |
| `std::string ubicarLogoVentana()` | エンジンのロゴファイルを、実行ファイルの隣、上位階層、および作業ディレクトリからの相対位置にある `Imagenes/` フォルダで探す。最初に存在するパスを返し、なければ空文字列を返す。 |
| `void aplicarIconoVentana(GLFWwindow * window)` | stb_image でエンジンのロゴを読み込み、GLFW ウィンドウのアイコンとして割り当てる。macOS の場合、またはロゴが見つからないかデコードできない場合は何もしない。 |

## [`main.cpp`](../../FunshiEngineGL/src/main.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `static int EjecutarMotor(int argc,char * argv[])` | エンジンのエントリポイント。`prepararArranque` を実行し、`Ventana`、`GUIManager`、`GameScene`、エディタの入力、プロジェクトマネージャを作成し、設定を読み込み、初期プロジェクトを解決し、mod を検出・読み込みし、保存された設定を適用する。その後 `configurarGUI`、`ejecutarBucle`、`cerrarEditor` を順に呼び出す。ウィンドウを作成できない場合は -1 を返す。 |
