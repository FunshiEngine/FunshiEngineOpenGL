# API リファレンス — Rendering

[Español](Rendering.md) · [English](Rendering.en.md) · [Português](Rendering.pt.md) · [Русский](Rendering.ru.md) · [Deutsch](Rendering.de.md) · **日本語**

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## Rendering/Backend

エンジンのグラフィックス抽象化層。`IRenderBackend` は、メッシュ、ラインとパーティクルのバッチ、2D テクスチャ、配列と cubemap、shader プログラムと uniform、render target、シャドウマップ、ピクセルの読み取り、パイプラインの状態について、不透明な handle による契約を定義する。`OpenGL3Backend` はそれをポインタでロードした関数を用いて OpenGL 3.3 core または OpenGL ES 3 上に実装し、`CapacidadesGrafico` は実際のコンテキストのオプション機能を記述し、`CacheEstadoGL` は呼び出しを繰り返さないよう描画ごとに変わる GL の状態を記録する。

### [`Rendering/Backend/CacheEstadoGL.h`](../../FunshiEngineGL/src/Rendering/Backend/CacheEstadoGL.h)

#### `class Rendering::Backend::CacheEstadoGL`

バックエンドが描画ごとに変更する OpenGL の状態のコピー。使用中のプログラム、ブレンドとその関数、深度テストとマスク、ポリゴンオフセット、アクティブなテクスチャユニット、先頭 32 ユニットの各（ユニット、ターゲット）にバインドされたテクスチャを持つ。GL は呼ばない。各メソッドは設定したい値を受け取って記録し、記録済みの値と異なるか記録が不明な場合、つまり GL の呼び出しが必要な場合にのみ `true` を返す。その状態の変更がすべてここを通る場合にのみ有効で、GL を独自に操作するコードの後や新しいコンテキストでは無効化される。

| 関数 | 説明 |
|---|---|
| `CacheEstadoGL()` | すべての状態が不明なコピーを構築する。 |
| `void invalidar()` | アクティブユニットとテクスチャを含む記録済みの状態をすべて忘れる。各状態の次の呼び出しは `true` を返す。 |
| `bool programa(std::uint32_t nombre)` | 使用中のプログラム（`glUseProgram`）を記録する。変わった場合は `true` を返す。 |
| `void programaBorrado(std::uint32_t nombre)` | `nombre` が記録済みのプログラムなら不明にする（GL は名前を再利用することがある）。 |
| `bool mezcla(bool activa)` | `GL_BLEND` が有効かを記録する。変わった場合は `true` を返す。 |
| `bool funcionMezcla(int modo)` | バックエンドのブレンドモードで識別されるブレンド関数を記録する。変わった場合は `true` を返す。 |
| `bool pruebaProfundidad(bool activa)` | `GL_DEPTH_TEST` が有効かを記録する。変わった場合は `true` を返す。 |
| `bool mascaraProfundidad(bool escribe)` | `glDepthMask` の値を記録する。変わった場合は `true` を返す。 |
| `bool desplazamiento(bool activo)` | `GL_POLYGON_OFFSET_FILL` が有効かを記録する。変わった場合は `true` を返す。 |
| `bool valoresDesplazamiento(float factor,float unidades)` | `glPolygonOffset` の係数と単位を記録する。どちらかが変わった場合は `true` を返す。 |
| `bool unidadActiva(int unidad)` | アクティブなテクスチャユニット（`glActiveTexture`）を記録する。変わった場合は `true` を返す。 |
| `bool textura(ObjetivoTextura objetivo,std::uint32_t nombre)` | アクティブユニットのターゲットにバインドされたテクスチャ（`glBindTexture`）を記録する。そこにバインドする作成やアップロードでも使う。変わった場合は `true` を返す。アクティブユニットが不明か記録範囲外の場合は記録せずに `true` を返す。 |
| `void texturaBorrada(std::uint32_t nombre)` | テクスチャ `nombre` がバインドされていたユニットとターゲットを不明にする。 |
| `static bool cambiarBool(int & anotado,bool valor)` | 真偽値の状態を記録し、記録済みの値と異なっていた場合は `true` を返す。 |

#### `enum Rendering::Backend::CacheEstadoGL::ObjetivoTextura`

ユニット内でのテクスチャのバインドターゲット：`Textura2D`、`Cubo`、`Arreglo2D`。それぞれ別々に記録される。

### [`Rendering/Backend/CapacidadesGrafico.h`](../../FunshiEngineGL/src/Rendering/Backend/CapacidadesGrafico.h)

#### `struct Rendering::CapacidadesGrafico`

グラフィックスコンテキストの実際の機能。メジャーバージョンとマイナーバージョン、OpenGL ES かどうか、コンピュート shader、間接描画、範囲のマルチ描画、fence と PBO による非同期読み取りがあるかどうかを持つ。コンテキストがない場合、すべてのフィールドは `false`/0 になる。レンダーの任意の経路の選択と統計に使用される。

### [`Rendering/Backend/GLFuncs.h`](../../FunshiEngineGL/src/Rendering/Backend/GLFuncs.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `template<typename T> inline void cargarFuncion(const char * nombre,T & destino)` | ポインタ `destino` が null の場合、OpenGL ES では `eglGetProcAddress`、デスクトップでは `glfwGetProcAddress` で名前から解決する。 |
| `inline bool init()` | バックエンドが使用する OpenGL 関数のポインターを解決し（OpenGL ES では直接代入、デスクトップでは名前で読み込み）、必須のものがすべて解決できた場合にのみ `true` を返す。結果は `inicializado` に保持される。 |
| `inline bool available()` | 最後の OpenGL 関数の読み込みで、必須の関数がすべて解決されたかどうかを示す。 |
| `inline bool instanciadoDisponible()` | インスタンス描画用の関数（属性ディバイザー、インスタンス描画、属性の無効化）が利用可能かどうかを示す。 |
| `inline bool lecturaAsincronaDisponible()` | 非同期読み込み用の関数（フェンスと buffer のマッピング）が利用可能かどうかを示す。 |

### [`Rendering/Backend/IRenderBackend.h`](../../FunshiEngineGL/src/Rendering/Backend/IRenderBackend.h)

#### `struct Rendering::Backend::MeshData`

GPU にアップロードするための CPU 上のジオメトリ。頂点、法線、UV、接線、従接線、インデックスのポインタと数、および任意でスキニング用のボーンの識別子と重み（頂点あたり 4 つの浮動小数点）を持つ。

#### `enum Rendering::Backend::TextureFilter`

2D テクスチャのサンプリングフィルタ：`Linear`（平滑化、デフォルト）または `Nearest`（ピクセルアート向けのくっきりした縁）。

#### `enum Rendering::Backend::TextureFormat`

2D 画像のピクセル形式：`RGBA8`（4 バイト、カラー）、`R8`（1 バイト、マスク）または `R16`（1 つの `uint16_t`、shader が [0, 1] で読み取る高さ）。

#### `struct Rendering::Backend::Image2D`

2D テクスチャを作成または更新するための CPU 上の画像。幅、高さ、ピクセルへのポインタ、形式、ミップマップを生成するかどうか、フィルタ、端でクランプするかどうかを持つ。

#### `enum Rendering::Backend::DepthFunc`

インターフェースが公開する深度比較関数：`Less`（パイプラインの基本）または `LessEqual`（ファー面上のフラグメントを受け入れ、Skybox の背景に使用される）。

#### `enum Rendering::Backend::BlendMode`

バッチのブレンドモード：`Alpha`（下にあるものとの通常のブレンド）または `Additive`（色を加算する）。

#### `class Rendering::Backend::IRenderBackend`

グラフィックスバックエンドの契約。不透明なハンドルで GPU リソース（メッシュ、ラインとパーティクルのバッチ、2D テクスチャ、配列、キューブマップ、プログラム、レンダーターゲット、深度ターゲット）を作成・破棄し、プログラマブルパイプラインで描画し、フレームバッファの状態を制御する。`OpenGL3Backend` が実装する。エンジンの利用側はグラフィックス API を直接使用しない。

| 関数 | 説明 |
|---|---|
| `virtual ~IRenderBackend() = default` | デフォルトの仮想デストラクター。 |
| `virtual bool init() = 0` | 純粋仮想メソッド。グラフィックス API の関数を読み込み、モダンなパイプラインが利用できない場合は `false` を返す。 |
| `virtual bool available() const = 0` | 純粋仮想メソッド。バックエンドが初期化され使用可能になったかどうかを示す。 |
| `virtual void shutdown()` | グラフィックスコンテキストがまだ有効な間にバックエンドの内部リソースを解放する。デフォルトの実装は何もしない。 |
| `virtual Handle createMesh(const MeshData & data) = 0` | 純粋仮想メソッド。`data` のジオメトリを GPU にアップロードし、メッシュのハンドルを返す。 |
| `virtual void destroyMesh(Handle mesh) = 0` | 純粋仮想メソッド。指定したハンドルのメッシュを解放する。 |
| `virtual void drawMesh(Handle mesh,unsigned int firstIndex,unsigned int indexCount) = 0` | 純粋仮想メソッド。`firstIndex` から始まるメッシュの `indexCount` 個のインデックスを描画する。 |
| `virtual void drawMeshRangos(Handle mesh,const unsigned int * inicios,const unsigned int * cantidades,unsigned int rangos)` | 同じメッシュの複数のインデックス範囲を描画する。デフォルト実装は範囲ごとに 1 回 `drawMesh` を呼び出す。 |
| `virtual bool soportaInstanciado() const` | バックエンドがインスタンス描画をサポートするかを示す。デフォルトでは `false` を返す。 |
| `virtual CapacidadesGrafico capacidades() const` | グラフィックスコンテキストの実際の機能を返す。デフォルトではすべてオフである。 |
| `virtual void drawMeshInstanced(Handle,const float *,unsigned int,unsigned int,unsigned int)` | 指定したモデル行列（インスタンスあたり 16 個の float）で、メッシュの範囲を `cantidad` 個のインスタンスとして描画する。デフォルト実装は何もしない。 |
| `virtual Handle createLineBatch(const float * vertices,std::size_t vertexCount) = 0` | 純粋仮想メソッド。`LineBuilder` が展開した頂点（頂点あたり 12 個の float）で線のバッチを作成し、そのハンドルを返す。 |
| `virtual void destroyLineBatch(Handle batch) = 0` | 純粋仮想メソッド。線のバッチを解放する。 |
| `virtual void updateLineBatch(Handle batch,const float * vertices,std::size_t vertexCount) = 0` | 純粋仮想メソッド。既存のラインバッチの頂点を再アップロードする。 |
| `virtual void drawLineBatch(Handle batch,unsigned int vertexCount) = 0` | 純粋仮想メソッド。線のバッチの `vertexCount` 個の頂点を三角形として描画する。 |
| `virtual Handle createParticulasBatch(const float * vertices,std::size_t vertexCount) = 0` | 純粋仮想メソッド。`ParticulasBuilder` の頂点（頂点あたり 9 個の float: 位置、UV、RGBA）でパーティクルのバッチを作成し、そのハンドルを返す。 |
| `virtual void destroyParticulasBatch(Handle batch) = 0` | 純粋仮想メソッド。パーティクルのバッチを解放する。 |
| `virtual void updateParticulasBatch(Handle batch,const float * vertices,std::size_t vertexCount) = 0` | 純粋仮想メソッド。既存のパーティクルバッチの頂点を再アップロードする。 |
| `virtual void drawParticulasBatch(Handle batch,unsigned int vertexCount) = 0` | 純粋仮想メソッド。パーティクルのバッチの `vertexCount` 個の頂点を三角形として描画する。 |
| `virtual Handle createTexture2D(const Image2D & image) = 0` | 純粋仮想メソッド。画像から 2D テクスチャを作成し、そのハンドルを返す。 |
| `virtual void destroyTexture2D(Handle texture) = 0` | 純粋仮想メソッド。2D テクスチャを解放する。 |
| `virtual void bindTexture2D(Handle texture,int unit) = 0` | 純粋仮想メソッド。テクスチャユニット `unit` に 2D テクスチャをバインドする。 |
| `virtual void updateTexture2D(Handle texture,const Image2D & image) = 0` | 純粋仮想メソッド。2D テクスチャの内容を書き換える。寸法が一致する場合はストレージを再割り当てせずにピクセルをアップロードし、変わる場合は再割り当てする。 |
| `virtual void updateTexture2DRegion(Handle texture,int x,int y,const Image2D & image) = 0` | 純粋仮想メソッド。2D テクスチャの (`x`, `y`) からの矩形を、テクスチャのフォーマットの画像ピクセルで書き換える。 |
| `virtual Handle createTexture2DArray(const DescArregloTexturas2D &)` | ディスクリプタに従って空の 2D テクスチャ配列を作成する。デフォルト実装は `kInvalidHandle` を返す。 |
| `virtual void destroyTexture2DArray(Handle)` | 2D テクスチャ配列を解放する。デフォルト実装は何もしない。 |
| `virtual void bindTexture2DArray(Handle,int)` | テクスチャユニットに 2D テクスチャ配列をバインドする。デフォルト実装は何もしない。 |
| `virtual void updateTexture2DArray(Handle,int,int,int,const Image2D &)` | 配列の 1 レイヤーの矩形を画像のピクセルで書き込む。デフォルトの実装は何もしない。 |
| `virtual void generateMipmaps2DArray(Handle)` | ミップマップ付きで作成された配列のミップマップチェーンを再生成する。デフォルト実装は何もしない。 |
| `virtual Handle createTextureCube(const ImageCube & image) = 0` | 純粋仮想メソッド。6 つの面からキューブマップテクスチャを作成し、そのハンドルを返す。 |
| `virtual void destroyTextureCube(Handle texture) = 0` | 純粋仮想メソッド。キューブマップテクスチャを解放する。 |
| `virtual void bindTextureCube(Handle texture,int unit) = 0` | 純粋仮想メソッド。テクスチャユニット `unit` にキューブマップテクスチャをバインドする。 |
| `virtual Handle createProgram(const char * vertexSource,const char * fragmentSource) = 0` | 純粋仮想メソッド。頂点とフラグメントのソースから shader プログラムをコンパイル・リンクし、そのハンドルを返す。失敗した場合はバックエンド固有の例外を送出することがある。 |
| `virtual void destroyProgram(Handle program) = 0` | 純粋仮想メソッド。shader プログラムを解放する。 |
| `virtual void useProgram(Handle program) = 0` | 純粋仮想メソッド。shader プログラムをアクティブにする。 |
| `virtual int uniformLocation(Handle program,const char * name) = 0` | 純粋仮想メソッド。プログラム内の uniform `name` のロケーションを返す。 |
| `virtual void setUniformMat4(int location,const glm::mat4 & value) = 0` | 純粋仮想メソッド。指定されたロケーションの uniform に 4x4 行列をアップロードする。 |
| `virtual void setUniformMat4Array(int location,const glm::mat4 * values,int count)` | `count` 個の 4x4 行列の配列をアップロードする。デフォルトの実装は最初の 1 つだけをアップロードする。 |
| `virtual void setUniformMat3(int location,const glm::mat3 & value) = 0` | 純粋仮想メソッド。uniform に 3x3 行列をアップロードする。 |
| `virtual void setUniformVec2(int,float,float)` | uniform に `vec2` をアップロードする。デフォルトの実装は何もしない。 |
| `virtual void setUniformVec3(int location,const glm::vec3 & value) = 0` | 純粋仮想メソッド。uniform に `vec3` をアップロードする。 |
| `virtual void setUniformVec4(int location,const float * value) = 0` | 純粋仮想メソッド。uniform に `vec4`（4 つの浮動小数点数）をアップロードする。 |
| `virtual void setUniformFloat(int location,float value) = 0` | 純粋仮想メソッド。uniform に浮動小数点数をアップロードする。 |
| `virtual void setUniformInt(int location,int value) = 0` | 純粋仮想メソッド。uniform に整数をアップロードする。 |
| `virtual Handle createRenderTarget(int width,int height) = 0` | 純粋仮想メソッド。`width` × `height` のカラーテクスチャを持つレンダーターゲットを作成し、そのハンドルを返す。 |
| `virtual void destroyRenderTarget(Handle target) = 0` | 純粋仮想メソッド。レンダーターゲットを解放する。 |
| `virtual void bindRenderTarget(Handle target) = 0` | 純粋仮想メソッド。レンダーターゲットを描画先のフレームバッファとしてバインドする。 |
| `virtual void bindDefaultFramebuffer() = 0` | 純粋仮想メソッド。ウィンドウのデフォルトのフレームバッファをバインドする。 |
| `virtual Handle renderTargetColorTexture(Handle target) const = 0` | 純粋仮想メソッド。render target のカラーテクスチャの handle を返す。 |
| `virtual Handle renderTargetDepthTexture(Handle) const` | render target の深度テクスチャの handle を返す。デフォルトでは `kInvalidHandle` である。 |
| `virtual std::uint64_t iniciarLecturaColor(Handle,int,int)` | GPU を待たずにレンダーターゲットの色をメモリーへ非同期にコピーし始め、増加していくコピー番号を返す。不可能な場合は 0 を返す。デフォルトの実装は 0 を返す。 |
| `virtual bool tomarLecturaColor(std::vector<std::uint8_t> &,int &,int &,std::uint64_t &)` | いずれかの非同期コピーが完了していれば、最新のものをそのサイズとコピー番号とともに `rgba` に格納し、待たずに `true` を返す。デフォルトの実装は `false` を返す。 |
| `virtual Handle createDepthTarget(int size) = 0` | 純粋仮想メソッド。1 辺 `size` の正方形の深度ターゲット（シャドウマップ）を作成し、そのハンドルを返す。 |
| `virtual Handle createDepthTargetCubo(int size) = 0` | 純粋仮想メソッド。ポイントライト用に、面ごとのフレームバッファを持つ 1 辺 `size` のキューブマップ深度ターゲットを作成する。 |
| `virtual void bindDepthTargetCuboFace(Handle fbo,int cara) = 0` | 純粋仮想メソッド。深度キューブマップのフレームバッファをバインドし、面 `cara`（0 から 5）を描画先としてアタッチする。 |
| `virtual void destroyDepthTarget(Handle target) = 0` | 純粋仮想メソッド。深度ターゲットを解放する。 |
| `virtual void bindDepthTarget(Handle target) = 0` | 純粋仮想メソッド。深度ターゲットを描画先としてバインドし、ビューポートをその辺の長さに合わせる。 |
| `virtual Handle depthTargetTexture(Handle target) const = 0` | 純粋仮想メソッド。ターゲットの深度テクスチャのハンドルを返す。 |
| `virtual bool soportaCopiaProfundidad() const` | バックエンドが描画先間で深度 buffer をコピーできるかを示す。デフォルトは `false` である。 |
| `virtual bool copyDepthTarget(Handle,Handle,int=-1)` | 同じサイズの 2 つのターゲット間で深度をコピーし（2D の場合は負の面、キューブマップの場合は 0〜5）、コピー先をバインドしたままにする。デフォルト実装は `false` を返す。 |
| `virtual void * imguiTextureId(Handle texture) const = 0` | 純粋仮想メソッド。テクスチャハンドルを `ImGui::Image` 用の不透明な記述子として返す。 |
| `virtual void setViewport(int x,int y,int width,int height) = 0` | 純粋仮想メソッド。現在の framebuffer の viewport を設定する。 |
| `virtual void clearScreen(const float color[3]) = 0` | 純粋仮想メソッド。現在のフレームバッファの色と深度を指定した色でクリアする。 |
| `virtual void clearScreenRgba(const float color[4])` | RGBA カラーでフレームバッファをクリアする。デフォルト実装は `clearScreen` に委譲する。 |
| `virtual void clearDepth()` | 深度 buffer のみをクリアする。デフォルト実装は何もしない。 |
| `virtual void applyBaseState() = 0` | 純粋仮想メソッド。作成されたばかりのコンテキストの基本状態（深度テストとマルチサンプル）を適用する。 |
| `virtual void invalidarEstadoCacheado()` | 呼び出しを繰り返さないためにバックエンドが記録している状態（プログラム、ブレンド、深度、ユニットごとのテクスチャ）を忘れる。ImGui の描画など、バックエンドを通さずに状態を変えるコードの後に呼ぶ。デフォルト実装は何もしない。 |
| `virtual void setClearColor(const float color[3]) = 0` | 純粋仮想メソッド。framebuffer のクリア色を設定する。 |
| `virtual const char * diagnosticoGPU() const = 0` | 純粋仮想メソッド。起動ログ用に、GPU とコンテキストの情報を含むテキストを返す。 |
| `virtual void setBlendEnabled(bool enabled) = 0` | 純粋仮想メソッド。framebuffer のブレンドを有効または無効にする。 |
| `virtual void setBlendMode(BlendMode mode) = 0` | 純粋仮想メソッド。ブレンドモードを設定する。このモードは再度有効にしたときも保持される。 |
| `virtual void setDepthTestEnabled(bool enabled) = 0` | 純粋仮想メソッド。深度テストを有効または無効にする。 |
| `virtual void setDepthMask(bool enabled) = 0` | 純粋仮想メソッド。深度 buffer への書き込みを有効または無効にする。 |
| `virtual void setPolygonOffset(bool,float=0.0f,float=0.0f)` | 指定された係数と単位でポリゴンごとの深度バイアスを有効または無効にする。デフォルトの実装は何もしない。 |
| `virtual void setDepthFunc(DepthFunc func) = 0` | 純粋仮想メソッド。深度の比較関数を設定する。 |
| `virtual bool supportsWireframe() const` | バックエンドがエッジモードでの描画をサポートするかを示す。デフォルトは `false` である。 |
| `virtual void setWireframeEnabled(bool)` | エッジモードでの描画を有効または無効にする。デフォルトの実装は何もしない。 |
| `virtual void setDescarteCarasTraseras(bool)` | 背面カリングを有効または無効にする。デフォルトの実装は何もしない。 |
| `virtual void setFrenteHorario(bool)` | 三角形の表面の向きを設定する（`horario` が真の場合は時計回り）。デフォルトの実装は何もしない。 |
| `virtual bool readWindowPixels(int,int,std::vector<unsigned char> &)` | デフォルトのフレームバッファを、行 0 が下の RGBA8 で読み取る。デフォルトの実装は `false` を返す。 |
| `virtual void drawFullscreenTriangle() = 0` | 純粋仮想メソッド。頂点属性なしで、使用中のプログラムでビューポートを覆う三角形を描画する。 |

#### `struct Rendering::Backend::IRenderBackend::DescArregloTexturas2D`

2D テクスチャ配列の記述子。幅、高さ、レイヤー数、形式、フィルタ、ミップマップを生成するかどうか、端でクランプするかどうかを持つ。

#### `struct Rendering::Backend::IRenderBackend::ImageCube`

共通の寸法を持つキューブマップの 6 面（+X、-X、+Y、-Y、+Z、-Z）の RGBA8 画像と、ミップマップを生成するオプション。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `int bytesPorPixel(TextureFormat formato)` | 形式の 1 ピクセルあたりのバイト数を返す。`RGBA8` は 4、`R16` は 2、`R8` は 1 である。 |
| `IRenderBackend & activeBackend()` | プロセスのアクティブなグラフィックスバックエンドを返す。初回使用時に作成される `OpenGL3Backend` の静的インスタンスである。 |
| `void registrarCapacidadesGrafico()` | アクティブなバックエンドの機能を問い合わせ、グローバル統計に保存し、要約を標準出力に出力する。グラフィックスコンテキストが作成済みである必要がある。 |

### [`Rendering/Backend/OpenGL3Backend.h`](../../FunshiEngineGL/src/Rendering/Backend/OpenGL3Backend.h)

#### `class Rendering::Backend::OpenGL3Backend`

OpenGL 3.3 core または OpenGL ES 3 上の `IRenderBackend` の実装。ハンドルを実際の GL 名に変換し、メッシュ、バッチ、レンダーターゲット、深度ターゲット、テクスチャ、配列のテーブルをそのサイズとともに保持し、プログラム、ブレンド、深度、ポリゴンオフセット、ユニットごとのテクスチャを（面の状態に加えて）`CacheEstadoGL` に記録して変化したときだけ GL を呼び、インスタンスの VBO、全画面の VAO、カラーの非同期コピーを管理する。

