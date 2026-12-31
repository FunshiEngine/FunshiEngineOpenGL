# API リファレンス — Assets

[Español](Assets.md) · [English](Assets.en.md) · [Português](Assets.pt.md) · [Русский](Assets.ru.md) · [Deutsch](Assets.de.md) · **日本語**

OpenGL に依存せずに、CPU 上でプロジェクトのリソースをロード、キャッシュ、記述する。メッシュ（`Mesh`、`AssetManager`、`AssimpMeshLoader`）、画像（`Image`、`TextureManager`、`StbImageLoader`）、tileset、幾何プリミティブ、編集可能なスプライトキャンバスを扱う。パスのユーティリティ（`AssetPath`）、種類によるファイルの分類（`TiposArchivo`）、およびリソースが欠けている場合やロードできない場合に投げられる例外を含む。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## [`Assets/AssetException.h`](../../FunshiEngineGL/src/Assets/AssetException.h)

### `class AssetNotFoundException`

存在しない、または特定できない asset が要求されたときに送出される `RuntimeException` 派生の例外（例：loader が登録されていない状態での `AssetManager::getMesh`）。

| 関数 | 説明 |
|---|---|
| `explicit AssetNotFoundException(const std::string & assetPath)` | メッセージ "Asset no encontrado: " に `assetPath` を続けたものと、型名 `AssetNotFoundException` で例外を構築する。 |

### `class AssetLoadException`

asset は特定できたがその読み込みに失敗した（ファイル破損、非対応形式、空のジオメトリ）ことを示す `RuntimeException` 派生の例外。

| 関数 | 説明 |
|---|---|
| `explicit AssetLoadException(const std::string & assetPath,const std::string & detail="")` | メッセージ "No se pudo cargar el asset '<ruta>'" で例外を構築し、`detail` が空でない場合はその後に ": " と詳細を付加する。 |

## [`Assets/AssetPath.h`](../../FunshiEngineGL/src/Assets/AssetPath.h)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline std::string normalize(std::string path)` | パスを正規化する。`\` を `/` に変換し、連続するスラッシュをまとめ、末尾のスラッシュを除く。UNC プレフィックス `//` とドライブのルート `C:/` は保持する。プレフィックス `\\?\` または `\\.\` を持つパスはそのまま返す。 |
| `inline std::string lowercase(std::string s)` | すべての文字を `std::tolower` で小文字に変換した文字列のコピーを返す。 |
| `inline std::string extension(const std::string & path)` | 正規化したパスの拡張子を、ドットなしの小文字（例えば `obj`）で返す。最後の構成要素にドットがない場合は空文字列を返す。 |
| `inline bool hasExtension(const std::string & path,const std::string & ext)` | `path` の拡張子が大文字と小文字を区別せずに `ext` と一致する場合に `true` を返す。 |
| `inline std::string join(const std::string & base,const std::string & rel)` | `/` を挿入してベースパスと相対パスを連結し、結果を正規化する。どちらかが空の場合は、もう一方を正規化して返す。 |
| `inline bool isAbsolute(const std::string & path)` | `std::filesystem::path::is_absolute` に従い、正規化したパスが絶対パスの場合に `true` を返す。 |
| `inline std::string basename(const std::string & path)` | パスの最後の要素の名前を拡張子なしで返す（例：`models/cubo.obj` は `cubo` になる）。 |

## [`Assets/Imagenes/Image.h`](../../FunshiEngineGL/src/Assets/Imagenes/Image.h)

### `struct Image`

OpenGL に依存しない、CPU 上でデコードされた画像。幅、高さ、チャンネル数（常に 4、RGBA8）、ピクセルのベクトルを持つ。`ITextureLoader` が生成し、`TextureManager` がマテリアル間で共有し、レンダラーが `TextureGL` として GPU にアップロードする。各インスタンスは一意の `idInstancia` を持つ。

| 関数 | 説明 |
|---|---|
| `static std::uint64_t generarIdInstancia()` | 1 から始まる静的なアトミックカウンターから取得した、新しい `Image` インスタンス用の一意で増加する識別子を返す。 |
| `bool isEmpty() const` | 画像にピクセルがない場合に `true` を返す。 |

## [`Assets/Imagenes/LienzoSprite.h`](../../FunshiEngineGL/src/Assets/Imagenes/LienzoSprite.h)

### `struct ColorPixel`

`LienzoSprite` が使用するチャンネルあたり 8 ビットの RGBA カラー。デフォルトは不透明な白（255, 255, 255, 255）。

| 関数 | 説明 |
|---|---|
| `bool operator ==(const ColorPixel & o) const` | 4 つのチャンネル (r, g, b, a) がすべて `o` のものと等しい場合に `true` を返す。 |
| `bool operator !=(const ColorPixel & o) const` | いずれかのチャンネルが `o` と異なる場合に `true` を返す。`operator==` の否定である。 |

