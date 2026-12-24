# エディターのコントロールチャンネル

[Español](CANAL_CONTROL_EDITOR.md) · [English](CANAL_CONTROL_EDITOR.en.md) · [Português](CANAL_CONTROL_EDITOR.pt.md) · [Русский](CANAL_CONTROL_EDITOR.ru.md) · [Deutsch](CANAL_CONTROL_EDITOR.de.md) · **日本語**

起動中のエディターは、ローカルのツール（CLI、エージェント、テストスクリプト）
からの要求を受け付け、ウィンドウに触れずにプレイモードとデバッグを操作できます。
開始、一時停止、フレーム送り、キー入力、マウス移動、スクリーンショット、
コンソールの読み取りができます。

---

## 1. 有効化と無効化

- エディターは起動時にチャンネルを開きます。設定は不要です。
- 環境変数 `FUNSHI_CONTROL_EDITOR=0` で無効のままにできます。
- エクスポートしたゲームはチャンネルを開きません。

---

## 2. レジストリとセキュリティ

チャンネルを開くと、エディターは `<FUNSHI_HOME>/registry/engine-control.json`
（CLI が使うのと同じエコシステムのレジストリフォルダー）を書き込みます。

```json
{
  "tool": "engine-control",
  "protocol": 1,
  "host": "127.0.0.1",
  "port": 50123,
  "token": "16進数32文字",
  "pid": 12345,
  "version": "0.6.37"
}
```

- `127.0.0.1` のみ、システムが選んだ UDP ポートで待ち受けます。
- トークンはランダム（128ビット）で、起動のたびに変わります。ファイルはユーザーだけが読めます。
- 正しいトークンのない要求には一切応答しません。
- エディターを通常終了するとファイルは削除されます。プロセスが異常終了した場合は残るため、ツールは使う前に `pid` を確認します。

---

## 3. プロトコル

要求と応答はそれぞれ1つの JSON データグラム（最大 60 KiB）です。

```json
{"version": 1, "token": "…", "id": "7", "cmd": "step", "args": {"frames": 30}}
{"version": 1, "id": "7", "ok": true, "result": {"state": "playing", "paused": true, "framesRun": 30}}
```

- `id` は任意で、応答にそのまま返ります。
- エラー時は `"ok": false` と `"error": {"code": "…", "message": "…"}`。
- 要求はエディターの各フレームの開始時に、1フレームあたり最大64件処理されます。

---

## 4. コマンド

| コマンド | 引数 | 内容 |
|---|---|---|
| `status` | — | 状態：`menu`、`editing`、`debugging`、`playing`。`paused`、プロジェクト、シーン、フレーム、押下中のキー |
| `play` / `debug` | — | プレイモードまたはデバッグを開始（ボタンや F5 と同じ） |
| `pause` / `resume` | — | 一時停止・再開（F6） |
| `stop` | — | シミュレーションを止めて編集に戻る（F7） |
| `reset` | — | シーンの初期状態からシミュレーションをやり直す |
| `step` | `frames`（1〜10000） | 指定フレーム数だけ進めて再び一時停止 |
| `keys` | `hold`、`tap`、`release`（名前のリスト）、`releaseAll` | スクリプト用のキー。スクリプトと同じ名前を使用（`W`、`SPACE`、`LEFT_SHIFT`…） |
| `mouse` | `dx`、`dy`、`button`（`left`、`right`、`middle` または 0〜7）、`action`（`press`、`release`、`click`） | スクリプト用のマウス移動とボタン |
| `screenshot` | `path`（絶対パス） | 表示どおりのウィンドウを PNG で保存 |
| `console` | `limit`（1〜500）、`module`（既定は `Script`、空はすべて）、`contains`、`since`（`play`、`session`、`all`） | コンソールの最新行 |
| `stats` | — | パフォーマンスカウンター：`frame`（直前のフレーム）と `average`（最大 60 フレームの平均）。描画呼び出し、三角形、描画・除外したオブジェクト、影のパスとメッシュ、フレーム・描画・物理の ms、動作中・スリープ中のボディとブロードフェーズのペア。`otherDrawCalls` はエディターのプレビューを数えます。`clusters` は大きなメッシュの部分のうち描画・除外した数です（`dibujado.clusteres`）。`graphics` は実際の OpenGL バージョンと、コンピュート、間接描画、マルチ描画、非同期読み出しの有無 |

`play`、`debug`、`pause`、`resume`、`stop` は `changed` も返します。

---

## 5. フレーム、キー、スクリーンショット

- `step` は指定フレームが終わると応答します。進行中は `status` と `console` 以外のコマンドが `busy` を返します。
- `tap`/`click` のキーやボタンは、シミュレーションが動いたフレームの後に離されます。一時停止中に送っても、スクリプトには一度だけ押された状態で見えます。
- 押したままのキーはシミュレーション停止時に自動で離されます。
- `screenshot` は表示前に、描画済みのフレーム画像を読み取ります。
- `console` は `since=play`（既定）で直近のシミュレーションだけを表示します。ログには以前のセッションも残ります（`since=all`）。

---

## 6. エラー

| コード | 発生条件 |
|---|---|
| `invalid_json`、`invalid_request`、`unsupported_version` | 不正な要求、または別のプロトコルバージョン |
| `unknown_command`、`invalid_args`、`invalid_key` | 不明なコマンド、引数、キー名 |
| `not_in_editor` | プロジェクトが開かれていない（`menu` 状態） |
| `not_simulating` | プレイモードまたはデバッグが必要 |
| `busy` | `step` の実行中 |
| `simulation_stopped` | `step` の途中でシミュレーションが停止した |
| `capture_failed` | スクリーンショットの読み取りまたは保存に失敗 |
| `editor_closing` | 要求の処理中にエディターが閉じた |
| `unavailable` | エディターの準備ができていない、またはシーンにスクリプト入力がない |

---

## 7. CLI からの利用

FunshiEngineCLI には各コマンドに対応するコマンドがあります（`editor.status`、`editor.play`、
`editor.step`、`editor.keys`、`editor.screenshot`、`editor.console`…）。

```bash
FunshiCLI editor.play
FunshiCLI editor.pause
FunshiCLI editor.keys hold=W
FunshiCLI editor.step frames=120
FunshiCLI editor.screenshot output=/tmp/captura.png
FunshiCLI editor.console contains="[Prueba]"
FunshiCLI editor.stop
```

エディターが開いていない場合、CLI は `editor_not_running` を返します。
