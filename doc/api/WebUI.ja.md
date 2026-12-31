# API リファレンス — WebUI

[Español](WebUI.md) · [English](WebUI.en.md) · [Português](WebUI.pt.md) · [Русский](WebUI.ru.md) · [Deutsch](WebUI.de.md) · **日本語**

ゲームに埋め込まれた HTML インターフェースのサブシステム。`WebUIRuntime` は `IWebUIBackend`（CEF、Android の WebView、または null）にディスパッチし、`VistasWebUI` はシーンのビューのライフサイクルを管理し、`EstadoInterfaces` はページと状態および JSON の出力をやり取りする。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## [`WebUI/BackendAndroidWebView.h`](../../FunshiEngineGL/src/WebUI/BackendAndroidWebView.h)

### `class BackendAndroidWebView`

アクティビティとの JNI ブリッジを介して、システムの `android.webkit.WebView` 上に実装された Android 用の `IWebUIBackend`。WebView は OpenGL のテクスチャを使わずにネイティブのオーバーレイとして表示される。ビューごとに、パス、最後に渡した状態、JavaScript から受け取った出力、サイズを保持する。デスクトップでもシミュレートされたブリッジでコンパイルされる。

| 関数 | 説明 |
|---|---|
| `const char * nombre() const override` | バックエンドの名前 `android_webview` を返す。 |
| `int ejecutarSubproceso(int argc,char ** argv) override` | -1 を返す。Android の WebView はサブプロセスを再起動しない。 |
| `bool inicializar(int argc,char ** argv) override` | バックエンドを初期化済みとしてマークし、`true` を返す。 |
| `void bombear() override` | 何もしない。WebView のメッセージは Android のメインループが処理する。 |
| `bool cargar(VistaWebUI & vista,const std::string & rutaHtml,int ancho,int alto,std::string & error) override` | 内部ハンドル、HTML のパス、サイズで新しいビューを登録し、`VistaWebUI` を読み込み済みにする。パスが空の場合、またはサイズが正でない場合は、`error` に理由を設定して `false` を返す。 |
| `void redimensionar(VistaWebUI & vista,int ancho,int alto) override` | 保存されているビューのサイズと `VistaWebUI` のサイズを更新する。正でないサイズや不明なビューは無視する。 |
| `void actualizar(VistaWebUI & vista,float deltaTime) override` | 何もしない。 |
| `void establecerEstado(VistaWebUI & vista,const std::string & jsonEstado) override` | 状態の JSON を、ビューに渡した最後の状態として保存する。 |
| `std::string leerSalida(VistaWebUI & vista) override` | ビューについて JavaScript から受け取った出力を返して空にする。出力がない場合やビューが存在しない場合は空文字列を返す。 |
| `std::uint64_t render(VistaWebUI & vista) override` | ビューがすでに持つテクスチャの handle を、何もアップロードせずに返す。WebView はネイティブのオーバーレイとして描画される。 |
| `void ratonMover(VistaWebUI & vista,int x,int y) override` | 何もしない。入力はネイティブの WebView が受け取る。 |
| `void ratonBoton(VistaWebUI & vista,BotonRatonWebUI boton,bool abajo) override` | 何もしない。入力はネイティブの WebView が受け取る。 |
| `void ratonRueda(VistaWebUI & vista,float delta) override` | 何もしない。入力はネイティブの WebView が受け取る。 |
| `void tecla(VistaWebUI & vista,int codigo,bool abajo,bool repetir) override` | 何もしない。入力はネイティブの WebView が受け取る。 |
| `void foco(VistaWebUI & vista,bool activo) override` | 何もしない。 |
| `void descargar(VistaWebUI & vista) override` | ビューの内部状態を削除し、空の `VistaWebUI` にリセットする。 |
| `void apagar() override` | 登録されたすべてのビューを削除し、バックエンドを未初期化としてマークする。 |
| `void registrarSalidaDesdeJni(void * handleInterno,const std::string & json)` | JNI 経由で受け取った `FunshiUI.salida` の JSON を、その内部 handle を持つビューが存在すれば、そのビューの出力として保存する。 |