### `class LienzoSprite`

スプライトエディタ用の CPU 上の RGBA ピクセルキャンバス。1 辺最大 2048 px。ブラシ、直線、矩形、楕円、塗りつぶし、反転、回転、リサイズのツール、最大 50 ステップの元に戻す／やり直し履歴、stb_image による画像の読み込み、miniz による PNG 保存を提供する。バージョンカウンタと変更済みマークを持つ。

| 関数 | 説明 |
|---|---|
| `LienzoSprite() = default` | デフォルトコンストラクタ。空のキャンバス（0x0、ピクセルも履歴もない）とし、`valido()` は無効と報告する。 |
| `bool crearNuevo(int ancho,int alto,ColorPixel relleno={0, 0, 0, 0})` | `relleno`（デフォルトは透明）で塗りつぶした `ancho` x `alto` のキャンバスを作成し、履歴を空にし、バージョンを増やして、変更済みとしてマークする。いずれかの寸法が 1 未満または 2048 を超える場合は、何も変更せずに `false` を返す。 |
| `bool cargarDesdeArchivo(const std::string & rutaAbsoluta,std::string & error)` | stb_image で `rutaAbsoluta` の画像を RGBA にデコードし、キャンバスの内容を置き換え、履歴を空にし、未変更の状態にする。デコードできない場合、または 1 辺が 2048 px を超える場合は、`error` に理由を記述して `false` を返す。 |
| `bool guardarPng(const std::string & rutaAbsoluta,std::string & error) const` | miniz でキャンバスをメモリー上の PNG にエンコードし、不足している出力先フォルダーを作成して `rutaAbsoluta` にファイルを書き込む。キャンバスが空の場合や、エンコード、フォルダー作成、書き込みに失敗した場合は `false` を返し、理由を `error` に格納する。 |
| `int ancho() const` | キャンバスの幅をピクセル単位で返す。 |
| `int alto() const` | キャンバスの高さをピクセル単位で返す。 |
| `bool valido() const` | キャンバスの幅と高さが正で、ピクセル buffer が空でない場合は `true` を返す。 |
| `const std::vector<std::uint8_t> & pixeles() const` | 上の行から順に行ごとに並んだ RGBA ピクセルバッファーへの定数参照を返す。 |
| `std::uint64_t version() const` | 内容が変更されるたびにインクリメントされるバージョンカウンタを返す。テクスチャを再アップロードすべきタイミングの検出に使う。 |
| `bool modificado() const` | 最後の保存または読み込み以降にキャンバスに変更がある場合に `true` を返す。 |
| `void marcarGuardado()` | 変更済みマークをクリアし、現在の内容が保存済みであることを示す。 |
| `ColorPixel obtenerPixel(int x,int y) const` | ピクセル (`x`, `y`) の色を返す。キャンバスが無効な場合や座標が範囲外の場合は透明 (0, 0, 0, 0) を返す。 |
| `void pintarPixel(int x,int y,ColorPixel color)` | ピクセルがキャンバス内にあり、現在の色が異なる場合に、単一のピクセルを `color` で塗る。その場合はバージョンを増やし、キャンバスを変更済みとしてマークする。 |
| `void pintarPincel(int cx,int cy,int radioPx,ColorPixel color,bool simetriaH=false,bool simetriaV=false)` | (`cx`, `cy`) を中心に一辺 `radioPx`（1 から 32 に制限）の正方形ブロックを塗り、`simetriaH` と `simetriaV` に応じて水平、垂直、または両方向に鏡像を複製する。バージョンを増やし、キャンバスを変更済みとしてマークする。 |
| `void dibujarLinea(int x0,int y0,int x1,int y1,int radioPx,ColorPixel color,bool simetriaH=false,bool simetriaV=false)` | (`x0`, `y0`) と (`x1`, `y1`) の間の線をブレゼンハムのアルゴリズムでたどり、各点で指定したサイズと対称性で `pintarPincel` を適用する。 |
| `void dibujarRectangulo(int x0,int y0,int x1,int y1,bool relleno,int grosor,ColorPixel color)` | 2 つの角で区切られた矩形を、キャンバスに切り抜いて、塗りつぶしまたは `grosor` ピクセル（最小 1）の枠線のみで描画する。バージョンを増やし、キャンバスを変更済みとしてマークする。 |
| `void dibujarElipse(int x0,int y0,int x1,int y1,bool relleno,ColorPixel color)` | 2 つの角による矩形に内接する楕円を、各ピクセルで正規化された楕円の方程式を評価して、塗りつぶしまたは約 1 ピクセルの輪郭として描画する。バージョンを増やし、キャンバスを変更済みとしてマークする。 |
| `int rellenarCubeta(int x,int y,ColorPixel nuevoColor)` | ピクセル（`x`、`y`）の色の連続領域を `nuevoColor` で塗りつぶす（4 近傍の BFS による flood fill）。塗ったピクセル数を返し、座標が無効な場合や色がすでに一致する場合は 0 を返す。 |
| `void voltearHorizontal()` | 履歴にスナップショットを保存し、キャンバスを左右に反転する。バージョンをインクリメントし、変更済みとしてマークする。 |
| `void voltearVertical()` | 履歴にスナップショットを保存し、キャンバスを上下に反転する。バージョンをインクリメントし、変更済みとしてマークする。 |
| `void rotar90Horario()` | スナップショットを保存し、キャンバスを時計回りに 90° 回転させて幅と高さを入れ替える。バージョンをインクリメントし、変更済みとしてマークする。 |
| `void limpiarRectangulo(int x0,int y0,int x1,int y1)` | スナップショットを保存し、2 つの角で区切られた塗りつぶし矩形を透明 (0, 0, 0, 0) で塗る。 |
| `bool redimensionar(int nuevoAncho,int nuevoAlto,bool reescalarVecino=false)` | 事前にスナップショットを保存してキャンバスのサイズを変更する。左上の角を基準に切り詰めるか透明で拡張する。`reescalarVecino` が `true` の場合は最近傍で再スケールする。キャンバスが無効な場合やサイズが 1..2048 の範囲外の場合は `false` を、サイズが同じ場合は変更せずに `true` を返す。 |
| `void guardarSnapshot()` | 現在の状態（寸法とピクセル）を元に戻すスタックに積み、50 エントリーを超えた場合は最も古いものを破棄し、やり直しスタックを空にする。キャンバスが無効な場合は何もしない。 |
| `bool puedeDeshacer() const` | 元に戻すスタックに少なくとも 1 つのスナップショットがある場合に `true` を返す。 |
| `bool puedeRehacer() const` | やり直しスタックに少なくとも 1 つのスナップショットがある場合に `true` を返す。 |
| `bool deshacer()` | 現在の状態をやり直すスタックに移し、元に戻すスタックの最後のスナップショットを復元する。バージョンを増やし、キャンバスを変更済みとしてマークする。元に戻すものがない場合は `false` を返す。 |
| `bool rehacer()` | 現在の状態を元に戻すスタックへ移し、やり直し用の最後のスナップショットを復元する。バージョンをインクリメントし、キャンバスを変更済みとしてマークする。やり直すものがない場合は `false` を返す。 |
| `void escribirCrudo(int x,int y,ColorPixel c)` | バージョンや変更済みマークには触れずに、ピクセル (`x`, `y`) に色を書き込む。キャンバス外の座標は無視する。 |

