# レンダリングパイプライン — FunshiEngineOpenGL

[Español](PipelineRenderizado.md) · [English](PipelineRenderizado.en.md) · [Português](PipelineRenderizado.pt.md) · [Русский](PipelineRenderizado.ru.md) · [Deutsch](PipelineRenderizado.de.md) · **日本語**

OpenGL 3.3/4.3 Core および OpenGL ES 3.0 バックエンドから、フレームごとの各パス、シェーダー、シャドウ、可視性判定、`LoteEstatico`、クラスター、Hi-Z、CDLOD テレイン、2D、パーティクル、3D SDF Canvas、ポストプロセスに至るグラフィックスサブシステム（`Rendering/`、`Iluminacion/`）のステップバイステップ技術ドキュメントです。

---

## 1. グラフィックスバックエンド (`Rendering/Backend/`)

配置場所: `CacheEstadoGL.{h,cpp}`、`IRenderBackend.h`、`OpenGL3Backend.{h,cpp}`、`OpenGL3Backend{Arreglos,Estado,Lectura,Targets,Texturas}.cpp`、`GLFuncs.h`、`CapacidadesGrafico.h`。

関係の表記規則: `<|--` 継承、`<|..` インターフェース実装、`*--` コンポジション（所有）、`o--` 集約、`-->` 関連／利用、`..>` 依存（所有を伴わない利用）。

```mermaid
classDiagram
    class IRenderBackend {
        <<interface>>
        +init() bool
        +available() bool
        +capacidades() CapacidadesGrafico
    }
    class OpenGL3Backend {
        -meshes_: unordered_map~Handle, GpuMesh~
        -lineBatches_: unordered_map~Handle, GpuLineBatch~
        -particulasBatches_: unordered_map~Handle, GpuParticulasBatch~
        -targets_: unordered_map~Handle, GpuTarget~
        -depthTargets_: unordered_map~Handle, GpuDepthTarget~
        -depthCuboTargets_: unordered_map~Handle, GpuDepthCuboTarget~
        -lecturas_: LecturaColor[3]
        -vboInstancias_: unsigned int
        -vaoPantallaCompleta_: unsigned int
    }
    class GpuMesh {
        <<struct>>
        +vao: unsigned int
        +buffers: unsigned int[8]
    }
    class GpuLineBatch {
        <<struct>>
        +vao: unsigned int
        +vbo: unsigned int
    }
    class GpuParticulasBatch {
        <<struct>>
        +vao: unsigned int
        +vbo: unsigned int
    }
    class GpuTarget {
        <<struct>>
        +fbo: unsigned int
        +depthTex: unsigned int
        +colorTex: unsigned int
    }
    class GpuDepthTarget {
        <<struct>>
        +fbo: unsigned int
        +depthTex: unsigned int
        +size: int
    }
    class GpuDepthCuboTarget {
        <<struct>>
        +fbo: unsigned int
        +depthCuboTex: unsigned int
        +size: int
    }
    class LecturaColor {
        <<struct>>
        +pbo: unsigned int
        +fence: void*
        +ancho: int
        +alto: int
        +orden: uint64_t
    }
    class CapacidadesGrafico {
        <<struct>>
        +versionMayor: int
        +versionMenor: int
        +esGLES: bool
        +compute: bool
        +drawIndirect: bool
        +multiDraw: bool
        +lecturaAsincrona: bool
    }
    class GLFuncs {
        <<namespace>>
        +init() bool
        +available() bool
        +instanciadoDisponible() bool
        +lecturaAsincronaDisponible() bool
    }

    SceneRenderer --> IRenderBackend : backend_
    IRenderBackend <|.. OpenGL3Backend
    OpenGL3Backend *-- GpuMesh
    OpenGL3Backend *-- GpuLineBatch
    OpenGL3Backend *-- GpuParticulasBatch
    OpenGL3Backend *-- GpuTarget
    OpenGL3Backend *-- GpuDepthTarget
    OpenGL3Backend *-- GpuDepthCuboTarget
    OpenGL3Backend *-- LecturaColor
    OpenGL3Backend ..> GLFuncs
    OpenGL3Backend ..> CapacidadesGrafico
```

