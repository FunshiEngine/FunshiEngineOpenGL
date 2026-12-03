# DocuTecnicoBugs — ツールの制限による不具合の技術記録

[Español](DocuTecnicoBugs.md) · [English](DocuTecnicoBugs.en.md) · [Português](DocuTecnicoBugs.pt.md) · [Русский](DocuTecnicoBugs.ru.md) · [Deutsch](DocuTecnicoBugs.de.md) · **日本語**

> **目的**：原因がコードの論理的な誤りではなく、**外部ツール**（ファイルシステム、コンパイラー、グラフィック API、依存ライブラリー、OS など）**の制限、わかりにくい振る舞い、遅延** にある不具合を記録します。エージェント（と人間）がパターンを見分け、既知の対策を適用し、解決済みのことを調べ直さずに済むようにするためのものです。

---

## 1. 第 1 の概念：**ファイルシステムの `mtime` の遅延によるキャッシュ無効化の遅れ**

### 1.1 問題の説明
`std::filesystem::remove/remove_all` でファイルやフォルダーを削除しても、一部のファイルシステム／OS／構成では **親ディレクトリーの `mtime`（更新時刻）がすぐには更新されません**。そのため、ディレクトリーを読み直すかどうかを `mtime` の比較で決めるキャッシュの無効化が壊れます。

### 1.2 症状
- **最初の削除の後に UI が更新されない**（「幽霊」の項目が見えたまま）。
- 項目は **ウィンドウを切り替えたとき**、**別のファイルを作ったとき**、**手動で再スキャンを強制したとき**（`mtime` を更新するか、別の経路でキャッシュを無効にする操作）に消えます。
- コンソールにエラーはなく、削除は **ディスク上では成功しています**。

### 1.3 根本原因
```cpp
// Lógica de cache típica (vulnerable):
const auto mtime = FileManager::mtimeDirectorio(path);
if (path != cacheCarpeta || mtime != cacheMtime) {
    // Re-lee directorio
} else {
    // Usa cache ANTIGUO → muestra entrada borrada
}
```
`std::filesystem::last_write_time(dir)` は、不定の時間（FS/OS によりミリ秒から数秒）にわたって **削除前の値** を返すことがあります。

### 1.4 正規の解決策（パターン R7 — 明示的な無効化）
**変更を加える操作の直後に、読み直す前に、キャッシュの無効化を強制します**：

```cpp
// En contentGUI() / equivalente, ANTES de recorrer()/re-leer:
if (!archivoAEliminarConfirmado.empty()) {
    fileManager->eliminarArchivo(archivoAEliminarConfirmado);
    // >>> INVALIDACIÓN EXPLÍCITA <<<
    cacheCarpeta.clear();
    cacheMtime = std::filesystem::file_time_type{}; // epoch = "nunca visto"
    archivoAEliminarConfirmado.clear();
}
if (!carpetaAEliminarGridConfirmada.empty()) {
    if (fileManager->eliminarCarpeta(carpetaAEliminarGridConfirmada)) {
        sel->contadorCambios++; // rescanea árbol
    }
    // >>> INVALIDACIÓN EXPLÍCITA <<<
    cacheCarpeta.clear();
    cacheMtime = std::filesystem::file_time_type{};
    carpetaAEliminarGridConfirmada.clear();
}

recorrer(destFolder); // Ahora SÍ re-lee porque cache inválido
```

**要点**：無効化は **同期的で決定的であり、FS に依存しません**。

---

## 2. 第 1 の概念の既知の事例の記録

| # | 場所 | 操作 | ツール/FS | 適用した修正 | コミット |
|---|-----------|-----------|----------------|--------------|--------|
| 1 | `ContentFolderInterface::contentGUI()` | ファイルの削除（グリッド） | `std::filesystem` / NTFS / MSYS2 | 手動の無効化 `cacheCarpeta.clear()` + `cacheMtime = {}` | `feat(gui): eliminar archivos y carpetas desde el grid del explorador` |
| 2 | `ContentFolderInterface::contentGUI()` | フォルダーの削除（グリッド） | 同上 | 同上 + ツリー用の `contadorCambios++` | 同上 |
| 3 | `TreeFilesInterface::contentGUI()` | フォルダーの削除（ツリー） | 同上 | すでにパターン R7 を使用：遅延した `carpetaAEliminar` + `contadorCambios` による再スキャン | 以前から |
| 4 | `SoltarEnCarpeta.h` + `ContentFolderInterface` | **パネル間のドロップ**（グリッド → ツリー／グリッド → 別フォルダーのグリッド） | `std::filesystem` / NTFS / MSYS2 | 常に `contadorCambios++`（ファイルでもフォルダーでも）+ 移動元 **と** 移動先のグリッドのキャッシュの明示的な無効化（`cacheCarpeta.clear(); cacheMtime = {}`） | `fix(explorador): invalidar cache grid al mover entre paneles` |
| 5 | `ContentFolderInterface::initGUI()`（「Copy Exist File」メニュー） | システムのファイルを表示中のフォルダーにコピー | `std::filesystem` / NTFS / MSYS2 | コピー後にグリッドのキャッシュを明示的に無効化（`invalidarCache()`） | `feat(explorador): arrastrar y pegar archivos del sistema` |
| 6 | `ContentFolderInterface::contentGUI()` | システムのファイルのインポート（ウィンドウへのドラッグ、または Ctrl+V での貼り付け） | 同上 | `ImportarArchivos::pegar` + 明示的な `invalidarCache()`。フォルダーをコピーしたときだけ `contadorCambios++`（ファイルはツリーに出ない） | 同上 |

> **注**：`TreeFilesInterface` に **この不具合がなかった** のは、そのパターン R7 がすでに `contadorCambios++` → `refrescarArbol()` → ツリーの完全な作り直し（ディレクトリーの `mtime` を使わない）を強制していたからです。不具合は、このロジックを `ContentFolderInterface` に写したとき、**グリッドのキャッシュの明示的な無効化を移さなかった** ことで生まれました。

---

## 3. エージェント向けガイド：この種の新しい不具合を記録する方法

### 3.1 このテンプレートを使うとき
不具合が次の条件を **すべて** 満たすときに使います：
- [ ] 操作 **自体は成功している**（ファイルは削除済み、コンパイル OK、描画呼び出しは送信済みなど）。
- [ ] 失敗は **目に見える／潜在的**：UI、テスト、ログが古い状態を示す。
- [ ] 状態は外部の更新を強制したとき（フォーカスの変更、リサイズ、新しい操作、タイマー）**だけ** 直る。
- [ ] 原因は自分のロジックではなく、**外部 API（FS、GPU ドライバー、コンパイラー、JNI など）の遅延や結果整合性** にある。

### 3.2 記入の形式（§2 の表の末尾に追加）

```markdown
| N | <Archivo::Método> | <Operación> | <Herramienta/FS/SO> | <Fix> | <Commit/PR> |
```

### 3.3 対策のチェックリスト（閉じる前に適用）
- [ ] 古いデータを保持している **キャッシュ／中間状態を特定する**。
- [ ] そのキャッシュを **変更を加える操作の直後に**、同じフレーム／実行コンテキストの中で **明示的に無効化する**。
- [ ] 重要な無効化について、外部ツールの **`mtime`、タイムスタンプ、コールバック、イベント、ポーリングに頼らない**。
- [ ] **テストする**：操作 → 同じフレームでの目視確認／assert → ユーザーの追加操作なし。
- [ ] パターン、場所、修正を添えてこのファイル（§2）に **記録する**。

---

## 4. 関連するパターン（相互参照用）

| パターン | 説明 | 場所 |
|--------|-------------|------------|
| **R7 — 確認付きの遅延削除** | パスをキューに入れる → モーダルで確認 → 走査の外／次の安全な段階で削除 | `TreeFilesInterface`、`ContentFolderInterface` |
| **ディレクトリーの `mtime` によるキャッシュ（R5）** | パスか `mtime` が変わったときだけ読み直す。FS の遅延に弱い | `ContentFolderInterface::recorrer()` |
| **変更後の明示的な無効化** | `remove/remove_all/write` の後に `cache.clear(); timestamp = {};` | **この文書** |
| **変更カウンター（`contadorCambios`）** | 複雑な構造（ツリー）の再スキャンを強制する単純な合図 | `FileSelection`、`TreeFilesInterface` |
| **R8 — パスを決め、書き込みを試す** | 移動先が書き込めると仮定しない。ファイルを作って消して試し、失敗したらユーザーのデータフォルダーを使って警告する | `ProjectPaths::directorioBase()`（§6.4 を参照） |
| **R9 — 位置移動のある構造化テキストはバイナリーで** | 読み手が読み直し（先読み／peek）のために `seekg(tellg())` を使うなら、**バイナリー** で開いて行を正規化する（`\r` を削る）。テキストモードでは Windows の CRT が CRLF を変換し、オフセットが正確なバイト数でなくなる | `SceneSerializer::load()` + `getlineLimpio()`（§7.4 を参照） |
| **R10 — エンコーディングのフラグはデータと一緒に運ぶ** | API がフラグ（`CREATE_UNICODE_ENVIRONMENT`）でエンコーディングが決まるブロック／文字列を受け取るなら、フラグは呼び出し側ではなく、データを受け取る関数の **中で** 決める | `Proceso::lanzar()`（§8.4 を参照） |
| **R11 — 決めるのは成果物の新しさで、要求する側の状態ではない** | 出力を書き直す前に **ファイル** の時刻で判断する（存在し、ソースより古くない）。プロセスに読み込まれた `.dll` は Windows では書き直せない | `BackendCpp::compilarYCargar()`（§9.4 を参照） |
| **R12 — 描く側が自分の VAO を持つ** | core コンテキストでは、パスが属性を読まない（`gl_VertexID`）場合でも、すべての `glDraw*` に VAO のバインドが必要。VAO は呼び出し側ではなくバックエンドが作ってバインドする | `OpenGL3Backend::drawFullscreenTriangle()`（§10.4 を参照） |
| **R13 — データのルートにあるエンジンのフォルダーはすべて予約名** | 「ルートにあるもの」を移す互換性のための移行は、エンジンのフォルダーまで持っていく。後からではなく、フォルダーを作るときに予約を宣言する | `ProjectPaths::esReservado()`（§11.4 を参照） |
| **R14 — 埋め込まれた値はヒントであって真実ではない** | CMake が埋め込むもの（コンパイラー、ヘッダー、ツールチェーンのパス）はビルドしたマシンのもの。使う前に存在を確認し、優先される環境の上書きを用意し、マシン上でツールを探し、PATH で解決できる名前に落とす | `BackendCpp::compilador()`、`vcvars64EnRaices()`（§12.4 を参照） |
| **R15 — パスの比較ではネイティブの区切りが決め手** | `std::filesystem`（または `PATH_SEP`）でパスを組み立てると、そのプラットフォームの区切りになる。Windows では `base / "logs"` は `/logs` ではなく `\logs`。`/` の文字列と比べるテストは Linux でしか通らない。`(fs::path(base) / ...).string()` と比べるか、テスト対象のコードと同じ道具で計算し直す | `tests/EditorConfigTests.cpp`（`RutasLog::candidatas` と `relativizarRuta` のブロック） |
| **R16 — `mtime` の分解能は FS ではなくツールチェーンで決まる** | NTFS は mtime を 100ns で記録するが、MinGW の CRT での `std::filesystem::last_write_time` の読み取りは `stat`（1 秒）から来ており、その setter はディレクトリーに効かない。保存した印と同じ秒内の作成はそこでは観測できないが、MSVC（FILETIME）ではできる。判断のために mtime を比べる側（ポーリング、キャッシュの無効化、ホットリロード）は 1 秒未満に頼ってはならず、その比較を試すテストは両方の分解能で変化が見えるようにするか、制限を確認する | `FileSystemWatcher`（ポーリングによる代替）、`tests/FileManagerTests.cpp`（ポーリングのブロック） |
| **R17 — 自分のバイナリーはサブプロセスでもある** | マルチプロセスのエンジン（CEF）は **同じ実行ファイル** を `--type=...` 付きで起動し直す。`CefExecuteProcess` はログ／ウィンドウ／GL より前、`main` の最初で実行する必要がある。プロセスがサブプロセスでなければ -1 を返し、エンジンは続行する。ここで止めないと、サブプロセスがメインのプロセスと並行してエンジンの初期化をすべて始めてしまう | `main.cpp` と `main_juego.cpp` の `WebUIRuntime::ejecutarSubproceso`（§13.4 を参照） |
| **R18 — 構成に依存するものは構成ごとに生成する** | マルチ構成のジェネレーター（Visual Studio、Ninja Multi-Config）は生成物を構成ごとに 1 回評価する。構成に依存するもの（バイナリーのパス、`$<TARGET_FILE:...>`）は 1 つの共有ファイルには置けず、置くと CMake が `Evaluation file to be written multiple times with different content` で中断する。ファイルは `.../$<CONFIG>/...` に置き、利用側の include はその構成のフォルダーを指す | `FunshiEngineGL/CMakeLists.txt`（テスト用プラグインの生成ヘッダー。§14.4 を参照） |
| **R19 — 型は定義と前方宣言で同じ class-key で宣言する** | MSVC はシンボル名に class-key（`class`/`struct`）を含める。あるヘッダーが一方のキーで型を前方宣言し、別のヘッダーが他方のキーで定義すると、定義と参照の名前が変わり、コードが同じでもリンクが LNK2019 で失敗する（GCC と Clang は無視する）。前方宣言は定義のキーを写し、それを予告する警告（MSVC の C4099、GCC と Clang の `-Wmismatched-tags`）はエラーにする | `FunshiEngineGL/src/Rendering/MeshRenderer.h`、`FunshiEngineGL/src/Rendering/DibujoModelo.h`（§15.4 を参照） |
| **R21 — RTTI ではなくライブラリー自身の型で識別する** | 型情報なしでコンパイルしたライブラリー（MSVC の `/GR-`）は、typeinfo へのポインターを持たない仮想関数表を出す。`dynamic_cast` はそのポインターを読み、プロセスは `__RTDynamicCast` 内の *access violation* で落ちる。vcpkg の Bullet のパッケージはわざとそうビルドされている（`rtti` の feature が反転している）。クラスを見分けるには、ライブラリー自身の API（Bullet では `getShapeType()` が返す「shape type」）と、確認後の `static_cast` を使う | `FunshiEngineGL/src/Objetos/Componentes/Colliders/TiposShapeBullet.h`（§17.4 を参照） |
| **R22 — ディスクから読んだ長さはすべて範囲内に収める** | ブロックの長さはファイルが決める。それをそのまま確保のサイズに使うと `std::length_error` が投げられるかメモリーを使い果たし、どちらも `std::terminate` で終わる。長さはすべて型ごとの上限で制限 **し**、ストリームに残っている内容と照合する。不正なデータはエラーで読み取りを止め、決して強制終了しない | `FunshiEngineGL/src/Herramientas/LimitesSerializacion.h`（§18.4 を参照） |
| **R23 — 保存したデータよりタグが優先** | `std::variant` が持てる有効な選択肢は 1 つだけ。保存後にフィールドの型が変わると、保存した値はもう解釈し直せず、読むと `std::bad_variant_access` が投げられる。名前で対応付けるとき、タグがフィールドのタグと一致しなければ、フィールドの既定値を使う | `FunshiEngineGL/src/Behaviour/Reflection/BehaviourReflection.cpp`（§19.4 を参照） |
| **R24 — イテレーターを進めるのは増分の節で** | 連結リストのループで本体の最後で進めると、`continue` がそれを飛ばし、ループは同じ要素で永遠に回る。`for` の増分の節で進めれば、本体のどの文もそれを飛ばせない | `FunshiEngineGL/src/Rendering/SceneRenderer.cpp`（§20.4 を参照） |
| **R25 — 利用可否の問い合わせは読み込みの結果そのもの** | 関数ポインターの読み込みが 30 個の関数を確認し、利用可否の問い合わせが 1 つしか見ないなら、読み込みに失敗したのに問い合わせは問題なしと答える状態がありうる。エンジンは null ポインターを呼ぶ。問い合わせは読み込みの結果を返す | `FunshiEngineGL/src/Rendering/Backend/GLFuncs.h`（§21.4 を参照） |
| **R26 — フレームはきれいな状態で始まる** | 色と深度を消去せずにフレームバッファーに描くのは、ドライバーが深度バッファーを 1.0 にしておいたと仮定すること。すべてのドライバーがそうするわけではない。すると深度テストが描いたものをすべて捨て、ウィンドウはエラーも警告もなく黒いままになる。毎フレーム、外観プロファイルの色で色と深度を消去し、エディターとエクスポートしたゲームは同じ補助関数を使う | `FunshiEngineGL/src/Rendering/FondoEscena.h`（§22.4 を参照） |
| **R27 — 別のツールしかコンパイルしないものは、エンジンでもコンパイルする** | 別のツールがコンパイルする（エクスポーターが独自のプロジェクトを生成する）ためにエンジンのビルドが除外する翻訳単位は、テストスイートでも CI でもコンパイルされないまま残る。そのエラーはユーザーがエクスポートしたときに、エクスポートしたプラットフォームでだけ現れる。エンジンはそれを専用のターゲットでコンパイルし、生成されるツールは作業用ビルドのフラグを引き継がず、必要なフラグを自分で宣言する | `FunshiEngineGL/CMakeLists.txt`（`runtime-compile-check` ターゲット）と `FunshiEngineGL/src/Exportador/GameExporter.cpp`（§23.4 を参照） |
| **R28 — 操作の結果は保持して表示する** | UI が「実行中」のフラグで何を描くか決めると、最後のメッセージ（成功またはエラー）は操作の実行中しか描かれない。終わるとフラグが消え、フォームが再び現れ、ユーザーには失敗も確認も見えない。操作の状態は明示的な段階（設定 → 実行中 → 結果）を持ち、UI は段階が示すものを描く。以前の拒否の理由は状態に残り、操作に必要なデータは、それを開ける **すべての** 経路から届く | `FunshiEngineGL/src/Exportador/EstadoExportacion.h`（§24.4 を参照） |
| **R29 — 依存関係の閉包は推移的** | 実行ファイルがあるライブラリーをインポートし、そのライブラリーが別のものをインポートするなら、両方が実行ファイルの隣に必要。直接の依存だけをパッケージにすると、プロセスはそこにないライブラリーをシステムに求めることになる | `FunshiEngineGL/src/Exportador/ImportacionesPE.h`（§25.4 を参照） |
| **R30 — コンパイルする操作ごとに専用のディレクトリー** | 固定名の作業ディレクトリーは、最初の操作がまだ動いている間に 2 つ目のコンパイル操作によって空にされ、最初の操作は自分のコードではないエラーで失敗する。ディレクトリーはアトミックに確保し、使い捨てにする | `FunshiEngineGL/src/Exportador/GameExporter.cpp`（§26.4 を参照） |
| **R31 — 契約の裏にプラットフォームごとの読み手** | システムのファイルのクリップボードはテキストではない。Windows はバイナリーの `CF_HDROP` ブロックを、Linux は `text/uri-list` を公開する。ドメインは契約にパスを求め、各プラットフォームが自分の形式を変換する。変換はクリップボードなしでテストできる純粋な関数に置く | `FunshiEngineGL/src/FileManager/PortapapelesParsers.h`（§27.4 を参照） |
| **R32 — システムがキューに入れ、ビューが取り出す** | ファイルのドロップは、ウィンドウのライブラリーがフレームの外のイベントループで渡す。その時点ではビューはどのフォルダーを表示しているかまだ知らない。サービスがパスをキューに入れ、ビューは移動先がわかる自分のフレームでそれを取り出す | `FunshiEngineGL/src/FileManager/ReceptorDropGlfw.h`（§28.4 を参照） |