| 関数 | 説明 |
|---|---|
| `bool init() override` | 記録済みの状態を無効化し、`GLFuncs::init` で OpenGL の関数をロードし、成功した場合はフレームバッファの関数もロードする。主ロードの結果を返す。 |
| `bool available() const override` | `GLFuncs::available()` を返す。 |
| `void shutdown() override` | インスタンスの VBO とフルスクリーンの VAO が存在すれば解放する。 |
| `Handle createMesh(const MeshData & data) override` | 最大 8 つの buffer を持つ VAO を作成する。位置（属性 0、必須）、法線（1）、UV（2）、タンジェントとバイタンジェント（3 と 4）、ボーンの識別子とウェイト（5 と 6）、およびインデックスである。任意の属性は頂点ごとに 1 つずつある場合にのみアップロードする。VAO をハンドルとして返し、データが欠けている場合やアップロードに失敗した場合は `kInvalidHandle` を返す。 |
| `void destroyMesh(Handle mesh) override` | メッシュの VAO と 8 つの buffer を削除し、テーブルから取り除く。無効なハンドルや未知のハンドルは無視する。 |
| `void drawMesh(Handle mesh,unsigned int firstIndex,unsigned int indexCount) override` | メッシュの VAO とインデックス buffer をバインドし、`firstIndex` から始まる `indexCount` 個のインデックスを三角形として描画して、その描画を統計情報に記録する。デバッグビルドでは、アクティブなプログラムがない場合や GL がエラーを報告した場合に警告する。 |
| `bool soportaInstanciado() const override` | `GLFuncs::instanciadoDisponible()` を返す。 |
| `CapacidadesGrafico capacidades() const override` | コンテキストのバージョンを照会して機能を推定する。OpenGL ES では 3.1 以上でコンピュートと間接描画があり、マルチ描画はない。デスクトップでは 4.3 以上でコンピュート、4.0 以上で間接描画があり、`glMultiDrawElements` が読み込まれていればマルチ描画がある。コンテキストがない場合はすべての機能をオフとして返す。 |
| `std::uint64_t iniciarLecturaColor(Handle target,int ancho,int alto) override` | GPU を待たずに、空いている PBO（3 つのうち）にレンダーターゲットの色を読み込み、フェンスを設置してコピー番号を返す。パラメーターが無効な場合、非同期読み込みがない場合、または 3 つのコピーがすべて使用中の場合は 0 を返す。以前の読み込み用フレームバッファを復元する。 |
| `bool tomarLecturaColor(std::vector<std::uint8_t> & rgba,int & ancho,int & alto,std::uint64_t & copia) override` | ブロックせずに完了した最新のコピーを探し、それ以前のものを解放し、その PBO をマップしてピクセルをサイズとコピー番号とともに `rgba` にコピーする。完了したものがない場合やマップに失敗した場合は `false` を返す。 |
| `void drawMeshRangos(Handle mesh,const unsigned int * inicios,const unsigned int * cantidades,unsigned int rangos) override` | メッシュの複数のインデックス範囲を `glMultiDrawElements` の 1 回の呼び出しで描画する。範囲が 1 つだけの場合、その関数が利用できない場合、またはメッシュが存在しない場合は、デフォルト実装に委譲する。 |
| `void drawMeshInstanced(Handle mesh,const float * modelos,unsigned int cantidad,unsigned int firstIndex,unsigned int indexCount) override` | モデル行列をインスタンス用 VBO にアップロードし、除数 1 の属性 7〜10 として設定して、`glDrawElementsInstanced` で範囲の `cantidad` 個のインスタンスを描画する。終了時には VAO をインスタンス属性なしの状態にする。サポート、データ、またはメッシュがない場合は何もしない。 |
| `Handle createLineBatch(const float * vertices,std::size_t vertexCount) override` | `LineBuilder` の形式（属性 0〜4 に始点、終点、辺、進行、色）に従って、単一のインターリーブ VBO を持つ VAO を作成し、VAO をハンドルとして返す。頂点がない場合は `kInvalidHandle` を返す。 |
| `void destroyLineBatch(Handle batch) override` | 線のバッチの VAO と VBO を削除し、テーブルから取り除く。 |
| `void updateLineBatch(Handle batch,const float * vertices,std::size_t vertexCount) override` | ラインバッチの頂点を動的モードの `glBufferData` で再アップロードする。不明な handle や空のデータは無視する。 |
| `void drawLineBatch(Handle batch,unsigned int vertexCount) override` | 線のバッチの `vertexCount` 個の頂点を三角形として描画し、その描画を統計情報に記録する。 |
| `Handle createParticulasBatch(const float * vertices,std::size_t vertexCount) override` | `ParticulasBuilder` の形式（属性 0〜2 に位置、UV、色）に従って、単一のインターリーブ VBO を持つ VAO を作成し、VAO をハンドルとして返す。頂点がない場合は `kInvalidHandle` を返す。 |
| `void destroyParticulasBatch(Handle batch) override` | パーティクルのバッチの VAO と VBO を削除し、テーブルから取り除く。 |
| `void updateParticulasBatch(Handle batch,const float * vertices,std::size_t vertexCount) override` | パーティクルバッチの頂点を動的モードの `glBufferData` で再アップロードする。不明な handle や空のデータは無視する。 |
| `void drawParticulasBatch(Handle batch,unsigned int vertexCount) override` | パーティクルのバッチの `vertexCount` 個の頂点を三角形として描画し、その描画を統計情報に記録する。 |
| `Handle createTexture2D(const Image2D & image) override` | 画像の形式、フィルター、境界のラップ設定で 2D テクスチャを作成し（ニアレストフィルターは境界へのクランプを強制する）、要求されていて利用可能であればミップマップを生成し、そのサイズを記録する（OpenGL ES では `R16` を浮動小数点に変換する）。テクスチャ名をハンドルとして返し、画像が無効な場合は `kInvalidHandle` を返す。 |
| `void destroyTexture2D(Handle texture) override` | 2D テクスチャとそのサイズ記録を削除する。それをバインドしていたユニットは状態キャッシュ上で不明になる。 |
| `void bindTexture2D(Handle texture,int unit) override` | ユニット `unit` を有効にし、2D テクスチャをバインドする（ハンドルが無効な場合はバインドを解除する）。各 GL 呼び出しは、アクティブユニットまたはそのユニットに記録されたテクスチャが変わる場合にのみ行う。 |
| `void updateTexture2D(Handle texture,const Image2D & image) override` | 登録されたサイズとフォーマットが一致する場合は `glTexSubImage2D` でテクスチャ全体を書き換え、そうでなければ `glTexImage2D` でストレージを再割り当てして登録を更新する。無効な handle や画像は無視する。 |
| `Handle createTexture2DArray(const DescArregloTexturas2D & desc) override` | ディスクリプタの寸法、レイヤー数、形式、フィルター、ラップ設定で空の `GL_TEXTURE_2D_ARRAY` を作成し、そのデータを記録する。ディスクリプタが無効な場合、3D の関数が欠けている場合、または GL がエラーを報告した場合は `kInvalidHandle` を返す。 |
| `void destroyTexture2DArray(Handle texture) override` | テクスチャ配列とその記録を削除する。それをバインドしていたユニットは状態キャッシュ上で不明になる。 |
| `void bindTexture2DArray(Handle texture,int unit) override` | ユニット `unit` を有効にし、テクスチャ配列をバインドする（ハンドルが無効な場合はバインドを解除する）。各 GL 呼び出しは、アクティブユニットまたはそのユニットに記録された配列が変わる場合にのみ行う。 |
| `void updateTexture2DArray(Handle texture,int capa,int x,int y,const Image2D & image) override` | `glTexSubImage3D` で配列のレイヤー `capa` の矩形を書き込む。領域やレイヤーが配列外にある場合、フォーマットが一致しない場合、または関数が欠けている場合は何もしない。 |
| `void generateMipmaps2DArray(Handle texture) override` | 配列がミップマップ付きで作成され、その関数が利用可能であれば、配列のミップマップを再生成する。 |
| `void updateTexture2DRegion(Handle texture,int x,int y,const Image2D & image) override` | `glTexSubImage2D` で 2D テクスチャの矩形を書き込む。領域が登録されたテクスチャに収まらない場合やフォーマットが一致しない場合は何もしない。 |
| `Handle createTextureCube(const ImageCube & image) override` | 6 つの面、線形フィルター、境界へのクランプ、任意のミップマップを持つ RGBA8 のキューブマップテクスチャを作成する。寸法が無効な場合や面が欠けている場合は `kInvalidHandle` を返す。 |
| `void destroyTextureCube(Handle texture) override` | キューブマップテクスチャを削除する。それをバインドしていたユニットは状態キャッシュ上で不明になる。 |
| `void bindTextureCube(Handle texture,int unit) override` | ユニット `unit` を有効にし、キューブマップテクスチャをバインドする（ハンドルが無効な場合はバインドを解除する）。各 GL 呼び出しは、アクティブユニットまたはそのユニットに記録されたキューブマップが変わる場合にのみ行う。 |
| `Handle createProgram(const char * vertexSource,const char * fragmentSource) override` | 頂点ステージとフラグメントステージをコンパイルし、プログラムにリンクしてそのハンドルを返す。GL が利用できない場合は `ShaderUnavailableException` を、コンパイルに失敗した場合は `ShaderCompileException` を、リンクに失敗した場合はログ付きで `ShaderLinkException` を送出する。 |
| `void destroyProgram(Handle program) override` | ハンドルが有効ならシェーダープログラムを削除する。使用中として記録されたプログラムだった場合は不明になる。 |
| `void useProgram(Handle program) override` | 使用中として記録されたプログラムでない場合にのみ `glUseProgram` でプログラムを有効にする。 |
| `int uniformLocation(Handle program,const char * name) override` | プログラム内の uniform のロケーションを返す。handle が無効な場合や関数が欠けている場合は -1 を返す。 |
| `void setUniformMat4(int location,const glm::mat4 & value) override` | uniform に 4x4 行列をアップロードする。負のロケーションは無視する。 |
| `void setUniformMat4Array(int location,const glm::mat4 * values,int count) override` | 連続する `count` 個の 4x4 行列を uniform にアップロードする。負のロケーション、null ポインタ、正でない個数は無視する。 |
| `void setUniformMat3(int location,const glm::mat3 & value) override` | uniform に 3x3 行列をアップロードする。負のロケーションは無視する。 |
| `void setUniformVec2(int location,float x,float y) override` | uniform に `vec2` をアップロードする。負のロケーションは無視する。 |
| `void setUniformVec3(int location,const glm::vec3 & value) override` | uniform に `vec3` をアップロードする。負のロケーションは無視する。 |
| `void setUniformVec4(int location,const float * value) override` | uniform に `vec4` をアップロードする。負のロケーションや null ポインタは無視する。 |
| `void setUniformFloat(int location,float value) override` | uniform に浮動小数点数をアップロードする。負のロケーションは無視する。 |
| `void setUniformInt(int location,int value) override` | uniform に整数をアップロードする。負のロケーションは無視する。 |
| `Handle createRenderTarget(int width,int height) override` | RGBA8 のカラーテクスチャと shader から読み取り可能な 24 ビットの深度テクスチャを持つフレームバッファを作成し、FBO をハンドルとして返す。寸法が無効な場合やフレームバッファの関数がない場合は `kInvalidHandle` を返す。不完全な場合は `std::cerr` に報告する。 |
| `void destroyRenderTarget(Handle target) override` | レンダーターゲットをテーブルから取り除き、そのフレームバッファとカラーおよび深度のテクスチャを削除する。 |
| `void bindRenderTarget(Handle target) override` | レンダーターゲットのフレームバッファをバインドし、そのカラーアタッチメント 0 を描画と読み取りのバッファとして設定する。未知のハンドルは無視する。 |
| `void bindDefaultFramebuffer() override` | デフォルトのフレームバッファ（0）をバインドする。 |
| `Handle renderTargetColorTexture(Handle target) const override` | render target のカラーテクスチャの handle を返す。存在しない場合は `kInvalidHandle` を返す。 |
| `Handle renderTargetDepthTexture(Handle target) const override` | render target の深度テクスチャの handle を返す。存在しない場合は `kInvalidHandle` を返す。 |
| `void * imguiTextureId(Handle texture) const override` | テクスチャ名をポインターに変換して `ImTextureID` として使えるように返す。ハンドルが無効な場合は `nullptr` を返す。 |
| `Handle createDepthTarget(int size) override` | 比較モード（`sampler2DShadow` 用）、線形フィルター、白い境界色を持つ正方形の深度テクスチャを付けた、カラーなしのフレームバッファを作成し、FBO をハンドルとして返す。サイズが無効な場合、フレームバッファの関数が欠けている場合、または不完全な場合は `kInvalidHandle` を返す。 |
| `Handle createDepthTargetCubo(int size) override` | カラーなしのフレームバッファと、比較モードなしで面ごとに 24 ビットの深度キューブマップテクスチャを作成し、+X 面をアタッチして、FBO をハンドルとして返す。サイズが無効な場合、フレームバッファの関数が欠けている場合、または不完全な場合は `kInvalidHandle` を返す。 |
| `void bindDepthTargetCuboFace(Handle fbo,int cara) override` | 深度キューブマップのフレームバッファをバインドし、そのテクスチャの面 `cara` をアタッチし、ビューポートをマップの辺の長さに合わせる。 |
| `void destroyDepthTarget(Handle target) override` | 2D であれキューブマップであれ、深度ターゲットのフレームバッファとテクスチャを削除し、そのテーブルから取り除く。 |
| `void bindDepthTarget(Handle target) override` | 2D 深度ターゲットのフレームバッファをバインドし、ビューポートをその辺の長さに合わせる。未知のハンドルは無視する。 |
| `Handle depthTargetTexture(Handle target) const override` | 2D またはキューブマップのターゲットの深度テクスチャのハンドルを返す。存在しない場合は `kInvalidHandle` を返す。 |
| `bool soportaCopiaProfundidad() const override` | framebuffer の関数がロードされており、`glBlitFramebuffer` が存在するかを示す。 |
| `bool copyDepthTarget(Handle origen,Handle destino,int cara=-1) override` | `glBlitFramebuffer` で同じサイズの 2 つのターゲット間の深度をコピーする。`cara` が負であれば 2D、そうでなければ 2 つのキューブマップの指定した面であり、コピー先をそのビューポートとともにバインドしたままにする。いずれかのターゲットが存在しない場合、サイズが異なる場合、面が無効な場合、または関数が欠けている場合は `false` を返す。 |
| `void setViewport(int x,int y,int width,int height) override` | `glViewport` で viewport を設定する。正でない幅や高さは無視する。 |
| `void clearScreen(const float color[3]) override` | `color` が null でなければ、アルファ 1 でクリアカラーを設定し、カラー buffer と深度 buffer をクリアする。 |
| `void clearScreenRgba(const float color[4]) override` | `color` が null でなければ、RGBA のクリアカラーを設定し、カラー buffer と深度 buffer をクリアする。 |
| `void clearDepth() override` | 深度 buffer のみをクリアする。 |
| `void applyBaseState() override` | 記録済みの状態を無効化し、比較 `Less` で深度テストを有効にし、反時計回りを前面とする面カリングをそのキャッシュをリセットして無効にし、デスクトップではマルチサンプルを有効にする。 |
| `void invalidarEstadoCacheado() override` | `CacheEstadoGL` と記録済みの面の状態を無効化する。各状態の次の呼び出しは GL に送られる。 |
| `void setClearColor(const float color[3]) override` | クリア色をアルファ 1 で設定する。`color` が null の場合は黒にする。 |
| `const char * diagnosticoGPU() const override` | レンダラー、GL のバージョン、GLSL のバージョン、コンテキストのプロファイルを含むテキストを、スレッドごとの静的バッファで返す。 |
| `void setBlendEnabled(bool enabled) override` | 現在のモードを適用してブレンドを有効にするか、無効にする。`glEnable`/`glDisable` は記録済みの値が変わる場合にのみ呼ぶ。 |
| `void setDescarteCarasTraseras(bool activo) override` | キャッシュされた値が変わる場合にのみ `GL_CULL_FACE` を有効または無効にする。 |
| `void setFrenteHorario(bool horario) override` | キャッシュされた値が変わる場合にのみ、三角形の表面を時計回り（`GL_CW`）または反時計回り（`GL_CCW`）に設定する。 |
| `void setBlendMode(BlendMode mode) override` | ブレンドモードを保存し、その関数が現在のものでなければ GL に設定する。 |
| `void setDepthTestEnabled(bool enabled) override` | 記録済みの値が変わる場合にのみ `GL_DEPTH_TEST` を有効または無効にする。 |
| `void setDepthMask(bool enabled) override` | 記録済みの値が変わる場合にのみ `glDepthMask` で深度バッファへの書き込みを有効または無効にする。 |
| `void setPolygonOffset(bool enabled,float factor=0.0f,float units=0.0f) override` | 指定された係数と単位で `GL_POLYGON_OFFSET_FILL` を有効にするか、無効にする。有効化と値は記録済みのものと異なる場合にのみ GL に送る。 |
| `bool supportsWireframe() const override` | デスクトップ OpenGL では `true`、OpenGL ES では `false` を返す。 |
| `void setWireframeEnabled(bool enabled) override` | デスクトップでは `glPolygonMode` でポリゴンをラインモードまたは塗りつぶしモードで描画する。OpenGL ES では何もしない。 |
| `bool readWindowPixels(int width,int height,std::vector<unsigned char> & rgba) override` | デフォルトのフレームバッファのバックバッファを、1 バイトアラインメントの RGBA8 で読み取り、その後アラインメントを元に戻す。寸法が無効な場合や GL がエラーを報告した場合は `false` を返す。 |
| `void setDepthFunc(DepthFunc func) override` | `func` に応じて `glDepthFunc` を `GL_LEQUAL` または `GL_LESS` に設定する。 |
| `void drawFullscreenTriangle() override` | 自前の空の VAO（初回使用時に作成）をバインドし、3 つの頂点をビューポートを覆う三角形として描画し、その描画を統計情報に記録する。 |
| `bool fboFuncionesCargadas()` | フレームバッファの関数（OpenGL ES ではミップマップと 3D テクスチャの関数も）を一度だけ読み込み、必須のものが利用可能になったかどうかを返す。 |
| `void aplicarBlend()` | 現在のブレンドモードの関数がすでに設定されていれば何もしない。そうでなければ GL の関数に変換する：加算（`SRC_ALPHA`、`ONE`）またはアルファ（`SRC_ALPHA`、`ONE_MINUS_SRC_ALPHA`）。利用可能な場合は描画先のアルファを保持するため `glBlendFuncSeparate` を使う。 |
| `void enlazarEnActiva(CacheEstadoGL::ObjetivoTextura objetivo,unsigned int nombre)` | 記録済みと異なる場合、`glBindTexture` でアクティブユニットのターゲットにテクスチャをバインドする。ユニットごとのバインドと、テクスチャ、レンダーターゲット、深度マップ、配列の作成とアップロードが使う。 |
| `void enlazarEnUnidad(CacheEstadoGL::ObjetivoTextura objetivo,Handle textura,int unidad)` | ユニットがアクティブでなければ有効にし、キャッシュを通してそこにテクスチャ（ハンドルが無効なら 0）をバインドする。`glActiveTexture` がない場合は何もしない。 |
| `void borrarTextura(unsigned int nombre)` | `glDeleteTextures` でテクスチャを削除し、それをバインドしていたユニットをキャッシュ上で不明にする。名前 0 は無視する。 |

#### `struct Rendering::Backend::OpenGL3Backend::GpuMesh`

メッシュの GL リソース。VAO と 8 つの buffer（位置、法線、接線、従接線、UV、インデックス、ボーンの識別子と重み）を持つ。

#### `struct Rendering::Backend::OpenGL3Backend::GpuLineBatch`

ラインバッチの GL リソース。VAO とインターリーブされた VBO を持つ。

#### `struct Rendering::Backend::OpenGL3Backend::GpuParticulasBatch`

パーティクルバッチの GL リソース。VAO とインターリーブされた VBO を持つ。

#### `struct Rendering::Backend::OpenGL3Backend::GpuTarget`

レンダーターゲットの GL リソース。フレームバッファ、深度テクスチャ、カラーテクスチャを持つ。

#### `struct Rendering::Backend::OpenGL3Backend::GpuDepthTarget`

2D シャドウマップの GL リソース。フレームバッファ、深度テクスチャ、ピクセル単位の辺の長さを持つ。

#### `struct Rendering::Backend::OpenGL3Backend::GpuDepthCuboTarget`

キューブマップのシャドウマップの GL リソース。6 面で共有されるフレームバッファ、深度のキューブマップテクスチャ、ピクセル単位の辺の長さを持つ。

#### `struct Rendering::Backend::OpenGL3Backend::InfoTextura2D`

部分的な書き換えと再割り当てのどちらにするかを決めるために使用される、登録された 2D テクスチャのサイズと形式。

#### `struct Rendering::Backend::OpenGL3Backend::InfoArreglo2D`

登録された 2D テクスチャ配列のデータ。幅、高さ、レイヤー数、形式、ミップマップを持つかどうかを持つ。

#### `struct Rendering::Backend::OpenGL3Backend::LecturaColor`

実行中のカラーの非同期コピー。PBO、fence、読み取ったサイズ、確保した容量、順序番号を持つ。

### [`Rendering/Backend/OpenGL3BackendArreglos.cpp`](../../FunshiEngineGL/src/Rendering/Backend/OpenGL3BackendArreglos.cpp)

#### `struct Rendering::Backend::(無名)::FormatoArregloGL`

テクスチャ配列用の GL の内部形式、形式、ピクセル型。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `FormatoArregloGL formatoArregloGL(TextureFormat formato)` | `TextureFormat` に応じた配列の GL 形式 `GL_R8`、`GL_R16` または `GL_RGBA8` を返す。 |
| `bool funcionesArreglo()` | 必要であれば `glTexImage3D` と `glTexSubImage3D` を読み込み、両方が利用可能かどうかを返す。 |

### [`Rendering/Backend/OpenGL3BackendDetalle.h`](../../FunshiEngineGL/src/Rendering/Backend/OpenGL3BackendDetalle.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `template<typename T> void cargar(const char * nombre,T & destino)` | ポインタ `destino` が null の場合、OpenGL ES では `eglGetProcAddress`、デスクトップでは `glfwGetProcAddress` で名前から関数を解決する。 |
| `void drenarErroresPrevios(const char * contexto)` | 蓄積された GL エラー（最大 16 個）を消費し、最初のものを指定した `contexto` とともに `std::cerr` に報告する。 |
| `bool subirBuffer(GLenum target,GLuint buffer,const float * data,std::size_t count)` | buffer をバインドし、`count` 個の浮動小数点数を静的モードでアップロードする。データがない場合や GL がエラーを報告した場合は `false` を返し、エラーは `std::cerr` に報告する。 |
| `std::string infoLog(GLuint object,void (* getiv)(GLuint,GLenum,GLint *),void (* getInfoLog)(GLuint,GLsizei,GLsizei *,GLchar *))` | 指定した問い合わせ関数を使って shader またはプログラムの情報ログを返す。ログがない場合は空文字列を返す。 |
| `GLuint compilarEtapa(GLenum stage,const char * source)` | 指定したステージの shader を与えられたソースで作成・コンパイルし、その名前を返す。作成できなかった場合は `ShaderUnavailableException` を、コンパイルに失敗した場合はログ付きで `ShaderCompileException` を送出する。 |

### [`Rendering/Backend/OpenGL3BackendTexturas.cpp`](../../FunshiEngineGL/src/Rendering/Backend/OpenGL3BackendTexturas.cpp)

#### `struct Rendering::Backend::(無名)::FormatoGL`

2D テクスチャ用の GL の内部形式、形式、ピクセル型。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `FormatoGL formatoGL(TextureFormat formato)` | `TextureFormat` に応じた 2D テクスチャの GL 形式を返す。`GL_R8`、`GL_RGBA8`、および `R16` に対してはデスクトップでは `GL_R16`、OpenGL ES では `GL_R32F` である。 |
| `std::vector<float> convertirR16AFloat(const void * pixels,int w,int h)` | `w` × `h` の `uint16_t` ピクセルを [0, 1] に正規化した浮動小数点数に変換する。OpenGL ES 向けにのみコンパイルされる。 |

## Rendering/Cielo

OpenGL に依存しない、シーンの背景と空のための CPU 計算。外観プロファイルに応じたグラデーションの空の色とパラメータ、framebuffer のクリア色、エディターの床の放射状フェード、および skybox の cubemap のキャッシュキーを解決する。

### [`Rendering/Cielo/CacheCubemap.h`](../../FunshiEngineGL/src/Rendering/Cielo/CacheCubemap.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline std::string claveDeCaras(const std::string rutas[6],const std::int64_t mtimes[6])` | スカイボックスのキューブマップの識別キーを、面の順序（+X、-X、+Y、-Y、+Z、-Z）に従って各ファイルの長さ、パス、更新日時を連結して構築する。キーが変わった場合、キューブマップを GPU に再アップロードする必要がある。 |

### [`Rendering/Cielo/Cielo.h`](../../FunshiEngineGL/src/Rendering/Cielo/Cielo.h)

#### `struct Cielo::ParametrosCielo`

手続き的な空の解決済みパラメータ。プリセットのモード（0 カスタム、1 晴天の昼、2 夕暮れ、3 星空の夜、4 曇り、5 スタジオ）、上部・下部・地平線の色、太陽の方向と色、遷移の幅を持つ。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline void coloresEfectivos(const Apariencia & ap,float sup[3],float inf[3])` | 外観プロファイルに従い、白黒モードとテーマを解決したうえで、空のグラデーションの上側と下側の色を `sup` と `inf` に書き込む。 |
| `inline void normalizarVec3(float v[3])` | ベクトルをその場で正規化する。長さがほぼゼロの場合は (0, 1, 0) に置き換える。 |
| `inline ParametrosCielo parametrosEfectivos(const Apariencia & ap,float transicionBase=0.35f)` | プロファイルの有効なスカイボックスプリセットの `ParametrosCielo` を返す。グラデーションの色を取り、各プリセット固有の地平線、太陽の方向と色を割り当て（カスタムモードでは地平線は 2 色の平均）、太陽の方向を正規化する。 |

### [`Rendering/Cielo/Difuminado.h`](../../FunshiEngineGL/src/Rendering/Cielo/Difuminado.h)

#### `struct Difuminado`

グリッドと軸ガイドが共有するエディタの床の放射状ぼかしカーブ。`inicio` までは完全な不透明度で、そこから二次的に減衰して `fin` で 0 になり、この位置は描画の限界半径でもある。`subdivisiones` は各線を何区間に分割するかを示す。

| 関数 | 説明 |
|---|---|
| `static Difuminado desdeRadio(float radio,int subdivisiones)` | 指定した半径の `Difuminado` を作成する。有限でない場合はデフォルト値に置き換え、許容範囲に制限し、比率 `kProporcionInicio` で `inicio` を導出し、少なくとも 1 回の分割を強制する。 |
| `float opacidad(float distancia) const` | 指定した距離での [0, 1] の不透明度を返す。`inicio` までは 1、遷移区間では `1 - t²`、`fin` 以降は 0 である。有限でない距離の場合は 1 を返す。 |

### [`Rendering/Cielo/FondoEscena.h`](../../FunshiEngineGL/src/Rendering/Cielo/FondoEscena.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline void color(const Apariencia & apariencia,float out[3])` | 外観プロファイルに従って、3D ビューポートの背景色を `out` に書き込む。 |
| `inline void limpiar(Rendering::Backend::IRenderBackend & backend,const Apariencia & apariencia)` | 外観プロファイルの背景をクリアカラーとして設定し、バックエンドを介してウィンドウのフレームバッファの色と深度をクリアする。 |
| `inline void limpiar(Rendering::Backend::IRenderBackend & backend,const float fondo[3])` | 解決済みの色をクリアカラーとして設定し、バックエンドを介してウィンドウのフレームバッファの色と深度をクリアする。 |

## Rendering/Efectos

エンジンの画面エフェクト（ポストプロセス）。スクリプトが有効にするエフェクトの状態を管理し、カメラまたはゾーンに応じて各フレームで表示されるコンポーネントのエフェクトを解決し、交互に使う 2 つの描画先でシーンの画像に fragment のチェーンを適用する。エディターのエフェクト工房が使う uniform のリフレクション、テンプレート、プレビューも提供する。

### [`Rendering/Efectos/EfectosPantalla.h`](../../FunshiEngineGL/src/Rendering/Efectos/EfectosPantalla.h)

#### `class Rendering::EfectosPantalla`

スクリプトが有効にする画面エフェクトの、GL に依存しないグローバル状態。各エフェクトは 0 から 1 の強度、任意のフェード、4 つのパラメータ、独自の時間を持つ `.frag` または `.glsl` のフラグメントで、有効にした順に適用される。`PasadaEfectos` がフレームごとにこれを読んで描画する。

| 関数 | 説明 |
|---|---|
| `static EfectosPantalla & global()` | エンジンの画面エフェクト状態の唯一のインスタンスを返す。 |
| `bool fijar(const std::string & nombre,float intensidad,float segundos,const std::string & archivo=std::string ())` | エフェクトを `segundos`（0 または有限でない場合は即時）かけて `intensidad`（0..1 に制限）にする。存在しなければ作成し、保留中のパラメータを適用する。オフになった場合は削除する。`archivo` はフラグメントの解決済みパスである。名前が `.frag` または `.glsl` で終わらない場合は `false` を返す。 |
| `float intensidad(const std::string & nombre) const` | エフェクトの現在の強度を返す。有効でない場合は 0 を返す。 |
| `bool fijarParametro(const std::string & nombre,int indice,float valor)` | エフェクトのパラメータ `indice`（0〜3）を設定する。エフェクトがオンでなければ、オンになったときのために値を待機させて保存する。インデックスが範囲外の場合や名前がフラグメントでない場合は `false` を返す。 |
| `float parametro(const std::string & nombre,int indice) const` | 有効なエフェクトのパラメーター `indice` を返す。有効でない場合は待機中として保存された値を返す。値がない場合やインデックスが範囲外の場合は 0 を返す。 |
| `void quitarTodos()` | 保留中のすべてのエフェクトとパラメーターを削除し、グローバル時間と順序カウンターをリセットする。 |
| `void avanzar(float dt)` | グローバルな時間と各エフェクトの時間を `dt` 秒（0.25 秒に制限。正でない値や有限でない値は無視）進め、フェード速度に従って強度を目標に向けて動かし、オフになったエフェクトを削除する。 |
| `float tiempo() const` | 最後の `quitarTodos` 以降に `avanzar` で累積した秒数を返す。 |
| `std::vector<const Efecto * > activos() const` | このフレームで表示されるエフェクト（強度がオフのしきい値より大きく、コンパイル失敗のないもの）へのポインタを、有効にした順に並べて返す。 |
| `bool hayActivos() const` | 少なくとも 1 つのエフェクトが可視の強度を持ち、失敗としてマークされていない場合に `true` を返す。 |
| `void marcarFallo(const std::string & nombre)` | その名前のエフェクトを失敗としてマークし、描画を停止して毎フレーム再試行されないようにする。 |
| `void quitarFallo(const std::string & archivo)` | フラグメントが `archivo` であるすべてのエフェクトから失敗マークを取り除き、再試行されるようにする。 |
| `static bool esArchivo(const std::string & nombre)` | 名前が大文字小文字を区別せずに `.frag` または `.glsl` で終わるかどうかを示す。 |
| `Efecto * buscar(const std::string & nombre)` | その名前のエフェクトへの変更可能なポインタを返す。存在しない場合は `nullptr` を返す。 |
| `const Efecto * buscar(const std::string & nombre) const` | その名前のエフェクトへの const ポインタを返す。存在しない場合は `nullptr` を返す。 |

#### `struct Rendering::EfectosPantalla::Efecto`

有効になっている画面エフェクト。スクリプトが付けた名前、フラグメントの絶対パス、現在と目標の強度、フェード速度、4 つのパラメータ、有効になってからの秒数、チェーン内の順序、コンパイル失敗のマークを持つ。

### [`Rendering/Efectos/EfectosPantalla.cpp`](../../FunshiEngineGL/src/Rendering/Efectos/EfectosPantalla.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool terminaEn(const std::string & texto,const char * fin)` | 末尾を小文字で比較し、`texto` が接尾辞 `fin` で終わるかを示す。 |
| `float acotar01(float v)` | 値を範囲 `[0, 1]` に制限する。NaN の場合は 0 を返す。 |

### [`Rendering/Efectos/PasadaEfectos.h`](../../FunshiEngineGL/src/Rendering/Efectos/PasadaEfectos.h)

#### `class Rendering::PasadaEfectos`

ポストプロセスのパス。シーンを専用の `RenderTarget` に描画し、2 つの中間画像を交互に使いながら、まずコンポーネントのエフェクトのフラグメント、次にスクリプトから有効にされたエフェクトのフラグメントに通す。最後のステップは実際の出力先に書き込む。フラグメントをディスクから読み込み、変更時に再読み込みし、それぞれのコンパイルエラーを保持する。

| 関数 | 説明 |
|---|---|
| `explicit PasadaEfectos(Backend::IRenderBackend & backend)` | 指定されたグラフィックスバックエンド上に、shader マネージャもテクスチャマネージャも作成済みのターゲットもない状態でパスを構築する。 |
| `~PasadaEfectos()` | デフォルトのデストラクター。まだ所有している描画先とテクスチャを解放する。 |
| `void setGestorShaders(GestorShaders * gestor)` | エフェクトの fragment が登録およびコンパイルされる shader マネージャー（非所有ポインタ）を割り当てる。 |
| `void setTextureManager(TextureManager * texturas)` | テクスチャ型パラメータのロードに使うテクスチャマネージャー（非所有ポインタ）を割り当てる。 |
| `void revisarArchivos(EfectosPantalla & estado)` | 最大で 500 ms ごとに、読み込み済みの各 fragment の更新日時と存在を確認する。変わっていれば再読み込みし、`estado` 内でその fragment を使うエフェクトの障害マークを外す。 |
| `static bool hayQueDibujar(const EfectosPantalla & estado,const std::vector<EfectoResuelto> & componentes)` | 解決済みのコンポーネントエフェクト、またはスクリプトから有効化されたアクティブなエフェクトがある場合に `true` を返す。 |
| `bool preparar(int ancho,int alto)` | 深度付きのシーン画像を作成またはリサイズし、描画先としてバインドして、ビューポートを設定する。サイズが無効な場合、shader マネージャーがない場合、バックエンドが利用できない場合、またはカラーテクスチャを作成できなかった場合は `false` を返す。 |
| `void aplicar(EfectosPantalla & estado,const std::vector<EfectoResuelto> & componentes,RenderTarget * destino,int ancho,int alto)` | コンポーネントのエフェクトと `estado` のアクティブなエフェクトでチェーンを組み立て（コンパイルできないものは失敗としてマーク）、全画面の三角形と、エンジンの uniform（`uEscena`、`uResolucion`、`uTiempo`、`uIntensidad`、`uTiempoEfecto`、`uParametros`）および名前付き uniform で各ステップを描画する。最後のステップは `destino` またはウィンドウに書き込む。エフェクトがない場合は `efecto_paso` でシーンをコピーする。深度とブレンドを無効にし、後で復元する。 |
| `std::string errorDe(const std::string & archivo) const` | そのパスのフラグメントの読み込みまたはコンパイルにおける最後の失敗のメッセージを返す。コンパイルできた場合や試行していない場合は空文字列を返す。 |
| `void destruir()` | シーン画像、中間画像、パラメータテクスチャを解放し、読み込まれたフラグメントのプログラムを shader マネージャーに忘れさせる。グラフィックスコンテキストが有効な状態で呼び出す必要がある。 |
| `RenderTarget * imagenEscena() const` | `preparar` の後にシーンが描画された `RenderTarget` を返す。まだ存在しない場合は `nullptr` を返す。 |
| `Archivo * archivo(const std::string & ruta)` | そのパスのフラグメントのレコードを返す。存在しない場合は、プログラム `efecto_archivo:<ruta>` で作成して読み込む。shader マネージャがない場合、またはパスが空の場合は `nullptr` を返す。 |
| `TextureGL * textura(const std::string & ruta)` | テクスチャ型パラメータの GPU テクスチャを返す。初回はテクスチャマネージャーからロードし、マネージャーのバージョンが変わった場合はキャッシュを空にする。パスが空の場合、マネージャーがない場合、またはロードに失敗した場合（失敗は記憶される）は `nullptr` を返す。 |
| `bool cargar(Archivo & archivo)` | フラグメントの日時と存在を更新し、以前のプログラムを忘れ、ファイルを読めればエフェクトの頂点 shader とともに shader マネージャに登録する。ファイルが存在しない場合は `false` を返し、エラーを保存する。 |

#### `struct Rendering::PasadaEfectos::Archivo`

パスが把握しているエフェクトのフラグメント。ディスク上のパス、shader マネージャに登録されたプログラム名、更新日時、存在するかどうか、コンパイルに失敗したかどうか、エラーメッセージを持つ。

### [`Rendering/Efectos/PasadaEfectos.cpp`](../../FunshiEngineGL/src/Rendering/Efectos/PasadaEfectos.cpp)

#### `struct Rendering::PasadaEfectos::Paso`

描画準備ができたエフェクトチェーンのステップ。shader プログラム、強度、エフェクトの時間、4 つのパラメータへのポインタ、およびコンポーネントのエフェクトの場合は名前付き uniform のリストを持つ。

### [`Rendering/Efectos/PlantillaEfecto.h`](../../FunshiEngineGL/src/Rendering/Efectos/PlantillaEfecto.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string plantillaEfecto()` | 新しいエフェクトの GLSL コードを返す。`efecto_comun` をインクルードし、色の uniform `uTinte` とビネットの uniform を宣言して、`uIntensidad` に応じて元の画像と処理後の画像を混合する。 |
| `std::string nombreArchivoEfecto(const std::string & nombre)` | 名前を有効なエフェクトのファイル名に変換する。空白を削り、拡張子 `.frag` または `.glsl` を取り除き、英字、数字、`_`、`-` のみを残し（空白は `_` になる）、`.frag` を追加する。意味のある文字が残らない場合は空文字列を返す。 |
| `std::vector<std::uint8_t> patronPruebaEfecto(int ancho,int alto)` | `ancho` × `alto` のテスト画像の RGBA ピクセルを生成する。水平方向のグラデーションに 32 ピクセルのチェッカー模様と、赤、緑、青の 3 つの円を重ねたものである。 |

### [`Rendering/Efectos/PlantillaEfecto.cpp`](../../FunshiEngineGL/src/Rendering/Efectos/PlantillaEfecto.cpp)

#### `struct Rendering::patronPruebaEfecto::Circulo`

テストパターンの円を記述する `patronPruebaEfecto` のローカル構造体。正規化座標での中心と半径、RGB カラーを持つ。

### [`Rendering/Efectos/ReflexionUniforms.h`](../../FunshiEngineGL/src/Rendering/Efectos/ReflexionUniforms.h)

#### `struct Rendering::UniformEfecto`

ソースコードから読み取ったエフェクトのフラグメント固有の uniform。名前と `ParametroEfecto` の型（float、vec2、vec3、vec4、カラー、テクスチャ）を持つ。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::vector<UniformEfecto> reflejarUniforms(const std::string & fuente)` | コメントを無視しながら GLSL ソースを 1 行ずつ解析し、1 つずつ宣言された `float`、`vec2`、`vec3`、`vec4`、`sampler2D` の uniform を、重複なしで、エンジンが設定するものを除いて返す。コメントに `color` を含む `vec4` は色としてマークする。 |
| `bool sincronizarParametros(const std::vector<UniformEfecto> & uniforms,std::vector<funshi::escena::ParametroEfecto> & parametros)` | `parametros` を `uniforms` の順に作り直す。名前と型が一致するものは値を保持し、新しいものは 0（色は白）で初期化する。リストが変わった場合は `true` を返す。 |

### [`Rendering/Efectos/ReflexionUniforms.cpp`](../../FunshiEngineGL/src/Rendering/Efectos/ReflexionUniforms.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool esIdentificador(const std::string & s)` | 文字列が有効な GLSL の識別子であるかどうかを示す。空でなく、英字または `_` で始まり、英字、数字、`_` のみを含むことが条件である。 |

### [`Rendering/Efectos/ResolucionEfectos.h`](../../FunshiEngineGL/src/Rendering/Efectos/ResolucionEfectos.h)

#### `struct Rendering::FuenteEfecto`

コンポーネントのエフェクトの解決におけるエントリ。`EfectoPantalla` コンポーネントのデータ、オブジェクトのワールド行列、読み取りと更新が行われるゲーム状態（重み、重みが初期化済みかどうか、表示時間）へのポインタを持つ。

#### `struct Rendering::EfectoResuelto`

そのフレームで描画されるコンポーネントのエフェクト。フラグメントのパス、最終的な強度、表示時間、名前付き uniform へのポインタ、順序、優先度を持つ。

#### `struct Rendering::VistaEfectos`

エフェクトを解決するためのビューのデータ。カメラの位置、描画するカメラオブジェクトの名前、エディタのビュー（プレビュー付きのエフェクトのみを表示する）かどうか、時間デルタを持つ。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `float distanciaZona(const funshi::escena::EfectoPantalla & datos,const glm::mat4 & mundo,const glm::vec3 & punto)` | `punto` からエフェクトの領域（`mundo` で変換された `tamano` のボックスまたは球）までのワールド単位の距離を計算する。点が内側にある場合は 0 を、行列が逆行列を持たない場合は `1e30` を返す。 |
| `float pesoObjetivo(const funshi::escena::EfectoPantalla & datos,const glm::mat4 & mundo,const VistaEfectos & vista)` | フェード前の、ビューに対するエフェクトの目標の重み（0 から 1）を返す。ゾーンモードでは内側で 1、外側では `distanciaMezcla` に応じて減少する。カメラモードでは、カメラを指定していないか描画中のカメラを指定している場合に 1 となる。 |
| `std::vector<EfectoResuelto> resolverEfectos(std::vector<FuenteEfecto> & fuentes,const VistaEfectos & vista)` | 各ソースの重みを、フェードイン・フェードアウトの時間と表示時間に応じて目標値へ更新し、表示中のエフェクトのチェーンを返す。shader ごとに 1 つのエフェクト（優先度の最も高いもの、次に強度の最も高いものが勝つ）とし、`orden`、優先度の降順、出現順で並べる。 |

