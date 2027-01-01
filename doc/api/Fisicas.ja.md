# API リファレンス — Fisicas

[Español](Fisicas.md) · [English](Fisicas.en.md) · [Português](Fisicas.pt.md) · [Русский](Fisicas.ru.md) · [Deutsch](Fisicas.de.md) · **日本語**

Bullet 上のエンジンの物理シミュレーションサブシステム。ファサード `PhysicsEngine` を公開し、シミュレーションのステップ、レイ、重力、接触イベントをバックエンド `IPhysicsBackend`（`BulletPhysicsAdapter` が実装）に委譲する。さらに、コリジョン形状のユーティリティ（凸包、ブロック単位の地形）と、`RigidBody` を持たない collider のための重なり検出を追加する。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## [`Fisicas/BulletPhysicsAdapter.h`](../../FunshiEngineGL/src/Fisicas/BulletPhysicsAdapter.h)

### `struct FiltroCapasFisica`

`BulletPhysicsAdapter` が設定する Bullet のブロードフェーズフィルタ（`btOverlapFilterCallback`）。衝突レイヤーのグループとマスクが双方向で一致するペアのみを受け入れ、静的またはキネマティックなボディ同士のペアを破棄する。

| 関数 | 説明 |
|---|---|
| `bool needBroadphaseCollision(btBroadphaseProxy * a,btBroadphaseProxy * b) const override` | 各プロキシのグループが相手のマスクに含まれ、かつ両方が静的またはキネマティックなオブジェクトでない場合に `true` を返す。それ以外は `false` を返す。 |

### `class BulletPhysicsAdapter`

Bullet の `btDiscreteDynamicsWorld` 上の `IPhysicsBackend` の実装。`RigidBody` のレジストリと、そのうちワールドに挿入されているものを管理し、プロジェクトの物理設定（周波数、サブステップ、スリープ、不可視の床、レイヤー行列）を適用し、固定ステップでシミュレーションを進め、接触マニフォールドを開始・持続・終了の `EventoContacto` に変換する。

