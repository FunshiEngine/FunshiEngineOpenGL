# アーキテクチャ：状態、外側の GUI（メニュー）とエディターの内部

[Español](ARQUITECTURA_ESTADOS_GUI.md) · [English](ARQUITECTURA_ESTADOS_GUI.en.md) · [Português](ARQUITECTURA_ESTADOS_GUI.pt.md) · [Русский](ARQUITECTURA_ESTADOS_GUI.ru.md) · [Deutsch](ARQUITECTURA_ESTADOS_GUI.de.md) · **日本語**

ブランチ `feature/estados-gui` のための分析と設計提案の文書です。
目的：**エディター内部の GUI どうし、そしてそれらと外側の GUI（スタートメニュー）をつなぎ**、
1 つの仕組み（ステートマシン）で両方の画面を制御することです。実際のコードの観察、大規模
プロジェクトのよい実践、定評あるエディターのパターン（インターネットで調査、§3 を参照）に
基づいています。

この文書は設計と段階的なロードマップを説明します。**フェーズ 1、2、3 は実装済み** です
（GUI 状態のオーケストレーター、EditorEventBus、メニューのオプション）。フェーズ 4 は計画の
ままです。各フェーズは `main` にそれぞれ別のリビジョンとして入ります。

---

## 1. 現状（コードがすでに解決していること）

- `ApplicationStateMachine`（`src/States/ApplicationStateMachine.{h,cpp}`）は、上位レベルの
  信頼できる唯一の情報源としてすでに存在します：`MainMenu`、`Editing`、`Debugging`、
  `Playing`、`Exiting`。`Debugging` はシミュレーションを編集可能なままにし、`Playing` は編集を
  ロックするゲームを表します。使い方は単純な `transitionTo` と `is` の問い合わせだけで、
  サブマシンも遷移イベントもありません。
- **何を描くかを手作業で決めている** のは `main.cpp` です。状態が `MainMenu` なら `MenusGUI`
  パッケージのファサード（MVP のメニュー、`MenuModel`/`MenuView`/`MenuGUI`）を描き、
  `Editing`、`Debugging`、`Playing` の間は内部のファサード（`GUIManager` + `DockSpaceGUI`）を
  生かしておきます。E はパネルを隠しますが、ウィンドウや DockSpace を消すわけではありません。
- 内部ウィンドウの保存はすでに解決され、一元化されています：`EditorConfig`
  （`estadoVentanas`）と `obtenerEstadosVentanas` / `restaurarEstadosVentanas`、加えて外観、
  アクティブカメラ、ギズモ、言語、感度。`GUIManager` はそれらのウィンドウのファサードです
  （内部パッケージは `GUI/`）。
- すでに「内向き」の通信（エディター：オプション → シーン／グリッド／背景、`editorConfig` →
  `GUIManager`）と「外向き」の通信（メニュー：メニューのオプション →
  `EditorConfig.apariencia`/`idioma`/`sensibilidad`）があります。
- `subscribe`/`publish`/`unsubscribe` を持つ `EventBus`（`src/Events/EventBus.{h,cpp}`）が
  あり、現在はシーンのイベントに使われています。

## 2. 埋めるべき 2 つの穴

1. **`main` が接着剤になっている**：メニュー↔エディターの遷移や、どのウィンドウを描くかが
   `main.cpp`（`ConsultarCierre`、`Escape`、`menuReflejado`）で決められています。この知識は
   アプリケーションのループではなく、ステートマシン（またはそれを使うコントローラー）に
   あるべきです。
2. **内部の GUI どうしが宣言的にやり取りしていない**：ステータスウィンドウと読み込み
   オーバーレイはすでに独立しています（以前のセッションで指摘済み）が、それ以外はポインターや
   データを直接渡しています（例：「アクティブカメラ」はエディター→プレビューへ、「外観」は
   メニュー→エディターへ）。共通の経路がないので、規模が大きくなるとパッケージが再び結合します。

## 3. 調査した選択肢（インターネット）と評価