### [`Rendering/Efectos/ResolucionEfectos.cpp`](../../FunshiEngineGL/src/Rendering/Efectos/ResolucionEfectos.cpp)

#### `struct Rendering::resolverEfectos::Candidato`

解決済みのエフェクトとそのソースのインデックスを保持する `resolverEfectos` のローカル構造体で、順序の同点を解消するのに使用される。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `float positivo(float v)` | 値が有限かつ正であればその値を、そうでなければ 0 を返す。 |

### [`Rendering/Efectos/VistaPreviaEfecto.h`](../../FunshiEngineGL/src/Rendering/Efectos/VistaPreviaEfecto.h)

#### `class Rendering::VistaPreviaEfecto`

エフェクト工房のプレビュー。専用の shader マネージャでフラグメントをコンパイルし、専用の `RenderTarget` 上でテストパターンまたはプロジェクトの画像に適用する。そのテクスチャをインターフェースが表示する。

| 関数 | 説明 |
|---|---|
| `explicit VistaPreviaEfecto(Backend::IRenderBackend & backend)` | 指定されたバックエンド上にプレビューを構築し、専用の `GestorShaders` を作成する。 |
| `~VistaPreviaEfecto()` | デフォルトのデストラクター。所有する shader マネージャー、描画先、テクスチャを解放する。 |
| `std::string compilar(const std::string & fuente)` | ソースをエフェクト用の vertex shader とともにプログラム `taller:vista` として登録し、コンパイルする。コンパイルできれば空文字列を、そうでなければエラーメッセージを返す。 |
| `bool compilado() const` | 最後のコンパイルが成功した場合は `true` を返す。 |
| `bool fijarImagen(const std::string & ruta,TextureManager * texturas)` | テクスチャマネージャーから `ruta` を読み込んで GPU にアップロードし、元画像として設定する。パスが空の場合はテストパターンに戻る。読み込みに失敗した場合や、空でないパスでマネージャーがない場合は `false` を返す。 |
| `void * dibujar(int ancho,int alto,const Valores & valores,TextureManager * texturas)` | コンパイル済みのエフェクトを、要求されたサイズのターゲットに元画像の上から描画する。エンジンの uniform と名前付きの uniform を設定し（パラメータテクスチャはパスごとに一度だけ読み込む）、グラフィックスの状態を復元する。ImGui 用のテクスチャ識別子を返し、有効な shader がない場合、サイズが無効な場合、またはターゲットを作成できなかった場合は `nullptr` を返す。 |
| `void destruir()` | 自前のテストパターン、画像、パラメータテクスチャ、ターゲットを解放し、shader マネージャーを無効にして、未コンパイルとしてマークする。グラフィックスコンテキストが有効な状態で呼び出す必要がある。 |
| `void asegurarPatron()` | 元のテクスチャがまだ存在せず、バックエンドが利用可能であれば、256x256 のテストパターンのテクスチャを作成する。 |

#### `struct Rendering::VistaPreviaEfecto::Valores`

プレビューの描画に使う値。強度、時間、4 つのパラメータ、名前付き uniform への任意のポインタを持つ。

## Rendering/Escena

エディターとゲームの 3D および 2D シーンのレンダリング。`SceneRenderer` は各フレーム（空、グリッド、シャドウ、オブジェクト、スプライト、tilemap、地形、パーティクル、3D canvas、マーカー、選択ハイライト、カメラプレビュー）を統括し、frustum、距離、サイズによるカリング、Hi-Z オクルージョン、描画のソートとグループ化、結合された静的バッチ、テクスチャへの描画先のための CPU モジュールに支えられている。

### [`Rendering/Escena/DescarteObjetos.h`](../../FunshiEngineGL/src/Rendering/Escena/DescarteObjetos.h)

#### `struct Rendering::Frustum`

投影×ビューから抽出した、法線が内向きのカメラの 6 つの正規化された平面（左、右、下、上、ニア、ファー）。

| 関数 | 説明 |
|---|---|
| `static Frustum desdeMatriz(const glm::mat4 & proyeccionPorVista)` | 射影 × ビュー行列から視錐台の 6 つの平面を抽出し（Gribb と Hartmann の手法）、それらを正規化する。 |
| `bool cajaVisible(const glm::vec3 & minimo,const glm::vec3 & maximo) const` | 各平面に対して最も内側のコーナーをテストして、ワールド内のボックスがカメラのボリュームに触れているかどうかを示す。保守的であり、コーナー付近の大きなボックスを可視と判定することがある。 |

#### `struct Rendering::ReglasDescarte`

パスのカリング規則。フラスタムによるカリングと距離によるカリングを行うかどうか、最大距離（0 以下は無制限）、画面上の最小ピクセルサイズ（0 は最小なし、透視投影のみ）を持つ。

#### `class Rendering::DescarteObjetos`

GPU にアクセスせずに、ワールド内のボックスに基づいてパスのオブジェクトをカリングする。フラスタムの外にある、最大距離より遠い、最小値より少ないピクセルしか占めない、のいずれかでカリングし、詳細度を選ぶための画面占有率を計算する。

| 関数 | 説明 |
|---|---|
| `DescarteObjetos(const glm::mat4 & vista,const glm::mat4 & proyeccion,int altoPx,const ReglasDescarte & reglas)` | カリング器を構築する。投影×ビューからフラスタムを抽出し、ビューの逆行列からカメラの位置を求め、投影が透視かどうかを判定し、高さ `altoPx` を使ってサイズをピクセルと画面占有率に変換するスケールを求める。 |
| `bool descartar(const glm::vec3 & minimo,const glm::vec3 & maximo,MotivoDescarte & motivo) const` | そのボックスを持つオブジェクトが描画されない場合は `true` を返し、`motivo` に理由を格納する。理由は、視錐台の外、最も近い点までの距離が最大値以上、または投影された直径がピクセル単位の最小値未満である。 |
| `const glm::vec3 & camara() const` | ワールド内のカメラの位置を返す。 |
| `float fraccionPantalla(const glm::vec3 & minimo,const glm::vec3 & maximo) const` | ボックスを包む球の直径が占める画面の高さの割合を返す。正射影では距離に依存しない。 |

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void cajaEnMundo(const glm::mat4 & modelo,const glm::vec3 & minimoLocal,const glm::vec3 & maximoLocal,glm::vec3 & minimo,glm::vec3 & maximo)` | 中心を変換し、行列の絶対値で半分の大きさを拡張して（Arvo の方法）、`modelo` で変換したローカルボックスのワールド軸平行ボックスを計算する。 |
| `float distanciaMasLejana(const glm::vec3 & punto,const glm::vec3 & minimo,const glm::vec3 & maximo)` | `punto` からボックスの最も遠い角までの距離を返す。 |

### [`Rendering/Escena/LoteEstatico.h`](../../FunshiEngineGL/src/Rendering/Escena/LoteEstatico.h)

#### `struct Rendering::PiezaLoteEstatico`

バッチに結合される候補となる、OpenGL に依存しない静的サブメッシュ。呼び出し側の元のインデックス、オブジェクト、メッシュとインデックス範囲、マテリアルとそのシグネチャ、モデル行列、ワールド内の中心、遠方距離、レンダー優先度を持つ。

#### `struct Rendering::ClaveLoteEstatico`

静的バッチのグループ化キー。XZ セル、マテリアルのシグネチャ、レンダー優先度、頂点属性のフラグ、グループ内のパーティション番号を持つ。

| 関数 | 説明 |
|---|---|
| `bool operator ==(const ClaveLoteEstatico & o) const` | 2 つのキーをフィールドごとに比較する。 |

#### `struct Rendering::HashClaveLoteEstatico`

非順序コンテナ向けの `ClaveLoteEstatico` のハッシュファンクタ。

| 関数 | 説明 |
|---|---|
| `std::size_t operator ()(const ClaveLoteEstatico & k) const` | キーのすべてのフィールドの FNV-1a ハッシュを返す。 |

#### `struct Rendering::LoteEstaticoHorneado`

描画準備ができた静的バッチ。ワールド空間で結合されたメッシュ、代表ピースのインデックス、異なるオブジェクトの数、遠方距離（いずれかのピースが定義していない場合は -1）を持つ。

#### `class Rendering::CacheLotesEstaticos`

シーンごとにベイクされた静的バッチのキャッシュ。ピースをセル、マテリアル、優先度、属性でグループ化し、`kMaxVerticesLote` を超えるグループを分割し、フィンガープリントが変わらない限りメッシュを再利用し、メッシュを破棄する際には GPU 上のコピーを解放できるよう呼び出し側に通知する。

| 関数 | 説明 |
|---|---|
| `Resultado construir(const std::vector<PiezaLoteEstatico> & piezas,const std::function<void (std::uint64_t)> & alDescartarMalla=nullptr)` | ピースをグループ化し、各グループを頂点数の上限を守るブロックに分割し、2 つ以上のピースを持つ各ブロックのメッシュを再利用またはベイクし直して、120 フレームを超えて使われていないエントリを追い出す。その際、破棄した各メッシュの id で `alDescartarMalla` を呼び出す。バッチとグループ化されなかったピースを返す。 |
| `void limpiar(const std::function<void (std::uint64_t)> & alDescartarMalla=nullptr)` | `alDescartarMalla` が渡されていれば、格納されている各メッシュの id でそれを呼び出しながらキャッシュを空にする。 |
| `std::size_t cantidadEnCache() const` | キャッシュに保存されたバッチの数を返す。 |
| `std::size_t bytesEnCache() const` | キャッシュ内のバッチのジオメトリを GPU にアップロードされる形のバイト数で返す。位置、法線、UV、2 つ目の UV セット、接線、従接線、インデックスを含む。 |

#### `struct Rendering::CacheLotesEstaticos::Resultado`

`construir` の結果。描画するバッチ、単独で描画されるピースの元のインデックス、再構築されたバッチと再利用されたバッチの数を持つ。

#### `struct Rendering::CacheLotesEstaticos::Entrada`

キャッシュのエントリ。ピースのフィンガープリント、ベイクされたメッシュ、最後に使用されたフレームを持つ。

#### `class Rendering::CacheLotesPorVista`

ビューごとの静的バッチキャッシュ。メインパスと各カメラのプレビューがそれぞれ専用のキャッシュを持つ。ビューごとにカメラでカリングして異なるピースの集合を見るので、キャッシュを分けることで同じセルとマテリアルの 2 つのビューが毎フレームバッチを焼き直すことはない。追加のメモリは生きている各プレビューの焼き込み済みジオメトリである。

| 関数 | 説明 |
|---|---|
| `CacheLotesEstaticos & vista(IdVista id)` | ビューのキャッシュを返し、初回に作成する（`nullptr` はメインパス、プレビューはそのカメラのオブジェクトで識別される）。ビューが追い出されない限り参照は有効である。 |
| `void conservarVistas(const std::vector<IdVista> & vivas,const std::function<void (std::uint64_t)> & alDescartarMalla=nullptr)` | `vivas` に含まれないプレビューのキャッシュを追い出し（カメラが削除された、描画をやめた、エディタのインターフェースがない）、破棄した各メッシュの id で `alDescartarMalla` を呼ぶ。メインパスのキャッシュは追い出さない。 |
| `void limpiar(const std::function<void (std::uint64_t)> & alDescartarMalla=nullptr)` | メインパスを含むすべてのキャッシュを空にし、破棄した各メッシュを通知する。 |
| `std::size_t cantidadVistasPrevias() const` | キャッシュを持つプレビューの数を返す（メインパスは数えない）。 |
| `std::size_t cantidadEnCache() const` | すべてのビューに保存されているバッチの数を返す。 |
| `std::size_t bytesEnCache() const` | すべてのビューでキャッシュされているジオメトリのバイト数を返す。 |

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::shared_ptr<Mesh> hornearLoteEstatico(const std::vector<PiezaLoteEstatico> & piezas,const std::string & nombreSubMalla)` | ピースからワールド空間の結合メッシュを構築する。各ピースの行列で頂点、法線、タンジェントを変換し、行列式が負の場合は三角形の順序を反転し、法線がないピースや無効なインデックスを持つピースは除外して、`nombreSubMalla` でサブメッシュを作成する。 |
| `std::uint64_t huellaPiezasLote(const std::vector<PiezaLoteEstatico> & piezas)` | グループの構成から FNV-1a のフィンガープリントを返す。個数、オブジェクト、メッシュ、インデックスの範囲、マテリアルのシグネチャ、行列（-0 は 0 に正規化）を対象とする。 |

### [`Rendering/Escena/LoteEstatico.cpp`](../../FunshiEngineGL/src/Rendering/Escena/LoteEstatico.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void mezclarBytes(std::uint64_t & h,const void * data,std::size_t len)` | 64 ビット FNV-1a ハッシュ `h` に `len` バイトを混合する。 |
| `template<typename T> void mezclarPod(std::uint64_t & h,const T & v)` | トリビアルな値のバイトを FNV-1a ハッシュ `h` に混合する。 |
| `bool mat3Finita(const glm::mat3 & m)` | 行列の 9 つの要素がすべて有限かどうかを示す。 |
| `std::uint8_t flagsDeMalla(const Mesh * m)` | メッシュの属性フラグを返す。ビット 0 は UV、ビット 1 はタンジェント、ビット 2 は完全な第 2 UV セットである。メッシュが null の場合は 0 を返す。 |
| `int celdaCoord(float v)` | 座標を `kTamCelda`（24 単位）で割って切り捨てたセルインデックスを返す。 |

### [`Rendering/Escena/OclusionHiZ.h`](../../FunshiEngineGL/src/Rendering/Escena/OclusionHiZ.h)

#### `class Rendering::OclusionHiZ`

メインパスの Hi-Z オクルージョン。不透明物の後にシーンの深度を小さな画像に縮小し、GPU にその非同期読み取りを要求する。結果が届くと `PiramideProfundidad` を組み立て、カメラがキャプチャ時と近い状態にある間、遮蔽されたオブジェクトをカリングする。

| 関数 | 説明 |
|---|---|
| `explicit OclusionHiZ(Backend::IRenderBackend & backend)` | 指定されたバックエンド上に、キャプチャもピラミッドもない状態でオクルージョンを構築する。 |
| `~OclusionHiZ()` | デフォルトのデストラクター。縮小した描画先と縮小用 shader を解放する。 |
| `OclusionHiZ(const OclusionHiZ &) = delete` | 削除されたコピーコンストラクタ。`OclusionHiZ` はコピーできない。 |
| `OclusionHiZ & operator =(const OclusionHiZ &) = delete` | 削除されたコピー代入演算子。`OclusionHiZ` はコピーできない。 |
| `void empezarPasada(const glm::mat4 & vista,const glm::mat4 & proyeccion)` | 現在のカメラを保存し、進行中のキャプチャに対応するものであればバックエンドから完了した読み取り結果を回収してピラミッドを再構築し、ピラミッドが有効でカメラがキャプチャ時のものに近い場合にのみカリングを有効にする。 |
| `void capturar(GestorShaders & shaders,RenderTarget & destino,int ancho,int alto)` | shader `hiz_reducir` で描画先の深度を幅最大 256 px の画像に縮小し、その非同期読み取りを開始し、描画先をそのビューポートと深度テストとともに再バインドする。非同期読み取り、読み取り可能な深度、shader のいずれかがない場合、またはすでに 3 つの読み取りが進行中の場合は何もしない。 |
| `bool tapada(const glm::vec3 & minimo,const glm::vec3 & maximo) const` | ピラミッドに基づいてボックスが遮蔽されているかを示す。カリングが有効な間のみ `true` を返す。 |
| `bool activa() const` | 現在のパスでオクルージョンによるカリングがアクティブかどうかを示す。 |
| `void terminarPasada()` | パスの終了時にオクルージョンカリングを無効にする。 |
| `void invalidar()` | 新しいシーンやカメラカットの際などに、ピラミッドと進行中の読み込みを破棄し、カリングを無効にする。 |
| `static bool camaraParecida(const glm::mat4 & vistaA,const glm::mat4 & proyA,const glm::mat4 & vistaB,const glm::mat4 & proyB)` | 2 つのカメラが同じ投影を持ち、位置の差が 1 単位未満で、方向の差が 10 度未満であるかどうかを示す。 |

#### `struct Rendering::OclusionHiZ::Captura`

実行中の深度の読み取り。バックエンドにおけるコピーの識別子と、キャプチャ時のビューと投影を持つ。

### [`Rendering/Escena/OrdenDibujo.h`](../../FunshiEngineGL/src/Rendering/Escena/OrdenDibujo.h)

#### `struct Rendering::ClaveDibujo`

ソートのための可視メッシュのデータ。透明かどうか、カメラからボックスの中心までの距離、最初の領域のマテリアルの識別、同点を解消するための階層内のインデックスを持つ。

#### `struct Rendering::ClaveInstancia`

インスタンシングのための可視メッシュのデータ。グループ化できるかどうか、メッシュ、マテリアルのシグネチャ、行列が鏡像化されているかどうか、詳細度を持つ。

#### `struct Rendering::TramoDibujo`

シーケンス内の連続した描画の区間。開始位置と個数。

#### `struct Rendering::ClaveSprite`

ソート済みのスプライトのうち、1 回のインスタンス描画のスプライトが共有するデータ。テクスチャのパス（単色なら null または空）、最近傍フィルター、UV 領域、色合い。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void ordenarDibujos(std::vector<ClaveDibujo> & claves)` | フレームの描画をソートする。まず不透明なものを距離区間、マテリアル、手前から奥の順に並べ、最後に半透明なものを奥から手前の順に並べ、同順位はインデックスで決める。 |
| `void mezclarFirmaMaterial(std::size_t & firma,const IMaterial & material)` | マテリアルの描画に使われる値を `firma` に混合する。色、光沢、UV のスケールとオフセット、マップと shader のパス、両面描画、透明モード、アルファカットアウトのしきい値である。 |
| `void mezclarFirma(std::size_t & firma,std::size_t valor)` | `hash_combine` 方式のハッシュ混合で `valor` を `firma` に組み合わせる。 |
| `void mezclarFirma(std::size_t & firma,const float * valores,int cantidad)` | `cantidad` 個の各 float のビットを `firma` に組み合わせる。 |
| `std::vector<std::vector<std::size_t>> agruparInstancias(const std::vector<ClaveInstancia> & claves)` | 同じメッシュ、シグネチャ、鏡像化、詳細度を持つ候補メッシュをグループ化する。グループを `claves` 内の位置として、最初のメンバーの順に返す。候補でないものはそれぞれ独自のグループになる。 |
| `std::vector<TramoDibujo> agruparSpritesContiguos(const std::vector<ClaveSprite> & claves)` | スプライトのシーケンスを、テクスチャのパス・フィルター・領域・色合いが同じ連続したスプライトの区間に分ける。並べ替えはしない。区間はシーケンスを順に覆うので、各区間を 1 回の呼び出しで描いても同じものが同じ順序でラスタライズされる。 |
| `std::vector<TramoDibujo> agruparTramosIguales(const std::vector<int> & clases)` | クラスのシーケンスを同じクラスの連続した区間に分ける。並べ替えはしない。地形は各ノードのインデックス範囲で使う。 |

### [`Rendering/Escena/OrdenDibujo.cpp`](../../FunshiEngineGL/src/Rendering/Escena/OrdenDibujo.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `int tramo(float distancia)` | 距離の区間を返す。1 単位までは 0、その後は 2 のべき乗ごとに 1 つずつ増える。 |
| `bool mismaRuta(const char * a,const char * b)` | 2 つのテクスチャのパスが同じかを返す。null と空は同じ（単色）とみなす。 |
| `bool spritesCompatibles(const ClaveSprite & a,const ClaveSprite & b)` | 2 つのスプライトが同じ描画に入れるかを返す。パス、フィルター、領域、色合いが厳密に同じであること。 |

### [`Rendering/Escena/PiramideProfundidad.h`](../../FunshiEngineGL/src/Rendering/Escena/PiramideProfundidad.h)

#### `class Rendering::PiramideProfundidad`

Hi-Z オクルージョン用の CPU 上の深度ピラミッド。半分のサイズのレベルで構成され、各ピクセルはそのブロックの最も遠い深度を保持する。ボックスは、その最も近い点が覆うピクセルの最大値より後ろにある場合に遮蔽されている。

| 関数 | 説明 |
|---|---|
| `void fijar(std::vector<float> nivel0,int ancho,int alto,const glm::mat4 & vistaProyeccion)` | ウィンドウの深度のレベル 0 とそのパスのビュー・射影を取得し、2x2 ブロックを最大値で縮小して 1x1 までのレベルを構築する。寸法がデータと一致しない場合は、ピラミッドを無効のままにする。 |
| `void invalidar()` | すべてのレベルを消去する。ピラミッドは無効な状態になる。 |
| `bool valida() const` | ピラミッドがレベルを持つかどうかを示す。 |
| `const glm::mat4 & vistaProyeccion() const` | 深度を生成したパスのビュー投影行列を返す。 |
| `int ancho() const` | レベル 0 の幅を返す。有効でない場合は 0 を返す。 |
| `int alto() const` | レベル 0 の高さを返す。有効でない場合は 0 を返す。 |
| `bool tapada(const glm::vec3 & minimo,const glm::vec3 & maximo) const` | ボックスの 8 つの角を投影し、最大で 4x4 ピクセルを覆うレベルを選び、その最も近い深度がそれらのピクセルの最大値より大きい場合に `true` を返す。有効でない場合、ボックスがカメラの平面と交差する場合、または画面外にある場合は `false` を返す。 |
| `static void empacar(float profundidad,std::uint8_t rgba[4])` | [0, 1] の深度を、切り上げて 24 ビットの RGB に、アルファを 255 としてエンコードする。 |
| `static float desempacar(const std::uint8_t rgba[4])` | RGB チャンネルに格納された 24 ビットの深度をデコードする。 |
| `float maximoEn(int nivel,int x0,int y0,int x1,int y1) const` | 指定したレベルのピクセル矩形（その範囲に切り詰めたもの）における最大深度を返す。 |

### [`Rendering/Escena/ProyeccionCamara.h`](../../FunshiEngineGL/src/Rendering/Escena/ProyeccionCamara.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline bool esOrtografica(const float p[16])` | 列優先の射影行列が正射影（要素 11 が 0）であるかどうかを示す。 |
| `inline float nearDesdeProyeccion(const float p[16])` | 要素 10 と 14 から計算した透視投影のニアクリップ面までの距離を返す。正投影の場合は 0 を、行列から有限の正の値が得られない場合は 0.01 を返す。 |

### [`Rendering/Escena/RenderTarget.h`](../../FunshiEngineGL/src/Rendering/Escena/RenderTarget.h)

#### `class RenderTarget`

カラーと深度のテクスチャを持つ、バックエンドのテクスチャへのレンダー先（OpenGL では FBO）の RAII ラッパー。カメラのプレビュー、ハイライト、Hi-Z オクルージョンが使用する。使用中のサイズはテクスチャのサイズと同じだが、`resizeReservando` ではテクスチャを大きいまま残し、部分矩形 (0, 0, 幅, 高さ) に描画する。シーンパネルがビューポートの遷移中にこれを使う。

| 関数 | 説明 |
|---|---|
| `void destroy()` | バックエンドにターゲットがあれば破棄し、ハンドルを無効にして、使用中のサイズとテクスチャのサイズを 0 にする。 |
| `void crear(int anchoTexturas,int altoTexturas)` | 現在のターゲットを破棄し、`anchoTexturas` × `altoTexturas` のテクスチャで新しいターゲットを作って、そのカラーと深度のテクスチャを取得する。作成に失敗すると空のままになる。 |
| `explicit RenderTarget(Rendering::Backend::IRenderBackend & backend)` | リソースの作成に使うバックエンドに関連付けられた空の描画先を構築する。 |
| `~RenderTarget()` | デストラクター。バックエンドで描画先を破棄する。 |
| `RenderTarget(const RenderTarget &) = delete` | 削除されたコピーコンストラクタ。`RenderTarget` はコピーできない。 |
| `RenderTarget & operator =(const RenderTarget &) = delete` | 削除されたコピー代入演算子。`RenderTarget` はコピーできない。 |
| `void resize(int w,int h)` | ターゲットのテクスチャを指定したサイズちょうどにし、カラーと深度のテクスチャを取得する。使用中のサイズかテクスチャのサイズが異なれば作り直す。サイズが正でないか、既にそのサイズちょうどなら何もしない。作成に失敗すると空のままになる。 |
| `void resizeReservando(int w,int h,int reservaAncho,int reservaAlto)` | テクスチャが足りる間はターゲットを作り直さずに、使用中のサイズを `w` × `h` にする。足りなければ `max(w, reservaAncho)` × `max(h, reservaAlto)` で作り直す。描画は矩形 (0, 0, `w`, `h`) に行い、表示には `getUvMaxU` と `getUvMaxV` の UV を使う。サイズが正でなければ何もしない。作成に失敗すると空のままになる。 |
| `void bind()` | 描画先が存在すれば、それを描画用のフレームバッファとしてバインドする。 |
| `void unbind()` | ウィンドウのデフォルトの framebuffer を再バインドする。 |
| `Rendering::Backend::Handle getTargetHandle() const` | バックエンドにおける描画先のハンドルを返す。 |
| `Rendering::Backend::Handle getColorTexture() const` | カラーテクスチャのハンドルを返す。 |
| `Rendering::Backend::Handle getDepthTexture() const` | 深度テクスチャのハンドルを返す。バックエンドがそれを公開していない場合は `kInvalidHandle` を返す。 |
| `int getWidth() const` | 使用中の幅をピクセル単位で返す。 |
| `int getHeight() const` | 使用中の高さをピクセル単位で返す。 |
| `int getAllocatedWidth() const` | テクスチャの幅をピクセル単位で返す。`resizeReservando` の場合を除き、使用中の幅と同じ。 |
| `int getAllocatedHeight() const` | テクスチャの高さをピクセル単位で返す。`resizeReservando` の場合を除き、使用中の高さと同じ。 |
| `float getUvMaxU() const` | 使用中の幅が終わる U 座標（使用中の幅÷テクスチャの幅）を返す。テクスチャがなければ 1。 |
| `float getUvMaxV() const` | 使用中の高さが終わる V 座標（使用中の高さ÷テクスチャの高さ）を返す。テクスチャがなければ 1。 |

### [`Rendering/Escena/ResaltadoSeleccion.h`](../../FunshiEngineGL/src/Rendering/Escena/ResaltadoSeleccion.h)

#### `struct ResaltadoSeleccion::Parametros`

選択枠の解決済みパラメータ。色、コアと減衰の幅、遮蔽部分の線の太さ・周期・アルファ、距離 shader が走査するピクセル単位の半径を持つ。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `Parametros resolver(const Apariencia * apariencia,float escalaInterfaz)` | ハイライトのパラメータを返す。プロファイルの実効ハイライト色（null の場合はデフォルト）と、[0.5, 4] に制限したインターフェーススケール（有限でない場合は 1）でスケーリングした幅を返し、半径は [1, 20] に制限する。 |
| `float alfaHalo(float distancia,const Parametros & p)` | 指定されたピクセル距離における枠のアルファを返す。コア内では 1 で、`smoothstep` で減衰して減衰区間の終わりで 0 になる。負または有限でない距離では 0 である。 |
| `float alfaOculto(float distancia,float x,float y,const Parametros & p)` | ピクセル（`x`、`y`）における遮蔽部分の点線のアルファを返す。太さの範囲内で各対角周期の半分では `alfaOculto`、それ以外では 0 である。 |
| `float distanciaVista(float profundidad,float p10,float p14,bool ortografica)` | 射影の要素 10 と 14 を使い、透視投影または正射影において、[0, 1] の z-buffer の深度を正のビュー距離に変換する。分母がゼロの場合は 0 を返す。 |
| `float margen(float distancia)` | フラグメントを可視とみなすための深度マージンを返す。距離の 0.2 % で、最小値は 0.01 である。 |
| `bool esVisible(float distanciaObjeto,float distanciaEscena)` | その距離における深度のマージンを考慮して、オブジェクトのフラグメントがシーン内の可視部分より手前にあるかどうかを示す。 |

### [`Rendering/Escena/ResaltadoSeleccion.cpp`](../../FunshiEngineGL/src/Rendering/Escena/ResaltadoSeleccion.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `float acotar(float v,float minimo,float maximo)` | [`minimo`, `maximo`] に制限した値を返す。 |
| `float smoothstep(float a,float b,float x)` | `a` と `b` の間での `x` の 3 次の滑らかな補間を返す。`b <= a` の場合は `a` でのステップを返す。 |

### [`Rendering/Escena/SceneRenderer.h`](../../FunshiEngineGL/src/Rendering/Escena/SceneRenderer.h)

#### `class SceneRenderer`

`FrameContext` を通じて `GameObject` をデータとしてのみ利用するシーンのレンダーパス。`MeshRenderer` と、グリッド、シャドウ、スプライト、タイルマップ、地形、パーティクル、3D キャンバス、インポスターの各レンダラー、静的バッチのキャッシュ、Hi-Z オクルージョン、画面エフェクト、プレビューとハイライトの描画先を所有し、`IRenderBackend` を通じてのみ GPU にアクセスする。

