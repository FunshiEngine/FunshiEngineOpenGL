# API リファレンス — States

[Español](States.md) · [English](States.en.md) · [Português](States.pt.md) · [Русский](States.ru.md) · [Deutsch](States.de.md) · **日本語**

アプリケーションのグローバルな状態と、スタートメニュー、エディター、シミュレーション間の遷移ルール。`ApplicationStateMachine` は現在の状態を保持し、`OrquestadorEstadoGUI` は ImGui にも OpenGL にも依存せずに、Escape、F5、F6、F7 キーとシミュレーションボタンのルールを適用する。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## [`States/ApplicationStateMachine.h`](../../FunshiEngineGL/src/States/ApplicationStateMachine.h)

### `enum ApplicationState`

アプリケーションの状態：`MainMenu`（スタートメニュー）、`Editing`（エディタ）、`Debugging`（編集可能なシミュレーション）、`Playing`（ゲームモードのシミュレーション）、`Exiting`（終了）。

### `class ApplicationStateMachine`

アプリケーションの最小限のステートマシン。`MainMenu` から始まる現在の `ApplicationState` を保持し、遷移を検証せずにその照会と変更ができる。遷移規則は `OrquestadorEstadoGUI` が適用する。

| 関数 | 説明 |
|---|---|
| `ApplicationState getState() const` | 現在の状態を返す。 |
| `bool is(ApplicationState value) const` | 現在の状態が `value` の場合に `true` を返す。 |
| `void transitionTo(ApplicationState value)` | 遷移を検証せずに現在の状態を `value` に変更する。 |

## [`States/OrquestadorEstadoGUI.h`](../../FunshiEngineGL/src/States/OrquestadorEstadoGUI.h)

### `class OrquestadorEstadoGUI`

GUI の状態オーケストレータ。所有しない `ApplicationStateMachine` に対して、スタートメニューとエディタのどちらを表示するか、シミュレーションをどのように開始・一時停止・リスタート・停止するかを決める規則を適用する。フレームごとの照会と、メインループが読み取る一度だけ消費される要求（リセット、エディタの非表示と表示）を公開する。ImGui にも OpenGL にも依存しない。

| 関数 | 説明 |
|---|---|
| `explicit OrquestadorEstadoGUI(ApplicationStateMachine * maquina)` | ステートマシンへの所有権のないポインタを保存する。null であってはならない（`assert` で確認する）。すべての要求と一時停止はオフの状態で始まる。 |
| `void manejarTeclaEscape()` | Escape キーを適用する。`Editing` では `MainMenu` に戻り、エディター表示の要求をキャンセルする。シミュレーション中とメニューでは何もしない。 |
| `bool iniciarEstudio()` | `MainMenu` から `Editing` に遷移する。遷移が発生した場合は `true` を、現在の状態がスタートメニューでなかった場合は `false` を返す。 |
| `void manejarTeclaSimulacion(TeclaSimulacion tecla)` | 状態に応じてアクション `tecla` を適用する。`Editing` からの `Depuracion` と `Juego` は `Debugging` または `Playing` に遷移し、一時停止を解除してエディターの非表示を要求する。`Pausa` は一時停止を切り替え、`Reset` はシミュレーション中のみリセット要求をマークする。`Stop` は `Editing` に戻り、エディターの表示を要求する。 |
| `void alternarSimulacion()` | シミュレーションが実行中であれば停止し、そうでなければデバッグモードでシミュレーションを開始する。 |
| `void iniciarJuego()` | 現在の状態が `Editing` の場合、ゲームモード（`Playing`）でシミュレーションを開始する。 |
| `void solicitarReset()` | シミュレーションが進行中であれば、シーンのリセット要求をマークする。 |
| `bool consumirSolicitudReset()` | 未消費の再起動要求があったかどうかを返し、それを消去する。 |
| `bool consumirSolicitudOcultarEditor()` | エディターのパネルを非表示にする未消費の要求（シミュレーション開始時）があったかどうかを返し、それを消去する。 |
| `bool consumirSolicitudMostrarEditor()` | エディターのインターフェースを表示する未消費の要求（シミュレーション停止時）があったかどうかを返し、それを消去する。 |
| `bool menuDebeEstarVisible() const` | 現在の状態が `MainMenu` の場合に `true` を返す。 |
| `bool escenaDebeCorrer() const` | `MainMenu` 以外のいずれの状態でも `true` を返す。 |
| `bool cerrarMenuPendiente() const` | 常に `false` を返す。`iniciarEstudio` の遷移は即時であり、未適用のメニュー終了要求を残さない。 |
| `bool enSimulacion() const` | 状態が `Debugging` または `Playing` の場合は `true` を返す。 |
| `bool enDepuracion() const` | 状態が `Debugging` の場合は `true` を返す。 |
| `bool enModoJuego() const` | 状態が `Playing` の場合は `true` を返す。 |
| `bool simulacionPausada() const` | シミュレーションが一時停止中かどうかを返す。 |
| `bool dentroDelEditor() const` | 状態が `Editing`、`Debugging` または `Playing`、すなわち開始メニューと終了処理以外のいずれかである場合は `true` を返す。 |
| `ApplicationState getEstado() const` | ステートマシンの現在の状態を返す。 |

### `enum OrquestadorEstadoGUI::TeclaSimulacion`

要求されたシミュレーションのアクション：`Ninguna`、`Depuracion`（F5、編集可能なシミュレーション。`Play` はその別名）、`Juego`（編集なしのシミュレーション）、`Pausa`（F6）、`Reset`（シーンをシミュレーション開始時の状態に戻す）、`Stop`（F7、エディタに戻る）。
