# API リファレンス — Input

[Español](Input.md) · [English](Input.en.md) · [Português](Input.pt.md) · [Русский](Input.ru.md) · [Deutsch](Input.de.md) · **日本語**

エンジンの入力。GLFW 上のエディターの入力マネージャー（ショートカット、カメラのナビゲーションとオービット、カーソルのキャプチャ）と、GLFW に依存しないスクリプト用の入力モジュール（キーボード、マウス、ゲームパッド、タッチコントロールを記録する）からなる。組み合わせ可能な binding、プリセット、JSON による永続化を備えたゲームのセマンティックなアクションマップ（Input Actions）を含む。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## [`Input/Acciones/MapaAccionesJuego.h`](../../FunshiEngineGL/src/Input/Acciones/MapaAccionesJuego.h)

### `enum TipoAccionJuego`

ゲームアクションが生成する値の種類：`Digital`（アクティブまたは非アクティブ）、`Eje1D`（[-1, 1] の値）または `Eje2D`（2 成分のベクトル）。

### `enum DispositivoEntrada`

入力バインディングの物理的な発生元：`Teclado`、`MouseBoton`、`MouseEje`、`GamepadBoton`、`GamepadEje` または `TactilVirtual`。

### `struct BindingEntrada`

アクションと物理入力の関連付け。デバイス、入力のコード（例：`SPACE`、`MOUSE_LEFT`、`LEFT_X`）、符号付きスケール、成分（2D 軸で 0 = X、1 = Y）、デッドゾーンを持つ。

| 関数 | 説明 |
|---|---|
| `bool operator ==(const BindingEntrada & otro) const` | 2 つのバインディングを比較する。デバイス、コード、成分が一致し、スケールとデッドゾーンの差が 1e-4 未満の場合に等しいとする。 |

### `struct AccionJuego`

意味的なゲームアクション。名前、種類（`TipoAccionJuego`）、それを起動するバインディングのリストを持つ。

### `struct ValorAccionEvaluada`

あるフレームでアクションを評価した結果。`activa` フラグと値 `x`、`y` を持つ。

### `class MapaAccionesJuego`

GLFW と OpenGL に依存しないゲームアクションマップ。バインディング付きのアクション、リセット用のベースコピー、定義済みプリセット（`fps`、`platformer2d`、`topdown`）を保持し、プロジェクトごとの JSON（`InputActions.json`）とユーザープロファイルへの永続化を行う。汎用の入力ソースからバインディングの値を組み合わせて各アクションを評価する。`InputScripts` が使用する。