| 関数 | 説明 |
|---|---|
| `void sincronizarCuerpoEnMundo(RigidBody * body)` | Bullet のボディ、collider、アクティブなシミュレーションの有無に応じて、ボディをワールドに挿入または取り出す。挿入時にはレイヤーのグループとマスク、スリープ、現在の重力を割り当てる。すでに挿入済みであれば複合サブ形状と、ダーティになっていればその AABB を更新する。取り出す際は削除し、接地状態をクリアし、接触を破棄する。 |
| `void sincronizarTodosEnMundo()` | 登録済みの各ボディに `sincronizarCuerpoEnMundo` を適用する。 |
| `void olvidarContactosDe(Collider * quitado)` | 指定したコライダーの接触をクリアし、登録済みの他のコライダーの接触リストからそれを取り除き、前ステップのペアとそれを含む保留中のイベントを削除する。 |
| `void aplicarConfiguracion()` | `ConfigRendimiento` の物理設定を読み取る。レイヤーのシグネチャが変わっていれば新しいグループとマスクでボディを再挿入し、`pisoInvisible` に応じて不可視の床を追加または削除し、`dormir` が変わっていればワールドのボディにスリープを再適用する。 |
| `void aplicarReposo(RigidBody * body) const` | プロジェクトでスリープが無効な場合、またはボディがスリープできない場合は、Bullet のボディに `DISABLE_DEACTIVATION` を強制する。そうでない場合、非アクティブ化が無効にされていたボディを `ACTIVE_TAG` に戻す。 |
| `static int grupoCapa(int capa)` | プロジェクトのレイヤーに対応する Bullet の衝突グループを返す。ビット `1 << (capa & 31)` である。 |
| `static int mascaraCapa(int capa)` | プロジェクトの物理設定のレイヤーマトリックスに従って、レイヤーの Bullet 衝突マスクを返す。 |
| `RigidBody * cuerpoRegistrado(const btCollisionObject * objeto) const` | Bullet のオブジェクトがワールドに挿入されていてシミュレーションが有効であれば、その `userPointer` に保存された `RigidBody` を返す。床、非アクティブな物体、未登録の物体の場合は `nullptr` を返す。 |
| `BulletPhysicsAdapter()` | 衝突設定、ディスパッチャ、DBVT ブロードフェーズ、逐次インパルスソルバー、重力 `kGravedadPorDefectoY` を持つ動的ワールドを作成する。レイヤーフィルタとサブステップ開始のコールバックを設定し、y = -1 に静的な平面の床を作成し、プロジェクトの設定を適用する。 |
| `void stepSimulation(float deltaTime) override` | 設定を適用し、ボディを同期し、サブステップの上限付きで固定ステップ `1/hz` によりワールドを `deltaTime` 秒進め、上限を超えたかをマークする。次にマニフォールドを走査し、各 collider の接地状態と接触を更新し、ペアごとに `EventoContacto`（開始または継続、最大インパルスの点付き）を生成し、接触しなくなったペアには終了イベントを生成する。 |
| `void addRigidBody(RigidBody * body) override` | ボディを登録し（Bullet のボディを持つ場合）、該当する場合はワールドに挿入し、シミュレーションがアクティブでない場合は `DISABLE_SIMULATION` を強制し、ワールドの現在の重力を適用する。 |
| `void removeRigidBody(RigidBody * body) override` | ボディをレジストリから削除し、挿入されていた場合は Bullet のワールドからも削除し、その collider のすべての接触を破棄する。 |
| `std::vector<EventoContacto> tomarEventosContacto() override` | 直前のステップで累積した接触イベントを返し、内部リストを空にする。 |
| `void tomarEventosContacto(std::vector<EventoContacto> & salida) override` | 直前のステップで蓄積された接触イベントを、内部リストと記憶領域を交換することで `salida` に入れる。内部リストは空になり、どちらのベクターも容量を失わない。 |
| `void fijarGravedad(float x,float y,float z) override` | Bullet のワールドの重力を設定し、`aplicarGravedadMundo` によって登録された各物体に伝播する。 |
| `void gravedad(float & x,float & y,float & z) const override` | ワールドの現在の重力を `x`、`y`、`z` に書き込む。ワールドがない場合は (0, `kGravedadPorDefectoY`, 0) を返す。 |
| `ResultadoRaycast raycast(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,std::uint32_t mascaraCapas) override` | 設定を適用してボディを同期し、原点から指定した方向に `alcance` までレイを飛ばす。`mascaraCapas` のレイヤーに限定する。距離、点、法線、当たったコライダー（ボディが複合の場合は正確なサブコライダー）を持つ最も近い交点を返す。交点がない場合、`impacto` は `false` のままである。 |
| `ResultadoRaycast raycastIgnorando(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,std::uint32_t mascaraCapas,const void * ignorarObjeto) override` | `raycast` と同様だが、すべての交点を収集し、そのコライダー（またはルートのコライダー）がオブジェクト `ignorarObjeto` に属さない最も近いものを返す。`ignorarObjeto` が `nullptr` の場合は `raycast` に委譲する。 |
| `EstadisticasMundoFisico estadisticas() const override` | ワールド内のアクティブおよびスリープ中の非静的な物体の数、ブロードフェーズで重なっているペアの数、および最後のステップがサブステップの上限を超えたかどうかを返す。 |
| `void fijarAvisoPasoFijo(std::function<void (float)> aviso) override` | Bullet の各固定サブステップの開始時にその長さを渡して呼び出される関数を保存する。空の関数は通知を無効にする。 |
| `static ParColliders ordenarPar(Collider * a,Collider * b)` | メモリーアドレスで並べたコライダーのペアを返す。これにより `(a, b)` と `(b, a)` が同じ接触を識別する。 |
| `static void alEmpezarSubpaso(btDynamicsWorld * mundo,btScalar paso)` | Bullet のプリティックコールバック。ワールドのユーザー情報からアダプタを取得し、固定ステップの通知があればサブステップの長さを渡して呼び出す。 |
| `~BulletPhysicsAdapter()` | 見えない床がワールドに挿入されていれば取り出し、床のボディと形状、動的ワールド、ソルバー、ブロードフェーズ、ディスパッチャー、および Bullet のコリジョン設定を解放する。 |