- **識別子**: 各 GPU リソースは `Handle`（`uint64_t`）としてレンダラーに公開され、`OpenGL3Backend` のマップのキーとなります。
- **`GpuMesh`**: VAO + 8 VBO/EBO。インスタンシングではさらに、描画間で共有される `vboInstancias_` を使用します。
- **`GpuLineBatch`** と **`GpuParticulasBatch`**: VAO + EBO なしのインターリーブ VBO 1 つ（頂点あたり 12 および 9 floats）。`CanvasRenderer3D` は `GpuParticulasBatch` のフォーマットを再利用します。
- **`GpuTarget`**: `RGBA8` カラーと、テクスチャとして読み取り可能な `GL_DEPTH_COMPONENT24` 深度を持つ FBO。**`GpuDepthTarget`**（ハードウェア PCF 付き 2D マップ）と **`GpuDepthCuboTarget`**（共有 FBO を用いる 6 面キューブマップ）は深度のみを持ちます。
- **`lecturas_`**: 3 つの `LecturaColor` のリング（PBO + `GLsync` フェンス）。
- **`vaoPantallaCompleta_`**: `drawFullscreenTriangle()` がバインドする属性なしの VAO。
- **`GLFuncs`**: デスクトップでは `glfwGetProcAddress` によるポインタの動的ロード、`FUNSHI_GLES3`/Android では GLES3/EGL への直接リンク。

### 頂点属性 (VAO) の厳密なレイアウト

| リソース | 頂点属性 | フォーマット／用途 |
|---|---|---|
| `GpuMesh`（`createMesh`） | `0`: pos（`vec3`）、`1`: normal（`vec3`）、`2`: UV（`vec2`）、`3`: tangent（`vec3`）、`4`: bitangent（`vec3`）、`5`: `boneIds`（`vec4` float）、`6`: `boneWeights`（`vec4`）、EBO `GL_UNSIGNED_INT` | 3D メッシュ（`MeshGPU`）、最大 100 ボーンのスキニング、および同一 EBO 内に連結された LOD |
| インスタンシング（`drawMeshInstanced`） | `7..10`: `vboInstancias_`（`GL_STREAM_DRAW`）内の `mat4` 行列の 4 列 `vec4`（`divisor = 1`） | `glDrawElementsInstanced` 実行後に `divisor = 0` へ戻し無効化 |
| `GpuLineBatch`（`LineBuilder`） | `0`: 始点（`vec3`）、`1`: 終点（`vec3`）、`2`: 側面（`float`）、`3`: 長さ（`float`）、`4`: RGBA（`vec4`） | 12 floats/頂点、6 頂点/線分 |
| `GpuParticulasBatch`（`ParticulasBuilder` / `CanvasRenderer3D`） | `0`: pos（`vec3`）、`1`: UV（`vec2`）、`2`: RGBA（`vec4`） | 9 floats/頂点、EBO なしクワッド |

### 状態管理、非同期リードバックおよび GLES3
- **分離ブレンド（`aplicarBlend`）**: ImGui に表示する FBO のアルファチャネルを `1.0` に保つため、`Alpha` は `glBlendFuncSeparate(SRC_ALPHA, ONE_MINUS_SRC_ALPHA, ONE, ONE_MINUS_SRC_ALPHA)`、`Additive` は `(SRC_ALPHA, ONE, ZERO, ONE)` を使用します。
- **GL 状態キャッシュ（`CacheEstadoGL`）**: バックエンドは使用中のプログラム、ブレンドとその関数、深度テストとマスク、ポリゴンオフセット、各（ユニット、ターゲット）のテクスチャを記録し、値が変わったときだけ GL を呼ぶ。アクティブユニットにバインドするテクスチャの作成とアップロードもキャッシュを通り、テクスチャやプログラムを削除するとその名前は不明になる。`init()`、`applyBaseState()`、およびエディター、エクスポートされたゲーム、Android での ImGui 描画後の `invalidarEstadoCacheado()` で無効化される。`drawMesh` は描画ごとに EBO を再バインドする。
- **テクスチャ**: `RGBA8`、`R8`、`R16`（GLES3/Android では `R16` を `GL_R32F` へ昇格）、`GL_TEXTURE_2D_ARRAY`、`GL_TEXTURE_CUBE_MAP` に対応します。
- **非同期リードバック（`OpenGL3BackendLectura.cpp`）**: 3 スロットの `GL_PIXEL_PACK_BUFFER` リング + `glFenceSync` をノンブロッキング問い合わせ（`glClientWaitSync(..., 0, 0)`）し、GPU をストールさせずに `OclusionHiZ` へ供給します。
- **状態と深度コピー**: `clearScreenRgba(rgba)` は任意のアルファ値で FBO をクリアし（インポスターベイク用）、`copyDepthTarget(origen, destino, cara)` は `glBlitFramebuffer(..., GL_DEPTH_BUFFER_BIT, GL_NEAREST)` により追加テクスチャユニットを使わず静的シャドウマップを再利用します。
- **可用性（`GLFuncs::available()`）**: `GLFuncs::inicializado` を返します。`GLFuncs::init()` は、必須ポインタ（シェーダー、プログラム、uniform、テクスチャ、VAO、VBO）がすべて解決された場合にのみこれを `true` に設定します。`instanciadoDisponible()` と `lecturaAsincronaDisponible()` はさらにそれぞれのオプション関数を必要とします。
- **テレメトリ**: 各ドローコールは `Rendering::Estadisticas::global().registrarDibujo(1, triangulos)`（インスタンシング時は `registrarInstancias()` も）を更新します。