---

## 5. 指針となる原則

> **「ツールが知らせてくれるのを待つな。自分が管理する状態は自分で無効にせよ」**

コードが外部のリソース（FS、GPU、子プロセス、ネットワーク）に **書き込む** とき、そのリソースがいつ変わったかの信頼できる情報源は **あなた** です。キャッシュは次のフレームでも、コールバックでも、タイマーでもなく、**書き込んだその場所で** 無効にしてください。

第 2 の概念（§6）は同じ考え方を反対側から当てはめます：**外部のリソースについて何も
仮定しない**。書き込みが知らせなしに失敗しうるなら確認し、パスが書き込めない可能性が
あるなら、その上にすべての作業を積み上げる前に試します。

---

## 6. 第 2 の概念：**インストール先のディレクトリーで書き込みが拒否される**

§1 の概念とは違い、ここでは操作が **成功しません**。理由は、プロセスに移動先のパスへの
書き込み権限がないことです。原因が遅延ではなく、昇格して動くインストーラーと昇格しない
実行ファイルの組み合わせと Windows の権限モデルにあるため、別に記録します。

### 6.1 問題の説明

エンジンはユーザーのデータ（プロジェクト、シーン、設定、`imgui.ini`）を **すべて**
`<directorioEjecutable>/FunshiEngine-DATA` に保存していました。Windows のインストーラーでは
これが `C:\Program Files\FunshiEngineGL\FunshiEngine-DATA` になり、プロセスはそこに
**書き込めません**。

### 6.2 症状

- エンジンでの起動、移動、読み込みは普通に動きます（読み込みは失敗しません）。
- プロジェクトの作成、設定の保存、シーンの保存は **目に見えるエラーを出しません**。
  メモリー上の状態は変わりますが、開き直すと何も残っていません。
- 目に見える症状は後から別の経路で現れます。スクリプトのインスペクターを開くと、エンジンは
  `std::bad_variant_access`（`std::get: wrong index for variant`）で落ちていました。原因は、
  エンジンが **書いたと思っていたもの** と実際にディスクにあるものの食い違いで、それが
  `SerializeField` のツリーをずらしていました。
- ユーザーのフォルダーにある開発用のビルドでは **何も再現しませんでした**。そこでは書き込める
  からです。

### 6.3 根本原因

それぞれは無害に見え、合わさると扉を閉ざす 3 つの事実でした：

| # | 事実 | 結果 |
|---|-------|--------------|
| 1 | `.iss` の `PrivilegesRequired=admin` | インストーラーは管理者として動き、`Program Files` にインストールする。 |
| 2 | `.iss` が **`Permissions:` の指定なしに** `{app}\FunshiEngine-DATA` を作る | フォルダーは `Program Files` の ACL を継承する。`Users` には読み取りと実行があり、書き込みは **ない**。 |
| 3 | `.exe` に `requestedExecutionLevel` のマニフェストがない | エンジンは昇格せずに通常のユーザーとして動くので、その権限を持たない。 |

さらに悪いことに、**書き込みの戻り値を確認する呼び出し元がありませんでした**
（`crearArchivo`、`guardarGeneral`、`saveScene`、… は `bool` を返し、無視されていました）。
そのため失敗はエラーとして報告されず、黙ったままでした。

現在のインストーラーは **ユーザー単位** です（`PrivilegesRequired=lowest`。これにより
Inno Setup は `{autopf}` を `%LOCALAPPDATA%\Programs` に対応させます）。そのため実行ファイルの
フォルダーはプロファイル内にあり、新しいインストールでは問題は再現しません。3 つの事実は
別の経路（`Program Files` にエンジンをコピー、読み取り専用でマウントしたデータフォルダー、
昇格したプロセス）では今も起こりうるので、次の節のパターンは通常の道筋ではなく安全網として
残しています。また、エンジンは実際に書き込みを試してルートを決めるので、移動先の変化は自動で
検出されます。`{app}` に書き込めなくなれば、何もしなくてもデータはユーザーのフォルダーに
行きます。

### 6.4 正規の解決策（パターン R8 — パスを決め、書き込みを試す）

**移動先のディレクトリーが書き込めると仮定しない。試して、代替案を持つ。** 確認は存在や
読み取り可否ではなく、本当の書き込みでなければなりません。`Program Files` ではフォルダーが存在し
読めるのに、中には何も作れないからです。

```cpp
// NO alcanza: la carpeta existe y es legible, pero escribir falla.
if (fs::exists(dir)) return dir;

// Sí alcanza: se abre y se cierra un archivo; se borra acto seguido.
std::error_code ec;
fs::create_directories(fs::path(dir), ec);
if (ec) return fallback;
const fs::path prueba = fs::path(dir) / ".funshi_prueba_escritura";
{
    std::ofstream salida(prueba, std::ios::binary | std::ios::trunc);
    if (!salida.is_open()) return fallback;
}
fs::remove(prueba, ec);
return dir;
```

補足のルール：

- 呼び出しごとではなく **プロセスごとに 1 回決める**。試験はディスクに触れ、答えはプロセスの
  生存期間中ずっと同じです。
- 関数スコープの `static` で **判断をキャッシュする**。
- 場所の変更をユーザーが手探りで見つけるのではなく、コンソールやステータスバーで知らせられる
  よう、**代替案が働いたかを公開する**（`datosEnRutaDeUsuario()`）。
- **上書きせずに移行する**：以前のパスにデータがあれば、**移動先が空の場合だけ** コピーし、既存の
  ものの上には決して書きません。
- 移動先のパスが信頼できないときは **書き込みの戻り値を確認する**。ルール R7 は引き続き有効ですが、
  「書いたのに何も起きなかった」ケースはカバーしません。
- **代替案に頼る前に、パスを書き込めるようにすることを優先する**：ユーザー単位のインストール
  （`PrivilegesRequired=lowest`）なら移動先はユーザー自身のものになり、ついでに UAC もなくなります。
  移動先は誰も決めていないのに変わりうる（読み取り専用でマウントしたフォルダー、別の場所への
  コピー、昇格して動くプロセス）ので、このパターンは引き続き必須です。
- **実行ファイルなしで判断を試せるようにする**：2 つの候補の選択は、キャッシュなしでパスを引数に
  取る `ProjectPathsDetalle::elegirRaizDeDatos` に切り出したので、テストは偽のパスで試せます。
  「書き込めない」は通常のファイルの下のパスで模擬します。Linux でも Windows でも同じように失敗し、
  権限に依存しません。

### 6.5 事例の記録

| # | 場所 | 操作 | ツール/OS | 適用した修正 | コミット |
|---|-----------|-----------|----------------|--------------|--------|
| 1 | `ProjectPaths::directorioBase()` | プロジェクト、シーン、設定、`imgui.ini` の保存 | Windows / `Program Files` / インストーラーの ACL | パターン R8：書き込みの試験 + `%APPDATA%` / `$XDG_DATA_HOME` への切り替え、キャッシュした判断、上書きしない移行 | `fix(configuracion): resolver la raiz de datos cuando no se puede escribir` |
| 2 | `SettingsScript.cpp`（`SerializeField` の読み取り） | インスペクターのフィールドの編集 | `std::variant`（原因ではなく結果） | インデックスを 2 つの要素数の小さいほうに制限 | 同上 |
| 3 | `Script::cargarSiNecesario()` | スクリプトの保存済みの値の読み込み | `std::variant`（原因ではなく結果） | コンパイル時に `ReflejoScripts::alinearValores()` が名前で対応付け | 同上 |
| 4 | `main.cpp` の `redirigirSalidaALog()` | 起動ログの書き込み | Windows / `Program Files` / インストーラーの ACL | ログにパターン R8 を適用：候補の順序付き一覧（`RutasLog::candidatas()`）—データのルート、実行ファイルのフォルダー、システムの一時フォルダー— から **最初に書き込めるもの** を使う。実行ファイルのフォルダーだけではログがなく、出力はすべてコンソールに行っていた | `fix(ventana): escribir el log de arranque en una carpeta escribible` |
| 5 | Windows のインストーラー（`.iss`） | UAC なしでインストール | UAC / `Program Files` の ACL | `PrivilegesRequired=lowest`：ユーザー単位のインストールで、`{autopf}` を `%LOCALAPPDATA%\Programs` に対応させる。読み取り専用のフォルダーで実際の実行ファイルを使って確認：そこには書かず、すべてユーザーのデータフォルダーに行く。ルートの選択はテストできるよう `ProjectPathsDetalle::elegirRaizDeDatos` に切り出した | `fix(paquete): instalar por usuario sin pedir privilegios de administrador` |

> **注**：事例 #2 と #3 はクラッシュの原因ではなく、それが表に出る場所です。原因は事例 #1 で、
> それがなければ保存した値のツリーとスクリプトが公開するフィールドの間に食い違いは生じません。
> 範囲外のアクセスはそれ自体が本物の欠陥なので、3 つとも修正しました。保存したシーンと現在の
> リフレクションは、書き込みが失敗したときだけでなく、いつでも食い違いうるからです。
>
> 事例 #4 には権限とは関係のない落ちもあります。データのルートにログを書くと、`logs/` フォルダーが
> ルートのフォルダーの 1 つになり、`migrarProyectosAntiguos()` がそれを `Proyects/` の中に引き込み
> ました。これは §11（パターン R13）に別に記録しています。

---

## 7. 第 3 の概念：**テキストストリームの紛らわしいオフセット（CRLF での `tellg`/`seekg`）**

§1（`mtime` の遅延）とも §6（書き込み権限）とも違い、ここでは読み込みは 1 バイトずつ
**ちゃんと動きます**。ただし、コードが行を読み直すためにファイル内で戻ると、ストリームが同じ
場所に戻りません。原因は、テキストモードでは Windows の CRT が `CRLF`↔`LF` を変換し、その変換に
より `tellg()` が、後で `seekg()` が解釈するのと整合する物理的なオフセットを返さなくなることです。

### 7.1 問題の説明

`SceneSerializer::load()` は `SceneBBDDObjetos.txt` を **テキストモード** で開いていました。
`loadPreOrder` の先読み（`look-ahead`）は各行で次のことをします：

```cpp
const std::streampos markerPosition = file.tellg();  // ¿posición exacta?
std::getline(file, marker);
if (marker no es "=>" ni "<=")
    file.seekg(markerPosition);                      // volver a leerla como línea
```

テキストモードでは、Windows 上の MinGW/libstdc++ でこの `seekg(tellg())` が **冪等では
ありません**。読み直しが誤ったオフセットから始まります。

### 7.2 症状

- 子のブロックの **次の兄弟** の行が、左側が **切れた** 状態で読み直されます
  （`"ObjectN2.db"` → `"ectN2.db"`、`"basura"` → `"sura"`）。プローブで測ると、ずれは
  **+2〜+6 バイト** でバッファーによって変わり、一定でも予測どおりに累積するわけでもありません。
- **同じ階層に兄弟が 2 つ以上あるときだけ**：階層ごとに子が 1 つなら、先読みは常に `"=>"` か
  `"<="` を見て `seekg` は実行されません（そのため、階段状の階層の往復では再現しませんでした）。
- H-17（「Scene」の幽霊オブジェクトの不具合。`PLAN GENERAL DE FIX.md` §20 を参照）への影響：
  以前のコードでは、切れた行に `"ObjectN"` が含まれない → id が既定値 `0` のまま →
  `loadEntity` が `ObjectN0.db`（**ルート** のバイナリー）を読む → 「Scene」という名前の
  `Modelos3D` の子が生まれ、自分の id で保存されると **自己増殖** していました。ログには
  エラーがなく、コードは警告すらしていませんでした。
- ディスク上のインデックスは **きれいに見えます**（保存は `seekg` なしで順に書く）ので、ファイルを
  調べても何もわかりません。

### 7.3 根本原因

テキストモードでの CRT の `CRLF`↔`LF` の変換により、`tellg()` が返す位置と `seekg()` が解釈する
位置が同じものを測らなくなります。正確な往復を保証できるのは、オフセットが文字どおりのバイトで
ある **バイナリー** モードだけです。（エンジンの他の `tellg`/`seekg` —`Script`、`Model`、
`Material`、`Transform`、`Modelos3D`— は、すでに `std::ios::binary` で開く `Binario` を通して
読むので、問題はシーンのインデックスだけのものでした。）

### 7.4 正規の解決策（パターン R9 — 位置移動のある構造化テキストはバイナリーで）

**読み手が戻る（`seekg(tellg())`、peek、読み直し）なら、バイナリーで開き、読むときに行を
正規化します：**

```cpp
// load(): apertura en binario — offsets de bytes exactos.
std::ifstream file(pathTxt, std::ios::binary);

// helper: getline + recorte del '\r' que en binario ya no traduce nadie.
bool getlineLimpio(std::ifstream& file, std::string& line) {
    if (!std::getline(file, line)) return false;
    if (!line.empty() && line.back() == '\r') line.pop_back();
    return true;
}
```