| 関数 | 説明 |
|---|---|
| `const std::vector<AccionJuego> & acciones() const` | 定義されたアクションのリストを返す。 |
| `bool vacio() const` | アクションが定義されていない場合は `true` を返す。 |
| `void limpiar()` | 現在のすべてのアクションとベースのコピーを削除する。 |
| `AccionJuego * buscar(const std::string & nombre)` | その名前のアクションへの変更可能なポインタを返す。存在しない場合は `nullptr` を返す。 |
| `const AccionJuego * buscar(const std::string & nombre) const` | その名前のアクションへの const ポインタを返す。存在しない場合は `nullptr` を返す。 |
| `bool definirAccion(const std::string & nombre,TipoAccionJuego tipo)` | 指定した名前と種類でアクションを作成する。すでに存在する場合は種類を変更する。名前が空の場合は `false` を返す。 |
| `bool eliminarAccion(const std::string & nombre)` | その名前のアクションを削除する。存在しなかった場合は `false` を返す。 |
| `bool agregarBinding(const std::string & nombre,const BindingEntrada & binding)` | アクションにバインディングを追加する。アクションが存在しない場合は `Digital` として作成する。同じバインディングがすでにある場合は重複させない。名前またはコードが空の場合は `false` を返す。 |
| `bool eliminarBinding(const std::string & nombre,std::size_t indice)` | アクションの位置 `indice` にあるバインディングを削除する。アクションが存在しない場合やインデックスが範囲外の場合は `false` を返す。 |
| `bool eliminarBindingPorCodigo(const std::string & nombre,DispositivoEntrada disp,const std::string & codigo)` | 指定したデバイスとコードを持つすべてのバインディングをアクションから削除する。アクションが存在しない場合や該当するものがなかった場合は `false` を返す。 |
| `bool reemplazarBindings(const std::string & nombre,const BindingEntrada & binding)` | アクションのすべてのバインディングを指定したバインディングで置き換える。アクションが存在しない場合は `Digital` として作成する。名前またはコードが空の場合は `false` を返す。 |
| `void fijarComoBase()` | 現在のアクションを `restablecer` のためのベース設定としてコピーする。 |
| `bool restablecer()` | ベースのコピーからアクションを復元する。保存されたベースがない場合は `false` を返す。 |
| `void fijarRutaArchivoBase(const std::string & ruta)` | プロジェクトのアクションのベースファイルのパスを保存する。 |
| `const std::string & rutaArchivoBase() const` | アクションのベースファイルのパスを返す。 |
| `void fijarRutaPerfil(const std::string & ruta)` | ユーザープロファイルのファイルのパスを保存する。 |
| `const std::string & rutaPerfil() const` | ユーザープロファイルファイルのパスを返す。 |
| `bool aplicarPreset(const std::string & preset)` | `preset`（`fps`、`platformer2d`/`plataformas2d`/`2d`、または `topdown`/`top_down`）に応じた定義済みの集合でアクションを置き換え、キーボード、マウス、ゲームパッド、タッチのバインディングを設定し、それをベースとする。プリセットが認識されない場合は `false` を返す。 |
| `nlohmann::json aJson() const` | アクションを、`version` と、各アクションの名前・種類・バインディングを含むリスト `acciones` を持つ JSON オブジェクトにシリアライズする。 |
| `bool desdeJson(const nlohmann::json & j,bool actualizarBase=false)` | JSON オブジェクトからアクションを読み込む。名前のないエントリやコードのないバインディングはスキップし、欠けているフィールドにはデフォルト値を使う。`actualizarBase` が `true` の場合はベースも更新する。リスト `acciones` がない場合は `false` を返す。 |
| `std::string serializarJson() const` | アクションを 2 スペースのインデント付き JSON テキストとしてシリアライズして返す。 |
| `bool deserializarJson(const std::string & texto,bool actualizarBase=false)` | `texto` を JSON として解釈し、`desdeJson` でアクションを読み込む。テキストが有効な JSON でない場合や期待される形式でない場合は `false` を返す。 |
| `bool cargarDesdeArchivo(const std::string & ruta,bool esBase=true)` | ファイル `ruta` からアクションを読み込む。`esBase` が `true` の場合はそれをベースとして設定し、パスを記憶する。ファイルを開けない場合、または内容が無効な場合は `false` を返す。 |
| `bool guardarEnArchivo(const std::string & ruta) const` | アクションを JSON で `ruta` の隣にある一時ファイル `.tmp` に書き込み、出力先に名前を変更する（名前変更に失敗した場合はコピーする）。必要なフォルダーは作成する。パスが空であるか書き込みに失敗した場合は `false` を返す。 |
| `bool guardarPerfil(const std::string & rutaOpcional="") const` | アクションを `rutaOpcional` に保存する。それが空の場合はプロファイルのパスに、さらにそれもなければベースファイルのパスに保存する。利用できるパスがない場合や書き込みに失敗した場合は `false` を返す。 |
| `template<typename Fuente> ValorAccionEvaluada evaluar(const AccionJuego & accion,const Fuente & fuente) const` | `fuente` に各バインディングの状態を問い合わせてアクションを評価し、デッドゾーン（ゲームパッドの軸は正規化する）とスケールを適用して、成分ごとに累積する。`Digital` ではいずれかのデジタルバインディングがアクティブであればアクティブを返す。`Eje1D` は [-1, 1] に制限し、`Eje2D` は大きさが 1 を超える場合に正規化する。 |

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline std::string aMinusculas(const std::string & texto)` | すべての文字を小文字に変換した `texto` のコピーを返す。 |
| `inline std::string aMayusculas(const std::string & texto)` | すべての文字を大文字に変換した `texto` のコピーを返す。 |
| `inline const char * nombreTipoAccion(TipoAccionJuego tipo)` | アクションの種類のテキスト名を返す。`digital`、`eje1d`、または `eje2d` である。 |
| `inline bool tipoAccionDesdeNombre(const std::string & texto,TipoAccionJuego & out)` | アクションの種類名を大文字小文字を区別せずに解釈し（`button`、`axis1d`、`2d` などのエイリアスを受け付ける）、`out` に書き込む。名前が認識されない場合は `false` を返す。 |
| `inline const char * nombreDispositivoEntrada(DispositivoEntrada disp)` | デバイスのテキスト名を返す。`teclado`、`mouse_boton`、`mouse_eje`、`gamepad_boton`、`gamepad_eje`、または `tactil_virtual` である。 |
| `inline bool dispositivoEntradaDesdeNombre(const std::string & texto,DispositivoEntrada & out)` | 大文字小文字を区別せずにデバイス名を解釈し（`keyboard`、`mouse`、`gamepad`、`touch` などの英語の別名も受け付ける）、`out` に書き込む。認識できない場合は `false` を返す。 |

## [`Input/AtajosEditor.h`](../../FunshiEngineGL/src/Input/AtajosEditor.h)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline bool debeGuardar(bool campoDeTextoActivo)` | エディターの保存ショートカットを実行すべきかどうかを示す。アクティブなテキストフィールドの有無にかかわらず、常に `true` を返す。 |
| `inline bool cedeAlCampoDeTexto(bool campoDeTextoActivo)` | 元に戻す・やり直すのショートカットをテキストフィールドに譲るべきかを示す。アクティブなテキストフィールドがある場合に `true` を返す。 |