---

## 2. シェーダーシステムおよびテクスチャユニットマップ (`Rendering/Shaders/`)

配置場所: `GestorShaders.{h,cpp}`、`PreprocesadorShaders.{h,cpp}`、`AdaptadorGlslEs3.h`、`ShaderProgram.{h,cpp}`、`Shader{Malla,Terreno,Impostor,Lineas,2D,UI3D,Cielo,Sombras,Resaltado,Oclusion,Efectos}.h`、`Rendering/Mallas/CacheShadersMaterial.{h,cpp}`。

```mermaid
flowchart LR
    SRC["組み込み GLSL / ディスク上の .frag"] --> PRE["PreprocesadorShaders::preprocesar()<br/>#include を解決 (最大深度 16,<br/>循環検出, #line 出力)"]
    PRE --> ES3["AdaptadorGlslEs3::adaptar()<br/>(FUNSHI_GLES3 / Android 時:<br/>#version 300 es + precision highp)"]
    ES3 --> COMP["IRenderBackend::createProgram()"]
    COMP --> SP["ShaderProgram<br/>一時文字列なしの uniformLocation キャッシュ +<br/>インデックス付き uniform テーブル +<br/>値の重複排除 (最大 1024 location)"]
    SP --> GS["GestorShaders (名前別キャッシュ)"]
```

### 組み込みフラグメントおよびプログラムの全カタログ

- **3 つの再利用可能フラグメント（`#include`）**:
  1. `"iluminacion"`: Blinn-Phong（`MAX_LIGHTS = 16`）、シャドウ（`MAX_SHADOWS = 4`、2D PCF 3×3 + キューブ PCF 13 サンプル + 法線オフセットバイアス + 境界フェード）および線形フォグ。
  2. `"resaltado_mascara"`: ビュー空間の線形距離比較（赤 = 可視、緑 = オクルージョン）。
  3. `"efecto_comun"`: 標準ポストプロセス uniform およびユーティリティ（`luminancia`、`azar`、`ruido`、`ruidoFractal`、`muestra`、`desenfoque`、`distanciaCentro`、`vineta`、`cuadroCine`）。
- **21 の組み込みプログラム**:
  `malla`、`terreno`、`terreno_profundidad`、`impostor_hornear_albedo`、`impostor_hornear_normal`、`impostor`、`linea`、`sprite`、`particulas`、`ui3d`、`cielo`、`cubemap`、`profundidad`、`profundidad_cubo`、`resaltado_silueta`、`resaltado_silueta2d`、`resaltado_distancia`、`resaltado_borde`、`copia_pantalla`、`hiz_reducir`、`efecto_paso`。
- **マテリアルごとの透過とカスタムシェーダー**: `"malla"` は `uTime`、`uUseTextureAlpha`、`uAlphaCutoff` を提供します（`IMaterial::ModoTransparencia`: `Opaco`、`discard` による `RecorteAlfa`、アルファブレンドと `DepthMask = OFF` による `Transparente`）。`CacheShadersMaterial` は `#include "iluminacion"` 対応のカスタム `.frag` および任意 `.vert` をマテリアル単位でコンパイルし、`500 ms` ホットリロード、エラーキャッシュ、`"malla"` への自動フォールバックを行います。
- **パスごとのマテリアル**: オブジェクトパスは各領域のマテリアルをオブジェクトごとに 1 回解決し（`MeshRenderer::resolverMateriales`）、ソート、インスタンス化、静的バッチ、描画に使う。`MeshRenderer` は `IMaterial::revision`（`Material` の各セッターとディスクからの読み込みで更新）とテクスチャ世代（パージや `TextureManager` の変更）が変わらない限り、マテリアルごとに 4 つのスロットの GPU テクスチャを保持する。

