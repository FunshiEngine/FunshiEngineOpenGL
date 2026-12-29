# シーン、物理、アニメーション、ナビゲーション、パーティクル、オーディオおよび UI — FunshiEngineOpenGL

[Español](EscenaFisicaAudioAnimacion.md) · [English](EscenaFisicaAudioAnimacion.en.md) · [Português](EscenaFisicaAudioAnimacion.pt.md) · [Русский](EscenaFisicaAudioAnimacion.ru.md) · [Deutsch](EscenaFisicaAudioAnimacion.de.md) · **日本語**

エンティティ・コンポーネント階層、シーンおよびプレハブの永続化、`GameScene::update` のシミュレーションサイクル、Bullet 物理 + センサー + レイヤー、アニメーション、`NavGrid2D` ナビゲーション、パーティクル、オーディオ／音楽およびネイティブ／3D／Kotlin UI のステップバイステップ技術ドキュメントです。

---

## 1. エンティティ・コンポーネントモデル、`SceneRegistry` およびコンポーネントカタログ

配置場所: `src/Entity/`、`src/Objetos/`、`src/Scenes/Registro/`、`src/Events/EventBus.{h,cpp}`。

```mermaid
graph TD
    REG["SceneRegistry<br/>unique_ptr GameObject の std::vector (ownedGameObjects)<br/>ArbolEnlazado entitys · ListaDE gameObjects<br/>O(1) インデックス: ObjetoHandle, 位置, ID, タグ (遅延) · idsLibres_"]
    ROOT["ObjetoEscena (id=0, 'Scene')<br/>PropiedadesEscena"]
    GO["GameObject : Comparable, Entity<br/>ObjetoHandle (アトミック) · id · inputName[256] · tag_ · state · dirty_"]
    ENT["Entity<br/>unique_ptr Component の std::vector (componentOwners)<br/>ListaDE components · cacheGlobal_"]
    CAT["CatalogoComponentes (シングルトン)<br/>38 DescriptorComponente + ComponentFactory"]
    BUS["EventBus (GameScene が所有)<br/>ObjetoHandle · 最大深度 16"]

    REG -->|所有| ROOT
    REG -->|所有| GO
    GO -->|継承| ENT
    ENT -->|一意性と esCollider を検証| CAT
    REG -.->|EditorController 経由で通知| BUS
```

### `Entity`、`GameObject` および `SceneRegistry` の技術ルール
- **所有権とビュー**: `SceneRegistry::ownedGameObjects` がすべての `GameObject` の唯一の所有者です。`ArbolEnlazado<GameObject*>` と `ListaDE<GameObject*>` はオンデマンドで再構築される非所有ビュー（`viewDirty`）であり、一括読み込み時にまとめられます（`iniciarCargaLote()`/`finalizarCargaLote()`）。
- **グローバル Transform（`Entity::getGlobalTransform()`）**:
  1. エンティティに有効な `SocketHueso` があり親に `AnimadorEsqueletico` がある場合は、`obtenerMatrizHueso()` を照会して `mGlobal = mParent * mHueso * mLocal` を合成します。
  2. 親が単位変換の場合は O(1) 高速パスを適用します。それ以外はローカルと親の 10 個の float を `cacheGlobal_` と比較（`memcmp`）し、変化があった場合のみ `mParent * mLocal` を再計算・分解します。
- **コンポーネントの一意性（`Entity::addComponent`）**:
  - 1 エンティティあたり `Collider` 派生は 1 つのみ（`esCollider == true`）。
  - 複数インスタンスの追加が許可されるのは `permiteMultiples == true` のものに限られます: `Script`、`EfectoPantalla`、`InterfaceComponent`、`InterfazGrafica`。
  - `CatalogoComponentes` の残り 38 記述子はエンティティごとに一意です。