### `struct LienzoSprite::Snapshot`

元に戻す／やり直し履歴のために保存されたキャンバスの状態。幅、高さ、RGBA ピクセルの完全なコピーを持つ。

## [`Assets/Imagenes/StbImageLoader.h`](../../FunshiEngineGL/src/Assets/Imagenes/StbImageLoader.h)

### `class StbImageLoader`

stb_image に基づく `ITextureLoader` の実装。画像を 4 チャンネルの RGBA にデコードし、OpenGL が想定するとおり最初の行が下になるよう垂直に反転する。

| 関数 | 説明 |
|---|---|
| `static void voltearVertical(Image & imagen)` | stb_image のグローバルオプションを使わずに、ピクセルのコピー上で画像の行の順序を反転する。寸法が正でない場合や buffer が幅 x 高さ x 4 より小さい場合は何もしない。 |
| `std::shared_ptr<Image> load(const std::string & path) override` | `stbi_load` で `path` のファイルを RGBA にデコードし、上下反転した新しい `Image` にコピーして返す。ファイルが存在しない場合やデコードできない場合は、stb_image の理由付きで `TextureLoadException` をスローする。 |
| `static bool dimensiones(const std::string & path,int & ancho,int & alto)` | `stbi_info` でファイルのヘッダーのみを読み込み、その幅と高さをピクセル単位で書き込む。ファイルが存在しない場合やその形式を調べられない場合は、出力を変更せずに `false` を返す。例外は送出しない。 |

## [`Assets/Imagenes/TextureException.h`](../../FunshiEngineGL/src/Assets/Imagenes/TextureException.h)

### `class TextureNotFoundException`

キャッシュにないテクスチャが要求され、それを読み込む loader がないときに `TextureManager` が送出する `RuntimeException` 派生の例外。

| 関数 | 説明 |
|---|---|
| `explicit TextureNotFoundException(const std::string & texturePath)` | メッセージ "Textura no encontrada: " に `texturePath` を続けたものと、型名 `TextureNotFoundException` で例外を構築する。 |

### `class TextureLoadException`

画像は特定できたがデコードできなかった、または空だったことを示す `RuntimeException` 派生の例外。

