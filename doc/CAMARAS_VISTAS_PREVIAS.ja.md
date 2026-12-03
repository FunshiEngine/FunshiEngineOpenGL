# カメラとライブプレビュー（フェーズ 2）

[Español](CAMARAS_VISTAS_PREVIAS.md) · [English](CAMARAS_VISTAS_PREVIAS.en.md) · [Português](CAMARAS_VISTAS_PREVIAS.pt.md) · [Русский](CAMARAS_VISTAS_PREVIAS.ru.md) · [Deutsch](CAMARAS_VISTAS_PREVIAS.de.md) · **日本語**

フェーズ 2 のドキュメントです。カメラはグローバルなオブジェクト（`Camera`）から、`GameObject` に
結び付く **コンポーネント**（`CameraComponent`）になり、**ライブプレビュー** を備えました。
*プレビュー* のチェックボックスを有効にした各カメラは、シーンをテクスチャ（FBO）に描画し、
専用の ImGui ウィンドウ（「プレビュー：\<名前\>」）に表示します。

編集の流れ（「カメラ」ウィンドウ）、見つかったクラッシュの解決、プレビューウィンドウが真っ黒に
なる不具合の診断を含みます。

---

## 1. 作ったものの概要

| 部品 | 解決すること |
|---|---|
| `CameraComponent` | 任意の `GameObject` に付けられるコンポーネントとしてのカメラ。ビューは持ち主のグローバルな `Transform` から求めます。独自の FPS ナビゲーション、ビュー／投影行列、ライブプレビュー用の `pintar` フラグ。 |
| `RenderTarget` | GLAD/glew を使わない、FBO（フレームバッファー + カラーテクスチャ + 深度レンダーバッファー）によるテクスチャへの描画。関数は `glfwGetProcAddress` でポインターとして読み込みます。 |
| 「カメラ」ウィンドウ | アクティブなビューからカメラを作る、ナビゲーションに使うカメラを選ぶ、プレビューのオン／オフ、削除。 |
| プレビュー | カメラごとの受動的な ImGui ウィンドウで、そのカメラが見ているものをリアルタイムに表示します。 |
| クラッシュの修正 | `CameraComponent` によるシリアライズの破損と、視錐台マーカーの stack-buffer-overflow（カメラ 2 台以上）。 |
| 描画の修正 | FBO の描画先バッファーの状態（`glDrawBuffer`）が原因でプレビューウィンドウが真っ黒になる問題。 |

---

## 2. `CameraComponent` — コンポーネントとしてのカメラ

ファイル：`src/Objetos/Componentes/CameraComponent.h`（+ `.cpp`）。

`Light` と同じパターンです。`GameObject`、ふつうは `Transform` を持つ空のオブジェクトに付けます。
ビューの位置／向きは持ち主の **グローバル** な `Transform` から求めるので、ギズモと
インスペクターでカメラを他のオブジェクトと同じように編集できます。

内部状態：

- `m_pos[3]`、`m_dir[3]`、`m_left[3]`、`m_up[3]` — ビューの基底。
- `yawX` / `yawY` — マウスによる回転の累積（FPS ナビゲーション）。
- `speed`（5.0）、`fov`（45°）、`nearPlane`（0.1）、`farPlane`（1000）。
  - 注：メインパスは以前 `gluPerspective(far=500)` を使っていました。今は常に
    `farPlane = 1000` を使います。
- `pintar`（bool、既定は `false`）— ライブプレビューのフラグ。コンポーネントの他の部分と一緒に
  シリアライズされます。

主な API：

- `setUp(GameObject*)` — カメラを持ち主に結び付けます。
- `getViewMatrix(float*)` / `getProjectionMatrix(float*, float aspect)` — キャッシュしない
  行列。ビューは現在の `Transform` から計算し直します（ギズモ、ピッキング、描画が同じ情報源を
  共有します）。
- `forward/back/left/right/up/down/diagonales(float dt)` と `updateYaw(dx, dy)` — FPS
  ナビゲーション（古い `Camera` と同じ API）。
- `getPintar()/setPintar(bool)` — プレビューの制御。

---

## 3. `RenderTarget` — テクスチャへの描画（FBO）

新しいファイル：`src/Rendering/RenderTarget.h`（+ `.cpp`）。

目的：GLAD/glew に頼らず、任意のカメラからシーンをテクスチャに描くことです。FBO はシステムの
`gl.h` がすべてのプラットフォームで宣言しているわけではない拡張機能なので、GLFW と同じ仕組みで
ポインターとして読み込みます：

