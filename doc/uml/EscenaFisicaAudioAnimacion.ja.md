# シーン、物理、アニメーション、ナビゲーション、パーティクル、オーディオおよび UI — FunshiEngineOpenGL

[Español](EscenaFisicaAudioAnimacion.md) · [English](EscenaFisicaAudioAnimacion.en.md) · [Português](EscenaFisicaAudioAnimacion.pt.md) · [Русский](EscenaFisicaAudioAnimacion.ru.md) · [Deutsch](EscenaFisicaAudioAnimacion.de.md) · **日本語**

エンティティ・コンポーネント階層、シーンおよびプレハブの永続化、`GameScene::update` のシミュレーションサイクル、Bullet 物理 + センサー + レイヤー、アニメーション、`NavGrid2D` ナビゲーション、パーティクル、オーディオ／音楽およびネイティブ／3D／Kotlin UI のステップバイステップ技術ドキュメントです。

---

## 1. エンティティ・コンポーネントモデル、`SceneRegistry` およびコンポーネントカタログ

配置場所: `src/Entity/`、`src/Objetos/`、`src/Scenes/Registro/`、`src/Events/EventBus.{h,cpp}`。

関係の表記規則: `<|--` 継承、`<|..` インターフェース実装、`*--` コンポジション（所有）、`o--` 集約、`-->` 関連／利用、`..>` 依存（所有を伴わない利用）。

```mermaid
classDiagram
    class SceneRegistry {
        -ownedGameObjects: vector~unique_ptr~GameObject~~
        -entitys: ArbolEnlazado~GameObject*~
        -gameObjects: ListaDE~GameObject*~
        -slots_: vector~SlotObjeto~
        -vistasComponentes_: VistasComponentes
        -revisionComponentes_: uint64_t
        -pasadaTransforms_: uint64_t
        -slotsLibres_: vector~uint32_t~
        -slotPorHandle_: unordered_map~uint64_t, uint32_t~
        -posicionPorObjeto_: unordered_map~GameObject*, Position*~
        -indicePorId_: unordered_map~int, GameObject*~
        -indicePorEtiqueta_: unordered_map (タグ → オブジェクト)
        -idsLibres_: set~int~
        -viewDirty: bool
        -idsRepetidos_: bool
    }
    class Comparable~E~ {
        <<interface>>
    }
    class Entity {
        <<abstract>>
        #componentOwners: vector~unique_ptr~Component~~
        #components: unique_ptr~ListaDE~Component*~~
        #globalTransformCache: Transform
        #cacheGlobal_: CacheTransformGlobal
        #pasadaGlobal_: uint64_t
        #globalDePasada_: Transform*
        #consultasPorTipo_: vector~ConsultaPorTipo~
        #contadorCambiosComponentes_: uint64_t*
    }
    class GameObject {
        -handleRuntime_: ObjetoHandle
        -id: int
        -inputName: char[256]
        -tag_: string
        -state: bool
        -dirty_: bool
    }
    class VistasComponentes {
        -vistas_: vector~Vista~
        -tipos_: vector~TipoConcreto~
        +obtener(tipo, filtro, objetos, revision) vector~ParComponente~
        +reconstrucciones() uint64_t
    }
    class SimpleObject
    class ObjetoEscena
    class PropiedadesEscena
    class Component {
        <<abstract>>
    }
    class CatalogoComponentes {
        <<singleton>>
        +descriptores() vector~DescriptorComponente~
    }
    class ComponentFactory {
        <<static>>
        +create(typeName, owner) unique_ptr~Component~
    }
    class EventBus {
        +subscribe(cb) size_t
        +publish(event)
    }
    class GameScene
    class EditorController

    Comparable <|-- GameObject
    Entity <|-- GameObject
    GameObject <|-- SimpleObject
    SimpleObject <|-- ObjetoEscena
    SceneRegistry *-- GameObject : ownedGameObjects
    SceneRegistry *-- VistasComponentes
    SceneRegistry *-- ObjetoEscena : ルート
    ObjetoEscena *-- PropiedadesEscena
    Entity *-- Component : componentOwners
    Entity ..> CatalogoComponentes : 一意性と esCollider を検証
    ComponentFactory ..> CatalogoComponentes
    GameScene *-- SceneRegistry
    GameScene *-- EventBus
    EditorController --> SceneRegistry
    EditorController --> EventBus : 変更を発行
```