- **完全カタログ（`CatalogoComponentes` の 38 記述子）**:
  - コア: `Transform`、`Color`、`CameraComponent`（エイリアス `"Camera"`）、`PropiedadesEscena`（`soloRaiz`）。
  - 3D レンダリング: `Material`、`Materiales`、`Light`、`Model`、`Grid`、`Skybox`、`Terreno`、`Sombras`（`Light` 必須）。
  - 2D レンダリング: `SpriteRenderer`、`Animador2D`（`SpriteRenderer` 必須）、`Tilemap`。
  - コライダー（`esCollider`）: `EsfereCollider`、`CubeCollider`、`CapsuleCollider`、`MallaCollider`、`TilemapCollider`（`Tilemap` 必須）、`TerrenoCollider`（`Terreno` 必須）。
  - 物理: `RigidBody`（`Collider` 必須）。
  - スクリプティング／オーディオ／エフェクト: `Script`、`AudioSource`、`Musica`、`EmisorParticulas`、`EfectoPantalla`、`AnimadorTransform`、`AnimadorEsqueletico`、`SocketHueso`。
  - UI: `InterfaceComponent`、`InterfazGrafica`、`Canvas`、および（`Canvas` 配下の）`RectTransformUI`、`ImagenUI`、`PanelUI`、`TextoUI`、`BotonUI`、`GrupoUI`、`DeslizadorUI`、`CasillaUI`、`DesplegableUI`。

---

## 2. バイナリシリアライズ v2 (`FOB2`)、`SceneAssets.json`、`Prefab` v3 およびマルチシーン

配置場所: `src/Entity/EntitySerializacion.cpp`、`src/Objetos/{GameObject,Prefab,PrefabLibrary,ClonadorObjetos}.{h,cpp}`、`src/Scenes/Serializacion/`、`src/Scenes/Indice/`。

```mermaid
flowchart TD
    SAVE["GameScene::saveScene(prefijo)"] --> CLEAN["SceneSerializer: limpiarBinariosHuerfanos()<br/>(不要な ObjectN#.db を削除、ObjectN0.db は対象外)"]
    CLEAN --> IDX["BBDDObjetos.txt を書き出し<br/># FUNSHI_SCENE_VERSION 2 + => と <= による先行順走査"]
    IDX --> BIN["各 GameObject: ObjectN&lt;id&gt;.db (FOB2 v2)<br/>1. Magic FOB2 + version=2 + flags (kObjetoFlagNombreExtendido)<br/>2. TransformOrigin (payloadLen 付き)<br/>3. ローカル属性 (state, id, tam, nombreLegacy[25])<br/>4. 2 パスによるコンポーネント書き出し (パス 0: その他、パス 1: PropiedadesEscena と RigidBody)<br/>5. TAG1 ブロック (tag_) + 任意 NAM1 (24 バイト超の名前)"]
    BIN --> MAN["ManifiestoAssets::guardar(SceneAssets.json v2)<br/>src&lt;Proyecto&gt;/ からの相対パス (メッシュ, 4 テクスチャ, scripts[],<br/>スカイボックス 6 面, interfazHtml, uiTexturas[], パーティクル, アニメーション)"]

    LOAD["GameScene::loadScene(pathTxt, semiPath)"] --> L1["BBDDObjetos.txt を std::ios::binary で開く (厳密な先読み)<br/>GuardCargaLote + ObjectN&lt;int&gt;.db を検証"]
    L1 --> L2["loadEntity(): FOB2 v2 とレガシー v1 を判別<br/>ComponentFactory::create(nombreSimpleTipo) + 未知項目は payloadLen でスキップ<br/>登録完了後に全コンポーネントで onLoaded(owner) を呼び出し"]
    L2 --> L3["PropiedadesEscenaRaiz::garantizar() + ManifiestoAssets::cargar() (.db より優先)"]
    L3 --> L4["EditorController::registerSceneRigidBodies() + sanarRutasInexistentes() + キャッシュ消去"]
```