## [`Input/EditorInput.h`](../../FunshiEngineGL/src/Input/EditorInput.h)

### `class EditorInput`

GLFW 上のエディタの入力マネージャ。キーボード、マウス、ホイールのイベントをエディタのアクション（設定可能なショートカット、ギズモ、元に戻す、選択、シミュレーション）に変換し、カメラ移動キーの状態と、右クリック・軌道・パンによるナビゲーションを管理し、入力をスクリプトに転送する。キーボードまたはマウスがウィジェットに属しているかを知るために `IEstadoInterfaz` を照会する。インスタンスは 1 つだけ存在し、静的コールバックはそこにリダイレクトされる。

| 関数 | 説明 |
|---|---|
| `EditorInput(GameScene * escena,ApplicationStateMachine * maquina,OrquestadorEstadoGUI * orquestador,IEstadoInterfaz * estadoInterfaz=nullptr)` | シーン、ステートマシン、オーケストレータ、任意のインターフェースを保存し、インスタンスを静的コールバックの転送先として登録する。 |
| `~EditorInput()` | グローバルインスタンスへのポインタがこのオブジェクトを指している場合は無効化する。 |
| `void registrarCallbacks(GLFWwindow * window)` | GLFW ウィンドウに、キーボード、カーソル位置、マウスボタン、ホイールの静的 callback を登録する。ImGui の GLFW バックエンドがこれらを連鎖できるよう、そのバックエンドの初期化前に呼び出す必要がある。 |
| `void aplicarMovimiento(float deltaTime)` | キーボードのキャプチャ状態をトレースし、エディタ内でゲームモード外、キーボードのキャプチャなし、軌道なし、かつインターフェースを隠しているか右クリックを押し続けている場合、アクティブなキーに応じてビューポートのカメラを移動する。方向を正規化したベクトルに合成し（2D では前後が Y 方向に移動する）、`deltaTime` と移動感度でスケールする。 |
| `void aplicarModoCursor(GLFWwindow * window)` | カーソルを隠すべきかどうか（ゲーム中にカーソルをロックするスクリプト、右クリックによるナビゲーション、インターフェースを隠した状態でのフリーカーソル）を計算し、`GLFW_CURSOR_DISABLED` または `GLFW_CURSOR_NORMAL` を適用する。モードが変わると蓄積されたデルタを破棄する。ゲーム中はゲームパッド 1 も読み取り、スクリプトに転送する。 |
| `void descartarDeltaLook()` | 次のマウスイベントを初回として扱い、視点の移動を生じさせないようにする。 |
| `void setAccionGuardar(std::function<void ()> accion)` | プロジェクト保存のショートカットで実行される関数を保存する。 |
| `void setEnEspacioEscena(std::function<bool ()> consulta)` | エディターがシーンのワークスペースにいるかを示す関数を保存する。関数がない場合はシーンにいるものとみなす。 |
| `void setModoSoloJuego(bool activo)` | ゲーム専用モードを有効または無効にする。このモードではエディターのショートカットはすべて無視され、キーはスクリプトにのみ転送される。 |
| `bool esModoSoloJuego() const` | ゲーム専用モードが有効な場合は `true` を返す。 |
| `void setMapaAtajos(const MapaAtajosEditor & mapa)` | エディターのショートカットマップを置き換え、カメラ移動のキーをすべて解放する。 |
| `const MapaAtajosEditor & getMapaAtajos() const` | 使用中のエディターのショートカットマップを返す。 |
| `void deshacer()` | エディターの最後のコマンドを元に戻し、何を元に戻したか、または元に戻すものがなかったことをステータスバーに表示する。ゲームモードでは何もしない。 |
| `void rehacer()` | 最後に元に戻したコマンドをやり直し、何をやり直したか、またはやり直すものがなかったことをステータスバーに表示する。ゲームモードでは何もしない。 |
| `void eliminarSeleccion()` | 元に戻せるコマンドによって選択を削除する。タイルマップのブラシが有効でセルが選択されていればそのタイルを削除し、そうでなければ選択されたオブジェクトを子孫を除いて削除し（複数の場合は `ComandoAgrupado` にまとめる）、ステータスバーに通知する。ゲームモードでは何もしない。 |
| `void seleccionarAnterior()` | 階層ツリーで選択中のオブジェクトの 1 つ前にある表示中のオブジェクトを選択する。ゲームモードでは何もしない。 |
| `void seleccionarTodo()` | ルートを除く階層ツリーの表示中のすべてのオブジェクトを選択する。ゲームモードでは何もしない。 |
| `EstadoOrbita estadoOrbita() const` | アクティブなオービット、現在の半径、`CameraComponent` の最小・最大半径を含む `EstadoOrbita` を返す。 |
| `static void teclado_callback(GLFWwindow * window,int key,int scancode,int action,int mods)` | GLFW のキーボードの静的 callback。アクティブなインスタンスが存在すれば、イベントをその `onKey` に転送する。 |
| `static void mouse_callback(GLFWwindow * window,double xpos,double ypos)` | GLFW のカーソル位置用の静的コールバック。イベントをアクティブなインスタンスの `onMouse` に転送する。 |
| `static void mouse_button_callback(GLFWwindow * window,int button,int action,int mods)` | GLFW のマウスボタン用の静的コールバック。イベントをアクティブなインスタンスの `onMouseButton` に転送する。 |
| `static void scroll_callback(GLFWwindow * window,double xoffset,double yoffset)` | GLFW のマウスホイールの静的 callback。イベントをアクティブなインスタンスの `onScroll` に転送する。 |
| `void onKey(GLFWwindow * window,int key,int scancode,int action,int mods)` | キー入力を処理する。スクリプトに転送し、ゲーム専用モード以外ではショートカットマップに従って、Escape、フリーカーソル、保存、元に戻す、やり直し、削除、選択、シミュレーションのキー、軸ガイド、インターフェースの切り替え、ギズモの操作または空間を解決する。さらに、カメラの移動キーを記録し、前後のキーで軌道半径を調整する。 |
| `void onMouseButton(GLFWwindow * window,int button,int action,int mods)` | マウスボタンを処理する。ゲーム中は Ctrl と右クリックでカーソルを解放する。ネイティブインターフェースの上にない場合はボタンをスクリプトに転送する。パンモードの左ボタンではパンを開始し、ドラッグがなかった場合はクリックによる選択を要求する。右ボタンでは軌道回転またはナビゲーションを開始し、ドラッグせずに離した場合はビューポートのコンテキストメニューを開く。 |
| `void onMouse(GLFWwindow * window,double xpos,double ypos)` | カーソルの移動を処理する。ゲーム中またはカーソルがキャプチャされている場合はスクリプトに転送し、前回の位置との差分を計算して、状態に応じてビュー平面をパンするか、カメラを軌道回転させるか、ヨーとピッチを更新する。2D プロジェクトではカメラを回転させない。 |
| `void onScroll(GLFWwindow * window,double xoffset,double yoffset)` | ゲームモード以外のシーン空間でマウスホイールを処理する。2D では `Zoom2D` で正投影ズームを適用し、軌道回転中は 1 ステップごとに半径を 1 % 変更して、カメラを半径の直線上で移動させる。 |
| `bool dentroDelEditor() const` | オーケストレーターに基づき、エディターのキー操作を有効にすべき場合は `true` を返す。オーケストレーターがない場合は、ステートマシンが編集中であるかどうかで判断する。 |
| `bool modoJuegoActivo() const` | オーケストレーターがゲームモードが有効であると示している場合に `true` を返す。 |
| `bool enEspacioEscena() const` | シーン空間の問い合わせの結果を返す。何も設定されていない場合は `true` を返す。 |
| `void limpiarMovimientoCamara()` | カメラ移動用の 6 つのキーを離された状態としてマークする。 |
| `void limpiarNavegacionTransitoria()` | 進行中のナビゲーション（フリーカーソル、右クリック、軌道、左パン）をキャンセルし、移動キーを離して、視線の移動量を破棄する。 |
| `bool capturaTeclado() const` | 注入されたインターフェースがキーボードを保持している場合に `true` を返す。インターフェースがない場合は `false` を返す。 |
| `bool capturaMouse() const` | 注入されたインターフェースがマウスを保持している場合に `true` を返す。インターフェースがない場合は `false` を返す。 |
| `std::string motivoCaptura() const` | インターフェースから報告されたキーボードキャプチャの理由を返す。インターフェースがない場合は `sin captura` を返す。 |
| `void trazarCapturaDeTeclado() const` | キーボードキャプチャの状態、その理由、およびアプリケーションの状態が変わったときに標準出力に書き込む。キャプチャの変化を伴わない理由の変化は、最大で 0.25 s ごとに記録する。 |