| 関数 | 説明 |
|---|---|
| `explicit SceneRenderer(Rendering::Backend::IRenderBackend & backend)` | 注入されたバックエンド上にレンダラーを構築する。`MeshRenderer` とエフェクトのパスを作成し、すべての内部レンダラーにバックエンドを割り当てる。 |
| `~SceneRenderer()` | デフォルトのデストラクター。所有するレンダラーと描画先を解放する。 |
| `void setTextureManager(TextureManager * textureManager)` | 共有テクスチャマネージャーを、`MeshRenderer`、スプライト、tilemap、地形、パーティクル、3D canvas の各レンダラー、およびエフェクトパスに注入する。 |
| `void setResolvedorMateriales(IResolutorMateriales * resolvedor)` | メッシュの各領域のマテリアルを決定するリゾルバーを `MeshRenderer` に注入する。 |
| `void setGestorShaders(Rendering::GestorShaders * gestorShaders)` | shader マネージャーを保存し、エフェクトパス、`MeshRenderer`、インポスター、グローバルなラインレンダラー、およびスプライト、tilemap、地形、パーティクル、3D canvas の各レンダラーに配布する。 |
| `Rendering::TerrenoRenderer & getTerrenoRenderer()` | 内部の `TerrenoRenderer` を返す。ブラシツールが、変更された領域のアップロードとブラシのリングの描画に使用する。 |
| `void render(const FrameContext & ctx,GameObject * activeCameraObject,CameraComponent * camara)` | アクティブなカメラからフレームをレンダリングする。シャドウを準備し、プレビューを描画し、ハイライトを収集して画面エフェクトを解決したうえで、メインパスをパネルの描画先またはウィンドウに描画する。エフェクト、ハイライト、またはオクルージョンがある場合は独自の描画先を経由する。コンテキストにパネルのターゲット用の予約があれば、`resizeReservando` で予約し、要求されたサイズの部分矩形に描画する。 |
| `const std::vector<std::unique_ptr<RenderTarget>> & viewportTargets() const` | 直前のフレームで生成されたカメラプレビューの描画先を返す。フレームにエディタのインターフェースがない場合は空になる。 |
| `const std::vector<GameObject * > & viewportObjects() const` | 各プレビューを生成したカメラオブジェクトを、`viewportTargets()` と同じ順序で返す。 |
| `const Rendering::CacheLotesPorVista & lotesEstaticos() const` | メインパスと各プレビューの静的バッチのキャッシュを返す。 |
| `void limpiarCachesEscena()` | 共有の shader やテクスチャは破棄せずに、現在のシーンに紐づく GPU キャッシュ（静的バッチ、インポスター、タイルマップと `MeshRenderer` のメッシュ、パーティクル、Canvas、地形）を解放する。 |
| `void purgarTexturasExpiradas()` | 期限切れの共有テクスチャを解放するよう `MeshRenderer` に要求する。 |
| `void destruir()` | グラフィックスコンテキストがアクティブな状態で、レンダラーのすべての GPU リソースを解放する。バッチ、インポスター、グリッド、エフェクト、スカイボックスのキューブマップと立方体、スプライト、パーティクル、Canvas、タイルマップ、地形、線レンダラーの shader、およびハイライトのターゲットとプログラムである。 |
| `static void colorFondo(const FrameContext & ctx,float out[3])` | フレームのクリアカラーを `out` に書き込む。コンテキストが持っていればその色を、なければ外観プロファイルの実効背景色を使う（プロファイルもない場合は黒）。 |
| `void dibujarViewportsPrevios(const FrameContext & ctx)` | プレビューが有効な各カメラについて、同じオブジェクトであれば前のフレームのものを再利用しながら 400x250 のターゲットにシーンを描画し、ターゲットとオブジェクトのリストを置き換える。バックエンドが利用できない場合は何もしない。エディタのインターフェースがない場合（`hayInterfazEditor` が false）は、プレビューを持つ各カメラをそのオブジェクトに結び付けるが、描画もターゲットの作成も行わず、リストを空にする。 最後に、そのフレームで描画されなかったプレビューの静的バッチのキャッシュを追い出す。 |
| `void dibujarEscena(const FrameContext & ctx,const float view[16],const float projection[16],GameObject * camaraOjo,int viewportAncho,int viewportAlto,bool esPasadaPrincipal)` | 指定したビューと射影でシーンを描画する。線レンダラーと地平線を設定し、空（2D 以外）とグリッドを描画し、フォグとライトを設定して、オブジェクト、地形、タイルマップ、スプライト（該当する場合はメッシュモード）、パーティクル、3D Canvas、およびメインパスでは軸ガイドを描画する。 オブジェクトはビューの静的バッチのキャッシュを使う。メインのものか、プレビューのカメラのもの。 |
| `void prepararLucesFrame(const FrameContext & ctx)` | フレームのライトとグローバルな環境光を `MeshRenderer` に渡す。 |
| `void prepararSombras(const FrameContext & ctx,CameraComponent * camara)` | ライトとその所有者、オブジェクト、地形（2D 以外）、フレームバッファのサイズ、カメラの位置と前方を使って `PasadaSombras` の入力を組み立て、フレームの深度マップを生成するパスを実行する。 |
| `void dibujarGameObjectsConOjo(const FrameContext & ctx,GameObject * camaraOjo,const float view[16],const float projection[16],int anchoPx,int altoPx)` | 設定に従い、`ConfigRendimiento` のカリング規則、クラスターによるカリング、Hi-Z オクルージョン、描画順序、インスタンシング、静的バッチ、インポスターを適用してオブジェクトのメッシュを描画する。その後デバッグマーカーを描画し、最後に深度をクリアしてから、一人称の射影で一人称レイヤーとオーバーレイレイヤーを描画する。 ソート、インスタンス化、バッチのいずれかが有効なとき、見えている各メッシュの各領域のマテリアルを 1 回だけ解決し、ソート、インスタンス化、バッチ、描画に使う。 |
| `void dibujarObjectConOjo(const FrameContext & ctx,GameObject * object,GameObject * camaraOjo,const float view[16],const float projection[16],bool mallas=true,bool marcadores=true)` | アクティブなオブジェクトを処理する。`mallas` が真であれば、そのメッシュを解決し、カリングするか、インポスターへ送るか、そのレイヤーの保留リストに入れるか、選択した詳細度レベルで直接描画する。`marcadores` が真であれば、ライトとカメラのマーカーと表示されているコライダーを描画する。 |
| `bool cajaMalla(const Mesh * malla,const float modelo[16],glm::vec3 & minimo,glm::vec3 & maximo)` | 指定された行列でメッシュのワールドボックスを計算する。ローカルボックスは頂点数とジオメトリのリビジョンに応じてメッシュごとにキャッシュする。メッシュが null の場合、ボーンを持つ場合、または境界を計算できない場合は `false` を返す。 |
| `bool descartarMalla(const FrameContext & ctx,GameObject * object,const glm::vec3 & minimo,const glm::vec3 & maximo)` | そのボックスを持つオブジェクトが視錐台、距離、サイズ、またはオクルージョンによって描画されないかどうかを示し、その理由を統計情報に記録する。選択中のオブジェクトは決してカリングされない。 |
| `void dibujarCanvas3D(const FrameContext & ctx,const float view[16],const float projection[16],GameObject * camaraOjo,int viewportAncho,int viewportAlto,bool esPasadaPrincipal)` | カメラモード（そのカメラからのみ、またはエディターのビューで）とワールドモードの Canvas を、遠いものから近いものの順に描画する。エディターのメインパスでは、選択された Canvas と選択された要素の輪郭を追加する。 |
| `void dibujarParticulas(const FrameContext & ctx,const float view[16],const float projection[16])` | シーンのパーティクルシステムが存在しパーティクルを持つ場合は、そのパーティクルを描画する。 |
| `void dibujarSprites(const FrameContext & ctx,const float view[16],const float projection[16])` | `SpriteRenderer` を持つアクティブなオブジェクトを集め、そのワールド行列の Z で安定ソートし（奥から手前へ）、各スプライトをそのテクスチャ、色調、サイズ、UV 矩形（水平反転がある場合は反転）、フィルターで描画する。 テクスチャ、フィルター、領域、色合いが同じ連続したスプライトの区間（`agruparSpritesContiguos`）ごとに、順序を変えずに `SpriteRenderer::dibujarLote` で描く。 |
| `void dibujarTilemaps(const FrameContext & ctx,const float view[16],const float projection[16])` | `Tilemap` とベイク済みメッシュを持つアクティブなオブジェクトを集め、そのワールド行列の Z で安定ソートして、各メッシュをそのタイルセットの画像で描画する。 |
| `void dibujarTerrenos(const FrameContext & ctx,const float view[16],const float projection[16])` | `TerrenoRenderer` のフレームを開始し、データを持つアクティブな各 `Terreno` コンポーネントを、そのオブジェクトのワールド行列と `MeshRenderer` のライト環境を使って描画する。 |
| `bool recogerResaltado(const FrameContext & ctx)` | 選択されたオブジェクトとそのアクティブな子孫のメッシュ（ポーズがあればそのボーンも含む）、スプライト、タイルマップを収集する。ハイライトするものがある場合は `true` を返し、選択がない場合、デバッグ表示が無効な場合、または shader が失敗した場合は `false` を返す。 |
| `std::vector<Rendering::EfectoResuelto> resolverEfectosComponentes(const FrameContext & ctx,GameObject * camaraObjeto,CameraComponent * camara)` | アクティブなオブジェクトの `EfectoPantalla` コンポーネントをそのワールド行列とともに収集し、描画するカメラに対して解決して、重みとフェードを更新する。解決済みのエフェクトのリストを返し、カメラやエフェクトがない場合は空になる。 |
| `void dibujarResaltado(const FrameContext & ctx,const float view[16],const float projection[16],RenderTarget & destino,int ancho,int alto)` | 3 つの手順で `destino` 上に選択枠を描画する。シーンの深度と比較したマスクへのシルエット（可視部分と隠れた部分）、別パスでのマスクまでの距離、アルファによる枠の合成である。shader を取得できない場合は、ハイライトを失敗としてマークする。 |
| `bool dibujarVentanaConResaltado(const FrameContext & ctx,GameObject * activeCameraObject,CameraComponent * camara)` | メインパスをウィンドウサイズの自前のターゲットに描画し、ハイライトを適用して、shader `copia_pantalla` で結果をウィンドウにコピーする。shader マネージャー、有効なサイズ、コピー用 shader、またはターゲットがない場合は `false` を返す。 |
| `void dibujarMarcadorLuz(GameObject * object,const Apariencia * apariencia)` | オブジェクトの位置に半径 0.5 のワイヤーフレームの正八面体を、プロファイルのライトマーカー色またはデフォルトの黄色で描画する。 |
| `void dibujarMarcadorCamara(const FrameContext & ctx,GameObject * object)` | オブジェクトのカメラの視錐台をワイヤーフレームで描画する（透視投影では錐台、正射影ではボックス）。アスペクト比は描画先または ImGui のものを使い、色はプロファイルのカメラマーカー色またはデフォルトのシアンを使う。 |
| `void dibujarCielo(const FrameContext & ctx,const float view[16],const float projection[16],const float camaraMundo[3])` | 深度を書き込まずにシーンの背景を描画する。最初の表示されている `Skybox` が 6 つの面を持ち描画可能であればそのキューブマップを、そうでなければプロファイルの実効パラメータを使い、全画面三角形でプロシージャルなグラデーションの空を描画する。外観プロファイルがない場合は何もしない。 |
| `bool dibujarSkyboxCubemap(const Skybox * skybox,const float view[16],const float projection[16])` | `Skybox` のキューブマップを、カメラを中心とする立方体に描画する（平行移動を除いたビュー、以下比較の深度テスト、深度書き込みなし）。パスと日時のキーが変わった場合に再読み込みし、そのチェックは最大で毎秒 1 回行う。面が欠けている場合、キューブマップを読み込めなかった場合、または shader やメッシュがない場合は `false` を返す。 |
| `bool cargarCubemap(const std::string rutas[6])` | stb_image で 6 面を RGBA としてデコードし、ミップマップ付きのキューブマップテクスチャを作成する。いずれかの面を読めない場合、正方形でない場合、同じサイズでない場合、またはバックエンドがテクスチャを作成しない場合は、`stderr` に報告して `false` を返す。 |
| `void dibujarGuiaEje(const FrameContext & ctx,const float camaraMundo[3])` | 選択中のオブジェクト上に、アクティブな軸のガイド線を、グローバル座標またはローカル座標で、グリッドのぼかしを伴って地平線まで、グリッドまたは背景とのコントラストに合わせて調整した軸の色で描画する。 |
| `void dibujarGrillaEditor(const FrameContext & ctx,const float camaraMundo[3],const float projection[16])` | グリッドが有効であれば、2D モードでは 2D グリッドを、そうでなければ `Grid` コンポーネントを持つ最初のオブジェクトのグリッドを描画する。 |
| `void dibujarGrilla2D(const FrameContext & ctx,const float camaraMundo[3],const float projection[16])` | 正射影ビューを覆う XY 平面上にグリッドを描画する。密度を抑えるため刻みは 5 倍ずつ大きくなり、5 本ごとに主線を引き、X 軸と Y 軸は色付きで、背景の明度に応じたグレーの色を使う。 |
| `void dibujarGrilla(const FrameContext & ctx,GameObject * object,const float camaraMundo[3])` | オブジェクトの `Grid` コンポーネントの無限グリッドを、そのワールド行列、プロファイルの実効色、現在の半径のぼかしで描画する。グリッドが表示されていない場合やプロファイルがない場合は何もしない。 |
| `static float radioDifuminado(const FrameContext & ctx)` | 外観プロファイルの床のぼかし半径（プロファイルがない場合はデフォルト値）を、`Difuminado::desdeRadio` で制限して返す。 |
| `bool colorReferenciaGuia(const FrameContext & ctx,float out[3]) const` | 軸ガイドのコントラストを測る基準となる色を `out` に書き込む。最初のグリッドが表示されていればその実効色、そうでなければ背景色である。外観プロファイルがない場合、または `out` が null の場合は `false` を返す。 |
| `bool oclusionPedida() const` | パフォーマンス設定でオクルージョンが有効になっており、バックエンドが非同期読み込みをサポートしているかどうかを示す。 |

#### `struct SceneRenderer::FrameContext`

レンダーの 1 フレームのためのシーンのデータで、`render` の間のみ有効である。オブジェクトのリスト、外観プロファイル、`AssetManager`、時間デルタ、選択、ライトとその所有者、フレームバッファのサイズとパネルの任意の描画先、軸ガイド、2D モード、パーティクルシステム、シーンのプロパティ、背景色、ゲームのカメラ、エディタのビューのフラグ、グリッドとメッシュモード、インターフェースのスケール、カメラプレビューを表示するエディタのインターフェースがあるかどうかを持つ。オプションでリストを所有するレジストリを持ち、その場合、地形、タイルマップ、スプライト、3D キャンバスのパスはリスト全体ではなくその型別ビューを走査する。

#### `struct SceneRenderer::MallaPendiente`

後で描画するために蓄積された可視メッシュ。オブジェクト、メッシュ、モデル行列、遠方距離と中心までの距離、ワールド内の中心、詳細度を持つ。

#### `struct SceneRenderer::CajaCacheMalla`

メッシュのキャッシュされたローカルボックスと、計算時の頂点数とジオメトリのリビジョン。

#### `struct SceneRenderer::MallaResaltada`

ハイライトするメッシュ。メッシュ、モデル行列、任意のボーン行列とその数を持つ。

#### `struct SceneRenderer::SpriteResaltado`

モデル行列を伴うハイライトするスプライト。

#### `struct SceneRenderer::TilemapResaltado`

モデル行列とタイルセットのパスを伴うハイライトするタイルマップ。

### [`Rendering/Escena/SceneRenderer.cpp`](../../FunshiEngineGL/src/Rendering/Escena/SceneRenderer.cpp)

#### `struct SceneRenderer::render::PasadaEscena`

グローバル統計でシーンパスを開き、存続中は描画時間を計測し、どの経路で抜けてもパスを閉じる `render` のローカルガード。

| 関数 | 説明 |
|---|---|
| `PasadaEscena()` | `Estadisticas::global()` でシーンパスを開き、描画のストップウォッチを開始する。 |
| `~PasadaEscena()` | グローバル統計のシーンパスを閉じる。ストップウォッチが経過した描画時間を加算する。 |

#### `struct SceneRenderer::render::FinFrameCanvas`

抜けるときに 3D キャンバスのレンダラーの `finFrame()` を呼び出し、そのフレームで描画されなかったキャンバスのバッチを解放する `render` のローカルガード。

| 関数 | 説明 |
|---|---|
| `~FinFrameCanvas()` | 参照している `CanvasRenderer3D` の `finFrame()` を呼び出す。 |

### [`Rendering/Escena/SceneRendererCanvas.cpp`](../../FunshiEngineGL/src/Rendering/Escena/SceneRendererCanvas.cpp)

#### `struct SceneRenderer::dibujarCanvas3D::Visible`

パスで表示されるキャンバス。オブジェクト、描画される平面、その中心から視点までの距離を持つ。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void agregarRect(LineBuilder & builder,const PlanoCanvas & plano,float x,float y,float w,float h,const glm::vec3 & ojo,const float color[4])` | キャンバスの平面上にある指定された矩形の閉じた輪郭を、コーナーを視点側にわずかにずらしてラインビルダーに追加する。 |

### [`Rendering/Escena/SceneRendererDetalle.h`](../../FunshiEngineGL/src/Rendering/Escena/SceneRendererDetalle.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `static std::int64_t mtimeSegundos(const std::string & ruta)` | ファイルの最終更新日時を、ファイルシステムクロックのエポックからのカウントとして返す。存在しない場合や問い合わせできない場合は 0 を返す。 |

### [`Rendering/Escena/SceneRendererObjetos.cpp`](../../FunshiEngineGL/src/Rendering/Escena/SceneRendererObjetos.cpp)

#### `struct SceneRenderer::dibujarSprites::Entrada`

順序付け用の Z とワールド行列を伴う描画するスプライト。

#### `struct SceneRenderer::dibujarTilemaps::Entrada`

ワールド行列、順序付け用の Z、タイルセットのパスを伴う描画するタイルマップ。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool objetoEstaticoElegibleParaLote(GameObject * obj,const Mesh * malla)` | オブジェクトを静的バッチに結合できるかどうかを示す。法線を持つ空でないメッシュで、ボーンも変更されたジオメトリーもなく、三角形数が `kMaxTriangulosPieza` 以下であり、アニメーターがなく、質量を持つ剛体がなく、自身にも祖先にもスクリプトがないことが条件である。 |

### [`Rendering/Escena/SceneRendererResaltado.cpp`](../../FunshiEngineGL/src/Rendering/Escena/SceneRendererResaltado.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool esParteDeLaSeleccion(GameObject * objeto,GameObject * seleccionado)` | 最大 1024 段の親をたどり、オブジェクトが選択中のものであるか、その子孫であるかを示す。 |

## Rendering/Estadisticas

エンジンのフレームごとのパフォーマンスカウンタ。`Estadisticas` は描画呼び出し、三角形、理由別のカリングされたオブジェクト、バッチ、インポスター、クラスタ、シャドウマップ、描画と物理の時間を累積し、各フレームを確定し、viewport のオーバーレイと制御チャネルのコマンド `stats` が読み取る移動平均を保持する。

### [`Rendering/Estadisticas/EstadisticasCuadro.h`](../../FunshiEngineGL/src/Rendering/Estadisticas/EstadisticasCuadro.h)

#### `enum Rendering::MotivoDescarte`

オブジェクトが描画されなかった理由：`Frustum`、`Distancia`、`Tamano` または `Oclusion`。`Cantidad` は理由の数である。

#### `struct Rendering::EstadisticasFisica`

あるフレームにおける物理シミュレーションの状態。アクティブなボディとスリープ中のボディ、ブロードフェーズのペア、サブステップの上限に達したかどうかを持つ。

#### `struct Rendering::EstadisticasCuadro`

1 フレームのカウンタ。シーンと他のビューの描画呼び出しと三角形、描画されたオブジェクトと理由ごとにカリングされたオブジェクト、インスタンス、静的バッチ、インポスター、クラスタ、シャドウパス（描画と再利用）、描画・物理・フレームのミリ秒単位の CPU 時間、物理の状態を持つ。

| 関数 | 説明 |
|---|---|
| `std::uint32_t totalDescartados() const` | すべての理由でカリングされたオブジェクトの合計を返す。 |

#### `class Rendering::Estadisticas`

レンダー統計のグローバルアキュムレータ。メインスレッドから現在のフレームのカウンタを合計し、フレームを閉じるとそれを最後のフレームとして、また平均を計算するための `kVentana`（60）フレームの循環履歴に保存し、グラフィックスコンテキストの機能を保持する。

| 関数 | 説明 |
|---|---|
| `static Estadisticas & global()` | `Estadisticas` の唯一のインスタンスを返す。初回使用時に作成される。 |
| `void cerrarCuadro(float msCuadro)` | 現在のフレームを所要時間 `msCuadro` で締めくくる。最後のフレームとして、また履歴に保存し、合計を増やし、物理の状態を保持した空のフレームを開始する。開いているシーンパスがあればそれも閉じる。 |
| `void registrarDibujo(std::uint64_t triangulos)` | 描画呼び出しを 1 つ、その三角形数とともに数える。シーンパス内ではシーンのカウンタに、それ以外では他のビューのカウンタに加算する。 |
| `void abrirPasadaEscena()` | シーンパスを開く（入れ子可能）。記録された描画はシーンの分としてカウントされる。 |
| `void cerrarPasadaEscena()` | 開いているシーンパスを閉じる。0 未満にはならない。 |
| `bool enPasadaEscena() const` | 開いているシーンパスが少なくとも 1 つあるかどうかを示す。 |
| `void registrarObjetoDibujado(std::uint32_t n=1)` | 描画されたオブジェクト `n` 個を現在のフレームに加算する。 |
| `void registrarDescarte(MotivoDescarte motivo)` | 指定された理由でカリングされたオブジェクトを 1 つ加算する。範囲外の値は無視する。 |
| `void registrarInstancias(std::uint32_t n)` | 描画されたインスタンス `n` 個を現在のフレームに加算する。 |
| `void registrarLoteEstatico(std::uint32_t objetosAgrupados)` | 描画された静的バッチを 1 つ数え、そこにまとめられたオブジェクト数を加算する。 |
| `void registrarImpostores(std::uint32_t dibujados,std::uint32_t horneados=0)` | 現在のフレームで描画およびベイクされたインポスターの数を加算する。 |
| `void registrarClusteres(std::uint32_t dibujados,std::uint32_t descartados)` | 現在のフレームで描画およびカリングされた大規模メッシュのクラスタ数を加算する。 |
| `void registrarMapaSombra()` | 描画された深度パスを 1 つ数える（シャドウマップ 1 枚、または cubemap の 1 面）。 |
| `void registrarMapaSombraReutilizado(std::uint32_t pasadas=1)` | 前フレームのマップを再利用したため描画しなかったシャドウパスの数を加算する。 |
| `void registrarMapaSombraEstaticoReutilizado(std::uint32_t pasadas=1)` | 静的マップをコピーし、動的オブジェクトのみを再描画したシャドウパスの数を加算する。 |
| `void sumarMallasEnSombra(std::uint32_t n)` | シャドウパスで描画されたメッシュ `n` 個を加算する。 |
| `void sumarMsDibujo(float ms)` | 現在のフレームの描画時間に CPU のミリ秒を加算する。 |
| `void sumarMsFisica(float ms)` | 現在のフレームの物理時間に CPU のミリ秒を加算する。 |
| `void fijarFisica(const EstadisticasFisica & f)` | 進行中のフレームの物理の状態を置き換える。 |
| `void fijarCapacidades(const CapacidadesGrafico & c)` | グラフィックスコンテキストの機能を保存する。`reiniciar` はそれを消去しない。 |
| `const CapacidadesGrafico & capacidades() const` | 保存されたグラフィックスコンテキストの機能を返す。 |
| `const EstadisticasCuadro & ultimo() const` | 最後に確定したフレームのカウンタを返す。 |
| `EstadisticasCuadro promedio() const` | 履歴のフレーム（最大 60）の平均を返す。カウンターは最も近い整数に丸め、物理の状態は最後のフレームのものを使う。フレームがない場合はカウンターをゼロにして返す。 |
| `int cuadrosEnPromedio() const` | 現在の平均に含まれるフレーム数を返す。 |
| `std::uint64_t cuadrosTotales() const` | 最後のリセット以降に締めくくられたフレームの総数を返す。 |
| `void reiniciar()` | グラフィックスコンテキストの機能は保持したまま、すべてのカウンタ、履歴、合計を 0 に戻す。 |

#### `class Rendering::CronometroEstadisticas`

スコープのストップウォッチ。構築から破棄までの時間を計測し、`Estadisticas::global()` の描画時間または物理時間に加算する。

| 関数 | 説明 |
|---|---|
| `explicit CronometroEstadisticas(Destino destino)` | 加算先と計測の開始時刻を保存する。 |
| `~CronometroEstadisticas()` | 構築時からの経過ミリ秒を計算し、グローバル統計の描画時間または物理時間に加算する。 |
| `CronometroEstadisticas(const CronometroEstadisticas &) = delete` | 削除されたコピーコンストラクタ。`CronometroEstadisticas` はコピーできない。 |
| `CronometroEstadisticas & operator =(const CronometroEstadisticas &) = delete` | 削除されたコピー代入演算子。`CronometroEstadisticas` はコピーできない。 |

#### `enum Rendering::CronometroEstadisticas::Destino`

計測した時間を加算するカウンタ：`Dibujo` または `Fisica`。

### [`Rendering/Estadisticas/EstadisticasCuadro.cpp`](../../FunshiEngineGL/src/Rendering/Estadisticas/EstadisticasCuadro.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::int64_t ahoraNs()` | 単調クロック（`steady_clock`）の現在時刻をナノ秒単位で返す。 |

## Rendering/Lineas

モダンな OpenGL パイプラインによるエディターの太線描画。各セグメントは 2 つの三角形からなる quad に展開され、そのピクセル幅は shader が解決する。CPU 上のジオメトリビルダー、GPU 上のバッチ、shader を持つラインレンダラー、放射状のフェードを伴う無限グリッド、およびオブジェクトの軸ガイドを含む。

### [`Rendering/Lineas/GrillaRenderer.h`](../../FunshiEngineGL/src/Rendering/Lineas/GrillaRenderer.h)

#### `class GrillaRenderer`

エディタのグリッドのレンダラー。固定間隔（補助線は 1 単位ごと、主線は 5 単位ごと）の無限平面で、カメラを中心とする地平線の円で切り取られ、頂点ごとの放射状ぼかしと色付きの X、Y、Z 軸を持つ。線幅（1、2、3 px）ごとに `LineBuilder` と `LineBatch` を保持し、ローカルカメラ、半径、色が変わったときのみジオメトリを再構築する。

| 関数 | 説明 |
|---|---|
| `explicit GrillaRenderer(Rendering::Backend::IRenderBackend & backend)` | コンストラクタ。注入されたレンダーバックエンドを保存し、それを使って 3 つのラインバッチ（補助線、主線、軸）を作成する。 |
| `~GrillaRenderer()` | デストラクター。`destruir` を呼び出して CPU 上のジオメトリを破棄する。バッチは自身のデストラクターで GPU のリソースを解放する。 |
| `void dibujar(const float model[16],const float colorGrilla[3],const float camaraMundo[3],const Difuminado & dif)` | オブジェクト "Grilla" の `model` 行列でグリッドを描画する。カメラをローカル空間に変換し、ぼかしを制限し、キー（カメラ、半径、分割数、色）が変わった場合にのみジオメトリを再構築して再アップロードし、ブレンドを有効にして幅 1、2、3 px の 3 つのバッチを描画する。いずれかのポインターが欠けている場合やバックエンドが利用できない場合は何もしない。 |
| `void destruir()` | 3 つの幅の CPU 上のジオメトリを空にし、キャッシュキーを無効にして、次の `dibujar` 呼び出しでグリッドが再構築されるようにする。 |
| `void reconstruir(const float color[3],float camX,float camZ,const Difuminado & dif)` | 指定した色、ローカルカメラ、ぼかしに対してジオメトリー全体を再構築する。X と Z の半径内の補助線と主線、平面上の X 軸と Z 軸、およびカメラから原点までの距離に応じたアルファを持つ Y 軸の垂直線分である。 |

### [`Rendering/Lineas/GrillaRenderer.cpp`](../../FunshiEngineGL/src/Rendering/Lineas/GrillaRenderer.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void agregarSegmentoRGBA(LineBuilder & out,const float color[3],float ax,float az,float alphaA,float bx,float bz,float alphaB)` | Y = 0 平面上の (`ax`, `az`) と (`bx`, `bz`) の間のグリッドのセグメントを、指定された色と端点ごとに異なるアルファで `LineBuilder` に追加する。バッチはセグメントに沿ってアルファを補間する。 |
| `void emitirLineaPlano(LineBuilder & out,const float color[3],float fija,float camX,float camZ,bool variaZ,const Difuminado & dif)` | 座標 `fija` に位置する Z 軸に平行な（`variaZ` の場合）または X 軸に平行なグリッドの線を、カメラを中心とする半径 `dif.fin` の円で切り取り、`kSubdivisiones` 個の区間に分割して各頂点のアルファを半径方向の距離に応じて設定して出力する。線が円の外にある場合は何も出力しない。 |
| `void colorEjeConContraste(int eje,const float colorGrilla[3],float out[3])` | `GuiaEje::colorEfectivo` を使い、グリッドの実効色に対するコントラストで調整した、指定した軸の RGB カラー（X 赤、Y 緑、Z 青）を `out` に書き込む。 |

### [`Rendering/Lineas/GuiaEje.h`](../../FunshiEngineGL/src/Rendering/Lineas/GuiaEje.h)

#### `struct GuiaEje::Eje`