- **コンポーネントを 2 パスでシリアライズする理由**: `RigidBody` と `PropiedadesEscena` をパス 1 に書き出すことで、読み込み時に `RigidBody` をデシリアライズする前に兄弟の `Collider` が確実に存在していることを保証します。
- **`Prefab` v3 フォーマット（`Objetos/Prefab.cpp`）**: ヘッダー `PREFAB_MAGIC`（`"PREB"`）+ バージョン `3`、プロパティ（`TAG1` + `NAM1`）付き再帰ツリー、`payloadLen` 付きコンポーネントリスト、および再帰的子ノード。インスタンス化時（`id = 0`）に `SceneRegistry` が新しい ID を割り当てます。`PrefabLibrary` は名前および正規化パスでキャッシュします。
- **マルチシーン（`Scenes/Indice/`）**: `Memory/Escenas.json`（`IndiceEscenas`）が `CatalogoEscenasJuego` にシーン一覧を供給し、シミュレーション中のスクリプトは `CambioEscenaJuego` 経由で遷移要求をキューに積みます（同一フレームでは最初の要求のみ有効）。

---

## 3. `GameScene::update(float dt)` のシミュレーションサイクル

配置場所: `src/Scenes/GameSceneUpdate.cpp`、`GameSceneSimulacion.cpp`、`GameSceneEscenasJuego.cpp`、`VigilanteEscenaExterna.{h,cpp}`。

```mermaid
flowchart TD
    U1["1. dtJuego = dt * (enSimulacion && !pausada ? obtenerEscalaTiempo() : 1.0) を算出"]
    U2["2. audioEngine->actualizarMusica(dt) (常に非スケール dt を使用)"]
    U3["3. 非 Play 時のエディタ: VigilanteEscenaExterna::actualizarFrame() -> 未変更かつディスク更新時に再読込"]
    U4["4. actualizarInterfazNativa() (同フレーム内でクリック検出するためスクリプトより前に実行)"]
    U5["5. sistemaParticulas.actualizar(dtPart) + emitirParticulas(dtPart)"]
    U6{"6. 状態遷移エッジまたはリセット?"}
    R_RST["Reset: restaurarEstadoVentanaEditor -> reiniciarEstadoRuntimeV32 -> limpiarRuntimeSimulacion -> restaurarSnapshotSimulacion -> Undo 切り詰め"]
    R_IN["Play 開始 (start && !prev): capturarEstadoVentanaEditor -> スナップショット保存 (/dev/shm または tmp) -> syncGameObjectToPhysics -> sincronizarAudioPlay -> inyectarServiciosScript -> encolarScriptsIniciales"]
    R_OUT["Play 終了 (prev && !start): restaurarEstadoVentanaEditor -> reiniciarEstadoRuntimeV32 -> limpiarRuntimeSimulacion(true) -> スナップショット復元 -> Undo 切り詰め -> tmp 削除"]
    U7["7. aplicarPropiedadesEscena() (変更があれば環境光 + 重力を反映)"]
    U8["8. start && !gizmoInUse && !pausada の場合:<br/>phisics->stepSimulation(dtJuego) + detectorColisionesSinCuerpo_->detectar()<br/>onCollision* および EventosScript::emitirColision() をディスパッチ"]
    U9["9. procesarColaCompilacion() + RedScripts::global().actualizar(dt)"]
    U10["10. start && !gizmoInUse && !pausada の場合:<br/>ScriptRuntime::tareas().procesar(dtJuego) -> sincronizarScriptsActivosEscena()<br/>-> GameObject::update(dtJuego) (syncPhysics + Script + Component::onUpdate)<br/>-> procesarPeticionesObjetos() -> avisarEscenaCargadaSiCorresponde()<br/>-> aplicarCambioEscenaPendiente()"]
    U11["11. ローディング画面、コンパイルオーバーレイおよび inputScripts.avanzarFrame() を更新"]

    U1 --> U2 --> U3 --> U4 --> U5 --> U6
    U6 -->|リセット| R_RST --> U11
    U6 -->|開始| R_IN --> U7
    U6 -->|終了| R_OUT --> U7
    U6 -->|安定| U7
    U7 --> U8 --> U9 --> U10 --> U11
```