補足のルール：

- `\r` の切り取りは、そのファイルの **すべての** 読み取り（メインループ、先読み、ブロックの
  読み飛ばし）に入れなければなりません。正規化しない読み取りが 1 つでもあると `line == "<="` が
  壊れます。
- **連続する兄弟 2 つ以上でテストする**：読み直しの `seekg` を通るのはこのケースだけです。
  階段状の往復（階層ごとに子 1 つ）では通りません。
- 各行のパターン（`ObjectN<整数>.db`）も検証し、合わなければ警告して飛ばします。古い形式で
  **すでに** 壊れたインデックスのための安全網です。

### 7.5 事例の記録

| # | 場所 | 操作 | ツール/OS | 適用した修正 | コミット |
|---|-----------|-----------|----------------|--------------|--------|
| 1 | `SceneSerializer::load()` / `loadPreOrder`（先読み、行 ≈518/563） | プロジェクトのシーンの読み込み | Windows 上の MinGW/libstdc++、CRLF のテキストモードの CRT | R9：バイナリーで開く + `getlineLimpio()`。警告付きの厳格な行の検証 | `fix(escena): impedir los objetos fantasma Scene y leer el indice en binario` |

---

## 8. 第 4 の概念：**`CREATE_UNICODE_ENVIRONMENT` がないために UTF-16 の環境ブロックが拒否される**

§1（古いキャッシュ）、§6（書き込み権限）、§7（テキストのオフセット）とは違い、ここでは呼び出しが
汎用のエラーコードで **その場で失敗** します。紛らわしいのは、システム自身が渡したものまで含めて
*どの* ブロックも不正に見えることです。問題は渡していないフラグにあるのに、疑いはブロックの中身
（「パーサーが UTF-16 を壊している」）に向かいます。

### 8.1 問題の説明

`CreateProcessW(..., lpEnvironment, ...)` は、`dwCreationFlags` に
**`CREATE_UNICODE_ENVIRONMENT`（0x400）を渡さない限り**、`lpEnvironment` を **ANSI** として
解釈します。この契約は MSDN に書かれていますが、関数のシグネチャからは見えません。エンコーディングの
引数はなく、フラグだけです。フラグがないと、正しく作った UTF-16 のブロックが 1 バイトずつ
読まれます：

```text
bloque UTF-16:   'P' 00 'A' 00 'T' 00 'H' 00 ...
leído como ANSI: "P"      ← termina en el primer NUL
```

`=` のない「キー」（またはただの空文字列）が残り、システムは `ERROR_INVALID_PARAMETER`（87）を
返します。

### 8.2 症状

- 変数を含む **どの** ブロックでも `CreateProcessW` は **87** を返します。親プロセス自身の
  ブロックの **そのままのコピー** や、`CreateEnvironmentBlock`（userenv）の **公式の** ブロック
  でもそうです。中身は関係ないので、「パーサーを見直す」のは袋小路です。
- **空の** ブロック（NUL 2 つ）は **動きます**。断続的な失敗や、特定の変数に依存する失敗に
  見えます。
- 同じブロックを `CreateProcessA`（既定は ANSI）に渡すと **動き**、.NET
  （`ProcessStartInfo.Environment`。フラグを付ける）でも動きます。失敗するのは
  *W + UTF-16 + フラグなし* の組み合わせだけです。
- `lpEnvironment=NULL`（環境を継承）は決して失敗しないので、ブロックを渡すコード（追加の環境、
  vcvars の環境の収集）が 1 つでも現れるまで、不具合は潜在したままです。

### 8.3 根本原因

呼び出しにフラグが欠けていました。絞り込みによる診断（プローブ
`FunshiEngineGL/sondas/sonda_bloque.cpp`）：空のブロック ✓ / ブロック付きの `A` ✓ / ブロック
なし ✓ / `.NET` ✓ / そのままのコピー ✗ / userenv ✗ / どのマップでも ✗ → 違いは
`dwCreationFlags=0` だけでした。

### 8.4 正規の解決策（パターン R10 — エンコーディングのフラグはデータと一緒に運ぶ）

```cpp
const DWORD flags = bloque ? CREATE_UNICODE_ENVIRONMENT : 0;
CreateProcessW(nullptr, linea, nullptr, nullptr, heredar, flags,
               bloque, cwd, &si, &pi);
```

補足のルール：

- フラグはブロックを受け取る関数の **中で** 決めます。ブロックを受け取る API はエンコーディングを
  呼び出し側に任せられません。呼び出し側が間違えうるなら、その誤りは呼び出す層ではテストできない
  からです。
- ANSI のブロックを渡す `CreateProcessA` にはフラグは不要です。`A` から `W` に移すときは付け忘れ
  ないこと（コンパイラーは警告しません）。
- `rc==0` だけでなく、**変数を受け取って報告する子プロセスでテストする**：受け取られたが無視された
  ブロックは、継承した環境で `rc=0` を返し、気づかれません。

### 8.5 事例の記録

| # | 場所 | 操作 | ツール/OS | 適用した修正 | コミット |
|---|-----------|-----------|----------------|--------------|--------|
| 1 | `Proceso::lanzar()`（`src/FileManager/Proceso.cpp`） | 独自の環境（追加の変数と vcvars のブロック）での起動 | Win32 `CreateProcessW` | R10：ブロックがあるときに `CREATE_UNICODE_ENVIRONMENT` | `fix(scripts): invocar el compilador y los sondajes sin cmd.exe` |

---

## 9. 第 5 の概念：**読み込んだイメージがそのファイルをロックする（Windows）**

§1（古い `mtime` のキャッシュ）、§6（フォルダーの権限）、§8（環境のエンコーディング）とは違い、
ここではファイルは書き込み可能で、プロセスには権限があり、他のときには操作は成功します。違うのは、
**プロセスの別の部分がすでにイメージを読み込んでいて**、その読み込みが生きている間、システムが
ファイルを押さえていることです。エラー —アクセス拒否— はまさに欠けていないものを指すので、権限や
ウイルス対策を試したり一時ファイルを消したりして午後を無駄にします。

### 9.1 問題の説明

`dlopen`/`LoadLibrary` は `.dll` をプロセスにマップし、イメージが読み込まれている間、システムは
ファイルを書き込みロックします（POSIX にはロックがなく、マップしたファイルの書き直しは許されます）。
プロセスが **同じ出力パス** でもう一度リンカーを呼ぶ —同じ成果物を再コンパイルする— と、`ld` は
出力ファイルを開けずに中断します：

```text
ld.exe: cannot open output file C:\...\script_<hash>.dll: Permission denied
collect2.exe: error: ld returned 1 exit status
```

成果物のキーはソースのパス + コンパイラー + フラグで計算するので、同じソースを指すコンポーネントは
すべて同じ出力を共有します。2 つ目のコンポーネントのために再コンパイルすることは、必然的に、
1 つ目がすでに読み込んだものを書き直そうとすることになります。ファイルを解放するのは
`FreeLibrary`/`dlclose` だけです。

### 9.2 症状

- 失敗は **コンパイルではなくリンク** で起き、`ld` が出力を開くところで現れます。ソースから
  変換したコードに問題はありません。
- **2 つのコンポーネントが同じソースを共有し**、1 つ目がすでに成果物を読み込んでいるときだけ
  起きます。ソースごとにコンポーネントが 1 つなら再現しません。
- 同じファイルが同じ権限で、数秒前にも数秒後にも（イメージが読み込まれている時間帯の外なら）問題
  なく書けます。権限やウイルス対策の問題に見えますが、そうではありません。
- POSIX では現れないので、OS の問題なのにファイルシステムの問題に見えます。

### 9.3 根本原因

1. 再コンパイルは **コンポーネントに保存した** `mtime`（`salida.mtimeFuente`）で決めていましたが、
   シーンから読み込んだばかりのコンポーネントではそれが空です。成果物が数ミリ秒前に書かれていても、
   常に再コンパイルします。
2. コンパイルのキューはソースでまとめず **コンポーネントごと** に積むので、2 つが同じ走査で順に
   届きます。
3. 1 つ目がリンクして `dlopen` し、ファイルをロックしたままにします。2 つ目が同じパスにもう一度
   リンクします。拒否されます。

### 9.4 正規の解決策（パターン R11 — コンパイルを求める側の状態ではなく、成果物の新しさで決める）

- 再コンパイルは **成果物がないか、ソースより古い** 場合に限ります
  （`last_write_time(成果物) < last_write_time(ソース)`）。これは読み込みを求めるコンポーネントで
  はなく **ファイル** の性質です。最新の成果物はそのまま使い、2 つ目のコンポーネントはリンカーを
  通さずにもう一度開くだけです（ライブラリーは複製ではなく参照されます）。
- 成果物のキーは引き続きコンパイルの取り決め（コンパイラー + フラグ）を含みます。フラグを変えると
  キーが変わり、「新しい」出力は存在しないので、手で一時ファイルを消さなくても自動で再コンパイル
  されます。
- 本当に再コンパイルが必要なとき（ソースを編集したとき）は、それを読み込んでいる側が再コンパイルの
  **前に** アンロードします（`Script::recargar` → `ScriptRuntime::descargar` →
  `FreeLibrary`）。こうしてファイルはリンカーのために空きます。

対策のチェックリスト：

- [ ] **このプロセス** が読み込んでいる成果物に対してリンカーを呼ばない。コンパイル前にファイルの
      新しさで確認する。
- [ ] 書き直す必要があるなら、それを読み込むすべてのインスタンスを **先に** アンロードし、その後で
      コンパイルして読み込み直す。
- [ ] 両側を見る：コンパイルを求めているのは誰か、このプロセスでファイルを開いているのは誰か。
- [ ] テスト：同じソースに 2 つのコンポーネント、2 つ目は読み込みの構造を空にして、成果物を
      書き直さず **に** 読み込むことを確認する。

### 9.5 事例の記録

| # | 場所 | 操作 | ツール/OS | 適用した修正 | コミット |
|---|-----------|-----------|----------------|--------------|--------|
| 1 | `BackendCpp::compilarYCargar()`（`src/Behaviour/Backends/BackendCpp.cpp`） | 同じ `.cpp` を使う 2 つのオブジェクトで Play に入るときのスクリプトのコンパイル | Windows 上の MinGW `ld`（`LoadLibrary`） | R11：`artefactoVigente()`（存在し、ソースより古くない）が再コンパイルを決める。`BackendJava` の `.class` にも同じ基準 | `fix(scripts): no recompilar un artefacto que ya esta al dia` |

---

## 10. 第 6 の概念：**Core Profile のコンテキストは VAO をバインドしていない描画をすべて拒否する**

### 10.1 問題の説明

OpenGL の **core** プロファイルでは、*Vertex Array Object* 0 は使えるオブジェクトでは
ありません。現代的なパイプラインを強制するために API から取り除かれました。**VAO がバインド
されていない** 描画呼び出し（`glDrawArrays`、`glDrawElements`、インスタンス化の有無を問わず）は
`GL_INVALID_OPERATION` で拒否され、**何も描きません**。このエラーは既定では何も中断せず何も
出力しない（Mesa は `glGetError` をログに出さない）ので、症状はコンパイルやシェーダーのエラーでは
なく「パスが何もしない」ように見えます。

これにはまる典型は **属性のない** パスです。`gl_VertexID` で頂点を組み立てる（全画面三角形、
ポストプロセス、ステンシル）ので VBO を持たないシェーダーです。「ジオメトリーがないのだから VAO は
いらない」と思い込みがちで、そう考えると、パスは互換コンテキストでは動いても、エンジンが要求する
core では動きません。

### 10.2 症状

- パス全体（背景、空、ポストプロセス）が **一度も表示されず**、シーンの残りは正しく描かれます。
- 影響を受けた領域には、黒やごみではなく、フレームバッファーの **消去色**（または前のパスの
  残り）が表示されます。
- メッセージはありません。シェーダーのコンパイルエラーも、例外も、ログの行もありません。
  シェーダーはリンクされ、uniform は見つかって正常にアップロードされます。
- パスが使うべき値は正しく届いています（ログで `setUniform` まで追えます）。問題はデータには
  ありません。
- 厳格な core を強制するドライバー（`GLFW_OPENGL_CORE_PROFILE` の Mesa、macOS、最近の GPU）で
  再現します。互換コンテキストでは同じコードが動いて不具合を隠すことがあります。

### 10.3 根本原因

```cpp
// Pasada sin atributos (fallaba): el shader usa gl_VertexID, asi que "no
// necesita VAO"... en un contexto de compatibilidad.
backend.useProgram(skyProgram_);
backend.setUniformVec3(locTop, colorSup);
glDrawArrays(GL_TRIANGLES, 0, 3);   // <-- sin VAO ligado: GL_INVALID_OPERATION
```

エンジンは描画のたびに最後に VAO のバインドを外し（`glBindVertexArray(0)`）、ImGui の
バックエンドはフレームを閉じるときに直前の VAO、つまり 0 を復元します。そのためパスに入るときの
状態は「VAO なし」で、core では描画が捨てられていました。

直接の確認（描画後の `glGetError`）：`0x0502` = `GL_INVALID_OPERATION` で、ピクセルは消去色の
まま。空の VAO をバインドすると、同じ描画が `GL_NO_ERROR` を返し、期待どおりのグラデーションを
描きます。

### 10.4 正規の解決策（パターン R12 — 描く側が自分の VAO を持つ）

**属性のないパスにも、空でもよいのでバインドした VAO が必要です**。そしてその VAO は呼び出し側では
なく、描画を実行する側が持つべきです：

```cpp
void OpenGL3Backend::drawFullscreenTriangle() {
    if (vaoPantallaCompleta_ == 0) GLFuncs::pfnGenVertexArrays(1, &vaoPantallaCompleta_);
    GLFuncs::pfnBindVertexArray(vaoPantallaCompleta_);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    GLFuncs::pfnBindVertexArray(0);
}
```

要点：

- 空の VAO は **1 回だけ** 作って再利用します。ジオメトリーも属性もアップロードする必要は
  ありません。
- 描画はシーンのレイヤーのばらばらの `glDrawArrays` ではなく、**バックエンド**
  （`IRenderBackend`）を通します。こうしてグラフィックの状態はそれを持つ唯一のレイヤーに留まり、
  今後のパスも同じ経路を再利用します。
- バックエンドの外での一般的なルール：**`glDraw*` があれば、その前に `glBindVertexArray` がある**
  （メッシュと線のバッチはすでにそうしていました）。

対策のチェックリスト：

- [ ] エンジンのすべての `glDrawArrays`/`glDrawElements` を見直し、VAO（自分のもの、バックエンドの
      もの、描くオブジェクトのもの）がバインドされていることを確認する。
- [ ] 属性のない新しいパスでは、`glDrawArrays` を直接呼ばず、バックエンドの全画面パスを使う。
- [ ] 「パスが何も描かない」をデバッグするとき：描画の直後に `glGetError`（`0x0502` = VAO なし）
      を呼び、フレームバッファーのピクセルを読んで「描いていない」と「別の色で描いている」を区別
      する。
- [ ] 「ジオメトリーがないから VAO はいらない」を信じない。core では VAO は常に必須。
- [ ] テスト：同じパスを VAO ありとなしで実行してピクセルを比べるプローブ（プローブは
      リポジトリーの外にあり、修正はアプリでの確認で閉じます）。

### 10.5 事例の記録

| # | 場所 | 操作 | ツール/OS | 適用した修正 | コミット |
|---|-----------|-----------|----------------|--------------|--------|
| 1 | `SceneRenderer::dibujarCielo()`（`src/Rendering/SceneRenderer.cpp`） | core コンテキストで VAO をバインドしないグラデーションの空（`gl_VertexID` による全画面三角形） | OpenGL core（`GLFW_OPENGL_CORE_PROFILE`、Mesa 4.6） | R12：`IRenderBackend::drawFullscreenTriangle()` が空の VAO を持ち、内部でバインドする | `fix(rendering): ligar VAO en el pase a pantalla completa del cielo` |

---


## 11. 第 7 の概念：**互換性のための移行がエンジンのフォルダーを持っていく**

§6 とは違い、ここでは書き込みは **成功します**。損害は数秒後、データフォルダーを整理し直す
エンジン自身のコードが起こします。

### 11.1 問題の説明