軸ガイドの直線。原点（ワールド内のオブジェクトの位置）と単位方向を持つ。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool calcularEje(const float matrizGlobal[16],int eje,bool coordenadasGlobales,Eje * out)` | 列優先のグローバル行列から、軸 `eje` のガイドの直線を `out` に計算する。原点は平行移動で、方向はグローバルモードではワールドの軸、ローカルモードでは正規化した軸の列である。軸が無効な場合、行列に有限でない値がある場合、または列が縮退している場合は、`out` を変更せずに `false` を返す。 |
| `void emitir(LineBuilder & out,const Eje & eje,const float camaraMundo[3],const float color[3],const Difuminado & dif)` | カメラを中心とする地平線の球と地面の平面（Y = −0.5）で解析的に切り取った軸ガイドを、`dif.subdivisiones` 個の区間に分割し、各頂点のアルファをカメラからの 3D 距離に応じて設定して、`out` に追加する。データが無効な場合や、直線が地平線の外または地面の下にある場合は何も出力しない。 |
| `void colorEje(int eje,float rgba[4])` | 軸の不透明なベースカラーを `rgba` に書き込む。X は赤、Y は緑、Z は青、無効な軸は白である。`rgba` が `nullptr` の場合は何もしない。 |
| `void colorEfectivo(int eje,const float referencia[3],float rgba[4])` | `AparienciaUtil::ejeContraste` を使い、色 `referencia` に対するコントラストで調整した軸のベースカラーを `rgba` に書き込む。`referencia` が null の場合はベースカラーのままにし、`rgba` が null の場合は何もしない。 |

### [`Rendering/Lineas/LineBatch.h`](../../FunshiEngineGL/src/Rendering/Lineas/LineBatch.h)

#### `class LineBatch`

`LineBuilder` の GPU 側。バックエンドのラインバッチ（OpenGL 3 では VAO と VBO）への不透明なハンドルとその頂点数を RAII で所有する。グリッド、マーカー、コライダーがフレームごとに再利用し、初回にジオメトリをアップロードし、その後は更新し、パスごとに 1 回の draw call で描画する。

| 関数 | 説明 |
|---|---|
| `void destroy()` | バックエンドにバッチがあれば破棄し、ハンドルを無効にして頂点数を 0 にする。 |
| `explicit LineBatch(Rendering::Backend::IRenderBackend & backend)` | コンストラクタ。リソースの作成と破棄に使うバックエンドを保存する。まだリソースは作成しない。 |
| `~LineBatch()` | デストラクター。バッチの GPU リソースが存在すれば解放する。 |
| `LineBatch(const LineBatch &) = delete` | 削除されたコピーコンストラクタ。`LineBatch` はコピーできない。 |
| `LineBatch & operator =(const LineBatch &) = delete` | 削除されたコピー代入演算子。`LineBatch` はコピーできない。 |
| `LineBatch(LineBatch && other)` | ムーブコンストラクタ。`other` からバックエンド、ハンドル、頂点数を引き継ぎ、`other` をリソースなしの状態にする。 |
| `LineBatch & operator =(LineBatch && other)` | ムーブ代入。自身のリソースを解放し、`other` のバックエンド、ハンドル、頂点数を引き取る。引き取り元はリソースを持たない状態になる。`*this` を返す。 |
| `void upload(const LineBuilder & builder)` | 以前のリソースを先に解放してから、ビルダーの頂点でバックエンドに新しいリソースを作成する。ビルダーが空の場合は何もしない。 |
| `void update(const LineBuilder & builder)` | 既存のリソース上にビルダーのジオメトリを再アップロードする。まだ存在しない場合は `upload` で作成する。ビルダーが空の場合は頂点数を 0 にし、リソースは保持する。 |
| `bool isUploaded() const` | バッチがバックエンドに作成されたリソースを持つかどうかを示す。 |
| `std::size_t getVertexCount() const` | アップロード済みの頂点数を返す。 |
| `void draw() const` | バックエンドを通じてバッチを三角形として描画する。リソースまたは頂点がない場合は何もしない。 |

### [`Rendering/Lineas/LineBuilder.h`](../../FunshiEngineGL/src/Rendering/Lineas/LineBuilder.h)

#### `class LineBuilder`

太線（グリッド、ライトとカメラのマーカー、コライダーのワイヤーフレーム）のジオメトリの CPU 上のビルダー。各セグメントは開始点と終了点、辺、進行量、RGBA カラーを持つ 12 個の float からなる 6 頂点に変換され、shader がそれを quad に展開する。OpenGL にも glm にも依存しないため、ウィンドウなしでテストできる。

| 関数 | 説明 |
|---|---|
| `static std::size_t stride()` | VAO の stride として使う、1 頂点のバイトサイズ（12 個の float）を返す。 |
| `static std::size_t offsetInicio()` | 頂点内での始端点のバイトオフセット（0）を返す。 |
| `static std::size_t offsetFin()` | 頂点内での終端点のバイトオフセット（3 つの float）を返す。 |
| `static std::size_t offsetLado()` | 頂点内での側面属性のバイトオフセット（6 つの float）を返す。 |
| `static std::size_t offsetAvance()` | 頂点内での進行属性のバイトオフセット（7 つの float）を返す。 |
| `static std::size_t offsetColor()` | 頂点内での RGBA 色のバイトオフセット（8 つの float）を返す。 |
| `void limpiar()` | 確保済みの容量を維持したまま蓄積されたジオメトリーを破棄する。 |
| `void agregarSegmento(const float inicio[3],const float fin[3],const float rgba[4])` | 両端に同じ RGBA カラーを持つセグメントを追加する。 |
| `void agregarSegmento(const float inicio[3],const float fin[3],const float rgbaInicio[4],const float rgbaFin[4])` | 各端点に RGBA カラーを持つセグメントを追加する。quad はセグメントに沿って色を補間する。いずれかのポインタが null の場合は呼び出しを無視する。 |
| `void agregarPolilinea(const float * puntos,std::size_t cantidad,bool cerrada,const float rgba[4])` | 連続する `cantidad` 個の XYZ 点からなるポリラインを単一の色で追加し、`cerrada` の場合は最後の点を最初の点に結ぶ。点が 2 つ未満の場合、またはいずれかのポインタが null の場合は何も追加しない。 |
| `void agregarPolilineaVertices(const float * puntosRGBA,std::size_t cantidad,bool cerrada)` | 7 個の float（XYZ と RGBA）の点から頂点ごとの色を持つポリラインを追加し、`cerrada` の場合は閉じる。点が 2 つ未満の場合、またはポインタが null の場合は何も追加しない。 |
| `void agregarAristas(const float * vertices,std::size_t cantidad,const int * aristas,std::size_t pares,const float rgba[4])` | XYZ 頂点のリストに対し、`aristas` のインデックスのペアごとに単一の色でセグメントを追加する。負または範囲外のインデックスは無視する。 |
| `void agregarAristasColoreadas(const float * verticesRGBA,std::size_t cantidad,const int * aristas,std::size_t pares)` | 7 個の float（XYZ と RGBA）の頂点に対し、`aristas` のインデックスのペアごとに、各端点でその頂点の色を持つセグメントを追加する。負または範囲外のインデックスは無視する。 |
| `void agregarCaja(const float centro[3],const float semilado[3],const float rgba[4])` | `centro` と `semilado` で定義される軸平行ボックスのワイヤーフレームの 12 本の辺を単一の色で追加する。いずれかのポインタが null の場合は呼び出しを無視する。 |
| `bool vacio() const` | 累積されたジオメトリがないかどうかを示す。 |
| `std::size_t cantidadVertices() const` | 蓄積された頂点数（float の数を 12 で割ったもの）を返す。 |
| `std::size_t cantidadSegmentos() const` | 蓄積されたセグメントの数（頂点数を 6 で割ったもの）を返す。 |
| `const float * vertices() const` | 頂点の float へのポインタを返す。ジオメトリがない場合は `nullptr` を返す。 |
| `std::size_t bytes() const` | 蓄積された頂点のバイト単位のサイズを返す。 |
| `void agregarQuad(const float a[3],const float b[3],const float rgbaA[4],const float rgbaB[4])` | セグメント `a`–`b` を覆う 2 つの三角形の 6 頂点を、各頂点の辺と進行量、対応する端点の色（進行量 0 で `rgbaA`、進行量 1 で `rgbaB`）とともに追加する。 |
| `void copiarEndpoint(std::size_t base,const float punto[3])` | XYZ 点の 3 成分を、頂点の float 配列の `base` 以降にコピーする。 |

### [`Rendering/Lineas/LineRenderer.h`](../../FunshiEngineGL/src/Rendering/Lineas/LineRenderer.h)

#### `class LineRenderer`

モダンパイプライン（VBO/VAO と shader `linea`）によるエンジンのラインレンダラー。パスの行列、ビューポート、ピクセル単位の幅、フェードの地平線をアップロードし、ブレンディング付きでバッチを描画する。利用側は自身の `LineBuilder` と `LineBatch` を所有する。アクティブなインスタンスには `lineRenderer()` でアクセスする。

| 関数 | 説明 |
|---|---|
| `LineRenderer()` | デフォルトコンストラクタ。 |
| `~LineRenderer()` | デフォルトのデストラクター。 |
| `bool available() const` | ラインの shader が読み込まれ、レンダラーが描画できるかどうかを示す。 |
| `void setGestorShaders(Rendering::GestorShaders * gestorShaders)` | ライン用プログラムの取得元となるエンジンの shader マネージャーを割り当てる。マネージャーがない場合、レンダラーは描画しない。 |
| `void setVista(const float view[16],const float projection[16])` | パスのビュー行列と投影行列を保存し、ビュー行列の逆行列からカメラの位置を計算する。いずれかが null の場合はビューを無効としてマークし、描画しない。 |
| `void setViewport(int width,int height)` | 線幅を NDC に変換するために使う、描画先 framebuffer のピクセルサイズを保存する。正でない値は 0 として保存する。 |
| `void setHorizonteVisual(float inicio,float fin)` | 距離によるフェードの開始距離と終了距離を設定する。値が有限でない場合や `fin` が正でない場合は 0 と 150 を使い、それ以外は `inicio` を [0, `fin`] に切り詰める。 |
| `void dibujar(const LineBatch & batch,const float model[16],float anchoPx)` | アップロード済みのバッチを幅 `anchoPx` で描画する。オブジェクトの行列として `model` を使い、null の場合は単位行列を使う。描画中はブレンドを有効にする。バッチが空の場合や `preparar` が失敗した場合は何もしない。 |
| `void dibujar(LineBuilder & builder,LineBatch & batch,const float model[16],float anchoPx)` | レンダラーを初期化し、そのリソースを再利用してビルダーをバッチにアップロードし、`model` と `anchoPx` で描画する。ビルダーが空の場合や初期化に失敗した場合は何もしない。 |
| `void reset()` | グラフィックスコンテキストの再起動時などに、ライン用 shader を解放する。 |
| `bool inicializar()` | バックエンドの初期化後、初回に shader マネージャーから shader `linea` を取得する。例外はスローしない。失敗した場合は診断にエラーを記録して `false` を返し、shader が利用可能であれば `true` を返す。 |
| `bool preparar(const float model[16],float anchoPx)` | shader をアクティブにし、共通の uniform（行列、ビューポート、幅、ニアクリップ面、カメラ位置、地平線）をアップロードする。shader がない場合、ビューが無効な場合、またはビューポートにサイズがない場合は `false` を返す。 |

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `LineRenderer & lineRenderer()` | エンジンのアクティブな `LineRenderer` を返す。これは唯一の静的インスタンスであり、例えば衝突コンポーネントが GUI からギズモを描画するのに使われる。 |

## Rendering/LuzHorneada

ベイクドライティングのためのメッシュの準備。xatlas でライトマップ用の重なりのない第 2 の UV 座標セットを生成し、元のメッシュのシグネチャを計算し、そのシグネチャで検証されるキャッシュ用バイナリファイルに結果を保存またはロードする。

### [`Rendering/LuzHorneada/UvLightmap.h`](../../FunshiEngineGL/src/Rendering/LuzHorneada/UvLightmap.h)

#### `struct Rendering::OpcionesUv2`

ライトマップ用の 2 組目の UV 座標の生成オプション。ワールド単位あたりのテクセル密度（`texelesPorUnidad`、デフォルトは 16）と島の間の間隔テクセル数（`relleno`、デフォルトは 2）を持つ。

#### `struct Rendering::ResultadoUv2`

メッシュの UV2 を生成または読み込んだ結果。`ok` フラグ、[0, 1] に正規化された `uvs2` を持つ再構築されたメッシュ、推奨されるライトマップのサイズ（`ancho`、`alto`）、元のメッシュの `firma` を持つ。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::uint64_t firmaMalla(const Mesh & malla)` | 頂点、法線、UV、インデックス、各サブメッシュの範囲から、メッシュの 64 ビット FNV-1a 署名を計算する。キャッシュされた UV2 ファイルが現在のメッシュに対応することを検証するために使われる。 |
| `ResultadoUv2 generarUv2(const Mesh & malla,const OpcionesUv2 & opciones={})` | xatlas でメッシュを展開し、正規化された `uvs2`、アトラスのサイズ、元の署名を持つ再インデックスしたコピーを返す。メッシュが空の場合、三角形でない場合、範囲外のインデックスを持つ場合、スキニングを持つ場合、または xatlas が失敗した場合は、`ok = false` の結果を返す。 |
| `bool guardarUv2(const std::string & ruta,const ResultadoUv2 & r)` | ヘッダー "FUV2"、バージョン、シグネチャ、アトラスのサイズ、メッシュのベクターとそのサブメッシュを含むバイナリーファイルを `ruta` に書き込む。`r.ok` が偽の場合や書き込みに失敗した場合は `false` を返す。 |
| `bool cargarUv2(const std::string & ruta,std::uint64_t firmaEsperada,ResultadoUv2 & r)` | `guardarUv2` で保存された UV2 ファイルを読み込み、ヘッダー、バージョン、署名が `firmaEsperada` と一致し、データに整合性がある場合にのみ `r` に格納する。それ以外の場合は `r` を変更せずに `false` を返す。 |

### [`Rendering/LuzHorneada/UvLightmap.cpp`](../../FunshiEngineGL/src/Rendering/LuzHorneada/UvLightmap.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void mezclar(std::uint64_t & h,const void * datos,std::size_t bytes)` | `datos` の `bytes` バイトに 64 ビット FNV-1a ハッシュを適用し、アキュムレーター `h` を更新する。 |
| `template<class T> void mezclarVector(std::uint64_t & h,const std::vector<T> & v)` | ベクターのサイズと、空でなければその要素のバイナリー内容をハッシュ `h` に混合する。 |
| `template<class T> void escribirVector(std::ofstream & out,const std::vector<T> & v)` | ベクターのサイズを 64 ビット整数として、続いてその要素の生の内容をバイナリストリームに書き込む。 |
| `template<class T> bool leerVector(std::ifstream & in,std::vector<T> & v)` | バイナリーストリームから 64 ビットのサイズと、その数の要素を `v` に読み込む。読み込みに失敗した場合やサイズが 2^28 要素を超える場合は `false` を返す。 |

## Rendering/Mallas

レンダーバックエンド上での 3D メッシュの描画。`MeshRenderer` はメッシュを GPU にアップロードし（`MeshGPU`）、マテリアル、テクスチャ、ライト、フォグ、シャドウを適用して、インスタンシング、LOD、クラスタによるカリングで描画する。さらに、マテリアルごとのカスタム shader のキャッシュ、meshoptimizer による LOD とクラスタの生成、および遠くのメッシュを置き換えるアトラスにベイクされたインポスターを含む。

### [`Rendering/Mallas/CacheShadersMaterial.h`](../../FunshiEngineGL/src/Rendering/Mallas/CacheShadersMaterial.h)

#### `class Rendering::CacheShadersMaterial`

マテリアルごとのカスタム GLSL プログラムのキャッシュで、頂点とフラグメントのパスのペアでインデックスされる。プロジェクトのソースを読み込み、`GestorShaders` に登録・コンパイルし、ホットリコンパイルのために最大 500 ms ごとにディスク上の変更を確認し、毎フレーム再試行しないようエラーを記憶する。失敗した場合は標準の shader が使われるよう `nullptr` を返す。

| 関数 | 説明 |
|---|---|
| `void setGestorShaders(GestorShaders * gestor)` | shader マネージャーを割り当てる。変わった場合はキャッシュのエントリを空にする。 |
| `std::shared_ptr<ShaderProgram> obtener(const std::string & rutaVertex,const std::string & rutaFragment)` | パスのペアに対応するプログラムを返す。初回にコンパイルし（空のパスは対応するデフォルトの shader を使う）、ディスク上のファイルが変更された場合は再コンパイルする。マネージャーがない場合、両方のパスが空の場合、またはコンパイルに失敗した場合は `nullptr` を返す。 |
| `std::string ultimoError(const std::string & rutaVertex,const std::string & rutaFragment) const` | パスのペアの最後のエラーメッセージを返す。コンパイルに成功した場合や一度も試行されていない場合は空文字列を返す。 |
| `void limpiar()` | キャッシュが登録したプログラムを shader マネージャーから削除し、エントリーを空にする。 |
| `static std::string claveDe(const std::string & rutaVertex,const std::string & rutaFragment)` | 2 つのパスを改行で区切って構成したキャッシュキーを返す。 |
| `bool archivoCambio(const std::string & ruta,bool & existia,std::filesystem::file_time_type & mtime) const` | `ruta` のファイルが、`existia` と `mtime` に対して出現、消失、または更新日時が変化したかどうかを確認し、それらを更新する。変化があった場合は `true` を返し、パスが空の場合は `false` を返す。 |
| `void compilar(const std::string & rutaVertex,const std::string & rutaFragment,Entrada & entrada)` | 指定したソース（パスが空の場合はデフォルトのもの）を読み込み、マネージャー内のプログラムを置き換えて、コンパイル済みの状態で取得する。マネージャーがない場合、読み込みに失敗した場合、またはコンパイルで例外が送出された場合は、エントリをメッセージ付きで失敗としてマークし、診断情報と `std::cerr` に報告する。 |

#### `struct Rendering::CacheShadersMaterial::Entrada`

キャッシュのエントリ。登録されたプログラム名、各ファイルの更新日時と存在、失敗したかどうか、エラーメッセージ、コンパイル済みプログラムを持つ。

### [`Rendering/Mallas/CacheShadersMaterial.cpp`](../../FunshiEngineGL/src/Rendering/Mallas/CacheShadersMaterial.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::uint64_t hashFnv1a(const std::string & texto)` | テキストの 64 ビット FNV-1a ハッシュを返す。 |
| `bool leerArchivoTexto(const std::string & ruta,std::string & salida)` | `ruta` のファイルをバイナリーで `salida` に読み込む。開けない場合や空の場合は `false` を返す。 |

### [`Rendering/Mallas/Clusteres.h`](../../FunshiEngineGL/src/Rendering/Mallas/Clusteres.h)

#### `struct Rendering::Cluster`

EBO 内で連続したインデックスを持つ最大 124 個の三角形からなる大きなメッシュの断片。モデル空間における境界球と法線のコーン（軸とカットオフ）を持ち、フラスタム外または背面向きの場合にカリングされる。カットオフが 1 の場合、コーンによるカリングはできないことを示す。

#### `struct Rendering::ClusteresMalla`

`Mesh::subMallas` の順で領域ごとにグループ化されたメッシュのクラスタと、EBO 内でメッシュのインデックスを置き換える、クラスタに従って並べ替えられたインデックス。

| 関数 | 説明 |
|---|---|
| `bool vacio() const` | どの領域もクラスタを持たない場合は `true` を返す。 |

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `ClusteresMalla armarClusteres(const Mesh & malla,std::size_t minimoTriangulos=kTriangulosMinimosClusteres)` | meshoptimizer でメッシュの各領域をクラスタに分割し（64 頂点と 124 三角形、`minimoTriangulos` を下げた場合の中規模の領域では 32 と 32）、その境界を計算する。メッシュがボーンを持つ場合、三角形数が最小値未満の場合、またはインデックスが範囲外の場合は空の結果を返す。小さすぎる領域や不完全な領域はクラスタなしのままにする。 |
| `std::vector<RangoIndices> juntarRangos(const std::vector<Cluster> & clusteres,const std::vector<bool> & visibles)` | 可視とマークされたクラスターをインデックスの範囲にまとめ、EBO 内で連続するものを結合する。 |
| `std::vector<RangoIndices> juntarRangosAcotados(const std::vector<Cluster> & clusteres,const std::vector<bool> & visibles,std::size_t maxRangos=kMaxRangosClusteres)` | `juntarRangos` と同じだが、範囲の数が `maxRangos` を超えている間、間隔が最小の隣接する 2 つの範囲を、間のインデックスも含めて結合する。 |
| `bool clusterVisibleEnFrustumConMargen(const float planos[6][4],const float centro[3],float radio,const float camara[3],float margenFrustum,float radioCercano,bool * enZonaCercanaOut=nullptr)` | クラスターの球がカメラから `radioCercano` 未満の距離にある場合、またはサイズと距離に比例したマージンで半径を拡大したうえで視錐台のどの平面の外側にもない場合は `true` を返す。近傍ゾーンに入ったかどうかを `enZonaCercanaOut` に示す。 |
| `bool clusterDeEspaldas(const float centro[3],float radio,const float eje[3],float corte,const float camara[3])` | 透視投影において、クラスターが法線コーンに基づいてカメラと反対方向を向いている場合は `true` を返す。カットオフが 1 以上の場合は決してカリングしない。 |
| `bool clusterDeEspaldasOrto(const float eje[3],float corte,const float direccionVista[3])` | 正射影において、クラスターの法線コーンが視線方向を向いている場合は `true` を返す。カットオフが 1 以上の場合は決してカリングしない。 |

### [`Rendering/Mallas/DibujoModelo.h`](../../FunshiEngineGL/src/Rendering/Mallas/DibujoModelo.h)

#### `struct DibujoModelo`

`Model` を持つオブジェクトの描画を解決した結果。描画するメッシュ（借用で、`AssetManager` またはコンポーネントが保持する）、グローバル `Transform` から導出されたワールド行列、結果が有効かどうかを持つ。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `DibujoModelo resolverDibujoModelo(GameObject * objeto,AssetManager & assets)` | オブジェクトの `Model` コンポーネントのメッシュを取得し、ロードされていない場合はパスで `AssetManager` に要求し、グローバルの `Transform` でワールド行列を計算する。モデル、transform、またはメッシュが欠けている場合は `valido = false` を返す。ロードエラーは診断と `std::cerr` に記録される。 |

### [`Rendering/Mallas/Impostor.h`](../../FunshiEngineGL/src/Rendering/Mallas/Impostor.h)

#### `struct Rendering::AtlasImpostor`

インポスターの正射影ビューのアトラステクスチャ内での配置。ビュー数、列数、行数、セルのサイズ、全体の寸法、セル間のにじみを防ぐための UV の半テクセルのマージンを持つ。

#### `struct Rendering::EncuadreImpostor`

ローカル空間におけるメッシュの正射影フレーミング。有効かどうか、中心、水平の半幅（XZ での半径）、半高、ベイク用カメラの奥行きを持つ。

#### `struct Rendering::CamaraHorneadoImpostor`

Y 軸周りの方位角ビューのベイク用正射影カメラ。ビュー行列と投影行列、カメラへの方向、ラジアン単位の角度を持つ。

#### `struct Rendering::ClaveImpostor`

ベイクされたインポスターのキャッシュキー。メッシュの識別子、頂点数とインデックス数、マテリアルのシグネチャ、解像度、ビュー数を持つ。

| 関数 | 説明 |
|---|---|
| `bool operator ==(const ClaveImpostor & o) const` | 両方のキーのすべてのフィールドが一致する場合に `true` を返す。 |

#### `struct Rendering::HashClaveImpostor`

非順序コンテナ向けの `ClaveImpostor` のハッシュファンクタ。

| 関数 | 説明 |
|---|---|
| `std::size_t operator ()(const ClaveImpostor & k) const` | キーのすべてのフィールドを FNV-1a で組み合わせてハッシュを返す。 |

#### `struct Rendering::MatrizBillboardImpostor`

インスタンス属性 7 から 10 と互換性のある、インポスタービルボードのインスタンスのパックされた行列。ワールドでのサイズにスケールされた右列と上列（最初の列にビューのインデックスを含む）、単位前方ベクトル、ワールド内の中心を持つ。さらにビューのインデックス、ワールド内の中心と半径を含む。

#### `enum Rendering::ModoImpostorRegla`

`debeUsarImpostor` が評価するインポスターモード：`Automatico`、`Siempre` または `Nunca`。

#### `struct Rendering::ContextoDecisionImpostor`

オブジェクトをインポスターとして描画するかどうかを決めるためのデータ。グローバルスイッチ、画面占有率のしきい値、オブジェクトのモード、ボーンを持つかどうか、透明かどうか、ワールドレイヤーの外にあるかどうか、選択されているかどうか、三角形の数、占める画面の割合を持つ。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `AtlasImpostor calcularAtlasImpostor(int resolucionCelda,int vistas)` | セルの解像度（64 から 512 の 2 のべき乗）とビュー数（1、4、8 または 16）を正規化し、グリッド（1x1、2x2、4x2 または 4x4）、寸法、UV マージンを持つアトラスを返す。 |
| `void rectanguloCeldaImpostor(const AtlasImpostor & atlas,int indiceVista,int & x,int & y,int & ancho,int & alto)` | ビュー `indiceVista`（ビュー数を法とする）のセルのピクセル単位の矩形を `x`、`y`、`ancho`、`alto` に書き込む。 |
| `EncuadreImpostor calcularEncuadreImpostor(const glm::vec3 & minLocal,const glm::vec3 & maxLocal)` | 4 % のマージンを付けたローカルボックスからフレーミングを計算する。境界が有限でない場合、反転している場合、またはボックスが縮退している場合は無効なフレーミングを返す。 |
| `EncuadreImpostor calcularEncuadreImpostor(const Mesh & malla)` | メッシュのローカルなバウンディングボックスからフレーミングを計算する。メッシュが空の場合、または境界がない場合は無効なものを返す。 |
| `CamaraHorneadoImpostor calcularCamaraHorneado(const EncuadreImpostor & encuadre,int indiceVista,int totalVistas)` | `totalVistas` 個のうちビュー `indiceVista` の正射影カメラを構築する。対応する方位角で中心の周りに配置して中心の方を向かせ、フレーミングを覆う投影を使用する。 |
| `int elegirVistaImpostor(const glm::vec3 & direccionHaciaCamaraMundo,const glm::vec3 & ejeXMundo,const glm::vec3 & ejeZMundo,int totalVistas)` | カメラへの方向をオブジェクトの X 軸と Z 軸に投影し、最も近い方位ビューのインデックスを返す。ビューが 1 つだけの場合や方向が縮退している場合は 0 を返す。 |
| `MatrizBillboardImpostor calcularBillboardImpostor(const EncuadreImpostor & encuadre,const float modeloMundo[16],const glm::vec3 & camaraMundo,int totalVistas)` | カメラの方を向き、ワールド行列に応じてスケールされた、オブジェクトの Y 軸周りの円筒形ビルボードの行列を構築し、対応するアトラスのビューを選択する。カメラが真上または真下から見ている場合は予備の軸を使用する。 |
| `bool debeUsarImpostor(const ContextoDecisionImpostor & ctx)` | オブジェクトがワールドの外にある場合、ボーンを持つ場合、透明な場合、三角形を持たない場合、またはモードが `Nunca` の場合は `false` を返し、`Siempre` の場合は `true` を返す。自動モードでは、グローバルスイッチが有効であること、選択されていないこと、三角形が 64 個以上であること、画面占有率が有限でしきい値以下であることを要求する。 |
| `Mesh construirQuadImpostor()` | Z = 0 上の [-1, 1] x [-1, 1] にある、UV が 0〜1 で法線が +Z の単位クアッドのメッシュを返す。 |

### [`Rendering/Mallas/Impostor.cpp`](../../FunshiEngineGL/src/Rendering/Mallas/Impostor.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `int normalizarResolucion(int r)` | 解像度を [64, 512] に制限し、最も近い 2 のべき乗に切り下げる。 |
| `int normalizarVistas(int v)` | ビューの数を 16、8、4、または 1 に切り下げる。 |
| `void mezclarHash(std::size_t & h,std::uint64_t v)` | FNV-1a の 1 ステップ（XOR と FNV 素数による乗算）で `v` をハッシュ `h` に混合する。 |
| `glm::vec3 normalizarSeguroVec(const glm::vec3 & v,const glm::vec3 & respaldo)` | 正規化した `v` を返す。長さが有限でないかほぼゼロの場合は `respaldo` を返す。 |

### [`Rendering/Mallas/ImpostorRenderer.h`](../../FunshiEngineGL/src/Rendering/Mallas/ImpostorRenderer.h)

#### `class Rendering::ImpostorRenderer`

3D インポスターの GPU サービス。バックエンド自体を使って各メッシュをそのマテリアルとともに 2 つのアトラス `RenderTarget`（透明背景のアルベドと法線マップ）にベイクし、`ClaveImpostor` ごとに最大 64 個のアトラスをキャッシュして最も使われていないものを追い出し、インスタンスを 2 つの三角形のビルボードとして描画する。コピーが 2 つ以上ある場合はインスタンシングし、`MeshRenderer` のライティング、シャドウ、フォグ、地平線フェードを適用する。

| 関数 | 説明 |
|---|---|
| `explicit ImpostorRenderer(Backend::IRenderBackend & backend)` | 指定されたバックエンド上に、shader、quad、キャッシュなしでサービスを作成する。 |
| `~ImpostorRenderer()` | デフォルトのデストラクター。アトラスのキャッシュ、GPU 上の quad、shader を解放する。 |
| `void setGestorShaders(GestorShaders * gestorShaders)` | shader マネージャーを割り当てる。変わった場合は取得済みの shader と障害フラグを破棄し、再取得できるようにする。 |
| `bool disponible() const` | バックエンドが利用可能で、shader マネージャーがあり、インポスターの shader が失敗していない場合は `true` を返す。 |
| `ResultadoDibujo dibujarLote(const std::vector<InstanciaPendiente> & instancias,const ContextoPasada & ctx,MeshRenderer & meshRenderer,std::vector<std::size_t> * fallidos=nullptr)` | インスタンスをキーでグループ化し、欠けているアトラスをベイクした後でターゲットとビューポートを復元し、各グループをそのアトラス、ライト、フェードとともに、インスタンシングまたは 1 つずつ描画する。GL の深度、ブレンド、面、テクスチャの状態を変更する。描画できなかったインデックスを `fallidos` に追加する。 |
| `void limpiarEscena()` | ベイク済みアトラスのキャッシュを空にする。 |
| `void destruir()` | キャッシュ、GPU 上のクアッド、shader を解放し、失敗フラグをリセットする。 |
| `std::size_t cantidadEnCache() const` | キャッシュされたベイク済みアトラスの数を返す。 |
| `bool asegurarRecursos()` | アルベドのベイク、法線のベイク、描画の各 shader を取得し、不足していればインポスターの quad を GPU にアップロードする。shader の取得で例外が送出された場合はそれを記録し、shader を失敗としてマークする。shader と quad の準備ができていれば `true` を返す。 |
| `EntradaCache * hornear(const ClaveImpostor & clave,const InstanciaPendiente & representante,MeshRenderer & meshRenderer,bool wireframeActivo)` | アトラスの 2 つのレンダーターゲットを作成し、ワイヤーフレームモードを一時的に無効にして、各セルに正投影カメラで代表のメッシュを描画する（まずアルベド、次に法線）。キャッシュが満杯の場合は最も古いエントリーを追い出し、新しいものを保存する。メッシュに法線がない、フレーミングやターゲットが無効、または描画に失敗した場合は `nullptr` を返す。 |
| `void desalojarMasAntiguo()` | 最終使用が最も古いエントリをキャッシュから削除する。 |

#### `struct Rendering::ImpostorRenderer::InstanciaPendiente`

バッチ内でインポスターとして描画するオブジェクト。`GameObject`、そのメッシュ、マテリアルのシグネチャ、モデル行列、ボックスの遠方距離（不明な場合は -1）を持つ。

#### `struct Rendering::ImpostorRenderer::ContextoPasada`

インポスターを描画するためのパスのデータ。ビュー行列と投影行列、カメラの位置、ベイク後に復元するレンダーターゲットとビューポート、インスタンシングを許可するかどうか、ワイヤーフレームモードが有効かどうか、アトラスの解像度とビュー数を持つ。

#### `struct Rendering::ImpostorRenderer::ResultadoDibujo`

インポスターのバッチのカウンタ。描画されたインスタンス数とベイクされたアトラス数を持つ。

#### `struct Rendering::ImpostorRenderer::EntradaCache`

キャッシュされたベイク済みアトラス。フレーミング、アトラスの配置、アルベドと法線のレンダーターゲット、マテリアルのライティングプロパティ（環境、鏡面、光沢）、最後に使用されたフレーム番号を持つ。

### [`Rendering/Mallas/ImpostorRenderer.cpp`](../../FunshiEngineGL/src/Rendering/Mallas/ImpostorRenderer.cpp)

#### `struct Rendering::(無名)::PausaPasadaEscena`

フレームの統計がシーンパスをカウントしている場合、構築時にそれを閉じ破棄時に再び開く RAII ガード。インポスターの画面外ベイクがシーンの描画としてカウントされないようにする。

| 関数 | 説明 |
|---|---|
| `PausaPasadaEscena()` | グローバル統計のシーンパスが開いていればそれを閉じ、再び開く必要があることを記憶する。 |
| `~PausaPasadaEscena()` | オブジェクトの構築時に閉じられていた場合、グローバル統計のシーンパスを再び開く。 |

#### `struct Rendering::ImpostorRenderer::dibujarLote::Grupo`

`dibujarLote` のローカルグループ。`ClaveImpostor` と、それを共有するインスタンスのインデックスを安定した順序で持つ。

### [`Rendering/Mallas/MeshGPU.h`](../../FunshiEngineGL/src/Rendering/Mallas/MeshGPU.h)

#### `class MeshGPU`

グラフィックス API に依存しない、GPU 上のメッシュの表現。位置、法線、UV、接線、従接線、ボーンの buffer を持つ `IRenderBackend` の不透明なハンドルを RAII で所有し、アップロードされたインデックス数と、そのうち元のメッシュに属するもの（残りは詳細度のもの）の数を持つ。`MeshRenderer` がメッシュごとにキャッシュする。

| 関数 | 説明 |
|---|---|
| `void destroy()` | バックエンドにメッシュリソースがあれば破棄し、インデックスのカウンターを 0 にする。 |
| `explicit MeshGPU(Rendering::Backend::IRenderBackend & backend)` | 指定されたバックエンドに関連付けられた、GPU リソースを持たないオブジェクトを作成する。 |
| `~MeshGPU()` | バックエンドでメッシュのリソースを破棄する。 |
| `MeshGPU(const MeshGPU &) = delete` | 削除されたコピーコンストラクタ。`MeshGPU` はコピーできない。 |
| `MeshGPU & operator =(const MeshGPU &) = delete` | 削除されたコピー代入演算子。`MeshGPU` はコピーできない。 |
| `MeshGPU(MeshGPU && other)` | ムーブコンストラクタ。`other` からバックエンド、ハンドル、カウンタを引き継ぎ、移動元をリソースなしの状態にする。 |
| `MeshGPU & operator =(MeshGPU && other)` | ムーブ代入。自身のリソースを破棄し、`other` のリソースを引き取って、引き取り元をリソースのない状態にする。 |
| `void upload(const float * vertices,std::size_t vertexCount,const float * normals,std::size_t normalCount,const float * uvs,std::size_t uvCount,const float * tangents,std::size_t tangentCount,const float * bitangents,std::size_t bitangentCount,const unsigned int * indices,std::size_t indexCount,const float * boneIds=nullptr,std::size_t boneIdCount=0,const float * boneWeights=nullptr,std::size_t boneWeightCount=0)` | 以前のリソースを破棄し、頂点、法線、UV、タンジェント、バイタンジェント、インデックス、ボーンの識別子とウェイトのデータでバックエンドに buffer を作成する。インデックスや頂点がない場合は何もしない。`fijarIndicesBase` を呼び出すまで、すべてのインデックスはベースのままになる。 |
| `bool isUploaded() const` | バックエンドにメッシュのリソースが作成されている場合に `true` を返す。 |
| `void fijarIndicesBase(std::size_t cantidad)` | アップロード済みのインデックスのうちいくつが元のメッシュに属するかを、総数に制限して示す。残りは詳細度レベルに対応する。 |
| `unsigned int getIndexCount() const` | アップロードされたインデックスの総数を返す。 |
| `void draw() const` | 元のメッシュのインデックスを描画する。リソースまたはインデックスがない場合は何もしない。 |
| `void draw(unsigned int firstIndex,unsigned int indexCount) const` | 指定したインデックス範囲を描画する。範囲が空の場合やアップロード済みのインデックスを超える場合は無視する。 |
| `void drawRangos(const unsigned int * inicios,const unsigned int * cantidades,unsigned int rangos) const` | バックエンドの 1 回の呼び出しで複数のインデックス範囲を描画する。いずれかがアップロード済みのインデックスを超える場合は何も描画しない。 |
| `void drawInstanciado(const float * modelos,unsigned int cantidad) const` | `modelos` の各ワールド行列（それぞれ 16 個の `float`）ごとに 1 回ずつ、元のメッシュを単一のインスタンス描画呼び出しで描画する。 |
| `void drawInstanciado(const float * modelos,unsigned int cantidad,unsigned int firstIndex,unsigned int indexCount) const` | `modelos` の各行列について、指定したインデックス範囲をインスタンス描画する。範囲が空の場合やアップロード済みのインデックスを超える場合は無視する。 |

### [`Rendering/Mallas/MeshRenderer.h`](../../FunshiEngineGL/src/Rendering/Mallas/MeshRenderer.h)

#### `class MeshRenderer`

shader を使うグラフィックスバックエンド上のメッシュレンダラー。メッシュの識別ごとに `MeshGPU`（パフォーマンス設定に応じた詳細度とクラスタ付き）を、画像ごとに GPU 上のテクスチャをキャッシュし、各領域のマテリアルを解決し、ライト、フォグ、地平線、シャドウマップをアップロードし、通常、インスタンス化、マテリアルプレビュー、シャドウ用の深度、シルエット、インポスターのベイクの各メッシュを描画する。マテリアルごとのカスタム shader のキャッシュを使用する。