### シェーダー別テクスチャユニットマップ

| ユニット | シェーダー `"malla"` | シェーダー `"terreno"` | ポストプロセスシェーダー（`PasadaEfectos`） |
|---|---|---|---|
| `0` | `uDiffuseTex` | ハイトマップ（`R16`） | `uEscena`（シーン FBO） |
| `1` | `uSpecularTex` | スプラットマップ（`sampler2DArray` `RGBA8`、4 レイヤー/スライス） | カスタムテクスチャ 1 |
| `2` | `uEmissionTex` | ホールマップ（`R8`、`Nearest`） | カスタムテクスチャ 2 |
| `3` | `uNormalTex` | — | カスタムテクスチャ 3 |
| `4..7` | `uShadowMap0..3`（2D `sampler2DShadow`） | `uShadowMap0..3` | カスタムテクスチャ `4..7` |
| `8..11` | `uShadowCube0..3`（`samplerCube`） | `uShadowCube0..3` | カスタムテクスチャ `8..11` |
| `12` | — | レイヤーアルベド配列（`sampler2DArray`、最大 2048 px） | カスタムテクスチャ 12 |
| `13` | — | レイヤーデータテーブル（`cantidad x 3`、`RGBA8`） | カスタムテクスチャ 13 |
| `14` | — | レイヤー法線配列（`sampler2DArray`） | カスタムテクスチャ 14 |
| `15` | — | — | カスタムテクスチャ 15 |

---

## 3. フレーム単位の厳密なレンダリング順序 (`SceneRenderer`)

配置場所: `src/Scenes/GameSceneFrame.cpp`、`src/Rendering/Escena/SceneRenderer*.cpp`。

```mermaid
flowchart TD
    F1["1. GameScene::gameScene()<br/>LightSystem::collectLights() + 3D リスナー同期 + FrameContext"]
    F2["2. SceneRenderer::render() — CronometroEstadisticas と abrirPasadaEscena() を開始"]
    F3["3. PasadaSombras::ejecutar() (フレームあたり 1 回)<br/>最大 4 プロジェクター (平行+近傍) · 静的/動的 CacheSombras (copyDepthTarget) · インスタンシング + シャドウ LOD + テレイン"]
    F4["4. dibujarViewportsPrevios()<br/>pintar==true の各 CameraComponent ごとに 400x250 FBO を描画（エディタのインターフェースがある場合のみ）"]
    F5["5. recogerResaltado() + PasadaEfectos (revisarArchivos 500ms + resolverEfectosComponentes)"]
    F6["6. メイン描画先のルーティング<br/>(エフェクト FBO / パネル FBO / 深度用 destinoVentana_ / ウィンドウ FBO)"]

    subgraph PASADA ["7. dibujarEscena(esPasadaPrincipal=true)"]
        P1["7.1 LineRenderer 設定 + 地平線 (Difuminado)"]
        P2["7.2 dibujarCielo() (3D): Skybox キューブマップ (LessEqual) またはプロシージャル空 (uModoCielo 0..5)"]
        P3["7.3 dibujarGrillaEditor(): 2D 適応グリッドまたは GrillaRenderer (3 バッチ: 1px, 2px, 軸 3px)"]
        P4["7.4 地平線・フォグ設定および MeshRenderer での prepararLucesFrame()"]
        P5["7.5 modoMalla 時はワイヤーフレーム有効化"]
        P6["7.6 dibujarGameObjectsConOjo():<br/>Hi-Z 開始 -> DescarteObjetos -> ImpostorRenderer (任意) -> ordenarDibujos -> agruparInstancias<br/>-> CacheLotesEstaticos -> 静的バッチ描画 -> 不透明 -> インポスター描画<br/>-> Hi-Z キャプチャ (非同期 PBO) -> 半透明 (DepthMask=OFF) -> マーカー<br/>-> clearDepth + PrimerPlano レイヤー -> clearDepth + Overlay3D レイヤー"]
        P7["7.7 dibujarTerrenos() (3D): QuadtreeTerreno CDLOD + TerrenoRenderer"]
        P8["7.8 dibujarTilemaps() (Z 昇順)"]
        P9["7.9 dibujarSprites() (Z 昇順)"]
        P10["7.10 ワイヤーフレーム無効化"]
        P11["7.11 dibujarParticulas(): パス 0 アルファ (奥->手前) + パス 1 加算"]
        P12["7.12 dibujarCanvas3D(): Camara モードおよび Mundo モードの Canvas (GeometriaCanvas + SDF ui3d)"]
        P13["7.13 dibujarGuiaEje() (地平線までの 24 セグメント, 3px)"]
    end

    F8["8. dibujarResaltado() (選択オブジェクト可視時)<br/>シルエット -> 水平距離 -> 垂直エッジ + ハロー / 破線"]
    F9["9. pasadaEfectos_->aplicar() (エフェクト有効時)<br/>コンポーネント -> スクリプトを intermedia_[0/1] ピンポンで適用"]
    F10["10. 終了処理: canvasRenderer3D_.finFrame() + cerrarPasadaEscena()"]
    F11["11. Editor/HUD/Gizmo: GUI() + WebUI + UIRenderer + GizmoController + ImGui::Render + Swap"]

    F1 --> F2 --> F3 --> F4 --> F5 --> F6 --> P1
    P1 --> P2 --> P3 --> P4 --> P5 --> P6 --> P7 --> P8 --> P9 --> P10 --> P11 --> P12 --> P13
    P13 --> F8 --> F9 --> F10 --> F11
```