### `struct BackendAndroidWebView::EstadoVista`

Android の WebView のビューの内部状態。HTML のパス、最後に渡した JSON 状態、受け取った JSON 出力、サイズを持つ。

## [`WebUI/BackendCef.h`](../../FunshiEngineGL/src/WebUI/BackendCef.h)

### `class BackendCefWebUI`

オフスクリーンブラウザを使う CEF（Chromium Embedded Framework）上の `IWebUIBackend` の実装。各ビューは BGRA のフレームを受け取り、それを RGBA に変換してグラフィックスバックエンドのテクスチャにアップロードする。CEF のメッセージループはメインスレッドから駆動され、状態と出力は JavaScript を通じて `window.FunshiUI` とやり取りされ、CEF のヘッダーは pimpl の背後に隠される。

| 関数 | 説明 |
|---|---|
| `BackendCefWebUI()` | 内部状態を持たないバックエンドを作成する。 |
| `int ejecutarSubproceso(int argc,char ** argv) override` | プロセスの引数で `CefExecuteProcess` を実行する。このプロセスが CEF のサブプロセスであれば終了コードを、メインプロセスであれば -1 を返す。 |
| `bool inicializar(int argc,char ** argv) override` | オフスクリーンレンダリング、外部メッセージポンプ、サンドボックスなし、エラーのみのログ記録で、プロセスごとに一度 CEF を初期化する。すでに初期化済みか初期化できた場合は `true` を、`CefInitialize` が失敗した場合は `false` を返す。 |
| `void bombear() override` | CEF が初期化されていれば、`CefDoMessageLoopWork` で CEF のメッセージループのキューにある処理を実行する。 |
| `const char * nombre() const override` | バックエンドの名前 `cef` を返す。 |
| `bool cargar(VistaWebUI & vista,const std::string & rutaHtml,int ancho,int alto,std::string & error) override` | ビューの内部状態とクライアントを作成し、HTML の `file://` URL で毎秒 60 フレームのオフスクリーンブラウザを開き、ビューをテクスチャなしの読み込み済み状態にする。CEF が初期化されていない場合、パスが空の場合、またはブラウザを作成できなかった場合は、`error` に理由を設定して `false` を返す。 |
| `void redimensionar(VistaWebUI & vista,int ancho,int alto) override` | 内部のサイズ（最小 1）とビューのサイズを更新し、サイズが変わったことをブラウザーに通知する。 |
| `void actualizar(VistaWebUI & vista,float deltaTime) override` | シリアライズした `FunshiUI.salida` を番兵プレフィックス付きでコンソールに書き込む JavaScript をメインフレームで実行し、クライアントがそれをビューの出力として取得できるようにする。 |
| `void establecerEstado(VistaWebUI & vista,const std::string & jsonEstado) override` | 関数が存在すれば、受け取った JSON でページ上の `FunshiUI.actualizar(estado)` を実行する。空の状態やブラウザのないビューは無視する。 |
| `std::string leerSalida(VistaWebUI & vista) override` | ページから最後に取得した出力を返す。ビューがこのバックエンドのものでない場合は空文字列を返す。 |
| `std::uint64_t render(VistaWebUI & vista) override` | 描画済みのフレームがあれば BGRA から RGBA に変換し、アクティブなグラフィックスバックエンド上で 2D テクスチャを作成または更新して、ビューのテクスチャと ImGui のディスクリプタを更新する。テクスチャの handle を返し、まだない場合は 0 を返す。 |
| `void ratonMover(VistaWebUI & vista,int x,int y) override` | マウス位置を保存し、ブラウザーに移動イベントを送る。 |
| `void ratonBoton(VistaWebUI & vista,BotonRatonWebUI boton,bool abajo) override` | 最後のマウス位置での、指定したボタンの押下または解放をブラウザーに送る。 |
| `void ratonRueda(VistaWebUI & vista,float delta) override` | 最後のマウス位置で、`delta` 1 単位あたり約 53 ピクセルの垂直ホイールスクロールをブラウザーに送る。 |
| `void tecla(VistaWebUI & vista,int codigo,bool abajo,bool repetir) override` | GLFW のキーを変換し、押されたときは `KEYDOWN`（印字可能文字の場合はさらに `CHAR`）を、離されたときは `KEYUP` を修飾キーなしでブラウザに送信する。変換のないキーは無視する。 |
| `void foco(VistaWebUI & vista,bool activo) override` | ビューのブラウザにフォーカスを与える、または取り除く。 |
| `void descargar(VistaWebUI & vista) override` | クライアントの関連付けを解除し、ブラウザを閉じ、グラフィックスバックエンドでテクスチャを破棄し、内部状態を解放して、ビューをリセットする。 |
| `void apagar() override` | 初期化されている場合は `CefShutdown` で CEF を終了する。 |
| `BackendCefImpl * vistaDe(const VistaWebUI & vista) const` | このバックエンド（`cef`）で作成されたビューであればその内部状態を返し、そうでなければ `nullptr` を返す。 |
| `~BackendCefWebUI()` | バックエンドの内部状態を解放する。 |