| 関数 | 説明 |
|---|---|
| `MeshRenderer()` | デフォルトコンストラクタ。バックエンド、shader マネージャ、テクスチャ、リゾルバを持たず、環境光 0.15、地平線 40 から 150、フォグ無効で初期化する。 |
| `~MeshRenderer()` | デフォルトのデストラクター。GPU 上のメッシュとテクスチャ、プログラム、キャッシュを解放する。 |
| `bool available() const` | メッシュの標準プログラムが利用可能な場合に `true` を返す。 |
| `void setBackend(Rendering::Backend::IRenderBackend & backend)` | GPU 上のリソースの作成と破棄に使うバックエンドを割り当てる。バックエンドがない場合は描画しない。 |
| `void setGestorShaders(Rendering::GestorShaders * gestorShaders)` | エンジンの shader マネージャーを割り当て、マテリアルの shader キャッシュに伝播する。 |
| `void avanzarTiempo(float deltaTime)` | `deltaTime` が正かつ有限であれば、`uTime` としてアップロードされる累積クロックに加算する。 |
| `float tiempoAcumulado() const` | レンダラーの累積時間を秒単位で返す。 |
| `void setTextureManager(TextureManager * textureManager)` | 共有画像マネージャーを割り当てる。マネージャーがない場合、マテリアルはテクスチャなしで描画される。 マテリアルごとのキャッシュのテクスチャ世代を更新する。 |
| `void setResolvedorMateriales(IResolutorMateriales * resolvedor)` | 各領域のマテリアルを決定するリゾルバーを割り当てる。リゾルバーがない場合、領域はマテリアルなしで描画される。 |
| `void setLuces(const LightData * luces,int lucesCount,const float * globalAmbient)` | パスのライトとグローバル環境光（`nullptr` の場合は 0.15）を保存し、各ライトの環境光成分を環境光の合計に加算し、プログラムが存在すればライトをアップロードする。 |
| `void setHorizonteVisual(float inicio,float fin)` | 水平線フェードの開始距離と終了距離を割り当てる。その先のピクセルは破棄される。 |
| `float horizonteInicio() const` | 地平線フェードの開始距離を返す。 |
| `float horizonteFin() const` | 地平線フェードの終了距離を返す。 |
| `void setNiebla(bool activa,const float color[3],float inicio,float fin)` | フォグを設定する。有効化、色（`nullptr` でない場合）、開始距離と終了距離を設定する。 |
| `void fijarVistaClusteres(const Rendering::VistaClusteres * vista)` | 大きなメッシュをクラスターでカリングするためにメインパスのカメラビューを割り当て、メインパス外では `nullptr` を割り当てる。ビューは割り当てられている間有効である必要がある。 |
| `bool intentarRenderMesh(GameObject * contexto,const Mesh * mesh,const float modelo[16],const float view[16],const float projection[16],float deltaTime,float distanciaLejana=-1.0f,int nivelDetalle=0,const IMaterial * const * materiales=nullptr)` | 指定したワールド行列と、オブジェクトをコンテキストとして解決した各領域のマテリアルを使い、指定した詳細レベルでオブジェクトのメッシュを描画する。`deltaTime` は使用しない。`contexto` が null の場合やメッシュを描画できない場合は `false` を返す。 `materiales` を渡すと、`resolverMateriales` で解決済みの各領域のマテリアルを使う。 |
| `void resolverMateriales(GameObject * contexto,const Mesh * mesh,std::vector<const IMaterial * > & salida) const` | オブジェクトをコンテキストとして解決した各領域のマテリアルを `salida` に追加する。サブメッシュごとに 1 つ、領域がなければ 1 つだけ。オブジェクトパスはオブジェクトごとに 1 回呼び、そのリストを `materialPrincipal`、`esTransparente`、`firmaMateriales` と描画に渡す。ポインタはパスの間だけ有効である。 |
| `const IMaterial * materialPrincipal(GameObject * contexto,const Mesh * mesh,const IMaterial * const * materiales=nullptr) const` | メッシュの最初の領域のマテリアルを返す。領域がない場合はメッシュ全体のマテリアルを返す。 `materiales` を渡すと、`resolverMateriales` で解決済みの各領域のマテリアルを使う。 |
| `bool esTransparente(GameObject * contexto,const Mesh * mesh,const IMaterial * const * materiales=nullptr) const` | メッシュの空でない領域のいずれかが、`Transparente` モードによって、または切り抜きモードなしで拡散アルファが 1 未満であることによって、透明として描画される場合は `true` を返す。 `materiales` を渡すと、`resolverMateriales` で解決済みの各領域のマテリアルを使う。 |
| `bool puedeInstanciar(const Mesh * mesh) const` | バックエンドがインスタンス描画をサポートし、メッシュが存在し、ボーンを持たず、動的でない場合に `true` を返す。 |
| `bool renderMeshInstanciada(GameObject * contexto,const Mesh * mesh,const float * modelos,unsigned int cantidad,const float view[16],const float projection[16],float distanciaLejana,int nivelDetalle=0,const IMaterial * const * materiales=nullptr)` | `modelos` の `cantidad` 個の行列それぞれについてメッシュを 1 回ずつ描画する。オブジェクト `contexto` のマテリアルを使い、領域ごとに 1 回の呼び出しを行う。インスタンス化できない場合や行列がない場合は `false` を返す。 `materiales` を渡すと、`resolverMateriales` で解決済みの各領域のマテリアルを使う。 |
| `std::size_t firmaMateriales(GameObject * contexto,const Mesh * mesh,const IMaterial * const * materiales=nullptr) const` | 空でない各領域を描画する値（マテリアル、オブジェクトの色、またはデフォルト値）とモデルのレンダー優先度のハッシュを返す。同じ署名を持つオブジェクトはまとめて描画できる。 `materiales` を渡すと、`resolverMateriales` で解決済みの各領域のマテリアルを使う。 |
| `std::size_t firmaMaterialRegion(GameObject * contexto,const std::string & nombreRegion) const` | 単一の領域の描画値とモデルのレンダー優先度のハッシュを返す。 |
| `std::size_t firmaMaterialResuelto(GameObject * contexto,const IMaterial * material) const` | マテリアルが解決済みの領域について `firmaMaterialRegion` と同じシグネチャを返す。 |
| `bool renderMeshConMaterial(const Mesh * mesh,const IMaterial * material,const float modelo[16],const float view[16],const float projection[16])` | コンテキストオブジェクトや領域を使わず、指定された単一のマテリアルでメッシュ全体を描画する。マテリアルのプレビューで使用する。 |
| `bool intentarRenderSombra(const Mesh * mesh,const float modelo[16],const ParametrosProfundidad & pase,int nivelDetalle=0)` | ディレクショナルまたはキューブマップのシャドウ用プログラムで、深度パスにメッシュを描画する。ボーンがあればボーンを使い、ボーンがない場合は指定した詳細レベルを使い、連続する範囲をまとめる。ブレンドを無効にする。プログラムがない場合、行列が有限でない場合、またはメッシュを描画できない場合は `false` を返す。 |
| `bool intentarRenderSombraInstanciada(const Mesh * mesh,const float * modelos,unsigned int cantidad,const ParametrosProfundidad & pase,int nivelDetalle=0)` | 深度パスで、ボーンを持たないメッシュの複数のコピーをインスタンス描画する。ライトの行列を渡し、指定した詳細レベルを使う。インスタンス化できない場合、プログラムがない場合、またはメッシュを描画できない場合は `false` を返す。 |
| `bool intentarRenderSilueta(const Mesh * mesh,const float modelo[16],const glm::mat4 & vistaProyeccion,ShaderProgram & programa,const glm::mat4 * huesos,int cantidadHuesos)` | 指定したシルエット用プログラムでメッシュ全体を描画する。モデルごとにビュー・プロジェクション行列と、必要であればボーンをアップロードする。メッシュを描画できない場合や行列が有限でない場合は `false` を返す。 |
| `bool intentarRenderHornearImpostor(GameObject * contexto,const Mesh * mesh,const float view[16],const float projection[16],ShaderProgram & programa,bool incluirEmision,bool incluirNormalMap)` | インポスターのベイク用プログラムと指定した行列でメッシュを描画する。領域ごとに UV 変換とディフューズテクスチャを設定し、フラグに応じて色、エミッション、法線マップ、およびフェースカリングを設定する。メッシュに法線がない場合や描画できない場合は `false` を返す。 |
| `void propiedadesIluminacionImpostor(GameObject * contexto,const Mesh * mesh,float ambientOut[3],float specularOut[3],float & shininessOut) const` | インポスターを照らすために、主マテリアルの環境光（2 倍にして [0, 1] に制限）、スペキュラー、光沢（[0, 128] に制限）を書き込む。`Color` のみの場合は環境光 0.4 でスペキュラーなし、何もない場合は `Material` のデフォルト値を使う。 |
| `bool lucesPorDibujo() const` | シーンのライト数が `LightSystem::kMaxLights` を超えており、各描画が独自の選択をアップロードする場合に `true` を返す。 |
| `void aplicarLucesPara(ShaderProgram & programa,const float centro[3],float radio,LucesSubidas & subidas) const` | 描画ごとの選択がある場合、指定された球に最も強く届くライトを選び、`subidas` に記録されたものと異なる場合にのみプログラムにアップロードする。描画ごとの選択がない場合は何もしない。 |
| `void setSombras(const Rendering::ProyectorSombra * proyectores,int cantidad)` | パスのシャドウプロジェクターを、有効なテクスチャを持たないものを除いて保存し、プログラムが存在すればそれにアップロードする。 |
| `void aplicarEntorno(ShaderProgram & programa)` | プログラムを有効にして、ライト、シャドウのサンプラーと uniform、フォグをアップロードし、シャドウマップのテクスチャをバインドする。プログラムは使用中のままにする。 |
| `void clearCache()` | GPU 上のすべてのメッシュとテクスチャ、詳細度レベル、クラスター、ローカルボックス、失敗記録を解放し、マテリアルの shader キャッシュを消去する。 マテリアルごとのテクスチャも忘れ、テクスチャ世代を更新する。 |
| `void limpiarMallas()` | GPU 上のテクスチャは維持したまま、GPU 上のメッシュをその詳細レベル、クラスター、ローカルボックスとともに解放する。 マテリアルごとのテクスチャも忘れる。 |
| `void descartarMallaGpu(std::uint64_t idInstancia)` | 識別子 `idInstancia` のメッシュの GPU 上のメッシュと関連データを解放する。 |
| `void purgarTexturasExpiradas()` | 画像が解放された GPU 上のテクスチャを削除し、失敗したパスを破棄して、テクスチャマネージャーのバージョンと同期する。 テクスチャ世代を更新するので、マテリアルごとのテクスチャは解決し直される。 |
| `bool inicializar()` | マネージャーからプログラム `malla` と、任意で深度用のプログラムを取得し、サンプラー、ライト、シャドウを設定する。メインのプログラムが失敗した場合はエラーを記録し、再試行しない。プログラムが利用可能であれば `true` を返す。 |
| `bool renderMesh(GameObject * contexto,const Mesh * mesh,const float modelo[16],const float view[16],const float projection[16],const ProveedorMaterial & proveedor,float distanciaLejana=-1.0f,const float * modelosInstancias=nullptr,unsigned int cantidadInstancias=0,int nivelDetalle=0,const IMaterial * const * materialesRegion=nullptr)` | プロバイダーのマテリアルを使ってメッシュを領域ごとに描画する。標準またはカスタムのプログラムを選び、行列、カメラ、時間、ボーン、ライトをアップロードし、ブレンド、深度、面、ポリゴンオフセットを設定する。状況に応じて LOD、インスタンシング、またはクラスタによるカリングを使う。終了時に GL の状態を復元する。メッシュに法線がない場合やアップロードできない場合は `false` を返す。 `materialesRegion` を渡すと、各領域のマテリアルをプロバイダーではなくそのリストから取る。 |
| `const IMaterial * materialDeRegion(GameObject * contexto,const std::string & nombreRegion) const` | オブジェクトをコンテキストとしてリゾルバーが解決した領域のマテリアルを返す。リゾルバーがない場合は `nullptr` を返す。 |
| `void configurarSamplers(ShaderProgram * programa=nullptr)` | 指定したプログラム（または標準のもの）を有効にし、拡散、鏡面反射、発光、法線、シャドウマップの各サンプラーにテクスチャユニットを割り当てる。 |
| `void aplicarLuces()` | 標準プログラムを有効にしてライトをアップロードし、描画ごとの選択を再アップロードする必要があることをマークする。 |
| `void subirLuces(ShaderProgram & programa) const` | 環境光の合計をアップロードし、すべてのライトが収まる場合はそれぞれの位置にアップロードする。描画ごとの選択を使う場合はライト数を 0 に設定する。 |
| `void subirSlotsLuces(ShaderProgram & programa,const int * indices,int cantidad) const` | 指定されたインデックスのライト（種類、位置、方向、ディフューズ、鏡面反射、減衰、コーンのコサイン。環境光は除く）をプログラムの先頭の位置にアップロードし、各シャドウマップにそのライトの位置または -1 を割り当てる。 プログラムのスロットごとの location テーブルを使い、アップロードのたびに名前を組み立てない。 |
| `bool esferaDibujo(const Mesh * mesh,const float * modelos,unsigned int cantidad,float centro[3],float & radio)` | メッシュのすべてのコピーを各行列に従って包むワールド空間の球を計算する。キャッシュされたローカルボックスを使い、メッシュがボーンを持つ場合は 25 % 拡大する。データが欠けている場合やメッシュが境界を持たない場合は `false` を返す。 |
| `void aplicarMaterial(GameObject * objeto,const IMaterial * material,ShaderProgram * programa=nullptr)` | マテリアルの uniform（色、光沢、UV 変換、テクスチャのアルファの使用、カットアウトのしきい値）をアップロードする。マテリアルがない場合は、淡い環境光で鏡面なしのオブジェクトの `Color`、または `Material` のデフォルト値を使用する。 |
| `void aplicarSombras()` | シャドウマップの uniform を標準プログラムにアップロードし、ライトの選択を再アップロードする必要があることをマークする。 |
| `void enlazarTexturasSombra()` | プログラムとバックエンドがあれば、シャドウマップのテクスチャを予約されたユニットにバインドする。 |
| `const MeshGPU * obtenerGpu(const Mesh * mesh)` | メッシュのキャッシュ済み `MeshGPU` を返すか作成する。設定に従ってクラスターと詳細レベルを構築し（動的メッシュを除く）、ボーンの識別子を変換して、すべての buffer をアップロードする。リビジョンが変わった場合、詳細レベルが有効になった場合、またはクラスターのしきい値が変わった場合は再アップロードする。メッシュまたはバックエンドがない場合は `nullptr` を返す。 |
| `const std::vector<Rendering::Cluster> * clusteresDeRegion(const Mesh * mesh,std::size_t region) const` | クラスタービューが割り当てられ、設定でカリングが有効で、メッシュがクラスターを持つ場合は、その領域のクラスターを返す。そうでなければ `nullptr` を返す。 |
| `void dibujarRecortado(const MeshGPU & gpu,const std::vector<Rendering::Cluster> & clusteres,const GameObject * contexto,const float modelo[16],const IMaterial * material,unsigned int inicio,unsigned int cantidad)` | マージン付きの視錐台、法線コーン（均一スケールかつ背面をカリングする場合）、および近傍ゾーン外での Hi-Z オクルージョンによって、領域のどのクラスターが可視かを判定し、統計情報を記録して、それらの範囲のみを描画する。すべてが可視である場合や範囲が 95 % を覆う場合は、領域全体を描画する。 |
| `void aplicarTexturas(const IMaterial * material,const Mesh * mesh,ShaderProgram * programa=nullptr)` | 4 つのテクスチャスロットそれぞれの使用フラグを、描画ごとに最終値で 1 回だけ送る。マネージャとマテリアルがあり、メッシュが UV を持つ場合は拡散・鏡面・発光のテクスチャを、メッシュが接線を持つ場合は法線マップをバインドし、結果に応じて各使用を有効にする。そうでない場合は無効のままにする。 マテリアルがリビジョンを持つ場合、初回に解決した各スロットの GPU テクスチャをマテリアルごとに保存し、リビジョンとテクスチャ世代が変わらない限り再利用する。その前に、マネージャーのバージョンが変わっていればパージする。 |
| `bool enlazarSlotTextura(const std::string & path,int unit,const char * samplerUniform,ShaderProgram * programa=nullptr)` | マネージャーから `path` の画像を取得し、キャッシュになければ GPU にアップロードして、`unit` にバインドし、サンプラーを割り当てる。読み込みで例外が送出された場合は、再試行しないようにそのパスを失敗として記録する。バインドされた場合は `true` を返す。 テクスチャは `texturaGpu` から得る。 |
| `TextureGL * texturaGpu(const std::string & path)` | `path` の画像の GPU テクスチャを返す。初回にアップロードし、マネージャーのバージョンが変わっていれば先にパージする。読み込みが例外を投げた場合はパスを失敗として記録し、再試行しない。パスが空、マネージャーやバックエンドがない、または読み込みに失敗した場合は `nullptr` を返す。 |

#### `struct MeshRenderer::TexturasMaterial`

マテリアルの 4 つのスロット（ディフューズ、スペキュラー、エミッション、法線）の GPU テクスチャ。初回の描画時に解決され、有効なマテリアルのリビジョンとテクスチャ世代を持つ。マップのキーはマテリアルのアドレスで比較にのみ使う。同じアドレスの新しいマテリアルは別のリビジョンを持つ。

#### `struct MeshRenderer::ParametrosProfundidad`

シャドウマップの深度パスのパラメータ。ライトまたはキューブマップの面の行列、キューブマップかどうか、ライトの位置と到達範囲、任意のボーン行列を持つ。

#### `struct MeshRenderer::LucesSubidas`

シーンのライトが描画あたりの最大数より多い場合に、どのライトをプログラムにアップロードしたかの記録。インデックスと数を持ち、-1 は何もアップロードしなかったことを示す。

#### `struct MeshRenderer::TexturaCache`

GPU 上のキャッシュされたテクスチャと、期限切れを検出できるようにする元の画像への弱参照。

#### `struct MeshRenderer::CajaLocal`

キャッシュされたメッシュのローカルなバウンディングボックスと、計算時の頂点数とジオメトリのリビジョン。描画ごとのライトの選択に使用される。

### [`Rendering/Mallas/MeshRendererDibujo.cpp`](../../FunshiEngineGL/src/Rendering/Mallas/MeshRendererDibujo.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `float alfaDifuso(GameObject * objeto,const IMaterial * material)` | 領域を描画する際の拡散アルファを返す。マテリアルのアルファか、マテリアルがない場合はオブジェクトの `Color` のアルファ、またはデフォルトの `Material` のアルファである。 |
| `bool regionEsTransparente(GameObject * objeto,const IMaterial * material)` | 領域がブレンドで描画される場合に `true` を返す。条件は、モードが `Transparente` であるか、マテリアルがカットアウトモードでないときにディフューズのアルファが 0.999 未満であることである。 |
| `bool matrizFinita(const glm::mat3 & m)` | 行列の 9 つの要素がすべて有限な場合に `true` を返す。 |

### [`Rendering/Mallas/NivelesDetalle.h`](../../FunshiEngineGL/src/Rendering/Mallas/NivelesDetalle.h)

#### `struct Rendering::RangoIndices`

メッシュの EBO のインデックス範囲。開始位置と数を持つ。

#### `struct Rendering::NivelDetalle`

メッシュの詳細度。領域ごとのインデックス範囲と三角形の総数を持つ。

#### `struct Rendering::NivelesDetalle`

メッシュの詳細度群。レベル 0 は元のメッシュで、以降は次第に簡略化され、すべて同じ頂点を共有する。簡略化されたレベルの追加インデックスを含み、それらは EBO 内でメッシュのインデックスの後に配置される。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `NivelesDetalle generarNivelesDetalle(const Mesh & malla)` | `meshopt_simplify` で境界をロックして、領域ごとに最大 3 つの簡略化レベル（三角形の 50 %、25 %、12.5 %）を生成し、レベルの削減率が 10 % 未満になった時点で停止する。ボーンを持つメッシュ、三角形が 512 個未満のメッシュ、または範囲外の領域を持つメッシュはレベル 0 のみを返す。 |
| `int elegirNivelDetalle(float fraccionPantalla,float sesgo,int cantidadNiveles)` | オブジェクトが占める画面の高さの割合を `sesgo` で割った値（しきい値 0.25、0.12、0.06）に応じて詳細度レベルを選択し、利用可能なレベル数に制限する。 |

### [`Rendering/Mallas/NivelesDetalle.cpp`](../../FunshiEngineGL/src/Rendering/Mallas/NivelesDetalle.cpp)

#### `struct Rendering::(無名)::ObjetivoNivel`

簡略化された詳細度の目標。保持する三角形の割合と許容される相対誤差を持つ。

### [`Rendering/Mallas/VistaClusteres.h`](../../FunshiEngineGL/src/Rendering/Mallas/VistaClusteres.h)

#### `struct Rendering::VistaClusteres`

大きなメッシュをクラスタ単位で切り詰めるためのメインパスのカメラのデータ。フラスタム、位置、投影の種類、視線方向、背面をカリングするかどうか、フラスタムの先読みマージン、近傍半径、Hi-Z オクルージョンが有効かどうか、選択されたオブジェクト（オクルージョンでは切り詰めない）を持つ。

## Rendering/Preview

エディター用のマテリアルプレビュー。シーンとは独立した固定のカメラとライトを使い、独自の render target に編集中のマテリアルを適用したサンプル球を描画し、結果のテクスチャを `ImGui::Image` で表示するための不透明なディスクリプタとして公開する。

### [`Rendering/Preview/IPreviewMaterial.h`](../../FunshiEngineGL/src/Rendering/Preview/IPreviewMaterial.h)

#### `class IPreviewMaterial`

GUI が OpenGL に依存せずに使用するマテリアルプレビューサービスのインターフェース。キーで識別されるビューを管理し、利用可否とサイズの照会、ビューのテクスチャ記述子の取得、`IMaterial` による描画、ダーティとしてのマークができる。`PreviewMaterial` がレンダーバックエンド上の実装である。

| 関数 | 説明 |
|---|---|
| `virtual ~IPreviewMaterial() = default` | デフォルトの仮想デストラクター。 |
| `virtual bool disponible() const = 0` | サービスがプレビューを描画できる場合は `true` を返す。 |
| `virtual int lado() const = 0` | GUI が歪めずに描画できるよう、各ビューの正方形テクスチャの一辺の長さをピクセル単位で返す。 |
| `virtual const void * descriptorTextura(const std::string & clave) const = 0` | `ImGui::Image` に渡すための、ビュー `clave` のテクスチャの不透明なディスクリプタを返す。そのビューがまだ存在しない場合は `nullptr` を返す。 |
| `virtual bool renderizar(const std::string & clave,const IMaterial & material) = 0` | ビュー `clave` に `material` を適用したサンプル球を描画する。描画できなかった場合は `false` を返す。 |
| `virtual bool sucia(const std::string & clave) const = 0` | ビュー `clave` を再描画すべき場合は `true` を返す。 |
| `virtual void invalidar(const std::string & clave) = 0` | ビュー `clave` を再描画されるようダーティとしてマークする。 |

### [`Rendering/Preview/PreviewMaterial.h`](../../FunshiEngineGL/src/Rendering/Preview/PreviewMaterial.h)

#### `class PreviewMaterial`

`IRenderBackend` 上の `IPreviewMaterial` の実装。キーごとに最大 `kMaxVistas`（16）のビューを保持し、それぞれが `kLado`（128）ピクセルの `RenderTarget` を持つ。2 つの固定ディレクショナルライトと製品撮影用のカメラを持つ専用の `MeshRenderer` で UV 球を描画し、シーンのライトに依存せず、変更もしない。

| 関数 | 説明 |
|---|---|
| `~PreviewMaterial() = default` | デフォルトのデストラクター。render target を含むビュー、独自のレンダラー、サンプル球を解放する。 |
| `PreviewMaterial(Rendering::Backend::IRenderBackend & backend,Rendering::GestorShaders * gestorShaders,TextureManager * texturas)` | サンプルの UV 球を作成し、専用の `MeshRenderer` をバックエンド、shader マネージャ、テクスチャマネージャ（後の 2 つは `nullptr` も可）で設定し、ライトを固定し、球を正面かつやや上から収める 35 度の透視投影のビューと投影を準備する。 |
| `bool disponible() const override` | レンダーバックエンドが割り当てられている場合は `true` を返す。 |
| `int lado() const override` | 各ビューのテクスチャの一辺のピクセル数である `kLado`（128）を返す。 |
| `const void * descriptorTextura(const std::string & clave) const override` | バックエンドがビュー `clave` のレンダーターゲットのカラーテクスチャに関連付けた ImGui 用のテクスチャ識別子を返す。バックエンドがない場合、ビューが存在しない場合、またはそのテクスチャが無効な場合は `nullptr` を返す。 |
| `bool renderizar(const std::string & clave,const IMaterial & material) override` | ビュー `clave` を取得または作成し、その render target を調整してバインドし、暗い背景でクリアして `material` で球を描画する。その後デフォルトの framebuffer を再バインドする。GL の viewport と framebuffer を変更する。描画が成功した場合にのみビューをクリーンとしてマークし、その結果を返す。 |
| `bool sucia(const std::string & clave) const override` | ビュー `clave` がダーティとしてマークされている場合、またはまだ存在しない場合は `true` を返す。 |
| `void invalidar(const std::string & clave) override` | ビュー `clave` を取得または作成し、ダーティとしてマークする。 |
| `Vista * obtenerVista(const std::string & clave)` | `clave` に関連付けられたビューを返す。存在しない場合は新しい `RenderTarget` で作成する。すでに `kMaxVistas` 個のビューがある場合は、新しいものを作成する前にすべて破棄する。 |
| `void configurarLuces()` | 自前のレンダラーに 2 つの固定ディレクショナルライトを設定する。左上からの暖色のメインライトと右からの寒色のフィルライトであり、さらに弱い環境光を加える。 |

#### `struct PreviewMaterial::Vista`

マテリアルのプレビュー。カラーテクスチャを持つ `RenderTarget` と、再描画が必要であることを示すフラグを持ち、このフラグは作成時と各無効化の後に真になる。

## Rendering/Render2D

2D とインターフェースのレンダーパス。メッシュとテクスチャのキャッシュを用いて `IRenderBackend` 上にスプライト、tilemap、パーティクルを描画し、ImGui の描画リストでゲームのネイティブ HUD を描画する。

### [`Rendering/Render2D/ParticulasRenderer.h`](../../FunshiEngineGL/src/Rendering/Render2D/ParticulasRenderer.h)

#### `class Rendering::ParticulasRenderer`

パーティクルのレンダーパス。`SistemaParticulas` を受け取り、生存パーティクルをプロファイルとテクスチャでグループ化し、カメラ向きのビルボードを組み立て、フレーム間で保持される専用の VBO を持つバッチとして描画する。まずアルファブレンドのグループ（奥から手前にソート）を、次に加算のグループを、深度を書き込まずに描画する。

| 関数 | 説明 |
|---|---|
| `bool inicializar()` | まだ持っていない場合、shader マネージャーから shader `particulas` を取得する。バックエンドまたはマネージャーがない場合、あるいは shader の取得で例外がスローされた場合（ログに報告される）は `false` を返す。 |
| `bool enlazarTextura(const PerfilParticula * perfil,const std::string & texturaOverride=std::string ())` | 代替テクスチャまたはプロファイルのテクスチャをアセットフォルダに対して解決し、初回はミップマップ付きで GPU にアップロードして（画像ごとにキャッシュ）、ユニット 0 にバインドする。テクスチャがない場合、テクスチャマネージャーがない場合、または読み込みに失敗した場合は `false` を返す。失敗したパスは再試行しない。 |
| `ParticulasRenderer()` | デフォルトコンストラクタ。バックエンド、マネージャ、shader、バッチ、テクスチャを持たない。 |
| `~ParticulasRenderer()` | `destruir()` を呼び出してバッチ、テクスチャ、shader を解放する。 |
| `void setBackend(Backend::IRenderBackend * backend)` | バッチの作成と描画に使うレンダーバックエンドを割り当てる。 |
| `void setGestorShaders(GestorShaders * gestor)` | パーティクル用プログラムの取得元となる shader マネージャーを割り当てる。 |
| `void setTextureManager(TextureManager * manager)` | プロファイルのテクスチャのロードに使う画像マネージャーを割り当てる。 |
| `void dibujar(const SistemaParticulas & sistema,const float view[16],const float projection[16])` | 生存しているパーティクルを描画する。プロファイルとテクスチャごとにグループ化し、アルファブレンドのものを深度順に並べ替え、カメラ向きのクアッドを生成し（プロファイルが複数のコマを持つ場合はアトラスの領域を使う）、プロファイルのバッチを作成または更新して、アルファブレンドまたは加算ブレンド、深度テストあり、深度書き込みなしで描画する。その後、ブレンドの状態を復元する。 グループは各パーティクルのキー（プロファイルのインデックス、パスの id）でパスをコピーせずに作り、`grupoAntes` の順に描く。 |
| `static bool grupoAntes(const PerfilParticula * perfilA,const std::string & rutaA,const PerfilParticula * perfilB,const std::string & rutaB)` | パス内でグループ A がグループ B より先に描かれるかを返す。プロファイルのアドレス（null が先）、次に専用テクスチャのパス（空が先）で比べる。これがグループ同士のブレンド順である。 |
| `void limpiarEscena()` | shader は維持したまま、バックエンドでパーティクルのバッチを破棄し、バッチ、テクスチャ、失敗したパスのキャッシュを空にする。 フレームのグループも空にする。 |
| `void destruir()` | `limpiarEscena()` でバッチとテクスチャを解放し、shader を手放す。 |

#### `struct Rendering::ParticulasRenderer::Lote`

パーティクルプロファイルのジオメトリバッチ。バックエンドにおける buffer のハンドルと、アップロードされた頂点数を持つ。

#### `struct Rendering::ParticulasRenderer::Grupo`

同じプロファイルと同じ専用テクスチャを持つフレームのパーティクルのグループ。プロファイル、パス、パーティクルを持つ。グループはフレーム間で再利用される。

### [`Rendering/Render2D/SpriteRenderer.h`](../../FunshiEngineGL/src/Rendering/Render2D/SpriteRenderer.h)

#### `struct Rendering::SpriteDraw`

描画するスプライトのフラットなデータ。モデル・ビュー・投影の各行列へのポインタ、テクスチャのパス（単色の場合は null も可）、RGBA の色合い、ワールド単位のサイズ、UV 領域、最近傍フィルタリングを使うかどうかを持つ。

#### `class Rendering::SpriteRenderer`

2D スプライトのパス。`IRenderBackend` 上で、スプライトのサイズでスケールしたテクスチャ付きでライティングなしの単位 quad を shader `sprite` で描画する。メッシュと shader を一度作成し、GPU 上のテクスチャを画像とフィルタごとにキャッシュする。アルファブレンド、深度テストあり、深度書き込みなしで描画する。

| 関数 | 説明 |
|---|---|
| `SpriteRenderer()` | デフォルトコンストラクタ。バックエンド、shader、メッシュ、テクスチャを持たない。 |
| `~SpriteRenderer()` | デフォルトのデストラクター。GPU のリソースは `destruir()` で明示的に解放する。 |
| `SpriteRenderer(const SpriteRenderer &) = delete` | 削除されたコピーコンストラクタ。`SpriteRenderer` はコピーできない。 |
| `SpriteRenderer & operator =(const SpriteRenderer &) = delete` | 削除されたコピー代入演算子。`SpriteRenderer` はコピーできない。 |
| `void setTextureManager(TextureManager * textureManager)` | 共有画像マネージャーを割り当てる。マネージャーがない場合、スプライトは単色で描画される。 |
| `void setBackend(Rendering::Backend::IRenderBackend & backend)` | GPU リソースの作成、描画、破棄に使うレンダーバックエンドを割り当てる。 |
| `void setGestorShaders(Rendering::GestorShaders * gestorShaders)` | shader マネージャーを割り当てる。マネージャーがない場合、レンダラーはプログラムを取得できず描画しない。 |
| `bool dibujar(const SpriteDraw & sprite)` | スプライトを描画する。必要であればパイプラインを初期化し、テクスチャをバインドし（ない場合や読み込めない場合は単色を使う）、モデルをサイズでスケーリングして、行列、UV 領域、色調を設定する。アルファブレンドを有効にし、深度を書き込まずにクアッドを描画する。行列が欠けている場合やパイプラインが利用できない場合は `false` を返す。 |
| `bool dibujarLote(const SpriteDraw * sprites,std::size_t cantidad)` | テクスチャのパス、フィルター、領域、色合い、ビューとプロジェクションを共有する連続した `cantidad` 個のスプライトを描く。バックエンドがインスタンス化に対応していれば 1 回の描画にまとめ、各スプライトの行列（サイズ込み）をインスタンス属性にして `uInstanciado` を 1 にする。コピーは配列の順にラスタライズされる。インスタンス化がない場合やスプライトが 1 つの場合は `dibujar` で 1 つずつ描く。`uInstanciado` を 0 に戻し、何も描かなければ `false` を返す。 |
| `bool dibujarSilueta(const SpriteDraw & sprite,ShaderProgram & programa)` | 選択のハイライト用に、同じスプライトのクアッドを、その領域、色調、ユニット 0 のテクスチャとともに、受け取ったプログラムで描画する。行列が欠けている場合やパイプラインが利用できない場合は `false` を返す。 |
| `void destruir()` | バックエンドでクアッドのメッシュを破棄し、キャッシュされたテクスチャを解放して、shader を手放す。 |
| `bool inicializar()` | バックエンドを初期化し、shader `sprite` を取得して 2D クアッドのメッシュを一度だけ作成する。バックエンドまたはマネージャーがない場合、shader が利用できない場合（再試行しない）、またはメッシュを作成できなかった場合は `false` を返す。 |
| `bool enlazarTextura(const std::string & path,bool filtroCercano)` | パスの GPU テクスチャを取得し、shader のユニット 0 にバインドする。読み込めなかった場合は `false` を返す。 |
| `TextureGL * texturaGpu(const std::string & path,bool filtroCercano)` | パス（assets に対して解決する）の画像の GPU テクスチャを、要求されたフィルタで返す。初回にアップロードし、画像マネージャーのバージョンが変わった場合はキャッシュを空にする。パス、マネージャー、またはバックエンドがない場合、あるいはロードに失敗した場合（そのパスは再試行しない）は `nullptr` を返す。 |

### [`Rendering/Render2D/TilemapRenderer.h`](../../FunshiEngineGL/src/Rendering/Render2D/TilemapRenderer.h)