---

## 4. ライティング、シャドウおよび UV2 マップ (`Iluminacion/`, `Rendering/Sombras/`, `Rendering/LuzHorneada/`)

配置場所: `Iluminacion/{LightSystem,SeleccionLuces,MatrizLuz}.{h,cpp}`、`Rendering/Sombras/{PasadaSombras,MapaSombras,CacheSombras,UniformsSombras}.{h,cpp}`、`Rendering/LuzHorneada/UvLightmap.{h,cpp}`。

```mermaid
sequenceDiagram
    participant SR as "SceneRenderer"
    participant PS as "PasadaSombras"
    participant ML as "MatrizLuz"
    participant CS as "CacheSombras"
    participant MS as "MapaSombras"
    participant MR as "MeshRenderer"
    participant TR as "TerrenoRenderer"

    SR->>PS: ejecutar(luces, duenos, objetos, camara)
    PS->>ML: seleccionarProyectores() (最大 4, 上限 ConfigRendimiento::sombras)
    Note over ML: 平行光源: matrizDireccionalEnvolvente (テクセルスナップ)<br/>スポットライト: matrizLuzSpot (透視投影 2*cutoff+4 度)<br/>ポイントライト: matricesCaraCubo (90 度 6 面)

    loop 各スロット 0..N-1
        PS->>MS: preparar(slot, resolucion, esCubemap)
        PS->>CS: FirmaSombra (splitmix64) を計算し vigente() を照会
        alt シグネチャ有効かつスキニングメッシュなし
            PS->>PS: registrarMapaSombraReutilizado(1 または 6)
        else マップ再描画
            loop 1 面 (2D) または 6 面 (キューブ)
                PS->>MS: bindDepthTarget / bindDepthTargetCuboFace
                PS->>MR: intentarRenderSombraInstanciada / intentarRenderSombra (LOD 付き)
                PS->>TR: dibujarProfundidad(terreno, matrizLuz)
            end
            PS->>CS: recordar(slot, firma)
        end
    end
    PS->>MR: setSombras(proyectores, cantidad)
```

- **オブジェクトごとのライト選択（`SeleccionLuces::seleccionar`）**: シーン内のライト数が `LightSystem::kMaxLights (16)` を超える場合、`MeshRendererLuces.cpp` はグローバル環境光項を `ambienteTotal_` に合算し、候補数上限なしで各メッシュまたはインスタンシンググループごとに `intensidadA(dist - radio) >= 1/256` の影響度が大きい上位 16 灯（平行光源は常に含め、スポットライトは円錐・球交差判定を実施）を選択して `uShadowLightIndex[0..3]` をローカル部分集合へ再マップします。
- **シャドウ優先順位および静的／動的キャッシュ分割（`PasadaSombras`）**: 影を落とすライトが 4 灯を超える場合、`Direccional` を優先し次にカメラ焦点に近い `Spot`/`Puntual` を選択します。静的ジオメトリとテレインを `mapasEstaticos_`（`cacheEstaticas_`）に分離し、平行光源の深度範囲を `8.0f` m 単位で量子化・動的オブジェクトに回転不変な境界球を用いることで、`copyDepthTarget` で静的深度をコピーし動的メッシュのみを上描きします。
- **UV2 マップ（`UvLightmap`）**: CPU 上で `xatlas` により重複のないパッキングを生成し、`firmaMalla`（FNV-1a 64 ビット）を算出して `"FUV2"` v1 バイナリキャッシュへ永続化します。

