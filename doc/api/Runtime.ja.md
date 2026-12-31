# API リファレンス — Runtime

[Español](Runtime.md) · [English](Runtime.en.md) · [Português](Runtime.pt.md) · [Русский](Runtime.ru.md) · [Deutsch](Runtime.de.md) · **日本語**

エディターのコードを含まない、エクスポートされたゲームのエントリポイントと実行コア。`NucleoRuntimeJuego`（シーンのロード、入力アクション、更新とレンダーのサイクル、一時停止、タッチ入力）、GLFW と ImGui を使うデスクトップの `main`、および APK の assets のディスクへの展開を含む GameActivity と EGL による Android での起動を含む。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## [`Runtime/Android/GestorAssetsAndroid.h`](../../FunshiEngineGL/src/Runtime/Android/GestorAssetsAndroid.h)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool sincronizarAssetsADisco(AAssetManager * manager,const std::string & internalDataPath,const std::string & versionBuild,std::string & directorioDatosOut)` | バージョンキー（ビルドバージョンと `funshi_build_id.txt`）が `.funshi_version` に保存されたものと異なる場合、APK から `assets/Data/` を `internalDataPath/Data/` に展開する。マニフェストに従ってコピーし、存在しない場合は固定のフォルダリストに従ってコピーし、新しいキーを書き込む。データディレクトリを `directorioDatosOut` で返し、マネージャーまたはパスが欠けている場合は `false` を返す。 |

## [`Runtime/Android/GestorAssetsAndroid.cpp`](../../FunshiEngineGL/src/Runtime/Android/GestorAssetsAndroid.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool copiarArchivoAsset(AAssetManager * manager,const std::string & rutaAsset,const fs::path & destino)` | APK のアセットを 64 KiB ずつファイル `destino` にコピーし、親フォルダを作成してファイルを切り詰める。アセットが存在しない場合や、ファイルを開けないか書き込めない場合は `false` を返す。 |
| `void copiarDirectorioAsset(AAssetManager * manager,const std::string & dirAsset,const fs::path & dirDestino)` | 指定したアセットディレクトリ内で `AAssetManager` が列挙するすべてのファイルを、サブディレクトリには降りずに `dirDestino` にコピーする。 |
| `bool copiarDesdeManifiesto(AAssetManager * manager,const fs::path & destino,int & copiadosOut)` | APK から `Data/funshi_manifest.txt` を読み込み、記載された各パス（`Data/` からの相対パス）を `destino` にコピーする。絶対パスや `..` を含むパスはスキップする。コピーした件数を `copiadosOut` に格納する。マニフェストが存在しない場合は `false` を返す。 |

## [`Runtime/Android/MainAndroid.cpp`](../../FunshiEngineGL/src/Runtime/Android/MainAndroid.cpp)

### `struct (無名)::EstadoAndroid`

Android アプリケーションの状態。EGL のディスプレイ、サーフェス、コンテキスト、サーフェスのサイズ、アクティビティと ImGui のフラグ、ImGui のプライマリタッチポインタ、`NucleoRuntimeJuego`、展開されたデータディレクトリを持つ。

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool iniciarEgl(EstadoAndroid & st,ANativeWindow * ventana)` | RGBA8 と 24 ビット深度の設定でネイティブウィンドウ上に EGL を初期化し、サーフェスと OpenGL ES 3 コンテキストを作成してカレントにし、サーフェスのサイズを読み取る。いずれかの段階で失敗した場合は `false` を返す。 |
| `void iniciarImGuiAndroid(EstadoAndroid & st)` | ini ファイルやログなしで、サーフェスのサイズとダークスタイルを使って ImGui コンテキストを作成し、`#version 300 es` で OpenGL3 バックエンドを初期化する。すでにアクティブな場合は何もしない。 |
| `void apagarImGuiAndroid(EstadoAndroid & st)` | ImGui の OpenGL3 バックエンドを終了し、アクティブであればそのコンテキストを破棄する。 |
| `void apagarEgl(EstadoAndroid & st)` | ImGui を終了し、現在のコンテキストを解放し、EGL のコンテキストとサーフェスを破棄し、ディスプレイを終了し、ハンドルを null 値にする。 |
| `void actualizarMargenesSeguros(android_app * app,EstadoAndroid & st)` | `GameActivity` から画面の切り欠きとシステムバーのインセットを読み取り、UI のセーフマージンをコアに渡す。左右には大きい方の水平マージンを使用する。 |
| `void manejarComando(android_app * app,int32_t cmd)` | アプリのライフサイクルコマンドを処理する。ウィンドウの作成時に EGL、レンダーバックエンド、ImGui、コアを初期化し、破棄時に EGL を終了し、一時停止と再開時にはコアの `pausar` と `reanudar` を呼び出す。 |
| `void procesarEntradaTactil(android_app * app,EstadoAndroid & st)` | `GameActivity` のモーションイベントを排出し、各ポインターを `AccionToque` に変換してコアに注入する。最初に押されたポインターは、離されるかキャンセルされるまで ImGui のマウスにも入力を与える。 |
| `JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM * vm,void *)` | ライブラリの JNI ロードポイント。`FUNSHI_JAVA` がある場合はアプリの JVM を `BackendJava` に渡す。`JNI_VERSION_1_6` を返す。 |
| `void android_main(android_app * app)` | Android アプリのエントリポイント。`FUNSHI_SAVE_DIR` を設定し、asset をディスクに同期し、アプリの破棄が要求されるまで、looper のイベント、タッチ入力、セーフマージン、ImGui を伴うコアのフレーム、EGL のバッファ交換を処理するループを実行する。終了時にコアと EGL を終了する。 |