### `struct BulletPhysicsAdapter::PuntoPaso`

シミュレーションステップの接触点。コライダーの順序付きペア、ワールド座標の位置、ペアの最初のコライダーからの法線、適用されたインパルス、いずれかのボディがセンサーかどうかを持つ。これらを格納するベクトルはフレーム間で再利用される。

## [`Fisicas/BulletPhysicsAdapter.cpp`](../../FunshiEngineGL/src/Fisicas/BulletPhysicsAdapter.cpp)

### `struct BulletPhysicsAdapter::raycast::ClosestSubShapeCallback`

`btCollisionWorld::ClosestRayResultCallback` から派生した `BulletPhysicsAdapter::raycast` のローカルコールバック。最も近いヒットに加えて、ヒットしたサブシェイプ（または三角形）のインデックスを `subShapeIdx` に保存し、複合ボディのサブコライダーを解決できるようにする。

| 関数 | 説明 |
|---|---|
| `ClosestSubShapeCallback(const btVector3 & from,const btVector3 & to)` | `subShapeIdx` を -1 にして、`from` と `to` の間のレイのコールバックを構築する。 |
| `btScalar addSingleResult(btCollisionWorld::LocalRayResult & rayResult,bool normalInWorldSpace) override` | 結果のサブシェイプのインデックス（`m_shapePart`、負の場合は `m_triangleIndex`、ローカル情報がない場合は -1）を記録し、基底実装に委譲してその戻り値を返す。 |

### `struct BulletPhysicsAdapter::raycastIgnorando::AllHitsSubShapeCallback`

`btCollisionWorld::AllHitsRayResultCallback` から派生した `BulletPhysicsAdapter::raycastIgnorando` のローカルコールバック。レイの各ヒットとともに、ヒットしたサブシェイプまたは三角形のインデックスを、衝突オブジェクトと同じ順序で `subShapeIndices` に保存する。

| 関数 | 説明 |
|---|---|
| `AllHitsSubShapeCallback(const btVector3 & from,const btVector3 & to)` | `from` と `to` の間のレイのすべてのヒットを蓄積するコールバックを構築する。 |
| `btScalar addSingleResult(btCollisionWorld::LocalRayResult & rayResult,bool normalInWorldSpace) override` | ヒットのサブシェイプまたは三角形のインデックス（ローカル情報がない場合は -1）を `subShapeIndices` に追加し、基底実装に委譲してその値を返す。 |

## [`Fisicas/CascoConvexo.h`](../../FunshiEngineGL/src/Fisicas/CascoConvexo.h)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::unique_ptr<btConvexHullShape> crearCascoConvexo(const std::vector<vec3> & vertices,bool simplificar)` | 指定した頂点で `btConvexHullShape` を作成し、凸包の点のみを残すよう最適化する。縮退した場合は頂点をそのまま使い、`simplificar` が指定され点が `kMaxPuntosCasco` 個を超える場合は `btShapeHull` による近似凸包に置き換える。頂点が 4 個未満の場合は `nullptr` を返す。 |

## [`Fisicas/ContactoFisico.h`](../../FunshiEngineGL/src/Fisicas/ContactoFisico.h)

### `enum TipoContacto`

2 つのコライダー間の接触のフェーズ：`Inicio`（初めて接触したステップ）、`Persistencia`（接触が続いている）、`Fin`（接触しなくなった）。