- **`SceneRegistry` の O(1) インデックス**: `ObjetoHandle` 別（`slotPorHandle_`）、ツリー内の位置別（`posicionPorObjeto_`）、ID 別（`indicePorId_`）、タグ別（`indicePorEtiqueta_`、オンデマンドで構築）。`idsLibres_` は解放された ID を保持し、小さい順に再利用します。`cambiarId()` は登録済みオブジェクトの ID を変更し、`indicePorId_`、`idsLibres_`、これまでに見た最大 ID を最新に保ち、別のオブジェクトがすでに使っている ID は拒否します。`indicePorIdCoincideConVista()` は線形ビューが最新で ID の重複がない（`idsRepetidos_`）ことを示します。そのときスクリプトの `objetoPorId` は `getObjectByID` で、ビューを走査した場合と同じオブジェクトを解決します。
- **密なスロットと同一性**: 登録された各オブジェクトは `slots_` のスロット（オブジェクトと `ObjetoHandle`）を占める。`slotPorHandle_` は handle からスロットへ導き、`slotsLibres_` は削除されたオブジェクトや `takeSubtree()` で取り出されたオブジェクトが残したスロットを保持し、ベクターを拡張する前に再利用する。`ObjetoHandle` は決して繰り返されないため世代として機能する。`resolver()`/`contiene()` はスロットに保存された handle を比較するので、削除されたオブジェクトのアドレスに作られた新しいオブジェクトは、`contains()`（アドレスによる判定）では受け入れられても、削除されたオブジェクトの handle では通らない。`restoreSubtree()` で復元されたオブジェクトは handle を保持し、空きスロットを使う。`slotDe()`、`objetoEnSlot()`、`handleEnSlot()`、`capacidadSlots()` がスロットを公開する。フレームをまたいでオブジェクトを保持するコード（スクリプトの遅延要求、要求カメラ、シーン間で永続するオブジェクト、ツリーのアンカーとクリップボード）は handle も保存し、それで検証する。
- **コンポーネント型ごとのビュー**: `VistasComponentes` (`SceneRegistry` が所有) は、`vistaComponentes<T>()` で要求された型ごとに、`ParComponente` (オブジェクト, コンポーネント) を線形ビューの順序で、オブジェクト内では挿入順で並べた密なリストをルートなしで保持する。登録された各オブジェクトは `revisionComponentes_` のアドレスを受け取り (`Entity::fijarContadorCambiosComponentes`)、コンポーネントの追加・削除・取り出しのたびにそれを増やす。構造リビジョンと合わせてビューを再構築する時期が決まり、再構築は 1 回の走査ですべてのビューに対して行う。`recorrerConComponente<T>()` はレジストリの線形ビューを受け取ったときはビューで、それ以外はリストで `T` を持つオブジェクトを訪れ、ライト、地形、タイルマップ、スプライト、キャンバス、スクリプト、エミッタ、剛体が使う。メインの描画パスと `GameObject::update` は引き続きすべてのオブジェクトを走査する。
- **`ObjetoEscena`**: レジストリのルート（`id = 0`、名前 `Scene`）で、`PropiedadesEscena` とともに生成されます。
- **`GameObject`**: `ObjetoHandle`（`handleRuntime_`、アトミックカウンター `gSiguienteHandleRuntime` から割り当て）、`id`、`inputName[256]`（`kMaxNombre`）、`tag_`、`state`、`dirty_`。
- **`CatalogoComponentes`**（シングルトン）: 42 の `DescriptorComponente`。`ComponentFactory` は永続化された名前から各コンポーネントを生成します。
- **`EventBus`**（`GameScene` が所有）: `ObjetoHandle` を伴うイベント、最大発行深度 16（`kMaxProfundidadEmision`）。