## [`Input/EditorInput.cpp`](../../FunshiEngineGL/src/Input/EditorInput.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string nombreDeEstado(const ApplicationStateMachine * appState)` | アプリケーションのステートマシンの状態の読みやすい名前（`menu`、`edicion`、`depuracion`、`juego`、または `salida`）を返す。ポインターが null の場合は `desconocido` を返す。キーボードキャプチャのトレースで使われる。 |

## [`Input/EditorInputDetalle.h`](../../FunshiEngineGL/src/Input/EditorInputDetalle.h)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void trazarTeclaDescartada(const char * tecla,const std::string & motivo)` | 指定されたキーが破棄されたことと、その理由を標準出力に書き込む。 |

## [`Input/EstadoOrbita.h`](../../FunshiEngineGL/src/Input/EstadoOrbita.h)

### `struct EstadoOrbita`

入力が GUI に渡すエディタのカメラの軌道のデータ。アクティブかどうか、現在の半径、許容される最小・最大の半径を持つ。

## [`Input/IEstadoInterfaz.h`](../../FunshiEngineGL/src/Input/IEstadoInterfaz.h)

### `class IEstadoInterfaz`

グラフィカルインターフェースがキーボードまたはマウスを保持しているかどうか（編集中のテキストフィールド、モーダルポップアップ、フォーカスを持つウィジェット）と、キャプチャの理由を入力モジュールに公開するインターフェース。`EditorInput` が GUI ライブラリに依存せずに判断できるようにする。