## [`WebUI/BackendCef.cpp`](../../FunshiEngineGL/src/WebUI/BackendCef.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool teclaDeGlfw(int codigo,int & windowsKey)` | GLFW のキーコードを CEF の `windows_key_code`（大文字の文字を含む印字可能な ASCII、Enter、Tab、Backspace、Escape、Delete、矢印、Home、End、PageUp、PageDown、F1〜F12、修飾キー）に変換する。キーに変換がない場合は `false` を返す。 |
| `std::string urlDeArchivo(const std::string & ruta)` | パスを通常のスラッシュを使う絶対パスに変換し、対応する `file://` URL を返す。POSIX と Windows の両方のパスで有効である。 |

## [`WebUI/BackendCefDetalle.h`](../../FunshiEngineGL/src/WebUI/BackendCefDetalle.h)

### `struct BackendCefImpl`

CEF のビューの内部状態。ブラウザとクライアント、サイズ、パス、読み込みが完了したかどうか、最後の BGRA フレームとその RGBA 変換のバッファおよびそれらの寸法と新フレームのフラグ、グラフィックスバックエンドのテクスチャ、ページの最後の出力、マウスの最後の位置を持つ。

### `class ClienteCef`

オフスクリーンレンダー、表示、読み込み、ライフサイクルの各ハンドラを実装するビューの CEF クライアント。描画された各フレームを `BackendCefImpl` にコピーし、コンソールからページの出力を取得し、作成されたブラウザと読み込みの完了を記録する。

| 関数 | 説明 |
|---|---|
| `explicit ClienteCef(BackendCefImpl * dueno)` | 所有するビューの内部状態に関連付けられたクライアントを作成する。 |
| `CefRefPtr<CefRenderHandler> GetRenderHandler() override` | このクライアントをレンダーハンドラとして返す。 |
| `CefRefPtr<CefDisplayHandler> GetDisplayHandler() override` | このクライアントを表示ハンドラとして返す。 |
| `CefRefPtr<CefLoadHandler> GetLoadHandler() override` | このクライアントを読み込みハンドラとして返す。 |
| `CefRefPtr<CefLifeSpanHandler> GetLifeSpanHandler() override` | このクライアントをライフサイクルハンドラとして返す。 |
| `void OnAfterCreated(CefRefPtr<CefBrowser> browser) override` | 作成されたばかりのブラウザをビューの状態に保存する。 |
| `void GetViewRect(CefRefPtr<CefBrowser>,CefRect & rect) override` | 保存されたサイズ（最小 1x1）でビューの矩形を CEF に通知する。 |
| `bool GetScreenInfo(CefRefPtr<CefBrowser>,CefScreenInfo & info) override` | スケール係数 1 とビューのサイズを持つ画面を CEF に通知し、`true` を返す。 |
| `void OnPaint(CefRefPtr<CefBrowser>,PaintElementType type,const RectList &,const void * buffer,int width,int height) override` | メインビューの BGRA buffer を、その寸法とともに内部状態のフレームにコピーし、新規かつ描画済みとしてマークする。それ以外の要素や無効な buffer は無視する。 |
| `bool OnConsoleMessage(CefRefPtr<CefBrowser>,cef_log_severity_t,const CefString & message,const CefString &,int) override` | コンソールメッセージが番兵プレフィックスで始まる場合、残りをビューの出力として保存する。メッセージを抑制するために `true` を返す（クライアントがビューを持たない場合は `false`）。 |
| `void OnLoadingStateChange(CefRefPtr<CefBrowser>,bool isLoading,bool,bool) override` | ブラウザの読み込みが終わったときに、ビューを読み込み済みとしてマークする。 |