### `struct EventoContacto`

物理バックエンドと `DetectorColisionesSinCuerpo` が発行する 2 つのコライダー間の接触イベント。2 つのコライダー、フェーズ（`TipoContacto`）、接触点と法線、適用されたインパルス、センサー接触（物理的な応答なし）かどうかを持つ。

## [`Fisicas/DetectorColisionesSinCuerpo.h`](../../FunshiEngineGL/src/Fisicas/DetectorColisionesSinCuerpo.h)

### `class DetectorColisionesSinCuerpo`

`RigidBody` を持たないコライダーのための幾何学的な重なり検出器。専用の `btCollisionWorld` を使い、少なくとも一方のオブジェクトがボディを持たないペアを物理的な応答を適用せずに評価し、センサーとしてマークされた開始・持続・終了の接触イベントを発行する。

| 関数 | 説明 |
|---|---|
| `DetectorColisionesSinCuerpo()` | 衝突設定、ディスパッチャ、DBVT ブロードフェーズ、ペアのテストに使用する `btCollisionWorld` を作成する。 |
| `~DetectorColisionesSinCuerpo()` | デフォルトのデストラクター。コリジョンワールドとその Bullet のコンポーネントを解放する。 |
| `DetectorColisionesSinCuerpo(const DetectorColisionesSinCuerpo &) = delete` | 削除されたコピーコンストラクタ。`DetectorColisionesSinCuerpo` はコピーできない。 |
| `DetectorColisionesSinCuerpo & operator =(const DetectorColisionesSinCuerpo &) = delete` | 削除されたコピー代入演算子。`DetectorColisionesSinCuerpo` はコピーできない。 |
| `std::vector<EventoContacto> detectar(ListaDE<GameObject * > * objetos)` | コライダーを持つアクティブなオブジェクトを走査し、X 軸のスイープとレイヤーマトリクスによって、少なくとも一方が `RigidBody` を持たないコライダーで AABB が接触しているペアを絞り込み、それらを `contactPairTest` でテストする。接触をコライダーに記録し、そのフレームの開始、継続、終了のイベントを返す。リストが null または空の場合は履歴をクリアし、空のベクターを返す。 |
| `void limpiar()` | 前フレームで接触していたペアの履歴を破棄する。 |
| `static ParColliders ordenarPar(Collider * a,Collider * b)` | 順序に関係なく接触を識別するため、メモリーアドレスで並べたコライダーのペアを返す。 |

## [`Fisicas/DetectorColisionesSinCuerpo.cpp`](../../FunshiEngineGL/src/Fisicas/DetectorColisionesSinCuerpo.cpp)

### `struct (無名)::EntradaCollider`

`DetectorColisionesSinCuerpo::detectar` の 1 パスにおけるアクティブなコライダーのデータ。コライダー、その Bullet のシェイプ、グローバル変換、AABB、`RigidBody` を持つかどうか、衝突レイヤー、衝突するレイヤーのマスクを持つ。

### `struct (無名)::CallbackPar`

許容範囲内で接触があったかどうかと、最小距離の点の位置と法線を保存する Bullet の `contactPairTest` のコールバック。

| 関数 | 説明 |
|---|---|
| `btScalar addSingleResult(btManifoldPoint & cp,const btCollisionObjectWrapper *,int,int,const btCollisionObjectWrapper *,int,int) override` | 点の距離が接触の許容値以下かつ記録済みの最良値以下であれば、接触をマークし、中点と法線を保存する。0 を返す。 |

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `btTransform construirTransformBullet(const Transform & globalTransform)` | エンジンのグローバルな `Transform`（平行移動と、度単位の軸・角度による回転）を `btTransform` に変換する。回転軸がゼロの場合は Y 軸を使う。 |
| `bool aabbSeSolapan(const btVector3 & minA,const btVector3 & maxA,const btVector3 & minB,const btVector3 & maxB)` | 接触の許容値をマージンとして、2 つの軸平行ボックスが 3 軸すべてで重なっている場合に `true` を返す。 |