データのルート（`FunshiEngine-DATA/`）には、ユーザーのプロジェクトとエンジンのフォルダー
（`Proyects`、`Configuraciones`、`Exportaciones`、`logs`）が同時に置かれます。古い構成から
プロジェクトを移すために、`migrarProyectosAntiguos()` はルートにある **すべて** を走査し、
プロジェクト名として有効な名前のフォルダーをすべて `Proyects/` に移します：

```cpp
for (const auto& entry : std::filesystem::directory_iterator(base, ec)) {
    if (!entry.is_directory(ec)) continue;
    const std::string nombre = entry.path().filename().string();
    if (ProjectPaths::esNombreValido(nombre) && !existeDir(proyectsDir + "/" + nombre)) {
        std::filesystem::rename(entry.path(), proyectsDir + "/" + nombre, ec);
    }
}
```

`esNombreValido()` が **唯一** の防壁です。予約名の一覧にない名前のエンジンのフォルダーは、古い
プロジェクトのように扱われます。

### 11.2 症状

- フォルダーは作られ、ファイルも **正しく** そこに書かれます。
- 同じ起動のうちに、フォルダーが元の場所から消え、中身ごと `Proyects/` の中に入れ子で現れます。
- エンジンはもう本当ではないパスを告げます。ログには `Log en: <raiz>/logs/…` とあり、ファイルは
  `<raiz>/Proyects/logs/…` にあります。
- 次の起動では新しい空のフォルダーが作られるので、症状は自然に繰り返され、断続的に見えます。
- エラーは一切ありません。同じボリューム内での `rename()` は成功します。

### 11.3 根本原因

予約名の一覧と移行は別々の時期に書かれ、ルートに新しいフォルダーを加えたときに一覧が見直されません
でした。欠陥は移行（知っているものについては正しく動きます）ではなく、**「これは自分のものだ」と
いう知識に唯一の情報源がない** ことにあります。その知識は、更新し忘れる文字列の一覧の中にあります。

### 11.4 正規の解決策（パターン R13 — フォルダーを作るときに予約を宣言する）

**エンジンがデータのルートの中に作るフォルダーは、それを作るのと同じ変更で予約を宣言します。**
名前が予約されていれば移行はそれを無視し、ユーザーもプロジェクト名として選べません。まさにそう
なるべきです。

```cpp
// La lista es la frontera entre "carpeta del motor" y "proyecto del usuario".
// Si añades una carpeta aquí abajo, añádela también a esReservado().
static const char* reservados[] = {
    "Proyects", "Configuraciones", "Exportaciones",
    "Binarios", "Memory", "Interfaces", "Sonidos",
    "Configuracion.json", "imgui.ini", "logs"
};
```

運用のルール：**エンジンのフォルダーが移されないことの証拠は、その名前がプロジェクト名として
無効であることです。** フォルダーを作る場所に並行の一覧は要りません。

データのルートにフォルダーを作る変更を閉じる前のチェックリスト：

- [ ] 名前が `esReservado()` にある（または `src*` のパターンに合う）。
- [ ] その名前について `!esNombreValido(<名前>)` を固定するテストがある。
- [ ] エンジンを最後まで起動しても、フォルダーは作った場所に残る。作った直後ではなく、初期化の
      **後** にディスク上で確認する。
- [ ] フォルダーがプロジェクトと共存しうるなら、画面上の名前とドキュメントがルートのツリーで
      それに触れている。

### 11.5 事例の記録

| # | 場所 | 操作 | ツール/OS | 適用した修正 | コミット |
|---|-----------|-----------|----------------|--------------|--------|
| 1 | `ProjectPaths::esReservado()` | 起動ログを書くときにデータのルートに `logs/` を作る | `std::filesystem` / どの OS でも | パターン R13：`logs` を予約名にしたので、`migrarProyectosAntiguos()` はそれを `Proyects/` に移さず、どのプロジェクトもその名前を使えない | `fix(ventana): escribir el log de arranque en una carpeta escribible` |

---

## 12. 第 8 の概念：**ビルド時に埋め込んだ値は、そのマシンでしか通用しない**

§6 とは違い、ここではパスはビルドしたコンピューターでは正しく、ユーザーのコンピューターには存在
しません。権限も遅延も関係なく、値はバイナリーとともに運ばれ、元のマシンにしかない場所を指します。

### 12.1 問題の説明

CMake は自分のマシンの値をバイナリーに埋め込みます：コンパイラーのパス
（`FUNSHI_CXX_COMPILER = ${CMAKE_CXX_COMPILER}`）、ヘッダーのフォルダー（`FUNSHI_SRC_DIR`）、
CRT のランタイムのフラグ。開発用のビルドではどれも手元にあるので、エディターでは決して気づき
ません。

公開すると、配布する `.exe`/`setup.exe` の中には次のようなパスが入っています

    C:\Program Files\Microsoft Visual Studio\2022\Enterprise\VC\Tools\MSVC\…\cl.exe

これはユーザーのコンピューターには存在しません。エンジンはそのパスをそのまま呼んでいました。

### 12.2 症状

- インストールしたパッケージで C++ スクリプトがコンパイルできません。エラーは、ユーザーが一度も
  書いていない Visual Studio のパス付きの「ファイルが見つからない」で、理由も対処も示しません。
- コンピューターに Visual Studio が正しくインストールされていても失敗は続きます。埋め込んだパスが
  存在しないので、その `vcvars64.bat` も導けず、コンパイラーにはその環境も必要でした。
- MinGW/g++ をインストールしていてもだめです。埋め込んだ（MSVC の）パスが、PATH が実際に解決
  できるものより優先されるからです。
- 開発用のビルドでは、そこではパスが存在するので、すべて動きます。

### 12.3 根本原因

埋め込んだ値を何も確認せずに使っていました。バイナリーを実行するマシンがそれをビルドしたマシンだと
決めつけており、3 つの部品のどれにも代替案がありませんでした。パスは存在するかを確かめずに呼び、
ヘッダーのフォルダーも同様で、vcvars の環境は他人のパスからさかのぼって導いていました（だから
見つかりませんでした）。

### 12.4 正規の解決策（パターン R14 — 実行時に解決し、埋め込んだ値は最後の手段にする）

**埋め込んだ値はヒントであって真実ではありません。** 使うときは：

1. **まず環境の上書き**。これは明示的な要求なので常に優先します。
2. 使う前に **埋め込んだ値が存在するかを確認する**。存在しなければ呼ばずに次の段階へ進みます。
3. JDK（`ResolucionJdk`）やヘッダー（`RutaCabecerasScript`）ですでにしているように、**マシン上で
   ツールを探す**。
4. **パスのない名前に落とす**（`cl`、`g++`、`javac`）。マシンを知らなくても言えるのは PATH が
   解決するということだけです。vcvars の環境が PATH にあれば単に `cl` で動き、エンジンを
   インストール済みのバージョンに縛らずに済みます。
5. 原因を指さないメッセージで後から黙って失敗するのではなく、**環境の上書きが存在しないときは
   警告する**。

そして Windows のない環境でも判断を確かめられるよう、**データを引数で受け取る純粋な関数**
（`elegirCompilador`、`vcvars64EnRaices`、`RutaCabecerasScript::resolver`、`ResolucionJdk`）に
しておき、テストは偽のパスでそれを試します。「存在しない」は **通常のファイルの下のパス** で模擬
します。Linux でも Windows でも同じように失敗し、権限に依存しません。

### 12.5 チェックリスト

- [ ] CMake が埋め込む値はユーザーのマシンに存在するか。しないなら、代替案があり、書かれているか。
- [ ] 環境による上書きがあり、埋め込んだ値より優先されるか。
- [ ] 最後の代替は PATH が解決する名前か。
- [ ] 判断はテストできる関数に切り出してあり、「存在しない」ケースを OS や権限に依存せず模擬
      しているか。
- [ ] ユーザーが見るエラーは、どのパスを使ったかと理由を示しているか。
- [ ] 埋め込んだパスが確認 **なしに** 現れる場所はないか。`grep FUNSHI_ CMakeLists.txt` で一覧に
      できる。
- [ ] 埋め込んだ値が **ファイル** のパスで、リゾルバーが **フォルダー** を期待している場合、
      正しく認識されるか。ルートを期待するところに渡すと、ビルドしたマシンでも黙って捨てられる。
- [ ] CMake の変数が埋め込むのはどんな **種類** のもの（ファイルかフォルダーか）で、使う側はそれを
      知っているか。

### 12.6 事例の記録

| # | 場所 | 操作 | ツール/OS | 適用した修正 | コミット |
|---|-----------|-----------|----------------|--------------|--------|
| 1 | `BackendCpp::compilador()` | インストールしたパッケージで C++ スクリプトをコンパイル | CMake `CMAKE_CXX_COMPILER` / Visual Studio | パターン R14：`FUNSHI_CXX` が優先。埋め込んだ値は存在する場合だけ。なければマシンのツールセットで PATH の `cl`、または `g++`。上書きが存在しなければ警告 | `fix(scripts): resolver el compilador en la maquina y no solo en el build` |
| 2 | `vcvars64Ruta()` | スクリプトの MSVC の環境を導く | Visual Studio | パターン R14：`vcvars64EnRaices` が VS のルートで 2 階層下まで `vcvars64.bat` を探す（Build Tools もカバー）。ルートは引数 | 同上 |
| 3 | `RutaCabecerasScript::resolver` | インストールしたパッケージで `include` を見つける | 埋め込んだ相対の `include` | 同じパターンの以前の事例（埋め込んだ値をヒントとして実行時に解決） | `fix(scripts): resolver las cabeceras del script en la maquina del usuario` |
| 4 | `ResolucionJdk::conBibliotecaHorneada` | システムのどのルートにも `libjvm` がないときに JVM を見つける | 埋め込んだ `JAVA_JVM_LIBRARY` | 埋め込んだ値はルートではなく **ファイル** のパスなので、ルートの一覧では必ず捨てられていた。別に処理し、そのファイルがこのマシンに存在する場合だけ使う | `fix(scripts): usar la biblioteca horneada cuando existe en la maquina` |

---

## 13. 第 9 の概念：**マルチプロセスの Web エンジンはあなたのバイナリーを起動し直す**

### 13.1 パターン

CEF は設計上マルチプロセスです。メインのプロセスは役割ごとに **同じ実行ファイル**（Windows では、
あれば `cef_subprocess.exe`）を `--type=renderer|gpu-process|utility|zygote` 付きで起動します。
エントリーポイントは **`main` の最初で** `CefExecuteProcess` を実行し、その役割がエンジンのもの
でなければプロセスを終わらせなければなりません。ウィンドウ、ログ、GL、CEF の初期化
（`CefInitialize`）に進むのはメインのプロセスだけです。

### 13.2 症状

- 「メイン」のプロセスが複数のウィンドウを開くか、ログが二重になったウィンドウを 1 つ開きます。
  サブプロセスがエンジンの初期化をすべて実行したのです。
- `ps` に、ウィンドウより長く生きるか、閉じるときにエラーで死ぬ `--type=...` のプロセスが見えます
  （終了処理が 2 回、または間違ったプロセスで実行された）。
- `external_message_pump` 付きの `CefInitialize` がないと、CEF のコールバックが回されず、
  `CefInitialize` が true を返していてもビューは描かれないままです。

### 13.3 原因

CEF の契約は、役割による分岐をエンジンのどの初期化よりも **前に** 行うことを求めています（CEF の
ドキュメントを参照：`CefExecuteProcess` は「should be called first in main」）。プロセスが
サブプロセスならその役割の終了コードを、続けるべきなら -1 を返します。ウィンドウ／ログ／GL を
開いた後にこの呼び出しを置くと、サブプロセスの役割がメインのプロセスと同時にエンジン全体を
起動してしまいます。

### 13.4 正規の修正

```cpp
// Al comienzo de main, antes de registrar señales/log/ventana/GL:
const int codigo = WebUIRuntime::ejecutarSubproceso(argc, argv);
if (codigo >= 0) return codigo;   // rol de subproceso: no se arranca el motor
// -1: proceso principal, sigue el arranque normal.
```

`WebUIRuntime::ejecutarSubproceso` はアクティブなバックエンド
（`IWebUIBackend::ejecutarSubproceso`。null は -1 を返す）に任せます。初期化は GL コンテキストを
作った **後**（`WebUIRuntime::inicializar`）、メッセージの汲み上げはフレームごとに 1 回
（`WebUIRuntime::bombear`、`external_message_pump` 付きの `CefDoMessageLoopWork`）、終了処理
（`WebUIRuntime::apagar` → `CefShutdown`）はすべてのビューをアンロードした後、ImGui/GL を壊す前に
行います。同じ 4 か所を `FUNSHI_CEF` の下で `main.cpp`（エディター）と `main_juego.cpp`
（エクスポートしたゲーム）に置きます。

### 13.5 対策のチェックリスト

- [ ] `ejecutarSubproceso` はエントリーポイントの **最初** の呼び出しで、その前にログもウィンドウも
      ない。
- [ ] サブプロセスでないプロセスは -1 を受け取り、起動はそのまま続く（CEF をコンパイルしていなければ、
      null のバックエンドは常に -1 を返す）。
- [ ] `inicializar` は GL コンテキストを作った状態で 1 回だけ呼ぶ。失敗したらランタイムは null の
      バックエンドに切り替わり、エンジンは続行する（決して強制終了しない）。
- [ ] メインのスレッドで毎フレーム `bombear`。ビューをアンロードした後、ImGui/GL を破棄する前に
      `apagar`。
- [ ] エクスポートしたゲームも同じ 4 か所を繰り返す。CEF をコンパイルしていれば、そのバイナリーも
      **また** サブプロセスになる。
- [ ] CEF のランタイム（`.so`/`.dll` + `resources.pak` + `icudtl.dat` + `locales/`）は実行
      ファイルの隣にある。なければ `inicializar` は false を返し、GUI は起動を壊さずにビューに理由を
      表示する。

### 13.6 事例の記録

| # | 場所 | 操作 | ツール | 適用した修正 | コミット |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `main.cpp::EjecutarMotor`、`main_juego.cpp::EjecutarJuego` | CEF バックエンドでのエディターとエクスポートしたゲームの起動 | マルチプロセスの CEF 154 | `FUNSHI_CEF` の下に §13.4 の 4 か所、null バックエンドへの代替付き | `feat(webui): backend CEF off-screen, recarga en caliente y preview de interfaz` |

以前のプローブ（`FunshiEngineGL/sondas/cef_probe/`、ローカル）の証拠：`main` の最初に
`CefExecuteProcess` を置くと、役割 `--type=gpu-process`、`--type=renderer`、`--type=utility`、
`--type=zygote` が同じバイナリーで起動し直され、メインのアプリは続行しました。`OnPaint` は外部の
CSS/JS 付きで DOM を描き、ビットマップは 1 バイトずつテクスチャにアップロードされました。

---

## 14. 第 10 の概念：**configure 時に生成したファイルは 1 つの構成でしか通用しない**

### 14.1 パターン

**マルチ構成** のジェネレーター（Visual Studio、Ninja Multi-Config）は各構成を専用のフォルダー
（`build/Debug/`、`build/Release/`）でビルドし、生成する内容を **構成ごとに 1 回** 評価します。
構成に依存するもの —バイナリーやライブラリーのパス— は 1 つの共有ファイルには書けません。評価の
たびに同じ出力先へ違う内容を書くことになるからです。

CMake はこう言います：`file(GENERATE)` は次のメッセージで中断します

```
CMake Error in CMakeLists.txt:
  Evaluation file to be written multiple times with different content.
```

構成によって内容が違い、出力が同じ場合です。

### 14.2 症状

- **configure** が `Evaluation file to be written multiple times with different content` で
  失敗し、エラーは生成したファイル（例：`generated/RutasPluginsMods.h`）を名指しします。失敗は
  生成の段階で起き、何もコンパイルされません。
- 同じコードが Ninja や Makefiles（構成は 1 つ）では **動き**、Visual Studio では **失敗** します。
  CI が緑でも、Windows のインストーラーを作る Visual Studio のビルドについては何もわかりません。
- `Ninja Multi-Config` ならどの OS でも失敗を再現できます。Windows の問題ではありません。

### 14.3 原因