- **実行時シーン切り替え（`aplicarCambioEscenaPendiente`）**: `DescargarEscena` を発行し、永続サブツリーを抽出（`takeSubtree`）した上で旧シーンをクリアして新シーンを読み込み、一意な永続オブジェクトの重複を除去してサブツリーを再注入（`restoreSubtree`）し、`RigidBody` を再登録して、同一フレーム内で直ちに `inicializarSimulacionEscena(true)` + `onStart` + `actualizarInterfazNativa()` を呼び出します。

---

## 4. 物理およびコリジョンパイプライン (`Fisicas/` + `Colliders/` + `RigidBody/`)

配置場所: `src/Fisicas/{IPhysicsBackend,PhysicsEngine,BulletPhysicsAdapter,ContactoFisico,DetectorColisionesSinCuerpo,CascoConvexo,FormaFisicaTerreno}.{h,cpp}`、`src/Objetos/Componentes/{Colliders,RigidBody}/`。

```mermaid
sequenceDiagram
    participant GS as "GameScene::update"
    participant PE as "PhysicsEngine -> BulletPhysicsAdapter"
    participant BW as "btDiscreteDynamicsWorld + FiltroCapasFisica"
    participant DET as "DetectorColisionesSinCuerpo"
    participant EVT as "Scripts + EventosScript"

    GS->>PE: stepSimulation(dtJuego)
    Note over PE: 1. aplicarConfiguracion(): firmaCapas (32 レイヤー) または noChocan 行列変更時に<br/>   剛体を再登録。pisoInvisible / スリープ設定を有効化<br/>2. sincronizarTodosEnMundo(): アクティブ状態に応じた追加/削除、actualizarSubShapesCompuestas、<br/>   aabbSucia_ 時は updateSingleAabb
    PE->>BW: stepSimulation(dtJuego, 上限=subpasosMaximos, 刻み=1/hz)
    loop Bullet の各内部サブステップ
        BW->>EVT: alEmpezarSubpaso -> EventosScript::emitirPasoFijo(paso)
    end
    Note over BW: FiltroCapasFisica: (groupA & maskB) && (groupB & maskA)<br/>静的/キネマティック同士のペアは除外
    Note over PE: 3. マニフォールドを抽出 (dist <= 0.01f)、enSuelo (|normal.y|>0.5) を判定、<br/>   正規化ペア (min, max) へ整列して最大インパルスを採用、<br/>   contactosAnteriores_ との差分で Inicio / Persistencia / Fin を生成
    GS->>PE: tomarEventosContacto()
    GS->>DET: detectar(objetosFisica)
    Note over DET: X 軸 sweep-and-prune + レイヤーマスク + btCollisionWorld::contactPairTest<br/>(少なくとも片方の Collider に RigidBody がないペア向け、esSensor=true)
    GS->>EVT: 両所有者の notificarContacto() + EventosScript::emitirColision()
```

- **コリジョン形状**:
  - `CubeCollider`（`btBoxShape`）、`EsfereCollider`（`btSphereShape`）、`CapsuleCollider`（X/Y/Z 軸別 `btCapsuleShape*`）。
  - `MallaCollider`: 凸形状（`Fisicas::crearCascoConvexo`: `optimizeConvexHull()` + `> 64` 点の場合は `btShapeHull` で簡略化）または凹形状（`btBvhTriangleMeshShape`、`soloEstatico() = true`）。
  - `TilemapCollider`: 統合ボックスと押し出し凸包による `btCompoundShape`。`Tilemap::revision()` の変化時に再構築されます。
  - `TerrenoCollider`（`FormaFisicaTerreno`、`soloEstatico() = true`）: ブロック単位の `btCompoundShape`（穴なしブロックは `btHeightfieldTerrainShape`、穴ありブロックは `btBvhTriangleMeshShape`、`reconstruirRegion` による領域インクリメンタル更新）。
  - 複合 `RigidBody`: 子オブジェクトが独自の `RigidBody` を持たない `Collider` を有する場合（例: ボーン上のヒットボックス）、`btCompoundShape` を構築し、`ClosestSubShapeCallback` が `m_localShapeInfo->m_shapePart` をレイキャスト時の正確な子 `Collider*` へマップします。