### 3.1 「ウィンドウごとに 1 状態」という誤り
よくある誤りは、各ウィンドウをステートマシンの状態にすること（開いたウィンドウ = 1 つの状態）
です。問題は、組み合わせの爆発、意味のない遷移、保存の難しさ（「状態 = {インスペクターが開、
ステータスが閉、...}」をどうシリアライズするのか？）です。ImGui のエディターのコミュニティ
（例：2 つ目の参考エンジン *gkNextEditor*。`EditorInterface` がパネルを統括し、`EditorUiState`
が何が見えているかを保持）は逆を示しています：**ウィンドウの表示状態は状態ではなく、
インターフェースの設定です**。

### 3.2 本格的なエディターすべてに繰り返し現れるパターン（ImGui 1.91 と
参考エディター）
- **UI のグローバルな状態**（アクティブなウィンドウ／表示中のファサード）+ **ウィンドウごとの
  設定状態**（開閉、ドック、サイズ）。ImGui 1.91 はウィンドウ／パネルごとの
  `GetStateStorage()` を導入し、まさにこのための「panel state」を打ち出しています。
  `ImGuiContext` 内のパネルごとの状態で、ビジネスロジックとは切り離されています。
- **描画の入り口は 1 つ**：アプリの状態が `main` の呼ぶファサード（メニューかエディターか）を
  決め、エディター内では各パネルが、`EditorUiState` がそう言えば描かれる関数／オブジェクトに
  なります。
- **Mediator/EventBus** で、パッケージどうしがポインターで互いを知らないようにします。外観の
  エディターはシーンマネージャーが誰かを知る必要がありません。

### 3.3 このプロジェクトに「すでに」合っているもの（作り直し不要）
- `ApplicationStateMachine` = オーケストレーターの種（ファサードの状態）。
- `GUIManager` = 内部 GUI のファサード（ウィンドウの保存をすでに持つ）。
- `MenusGUI`（MVP）= MVP ですでに切り離された外側のファサード。
- `EventBus` = 既存の通信経路。
- `EditorConfig` = 保存の唯一の情報源。

## 4. 提案：GUI のステートマシン + イベントの経路

### 4.1 モデル（変わらないもの）
- `MainMenu`、`Editing`、`Debugging`、`Playing`、`Exiting` はアプリケーションの状態です。
  ウィンドウの表示状態は、シミュレーションのモードとは独立した GUI の設定のままです。

### 4.2 2 つの新しい部品（小さく、既存のものと整合する）

**A) `OrquestadorEstadoGUI` だけがステートマシンに触れ、フレームごとに GUI のファサードを
決めるようにします。** `States` パッケージに置きます（純粋：ImGui/GLFW なしなので、
`EditorConfig` と同じくヘッドレスでテストできます）。役割は次のとおりです：
- ファサードの API と `ApplicationStateMachine` を通してメニューのイベントを受け取る
  （`manejarTeclaEscape` = エディターからの「メニューに戻る」、`iniciarEstudio` = スタート
  メニューからの「スタジオを開始」）、
- それを `ApplicationStateMachine.transitionTo(...)` に反映する、
- `main` がループ内で描画のために問い合わせる `menuDebeEstarVisible()` /
  `escenaDebeCorrer()` を公開する。

**B) 内部の `EditorEventBus`**（既存の `EventBus` を再利用するか、`EditorConfig` から切り離した
型付きのバス）と宣言的なメッセージ：
- `VentanaEstadoCambio(open)` — ステータスウィンドウが自分の表示状態（すでに独立）を更新して
  公開します。
- `AparienciaCambio(perfil)` — メニュー ↔ エディターがポインターなしでプロファイルを共有します。
- `CamaraActivaCambio(id)` — インスペクター／プレビューが知ることができます。
- `IdiomaCambio(locale)` — すべてのラベルが `onLanguageChanged` で更新されます。
- `SensibilidadCambio(valor)` — オプションのスライダーが公開し、main がシーンに適用して保存
  します（フレームごとの読み取りを置き換えます）。
- `ReiniciarConfiguracion` — 「設定をリセット」が公開し、main がプロジェクト名を保ったまま
  全体とプロジェクトの既定値を適用し直します。

最終的なカタログは `EditorEventBus.h` にあります（§4.2B のもの + フェーズ 3 のこの 2 つ。
`VentanaActivaCambio` は将来の `Settings` のために予約）。