`file(GENERATE)` は構成ごとに 1 回評価されます。内容が構成によって変わるもの
—`build/<CONFIG>/tgt` を指す `$<TARGET_FILE:tgt>`— を使い、出力ファイルがすべての構成で同じなら、
各構成が同じ場所に違う内容を書こうとします。

### 14.4 正規の修正（パターン R18 — 構成に依存するものは構成ごとに生成する）

1. 生成する **ファイル** のパスに構成を含めれば、CMake は構成ごとに 1 つ書き、文句を言わなく
   なります：

   ```cmake
   file(GENERATE OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/generated/$<CONFIG>/RutasPluginsMods.h
       CONTENT "... $<TARGET_FILE:mods-test-plugin-a> ...")
   ```

2. 利用側の **include** はその構成のフォルダーを指します：

   ```cmake
   target_include_directories(mods-tests PRIVATE
       ${CMAKE_CURRENT_BINARY_DIR}/generated/$<CONFIG>)
   ```

   構成が 1 つのジェネレーターでは `$<CONFIG>` はビルドの種類（`Release`）なので、include は以前と
   同じように解決されます。

利用側が別の方法でパスを受け取れる場合の代替案：`$<TARGET_FILE:...>` を使った
`target_compile_definitions`（値も構成ごとに評価されます）、または実行ファイル自身のパスから実行時に
成果物を見つける方法。

### 14.5 対策のチェックリスト

- [ ] 内容が構成に依存するなら、どの `file(GENERATE)` も共有のパスに書かない。
- [ ] 構成ごとに生成したファイルの include は、すべて対応する `$<CONFIG>` フォルダーを指す。
- [ ] CI は Ninja だけでなく **マルチ構成のジェネレーター**（Windows では Visual Studio）でも
      ビルドしてテストする。インストーラーを公開するジョブが使うジェネレーターです。
- [ ] 失敗は Visual Studio なしでも再現できる：`Ninja Multi-Config` はどのシステムでも同じ意味を
      再現する。

### 14.6 事例の記録

| # | 場所 | 操作 | ツール | 適用した修正 | コミット |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/CMakeLists.txt`（`RutasPluginsMods.h` の `file(GENERATE)`） | Mod システムのテスト用ライブラリーのパスを生成 | マルチ構成のジェネレーターでの CMake `file(GENERATE)` | ヘッダーを `generated/$<CONFIG>/` に生成し、テストの include がそのフォルダーを指す（パターン R18） | `fix(cmake): generar por configuracion las rutas de los plugins de prueba` |

---

## 15. 第 11 の概念：**定義と違う class-key で宣言した型は 2 つの別々のシンボルになる**

### 15.1 パターン

MSVC では、型を宣言するときの *class-key*（`class` または `struct`）がコンパイラーの生成する
シンボル名の一部になります。型が同じでメンバーが同一でも、`struct Mesh` は `PEBUMesh`、
`class Mesh` は `PEBVMesh` に名前修飾されます。

あるヘッダーが一方のキーで型を **前方宣言** し、別のヘッダーが他方のキーで **定義** すると、
コンパイル単位ごとに違う宣言が見え、同じ関数に別々のシンボルが作られます。定義と参照が一致しなく
なり、リンクが失敗します。

GCC と Clang は class-key を区別しないので、シンボル名は両方の単位で同じになり、リンクは成功します。
そのためこの失敗は Visual Studio だけのもので、Linux の CI が緑でも Windows のビルドについては何も
わかりません。

### 15.2 症状

- **リンク** が `LNK2019` で失敗し、シンボルが修飾形と復元形で表示され、違いはキーに現れます：

  ```
  funshi_engine.lib(SceneRenderer.obj) : error LNK2019: unresolved external symbol
    "public: bool __cdecl MeshRenderer::intentarRenderMesh(class GameObject *,
     struct Mesh const *, ...)"
    (?intentarRenderMesh@MeshRenderer@@QEAA_NPEAVGameObject@@PEBUMesh@@...@Z)
  ```

  同じメソッドの本当の定義は `PEBVMesh` に修飾されます。同じメソッドに 2 つの名前です。
- すべて **コンパイルは通ります**。コンパイルエラーはなく、食い違いはリンク時にだけ見えます。
- **GCC や Clang** でのビルドは、同じコードで問題なくリンクします。
- MSVC でそれを予告する警告は **C4099**（「'class' で最初に見た型名が、今は 'struct' で見えて
  いる」）で、**警告レベル 4** で出ます。既定のレベルでは出ません。

### 15.3 原因

定義と違う class-key で書かれた前方宣言です。標準 C++ は同じ class-key で型を再宣言することを
求めています。GCC と Clang は警告なしに拡張として受け入れ、MSVC は（C4099 で）診断しますが
`/W4` のときだけで、そのときでもシンボルはすでに間違ったキーで作られています。

影響は **どの単位がどの宣言を見るか** で決まります。前方宣言を先に読む単位はその宣言のキーで
シンボルを作り、本当の定義を先に見る単位は定義のキーで作ります。だから同じメソッドが 2 つの名前で
現れます。

### 15.4 正規の修正（パターン R19 — 型は定義と前方宣言で同じ class-key で宣言する）

1. **前方宣言** は定義と同じ class-key を使います：

   ```cpp
   // Assets/Mallas/Mesh.h
   struct Mesh { ... };

   // Rendering/Mallas/MeshRenderer.h
   struct Mesh;   // igual que en la definición, no "class Mesh;"
   ```

2. 食い違いがすり抜けないよう、**コンパイラーが警告し、その警告をエラーにします**：

   ```cmake
   if(MSVC)
     # C4099: el tipo se vio antes como "class" y ahora como "struct".
     check_cxx_compiler_flag("/we4099" FUNSHI_AVISO_CLASS_KEY)
     if(FUNSHI_AVISO_CLASS_KEY)
       add_compile_options($<$<COMPILE_LANGUAGE:CXX>:/we4099>)
     endif()
   else()
     # Mismo desajuste, visto por GCC y Clang.
     check_cxx_compiler_flag("-Werror=mismatched-tags" FUNSHI_AVISO_CLASS_KEY)
     if(FUNSHI_AVISO_CLASS_KEY)
       add_compile_options($<$<COMPILE_LANGUAGE:CXX>:-Werror=mismatched-tags>)
     endif()
   endif()
   ```

   警告をエラーにすると、不整合はインストーラーの公開時の LNK2019 ではなく、**コンパイル時** に
   現れます。

3. 特定のシンボルで失敗が出たら、参照の復元した名前と定義の名前を比べます。class-key
   （`struct` と `class`）だけが違うなら、食い違いは前方宣言にあります。

### 15.5 対策のチェックリスト

- [ ] すべての前方宣言（`class X;` / `struct X;`）が型の定義と同じ class-key を使う。
- [ ] MSVC での Windows のビルドが CI に含まれているか、警告 C4099 がエラーとして有効になって
      いる。Visual Studio でだけ起きるリンクの失敗は、Ninja でしかビルドしない CI では捕まらない。
- [ ] CI は少なくとも 1 つのリンクするコンパイラーで **エンジン全体**（ヘッドレスのスイートだけで
      なく）をビルドする。`LNK2019` はリンク時にしか見えない。
- [ ] 2 つのシンボル名を比べるときは **class-key** を見る。`struct`/`class` だけが違う 2 つの名前は、
      2 つの異なる宣言を持つ同じ型である。

### 15.6 事例の記録

| # | 場所 | 操作 | ツール | 適用した修正 | コミット |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Rendering/MeshRenderer.h`（`Mesh`、`Image`）と `FunshiEngineGL/src/Rendering/DibujoModelo.h`（`Mesh`） | 現代的なパイプラインでのメッシュの描画 | `funshi_engine` をリンクするときの MSVC（Visual Studio） | 前方宣言を定義と同じ `struct` にし、C4099 をコンパイルエラーにした（パターン R19） | `fix(render): declarar Mesh e Image con el mismo class-key que su definicion` |
| 2 | `FunshiEngineGL/src/Objetos/Componentes/RigidBody/RigidBody.h`（`btDefaultMotionState`） | Bullet の物理ボディ | `-Werror=mismatched-tags`（GCC）と `/we4099`（MSVC）を有効にしたときのコンパイラーの警告 | 前方宣言を、Bullet が型を定義している class-key の `struct` にした（パターン R19） | `fix(fisicas): declarar btDefaultMotionState con el class-key de bullet` |

---

## 16. 第 12 の概念：**永続化した型の名前はコンパイラーに依存する**

### 16.1 パターン

`typeid(x).name()` が返すのは型の名前ではなく、**コンパイラー固有の不透明な文字列** です。MSVC では
class-key の接頭辞付きの読める名前（`"class Transform"`、`"struct Color"`）、GCC と Clang では
*マングリング*（`"9Transform"`、`"N6Objetos10Componentes6ColorE"`）で、`__cxa_demangle` で
デマングルしないと読めません。

その名前を **永続化** すると（プレハブ、シーン、カタログに）、成果物はそれを書いたコンパイラーに
縛られます。そしてリテラル（`"Transform"`）と **比較** すると、結果はプラットフォーム次第です。
Linux では一致し、Windows では一致しません。

コンパイラーにかかわらず、型の読める名前は *完全修飾* 名の最後の要素です：
`Objetos::Componentes::Transform` → `Transform`。

### 16.2 症状

- Windows で、読み込んだプレハブが `Transform` の **位置を保たない**。オブジェクトの `Transform` は
  読み込んだものではなく **別の** ものが作られ、保存した位置は元のもの（0, 0, 0）に残ります。
- 同じシーンで、テストが **Linux では通り、Windows では失敗する**。
- 名前に `E` を含む、または `E` で始まるコンポーネントが保存時に消える。GCC の *マングリング* を手で
  切り詰める処理（「最後の `E` まで」）が名前を短くする（`"SpriteRenderer"` → `"SpriteRender"`）か
  空にし（`"EsfereCollider"` → `""`）、名前が空だとプレハブ **全体** が失われます。
- あるプラットフォームで書いた成果物を、もう一方で読めない。

### 16.3 原因

コードは `typeid(...).name()` を読めて安定した型名であるかのように扱い、リテラルや、*マングリング*
から **手で解析した** 名前と比べていました。3 つの失敗が連鎖します：

1. **class-key の接頭辞**：MSVC は `"class Transform"` と書くので、`"Transform"` との比較が失敗し、
   `Transform` の特別扱いに決して到達しません。
2. **名前空間**：*完全修飾* 名は、コンポーネントがカタログに登録されているキーではありません。
3. ***マングリング* の手作業での解析**：文字 `E`（GCC の *マングリング* の終端）で切ると、それを
   含む名前が短くなります。

### 16.4 正規の修正（パターン R20 — 永続化する名前は 1 つのヘルパーが作る）

`Herramientas/TypeUtils` のヘルパー `nombreSimpleTipo()` が正規化を一か所にまとめます：

1. デマングル（GCC と Clang）、またはそのまま（MSVC）。
2. class-key の接頭辞（`class `、`struct `、`union `、`enum `）を取り除く。名前が別の
   プラットフォームで書かれたファイルから来た場合も同様。
3. 名前空間の最後の要素だけを残す（`rfind("::")`）。

このヘルパーは **書くときにも読むときにも**、**比べるときにも表示するときにも** 使います。生の
`typeid().name()` は決して永続化せず、ヘルパーを通さずにリテラルと比べることもしません。

ヘルパーが黙って失敗する細かい点：`find_last_of("::")` が探すのは部分文字列ではなく **1 文字** です
→ 名前空間の区切りには `rfind("::")` を使う必要があります。

### 16.5 対策のチェックリスト

- [ ] `nombreSimpleTipo()` を通さずに `typeid(...).name()` を永続化したり比べたりしない。
- [ ] 名前を決めるのはヘルパー **だけ**：書き込みと読み込みは同じ関数を使う。
- [ ] カタログはコンポーネントを単純名で見分ける。ほかの形も受け付けるなら、リテラルの比較ではなく
      正規化による。
- [ ] CI はヘッドレスのスイートを Linux だけでなく **Windows** でも実行する。この種の失敗は
      Linux だけの CI では見えない。
- [ ] 書いた名前をもう一方のプラットフォームで読めることを確かめるテストがある。

### 16.6 事例の記録

| # | 場所 | 操作 | ツール | 適用した修正 | コミット |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Objetos/Prefab.cpp`（プレハブの書き込みと読み込み） | コンポーネント付きプレハブの保存と読み込み | `prefab-tests` を実行したときの MSVC（Visual Studio） | コンポーネント名を書き込み時と読み込み時に `nombreSimpleTipo()` で正規化する（パターン R20） | `fix(prefabs): persistir el nombre de tipo con un helper portable` |
| 2 | `FunshiEngineGL/src/Objetos/Componentes/CatalogoComponentes.cpp` | 名前でコンポーネントを探す | MSVC（Visual Studio） | 検索は比べる前に受け取った名前を正規化する（パターン R20） | `fix(prefabs): persistir el nombre de tipo con un helper portable` |
| 3 | `FunshiEngineGL/src/Objetos/GameObject.cpp`（`serializeEntityComponents`、`getComponentByName`） | シーンのシリアライズと名前によるコンポーネントの検索 | MSVC（Visual Studio） | どちらの経路も型の単純名を使う（パターン R20） | `fix(prefabs): persistir el nombre de tipo con un helper portable` |
| 4 | `FunshiEngineGL/src/Objetos/ClonadorObjetos.cpp` | オブジェクトをコンポーネントごと複製する | MSVC（Visual Studio） | 複製処理はコンポーネントを単純名で見分ける（パターン R20） | `fix(prefabs): persistir el nombre de tipo con un helper portable` |
| 5 | `FunshiEngineGL/src/Comandos/AgregarComponenteComando.cpp` | カタログから追加したコンポーネントの名前付け | MSVC（Visual Studio） | コンポーネント名はヘルパーで得る（パターン R20） | `fix(prefabs): persistir el nombre de tipo con un helper portable` |

---

## 17. 第 13 の概念：**RTTI なしでビルドしたサードパーティーのライブラリーは `dynamic_cast` を無効にする**

### 17.1 パターン

**型情報なし** でコンパイルしたライブラリー（MSVC では `/GR-`、GCC と Clang では `-fno-rtti`）は、
仮想メソッドのテーブルを **typeinfo へのポインターなし** で出力します。ランタイムの
`dynamic_cast` はそのポインターをテーブルから読むので、それが null だと、キャストを実装する
ルーチン（VCRUNTIME140.dll の `__RTDynamicCast`）の中で *アクセス違反* となり、プロセスは
強制終了します。

vcpkg が入れる Bullet のパッケージは、わざとそうビルドされています。`rtti` フィーチャーは
**反転** していて、それがないと port は `-DUSE_MSVC_DISABLE_RTTI=ON` を渡します。Linux では
システムのパッケージも vcpkg のパッケージも RTTI を使うので、同じコードがそちらでは動き、失敗は
Windows でしか出ません。

### 17.2 症状

- Linux で通るテストが、Windows では `0xC0000409`（fast-fail）で強制終了する。その前に
  VCRUNTIME140.dll の中で *アクセス違反* `0xC0000005` が起きている。
- ランタイムが「Access violation - no RTTI data!」と出力する。
- クラッシュは、ライブラリーのオブジェクトに対する最初の `dynamic_cast` で **ちょうど** 起きる。
  直前のチェックは通り、次のチェックは実行されない。
- エンジン（テストではなく）の同じ `dynamic_cast` が、Windows で実際のアプリを落とす。

### 17.3 原因

エンジンは Bullet の衝突形状を `dynamic_cast`（`btCompoundShape`、`btBoxShape`、
`btConvexHullShape`）で見分けていました。Bullet が RTTI なしでビルドされていると、そのキャストは
null の typeinfo を読みます。

### 17.4 正規の修正（パターン R21 — RTTI ではなく、ライブラリー自身の型で見分ける）

Bullet にはそのための **shape type** があります。各クラスがコンストラクターで設定し、
`getShapeType()` が返す整数です（`BOX_SHAPE_PROXYTYPE`、`COMPOUND_SHAPE_PROXYTYPE`、
`CONVEX_HULL_SHAPE_PROXYTYPE`。列挙は Bullet 3.09 から接頭辞なしのこの名前で、それより前の
バージョンは `BT_SHAPE_*` マクロを使っていました）。