## [`Fisicas/FormaFisicaTerreno.h`](../../FunshiEngineGL/src/Fisicas/FormaFisicaTerreno.h)

### `class FormaFisicaTerreno`

地形のための Bullet の衝突シェイプ。地形のローカル空間内で `btCompoundShape` の中のブロックに分割される。穴のないブロックはそれぞれ独自の高さ buffer を持つ `btHeightfieldTerrainShape`、穴のあるブロックは穴あきセルを除いた `btBvhTriangleMeshShape` メッシュとなり、完全に穴のブロックは省略される。子シェイプとその buffer を生存させ続け、ある領域のブロックだけを再構築できる。

| 関数 | 説明 |
|---|---|
| `FormaFisicaTerreno()` | デフォルトコンストラクタ。ブロックなし、ステップ 1、ブロックあたり 64 セルで初期化する。 |
| `~FormaFisicaTerreno()` | デフォルトのデストラクター。ブロックの形状、そのメッシュ、および高さの buffer を解放する。 |
| `FormaFisicaTerreno(const FormaFisicaTerreno &) = delete` | 削除されたコピーコンストラクタ。`FormaFisicaTerreno` はコピーできない。 |
| `FormaFisicaTerreno & operator =(const FormaFisicaTerreno &) = delete` | 削除されたコピー代入演算子。`FormaFisicaTerreno` はコピーできない。 |
| `std::unique_ptr<btCompoundShape> construir(const funshi::assets::DatosTerrenoAsset & datos,int tamanoChunk=0,int paso=1)` | 指定したブロックサイズ（0 = アセットのもの、または 64）とサンプリング間隔で、地形データからすべてのブロックを構築し、それらを含む複合形状を返す。その所有権は呼び出し側に移る。ハイトマップが解像度と一致しない場合は空の複合形状を返す。 |
| `static int pasoSimplificado(const funshi::assets::DatosTerrenoAsset & datos,float celdaMaxima=0.5f)` | 衝突セルを `celdaMaxima` 以下にし、かつ地形のセルを割り切る 2 のべき乗のうち最大のもの（最大 16）を返す。セルがすでにその大きさ以上の場合は 1 を返す。 |
| `void reconstruirRegion(btCompoundShape & compuesta,const funshi::assets::DatosTerrenoAsset & datos,int x0,int z0,int x1,int z1)` | セルの矩形 [`x0`, `x1`] × [`z0`, `z1`]（および境界の 1 セル）に接するブロックを作り直す。それらの形状を複合形状から取り除き、複合形状の現在のスケールで組み立て直して、その AABB を再計算する。 |
| `int bloquesPorLado() const` | グリッドの 1 辺あたりのブロック数を返す。 |
| `int paso() const` | 使用されている高さのサンプリング間隔を返す（1 = すべての頂点）。 |
| `int tamanoChunk() const` | 各ブロックのサイズをコリジョンセル単位で返す。 |
| `int bloquesHeightfield() const` | ハイトフィールドであるブロック（シェイプを持ち三角形メッシュを持たない）の数を返す。 |
| `int bloquesMalla() const` | 穴を持つために三角形メッシュになっているブロックの数を返す。 |
| `int bloquesVacios() const` | 完全に穴であるためにシェイプを持たないブロックの数を返す。 |
| `void armarBloque(Bloque & bloque,const funshi::assets::DatosTerrenoAsset & datos,int bx,int bz,float origen[3]) const` | ブロック（`bx`、`bz`）の以前のシェイプを解放して再構築する。穴がなければ中央揃えのハイトフィールド、いくつか穴があれば穴のセルを除いた三角形メッシュ、完全に穴であれば何も作らない。複合シェイプ内での子のローカル位置を `origen` に書き込む。 |

