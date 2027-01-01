# API リファレンス — Particulas

[Español](Particulas.md) · [English](Particulas.en.md) · [Português](Particulas.pt.md) · [Русский](Particulas.ru.md) · [Deutsch](Particulas.de.md) · **日本語**

OpenGL に依存しない CPU 上のパーティクルシステム。放出パラメータ、各パーティクルの状態、上限付きの予算でのシミュレーション、およびレンダラー向けの四角形ジオメトリの生成を扱う。サイズと色のカーブ、フレームアトラスを持つエフェクトプロファイルと、その JSON での読み書きも含む。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## [`Particulas/ParametrosEmisor.h`](../../FunshiEngineGL/src/Particulas/ParametrosEmisor.h)

### `struct ParametrosEmisor`

パーティクルエミッターの編集可能なパラメータ。1 秒あたりの数、寿命・速度・サイズの範囲、初期色、放出コーンの方向と開き、重力、摩擦、初期回転とその速度を持つ。`SistemaParticulas` が放出時に読み取り、必要なものを各パーティクルにコピーする。

## [`Particulas/Particula.h`](../../FunshiEngineGL/src/Particulas/Particula.h)

### `struct Particula`

生存しているパーティクルの状態。位置、速度、重力、色、残りの寿命と全体の寿命、基本サイズと実効サイズ、摩擦、回転とその速度、`SistemaParticulas` のテーブル内のエフェクトプロファイルのインデックス（`indicePerfil`）、プロファイルのテクスチャを置き換える任意のテクスチャのパスの id（`idTexturaOverride`）、アトラスの初期フレームを持つ。`kSinIndice` はプロファイルやパスがないことを表す。`SistemaParticulas` がシミュレートし、レンダラーが描画する。

| 関数 | 説明 |
|---|---|
| `bool viva() const` | パーティクルに寿命が残っている場合は `true` を返す。 |
| `float fraccionVida() const` | 経過した寿命の割合を、生成時の 0 から消滅時の 1 までで返す。最大寿命が正でない場合は 1 を返す。 |

## [`Particulas/ParticulasBuilder.h`](../../FunshiEngineGL/src/Particulas/ParticulasBuilder.h)

### `class ParticulasBuilder`

CPU 上のパーティクルのジオメトリ生成器。各パーティクルをサイズと回転を適用した 2 つの三角形からなる四角形（インデックスなしの 6 頂点）に展開し、各頂点は位置・UV・RGBA カラーを 9 個の float で持つ。VAO を設定するためのストライドと属性のオフセットを公開する。

| 関数 | 説明 |
|---|---|
| `static std::size_t stride()` | 1 頂点のバイトサイズ（9 個の float）を返す。 |
| `static std::size_t offsetPosicion()` | 頂点内での位置のバイトオフセット（0）を返す。 |
| `static std::size_t offsetUv()` | 頂点内での UV 座標のバイトオフセット（3 つの float）を返す。 |
| `static std::size_t offsetColor()` | 頂点内での色のバイトオフセット（5 つの float）を返す。 |
| `void limpiar()` | 確保済みの容量を維持したまま蓄積された頂点を破棄し、パーティクル数を 0 にする。 |
| `void agregarParticula(const Particula & particula,const float uv[4])` | テクスチャ領域 `uv`（u0, v0, u1, v1）を使い、XY 平面に展開したパーティクルの四角形を追加する。 |
| `void agregarParticula(const Particula & particula,const float uv[4],const float cameraRight[3],const float cameraUp[3])` | カメラ向きのパーティクルの四角形を追加する。各コーナーを軸 `cameraRight` と `cameraUp`（null の場合は XY）上で展開・回転し、領域 `uv` 内の UV とパーティクルの色を割り当てる。 |
| `bool vacio() const` | 累積された頂点がない場合は `true` を返す。 |
| `std::size_t cantidadVertices() const` | 蓄積された頂点数を返す。 |
| `std::size_t cantidadParticulas() const` | 追加されたパーティクルの数を返す。 |
| `const float * vertices() const` | 累積された頂点へのポインタを返す。1 つもない場合は `nullptr` を返す。 |
| `std::size_t bytes() const` | 蓄積された頂点のバイト単位のサイズを返す。 |

## [`Particulas/Perfil/EscritorPerfil.h`](../../FunshiEngineGL/src/Particulas/Perfil/EscritorPerfil.h)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool guardarPerfilAJson(const std::string & rutaAbsoluta,const PerfilParticula & perfil,std::string & error)` | プロファイルを検証し（最小寿命が正、最小値が最大値を超えない、摩擦が負でない）、必要に応じてフォルダーを作成して `rutaAbsoluta` に JSON として書き込む。オプションのフィールドは内容があるもののみ書き込み、回転は度に変換する。検証または書き込みに失敗した場合は `false` を返し、理由を `error` に記述する。 |