ヘルパー `TiposShapeBullet`（`Objetos/Componentes/Colliders` 内）は各クラスをプロキシー型で
見分け、合わなければ `nullptr` を返すので、その後の `static_cast` は安全です。Bullet の型に対する
`dynamic_cast` は 1 つも残っていません。

それでも Bullet の RTTI が必要なら、vcpkg は反転したフィーチャー `bullet3[rtti]` でそれを
提供しています。

### 17.5 対策のチェックリスト

- [ ] RTTI なしでビルドされているかもしれないサードパーティーのライブラリーの型に対して
      `dynamic_cast`（も `typeid`）を使わない。
- [ ] 型の識別にはライブラリー自身の API を使う。
- [ ] CI は MSVC でエンジンをビルドして **リンク** し、スイートを実行する。この失敗は Linux だけの
      CI では見えない。
- [ ] 識別が各クラスを見分け、ほかを拒むことを確かめるテストがある。

### 17.6 事例の記録

| # | 場所 | 操作 | ツール | 適用した修正 | コミット |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Objetos/Componentes/Colliders/MallaCollider.cpp` | メッシュコライダーの外殻を描く | MSVC（Visual Studio） | 外殻を `TiposShapeBullet::comoCascoConvexo()` で見分ける（パターン R21） | `fix(fisicas): identificar las shapes de Bullet sin RTTI` |
| 2 | `tests/TilemapTests.cpp` | タイルマップのコライダーの複合シェイプを確かめる | MSVC（Visual Studio） | シェイプを `TiposShapeBullet` で見分ける（パターン R21） | `fix(fisicas): identificar las shapes de Bullet sin RTTI` |

---

## 18. 第 14 の概念：**バイナリーから読んだ長さを確保サイズに使う**

### 18.1 パターン

エンジンはデータの各ブロックの前にその長さを付けてシリアライズします。スクリプトのパス、クリップの
名前、リフレクションしたフィールドの値の数などです。その長さを **決めるのはファイル** です。
ファイルが壊れていたりずれていたりすると、値は巨大になり得ます。

それをそのまま確保サイズに使うと、`std::string::resize` が `std::length_error` を投げる
（`size_t` の最大値を超える場合）か、`bad_alloc` がメモリーを使い果たします（それ未満の場合）。
どちらの例外も `std::terminate` に行き着き、エンジンはファイルを拒否する代わりに **強制終了** します。

### 18.2 症状

- シーン、プロジェクト、スクリプトを読み込むとエンジンが死ぬ：`terminate called after throwing an
  instance of 'std::length_error'`、役に立つトレースはない。
- 壊れたファイルでしか起きず、正しいファイルでは決して見えない。
- 失敗はランダムに見える。ファイルのどのバイトがずれたかで決まる。

### 18.3 原因

長さをファイルから読み、上限もストリームに残る内容との照合もなしに、そのまま `resize` や
`std::vector` のコンストラクターに渡していました。

### 18.4 正規の修正（パターン R22 — 長さに上限を設け、残りの内容と照合する）

ディスクから読む長さや個数は、すべて **2 つ** のフィルターで検証します：

1. **データの種類ごとの上限**（パス、名前、テキスト、要素数）。共有の 1 か所
   `Herramientas/LimitesSerializacion.h` に置く。
2. **残りの内容**：長さはファイルに残っているより多いバイト数を告げてはならない。

不正なデータは **明確なエラーでオブジェクトの読み込みを打ち切り**（ストリームは失敗とマークされ、
呼び出し側はあきらめる）、プロセスは生き続けます。

ヘルパー `leerLongitud` がこの操作を一か所にまとめます：

```cpp
LimitesSerializacion::leerLongitud(archivo, longitud,
                                    LimitesSerializacion::kRuta, 1, 0);
```

最後の引数は許される最小値です。テキストなら `1`（空にはできない）、個数なら `0`（コレクションは
空でもよい）。

### 18.5 対策のチェックリスト

- [ ] ディスクから読む長さや個数は、すべて `leerLongitud` を通す。
- [ ] 上限はデータの **種類** で決まり、1 つの数ではない。
- [ ] 不正なデータはエラーで読み込みを打ち切り、決して強制終了しない。
- [ ] ばかげた長さのファイルを書き、読み込みが打ち切られてプロセスが生き続けることを確かめる
      ヘッドレスのテストがある。

### 18.6 事例の記録

| # | 場所 | 操作 | ツール | 適用した修正 | コミット |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Objetos/Componentes/Script.cpp` | シリアライズしたスクリプトのソースのパスとクラス名を読む | GCC/Clang と MSVC | 3 つの長さを `leerLongitud` で読む（パターン R22） | `fix(serializacion): acotar las longitudes leidas del binario` |
| 2 | `FunshiEngineGL/src/Objetos/Componentes/AudioSource.cpp` | オーディオソースのクリップ名を読む | GCC/Clang と MSVC | 長さを `leerLongitud` で読む（パターン R22） | `fix(serializacion): acotar las longitudes leidas del binario` |
| 3 | `FunshiEngineGL/src/Behaviour/Reflection/BehaviourReflection.cpp` | ビヘイビアーの値ツリー（名前、個数、グループ）を読む | GCC/Clang と MSVC | 長さの上限、要素数の上限、入れ子の上限（パターン R22） | `fix(serializacion): acotar las longitudes leidas del binario` |

---

## 19. 第 15 の概念：**保存した値のタグがフィールドと合わなくなる**

### 19.1 パターン

シリアライズした値は、データの隣に **自分の型** を保存します。コードでフィールドの型が変わると
（テキストが整数になる、リストがグループになる）、ファイルには古いタグが残ります。保存した値と、
コードが期待するタグが一致しなくなります。

データを包む `std::variant` が持てる有効な選択肢は **1 つ** だけです。コードが期待する型で読むと
`std::bad_variant_access` が投げられます。

### 19.2 症状

- エンジンが **インターフェイスの描画中に** 強制終了する（インスペクターのパネルを描くときに
  `std::get` が実行される）：`terminate called after throwing an instance of
  'std::bad_variant_access'`。
- 失敗は保存時ではなく、スクリプトの型を変える前に保存したシーンを開いたときに出る。
- もう有効でないデータを捨てる代わりに、プロセスが死ぬ。

### 19.3 原因

保存した値をスクリプトのフィールドと突き合わせるとき、エンジンは値をタグごとそのまま残して
いました。突き合わせは名前で行います（並べ替えに耐えるよう意図的に）が、保存した値の型がフィールドの
宣言する型であるかは確かめていませんでした。

### 19.4 正規の修正（パターン R23 — 保存した型がフィールドの型でなければ既定値を使う）

突き合わせるとき、保存した値のタグが現在のフィールドのタグと **一致しなければ**、保存した値を捨てて
フィールドの既定値を使います。もう解釈し直せないデータは引きずりません。

一般的な規則：**データよりタグが優先**。保存した値は、その型が有効な間だけ残ります。

2 つ目の防壁として、インスペクターは `variant` をやみくもに `std::get` で読んではいけません。
アクセスはタグが宣言する型に対して行います。

### 19.5 対策のチェックリスト

- [ ] 名前での突き合わせは型も確かめる。
- [ ] 型がもう有効でない値は、フィールドの既定値に置き換える。
- [ ] 有効な選択肢を先に確かめていない `variant` に `std::get` を使わない。
- [ ] フィールドと違う型の保存値を突き合わせ、アクセスが例外を投げないことを確かめるヘッドレスの
      テストがある。

### 19.6 事例の記録

| # | 場所 | 操作 | ツール | 適用した修正 | コミット |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Behaviour/Reflection/BehaviourReflection.cpp` | シーンの値ツリーをスクリプトのフィールドと突き合わせる | GCC/Clang と MSVC | タグが一致しなければフィールドの既定値を使う（パターン R23） | `fix(reflexion): el valor guardado con otro tipo no se arrastra` |

---

## 20. 第 16 の概念：**`continue` がイテレーターの前進を飛ばし、ループが終わらない**

### 20.1 パターン

連結リストをたどるループでは、次の要素への前進を **本体の最後** に書くことがよくあります。本体の
中の `continue` はその前進を飛ばすので、ループは **同じ** 要素のまま条件に戻り、決して進みません。

### 20.2 症状

- 特定の操作でアプリケーションがハングする（終わらない）。
- ループが同じ作業を繰り返す。同じリソースが何度も作られては壊されるのが見える。
- ハングは状態（`continue` を起こす条件が成り立つか）に依存するので、いつも出るとは限らない。

### 20.3 原因

イテレーターの前進は `while` の本体の最後にあり、内側のガードが `continue` でそれを飛ばして
いました。

### 20.4 正規の修正（パターン R24 — 前進はインクリメント節に書く）

イテレーターの前進は `for` の **インクリメント節** に書きます。そうすれば本体のどの文もそれを
飛ばせません。`continue` は次の周回に移り、その周回は構造上イテレーターを進めます。

```cpp
for (auto* pos = lista->first(); pos && pos->getElement();
     pos = (pos != lista->last()) ? lista->next(pos) : nullptr) {
    ...
}
```

さらに、「バックエンドがない」を意味するガードは、リソースを作成・バインドする **前に** 評価します。
操作の途中でループを抜けると、グラフィックスの状態が中途半端に残ります。

### 20.5 対策のチェックリスト

- [ ] エンジンのリストをたどるループは、インクリメント節で前進する。
- [ ] 本体の最後で手動で前進するループには `continue` を置かない。
- [ ] ループを抜けるガードは、リソースに触れる前に評価する。
- [ ] 失敗が状態に依存するなら、決定的に再現するヘッドレスのテストかプローブがある。

### 20.6 事例の記録

| # | 場所 | 操作 | ツール | 適用した修正 | コミット |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Rendering/SceneRenderer.cpp` | エディターでカメラのプレビューを描く | GCC/Clang と MSVC | 前進を `for` のインクリメント節に置き、レンダーターゲットを作る前にガードを評価する（パターン R24） | `fix(render): el avance del iterador no puede quedar detras de un continue` |

---

## 21. 第 17 の概念：**それを支える初期化より弱い利用可能性のチェック**

### 21.1 パターン

あるサブシステムが関数をポインターで読み込み（OpenGL、Vulkan、ドライバー）、2 つのものを公開します。
読み込みの結果（どの関数が解決されたか）と、利用可能性の問い合わせです。問い合わせが読み込みより
**少なく** しか確かめないと、読み込みは失敗しているのに問い合わせはすべて問題ないと答える状態が
生まれます。

### 21.2 症状

- 特定のドライバーのマシンでだけ出る失敗：エンジンが描画の経路を進み、**null** の関数ポインターを
  呼ぶ。
- 症状はサブシステムを指さない。クラッシュは原因から遠い null の呼び出しの中で起きる。

### 21.3 原因

読み込みはエンジンが使う 30 個のポインターを確かめていましたが、利用可能性の問い合わせは
**1 つだけ** を見ていました。

### 21.4 正規の修正（パターン R25 — 利用可能性の問い合わせは読み込みの結果そのもの）

読み込みは結果を変数に保存し、問い合わせはそれをそのまま返します。2 つの答えが食い違うことは
ありません。

```cpp
inline bool inicializado = false;

inline bool init() {
    // ... carga de las funciones ...
    inicializado = pfnA && pfnB && /* todas las que se usan */;
    return inicializado;
}

inline bool available() { return inicializado; }
```

### 21.5 対策のチェックリスト

- [ ] 利用可能性の問い合わせは、独自の部分的なチェックではなく読み込みの結果を返す。
- [ ] ポインターで読み込んだ関数は、すべて使う前に確かめる。
- [ ] 「利用不可」の状態は、リソースを作成・バインドする **前に** 確かめる。

### 21.6 事例の記録

| # | 場所 | 操作 | ツール | 適用した修正 | コミット |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Rendering/Backend/GLFuncs.h` | OpenGL バックエンドが描画できるかを判断する | GCC/Clang と MSVC | `available()` は 30 個すべての関数を要求する `init()` の結果を返す（パターン R25） | `fix(render): la disponibilidad del backend comprueba todas las funciones` |

---

## 22. 第 18 の概念：**クリアしないフレームバッファーは描いたものを捨てる**

### 22.1 パターン

あるレンダラーはウィンドウのフレームバッファーに描き、その初期内容を当てにしています。色も深度も
クリアせず、ドライバーが深度バッファーを 1.0（深度テストが描くものをすべて通す値）にしておくことを
期待しています。

すべてのドライバーがそれを保証するわけではありません。初期値が 1.0 でないと、深度テスト（`LESS`）は
**すべての** フラグメントを拒み、空もジオメトリーも見えず、ウィンドウは黒いままです。

### 22.2 症状

- エクスポートしたゲームのウィンドウが真っ黒で開く。同じシーンがエディターでは正しく見える。
- ログは何も言わない。エラーも例外もなく、黒いピクセルだけ。
- 失敗はマシン次第：あるドライバーではバッファーが 1.0 で始まりシーンが現れ、別のドライバーでは
  現れない。

### 22.3 原因

エクスポートしたゲームのループはフレームバッファーをクリアしていませんでした。エディターは
クリアしていた（フレームの最初の `clearScreen`）ので、同じエンジンの 2 つのエントリーポイントの
うち、一方はフレームをクリアし、もう一方はしていませんでした。

### 22.4 正規の修正（パターン R26 — フレームはきれいな状態から始める）

各フレームは、外観プロファイルから来る色で色と深度をクリアして始めます。クリアは共有のヘルパー
（`FondoEscena::limpiar`）にあり、エディターとエクスポートしたゲームが同じようにフレームを
始めます：

```cpp
inline void limpiar(Rendering::Backend::IRenderBackend& backend,
                    const Apariencia& apariencia) {
    float fondo[3];
    color(apariencia, fondo);
    backend.setClearColor(fondo);
    backend.clearScreen(nullptr);
}
```

### 22.5 対策のチェックリスト

- [ ] 各フレームは色 **と** 深度のクリアで始まる。
- [ ] クリアの色は外観プロファイル（唯一の出どころ）から来る。2 つのエントリーポイントで繰り返す
      ばらばらの値ではない。
- [ ] エディターとエクスポートしたゲームは同じクリアのヘルパーを使う。

### 22.6 事例の記録

| # | 場所 | 操作 | ツール | 適用した修正 | コミット |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Runtime/main_juego.cpp` | エクスポートしたゲームのフレームの最初にフレームバッファーをクリアする | スクリーンショット + ピクセルの読み出し（`glReadPixels`） | フレームは `scene->gameScene()` の前に `FondoEscena::limpiar` で色と深度をクリアする（パターン R26） | `fix(export): el juego exportado limpia el frame antes de dibujar` |

---

## 23. 第 19 の概念：**別のツールしかコンパイルしないものは、誰もコンパイルしない**

### 23.1 パターン

エンジンのビルドが除外する翻訳単位（独自のプロジェクトを生成する別のツールのエントリーポイントだから）
は、どこでもコンパイルされません。スイートでも、CI でも、作業用のビルドでもです。そのエラーは、
ユーザーがエクスポートしたときに、エクスポート先のプラットフォームのツールチェーンで初めて現れます。

さらに、生成したプロジェクトがエンジンのビルドのフラグ（たとえば、エクスポートのツールチェーンに
含まれないサニタイザー）を受け継ぐと、失敗は「コンパイルできない」から「リンクできない」に変わります。

### 23.2 症状

- スイートも CI も緑なのに、エクスポートしたゲームがコンパイルできない。
- エラーはエクスポートするプラットフォームのブロック（`#ifdef _WIN32`）にあるので、Linux では
  見えもしない。
- リンクが `cannot find -lasan` で失敗する。生成したプロジェクトが、エンジンが既定で有効にする
  サニタイザーを有効にした。

### 23.3 原因

`src/Runtime/main_juego.cpp` はエンジンのライブラリーから外され（`list(REMOVE_ITEM SOURCES ...)`）、
エクスポーターが生成するプロジェクトだけがそれをコンパイルしていました。CI でその単位をコンパイル
する者はいなかったので、エラーは黙ってたまっていきました。さらに生成したプロジェクトは、MinGW の
ツールチェーンが対応していない `ENABLE_ASAN=ON` を受け継いでいました。

### 23.4 正規の修正（パターン R27 — 別のツールしかコンパイルしないものは、エンジンでもコンパイルする）