### `struct FormaFisicaTerreno::Bloque`

地形シェイプのブロック。ハイトフィールドの高さ buffer、ブロックに穴がある場合の三角形メッシュ、結果の衝突シェイプ（完全に穴の場合は null）を持つ。

## [`Fisicas/FormaFisicaTerreno.cpp`](../../FunshiEngineGL/src/Fisicas/FormaFisicaTerreno.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool esHuecoFino(const fa::DatosTerrenoAsset & datos,int cx,int cz)` | 地形の細かいセル (`cx`, `cz`) が `holemap` で穴としてマークされている（値が 128 未満）場合は `true` を返す。 |
| `bool esHueco(const fa::DatosTerrenoAsset & datos,int paso,int cx,int cz)` | `paso` × `paso` 個の細かいセルにまたがるコリジョンセル (`cx`, `cz`) が、その細かいセルの大半が穴であるために穴である場合は `true` を返す。地形が `holemap` を持たない場合は `false` を返す。 |
| `int pasoValido(int celdas,int paso)` | `paso` と 16 の小さい方を上限として、`celdas` を割り切る 2 のべき乗のうち最大のものを返す。 |

## [`Fisicas/IPhysicsBackend.h`](../../FunshiEngineGL/src/Fisicas/IPhysicsBackend.h)

### `struct ResultadoRaycast`

物理ワールドのレイキャストの結果。ヒットしたかどうか、距離、ヒットの点と法線、ヒットした `Collider` を持つ。

### `struct EstadisticasMundoFisico`

物理ワールドの診断カウンタ。アクティブなボディとスリープ中のボディ、ブロードフェーズのペア、最後のステップで上限を超えるサブステップが必要だったかどうかを持つ。

### `class IPhysicsBackend`

`PhysicsEngine` が使用する物理シミュレーションバックエンドのインターフェース。シミュレーションステップ、`RigidBody` の追加と削除、接触イベント、グローバルな重力、レイキャスト、統計、固定サブステップの通知を扱う。`BulletPhysicsAdapter` が Bullet 上で実装する。

| 関数 | 説明 |
|---|---|
| `virtual ~IPhysicsBackend() = default` | デフォルトの仮想デストラクター。 |
| `virtual void stepSimulation(float deltaTime) = 0` | シミュレーションを `deltaTime` 秒進める。純粋仮想。 |
| `virtual void addRigidBody(RigidBody * body) = 0` | 物理ワールドに `RigidBody` を登録する。純粋仮想関数である。 |
| `virtual void removeRigidBody(RigidBody * body) = 0` | 物理ワールドから `RigidBody` を削除する。純粋仮想。 |
| `virtual std::vector<EventoContacto> tomarEventosContacto() = 0` | 直前のステップで生成された接触イベントを返して消費する。純粋仮想。 |
| `virtual void tomarEventosContacto(std::vector<EventoContacto> & salida)` | `salida` の内容を直前のステップの接触イベントで置き換えて消費する。毎フレーム呼び出す側がベクターの容量を保てるようにするためのもの。既定の実装は `tomarEventosContacto()` の結果をコピーする。 |
| `virtual void fijarGravedad(float x,float y,float z) = 0` | ワールドのグローバルな重力を設定する。純粋仮想メソッド。 |
| `virtual void gravedad(float & x,float & y,float & z) const = 0` | 現在のグローバル重力を 3 つの出力パラメーターに書き込む。純粋仮想関数である。 |
| `virtual ResultadoRaycast raycast(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,std::uint32_t mascaraCapas) = 0` | `mascaraCapas` のレイヤー（ビット 0 = レイヤー 0）に対して、原点から指定した方向に `alcance` までレイを飛ばし、交点を返す。純粋仮想関数である。 |
| `virtual ResultadoRaycast raycastIgnorando(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,std::uint32_t mascaraCapas,const void * ignorarObjeto)` | オブジェクト `ignorarObjeto` を除外するレイキャスト。デフォルトの実装はこのパラメーターを無視し、`raycast` に委譲する。 |
| `virtual EstadisticasMundoFisico estadisticas() const` | ワールドの統計情報を返す。デフォルト実装はすべてのカウンターを 0 にして返す。 |
| `virtual void fijarAvisoPasoFijo(std::function<void (float)> aviso) = 0` | 各固定サブステップの開始時にバックエンドがその長さを渡して呼び出す関数を設定する。空の場合は通知しない。純粋仮想メソッド。 |