```cpp
typedef void (GLAPIENTRY* FN_BindFramebuffer)(GLenum, GLuint);
// ... 10 punteros: Gen/Delete/Bind Framebuffer y Renderbuffer,
//     FramebufferTexture2D, FramebufferRenderbuffer, RenderbufferStorage,
//     CheckFramebufferStatus ...
template <typename T>
void cargar(const char* nombre, T& destino) {
    if (!destino) destino = reinterpret_cast<T>(glfwGetProcAddress(nombre));
}
bool funcionesCargadas() {
    cargar("glGenFramebuffers", pfnGenFramebuffers);
    cargar("glBindFramebuffer", pfnBindFramebuffer);
    // ...
    return /* todos no nulos */;
}
```

ライフサイクル／操作：

- `resize(w, h)` — FBO + RGBA8 テクスチャ（フィルター `GL_LINEAR`、`GL_CLAMP_TO_EDGE`）+
  深度レンダーバッファー `GL_DEPTH_COMPONENT24` を作り、カラーを `GL_COLOR_ATTACHMENT0` に、
  深度もアタッチし、`glCheckFramebufferStatus` を確認します。サイズが変わらなければ何もしません
  （こうしてフレーム間でテクスチャを再利用します）。
- `bind()` — `glBindFramebuffer(GL_FRAMEBUFFER, fbo)` **に加えて、FBO の描画先／読み取り
  バッファーを強制します**（§6.3 を参照。真っ黒なウィンドウの修正です）：

```cpp
void RenderTarget::bind() {
    if (!fbo || !pfnBindFramebuffer) return;
    pfnBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glDrawBuffer(GL_COLOR_ATTACHMENT0);
    glReadBuffer(GL_COLOR_ATTACHMENT0);
}
```

- `unbind()` — フレームバッファー 0（ウィンドウ）に戻します。
- FBO は **オブジェクトごとにフレーム間で再利用** されます。サイズが変わらない限り作り直さない
  ので、GPU 上でテクスチャを作っては捨てることを避けられます。
- `funcionesCargadas()` が失敗した場合（FBO のない GPU）、
  `[RenderTarget] FBO no disponible en este GPU.` を出力し、プレビューは単に描かれません。

---

## 4. `GameScene` のプレビューのパイプライン

### 4.1 `dibujarViewportsPrevios()` — FBO へのパス

メインパスの **前** に、毎フレーム実行します：

1. `CameraComponent` を持ち `getPintar() == true` の `GameObject` を順に処理します。
2. `camara->setUp(objeto)`（持ち主に結び付けます）。
3. そのオブジェクト用に再利用する `RenderTarget` を取得または作成します。
4. `resize(400, 250)` → `bind()` → `glViewport(0,0,400,250)` →
   `glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT)`（バッファーを消去する修正と同じ考え方で、
   最初のフレームのごみを防ぎます）。
5. `aspect = 400/250` でそのカメラのビュー／投影を計算します。
6. `dibujarEscena(view, projection, objeto)` — 追加の引数は **「目」**、つまり見ている
   カメラです。そのカメラの視錐台マーカーは描きません（自分自身は描きません）。
7. `RenderTarget::unbind()`。

```cpp
camara->setUp(objeto);
// reutilizar el FBO del frame anterior del mismo objeto...
target->resize(kPreviewW, kPreviewH);
target->bind();
glViewport(0, 0, kPreviewW, kPreviewH);
glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

float view[16], projection[16];
camara->getViewMatrix(view);
camara->getProjectionMatrix(projection,
                            kPreviewW / (float)kPreviewH);
dibujarEscena(view, projection, objeto);
RenderTarget::unbind();
```

定数：`kPreviewW = 400`、`kPreviewH = 250`（`GameScene.h`）。

### 4.2 「目」を使った描画への作り替え

`dibujarEscena(view, projection, camaraOjo)` → `dibujarGameObjectsConOjo(...)` →
`dibujarObjectConOjo(...)`。以前は `Camera` から直接描いていました。現在の描画はアクティブ
カメラの行列を共有し、視錐台マーカーは目では **ない** カメラについてだけ描きます。

メインパス（`gameScene()`）：

```cpp
dibujarViewportsPrevios();
RenderTarget::unbind();          // volver al framebuffer de la ventana
glViewport(0, 0, fbW, fbH);
// view/projection de getActiveCamera()
dibujarEscena(view, projection, activeCameraObject);
```