- エンジンは毎回のビルドで、その単位を専用のターゲットで（リンクせずに）コンパイルします。
  `runtime-compile-check` は `src/Runtime/main_juego.cpp` を、ゲームのバイナリーと同じヘッダーと
  定義でコンパイルします。
- プロジェクトを生成するツールは、必要なフラグを宣言します。エクスポートしたプロジェクトは
  `ENABLE_ASAN=OFF` を強制します。サニタイザーはエンジンの作業用ビルドのもので、エクスポートのもの
  ではないからです。

```cmake
if(NOT BUILD_RUNTIME)
    add_library(runtime-compile-check OBJECT ${SRC_DIR}/Runtime/main_juego.cpp)
    target_link_libraries(runtime-compile-check PRIVATE funshi_engine glfw)
endif()
```

### 23.5 対策のチェックリスト

- [ ] 外部のターゲットがコンパイルする単位には、すべてエンジンのビルドにそれをコンパイルする
      ターゲットがある（エラーを見つけるのはコンパイルで、リンクはシンボルのエラーを加えるだけ）。
- [ ] 生成したプロジェクトは、作業用ビルドのフラグをうっかり受け継がず、自分のフラグ（サニタイザー、
      ビルドの種類）を宣言する。
- [ ] そのターゲットは両方のプラットフォームの CI に入っている。エクスポートするプラットフォームの
      エラーはそこでしか見えない。

### 23.6 事例の記録

| # | 場所 | 操作 | ツール | 適用した修正 | コミット |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Runtime/main_juego.cpp` | Windows でエクスポートしたゲームのエントリーポイントをコンパイルする | GCC（MinGW） | ランタイムをエンジンの `runtime-compile-check` ターゲットでコンパイルし、CI が Linux と Windows でビルドする（パターン R27） | `ci: el runtime del juego exportado se compila en el build del motor` |
| 2 | `FunshiEngineGL/src/Exportador/GameExporter.cpp` | MinGW のツールチェーンでエクスポートしたゲームのバイナリーをリンクする | CMake + GCC（MinGW） | 生成したプロジェクトは `ENABLE_ASAN=OFF` を強制する。リンクがツールチェーンに含まれない `libasan` を求めていた（パターン R27） | `fix(export): el juego exportado enlaza con el toolchain de la plataforma` |

---

## 24. 第 20 の概念：**操作の結果は、操作が動いている間しか描かれない**

### 24.1 パターン

インターフェイスのパネルが長い操作（コンパイル、エクスポート、パッケージ化）を始め、続いている間は
その進捗とログを描きます。終わると、操作は結果（成功かエラー）をフィールドに書き込み、**「実行中」の
フラグを下ろします**。パネルはそのフラグが決めるものを描くので、フラグが下りるとまたフォームを描き、
メッセージ —何が起きたかを示す唯一の痕跡— はもう誰も読まないフィールドに残ります。

その結果、失敗は何もしなかったクリックとまったく同じに見えます。そして操作が始まりもしなかった
場合（データが足りなかったため）、ユーザーにはそれを知る手段がありません。操作が一度も名乗らな
かったので、ログにも何も出ません。

### 24.2 症状

- ボタンを押してもインターフェイスが「何もしない」。フォームはそのままで、進捗もエラーもない。
- エンジンのログに操作の痕跡がない（始まらなかった）、または始まったことは出ていても、どう
  終わったかは出ていない。
- 同じ失敗がいつも同じ経路で再現する（たとえば、エディターを特定の引数で起動したときだけ）。

### 24.3 原因

2 つのことが重なっています：

1. パネルは操作の状態ではなく「実行中」のフラグで何を描くかを決めていた。最終結果は独自のフェーズを
   持たず、操作が終わるとすぐに失われる。
2. 操作に必要なデータ（エクスポート元のプロジェクト）は、対話的な経路（メニューでプロジェクトを
   選ぶ）でしか届かなかった。ほかの経路 —たとえばプロジェクトを指定してエディターを起動する— では
   パネルは空のデータを受け取り、操作は始まる前に拒否され、理由もいっしょに失われていた。

### 24.4 正規の修正（パターン R28 — 結果を保持して表示する）

操作の状態は、インターフェイスを持たないドメインのクラスに、明示的なフェーズとともに置きます。
パネルはフェーズが示すものを描きます：

```cpp
enum class Fase { Configuracion, Exportando, Resultado };
enum class Resultado { Pendiente, Exito, Error };
```

- `finalizar(exito, mensaje)` はフェーズを `Resultado` にし、メッセージを **保持** します。パネルには
  その状態のためのビューがあり、ユーザーが閉じるまで理由を（緑か赤で）描きます。
- 前提条件は開始の **前に** 確かめ、満たされなければ理由を状態に残します（テキストを持ち去る
  `return` ではなく）。
- 操作に必要なデータは、操作を開けるすべての経路で伝えます。プロジェクトマネージャーは、ユーザーが
  手で選んだときだけでなく、起動時にプロジェクトが決まったときにもメニューバーに反映します。
- 操作は開始時にログ（stdout）で名乗ります。そうすれば「始まったか？」にはインターフェイスの印象では
  なく、ログが答えます。

### 24.5 対策のチェックリスト

- [ ] 操作の状態には、終了後も残る「終了」フェーズがあり、結果（成功／エラー）と理由を持つ。
- [ ] メッセージは、操作が動いている間だけでなく、それが存在する **すべての** フェーズで描かれる。
- [ ] 前提条件は開始前に確かめ、その理由は状態に残って見える。
- [ ] 操作に必要なデータは、操作を開けるすべての経路（引数付きの起動、プロジェクトの切り替えなど）で
      届く。
- [ ] 操作は開始時と終了時にログへ痕跡を残す。

### 24.6 事例の記録

| # | 場所 | 操作 | ツール | 適用した修正 | コミット |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/GUI/Export/ExportDialog.cpp` と `FunshiEngineGL/src/Proyectos/GestorDeProyectos.cpp` | エクスポートダイアログからスタンドアロンのゲームをエクスポートする | エディターのセッションログ（`[Exporter]` の痕跡なし）+ ダイアログの流れを再現するローカルのプローブ | 状態を結果フェーズと常に見える理由を持つ `EstadoExportacion` に移し、マネージャーは `--proyecto` で起動したときもメニューバーにプロジェクトを反映する（パターン R28） | `fix(exportacion): el proyecto llega al dialogo y el resultado no se pierde` |
| 2 | `FunshiEngineGL/src/Exportador/GameExporter.cpp` と `FunshiEngineGL/src/FileManager/Proceso.cpp` | スタンドアロンのゲームのエクスポート：ビルドの出力が失われていた（エディターのターミナルにしか出なかった） | エクスポート中にターミナルで見たビルド（ユーザーは後で確認できなかった） | エクスポートは専用のファイル（`logs/Exportacion_*.log`）に痕跡を残し、最後のメッセージがそのパスを示す。ビルドの各段階は上書きし合わずに同じファイルの末尾へ追記される（パターン R28） | `feat(exportacion): la traza de la exportación queda en un archivo` |

---

## 25. 第 21 の概念：**ライブラリーの依存関係は、それを使う側の依存関係でもある**

### 25.1 パターン

ライブラリーを同梱するバイナリーは、自分がインポートするものだけでなく、**それらがインポートする
ものすべて** を同梱しなければなりません。閉包は推移的です。A が B を、B が C をインポートするなら、
パッケージには A、B、C が必要です。

最初の段階（実行ファイルのインポートテーブル）だけをコピーすると、パッケージは不完全になります。
ゲームは起動し、2 段目の依存関係を求めたところで失敗します。

### 25.2 症状

- エクスポートしたゲームが起動し、システムがフォルダーにないライブラリーを求める（典型的には
  モデルのライブラリーが求める `zlib1.dll` や `libminizip-1.dll`）。
- 実行ファイルが直接インポートするライブラリーはフォルダーに **ある**。エラーはコピーからではなく、
  足りなかったものから来ている。
- 失敗はどのマシンでも再現し、環境に依存しない。

### 25.3 原因

依存関係のコピー処理は、実行ファイルがインポートするものをコピーし、それらの DLL が何をインポート
するかは見ていませんでした。Windows では、サードパーティーのライブラリー（assimp）はシステムの
ライブラリー（zlib、minizip）にリンクされます。リンカーはその依存関係を実行ファイルではなく、それを
使う DLL に残すので、実行ファイルのインポートテーブルには現れません。

### 25.4 正規の修正（パターン R29 — 依存関係の閉包は推移的）

- 実行ファイルはありのままに読みます。インポートテーブルを持つ PE で、求める DLL の正確な名前
  （バージョン付き）はそこから得られます。
- 閉包は **再帰的に** 計算します。コピーした DLL ごとにそのインポートを読んでそれもコピーし、
  繰り返しや循環を避けるために訪問済みの集合を使います。
- システムが持っている DLL はコピーしません（OS にある）。見つからないものはログで知らせます。
  ゲームは起動時にそれを求めるからです。

### 25.5 対策のチェックリスト

- [ ] 依存関係はバイナリーから読む（ライブラリーのバージョンが変わるたびに古くなる手書きのリストから
      ではない）。
- [ ] 閉包は推移的：コピーした各 DLL のインポートもたどる。
- [ ] 訪問済みの集合がある（循環と重複作業を避ける）。
- [ ] システムの DLL はコピーしない。システムのバージョンを覆い隠すもの（たとえばドライバーのものの
      代わりにソフトウェアの `opengl32.dll`）もコピーしない。
- [ ] 見つからないものはログで知らせる。

### 25.6 事例の記録

| # | 場所 | 操作 | ツール | 適用した修正 | コミット |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Exportador/GameExporter.cpp` | エクスポートしたゲームを必要な DLL とともにパッケージ化する | エクスポートした `.exe` の実行（`zlib1.dll` と `libminizip-1.dll` を求める）+ 実行ファイルとコピーした DLL の `objdump -p` | `ImportacionesPE`（インポートテーブルを読む）+ 依存関係の推移的な閉包（パターン R29） | `fix(export): el juego exportado lleva sus dependencias` |

---

## 26. 第 22 の概念：**コンパイルする 2 つの操作には、それぞれの作業ディレクトリーが必要**

### 26.1 パターン

コンパイルする操作は作業ディレクトリーに書き込みます。そのディレクトリーの名前が固定（たとえば
`<salida>_build`）だと、重なった 2 つの操作が同じ場所を共有します。1 つ目がコンパイルしている間に
2 つ目がディレクトリーを空にし、1 つ目はコンパイル中のコードとは無関係なビルドエラーで失敗します。

特徴的な症状：存在するファイルに対する `fatal error: opening dependency file ... No such file or
directory` と、進めていた変更が触れて **いない** ファイルでのエラーです。

### 26.2 症状

- エクスポートがビルドの途中で、存在していて誰も触っていないファイルの「dependency file」エラーで
  失敗する。
- もう一方の終了を待てばエクスポートは成功し、同時に実行すると失敗する。
- エラーは変更と関係のないファイルを指す。失敗はコンパイル中のコードのせいに見えるが、そうではない。

### 26.3 原因

ビルドディレクトリーは出力の名前に固定の接尾辞を付けて決めており、エクスポートは開始時にそれを
空にしていました（`remove_all`）。2 つのエクスポートが同時に走ると（たとえばエディターのものと
プローブのもの）、2 つ目が、コンパイル中の 1 つ目のディレクトリーを消してしまいます。

### 26.4 正規の修正（パターン R30 — コンパイルする操作ごとに専用のディレクトリー）

- ビルドディレクトリーは **操作ごとに専用** で、**アトミックに** 作ります（`create_directory` は
  すでに存在すれば失敗する）。だから同時にエクスポートする 2 つのプロセスが同じ名前を得ることは
  ありません。
- 置き場所は **システムの一時フォルダー** です。使い捨てで、失敗したエクスポートの残骸がそこに
  たまることはありません。
- エクスポートは正常に終わればそれを消します。失敗した場合、ディレクトリーは一時フォルダーに残ります
  （システムが自動で片付けます）。

### 26.5 対策のチェックリスト

- [ ] コンパイルする操作は、名前が固定の作業ディレクトリーを使わない。
- [ ] ディレクトリーはアトミックに確保する（誰が使うかを決めるのはディレクトリーの作成）。
- [ ] ディレクトリーは使い捨て（一時的）で、ユーザーのフォルダーに残骸を残さない。
- [ ] 作業ディレクトリーを消す前に、ほかの操作が使っていないことを確かめる。

### 26.6 事例の記録

| # | 場所 | 操作 | ツール | 適用した修正 | コミット |
|---|-----------|-----------|-------------|--------------|--------|
| 1 | `FunshiEngineGL/src/Exportador/GameExporter.cpp` | スタンドアロンのゲームをエクスポートする（2 つ同時） | エクスポートのログ（`logs/Exportacion_*.log`）：複数のファイルで `opening dependency file ... No such file or directory` エラー | `GameExporter::directorioBuildTemporal()`：システムの一時フォルダーに、アトミックに確保した専用のディレクトリー（パターン R30） | `fix(exportacion): cada exportacion compila en su propio directorio` |

---

## 27. 第 23 の概念：**システムのファイルのクリップボードはテキストではない**

### 27.1 パターン

OS のクリップボードが保持するのはテキストではなく **ファイル** で、プラットフォームごとに形式が
違います：

- **Windows**：`CF_HDROP`、つまりヘッダー（リストのオフセットと 2 つのフラグ）と、二重の null で
  終わる ANSI または UTF-16 のパスのリストからなる `DROPFILES` ブロック。文字列ではなく、**独自の
  構造を持つバイナリー形式** です。
- **Linux**：`text/uri-list`、つまり 1 行に 1 つの `file://` URI を並べたテキスト（名前は
  パーセントエスケープされる）。

ほとんどのウィンドウライブラリーが提供する「クリップボードのテキスト」の読み取りは、ファイルの
クリップボードには届きません。Windows ではコピーされているのがファイルだと空か null を返し、
Linux ではパスではなく URI を返します。

### 27.2 症状

- システムのファイルエクスプローラーでファイルをコピーしてあっても、`Ctrl+V` で貼り付けると何も
  起きない。
- クリップボードがパスではないテキスト（`file:///home/...`）を返し、コピーが「ファイルが見つから
  ない」で失敗する。
- Windows で、アクセント付きの文字や基本面の外の文字を含むパスが壊れて届く。クリップボードは
  UTF-16 で渡し、エンジンは UTF-8 で動いている。

### 27.3 原因

ファイルのクリップボードを、エディターのクリップボードと同じ単なるテキストだと思い込んでいました。
そうではありません。各 OS は独自の形式を公開し、Windows のシェルが公開するのはバイナリーです。

### 27.4 正規の修正（パターン R31 — 契約の背後にプラットフォームごとの読み取り器）

- ドメインは **システムの API と直接話しません**。実装がプラットフォームに属する契約
  （`IServicioPortapapeles`）にパスを求めます。
- 各実装は **システムの形式をパスのリストに変換** します。Windows では `DROPFILES` ブロック、
  Linux では `text/uri-list`（予備として単純なパスのリスト）。
- 変換は **純粋関数** にあります（バイトのブロックか文字列を受け取り、パスのリストを返す）。だから
  本物のクリップボードなしで、ヘッドレスで両方のプラットフォームでテストできます。
- UTF-16 のパスは読み取り時に **UTF-8 に変換** します。エンジンは UTF-8 で動いており、それぞれが
  別のエンコーディングで測られていたら、パスのバイト単位の比較は失敗します。

### 27.5 対策のチェックリスト

- [ ] ファイルを期待して「クリップボードのテキスト」を呼ばない。
- [ ] 各プラットフォームの形式は、使う側のコードに散らばらず、テスト済みの純粋関数にある。
- [ ] エンコーディングの変換は比較時ではなく **読み取り時** に行う。
- [ ] 「クリップボードがない」場合（デスクトップのないサーバー）は、失敗ではなく警告に落とす。

### 27.6 事例の記録

| # | 場所 | 操作 | ツール/OS | 適用した修正 | コミット |
|---|-----------|-----------|---------------|--------------|--------|
| 1 | `FunshiEngineGL/src/FileManager/PortapapelesSistema.cpp` | システムのファイルを `Ctrl+V` で貼り付ける | Windows（`CF_HDROP`）/ Linux（`text/uri-list`） | 契約 `IServicioPortapapeles` + プラットフォームごとの読み取り器 + `PortapapelesParsers.h` の純粋なパーサー（パターン R31） | `feat(explorador): arrastrar y pegar archivos del sistema` |