### `class AppCef`

`CefExecuteProcess` と `CefInitialize` に渡される、独自のハンドラを持たない最小限の CEF アプリケーション。

| 関数 | 説明 |
|---|---|
| `AppCef() = default` | デフォルトコンストラクタ。 |

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string directorioEjecutable(char ** argv)` | `argv[0]` から求めた実行ファイルの正規化された絶対ディレクトリを返す。利用できない場合や例外が発生した場合は空文字列を返す。 |

## [`WebUI/BackendNull.h`](../../FunshiEngineGL/src/WebUI/BackendNull.h)

### `class BackendNullWebUI`

Web エンジンを持たず、操作が空の Web インターフェースバックエンド。`cargar` はビューをテクスチャなしの読み込み済み状態にし、`render` は 0 を返すため、CEF も GPU もなしでビューのサイクルが機能する。

| 関数 | 説明 |
|---|---|
| `const char * nombre() const override` | バックエンドの名前 `null` を返す。 |
| `int ejecutarSubproceso(int,char **) override` | -1 を返す。サブプロセスは存在しない。 |
| `bool inicializar(int,char **) override` | 何も起動せず、`true` を返す。 |
| `void bombear() override` | 何もしない。 |
| `void apagar() override` | 何もしない。 |
| `bool cargar(VistaWebUI & vista,const std::string & rutaHtml,int ancho,int alto,std::string & error) override` | ビューにパス、名前 `null`、サイズを設定し、テクスチャもハンドルもない状態で読み込み済みとしてマークし、エラーをクリアして `true` を返す。 |
| `void redimensionar(VistaWebUI & vista,int ancho,int alto) override` | ビューの幅と高さを更新する。 |
| `void actualizar(VistaWebUI &,float) override` | 何もしない。 |
| `void establecerEstado(VistaWebUI &,const std::string &) override` | 何もしない。 |
| `std::string leerSalida(VistaWebUI &) override` | 常に空文字列を返す。 |
| `std::uint64_t render(VistaWebUI &) override` | 常に 0 を返す（テクスチャなし）。 |
| `void ratonMover(VistaWebUI &,int,int) override` | 何もしない。 |
| `void ratonBoton(VistaWebUI &,BotonRatonWebUI,bool) override` | 何もしない。 |
| `void ratonRueda(VistaWebUI &,float) override` | 何もしない。 |
| `void tecla(VistaWebUI &,int,bool,bool) override` | 何もしない。 |
| `void foco(VistaWebUI &,bool) override` | 何もしない。 |
| `void descargar(VistaWebUI & vista) override` | ビューを空の `VistaWebUI` にリセットする。 |

## [`WebUI/ColocacionInterfaz.h`](../../FunshiEngineGL/src/WebUI/ColocacionInterfaz.h)

### `struct RectInterfaz`

コンテナ内で Web インターフェースが描画されるピクセル単位の矩形。左上隅、幅、高さを持つ。

| 関数 | 説明 |
|---|---|
| `bool contiene(float px,float py) const` | 点が矩形の内側にある場合は `true` を返す。左と上の境界は含み、右と下の境界は含まない。 |

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void fraccionAncla(AnclaInterfaz ancla,float & fx,float & fy)` | アンカーの列と行に応じて、アンカーの割合（0 は左または上、0.5 は中央、1 は右または下）を `fx` と `fy` に書き込む。範囲外の値は中央として扱う。 |
| `RectInterfaz calcular(AnclaInterfaz ancla,float desplazamientoX,float desplazamientoY,float anchoVista,float altoVista,float anchoContenedor,float altoContenedor)` | コンテナ内のビューの矩形を返す。空き領域にアンカーの割合を掛け、ピクセル単位のオフセットを加えたものである。 |