#### `struct Rendering::TilemapDraw`

描画するタイルマップのフラットなデータ。インスタンスの id、編集時に変わるリビジョン、CPU でベイクされたメッシュ、アトラスのパス、モデル・ビュー・投影の各行列、RGBA の色合いを持つ。

#### `class Rendering::TilemapRenderer`

2D タイルマップのパス。各タイルマップのベイク済みメッシュを GPU にアップロードし、リビジョンが変わらない限り再利用し、スプライトの shader と画像ごとにキャッシュしたアトラスを使って 1 回の呼び出しで描画する。アルファブレンド、深度テストあり、深度書き込みなしを使用する。

| 関数 | 説明 |
|---|---|
| `TilemapRenderer()` | デフォルトコンストラクタ。バックエンド、shader、メッシュ、テクスチャを持たない。 |
| `~TilemapRenderer()` | デフォルトのデストラクター。GPU のリソースは `destruir()` で明示的に解放する。 |
| `TilemapRenderer(const TilemapRenderer &) = delete` | 削除されたコピーコンストラクタ。`TilemapRenderer` はコピーできない。 |
| `TilemapRenderer & operator =(const TilemapRenderer &) = delete` | 削除されたコピー代入演算子。`TilemapRenderer` はコピーできない。 |
| `void setTextureManager(TextureManager * textureManager)` | アトラスのロードに使う共有画像マネージャーを割り当てる。 |
| `void setBackend(Rendering::Backend::IRenderBackend & backend)` | GPU リソースの作成、描画、破棄に使うレンダーバックエンドを割り当てる。 |
| `void setGestorShaders(Rendering::GestorShaders * gestorShaders)` | shader マネージャーを割り当てる。マネージャーがない場合、レンダラーはプログラムを取得できず描画しない。 |
| `bool dibujar(const TilemapDraw & draw)` | GPU 上のメッシュを確保し、アトラスをバインドし（読み込めない場合は単色を使う）、行列、UV 領域全体、色調を設定して、深度テスト、アルファブレンドあり、深度書き込みなしでメッシュを描画する。データが欠けている場合、メッシュが空の場合、またはパイプラインが利用できない場合は `false` を返す。 |
| `void limpiarMallas()` | キャッシュされたすべてのメッシュをバックエンドで破棄し、キャッシュを空にする。 |
| `bool dibujarSilueta(const TilemapDraw & draw,ShaderProgram & programa)` | 選択のハイライト用に、タイルマップの同じベイク済みメッシュとアトラスを、受け取ったプログラムで描画する。データが欠けている場合やメッシュが利用できない場合は `false` を返す。 |
| `void destruir()` | キャッシュされたメッシュ、テクスチャ、shader を解放する。 |
| `bool inicializar()` | バックエンドを初期化し、shader `sprite` を一度だけ取得する。バックエンドまたはマネージャーがない場合、あるいは shader が利用できない場合（再試行しない）は `false` を返す。 |
| `bool enlazarTextura(const std::string & path)` | アトラスの GPU テクスチャを取得し、shader のユニット 0 にバインドする。読み込めなかった場合は `false` を返す。 |
| `TextureGL * texturaGpu(const std::string & path)` | アトラス（assets に対して解決する）の GPU テクスチャをニアレストネイバーフィルタで返す。初回にアップロードし、画像マネージャーのバージョンが変わった場合はキャッシュを空にする。パス、マネージャー、またはバックエンドがない場合、あるいはロードに失敗した場合（そのパスは再試行しない）は `nullptr` を返す。 |
| `bool asegurarMalla(std::uint64_t id,const Mesh & malla,std::uint64_t revision,Backend::Handle & outMalla,int & outIndices)` | リビジョンとインデックス数が一致すれば、キャッシュされたタイルマップのメッシュを `outMalla` と `outIndices` に返す。一致しなければ以前のものを破棄し、新しいものをアップロードする。メッシュが空の場合、または作成できなかった場合は `false` を返す（その場合はキャッシュしない）。 |

#### `struct Rendering::TilemapRenderer::MallaCacheada`

タイルマップのメッシュキャッシュのエントリ。バックエンドにおけるメッシュのハンドル、アップロード時のリビジョン、インデックス数を持つ。

### [`Rendering/Render2D/UIRenderer.h`](../../FunshiEngineGL/src/Rendering/Render2D/UIRenderer.h)

#### `class UIRenderer`

ImGui の描画リストを使ってネイティブのゲームインターフェース（HUD）を描画する。`SistemaUI` のインタラクション状態を使い、`LienzoUI` の配置済みの各ウィジェット（パネル、画像、ラベル、ボタン、スライダー、チェックボックス、ドロップダウン）をプリミティブに変換する。画像はパスごとに 1 回 GPU にアップロードしてキャッシュする。

| 関数 | 説明 |
|---|---|
| `explicit UIRenderer(Rendering::Backend::IRenderBackend & backend)` | テクスチャのアップロードと破棄に使うレンダーバックエンドへの参照を保存する。 |
| `~UIRenderer()` | `limpiarTexturas()` で GPU 上のキャッシュされたテクスチャを破棄する。 |
| `UIRenderer(const UIRenderer &) = delete` | 削除されたコピーコンストラクタ。`UIRenderer` はコピーできない。 |
| `UIRenderer & operator =(const UIRenderer &) = delete` | 削除されたコピー代入演算子。`UIRenderer` はコピーできない。 |
| `void setTextureManager(TextureManager * manager)` | シーンの画像マネージャーを割り当てる。`nullptr` の場合、画像ウィジェットは描画されない。 |
| `void limpiarTexturas()` | キャッシュされたすべての 2D テクスチャをバックエンドで破棄し、キャッシュを空にする。 |
| `void dibujar(const LienzoUI & lienzo,const SistemaUI & sistema,ImDrawList * dibujo,float origenX=0.0f,float origenY=0.0f,float escala=1.0f)` | キャンバスの表示されているウィジェットを、原点分だけ平行移動しスケーリングして、システムの操作状態（ハイライト、押下、値、チェック、選択）に応じた外観で `ImDrawList` に描画する。2 回目のパスで、開いているドロップダウンのリストを上に重ねて描画する。リストが null の場合やキャンバスのレイアウトが計算されていない場合は何もしない。 |
| `ImTextureID texturaDe(const std::string & ruta)` | パスの画像の ImGui テクスチャ識別子を返す。初回はミップマップ付きで GPU にアップロードする。パスやマネージャーがない場合、または画像をロードもアップロードもできない場合は `ImTextureID_Invalid` を返す（失敗した結果はキャッシュされる）。 |

### [`Rendering/Render2D/UIRenderer.cpp`](../../FunshiEngineGL/src/Rendering/Render2D/UIRenderer.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `ImU32 colorU32(const ColorUI & color)` | 成分が 0〜1（制限される）の `ColorUI` を、ImGui の 32 ビットのパックされた色に変換する。 |
| `float tamanoTextoEfectivo(const WidgetUI & widget)` | ウィジェットのテキストサイズを返す。0 以下の場合は ImGui のアクティブなフォントのサイズを返す。 |

## Rendering/Shaders

エンジンの GLSL shader プログラムの管理。`GestorShaders` はバイナリに埋め込まれたソースを登録し、名前で共有されるプログラムを必要に応じてコンパイルする。`PreprocesadorShaders` は登録済みのフラグメントに対して `#include "nombre"` ディレクティブを CPU で解決し、`AdaptadorGlslEs3` は OpenGL ES 向けのコンパイルで GLSL 3.30 を GLSL ES 3.00 に変換し、`ShaderProgram` は uniform のキャッシュ付きでプログラムの handle をラップする。エラーは `ShaderException.h` の例外階層で報告される。

### [`Rendering/Shaders/AdaptadorGlslEs3.h`](../../FunshiEngineGL/src/Rendering/Shaders/AdaptadorGlslEs3.h)

#### `class Rendering::AdaptadorGlslEs3`

GLSL 330 core のソースを、Android と `FUNSHI_GLES3` のビルドで使用される OpenGL ES 3.00 プロファイルに適合させる静的ユーティリティ。`#version` ディレクティブを置き換え、必須の `precision highp` 修飾子を挿入する。

| 関数 | 説明 |
|---|---|
| `static std::string adaptar(const std::string & glsl330)` | 最初の `#version` 行を `#version 300 es` に置き換え、その後に `float`、`int`、使用されているサンプラー型の `precision highp` 宣言を続けたソースを返す。各行の末尾の `\r` を取り除く。ソースに `#version` がない場合は、両方を元のテキストの前に付加する。 |
| `static bool esValidoEs3(const std::string & fuente)` | `fuente` が `#version 300 es` と `precision highp float;` を含み、`#version 330` を含まない場合は `true` を返す。 |

### [`Rendering/Shaders/GestorShaders.h`](../../FunshiEngineGL/src/Rendering/Shaders/GestorShaders.h)

#### `class Rendering::GestorShaders`

エンジンの shader プログラムの所有者。頂点とフラグメントのソースおよびインクルード可能な断片を名前ごとに保持し、各プログラムを最初に要求されたときにコンパイルし、以後は `std::shared_ptr` で共有する。`IRenderBackend` を注入によって受け取る。

| 関数 | 説明 |
|---|---|
| `explicit GestorShaders(Backend::IRenderBackend & backend)` | レンダーバックエンドへの参照を保存し、エンジンの組み込み shader と断片を登録する。何もコンパイルはしない。 |
| `void registrarFragmento(const std::string & nombre,std::string fuente)` | shader が `#include "nombre"` で取り込めるよう、GLSL フラグメント `nombre` を登録または置き換える。 |
| `void registrarShader(const std::string & nombre,std::string vertex,std::string fragment)` | shader `nombre` の vertex と fragment のソースを登録または置き換える。コンパイルは行わず、その名前ですでにコンパイル済みのプログラムを無効化することもない。 |
| `std::shared_ptr<ShaderProgram> obtener(const std::string & nombre)` | プログラム `nombre` を返す。初回は include を前処理したうえでコンパイルして保存する。名前が登録されていない場合や include が失敗した場合は `ShaderIncludeException` をスローし、コンパイルやリンクの例外はキャッシュにエントリーを残さずに伝播させる。 |
| `bool tiene(const std::string & nombre) const` | コンパイル済みかどうかにかかわらず、その名前の shader が登録されていれば `true` を返す。 |
| `void invalidar()` | キャッシュ内のコンパイル済みプログラムをすべて破棄する。以降の `obtener` で再コンパイルされる。`shared_ptr` を保持している側は、そのプログラムを生存させ続ける。 |
| `void olvidar(const std::string & nombre)` | コンパイル済みプログラム `nombre` のみをキャッシュから破棄する。このプログラムは次の `obtener` で再コンパイルされる。 |
| `std::size_t cantidadProgramas() const` | キャッシュ内のコンパイル済みプログラムの数を返す。 |
| `void registrarIncorporados()` | エンジンのフラグメント（`iluminacion`、`resaltado_mascara`、`efecto_comun`）と組み込み shader を登録する。対象はメッシュ、地形、ライン、スプライト、パーティクル、3D UI、空、cubemap、シャドウ用深度、選択ハイライト、画面へのコピー、Hi-Z 縮小、インポスター、およびパススルーの画面エフェクトである。 |

### [`Rendering/Shaders/PreprocesadorShaders.h`](../../FunshiEngineGL/src/Rendering/Shaders/PreprocesadorShaders.h)

#### `class Rendering::PreprocesadorShaders`

埋め込み断片のマップに対して CPU 上で `#include "nombre"` を解決し、ソースごとに番号付けした `#line` ディレクティブを挿入し、循環と過度のネストを検出する静的な GLSL プリプロセッサ。`#include <...>` はそのまま残す。

| 関数 | 説明 |
|---|---|
| `static std::string preprocesar(const std::string & fuente,const Fragmentos & fragmentos)` | すべての include を解決した合成ソースを返す（shader がソース 0 で、各フラグメントには 1 から番号が振られる）。OpenGL ES 向けのビルドでは、さらに `AdaptadorGlslEs3` で変換する。存在しない include、循環、または 16 を超えるネストがある場合は `ShaderIncludeException` をスローする。 |

### [`Rendering/Shaders/PreprocesadorShaders.cpp`](../../FunshiEngineGL/src/Rendering/Shaders/PreprocesadorShaders.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string recortar(const std::string & texto)` | 先頭と末尾の空白、タブ、改行を除いた `texto` を返す。それらの文字のみを含む場合は空文字列を返す。 |
| `std::string nombreDeInclude(const std::string & linea)` | `linea` が `#include` で始まり、その後に二重引用符で囲まれた名前が続く場合はその名前を返す。それ以外の場合は、`#include <...>` も含めて空文字列を返す。 |
| `std::size_t contarLineas(const std::string & texto)` | `texto` に含まれる `\n` 文字の数を返す。 |
| `std::string preprocesarInterno(const std::string & fuente,const PreprocesadorShaders::Fragmentos & fragmentos,std::unordered_set<std::string> & enCurso,NumerosFuente & numeros,int profundidad,const std::string & nombreOrigen)` | `fuente` の各 `#include "nombre"` を、そのソース番号を示すコメントと元の行番号を保持する `#line` ディレクティブで囲んだ対応するフラグメントで再帰的に置き換える。フラグメントが存在しない場合、include の循環がある場合、または最大深度 16 を超えた場合は `ShaderIncludeException` をスローする。 |

### [`Rendering/Shaders/ShaderException.h`](../../FunshiEngineGL/src/Rendering/Shaders/ShaderException.h)

#### `class ShaderUnavailableException`

shader と VAO 用のモダン OpenGL の関数が利用できないことを示す `RuntimeException` 派生の例外。

| 関数 | 説明 |
|---|---|
| `ShaderUnavailableException()` | OpenGL の shader と VAO の関数を読み込めなかったことを示す固定メッセージで例外を構築する。 |

#### `class ShaderCompileException`

shader のステージがコンパイルできなかったことを示す `RuntimeException` 派生の例外。メッセージにはステージとドライバのログが含まれる。

| 関数 | 説明 |
|---|---|
| `ShaderCompileException(const std::string & stage,const std::string & infoLog)` | ステージ `stage` を示すメッセージにコンパイルログ `infoLog` を添えて例外を構築する。 |

#### `class ShaderLinkException`

shader プログラムをリンクできなかったことを示す `RuntimeException` 派生の例外。メッセージにはドライバのログが含まれる。

| 関数 | 説明 |
|---|---|
| `ShaderLinkException(const std::string & infoLog)` | リンクエラーのメッセージにログ `infoLog` を添えて例外を構築する。 |

#### `class ShaderIncludeException`

shader のソースの組み立て時のエラー（登録されていない shader 名、存在しないインクルード、循環インクルード、過度のネスト）のための `RuntimeException` 派生の例外。

| 関数 | 説明 |
|---|---|
| `explicit ShaderIncludeException(const std::string & mensaje)` | 指定されたメッセージで例外を構築する。 |

### [`Rendering/Shaders/ShaderProgram.h`](../../FunshiEngineGL/src/Rendering/Shaders/ShaderProgram.h)

#### `class ShaderProgram`

RAII の shader プログラム。注入された `IRenderBackend` を通じて `fromSource` で作成され、デストラクタでハンドルを解放する。ムーブのみ可能である。uniform の setter はロケーションを（渡された名前のまま文字列を作らずに検索して）キャッシュし、インデックス付き uniform をプログラムごとのテーブルで解決し、値がアクティブなプログラムに既に設定されている場合はバックエンドの呼び出しを省略する。

| 関数 | 説明 |
|---|---|
| `bool yaSubido(int loc,std::uint8_t tipo,const void * datos,std::size_t bytes)` | このプログラムがアクティブで、ロケーション `loc` がすでに同じ型とバイト列を持つ場合は `true` を返す。そうでなければ新しい値を記録して `false` を返す。別のプログラムがアクティブな場合や `loc` が 1024 以上の場合は、記録せずに `false` を返す。 |
| `int findUniform(const char * name) const` | uniform `name` の location を返す。渡された名前のまま（`std::string` を作らずに）キャッシュを検索し、バックエンドへの問い合わせは初回のみ行う。名前が null の場合、uniform が存在しない場合、プログラムが無効な場合は -1 を返す。 |
| `Rendering::Backend::IRenderBackend & backend() const` | プログラムの作成に使ったレンダーバックエンドを返す。 |
| `ShaderProgram() = default` | プライベートなデフォルトコンストラクタ。無効なハンドルとバックエンドなしのプログラムを作る。`fromSource` のみが使用する。 |
| `~ShaderProgram()` | プログラムが有効であればバックエンドで破棄し、アクティブなプログラムであった場合はその登録を解除する。 |
| `ShaderProgram(const ShaderProgram &) = delete` | 削除されたコピーコンストラクタ。`ShaderProgram` はコピーできない。 |
| `ShaderProgram & operator =(const ShaderProgram &) = delete` | 削除されたコピー代入演算子。`ShaderProgram` はコピーできない。 |
| `ShaderProgram(ShaderProgram && other)` | ムーブコンストラクタ：`other` のハンドル、バックエンド、キャッシュ（location、インデックス付きテーブル、値）を引き取る。`other` は無効なハンドル、バックエンドなし、空のキャッシュの状態になる。 |
| `ShaderProgram & operator =(ShaderProgram && other)` | ムーブ代入：自身のプログラムが有効なら破棄し、`other` のハンドルとバックエンドを引き取り（`other` は無効になる）、両方の location、インデックス付きテーブル、値のキャッシュを空にする。`*this` を返す。 |
| `static ShaderProgram fromSource(Rendering::Backend::IRenderBackend & backend,const char * vertexSource,const char * fragmentSource)` | `backend.createProgram` によって vertex と fragment のソースでプログラムをコンパイル・リンクして返し、アクティブなプログラムの記録をリセットする。バックエンドが送出するコンパイル、リンク、またはサポート不足の例外は伝播する。 |
| `Rendering::Backend::Handle getProgramId() const` | バックエンドにおけるプログラムのハンドルを返す。 |
| `bool isValid() const` | プログラムのハンドルが有効な場合に `true` を返す。 |
| `void use() const` | バックエンドでプログラムをアクティブにし、アクティブなプログラムとして登録する。handle が無効な場合は何もしない。 |
| `static void unbind(Rendering::Backend::IRenderBackend & backend)` | バックエンドのパイプラインからアクティブなプログラムを外し、アクティブなプログラムの記録をクリアする。 |
| `const int * ubicacionesIndexadas(const char * formato,int cantidad) const` | `formato`（`%d` を 1 つ含む `printf` 形式）がインデックス 0 から `cantidad`-1 で組み立てる uniform の location を返す。例：`uLightTypes[%d]` や `uShadowMap%d`。プログラムと形式ごとに 1 回、名前による同じ検索で解決する。プログラムにないものは -1。同じ形式をより多いインデックスで要求するか、このオブジェクトに別のプログラムを代入するまでポインタは有効。 |
| `void setMat4En(int location,const glm::mat4 & value)` | 解決済みの location に 4x4 行列を読み込む。-1 の場合やすでにその値を持つ場合は何もしない。 |
| `void setVec3En(int location,const glm::vec3 & value)` | 解決済みの location に 3 成分ベクトルを読み込む。-1 の場合やすでにその値を持つ場合は何もしない。 |
| `void setFloatEn(int location,float value)` | 解決済みの location に float を読み込む。-1 の場合やすでにその値を持つ場合は何もしない。 |
| `void setIntEn(int location,int value)` | 解決済みの location に整数を読み込む。-1 の場合やすでにその値を持つ場合は何もしない。 |
| `void setMat4(const char * name,const glm::mat4 & value)` | uniform `name` に 4x4 行列を設定する。uniform が存在しない場合やすでにその値を持つ場合は何もしない。 |
| `void setMat4Array(const char * name,const glm::mat4 * values,int count)` | 配列型の uniform `name` に `count` 個の 4x4 行列を、値のキャッシュなしで設定する。`values` が null の場合、`count` が正でない場合、または uniform が存在しない場合は何もしない。 |
| `void setMat3(const char * name,const glm::mat3 & value)` | uniform `name` に 3x3 行列を設定する。uniform が存在しない場合やすでにその値を持つ場合は何もしない。 |
| `void setVec2(const char * name,float x,float y)` | uniform `name` に 2 成分のベクトルを設定する。uniform が存在しない場合やすでにその値を持つ場合は何もしない。 |
| `void setVec3(const char * name,const glm::vec3 & value)` | uniform `name` に 3 成分のベクトルを設定する。uniform が存在しない場合やすでにその値を持つ場合は何もしない。 |
| `void setVec4(const char * name,const float * value)` | `value` が指す 4 つの float を uniform `name` に設定する。`value` が null の場合、uniform が存在しない場合、またはすでにその値を持つ場合は何もしない。 |
| `void setFloat(const char * name,float value)` | uniform `name` に float を設定する。uniform が存在しない場合やすでにその値を持つ場合は何もしない。 |
| `void setInt(const char * name,int value)` | uniform `name` に整数を設定する。uniform が存在しない場合やすでにその値を持つ場合は何もしない。 |

#### `struct ShaderProgram::ValorUniform`

uniform のロケーションに最後にアップロードされた値。型コード（既知の値がない場合は 0）と最大 16 個の float のデータを持つ。

## Rendering/Sombras

レンダラーのシャドウパス。`Sombras` コンポーネントが有効なライトを最大 4 つ選び、ライトの行列を計算し、バックエンドに 2D または cubemap の深度マップを作成し、各ライトのボリュームに触れるジオメトリと地形をそこに描画する。シグネチャが変わっていないマップを再利用し、キャッシュされた静的ジオメトリを動的ジオメトリから分離し、プロジェクターとそのテクスチャをメッシュの shader にアップロードする。

### [`Rendering/Sombras/CacheSombras.h`](../../FunshiEngineGL/src/Rendering/Sombras/CacheSombras.h)

#### `class Rendering::FirmaSombra`

シャドウマップに入る内容（ライトの行列、メッシュ、地形、解像度、テクスチャ）の 64 ビットの累積シグネチャ。2 つのシグネチャが等しければ同じ深度が得られる。内容がひとりでに変わる場合は無効としてマークできる。

| 関数 | 説明 |
|---|---|
| `void agregar(std::uint64_t valor)` | splitmix 型の拡散関数で 64 ビットの値をシグネチャに混ぜ込む。値の順序が結果に影響する。 |
| `void agregar(const float * valores,int cantidad)` | ベクトルの `cantidad` 個の各 float のビットをシグネチャに混ぜ込む。 |
| `void agregar(const void * puntero)` | ポインタのアドレスをシグネチャに混ぜ込む。 |
| `void invalidar()` | 対応するマップがキャッシュに保存されないよう、シグネチャを無効としてマークする。 |
| `bool valida() const` | シグネチャが無効化されていない場合は `true` を返す。 |
| `std::uint64_t valor() const` | シグネチャの累積値を返す。 |

#### `class Rendering::CacheSombras`

各シャドウマップスロットの内容のキャッシュ。スロットごとに描画時のシグネチャを保存し、再描画せずに再利用できるかどうかを判断する。

| 関数 | 説明 |
|---|---|
| `bool vigente(int slot,const FirmaSombra & firma) const` | スロットが有効で、まさにそのシグネチャですでに描画されている場合は `true` を返す。無効なシグネチャが有効になることはない。 |
| `void recordar(int slot,const FirmaSombra & firma)` | スロットがそのシグネチャで描画されたことを記録し、必要に応じてキャッシュを拡張する。無効なシグネチャの場合はスロットを無効のままにする。 |
| `void olvidar(int slot)` | スロットを無効としてマークする。 |
| `void olvidarDesde(int slot)` | 指定したスロット以降のエントリーを削除する。 |
| `void olvidarTodo()` | キャッシュのすべてのエントリーを削除する。 |

#### `struct Rendering::CacheSombras::Slot`

シャドウキャッシュのエントリ。有効かどうかと、スロットを描画したときのシグネチャを持つ。

### [`Rendering/Sombras/MapaSombras.h`](../../FunshiEngineGL/src/Rendering/Sombras/MapaSombras.h)

#### `enum Rendering::TipoLuzProyector`

シャドウを投影できるライトの種類：`Direccional`、`Spot` または `Puntual`。

#### `struct Rendering::CandidatoProyector`

`Sombras` コンポーネントの設定を伴う、シャドウを投影する候補のライト。位置、方向、種類、uniform 内のライトのインデックス、解像度、ディレクショナルのフラスタムの半径、到達範囲、バイアス、強さ、スポットのカットオフ角を持つ。

#### `struct Rendering::ProyectorSombra`

選ばれたシャドウ投影器。ライトの行列（ポイントライトではキューブマップの面ごとに 1 つ）、ライトのインデックス、解像度、バイアス、強さ、ライトの位置と到達範囲、ワールドでのテクセルのサイズ、半画角のタンジェント、マップのテクスチャを持つ。選ばれたリスト内での位置が、メッシュの shader におけるスロットとなる。

#### `struct Rendering::ResultadoSeleccion`

投影器を選んだ結果。選ばれた数と、上限により除外された数を持つ。

#### `class Rendering::AvisoLimiteProyectores`

マップ数の上限によって除外された影付きライトについて、いつ警告するかを決める。除外された数が変化し 0 でないときに警告し、0 に戻った後は次に上限を超えたときに再び警告する。

| 関数 | 説明 |
|---|---|
| `bool debeAvisar(int porLimite)` | そのフレームで除外されたライトの数を受け取り、前回と異なり 0 より大きい場合に `true` を返す。次のフレームのためにその数を記憶する。 |

#### `class Rendering::MapaSombras`

バックエンドにおけるシャドウマップの深度ターゲットの所有者。スロットごとに、存在しないか解像度や種類が変わった場合に 2D マップまたはキューブマップを作成し、使われなくなったものを解放する。

| 関数 | 説明 |
|---|---|
| `explicit MapaSombras(Backend::IRenderBackend & backend)` | レンダーバックエンドに関連付けられた、マップを持たないマネージャを作成する。 |
| `~MapaSombras()` | 作成したすべての深度用描画先をバックエンドで破棄する。 |
| `MapaSombras(const MapaSombras &) = delete` | 削除されたコピーコンストラクタ。`MapaSombras` はコピーできない。 |
| `MapaSombras & operator =(const MapaSombras &) = delete` | 削除されたコピー代入演算子。`MapaSombras` はコピーできない。 |
| `bool preparar(int indice,int resolucion,bool esCubemap=false)` | スロットがその解像度と種類のマップを持つことを保証し、変わった場合は再作成する。インデックスが負の場合、解像度が正でない場合、またはバックエンドがターゲットを作成できない場合は `false` を返す。 |
| `const Mapa & mapa(int indice) const` | スロットのマップを返す。インデックスが準備されていない場合は空のマップを返す。 |
| `void liberarDesde(int indice)` | 指定したスロット以降のマップを破棄し、リストを縮小する。 |
| `int activos() const` | リスト内のマップスロットの数を返す。 |
| `void liberar(Mapa & entrada)` | エントリーの深度ターゲットをバックエンドで破棄し、エントリーを空にする。 |

#### `struct Rendering::MapaSombras::Mapa`

GPU 上のシャドウマップ。深度ターゲットのハンドル、そのテクスチャのハンドル、キューブマップかどうか、解像度を持つ。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `ResultadoSeleccion seleccionarProyectores(const CandidatoProyector * candidatos,int cantidad,int limite,const glm::vec3 & centroEscena,ProyectorSombra * salida,const glm::vec3 * limiteMin=nullptr,const glm::vec3 * limiteMax=nullptr)` | 候補を順に走査し、`limite` まで各プロジェクターを `salida` に計算する。ポイントライトには 6 つの cubemap 行列、方向ライトには `centroEscena` を中心とする正射影行列（指定された場合はシーンのボックスを包含する）、スポットには透視投影行列をテクセルサイズとともに計算する。選ばれたものと上限により除外されたものを返す。 |
| `void aplicarTopesProyecto(CandidatoProyector & candidato,const ConfigRendimiento::Sombras & tope)` | 候補の解像度をプロジェクトの最大値に制限し、シャドウの距離が設定されている場合は到達範囲と半径をその値に制限する。 |

### [`Rendering/Sombras/MapaSombras.cpp`](../../FunshiEngineGL/src/Rendering/Sombras/MapaSombras.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `float texelPerspectiva(float campoGrados,float alcance,int resolucion)` | その視野角と解像度を持つ透視投影について、到達距離の中間で測った 1 テクセルのおおよそのサイズをワールド単位で返す。 |
| `void profundidadesCaja(const glm::vec3 & centro,const glm::vec3 & direccion,const glm::vec3 & minimo,const glm::vec3 & maximo,float & profMin,float & profMax)` | ライトの方向に沿ったボックスの角（および中心）の最小深度と最大深度を計算し、8 単位刻みで外側に丸める。 |

### [`Rendering/Sombras/PasadaSombras.h`](../../FunshiEngineGL/src/Rendering/Sombras/PasadaSombras.h)

#### `class Rendering::PasadaSombras`

1 フレームのシャドウパス。`Sombras` がアクティブなライトを集め、ディレクショナルとカメラの焦点に最も近いものを優先し、マップを準備し、各ライトから `Model` を持つジオメトリとその範囲に触れる地形を描画し、投影器を `MeshRenderer` に渡す。シグネチャに基づいて変更のないマップを再利用し、深度をコピーできる場合はキャッシュした静的マップと動的オブジェクトの描画を組み合わせる。

| 関数 | 説明 |
|---|---|
| `explicit PasadaSombras(Backend::IRenderBackend & backend)` | 通常のマップと静的マップのマネージャを伴う、バックエンドに関連付けられたパスを作成する。 |
| `void ejecutar(const Entrada & entrada,MeshRenderer & meshRenderer)` | パスを実行する。候補とジオメトリを収集し、ディレクショナルライトをカメラの前方に合わせ、最大 4 つのプロジェクターを選び、各マップを準備して描画または再利用し、余ったスロットを解放し、ウィンドウのフレームバッファとビューポートを復元して、プロジェクターを `MeshRenderer` に渡す。上限により破棄したライト（その数が変わったときのみ）と作成できなかったマップをエラー出力に報告する。 |
| `const std::vector<ProyectorSombra> & proyectores() const` | 直前のフレームでマップを持つプロジェクターを返す。 |
| `int mallasDibujadas() const` | 直前のフレームのマップで描画されたメッシュの数を、面とライトにわたって合計して返す。 |
| `void recogerCandidatos(const Entrada & entrada)` | 所有者オブジェクトが `Sombras` コンポーネントを有効にしているライトで候補のリストを構築し、プロジェクトのパフォーマンス上限を適用する。 |
| `bool recogerGeometria(const Entrada & entrada)` | アクティブなオブジェクトを走査し、データを持つ地形と、メインレイヤーの `Model` のメッシュを、その行列とワールド上のボックス（ローカルボックスはメッシュごとにキャッシュ）とともに収集し、動的なものについてはバウンディングスフィアを使ってシーンのボックスを蓄積する。ジオメトリーがない場合は `false` を返す。 |
| `void dibujarGeometria(MeshRenderer & meshRenderer,const glm::mat4 & matriz,const ProyectorSombra & proyector,FiltroGeometria filtro=FiltroGeometria::Todas)` | アクティブなマップに、ライトの範囲に接するフィルター済みジオメトリの深度を、設定に応じた距離による LOD とインスタンシングで描画し、アニメーターを描画済みとしてマークして、地形を描画する。いずれかの描画に失敗した場合、マップは不完全としてマークされる。 |
| `FirmaSombra firmaDe(const ProyectorSombra & proyector,const MapaSombras::Mapa & mapa,FiltroGeometria filtro=FiltroGeometria::Todas) const` | マップのテクスチャ、解像度、種類、ライトの位置と到達範囲、その行列、およびその範囲に接するフィルター済みの各メッシュまたは地形から、マップの署名を計算する。ボーンを持つメッシュは署名を無効にする。 |

#### `struct Rendering::PasadaSombras::Entrada`

シャドウパスの入力データ。所有者オブジェクトを伴うライト、シーンのオブジェクトのリスト、asset マネージャ、地形レンダラー、カメラの位置と前方、復元用のウィンドウのフレームバッファのサイズを持つ。

#### `struct Rendering::PasadaSombras::Geometria`

ワールドに配置済みの、シャドウを投影するオブジェクトのメッシュ。モデル行列、バウンディングボックス、ある場合はボーン行列とアニメーター、静的かどうかを持つ。

#### `enum Rendering::PasadaSombras::FiltroGeometria`

描画またはシグネチャ計算の対象とするジオメトリの選択：`Todas`、`SoloEstaticas` または `SoloDinamicas`。

#### `struct Rendering::PasadaSombras::GeometriaTerreno`

モデル行列とワールド内のボックスを伴う、シャドウを投影する地形。

#### `struct Rendering::PasadaSombras::CajaCacheMalla`

メッシュのキャッシュされたローカルボックスと、その無効化に使われる頂点数とジオメトリのリビジョン。