| 関数 | 説明 |
|---|---|
| `TextureLoadException(const std::string & texturePath,const std::string & detail="")` | メッセージ "No se pudo cargar la textura '<ruta>'" で例外を構築し、`detail` が空でない場合はその後に ": " と詳細を付加する。 |

## [`Assets/Imagenes/TextureManager.h`](../../FunshiEngineGL/src/Assets/Imagenes/TextureManager.h)

### `class ITextureLoader`

`TextureManager` が注入によって受け取る、ディスクから画像を読み込むためのインターフェース。`StbImageLoader` が stb_image で実装する。グラフィックスコンテキストのないテストは独自の実装を使用できる。

| 関数 | 説明 |
|---|---|
| `virtual ~ITextureLoader() = default` | デフォルトの仮想デストラクター。 |
| `virtual std::shared_ptr<Image> load(const std::string & path) = 0` | 純粋仮想関数。`path` のファイルを RGBA にデコードした画像を返すか、失敗した場合は `TextureLoadException` をスローしなければならない。 |

### `class TextureManager`

正規化されたパスでインデックスされる CPU 上の画像の中央レジストリ。同じパスを要求すると同じ共有 `Image` が返されるため、各ファイルは 1 回だけデコードされる。注入された `ITextureLoader` を使用し、追加・削除・無効化のたびに変化するバージョンカウンタを保持し、OpenGL を公開しない。コピーはできないがムーブは可能である。

| 関数 | 説明 |
|---|---|
| `explicit TextureManager(std::unique_ptr<ITextureLoader> loader=nullptr)` | `loader`（`nullptr` も可）の所有権を取得して空のレジストリを構築する。 |
| `~TextureManager() = default` | デフォルトのデストラクター。キャッシュされた画像への参照とローダーを解放する。 |
| `TextureManager(const TextureManager &) = delete` | 削除されたコピーコンストラクタ。`TextureManager` はコピーできない。 |
| `TextureManager & operator =(const TextureManager &) = delete` | 削除されたコピー代入演算子。`TextureManager` はコピーできない。 |
| `TextureManager(TextureManager &&) = default` | デフォルトのムーブコンストラクタ（`noexcept`）。キャッシュ、loader、バージョンを移す。 |
| `TextureManager & operator =(TextureManager &&) = default` | デフォルトのムーブ代入演算子（`noexcept`）。 |
| `std::shared_ptr<const Image> getTexture(const std::string & path)` | 正規化されたパスに対応するキャッシュ済みの画像を返す。キャッシュにない場合はローダーで読み込み、キャッシュに保存する。ローダーがない場合は `TextureNotFoundException` を、ローダーが失敗するか空の画像を返した場合は `TextureLoadException` をスローする。 |
| `void putTexture(const std::string & path,std::shared_ptr<Image> image)` | 正規化されたパスに関連付けられた画像を挿入または置き換え、バージョンを増やす。画像が null または空の場合は `TextureLoadException` をスローする。 |
| `bool containsTexture(const std::string & path) const` | 正規化したパスに対してキャッシュされた画像がある場合は `true` を返す。 |
| `size_t textureCount() const` | キャッシュ内の画像の数を返す。 |
| `void removeTexture(const std::string & path)` | 正規化したパスの画像が存在すればキャッシュから削除し、バージョンをインクリメントする。 |
| `void invalidarTextura(const std::string & path)` | キャッシュから画像を取り除いてバージョンを増やし、次の要求でディスクから読み直し、レンダラーが GPU テクスチャを再読み込みするようにする。画像を編集して保存した後に使用する。 |
| `std::uint64_t version() const` | キャッシュの変更（挿入、削除、無効化）の単調増加カウンタを返す。 |
| `void clearUnusedTextures()` | レジストリ自身だけが参照している画像（`use_count() == 1`）をキャッシュから削除し、何か削除した場合はバージョンを増やす。 |
| `void conservarSolo(const std::unordered_set<std::string> & rutasActivas)` | 外部の利用者がなく、正規化したパスが `rutasActivas` に含まれない画像を削除し、まだ使用中のものやその集合に含まれるものは保持する。何か削除した場合はバージョンを増やす。 |
| `void setLoader(std::unique_ptr<ITextureLoader> loader)` | キャッシュにない画像をロードするために使うローダーを置き換える。 |
| `const ITextureLoader * loader() const` | 現在のローダーへの非所有ポインターを返す。ない場合は `nullptr` を返す。 |

## [`Assets/Mallas/AssetManager.h`](../../FunshiEngineGL/src/Assets/Mallas/AssetManager.h)

### `class IMeshLoader`

`AssetManager` が注入によって受け取る、ディスクからメッシュを読み込むためのインターフェース。`AssimpMeshLoader` が Assimp で実装する。グラフィックスコンテキストのないテストは独自の実装を使用できる。