### `Entity`、`GameObject` および `SceneRegistry` の技術ルール
- **所有権とビュー**: `SceneRegistry::ownedGameObjects` がすべての `GameObject` の唯一の所有者です。`ArbolEnlazado<GameObject*>` と `ListaDE<GameObject*>` はオンデマンドで再構築される非所有ビュー（`viewDirty`）であり、一括読み込み時にまとめられます（`iniciarCargaLote()`/`finalizarCargaLote()`）。線形ビューは、各位置を兄弟の中で検証しない前順走査 `ArbolEnlazado::recorrerDescendientesPreorden` で再構築されます。
- **グローバル Transform（`Entity::getGlobalTransform()`）**:
  1. エンティティに有効な `SocketHueso` があり親に `AnimadorEsqueletico` がある場合は、`obtenerMatrizHueso()` を照会して `mGlobal = mParent * mHueso * mLocal` を合成します。
  2. 親が単位変換の場合は O(1) 高速パスを適用してローカルの `Transform` を返します。それ以外は使用したローカルの `Transform` と親のグローバル Transform を、それぞれのリビジョン（`Transform::getRevision()`）とともに `cacheGlobal_` と比較し、いずれかが変化した場合のみ `mParent * mLocal` を再計算・分解します。`Transform` はセッターかバイナリの読み込みでのみ書き込まれ、値が変わるとそれらが新しいリビジョンを取ります。ゲッターは `const float*` を返します。
  3. `SceneRegistry::actualizarTransformsGlobales()`（`GameScene::update` ではパーティクルの放出前、`GameScene::gameScene` ではライトの収集前）は、線形ビュー上で前順にグローバル Transform を計算し（各オブジェクトは計算済みの親のグローバルから）、固定します。`Transform` のリビジョンも階層（親、原点 Transform、コンポーネント）も変わらない間、`getGlobalTransform()` は親をたどらずに固定された結果を返します。`SocketHueso` を持つオブジェクトとその子孫は固定されません。
- **型による問い合わせ（`Entity::getComponent<T>`）**: 挿入順で最初の、`T` であるか `T` から派生したコンポーネントを返します（`getComponent<Collider>()` は任意のコライダーを見つけます）。結果は見つからなかった場合も `consultasPorTipo_` に保持され、コンポーネントの追加、削除、取り出しのたびと `clearComponents` で破棄されます。
- **コンポーネントの一意性（`Entity::addComponent`）**:
  - 1 エンティティあたり `Collider` 派生は 1 つのみ（`esCollider == true`）。
  - 複数インスタンスの追加が許可されるのは `permiteMultiples == true` のものに限られます: `Script`、`EfectoPantalla`、`InterfaceComponent`、`InterfazGrafica`。
  - `CatalogoComponentes` の残り 42 記述子はエンティティごとに一意です。
- **完全カタログ（`CatalogoComponentes` の 42 記述子）**:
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
    SAVE["GameScene::saveScene(prefijo)"] --> CLEAN["SceneSerializer: limpiarBinariosHuérfanos()<br/>(不要な ObjectN#.db を削除、ObjectN0.db は対象外)"]
    CLEAN --> IDX["BBDDObjetos.txt を書き出し<br/># FUNSHI_SCENE_VERSION 2 + => と <= による先行順走査"]
    IDX --> BIN["各 GameObject: ObjectN&lt;id&gt;.db (FOB2 v2)<br/>1. Magic FOB2 + version=2 + flags (kObjetoFlagNombreExtendido)<br/>2. TransformOrigin (payloadLen 付き)<br/>3. ローカル属性 (state, id, tam, nombreLegacy[25])<br/>4. 2 パスによるコンポーネント書き出し (パス 0: その他、パス 1: PropiedadesEscena と RigidBody)<br/>5. TAG1 ブロック (tag_) + 任意 NAM1 (24 バイト超の名前)"]
    BIN --> MAN["ManifiestoAssets::guardar(SceneAssets.json v2)<br/>src&lt;Proyecto&gt;/ からの相対パス (メッシュ, 4 テクスチャ, scripts[],<br/>スカイボックス 6 面, interfazHtml, uiTexturas[], particulasPerfil, particulasTextura, animacionClip, animacionGrafo)"]

    LOAD["GameScene::loadScene(pathTxt, semiPath)"] --> L1["BBDDObjetos.txt を std::ios::binary で開く (厳密な先読み)<br/>GuardCargaLote + ObjectN&lt;int&gt;.db を検証"]
    L1 --> L2["loadEntity(): FOB2 v2 形式か v1 形式かを判別<br/>ComponentFactory::create(nombreSimpleTipo) + 未知項目は payloadLen でスキップ<br/>v2: 各コンポーネントの読み込みを payloadLen に制限 (AdaptadorFlujo::LimitePayload)<br/>登録完了後に全コンポーネントで onLoaded(owner) を呼び出し"]
    L2 --> L3["PropiedadesEscenaRaiz::garantizar() + ManifiestoAssets::cargar() (.db より優先)"]
    L3 --> L4["EditorController::registerSceneRigidBodies() + sanarRutasInexistentes() + キャッシュ消去"]