## [`WebUI/EstadoInterfaces.h`](../../FunshiEngineGL/src/WebUI/EstadoInterfaces.h)

### `class EstadoInterfaces`

シーンの Web インターフェースの実行時状態。各 `InterfaceComponent` について、エンジンがページに渡す JSON ツリー（`FunshiUI.actualizar`）とページが返す JSON ツリー（`FunshiUI.salida`）を保持し、JSON Pointer 形式のパスでアクセスできる。`GameScene` が作成し、シーンと `VistasWebUI` が使用する。

| 関数 | 説明 |
|---|---|
| `EstadoInterfaces()` | インターフェースが登録されていない内部状態を作成する。 |
| `~EstadoInterfaces()` | デフォルトのデストラクター。すべてのインターフェースの状態を解放する。 |
| `EstadoInterfaces(const EstadoInterfaces &) = delete` | 削除されたコピーコンストラクタ。`EstadoInterfaces` はコピーできない。 |
| `EstadoInterfaces & operator =(const EstadoInterfaces &) = delete` | 削除されたコピー代入演算子。`EstadoInterfaces` はコピーできない。 |
| `bool establecerEstado(InterfaceComponent * interfaz,const std::string & json)` | インターフェースの状態ツリーを受け取った JSON で置き換え、送信対象としてマークする。インターフェースが null の場合やテキストが有効な JSON でない場合は `false` を返す。 |
| `bool establecerValor(InterfaceComponent * interfaz,const std::string & ruta,const std::string & valorJson)` | インターフェースの状態の正規化されたパスに JSON リテラルを割り当て、中間のオブジェクトを作成して、送信対象としてマークする。インターフェースが null の場合、リテラルが無効な場合、またはパスを解決できない場合は `false` を返す。 |
| `const std::string * estadoPendiente(const InterfaceComponent * interfaz)` | 前回の送信以降にインターフェースの状態が変わっていれば、それをシリアライズしてテキストへのポインターを返す。ポインターは次の変更まで有効である。変更がない場合やインターフェースが登録されていない場合は `nullptr` を返す。 |
| `void marcarEnviado(const InterfaceComponent * interfaz)` | インターフェースの状態をページに送信済みとしてマークする。 |
| `void definirSalida(InterfaceComponent * interfaz,const std::string & json)` | インターフェースの出力ツリーを受け取った JSON で置き換える。null のインターフェースや無効なテキストは無視する。 |
| `const char * valor(InterfaceComponent * interfaz,const std::string & ruta)` | インターフェースの出力内のパスの値を JSON にシリアライズして返す。この値は次の読み取りまたは変更まで有効である。インターフェースまたはパスが存在しない場合は `nullptr` を返す。 |
| `void olvidar(const InterfaceComponent * interfaz)` | インターフェースの状態と出力を破棄する。 |
| `void vaciar()` | すべてのインターフェースの状態と出力を破棄する。 |
| `static std::string normalizarRuta(const std::string & ruta)` | 先頭のスラッシュがなければ付加したパスを返す。空のパスは空のまま（ルート）である。 |

## [`WebUI/EstadoInterfaces.cpp`](../../FunshiEngineGL/src/WebUI/EstadoInterfaces.cpp)

### `struct EstadoInterfaces::Impl`

`EstadoInterfaces` の内部状態。各 `InterfaceComponent` からその状態と出力のエントリへのマップを持つ。

### `struct EstadoInterfaces::Impl::Entrada`