各ウィンドウは **必要なものを購読し**、**生み出すものを公開します**。互いにポインターを
渡すことはありません。プロジェクトがすでに部分的に使っている Mediator/Observer のパターンを、
今度は **すべての GUI に対して宣言** したものです。

### 4.3 このプロジェクトにとって最良の選択肢である理由
- **変更は最小、切り離しは最大**：エンジン、シーン、シリアライズには触れません。既存の
  ファサードと `EventBus` に乗るだけです。
- **拡張しやすい**：新しい状態（例：グローバルな `Settings`）の追加 = enum に値を 1 つ +
  `EditorController` に分岐を 1 つ。パネルの追加 = subscribe/publish。
- **保存があいまいにならない**：ウィンドウの状態はステートマシンの状態ではなく、設定のマップ
  （`EditorConfig.estadoVentanas`）のままです。セッションの復元（実装済み）もそのままです。
- **テストしやすい**：`EditorController` とバスは純粋（ImGui なし）なので、`EditorConfig` の
  テストと同じくヘッドレスでテストできます。
- 調査で参照した大規模なエディターがしていること（UI のグローバル状態 + ウィンドウごとの状態 +
  MessageBus）であり、ImGui 1.91 がすでに選んだ方向（ウィンドウごとの状態ストレージ）とも
  一致します。

## 5. 段階的な計画（どの段階も何も壊さない）

1. **フェーズ 0（現在のブランチ、完了）**：`master` の上の `feature/estados-gui` ブランチ、
   メニューの結び付けと設定を最新化。
2. **フェーズ 1 — GUI 状態のオーケストレーター（`feature/estados-gui` で実装）**：
   - 以前は散らばっていた **ルール** をまとめる純粋なクラス **`OrquestadorEstadoGUI`**
     （パッケージ `src/States/`、ヘッドレス、ImGui/GLFW なし）：
     - `manejarTeclaEscape()` — `Editing -> MainMenu` の遷移（以前は `main` のキーボードの
       コールバックにぶら下がっていました）。ガード：すでにメニューにいれば何もしません。
     - `iniciarEstudio()` — メニューが閉じることを求めたとき（ファサードの `ConsultarCierre`）の
       `MainMenu -> Editing` の遷移。要求はフレームごとに 1 回だけ消費されます（新しい
       _double-consume_ ガード）。
     - `menuDebeEstarVisible()`、`escenaDebeCorrer()` — `main` がループで問い合わせる
       フレームごとの判定。散らばっていた `appStateMachine.is(...)` を置き換えます
       （ステートマシンはもう `MenuGUI` パッケージに漏れません）。
   - `main` はファサードの仲介役になります。`MenuGUI` に閉じるかどうかを尋ね、
     オーケストレーター（判断の信頼できる情報源）を呼び、その判定を以前と同じ変更ガード付きで
     `SetMenuActivo(...)` に反映します（毎フレームユーザーをサブビューから追い出さないため）。
   - 確認：ビルド、`ctest`（オーケストレーターのヘッドレステストと `configuracion-tests`）、
     起動して メニュー→スタジオを開始→Escape→メニュー を試す。
3. **フェーズ 2 — `EditorEventBus` でつながった内部 GUI（`feature/gui-internas-bus` で
   実装）**：
   - §4.2B の主要メッセージ 4〜5 個を定義します。すでに
     `src/Events/EditorEventBus.{h,cpp}` にあります：`VentanaEstadoCambio`、
     `AparienciaCambio`、`CamaraActivaCambio`、`IdiomaCambio`、`VentanaActivaCambio`
     （将来の Settings のために予約）。
   - 既知の直接のつながりをバスへ移します：
     - `AparienciaCambio` — メニュー（ファサード `MenuGUI::setApariencia`）がプロファイルを
       公開し、main が購読して ImGui のスタイル + シーンの背景／グリッド + 保存をすぐに適用
       します（以前は毎フレームプロファイルを読み直していました）。スタイルはパレット
       **全体** に適用されます。アクセントはすべての視覚的な役割に注入され、Dear ImGui の
       標準の青みがかった灰色（`FrameBg`、`Tab`/`TabDimmed`、`Border`/`Separator`、
       `TableHeaderBg`、`TextLink`、`DragDropTarget`）はアクセントから導くか中立の灰色に
       なります。`GUI/Tema/TemaEditor.cpp` と `tema-tests` を参照。
     - `IdiomaCambio` — メニューが公開し、main がすぐに保存します。
     - `CamaraActivaCambio` — 「カメラ」ウィンドウの「このカメラを使う（ナビゲーション +
       ビュー）」がオブジェクトを公開し、GUIManager（バスの持ち主）がインスペクター用に
       オブジェクトを選択します（以前は GameScene が `EditorController` を直接呼んでいました）。
     - `VentanaEstadoCambio` — ステータスウィンドウが自分の表示状態を公開します（「X」で
       閉じると `stateGUI` が変わり、他の誰もそれを見ていませんでした）。main がそれを
       `estadoVentanas` に保存します。
   - バスは `GUIManager` が持ちます（`getEditorEventBus()`）。メニュー、シーン、main は
     互いを知らずに公開／購読します。
   - 確認：`eventbus-tests`（ヘッドレス）+ 外観／言語／カメラ／ウィンドウをその場で変え、
     すぐ保存し、再起動して残っていることを確かめる。