| 関数 | 説明 |
|---|---|
| `virtual ~IMeshLoader() = default` | デフォルトの仮想デストラクター。 |
| `virtual std::shared_ptr<Mesh> load(const std::string & path) = 0` | 純粋仮想関数。`path` から読み込んだメッシュを返すか、失敗した場合は `AssetLoadException` をスローしなければならない。 |

### `class AssetManager`

正規化されたパスでインデックスされる CPU 上のメッシュの中央レジストリ。同じパスを要求すると同じ共有 `Mesh` が返されるため、ファイルは 1 回だけ解析される。注入された `IMeshLoader` を使用し、読み込みに失敗したパスを記憶して I/O の繰り返しを避け、以前のメッシュを保持している側を無効化せずにメッシュを再読み込みできる。コピーはできないがムーブは可能である。

| 関数 | 説明 |
|---|---|
| `explicit AssetManager(std::unique_ptr<IMeshLoader> loader=nullptr)` | `loader`（`nullptr` も可）の所有権を取得して空のレジストリを構築する。 |
| `~AssetManager() = default` | デフォルトのデストラクター。メッシュへの参照、障害の記録、ローダーを解放する。 |
| `AssetManager(const AssetManager &) = delete` | 削除されたコピーコンストラクタ。`AssetManager` はコピーできない。 |
| `AssetManager & operator =(const AssetManager &) = delete` | 削除されたコピー代入演算子。`AssetManager` はコピーできない。 |
| `AssetManager(AssetManager &&) = default` | デフォルトのムーブコンストラクタ（`noexcept`）。キャッシュ、記録された失敗、loader を移す。 |
| `AssetManager & operator =(AssetManager &&) = default` | デフォルトのムーブ代入演算子（`noexcept`）。 |
| `std::shared_ptr<const Mesh> getMesh(const std::string & path)` | 正規化したパスに対してキャッシュされたメッシュを返すか、ローダーで読み込んで保存する。そのパスがすでに失敗していた場合は、ディスクに触れずに `AssetLoadException` を再送出する。ローダーがない場合は `AssetNotFoundException` を送出し、読み込みに失敗した場合やメッシュが空になった場合は理由を記録して再送出する。 |
| `void putMesh(const std::string & path,std::shared_ptr<Mesh> mesh)` | 正規化されたパスのメッシュを挿入または置き換え、そのパスに記録された失敗を消去する。メッシュが null または空の場合は `AssetLoadException` をスローする。 |
| `bool containsMesh(const std::string & path) const` | 正規化したパスに対してキャッシュされたメッシュがある場合は `true` を返す。 |
| `size_t meshCount() const` | キャッシュ内のメッシュの数を返す。 |
| `void removeMesh(const std::string & path)` | 正規化したパスのメッシュをキャッシュから削除し、記録された障害があればそれも破棄する。 |
| `void clearUnusedMeshes()` | レジストリ自身だけが参照しているメッシュ（`use_count() == 1`）をキャッシュから削除する。 |
| `void clearFailedMeshes()` | 記録されたすべての読み込み失敗を忘れ、それらのパスが次の `getMesh` で再試行されるようにする。 |
| `bool hasFailedMesh(const std::string & path) const` | 正規化されたパスに読み込み失敗が記録されている場合に `true` を返す。 |
| `size_t failedMeshCount() const` | 読み込み失敗が記録されているパスの数を返す。 |
| `void reloadMesh(const std::string & path)` | パスの障害記録を破棄してローダーでメッシュを再ロードし、キャッシュのエントリを新しい `Mesh` に置き換える。以前のものを保持している側は有効なデータのまま使い続けられる。パスがキャッシュになかった場合は `getMesh` で初回ロードを行う。ローダーがない場合は `AssetLoadException` を投げる。 |
| `void setLoader(std::unique_ptr<IMeshLoader> loader)` | ローダーを置き換え、記録されたすべての障害を破棄して、パスを再試行できるようにする。 |
| `const IMeshLoader * loader() const` | 現在のローダーへの非所有ポインターを返す。ない場合は `nullptr` を返す。 |

## [`Assets/Mallas/AssimpMeshLoader.h`](../../FunshiEngineGL/src/Assets/Mallas/AssimpMeshLoader.h)

### `class AssimpMeshLoader`

Assimp による `IMeshLoader` の実装。頂点、法線、接線、UV、インデックス、マテリアルごとのサブメッシュを読み込み、ボーンがある場合はスケルトンとそのアニメーションも読み込む。`FUNSHI_USE_ASSIMP` がない場合、読み込みは常に `AssetLoadException` を送出する。

