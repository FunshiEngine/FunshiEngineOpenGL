# エディターの技術ドキュメント

[Español](DOCUMENTACION.md) · [English](DOCUMENTACION.en.md) · [Português](DOCUMENTACION.pt.md) · [Русский](DOCUMENTACION.ru.md) · [Deutsch](DOCUMENTACION.de.md) · **日本語**

## 11. MotorGrafico/ のフォルダー構成

エンジンはデータを実行ファイルの隣（`{app}/MotorGrafico/`）にまとめます：

```
MotorGrafico/
├── Proyects/
│   └── <proyecto>/
│       ├── Memory/
│       │   ├── Binarios/Scene
│       │   ├── Interfaces/
│       │   ├── ConfiguracionProyecto.json
│       │   └── imgui.ini
│       └── src<proyecto>/
│           ├── modelos/
│           ├── Sonidos/
│           └── Scripts/
├── Configuraciones/
│   └── Configuracion.json        ← global (ultimo proyecto, idioma, las dos
│                                   sensibilidades y la apariencia: tema claro/oscuro,
│                                   modo blanco y negro, acento y fondo)
└── Exportaciones/
    └── <nombreExportacion>/
        ├── <Juego>.exe / <Juego>
        ├── Assets/                ← recursos del proyecto (en la raíz)
        ├── scenes/                ← escenas del juego
        │   ├── Scene.db
        │   └── SceneDir/
        ├── scripts/               ← fuentes de usuario (C++, Java)
        ├── cache/                 ← binarios compilados de scripts
        ├── include/               ← cabeceras del motor (scripts en runtime)
        ├── lib/                   ← deps runtime (.so Linux)
        └── JuegoExportado.json    ← metadatos del proyecto
```

起動時に `EditorConfig::asegurarEstructuraProyecto()` がこの構成を作り、古いプロジェクト
（`MotorGrafico/` の直下にあるもの）を `MotorGrafico/Proyects/` へ、全体の設定を
`Configuraciones/` へ自動で移行します。

## 1. 起動のしかた（ウィンドウの裏にターミナルを出さない）

実行ファイルにターミナルは **不要** です。起動時にコンソール出力（stdout/stderr、cout/cerr、
printf）をすべてログファイルへリダイレクトするので、どのコンソールにも文字は出ません。

- バイナリーを **ダブルクリック**（またはファイルマネージャーで開く）：ターミナルなし。
- **`./ejecutar.sh`**（Linux のみ）：必要ならビルドし、エディターを切り離して（バックグラウンドで）
  起動し、ログに書き込みます。Windows では動きません（`.exe` のない `build/FunshiEngineGL`
  バイナリーを前提とした bash スクリプトのため）。Windows では、下で説明するように
  `build\FunshiEngineGL.exe` を起動するのが同等の方法です。
- **Linux のデスクトップ**（`~/.local/share/applications/` の `.desktop`）：

  ```
  [Desktop Entry]
  Name=FunshiEngineGL
  Exec=/ruta/a/FunshiEngineGL/build/FunshiEngineGL
  Type=Application
  ```

**ターミナルから手動で起動**（`./FunshiEngineGL`）した場合だけ、そのターミナルがプロセスの親に
なります。その場合でも出力はすでにログへ行くので、ターミナルにごみは表示されません。

### 1.1 Windows での起動

Windows のバイナリー（`build\FunshiEngineGL.exe`、コンソールなしの GUI アプリとしてビルド）は
Linux と同じように起動しますが、**作業フォルダー（`cwd`）が重要** です。相対パスのアセット
——特にブラウザーの 36 個のアイコンが入った `Imagenes/` フォルダー——は、まず実行ファイルの隣を、
次に `cwd` からの相対パスを探します。どのパスにも見つからないと、エディターは開いて動きますが
アイコンのグリッドが空になり、手がかりはログの `[IconosGUI]` の行だけです。そのため：

```bat
cd FunshiEngineGL
build\FunshiEngineGL.exe
```

エクスプローラーからダブルクリックで起動しても同じです（`cwd` はプロジェクトのフォルダーです）。
アセットを「自分で見つけてくれる」と期待して別のフォルダーから `.exe` を起動しないでください。
その場合は、ログで `Imagenes/` をどこで解決したかを確認してください。

## 2. ログ