### 4.3 `pintarViewportsGUI()` — テクスチャの表示

`GUI()` の中（エディターがアクティブなときだけ。§7 を参照）：

- 各プレビューについて `ImGui::Begin("プレビュー：<inputName>")` を描きます。
- 400×250 の `ImGui::Image` で、**UV を上下反転** `(0,1) → (1,0)` します。FBO のテクスチャは
  原点が左下にあるためです。
- テクスチャ id を `ImTextureID` にキャストするときは、64 ビットのポインターで切り捨てが
  起きないよう `(intptr_t)` を使います。
- `ImGui::SetNextWindowSize(..., ImGuiCond_Once)` で初期サイズを固定します（ImGui 標準の
  ドッキング拡張による、浮動／折りたたみ可能なウィンドウ）。

---

## 5. 「カメラ」ウィンドウ — 編集の流れ

`GUI()` の中：`pintarVentanaCamaras()`（唯一のウィンドウ `ventanaCamarasAbierta`。既定で
開いています）。

### 5.1 `agregarCamaraEnVistaActiva()` — カメラの作成

1. アクティブなカメラを確保し（`getActiveCamera()`）、そのグローバルな `Transform` を取ります。
2. `editorController->createGameObject` で空の `GameObject`（`Modelos3D(nullptr)`）を作ります。
3. アクティブカメラのグローバルな `Transform` の **移動と回転** をコピーします（新しいカメラは
   同じところを向いて生まれます）。
4. `"Camara N"` のような一意の名前（`N` は `contadorCamaras` から取り、重複を確認）— ImGui は
   タイトルでウィンドウを識別し、プレビューはオブジェクトの名前を使うので必要です。
5. `pintar = true`（プレビューが自動で現れます）、`setActiveCamera(creada)`、そしてギズモで
   配置できるよう `selectObject(creada)`。

### 5.2 ウィンドウの要素

- **「カメラを追加」** ボタン → アクティブなビューにカメラを作ります（上記参照）。
- カメラを持つオブジェクトの一覧。各行には次があります：
  - `Selectable "使用"` → `setActiveCamera(objeto)`（ナビゲーションとメインビューがその
    カメラに切り替わります）。ツールチップ：*「このカメラを使う（ナビゲーション + ビュー）」*。
  - `Checkbox "プレビュー"` → `camara->setPintar(...)`（プレビューウィンドウのオン／オフ）。
  - `SmallButton "削除"` → カメラを削除します。それが `requestedActiveCamera` だった場合は
    クリアします（`getActiveCamera` が計算し直すように）。一覧を変更した後は `break` します
    （もう存在しないノードを走査し続けないため）。

### 5.3 アクティブカメラの決定

`getActiveCamera()`（無限再帰なし。初期カメラを作るのは 1 回だけ）：

1. `requestedActiveCamera` が `sceneRegistry` にまだ存在し、`CameraComponent` を保っていれば
   → それがアクティブです。もう存在しなければ `nullptr` にリセットします。
2. そうでなければ、シーンの **最初の** カメラ（線形探索）。
3. シーンに 1 台もなければ → `Transform`（位置 `(0, 8, 40)`、グリッドのある原点に向かって
   `-Z` を向く。以前の位置 `(1, 1, -50)` はグリッドに背を向けていました）+ `CameraComponent` を
   持つ空のオブジェクト `"CamaraPrincipal"` を作り、もう一度試します。

`setActiveCamera(object)` は、オブジェクトが `sceneRegistry` に存在し `CameraComponent` を
持つことを確認してから、`requestedActiveCamera` に割り当てます。

---

## 6. フェーズ 2 で見つかり修正した不具合

### 6.1 カメラを含む保存／読み込みでの破損（シリアライズ）

**症状：** カメラを追加してシーンを保存／再読み込みすると、アプリが終了しました。

**原因：** シーンは終了時に自動保存され、起動時に自動読み込みされます（`main.cpp`）。
`ComponentFactory` は `"Camera"` 型しか認識していませんでしたが、シリアライズが残す RTTI 名は
`"CameraComponent"`（`demangle(typeid(...).name())` の結果）です。名前を認識できないため
`loadComponent` がコンポーネントを読み飛ばし、バイナリーストリームが **ずれて** いました →
データが壊れ、カメラを含むシーンの読み込みでクラッシュ。