| 関数 | 説明 |
|---|---|
| `std::shared_ptr<Mesh> load(const std::string & path) override` | Assimp でファイルをインポートし（三角形化、スムーズ法線、タンジェント。ボーンがない場合は頂点を事前変換する）、マテリアルごとのサブメッシュ、正規化されたボーンの影響、スケルトン、クリップを持つ `Mesh` を構築する。ゼロの法線を再計算し、面の半分以上が反転している場合は診断を記録する。読み込みに失敗した場合やジオメトリーがない場合は `AssetLoadException` をスローする。 |
| `bool puedeLeerFormato(const std::string &)` | `FUNSHI_USE_ASSIMP` が定義されていない場合にコンパイルされる版。Assimp がなければインポート可能な 3D フォーマットはないため、常に `false` を返す。 |
| `static bool puedeLeerFormato(const std::string & path)` | Assimp がファイルの拡張子に対するインポーターを登録している場合に `true` を返す（`aiIsExtensionSupported` に問い合わせる）。パスに拡張子がない場合は `false` を返す。 |

## [`Assets/Mallas/AssimpMeshLoader.cpp`](../../FunshiEngineGL/src/Assets/Mallas/AssimpMeshLoader.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string nombreMaterial(const aiScene * scene,unsigned int indice)` | Assimp のシーンにおけるインデックス `indice` のマテリアルの名前を返す。シーンが null の場合、インデックスが範囲外の場合、またはマテリアルに名前がない場合は空文字列を返す。 |
| `glm::mat4 aGlmMat4(const aiMatrix4x4 & m)` | 要素を転置して、`aiMatrix4x4`（行優先）を `glm::mat4`（列優先）に変換する。 |
| `void agregarInfluencia(std::array<int,kMaxInfluenciasVertice> & ids,std::array<float,kMaxInfluenciasVertice> & pesos,int boneId,float peso)` | 頂点にボーンの影響を追加する。重みが 0 の最初の空きに保存し、空きがない場合は新しい重みの方が大きければ最小の重みのものを置き換える。0 以下の重みは無視する。 |
| `void construirJerarquiaNodos(const aiNode * nodo,int indicePadre,DatosEsqueleto & esqueleto)` | Assimp のノードツリーを再帰的に走査し、各ノードを、その名前、ローカル変換、親のインデックス、および名前が `mapaHuesos` に含まれる場合はボーンのインデックスとともに `esqueleto.nodos` に追加する。 |
| `void cargarAnimaciones(const aiScene * scene,DatosEsqueleto & esqueleto)` | シーンの各アニメーションを、名前（ない場合は `Animacion_<n>`）、長さ、1 秒あたりのティック数（デフォルトは 25）を持つ `ClipEsqueletico` に変換し、チャンネルごとに位置・回転・スケールのキーをコピーする。 |

## [`Assets/Mallas/Mesh.h`](../../FunshiEngineGL/src/Assets/Mallas/Mesh.h)

### `struct SubMalla`

独自のマテリアルを持つ `Mesh` の領域。ファイルで宣言されたマテリアル名と、それを描画する連続したインデックス範囲（`indiceInicio`、`indiceCantidad`）を持つ。

### `struct Mesh`

OpenGL に依存しない CPU 上のメッシュジオメトリ。頂点、法線、接線、従接線、2 組の UV、インデックス、マテリアルごとのサブメッシュ、任意のスキニングデータ（頂点ごとのボーンと `DatosEsqueleto`）を持つ。loader または手続き的なコードが生成し、`AssetManager` が共有し、レンダラーが GPU にアップロードする。一意の `idInstancia` と、編集可能なメッシュ用のジオメトリリビジョンを持つ。

| 関数 | 説明 |
|---|---|
| `static std::uint64_t generarIdInstancia()` | 1 から始まる静的なアトミックカウンターから取得した、新しい `Mesh` インスタンス用の一意で増加する識別子を返す。 |
| `bool isEmpty() const` | メッシュに頂点がない場合に `true` を返す。 |
| `bool hasNormals() const` | 頂点ごとにちょうど 1 つの法線がある場合に `true` を返す。法線が非ゼロであるかは確認しない。 |
| `bool hasValidNormals() const` | 頂点ごとに 1 つの法線があり、少なくとも 1 つの大きさが 1e-6 より大きい場合に `true` を返す。 |
| `bool hasTangents() const` | 頂点ごとに 1 つのタンジェントと 1 つのバイタンジェントがある場合に `true` を返す。 |
| `bool hasUvs() const` | 頂点ごとにちょうど 1 つの UV 座標がある場合に `true` を返す。 |
| `bool hasSkinning() const` | メッシュがボーンを持つスケルトンと、頂点に揃えられたボーン識別子およびボーンウェイトのリストを持つ場合に `true` を返す。 |
| `bool computeNormals(bool soloFaltantes=false)` | 各三角形の外積を（面積で重み付けして）累積し正規化することで、頂点ごとの法線を計算する。面を持たない頂点の法線はゼロになる。`soloFaltantes` を指定するとゼロの法線のみを埋める。三角形化されたインデックスがない場合は `false` を返す。 |
| `bool computeTangents()` | 各三角形の位置と UV から頂点ごとのタンジェントとバイタンジェントを計算し、UV 面積が縮退した面は除外して、それらを正規化する。UV、法線、または三角形化されたインデックスがない場合は `false` を返す。 |
| `bool computeBounds(vec3 & outMin,vec3 & outMax) const` | ローカル空間での軸平行境界ボックス（AABB）を計算し、`outMin` と `outMax` に書き込む。メッシュに頂点がない場合は `false` を返す。 |
| `float proporcionCarasInvertidas() const` | 反時計回りの順序で決まる表面が、その法線の和と逆方向を向いている三角形の割合（0..1）を返す。縮退した三角形や法線がゼロの三角形は無視し、測定可能なものがない場合は 0 を返す。 |
| `const SubMalla * regionDeIndice(unsigned int indice) const` | 範囲が `indice` を含むサブメッシュを返す。どれも含まない場合（サブメッシュのないメッシュの場合を含む）は `nullptr` を返す。 |