### [`Rendering/Sombras/PasadaSombras.cpp`](../../FunshiEngineGL/src/Rendering/Sombras/PasadaSombras.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `TipoLuzProyector tipoDe(int tipoLuz)` | `LightData` のライトの種類（0 は方向ライト、2 はスポット、それ以外はポイントライト）を `TipoLuzProyector` に変換する。 |
| `bool objetoEstaticoParaSombra(GameObject * obj,const Mesh * malla,bool tieneHuesos)` | オブジェクトをシャドウにおいて静的として扱える場合に `true` を返す。ボーンも変更されたジオメトリーもないメッシュを持ち、アニメーターがなく、その `RigidBody` が正の質量を持たず、自身にも祖先にもスクリプトがないことが条件である。 |

### [`Rendering/Sombras/UniformsSombras.h`](../../FunshiEngineGL/src/Rendering/Sombras/UniformsSombras.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void configurarSamplers(ShaderProgram & shader)` | プログラムを有効にし、サンプラー `uShadowMap<s>` にユニット 4〜7、`uShadowCube<s>` にユニット 8〜11 を割り当てる。 スロットごとの location はプログラムごとに 1 回解決する。 |
| `void subir(ShaderProgram & shader,const std::vector<ProyectorSombra> & proyectores)` | プログラムをアクティブにし、`uShadowCount` と、各スロットについて行列、cubemap かどうか、ライトのインデックス、バイアス、強さ、テクセルサイズ、ワールドでのテクセル、視野のタンジェント、ライトの位置、到達距離をアップロードする。 スロットごとの location はプログラムごとに 1 回解決する。 |
| `void enlazarTexturas(Backend::IRenderBackend & backend,const std::vector<ProyectorSombra> & proyectores)` | 各プロジェクターのテクスチャをそのユニットにバインドする。キューブマップはユニット 8 にスロットを加えた位置、2D はユニット 4 にスロットを加えた位置である。テクスチャを持たないものはスキップする。 |

### [`Rendering/Sombras/UniformsSombras.cpp`](../../FunshiEngineGL/src/Rendering/Sombras/UniformsSombras.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `int cantidadSlots(const std::vector<ProyectorSombra> & proyectores)` | `kMaxProyectoresSombra` に制限した投影器の数を返す。 |
| `void nombre(char * destino,std::size_t tam,const char * formato,int indice)` | インデックスで書式化した uniform の名前を `destino` に書き込む。 |

## Rendering/Terreno

距離に応じた連続的な詳細度（CDLOD）による `Terreno` コンポーネントのレンダリング。`QuadtreeTerreno` は CPU 上で描画する heightmap のノードをジオモーフィング付きで選択し、`TerrenoRenderer` は各地形の heightmap、splatmap、穴のマスク、レイヤーのテクスチャを GPU 上に保持し、リビジョンまたは領域ごとに更新して、色とシャドウのジオメトリを描画する。

### [`Rendering/Terreno/QuadtreeTerreno.h`](../../FunshiEngineGL/src/Rendering/Terreno/QuadtreeTerreno.h)

#### `struct Rendering::Cdlod::NodoSeleccionado`

描画対象として選ばれた四分木のノード。ハイトマップのセル単位のコーナーと辺の長さ、詳細度（0 が最も細かい）、描画する象限（-1 はノード全体、0 から 3 は 4 分の 1）を持つ。

#### `struct Rendering::Cdlod::ParametrosSeleccion`

ノード選択のパラメータ。地形のローカル空間におけるカメラの位置、フラスタムでノードをカリングするかどうか、フラスタムの 6 平面、最初のレベルの基準範囲（0 は安全な最小値を使用）を持つ。

#### `class Rendering::Cdlod::QuadtreeTerreno`

GPU にアクセスしない、解像度 2^n + 1 のハイトマップの CDLOD 四分木。レベルごとに各ノードの高さの境界を保持し、各レベルの到達範囲とジオモーフィングの区間を計算し、カメラまでの距離とフラスタムに応じて描画するノード（全体または象限単位）を選択する。

| 関数 | 説明 |
|---|---|
| `bool construir(int resolucion,const std::vector<std::uint16_t> & alturas,float escalaAltura,float pasoX,float pasoZ)` | 16 ビットの高さから四分木を構築する。レベル数と葉の高さの範囲を計算し、それらを上位のレベルへ統合する。解像度が少なくとも `kCeldasGrilla` セルを持つ 2^n + 1 でない場合、または高さの数が一致しない場合は `false` を返す。 |
| `void actualizarRegion(int x0,int z0,int x1,int z1,const std::vector<std::uint16_t> & alturas)` | 指定された頂点の矩形に触れる葉と、すべてのレベルにわたるその祖先の高さの境界を再計算する。四分木が有効でない場合、または高さのデータが想定サイズでない場合は何もしない。 |
| `bool valido() const` | quadtree が少なくとも 1 レベルで構築されたかどうかを示す。 |
| `int niveles() const` | 詳細レベルの数を返す。 |
| `int resolucion() const` | 構築に使用した heightmap の解像度を返す。 |
| `float rangoBaseMinimo() const` | レベルがつながる最小のベース範囲を返す。レベル 1 のノードの 3D 対角線（地形の全高を含む）に 5 % のマージンを加えたものである。quadtree が有効でない場合は 1 を返す。 |
| `float rango(int nivel,float rangoBase) const` | レベルの到達距離を返す。`rangoBase` と最小ベース範囲の大きい方に 2^nivel を掛けた値である。 |
| `void morph(int nivel,float rangoBase,float & inicio,float & fin) const` | レベルのジオモーフィング区間の距離を `inicio` と `fin` に計算する。区間はそのレベルの到達距離で終わり、前のレベルの到達距離と自身の到達距離の間の 66 % の位置から始まる。最上位のレベルには到達不能な距離が設定される。 |
| `void seleccionar(const ParametrosSeleccion & parametros,std::vector<NodoSeleccionado> & salida) const` | `salida` を空にし、ルートノードから走査して、パラメータに応じて描画するノードまたは象限で埋める。quadtree が有効でない場合は何も追加しない。 |
| `void cajaNodo(int nivel,int x0,int z0,glm::vec3 & minimo,glm::vec3 & maximo) const` | セル（`x0`、`z0`）から始まる指定レベルのノードの、ローカル空間における軸平行ボックスを、ノードの最小と最大の高さを使って計算する。 |
| `static void extraerPlanos(const glm::mat4 & clipDesdeLocal,glm::vec4 planos[6])` | 射影 × ビュー × モデル行列から、ローカル空間における視錐台の正規化された 6 つの平面を抽出する。`ax + by + cz + d >= 0` であれば点は内側にある。 |
| `int nodosPorLado(int nivel) const` | そのレベルの一辺あたりのノード数を返す。 |
| `int tamanoNodo(int nivel) const` | そのレベルのノードの 1 辺のセル数、すなわち `kCeldasGrilla` × 2^nivel を返す。 |
| `void calcularHoja(int ix,int iz,const std::vector<std::uint16_t> & alturas)` | 葉（`ix`、`iz`）の高さを縁を含めて走査し、ワールド単位にスケールした最小と最大の高さを保存する。 |
| `void combinar(int nivel,int ix,int iz)` | 指定したレベルのノードの高さの範囲を、その 4 つの子の最小値と最大値として計算する。 |
| `void seleccionarNodo(const ParametrosSeleccion & p,float rangoBase,int nivel,int ix,int iz,std::vector<NodoSeleccionado> & salida) const` | ノードを再帰的に選択する。frustum の外にあれば破棄し、リーフである場合やカメラが下位レベルの範囲に届かない場合はノード全体を追加する。そうでなければ範囲内の子へ降りていき、その範囲外にある可視の子を親の象限として追加する。 |
| `bool enFrustum(const ParametrosSeleccion & p,int nivel,int x0,int z0) const` | 各平面に対して最も内側の頂点をテストし、ノードのボックスが少なくとも一部でも視錐台内にあるかどうかを示す。視錐台を使用しない場合は `true` を返す。 |
| `bool tocaEsfera(int nivel,int x0,int z0,const glm::vec3 & centro,float radio) const` | ノードのボックスが `centro` と `radio` の球と交差するかを示す。 |

#### `struct Rendering::Cdlod::QuadtreeTerreno::Limites`

四分木のノードの最小と最大の高さ（ワールド単位）。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void construirGrilla(std::vector<float> & posiciones,std::vector<unsigned int> & indices)` | すべてのノードに共通のグリッドを生成する。[0, 1] の範囲にある (`kCeldasGrilla` + 1)² 個の頂点 (x, 0, z) と、(x, z) から (x + 1, z + 1) への対角線を持つ三角形であり、インデックスは象限ごとにまとめられる。 |
| `void rangoCuadrante(int cuadrante,unsigned int & inicio,unsigned int & cantidad)` | 象限 0 から 3 に対するグリッドのインデックス範囲を `inicio` と `cantidad` に返す。それ以外の値の場合はグリッド全体を返す。 |

### [`Rendering/Terreno/QuadtreeTerreno.cpp`](../../FunshiEngineGL/src/Rendering/Terreno/QuadtreeTerreno.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool esPotenciaDeDos(int n)` | `n` が正の 2 のべき乗であるかどうかを示す。 |

### [`Rendering/Terreno/TerrenoRenderer.h`](../../FunshiEngineGL/src/Rendering/Terreno/TerrenoRenderer.h)

#### `class Rendering::TerrenoRenderer`

CDLOD で `Terreno` コンポーネントを描画する。地形ごとに、GPU 上の R16 ハイトマップ、RGBA8 の splatmap のレイヤーテクスチャ、穴のマスク、レイヤーのテクスチャと法線の配列、レイヤーデータのテーブルを、CPU 上の四分木とともに保持する。対応するリビジョンが変わったときのみ更新し、`MeshRenderer` のライティング、シャドウ、フォグを使用する。

| 関数 | 説明 |
|---|---|
| `TerrenoRenderer()` | デフォルトコンストラクタ。バックエンドなし、shader も地形も読み込まれていない。 |
| `~TerrenoRenderer()` | デストラクター。`clearCache()` を呼び出して、地形とグリッドのメッシュの GPU リソースを解放する。 |
| `TerrenoRenderer(const TerrenoRenderer &) = delete` | 削除されたコピーコンストラクタ。`TerrenoRenderer` はコピーできない。 |
| `TerrenoRenderer & operator =(const TerrenoRenderer &) = delete` | 削除されたコピー代入演算子。`TerrenoRenderer` はコピーできない。 |
| `void setBackend(Backend::IRenderBackend & backend)` | テクスチャとメッシュの作成および描画に使うレンダーバックエンドを設定する。 |
| `void setGestorShaders(GestorShaders * gestor)` | shader `terreno` と `terreno_profundidad` の取得元となるマネージャーを設定する。 |
| `void setTextureManager(TextureManager * manager)` | レイヤーの画像をロードするテクスチャマネージャーを設定する。 |
| `void iniciarFrame()` | フレームカウンターを増やし、120 フレームを超えて描画されていない地形の GPU リソースを解放する。描画前にフレームごとに 1 回呼び出す必要がある。 |
| `bool dibujar(const Terreno & terreno,const float modelo[16],const float view[16],const float projection[16],MeshRenderer & entorno)` | GPU を地形と同期し、カメラから見える CDLOD ノードを選択し、`MeshRenderer` の環境（該当する場合はノードごとのライト）、テクスチャ、ブラシを適用して、共有グリッドで各ノードまたは象限を描画する。データ、shader、または GPU リソースがない場合は `false` を返す。 バックエンドがインスタンス化に対応し、ノードごとのライトがない場合、同じインデックス範囲の連続したノードを 1 回のインスタンス描画にまとめる（`dibujarNodosInstanciados`）。それ以外は 1 つずつ描く。 |
| `bool dibujarProfundidad(const Terreno & terreno,const float modelo[16],const glm::mat4 & matrizLuz,const glm::vec3 & camaraMundo,bool esCubo,const glm::vec3 & posicionLuz,float alcance)` | shader `terreno_profundidad` を使って、バインドされたシャドウマップに地形の深度を描画する。ノードはビューのカメラと `matrizLuz` の視錐台で選択する。ポイントライトのキューブでは、距離を到達範囲で割った値を書き込む。shader またはデータが欠けている場合は `false` を返す。 バックエンドがインスタンス化に対応していれば、`dibujar` と同様にノードをまとめる。 |
| `void setPincel(const Terreno * terreno,const glm::vec3 & centroLocal,float radio,const glm::vec3 & color)` | 指定された地形の上に描画するエディターのブラシのリングを、ローカル空間の中心、半径（0 で非表示）、色とともに設定する。 |
| `std::size_t nodosDibujados() const` | 最後の `dibujar` 呼び出しで選択されたノードの数を返す。 |
| `void clearCache()` | すべての地形の GPU リソース、キャッシュされたレイヤー画像、失敗したテクスチャのリスト、グリッドのメッシュを解放する。 |
| `bool inicializar()` | まだ存在しない場合、shader `terreno` を取得し、CDLOD グリッドのメッシュを作成する。バックエンドまたは shader マネージャーがない場合、あるいは shader を取得できなかった場合は `false` を返す。後者の場合は記録され、再試行しない。 |
| `GpuTerreno * sincronizar(const Terreno & terreno)` | 地形の高さ、ペイント、レイヤー、穴のリビジョンに応じて GPU 上のコピーを更新する。可能な場合は変更された領域のみをアップロードし、高さ全体が変わった場合は quadtree を再構築する。GPU のエントリを返し、heightmap がない場合や quadtree を構築できなかった場合は `nullptr` を返す。 |
| `void subirRegion(GpuTerreno & gpu,const Terreno & terreno,MapaTerreno mapa,const RegionTerreno & region)` | 指定されたマップの変更された矩形のみを GPU にアップロードする。対象は高さ（quadtree も更新する）、ペイント（1 テクセルのマージン付きで splatmap の解像度に変換する）、または穴（領域内に頂点を持つセル）である。 |
| `void subirPintura(GpuTerreno & gpu,const Terreno & terreno)` | splatmap 全体を、4 チャンネルのグループごとに 1 レイヤーを持つ RGBA8 のレイヤー付き 2D テクスチャにアップロードする。解像度やグループ数が変わった場合は再作成する。データのサイズが整合しない場合は何もしない。 |
| `void subirPinturaRegion(GpuTerreno & gpu,const Terreno & terreno,int x0,int z0,int x1,int z1)` | splatmap テクスチャの各レイヤーに、テクセルの矩形 [`x0`, `x1`] x [`z0`, `z1`] をアップロードする。 |
| `void subirCapas(GpuTerreno & gpu,const Terreno & terreno)` | レイヤーのディフューズテクスチャと法線テクスチャの配列（パスの重複なし、最大のものの辺長に最大 2048 までリサンプリングし、ミップマップ付き）と、色、テクスチャのインデックス、サイズ、法線のインデックスと強さ、タイリング防止を含む 3 行 RGBA8 のレイヤーテーブルを再作成する。 |
| `std::shared_ptr<const Image> imagenCapa(const std::string & ruta)` | そのパスのレイヤーテクスチャの画像を、パスごとにキャッシュして返す。パスが空の場合、テクスチャマネージャーがない場合、または読み込みに失敗した場合（パスは失敗としてマークされ、エラーが記録される）は `nullptr` を返す。 |
| `void dibujarNodosInstanciados(ShaderProgram & s,const Cdlod::QuadtreeTerreno & quadtree,const std::vector<Cdlod::NodoSeleccionado> & nodos,float rangoBase)` | 使用中のプログラムでノードを描く。`agruparTramosIguales` でシーケンスをインデックス範囲ごとに分け、2 つ以上のノードの区間を 1 回のインスタンス描画で描く。各コピーの行列の列 0 に `uNodo`、列 1 に `uMorph` を入れる。単独のノードは uniform で描く。コピーは `nodos` の順にラスタライズされ、`uInstanciado` は 0 に戻る。 |

### [`Rendering/Terreno/TerrenoRendererCapas.cpp`](../../FunshiEngineGL/src/Rendering/Terreno/TerrenoRendererCapas.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::vector<std::uint8_t> grupo(const funshi::assets::DatosTerrenoAsset & datos,int g,int x0,int z0,int x1,int z1)` | スプラットマップから矩形 [`x0`, `x1`] x [`z0`, `z1`] のチャンネル 4g から 4g+3 を、連続した RGBA ピクセルとして抽出する。 |
| `std::vector<std::uint8_t> remuestrear(const Image & img,int lado)` | RGBA 画像をバイリニア補間で `lado` x `lado` にリサンプリングし、端はタイル状に繰り返す。すでにそのサイズであればそのままコピーする。 |

### [`Rendering/Terreno/TerrenoRendererDetalle.h`](../../FunshiEngineGL/src/Rendering/Terreno/TerrenoRendererDetalle.h)

#### `struct Rendering::TerrenoRenderer::GpuTerreno`

地形の GPU リソース。高さ、穴、レイヤーテーブルのテクスチャ、splatmap とレイヤーのテクスチャと法線の配列、解像度、各マップのアップロード済みリビジョン、最後に描画したフレーム、CDLOD 四分木を持つ。

| 関数 | 説明 |
|---|---|
| `~GpuTerreno()` | デストラクター。地形の有効な 2D テクスチャとテクスチャ配列をバックエンドで破棄する。 |
| `void subir(Backend::Handle & textura,const Backend::Image2D & img)` | handle が無効な場合は画像で 2D テクスチャを作成し、すでに存在する場合はその内容を更新する。 |

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline Image2D imagen(int ancho,int alto,const void * pixels,TextureFormat formato,TextureFilter filtro)` | 指定したサイズ、ピクセル、フォーマット、フィルターと、端をクランプした境界（`clampToEdge`）で `Image2D` 記述を組み立てる。 |
| `template<typename T> std::vector<T> recorte(const std::vector<T> & origen,int lado,int componentes,int x0,int z0,int ancho,int alto)` | 1 行あたり `lado` ピクセル、1 ピクセルあたり `componentes` 個の値を持つ画像から、(`x0`, `z0`) から始まる `ancho` × `alto` ピクセルの矩形を新しいベクターにコピーする。 |

## Rendering/Texturas

エンジンの画像の GPU 側の対応物。`TextureGL` は注入されたレンダーバックエンドを介して CPU の `Image` を 2D テクスチャとしてアップロードし、破棄時に解放する。レンダラーは画像の同一性によってそれをキャッシュする。

### [`Rendering/Texturas/TextureGL.h`](../../FunshiEngineGL/src/Rendering/Texturas/TextureGL.h)

#### `class TextureGL`

`Rendering::Backend::IRenderBackend` の不透明なハンドルを RAII で所有する GPU 上の 2D テクスチャ。フィルタ、境界モード、ミップマップを設定可能な RGBA8 の `Image` から作成される。コピーはできないがムーブは可能である。レンダラーは画像の識別ごとにキャッシュする。

| 関数 | 説明 |
|---|---|
| `void destroy()` | バックエンドにテクスチャがあれば破棄し、ハンドルを無効にして幅と高さを 0 にする。 |
| `explicit TextureGL(Rendering::Backend::IRenderBackend & backend)` | 指定されたバックエンドに関連付けられた空の（未アップロードの）テクスチャを構築する。 |
| `~TextureGL()` | アップロード済みであれば GPU テクスチャを破棄する。 |
| `TextureGL(const TextureGL &) = delete` | 削除されたコピーコンストラクタ。`TextureGL` はコピーできない。 |
| `TextureGL & operator =(const TextureGL &) = delete` | 削除されたコピー代入演算子。`TextureGL` はコピーできない。 |
| `TextureGL(TextureGL && other)` | ムーブコンストラクタ。`other` からバックエンド、ハンドル、寸法を引き継ぎ、移動元をテクスチャなしの状態にする。 |
| `TextureGL & operator =(TextureGL && other)` | ムーブ代入。自身のテクスチャを破棄し、`other` のバックエンド、ハンドル、寸法を引き取って、引き取り元をテクスチャのない状態にする。 |
| `void upload(const Image & image,Rendering::Backend::TextureFilter filter=Rendering::Backend::TextureFilter::Linear,bool clampToEdge=false,bool generateMipmaps=false)` | `image` のピクセル、指定されたフィルタ、境界モード（`clampToEdge`）、ミップマップ生成の設定で新しいテクスチャをバックエンドに作成し、現在のテクスチャを置き換える。画像が空の場合は何もしない。バックエンドが失敗した場合、テクスチャはアップロードされないままになる。 |
| `bool isUploaded() const` | GPU 上に有効なテクスチャがある場合に `true` を返す。 |
| `int getWidth() const` | アップロードされたテクスチャの幅を返す。なければ 0 を返す。 |
| `int getHeight() const` | アップロードされたテクスチャの高さを返す。ない場合は 0 を返す。 |
| `void bindUnit(int unit) const` | バックエンドを通じてテクスチャユニット `unit` にテクスチャをバインドする。アップロードされていない場合は何もしない。 |

## Rendering/UI

3D シーン内でのカメラモードとワールドモードのインターフェース Canvas のレンダリング。配置済みのウィジェットを CPU で平面上のテクスチャ付き三角形に変換し、TTF フォントから SDF グリフのアトラスを生成し、変更されたときにのみ再アップロードされる GPU バッチでジオメトリを描画する。

### [`Rendering/UI/AtlasFuente.h`](../../FunshiEngineGL/src/Rendering/UI/AtlasFuente.h)

#### `class AtlasFuente`

符号付き距離場（SDF）を持つ TTF フォントのグリフアトラス。CPU 上で 1 ピクセルあたり 1 バイトで生成され、各グリフの寸法を持つ。どの距離でも鮮明に表示される、カメラモードとワールドモードの Canvas のテキストが使用する。描画側が画像を GPU に一度だけアップロードする。

| 関数 | 説明 |
|---|---|
| `bool cargar(const std::string & rutaTtf,float tamanoBase=48.0f,int margen=8)` | `rutaTtf` の TTF ファイルを読み込み、`cargarDesdeMemoria` でアトラスを構築する。ファイルを読めない場合、または有効なフォントでない場合は `false` を返す。 |
| `bool cargarDesdeMemoria(const std::vector<unsigned char> & ttf,float tamanoBase=48.0f,int margen=8)` | TTF フォントのバイト列からアトラスを構築する。フォントに含まれる `codigosDelAtlas` の各コードについて基準サイズ（最小 8）とマージン（最小 1）で SDF を生成し、固定幅で高さが 2 のべき乗の画像上に行単位で配置し、テクスチャ座標を計算する。データが空の場合、またはフォントでない場合は `false` を返す。 |
| `bool valido() const` | アトラスが生成済みのピクセルを持つかどうかを示す。 |
| `const Glifo * glifo(std::uint32_t codigo) const` | 指定した Unicode コードポイントのグリフを返す。フォントにない場合は `'?'` のグリフを返し、それも存在しない場合は `nullptr` を返す。 |
| `float tamanoBase() const` | アトラスの生成に使った行の高さをピクセル単位で返す。 |
| `float ascenso() const` | 行の上端からベースラインまでの距離をピクセル単位で返す。 |
| `int ancho() const` | アトラス画像の幅をピクセル単位で返す。 |
| `int alto() const` | アトラス画像の高さをピクセル単位で返す。 |
| `const std::vector<unsigned char> & pixeles() const` | アトラス画像のピクセルを返す。1 ピクセルあたり距離 1 バイトである。 |
| `std::vector<std::uint32_t> codigos() const` | アトラスに含まれる Unicode コードを昇順に並べて返す。 |
| `float anchoTexto(const std::string & textoUtf8,float tamano) const` | サイズ `tamano` で描画した UTF-8 テキストの最初の行のピクセル幅を、スケールしたグリフの送り幅を合計して返す。 |
| `static std::uint32_t siguienteCodigo(const std::string & texto,std::size_t & i)` | 位置 `i` から UTF-8 テキストの次の Unicode コードポイントをデコードし、`i` を進める。先頭バイトが無効な場合、シーケンスが途中で切れている場合、または継続バイトが不正な場合は U+FFFD を返す。 |

#### `struct AtlasFuente::Glifo`

基準サイズのピクセル単位でのグリフの寸法。ペンの送り幅、Y が下向きのベースラインに対するボックス（SDF のマージンを含む）、アトラス内のテクスチャ座標、可視かどうか（空白にはピクセルがない）を持つ。

### [`Rendering/UI/AtlasFuente.cpp`](../../FunshiEngineGL/src/Rendering/UI/AtlasFuente.cpp)

#### `struct AtlasFuente::cargarDesdeMemoria::Mapa`

生成されたグリフの SDF を持つ `cargarDesdeMemoria` のローカル構造体。Unicode コード、サイズ、オフセット、stb_truetype が返したピクセルへのポインタを持つ。

#### `struct AtlasFuente::cargarDesdeMemoria::Lugar`

アトラス画像内のグリフのピクセル単位の位置（x, y）を持つ `cargarDesdeMemoria` のローカル構造体。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::vector<std::uint32_t> codigosDelAtlas()` | アトラスに含める Unicode コードのリストを返す。印字可能な ASCII（0x20–0x7E）、Latin-1（0xA0–0xFF）、およびいくつかの約物（引用符、ダッシュ、三点リーダー、中黒、ユーロ記号）である。 |

### [`Rendering/UI/CanvasRenderer3D.h`](../../FunshiEngineGL/src/Rendering/UI/CanvasRenderer3D.h)

#### `class Rendering::CanvasRenderer3D`

3D シーン内のカメラモードとワールドモードの Canvas のレンダラー。`GeometriaCanvas` のジオメトリを、パーティクルの形式でトラックごとに 1 つずつバックエンドのバッチにアップロードし、各 Canvas のバッチをフレーム間で保持して、変更されたときのみ更新する。shader `ui3d` を使い、アルファブレンド、深度テストあり、深度書き込みなしで描画する。

| 関数 | 説明 |
|---|---|
| `CanvasRenderer3D()` | デフォルトコンストラクタ。 |
| `~CanvasRenderer3D()` | デストラクター。`destruir` を呼び出して GPU のすべてのリソースを解放する。 |
| `CanvasRenderer3D(const CanvasRenderer3D &) = delete` | 削除されたコピーコンストラクタ。`CanvasRenderer3D` はコピーできない。 |
| `CanvasRenderer3D & operator =(const CanvasRenderer3D &) = delete` | 削除されたコピー代入演算子。`CanvasRenderer3D` はコピーできない。 |
| `void setBackend(Backend::IRenderBackend & backend)` | バッチとテクスチャの作成、更新、描画に使うレンダーバックエンドを割り当てる。 |
| `void setGestorShaders(GestorShaders * gestor)` | shader `ui3d` の取得元となる shader マネージャーを割り当てる。 |
| `void setTextureManager(TextureManager * manager)` | ウィジェットの画像のロード元となるテクスチャマネージャーを割り当てる。 |
| `const AtlasFuente * atlas()` | テキストのアトラスを返す。初回はエンジンの Noto Sans フォントで構築する。フォントが見つからなかった場合、または生成できなかった場合は `nullptr` を返す。 |
| `void dibujar(const void * clave,const void * vista,const std::vector<GeometriaCanvas::Tramo> & tramos,const float view[16],const float projection[16])` | ペア (`clave`, `vista`) で識別される Canvas の区間を描画する。区間ごとにバッチを再利用または作成し、変更されたものだけを再アップロードし、余ったものを解放して、対応するテクスチャをバインドしながら各区間を色、画像、またはテキストのモードで描画する。ブレンドと深度書き込みの状態を変更し、終了時に復元する。 |
| `void finFrame()` | フレームを締めくくる。`kFramesSinUso` フレームを超えて描画されていない Canvas のバッチを解放し、フレームカウンターを増やす。 |
| `void limpiarEscena()` | shader とフォントのアトラスは維持したまま、すべての Canvas のバッチを解放し、画像のキャッシュと失敗した画像のリストを空にする。 |
| `void destruir()` | すべてのバッチ、画像キャッシュ、アトラスのテクスチャ、shader を解放する。 |
| `bool inicializar()` | 初回に shader マネージャーから shader `ui3d` を取得する。shader が利用可能であれば `true` を返し、バックエンドまたはマネージャーがない場合や取得に失敗した場合は `false` を返す。失敗した場合は再試行しない。 |
| `bool enlazarImagen(const std::string & ruta)` | テクスチャマネージャーで `ruta` の画像を読み込み、初回に GPU にアップロードし（画像インスタンスごとにキャッシュ）、ユニット 0 にバインドする。パスが空の場合、依存関係が欠けている場合、または読み込みに失敗した場合は `false` を返す。失敗した画像は再試行しない。 |
| `bool enlazarAtlas()` | 初回はバックエンドでテキストアトラスの R8 テクスチャを作成し、ユニット 0 にバインドする。アトラスやバックエンドがない場合、またはテクスチャを作成できなかった場合は `false` を返す。 |
| `void liberar(Entrada & entrada)` | 指定したエントリーのバッチをバックエンドで破棄し、そのリストを空にする。 |

#### `struct Rendering::CanvasRenderer3D::Lote`

トラックの GPU バッチ。バックエンドのハンドル、頂点数、変更の検出に使われるアップロード済みデータのコピーを持つ。

#### `struct Rendering::CanvasRenderer3D::Entrada`

Canvas のバッチと、それが最後に描画されたフレームの番号。

### [`Rendering/UI/GeometriaCanvas.h`](../../FunshiEngineGL/src/Rendering/UI/GeometriaCanvas.h)

#### `enum GeometriaCanvas::TipoTramo`

Canvas のジオメトリのトラックの描画状態：`Color`（単色）、`Imagen`（ファイルのテクスチャ）または `Texto`（グリフアトラス）。

#### `struct GeometriaCanvas::Tramo`

同じ状態で連続して描画される Canvas の三角形の列。トラックの種類、画像のパス（`Imagen` の場合のみ）、9 個の float（位置、テクスチャ座標、RGBA カラー）からなる頂点を持つ。

| 関数 | 説明 |
|---|---|
| `std::size_t cantidadVertices() const` | トラックの頂点数（float の数を 9 で割ったもの）を返す。 |

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::vector<Tramo> construir(const LienzoUI & lienzo,const SistemaUI * sistema,const PlanoCanvas & plano,const AtlasFuente * atlas)` | レイアウト計算済みのキャンバスのジオメトリ区間を、指定した平面上に構築する。パネルは矩形として、画像、ラベル、ボタンは `sistema`（null でもよい）が提供するマウスの状態に応じた色で構築する。有効なアトラスがない場合はテキストを生成しない。平面が無効な場合は空のリストを返す。 |
| `std::vector<std::string> lineas(const std::string & texto,float tamano,float anchoMaximo,const AtlasFuente & atlas)` | 改行でテキストを行に分割し、`anchoMaximo` が正の場合は、その幅を超えないよう各段落を単語単位で折り返す。幅より長い単語はその行に単独で置かれる。 |

### [`Rendering/UI/GeometriaCanvas.cpp`](../../FunshiEngineGL/src/Rendering/UI/GeometriaCanvas.cpp)

#### `class GeometriaCanvas::(無名)::Constructor`

ジオメトリのトラックの内部アキュムレータ。Canvas のピクセル座標をその平面上に投影しながら、最後のトラックが同じ種類とテクスチャであればそこに quad を追加し、そうでなければ新しいトラックを開く。

| 関数 | 説明 |
|---|---|
| `explicit Constructor(const PlanoCanvas & plano)` | コンストラクタ。quad が投影される Canvas の平面への参照を保存する。 |
| `void tramo(TipoTramo tipo,const std::string & ruta=std::string ())` | 最後の範囲がすでに同じ種類と同じパスを持つ場合を除き、指定された種類とテクスチャパスで新しい範囲を開く。 |
| `void quad(float x0,float y0,float x1,float y1,float u0,float v0,float u1,float v1,const ColorUI & c)` | Canvas のピクセル単位の矩形 (`x0`, `y0`)–(`x1`, `y1`) を平面に投影した 2 つの三角形を、指定したテクスチャ座標と色 `c` で現在の区間に追加する。空の矩形や完全に透明な色は無視する。 |
| `std::vector<Tramo> tomar()` | 頂点を持たない範囲を削除し、累積した範囲のリストをコンストラクターの外へムーブして返す。 |
| `void vertice(const glm::vec3 & p,float u,float v,const ColorUI & c)` | 現在の範囲に、位置、テクスチャ座標、RGBA 色からなる 9 個の float の頂点を追加する。 |

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `ColorUI multiplicarAlfa(ColorUI c)` | RGBA の 4 つの成分を [0, 1] に切り詰めた色のコピーを返す。 |
| `void texto(Constructor & c,const AtlasFuente & atlas,const WidgetUI & w,const RectUI & r,bool esBoton)` | アトラス上でウィジェットのテキストの quad を生成する。テキストを行に分割し（オプションで幅に合わせて折り返す）、種類（ボタンまたはラベル）、水平方向の配置、垂直方向の中央揃えに応じてブロックを矩形内に配置し、テキストの範囲内の表示されるグリフごとに 1 つの quad を追加する。 |
| `void imagen(Constructor & c,const std::string & ruta,const RectUI & r,const ColorUI & color)` | 指定したパスの画像区間に、矩形を覆うクアッドを、テクスチャ座標を上下反転し指定した色で追加する。 |
| `void rectangulo(Constructor & c,const RectUI & r,const ColorUI & color)` | 単色の区間に、指定した色で矩形を覆うクアッドを追加する。 |
