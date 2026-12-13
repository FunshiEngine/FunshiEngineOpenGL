# MenuGUI パッケージ — エンジンの開始画面（メニュー）

[Español](README.md) · [English](README.en.md) · [Português](README.pt.md) · [Русский](README.ru.md) · [Deutsch](README.de.md) · **日本語**

エンジンの開始メニューを、ソフトウェア設計の良い慣習に沿った堅牢なアーキテクチャで
モジュール化したパッケージです。**責務の分離**（SRP）、レイヤー間の**低結合**、
各クラス内の**高凝集**、**依存性逆転**（DIP）、そしてロジックを書き直さずに画面を
追加するための**開放/閉鎖**（OCP）を守っています。

> 当初は既存メニューを整理しただけでしたが、**フェーズ 3** で実際の機能が加わりました：
> ラベルのライブ翻訳、変更のオブザーバー（バスへの発行）、設定のリセット。
> モデルは今も純粋でテスト可能です（ImGui/GLFW なし）。

## パッケージのファイル

| ファイル | レイヤー | 責務（SRP） |
|---|---|---|
| `MenuModel.h` | **モデル / 純粋なロジック** | ビュー間の状態と遷移 + 設定データ（プロジェクト名、言語）。**ImGui も GLFW も使わない** → テスト・再利用が可能。 |
| `MenuView.h/.cpp` | **ビュー / 表示** | ImGui による描画。モデルを読むだけで、操作は呼び出し元に返します（MVP）。ロジックの判断もドメインデータの所有もしません。 |
| `StartMenuPresenter.h` | **プレゼンター / 橋渡し** | モデルをエンジンの他の部分向けの「メニューが開いている/閉じている」に変換し、外部の変更をモデルへ同期します。描画はしません。 |
| `MenuGUI.h/.cpp` | **ファサード** | パッケージを組み立て、安定した公開インターフェースを提供します。エンジンの他の部分はこれとだけやり取りします。 |
| `README.md` | ドキュメント | このファイル：アーキテクチャ、ルール、拡張ガイド。 |

## アーキテクチャと依存の向き（一方向のみ）

```
                 main.cpp (solo ve la fachada)
                        │  ConsultarMenu / SetMenuActivo
                        ▼
   ┌────────────── MenuGUI (fachada) ──────────────┐
   │  StartMenuPresenter ──► MenuModel ◄── MenuView│
   │  (puente motor)         (lógica)   (ImGui)    │
   └───────────────────────────────────────────────┘
```

- `MenuGUI` → `StartMenuPresenter` → `MenuModel` ← `MenuView`。
- モデルはビューの存在を**知りません**（依存性逆転：ロジックは UI に依存しない）。
- ビューは main の存在を**知りません**（モデルをポインターで知っているだけ）。
- main はパッケージの内部クラスを**知りません**（ファサードが隠蔽します）。

## `MenuModel` の契約

```cpp
enum class Vista { Principal, Opciones, ConfigProyecto, Ninguna };

void mostrarMenu();        // abre el menú (Vista::Principal)
void iniciarEstudio();     // cierra el menú (Vista::Ninguna)
void abrirOpciones();
void abrirConfigProyecto();
void volver();             // de Opciones/ConfigProyecto → Principal

bool estaVisible() const noexcept;
Vista getVista() const noexcept;
// datos: nombreProyecto (get/set), idioma (get/set), idiomas (get),
// sensibilidadCamara (get/set, multiplicador del mouse look en Opciones),
// traducir(Texto::Nombre) (texto de Localizacion/Textos.inc en el idioma activo),
// setOnCampoCambio(observer) y restablecerConfiguracion() (reset de opciones)
```

遷移はすべて列挙型 `vista` への単純な代入です。

## 画面（動作は従来どおり）

| ビュー | 内容 |
|---|---|
| `Principal` | 中央のカード：ロゴ、名前、バージョン。**現在のプロジェクト** ボックス（名前、2D/3D の種類、最終更新日。未選択ならヒント）と「スタジオを開始」ボタン（プロジェクトがないと無効）。アイコンと説明付きの「プロジェクトの設定」「オプション」「終了」の行。 |
| `Opciones` | タイトル「オプション」、言語を含む **一般** ボックスと、セグメント化されたタブ（オーディオ、外観、操作、ショートカット、プロジェクト）。各タブは下端まで伸びるボックス。「戻る」は下部中央。 |
| `ConfigProyecto` | 左に「プロジェクトの設定」ボックス（プロジェクトを作成、プロジェクト（件数付き）、プロジェクトをインポート）と下部の「戻る」。右に選んだセクション：2D/3D のカードと **プロジェクト情報** ボックス（名前と「プロジェクトを作成」ボタン。ポップアップなし）、プロジェクトの一覧（ダブルクリックで開く、右クリックで名前変更・削除）、またはインポート。 |
| `Ninguna` | メニュー非表示 → エディターが動作（「スタジオを開始」と同じ）。 |