- フォルダー：**実行ファイルの隣** の `logs/`（自動で作られます）。
- ファイル：`FunshiEngineGL_AAAAMMDD_HHMMSS.log`（起動ごとに 1 つ、UTC のタイムスタンプ付き）。
  すでにあれば追記モードです。
- GPU の診断、レンダーの `[diag]` メッセージ、あらゆるエラー（`[MeshRenderer]`、
  `[IconosGUI]` など）が記録されます。

Windows ではバイナリーを GUI アプリ（`WIN32_EXECUTABLE`）としてビルドするので、コンソールは
開きません。出力はやはりログへ行きます。

## 3. エディターの操作

| キー | 動作 |
|-------|--------|
| `E` | エディターの UI のオン／オフを切り替えます。自由移動（オフ）ではカーソルが中央に固定され、隠れます |
| シーン上で `右クリック` を押し続ける | UI を表示したままエディターで移動／見回し（押している間カーソルを捕捉し、離すと元に戻ります） |
| `W` `A` `S` `D` | 前／左／後ろ／右（斜め移動可、正規化済み） |
| `Space` / `左 Shift` | 上／下 |
| `G` | ギズモを **ローカル**（オブジェクトの軸）と **グローバル**（ワールドの軸。オブジェクトと一緒に回転しない）で切り替えます |
| `1` または `T` | ギズモ：移動（Translate） |
| `2` または `R` | ギズモ：回転（Rotate） |
| `3` または `U` | ギズモ：拡大縮小（Scale） |
| `X` `Y` `Z` | 選択中のオブジェクトの軸ガイド（セクション 4b を参照） |
| `F5` / `F6` / `F7` | シミュレーションの開始／一時停止・再開／停止 |
| `Ctrl+S` | プロジェクトをその場で保存 |
| `Ctrl+Z` / `Ctrl+Y` | 元に戻す／やり直す |
| `Escape` | 実行中：ゲームに渡され、シミュレーションは停止しません（`F7` かシミュレーションパネルで停止）。編集中：メインメニューに戻る |

ギズモのモード（ローカル／グローバル）は、エディター上部バーの **「ギズモ」** メニューでも選べ、
プロジェクトごとに保存されます。

## 4. 設定（JSON に保存）

- **マウスルックの感度（カメラ）**：既定は 0.15。スタートメニューの **オプション**（全体設定）で
  調整します。
- **移動の感度（WASD）**：既定は 1.0。スタートメニューの **オプション**（全体設定）でのみ調整
  します。
- **ギズモ**：操作（`gizmoOperacion`）と座標系（`gizmoGlobal`）はプロジェクトごとに保存
  されます（ConfiguracionProyecto.json の `editor` セクション）。
- **外観**（Configuracion.json の `apariencia`、全体）：ライト／ダークのテーマ（既定はダーク）、
  白黒モード、アクセントカラー（RGB）、そして空の 2 色 `fondoSuperior`（天頂）と
  `fondoInferior`（地面）。`radioDifuminado` は地平線のまわりの遷移の半分の幅です。テーマは
  ImGui のパレット全体（`TemaEditor`）と、背景およびグリッドの実効色（`AparienciaUtil`）に
  及びます。

## 4b. グリッド、軸、軸ガイド（エディターのビューポート）

- **「Grilla」** オブジェクトは、シーンを開いたときに存在しなければエンジンが `Grid`
  コンポーネント付きで作ります（`GameScene::asegurarGrilla`）。描かれるのはこのコンポーネントを
  持つ最初のオブジェクトだけで、そのパネルには **表示** と **色** しかありません。グリッドは無限で
  密度は固定です（補助線は `kSeparacionMenor` = 1 単位ごと、主線は `kMultiploMayor` = 5 ごと）。
  コンポーネントの `tam`/`separacion` フィールドは、古いシーンを同じように読めるよう引き続き
  シリアライズされますが、描画には使われません。
- その円の半径はユーザーが選び（オプション -> フェード半径、20〜600、既定 150）、
  `Apariencia::radioDifuminado` としてシーンに届きます。それを不透明な区間とカーブに変換するのが
  `Difuminado`（CPU だけのモジュール）です。開始位置は半径から一定の比率
  （`kProporcionInicio` = 40/150）で求め、半径もそこで範囲内に収めるので、設定の値が壊れていても
  グリッドが地平線を失うことはありません。グリッドと軸ガイドは **同じ** `Difuminado` を
  （分割数を変えて）受け取るので、常に同じ地平線の円で消えていきます。