## [`Particulas/Perfil/LectorPerfil.h`](../../FunshiEngineGL/src/Particulas/Perfil/LectorPerfil.h)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool cargarPerfilDesdeJson(const std::string & rutaAbsoluta,PerfilParticula & out,std::string & error)` | JSON ファイルからエフェクトのプロファイルを読み込み、各フィールドの型と範囲を検証する（寿命、速度、加速度、摩擦、サイズと色のカーブ、ブレンド、度単位の回転、1 辺あたり 1〜64 コマのアトラス、アトラスモード、毎秒コマ数）。ファイル全体が有効な場合にのみ `out` に書き込み、そうでなければ `error` に理由を設定して `false` を返す。 |

## [`Particulas/Perfil/LectorPerfil.cpp`](../../FunshiEngineGL/src/Particulas/Perfil/LectorPerfil.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool leerNumeros(const nlohmann::json & objeto,const char * campo,std::size_t cantidad,std::vector<float> & salida,std::string & error)` | JSON オブジェクトのフィールド `campo` を、ちょうど `cantidad` 個の数値からなる JSON 配列として `salida` に読み込む。フィールドが存在しない場合は `true` を、期待した形でない場合は `false` を返して理由を `error` に格納する。 |

## [`Particulas/Perfil/PerfilParticula.h`](../../FunshiEngineGL/src/Particulas/Perfil/PerfilParticula.h)

### `struct PerfilParticula`

パーティクルのエフェクトプロファイル。テクスチャ、寿命と速度の範囲、加速度、摩擦、寿命の割合ごとのサイズ倍率と RGBA カラーのカーブ、加算またはアルファブレンド、ランダムな回転の範囲、選択モード付きのフレームアトラスを持つ。エミッターとそのパーティクルで共有される。

| 関数 | 説明 |
|---|---|
| `int cuadros() const` | アトラスのコマ数（列数 × 行数）を返す。 |
| `int cuadroEn(float fraccion,float edad,int cuadroInicial) const` | モードに応じてパーティクルのアトラスのコマを返す。`Vida` では `fraccion` に比例したコマ、`Azar` では `cuadroInicial`、`Bucle` では `cuadroInicial` に `edad` × `cuadrosPorSegundo` を加えて剰余を取ったコマである。アトラスのコマが 1 つだけの場合は 0 を返す。 |
| `void regionCuadro(int cuadro,float uv[4]) const` | テクスチャ内のフレームの領域 (u0, v0, u1, v1) を `uv` に書き込む。アトラスは左上から行ごとに走査し、v は上向きに増加する。 |
| `bool tieneCurvas() const` | プロファイルがサイズまたは色のカーブを持つ場合は `true` を返す。 |
| `float multiplicadorTamano(float f) const` | 寿命の割合 `f` におけるサイズ倍率を、カーブの点の間で線形補間して返す。カーブがない場合は 1 を返す。 |
| `void colorEn(float f,float salida[4]) const` | 寿命の割合 `f` における RGBA カラーを、カーブの点の間で線形補間して `salida` に書き込む。カーブがない場合は不透明な白を書き込む。 |

### `enum PerfilParticula::ModoAtlas`

各パーティクルがアトラスのフレームを選ぶ方法：`Vida`（寿命全体ですべてのフレームを巡回する）、`Azar`（生成時に選んだ 1 つに固定）または `Bucle`（ランダムな 1 つから始めて `cuadrosPorSegundo` で進む）。

## [`Particulas/SistemaParticulas.h`](../../FunshiEngineGL/src/Particulas/SistemaParticulas.h)

### `class SistemaParticulas`

生存パーティクル数の予算が制限された CPU 上のパーティクルシミュレーション。エミッターのパラメータと任意のプロファイルを使って 1 点からパーティクルを放出し、摩擦・重力・回転を積分し、プロファイルのカーブを適用し、死んだパーティクルを取り除く。予算が満杯になると最も古いものを破棄する。再現可能な結果のためにシードを設定できる `std::mt19937` を使用する。 プロファイルのテーブルと専用テクスチャのパスのテーブルを持ち、生存パーティクルがある異なるプロファイルやパスごとに 1 エントリと、それを使うパーティクル数を保持する。エントリはエミッターが消えてもそのパーティクルが残る間はプロファイルを保持し、最後のパーティクルが死ぬと解放する。