```

- **パスの順序**: パス 1 で `RigidBody` と `PropiedadesEscena` を書き出します。読み込み時には、`RigidBody` をデシリアライズする時点で兄弟の `Collider` がすでに登録されています。
- **インデックスの読み取り**: `BBDDObjetos.txt` は `std::ios::binary` で開かれ（先読みにおける `seekg`/`tellg` のオフセットは正確なバイト数）、各行は末尾の `\r` を取り除く `getlineLimpio()`（`SceneSerializerDetalle.h`）で読み取られます。
- **各コンポーネントの永続化名**: `TypeUtils::nombreSimpleTipo()` が書き込む名前を生成し、読み取った名前を正規化します（`class`/`struct` 接頭辞や名前空間を除き、Windows と Linux で同一）。`Entity`（`EntitySerializacion.cpp`）、`Prefab`、`ClonadorObjetos`、`PortapapelesComponente`、`CatalogoComponentes` がこれを使用します。
- **長さの上限**: `EntitySerializacion.cpp` は、メモリを確保する前に各型名を 256 バイト、コンポーネント数を `kMaxComponentesV2`（4096）、各 `payloadLen` を `kMaxPayloadComponente`（16 MiB）に制限します。`Script`、`AudioSource`、`Musica` およびリフレクションされたフィールドのペイロードは、型ごとの上限（`kRuta`、`kNombre`、`kTexto`、`kCantidad`、`kProfundidad`）を適用する `LimitesSerializacion::leerLongitud`/`longitudValida` で長さを読み取り、`hayContenidoSuficiente()` でストリームが宣言されたバイト数を含むことを確認します。範囲外のデータがあると、そのオブジェクトの読み取りはエラーで打ち切られます。
- **`Prefab` v3 フォーマット（`Objetos/Prefab.cpp`）**: ヘッダー `PREFAB_MAGIC`（`"PREB"`）+ バージョン `3`、プロパティ（`TAG1` + `NAM1`）付き再帰ツリー、`payloadLen` 付きコンポーネントリスト、および再帰的子ノード。インスタンス化時（`id = 0`）に `SceneRegistry` が新しい ID を割り当てます。`PrefabLibrary` は名前および正規化パスでキャッシュします。
- **マルチシーン（`Scenes/Indice/`）**: `Memory/Escenas.json`（`IndiceEscenas`）が `CatalogoEscenasJuego` にシーン一覧を供給し、シミュレーション中のスクリプトは `CambioEscenaJuego` 経由で遷移要求をキューに積みます（同一フレームでは最初の要求のみ有効）。

---

## 3. `GameScene::update(float dt)` のシミュレーションサイクル

配置場所: `src/Scenes/GameSceneUpdate.cpp`、`GameSceneSimulacion.cpp`、`GameSceneEscenasJuego.cpp`、`VigilanteEscenaExterna.{h,cpp}`、`Editor/RastreadorCambiosEscena.{h,cpp}`。

```mermaid
flowchart TD
    U1["1. dtJuego = dt * (start && !simulacionPausada ? obtenerEscalaTiempo() : 1.0) を算出"]
    U2["2. audioEngine->actualizarMusica(dt) (常に非スケール dt を使用)"]
    U3["3. エディタ (managerGUI && !modoJuego): RastreadorCambiosEscena::actualizarFrame()<br/>-> ディスク上のシーンが変更されていれば recargarEscenaDesdeDisco()"]
    U4["4. actualizarInterfazNativa() (スクリプトより前に実行: 同フレームのクリックが同フレーム内でスクリプトに届く)"]
    U5["5. sistemaParticulas.actualizar(dtParticulas) + emitirParticulas(dtParticulas)<br/>dtParticulas = start ? dtJuego : dt"]
    U6{"6. リセットまたは start の状態遷移エッジ?"}
    R_RST["リセット (resetSimulacionPendiente && start): restaurarEstadoVentanaEditorSiModificada -> reiniciarEstadoRuntimeV32<br/>-> limpiarRuntimeSimulacion -> restaurarSnapshotSimulacionValidado -> descartarHastaMarca (Undo 切り詰め)<br/>-> inputScripts.avanzarFrame() して return"]
    R_IN["Play 開始 (start && !previousStart): inicializarSimulacionEscena()<br/>capturarEstadoVentanaEditor -> reiniciarEstadoRuntimeV32 -> guardarSnapshotSimulacion (メモリ内)<br/>-> syncGameObjectToPhysics -> sincronizarAudioPlay -> inyectarServiciosScript -> encolarScriptsIniciales"]
    R_OUT["Play 終了 (previousStart && !start): restaurarEstadoVentanaEditorSiModificada -> reiniciarEstadoRuntimeV32<br/>-> limpiarRuntimeSimulacion(true) -> restaurarSnapshotSimulacion -> descartarHastaMarca (Undo 切り詰め)<br/>-> eliminarSnapshotSimulacion"]
    U7["7. aplicarPropiedadesEscena() (変更があれば環境光 + 重力を反映)"]
    U8["8. start && !gizmoInUse && !simulacionPausada の場合:<br/>phisics->stepSimulation(dtJuego) + detectorColisionesSinCuerpo_->detectar()<br/>onCollision* および EventosScript::emitirColision() をディスパッチ"]
    U9["9. procesarColaCompilacion() + RedScripts::global().actualizar(dt) (start 時)"]
    U10["10. start && !gizmoInUse && !simulacionPausada の場合:<br/>ScriptRuntime::tareas().procesar(dtJuego) -> sincronizarScriptsActivosEscena()<br/>-> GameObject::update(dtJuego) (syncPhysicsToGameObject + Script + Component::onUpdate)<br/>-> procesarPeticionesObjetos() -> avisarEscenaCargadaSiCorresponde()<br/>-> aplicarCambioEscenaPendiente()"]
    U11["11. ローディング画面、コンパイルオーバーレイおよび inputScripts.avanzarFrame() を更新"]

    U1 --> U2 --> U3 --> U4 --> U5 --> U6
    U6 -->|"リセット"| R_RST
    U6 -->|"開始"| R_IN --> U7
    U6 -->|"終了"| R_OUT --> U7
    U6 -->|"安定"| U7
    U7 --> U8 --> U9 --> U10 --> U11
