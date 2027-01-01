# API リファレンス — Herramientas

[Español](Herramientas.md) · [English](Herramientas.en.md) · [Português](Herramientas.pt.md) · [Русский](Herramientas.ru.md) · [Deutsch](Herramientas.de.md) · **日本語**

エンジンの横断的なユーティリティ。インターフェースのアイコンのロードとキャッシュ、実行ファイルからの相対的なリソースフォルダの解決、バイナリから読み取った長さの検証、プラットフォームに応じたパスの比較、RTTI 型のポータブルな名前、マテリアルのプリセット、および ImGui で階層を描画するための汎用的なツリー走査を含む。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## [`Herramientas/IconosGUI/CatalogoIconos.h`](../../FunshiEngineGL/src/Herramientas/IconosGUI/CatalogoIconos.h)

### `class CatalogoIconos`

`IReglaIcono`（各コンポーネントの種類に対応するファイル）と `IconosGUI`（そのファイルを必要に応じてテクスチャとして読み込む）を組み合わせる `IResolutorIconos` の実装。GUI が利用するコンポーネントアイコンのリゾルバである。

| 関数 | 説明 |
|---|---|
| `CatalogoIconos(IconosGUI & iconos,const IReglaIcono & regla)` | アイコンマネージャと規則への所有権のないポインタを保存してカタログを構築する。 |
| `ImTextureID iconoPara(const std::string & tipo) const override` | ルールからコンポーネント型のアイコンのパスを取得し、`IconosGUI::getIconoComponente` で読み込む。ルールやマネージャーがない場合、型にアイコンがない場合、または画像を読み込めなかった場合は `ImTextureID_Invalid` を返す。 |

## [`Herramientas/IconosGUI/IReglaIcono.h`](../../FunshiEngineGL/src/Herramientas/IconosGUI/IReglaIcono.h)

### `class IReglaIcono`

各コンポーネントの種類に対応するアイコンファイルを決定し、画像フォルダからの相対パスを返すインターフェース。グラフィックスへの依存を持たない CPU のロジックである。`ReglaIconoCatalogo` が `CatalogoComponentes` を照会して実装する。

| 関数 | 説明 |
|---|---|
| `virtual ~IReglaIcono() = default` | デフォルトの仮想デストラクター。 |
| `virtual std::string rutaIconoPara(const std::string & tipo) const = 0` | コンポーネント型のアイコンのパスを、エンジンの画像フォルダからの相対パスで返す純粋仮想メソッド。型にアイコンがない場合は空文字列を返す。 |

## [`Herramientas/IconosGUI/IResolutorIconos.h`](../../FunshiEngineGL/src/Herramientas/IconosGUI/IResolutorIconos.h)

### `class IResolutorIconos`

コンポーネントの種類のアイコンを GUI が描画するテクスチャ `ImTextureID` に解決し、インスペクタをグラフィックスバックエンドとアイコンマネージャから分離するインターフェース。`CatalogoIconos` が実装する。

| 関数 | 説明 |
|---|---|
| `virtual ~IResolutorIconos() = default` | デフォルトの仮想デストラクター。 |
| `virtual ImTextureID iconoPara(const std::string & tipo) const = 0` | コンポーネント型のアイコンのテクスチャを返す純粋仮想メソッド。アイコンがない場合や画像を読み込めなかった場合は `ImTextureID_Invalid` を返す。 |

## [`Herramientas/IconosGUI/IconosGUI.h`](../../FunshiEngineGL/src/Herramientas/IconosGUI/IconosGUI.h)

### `class IconosGUI`

エディタのアイコンテクスチャのマネージャ。初期化時にロゴを読み込み、その他のアイコン（エクスプローラー、メニューバー、ファイル拡張子、コンポーネント）は必要に応じて読み込み、アクティブなグラフィックスバックエンドのテクスチャとしてキャッシュし、`ImTextureID` として ImGui に渡す。

