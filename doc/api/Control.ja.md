# API リファレンス — Control

[Español](Control.md) · [English](Control.en.md) · [Português](Control.pt.md) · [Русский](Control.ru.md) · [Deutsch](Control.de.md) · **日本語**

CLI などの外部ツール向けのエディターのローカル制御チャネル。ループバックの UDP ソケットでトークン認証付きの JSON 要求を受け取り、バージョン付きプロトコルに従って解釈し、メインスレッドで状態のオーケストレーターとスクリプトの入力に対して実行する（Play、デバッグ、一時停止、フレームのステップ実行、キー、マウス、コンソール、統計、スクリーンショット）。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## [`Control/AccionesControlEditor.h`](../../FunshiEngineGL/src/Control/AccionesControlEditor.h)

### `class ControlEditor::AccionesControlEditor`

エディタに対する制御チャンネルのコマンドの実行器。状態、Play、デバッグ、一時停止、再開、停止、リスタート、N フレームのステップ実行、シーンの `InputScripts` へのキーとマウスの注入、診断コンソールと統計の読み取りを扱う。エディタのショートカットと同じ遷移で `OrquestadorEstadoGUI` を使用し、メインスレッドで動作する。`PuenteControlEditor` が使用する。

| 関数 | 説明 |
|---|---|
| `explicit AccionesControlEditor(Destinos destinos)` | 受け取った依存関係を保存し、コンソールのフィルタリングに使うセッションの開始時刻として現在時刻を記録する。 |
| `Resultado ejecutar(const Pedido & pedido,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | 要求のコマンドを対応するアクションに振り分け、`resultado` を、エラーの場合は `codigo` と `mensaje` を設定する。オーケストレーターがない場合は `unavailable`、ステップ実行が進行中の場合は `busy`（`console` を除く）、コマンドが存在しない場合は `unknown_command` で `Error` を返し、`step` の場合は `Diferido` を返す。 |
| `void alComenzarCuadro()` | シミュレーションが実行されたフレームの後のフレームの開始時に、アクティブな短押しキーを離すか、キュー内の次のキーを押し、押し続けられていない、離す予定のキーとマウスボタンを解放する。 |
| `bool alTerminarCuadro(bool & ok,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | フレームカウンタを増やし、シミュレーション開始のタイムスタンプを更新し、シミュレーションしていない場合は注入された入力を破棄する。ステップ実行中であれば、シミュレーションが実行されたときに 1 フレーム減らし、完了またはシミュレーションの停止時には、該当すれば再び一時停止し、応答を埋めて `true` を返す。それ以外の場合は `false` を返す。 |
| `bool avanceEnCurso() const` | `step` コマンドで進めるべきフレームが残っているかどうかを示す。 |
| `std::uint64_t cuadro() const` | 作成からの経過フレーム数を返す。 |
| `std::string estado() const` | エディターの状態をテキストとして返す。オーケストレーターがない場合やメニューが表示されている場合は `"menu"`、ゲームモードでは `"playing"`、デバッグ中は `"debugging"`、それ以外の場合は `"editing"` である。 |
| `nlohmann::json resumenEstado() const` | 状態、シミュレーションが一時停止中かどうか、プロジェクト、シーン、フレーム番号、ステップ実行が進行中かどうか、押下中のキー名を含む JSON オブジェクトを返す。 |
| `bool enSimulacion() const` | オーケストレーターが存在し、シミュレーションが進行中かどうかを示す。 |
| `std::string ahora() const` | 現在の UTC 時刻をミリ秒付きの ISO 8601 形式（`AAAA-MM-DDTHH:MM:SS.mmmZ`）で返す。`Destinos::ahoraUtc` が定義されている場合はそれが返す時刻を返す。UTC への変換に失敗した場合は空文字列を返す。 |
| `bool pausada() const` | オーケストレーターが存在し、シミュレーションが一時停止中かどうかを示す。 |
| `InputScripts * input() const` | 現在のシーンの `InputScripts` を返す。アクセス関数がない場合やシーンがそれを持たない場合は `nullptr` を返す。 |
| `void olvidarInput()` | 注入された入力の状態全体を空にする。押し続けているキー、解放予定のキーとボタン、短押しのキュー、アクティブな短押しキーである。 |
| `Resultado iniciar(bool juego,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | 実行中のシミュレーションがない場合、オーケストレーターを通じてゲームモード（`juego` が真）またはデバッグモードを開始し、注入された入力を破棄する。メニューが表示されている場合は `not_in_editor` 付きの `Error` を返し、それ以外の場合は `changed` 付きの状態の概要を返す。 |
| `Resultado fijarPausa(bool pausar,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | `pausar` に従ってシミュレーションを一時停止または再開し、現在の状態が異なる場合にのみオーケストレーターの一時停止を切り替える。シミュレーションがない場合は `not_simulating` で `Error` を返し、そうでなければ `changed` を含む状態の概要を返す。 |
| `Resultado detener(nlohmann::json & resultado)` | シミュレーションが進行中であれば停止し、注入された入力を破棄して、`changed` を含む状態の概要を返す。 |
| `Resultado reiniciar(nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | オーケストレーターを通じて実行中のシミュレーションを再起動し、注入された入力を破棄する。シミュレーション中でない場合は `not_simulating` を伴う `Error` を返す。 |
| `Resultado avanzar(const nlohmann::json & args,std::string & codigo,std::string & mensaje)` | `frames` フレーム（デフォルトは 1、最大 10000）のステップ実行を予定する。シミュレーションが一時停止していた場合は再開し、終了時に再び一時停止すべきことをマークする。`Diferido` を返すか、`not_simulating` または `invalid_args` を伴う `Error` を返す。 |
| `Resultado teclas(const nlohmann::json & args,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | シーンの `InputScripts` にキーを注入する。すべてを離し（`releaseAll`）、`release` のキーを離し、`hold` のキーを押し続け、`tap` のキーを連続するフレームで押して離すようキューに入れる。変更を適用する前にすべての名前を検証し、`queuedTaps` を含む状態の要約、または `Error`（`not_simulating`、`unavailable`、`invalid_args`、`invalid_key`）を返す。 |
| `Resultado mouse(const nlohmann::json & args,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | `InputScripts` にマウスの移動とボタンを注入する。絶対位置（`x`、`y`）または Canvas のウィジェットの中心（`widget`）、相対移動（`dx`、`dy`）、およびアクション `press`、`release`、`click`、`hover` を伴うボタンを扱う。クリックは次のフレームで解放される。状態の概要か `Error`（`not_simulating`、`unavailable`、`invalid_args`、`widget_not_found`）を返す。 |
| `Resultado consola(const nlohmann::json & args,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | 診断ログから最大 `limit` 行（デフォルト 50、最大 500）を時系列順に返す。開始時点（`since`: `play`、`session` または `all`）、モジュール（デフォルトは `Script`、空ですべて）、含まれるテキストで絞り込む。`limit` または `since` が無効な場合は `invalid_args` で `Error` を返す。 |

### `struct ControlEditor::AccionesControlEditor::Destinos`

`AccionesControlEditor` が受け取る依存関係の集合。状態オーケストレータへのポインタと、スクリプト入力・現在のプロジェクトとシーン・最新の診断イベント・UTC 時刻の取得、ウィンドウのカーソル移動、ウィンドウへのマウスボタンの発行、Canvas のウィジェットの中心を名前で解決するための関数を持つ。

### `enum ControlEditor::AccionesControlEditor::Resultado`

リクエストを実行した結果：`Listo`（即時応答）、`Error`（コードとメッセージ付き）または `Diferido`（フレームのステップ実行の終了時に応答が届く）。

## [`Control/AccionesControlEditor.cpp`](../../FunshiEngineGL/src/Control/AccionesControlEditor.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string enMayusculas(std::string texto)` | すべての文字を大文字に変換した `texto` のコピーを返す。 |
| `std::string nombreNivel(NivelDiagnostico nivel)` | 診断レベルの英語名（`"debug"`、`"info"`、`"warning"`、`"error"`、または `"critical"`）を返す。値が認識できない場合は `"info"` を返す。 |
| `bool leerNombres(const nlohmann::json & args,const char * campo,std::vector<std::string> & salida)` | `args` の引数 `campo` のキー名で `salida` を埋める。この引数はテキストまたはテキストの配列である。フィールドがない場合や null の場合は `true` を、いずれかの要素がテキストでない場合は `false` を返す。 |
| `int botonDe(const nlohmann::json & valor)` | JSON の値をマウスボタンのインデックスに変換する。0 から 7 の整数、または名前（`left`/`izquierdo` = 0、`right`/`derecho` = 1、`middle`/`medio` = 2、大文字小文字を区別しない）を受け付ける。値が無効な場合は -1 を返す。 |

## [`Control/EstadisticasControl.h`](../../FunshiEngineGL/src/Control/EstadisticasControl.h)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `nlohmann::json cuadroJson(const Rendering::EstadisticasCuadro & c)` | 1 フレームの統計情報を、英語のキーを持つ JSON オブジェクトに変換する。描画呼び出し、三角形、描画されたオブジェクト、理由別のカリング数、インスタンス、静的バッチ、インポスター、クラスター、シャドウパス、ミリ秒単位の時間、物理のカウンターである。 |
| `nlohmann::json estadisticasJson(const Rendering::Estadisticas & e)` | `stats` コマンドの結果を構築する。グラフィックス機能（GL のバージョン、GLES、compute、draw indirect、multi-draw、非同期読み取り）、最後のフレーム、平均、平均に含まれたフレーム数、総フレーム数である。 |

## [`Control/ProtocoloControl.h`](../../FunshiEngineGL/src/Control/ProtocoloControl.h)

### `struct ControlEditor::Pedido`

解釈済みの制御リクエスト。識別子、コマンド名、引数の JSON オブジェクトを持つ。

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool interpretarPedido(const std::string & texto,const std::string & tokenEsperado,Pedido & pedido,std::string & codigo,std::string & mensaje)` | 受け取ったテキストを JSON リクエストとして解釈し、`pedido` を埋める。失敗した場合は `false` を返し、コード `invalid_request`（サイズ超過、`cmd` がない、または `args` がオブジェクトでない）、`invalid_json`、`unauthorized`（トークンがないか異なる）、または `unsupported_version` を設定する。失敗した場合でも `id` は読み込まれた状態になる。 |
| `std::string respuestaOk(const std::string & id,const nlohmann::json & resultado)` | `version`、`id`、真の `ok`、および `result`（`resultado` が null の場合は空オブジェクト）を含む成功応答をシリアライズする。 |
| `std::string respuestaError(const std::string & id,const std::string & codigo,const std::string & mensaje)` | `version`、`id`、偽の `ok`、および `code` と `message` を持つオブジェクト `error` を含むエラー応答をシリアライズする。 |
| `std::string generarToken()` | `std::random_device` で 128 ビットのランダムなトークンを生成し、16 進数 32 文字として返す。 |
| `bool tokensIguales(const std::string & a,const std::string & b)` | すべてのバイトを走査し、内容に対して一定時間で 2 つのトークンを比較する。長さが異なる場合は `false` を返す。 |

## [`Control/ProtocoloControl.cpp`](../../FunshiEngineGL/src/Control/ProtocoloControl.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string idDe(const nlohmann::json & j)` | JSON リクエストの `id` フィールドを、整数は文字列に変換したうえでテキストとして返す。オブジェクトでない場合、フィールドがない場合、または別の型の場合は空文字列を返す。 |
| `nlohmann::json base(const std::string & id)` | `version` が `kVersionProtocolo` に等しく、指定された `id` を持つ応答の基本 JSON オブジェクトを作成する。 |

## [`Control/PuenteControlEditor.h`](../../FunshiEngineGL/src/Control/PuenteControlEditor.h)

### `class ControlEditor::PuenteControlEditor`

制御チャンネルのブリッジ。システムが割り当てたポートと乱数トークンで 127.0.0.1 上に UDP ソケットを開き、両方を登録ファイルに公開し、受信したリクエストをフレームごとに処理して `AccionesControlEditor` に委譲する。さらにフレームの終わりにウィンドウを PNG として保存する `screenshot` コマンドを処理する。メインスレッドで動作する。

| 関数 | 説明 |
|---|---|
| `explicit PuenteControlEditor(AccionesControlEditor & acciones)` | アクションへの参照を保存し、最大サイズのメッセージを格納できる容量の受信バッファを確保する。 |
| `~PuenteControlEditor()` | `cerrar` によってチャネルを閉じる。 |
| `PuenteControlEditor(const PuenteControlEditor &) = delete` | 削除されたコピーコンストラクタ。`PuenteControlEditor` はコピーできない。 |
| `PuenteControlEditor & operator =(const PuenteControlEditor &) = delete` | 削除されたコピー代入演算子。`PuenteControlEditor` はコピーできない。 |
| `bool abrir(const std::string & archivoRegistro,const std::string & versionMotor,std::string & error)` | 既存のチャンネルを閉じ、ループバックでソケットを開き、トークンを生成し、ツール、プロトコル、ホスト、ポート、トークン、PID、`versionMotor` を含む JSON を `archivoRegistro` に公開する。パスが空の場合、またはソケットや書き込みが失敗した場合は、`error` に理由を設定して `false` を返す。 |
| `void cerrar()` | 保留中のキャプチャとステップに `editor_closing` で応答し、ログファイルがまだこのプロセスのものであれば削除し、ソケットを閉じてトークンを消去する。すでに閉じている場合は何もしない。 |
| `bool abierto() const` | チャンネルのソケットが開いているかどうかを示す。 |
| `std::uint16_t puerto() const` | ソケットに割り当てられたローカル UDP ポートを返す。 |
| `const std::string & token() const` | チャネルの認証トークンを返す。 |
| `const std::string & archivoRegistro() const` | 公開された登録ファイルのパスを返す。 |
| `void alComenzarCuadro()` | アクションにフレームの開始を通知し、ソケットが開いていればブロックせずに最大 64 個のデータグラムを読み取り、それぞれを処理する。 |
| `void alTerminarCuadro(const LectorVentana & leerVentana)` | `leerVentana` でウィンドウを読み取り、保留中のキャプチャを PNG として保存し、各リクエストに結果または `capture_failed` で応答する。その後アクションにフレームの終了を通知し、ステップ実行が終了していればその応答を送信する。 |
| `static bool guardarPng(const std::string & ruta,int ancho,int alto,const std::vector<unsigned char> & rgba,std::string & error)` | RGBA8 ピクセル（行 0 が下）を miniz で上下反転した PNG にエンコードし、出力先フォルダーを作成して `ruta` にファイルを書き込む。画像が空の場合やエンコードまたは書き込みに失敗した場合は `false` を返し、理由を `error` に格納する。 |
| `void atender(const std::string & texto,const FunshiRed::DireccionUdp & origen)` | データグラムを解釈して処理する。認可されていないリクエストは黙って無視し、無効なものにはエラーで応答し、`screenshot` は絶対パスとともにキューに入れ、残りは `AccionesControlEditor` に委譲する。応答が遅延される場合は送信先を保存する。 |
| `void enviar(const FunshiRed::DireccionUdp & destino,const std::string & texto) const` | ソケットが開いていれば、`texto` を宛先に送信する。メッセージの最大サイズを超える場合は、代わりにエラー `response_too_large` を送信する。 |
| `void borrarRegistro()` | トークンがこのプロセスのものと一致する場合にのみ登録ファイルを削除し、パスを忘れる。 |

### `struct ControlEditor::PuenteControlEditor::Destino`

待機中の応答の送信先となる UDP アドレスとリクエストの `id`。

### `struct ControlEditor::PuenteControlEditor::Captura`

待機中のスクリーンショットリクエスト。応答の送信先と PNG の絶対パスを持つ。

## [`Control/PuenteControlEditor.cpp`](../../FunshiEngineGL/src/Control/PuenteControlEditor.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `long idProceso()` | 現在のプロセスの識別子を返す（Windows では `_getpid`、それ以外では `getpid`）。 |
| `bool escribirRegistro(const std::string & archivo,const nlohmann::json & j,std::string & error)` | `j` を `archivo` にアトミックに書き出す。フォルダを作成し、所有者のみが読み書きできる権限の一時ファイル `.tmp` に書き込んで、出力先の上に名前変更する。いずれかの手順が失敗した場合は `error` に理由を設定して `false` を返す。 |