| 関数 | 説明 |
|---|---|
| `explicit SistemaParticulas(std::size_t presupuesto=kPresupuestoPorDefecto)` | 指定された予算（デフォルトは 4000）と、シード 12345 の乱数生成器で空のシステムを作成する。 |
| `void emitir(const ParametrosEmisor & parametros,const float origen[3],const std::shared_ptr<const PerfilParticula> & perfil=nullptr,const std::string & texturaOverride=std::string ())` | エミッターの範囲と円錐内でランダムな寿命、サイズ、速度、方向を持つパーティクルを `origen` に作成する。プロファイルがあれば、そのカーブの最初の点を適用し、ランダムな回転とアトラスのコマを加える。予算が一杯の場合は最も古いものを破棄する。予算が 0 の場合は何もしない。 プロファイルとパスはテーブルに 1 回登録され、パーティクルはそのインデックスを持つ。 |
| `void actualizar(float deltaTime)` | シミュレーションを `deltaTime` 秒進める。寿命を減らし、摩擦と重力を適用し、位置と回転を積分し、プロファイルに従ってサイズと色を更新し、死んだパーティクルを削除する。`deltaTime` が正でない場合は何もしない。 死んだパーティクルはプロファイルとパスを解放する。 |
| `void limpiar()` | すべてのパーティクルを削除する。 プロファイルとパスのテーブルも空にする。 |
| `const std::deque<Particula> & particulas() const` | 生存しているパーティクルのコレクションを、古いものから新しいものの順で返す。 |
| `std::size_t cantidad() const` | 生存しているパーティクルの数を返す。 |
| `const PerfilParticula * perfil(std::uint32_t indice) const` | `indicePerfil` からパーティクルのプロファイルを返す。なければ `nullptr`。 |
| `const std::string & texturaOverride(std::uint32_t id) const` | `idTexturaOverride` からパーティクルの専用テクスチャのパスを返す。なければ空文字列。 |
| `std::size_t perfilesEnUso() const` | 生存パーティクルを持つ異なるプロファイルの数を返す。 |
| `std::size_t rutasEnUso() const` | 生存パーティクルを持つ異なる専用テクスチャのパスの数を返す。 |
| `std::size_t presupuesto() const` | 生存パーティクルの最大数の上限を返す。 |
| `void fijarPresupuesto(std::size_t nuevo)` | 予算を変更し、それを超えなくなるまで最も古いパーティクルを破棄する。 破棄されたパーティクルはプロファイルとパスを解放する。 |
| `void fijarSemilla(std::uint32_t semilla)` | 指定したシードで乱数生成器を再初期化する。 |
| `float uniforme(float minimo,float maximo)` | ジェネレーターの出力をその最大値に 1 を加えた値で割り、[`minimo`, `maximo`) の乱数を返す。範囲が空の場合はジェネレーターを消費せずに `minimo` を返す。 |
| `void direccionAleatoria(const float direccion[3],float dispersion,float salida[3])` | `direccion` を中心とし、`dispersion` に応じて最大 90 度の開きを持つ円錐内のランダムな方向を、面積に対して一様な分布で `salida` に書き込む。`direccion` がゼロの場合は、単位球上のランダムな点を選ぶ。 |
| `std::uint32_t registrarPerfil(const std::shared_ptr<const PerfilParticula> & perfil)` | テーブル内のプロファイルのエントリを返し、使用数を 1 増やす。最後に登録したプロファイルのエントリ、そのプロファイルを使用中のエントリ、または空きか新規のエントリ。プロファイルがなければ `kSinIndice` を返す。 |
| `std::uint32_t registrarRuta(const std::string & ruta)` | 専用テクスチャのパスについて `registrarPerfil` と同じ。パスが空なら `kSinIndice` を返す。 |
| `void soltar(const Particula & particula)` | 去るパーティクルのプロファイルとパスの使用数を減らす。使用数が 0 になったエントリはプロファイルを解放するかパスを空にし、空きになる。 |

### `struct SistemaParticulas::EntradaPerfil`

プロファイルのテーブルのエントリ。共有のプロファイルと、それを使う生存パーティクルの数。

### `struct SistemaParticulas::EntradaRuta`

専用テクスチャのパスのテーブルのエントリ。パスと、それを使う生存パーティクルの数。

## [`Particulas/SistemaParticulas.cpp`](../../FunshiEngineGL/src/Particulas/SistemaParticulas.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void productoVectorial(const float a[3],const float b[3],float salida[3])` | `a` と `b` のベクトル積を計算し、`salida` に書き込む。 |
| `float norma(const float v[3])` | 3 成分ベクトルのユークリッドノルムを返す。 |
| `void normalizar(float v[3])` | ベクトルをその場で正規化する。ノルムがほぼゼロの場合は変更しない。 |