---

## 5. 可視性、LOD、クラスター、インスタンシング、`LoteEstatico` および Hi-Z オクルージョン

配置場所: `Rendering/Escena/{DescarteObjetos,OrdenDibujo,LoteEstatico,OclusionHiZ,PiramideProfundidad}.{h,cpp}`、`Rendering/Mallas/{NivelesDetalle,Clusteres,MeshRenderer*}.{h,cpp}`。

```mermaid
flowchart TD
    OBJ["Model を持つオブジェクト (capaDibujo == 0)"]
    C1{"1. DescarteObjetos<br/>フラスタム (6 平面) -> 距離 -> 最小ピクセルサイズ"}
    C2{"2. OclusionHiZ::tapada(AABB)<br/>PiramideProfundidad (前フレーム,<br/>位置差 <= 1m かつ角度差 <= 10 度)"}
    LOD["3. NivelesDetalle::elegirNivelDetalle()<br/>meshoptimizer: >=0.25 LOD0, >=0.12 LOD1, >=0.06 LOD2, それ以外 LOD3"]
    SORT["4. ordenarDibujos()<br/>不透明 (距離 log2 区分 -> マテリアル -> 手前->奥)<br/>半透明は末尾 (奥->手前)"]
    INST{"5. agruparInstancias()<br/>(malla, firmaMateriales, espejada, LOD)<br/>grupo.size() >= 2 ?"}
    DRAW_I["renderMeshInstanciada()<br/>glDrawElementsInstanced (属性 7..10)"]
    BATCH{"6. LoteEstatico (cfg.loteEstatico)<br/>不透明, LOD 0, <=8192 tris, スキニングなし,<br/>アニメータ/スクリプト/動的 RigidBody なし,<br/>バケット (24m XZ セル, firmaMaterial, prioridad, flags) >= 2"}
    DRAW_B["CacheLotesEstaticos::construir()<br/>hornearLoteEstatico (最大 65535 頂点) + FNV-1a キャッシュ<br/>uModel = 単位行列で描画"]
    CLUST{"7. クラスター (cfg.clusteres)<br/>LOD 0 かつ tris >= clusteresMinTriangulos?"}
    DRAW_C["dibujarRecortado()<br/>メッシュレット単位カリング (フラスタム+余白, 法線コーン, Hi-Z)<br/>juntarRangosAcotados(<=32) + glMultiDrawElements"]
    DRAW_S["intentarRenderMesh()<br/>サブメッシュごとの直接描画"]
    HIZ_CAP["8. 最初の半透明描画前:<br/>OclusionHiZ::capturar() -> シェーダー hiz_reducir (256px)<br/>-> 24-bit RGB パック -> 非同期 PBO リードバック"]

    OBJ --> C1
    C1 -->|"除外"| DROP["registrarDescarte(Frustum/Distancia/Tamano)"]
    C1 -->|"可視"| C2
    C2 -->|"遮蔽かつ非選択"| DROP2["registrarDescarte(Oclusion)"]
    C2 -->|"可視"| LOD --> SORT --> INST
    INST -->|"はい"| DRAW_I
    INST -->|"いいえ"| BATCH
    BATCH -->|"対象かつ >= 2"| DRAW_B
    BATCH -->|"いいえ"| CLUST
    CLUST -->|"はい"| DRAW_C
    CLUST -->|"いいえ"| DRAW_S
    DRAW_B --> HIZ_CAP
    DRAW_I --> HIZ_CAP
    DRAW_C --> HIZ_CAP
    DRAW_S --> HIZ_CAP
```