| 関数 | 説明 |
|---|---|
| `IconosGUI()` | デフォルトコンストラクタ。マネージャを未初期化、ロゴなし、キャッシュ空の状態にする。 |
| `~IconosGUI()` | アクティブなグラフィックスバックエンドでロゴのテクスチャとキャッシュ内のすべてのテクスチャを破棄し、キャッシュと失敗したアイコンの記録を空にする。 |
| `void init()` | エンジンのロゴ（`Logo/FunshiEngineGL_Isotipo_Blanco.png`）を読み込んでその寸法を記録し（高さは最低 1 を保証する）、マネージャーを初期化済みとしてマークする。以降の呼び出しでは何もしない。 |
| `bool estaInicializado() const` | `init` がすでに呼ばれている場合は `true` を返す。 |
| `ImTextureID getIconoCarpeta() const` | フォルダアイコン（`File-Image/folder.png`）のテクスチャを、必要に応じて読み込んで返す。 |
| `ImTextureID getIconoArchivo() const` | 汎用ファイルアイコン（`File-Image/file.png`）のテクスチャを、必要に応じて読み込んで返す。 |
| `ImTextureID getIconoCpp() const` | C++ ソースのアイコン（`File-Image/cpp.png`）のテクスチャを、必要に応じて読み込んで返す。 |
| `ImTextureID getIconoHpp() const` | C++ ヘッダーのアイコン（`File-Image/hpp.png`）のテクスチャを、必要に応じて読み込んで返す。 |
| `ImTextureID getIconoJava() const` | Java ソースのアイコン（`File-Image/java.png`）のテクスチャを、必要に応じて読み込んで返す。 |
| `ImTextureID getIconoGameObject() const` | インスペクターの `GameObject` アイコン（`GUI-Image/Inspector/cubo.png`）のテクスチャを、必要に応じて読み込んで返す。 |
| `ImTextureID getIconoEscena() const` | インスペクターのシーンアイコンのテクスチャを、必要に応じて読み込んで返す。 |
| `ImTextureID getIconoLogo() const` | `init` で読み込んだエンジンのロゴのテクスチャを返す。読み込まれなかった場合は `ImTextureID_Invalid` を返す。 |
| `ImTextureID getIconoDepuracion() const` | メニューバーのデバッグボタンのテクスチャを、必要に応じて読み込んで返す。 |
| `ImTextureID getIconoPlay() const` | メニューバーの再生ボタンのテクスチャを、必要に応じて読み込んで返す。 |
| `ImTextureID getIconoPausa() const` | メニューバーの一時停止ボタンのテクスチャを、必要に応じて読み込んで返す。 |
| `ImTextureID getIconoReset() const` | メニューバーのリスタートボタンのテクスチャを、必要に応じて読み込んで返す。 |
| `ImTextureID getIconoStop() const` | メニューバーの停止ボタンのテクスチャを、必要に応じて読み込んで返す。 |
| `float aspectoLogo() const` | ロゴの幅と高さの比を返す。読み込まれていない場合は 1 を返す。 |
| `ImTextureID getIconoPorExtension(const std::string & extension) const` | ファイル拡張子（小文字で比較する）に対応するアイコンのテクスチャを返す。C/C++/Java のソース、モデル、画像、オーディオ、フォント、データ、圧縮ファイルが対象である。`.fnep` はロゴを使い、未知の拡張子は汎用ファイルアイコンを使う。 |
| `ImTextureID getIconoComponente(const std::string & rutaRelativa)` | 画像フォルダからの相対パスで指定したコンポーネントアイコンのテクスチャを返す。初回に読み込んでキャッシュする。 |
| `static ImTextureID aImTexture(Rendering::Backend::Handle handle)` | アクティブなバックエンドに記述子を要求して、バックエンドのテクスチャハンドルを ImGui が使う `ImTextureID` に変換する。ハンドルが無効な場合、またはバックエンドが記述子を返さない場合は `ImTextureID_Invalid` を返す。 |
| `static Rendering::Backend::Handle cargarPNG(const char * nombrePNG)` | 画像フォルダの PNG をバックエンドのテクスチャとして読み込み、その寸法は破棄する。幅と高さを受け取るオーバーロードに処理を委譲する。 |
| `static Rendering::Backend::Handle cargarPNG(const char * nombrePNG,int * ancho,int * alto)` | `RutasIconos` で PNG のパスを解決し、stb_image で RGBA にデコードし、アクティブなバックエンドでミップマップ付きの 2D テクスチャを作成して、幅と高さを書き込む。ハンドルを返す。ファイルが存在しない場合、デコードできない場合、またはテクスチャを作成できない場合は `kInvalidHandle` を返す（`stderr` にメッセージを出力する）。 |
| `ImTextureID obtenerIcono(const std::string & rutaRelativa) const` | その相対パスのアイコンのテクスチャをキャッシュから返す。ない場合は読み込んで保存する。失敗したパスは再試行しないよう記憶され、空のパスと同様に `ImTextureID_Invalid` を返す。 |

## [`Herramientas/IconosGUI/ReglaIconoCatalogo.h`](../../FunshiEngineGL/src/Herramientas/IconosGUI/ReglaIconoCatalogo.h)

### `class ReglaIconoCatalogo`

各コンポーネントが `CatalogoComponentes` で宣言したアイコンのパスを取得する `IReglaIcono` の実装。カタログが認識する名前のエイリアスも受け付ける。