## [`Runtime/NucleoRuntimeJuego.h`](../../FunshiEngineGL/src/Runtime/NucleoRuntimeJuego.h)

### `class NucleoRuntimeJuego`

プラットフォームに依存しない、エクスポートされたゲームの実行コア。`GameScene` を所有し、入力アクションとパフォーマンス設定を含めてデータディレクトリから読み込み、フレームごとに進行・描画し、モバイルのライフサイクルの一時停止を管理し、キーボードとタッチをシーンに注入する。Android の起動処理が使用する。

| 関数 | 説明 |
|---|---|
| `NucleoRuntimeJuego()` | デフォルトコンストラクタ。コアをシーンなし、未開始、一時停止なしの状態にする。 |
| `~NucleoRuntimeJuego()` | デストラクター。`apagar()` を呼び出してシミュレーションを停止し、スクリプトをアンロードし、シーンを解放する。 |
| `bool iniciar(const std::string & directorioDatos)` | スクリプトのホットリロードを無効にし、`GameScene` を作成し、`JuegoExportado.json` を読み込み、アセットのルートと次元を設定し、エクスポートされたカタログの初期シーン、入力アクションとそのプロファイル、パフォーマンス設定を読み込んで、シーンをゲームモードで開始した状態にする。`true` を返す（すでに開始済みの場合も同様）。 |
| `void pasoFrame(float deltaTime,int ancho,int alto)` | `deltaTime` でシーンのシミュレーションを進め、シーンの背景色でフレームバッファをクリアして描画する。開始されていない場合、一時停止中の場合、またはサイズが正でない場合は何もしない。 |
| `void pausar()` | シーンのシミュレーションを一時停止し、オーディオのマスター音量と音楽の音量を 0 にする。開始されていない場合やすでに一時停止中の場合は何もしない。 |
| `void reanudar()` | シーンのシミュレーションを再開し、マスター音量と音楽の音量を 1 に戻す。開始されていない場合や一時停止中でない場合は何もしない。 |
| `bool pausado() const` | コアが一時停止中かどうかを示す。 |
| `void fijarMargenesSegurosUI(float izquierda,float derecha,float arriba,float abajo)` | グラフィカルインターフェース用に、画面のセーフマージンをピクセル単位でシーンに渡す。 |
| `void inyectarTecla(int codigoGlfw,int accion)` | スクリプト用に、GLFW のコードとアクションを持つキーボードイベントをシーンに登録する。 |
| `void inyectarToque(int pointerId,AccionToque accion,float x,float y)` | タッチイベントを注入する。ポインター 0 はさらにマウスを動かし、スクリプトの左ボタンを押下または解放する。すべてのポインターは仮想入力 `TOUCH_POINTER_<id>`（押下または移動で 1、解放で 0）およびイベント `onToque` として公開される。 |
| `void inyectarTactilVirtual(const std::string & id,float valor)` | シーンのスクリプト入力において、`id` で識別される仮想タッチコントロールの値を設定する。 |
| `void apagar()` | シミュレーションの状態をクリアし、スクリプトをアンロードし、シーンを解放してから、スクリプトランタイムを終了する。開始されていない場合は何もしない。 |
| `bool cierreSolicitado() const` | スクリプトがゲームの終了を要求したかどうかを示す。 |
| `GameScene * escena()` | ゲームのシーンを返す。開始されていない場合は `nullptr` を返す。 |
| `const GameScene * escena() const` | ゲームのシーンを const ポインターとして返す。開始されていない場合は `nullptr` を返す。 |

### `enum NucleoRuntimeJuego::AccionToque`

タッチポインタのイベントの種類：`Presionar`、`Mover`、`Soltar` または `Cancelar`。

## [`Runtime/main_juego.cpp`](../../FunshiEngineGL/src/Runtime/main_juego.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `static std::string redirigirSalidaALog(char * argv0)` | エクスポートされたゲームの `stdout` と `stderr` を、`RutasLog::candidatas` のうち最初に書き込み可能なフォルダ内のファイル `JuegoExportado_<fecha UTC>.log` にリダイレクトし、選ばれたファイルのパスを返す。 |
| `static int EjecutarJuego(int argc,char * argv[])` | デスクトップ向けにエクスポートされたゲームを実行する。出力をログにリダイレクトし、`JuegoExportado.json` を読み、OpenGL 3.3 と ImGui を伴う GLFW ウィンドウを作成し、アイコンを適用し、初期シーン、入力アクション、パフォーマンス設定を読み込み、`Playing` 状態に入り、ウィンドウが閉じられるまで更新とレンダーのループを実行する。終了時にすべてのリソースを解放する。0 を返し、ウィンドウを作成できなかった場合は -1 を返す。 |
| `int WINAPI WinMain(HINSTANCE,HINSTANCE,LPSTR,int)` | コンソールなしの Windows のエントリポイント。UTF-16 のコマンドラインをアクティブなコードページの引数に変換し、`EjecutarJuego` を呼び出し、コピーを解放する。`EjecutarJuego` のコードを返す。 |
| `int main(int argc,char * argv[])` | Windows 以外でのエントリーポイント。`EjecutarJuego` に委譲し、その結果を返す。 |