- **センサー**: `sensor == true` の `RigidBody` は `btCollisionObject::CF_NO_CONTACT_RESPONSE` を設定します。
- **RTTI 非依存の安全性**: `TiposShapeBullet` は `dynamic_cast` ではなく `btCollisionShape::getShapeType()` を検査します。

---

## 5. アニメーション (`Animacion/`)、ナビゲーション (`Navegacion/`) およびパーティクル (`Particulas/`)

### 5.1 アニメーション評価とステートマシン

配置場所: `src/Animacion/`、`src/Objetos/Componentes/Juego2D/Animador2D.*`、`src/Objetos/Componentes/Efectos/{AnimadorTransform,AnimadorEsqueletico,SocketHueso}.*`。

```mermaid
flowchart LR
    FSM["MaquinaEstadosAnimacion::evaluarTransiciones(clipFinalizado)<br/>1. estadoActualId_ からの遷移<br/>2. kIdCualquierEstado (-1) からの遷移<br/>esperarFinClip + 条件の AND を確認 -> Trigger を消費"]
    A2D["Animador2D::onUpdate()<br/>フレーム進行 [primerFrame..ultimoFrame]<br/>SpriteRenderer の uvRect とテクスチャを書き換え"]
    ATR["AnimadorTransform::onUpdate()<br/>ClipAnimacion::evaluar() で独立した Pos/Rot(slerp)/Escala チャネルを評価<br/>Transform 書き込み + RigidBody::syncGameObjectToPhysics(false)"]
    ASK["AnimadorEsqueletico::evaluar()<br/>RitmoFueraDeCamara (Normal / Reducir 1:4 / Pausar)<br/>EvaluadorEsqueleto::evaluarPose / evaluarPoseConBlend (先行順)<br/>ignorarRootMotion -> transformsGlobalesHuesos_ (SocketHueso)<br/>-> matricesHuesosCompletas_ (シャドウ) -> huesosOcultos_ を縮退 (matricesHuesos_)"]

    FSM --> A2D
    FSM --> ATR
    FSM --> ASK
```

### 5.2 2.5D ナビゲーション (`NavGrid2D`)

配置場所: `src/Navegacion/NavGrid2D.{h,cpp}`。

1. **ベイク（`hornear`）**: `tamCelda` が `[0.25, 4.0]`（最大 `256×256` セル）のグリッドを構築します。各セルで `alturaRef + 5.5` から垂直レイ（長さ `12.0`、法線 `Y >= 0.55` を受理し `Jugador`/`Enemigo` 等の動的タグを無視）を放ち、さらに `ySuelo + 0.52` と `+ 1.42` で 4 本の水平レイ（`±X`、`±Z`、長さ `2 * radioAgente`）を放って `Libre`、`Puerta` または `Bloqueada` に分類します。`calcularCostesBorde()` はドアに `1.55×`、壁際に `1.25×` のコストを付与します。
2. **経路探索（`buscarCamino`）**: 遮蔽された始点／終点を同心リング探索で補正（`celdaLibreMasCercana`）した後、オクタイル距離ヒューリスティックによる **8 方向 A\*** を実行します。角の斜めショートカットと `|Δy| > 1.15f` の段差を禁止し、目的地到達不能時は `mejorCercano` ノードを保持し、**ストリングプリング**（Bresenham `lineaLibreEnGrid`）で経路を平滑化します。

### 5.3 パーティクルシミュレーション (`Particulas/`)

配置場所: `src/Particulas/{ParametrosEmisor,Particula,ParticulasBuilder,SistemaParticulas}.{h,cpp}`、`src/Particulas/Perfil/`。

- `SistemaParticulas`: `std::mt19937` と有界 FIFO キュー（`kPresupuestoPorDefecto = 4000`、満杯時は最古を破棄）による純粋 CPU の決定論的シミュレーションです。
- 各ステップ `actualizar(dt)` で抵抗 `v /= (1 + rozamiento * dt)`、重力 `v += g * dt`、位置および回転を積分し、`shared_ptr<const PerfilParticula>` のサイズ・カラーカーブを評価します（`Vida`/`Azar`/`Bucle` アトラスおよびアルファ／加算ブレンド対応）。