### 各最適化手法の主要な技術詳細
- **`LoteEstatico`（`Rendering/Escena/LoteEstatico.{h,cpp}`）**:
  - 同一の `(celdaX, celdaZ)`（`24.0f` m セル）、`firmaMaterial`、`prioridadRender`、`flagsAtributos`（UV、タンジェント、UV2）、`particion`（バッチあたり上限 `65535` 頂点）を持つ異なるメッシュの静的サブメッシュを統合します。
  - 頂点（`M * p`）、法線（`transpose(inverse(M3)) * n`）、タンジェント／ビタンジェント（`M3 * t/b`）をワールド空間へ変換します。`det(M3) < 0` の場合は `(tri[1], tri[2])` の巻き順を反転し、`uModel = 単位行列` で表面方向を維持します。
  - ID、`mesh->idInstancia`、範囲、シグネチャ、行列に対する FNV-1a 64 ビットハッシュ `huellaPiezasLote` を計算します。変化がなければ再構築や VBO 再アップロードを行わずに `Mesh` とその `MeshGPU` を再利用し、`120` フレーム未使用のエントリは `MeshRenderer::descartarMallaGpu()` を通知して破棄します。
  - ビューごとにキャッシュ（`CacheLotesPorVista`）を持つ。メインパスと各カメラのプレビューはそれぞれのカメラでカリングし異なるピースを見る。ビューごとにキャッシュを分けるので、同じセルとマテリアルの 2 つのビューが毎フレームバッチを焼き直すことはない。そのフレームで描画されなかったプレビューのキャッシュは `MeshGPU` ごと追い出される。
- **`Clusteres`（`Rendering/Mallas/Clusteres.{h,cpp}`）**:
  - `meshoptimizer` でメッシュレットを構築（`64` 頂点／`124` 三角形、または細粒度モード `32`/`32`）し、ガードバンド（`margenFrustum = 0.15f`）+ 近距離プリロード（`radioCercano = 2.5f`）、法線コーン、Hi-Z で可視性を評価します。可視インデックスが領域全体の `>= 95%` に達した場合は単一ドローコールで領域全体を描画します。
- **`OclusionHiZ`（`OclusionHiZ.{h,cpp}` + `PiramideProfundidad.{h,cpp}`）**:
  - `hiz_reducir` で深度テクスチャを幅 `256 px` に縮小し、保守的な切り上げ（`+1`）付き 24 ビット深度へパッキングします。CPU 側で最大値ミップピラミッドを構築し、各 AABB を最大 `4×4` テクセルに収まるミップレベルで判定します。
- **任意 3D インポスター（`Impostor.{h,cpp}` + `ImpostorRenderer.{h,cpp}` + `ShaderImpostor.h`）**:
  - `ConfigRendimiento::Calidad`（`impostores`、`fraccionImpostor`、`resolucionImpostor`、`vistasImpostor`）とオブジェクト単位の `Model::ModoImpostor`（`Automatico`、`Siempre`、`Nunca`）で制御します。
  - GPU 上で透明背景の正射影ビューを 2 枚の `RGBA8` FBO（アルファ付きアルベド＋タンジェント空間法線マップ）へベイクし、`(malla, firmaMaterial, resolucion, vistas)` キーで最大 `64` 件の LRU アトラスをキャッシュして動的ライト・シャドウ対応の 2 三角形円筒ビルボードをインスタンシング描画します。FBO 失敗時や天頂角では自動で元の 3D メッシュへフォールバックします。
- **動的メッシュ（`Mesh::revisionGeometria > 0`）**:
  - `Model::habilitarMallaDinamica()` が `AssetManager` を変更せずに新しい `idInstancia` と `revisionGeometria >= 1` を持つ複製を生成します。動的メッシュは `LoteEstatico`・インスタンシング・LOD・クラスター・インポスターから除外され、`revisionGeometria` が増加するたびに `MeshRenderer::obtenerGpu` が `MeshGPU` を再アップロードしローカル境界を更新します。

---

## 6. CDLOD テレイン、2D、パーティクル、3D SDF Canvas、ハイライト、ポストプロセスおよびテレメトリ