| 関数 | 説明 |
|---|---|
| `virtual ~IEstadoInterfaz() = default` | デフォルトの仮想デストラクター。 |
| `virtual bool capturaTeclado() const = 0` | キーがエディタではなくインターフェースのウィジェットに属する場合に `true` を返す純粋仮想メソッド。 |
| `virtual bool capturaMouse() const = 0` | クリックまたはホイールがインターフェースのウィジェットに属する場合に `true` を返す純粋仮想メソッド。 |
| `virtual std::string motivoCapturaTeclado() const = 0` | ログ用にキーボードキャプチャの読みやすい理由を返す純粋仮想メソッド。キャプチャがない場合は `sin captura` を返す。 |

## [`Input/InputScripts.h`](../../FunshiEngineGL/src/Input/InputScripts.h)

### `class InputScripts`

インターフェースが GLFW に依存しない、ゲームのスクリプトから照会可能な入力状態。キー、マウスボタンとその移動デルタ、15 ボタンと 6 軸の標準ゲームパッド、仮想タッチコントロール、物理的なタッチを扱う。フレームごとに押下と解放のエッジを検出し、シミュレートされたアクションを受け付け、`MapaAccionesJuego` の意味的アクションを評価する。

| 関数 | 説明 |
|---|---|
| `void onKey(int key,int action)` | GLFW コードのキーイベントを記録する。`action` が 1 の場合はキーを押し続けている状態としてマークし、それまで押されていなければ押下エッジと最後に押されたキーを記録する。0 の場合はキーを離し、解放エッジをマークする。負のコードは無視する。 |
| `void onMouseMove(double x,double y)` | 前回の位置に対するマウスの移動量を蓄積する。初期化後の最初の位置、または無視すべきフレームが残っている間の位置は、基準として保存するだけである。 |
| `void inyectarDeltaMouse(float dx,float dy)` | カーソル位置を経由せずに、累積されたマウスの移動量に `dx` と `dy` を加算する。 |
| `void onMouseButton(int button,int action)` | マウスボタンのイベント（0 左、1 右、2 中央）を記録する。押し続けている状態とエッジを更新し、名前を最後に押されたキーとして保存する。範囲外のボタンは無視する。 |
| `void actualizarGamepad(const unsigned char * botones,int numBotones,const float * ejes,int numEjes)` | 最大 15 ボタンと 6 軸のスナップショットからゲームパッドの状態を更新し、ボタンのエッジを計算し、直前に押されたボタンをプレフィックス `GP_` 付きで最後のキーとして保存する。 |
| `void inyectarTactilVirtual(const std::string & id,float valor)` | 仮想タッチコントロールの値を設定する。値 0 はそれを削除する。0 から別の値に変わった場合は、識別子を最後に押されたキーとして記録する。 |
| `void limpiarTactilVirtual()` | 仮想タッチコントロールのすべての値を削除する。 |
| `void onToque(int pointerId,int accion,float x,float y)` | タッチポインターのイベント（0 押下、1 移動、2 解放、3 キャンセル）をアクティブなタッチのリストに記録する。同じフレーム内で押下と解放が行われたタッチは `avanzarFrame` まで保持される。 |
| `const std::vector<ToqueUI> & toquesActivos() const` | アクティブな物理タッチのリストを返す。 |
| `void inyectarAccionSimulada(const std::string & nombre,bool activa,float valorX=1.0f,float valorY=0.0f)` | アクティブな間はバインディングより優先される、セマンティックアクションの値を注入する。`activa` が `false` で両方の値が 0 の場合は、それを削除する。 |
| `void limpiarAccionesSimuladas()` | すべてのシミュレートされたアクションを削除する。 |
| `void descartarDeltaMouse()` | 累積したマウスのデルタを無効にし、次の位置を基準としてのみ使うようにする。 |
| `void avanzarFrame()` | フレームを閉じる。次のフレームでエッジを検出するために各アクションのアクティブ状態を保存し、キー・マウス・ゲームパッドのエッジを消去し、離されたタッチを削除し、マウスのデルタと最後に押されたキーをクリアする。ゲームのフレームごとに 1 回呼び出す必要がある。 |
| `bool sostiene(const std::string & tecla) const` | その名前のキーが押し続けられていれば `true` を返す。名前が存在しない場合は `false` を返す。 |
| `bool presionada(const std::string & tecla) const` | その名前のキーがこのフレームで押された場合に `true` を返す。 |
| `bool soltada(const std::string & tecla) const` | その名前のキーがこのフレームで離された場合は `true` を返す。 |
| `bool botonMouseSostiene(int boton) const` | マウスボタンが押し続けられている場合に `true` を返す。インデックスが範囲外の場合は `false` を返す。 |
| `bool botonMousePresionado(int boton) const` | このフレームでマウスボタンが押された場合に `true` を返す。 |
| `bool botonMouseSoltado(int boton) const` | このフレームでマウスボタンが離された場合に `true` を返す。 |
| `float deltaMouseX() const` | フレーム内で累積したマウスの水平移動量を返す。 |
| `float deltaMouseY() const` | フレーム内で累積したマウスの垂直移動量を返す。 |
| `bool gamepadBotonSostiene(const std::string & nombre) const` | その名前（プレフィックス `GP_` と、`RB`、`LB`、`L3`、`R3` などの別名を受け付ける）のゲームパッドのボタンが押し続けられている場合は `true` を返す。 |
| `float gamepadEje(const std::string & nombre) const` | その名前（プレフィックス `GP_` と、`LX`、`RY`、`LT`、`RT` などの別名を受け付ける）のゲームパッドの軸の値を返す。認識できない場合は 0 を返す。 |
| `float tactilVirtual(const std::string & id) const` | 仮想タッチコントロールの値を返す。値がない場合は 0 を返す。 |
| `const std::string & ultimaTeclaPresionada() const` | 現在のフレームで最後に押されたキー、ボタン、またはコントロールの名前を返す。なければ空文字列を返す。 |
| `MapaAccionesJuego & mapaAcciones()` | 変更用にプロジェクトのアクションマップを返す。 |
| `const MapaAccionesJuego & mapaAcciones() const` | プロジェクトのアクションマップを読み取り専用で返す。 |
| `bool accionActiva(const std::string & nombre) const` | このフレームでアクションがアクティブな場合に `true` を返す。 |
| `bool accionPresionada(const std::string & nombre) const` | 前のフレームと比べて、このフレームでアクションがアクティブになった場合に `true` を返す。 |
| `bool accionSoltada(const std::string & nombre) const` | 前のフレームと比べて、このフレームでアクションがアクティブでなくなった場合に `true` を返す。 |
| `float accionValor(const std::string & nombre) const` | アクションの X 値を返す（デジタルでは 1 または 0、`Eje1D` では軸の値）。 |
| `void accionEje2D(const std::string & nombre,float & outX,float & outY) const` | アクションの値の成分を `outX` と `outY` に書き込む。 |
| `void fijarCursorBloqueado(bool bloqueado)` | スクリプトがカーソルのキャプチャを要求しているかどうかを記録する。有効にすると累積したデルタを破棄し、続く 3 フレームの移動を無視する。 |
| `bool cursorBloqueado() const` | スクリプトがカーソルのキャプチャを要求した場合は `true` を返す。 |
| `static int codigoDe(const std::string & tecla)` | キー名（単独の数字も受け付ける）に対応する GLFW のキーコードを返す。名前が存在しない場合は -1 を返す。 |
| `static std::string nombreDe(int codigo)` | GLFW コードに対応するキー名を返す。テーブルにない場合は空文字列を返す。 |
| `void reset()` | アクションマップは保持したまま、一時的な状態全体（キー、ボタン、軸、タッチ、タップ、シミュレートされたアクション、エッジ、カーソル、デルタ）をリセットする。 |
| `ValorAccionEvaluada evaluarAccionInterna(const std::string & nombre) const` | 名前でアクションを評価する。アクティブなシミュレートされたアクションがあればその値を返し、なければマップで検索して、現在の状態に対するアダプターで評価する。アクションが存在しない場合は非アクティブな値を返す。 |
| `static int indiceMouseBoton(const std::string & codigo)` | マウスボタンのコード（`MOUSE_LEFT`、`LEFT`、`0`、`MOUSE_<n>` など）をそのインデックスに変換する。無効な場合は -1 を返す。 |
| `static int indiceGamepadBoton(const std::string & codigo)` | `GP_` プレフィックスと任意のエイリアスを持つゲームパッドのボタン名を、0 から 14 のインデックスに変換する。認識できない場合は -1 を返す。 |
| `static int indiceGamepadEje(const std::string & codigo)` | `GP_` プレフィックスと任意のエイリアスを持つゲームパッドの軸名を、0 から 5 のインデックスに変換する。認識できない場合は -1 を返す。 |