## メニューのオプション（オプション画面）— 即時反映と保存

| オプション | 即時の効果 | 保存 | チャネル / テスト |
|---|---|---|---|
| **言語**（`setIdioma`） | メニューのラベルがすぐに翻訳されます（`MenuModel::traducir`） | 変更時に**全体**設定へ（`guardarGeneral`） | `IdiomaCambio`、`menu-tests`（翻訳） |
| **カメラ感度**（`setSensibilidadCamara`） | スライダーを離したときにシーンへ適用（マウスルック） | 変更時に**全体**設定へ | `SensibilidadCambio`、`eventbus-tests` |
| **外観** | ImGui のスタイル全体（テーマ、全ロールへの RGB アクセント、既定の青みがかったグレーを中立グレーへ）、ビューポートの背景とグリッドを即時に | 変更時に**全体**設定へ | `AparienciaCambio`、`eventbus-tests` と `tema-tests`（アクセントの網羅） |
| **外観をリセット** | プロファイルを初期値に戻します | **全体**設定 | 既定プロファイル付きの `AparienciaCambio` イベント、`menu-tests` |
| **設定をリセット** | 言語/感度/外観を初期値に戻し、プロジェクトの状態（ウィンドウ、ギズモ、カメラ）も戻します | 全体 + プロジェクトを即時に | `ReiniciarConfiguracion`、`menu-tests`（リセット）と `EditorConfigTests`（`restablecer`） |

フローのルール：
- モデルの変更（ビューまたはファサードから）はすべて `MenuModel::Campo` に通知されます。
  ファサードはそのフィールドをバスのイベントに変換し（`MenuGUI::publicarCambio`）、
  **main** がシーンに適用して保存します。ビューはバスを知りません。
- **プロジェクト名**はリセットしても保持されます。名前がフォルダー/プロジェクト
  （`src<名前>` + `Memory`）を決めるため、リセットでプロジェクトが変わってはいけません。
- テキスト：ビューには 1 つも書かれていません。すべて `Localizacion/Textos.inc`
  （言語ごとに 1 ブロック、位置は `numeroIdioma * N + texto`）から取ります。
  コンボの言語一覧もそこから作られます。`doc/PROJECT_STRUCTURE.ja.md` の
  「テキストと言語」を参照してください。
- 保存：`apariencia`、`idioma`（コード `es`/`en`/...）、`sensibilidadCamara` は
  **全体**設定に、`estadoVentanas`、`gizmoOperacion`、`camaraActivaId` は
  **プロジェクト**設定に入ります（`EditorConfig` を参照）。

## `main.cpp` との統合

`main` はもう GUI クラスの内部状態を見ません。ファサード `MenuGUI` とだけやり取りします。

```cpp
MenuGUI menu(window);          // ensamblado por inyección de la ventana

// en el bucle principal:
const bool menuAbierto = menu.ConsultarMenu();
if (menuAbierto) {
    menu.SetMenuActivo(true);
    menu.ConsultarCierre();    // "Iniciar Estudio" → cierra (consumo único)
} else {
    menu.SetMenuActivo(false); // mantiene el modelo en Ninguna
}
```

ステートマシン（`src/States/ApplicationStateMachine.h`、`MainMenu`/
`Editing`）が遷移の**唯一の正しい情報源**として引き続き使えます。
ファサードはメニューの状態を伝えるだけです。

## 拡張のルール（今後のためのガイド）

1. **新しい画面**：(a) `MenuModel::Vista` に新しい値、(b) モデルに遷移メソッド、
   (c) `MenuView::contentGUI` の `switch` に新しいケース + 描画メソッド。
   OCP：既存のロジックは書き直しません。
2. **新しいデータ源**（例：プロジェクトのパス）：`MenuModel` にプロパティ
   + アクセサー + `StartMenuPresenter` からの同期（ビューからは決して行わない）。
3. **`MenuModel` は ImGui/GLFW から独立したままにすること** — それがロジックを
   テスト可能に、UI を交換可能に保ちます。
4. ビューは ImGui を前提にしてかまいません（それが役割です）が、パッケージ外の
   エンジンのヘッダーをインクルードしてはいけません。
5. メニュー状態への外部からの変更（開閉、データ）は `MenuGUI`（ファサード）を通して
   入れます。内部クラスを直接変更してはいけません。