インターフェースのデータ。状態と出力の JSON ツリー、未送信の状態があるかどうか、状態と最後に読み取った値がシリアライズされる文字列を持つ。

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool esIndice(const std::string & token)` | トークンが空でなく、数字のみを含む場合は `true` を返す。 |
| `std::vector<std::string> separarRuta(const std::string & ruta)` | JSON Pointer 形式のパスを `/` で区切られたトークンに分割する。先頭のスラッシュは無視し、途中の空トークンは保持する。空のパスは空トークン 1 つを生成する。 |
| `bool fijarEnRuta(json & raiz,const std::string & ruta,json valor)` | `raiz` 内のパスに `valor` を割り当て、欠けている中間オブジェクトを作成する（空のパスはルートを置き換える）。パスがスカラーや範囲外の配列インデックスを通る場合は `false` を返す。 |
| `const json * leerEnRuta(const json & raiz,const std::string & ruta)` | オブジェクトのキーと配列のインデックスをたどって、パスに対応する JSON ノード（`""` または `/` の場合はルート）へのポインターを返す。パスが存在しない場合は `nullptr` を返す。 |

## [`WebUI/IWebUIBackend.h`](../../FunshiEngineGL/src/WebUI/IWebUIBackend.h)

### `enum BotonRatonWebUI`

エンジンの用語でのマウスボタンで、各バックエンドが自身の Web エンジンのボタンに変換する：`Izquierdo`、`Derecho` または `Medio`。

### `class IWebUIBackend`

HTML、CSS、JavaScript のインターフェースを実行する埋め込み Web エンジンのインターフェース。グローバルなサブプロセス、起動、メッセージの駆動、終了と、ビューごとの読み込み、サイズ、進行、JSON の状態と出力のやり取り、テクスチャへのレンダー、入力、アンロードを扱う。各ビューの状態は `VistaWebUI` で受け渡される。`BackendCefWebUI`、`BackendAndroidWebView`、`BackendNullWebUI` が実装する。

| 関数 | 説明 |
|---|---|
| `virtual ~IWebUIBackend() = default` | デフォルトの仮想デストラクター。 |
| `virtual const char * nombre() const = 0` | バックエンドの短く安定した名前（例えば `null` や `cef`）を返す。 |
| `virtual int ejecutarSubproceso(int argc,char ** argv) = 0` | プロセスが Web エンジンのサブプロセスとして再起動された場合は、その役割を実行する。そうであれば終了コード（0 以上）を、エンジンの起動を続けるべき場合は -1 を返す。`main` の冒頭で呼び出される。 |
| `virtual bool inicializar(int argc,char ** argv) = 0` | グラフィックスコンテキストの準備ができた状態で、プロセスごとに一度グローバルな Web エンジンを起動する。起動できなかった場合は `false` を返す。 |
| `virtual void bombear() = 0` | Web エンジンのメッセージループを処理する。メインスレッドでフレームごとに 1 回呼び出される。 |
| `virtual bool cargar(VistaWebUI & vista,const std::string & rutaHtml,int ancho,int alto,std::string & error) = 0` | ビューを作成し、HTML を読み込み、描画領域を確保する。成功するとビューは読み込み済みになる。できなかった場合は、`error` に理由を設定して `false` を返す。 |
| `virtual void redimensionar(VistaWebUI & vista,int ancho,int alto) = 0` | ビューの領域を変更する。 |
| `virtual void actualizar(VistaWebUI & vista,float deltaTime) = 0` | ビューを 1 フレーム進める。`deltaTime` は秒単位である。 |
| `virtual void establecerEstado(VistaWebUI & vista,const std::string & jsonEstado) = 0` | エンジンが準備した状態の JSON をページに渡す（`FunshiUI.actualizar(estado)`）。 |
| `virtual std::string leerSalida(VistaWebUI & vista) = 0` | ページの現在の出力（`FunshiUI.salida`）を JSON テキストとして返す。ない場合は空文字列を返す。 |
| `virtual std::uint64_t render(VistaWebUI & vista) = 0` | 現在のフレームをビューのテクスチャにアップロードし、`textura` と `handleImGui` を更新して handle を返す（まだフレームがない場合は 0）。 |
| `virtual void ratonMover(VistaWebUI & vista,int x,int y) = 0` | ローカル座標でのマウスの移動をビューに送る。 |
| `virtual void ratonBoton(VistaWebUI & vista,BotonRatonWebUI boton,bool abajo) = 0` | マウスボタンの押下（`abajo`）または解放をビューに送る。 |
| `virtual void ratonRueda(VistaWebUI & vista,float delta) = 0` | マウスホイールのスクロールをビューに送る。 |
| `virtual void tecla(VistaWebUI & vista,int codigo,bool abajo,bool repetir) = 0` | GLFW のコードによるキーを、押下または解放、および自動リピートの指示とともにビューに送信する。 |
| `virtual void foco(VistaWebUI & vista,bool activo) = 0` | フォーカスを得たか失ったかをビューに通知する。 |
| `virtual void descargar(VistaWebUI & vista) = 0` | バックエンドでビューとその状態を解放し、`VistaWebUI` を無効にする。 |
| `virtual void apagar() = 0` | グローバルな Web エンジンを終了する。すべてのビューをアンロードした後に呼び出す必要がある。 |

## [`WebUI/VistaWebUI.h`](../../FunshiEngineGL/src/WebUI/VistaWebUI.h)

### `struct VistaWebUI`

バックエンドがマウントした Web インターフェースで、エンジンが保持し呼び出しのたびにバックエンドに返す。HTML のパス、バックエンド名、不透明なハンドル、テクスチャのハンドルと ImGui 用の記述子、領域のサイズ、読み込み済みかどうか、最後のエラー、ホットリロード用の HTML の更新スタンプを持つ。

| 関数 | 説明 |
|---|---|
| `bool valida() const` | ビューのロードが完了した場合は `true` を返す。 |

## [`WebUI/VistasWebUI.h`](../../FunshiEngineGL/src/WebUI/VistasWebUI.h)

### `class VistasWebUI`

シーンの生存している Web ビューの集合で、アクティブな `InterfaceComponent` ごとに 1 つある。`WebUIRuntime` を通じてそのライフサイクルを管理する。読み込み、パスまたはディスク上のファイルの変更時の再読み込み、サイズの調整、フレームごとの進行とレンダー、`EstadoInterfaces` との状態のやり取り、消えたインターフェースのアンロードを行う。

| 関数 | 説明 |
|---|---|
| `void sincronizar(const std::vector<InterfaceComponent * > & interfaces,int anchoContenedor,int altoContenedor,float deltaTime,EstadoInterfaces * estado=nullptr)` | アクティブな各インターフェースについて、ビューをロードし、パスまたは HTML の日付が変わっていれば再ロードし、あるいはサイズを変更する。次にビューを進め、未送信の状態を渡し、その出力を `estado`（null でなければ）に保存してレンダリングする。最後に、リストにないインターフェースのビューをアンロードし、その状態を破棄する。 |
| `const VistaWebUI * buscar(const InterfaceComponent * interfaz) const` | インターフェースの生存しているビューを返す。ない場合は `nullptr` を返す。 |
| `VistaWebUI * buscar(const InterfaceComponent * interfaz)` | インターフェースの生存しているビューを書き込みアクセス付きで返す。ない場合は `nullptr` を返す。ビューは作成しない。 |
| `void vaciar()` | すべてのビューをアンロードし、集合を空にする。 |

## [`WebUI/VistasWebUI.cpp`](../../FunshiEngineGL/src/WebUI/VistasWebUI.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void medidasDe(const InterfaceComponent * interfaz,int anchoContenedor,int altoContenedor,int & ancho,int & alto)` | インターフェースのビューの領域を計算する。自動サイズを使う場合はコンテナ全体、そうでなければコンポーネントの固定サイズである。 |
| `SelloEscrituraWebUI selloDe(const std::string & rutaHtml)` | HTML の最終更新日時をナノ秒で返す。パスが空の場合やファイルを読めない場合は `std::nullopt` を返す。 |
| `void sellar(VistaWebUI & vista)` | ビューにその HTML の現在の更新スタンプを保存する。 |