### `struct InputScripts::ToqueUI`

インターフェース向けのアクティブな物理タッチ。ポインタの識別子、位置、押し続けているかどうか、このフレームで押されたかどうか、このフレームで離されたかどうかを持つ。

### `struct InputScripts::EstadoBoton`

ボタンまたはキーの状態。押し続けているかどうかと、このフレームで押下または解放のエッジがあったかどうかを持つ。

### `struct InputScripts::AccionSimulada`

シミュレートされたアクションに注入された値。アクティブかどうかと、その X 成分と Y 成分を持つ。

## [`Input/InputScripts.cpp`](../../FunshiEngineGL/src/Input/InputScripts.cpp)

### `struct InputScripts::evaluarAccionInterna::FuenteInput`

`InputScripts` の状態を `MapaAccionesJuego::evaluar` が期待するソースインターフェースで公開する `evaluarAccionInterna` のローカルアダプタ。キー、マウスとゲームパッドのボタンと軸、仮想タッチコントロールを扱う。

| 関数 | 説明 |
|---|---|
| `bool teclaActiva(const std::string & codigo) const` | その名前のキーが押し続けられているかどうかを返す。 |
| `bool mouseBotonActivo(const std::string & codigo) const` | コードで指定したマウスボタンが押し続けられているかどうかを返す。 |
| `float mouseEjeValor(const std::string & codigo) const` | `MOUSE_X`、`DELTA_X`、`X` の場合はマウスの水平方向の移動量を、`MOUSE_Y`、`DELTA_Y`、`Y` の場合は垂直方向の移動量を、それ以外のコードでは 0 を返す。 |
| `bool gamepadBotonActivo(const std::string & codigo) const` | その名前のゲームパッドのボタンが押し続けられているかどうかを返す。 |
| `float gamepadEjeValor(const std::string & codigo) const` | その名前のゲームパッドの軸の値を返す。 |
| `float tactilVirtualValor(const std::string & codigo) const` | その識別子を持つ仮想タッチコントロールの値を返す。 |

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `const std::unordered_map<std::string,int> & tablaTeclas()` | キー名（文字、`SPACE`、矢印、ファンクションキー、テンキー、修飾キー、数字 `D0`〜`D9`）を GLFW のキーコードに対応付ける静的テーブルを返す。 |
| `const std::unordered_map<int,std::string> & tablaCodigosATecla()` | `tablaTeclas` の逆引き、すなわちキーコードから名前への静的テーブルを返す。初回使用時に構築する。 |
| `std::string normalizarCodigo(const std::string & codigo)` | すべての文字を大文字にしたコードのコピーを返す。 |
| `std::string nombreBotonMouse(int button)` | マウスボタンの名前を返す。`MOUSE_LEFT`、`MOUSE_RIGHT`、`MOUSE_MIDDLE`、それ以外は `MOUSE_<n>` である。 |