---

## 6. 3D オーディオおよびクロスフェード対応音楽 (`Audio/`)

配置場所: `src/Audio/{AudioEngine,IAudioBackend,IMusicaBackend,MiniAudioBackend,NullAudioBackend,GestorMusica,ExtensionesAudio}.{h,cpp}`。

```mermaid
sequenceDiagram
    participant MAIN as "メインスレッド (GameScene / Scripts / GUI)"
    participant AE as "AudioEngine (mutex キュー + cv)"
    participant THR as "専用スレッド bucleAudio"
    participant GM as "GestorMusica"
    participant MA as "MiniAudioBackend (ma_engine)"

    MAIN->>AE: reproducir() / setListenerOrientacion() / reproducirMusica() / actualizarMusica(dt)
    Note over AE: パス検証 (archivosValidados キャッシュ)、単調増加ハンドル採番、<br/>リスナー重複排除 (差分 1e-4 未満)、Comando をキュー投入 + cv.notify_one()
    AE-->>THR: 起床 (または 200 ms タイムアウト)
    THR->>MA: SFX -> cacheEfectos[ruta] で 1 回のみデコード -> ma_sound_init_copy(&busEfectos)<br/>3D: 逆距離減衰 (min=4, rolloff=0.5, max=150)
    THR->>GM: 音楽 -> abrirPista (別バスで MA_SOUND_FLAG_STREAM)<br/>旧曲->0 / 新曲->目標値の線形クロスフェード、プレイリスト自動進行
    THR->>MA: despachar(0.2f) — 再生終了した SFX サウンドを解放
```

---

## 7. ネイティブ UI (`UI/`)、3D Canvas および `InterfazGrafica` (`Scenes/Juego/`)

配置場所: `src/UI/{TiposUI,EntradaUI,EstiloWidgetUI,WidgetUI,LienzoUI,SistemaUI,LayoutCanvas,EdicionRectUI}.{h,cpp}`、`src/UI/KotlinUI/MotorInterfazKotlin.{h,cpp}`、`src/Scenes/Juego/{CapaInterfazJuego,RecolectorCanvas,Canvas3D,PlanoCanvas,InterfacesJuego,OverlayInterfaces}.{h,cpp}`。

```mermaid
flowchart TD
    INP["CapaInterfazJuego::actualizarNativa()<br/>EntradaUI を構築 (マウス + マルチタッチポインタ + セーフエリア / SimuladorTelefono)"]
    S1["ステップ 1: InterfazGrafica (Z 降順)<br/>Kotlin レイヤー時は MotorInterfazKotlin::sincronizarCapa()<br/>lienzoNativo.layout() -> sistemaNativo.actualizar() -> filtrarNoTapados()<br/>EstadoInterfazCompartido を Web レイヤーへ同期"]
    S2["ステップ 2: スクリーン Canvas (降順)<br/>RecolectorCanvas::construir(): EscaladoCanvas::factor (対数補間)<br/>+ resolverRectUI (min/max アンカー + ピボット) + GrupoUI (アルファ/インタラクティブ)<br/>SistemaUI::actualizar() (アクティブスライダー -> 開いたドロップダウン -> Z 逆順)<br/>RecolectorCanvas::sincronizarDesdeSistema() + filtrarNoTapados()"]
    S3["ステップ 3: 3D Canvas (Camara および Mundo、2D 未捕捉時)<br/>RayoPantalla::desdePixel() -> PlanoCanvasUtil::cortar()<br/>distanciaColisionador() &lt; impacto.t なら除外<br/>ソート (Camara を Mundo より先、次に t 昇順) -> SistemaUI::actualizar()"]
    REND["レンダリング:<br/>Web HUD (OverlayInterfaces) + 2D Canvas / InterfazGrafica (ImDrawList 上の UIRenderer)<br/>3D Canvas は SceneRenderer 内で描画 (CanvasRenderer3D + SDF ui3d)"]

    INP --> S1 --> S2 --> S3 --> REND
```