| 関数 | 説明 |
|---|---|
| `std::string rutaIconoPara(const std::string & tipo) const override` | `CatalogoComponentes` で型を検索し、そのディスクリプタのフィールド `icono` を返す。型が登録されていない場合は空文字列を返す。 |

## [`Herramientas/IconosGUI/RutasIconos.h`](../../FunshiEngineGL/src/Herramientas/IconosGUI/RutasIconos.h)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline std::string directorioEjecutable()` | 末尾に区切り文字を付けた実行ファイルのディレクトリを返す。Windows では `GetModuleFileNameA`、Linux では `/proc/self/exe` で取得し、一度だけ計算する。特定できない場合は空文字列を返す。 |
| `inline std::vector<std::string> carpetasRecurso(const std::string & sub)` | リソースのサブフォルダ `sub`（例えば `Imagenes` や `Fuentes`）の候補フォルダを優先順に返す。まず実行ファイルのディレクトリからの相対パス、次に作業ディレクトリからの相対パスで、それぞれ複数の `../` と `FunshiEngineGL/` のプレフィックスを付ける。 |
| `inline std::vector<std::string> carpetasImagenes()` | `Imagenes` サブフォルダの候補フォルダを返す。 |
| `inline std::string resolverRecurso(const std::string & sub,const std::string & nombreRelativo)` | `sub` の候補フォルダのうち、ファイル `nombreRelativo` が存在する最初のフォルダ内の実際のパスを返す。そのサブフォルダについて最後に見つかったフォルダを最初に試す（mutex で保護されたキャッシュ）。どこにも存在しない場合は空文字列を返す。 |
| `inline std::string resolverRuta(const std::string & nombreRelativo)` | フォルダ `Imagenes` からの相対ファイルの実際のパスを返す。存在しない場合は空文字列を返す。 |
| `inline bool existe(const std::string & nombreRelativo)` | `Imagenes` フォルダからの相対ファイルが、候補のフォルダのいずれかに存在する場合は `true` を返す。 |

## [`Herramientas/LimitesSerializacion.h`](../../FunshiEngineGL/src/Herramientas/LimitesSerializacion.h)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline bool hayContenidoSuficiente(std::istream & in,std::size_t bytes)` | ストリームに読み取るべきバイトが少なくとも `bytes` 残っているかどうかを示す。`seekg` で末尾までの距離を測り、位置を復元する。ストリームがそれを判別できない場合は `true` を返す。 |
| `template<class T> bool leerLongitud(std::istream & in,T & longitud,std::size_t cota,std::size_t bytesPorElemento,std::size_t minimo=1)` | バイナリーから型 `T` の長さを読み込んで検証する。値は `minimo` から `cota` の間でなければならず、ストリームには少なくとも `longitud * bytesPorElemento` バイトが含まれている必要がある。読み込みに失敗した場合や値が無効な場合は `false` を返し、読み込みが完了しなかった場合は長さを 0 のままにする。 |
| `inline bool longitudValida(std::istream & in,std::size_t longitud,std::size_t cota,std::size_t bytesPorElemento)` | 読み込み済みの長さを検証する。0 の場合や `cota` を超える場合は `false` を返し、それ以外の場合はストリームに `longitud * bytesPorElemento` 分の十分なバイトが含まれているかどうかを返す。 |

## [`Herramientas/MaterialPresets.h`](../../FunshiEngineGL/src/Herramientas/MaterialPresets.h)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `static inline void bronze(Material & m)` | 青銅の環境・拡散・鏡面の係数と光沢で `Material` を設定する。 |
| `static inline void copper(Material & m)` | `Material` に銅の環境光、拡散、鏡面反射の係数と光沢度を設定する。 |
| `static inline void chrome(Material & m)` | `Material` にクロムの環境光、拡散、鏡面反射の係数と光沢度を設定する。 |
| `static inline void brass(Material & m)` | 真鍮の環境・拡散・鏡面の係数と光沢で `Material` を設定する。 |
| `static inline void jade(Material & m)` | `Material` に翡翠の環境光・ディフューズ・スペキュラー係数と光沢を設定する。 |
| `static inline void luz(Material & m)` | `Material` を可視の光源として設定する。環境光、ディフューズ、スペキュラー、光沢をゼロにし、エミッションを黄色 `(1, 1, 0)` にする。 |