4. **フェーズ 3 — メニューのオプションの仕上げ（`feature/fase3-opciones-menu` で実装）**：
   - **`MenuModel` の Observer（`Campo`/`setOnCampoCambio`）**：ファサードが購読し、モデルの
     各変更をバスのイベントに変換します（`MenuGUI::publicarCambio`）。フェーズ 2 の穴を
     埋めます。ビューはモデルを直接変更しますが、今はそれもバスに公開されます（オプション
     ビューの変更がその場でシーン／保存に届きます）。
   - **`SensibilidadCambio`**：スライダーが公開し、main がシーンに適用して全体設定に保存
     します。ループ内での `scene->setSensibilidadCamara(...)` のフレームごとのポーリングは
     削除し、起動時に設定します。
   - **言語がその場で反映**：`MenuModel::traducir(clave)`（es/en の宣言的な辞書）で、
     メニューのラベルを現在の言語で描きます（以前はセレクターを変えても見た目は何も
     変わりませんでした）。*更新：* 現在は `Localizacion/Textos.inc` の上の
     `MenuModel::traducir(Texto::Nombre)` です（`PROJECT_STRUCTURE.ja.md` の
     「テキストと言語」を参照）。
   - **設定のリセット**：オプションの「設定をリセット」ボタン →
     `restablecerConfiguracion()`（モデル）+ `ReiniciarConfiguracion`（バス）。main は
     プロジェクト名を保ったまま（フォルダー／シーンは変わりません）全体とプロジェクトの既定値を
     適用し直します（`EditorConfig::restablecer`）。
   - オプションはパッケージの `README.md` に記載しています。
   - 確認：`menu-tests`（翻訳／リセット／observer）+ `eventbus-tests`
     （+Sensibilidad/Reiniciar）+ `EditorConfigTests`（+`restablecer`）。ctest 10/10。
5. **フェーズ 4 — （将来）上位の状態**：`Settings`/`About` を画面として必要とするなら、同じ
   ステートマシン + オーバーレイで、ファサードに触れずに対応します。

## 6. リスクと対策

- **リスク：`main` を触りすぎると起動が不安定になる。** → フェーズ 1 はフレームごとの描画順を
  そのまま保ち、判断をまとめるだけです。
- **リスク：イベントが多いと流れが読めなくなる。** → メッセージのカタログを小さく（§4.2B の
  もの）保ち、文書化します。バスは型付きで、自由な `std::any` ではありません。
- **リスク：ウィンドウの保存が失われる。** → ウィンドウの状態の唯一の情報源として
  `EditorConfig` を保ちます。ステートマシンから表示状態を導くことは禁止します。

## 7. 調査の資料／参考文献
- Dear ImGui 1.91：*per-window / per-viewport state storage*（`GetStateStorage`）。パネルの
  状態についての公式の方向性。
- 参考エディター（`EditorInterface` + `EditorUiState` のパターン、ファサードを通した関数と
  してのパネル）— 「表示状態 = 設定であり状態ではない」という分け方の指針。
- 古典的なパターン：State、Mediator、Observer/EventBus、Facade（GoF）— どれもプロジェクトに
  部分的に存在しており、この提案は外部の仕組みを持ち込まずにそれらを完成させます。