## [`Fisicas/PhysicsEngine.h`](../../FunshiEngineGL/src/Fisicas/PhysicsEngine.h)

### `class PhysicsEngine`

Bullet を公開せずにエンジンの他の部分が使用する物理ワールドのファサード。コンストラクタで注入された `IPhysicsBackend`（デフォルトは `BulletPhysicsAdapter`）を所有し、すべての操作を委譲する。バックエンドがない場合は中立値で応答する。

| 関数 | 説明 |
|---|---|
| `PhysicsEngine()` | `BulletPhysicsAdapter` をバックエンドとしてファサードを作成する。 |
| `explicit PhysicsEngine(std::unique_ptr<IPhysicsBackend> backend)` | 受け取ったバックエンドの所有権を取得してファサードを作成する。物理ワールドなしで動作させる場合は `nullptr` でもよい。 |
| `~PhysicsEngine()` | デフォルトのデストラクター。バックエンドを破棄する。 |
| `PhysicsEngine(const PhysicsEngine &) = delete` | 削除されたコピーコンストラクタ。`PhysicsEngine` はコピーできない。 |
| `PhysicsEngine & operator =(const PhysicsEngine &) = delete` | 削除されたコピー代入演算子。`PhysicsEngine` はコピーできない。 |
| `void stepSimulation(float deltaTime)` | バックエンドのシミュレーションを `deltaTime` 秒進める。バックエンドがない場合は何もしない。 |
| `EstadisticasMundoFisico estadisticas() const` | バックエンドの統計情報を返す。バックエンドがない場合はカウンターを 0 にして返す。 |
| `void addRigidBody(RigidBody * body)` | バックエンドが存在する場合、そこにボディを登録する。 |
| `void removeRigidBody(RigidBody * body)` | ボディが存在すればバックエンドから削除する。 |
| `std::vector<EventoContacto> tomarEventosContacto()` | バックエンドの接触イベントを返して消費する。バックエンドがない場合は空のベクターを返す。 |
| `void tomarEventosContacto(std::vector<EventoContacto> & salida)` | `salida` の内容をバックエンドの接触イベントで置き換えて消費する。バックエンドがない場合は `salida` を空にする。 |
| `void fijarGravedad(float x,float y,float z)` | バックエンドがあれば、そこにグローバルな重力を設定する。 |
| `void gravedad(float & x,float & y,float & z) const` | バックエンドの重力を出力パラメーターに書き込む。バックエンドがない場合は (0, `kGravedadPorDefectoY`, 0) を返す。 |
| `ResultadoRaycast raycast(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,std::uint32_t mascaraCapas=0xFFFFFFFFu)` | `mascaraCapas` のレイヤー（デフォルトではすべて）に対するレイキャストをバックエンドに委譲する。バックエンドがない場合は交点なしの結果を返す。 |
| `ResultadoRaycast raycastIgnorando(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,std::uint32_t mascaraCapas,const void * ignorarObjeto)` | オブジェクト `ignorarObjeto` を除外するレイキャストをバックエンドに委譲する。バックエンドがない場合は交点なしの結果を返す。 |
| `void fijarAvisoPasoFijo(std::function<void (float)> aviso)` | バックエンドがあれば、各固定サブステップの開始時に呼び出される関数をバックエンドに渡す。 |