- `GrillaRenderer` は、カメラを中心とするこの円でグリッドを切り取ります。円は地平線であり、
  描画の限界でもあります。フェードは放射状で頂点ごとです（頂点ごとのアルファを `LineBuilder` が
  端点間で補間）。`dif.inicio` までは完全に不透明で、`dif.fin` で 0 になるよう二次関数的に下がり
  ます。線の太さごとに 1 バッチ（補助線 1 px、主線 2 px、軸 3 px）＝ フレームあたり 3 回の描画です。
- 3 本の軸（X 赤、Y 緑、Z 青）は `GuiaEje::colorEje` から来ます。グリッド、軸ガイド、ギズモで
  共通の規則です。グリッドとガイドは、下にあるものに対するコントラストに合わせてその色を調整します
  （`AparienciaUtil::ejeContraste`）。グリッドにはグリッドの実効色を、ガイドには同じ色（グリッドが
  見えていなければ背景）を基準にするので、白黒モードでは実際の白または黒に対してコントラストを
  測ります。調整は明るさを拡大縮小するので、彩度の高い軸では輝度差の最小値 0.35 に届かないことが
  あります。

- **グラデーションの空**：最初のパス（グリッドやオブジェクトより前）として、全画面三角形と、
  `fondoSuperior`（天頂）と `fondoInferior`（地面）をピクセルの位置ではなく **視線の方向** に
  応じて補間するシェーダーで描きます。フラグメントシェーダーが NDC を遠平面へ逆投影し、カメラを
  引いて正規化するので、空はカメラと一緒に動きます（上を向くと、ピクセルが画面の下側にあっても
  上の色が画面の多くを占めます）。色は `Cielo::coloresEfectivos` で決まり、
  白黒のロジック（テーマに応じて両方とも白／黒）と通常モード（選んだ色を尊重）を適用します。
  このパスは depth test ON + depth mask OFF で、深度を書かずに空がすべてのジオメトリの「後ろ」に
  なるようにします。三角形は `IRenderBackend::drawFullscreenTriangle` で描きます（core profile が
  あらゆる描画に要求する空の VAO はバックエンドが持っています）。
- **スカイボックス（6 面のキューブマップ）**：6 面すべてが割り当てられた `Skybox` コンポーネントが
  表示されていれば、そのキューブマップがグラデーションの代わりになります。面のデコードと
  アップロードは、パスと更新日時の組ごとに 1 回だけです（無効化は `CacheCubemap::claveDeCaras` が
  判断）。失敗した試みはファイルが変わるまで繰り返さず、警告もフレームごとではなくキーごとに
  1 回です。
- 軸ガイド（選択中のオブジェクトの `X`/`Y`/`Z`）は同じフェードの定数を使います
  （`SceneRenderer::dibujarGuiaEje` が `GrillaRenderer` から読みます）。直線がグリッドの線より
  ずっと長いので、分割数は多め（24）です。

## 5. ステートマシンによる移動（Input/EditorInput）

- GLFW のコールバック（キーボード／マウス）は `main.cpp` の外、`src/Input/EditorInput.{h,cpp}`
  にあります。
- `onKey` はキーの状態（PRESS/RELEASE）を **記録するだけ** です。ループは毎フレーム
  `EditorInput::aplicarMovimiento(dt)` を呼び、有効な方向を `[右, 上, 前]` のベクトルにまとめて
  正規化します。斜め（`W+A`、`W+D` など）も 1 軸と同じ速さで動きます。
- 移動が効くのは **Editing** 状態で、ImGui がキーボードを捕捉していないときだけです（テキスト欄に
  入力してもカメラは動きません）。
- カメラのピッチは「ひっくり返らない」よう ±89 度に制限されています（`CameraComponent.cpp` の
  `kPitchMaxGrados`）。

## 6. 「Scene」GameObject（シーンのルート）