## [`Herramientas/PathUtils.h`](../../FunshiEngineGL/src/Herramientas/PathUtils.h)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline bool esSeparadorPath(char c)` | パスの比較において、文字がパスの区切り文字であるかどうかを示す。Windows では `/` と `\`、その他のプラットフォームでは `/` のみである。 |
| `inline bool bytesRutaEquivalentes(char a,char b)` | パスの 2 バイトが等価かどうかを示す。等しい場合、`esSeparadorPath` によりどちらも区切り文字である場合、または Windows の場合のみ大文字小文字を区別せず等しい場合に等価である。 |
| `inline std::string::size_type indiceSeparadorFinal(const std::string & ruta)` | `esSeparadorPath` に従って最後のパス区切り文字のインデックスを返す。パスに区切り文字がない場合は `std::string::npos` を返す。 |
| `inline bool rutaBajo(const std::string & ruta,const std::string & prefijo)` | `ruta` が `prefijo` と等しいか、その配下にあるかを示す（プレフィックスが `bytesRutaEquivalentes` でバイト単位で一致し、その後に区切り文字が続く）。そのため `srcA` は `srcAb` を包含しない。 |

## [`Herramientas/TreeGUI/TreeGUI.h`](../../FunshiEngineGL/src/Herramientas/TreeGUI/TreeGUI.h)

### `struct TreeIG::RowResult`

ツリーの行のレンダラーが返す結果。`open` はノードが開いた状態になった（子を走査すべき）かどうか、`toggled` はこのフレームでユーザーが矢印を切り替えたかどうかを示す。

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `template<typename T,typename Fn> void forEachChild(TNodo<T> * node,Fn && fn)` | ノードの内部の子リストを直接走査して、各子に対して `fn` を呼び出す。ノードが子を持たない場合は何もしない。 |
| `template<typename T,typename Row,typename OpenSet,typename KeyOf> void drawTreeKeyed(ArbolEnlazado<T> * tree,Position<T> * pos,OpenSet & openState,Row && drawRow,KeyOf && keyOf,bool drawRoot=false)` | `pos` からツリーを先行順に走査し、ノードごとに `drawRow(elemento, estabaAbierto)` を呼び出す。整数キーまたはポインターで `PushID` を行い、行が切り替えられたときはキー `keyOf(elemento)` で `openState` を更新し、開いているノードで `TreePop` を呼び出す。ルートは `drawRoot` が指定されない限りコンテナとして扱う。null の要素はスキップする。 |
| `template<typename T,typename Row> void drawTree(ArbolEnlazado<T> * tree,Position<T> * pos,OpenState & openNodes,Row && drawRow)` | 各要素のポインターを折りたたみのキーとして、`drawTreeKeyed` でツリーを描画する。 |

## [`Herramientas/TypeUtils.h`](../../FunshiEngineGL/src/Herramientas/TypeUtils.h)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string demangle(const char * name)` | RTTI の型名から読みやすい名前を返す。GCC/Clang では `abi::__cxa_demangle` を使い（失敗した場合は元の名前）、MSVC では class-key のプレフィックスを取り除く。 |
| `std::string nombreSimpleTipo(const std::string & nombre)` | 型の単純で移植性のある名前を返す。`demangle` でデマングルし、class-key のプレフィックスを除き、`::` の後の最後の要素を残す。`typeid` の生の名前と、すでに永続化された名前の両方を受け付ける。 |
| `const std::string & nombreSimpleTipo(const std::type_info & tipo)` | `type_info` が記述する型の単純名を返す。その `name()` に `nombreSimpleTipo` を適用した結果と同じである。型ごとに一度だけ計算してスレッドセーフなグローバルキャッシュに保存し、以降の問い合わせではデマングルもコピーもせず、実行中ずっと有効な保存済みの名前への参照を返す。 |

## [`Herramientas/TypeUtils.cpp`](../../FunshiEngineGL/src/Herramientas/TypeUtils.cpp)

### `struct (無名)::CacheNombresTipo`

型の単純名のグローバルキャッシュ。`std::shared_mutex` と、`typeid()` の生の名前から単純名へのマップを持つ。破棄されないため、プログラム終了中にも問い合わせられる。

### `struct (無名)::EntradaAtajoNombre`

`nombreSimpleTipo` のスレッドごとの近道のエントリ。`type_info` のアドレス、グローバルキャッシュに保存された生の名前、単純名を持つ。近道は `type_info` のアドレスで索引付けされる 64 エントリの `thread_local` 配列で、各ヒットは生の名前を比較して確認する。

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void quitarPrefijoClassKey(std::string & nombre)` | 受け取った文字列を変更し、名前の先頭から最初に見つかった class-key のプレフィックス（`class `、`struct `、`union `、または `enum `）を取り除く。 |
| `CacheNombresTipo & cacheNombresTipo()` | 型名のグローバルキャッシュを返す。初回使用時に作成され、破棄されない。 |
| `const std::pair<const std::string,std::string> & buscarOCalcularNombre(const std::type_info & tipo)` | 読み取りロックのもとで型をその生の名前でグローバルキャッシュから探し、なければ単純名を計算して書き込みロックのもとで挿入する。参照が安定した（生の名前、単純名）のエントリを返す。 |