## [`WebUI/WebUIRuntime.h`](../../FunshiEngineGL/src/WebUI/WebUIRuntime.h)

### `class WebUIRuntime`

Web インターフェースサブシステムへの唯一の静的アクセスポイント。バックエンドのレジストリを保持し、アクティブなものを選び、ビューのすべての操作をそこにディスパッチする。実際のバックエンドがない場合、または選んだものが起動しない場合は `BackendNullWebUI` を使用する。

| 関数 | 説明 |
|---|---|
| `static bool soporteBackendReal()` | null 以外のバックエンドが登録されていれば `true` を返す。 |
| `static const char * nombreBackendActivo()` | アクティブなバックエンドの名前を返す。 |
| `static bool seleccionarBackend(const std::string & nombre)` | その名前のバックエンドをアクティブとして選択する。登録されていない場合は `false` を返し、現在のものを維持する。 |
| `static IWebUIBackend & backendActivo()` | アクティブなバックエンドを返す。選択されたものが登録されていない場合は null バックエンドを返す。 |
| `static int ejecutarSubproceso(int argc,char ** argv)` | 登録された各バックエンドに、このプロセスがそのサブプロセスかどうかを問い合わせ、最初にそれを実行したものの終了コードを返す。どれも該当しない場合は -1 を返す。 |
| `static bool inicializar(int argc,char ** argv)` | アクティブなバックエンドを初期化する。起動せず、それが null バックエンドでない場合は null バックエンドを選択して初期化する。初期化済みのバックエンドが残ったかどうかを返す。 |
| `static void bombear()` | アクティブなバックエンドのメッセージループを駆動する。 |
| `static VistaWebUI cargar(const std::string & rutaHtml,int ancho,int alto,std::string & error)` | `VistaWebUI` を作成し、アクティブなバックエンドに指定サイズで HTML を読み込むよう要求して返す。失敗した場合、ビューは未読み込みのままとなり、理由は `error` に設定される。 |
| `static void redimensionar(VistaWebUI & vista,int ancho,int alto)` | ビューのサイズ変更をアクティブなバックエンドに転送する。 |
| `static void actualizar(VistaWebUI & vista,float deltaTime)` | ビューの進行をアクティブなバックエンドに転送する。 |
| `static void establecerEstado(VistaWebUI & vista,const std::string & jsonEstado)` | ビュー用の状態の JSON をアクティブなバックエンドに転送する。 |
| `static std::string leerSalida(VistaWebUI & vista)` | アクティブなバックエンドが読み取ったビューの JSON 出力を返す。 |
| `static std::uint64_t render(VistaWebUI & vista)` | ビューのレンダリングをアクティブなバックエンドに転送し、そのテクスチャの handle を返す。 |
| `static void ratonMover(VistaWebUI & vista,int x,int y)` | マウスの移動をアクティブなバックエンドに転送する。 |
| `static void ratonBoton(VistaWebUI & vista,int boton,bool abajo)` | ボタンのインデックス（1 右、2 中央、それ以外は左）を `BotonRatonWebUI` に変換し、アクティブなバックエンドに転送する。 |
| `static void ratonRueda(VistaWebUI & vista,float delta)` | ホイールのスクロールをアクティブなバックエンドに転送する。 |
| `static void tecla(VistaWebUI & vista,int codigo,bool abajo,bool repetir)` | キーをアクティブなバックエンドに転送する。 |
| `static void foco(VistaWebUI & vista,bool activo)` | フォーカスの変更をアクティブなバックエンドに転送する。 |
| `static void descargar(VistaWebUI & vista)` | ビューのアンロードをアクティブなバックエンドに転送する。 |
| `static void apagar()` | 登録されたすべてのバックエンドを終了する。 |

## [`WebUI/WebUIRuntime.cpp`](../../FunshiEngineGL/src/WebUI/WebUIRuntime.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::map<std::string,std::unique_ptr<IWebUIBackend>> & registro()` | 名前によるバックエンドの静的レジストリを返す。初回アクセス時にバックエンド `null` を挿入し、CEF 付きでコンパイルされた場合はバックエンド `cef` も挿入する。 |
| `std::string & backendSeleccionado()` | アクティブなバックエンドの名前への参照を返す。この名前は `null` 以外で最初に登録されたバックエンドで一度だけ初期化され、他にない場合は `null` である。 |