**修正**（`src/Objetos/Componentes/ComponentFactory.cpp`）：

```cpp
if (typeName == "CameraComponent" || typeName == "Camera")
    return std::make_unique<CameraComponent>();
```

`"Camera"` は後方互換の別名として残しています。

### 6.2 視錐台マーカーの stack-buffer-overflow

**症状：** シーンにカメラが 2 台以上あるとクラッシュ（stack-buffer-overflow）。

**原因：** `dibujarMarcadorCamara` は各カメラの視錐台の八面体を、添字が 0〜7 の
`edges[12][2]` の表で描いていましたが、頂点は 4 要素ずつの別々の配列 `vN[4][3]` /
`vF[4][3]` にありました。`vN[7]` へのアクセスはスタック外の読み取りです。gdb + ASan
（サニタイザー付きビルド。§8 を参照）で再現しました。

**修正：** 8 頂点の配列 1 つにまとめます：

```cpp
float vFrustum[8][3];   // se llena con los 4 del near + 4 del far
// edges[12][2] indexa 0..7 sobre vFrustum
```

### 6.3 プレビューウィンドウが真っ黒／「何もしない」

**症状（ユーザーの報告）：** *「プレビューウィンドウが何もしない。そのウィンドウにカメラの
映像が出るはずなのに」*：ウィンドウは出るものの、空で動きがありませんでした。

**診断（どう見つけたか）：** プレビューのパスの中に一時的にピクセルのプローブを仕込みました
（`glReadPixels` で FBO を読み、黒でないピクセルを数える）。結果ははっきりしていました：

| 状況 | 黒でないピクセル（100 000 中） |
|---|---|
| 明示的な `glDrawBuffer` なしで FBO に `dibujarEscena` | **0**（空のテクスチャ） |
| 描く前に確認用の `glClear`（青）を実行 | 23 180（FBO は **描けている**） |
| `glDrawBuffer(GL_COLOR_ATTACHMENT0)` + `glClear` | **92 330** |

FBO への書き込みは正しく、問題は **描画先バッファーの状態** でした。古い GL コンテキストでは
FBO の `DRAW_BUFFER` が `GL_BACK` のまま残ることがあり、その場合すべての描画が捨てられて
テクスチャは黒いままです — まさに「何もしない」ウィンドウです。

**修正**（2 つ）：

1. `RenderTarget::bind()` が FBO の正しい描画先を強制します：
   ```cpp
   glDrawBuffer(GL_COLOR_ATTACHMENT0);
   glReadBuffer(GL_COLOR_ATTACHMENT0);
   ```
2. プレビューのパスは `bind()` + `glViewport` の後に明示的に `glClear(COLOR | DEPTH)` を
   実行します（最初のフレームにごみが出ません）。

**小さな発見（今は未修正）：** `mallaScene` は先行する `glNewList` なしに `glEndList()` を
呼んでいます → 固定パイプラインが許容する無害な `glGetError() == 0x0502`
（GL_INVALID_OPERATION）が出ます。また `ImGuizmo.cpp:1029-1031` に **無害な** UBSan の警告
（値 `4294967295` を `OPERATION` として読む）が残っています。実行は中断しません。

---

## 7. フレームのしくみ（まとめ）

```
gameScene()                                   (cada frame)
  ├─ getActiveCamera()                          → cámara activa (+ "ojo")
  ├─ dibujarViewportsPrevios()                  → pasada FBO por cámara con "pintar"
  │    ├─ bind FBO reutilizado + viewport 400x250 + glClear
  │    ├─ getViewMatrix/getProjectionMatrix(400/250)
  │    └─ dibujarEscena(view, proj, ojo)        → escena + marcadores (menos el ojo)
  ├─ RenderTarget::unbind() + glViewport(0,0,fbW,fbH)
  ├─ dibujarEscena(view, proj, activeCameraObject)  ← pasada principal (ventana)
  ├─ picking + gizmo ImGuizmo (sobremirada)
  └─ si isEditorActivo():
       GUI()
         ├─ pintarViewportsGUI()                → ventanas "Vista previa: <nombre>"
         └─ pintarVentanaCamaras()              → ventana "Cámaras"
```

- **プレビュー** は毎フレーム描画されます（400×250 の軽いパス）。**ウィンドウ** はエディターが
  アクティブなときだけ描かれます。
- メインパスは常にビューポート全体でフレームバッファー 0 に戻るので、FBO を操作してもメイン
  ウィンドウが汚れません。