- **CDLOD テレイン（`Rendering/Terreno/`）**:
  - `QuadtreeTerreno` が `kCeldasGrilla = 32` の `(2^n + 1)` グリッド上で可視ノードを選択し、Strugar のジオモーフィング（`kInicioMorph = 0.66f`）を適用して、単一の `33×33` メッシュ上のインデックス範囲指定により個別クアドラントを描画します。
  - `TerrenoRenderer` はブラシ編集時に部分更新（`subirRegion`、`subirPinturaRegion`）を適用し、確率的アンチタイリング（`textureGrad`）付きトライプラナーマッピングを使用し、`120` フレーム未使用のキャッシュを解放します。
  - バックエンドがインスタンス化に対応し、ノードごとのライトがない場合、同じインデックス範囲（ノード全体または同じクアドラント）の連続したノードを 1 回のインスタンス呼び出しで描き、各コピーの `uNodo` と `uMorph` を属性 `7..10` の列 0 と 1 に入れる。まとめるのは連続したノードだけなので、ラスタライズ順は選択の順と同じである。深度パスも同様で、インスタンス化がなければ 1 つずつ描く。
- **2D（`SpriteRenderer`、`TilemapRenderer`）**: `"sprite"` シェーダーを共有し、アルファブレンド有効・`DepthMask = OFF` でワールド `Z` 昇順に描画します。`TilemapRenderer` はタイルマップの `id` ごとに単一の GPU メッシュをベイクし、`revision` が変化した場合のみ再構築します。 テクスチャ、フィルター、領域、色合いが同じ連続したスプライト（`agruparSpritesContiguos`）は、ラスタライズ順を保つ 1 回のインスタンス呼び出し（属性 `7..10`、`uInstanciado = 1`）で描く。インスタンス化がなければ 1 つずつ描く。
- **パーティクル（`ParticulasRenderer`）**: `const PerfilParticula*` ごとに 1 つの `GpuParticulasBatch` を使用します。パス 0 はビュー空間 Z の奥から手前順でアルファブレンド、パス 1 はカメラ正対ビルボードへ加算ブレンド（`BlendMode::Additive`）で描画します。 グループは各パーティクルが `SistemaParticulas` のテーブルに持つプロファイルと専用パスのインデックスで作り、プロファイルのアドレスとパスの順に描く。
- **3D SDF Canvas（`CanvasRenderer3D`、`AtlasFuente`、`GeometriaCanvas`）**: `AtlasFuente` が `stb_truetype` を用いて `NotoSans-Regular.ttf` から単一チャネル SDF アトラス（幅 `1024 px`、輪郭 `128`）を生成し、`GeometriaCanvas` が連続区間（`Color`、`Imagen`、`Texto`）を `PlanoCanvas` 上のクワッドに結合して `"ui3d"`（`0.5` での `fwidth` smoothstep）で描画します。
- **選択ハイライト（`ResaltadoSeleccion` + `SceneRendererResaltado.cpp`）**: 補助レンダーターゲットを用いた 3 パス処理（`resaltado_silueta`/`resaltado_silueta2d` → 水平 `resaltado_distancia` → 垂直 `resaltado_borde` により、可視時は外側ハロー、遮蔽時は斜線破線輪郭を描画）。
- **ポストプロセス（`PasadaEfectos` + `EfectosPantalla` + `ResolucionEfectos` + `ReflexionUniforms`）**:
  - `EfectoPantalla` コンポーネント（`distanciaMezcla` 付き `Zona` ボリュームまたは `Camara` ベース、優先度／強度による重複排除）を解決し、スクリプトからの動的エフェクト（`EfectosPantalla::global()`）を連結します。
  - `.frag`/`.glsl` ファイルの変更を `500 ms` ごとに監視し、カスタム `uniform`（`float`、`vec2`、`vec3`、`vec4`、`ColorRGBA`、`sampler2D`）を自動リフレクションします。
  - `intermedia_[0/1]` のピンポンバッファを介して最終ターゲットへチェーン実行します。
- **マテリアルプレビュー（`PreviewMaterial`）**: 最大 `16` 個の `128×128` レンダーターゲットに専用 `MeshRenderer` と球体 `Primitivas3D::esferaUV(24, 32, 1.0f)` を用いて描画します。
- **テレメトリ（`EstadisticasCuadro`）**: `Rendering::Estadisticas::global()` で `60` フレームの移動平均ウィンドウを保持し、シーンパス（`abrirPasadaEscena`）とプレビュー／ワークショップ（`llamadasDibujoOtros`）を分離して `lotesEstaticos`、`objetosEnLoteEstatico`、`impostoresDibujados`、`impostoresHorneados`、`instancias`、`clusteres`、`descartados[4]`、`mapasSombra`、`mapasSombraReutilizados`、`mapasSombraEstaticosReutilizados`、`msDibujo`、`msFisica`、`msCuadro` を記録します。