各シーンには **「Scene」** というルートオブジェクトがあります（型は `ObjetoEscena`、ジオメトリの
ない `SimpleObject` の派生）。このオブジェクトはシーンの **すべてのエンティティ**（3D オブジェクト、
ライト、カメラなど）の構造上の親です。シーンを開いたり作ったりするときに自動で作られ
（`SceneRegistry::createDefaultRoot`）、他の GameObject と同じようにシリアライズされます（id 0、
メッシュなし）。ブラウザー／インスペクターに表示される階層はこの構造を反映しており、親を指定せずに
作ったオブジェクトは「Scene」にぶら下がります。古いシーンとも互換性があります。メッシュ付きで
保存された古いルートのバイナリーを読み込むと、余ったバイトは読まれずに残り（EOF）、形式を
壊しません。

## 7. オーディオシステム（AudioEngine + AudioSource）

- **AudioEngine**（`src/Audio/`）：専用スレッド（`bucleAudio`）を持つ並行オーディオエンジン。
  ミューテックスで保護したキューでコマンド（`reproducir`、`detener`、`detenerTodo`）を受け取り
  ます。バックエンドは **MiniAudio** です。起動時にオーディオデバイスがなければ、何も壊さずに
  ミュートのままになります（すべての呼び出しが -1 を返します）。
- **AudioSource**（Component）：GameObject に付けます。クリップ名（文字列。プロジェクトの
  `Sonidos/` にあるファイルと一致）、音量（0〜1）、ループ、自動再生を保持します。**Play** モードに
  入ると（`GameScene::sincronizarAudioPlay`）、シーンは各 `AudioSource` に `AudioEngine` を注入し、
  自動再生のものを鳴らします。Play を抜けるとすべて止めます。
- **インスペクター**：`SettingsAudioSource` パネルで、クリップ、音量、ループ、自動再生を編集し、
  エディター内で再生／停止を試せます。
- **保存**：GameObject と一緒に長さ前置き（文字列 + float + bool）でシリアライズされます。古い
  シーンとも互換です（新しいフィールドは末尾で 0/false として読まれます）。

## 8. インターフェース作成ツール（CreadorDeInterfaces）

現在のプロジェクトの `Memory/Interfaces/<名前>.json` に UI アセットを作るエディターのウィンドウ
です（**ウィンドウ > UI 作成** メニューから開きます）。機能：

- **インターフェースの一覧**：プロジェクトのすべてのインターフェースを表示します。クリックすると
  編集領域に読み込みます。
- **ウィジェットの編集**：5 種類——ラベル、ボタン、チェックボックス、スライダー、テキスト入力。
  各ウィジェットに **サウンド**（`Sonidos/` のクリップのドロップダウン）を付けられます。
- **保存**：JSON をディスクに書き込みます。
- **キャンバスで有効化**：下書きのインターフェースが「アクティブ」になり、`CanvasInterface`
  （テスト用のドッキング可能なウィンドウ）に反映されます。
- **ゲームでの使用**：セクション 9（InterfaceComponent）を参照。

JSON の形式：名前、タイトル、幅／高さ（px）、ウィジェットの配列（種類、ラベル、値、サウンド）。
`CanvasInterface` はチェックボックス／スライダー／テキストの状態をリアルタイムに描きます。

## 9. InterfaceComponent（プレイヤーの UI / HUD）

`InterfaceComponent` コンポーネントは **どの** GameObject にも付けられます。フィールドは 1 つ、
**インターフェース名**（`Memory/Interfaces/` のアセット）です。**Play モード** に入ると
（`start == true`）、`GameScene::GUI` は名前が空でない `InterfaceComponent` を持つ最初の
オブジェクトを探し、`CreadorDeInterfaces::activarInterfaz(nombre)` を呼び（アクティブでなければ
JSON を読み込みます）、その `UserInterfaceCustom` を `CanvasInterface` に渡します。Play モードの
キャンバスは **全画面のオーバーレイ**（`setModoPlay(true)`）なので、インターフェースは **メイン
カメラの真正面** に描かれます（ゲームの HUD）。

同じインターフェースがアクティブな間は、編集可能な状態（チェックボックス、スライダー、テキスト）が
フレームをまたいで保たれます（作成ツールの `interfazActiva_` インスタンスが残るため）。

追加するには：インスペクターで右クリック > **インターフェースを追加** > アセット名を編集します。

## 10. ゲームのエクスポート（スタンドアロン配布）

エディターから：メニュー **ファイル > ゲームをエクスポート**（上部バー）。設定用のモーダル
ダイアログが開きます：

