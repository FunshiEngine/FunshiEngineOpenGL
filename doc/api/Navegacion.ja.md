# API リファレンス — Navegacion

[Español](Navegacion.md) · [English](Navegacion.en.md) · [Português](Navegacion.pt.md) · [Русский](Navegacion.ru.md) · [Deutsch](Navegacion.de.md) · **日本語**

2.5D グリッド上のエージェントのナビゲーション。物理エンジンにレイで問い合わせてグリッドをベイクし、セルを通行可能、ブロック、またはドアとして地面の高さとともにマークし、8 方向の A* と視線による平滑化で経路を計算する。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## [`Navegacion/NavGrid2D.h`](../../FunshiEngineGL/src/Navegacion/NavGrid2D.h)

### `class NavGrid2D`

XZ 平面上の 2.5D ナビゲーショングリッド。各セルは状態（ブロック、空き、ドア）、地面の高さ、ドアや壁沿いの縁にペナルティを与える追加コストを保持する。`PhysicsEngine` のレイからベイクされるか手動で設定され、A* と視線による平滑化で経路を計算する。

| 関数 | 説明 |
|---|---|
| `void limpiar()` | グリッドを空にし、幅と高さを 0 にして、セル、高さ、コストを解放する。 |
| `bool valida() const` | グリッドが正の寸法を持ち、セルがロードされている場合は `true` を返す。 |
| `bool hornear(PhysicsEngine & fisica,float minX,float minZ,float maxX,float maxZ,float tamCelda=0.65f,float radioAgente=0.40f,float alturaReferencia=0.0f)` | 指定した矩形上にグリッドを構築する（セルサイズは [0,25, 4] に制限され、最大 256x256 セル）。各セルについて、地面の高さを求めるために垂直のレイを、またセルをブロックまたはドアとしてマークするために 2 つの高さで `radioAgente` だけ離れた十字状の水平レイを飛ばし、動的なエージェントは無視する。境界が有限でないか有効な矩形を形成しない場合は `false` を返す。 |
| `void configurarManual(float minX,float minZ,float tamCelda,int ancho,int alto,const std::vector<std::uint8_t> & estados,float altura=0.0f)` | 指定したセルの状態ですべて同じ高さのグリッドを構築し、エッジのコストを計算する。寸法やセルサイズが無効な場合、または状態が欠けている場合は、グリッドを空のままにする。 |
| `int buscarCamino(float ax,float ay,float az,float bx,float by,float bz,std::vector<std::array<float,3>> & outPuntos,int maxPuntos=64) const` | ワールド内の 2 点間の経路を 8 方向の A* で計算する。角を切らず、セルあたり 1.15 m を超える段差は登らない。目標に到達できない場合は目標に最も近いセルを使う。視線によって経路を平滑化し、出発点を含めずに最大 `maxPuntos` 個の点を `outPuntos` に書き込む。書き込んだ数を返し、経路がない場合は 0 を返す。インスタンスの作業用ベクターをクエリ間で再利用する。 |
| `int ancho() const` | X 方向のセル数を返す。 |
| `int alto() const` | Z 方向のセル数を返す。 |
| `float tamCelda() const` | セルのサイズをワールド単位で返す。 |
| `std::uint8_t estadoCelda(int gx,int gz) const` | セル `(gx, gz)` の状態を返す。グリッドの外にある場合は `Bloqueada` を返す。 |
| `bool enRango(int gx,int gz) const` | セル座標がグリッド内にある場合は `true` を返す。 |
| `int idx(int gx,int gz) const` | 内部ベクター内でのセルの線形インデックス `gz * ancho + gx` を返す。 |
| `bool esTransitable(int gx,int gz) const` | セルがグリッド内にあり、ブロックされていない場合は `true` を返す。 |
| `void mundoAGrid(float wx,float wz,int & gx,int & gz) const` | ワールド上の位置を、グリッドの端に制限したセル座標に変換する。 |
| `void gridAMundo(int gx,int gz,float & wx,float & wy,float & wz) const` | セルの中心をワールド座標で返す。高さはそのセルに登録された地面の高さとなる（範囲外では 0）。 |
| `bool celdaLibreMasCercana(int & gx,int & gz,int radioMax=6) const` | セルが通行不可能な場合、`radioMax` まで広がるリング状に探索して最も近い通行可能なセルを見つけ、`gx` と `gz` を更新する。見つからない場合は `false` を返す。 |
| `bool lineaLibreEnGrid(int x0,int z0,int x1,int z1) const` | 2 つのセル間の直線を Bresenham アルゴリズムで走査し、すべてが通行可能な場合に `true` を返す。ブロックされたセルをかすめる斜めの移動は拒否する。 |
| `void calcularCostesBorde()` | 通行可能な各セルの追加コストを計算する。ドアは 1.55 で、8 近傍のいずれかが通行不能であればさらに 1.25 の係数を掛ける。 |

### `enum NavGrid2D::EstadoCelda`

グリッドのセルの状態：`Bloqueada`、`Libre` または `Puerta`（追加コストで通行可能）。

### `struct NavGrid2D::NodoAbierto`

`buscarCamino` における A* のオープンリストのノード。推定総コスト `f` とセルのインデックスを持つ。リストはインスタンスのベクターで、`std::greater` によるヒープとして保たれる。

| 関数 | 説明 |
|---|---|
| `bool operator >(const NodoAbierto & o) const` | 2 つのノードをコスト `f` で比較する。ヒープがコストの最も小さいものを先に返すようにするために使われる。 |

## [`Navegacion/NavGrid2D.cpp`](../../FunshiEngineGL/src/Navegacion/NavGrid2D.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool esObjetoDinamicoIgnorable(const Collider * col)` | コライダーが、動的エージェントに対応するタグ（`Enemigo`、`EnemigoMuerto`、`Jugador`、`Player`、`Fauna` または `ZonaComunicacion`）を持つオブジェクトに属する場合は `true` を返す。ベイク処理はこれを障害物として無視する。 |
| `bool esObjetoPuerta(const Collider * col)` | コライダーがタグ `Puerta` を持つオブジェクトに属する場合は `true` を返す。 |