```

- **実行時シーン切り替え（`aplicarCambioEscenaPendiente`）**: `DescargarEscena` を発行し、永続サブツリーを抽出（`takeSubtree`）した上で旧シーンをクリアして新シーンを読み込み、一意な永続オブジェクトの重複を除去してサブツリーを再注入（`restoreSubtree`）し、`RigidBody` を再登録して、同一フレーム内で直ちに `inicializarSimulacionEscena(true)` + `onStart` + `actualizarInterfazNativa()` を呼び出します。

---

## 4. 物理およびコリジョンパイプライン (`Fisicas/` + `Colliders/` + `RigidBody/`)

配置場所: `src/Fisicas/{IPhysicsBackend,ContactoFisico}.h`、`src/Fisicas/{PhysicsEngine,BulletPhysicsAdapter,DetectorColisionesSinCuerpo,CascoConvexo,FormaFisicaTerreno}.{h,cpp}`、`src/Objetos/Componentes/{Colliders,RigidBody}/`。

```mermaid
sequenceDiagram
    participant GS as "GameScene::update"
    participant PE as "PhysicsEngine -> BulletPhysicsAdapter"
    participant BW as "btDiscreteDynamicsWorld + FiltroCapasFisica"
    participant DET as "DetectorColisionesSinCuerpo"
    participant EVT as "Scripts + EventosScript"

    GS->>PE: stepSimulation(dtJuego)
    Note over PE: 1. aplicarConfiguracion(): firmaCapas (32 レイヤー) または noChocan 行列変更時に<br/>   剛体を再登録し、pisoInvisible / スリープ設定を有効化<br/>2. sincronizarTodosEnMundo(): アクティブ状態に応じた追加/削除、actualizarSubShapesCompuestas、<br/>   aabbSucia_ 時は updateSingleAabb
    PE->>BW: stepSimulation(dtJuego, 上限=subpasosMaximos, 刻み=1/hz)
    loop Bullet の各内部サブステップ
        BW->>EVT: alEmpezarSubpaso -> EventosScript::emitirPasoFijo(paso)
    end
    Note over BW: FiltroCapasFisica: (groupA & maskB) && (groupB & maskA)<br/>静的/キネマティック同士のペアは除外
    Note over PE: 3. マニフォールドを抽出 (dist <= 0.01f)、enSuelo (|normal.y|>0.5) を判定、<br/>   正規化ペア (min, max) へ整列して最大インパルスを採用、<br/>   contactosAnteriores_ との差分で Inicio / Persistencia / Fin を生成
    GS->>PE: tomarEventosContacto(eventosContactoCuadro_)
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