## [`Assets/Mallas/Primitivas2D.h`](../../FunshiEngineGL/src/Assets/Mallas/Primitivas2D.h)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline Mesh quad()` | `quad2D` という名前の `Mesh` を返す。XY 平面（Z = 0）で原点を中心とする 1x1 の正方形で、UV は (0,0) から (1,1)、三角形 2 つからなる。スプライトレンダラーの基本メッシュである。 |

## [`Assets/Mallas/Primitivas3D.h`](../../FunshiEngineGL/src/Assets/Mallas/Primitivas3D.h)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline Mesh esferaUV(int filas=16,int columnas=24,float radio=1.0f)` | `filas` 個のリングと `columnas` 個のセグメントを持つ、半径 `radio` の UV 球を生成する。極とリングの頂点は外向きの法線を持ち、UV は [0,1]、インデックスは三角形化される。`filas` < 2、`columnas` < 3、または `radio` <= 0 の場合は空のメッシュを返す。 |

## [`Assets/Tiles/Tileset.h`](../../FunshiEngineGL/src/Assets/Tiles/Tileset.h)

### `enum TipoColisionTile`

タイルの種類の衝突形状：`Ninguna`、`CajaCompleta`、`Rectangulo` または `Poligono`。座標は [0,1] に正規化され、原点は左上である。

### `struct PuntoColisionTile`

タイルの衝突ポリゴンの頂点。タイル内の正規化座標 [0,1] で表す。

### `struct ColisionTile`

タイルの衝突形状。種類、矩形の境界（`minX`、`minY`、`maxX`、`maxY`）、ポリゴンの頂点を持ち、座標はタイルに対して正規化されている。

| 関数 | 説明 |
|---|---|
| `bool tieneColision() const` | 形状が衝突する場合は `true` を返す。`Ninguna` では `false` となり、矩形は幅と高さが 1e-4 より大きい場合、ポリゴンは頂点が 3 つ以上ある場合に衝突し、`CajaCompleta` では常に `true` となる。 |

### `struct Tileset`

`Tilemap` コンポーネント用のタイルセットのメタデータ。アトラス画像のパス、画像とタイルの寸法、マージン、間隔、行数、列数、タイル数、タイルごとの衝突を持つ。Tiled の JSON のサブセットで読み込み・保存され、OpenGL に依存しない。タイルの識別子は 1 始まり（0 は空のセル）である。