---

## 8. 確認と再現

**ビルド（サニタイザー付きの Debug。重要な点）：** CMake は既定で AddressSanitizer + UBSan を
有効にします — §6.2 のオーバーフローはこれで捕まえました。

```bash
cmake --build build --target FunshiEngineGL -j4
```

> 経緯についての注：これらの不具合を再現するため、一時的に診断用の仕込み（起動時のカメラの
> 直結と、環境変数で制御するピクセルのプローブ）を使いました。どちらのブランチも取り消して
> おり、最終的なコードには含まれていません。修正は Debug ビルドのサニタイザーで確認しました。

---

## 9. 作成／変更したファイル

| ファイル | 変更 |
|---|---|
| `src/Rendering/RenderTarget.h` / `.cpp` | **新規。** `glfwGetProcAddress` のポインターを使う、テクスチャ描画用の FBO。 |
| `FunshiEngineGL/FunshiEngineGL.vcxproj` / `.filters` | **削除。** 別のマシンの絶対パス（ダウンロードフォルダーの `glad.c`）を含んでおり、CMake がすでに Visual Studio のプロジェクトを生成するので、ビルドの `.sln` で十分です。 |
| `src/Objetos/Componentes/CameraComponent.h` / `.cpp` | コンポーネントとしてのカメラ + `pintar` フラグ。 |
| `src/GUI/ObjetosGUI/Camera/SettingsCamera.h` / `.cpp`（と GUI への登録） | `CameraComponent` を検査し、FOV／クリップ面／speed とプレビューのチェックボックスを表示します。 |
| `src/Objetos/Componentes/ComponentFactory.cpp` | `"CameraComponent"` を受け付けます（§6.1 の修正）。 |
| `src/Scenes/GameScene.h` / `.cpp` | 目を使う `dibujarEscena`/`dibujar*ConOjo`、`dibujarViewportsPrevios`、`pintarViewportsGUI`、`pintarVentanaCamaras`、`getActiveCamera`/`setActiveCamera`/`agregarCamaraEnVistaActiva`、`vFrustum[8][3]` を使うマーカー（§6.2 の修正）、`glClear` 付きのプレビューパス（§6.3 の修正）。ヘッダーに `GUI()` を復元。 |
| `src/Rendering/RenderTarget.cpp` | `bind()` 内の `glDrawBuffer`/`glReadBuffer`（§6.3 の修正）。 |

---

## 10. 使い方（エディターでの流れ）

1. エディターを開いて `E` を押します（メニュー／エディターがアクティブ → 「カメラ」ウィンドウと
   プレビューが現れます）。
2. 現在のビューを配置します（WASD + FPS 風のマウス）。
3. 「カメラ」で **カメラを追加**：その位置／向きにカメラ付きの空のオブジェクトが作られ、選択された
   ままになります（ギズモで動かします。`1`/`T` で移動、`2`/`R` で回転、`3`/`U` で拡大縮小）。
   プレビュー「プレビュー：Camara N」が有効な状態で現れ、それがアクティブカメラになります。
4. 別のカメラで **使用** → ナビゲーションとメインビューがそのカメラに切り替わります。
5. **プレビュー**（チェックボックス）→ 各プレビューウィンドウのオン／オフ。
6. **削除** → カメラ（とそのウィンドウ）を削除します。
7. 閉じるとシーンは自動保存され、開くと自動で読み込まれます（破損なし）。

---

## 11. 未解決の点／次の候補

- [ ] プレビューウィンドウを **選択** とつなぐ：プレビュー内をクリックしてそのカメラを選ぶ
      （現在は受動的です）。
- [ ] ゲームプレイ中にプレビューウィンドウを「カメラモニター」として表示する：FBO のパスは
      すでに毎フレーム実行されていますが、ウィンドウはエディターがアクティブなときしか
      描かれません。
- [ ] `mallaScene` の孤立した `glEndList()` を整理する。
- [ ] バイナリーシリアライズのバージョン管理／検証（今後コンポーネントを変えるとき、§6.1 の
      ようなずれを防げます）。

> このフェーズの後に解決済み：`ImGuizmo` の UBSan の警告（不正な操作 4294967295）は
> `Manipulate` の冒頭で `mOperation` を初期化して修正しました。物理は Play モード以外では
> シミュレーションしなくなりました。ギズモがコライダーのワイヤーフレームと二重に見えることも
> なくなりました。