1. **ベイク（`hornear`）**: `tamCelda` が `[0.25, 4.0]`（最大 `256×256` セル）のグリッドを構築します。各セルで `alturaReferencia + 5.5` から垂直レイ（長さ `12.0`、法線 `Y >= 0.55` を受理し `Jugador`/`Enemigo` 等の動的タグを無視）を放ち、さらに `ySuelo + 0.52` と `+ 1.42` で 4 本の水平レイ（`±X`、`±Z`、長さ `2 * radioAgente`）を放って `Libre`、`Puerta` または `Bloqueada` に分類します。`calcularCostesBorde()` はドアに `1.55×`、壁際に `1.25×` のコストを付与します。
2. **経路探索（`buscarCamino`）**: 遮蔽された始点／終点を同心リング探索で補正（`celdaLibreMasCercana`）した後、オクタイル距離ヒューリスティックによる **8 方向 A\*** を実行します。角の斜めショートカットと `|Δy| > 1.15f` の段差を禁止し、目的地到達不能時は `mejorCercano` ノードを保持し、**ストリングプリング**（Bresenham `lineaLibreEnGrid`）で経路を平滑化します。

### 5.3 パーティクルシミュレーション (`Particulas/`)

配置場所: `src/Particulas/{ParametrosEmisor,Particula}.h`、`src/Particulas/{ParticulasBuilder,SistemaParticulas}.{h,cpp}`、`src/Particulas/Perfil/`。

- `SistemaParticulas`: `std::mt19937` と有界 FIFO キュー（`kPresupuestoPorDefecto = 4000`、満杯時は最古を破棄）による純粋 CPU の決定論的シミュレーションです。
- 各ステップ `actualizar(dt)` で抵抗 `v /= (1 + rozamiento * dt)`、重力 `v += g * dt`、位置および回転を積分し、各パーティクルのプロファイル（`SistemaParticulas` のプロファイルテーブルがそのパーティクルが残る間保持し、パーティクルは `indicePerfil` と専用テクスチャの id を持つ）のサイズ・カラーカーブを評価します（`Vida`/`Azar`/`Bucle` アトラスおよびアルファ／加算ブレンド対応）。

---

## 6. 3D オーディオおよびクロスフェード対応音楽 (`Audio/`)

配置場所: `src/Audio/{IAudioBackend,IMusicaBackend,NullAudioBackend,ExtensionesAudio}.h`、`src/Audio/{AudioEngine,MiniAudioBackend,GestorMusica}.{h,cpp}`。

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

配置場所: `src/UI/{TiposUI,EntradaUI,EstiloWidgetUI,WidgetUI}.h`、`src/UI/{LienzoUI,SistemaUI,LayoutCanvas,EdicionRectUI}.{h,cpp}`、`src/UI/KotlinUI/MotorInterfazKotlin.{h,cpp}`、`src/Scenes/Juego/{CapaInterfazJuego,RecolectorCanvas,Canvas3D,PlanoCanvas,InterfacesJuego,OverlayInterfaces}.{h,cpp}`。

```mermaid
flowchart TD
    INP["CapaInterfazJuego::actualizarNativa()<br/>EntradaUI を構築 (マウス + マルチタッチポインタ + セーフエリア / SimuladorTelefono)"]
    S1["ステップ 1: InterfazGrafica (Z 降順)<br/>Kotlin レイヤー時は MotorInterfazKotlin::sincronizarCapa()<br/>lienzoNativo.layout() -> sistemaNativo.actualizar() -> filtrarNoTapados()<br/>EstadoInterfazCompartido を Web レイヤーへ同期"]
    S2["ステップ 2: スクリーン Canvas (降順)<br/>RecolectorCanvas::construir(): EscaladoCanvas::factor (対数補間)<br/>+ resolverRectUI (min/max アンカー + ピボット) + GrupoUI (アルファ/インタラクティブ)<br/>SistemaUI::actualizar() (アクティブスライダー -> 開いたドロップダウン -> Z 逆順)<br/>RecolectorCanvas::sincronizarDesdeSistema() + filtrarNoTapados()"]
    S3["ステップ 3: 3D Canvas (Camara モードおよび Mundo モード、2D で未捕捉の場合)<br/>RayoPantalla::desdePixel() -> PlanoCanvasUtil::cortar()<br/>distanciaColisionador() &lt; impacto.t なら除外<br/>ソート (Camara を Mundo より先、次に t 昇順) -> SistemaUI::actualizar()"]
    REND["レンダリング:<br/>Web HUD (OverlayInterfaces) + 2D Canvas / InterfazGrafica (ImDrawList 上の UIRenderer)<br/>3D Canvas は SceneRenderer 内で描画 (CanvasRenderer3D + SDF ui3d)"]

    INP --> S1 --> S2 --> S3 --> REND
```