| 関数 | 説明 |
|---|---|
| `bool esValido() const` | 画像とタイルの寸法、および行数と列数が正である場合は `true` を返す。 |
| `bool esSolido(std::uint32_t id) const` | タイル `id`（1 始まり）が有効なコリジョン形状を持つか、ソリッドとしてマークされている場合は `true` を返す。id 0 は決してソリッドではない。 |
| `ColisionTile colisionDe(std::uint32_t id) const` | タイル `id`（1 始まり）のコリジョン形状を返す。明示的に定義されたもの、ソリッドとしてのみマークされている場合は完全なボックス、それ以外または `id` が 0 の場合は `Ninguna` のコリジョンを返す。 |
| `void fijarColision(std::uint32_t id,const ColisionTile & col)` | タイル `id`（1 始まり）のコリジョン形状を割り当て、必要であれば内部のベクターを `tileCount` にリサイズし、そのソリッドのマークを更新する。id 0 と範囲外の id は無視する。 |
| `void uvDeTile(std::uint32_t id,float out[4]) const` | マージンと間隔に応じたタイル `id`（1 始まり）の UV 領域 `[u0, v0, u1, v1]` を `out` に書き込む。ロード時に反転したテクスチャに合わせて V を反転し、半テクセルの内側マージンを設ける。tileset が無効な場合や id が範囲外の場合は (0, 0, 1, 1) のままにする。 |
| `std::string rutaImagenAbsoluta(const std::string & rutaTilesetAbs) const` | `rutaTilesetAbs` のフォルダと相対パス `rutaImagen` を組み合わせた画像の絶対パスを返す。画像がない場合は空文字列を返す。 |

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool cargarTilesetDesdeJson(const std::string & rutaAbsoluta,Tileset & out,std::string & error)` | `rutaAbsoluta` の JSON を読み込み、画像と寸法を検証し、列数、行数、タイル数を計算して、各タイルのコリジョン（`collision` オブジェクトまたは `solid` プロパティ）を `out` に読み込む。ファイルを開けない場合、有効な JSON でない場合（診断情報として記録する）、またはフィールドが欠けている場合は、`error` に理由を設定して `false` を返す。 |
| `bool guardarTilesetAJson(const std::string & rutaAbsoluta,const Tileset & tileset,std::string & error)` | タイルセットをインデント付き JSON として `rutaAbsoluta` に書き込む。ファイルの既存フィールドを保持し、寸法を更新し、`tiles` を衝突のあるエントリー（`solid` プロパティと `collision` オブジェクト）で置き換える。パスまたはタイルセットが無効な場合や書き込めない場合は `false` を返し、理由を `error` に格納する。 |

## [`Assets/Tiles/Tileset.cpp`](../../FunshiEngineGL/src/Assets/Tiles/Tileset.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `int leerEntero(const nlohmann::json & objeto,const char * campo,int porDefecto)` | JSON オブジェクトのフィールド `campo` の整数値を返す。フィールドが存在しない場合や整数でない場合は `porDefecto` を返す。 |
| `float acotarUnitario(float v)` | 値を区間 [0, 1] に制限する。 |
| `ColisionTile leerColisionJson(const nlohmann::json & colObj)` | タイルの JSON オブジェクト `collision` を `ColisionTile` に変換する。`full` は完全なボックス、`rect` は座標を [0,1] に制限した矩形、`polygon` は最大 8 点の多角形（3 点以上で有効）となる。それ以外の内容は衝突 `Ninguna` となる。 |

## [`Assets/Tiles/TilesetDesdeImagen.h`](../../FunshiEngineGL/src/Assets/Tiles/TilesetDesdeImagen.h)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string rutaTilesetDeImagen(const std::string & rutaImagen)` | 画像に関連付けられた tileset のパス、すなわち拡張子を `.tileset.json` に置き換えた同じパスを返す。 |
| `bool escribirTilesetDesdeImagen(const std::string & rutaImagen,int anchoImagen,int altoImagen,int anchoTile,int altoTile,std::string & rutaTileset,std::string & error)` | 画像の隣に、指定したサイズのタイルの規則的なグリッド（マージンや間隔なし）を持つタイルセットの JSON を書き出し、そのパスを `rutaTileset` に返す。タイルが無効な場合や画像より大きい場合、またはファイルを書き込めない場合は、`error` に理由を設定して `false` を返す。 |

## [`Assets/Tipos/TiposArchivo.h`](../../FunshiEngineGL/src/Assets/Tipos/TiposArchivo.h)

### `enum TipoArchivo`

プロジェクトのファイルをシーンまたはインスペクタにドロップしたときに作成するオブジェクトまたはコンポーネントを決めるための分類：`Desconocido`、`Prefab`、`Modelo3D`、`Imagen`、`Audio`、`Tileset`、`PerfilParticulas`、`ClipAnimacion`、`GrafoAnimacion`、`InterfazHtml`、C++/Java/Rust/Kotlin のスクリプト、`Proyecto`。

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string extension(const std::string & ruta)` | ファイルの拡張子を、ドットを含む小文字（例えば `.png`）で返す。ない場合は空文字列を返す。 |
| `TipoArchivo clasificar(const std::string & ruta)` | ファイルを拡張子によって `TipoArchivo` に分類する。`.json` の場合はファイルを最大 4 MiB まで読み込み、`clasificarJson` で内容から判定する。開けない場合やそのサイズを超える場合は `Desconocido` を返す。 |
| `TipoArchivo clasificarJson(const std::string & texto)` | JSON テキストをキーによって分類する。`tilewidth`、`tileheight`、`image` があれば `Tileset`、`vida` と `velocidad` があれば `PerfilParticulas`、リスト `estados` と `transiciones` があれば `GrafoAnimacion`、リスト `keyframes` があれば `ClipAnimacion`、それ以外またはパースできない場合は `Desconocido` とする。 |
| `const char * nombre(TipoArchivo tipo)` | ツールチップやメッセージ用に、型の読みやすい名前（例えば "Modelo 3D" や "Perfil de particulas"）を返す。不明な場合は "Desconocido" を返す。 |

## [`Assets/Tipos/TiposArchivo.cpp`](../../FunshiEngineGL/src/Assets/Tipos/TiposArchivo.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool esUna(const std::string & ext,std::initializer_list<const char * > lista)` | `ext` が `lista` のいずれかの拡張子と等しい場合は `true` を返す。 |