---

## 28. 第 24 の概念：**システムのドロップは GUI のフレームの外で届く**

### 28.1 パターン

ウィンドウライブラリーはファイルのドロップを、描画のフレームではなく **イベントループ** で渡します。
その瞬間、ビューは自分がどのフォルダーを表示しているかをまだ知りません。表示中のフォルダーは
フレームのデータ（ユーザーがナビゲーションで選んだもの）だからです。

### 28.2 症状

- ドロップしたファイルが、固定のフォルダーや、ウィンドウを開いたときのフォルダーに入り、ユーザーが
  目の前にしていたフォルダーには入らない。
- システムのコールバックからビューが変更され、フォルダーの走査が途中で無効になる（幽霊の項目、
  ぶら下がったポインター）。
- 行き先がドロップした場所で決まり、ユーザーは直せない。

### 28.3 原因

ドロップのコールバックを GUI のフレームのように扱っていました。その中でビューの状態を問い合わせ、
書き込んでいたのです。しかしコールバックの中では、その状態は前のフレームのもの（あるいはどの
フレームのものでもない）です。

### 28.4 正規の修正（パターン R32 — システムはキューに入れ、ビューが取り出す）

- システムのサービスはパスを **キューに入れ**、ビューには触れません。
- ビューは **自分のフレームでキューを取り出し**、そのときに表示中のフォルダーを知っています。
  行き先はそこで、新しいデータで計算します。
- キューはシステムのイベントスレッドと GUI のフレームの境界なので、保護します（システムは自分の
  スレッドからドロップを渡すことがある）。

### 28.5 対策のチェックリスト

- [ ] システムのコールバックはビューの状態を読みも書きもしない。
- [ ] 操作の行き先はコールバックではなくフレームで計算する。
- [ ] スレッドが異なるなら、システムと GUI の間のキューを保護する。
- [ ] イベントを渡す側（ウィンドウ）と消費する側（ビュー）は別々の部品で、その間に契約がある。

### 28.6 事例の記録

| # | 場所 | 操作 | ツール/OS | 適用した修正 | コミット |
|---|-----------|-----------|---------------|--------------|--------|
| 1 | `FunshiEngineGL/src/FileManager/ReceptorDropGlfw.cpp` + `ContentFolderInterface::contentGUI()` | システムのファイルエクスプローラーからエディターのウィンドウにファイルをドロップする | GLFW（ウィンドウへのドロップ） | 契約 `IServicioDrop`：サービスはキューに入れ、ビューは表示中のフォルダーを知っている自分のフレームで取り出す（パターン R32） | `feat(explorador): arrastrar y pegar archivos del sistema` |

---

## 29. 変更履歴

| 日付 | 作成者 | 変更 |
|-------|-------|--------|
| 2026-09-27 | Gianfranco Ivan Enrique | 文書を作成。事例の記録 #1–3。エージェント向けのテンプレートとチェックリストを定義。 |
| 2026-10-04 | Gianfranco Ivan Enrique | 事例 #4：ビルド時に焼き込んだ JVM のライブラリーが、JDK のルートを期待する場所に渡され、常に捨てられていた。焼き込んだデータの種類をチェックリストに追加。 |
| 2026-09-27 | Gianfranco Ivan Enrique | インストールしたバイナリーでスクリプトを割り当てたときのクラッシュを受けて、第 2 の概念（パターン R8、インストールディレクトリーへの書き込みの拒否）と事例の記録を追加。 |
| 2026-09-27 | Gianfranco Ivan Enrique | 幽霊オブジェクト「Scene」のバグ（H-17）を受けて、第 3 の概念（パターン R9、CRLF のテキストストリームでの `tellg`/`seekg` の紛らわしいオフセット）と事例 #1 を追加。 |
| 2026-09-27 | Gianfranco Ivan Enrique | vcvars の環境／追加の変数を渡したときのエラー 87（H-3 レベル 2）を受けて、第 4 の概念（パターン R10、`CreateProcessW` の UTF-16 ブロックには `CREATE_UNICODE_ENVIRONMENT` が必須）と事例 #1 を追加。 |
| 2026-09-28 | Gianfranco Ivan Enrique | 2 つのオブジェクトが同じスクリプトを使ったときの `ld` の `Permission denied`（H-20）を受けて、第 5 の概念（パターン R11、Windows では読み込んだ画像がファイルをロックする）と事例 #1 を追加。 |
| 2026-09-28 | Gianfranco Ivan Enrique | 第 1 の概念に事例 #4 を追加：パネル間のドロップ（ShowFolder → BrowseFile と、別フォルダーへの ShowFolder → ShowFolder）で、元と先のグリッドのキャッシュを明示的に無効化。 |
| 2026-09-29 | Gianfranco Ivan Enrique | 4.6 core のコンテキストでグラデーションの空が描かれなかったことを受けて、第 6 の概念（パターン R12、Core Profile のコンテキストは VAO をバインドしていない描画をすべて拒む）と事例 #1 を追加。 |
| 2026-10-04 | Gianfranco Ivan Enrique | インストールしたパッケージで C++ のスクリプトがコンパイルできなかったことを受けて、第 8 の概念（パターン R14、ビルド時に焼き込んだ値はそのマシンでしか通用しない）と事例 #1–#2 を追加。第 2 の概念の事例 #5（ユーザーごとのインストール、UAC なし）を記録。 |
| 2026-10-03 | Gianfranco Ivan Enrique | 第 7 の概念（パターン R13、互換性のための移行がエンジンのフォルダーを持ち去る）と事例 #1 を追加。`Program Files` にインストールしたときに起動ログが書かれなかったことを受けて、第 2 の概念（パターン R8、インストールディレクトリーへの書き込みの拒否）の事例 #4 を記録。 |
| 2026-10-11 | Gianfranco Ivan Enrique | パターンの表にパターン R15（パスの比較ではネイティブの区切り文字が優先）を追加：Windows では `std::filesystem` が `\logs` を組み立て、テストは `/` のリテラルと比べていたため、windows-latest でだけ 6 つのチェックが赤になっていた。 |
| 2026-10-11 | Gianfranco Ivan Enrique | パターン R16（`mtime` の分解能は FS ではなくツールチェーンで決まる）を追加：MinGW の CRT の読み取りは `stat`（1 秒）から来て、そのセッターはディレクトリーには効かないので、`FileSystemWatcher` のポーリングによる代替はそこで 1 秒未満の変更を見られない。ウォッチャーのコンストラクターは epoch ではなくルートの実際の mtime で初期化するようになり（起動時の無駄な再スキャンを避ける）、契約をテストできるよう間隔を注入可能にした。 |
| 2026-10-16 | Gianfranco Ivan Enrique | 第 9 の概念（パターン R17、マルチプロセスの Web エンジンはあなたのバイナリーを起動し直す）を追加：エディターとエクスポートしたゲームの `main` の最初に `CefExecuteProcess`、GL の後に初期化、フレームごとに汲み上げ、ImGui/GL を壊す前に終了処理。 |
| 2026-10-20 | Gianfranco Ivan Enrique | Visual Studio での Windows ビルドの configure の失敗を受けて、第 10 の概念（パターン R18、configure 時に生成したファイルは 1 つの構成でしか通用しない）と事例 #1 を追加：テスト用プラグインのパスを持つヘッダーが共有ファイルに生成され、CMake は構成ごとに 1 回書き込もうとして中断していた。 |
| 2026-10-20 | Gianfranco Ivan Enrique | Visual Studio でエンジンをリンクしたときの LNK2019 を受けて、第 11 の概念（パターン R19、定義と違う class-key で宣言した型は 2 つの別々のシンボルになる）と事例 #1–#2 を追加：`Mesh` と `Image` は `class` で前方宣言され、`struct` で定義されていて、MSVC は 2 つのシンボル名を区別する。 |
| 2026-10-20 | Gianfranco Ivan Enrique | Windows での `prefab-tests` の失敗を受けて、第 12 の概念（パターン R20、永続化した型の名前はコンパイラーに依存する）と事例 #1–#5 を追加：MSVC は `typeid().name()` に `"class Transform"` と書き、GCC のマングリングを手で切り詰める処理は `E` を含む名前を短くしていた。 |
| 2026-10-20 | Gianfranco Ivan Enrique | Windows での `tilemap-tests` の強制終了を受けて、第 13 の概念（パターン R21、RTTI なしでビルドしたサードパーティーのライブラリーは `dynamic_cast` を無効にする）と事例 #1–#2 を追加：vcpkg の Bullet のパッケージは `USE_MSVC_DISABLE_RTTI=ON` でビルドされ、シェイプに対する `dynamic_cast` は null の typeinfo を読んでいた。 |
| 2026-10-20 | Gianfranco Ivan Enrique | 第 14 の概念（パターン R22、バイナリーから読んだ長さを確保サイズに使う）と事例 #1–#3 を追加：スクリプトのパス、クリップ名、値ツリーの長さに上限を設け、残りの内容と照合するようにした。上限がないと、壊れたファイルが `std::length_error` でエンジンを強制終了させていた。 |
| 2026-10-20 | Gianfranco Ivan Enrique | 第 15 の概念（パターン R23、保存した値のタグがフィールドと合わなくなる）と事例 #1 を追加：フィールドの型を変えたスクリプトがインスペクターの `std::variant` に古い選択肢を残し、ImGui の描画が `std::bad_variant_access` で強制終了していた。 |
| 2026-10-20 | Gianfranco Ivan Enrique | 第 16 の概念（パターン R24、`continue` がイテレーターの前進を飛ばし、ループが終わらない）と事例 #1 を追加：バックエンドが利用できないと、エディターのプレビューの処理が同じ要素で回り続けていた。 |
| 2026-10-20 | Gianfranco Ivan Enrique | 第 17 の概念（パターン R25、それを支える初期化より弱い利用可能性のチェック）と事例 #1 を追加：OpenGL バックエンドの `available()` は、読み込みが要求する 30 個の関数のうち 1 つしか確かめていなかった。 |
| 2026-10-21 | Gianfranco Ivan Enrique | 第 18 の概念（パターン R26、フレームはきれいな状態から始める）と事例 #1 を追加：エクスポートしたゲームはフレームバッファーをクリアしておらず、そのマシンのドライバーでは深度バッファーが 1.0 で始まらず、ウィンドウが黒いままだった。 |
| 2026-10-21 | Gianfranco Ivan Enrique | 第 19 の概念（パターン R27、別のツールしかコンパイルしないものは、誰もコンパイルしない）と事例 #1–#2 を追加：エクスポートしたゲームのエントリーポイントはどのビルドにも入っておらず（エクスポーターだけがコンパイルしていた）、生成したプロジェクトはエクスポートのツールチェーンに含まれないエンジンのサニタイザーを受け継いでいた。 |
| 2026-10-21 | Gianfranco Ivan Enrique | 第 20 の概念（パターン R28、操作の結果を保持して表示する）と事例 #1 を追加：エクスポートダイアログはエクスポートが動いている間しか理由を描かず、`--proyecto` でエディターを起動するとダイアログは空のプロジェクトを受け取っていた。エクスポートは拒否され、失敗は失われていた。 |
| 2026-10-21 | Gianfranco Ivan Enrique | 第 21 の概念（パターン R29、ライブラリーの依存関係は、それを使う側の依存関係でもある）と事例 #1 を追加：エクスポートしたゲームは自分がインポートする DLL しか同梱せず、それらがインポートするもの（モデルのライブラリーの zlib と minizip）は漏れていた。起動時にシステムがそれを求めていた。 |
| 2026-10-21 | Gianfranco Ivan Enrique | 第 22 の概念（パターン R30、コンパイルする 2 つの操作には、それぞれの作業ディレクトリーが必要）と事例 #1 を追加：エクスポートは開始時に空にする固定の名前 `<salida>_build` でコンパイルしており、同時に 2 つのエクスポートが走ると互いに踏みつけ、1 つ目がコードと無関係な「dependency file」エラーで失敗していた。 |
| 2026-10-21 | Gianfranco Ivan Enrique | パターン R28（操作の結果を保持して表示する）の 2 つ目の事例を追加：エクスポートのビルドの出力はエディターのターミナルにしか出ず、後で確認できなかった。今は専用のトレースファイルに残り、最後のメッセージがそのパスを知らせる。 |
| 2026-10-21 | Gianfranco Ivan Enrique | 第 23 と第 24 の概念（パターン R31、システムのファイルのクリップボードはテキストではない。パターン R32、システムのドロップは GUI のフレームの外で届く）を、それぞれ事例 #1 とともに追加：ファイルのクリップボードは Windows では `CF_HDROP` ブロック、Linux では `text/uri-list` として公開され、ドロップはウィンドウライブラリーがイベントループで渡すので、そのときビューはどのフォルダーを表示しているかをまだ知らない。 |
| 2026-10-21 | Gianfranco Ivan Enrique | パターン R7（キャッシュの明示的な無効化）の事例 #5–#6 を追加：「Copy Exist File」メニューはグリッドのキャッシュを無効化せずにファイルをコピーしており、システムからの取り込みもそうしていなかった。 |

---

*この文書は生きています：このクラスの新しいバグは、それぞれ自分の概念の表に記録しなければなりません（第 1 は §2、第 2 は §6.5、第 3 は §7.5、第 4 は §8.5、第 5 は §9.5、第 6 は §10.5、第 7 は §11.5、第 8 は §12.6、第 9 は §13.6、第 10 は §14.6、第 11 は §15.6、第 12 は §16.6、第 13 は §17.6、第 14 は §18.6、第 15 は §19.6、第 16 は §20.6、第 17 は §21.6、第 18 は §22.6、第 19 は §23.6、第 20 は §24.6、第 21 は §25.6、第 22 は §26.6、第 23 は §27.6、第 24 は §28.6）。新しいパターンが見つかったら §4 に追加します。*

## CEF：InitializeICU での「Invalid file descriptor to ICU data received」

- **症状**：`FUNSHI_CEF=ON` でエンジンを起動すると、`CefInitialize` が
  `base::i18n::InitializeICU()` で `Invalid file descriptor to ICU data received`
  とともに強制終了する（SIGTRAP）。ビルドとテストは通り、実際の起動だけが失敗する。
- **証拠**：`gdb` のバックトレースは `CefInitialize` →
  `content::ContentMainRunnerImpl::Initialize` → `base::i18n::InitializeICU` での失敗を示す。
  `icudtl.dat` はバイナリーの隣にあり、正しい（マジック `90 00 da 27`）。
- **考えられた原因**：動作するプローブ（`sondas/cef_probe/`）とエンジンの、CEF の起動の
  違い（argv[0]/cwd、`v8_context_snapshot.bin` や `chrome_*.pak` のような補助ファイル、
  または `CefSettings` の設定）。プローブは起動するが、同じリソースがあるのにエンジンは起動しない。
- **本当の原因（2026-10-17 に解決）**：CEF は `icudtl.dat`（とほかのリソース）を実行ファイルの
  隣ではなく **`libcef.so` のディレクトリー** で探す。ビルドでは `libcef.so` は
  `build-cef/cef/.../Release/` にあり、リソースは `build-cef/`（バイナリーの隣）に
  コピーされていた。だから `InitializeICU` は無効な fd を受け取っていた。
- **修正**：`icudtl.dat`（と `v8_context_snapshot.bin`、`resources.pak`、
  `chrome_*.pak`、`locales/`）を `libcef.so` のディレクトリーにコピーする。その後、
  エンジンは `[webui] Backend activo: cef` で起動した。
- **状態**：開発用ビルドでは解決。エクスポートと CI が動くよう、CMake の POST_BUILD は
  リソースを実行ファイルの隣だけでなく `libcef.so` の隣にもコピーしなければならない。
  `resources.pak` の警告（cwd に見つからない）は軽微で、そのファイルもコピーすれば解決する。
- **チェックリスト**：プローブのファイルがすべてコピーされていること
  （`v8_context_snapshot.bin`、`chrome_100/200_percent.pak`、`resources.pak`、
  `icudtl.dat`、`locales/`、`libcef.so`）、`CefExecuteProcess` が `main` で最初に
  呼ばれること、`argv[0]` が本物のバイナリーを指すことを確かめる。