| 項目 | 説明 |
|---|---|
| **実行ファイル名** | 最終的なバイナリーの名前（拡張子なし）。 |
| **エクスポートするプロジェクト名** | `MotorGrafico/Exportaciones/` の下のフォルダー名。 |
| **対象プラットフォーム** | Linux（ネイティブ）または Windows（MinGW によるクロスコンパイル）。 |

**エクスポート** を押すと、エンジンは別スレッドで処理します（エディターをブロックせず、ダイアログ
には不確定のスピナーが出ます）：

1. `BUILD_RUNTIME=ON` で一時的な CMake プロジェクトを生成します。エンジンのルートは **ライブラリー
   だけ** をビルドし（エディターの実行ファイルやテストはなし）、`FUNSHI_JAVA=ON` で JNI による
   Java スクリプトのサポートを含めます（プロジェクトの `.java` スクリプトも一緒に運ばれ、実行時に
   動きます）。
2. ライブラリーとゲームの実行ファイルをビルドします。バイナリーは専用のエントリーポイント
   （`main_juego.cpp`）を使い、**エディターのコードを含みません**（GUIManager、MenuGUI、パネル）。
   含むのはゲームのランタイム（シーン、物理、スクリプト、描画、入力）だけです。起動時に隣にある
   `JuegoExportado.json` を読み、そのままゲームモードに入ります。ImGui はランタイム用に（基本的な
   コンテキストで）初期化され、エディターの GUI 基盤は使いません。
3. `MotorGrafico/Exportaciones/<名前>/` に **簡略化した** 構成でパッケージ化します（エディターの
   階層は再現しません）：
   - 実行ファイル（Windows では `<名前>.exe`、Linux では `<名前>`）。
   - ルート直下の `Assets/`（プロジェクトのモデル、テクスチャなど）。
   - プロジェクトのシーンを入れた `scenes/`（`Scene.db` と `SceneDir/`）。
   - ユーザーのソース（C++ と Java）を入れた `scripts/`。
   - コンパイル済みのスクリプトのバイナリー（あれば）を入れた `cache/`。
   - 初回実行時に `BackendCpp` が C++ スクリプトをコンパイルするのに使うエンジンのヘッダーを
     入れた `include/`。
   - Linux ではシステムの `.so`（Bullet、miniaudio、GLFW）を入れた `lib/`。Windows では DLL を
     `.exe` の隣に置きます（ローダーが探す場所です）。
   - プロジェクトのメタデータを入れた `JuegoExportado.json`。
   
   エディターのファイルは **含みません**：`Memory/Interfaces/`、`ConfiguracionProyecto.json`、
   `imgui.ini`、`MotorGrafico/Proyects/` の構成。

エクスポートの実行中、ダイアログは **閉じられません**（X でも「閉じる」でも）。終わると結果を
表示したまま開いており、ユーザーが閉じるまで残ります。

**エクスポートしたゲームの C++ スクリプト：** ソースはプロジェクトと一緒に運ばれ、ゲームを動かす
マシンでの **初回実行時** に、シーンが宣言するクラスで `BackendCpp` がコンパイルします。その
マシンには C++ コンパイラーが必要です（PATH 上の `g++`/`cl`、または変数 `FUNSHI_CXX`）。エンジンの
ヘッダーは `include/` にあります。2 回目以降の実行では、コンパイル済みの成果物を再利用します。

**Windows へのクロスコンパイルの要件：** MinGW のツールチェーン（`x86_64-w64-mingw32-g++`、
`x86_64-w64-mingw32-gcc`、`windres`）と、MinGW 用にビルドされ `find_package` で見つけられる
エンジンの依存ライブラリー（GLFW、Bullet、Assimp、ncurses）。エクスポーターはツールチェーン
（`toolchain-mingw.cmake`）を書き出し、`-DCMAKE_TOOLCHAIN_FILE` で configure に渡します。

**エクスポートしたゲームの起動：**
```bash
# Linux
./MotorGrafico/Exportaciones/MiJuego/MiJuego

# Windows
MotorGrafico\Exportaciones\MiJuego\MiJuego.exe
```

エクスポートしたバイナリーはそのままゲームモードで起動します（ダブルクリック、引数なし）。エンジンの
バイナリーではいつものフラグも使えます。`--proyecto <名前>` はプロジェクトをエディターモードで
開き、`--juego` はマニフェストなしでゲームモードを強制します。
