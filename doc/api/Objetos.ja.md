# API リファレンス — Objetos

[Español](Objetos.md) · [English](Objetos.en.md) · [Português](Objetos.pt.md) · [Русский](Objetos.ru.md) · [Deutsch](Objetos.de.md) · **日本語**

エンジンのシーンオブジェクト。`GameObject` とそのバリアント、ランタイム識別子、一意な名前、タグのレジストリを含む。バイナリシリアライズによるオブジェクトとコンポーネントのディープコピー、コンポーネントのクリップボード、およびオブジェクトのサブツリーを保存して再インスタンス化する prefab とそのライブラリも含む。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## `Objetos/` 直下のファイル

### [`Objetos/ClonadorObjetos.h`](../../FunshiEngineGL/src/Objetos/ClonadorObjetos.h)

#### `class ClonadorObjetos`

各コンポーネントのバイナリシリアライズとデシリアライズのサイクルによってオブジェクトとコンポーネントをディープコピーする静的ユーティリティ。シーンには何も挿入せず、呼び出し側が挿入できるようコピーを挿入先の親とともに返す。

| 関数 | 説明 |
|---|---|
| `static std::vector<std::pair<std::unique_ptr<GameObject>,GameObject * >> clonar(GameObject * original,GameObject * padre,std::vector<std::string> tomados)` | `original` とそのサブツリー全体を複製し、(コピー, 複製先の親) のペアを先行順で返す。ルートは `padre` の下にぶら下がる。`tomados` は使用済みの名前であり、各コピーが一意な名前を持つように、割り当てた名前がそこに追加される。`original` が null の場合は空のベクターを返す。 |
| `static std::unique_ptr<Component> clonarComponente(Component * origen,GameObject & destino)` | 単一のコンポーネントを `destino` 向けに複製するが、オブジェクトには追加しない。コンポーネントが `Transform` の場合、その型にファクトリがない場合、またはデシリアライズに失敗した場合は `nullptr` を返す。 |
| `static std::string nombreLibre(const std::string & base,std::vector<std::string> & tomados)` | `base` が `tomados` に含まれていなければそれ自体を、そうでなければ最初に空いている派生名 `base 1`、`base 2` などを返し、それを `tomados` に追加する。`base` が空の場合は空文字列を返す。 |

### [`Objetos/ClonadorObjetos.cpp`](../../FunshiEngineGL/src/Objetos/ClonadorObjetos.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::unique_ptr<Component> clonarComponenteInterno(Component * origen,GameObject & destino,bool permitirTransform)` | コンポーネントのバイナリシリアライズをメモリに書き込み、`destino` 向けに `ComponentFactory` で作成した新しいコンポーネントに読み込むことで複製する。`Transform` はスキップされるが、`permitirTransform` が `true` の場合は例外で、データを既存の `Transform` に読み込んで `nullptr` を返す。型にファクトリがない場合や読み込みに失敗した場合も `nullptr` を返す。 |
| `bool copiarComponente(GameObject * destino,Component * origen)` | コンポーネントをコピー先のオブジェクトにコピーする。`Transform` の場合は既存のものを上書きし、それ以外はクローンをオブジェクトに追加する。いずれかのポインターが null の場合やクローンできなかった場合は `false` を返す。 |
| `void clonarNodo(GameObject * original,GameObject * padre,std::vector<std::string> & tomados,std::vector<std::pair<std::unique_ptr<GameObject>,GameObject * >> & salida)` | `original` のコピーを、そのタグ、状態、空いている名前、コンポーネントのコピーとともに作成し、`padre` と組にして `salida` に追加する。子の各 `GameObject` についても、コピーを親として再帰的に繰り返す。 |

### [`Objetos/GameObject.h`](../../FunshiEngineGL/src/Objetos/GameObject.h)

#### `class GameObject`

シーンのゲームオブジェクト。コンポーネントと子の階層を持つ `Entity` に、識別子、最大 255 バイトの名前、アクティブ状態、サイズ、タグ、未保存の変更のフラグ、一意のランタイム `ObjetoHandle` を加える。固有の属性をシーンのバイナリにシリアライズし、フレームごとにスクリプトとコンポーネントを更新し、位置の距離によって他のオブジェクトと比較される。

| 関数 | 説明 |
|---|---|
| `explicit GameObject(Entity * origin)` | エンティティ `origin` の子としてオブジェクトを作成し、新しいランタイムハンドルを割り当て、タグ `Untagged` を登録する。 |
| `GameObject()` | 親のないオブジェクトを作成し、新しいランタイムハンドルを割り当て、タグ `Untagged` を登録する。 |
| `const char * getName() const` | オブジェクトの名前を null 終端文字列として返す。 |
| `bool setName(std::string_view nuevoNombre)` | `nuevoNombre` を名前の buffer にコピーする。255 バイトに収まらない場合は切り詰め、エラー出力に報告して `false` を返す。 |
| `int compareTo(GameObject * other) override` | オブジェクトを、その位置の原点からの距離で比較する。こちらが近ければ -1、遠ければ 1、等しいかいずれかが `Transform` を持たない場合は 0 を返す。 |
| `float distanciaA(GameObject * other)` | 両方のオブジェクトの位置の間のユークリッド距離を返す。いずれかが `Transform` を持たない場合は `FLT_MAX` を返す。 |
| `void setId(int id)` | オブジェクトの識別子を割り当てる。 |
| `void setState(bool state)` | オブジェクトを有効または無効にする。 |
| `void setTam(int tam)` | オブジェクトのサイズ値を割り当てる。 |
| `void setColor(color cor)` | オブジェクトが `Color` コンポーネントを持つ場合、その色を割り当てる。 |
| `const float * getColor(float * & arr,int tam)` | `Color` コンポーネントの色ベクトルを返す。引数は使われず、オブジェクトはそのコンポーネントを持っている必要がある。 |
| `~GameObject() = default` | デフォルトのデストラクター。 |
| `Color * getColor()` | オブジェクトの `Color` コンポーネントを返す。持たない場合は `nullptr` を返す。 |
| `int getId()` | オブジェクトの識別子を返す。 |
| `bool getState()` | オブジェクト自身のアクティブ状態を返す。 |
| `bool estaActivoEnJerarquia() const` | 最大 256 段までたどり、オブジェクトとそのすべての祖先 `GameObject` がアクティブな場合は `true` を返す。 |
| `int getTam()` | オブジェクトのサイズ値を返す。 |
| `const std::string & getTag() const` | オブジェクトのタグを返す。 |
| `void setTag(std::string tag)` | タグを割り当て（空の場合は `Untagged`）、変わった場合はグローバルなリビジョンカウンタをインクリメントし、`TagRegistry` に登録する。 |
| `static std::uint64_t revisionEtiquetas()` | いずれかの `GameObject` のタグが変わるたびに増加するグローバルカウンタを返す。 |
| `ObjetoHandle getHandle() const` | オブジェクトのランタイムハンドルを返す。 |
| `bool isDirty() const` | オブジェクトに未保存の変更がある場合に `true` を返す。 |
| `void setDirty(bool sucio)` | 最後の保存以降に変更されたものとしてオブジェクトをマークまたはマーク解除する。 |
| `std::uint32_t serializeFlags() const override` | 名前が 24 バイトを超える場合は拡張名フラグを返し、それ以外は 0 を返す。 |
| `void serializeLocalAtributes() override` | 状態、識別子、サイズ、24 バイトに切り詰めた名前をバイナリに書き込み、続いてコンポーネント、タグのブロック `TAG1` を書き込み、名前がそれより長い場合は完全な名前を含むブロック `NAM1` を書き込む。 |
| `void deserializeLocalAtributes() override` | バイナリから状態、識別子、サイズ、短い名前、コンポーネントを読み込む。その後、タグ `TAG1` があれば読み込み（無効な場合はストリームに失敗を設定する）、形式 2 以上ではブロック `NAM1` から完全な名前を読み込む。 |
| `virtual void update(float deltaTime)` | オブジェクトが階層内でアクティブであれば、`RigidBody` を物理から同期し、コンポーネントを走査してスクリプトでは `actualizar` を、すべてのコンポーネントでは `onUpdate` を呼び出す。 |
| `bool saveEntity(std::string filename) override` | オブジェクトをフォルダ `filename` 内のファイル `ObjectN<id>.db` にシリアライズする。開けなかった場合や書き込めなかった場合は `false` を返す。 |
| `bool loadEntity(std::string filename) override` | フォルダー `filename` のファイル `ObjectN<id>.db` からオブジェクトを読み込む。ファイルを開けなかった場合は `false` を返す。 |
| `bool saveEntity(std::ostream & salida)` | `saveEntity(filename)` が `ObjectN<id>.db` に残すのと同じバイトを `salida` に書き込む。開始時にストリームが正常でない場合、または失敗状態になった場合は `false` を返す。 |
| `bool loadEntity(std::istream & entrada)` | `loadEntity(filename)` がファイルから読むのと同じように、`entrada` からオブジェクトを読み込む。開始時にストリームが正常でない場合は `false` を返す。 |

### [`Objetos/GameObject.cpp`](../../FunshiEngineGL/src/Objetos/GameObject.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::size_t longitudSeguraNombre(const char * buf,std::size_t capacidad)` | 固定サイズのバッファーに格納された名前の、最初の null 文字までの長さを返す。見つからない場合は `capacidad - 1` を返す。 |
| `ObjetoHandle asignarHandleRuntime()` | 1 から始まるグローバルなアトミックカウンタから取得した新しい `ObjetoHandle` を返す。 |
| `std::uint64_t & contadorRevisionEtiquetas()` | 1 から始まる、タグのリビジョンの静的カウンターへの参照を返す。 |

### [`Objetos/GameObjectFactory.h`](../../FunshiEngineGL/src/Objetos/GameObjectFactory.h)

#### `class GameObjectFactory`

指定したシーンツリー内で重複しない名前を持つ `SimpleObject` を作成する、シーンオブジェクトの静的ファクトリ。

| 関数 | 説明 |
|---|---|
| `static std::unique_ptr<GameObject> createSimpleObject(const GameObject * raiz=nullptr)` | `raiz` のツリー内で最初に空いている番号を選び、デフォルト名 `Objeto N` で `SimpleObject` を作成する。 |
| `static std::unique_ptr<GameObject> createSimpleObject(const GameObject * raiz,const std::string & nombre)` | `nombre` で `SimpleObject` を作成する。`raiz` のツリー内で使用中であれば 2 から始まる数字の接尾辞を付け、空であればデフォルト名 `Objeto N` を使う。 |
| `static std::unique_ptr<GameObject> createSimpleObjectSinNombre(const GameObject * raiz)` | 名前のない `SimpleObject` を作る（すぐに名前を付ける呼び出し側向け）。`createSimpleObject(raiz)` と同じように `Objeto N` のカウンターを進めるので、後の既定名は変わらない。 |

### [`Objetos/NombreUnico.h`](../../FunshiEngineGL/src/Objetos/NombreUnico.h)

#### `struct NombresUnicos::SufijosEnUso`

`base` と `base N` の形の名前のうち使用中のもの。基本名そのものが使われているかどうかと、使用中の番号 N を持つ。

| 関数 | 説明 |
|---|---|
| `void anotar(const char * nombre,const std::string & baseBuscada)` | `nombre` が `baseBuscada` と等しければ基本名を使用中にし、`baseBuscada N` であればその番号を追加する。空の名前は無視する。 |
| `int primerLibreDesde(int desde)` | 使用中の番号を並べ替え、`desde` 以上で `base N` が空いている最初の N を返す。 |

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline void recolectar(const GameObject * nodo,std::vector<std::string> & nombres)` | `nodo` とそのサブツリー全体の空でない名前を `nombres` に追加する。 |
| `inline std::vector<std::string> enUso(const GameObject * raiz)` | `raiz`（null でもよい）のツリーにある空でないすべての名前を返す。 |
| `inline std::string porDefecto(const std::string & base,int & contador,const GameObject * raiz)` | `contador` から試し始めて、`raiz` のツリーで使われていない最初の名前 `base N` を返し、`contador` を選んだ番号で更新する。 |
| `inline bool sufijoNumerico(const char * nombre,const std::string & base,int & sufijo)` | `nombre` が `base`、空白、`std::to_string` と同じ書式（符号や先頭のゼロなし）の 1 以上の数でちょうど構成されていれば `true` を返し、その数を `sufijo` に入れる。 |
| `inline void anotarSubarbol(const GameObject * nodo,const std::string & base,SufijosEnUso & uso)` | `nodo` とその部分木全体の名前のうち `base` または `base N` であるものを、コピーせずに `uso` に記録する。 |
| `inline void avanzarContador(const std::string & base,int & contador,const GameObject * raiz)` | `contador` を `porDefecto(base, contador, raiz)` と同じ値（`contador` から数えて最初に空いている `base N`）にする。名前を組み立てたりツリーの名前をコピーしたりはしない。 |

### [`Objetos/ObjetoEscena.h`](../../FunshiEngineGL/src/Objetos/ObjetoEscena.h)

#### `class ObjetoEscena`

各シーンの構造上のルートオブジェクト。シーンのすべてのエンティティがぶら下がる `Scene` という名前の `SimpleObject` で、`PropiedadesEscena` コンポーネントを持って生成される。

| 関数 | 説明 |
|---|---|
| `void init()` | 名前 `Scene` を割り当て、`PropiedadesEscena` コンポーネントを追加する。 |
| `explicit ObjetoEscena(Entity * origin)` | `origin` の子としてルートオブジェクトを作成し、`init` で初期化する。 |
| `ObjetoEscena()` | 親のないルートオブジェクトを作成し、`init` で初期化する。 |

### [`Objetos/ObjetoHandle.h`](../../FunshiEngineGL/src/Objetos/ObjetoHandle.h)

#### `struct ObjetoHandle`

`GameObject` の不変で増加するランタイム識別子。シリアライズも再利用もされない。値 0 は無効なハンドルを表す。

| 関数 | 説明 |
|---|---|
| `bool valido() const` | handle の値が 0 以外の場合は `true` を返す。 |
| `explicit operator bool() const` | `bool` への明示的変換。ハンドルが有効な場合に `true` となる。 |
| `bool operator ==(const ObjetoHandle & otro) const` | 両方のハンドルが同じ値を持つ場合に `true` を返す。 |
| `bool operator !=(const ObjetoHandle & otro) const` | ハンドルの値が異なる場合に `true` を返す。 |

### [`Objetos/PortapapelesComponente.h`](../../FunshiEngineGL/src/Objetos/PortapapelesComponente.h)

#### `class PortapapelesComponente`

オブジェクトやシーンの間でコンポーネントをコピー＆ペーストするためのメモリ内のグローバルクリップボード。元のコンポーネントへのポインタを保持せずに、正規の型とシリアライズされたバイナリのコピーを保存する。カタログの規則に従って新しいコンポーネントとして貼り付けるか、同じ型の既存のコンポーネントの値を上書きできる。

| 関数 | 説明 |
|---|---|
| `static PortapapelesComponente & instancia()` | クリップボードの唯一のインスタンスを返す。 |
| `bool copiar(Component & componente)` | コンポーネントの正規型とバイナリシリアライズを保存する。型がルート専用である場合、またはシリアライズに失敗するか空になった場合は `false` を返す。 |
| `bool tieneDatos() const` | コピーされた型とデータがある場合は `true` を返す。 |
| `const std::string & tipo() const` | コピーされたコンポーネントの正規の型を返す。 |
| `const std::vector<char> & bytes() const` | コピーされたシリアライズのバイト列を返す。 |
| `void limpiar()` | クリップボードの型とデータを空にする。 |
| `static bool capturarBytes(Component & componente,std::vector<char> & salida)` | コンポーネントを `salida` にシリアライズする。失敗した場合、または結果が空の場合は `false` を返す。 |
| `static bool aplicarBytes(Component & componente,GameObject & destino,const std::vector<char> & datos)` | `datos` をコンポーネントに読み込み、`destino` を渡して `onLoaded` を呼び出す。コライダーの場合は対象オブジェクトの `Transform` を保持する。データが空の場合、または読み取りに失敗した場合は `false` を返す。 |
| `bool puedePegarComoNuevo(const GameObject & destino) const` | データがあり、カタログがその型を `destino` に追加することを許可している（ルート専用でなく、ファクトリーを持ち、一意性を守り、前提条件を満たす）場合に `true` を返す。 |
| `bool coincideTipo(const Component & destinoComp) const` | データがあり、`destinoComp` がコピー元と同じ正規型である場合は `true` を返す。 |
| `std::unique_ptr<Component> crearCopiaPara(GameObject & destino) const` | コピーされた型の新しいコンポーネントを `destino` 向けに作成し、データを読み込む。新規として貼り付けられない場合や、作成または読み込みに失敗した場合は `nullptr` を返す。 |
| `bool pegarValoresEn(Component & destinoComp,GameObject & destinoObj) const` | `destinoComp` が同じ型であれば、コピーしたデータでその値を上書きする。それ以外の場合や読み込みに失敗した場合は `false` を返す。 |

### [`Objetos/PortapapelesComponente.cpp`](../../FunshiEngineGL/src/Objetos/PortapapelesComponente.cpp)

#### `struct (無名)::EstadoTransform`

コライダーに値を貼り付ける際に保持するために使用される、`Transform` の位置・回転・スケール・フラグのコピー。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `EstadoTransform guardarTransform(const Transform * t)` | `Transform` の位置、回転、スケール、フラグを `EstadoTransform` に保存する。ポインターが null の場合は無効とマークしたものを返す。 |
| `void restaurarTransform(Transform * t,const EstadoTransform & s)` | 両方が有効な場合、保存した値を `Transform` に復元する。 |
| `std::string tipoCanonico(const std::string & tipoCrudo)` | `CatalogoComponentes` に基づくコンポーネント型の正規名を返す。カタログにない場合は型の単純名を返す。 |

### [`Objetos/Prefab.h`](../../FunshiEngineGL/src/Objetos/Prefab.h)

#### `class Prefab`

プレハブ。バイナリの `.prefab` ファイル（ヘッダー `PREB` とバージョン）に保存された、複数回インスタンス化できる `GameObject` のサブツリー。各オブジェクトのプロパティ、コンポーネント、子を保存し、再インスタンス化時には名前とタグを保持しつつシーンが識別子を再割り当てした新しいオブジェクトを作成する。

| 関数 | 説明 |
|---|---|
| `explicit Prefab(const std::string & nombre)` | その名前でプレハブを作成し、asset ルートの `Prefabs/<nombre>.prefab` をパスとして設定する。フォルダが存在しない場合は作成する。 |
| `static std::unique_ptr<Prefab> desdeArchivo(const std::string & ruta)` | 特定のファイルに関連付けられたプレハブを作成する。その名前は拡張子を除いたファイル名である。 |
| `~Prefab() = default` | デフォルトのデストラクター。 |
| `bool guardarDesdeObjeto(GameObject * raiz,EditorController * editor)` | プレハブファイルにヘッダーと `raiz` のサブツリーを書き込む。`editor` は使用しない。ファイルを開けないか書き込みに失敗した場合は `false` を返す。 |
| `GameObject * instanciar(EditorController * editor,GameObject * padre=nullptr)` | サブツリーをデシリアライズし、`EditorController::createGameObject` で `padre` の下にシーンへ挿入して、剛体を更新する。インスタンスのルートを返す。エディターがない場合やファイルを読み込めなかった場合は `nullptr` を返す。 |
| `std::vector<std::pair<std::unique_ptr<GameObject>,GameObject * >> deserializarNodos(GameObject * padre=nullptr,AssetManager * assets=nullptr) const` | プレハブのファイルを読み込み、サブツリーのオブジェクトをシーンに挿入せずに、先行順の (オブジェクト, 親) のペアとして返す。ファイルが存在しない場合、ヘッダーが無効な場合、またはデータが破損している場合は空のベクターを返す。 |
| `const std::string & getNombre() const` | プレハブの名前を返す。 |
| `const std::string & getRutaArchivo() const` | プレハブファイルのパスを返す。 |
| `bool existeArchivo() const` | プレハブのファイルがディスク上に存在する場合は `true` を返す。 |
| `static bool validarArchivo(const std::string & ruta)` | prefab ファイルのヘッダー（マジックナンバーと 1 から現在までのバージョン）を確認し、次の 32 ビット整数を読み取って 0 でないことを要求する。ファイルを開けない場合やこれらの条件を満たさない場合は `false` を返す。 |
| `std::string rutaParaNombre(const std::string & nombre) const` | assets のルート内のパス `Prefabs/<nombre>.prefab` を返す。フォルダ `Prefabs` が存在しない場合は作成する。 |

### [`Objetos/Prefab.cpp`](../../FunshiEngineGL/src/Objetos/Prefab.cpp)

#### `struct (無名)::GameObjectProps`

プレハブファイルから読み込まれた `GameObject` のプロパティ。状態、識別子、サイズ、名前、タグを持つ。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void escribirGameObjectProps(GameObject * obj,std::ofstream & out)` | 状態、識別子、サイズ、24 バイトに切り詰めた名前、タグのブロック `TAG1`、完全な名前を含むブロック `NAM1` をストリームに書き込む。 |
| `GameObjectProps leerGameObjectProps(std::ifstream & in,std::uint32_t versionPrefab)` | `escribirGameObjectProps` が書き込んだオブジェクトのプロパティを読み込む。タグのブロックが無効な場合は `Untagged` を使ってストリームを巻き戻し、バージョン 3 以上の場合にのみ `NAM1` からフルネームを読み込む。 |
| `std::string obtenerNombreComponente(const Component * comp)` | 名前空間やクラスのプレフィックスを除いた、コンポーネントの動的な型の単純名を返す。 |
| `void escribirArbol(GameObject * obj,std::ofstream & out)` | オブジェクトを再帰的にストリームに書き込む。そのプロパティ、コンポーネント数、各コンポーネントの型名・バイトサイズ・データ、その後に子の `GameObject` の数とそれぞれの子である。 |
| `bool leerArbolDiferido(std::ifstream & in,GameObject * padre,std::uint32_t versionPrefab,AssetManager * assets,std::vector<std::pair<std::unique_ptr<GameObject>,GameObject * >> & salida)` | ストリームからオブジェクトを再帰的に読み込み、シーンには挿入せずに識別子 0 の `SimpleObject` として作成する。コンポーネントは `ComponentFactory` で作成し（バージョン 2 以降では未知の型をスキップする）、(オブジェクト, 親) のペアを前順で `salida` に追加する。データが無効または切り詰められている場合は `false` を返す。 |

### [`Objetos/PrefabLibrary.h`](../../FunshiEngineGL/src/Objetos/PrefabLibrary.h)

#### `class PrefabLibrary`

asset ルートの `Prefabs` フォルダのプレハブライブラリ。名前によるキャッシュと正規パスによるキャッシュを保持し、プレハブの再読み込み、作成、取得、一覧表示、削除、名前変更ができる。

| 関数 | 説明 |
|---|---|
| `explicit PrefabLibrary() = default` | デフォルトコンストラクタ。キャッシュが空のライブラリを作成する。 |
| `~PrefabLibrary() = default` | デフォルトのデストラクター。キャッシュ内の prefab を解放する。 |
| `void recargar()` | キャッシュを空にし、プレハブフォルダー内の各 `.prefab` ファイルについてプレハブを 1 つずつ登録する。フォルダーが存在しない場合は作成しない。 |
| `void limpiar()` | 名前別およびパス別のキャッシュのすべてのエントリーを解放する。 |
| `Prefab * crearPrefab(const std::string & nombre,GameObject * raiz,EditorController * editor)` | `raiz` から新しいプレハブを保存してキャッシュに追加する。名前がすでに存在する場合は数字の接尾辞を付ける。`raiz` が null またはシーンのルートの場合、あるいは保存に失敗した場合は `nullptr` を返す。 |
| `Prefab * obtener(const std::string & nombre)` | その名前のプレハブをキャッシュから返す。キャッシュにない場合は、ファイルが存在して有効であれば登録して返す。存在しない場合やファイルが有効でない場合は `nullptr` を返す。 |
| `Prefab * obtenerPorRuta(const std::string & ruta)` | 正規パスをキャッシュキーとして、特定のファイルのプレハブを返す。キャッシュにない場合はファイルを検証して登録する。ファイルが存在しない場合や有効でない場合は `nullptr` を返す。 |
| `std::vector<std::string> listarNombres() const` | 名前別キャッシュにあるプレハブの名前を返す。 |
| `bool borrar(const std::string & nombre)` | `.prefab` ファイルが存在すれば削除し、キャッシュからプレハブを取り除く。常に `true` を返す。 |
| `bool renombrar(const std::string & viejoNombre,const std::string & nuevoNombre)` | prefab のファイル名を変更し、そのキャッシュエントリを新しい名前へ移す。新しい名前がすでにキャッシュにある場合や元のファイルが存在しない場合は `false` を返す。 |
| `std::string directorioPrefabs() const` | アセットルート内の `Prefabs` フォルダのパスを返す。 |

### [`Objetos/SimpleObject.h`](../../FunshiEngineGL/src/Objetos/SimpleObject.h)

#### `class SimpleObject`

独自のジオメトリを持たずコンポーネント（例：`Transform`、ライト、グリッド）のみを含む `GameObject`。`GameObjectFactory` が作成するオブジェクトのクラスであり、`ObjetoEscena` の基底である。

| 関数 | 説明 |
|---|---|
| `explicit SimpleObject(Entity * origin)` | エンティティ `origin` の子としてオブジェクトを作成する。 |
| `SimpleObject()` | 親のないオブジェクトを作成する。 |

### [`Objetos/TagRegistry.h`](../../FunshiEngineGL/src/Objetos/TagRegistry.h)

#### `class TagRegistry`

既知のタグの集合の静的レジストリで、アルファベット順に並べられ、デフォルトの集合（`Untagged`、`gameObject`、`camara` など）から始まる。

| 関数 | 説明 |
|---|---|
| `static void registrar(const std::string & tag)` | タグが空でなければ集合に追加する。 |
| `static std::vector<std::string> registrados()` | 登録済みのタグをアルファベット順で返す。 |
| `static void reiniciarPorDefecto()` | タグの集合をデフォルト値に戻す。 |
| `static std::set<std::string> & tags()` | 初回にデフォルト値で初期化される、タグの静的な集合を返す。 |

## Objetos/Componentes/Audio

`GameObject` にアタッチされるオーディオコンポーネント。`AudioSource` はグローバルまたは空間的な効果音を再生し、`Musica` はエンジンがクロスフェードで再生するトラックの順序付きリストを保持する。どちらもファイルパスを保存し、play モードでシーンが注入する `AudioEngine` に再生を委譲する。

### [`Objetos/Componentes/Audio/AudioSource.h`](../../FunshiEngineGL/src/Objetos/Componentes/Audio/AudioSource.h)

#### `class AudioSource`

サウンドソースのコンポーネント。クリップのパス、音量、ループ、play に入ったときの自動再生、サウンドがグローバル（2D）か空間（3D）かを保持する。注入された `AudioEngine` を通じてクリップを再生・停止し、空間サウンドの場合はフレームごとにサウンドの位置をオブジェクトの位置で更新する。

| 関数 | 説明 |
|---|---|
| `void serializeComponent(std::ostream * file) override` | コンポーネントをバイナリで書き込む。バージョンとペイロード長を含むヘッダー `AUD1`、プロジェクトの assets のルートからの相対クリップパス、音量、およびループ、自動再生、空間化のフラグを書き込む。ストリームが有効でない場合は何もしない。 |
| `void deserializeComponent(std::istream * file) override` | ヘッダー `AUD1` 付きの形式とヘッダーなしの形式の両方を受け付けてバイナリからコンポーネントを読み込み、パスを絶対パスに変換する。ヘッダーまたはパスの長さが無効な場合は `failbit` を立てる。ヘッダーなしの形式で空間フラグがない場合は `false` にする。 |
| `AudioSource() = default` | デフォルトコンストラクタ。クリップなし、音量 1、ループなし、自動再生なし、グローバルサウンド、エンジンなしで初期化する。 |
| `void setMotor(AudioEngine * m)` | コンポーネントが再生に使う非所有の `AudioEngine` を割り当てる。 |
| `AudioEngine * getMotor() const` | 割り当てられた `AudioEngine` を返す。ない場合は `nullptr` を返す。 |
| `const std::string & getRutaClip() const` | オーディオファイルの絶対パスを返す。 |
| `void setRutaClip(std::string ruta)` | オーディオファイルのパスを割り当てる。 |
| `float getVolume() const` | クリップの音量を返す。 |
| `void setVolume(float v)` | 次回の再生時に適用されるクリップの音量を割り当てる。 |
| `bool isLoop() const` | クリップがループ再生されるかどうかを返す。 |
| `void setLoop(bool b)` | クリップをループ再生するかを指定する。 |
| `bool isReproduccionAutomatica() const` | プレイ開始時にクリップが自動的に再生されるかどうかを返す。 |
| `void setReproduccionAutomatica(bool b)` | play 開始時にクリップを自動再生するかを指定する。 |
| `bool isEspacial() const` | サウンドが空間（3D）の場合は `true` を、グローバル（2D）の場合は `false` を返す。 |
| `void setEspacial(bool b)` | 空間サウンド（3D、`true`）とグローバルサウンド（2D、`false`）を選択する。 |
| `void onUpdate(GameObject & owner,float deltaTime) override` | サウンドが空間的で再生中の場合、現在のハンドルについて `owner` の現在のグローバル位置をエンジンに送る。それ以外の場合は何もしない。同じハンドルとエンジンに最後に送った位置から変わった場合にだけ位置をキューに入れる。`reproducir` または `detener` の後は、次の位置を必ず送る。 |
| `void reproducir()` | 以前の再生を停止し、設定された音量とループでクリップの再生をエンジンのキューに入れ、返された handle を保存する。エンジンが割り当てられていない場合は `std::cerr` に警告を書き込み、再生しない。 |
| `void detener()` | 現在のハンドルのサウンドがあればエンジンで停止し、コンポーネントを再生していない状態としてマークする。 |
| `bool isReproduciendo() const` | 直近の再生で有効なハンドルが得られ、コンポーネントから停止されていない場合に `true` を返す。 |

### [`Objetos/Componentes/Audio/AudioSource.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Audio/AudioSource.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool siguenBytesDeOtroBloqueLegacy(std::istream & file)` | ヘッダーなしのバイナリ形式で `AudioSource` を読み込む際、後続のバイトを消費せずに検査し、それらが別のブロック（タグのマーカー `TAG1`、または別コンポーネントの名前のように 3〜64 の長さの後に大文字が続くもの）に属する場合は `true` を返す。ストリームの位置は常に復元する。 |

### [`Objetos/Componentes/Audio/Musica.h`](../../FunshiEngineGL/src/Objetos/Componentes/Audio/Musica.h)

#### `class Musica`

音楽プレーヤーのコンポーネント。トラックのパスの順序付きリスト、音量、クロスフェードの時間、play に入ったときの自動再生、リストをリピートするかどうかを保持する。リストを注入された `AudioEngine` に渡し、そちらがクロスフェードでトラックを順に切り替える。

| 関数 | 説明 |
|---|---|
| `void serializeComponent(std::ostream * file) override` | コンポーネントをバイナリで書き込む。バージョンとペイロード長を含むヘッダー `MUS1`、トラック数とプロジェクトの assets のルートからの各相対パス、音量、フェードの長さ、および自動再生と繰り返しのフラグを書き込む。ストリームが有効でない場合は何もしない。 |
| `void deserializeComponent(std::istream * file) override` | リストを空にし、ヘッダー付きの形式とヘッダーなしの形式の両方を受け付けてバイナリからコンポーネントを読み込み、各パスを絶対パスに変換する。ヘッダー、トラック数、またはいずれかのパスの長さがシリアライズの制限を超える場合は `failbit` を立てる。 |
| `Musica() = default` | デフォルトコンストラクタ。空のリスト、音量 1、フェード 2 秒、自動再生とリピートが有効、エンジンなしで初期化する。 |
| `void setMotor(AudioEngine * m)` | コンポーネントが再生に使う非所有の `AudioEngine` を割り当てる。 |
| `AudioEngine * getMotor() const` | 割り当てられた `AudioEngine` を返す。ない場合は `nullptr` を返す。 |
| `const std::vector<std::string> & getRutas() const` | 再生順に並んだトラックのパスのリストを返す。 |
| `void setRutas(std::vector<std::string> nuevas)` | トラックのパスのリストを置き換える。 |
| `void anadirRuta(std::string ruta)` | リストの末尾に `ruta` を追加する。空のパスは無視する。 |
| `void quitarRuta(std::size_t indice)` | `indice` のトラックを取り除く。インデックスが範囲外の場合は何もしない。 |
| `void moverRuta(std::size_t desde,std::size_t hasta)` | トラックを位置 `desde` から位置 `hasta` に移動する。両者が等しい場合やいずれかが範囲外の場合は何もしない。 |
| `float getVolume() const` | 音楽の音量を返す。 |
| `void setVolume(float v)` | 音楽の音量を割り当てる。 |
| `float getDuracionFundido() const` | トラック間のフェードの長さを秒単位で返す。 |
| `void setDuracionFundido(float d)` | トラック間のフェードの長さを秒単位で割り当てる。 |
| `bool isReproduccionAutomatica() const` | プレイ開始時に音楽が自動的に始まるかどうかを返す。 |
| `void setReproduccionAutomatica(bool b)` | play 開始時に音楽を自動的に開始するかを指定する。 |
| `bool isRepetirLista() const` | 最後のトラックが終わったときに最初のトラックに戻るかどうかを返す。 |
| `void setRepetirLista(bool b)` | 最後のトラックが終わったときに最初のトラックへ戻るかを指定する。 |
| `void reproducir()` | 繰り返しオプションとともにトラックのリスト全体をエンジンに渡し、設定された音量とフェードで最初のトラックを開始する。エンジンがない場合やリストが空の場合は何もしない。 |
| `void detener()` | 設定された長さのフェードアウトでミュージックを停止するようエンジンに要求する。エンジンがない場合は何もしない。 |

## Objetos/Componentes/Colliders

`GameObject` にアタッチされるコリジョンコンポーネント。抽象基底クラス `Collider` は半径、オフセット用のローカル transform、ワイヤーフレームの色、接触、および必要に応じて構築される Bullet の形状を保持する。各派生クラス（球、ボックス、カプセル、メッシュ、地形、tilemap）は具体的な `btCollisionShape` を作成し、そのワイヤーフレームを描画する。`TiposShapeBullet` は RTTI なしで Bullet の形状を識別する。

### [`Objetos/Componentes/Colliders/CapsuleCollider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/CapsuleCollider.h)

#### `class CapsuleCollider`

カプセル形状のコライダー。高さ `altura` の円柱の両端に半径 `radio` の半球を持ち、ローカル軸 X、Y または Z に沿って向く。軸に対応する `btCapsuleShape` シェイプを作成し、`Collider` のデータの後に専用ブロックで高さと軸をシリアライズする。

| 関数 | 説明 |
|---|---|
| `CapsuleCollider(float radio,float altura,Transform * transformOfDadObject,GameObject * owner=nullptr)` | 指定された半径、0 を下限とする円柱の高さ、親の transform、所有者でカプセルを作成する。初期の軸は Y である。 |
| `float getAltura() const` | 半球を除いた円柱部分の高さを返す。 |
| `void setAltura(float altura)` | 円柱の高さを最小 0 に制限して割り当て、変わった場合はコリジョン形状を無効化する。有限でない値は無視する。 |
| `int getEje() const` | カプセルのローカル軸を返す（0 = X、1 = Y、2 = Z）。 |
| `void setEje(int eje)` | ローカル軸を 0〜2 の範囲に制限して割り当て、変わった場合はコリジョン形状を無効化する。 |
| `void mediaCaja(float salida[3]) const` | カプセルを含むローカルボックスの半寸法を `salida` に書き込む。横断方向の軸では半径、カプセルの軸では半径と高さの半分の和である。 |
| `std::unique_ptr<btCollisionShape> createCollisionShape() override` | 軸に応じて、現在の半径と高さで `btCapsuleShapeX`、`btCapsuleShape` または `btCapsuleShapeZ` を作成する。 |
| `void dibujarCollider(const float color[4]) override` | カプセルのワイヤーフレームを、そのグローバルな transform に指定した色（null の場合は緑）で描画する。円柱の両端の円、軸を含む 2 つの平面上の輪郭、側面の線を、1 つの線のバッチで描画する。 |
| `void serializeComponent(std::ostream * fileNamePathContentObject) override` | `Collider` のデータを書き込み、その後にマーカー、バージョン、高さ、軸を含む独自のブロックを書き込む。 |
| `void deserializeComponent(std::istream * fileNamePathContentObject) override` | `Collider` のデータを読み込み、続いてカプセル独自のブロックを読み込んで、高さと軸をそのセッターで適用する。ブロックのマークまたはバージョンが無効な場合は `failbit` を立てる。 |

#### `enum CapsuleCollider::Eje`

カプセルのローカル軸：`EjeX`（0）、`EjeY`（1）または `EjeZ`（2）。

### [`Objetos/Componentes/Colliders/Collider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/Collider.h)

#### `class Collider`

衝突の抽象基底コンポーネント。`createCollisionShape` が必要に応じて 1 回だけ作成する Bullet のシェイプ、所有者に対するオフセットのローカル transform、ワイヤーフレーム用のラインバッチを所有する。さらに半径、シーン内での表示、任意の色、接触中のコライダーのリストを保持する。派生クラスは `createCollisionShape` と `dibujarCollider` を実装する。

| 関数 | 説明 |
|---|---|
| `LineBatch & obtenerWireBatch()` | ワイヤーフレームのラインバッチを返す。初回はアクティブなレンダーバックエンドで作成する。有効なグラフィックスコンテキストが必要である。 |
| `void serializeComponent(std::ostream * fileNamePathContentObject) override` | マーカーとバージョン（カスタム色がある場合は 2、ない場合は 1）、シーンでの表示状態、半径、親の transform、ローカルの transform を書き込み、バージョン 2 ではフラグと色の 4 チャンネルも書き込む。 |
| `void deserializeComponent(std::istream * fileNamePathContentObject) override` | 色をリセットし、`serializeComponent` が書き出したデータを読み込む。マークなしの形式も受け付ける（その場合、可視性は `false` になる）。バージョンが無効な場合は `failbit` を立て、ローカル transform のギズモを無効のままにする。 |
| `virtual std::unique_ptr<btCollisionShape> createCollisionShape() = 0` | 純粋仮想メソッド。各派生クラスが具体的な Bullet の形状を構築して返す。 |
| `Collider(float radio,Transform * transformOfDadObject,GameObject * owner=nullptr)` | 半径、親の transform、所有者を保存し、ギズモを無効にした単位行列のローカル transform を作成し、色をデフォルトの緑にする。 |
| `virtual void setRadio(float radio)` | 半径が正で現在の値と異なる場合、それを割り当ててコリジョン形状を無効化する。それ以外の場合は何もしない。 |
| `virtual float getRadio()` | コライダーの半径を返す。 |
| `Transform * getDadTransform()` | 構築時に受け取った親オブジェクトの transform（非所有）を返す。 |
| `Transform * getTransform()` | コライダーのオフセット用ローカル Transform を返す。コライダーがその所有者である。 |
| `GameObject * getOwner() const` | 所有者の `GameObject`（非所有）を返す。ない場合は `nullptr` を返す。 |
| `bool estaVisibleEnEscena() const` | コライダーのワイヤーフレームがシーンに表示されるかどうかを返す。 |
| `void setVisibleEnEscena(bool visible)` | collider のワイヤーフレームをシーンに表示するかを指定する。 |
| `bool tieneColorPersonalizado() const` | collider がカスタムのワイヤーフレーム色を使うかどうかを返す。 |
| `void setColorPersonalizado(bool activo)` | カスタムのワイヤーフレーム色の使用を有効または無効にする。 |
| `const float * getColor() const` | ワイヤーフレームの色の 4 つの RGBA チャンネルへの読み取り専用ポインターを返す。 |
| `float * getColor()` | ワイヤーフレームの色の 4 つの RGBA チャンネルへの変更可能なポインターを返す。 |
| `void setColor(float r,float g,float b,float a=1.0f)` | ワイヤーフレームの RGBA 色を、各チャンネルを 0〜1 に制限して割り当てる。有限でないチャンネルは以前の値を保持する。 |
| `void restablecerColor()` | カスタム色を無効にし、デフォルトの不透明な緑に戻す。 |
| `void registrarContacto(Collider * otro)` | `otro` が null でなく、この collider 自身でもなく、まだ登録されていない場合に、接触リストへ追加する。 |
| `void limpiarContactos()` | 接触のリストを空にする。 |
| `void olvidarContacto(const Collider * otro)` | 例えば物理ワールドから出たときなどに、`otro` を接触のリストから取り除く。 |
| `std::size_t cantidadContactos() const` | 接触中のコライダーの数を返す。 |
| `Collider * contactoEnIndice(std::size_t indice) const` | 位置 `indice` にある接触中のコライダーを返す。範囲外の場合は `nullptr` を返す。 |
| `Transform getGlobalTransform() const` | コライダーのグローバルな transform を値で返す。所有者のグローバル行列にローカル transform を掛けたものであり、所有者がない場合は親の transform を使い、どちらもない場合はローカル transform のコピーを返す。所有者のグローバル transform は毎回要求し、合成は `componerConPadre` を通るため、何も変わっていなければ結果を再利用する。 |
| `Transform componerConPadre(int camino,Transform * padre) const` | `padre` とローカル transform を合成し、行列を新しい `Transform` に分解する（有限でない場合は既定値のまま）。経路と、親およびローカルの 10 個の値が前回の問い合わせとビット単位で同じなら、再計算せずに保存済みのコピーを返す。 |
| `btCollisionShape * getCollisionShape()` | Bullet の形状（非所有）を返す。初回は `createCollisionShape` で作成し、派生クラスが `nullptr` を返した場合は現在の半径の `btSphereShape` を使う。形状はコライダーが存在する間、または無効化されるまで存続する。 |
| `void invalidateCollisionShape()` | キャッシュされた Bullet の形状を破棄し、次の `getCollisionShape` で再構築されるようにする。その形状を持つ剛体を保持する側は、剛体を再構築する必要がある。 |
| `virtual void dibujarCollider(const float color[4]) = 0` | 純粋仮想メソッド。各派生クラスが、指定した RGBA カラー（null の場合はデフォルトの緑）でワイヤーフレームを描画する。 |
| `virtual bool soloEstatico() const` | 形状が静的ボディのみを許容するか（`RigidBody` は質量 0 でシミュレートする）を返す。基本実装では `false` を返す。 |
| `virtual bool isCollision(Collider * other)` | 両コライダーのグローバル位置間の距離が半径の和より小さい場合に `true` を返す。`other` が null の場合は `false` を返す。 |
| `~Collider() = default` | デフォルトの仮想デストラクター。ワイヤーフレームのラインバッチ、Bullet の形状、ローカル transform を破棄するために `.cpp` で定義されている。 |

#### `struct Collider::MemoTransformGlobal`

コライダーが最後に合成したグローバル transform。有効かどうか、使用した経路（所有者または親の transform）、その計算における親とローカル transform の 10 個の値、および結果を持つ。

### [`Objetos/Componentes/Colliders/Collider.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/Collider.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `float acotarCanalColor(float v,float defecto)` | 0 から 1 の範囲に制限した `v` を返す。`v` が有限でない場合は `defecto` を返す。 |
| `void capturarTransform10(Transform * t,float out[10])` | `buildMatrixFromTransform` が読む 10 個の値（平行移動 3、角度と軸による回転 4、スケール 3）を `out` にコピーする。 |

### [`Objetos/Componentes/Colliders/CubeCollider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/CubeCollider.h)

#### `class CubeCollider`

3 つの半寸法で定義される有向ボックス形状のコライダー。基底の半径はそのうち最大のものと等しく保たれる。`btBoxShape` を作成する。

| 関数 | 説明 |
|---|---|
| `void serializeComponent(std::ostream * file) override` | 4 バイトのマーカー、`Collider` のデータ、および 3 つの半寸法を書き込む。ストリームが有効でない場合は何もしない。 |
| `void deserializeComponent(std::istream * file) override` | `Collider` のデータを読み込み、ブロックがボックスのマークで始まる場合は 3 つの半寸法を読み込む。マークがない場合は、半径を 3 軸すべての半寸法として使う。 |
| `CubeCollider(float radio,Transform * transformOfDadObject,GameObject * owner=nullptr)` | 3 つの半寸法がすべて `radio` に等しい立方体を作成する。 |
| `CubeCollider(float hx,float hy,float hz,Transform * transformOfDadObject,GameObject * owner=nullptr)` | 指定された半寸法（正でないものは 0.5）と、それらの最大値に等しい半径（最小 0.01）でボックスを作成する。 |
| `void setRadio(float radio) override` | `r` が正の場合、それを半径および 3 軸すべての半寸法として割り当て、コリジョン形状を無効化する。 |
| `void setHalfExtents(float hx,float hy,float hz)` | 正の半寸法を割り当て（正でないものは無視する）、半径をその最大値に更新し、コリジョン形状を無効化する。 |
| `const float * getHalfExtents() const` | ボックスの 3 つの半寸法へのポインターを返す。 |
| `std::unique_ptr<btCollisionShape> createCollisionShape() override` | 現在の半寸法で `btBoxShape` を作成する。 |
| `void dibujarCollider(const float color[4]) override` | ボックスの辺を、そのグローバルな transform に指定した色（null の場合は緑）で、1 つの線のバッチで描画する。 |

### [`Objetos/Componentes/Colliders/EsfereCollider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/EsfereCollider.h)

#### `class EsfereCollider`

半径のみで定義される球形のコライダー。`btSphereShape` を作成する。

| 関数 | 説明 |
|---|---|
| `EsfereCollider(float radio,Transform * transformOfDadObject,GameObject * owner=nullptr)` | 指定された半径、親の transform、所有者で球を作成する。 |
| `std::unique_ptr<btCollisionShape> createCollisionShape() override` | 現在の半径で `btSphereShape` を作成する。 |
| `void dibujarCollider(const float color[4]) override` | 球のワイヤーフレームを、そのグローバルな transform に指定した色（null の場合は緑）で描画する。8 本の経線と 4 本の緯線を 1 つの線のバッチで描画する。 |

### [`Objetos/Componentes/Colliders/MallaCollider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/MallaCollider.h)

#### `class MallaCollider`

所有者の `Model` コンポーネントのメッシュから派生したコライダー。凸モードでは頂点の凸包を作成し、凹モードでは独自の三角形メッシュ上に `btBvhTriangleMeshShape` を作成する。後者は静的ボディのみを受け付ける。

| 関数 | 説明 |
|---|---|
| `void serializeComponent(std::ostream * file) override` | メッシュが凹形状の場合は 4 バイトのマーカーと凹形状フラグを書き込み、その後に `Collider` のデータを書き込む。ストリームが有効でない場合は何もしない。 |
| `void deserializeComponent(std::istream * file) override` | ブロックがマークで始まる場合は凹フラグを読み込み（そうでなければ凸のまま）、続いて `Collider` のデータを読み込み、形状と三角形メッシュを破棄して再構築させる。 |
| `MallaCollider(float radio,Transform * transformOfDadObject,GameObject * owner=nullptr)` | 指定された半径、親の transform、所有者で、凸モードのメッシュコライダーを作成する。 |
| `bool esConcava() const` | 形状が凹の三角形メッシュとして構築される場合は `true` を返す。 |
| `void setConcava(bool concava)` | 凹形状モードと凸形状モードを切り替え、変わった場合は形状と三角形メッシュを破棄する。 |
| `bool soloEstatico() const override` | 凹形状モードでは `true` を返す。Bullet は動的ボディで三角形メッシュをシミュレートしないためである。 |
| `std::unique_ptr<btCollisionShape> createCollisionShape() override` | 所有者の `Model` から形状を構築する。凹モードではメッシュの縮退していない三角形による `btBvhTriangleMeshShape`、凸モードではパフォーマンス設定に従って簡略化した頂点の凸包である。所有者、モデル、または有効な三角形がない場合は `nullptr` を返す。 |
| `~MallaCollider()` | コリジョン形状が参照する三角形メッシュより先に、その形状を解放する。 |
| `void dibujarCollider(const float color[4]) override` | そのグローバルな transform に、指定した色または緑で、凸包の点を結ぶ閉じた折れ線を描画する。形状が凸包でない場合はモデルの境界ボックスを、それもない場合は半径の大きさのボックスを描画する。凸包の線は描画の間で保持され、形状が作り直されたときか色が変わったときにのみ作り直される。ボックスは描画のたびに作られる。 |
| `const LineBuilder * lineasDepuracion() const` | 直前の `dibujarCollider` で作ったワイヤーフレームの線を返す。まだ描画していない場合は `nullptr` を返す。 |

### [`Objetos/Componentes/Colliders/TerrenoCollider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/TerrenoCollider.h)

#### `class TerrenoCollider`

同じオブジェクトの `Terreno` コンポーネントのコライダー。`FormaFisicaTerreno` で簡略化されたブロックに分割された複合シェイプを構築し、穴のあるセルには衝突を持たせず、高さと穴のリビジョンに合わせて最新の状態に保つ。静的ボディのみを受け付ける。

| 関数 | 説明 |
|---|---|
| `TerrenoCollider(float radio,Transform * transformOfDadObject,GameObject * owner=nullptr)` | 指定された半径、親の transform、所有者と、空の `FormaFisicaTerreno` でコライダーを作成する。 |
| `std::unique_ptr<btCollisionShape> createCollisionShape() override` | 地形データから、簡略化したセルでブロック単位の複合形状を構築し、使用した高さと穴のリビジョンを保存する。地形またはデータがない場合は空の `btCompoundShape` を返す。 |
| `void dibujarCollider(const float color[4]) override` | そのグローバルな transform に、コリジョンブロックごとにブロックの最小・最大の高さを持つボックスを、指定した色または緑で描画する。ボックスは高さのリビジョンが変わったときにのみ再計算される。 |
| `bool soloEstatico() const override` | 常に `true` を返す。地形は静的ボディにしかなれない。 |
| `~TerrenoCollider() = default` | デフォルトのデストラクター。`FormaFisicaTerreno` が完全な型である `.cpp` で定義されている。 |
| `Sincronizacion sincronizar()` | 地形の高さと穴のリビジョンを使用済みのものと比較し、変わっていれば変更された領域のブロックのみを再構築する。変更がない場合や形状がない場合は `AlDia`、ブロックを再構築した場合は `Region`、領域を特定できず形状を再作成する必要がある場合は `Completa` を返す。 |
| `const FormaFisicaTerreno * forma() const` | 形状のブロックを構築する `FormaFisicaTerreno` を返す。 |

#### `enum TerrenoCollider::Sincronizacion`

`TerrenoCollider::sincronizar` の結果：`AlDia`（変更なし）、`Region`（同じシェイプ内で影響を受けたブロックを再構築し、ボディをワールドに再投入する必要がある）または `Completa`（シェイプを再作成する必要がある）。

#### `struct TerrenoCollider::CajaBloque`

ワイヤーフレーム用にキャッシュされた地形の衝突ブロックのボックス。中心と半寸法を持つ。

### [`Objetos/Componentes/Colliders/TerrenoCollider.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/TerrenoCollider.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `const Terreno * terrenoDe(GameObject * owner)` | `owner` の `Terreno` コンポーネントを返す。`owner` が null の場合やそれを持たない場合は `nullptr` を返す。 |

### [`Objetos/Componentes/Colliders/TilemapCollider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/TilemapCollider.h)

#### `class TilemapCollider`

所有者の `Tilemap` コンポーネントのコライダー。完全なボックスと矩形のタイルには薄いボックスを、ポリゴンには押し出した凸包を使って複合シェイプを組み立てる。`sincronizar` はタイルマップのリビジョンが変わるとシェイプを無効化する。

| 関数 | 説明 |
|---|---|
| `TilemapCollider(float radio,Transform * transformOfDadObject,GameObject * owner=nullptr)` | 指定された半径、親の transform、所有者でコライダーを作成する。生存中の `TilemapCollider` の数にこのインスタンスを加える。 |
| `~TilemapCollider() override` | 生存中の `TilemapCollider` の数からこのインスタンスを差し引く。 |
| `static int instanciasVivas()` | プロセス内で生存中の `TilemapCollider` の数を返す。0 の場合、`EditorController::sincronizarTilemaps` はシーンを走査しない。 |
| `std::unique_ptr<btCollisionShape> createCollisionShape() override` | タイルマップの各ボックスに対して半奥行き 0.5 の `btBoxShape` を、各ポリゴンに対して押し出した `btConvexHullShape` を持つ複合形状を作成し、使用したリビジョンを保存する。タイルマップがない場合は空の複合形状を返す。 |
| `void dibujarCollider(const float color[4]) override` | そのグローバルな transform に、指定した色または緑で、タイルマップの各ボックスと押し出した各ポリゴンの辺を描画する。所有者またはタイルマップがない場合は何もしない。線は描画の間で保持され、タイルマップ、そのリビジョン、または色が変わったときにのみ作り直される。 |
| `const LineBuilder * lineasDepuracion() const` | 直前の `dibujarCollider` で作ったワイヤーフレームの線を返す。まだ描画していない場合は `nullptr` を返す。 |
| `bool sincronizar()` | 前回の構築以降に tilemap のリビジョンが変わっていれば、コリジョン形状を無効化して `true` を返す。そうでなければ `false` を返す。 |

### [`Objetos/Componentes/Colliders/TilemapCollider.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/TilemapCollider.cpp)

#### `struct (無名)::Tramo`

タイルマップのローカル空間における衝突ボックス。結合された完全なタイルの水平な区間、またはタイルの矩形を表し、中心、X と Y の半寸法、Z 軸周りの回転を持つ。

#### `struct (無名)::PoligonoLocal`

タイルマップのローカル空間に変換されたタイルの衝突ポリゴン。奥行き方向に押し出すための 2D 頂点とレイヤーの Z 座標を持つ。

#### `struct (無名)::FormasTilemap`

タイルマップから収集されたシェイプの集合。ボックス（`Tramo`）とポリゴン（`PoligonoLocal`）を持つ。

#### `class (無名)::CompoundTilemapShape`

子シェイプ（ボックスと凸包）を所有し、破棄時にそれらを解放する `btCompoundShape`。

| 関数 | 説明 |
|---|---|
| `void agregarForma(const btTransform & transformada,std::unique_ptr<btCollisionShape> hija)` | 指定された変換で `hija` を子シェイプとして追加し、その所有権を取得する。null ポインタは無視する。 |
| `~CompoundTilemapShape() override` | 複合形状からすべての子形状を取り除き、その後それらを解放する。 |

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `FormasTilemap recolectarFormas(const Tilemap & tilemap)` | タイルマップの衝突を持つレイヤーを、その位置、回転、スケールを適用しながら走査し、ボックス（各行で連続する完全ボックスのタイルを区間にまとめ、矩形を追加したもの）とタイルの多角形を返す。タイルセットが有効でない場合は空の集合を返す。 |
| `void armarLineasFormas(const Tilemap & tilemap,const float trazo[4],LineBuilder & builder)` | `builder` を空にし、タイルマップのローカル空間における衝突形状の辺を色 `trazo` で追加する。各ボックスは Z 回転した 12 辺の角柱、各ポリゴンは Z 方向に押し出して上面・下面・垂直の辺を持つ。 |

### [`Objetos/Componentes/Colliders/TiposShapeBullet.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/TiposShapeBullet.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline btCompoundShape * comoCompuesta(btCollisionShape * shape)` | Bullet の型が複合形状であれば `shape` を `btCompoundShape` に変換して返し、null または別の型であれば `nullptr` を返す。RTTI は使用しない。 |
| `inline btBoxShape * comoCaja(btCollisionShape * shape)` | Bullet の型がボックスであれば `shape` を `btBoxShape` に変換して返し、null または別の型であれば `nullptr` を返す。RTTI は使用しない。 |
| `inline btConvexHullShape * comoCascoConvexo(btCollisionShape * shape)` | Bullet の型が凸包であれば `shape` を `btConvexHullShape` に変換して返し、null または別の型であれば `nullptr` を返す。RTTI は使用しない。 |

## Objetos/Componentes/Efectos

`GameObject` に追加されるビジュアルエフェクトとアニメーションのコンポーネント。スキニングを伴うスケルタルアニメーション（`AnimadorEsqueletico`）、クリップによる `Transform` のアニメーション（`AnimadorTransform`）、パーティクルの放出（`EmisorParticulas`）、画面のポストプロセス（`EfectoPantalla`）、およびボーンへのオブジェクトのアタッチ（`SocketHueso`）を含む。各コンポーネントはシーン内でバイナリとしてシリアライズされ、そのパスを assets のルートからの相対パスで保存する。

### [`Objetos/Componentes/Efectos/AnimadorEsqueletico.h`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/AnimadorEsqueletico.h)

#### `class RitmoFueraDeCamara`

アニメーターの経過時間を蓄積し、描画されたかどうかと `ConfigRendimiento::AnimacionFueraDeCamara` モードに応じて評価のタイミングを決める。表示されているかモードが `Normal` なら常に評価し、見えていない間は `Reducir` では 4 フレームごと、`Pausar` では評価しない。

| 関数 | 説明 |
|---|---|
| `float paso(bool visto,float deltaTime,ConfigRendimiento::AnimacionFueraDeCamara modo)` | `deltaTime` を累積時間に加算し、このフレームで評価すべき場合（可視、`Normal` モード、または `Reducir` で 4 フレームごと）は累積時間全体を返す。そうでない場合は -1 を返す。 |
| `float tomar()` | 累積時間を返し、アキュムレーターと非表示フレームのカウンタを 0 にリセットする。 |

#### `class AnimadorEsqueletico`

スケルタルアニメーションのコンポーネント。兄弟の `Model` の `Mesh` の `DatosEsqueleto` のクリップを再生し、`MeshRenderer` とシャドウパスが使用するボーン行列をフレームごとに計算する。速度、ループ、クリップ間のブレンド、`.animgraph.json` によるステートマシン、ルートボーンの移動の無視、カメラ上でのボーンの非表示、カメラ外での評価の削減をサポートする。

| 関数 | 説明 |
|---|---|
| `AnimadorEsqueletico()` | デフォルトコンストラクタ。速度 1、ループ有効、再生中、0.2 秒のブレンド、クリップもグラフもなしで初期化する。 |
| `const std::string & clipActivo() const` | アクティブなクリップの名前を返す（空はスケルトンの最初のクリップを意味する）。 |
| `void setClipActivo(const std::string & nombre)` | ブレンドなしでアクティブなクリップを変更し、時間をリセットする。名前が同じ場合は何もしない。 |
| `void reproducirClip(const std::string & nombre,float duracionBlend=-1.0f,bool bucle=true)` | 指定されたループでクリップ `nombre` に切り替え、時間をリセットして再生を有効にする。直前のポーズがありクリップが変わる場合は、`duracionBlend` 秒のブレンドを開始する（負の場合はデフォルトの長さ、最大 10）。 |
| `float velocidad() const` | 再生速度の倍率を返す。 |
| `void setVelocidad(float velocidad)` | 再生速度を [0, 100] に制限して割り当てる。有限でない値は無視する。 |
| `bool bucle() const` | アクティブなクリップがループで繰り返される場合に `true` を返す。 |
| `void setBucle(bool bucle)` | アクティブなクリップのループ再生を有効または無効にする。 |
| `bool reproduciendo() const` | アニメーターが時間を進めている場合は `true` を返す。 |
| `void setReproduciendo(bool reproduciendo)` | アニメーション時間の進行を開始または停止する。 |
| `float duracionBlend() const` | クリップ間のブレンドのデフォルトの長さを秒単位で返す。 |
| `void setDuracionBlend(float segundos)` | ブレンドのデフォルトの長さを [0, 10] 秒に制限して割り当てる。有限でない値は無視する。 |
| `bool ignorarRootMotion() const` | ポーズを評価する際にルートボーンの平行移動を破棄する場合に `true` を返す。 |
| `void setIgnorarRootMotion(bool ignorar)` | ルートボーンの移動成分の破棄を有効または無効にし、次のフレームで評価を強制する。 |
| `const std::vector<std::string> & huesosOcultos() const` | カメラパスで子孫とともに非表示にするボーン名のリストを返す。 |
| `std::string huesosOcultosTexto() const` | 非表示のボーンをカンマで連結して返す。 |
| `void setHuesosOcultos(const std::string & listaComas)` | カンマまたはセミコロンで区切られたテキストから非表示ボーンのリストを置き換える。空白を除去し、空のものと重複は省く。次のフレームで評価を強制する。 |
| `void setHuesosOcultos(std::vector<std::string> lista)` | 指定された名前で非表示ボーンのリストを置き換える。空白を除去し、空のものと重複は省く。次のフレームで評価を強制する。 |
| `bool ocultarHuesosEnSombras() const` | 非表示のボーンがシャドウパスでも非表示になる場合に `true` を返す。 |
| `void setOcultarHuesosEnSombras(bool ocultar)` | 非表示ボーンをシャドウでも非表示にするかを指定し、次のフレームで評価を強制する。 |
| `float tiempoActual() const` | アクティブなクリップの再生時間を秒単位で返す。 |
| `void reiniciar()` | 時間を 0 にし、進行中のブレンドをキャンセルし、クリップ終了マークを消去する。 |
| `const std::string & rutaGrafoEstado() const` | アニメーションステートグラフ（`.animgraph.json`）のパスを返す。使用しない場合は空になる。 |
| `void setRutaGrafoEstado(const std::string & ruta)` | ステートグラフのパスを割り当て、`recargarGrafoEstado` でディスクから再ロードする。 |
| `void setGrafoEnMemoria(std::shared_ptr<const GrafoAnimacion> grafo)` | ディスクを読まずに指定されたグラフを使う。そのグラフでステートマシンをリセットし、初期状態をブレンドなしで適用する。 |
| `const std::shared_ptr<const GrafoAnimacion> & grafo() const` | 読み込まれたステートグラフを返す。存在しない場合は null ポインターを返す。 |
| `const std::string & errorGrafo() const` | グラフの読み込みにおける最後の失敗の理由を返す。ない場合は空文字列を返す。 |
| `void recargarGrafoEstado()` | 現在のグラフを破棄し、パスがあれば絶対パスに変換した JSON から読み込む。成功した場合はマシンをリセットして初期状態を適用し、失敗した場合は理由を `errorGrafo` に保存してマシンをグラフなしの状態にする。 |
| `MaquinaEstadosAnimacion & maquinaEstados()` | アニメーションのステートマシンへの変更可能な参照を返す。 |
| `const MaquinaEstadosAnimacion & maquinaEstados() const` | アニメーションのステートマシンへの定数参照を返す。 |
| `void setParamBool(const std::string & nombre,bool valor)` | ステートマシンのブール型パラメータを割り当てる。 |
| `void setParamInt(const std::string & nombre,int valor)` | ステートマシンの整数型パラメータを割り当てる。 |
| `void setParamFloat(const std::string & nombre,float valor)` | ステートマシンの浮動小数点型パラメータを割り当てる。 |
| `void dispararTrigger(const std::string & nombre)` | ステートマシンのトリガーを発火させる。 |
| `std::string nombreEstadoActual() const` | ステートマシンの現在の状態の名前を返す。 |
| `const std::vector<glm::mat4> & matricesHuesos() const` | カメラパス用の、フレームの最終的なスキニング行列を返す。非表示のボーンはスケールゼロに縮退させる。 |
| `const std::vector<glm::mat4> & matricesHuesosSombras() const` | シャドウパス用のスキニング行列を返す。`ocultarHuesosEnSombras` が有効な場合やそれが存在しない場合を除き、完全な行列（ボーンを非表示にしない）を返す。 |
| `bool tienePoseValida() const` | 評価済みのボーン行列がすでにある場合は `true` を返す。 |
| `bool obtenerMatrizHueso(const std::string & nombreHueso,glm::mat4 & outMatrizModelo) const` | 直近の評価における指定したボーンのグローバル変換（モデル空間、オフセット行列なし）を `outMatrizModelo` に書き込む。名前が空の場合、存在しない場合、またはまだポーズがない場合は `false` を返す。 |
| `void marcarDibujado() const` | アニメーションするメッシュがこのフレームで描画されたことをマークし、次の更新で可視とみなされるようにする。 |
| `void evaluar(const DatosEsqueleto & esqueleto,float deltaTime)` | ステートマシンとクリップの時間（ループまたはクリップ終了）を進め、`EvaluadorEsqueleto` で姿勢を評価し（遷移がある場合は前のクリップとブレンドする）、完全な行列と、非表示のボーンとその子孫をピボットに縮退させたカメラ用の行列を生成する。スケルトンから導かれるデータを呼び出し間で保持しない。 |
| `void evaluar(const std::shared_ptr<const DatosEsqueleto> & esqueleto,float deltaTime)` | 参照版と同じだが、同じオブジェクトを評価している間は、スケルトンから導かれるデータ（クリップごとの各ノードのチャンネル、キーの整列、ルートノード、クリップのインデックス、ボーンのマップ、非表示ボーンのマスク）を呼び出し間で保持する。その間スケルトンを変更してはならない。別のスケルトンの場合や前のスケルトンが破棄された場合は計算し直す。ヌルポインタの場合は何もしない。 |
| `void onLoaded(GameObject & owner) override` | シーンの読み込み時に、パスが設定されていればステートグラフを再読み込みする。 |
| `void onUpdate(GameObject & owner,float deltaTime) override` | 所有者の `Model` のメッシュを取得し、スキニングを持つ場合は、描画されたかどうかと品質設定に応じて評価する時間を `RitmoFueraDeCamara` に問い合わせる。必要であれば `evaluar` を呼び出す。メッシュの共有スケルトンを渡すため、導かれるデータはフレーム間で保持される。 |
| `void serializeComponent(std::ostream * file) override` | コンポーネントのマーカー、速度、ブレンド時間、ループ、再生、アクティブなクリップ、グラフの相対パス、root motion とシャドウのオプション、および非表示ボーンのリストをバイナリで書き込む。 |
| `void deserializeComponent(std::istream * file) override` | 形式マーカー（`V1`、`V2` または `V3`）のいずれかを認識した場合はコンポーネントのデータを読み込み、そうでなければストリームを巻き戻してデフォルト値のままにする。長すぎる文字列はスキップして制限し、終了時に時間をリセットする。 |
| `int resolverIndiceClip(const DatosEsqueleto & esqueleto,const std::string & nombre) const` | スケルトン内でその名前を持つクリップのインデックスを返す。名前が空または見つからない場合は 0、スケルトンにクリップがない場合は -1 を返す。 |
| `void aplicarEstadoActual(float blendOverride=-1.0f)` | マシンの現在の状態を適用する。その速度を割り当て、そのループでクリップを再生する。ブレンド時間には、`blendOverride` が負でなければそれを、そうでなければ状態のブレンド時間を使用する。 |
| `int indiceClipCacheado(const DatosEsqueleto & esqueleto,const std::string & nombre,IndiceClipCacheado & cache) const` | `cache` が同じ名前を保持していればそこからその名前のクリップのインデックスを返す。そうでなければ `resolverIndiceClip` で解決して保存する。 |
| `void evaluarEsqueleto(const DatosEsqueleto & esqueleto,float deltaTime,bool conservar)` | ステートマシンとクリップの時間を進め、ポーズを評価し、非表示ボーンのマスクを適用する。`conservar` の場合は保持しているスケルトンの導出データを使い、不足分を補う。そうでない場合は呼び出しごとに計算する。 |
| `void calcularMascaraOcultos(const DatosEsqueleto & esqueleto)` | 非表示ボーンのリストに名前があるノードとその子孫を、非表示ノードのマスクに記録する。 |
| `void olvidarEsqueleto()` | 保持しているスケルトンとその導出データ（評価器のキャッシュ、クリップのインデックス、ボーンのマップ、マスク）を破棄する。 |

#### `struct AnimadorEsqueletico::IndiceClipCacheado`

保持しているスケルトン上で名前について解決したクリップのインデックス。名前と有効かどうかを持つ。

### [`Objetos/Componentes/Efectos/AnimadorEsqueletico.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/AnimadorEsqueletico.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string recortarEspacios(const std::string & s)` | 先頭と末尾の空白文字を除いた文字列のコピーを返す。 |

### [`Objetos/Componentes/Efectos/AnimadorTransform.h`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/AnimadorTransform.h)

#### `class AnimadorTransform`

ゲームのフレームごとにオブジェクトの `Transform` 上で位置・回転・スケールを補間して `ClipAnimacion`（`.anim.json`）を再生するコンポーネント。速度、ループ、任意のステートマシン（`.animgraph.json`）を持つ。読み込まれたクリップと時刻はシリアライズされず、クリップはシーンの読み込み時に再読み込みされる。

| 関数 | 説明 |
|---|---|
| `AnimadorTransform()` | デフォルトコンストラクタ。速度 1、ループ有効、再生中、クリップもグラフもなしで初期化する。 |
| `const std::string & rutaClip() const` | JSON クリップのパスを返す。 |
| `void setRutaClip(const std::string & ruta)` | クリップのパスを割り当て、時間をリセットしてクリップをディスクから再ロードする。失敗した場合、理由は `errorClip` に残る。 |
| `void setClipEnMemoria(std::shared_ptr<const ClipAnimacion> clip)` | ディスクを読まずに指定されたクリップを使い、時間をリセットし、エラーを消去し、クリップのループ設定を採用する。 |
| `const std::shared_ptr<const ClipAnimacion> & clip() const` | 読み込まれたクリップを返す。ない場合は null ポインターを返す。 |
| `const std::string & errorClip() const` | クリップの読み込みにおける最後の失敗の理由を返す。ない場合は空文字列を返す。 |
| `float velocidad() const` | 再生速度の倍率を返す。 |
| `void setVelocidad(float velocidad)` | 再生速度を [0, 100] に制限して割り当てる。有限でない値は無視する。 |
| `bool bucle() const` | クリップがループで繰り返される場合に `true` を返す。 |
| `void setBucle(bool bucle)` | ループ再生を有効または無効にする。 |
| `bool reproduciendo() const` | アニメーターが時間を進めている場合は `true` を返す。 |
| `void setReproduciendo(bool reproduciendo)` | 時間の進行を開始または停止する。 |
| `float tiempoActual() const` | 再生時間を秒単位で返す。 |
| `void setTiempoActual(float tiempo)` | 再生時間を 0 からクリップの長さまでに制限して割り当てる。有限でない値や負の値は 0 とみなす。 |
| `float duracion() const` | クリップの長さを秒単位で返す。クリップがない場合は 0 を返す。 |
| `void reiniciar()` | 時間を 0 にし、クリップ終了マークを消去する。 |
| `const std::string & rutaGrafoEstado() const` | ステートグラフのパスを返す。使用しない場合は空になる。 |
| `void setRutaGrafoEstado(const std::string & ruta)` | ステートグラフのパスを割り当て、ディスクから再ロードする。 |
| `void setGrafoEnMemoria(std::shared_ptr<const GrafoAnimacion> grafo)` | ディスクを読まずに指定されたグラフを使う。そのグラフでステートマシンをリセットし、初期状態を適用する。 |
| `const std::shared_ptr<const GrafoAnimacion> & grafo() const` | 読み込まれたステートグラフを返す。存在しない場合は null ポインターを返す。 |
| `const std::string & errorGrafo() const` | グラフの読み込みにおける最後の失敗の理由を返す。ない場合は空文字列を返す。 |
| `void recargarGrafoEstado()` | 現在のグラフを破棄し、パスがあれば絶対パスに変換した JSON から読み込む。成功した場合はマシンをリセットして初期状態を適用し、失敗した場合は理由を保存してマシンをグラフなしの状態にする。 |
| `MaquinaEstadosAnimacion & maquinaEstados()` | アニメーションのステートマシンへの変更可能な参照を返す。 |
| `const MaquinaEstadosAnimacion & maquinaEstados() const` | アニメーションのステートマシンへの定数参照を返す。 |
| `void setParamBool(const std::string & nombre,bool valor)` | ステートマシンのブール型パラメータを割り当てる。 |
| `void setParamInt(const std::string & nombre,int valor)` | ステートマシンの整数型パラメータを割り当てる。 |
| `void setParamFloat(const std::string & nombre,float valor)` | ステートマシンの浮動小数点型パラメータを割り当てる。 |
| `void dispararTrigger(const std::string & nombre)` | ステートマシンのトリガーを発火させる。 |
| `std::string nombreEstadoActual() const` | ステートマシンの現在の状態の名前を返す。 |
| `void aplicarPoseActual(GameObject & owner) const` | 時間を進めずに現在の時刻でクリップを評価し、ポーズが定義する位置・回転・スケールをオブジェクトの `Transform` に適用する。位置または回転が変わった場合は `RigidBody` を物理と同期する。 |
| `void onUpdate(GameObject & owner,float deltaTime) override` | ステートマシンのトランジションを評価し、速度に応じて時間を進め（ループするか、終端まで進めてクリップを終了済みとしてマークする）、ポーズを `Transform` に適用する。 |
| `void serializeComponent(std::ostream * file) override` | コンポーネントのマーカー、速度、ループ、再生、およびクリップとグラフの相対パスをバイナリで書き込む。 |
| `void deserializeComponent(std::istream * file) override` | 速度、ループ、再生、クリップのパス、およびマーカー `V2` がある場合はグラフのパスを読み込む。マーカーを認識しない場合はストリームを巻き戻してデフォルト値のままにする。クリップは読み込まずに時間をリセットする。 |
| `void onLoaded(GameObject & owner) override` | シーンの読み込み時に、パスがあればステートグラフを再読み込みし、なければクリップを再読み込みする。 |
| `void recargarClip()` | クリップを破棄し、パスがあれば絶対パスに変換した JSON から読み込む。失敗した場合は理由を `errorClip` に保存する。 |
| `void aplicarEstadoActual()` | マシンの現在の状態を適用する。その速度とループを取得し、時刻と再生をリセットし、状態が別のクリップを指定しているかまだクリップが読み込まれていなければ、それを読み込む。 |

### [`Objetos/Componentes/Efectos/AnimadorTransform.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/AnimadorTransform.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void escribirPath(std::ostream * file,const std::string & path)` | 文字列の長さを `uint32` として、続いてそのバイト列を書き込む。 |
| `void leerPath(std::istream * file,std::string & path)` | `uint32` の長さプレフィックス付きの文字列を読み込む。4096 バイトを超える場合はスキップし、`path` を空のままにする。 |

### [`Objetos/Componentes/Efectos/EfectoPantalla.h`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/EfectoPantalla.h)

#### `class EfectoPantalla`

プロジェクトの shader を使うポストプロセスのコンポーネント。カメラに固定されるか、ワールドの領域（ボックスまたは球）に限定される。データは `funshi::escena::EfectoPantalla` で、シーンライブラリによってシリアライズされ、ゲーム実行中にはブレンドの重みと表示時間を保持する。

| 関数 | 説明 |
|---|---|
| `const funshi::escena::EfectoPantalla & datos() const` | エフェクトデータへの const 参照を返す。 |
| `funshi::escena::EfectoPantalla & datos()` | エフェクトデータへの変更可能な参照を返す。 |
| `void fijarDatos(const funshi::escena::EfectoPantalla & datos)` | エフェクトのデータを置き換える。 |
| `void serializeComponent(std::ostream * file) override` | `funshi::escena` と `AdaptadorFlujo` の形式を使い、相対パスにしたデータのコピーを書き込む。 |
| `void deserializeComponent(std::istream * file) override` | `AdaptadorFlujo` でデータを読み込み、そのパスを絶対パスにし、ウェイトと表示時間をリセットする。ブロックが読み取れない場合は `std::cerr` に報告し、デフォルト値を使う。 |

### [`Objetos/Componentes/Efectos/EfectoPantalla.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/EfectoPantalla.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void rutasParaGuardar(Datos & d)` | shader のパスとテクスチャ型パラメータのパスを assets のルートからの相対パスに変換する。 |
| `void rutasAlCargar(Datos & d)` | shader のパスと、空でないテクスチャ型パラメータのパスを絶対パスに変換する。 |

### [`Objetos/Componentes/Efectos/EmisorParticulas.h`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/EmisorParticulas.h)

#### `class EmisorParticulas`

インスペクタで編集された `ParametrosEmisor` を使って `SistemaParticulas` にパーティクルを放出するコンポーネント。任意のエフェクトプロファイル（JSON）が寿命、速度、重力、摩擦を置き換える。オブジェクトの回転に追従し、独自のテクスチャを使用できる。放出のアキュムレータはシリアライズされない。

| 関数 | 説明 |
|---|---|
| `EmisorParticulas()` | デフォルトコンストラクタ。エミッターはアクティブで、回転に追従せず、プロファイルも独自のテクスチャもない。 |
| `ParametrosEmisor & parametros()` | エミッターのパラメーターへの変更可能な参照を返す。 |
| `const ParametrosEmisor & parametros() const` | エミッターのパラメーターへの定数参照を返す。 |
| `bool activa() const` | 連続放出がアクティブな場合に `true` を返す。 |
| `void setActiva(bool activa)` | 継続的な放出を有効または無効にする。 |
| `bool seguirRotacion() const` | 放出方向がオブジェクトとともに回転する場合は `true` を返す。 |
| `void setSeguirRotacion(bool seguir)` | 放出方向がオブジェクトとともに回転するかを指定する。 |
| `void setDireccion(float x,float y,float z)` | 正規化した放出方向を割り当てる。ベクトルがほぼ 0 の場合は (0, 1, 0) を使い、有限でない成分は無視する。 |
| `const std::string & rutaPerfil() const` | エフェクトプロファイルのパスを返す。ない場合は空になる。 |
| `void setRutaPerfil(const std::string & ruta)` | プロファイルのパスを割り当てて再読み込みする。失敗した場合はプロファイルなしとなり、理由は `errorPerfil` に残る。 |
| `const std::string & texturaParticula() const` | パーティクル独自のテクスチャのパスを返す。プロファイルのものを使う場合は空になる。 |
| `void setTexturaParticula(const std::string & ruta)` | レンダリング時にプロファイルのテクスチャを置き換えるテクスチャのパスを割り当てる。 |
| `const std::shared_ptr<const PerfilParticula> & perfil() const` | 読み込まれたプロファイルを返す。ない場合や読み込めなかった場合は null ポインターを返す。 |
| `const std::string & errorPerfil() const` | プロファイルの読み込みにおける最後の失敗の理由を返す。ない場合は空文字列を返す。 |
| `std::size_t emitir(SistemaParticulas & sistema,const float origen[3],float deltaTime,float fraccionTasa=1.0f,const float * rotacionGlobalAxisAngle=nullptr)` | `deltaTime` に `fraccionTasa` でスケーリングした毎秒のレートを掛けて累積し（累積値は 10 に制限する）、完全な 1 単位ごとに、実効パラメータと任意の回転でパーティクルを 1 つ放出する。放出した数を返し、エミッターが非アクティブな場合やレートがゼロの場合は 0 を返す。 |
| `std::size_t emitirRafaga(SistemaParticulas & sistema,const float origen[3],int cantidad,const float * rotacionGlobalAxisAngle=nullptr)` | 連続放出がオフであっても、プロファイルと任意の回転を適用して、`origen` に最大 1000 個のパーティクルをただちに放出する。放出した数を返し、`origen` が null の場合や `cantidad` が正でない場合は 0 を返す。 |
| `void serializeComponent(std::ostream * file) override` | コンポーネントのマーカー、エミッターのすべてのパラメータ、アクティブ状態、プロファイルとテクスチャの相対パス、および回転に追従する場合はそのオプションをバイナリで書き込む。 |
| `void deserializeComponent(std::istream * file) override` | パラメータ、アクティブ状態、プロファイルとテクスチャのパス、およびマーカー `V2` がある場合は回転追従のオプションを読み込む。マーカーを認識しない場合はストリームを巻き戻してデフォルト値のままにする。プロファイルは読み込まない。 |
| `void onLoaded(GameObject & owner) override` | シーンの読み込み時に、エフェクトのプロファイルをそのパスから読み直す。 |
| `void recargarPerfil()` | プロファイルを破棄し、パスがあれば絶対パスに変換した JSON から読み込む。失敗した場合は理由を `errorPerfil` に保存する。 |

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `float fraccionEmisionPorDistancia(float distancia,float sesgo)` | カメラから `distancia` にあるエミッターの放出レートの割合を返す。15 / `sesgo` 単位までは 1、それ以降は距離に反比例し、最小値は 0.1 である。正でない `sesgo` は 1 とみなす。 |

### [`Objetos/Componentes/Efectos/EmisorParticulas.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/EmisorParticulas.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void rotarVectorPorAxisAngle(float v[3],const float rot[4])` | 軸角度回転 `rot`（度単位の角度に続いて軸）を用いて、ロドリゲスの公式でベクトル `v` を回転させる。`rot` が null の場合、角度がほぼ 0 または有限でない場合、あるいは軸が 0 の場合は何もしない。 |
| `void escribirPath(std::ostream * file,const std::string & path)` | `path` を、`uint32_t` の長さとそれに続くバイト列としてバイナリストリームに書き込む。 |
| `void leerPath(std::istream * file,std::string & path)` | `uint32_t` の長さとバイト列として書き込まれたパスをバイナリストリームから読み取る。長さが `kMaxRutaPerfil` を超える場合は、読み取り位置がずれないようブロックを読み飛ばし、`path` を空にする。 |

### [`Objetos/Componentes/Efectos/SocketHueso.h`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/SocketHueso.h)

#### `class SocketHueso`

オブジェクトのグローバル変換を親の `AnimadorEsqueletico` のボーンに固定するコンポーネント。ローカルの `Transform` はボーンに対するオフセットとして機能する。

| 関数 | 説明 |
|---|---|
| `SocketHueso() = default` | デフォルトコンストラクタ。アクティブで、ボーン名はない。 |
| `const std::string & nombreHueso() const` | オブジェクトをアタッチするボーンの名前を返す。 |
| `void setNombreHueso(const std::string & nombre)` | オブジェクトをアタッチするボーンの名前を割り当てる。 |
| `bool activo() const` | アンカーがアクティブな場合に `true` を返す。 |
| `void setActivo(bool activo)` | アタッチを有効または無効にする。 |
| `void serializeComponent(std::ostream * file) override` | コンポーネントのマーカー、アクティブ状態、および長さプレフィックス付きのボーン名をバイナリで書き込む。 |
| `void deserializeComponent(std::istream * file) override` | アクティブ状態とボーンの名前を読み込む。マーカーが一致しない場合は読み込んだ分を巻き戻し、名前が 512 バイトを超える場合はスキップして空にする。 |

## Objetos/Componentes/Escena

`GameObject` にアタッチされるシーンコンポーネント。`Transform`（位置、軸角度回転、スケール）、`CameraComponent`、`Light`、`Grid`、`PropiedadesEscena`（ルートの環境光、フォグ、重力、2D 背景）を含む。それぞれが独自のバイナリシリアライズを定義し、レンダー、物理、エディターが読み取るデータを公開する。

### [`Objetos/Componentes/Escena/CameraComponent.h`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/CameraComponent.h)

#### `class CameraComponent`

`GameObject` にアタッチされるカメラのコンポーネント。ビューの位置と向きを所有者のグローバル `Transform` から導出し、FPS ナビゲーション、ビュー平面内の移動、軌道を実装して結果を `Transform` に書き戻し、ビュー行列と、透視・正射影・前景の投影行列を生成する。

| 関数 | 説明 |
|---|---|
| `Transform * getLocalTransform() const` | 所有者のローカル `Transform` を返す。所有者がない場合は `nullptr` を返す。 |
| `void leerDesdeTransform()` | 所有者のグローバルな `Transform` から位置を読み取り、その回転で前方ベクトルと上方ベクトルを回転させ、ヨーとピッチを度単位で再構築して（ピッチは ±89° に制限）、左方ベクトルを再計算する。`Transform` がない場合は、原点でデフォルトの向きに戻す。 |
| `void calculardireccion()` | yaw と pitch から正規化された方向ベクトルを再計算し、上方向ベクトルとの外積として左方向ベクトルを再計算する。 |
| `void escribirATransform()` | 平行移動 × ヨー × ピッチ × ローカルスケールのワールド行列を構築し、親のグローバルな `Transform` の逆行列（有限で単位行列でない場合）でローカル空間に変換して、所有者のローカル `Transform` に分解する。 |
| `void sincronizarConTransform()` | 所有者のグローバルな `Transform` からビューの内部状態を更新する。 |
| `void serializeComponent(std::ostream * file) override` | マーカー `CAM2`、バージョン、および FOV、ニアクリップ面とファークリップ面、速度、プレビュー、投影、正射影サイズの各フィールドを書き込む。前景のニアクリップ面と FOV（バージョン 3）は、デフォルト値と異なる場合にのみ追加する。 |
| `void deserializeComponent(std::istream * file) override` | カメラのブロックを読み込む。マーク `CAM2` がある場合は射影のフィールドと、バージョン 3 以降では一人称のフィールドを読み込む。マークがない場合は巻き戻して FOV、平面、速度、プレビューを読み込み、透視投影と正射影サイズ 5 を設定する。 |
| `CameraComponent()` | 上方向を +Y として -Z を向き、FOV 45° の透視投影、クリップ面 0.1 と 1000、速度 5 でカメラを構築する。 |
| `void setUp(GameObject * objeto)` | カメラを所有する `GameObject` を設定する。 |
| `void onLoaded(GameObject & owner) override` | 読み込みの完了時に所有者をリンクし、そのグローバルな `Transform` からビューの状態を導出する。 |
| `void refreshFromTransform()` | 所有者のグローバルな `Transform` から位置と方向を強制的に読み取る。 |
| `void getViewMatrix(float * outMatrix) const` | 所有者の `Transform` を読み直し、16 個の float からなる `lookAt` ビュー行列を `outMatrix` に書き込む。 |
| `void getProjectionMatrix(float * outMatrix,float aspect) const` | カメラの遠平面を使い、指定した `aspect` に対する射影行列を `outMatrix` に書き込む。 |
| `void getProjectionMatrix(float * outMatrix,float aspect,float limiteFarPlane) const` | 射影を `outMatrix` に書き込む。正射影では高さの半分を `orthoSize`、幅の半分を `orthoSize * aspect` とし、透視投影では FOV と、`limiteFarPlane` で制限した遠平面（近平面 + 0.01 を下回らない）を使う。 |
| `void getViewmodelProjectionMatrix(float * outMatrix,float aspect) const` | 前景レイヤーの投影を `outMatrix` に書き込む。前景用の FOV（1 以下の場合はカメラの FOV）による透視投影で、前景のニアクリップ面は [0.0005, 0.5] に制限され、ファークリップ面は 30 以上となる。正投影の場合は通常の投影を使う。 |
| `void moverDireccion(const float direccion[3],float dt)` | ローカル軸におけるベクトル [右, 上, 前] に従い、`speed * dt` でスケーリングしてカメラを移動し、結果を `Transform` に書き込む。 |
| `void desplazarPlanoVista(float deltaDerecha,float deltaArriba)` | 速度や時間を適用せずに、カメラをその右軸と上軸に沿ってワールド単位で移動し、結果を `Transform` に書き込む。 |
| `void updateYaw(float dYawX,float dYawY)` | yaw と pitch の差分を度単位で加算し（pitch は ±89° に制限）、方向を再計算して向きを `Transform` に書き込む。 |
| `float orbitAround(const float * origen,float radio,float dYawX,float dYawY)` | `dYawX` を加算して `origen` の周りでカメラを水平方向に回転させ、高さを維持して原点を向いたまま、指定した半径の XZ 円上に配置する。`dYawY` は適用しない。[`radioMin`, `radioMax`] に制限した、使用した半径を返す。 |
| `const float * getPosition() const` | カメラの内部位置（3 つの float）へのポインターを返す。 |
| `void setPosition(const float pos[3])` | `Transform` に書き込まずに、カメラの内部位置をコピーする。 |
| `const float * getDirection() const` | 内部の方向ベクトル（3 つの float）へのポインターを返す。 |
| `float getYawX() const` | 水平方向のヨーを度単位で返す。 |
| `float getFov() const` | 垂直方向の視野角を度単位で返す。 |
| `void setFov(float v)` | 垂直視野角を度単位で設定する。 |
| `Projection getProjection() const` | 射影の種類を返す。 |
| `void setProjection(Projection v)` | 投影の種類を設定する。 |
| `float getOrthoSize() const` | 正射影ボリュームの高さの半分をワールド単位で返す。 |
| `void setOrthoSize(float v)` | 正射影ボリュームの高さの半分をワールド単位で設定する。 |
| `float getNearPlane() const` | 近平面の距離を返す。 |
| `void setNearPlane(float v)` | ニアクリップ面の距離を設定する。 |
| `float getFarPlane() const` | 遠平面の距離を返す。 |
| `void setFarPlane(float v)` | ファークリップ面の距離を設定する。 |
| `float getNearPrimerPlano() const` | 一人称の射影の近平面を返す。 |
| `void setNearPrimerPlano(float v)` | 前景のニアクリップ面を最小 0.0005 で設定する。 |
| `float getFovPrimerPlano() const` | 一人称の射影の FOV を度単位で返す（0 はカメラの FOV を使う）。 |
| `void setFovPrimerPlano(float v)` | 前景の FOV を設定する。値が 0 以下の場合は 0 とし、それ以外は [15, 120] 度に制限する。 |
| `float getSpeed() const` | 1 秒あたりの単位数で表したナビゲーション速度を返す。 |
| `void setSpeed(float v)` | ナビゲーション速度を毎秒あたりの単位数で設定する。 |
| `bool getPintar() const` | プレビューとして表示するために、このカメラからシーンをテクスチャにレンダリングするかどうかを示す。 |
| `void setPintar(bool v)` | このカメラのプレビューを有効または無効にする。 |

#### `enum CameraComponent::Projection`

カメラの投影の種類：`Perspective`（0）または `Orthographic`（1）。シリアライズされるのは整数値である。

### [`Objetos/Componentes/Escena/CameraComponent.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/CameraComponent.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void rotarVector(const float * vec,float anguloGrados,const float * eje,float out[3])` | ロドリゲスの公式を用いて `vec` を `eje` まわりに度単位の角度で回転させ、結果を `out` に書き込む。角度が 0 の場合や軸がほぼ 0 の場合は回転させずにベクトルをコピーする。 |

### [`Objetos/Componentes/Escena/Grid.h`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/Grid.h)

#### `class Grid`

シーンの床のグリッドのコンポーネント。グリッドのレンダラーが読み取る表示状態と RGB カラーを保持し、オブジェクトの `Transform` で配置される。フィールド `tam` と `separacion` はシリアライズされるが、固定密度の無限グリッドを使う描画には関与しない。

| 関数 | 説明 |
|---|---|
| `void serializeComponent(std::ostream * file) override` | マーカー `GRD1`、バージョン、ペイロードのサイズ、および表示状態、色、サイズ、間隔の各フィールドを書き込む。 |
| `void deserializeComponent(std::istream * file) override` | グリッドのブロックを読み込む。マーク `GRD1` がある場合はバージョンとサイズを検証し（足りなければストリームにエラーを設定する）、フィールドを読み込んで追加データをスキップする。マークがない場合は先頭に戻り、ヘッダーなしでフィールドを読み込む。 |
| `Grid() = default` | デフォルトコンストラクタ。グリッドは表示され、デフォルトの色、サイズ 70、間隔 1 である。 |
| `bool getVisible() const` | グリッドが表示されているかどうかを示す。 |
| `void setVisible(bool value)` | グリッドを表示または非表示にする。 |
| `const float * getColor() const` | グリッドの内部の RGB カラーへのポインターを返す。 |
| `void setColor(float r,float g,float b)` | グリッドの RGB 色を設定する。 |
| `float getTam() const` | シリアライズされた値 `tam` を返す。 |
| `void setTam(float value)` | シリアライズされる値 `tam` を設定する。 |
| `float getSeparacion() const` | シリアライズされた値 `separacion` を返す。 |
| `void setSeparacion(float value)` | シリアライズされる値 `separacion` を設定する。 |

### [`Objetos/Componentes/Escena/Light.h`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/Light.h)

#### `enum LightType`

ライトの種類：`DIRECTIONAL`、`POINT` または `SPOT`。

#### `class Light`

`GameObject` にアタッチされるライトのコンポーネントで、位置と方向は所有者の `Transform` から導出される。種類、環境色・拡散色・鏡面色、定数・一次・二次の減衰係数、スポットのカットオフ角を保持する。

| 関数 | 説明 |
|---|---|
| `void serializeComponent(std::ostream * file) override` | マーカー `LGT1`、バージョン、ペイロードのサイズ、32 ビット整数としての種類、3 つの色、減衰、カットオフ角を書き込む。 |
| `void deserializeComponent(std::istream * file) override` | ライトのブロックを読み込む。マーク `LGT1` がある場合はバージョンとサイズを検証し（足りなければストリームにエラーを設定する）、フィールドを読み込んで追加データをスキップする。マークがない場合は先頭に戻り、ヘッダーなしでフィールドを読み込む。 |
| `Light()` | デフォルトコンストラクタ。環境光 0.1、減衰 (1, 0.09, 0.032)、カットオフ 45° の白いディレクショナルライトとして初期化する。 |
| `LightType getType() const` | ライトの種類を返す。 |
| `void setType(LightType value)` | ライトの種類を設定する。 |
| `const float * getAmbient() const` | 環境光の RGB カラーへのポインターを返す。 |
| `const float * getDiffuse() const` | 拡散色の RGB カラーへのポインターを返す。 |
| `const float * getSpecular() const` | RGB の鏡面反射色へのポインターを返す。 |
| `void setAmbient(float r,float g,float b)` | 環境色 RGB を設定する。 |
| `void setDiffuse(float r,float g,float b)` | ディフューズ色 RGB を設定する。 |
| `void setSpecular(float r,float g,float b)` | 鏡面反射色 RGB を設定する。 |
| `float getConstant() const` | 一定減衰の係数を返す。 |
| `float getLinear() const` | 線形減衰の係数を返す。 |
| `float getQuadratic() const` | 二次減衰の係数を返す。 |
| `void setAttenuation(float c,float l,float q)` | 定数、線形、二次の減衰係数を設定する。 |
| `float getSpotCutOff() const` | スポットライトのカットオフ角を度単位で返す。 |
| `void setSpotCutOff(float angle)` | スポットライトのカットオフ角を度単位で設定する。 |

### [`Objetos/Componentes/Escena/PropiedadesEscena.h`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/PropiedadesEscena.h)

#### `class PropiedadesEscena`

環境光、フォグ（有効化、色、距離）、重力、独自の 2D 背景を持つシーンのルートのコンポーネント。`funshi::escena::PropiedadesEscena` をラップし、設定時に値を検証し、`FunshiEngineSceneSerialization` の形式でシリアライズされる。

| 関数 | 説明 |
|---|---|
| `void serializeComponent(std::ostream * file) override` | `funshi::escena` のライターでデータをエンコードし、ストリームに書き込む。 |
| `void deserializeComponent(std::istream * file) override` | `funshi::escena` のリーダーでデータを読み込む。ブロックを読み込めない場合は `stderr` に報告し、デフォルト値を復元する。 |
| `PropiedadesEscena() = default` | デフォルトコンストラクタ。`funshi::escena::PropiedadesEscena` のデフォルト値で初期化する。 |
| `const funshi::escena::PropiedadesEscena & datos() const` | シーンプロパティの完全なデータを返す。 |
| `void fijarDatos(const funshi::escena::PropiedadesEscena & datos)` | すべてのデータを検証せずに置き換える。 |
| `const float * luzAmbiente() const` | 環境光の RGB 色へのポインターを返す。 |
| `void fijarLuzAmbiente(float r,float g,float b)` | 各チャンネルを [0, 1] に制限して、環境光を設定する。 |
| `bool nieblaActiva() const` | フォグが有効かどうかを示す。 |
| `void fijarNieblaActiva(bool activa)` | フォグを有効または無効にする。 |
| `const float * nieblaColor() const` | フォグの RGB 色へのポインターを返す。 |
| `void fijarNieblaColor(float r,float g,float b)` | 各チャンネルを [0, 1] に制限して、フォグの色を設定する。 |
| `float nieblaInicio() const` | フォグが始まる距離を返す。 |
| `float nieblaFin() const` | フォグが完全になる距離を返す。 |
| `void fijarNieblaDistancias(float inicio,float fin)` | フォグの距離を設定する。いずれかが有限でない場合は以前の値を保持し、開始は 0 を下回らず、終了は開始より少なくとも 0.01 後ろになる。 |
| `const float * gravedad() const` | シーンの重力ベクトルへのポインターを返す。 |
| `void fijarGravedad(float x,float y,float z)` | 有限でない成分を 0 に置き換えて、重力ベクトルを設定する。 |
| `bool fondo2DPropio() const` | 2D シーンが独自の背景色を使っているかどうかを示す。 |
| `void fijarFondo2DPropio(bool propio)` | 2D シーン独自の背景色を有効または無効にする。 |
| `const float * fondo2D() const` | 2D 背景の RGB カラーへのポインターを返す。 |
| `void fijarFondo2D(float r,float g,float b)` | 各チャンネルを [0, 1] に制限して、2D 背景の色を設定する。 |
| `void tomarNieblaDe(const Skybox & skybox)` | `Skybox` からフォグの有効化、色、距離を、セッターと同様に検証してコピーする。シーンがこのコンポーネントを含まない場合に使用する。 |

### [`Objetos/Componentes/Escena/PropiedadesEscena.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/PropiedadesEscena.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `float finito(float v,float porDefecto)` | `v` が有限であればそれを、そうでなければ `porDefecto` を返す。 |
| `float color01(float v)` | 値を [0, 1] に制限して返す。有限でない値は 0 として扱う。 |

### [`Objetos/Componentes/Escena/Transform.h`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/Transform.h)

#### `class Transform`

オブジェクトのローカル変換のコンポーネント。平行移動、度単位の角度と軸による回転、スケール、`childsFreeze` フラグ（シリアライズされる）、`gizmoHabilitado`（エディタ専用で、シリアライズされない）を持つ。値はセッターかバイナリの読み込みでのみ書き込まれ、getter は読み取り専用の配列を返し、変更のたびに新しいリビジョンを取る。

| 関数 | 説明 |
|---|---|
| `void serializeComponent(std::ostream * fileNamePathContentObject) override` | transform を `funshi::escena::Transform` に変換し、`FunshiEngineSceneSerialization` の codec で書き込む。 |
| `void deserializeComponent(std::istream * fileNamePathContentObject) override` | `FunshiEngineSceneSerialization` のコーデックで `funshi::escena::Transform` を読み込み（マーク `TRF2` の有無を問わない）、それを適用する。 |
| `funshi::escena::Transform aDatosEscena() const` | transform のデータを `funshi::escena::Transform` として返す。位置、回転、スケール、子の固定を含む。 |
| `void desdeDatosEscena(const funshi::escena::Transform & datos)` | `funshi::escena::Transform` から位置、回転、スケール、子の固定状態をコピーし、getter が返すコピーを更新し、位置、回転、スケールが変わった場合は新しいリビジョンを取る。 |
| `void marcarCambio()` | グローバル（アトミック）カウンターから新しいリビジョンを取る。 |
| `Transform()` | 単位 transform を構築する。平行移動 0、スケール 1、回転なしである。 |
| `void setTranslatef(float x,float y,float z)` | 移動量を設定し、`getTranslatef` が返すコピーを更新する。いずれかの値が変わった場合（ビット単位で比較）は新しいリビジョンを取る。 |
| `void setRotatef(float angle,float x,float y,float z)` | 回転を度単位の角度と軸 (x, y, z) として設定し、`getRotatef` が返すコピーを更新する。いずれかの値が変わった場合（ビット単位で比較）は新しいリビジョンを取る。 |
| `void setScalef(float x,float y,float z)` | スケールを設定し、`getScalef` が返すコピーを更新する。いずれかの値が変わった場合（ビット単位で比較）は新しいリビジョンを取る。 |
| `const float * getTranslatef() const` | 平行移動（3 つの float）を読み取り専用で返す。 |
| `const float * getScalef() const` | スケール（3 つの float）を読み取り専用で返す。 |
| `const float * getRotatef() const` | 回転（角度と軸、4 つの float）を読み取り専用で返す。 |
| `std::uint64_t getRevision() const` | 位置、回転、スケールのリビジョンを返す。セッターまたはバイナリの読み込みが値を変えるたびにプロセス全体のカウンターから取る番号なので、同じリビジョンを持つ 2 つの `Transform` は同じ値を持つ（`Transform` のコピーはリビジョンもコピーする）。0 は一度も変わっていない既定値の `Transform` である。 |
| `static std::uint64_t revisionGlobal()` | グローバルカウンターが最後に渡したリビジョンを返す。プロセス内のいずれかの `Transform` が変わるたびに変わる。 |

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void buildMatrixFromTransform(const class Transform * t,float outMatrix[16])` | `Transform` の平行移動 × 軸角度による回転（軸がほぼ 0 でない場合）× スケールの行列を、16 個の float の列優先で `outMatrix` に書き込む。 |
| `void decomposeMatrixToTransform(float inMatrix[16],class Transform * t)` | 行列を平行移動、軸・角度による回転、スケールに分解し、`Transform` に書き込む。行列または結果に有限でない値がある場合は何も変更しない。いずれかの列のスケールがほぼゼロの場合は、平行移動、ゼロ回転を設定し、そのスケールを 0 にする。 |

### [`Objetos/Componentes/Escena/Transform.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/Transform.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool difieren(const float * a,const float * b,std::size_t n)` | `a` と `b` の `n` 個の float がいずれかのビットで異なれば `true` を返す(`memcmp` で比較)。 |

## Objetos/Componentes/Interfaz

シーンのオブジェクトにアタッチされるゲームのユーザーインターフェースコンポーネント。ネイティブ Canvas のコンポーネント（キャンバス、矩形変換、画像、パネル、テキスト、ボタン、グループ、コントロール）、ゲーム領域にアンカーされた HTML インターフェースのコンポーネント、およびネイティブ、Web、Kotlin のレイヤーを共有状態とともに組み合わせる統合コンポーネント `InterfazGrafica` を含む。

### [`Objetos/Componentes/Interfaz/CanvasUI.h`](../../FunshiEngineGL/src/Objetos/Componentes/Interfaz/CanvasUI.h)

#### `class ComponenteUI`

シーンシリアライズライブラリ（`funshi::escena`）のデータ構造体を保持する Canvas コンポーネントの基底テンプレート。ライブラリのコーデックでそのデータをシリアライズ・デシリアライズし、ファイルパスを相対パスと絶対パスの間で調整し、データへの読み書きアクセスを公開する。

| 関数 | 説明 |
|---|---|
| `void serializeComponent(std::ostream * file) override` | データをコピーしてそのパスを相対パスに変換し、`AdaptadorFlujo` を介してシーンライブラリの codec でストリームに書き込む。 |
| `void deserializeComponent(std::istream * file) override` | シーンライブラリのコーデックでストリームからデータを読み込み、そのパスを絶対パスに変換する。ブロックが読み取れない場合は `std::cerr` に警告を書き込み、デフォルト値のままにする。 |
| `const Datos & datos() const` | コンポーネントのデータへの const 参照を返す。 |
| `Datos & datos()` | コンポーネントのデータへの変更可能な参照を返す。 |
| `void fijarDatos(const Datos & datos)` | コンポーネントのデータを `datos` のコピーで置き換える。 |

#### `class Canvas`

Canvas のルートコンポーネント。これを持つオブジェクトと、`RectTransformUI` および視覚コンポーネントを持つその子孫がインターフェースを構成し、階層の順序で描画される。シリアライズ可能なデータに加えて、永続化されないゲーム状態として、最後のフレームで生成されたウィジェットを持つ `LienzoUI` と、マウスによる操作を扱う `SistemaUI` を保持する。

| 関数 | 説明 |
|---|---|
| `LienzoUI & lienzo()` | Canvas の要素から生成されたウィジェットを持つキャンバスを返す。 |
| `const LienzoUI & lienzo() const` | 生成されたウィジェットを持つキャンバスを読み取り専用で返す。 |
| `SistemaUI & sistema()` | どのウィジェットにマウスがあるかを記録するインタラクションシステムを返す。 |
| `const SistemaUI & sistema() const` | Canvas のインタラクションシステムを読み取り専用で返す。 |

#### `class RectTransformUI`

`funshi::escena::RectTransformUI` で定義される要素の矩形変換（アンカー、位置、サイズ）を持つ Canvas 要素のコンポーネント。

#### `class ImagenUI`

`funshi::escena::ImagenUI` のデータで画像を描画する Canvas の視覚コンポーネント。プロジェクトの asset からの相対パスで保存されるテクスチャのパスを含む。

#### `class PanelUI`

`funshi::escena::PanelUI` のデータで矩形パネルを描画する Canvas の視覚コンポーネント。

#### `class TextoUI`

`funshi::escena::TextoUI` のデータでテキストを描画する Canvas の視覚コンポーネント。

#### `class BotonUI`

`funshi::escena::BotonUI` のデータでインタラクティブなボタンを表す Canvas の視覚コンポーネント。

#### `struct DatosGrupoUI`

`GrupoUI` のデータ。不透明度 `alfa`（デフォルトは 1）、子孫がインタラクティブかどうか、グループがマウスをブロックするかどうかを持つ。

#### `class GrupoUI`

自身の要素のすべての子孫に、固有の色を変更せずに、継承される不透明度とインタラクティブ性を適用する Canvas のコンポーネント。シグネチャ `FUG1` を持つバイナリ形式でシリアライズされる。

| 関数 | 説明 |
|---|---|
| `const DatosGrupoUI & datos() const` | グループのデータへの const 参照を返す。 |
| `DatosGrupoUI & datos()` | グループのデータへの変更可能な参照を返す。 |
| `void fijarDatos(const DatosGrupoUI & d)` | グループのデータを置き換える。 |
| `void serializeComponent(std::ostream * file) override` | シグネチャ `FUG1`、フォーマットのバージョン、アルファ、およびインタラクティブ性とマウスブロックのフラグをバイトとして書き込む。 |
| `void deserializeComponent(std::istream * file) override` | デフォルト値を復元し、署名とバージョンが有効であれば、アルファ（[0, 1] に制限）と、操作可否およびマウスブロックのフラグを読み込む。 |

#### `struct DatosDeslizadorUI`

`DeslizadorUI` のデータ。最小値・最大値・現在値、調整ステップ（連続の場合は 0）、インタラクティブかどうか、背景・塗り・つまみの色を持つ。

#### `class DeslizadorUI`

水平スライダーを表す Canvas のネイティブコントロール。シグネチャ `FUD1` を持つバイナリ形式でシリアライズされる。

| 関数 | 説明 |
|---|---|
| `const DatosDeslizadorUI & datos() const` | スライダーのデータへの const 参照を返す。 |
| `DatosDeslizadorUI & datos()` | スライダーのデータへの変更可能な参照を返す。 |
| `void fijarDatos(const DatosDeslizadorUI & d)` | スライダーのデータを置き換える。 |
| `void serializeComponent(std::ostream * file) override` | シグネチャ `FUD1`、バージョン、範囲、値、ステップ、インタラクティブ性のフラグ、およびスライダーの 3 つの色を書き込む。 |
| `void deserializeComponent(std::istream * file) override` | デフォルト値を復元し、署名とバージョンが有効であれば、スライダーの範囲、値、刻み幅、操作可否、色を読み込む。 |

#### `struct DatosCasillaUI`

`CasillaUI` のデータ。チェックされているかどうか、インタラクティブかどうか、ラベルのテキスト、フォントサイズ、背景・チェックマーク・テキストの色を持つ。

#### `class CasillaUI`

ラベル付きのチェックボックスを表す Canvas のネイティブコントロール。シグネチャ `FUC1` を持つバイナリ形式でシリアライズされる。

| 関数 | 説明 |
|---|---|
| `const DatosCasillaUI & datos() const` | チェックボックスのデータへの const 参照を返す。 |
| `DatosCasillaUI & datos()` | チェックボックスのデータへの変更可能な参照を返す。 |
| `void fijarDatos(const DatosCasillaUI & d)` | チェックボックスのデータを置き換える。 |
| `void serializeComponent(std::ostream * file) override` | シグネチャ `FUC1`、バージョン、チェック済みおよびインタラクティブのフラグ、テキスト、フォントサイズ、チェックボックスの色を書き込む。 |
| `void deserializeComponent(std::istream * file) override` | デフォルト値を復元し、署名とバージョンが有効であれば、フラグ、テキスト、フォントサイズ、色を読み込む。テキストを読み込めない場合は中断する。 |

#### `struct DatosDesplegableUI`

`DesplegableUI` のデータ。選択肢のリスト、選択されたインデックス、インタラクティブかどうか、フォントサイズ、背景・リスト・ハイライト・テキストの色を持つ。

#### `class DesplegableUI`

選択肢のドロップダウンリストを表す Canvas のネイティブコントロール。シグネチャ `FUL1` を持つバイナリ形式でシリアライズされる。

| 関数 | 説明 |
|---|---|
| `const DatosDesplegableUI & datos() const` | ドロップダウンリストのデータへの const 参照を返す。 |
| `DatosDesplegableUI & datos()` | ドロップダウンリストのデータへの変更可能な参照を返す。 |
| `void fijarDatos(const DatosDesplegableUI & d)` | ドロップダウンリストのデータを置き換える。 |
| `void serializeComponent(std::ostream * file) override` | シグネチャ `FUL1`、バージョン、各オプションの数とテキスト、選択されたインデックス、インタラクティブ性、フォントサイズ、および 4 つの色を書き込む。 |
| `void deserializeComponent(std::istream * file) override` | デフォルト値を復元し、署名とバージョンが有効であれば、最大 1024 個の選択肢、選択されたインデックス、操作可否、フォントサイズ、色を読み込む。いずれかの選択肢を読み込めない場合は中断する。 |

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `template<typename Datos> void rutasParaGuardar(Datos &)` | データを変更しない汎用テンプレート。ファイルパスを持たない Canvas のデータ型は保存時に変換を必要としない。 |
| `template<typename Datos> void rutasAlCargar(Datos &)` | データを変更しない汎用テンプレート。ファイルパスを持たない Canvas のデータ型はロード時に変換を必要としない。 |
| `void rutasParaGuardar(funshi::escena::ImagenUI & datos)` | シーンに保存するため、`ImagenUI` のデータのテクスチャパスをプロジェクトの assets のルートからの相対パスに変換する。 |
| `void rutasAlCargar(funshi::escena::ImagenUI & datos)` | `ImagenUI` のデータのテクスチャパスが空でない場合、シーンからのロード後にそれを絶対パスに変換する。 |
| `GameObject * canvasQueContiene(GameObject & objeto)` | `objeto` とその祖先を走査し、`Canvas` コンポーネントを持つ最初のものを返す。どれも持たない場合は `nullptr` を返す。 |

### [`Objetos/Componentes/Interfaz/CanvasUI.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Interfaz/CanvasUI.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void escribirStr(std::ostream * f,const std::string & s)` | 文字列の長さを符号なし 32 ビット整数として、続いてそのバイト列をストリームに書き込む。 |
| `bool leerStr(std::istream * f,std::string & out,std::uint32_t limite=65536u)` | 32 ビットの長さが前に付いた文字列をストリームから読み込み、`out` に格納する。読み込みに失敗した場合や長さが `limite`（デフォルトは 65536）を超える場合は `false` を返す。 |

### [`Objetos/Componentes/Interfaz/InterfaceComponent.h`](../../FunshiEngineGL/src/Objetos/Componentes/Interfaz/InterfaceComponent.h)

#### `enum AnclaInterfaz`

ゲーム領域に対するインターフェースのアンカー位置で、3×3 のグリッドで表す：`ArribaIzquierda`、`ArribaCentro`、`ArribaDerecha`、`MedioIzquierda`、`Centro`、`MedioDerecha`、`AbajoIzquierda`、`AbajoCentro`、`AbajoDerecha`。数値がシリアライズされる。

#### `class InterfaceComponent`

プロジェクトの `.html` ファイルで定義されたプレイヤーインターフェースをオブジェクトに関連付け、ゲームモードでメインカメラの前に HUD として表示するコンポーネント。パス、アクティブかどうか、アンカー、オフセット、自動または固定のサイズ、インターフェース間の重なり順 `z` を保持する。

| 関数 | 説明 |
|---|---|
| `void serializeComponent(std::ostream * file) override` | フォーマットのマーカー、プロジェクトの assets からの HTML の相対パス、アクティブフラグ、アンカー、オフセット、サイズモード、サイズ、および `z` を書き込む。 |
| `void deserializeComponent(std::istream * file) override` | 形式のマークを読み込み、存在する場合はパス（絶対パスに変換、最大 4096 バイト）、有効状態、アンカー（無効な場合は中央）、オフセット、サイズ、`z` を読み込む。マークがない場合は、ヘッダーを最大 256 バイトのアセット名の長さとして解釈し、それをパスとして読み込んで、残りはデフォルトのままにする。 |
| `InterfaceComponent() = default` | デフォルトコンストラクタ。パスなし、アクティブ、中央にアンカー、オフセットなし、自動サイズ、`z` が 0 である。 |
| `const std::string & getRutaHtml() const` | インターフェースの `.html` ファイルのパスを返す。存在しない場合は空である。 |
| `void setRutaHtml(const std::string & ruta)` | インターフェースの `.html` ファイルのパスを割り当てる。 |
| `bool estaActiva() const` | インターフェースがアクティブで表示すべき場合は `true` を返す。 |
| `void setActivo(bool valor)` | インターフェースを有効または無効にする。 |
| `AnclaInterfaz getAncla() const` | ゲーム領域に対するインターフェースのアンカーを返す。 |
| `void setAncla(AnclaInterfaz valor)` | インターフェースのアンカーを割り当てる。 |
| `const glm::vec2 & getDesplazamiento() const` | アンカーから測ったインターフェースのオフセットを返す。 |
| `void setDesplazamiento(const glm::vec2 & valor)` | アンカーからのインターフェースのオフセットを割り当てる。 |
| `bool usaTamanoAuto() const` | サイズが HTML の CSS によって決まる場合は `true` を返す。 |
| `void setTamanoAuto(bool valor)` | CSS で決まる自動サイズと固定サイズから選択する。 |
| `const glm::vec2 & getTamano() const` | インターフェースの固定サイズを返す。自動サイズが無効なときに使われる。 |
| `void setTamano(const glm::vec2 & valor)` | インターフェースの固定サイズを割り当てる。 |
| `float getZ() const` | 他のインターフェースに対する、このインターフェースの重なり順を返す。 |
| `void setZ(float valor)` | インターフェースの重なり順を割り当てる。 |

### [`Objetos/Componentes/Interfaz/InterfazGrafica.h`](../../FunshiEngineGL/src/Objetos/Componentes/Interfaz/InterfazGrafica.h)

#### `enum TipoCapaInterfaz`

`InterfazGrafica` のレイヤーを駆動するエンジンの種類：`Nativa`（`LienzoUI` のウィジェット）、`Web`（HTML/CSS/JS）または `Kotlin`（Kotlin による宣言的インターフェース）。

#### `struct ConfigCapaWeb`

Web レイヤーの設定。HTML のパス、アンカー、オフセット、自動または固定のサイズ、サイズを持つ。

#### `struct ConfigCapaKotlin`

Kotlin レイヤーの設定。`.kt` スクリプトのパス、インターフェースクラスの名前、JSON のパラメータを持つ。

#### `class EstadoInterfazCompartido`

`InterfazGrafica` のすべてのレイヤーで共有される JSON 値のキー／値ストア。変更のたびに増加するリビジョンカウンタを持ち、JSON オブジェクトとしてシリアライズされ、テキスト内の `{{clave}}` プレースホルダーを解決する。

| 関数 | 説明 |
|---|---|
| `bool establecer(const std::string & clave,const std::string & valorJson)` | `valorJson` を `clave` の下に保存し、値が変わった場合はリビジョンを増やす。キーが空の場合は `false` を返す。 |
| `std::string leer(const std::string & clave) const` | `clave` に保存されている JSON を返す。存在しない場合は空文字列を返す。 |
| `bool existe(const std::string & clave) const` | `clave` の下に保存された値がある場合は `true` を返す。 |
| `void limpiar()` | すべての値を消去し、値が存在していた場合はリビジョンを増やす。 |
| `const std::map<std::string,std::string> & entradas() const` | キーと JSON 値の完全なマップを返す。 |
| `std::size_t revision() const` | 状態が変更されるたびに変わるリビジョンカウンタを返す。 |
| `std::string serializarJson() const` | 状態を JSON オブジェクトとして返す。有効な JSON でない値は文字列として保存する。 |
| `bool deserializarJson(const std::string & jsonObjeto)` | `jsonObjeto` を解釈し、その各キーを JSON として書き出した値で追加または置換し、リビジョンを増やす。テキストが有効な JSON オブジェクトでない場合は `false` を返す。 |
| `std::string resolverPlaceholders(const std::string & texto) const` | 各マーカー `{{clave}}` を保存済みの可読な値で置き換えた `texto` を返す。存在しないキーのマーカーや閉じられていないマーカーはそのまま残す。 |

#### `struct CapaInterfaz`

識別子、種類、有効化、ローカル順序 `zLocal` を持つ、`InterfazGrafica` 内の並べ替え可能なレイヤー。各種類のデータ（ネイティブキャンバス、Web と Kotlin の設定）と、シリアライズされない実行状態（インタラクションシステム、Web レイヤー用のアダプタ `InterfaceComponent`、Kotlin インスタンスのハンドルとエラー）を含む。

| 関数 | 説明 |
|---|---|
| `CapaInterfaz() = default` | デフォルトコンストラクタ。`zLocal` が 0 で実行状態のないアクティブなネイティブレイヤーとして初期化する。 |
| `CapaInterfaz(const CapaInterfaz & otra)` | 識別子、種類、有効化、`zLocal`、ネイティブキャンバス、Web と Kotlin の設定をコピーする。実行状態（インタラクションシステム、Web アダプタ、Kotlin インスタンス）はコピーしない。 |
| `CapaInterfaz & operator =(const CapaInterfaz & otra)` | 自身の Kotlin インスタンスが存在すれば破棄し、`otra` の設定可能なデータをコピーして、インタラクションシステム、Web アダプター、Kotlin のエラーをリセットする。 |
| `CapaInterfaz(CapaInterfaz &&) = default` | デフォルトのムーブコンストラクタ。 |
| `CapaInterfaz & operator =(CapaInterfaz &&) = default` | デフォルトのムーブ代入演算子。 |
| `InterfaceComponent * sincronizarAdaptadorWeb(bool componenteActivo,float zComponente)` | Web レイヤーでは、必要に応じてアダプターの `InterfaceComponent` を作成し、パス、アンカー、オフセット、サイズをコピーする。有効化状態は結合したものとし、`z` は `zComponente + zLocal * 0.001` とする。アダプターを返し、レイヤーが Web でない場合は `nullptr` を返す。 |

#### `class InterfazGrafica`

ネイティブ、Web、Kotlin のレイヤーを `z` と `zLocal` による重なり順でまとめ、上位レイヤーから下位レイヤーへ入力をディスパッチし、`EstadoInterfazCompartido` を持つ、ゲームのグラフィカルインターフェースの統合コンポーネント。マーク `IGU1` を持つバイナリブロックでシリアライズされる。

| 関数 | 説明 |
|---|---|
| `InterfazGrafica() = default` | デフォルトコンストラクタ。アクティブ、`z` が 0、レイヤーなし、共有状態は空である。 |
| `bool estaActiva() const` | コンポーネントがアクティブな場合は `true` を返す。 |
| `void setActiva(bool valor)` | コンポーネントを有効または無効にする。 |
| `float getZ() const` | コンポーネントの重なり順を返す。 |
| `void setZ(float valor)` | コンポーネントの重なり順を割り当てる。 |
| `EstadoInterfazCompartido & estado()` | レイヤー間で共有される状態を変更可能な形で返す。 |
| `const EstadoInterfazCompartido & estado() const` | レイヤー間で共有される状態を読み取り専用で返す。 |
| `std::vector<CapaInterfaz> & capas()` | 変更可能なレイヤーのリストを返す。 |
| `const std::vector<CapaInterfaz> & capas() const` | レイヤーのリストを読み取り専用で返す。 |
| `CapaInterfaz * buscarCapa(const std::string & id)` | 識別子 `id` のレイヤーを返す。存在しない場合は `nullptr` を返す。 |
| `const CapaInterfaz * buscarCapa(const std::string & id) const` | 識別子 `id` の const レイヤーを返す。存在しない場合は `nullptr` を返す。 |
| `CapaInterfaz & agregarCapaNativa(const std::string & id,float zLocal=0.0f)` | `zLocal` を持つネイティブレイヤーを末尾に追加して返す。`id` が空の場合は `capa_nativa_<n>` を生成する。 |
| `CapaInterfaz & agregarCapaWeb(const std::string & id,const std::string & rutaHtml="",float zLocal=0.0f)` | 指定された HTML のパスと `zLocal` を持つ Web レイヤーを末尾に追加して返す。`id` が空の場合は `capa_web_<n>` を生成する。 |
| `CapaInterfaz & agregarCapaKotlin(const std::string & id,const std::string & rutaScriptKt="",const std::string & nombreClase="",float zLocal=0.0f)` | 指定されたスクリプト、クラス、`zLocal` を持つ Kotlin レイヤーを末尾に追加して返す。`id` が空の場合は `capa_kotlin_<n>` を生成する。 |
| `bool quitarCapa(const std::string & id)` | 識別子 `id` を持つ最初のレイヤーを取り除く。存在しない場合は `false` を返す。 |
| `bool quitarCapaIndice(std::size_t indice)` | `indice` のレイヤーの Kotlin インスタンスが存在すれば破棄し、リストから取り除く。インデックスが範囲外の場合は `false` を返す。 |
| `bool moverCapa(std::size_t desde,std::size_t hasta)` | レイヤーを位置 `desde` から位置 `hasta` に移動する。いずれかのインデックスが範囲外の場合や両者が等しい場合は `false` を返す。 |
| `std::vector<CapaInterfaz * > capasActivasOrdenadas()` | アクティブなレイヤーへのポインタを、`zLocal` の昇順（奥から手前）で安定ソートして返す。コンポーネントが非アクティブな場合は空である。 |
| `bool actualizarInteraccion(const EntradaUI & entrada,float anchoPantalla,float altoPantalla)` | `actualizarInteraccionFiltrando` でレイヤーのインタラクションを更新し、いずれかのインタラクティブなレイヤーがポインタをキャプチャした場合に `true` を返す。 |
| `EntradaUI actualizarInteraccionFiltrando(const EntradaUI & entrada,float anchoPantalla,float altoPantalla,bool * outCapturoAlgo=nullptr)` | Kotlin レイヤーをそのスクリプトと同期し、ネイティブと Kotlin のレイヤーを前面から背面へ走査する。レイアウトを計算し、インタラクションを更新し、遮られたポインタを入力から取り除く。Kotlin レイヤーではクリックをそのインスタンスにディスパッチし、状態が変わっていれば再同期する。残りの入力を返し、キャプチャがあったかどうかを `outCapturoAlgo` で示す。 |
| `bool hayInteractivoSobre() const` | コンポーネントがアクティブで、アクティブなネイティブまたは Kotlin のレイヤーのいずれかがポインターの下にインタラクティブなウィジェットを持つ場合に `true` を返す。 |
| `static std::unique_ptr<InterfazGrafica> desdeInterfaceComponent(const InterfaceComponent & web,const std::string & idCapa="capa_web")` | `web` の有効状態と `z` を持ち、そのパス、アンカー、オフセット、サイズをコピーした単一の Web レイヤー `idCapa` を持つ `InterfazGrafica` を作成する。 |
| `void serializeComponent(std::ostream * file) override` | マーカー `IGU1`、バージョン、およびサイズ付きのブロックを書き込む。ブロックには有効化状態、`z`、JSON の共有状態、および種類に応じたデータ（ネイティブウィジェット、Web 設定、または Kotlin 設定）を持つ各レイヤーが含まれ、パスはプロジェクトからの相対パスである。 |
| `void deserializeComponent(std::istream * file) override` | ブロックのマークとサイズを検証し（8 MiB を超える場合はストリームに失敗を設定する）、有効状態、`z`、共有状態、および最大 256 個のレイヤーをそのデータと絶対パスとともに読み込む。既存のレイヤーの Kotlin インスタンスを破棄し、読み込んだものに置き換える。読み取れないレイヤーがあると読み込みを中断する。 |
| `~InterfazGrafica()` | レイヤーに関連付けられた Kotlin インスタンスを `MotorInterfazKotlin` で破棄する。 |

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline const char * nombreTipoCapaInterfaz(TipoCapaInterfaz tipo)` | レイヤーの種類のテキスト名を返す。`nativa`、`web`、または `kotlin` である。 |
| `inline bool tipoCapaInterfazDesdeNombre(const std::string & nombre,TipoCapaInterfaz & out)` | 同義語（`native`/`ui`、`html`、`kt`）を受け付けて名前を `TipoCapaInterfaz` に変換し、`out` に書き込む。名前がどの種類にも対応しない場合は `false` を返す。 |

### [`Objetos/Componentes/Interfaz/InterfazGrafica.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Interfaz/InterfazGrafica.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void escribirStr(std::ostream & out,const std::string & s)` | `s` を、`std::size_t` の長さとそれに続くバイト列としてバイナリストリームに書き込む。 |
| `bool leerStr(std::istream & in,std::string & s,std::size_t cota)` | `std::size_t` の長さが前に付いた文字列を読み込む。読み込みに失敗した場合や長さが `cota` を超える場合は `false` を返す。 |
| `void escribirWidgetBin(std::ostream & out,const WidgetUI & w)` | ネイティブレイヤーの `WidgetUI` をバイナリで書き込む。識別子、種類、アンカー、オフセット、サイズ、背景色とテキスト色、テキスト、テクスチャの相対パス、テキストサイズ、可視性、配置、行の折り返しである。 |
| `bool leerWidgetBin(std::istream & in,WidgetUI & w)` | `escribirWidgetBin` が書き込んだ `WidgetUI` を読み込み、テクスチャのパスを絶対パスに変換し、範囲外の型、アンカー、配置をデフォルト値で置き換える。ストリームが失敗した場合や文字列が上限を超えた場合は `false` を返す。 |
| `std::string valorLegibleDeJson(const std::string & rawJson)` | `rawJson` を解釈する。JSON 文字列であれば引用符を除いた内容を、その他の値であればコンパクトなダンプを、有効な JSON でなければ元のテキストを返す。 |

## Objetos/Componentes/Juego2D

2D ゲーム固有のコンポーネント。グリッド単位でスプライトシートをアニメーションし、オプションでステートマシンを持つ `Animador2D` と、アトラス、コリジョンマップ、描画キャッシュを持つレイヤー化されたタイルのグリッドである `Tilemap` を含み、それを変更して元に戻すための変更を記録するエディターのブラシツールも含む。

### [`Objetos/Componentes/Juego2D/Animador2D.h`](../../FunshiEngineGL/src/Objetos/Componentes/Juego2D/Animador2D.h)

#### `class Animador2D`

スプライトシートをアニメーションするコンポーネント。兄弟の `SpriteRenderer` のテクスチャを列×行のグリッドに分割し、固定 fps でフレームの範囲を巡回して、各フレームの UV 領域をスプライトに書き込む。テクスチャ、グリッド、範囲、fps、ループを、`MaquinaEstadosAnimacion` が評価するアニメーション状態グラフ（`.animgraph.json`）に委譲できる。現在のフレームと累積時間はシリアライズされない。

| 関数 | 説明 |
|---|---|
| `Animador2D()` | デフォルトコンストラクタ。1x1 のグリッド、全範囲、8 fps、ループ、再生中、状態グラフなしで初期化する。 |
| `int getColumnas() const` | スプライトシートのグリッドの列数を返す。 |
| `void setColumnas(int columnas)` | グリッドの列数を割り当てる。 |
| `int getFilas() const` | スプライトシートのグリッドの行数を返す。 |
| `void setFilas(int filas)` | グリッドの行数を割り当てる。 |
| `int getPrimerFrame() const` | アニメーション範囲の最初のフレームのインデックスを返す。 |
| `void setPrimerFrame(int frame)` | アニメーション範囲の最初のフレームのインデックスを割り当てる。 |
| `int getUltimoFrame() const` | 範囲の最後のフレームのインデックスを返す。負の値はグリッドの最後のフレームを示す。 |
| `void setUltimoFrame(int frame)` | 範囲の最後のフレームを割り当てる。負の値はグリッドの最後のフレームを示す。 |
| `float getFps() const` | アニメーションの速度を毎秒フレーム数で返す。 |
| `void setFps(float fps)` | アニメーションの速度を毎秒フレーム数で割り当てる。 |
| `bool getBucle() const` | アニメーションが終了時に最初のフレームに戻る場合は `true` を返す。 |
| `void setBucle(bool bucle)` | ループ再生を有効または無効にする。 |
| `bool getReproduciendo() const` | アニメーションが時間とともに進む場合は `true` を返す。 |
| `void setReproduciendo(bool reproduciendo)` | アニメーションを再生または一時停止する。 |
| `int getFrameActual() const` | 現在表示されているフレームのインデックスを返す。 |
| `int getTotalFrames() const` | グリッドの総フレーム数（列数 × 行数）を返す。 |
| `void reiniciar()` | 範囲の最初のフレーム（負の場合は 0）に戻り、累積時間を 0 にし、クリップ終了マークを消去する。 |
| `const std::string & rutaGrafoEstado() const` | 割り当てられたアニメーションステートグラフのパスを返す。ない場合は空になる。 |
| `void setRutaGrafoEstado(const std::string & ruta)` | ステートグラフのパスを割り当て、ディスクから再ロードする。 |
| `void setGrafoEnMemoria(std::shared_ptr<const GrafoAnimacion> grafo)` | メモリ上にロード済みのグラフを使い、エラーを消去し、そのグラフでステートマシンをリセットし、スプライトのテクスチャには触れずに初期状態のパラメータを適用する。 |
| `const std::shared_ptr<const GrafoAnimacion> & grafo() const` | 読み込まれたステートグラフを返す。存在しない場合は空のポインターを返す。 |
| `const std::string & errorGrafo() const` | グラフの読み込みにおける最後のエラーのメッセージを返す。正常に読み込めた場合は空である。 |
| `void recargarGrafoEstado()` | 割り当てられたパス（絶対パスに変換したもの）からグラフを読み込み、それでステートマシンをリセットして初期状態を適用する。パスがない場合や読み込みに失敗した場合はマシンをグラフなしの状態にし、後者の場合はエラーメッセージを保存する。 |
| `MaquinaEstadosAnimacion & maquinaEstados()` | アニメーションのステートマシンを変更可能な形で返す。 |
| `const MaquinaEstadosAnimacion & maquinaEstados() const` | アニメーションのステートマシンを読み取り専用で返す。 |
| `void setParamBool(const std::string & nombre,bool valor)` | ステートマシンのブール型パラメータを割り当てる。 |
| `void setParamInt(const std::string & nombre,int valor)` | ステートマシンの整数型パラメータを割り当てる。 |
| `void setParamFloat(const std::string & nombre,float valor)` | ステートマシンの実数型パラメータを割り当てる。 |
| `void dispararTrigger(const std::string & nombre)` | ステートマシンのトリガーを有効にする。 |
| `std::string nombreEstadoActual() const` | ステートマシンの現在の状態の名前を返す。 |
| `void aplicarFrameActual(GameObject & owner)` | 時間を進めずに、現在のフレームの UV 領域を `owner` の `SpriteRenderer` に書き込む。フレームが範囲外であれば先に補正する。グリッドが無効な場合、またはスプライトがない場合は何もしない。 |
| `void onLoaded(GameObject & owner) override` | オブジェクトが読み込まれたとき、パスがあればステートグラフを再読み込みしてその状態（スプライトのテクスチャを含む）を適用し、その後現在のフレームの UV 領域を適用する。 |
| `void onUpdate(GameObject & owner,float deltaTime) override` | グラフがある場合、状態が変わったかトランジションが発火したときに状態を適用する。再生中であれば、1 回の呼び出しにつき最大 200 ステップで `deltaTime` に応じてフレームを進め、ループの場合は先頭に戻り、そうでなければ停止してクリップを終了済みとしてマークする。スプライトの UV 領域は常に更新する。 |
| `void serializeComponent(std::ostream * file) override` | シグネチャ `FA22`、列数、行数、最初と最後のフレーム、fps、ループと再生のフラグ、およびプロジェクトからのグラフの相対パスを書き込む。 |
| `void deserializeComponent(std::istream * file) override` | 署名 `FA21` または `FA22` のデータを読み込み、グリッド、範囲、fps（無効な場合は 8）を制限し、グラフのパスは `FA22` の場合にのみ読み込む。実行状態を最初のフレームにリセットする。それ以外の署名の場合はストリームを巻き戻し、何も変更しない。 |
| `int finEfectivo() const` | 実効的な最後のフレームのインデックスを返す。`ultimoFrame` が負であればグリッドの最後のもの、そうでなければグリッドに制限した `ultimoFrame` である。 |
| `void aplicarEstadoActual(GameObject * owner)` | マシンの現在の状態のグリッド、範囲、fps（無効な場合は 8）、ループをアニメーターにコピーし、再生を最初のフレームにリセットし、`owner` が null でなく状態がテクスチャを定義していれば、異なる場合に `SpriteRenderer` に割り当てる。現在の状態がない場合は何もしない。 |

### [`Objetos/Componentes/Juego2D/Animador2D.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Juego2D/Animador2D.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `int acotar(int valor,int minimo,int maximo)` | 区間 [`minimo`, `maximo`] に制限した `valor` を返す。 |
| `void escribirRuta(std::ostream * file,const std::string & ruta)` | パスの長さを 32 ビット整数として、続いてそのバイト列を書き込む。 |
| `void leerRuta(std::istream * file,std::string & ruta)` | 32 ビットの長さが前に付いたパスを読み込む。長さが 4096 バイトを超える場合は、ストリーム内のそのバイト数をスキップしてパスを空のままにする。 |

### [`Objetos/Componentes/Juego2D/PincelTilemap.h`](../../FunshiEngineGL/src/Objetos/Componentes/Juego2D/PincelTilemap.h)

#### `struct CeldaTilemap`

タイルマップレイヤーのセルの整数座標（`x`、`y`）。行 0 が最上段である。

#### `struct CambioTile`

元に戻す／やり直しのためのタイルマップのセル変更の記録。レイヤー、座標、以前の id、新しい id を持つ。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::optional<CeldaTilemap> celdaDesdeLocal(const Tilemap & tilemap,int capa,float lx,float ly)` | オブジェクトのローカル座標上の点（`lx`、`ly`）を、指定したレイヤーのセルに変換する。セル (x, y) は X 方向に [x, x+1]、Y 方向に [-(y+1), -y] を占める。レイヤーが存在しない場合、点が有限でない場合、またはグリッドの外にある場合は空を返す。 |
| `std::vector<CambioTile> pintar(Tilemap & tilemap,int capa,CeldaTilemap celda,std::uint32_t id)` | レイヤーのセルを `id` で塗り（0 は消去）、実際の変更のリストを返す。セルがレイヤー外の場合やすでにその値だった場合は空である。 |
| `std::vector<CambioTile> rellenar(Tilemap & tilemap,int capa,CeldaTilemap celda,std::uint32_t id)` | 開始セルと同じ値を持つセルの連続領域（4 近傍）を、明示的なスタックを用いて `id` で塗りつぶし、適用した変更を返す。セルが範囲外の場合やすでにその値を持つ場合は何もしない。 |
| `std::vector<CambioTile> rectangulo(Tilemap & tilemap,int capa,CeldaTilemap a,CeldaTilemap b,std::uint32_t id)` | 角 `a` と `b` の間の矩形（両端を含み、順序は任意で、レイヤーに切り詰める）のすべてのセルを `id` で塗る。実際の変更を返す。 |
| `void deshacer(Tilemap & tilemap,const std::vector<CambioTile> & cambios)` | 変更を逆順に走査し、各セルに以前の値を復元する。 |
| `void rehacer(Tilemap & tilemap,const std::vector<CambioTile> & cambios)` | 変更を順に走査し、各セルに新しい値を再適用する。 |

### [`Objetos/Componentes/Juego2D/PincelTilemap.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Juego2D/PincelTilemap.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool dentro(const CapaTilemap & c,int x,int y)` | セル (`x`、`y`) がレイヤーの寸法内にある場合は `true` を返す。 |
| `void aplicarUna(Tilemap & tilemap,int capa,int x,int y,std::uint32_t id,std::vector<CambioTile> & cambios)` | セルの現在の値が異なる場合は `id` で塗り、以前の値と新しい値の記録を `cambios` に追加する。 |

### [`Objetos/Componentes/Juego2D/Tilemap.h`](../../FunshiEngineGL/src/Objetos/Componentes/Juego2D/Tilemap.h)

#### `struct CapaTilemap`

`Tilemap` のレイヤー。名前、表示、衝突を生成するかどうか、寸法、タイル id のグリッド（0 は空のセルで、それ以外はタイルセットのインデックス）、オブジェクトに対するローカル変換（位置、Z 軸回転、X と Y のスケール）を持つ。ギズモで編集可能なその `Transform` はシリアライズされない。

#### `class Tilemap`

2D タイルマップのコンポーネント。アトラスとタイルごとの衝突を持つ外部の JSON タイルセットのパスと、セル単位で編集可能なレイヤーのリストを保持する。表示レイヤーをリビジョンごとにキャッシュされる単一のメッシュにベイクし、レンダラーがそれを利用する。リビジョンカウンタによってレンダーと物理が変更を検出できる。OpenGL にも物理エンジンにも依存しない。

| 関数 | 説明 |
|---|---|
| `Tilemap()` | タイルセットもレイヤーもないタイルマップを作成し、グローバルなアトミックカウンタから取得した一意のインスタンス識別子を割り当てる。 |
| `const std::string & getRutaTileset() const` | 割り当てられたタイルセットのパスを返す。 |
| `void setRutaTileset(const std::string & ruta)` | tileset のパス（絶対パスまたは assets からの相対パス）を割り当て、そのメタデータを再ロードする。 |
| `const Tileset & getTileset() const` | 読み込まれたタイルセットを返す。 |
| `bool tilesetValido() const` | tileset が正しくロードされた場合は `true` を返す。 |
| `const std::string & getUltimoErrorTileset() const` | タイルセットの読み込みまたは保存時の直近のエラーメッセージを返す。 |
| `void recargarTileset()` | 割り当てられたパスのタイルセットの JSON をディスクから読み直し、失敗した場合はエラーを保存して、リビジョンを増やす。 |
| `std::string rutaImagenTileset() const` | tileset のアトラス画像の絶対パスを返す。tileset のパスがない場合は空文字列を返す。 |
| `int cantidadCapas() const` | レイヤー数を返す。 |
| `const CapaTilemap * capa(int indice) const` | `indice` のレイヤーを返す。範囲外の場合は `nullptr` を返す。 |
| `CapaTilemap * capa(int indice)` | `indice` の変更可能なレイヤーを返す。範囲外の場合は `nullptr` を返す。 |
| `int agregarCapa(const std::string & nombre,int ancho,int alto,bool colision)` | すべてのセルが空で、ローカルの `Transform` が初期化された可視レイヤーを追加し、リビジョンを増やす。そのインデックスを返し、寸法が 1 から 4096 の範囲外の場合、またはすでに 256 レイヤーある場合は -1 を返す。 |
| `bool eliminarCapa(int indice)` | `indice` のレイヤーを削除し、リビジョンを増やす。インデックスが無効な場合は `false` を返す。 |
| `bool moverCapa(int indice,int nuevoIndice)` | レイヤーを `indice` から `nuevoIndice` に移動し、リビジョンを増やす。いずれかのインデックスが無効な場合や両者が等しい場合は `false` を返す。 |
| `std::string generarNombreCapaUnico(const std::string & base="Capa") const` | どのレイヤーも使っていない `<base> <n>` 形式の最初の名前を返す。`base` が空の場合は `Capa` を使う。 |
| `void setCapaVisible(int indice,bool visible)` | レイヤーの表示状態を変更し、値が変わった場合はリビジョンをインクリメントする。 |
| `void setCapaColision(int indice,bool colision)` | レイヤーがコリジョンを生成するかを指定し、値が変わった場合はリビジョンをインクリメントする。 |
| `void setCapaNombre(int indice,const std::string & nombre)` | レイヤーの名前を変更する。空の名前は `Capa` に置き換える。 |
| `void setCapaPosicion(int indice,float x,float y,float z)` | レイヤーのローカル位置を割り当てる。変わった場合はその `Transform` を更新し、リビジョンをインクリメントする。 |
| `void setCapaRotacionZ(int indice,float grados)` | レイヤーの Z 軸まわりの回転を度単位で割り当てる。変わった場合はその `Transform` を更新し、リビジョンをインクリメントする。 |
| `void setCapaEscala(int indice,float sx,float sy)` | レイヤーの X と Y のスケールを、符号を保ったまま絶対値の最小を 0.0001 に強制して割り当てる。変わった場合はその `Transform` を更新し、リビジョンをインクリメントする。 |
| `Transform * transformDeCapa(int indice)` | レイヤーのローカル `Transform` を返す。存在しない場合は作成して同期する。インデックスが無効な場合は `nullptr` を返す。 |
| `void sincronizarDesdeTransformCapa(int indice)` | レイヤーの `Transform` から位置、回転、スケールを読み取り（たとえばギズモで操作した後）、Z 軸まわりの回転のみを採用し、有限でない値を破棄してレイヤーに適用する。その後 `Transform` の回転とスケールを正規化する。 |
| `int capaConGizmoActivo() const` | ギズモが有効なレイヤーのインデックスを返す。ない場合は -1 を返す。 |
| `void setGizmoCapa(int indice,bool activo)` | レイヤーのギズモを有効または無効にする。有効にすると他のレイヤーでは無効になり、1 つのレイヤーだけがギズモを持つ。 |
| `void matrizLocalCapa(int indice,float out[16]) const` | レイヤーの列優先の 4x4 行列 T(位置)·Rz(回転)·S(スケールX, スケールY, 1) を `out` に書き込む。インデックスが無効な場合は単位行列のままにする。 |
| `void pintar(int indice,int x,int y,std::uint32_t id)` | レイヤーのセル (`x`, `y`) に `id` を割り当て（0 は空にする）、変化した場合はリビジョンを増やす。無効なセルやレイヤーは無視する。 |
| `std::uint32_t tileEn(int indice,int x,int y) const` | レイヤーのセル (`x`, `y`) の id を返す。レイヤーまたはセルが無効な場合は 0 を返す。 |
| `ColisionTile colisionDeTile(std::uint32_t id) const` | タイル `id` についてタイルセットで定義されたコリジョン形状を返す。 |
| `bool fijarColisionTile(std::uint32_t id,const ColisionTile & colision,bool guardarEnDisco=true)` | タイルセットでタイル `id` のコリジョン形状を割り当て、リビジョンを増やし、`guardarEnDisco` の場合はタイルセットの JSON を書き出す。タイルセットが無効な場合、id が範囲外の場合、または書き込みに失敗した場合は `false` を返す。 |
| `std::uint64_t idInstancia() const` | 実行中のこのインスタンスの一意な識別子を返す。 |
| `std::uint64_t revision() const` | タイル、レイヤー、または tileset の編集ごとに変わるリビジョンカウンタを返す。 |
| `bool construirGeometria(Mesh & out) const` | 表示されている各レイヤーの空でないセルごとに、レイヤーの変換、アトラスの UV、法線 +Z を持つクアッドを、ローカル空間（1 タイル = 1 単位、行 0 が上）で `out` に生成する。タイルセットが無効な場合やペイントされたセルがない場合は `false` を返す。 |
| `const Mesh & mallaHorneada() const` | キャッシュされたベイク済みメッシュを返す。リビジョンが変わった場合にのみ `construirGeometria` で再構築する。セルのないマップは空のメッシュを返す。 |
| `void onLoaded(GameObject & dueno) override` | オブジェクトの読み込み時に、ディスクからタイルセットを再読み込みする。 |
| `void serializeComponent(std::ostream * file) override` | シグネチャ `FTM1`、バージョン 2、プロジェクトからの tileset の相対パスを書き込み、レイヤーごとに名前、表示とコリジョンのフラグ、寸法、ローカル変換、id のグリッドを書き込む。 |
| `void deserializeComponent(std::istream * file) override` | バージョン 1 または 2 の署名 `FTM1` の形式を、絶対パスと、1 辺が 4096 に制限された最大 256 個のレイヤーとともに読み込む。バージョン 2 には各レイヤーの変換が含まれる。タイルセットをリセットし、リビジョンを増やす。それ以外の署名の場合はストリームを巻き戻し、何も変更しない。 |

### [`Objetos/Componentes/Juego2D/Tilemap.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Juego2D/Tilemap.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `vec3 transformarPuntoCapa(const CapaTilemap & c,float lx,float ly)` | ローカル点 (`lx`, `ly`) にレイヤーのスケール、Z 軸まわりの回転、移動を適用し、オブジェクトのローカル空間での結果の点を返す。 |
| `void escribirCadena(std::ostream * file,const std::string & texto)` | テキストの長さを 32 ビット整数として、続いてそのバイト列を書き込む。 |
| `void leerCadena(std::istream * file,std::string & texto,std::size_t cota)` | 32 ビットの長さが前に付いたテキストを読み込む。長さが `cota` を超える場合は、ストリームの位置がずれないようにそのバイト数をスキップし、テキストを空のままにする。 |
| `void sincronizarTransformDesdeCapa(CapaTilemap & c)` | レイヤーのローカル `Transform` が存在しなければギズモを無効にした状態で作成し、レイヤーの位置、Z 軸まわりの回転、スケールをコピーする。 |

## Objetos/Componentes/Nucleo

コンポーネントシステムの中核。シリアライズとフックを持つ基底クラス `Component`、各型をその生成関数とパネルとともに記述する `CatalogoComponentes`、および名前でコンポーネントを作成する `ComponentFactory` を定義する。

### [`Objetos/Componentes/Nucleo/CatalogoComponentes.h`](../../FunshiEngineGL/src/Objetos/Componentes/Nucleo/CatalogoComponentes.h)

#### `enum DimensionesComponente`

コンポーネントが意味を持ち、コンポーネント追加メニューで提示されるプロジェクトの次元：`DosD`、`TresD` または `Ambas`。

#### `struct ContextoPanel`

インスペクタのパネルの作成関数が受け取るデータ。検査対象のオブジェクトと、シーンが注入するサービス（`EditorController`、`AudioEngine`、プロジェクトの次元、`nullptr` の場合もあるマテリアルプレビュー）を持つ。

#### `struct DescriptorComponente`

カタログ内のコンポーネントの種類のメタデータ。型名（キーおよび永続化される名前）、ローカライズ可能なテキストとスペイン語のラベル、代替エイリアス、次元、サブメニュー、アイコン、前提条件とその説明、フラグ `soloRaiz`・`permiteMultiples`・`esCollider`、コンポーネントとそのインスペクタのパネルを作成する関数を持つ。

#### `class CatalogoComponentes`

エンジンのすべてのコンポーネントの種類のテーブルを持つシングルトンで、各種類は `DescriptorComponente` で記述される。`ComponentFactory`、`Entity::addComponent`、インスペクタが、コンポーネントとパネルの作成、名前による種類の検索、一意性ポリシーの適用のために参照する。

| 関数 | 説明 |
|---|---|
| `static const CatalogoComponentes & instancia()` | カタログの唯一のインスタンスを返す。初回アクセス時に構築される。 |
| `const std::vector<DescriptorComponente> & descriptores() const` | コンポーネントのディスクリプタのリストを登録順で返す。 |
| `const DescriptorComponente * buscar(const std::string & nombre) const` | 名前を単純な型名（名前空間や `class`/`struct` プレフィックスなし）に正規化し、名前またはエイリアスが一致する記述子を返す。型がカタログにない場合は `nullptr` を返す。 |
| `bool puedeAgregar(const GameObject & objeto,const std::string & tipo) const` | オブジェクトがその型の新しいインスタンスを受け入れるかどうかを返す。型が複数を許容する場合は常に受け入れ、コライダーの場合は `Collider` を 1 つも持たないときのみ、それ以外の場合（カタログ外の型を含む）はその型のコンポーネントをまだ持たないときに受け入れる。 |
| `CatalogoComponentes()` | エンジンのすべてのコンポーネント（transform、カメラ、3D と 2D のレンダー、地形、シャドウ、コライダー、剛体、スクリプト、オーディオ、エフェクト、アニメーション、Web およびネイティブのインターフェース）の記述子を、作成関数、パネル、アイコン、次元、サブメニュー、前提条件、フラグとともに登録する。 |

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline bool dimensionesIncluyen(DimensionesComponente d,DimensionProyecto p)` | コンポーネントの次元がプロジェクトの次元を含む場合は `true` を返す。`Ambas` では常に、`DosD` または `TresD` では完全に一致する場合のみである。 |

### [`Objetos/Componentes/Nucleo/Component.h`](../../FunshiEngineGL/src/Objetos/Componentes/Nucleo/Component.h)

#### `class Component`

`GameObject` のすべてのコンポーネントの抽象基底クラス。各派生クラスはバイナリストリーム（ファイルまたはメモリ）へのシリアライズを実装し、読み込み後（`onLoaded`）とフレームごと（`onUpdate`）に反応できる。

| 関数 | 説明 |
|---|---|
| `virtual void serializeComponent(std::ostream * fileNamePathContentObject) = 0` | コンポーネントの状態を出力ストリームに書き込む。各派生クラスが実装する。 |
| `virtual void deserializeComponent(std::istream * fileNamePathContentObject) = 0` | 入力ストリームからコンポーネントの状態を読み込む。各派生クラスが実装する。 |
| `virtual ~Component()` | 空の仮想デストラクター。 |
| `void saveComponent(std::ostream * fileNamePathContentObject)` | コンポーネントを保存するためのエンジンのエントリポイント。`serializeComponent` に転送する。 |
| `void loadComponent(std::istream * fileNamePathContentObject)` | コンポーネントを読み込むためのエンジンのエントリーポイント。`deserializeComponent` に転送する。 |
| `virtual void onLoaded(GameObject &)` | 所有者に状態を適用するためのフック。シーンの読み込みでは、オブジェクトのすべてのコンポーネントを読み込んで追加した後に読み込み順で呼び出され、プレハブのインスタンス化では、コンポーネントを読み込んだ直後、追加する前に呼び出される。基底実装は何もしない。 |
| `virtual void onUpdate(GameObject &,float)` | 所有者と経過時間を渡して `GameObject::update` が呼び出すフレームごとのフック。基底実装は何もしない。 |

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline bool flujoSalidaValido(const std::ostream * flujo)` | 出力ストリームが null でも `bad` 状態でもなく、`std::ofstream` であれば開かれている場合に `true` を返す。その他のストリームでは良好な状態であるかどうかで判断する。 |
| `inline bool flujoEntradaValido(const std::istream * flujo)` | 入力ストリームが null でも `bad` 状態でもなく、`std::ifstream` であれば開かれている場合に `true` を返す。その他のストリームでは良好な状態であるかどうかで判断する。 |

### [`Objetos/Componentes/Nucleo/ComponentFactory.h`](../../FunshiEngineGL/src/Objetos/Componentes/Nucleo/ComponentFactory.h)

#### `class ComponentFactory`

オブジェクトのデシリアライズ時に使用される、型名によるコンポーネントのファクトリ。作成は `CatalogoComponentes` に委譲する。

| 関数 | 説明 |
|---|---|
| `static std::unique_ptr<Component> create(const std::string & typeName,GameObject & owner)` | カタログで型を検索し、その生成関数で `owner` 用のコンポーネントを作成する。型が登録されていない場合、生成関数がない場合、または前提条件が満たされない場合は `nullptr` を返す。 |

## Objetos/Componentes/Render

レンダー層が消費する外観データのコンポーネント。単色、ライティングとテクスチャを伴うマテリアル、メッシュの領域ごとのマテリアル、描画レイヤー、インポスターのモード、変形可能なメッシュを持つ 3D モデル、2D スプライト、フォグ付きの skybox を扱う。インターフェース `IMaterial` と `IResolutorMateriales` を含み、レンダラーはこれらを通じて具体的なコンポーネントに依存せずに各領域のマテリアルを取得する。

### [`Objetos/Componentes/Render/Color.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/Color.h)

#### `class Color`

オブジェクトの単色の RGB カラーを保持し、アルファ 1 の RGBA 配列として公開するコンポーネント。シグネチャ `CLR1` でシリアライズされ、読み込み時に色を所有者オブジェクトの buffer `auxColor` にコピーし、インスペクタがそれを使用する。

| 関数 | 説明 |
|---|---|
| `void serializeComponent(std::ostream * file) override` | シグネチャ `CLR1`、バージョン 1、ブロックのサイズ、および `float` としての RGB の 3 成分を書き込む。 |
| `void deserializeComponent(std::istream * file) override` | 署名 `CLR1` の形式を読み込み、バージョンとサイズを検証して（無効な場合はストリームに失敗を設定する）、ブロックの追加バイトをスキップする。署名がない場合は巻き戻し、`AdaptadorFlujo` を介してシーンライブラリのコーデックで色を読み込む。ストリームが無効な場合は `std::cerr` に報告する。 |
| `Color()` | 黒色、アルファ 1 でコンポーネントを作成する。 |
| `void setColor(const color cor)` | `cor` の最初の 3 成分を RGB 色として割り当て、アルファを 1 に設定する。 |
| `void setColor(float r,float g,float b)` | RGB 色を割り当て、アルファを 1 に設定する。 |
| `void onLoaded(GameObject & owner) override` | 読み込み後に、RGBA 色を所有者オブジェクトの配列 `auxColor` にコピーする。 |
| `const float * getColor() const` | 4 つの `float` からなる内部の RGBA 配列へのポインターを返す。 |

### [`Objetos/Componentes/Render/IMaterial.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/IMaterial.h)

#### `class IMaterial`

レンダー層向けのマテリアルの読み取り専用インターフェース。環境色・拡散色・鏡面色・発光色、光沢、拡散・鏡面・法線・発光の各テクスチャのパス、UV のスケールとオフセット、両面、カットアウトのしきい値を伴う透明モード、任意のカスタム shader を提供する。`Material` が実装する。任意のプロパティにはデフォルト実装がある。

| 関数 | 説明 |
|---|---|
| `virtual ~IMaterial() = default` | デフォルトの仮想デストラクター。 |
| `virtual const float * getAmbient() const = 0` | マテリアルの環境光の RGBA カラーを返す。 |
| `virtual const float * getDiffuse() const = 0` | マテリアルの拡散色の RGBA カラーを返す。アルファチャンネルは不透明度である。 |
| `virtual const float * getSpecular() const = 0` | マテリアルの RGBA 鏡面反射色を返す。 |
| `virtual const float * getEmission() const = 0` | マテリアルの発光の RGBA カラーを返す。 |
| `virtual float getShininess() const = 0` | 鏡面反射の光沢指数を返す。 |
| `virtual const std::string & getDiffuseMapPath() const = 0` | 拡散テクスチャのパスを返す。ない場合は空である。 |
| `virtual const std::string & getSpecularMapPath() const = 0` | 鏡面反射テクスチャのパスを返す。存在しない場合は空である。 |
| `virtual const std::string & getNormalMapPath() const = 0` | 法線マップのパスを返す。ない場合は空である。 |
| `virtual const std::string & getEmissionMapPath() const = 0` | 発光テクスチャのパスを返す。ない場合は空である。 |
| `virtual bool hasDiffuseMap() const = 0` | マテリアルがディフューズテクスチャを持つ場合に `true` を返す。 |
| `virtual bool hasSpecularMap() const = 0` | マテリアルが鏡面反射テクスチャを持つ場合に `true` を返す。 |
| `virtual bool hasNormalMap() const = 0` | マテリアルが法線マップを持つ場合に `true` を返す。 |
| `virtual bool hasEmissionMap() const = 0` | マテリアルがエミッションテクスチャを持つ場合に `true` を返す。 |
| `virtual const float * getUvScale() const` | UV 座標のスケールを返す。デフォルトは (1, 1) である。 |
| `virtual const float * getUvOffset() const` | UV 座標のオフセットを返す。デフォルトは (0, 0) である。 |
| `virtual bool esDobleCara() const` | プロジェクトが背面をカリングする場合でも背面を描画すべきであれば `true` を返す。デフォルトは `false` である。 |
| `virtual ModoTransparencia modoTransparencia() const` | マテリアルの透明モードを返す。デフォルトは `Opaco` である。 |
| `virtual float umbralRecorteAlfa() const` | カットアウトモードで使うアルファのしきい値を返す。デフォルトは 0.5 である。 |
| `virtual const std::string & getShaderFragmentPath() const` | カスタムフラグメント shader のパスを返す。デフォルトは空で、これは標準のメッシュ shader を使うことを示す。 |
| `virtual const std::string & getShaderVertexPath() const` | カスタム頂点 shader のパスを返す。デフォルトは空である。 |
| `virtual bool hasCustomShader() const` | マテリアルがフラグメントまたは頂点のカスタム shader のパスを定義している場合に `true` を返す。 |
| `virtual std::uint64_t revision() const` | マテリアルの内容のリビジョンを返す。値が変わるたびに変わり、マテリアル間でも変更間でも重複しないので、内容を識別する。0 はマテリアルがリビジョンを持たず、レンダラーがそこから計算したものを保存しないことを表す。既定は 0。 |

#### `enum IMaterial::ModoTransparencia`

サーフェスの透明モード：`Opaco` はアルファを無視し、`RecorteAlfa` は不透明パスでアルファがしきい値未満のフラグメントを破棄し、`Transparente` は奥から手前の順にソートし深度を書き込まずにアルファでブレンドする。

### [`Objetos/Componentes/Render/IResolutorMateriales.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/IResolutorMateriales.h)

#### `class IResolutorMateriales`

オブジェクトのメッシュの各領域にどの `IMaterial` が対応するかを決めるインターフェース。レンダラーは、オブジェクトが単一のマテリアル、領域ごとのマテリアル、またはマテリアルなしのいずれを持つかを知らずに領域ごとに照会する。`ResolvedorMateriales` がその実装である。

| 関数 | 説明 |
|---|---|
| `virtual ~IResolutorMateriales() = default` | デフォルトの仮想デストラクター。 |
| `virtual const IMaterial * materialDeRegion(const GameObject * objeto,const std::string & nombreRegion) const = 0` | オブジェクトの領域 `nombreRegion` のマテリアルを返す。ない場合は `nullptr` を返し、その場合レンダラーはオブジェクトの色またはデフォルト値を使う。 |

### [`Objetos/Componentes/Render/Material.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/Material.h)

#### `class Material`

`IMaterial` を実装するオブジェクトのマテリアルのコンポーネント。ライティングモデルの色、光沢、4 つのテクスチャのパス、UV のスケールとオフセット、両面、しきい値付きの透明モード、カスタム shader のパスを持つ。データのみを保持する。使用するフィールドに応じてシグネチャ `FMtC`、`FMtD` または `FMtE` でシリアライズされ、`FMtA`、`FMtB`、シグネチャなしの形式も読み取る。 各セッター、ディスクからの読み込み、コンストラクターが、グローバルカウンターから新しいリビジョンを与える。

| 関数 | 説明 |
|---|---|
| `void leerPathTextura(std::istream * file,std::string & out)` | 32 ビットの長さが前に付いたパスを読み込み、絶対パスに変換する。長さが 4096 バイトを超える場合はそのバイト数をスキップし、パスを空のままにする。 |
| `void tocar()` | グローバルなアトミックカウンターの新しい値をリビジョンに割り当てる。コンストラクター、各セッター、`deserializeComponent` から呼ばれる。 |
| `void serializeComponent(std::ostream * file) override` | シグネチャ（透明度、0.5 以外のしきい値、または独自の shader を使う場合は `FMtE`、両面の場合は `FMtD`、それ以外は `FMtC`）、色、光沢、4 つの相対テクスチャパス、UV のスケールとオフセットを書き込み、シグネチャに応じてフラグのバイトと透明度および shader のデータを書き込む。 |
| `void deserializeComponent(std::istream * file) override` | 署名を検出し、色と光沢度を読み込む。形式に応じて、4 つのテクスチャ、UV のスケールとオフセット（ゼロのスケールは 1 になる）、両面表示、透明度、shader を読み込むか、`FMtA` の場合は拡散テクスチャのみを読み込む。署名がない場合は巻き戻して色と光沢度のみを読み込む。欠けているフィールドはデフォルトのままになる。 |
| `Material()` | 環境光 0.25、不透明な白の拡散色、鏡面 0.5、発光なし、光沢 32、UV スケール 1、オフセット 0 でマテリアルを作成する。 |
| `void setAmbient(float r,float g,float b)` | 環境色 RGB をアルファ 1 で割り当てる。 |
| `void setDiffuse(float r,float g,float b)` | 不透明度を変更せずにディフューズ色 RGB を割り当てる。 |
| `void setDiffuseRgba(float r,float g,float b,float a)` | `setOpacidad` を介してディフューズ色 RGB と不透明度を割り当てる。 |
| `void setOpacidad(float a)` | ディフューズ色のアルファを [0, 1] に制限して割り当てる。有限でない値は 1 に変換する。 |
| `float getOpacidad() const` | 不透明度、すなわち拡散色のアルファチャンネルを返す。 |
| `void setSpecular(float r,float g,float b)` | 鏡面反射色 RGB をアルファ 1 で割り当てる。 |
| `void setEmission(float r,float g,float b)` | エミッション色 RGB をアルファ 1 で割り当てる。 |
| `void setShininess(float value)` | 鏡面反射の光沢指数を割り当てる。 |
| `void setUvScale(float u,float v)` | UV スケールを割り当てる。0 に等しい成分は 1 に置き換える。 |
| `void setUvOffset(float u,float v)` | UV オフセットを割り当てる。 |
| `const float * getAmbient() const override` | 環境光の RGBA カラーを返す。 |
| `const float * getDiffuse() const override` | 拡散色の RGBA カラーを返す。 |
| `const float * getSpecular() const override` | RGBA の鏡面反射色を返す。 |
| `const float * getEmission() const override` | 発光の RGBA カラーを返す。 |
| `float getShininess() const override` | 光沢指数を返す。 |
| `const float * getUvScale() const override` | マテリアルの UV スケールを返す。 |
| `const float * getUvOffset() const override` | マテリアルの UV オフセットを返す。 |
| `void setDiffuseMapPath(const std::string & path)` | ディフューズテクスチャのパスを割り当てる。空の場合は除去する。 |
| `void setSpecularMapPath(const std::string & path)` | 鏡面反射テクスチャのパスを割り当てる。空の場合は除去する。 |
| `void setNormalMapPath(const std::string & path)` | 法線マップのパスを割り当てる。空の場合は除去する。 |
| `void setEmissionMapPath(const std::string & path)` | エミッションテクスチャのパスを割り当てる。空の場合は除去する。 |
| `const std::string & getDiffuseMapPath() const override` | 拡散テクスチャのパスを返す。 |
| `const std::string & getSpecularMapPath() const override` | 鏡面反射テクスチャのパスを返す。 |
| `const std::string & getNormalMapPath() const override` | 法線マップのパスを返す。 |
| `const std::string & getEmissionMapPath() const override` | 発光テクスチャのパスを返す。 |
| `bool hasDiffuseMap() const override` | ディフューズテクスチャのパスがある場合に `true` を返す。 |
| `bool hasSpecularMap() const override` | 鏡面反射テクスチャのパスがある場合に `true` を返す。 |
| `bool hasNormalMap() const override` | 法線マップのパスがある場合に `true` を返す。 |
| `bool hasEmissionMap() const override` | エミッションテクスチャのパスがある場合に `true` を返す。 |
| `bool esDobleCara() const override` | マテリアルが両面の場合は `true` を返す。 |
| `void setDobleCara(bool valor)` | マテリアルが背面を描画するかを指定する。 |
| `ModoTransparencia modoTransparencia() const override` | マテリアルの透明モードを返す。 |
| `void setModoTransparencia(ModoTransparencia modo)` | 透明度モードを割り当てる。 |
| `void setModoTransparencia(std::uint8_t modo)` | 数値から透明度モードを割り当てる。2 より大きい値は `Opaco` に変換する。 |
| `float umbralRecorteAlfa() const override` | アルファカットオフのしきい値を返す。 |
| `void setUmbralRecorteAlfa(float umbral)` | アルファカットオフのしきい値を [0.01, 0.99] に制限して割り当てる。有限でない値は 0.5 に変換する。 |
| `void setShaderFragmentPath(const std::string & path)` | カスタムのフラグメント shader のパスを割り当てる。 |
| `void setShaderVertexPath(const std::string & path)` | カスタムの頂点 shader のパスを割り当てる。 |
| `const std::string & getShaderFragmentPath() const override` | カスタムフラグメント shader のパスを返す。 |
| `const std::string & getShaderVertexPath() const override` | カスタム頂点 shader のパスを返す。 |
| `std::uint64_t revision() const override` | マテリアルの内容の現在のリビジョンを返す（0 にはならない）。 |

### [`Objetos/Componentes/Render/Material.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Render/Material.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void escribirPath(std::ostream * file,const std::string & path)` | `path` を、`uint32_t` の長さとそれに続くバイト列としてバイナリストリームに書き込む。 |

### [`Objetos/Componentes/Render/Materiales.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/Materiales.h)

#### `class Materiales`

領域ごとのマテリアルのコンポーネント。モデルファイルが宣言する名前で識別されるメッシュの各領域に、独自の `Material` を関連付ける。エディタで選択された領域も保持し、シグネチャ `FMtR` でシリアライズされる。

| 関数 | 説明 |
|---|---|
| `void leerRegion(std::istream * file,Region & region)` | 領域の名前を読み込み（256 バイトを超える場合はそのバイト数をスキップして名前なしとする）、`loadComponent` でそのマテリアルを読み込む。 |
| `void escribirRegion(std::ostream * file,const Region & region)` | 領域の名前の長さと名前、続いてそのマテリアルを書き込む。領域がマテリアルを持たない場合は、形式を維持するためにデフォルトのものを書き込む。 |
| `void serializeComponent(std::ostream * file) override` | シグネチャ `FMtR`、領域の数、およびマテリアル付きの各領域を書き込む。 |
| `void deserializeComponent(std::istream * file) override` | 領域を空にし、署名が `FMtR` であれば、名前のないものを除外しながら最大 1024 個の領域を読み込む。未知の署名の場合はストリームを巻き戻してコンポーネントを空のままにする。問題は `std::cerr` に報告する。 |
| `Materiales()` | 領域なし、選択された領域なしでコンポーネントを作成する。 |
| `const std::vector<Region> & regiones() const` | 領域を追加された順に返す。 |
| `std::size_t cantidadRegiones() const` | 領域の数を返す。 |
| `bool agregarRegion(const std::string & nombre)` | デフォルトのマテリアルを持つ領域を追加する。名前が空の場合、またはすでに存在する場合は `false` を返す。 |
| `bool quitarRegion(const std::string & nombre)` | その名前の領域を取り除き、選択が範囲外になった場合は調整する。存在しない場合は `false` を返す。 |
| `const Region * region(const std::string & nombre) const` | その名前の領域を返す。存在しない場合は `nullptr` を返す。 |
| `Region * region(const std::string & nombre)` | その名前の変更可能な領域を返す。存在しない場合は `nullptr` を返す。 |
| `const Material * materialDe(const std::string & nombre) const` | その名前の領域のマテリアルを返す。存在しない場合は `nullptr` を返す。 |
| `Material * materialDe(const std::string & nombre)` | その名前の領域の変更可能なマテリアルを返す。存在しない場合は `nullptr` を返す。 |
| `int sincronizarCon(const std::vector<std::string> & nombres)` | 既存の領域を削除せずに、`nombres` のうち不足している領域をデフォルトのマテリアルで追加し、追加した数を返す。 |
| `void setRegionSeleccionada(int indice)` | パネルで編集する領域のインデックスを割り当てる。 |
| `int regionSeleccionada() const` | 選択中の領域のインデックスを返す。選択がない場合は -1 を返す。 |

#### `struct Materiales::Region`

名前と所有する `Material` を持つメッシュの領域。

### [`Objetos/Componentes/Render/Model.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/Model.h)

#### `class Model`

3D モデルのコンポーネント。asset のパスと読み込まれたメッシュを保持する。メッシュは `AssetManager` が注入されている場合はそれを通じて共有され、それ以外の場合は Assimp で読み込まれる。描画レイヤー、-8 から 8 の深度優先度、インポスターモードを定義し、実行時に変形させるためのメッシュの動的コピーを可能にする。シグネチャ `MDL1` でシリアライズされる。

| 関数 | 説明 |
|---|---|
| `void cargarMalla()` | 現在のメッシュと動的メッシュを破棄し、パスのメッシュを読み込む。`AssetManager` が注入されていればそこから、そうでなければ `AssimpMeshLoader` で読み込む。読み込み中に例外が送出された場合は、それを診断情報と `std::cerr` に記録し、モデルをメッシュなしの状態にする。 |
| `void setPath(std::string path)` | asset のパスを 4095 文字に切り詰めてコピーし、メッシュを即座にロードする。 |
| `std::string getPath()` | モデルのアセットのパスを返す。 |
| `std::uint8_t capaDibujo() const` | 描画レイヤーを整数で返す。0 はワールド、1 は前景、2 は 3D オーバーレイである。 |
| `void setCapaDibujo(std::uint8_t capa)` | 描画レイヤーを割り当てる。2 より大きい値は 2 に変換する。 |
| `std::int8_t prioridadRender() const` | レンダー優先度（-8 から 8）を返す。重なった場合は値の大きい方が手前に描画される。 |
| `void setPrioridadRender(int prioridad)` | レンダー優先度を [-8, 8] に制限して割り当てる。 |
| `bool esPrimerPlano() const` | モデルが一人称レイヤーにある場合は `true` を返す。 |
| `void setPrimerPlano(bool primerPlano)` | モデルを前景レイヤーまたはワールドレイヤーに配置する。 |
| `ModoImpostor modoImpostor() const` | モデルのインポスターモードを返す。 |
| `void setModoImpostor(ModoImpostor modo)` | インポスターのモードを割り当てる。 |
| `void setModoImpostor(std::uint8_t modo)` | 数値からインポスターのモードを割り当てる。2 より大きい値は `Automatico` に変換する。 |
| `void setAssetManager(AssetManager * assets)` | 以降のロードがキャッシュ内のメッシュを共有するための assets マネージャーを注入する。 |
| `void setRegistroDiagnosticos(RegistroDiagnosticos * registro)` | メッシュのロードエラーを報告するレジストリを注入する。 |
| `const Mesh * getMesh() const` | アクティブなメッシュを返す。動的メッシュがあればそれを、なければ共有メッシュを返し、読み込まれたメッシュがない場合は `nullptr` を返す。 |
| `bool esMallaDinamica() const` | モデルがメッシュの動的コピーを使っている場合は `true` を返す。 |
| `bool habilitarMallaDinamica()` | 共有メッシュの変更可能なコピーを、新しいインスタンス識別子とジオメトリーリビジョン 1 で作成する。すでに存在していたか作成された場合は `true` を、メッシュが読み込まれていない場合は `false` を返す。 |
| `void asignarMallaDinamica(std::shared_ptr<Mesh> malla)` | `malla` を動的メッシュとして使用し、そのジオメトリのリビジョンを 1 以上に設定する。`nullptr` の場合は動的メッシュを破棄する。 |
| `std::size_t cantidadVertices() const` | アクティブなメッシュの頂点数を返す。メッシュがない場合は 0 を返す。 |
| `std::size_t leerVertices(float * salidaXyz,std::size_t maxVertices,std::size_t * cantidadTotal=nullptr) const` | アクティブなメッシュの最大 `maxVertices` 個の頂点の XYZ 座標を `salidaXyz` にコピーし、コピーした数を返す。`cantidadTotal` が渡された場合は、そこに頂点の総数を書き込む。 |
| `bool actualizarVerticesDinamicos(const float * xyz,std::size_t cantidadVertices,bool recalcularNormales=true)` | 必要であれば作成したうえで、動的メッシュの位置を指定された XYZ 値で置き換える。任意で法線と接線を再計算し、ジオメトリのリビジョンを増やす。数が一致しない場合、有限でない値がある場合、またはメッシュがない場合は `false` を返す。 |
| `const std::vector<vec3> & getVertices() const` | アクティブなメッシュのローカル空間の頂点を返す。メッシュがない場合は静的な空ベクターへの参照を返す。 |
| `bool getBoundingBox(vec3 & outMin,vec3 & outMax) const` | アクティブなメッシュのローカル境界ボックスを `outMin` と `outMax` に計算する。メッシュがない場合や計算できなかった場合は `false` を返す。 |
| `void serializeComponent(std::ostream * fileNamePathContentObject) override` | シグネチャ `MDL1`、必要な最小バージョン（1〜4）、ブロックのサイズ、プロジェクトからの相対パスを書き込み、その後にレイヤー、優先度、インポスターのバイトを、デフォルト値と異なる場合にのみ書き込む。 |
| `void deserializeComponent(std::istream * fileNamePathContentObject) override` | 署名 `MDL1` がある場合はバージョンとサイズを検証し（無効な場合やパスが 4096 バイトを超える場合はストリームに失敗を設定する）、パスを絶対パスとして、またバージョンに応じた任意のフィールドを読み込み、ブロックの末尾にジャンプする。署名がない場合は巻き戻し、`size_t` が前置されたパスを読み込む。 |
| `void onLoaded(GameObject & owner) override` | コンポーネントのデシリアライズ後に、パスのメッシュを読み込む。 |

#### `enum Model::CapaDibujo`

モデルの 3D 描画レイヤー：`Mundo`（主要な深度と投影）、`PrimerPlano`（深度をクリアし前景の投影を使用する）、`Overlay3D`（前景の後に深度をクリアする）。

#### `enum Model::ModoImpostor`

メッシュの代わりにインポスター（法線マップをベイクしたビルボード）を使用するかどうか：`Automatico` はプロジェクトのパフォーマンス設定に従い、`Siempre` は距離を問わず使用し、`Nunca` は使用しない。

### [`Objetos/Componentes/Render/ResolvedorMateriales.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/ResolvedorMateriales.h)

#### `class ResolvedorMateriales`

`IResolutorMateriales` の実装。各領域について、まず `Materiales` コンポーネント内のその領域のマテリアルを、次にオブジェクトの単一の `Material` を返し、どちらもない場合は `nullptr` を返す。

| 関数 | 説明 |
|---|---|
| `const IMaterial * materialDeRegion(const GameObject * objeto,const std::string & nombreRegion) const override` | オブジェクトの `Materiales` コンポーネント内の領域のマテリアルを返す。領域にマテリアルがない場合はオブジェクトの単一の `Material` を返し、オブジェクトが null であるかマテリアルを持たない場合は `nullptr` を返す。 |

### [`Objetos/Componentes/Render/Skybox.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/Skybox.h)

#### `class Skybox`

空のコンポーネント。表示されている場合に空のグラデーションを置き換えるキューブマップの 6 面（+X、-X、+Y、-Y、+Z、-Z）のパスと、3D メッシュに適用される色と開始・終了距離を持つ任意の大気フォグを持つ。シーンで最初に表示される skybox が使用される。

| 関数 | 説明 |
|---|---|
| `void serializeComponent(std::ostream * file) override` | プロジェクトからの 6 面の相対パスと表示状態を書き込み、その後にシグネチャ `FSk2` を持つフォグのブロック（有効化、色、開始、終了）を書き込む。 |
| `void deserializeComponent(std::istream * file) override` | 署名 `FSk2` を先頭または末尾で受け付ける。6 つのパスを絶対パスとして、また可視性を読み込み、フォグをデフォルトに戻して、署名が見つかればそのデータを読み込む。 |
| `Skybox() = default` | デフォルトコンストラクタ。面は割り当てられておらず、表示され、フォグは無効（砂色、開始 22、終了 95）である。 |
| `const std::string & getCaraMasX() const` | キューブマップの +X（右）面のパスを返す。 |
| `void setCaraMasX(const std::string & s)` | +X 面（右）のパスを割り当てる。 |
| `const std::string & getCaraMenosX() const` | キューブマップの -X（左）面のパスを返す。 |
| `void setCaraMenosX(const std::string & s)` | -X 面（左）のパスを割り当てる。 |
| `const std::string & getCaraMasY() const` | キューブマップの +Y（上）面のパスを返す。 |
| `void setCaraMasY(const std::string & s)` | +Y 面（上）のパスを割り当てる。 |
| `const std::string & getCaraMenosY() const` | キューブマップの -Y（下）面のパスを返す。 |
| `void setCaraMenosY(const std::string & s)` | -Y 面（下）のパスを割り当てる。 |
| `const std::string & getCaraMasZ() const` | キューブマップの +Z（前）面のパスを返す。 |
| `void setCaraMasZ(const std::string & s)` | +Z 面（前）のパスを割り当てる。 |
| `const std::string & getCaraMenosZ() const` | キューブマップの -Z（後）面のパスを返す。 |
| `void setCaraMenosZ(const std::string & s)` | -Z 面（後）のパスを割り当てる。 |
| `bool getVisible() const` | キューブマップを描画すべき場合に `true` を返す。 |
| `void setVisible(bool v)` | cubemap を表示または非表示にする。 |
| `bool getFogEnabled() const` | フォグが有効な場合は `true` を返す。 |
| `void setFogEnabled(bool v)` | フォグを有効または無効にする。 |
| `const float * getFogColor() const` | フォグの RGB カラーを返す。 |
| `void setFogColor(float r,float g,float b)` | フォグの RGB 色を割り当てる。 |
| `float getFogStart() const` | フォグが始まる距離を返す。 |
| `void setFogStart(float v)` | フォグが始まる距離を割り当てる。 |
| `float getFogEnd() const` | フォグが完全になる距離を返す。 |
| `void setFogEnd(float v)` | フォグが完全になる距離を割り当てる。 |

### [`Objetos/Componentes/Render/SpriteRenderer.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/SpriteRenderer.h)

#### `class SpriteRenderer`

2D スプライトのコンポーネント。オブジェクトを中心とするテクスチャ付き quad の編集可能な状態（テクスチャのパス、RGBA の色合い、ワールド単位のサイズ、UV 領域、水平反転、最近傍フィルタリング）を持つ。シーンレンダラーのスプライトパスがオブジェクトの変換を使って描画する。シグネチャ `FSp2` でシリアライズされる。

| 関数 | 説明 |
|---|---|
| `SpriteRenderer()` | デフォルトコンストラクタ。テクスチャなし、不透明な白の色合い、サイズ 1x1、UV 領域全体、反転なし、線形フィルタリングで初期化する。 |
| `void setRutaTextura(const std::string & ruta)` | スプライトのテクスチャのパスを割り当てる。 |
| `const std::string & getRutaTextura() const` | スプライトのテクスチャのパスを返す。 |
| `const float * getTint() const` | RGBA のティントを返す。そのアルファ値はテクスチャのアルファ値に乗算される。 |
| `void setTint(float r,float g,float b,float a)` | スプライトの RGBA ティントを割り当てる。 |
| `const float * getTamano() const` | スプライトの幅と高さをワールド単位で返す。 |
| `void setTamano(float ancho,float alto)` | スプライトの幅と高さをワールド単位で割り当てる。 |
| `const float * getUvRect() const` | スプライトが表示するテクスチャの領域 (u0, v0, u1, v1) を返す。 |
| `void setUvRect(float u0,float v0,float u1,float v1)` | スプライトが表示するテクスチャの領域（たとえばシートの 1 フレーム）を割り当てる。 |
| `bool getFlipX() const` | スプライトが水平方向に反転される場合は `true` を返す。 |
| `void setFlipX(bool flip)` | スプライトの水平反転を有効または無効にする。 |
| `bool getFiltroCercano() const` | テクスチャが最近傍フィルタリング（`GL_NEAREST`）でサンプリングされる場合は `true` を返す。 |
| `void setFiltroCercano(bool cercano)` | テクスチャのフィルタリングをニアレストとリニアから選択する。 |
| `void serializeComponent(std::ostream * file) override` | シグネチャ `FSp2`、ティント、サイズ、UV 領域、プロジェクトからのテクスチャの相対パス、およびニアレストフィルタリングを含むフラグのバイトを書き込む。 |
| `void deserializeComponent(std::istream * file) override` | 色調、サイズ、UV 領域を読み込む。署名が `FSp1` または `FSp2` の場合はさらにパス（絶対パスに変換し、4096 バイトを超える場合は破棄）を、`FSp2` の場合はニアレストフィルタリングを読み込む。署名がない場合は巻き戻し、パスは読み込まない。 |

### [`Objetos/Componentes/Render/SpriteRenderer.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Render/SpriteRenderer.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void escribirPath(std::ostream * file,const std::string & path)` | `path` を、`uint32_t` の長さとそれに続くバイト列としてバイナリストリームに書き込む。 |
| `void leerPath(std::istream * file,std::string & path)` | `uint32_t` の長さとバイト列として書き込まれたパスをバイナリストリームから読み取り、`EditorConfig::absolutizarRuta` で絶対パスに変換する。長さが `kMaxSpritePathLength` を超える場合は、ブロックを読み飛ばして `path` を空にする。 |

## Objetos/Componentes/RigidBody

`GameObject` を Bullet の物理シミュレーションに接続するコンポーネント `RigidBody`。`Collider`（および独自のボディを持たない子の collider を複合形状として）の形状上に構築された `btRigidBody` を所有し、物理と `Transform` の間でポーズを同期し、質量、重力、摩擦、軸ごとのロック、センサー、レイヤー、CCD、インパルスを公開する。その状態のバイナリシリアライズを含む。

### [`Objetos/Componentes/RigidBody/RigidBody.h`](../../FunshiEngineGL/src/Objetos/Componentes/RigidBody/RigidBody.h)

#### `class RigidBody`

`btRigidBody`、`btDefaultMotionState`、およびボディを持たない子コライダーがある場合は `btCompoundShape` を所有する物理ボディのコンポーネント。基本シェイプは関連付けられた `Collider` が提供する。ポーズを `Transform` と双方向に同期し、質量、ボディごとの重力、摩擦、軸ごとのロック、センサー、衝突レイヤー、CCD、スリープを適用し、スクリプト向けにインパルスと速度を提供する。

| 関数 | 説明 |
|---|---|
| `void serializeComponent(std::ostream * fileNamePathContentObject) override` | コンポーネントのマーカー、フォーマットのリビジョン（レイヤー、CCD、またはスリープがデフォルト値と異なる場合は 4、それ以外は 3）、アクティブ状態、質量、位置、回転、重力、摩擦、軸ごとのロック、センサーを書き込み、リビジョン 4 ではレイヤー、CCD、スリープも書き込む。 |
| `void deserializeComponent(std::istream * fileNamePathContentObject) override` | `leerEstado` で状態を読み込み、その後 `createRigidBody` で物理ボディを再作成する。 |
| `void leerEstado(std::istream * fileNamePathContentObject)` | 保存された状態を読み込む。コンポーネントのマーカーがある場合はフォーマットのリビジョン（1 から 4）に応じてフィールドを解釈し、存在しないものにはデフォルト値を適用し、レイヤーと CCD を制限する。マーカーがない場合は巻き戻して、質量、位置、回転のみを読み込む。リビジョンが不明な場合は `failbit` を設定する。 |
| `void aplicarPropiedades()` | `btRigidBody` に、摩擦、ロックに応じた線形・角度の係数、センサーの場合の接触応答なしのフラグ、CCD のパラメータ、スリープモード（ボディとプロジェクトの設定に応じて）、スケールしたまたは 0 の重力を適用する。 |
| `RigidBody(Collider * collider,float mass)` | コライダーと質量を保存し、ポーズを原点・単位回転で初期化し、`createRigidBody` で物理ボディを作成する。 |
| `~RigidBody()` | デフォルトのデストラクター。所有する `btRigidBody`、motion state、複合形状を解放する。 |
| `void createRigidBody()` | 以前の物体を破棄し、形状を持つコライダーがあれば、そのスケールを適用したコライダーのグローバルな姿勢で `btRigidBody` を作成する。独自の物体を持たない子のコライダーは `btCompoundShape` にまとめる。実効質量で慣性を計算し、自身をユーザーポインターとして登録し、アクティブでなければシミュレーションを無効にして、そのプロパティを適用する。 |
| `void detachCollider()` | コライダーの関連付けを解除し、物理ボディを破棄して、コンポーネントを不活性な状態にする。物体がすでに物理ワールドから取り除かれた状態で呼び出す必要がある。 |
| `void setCollider(Collider * nuevoCollider)` | 関連付けられた collider を置き換え、最後の同期を無効化して物理ボディを再作成する。ボディが物理ワールドの外にある状態で呼び出す必要がある。 |
| `void syncPhysicsToGameObject()` | シミュレートされたポーズをオブジェクトにコピーする。親がない場合は位置を collider に書き込み、親がある場合はボディと collider のローカルオフセットから所有者のグローバルポーズを再構築し、位置と回転のみを書き込む。何も変わっていない場合は計算を省略し、結果が有限でない場合は `Transform` を保持する。 |
| `void syncGameObjectToPhysics(bool restablecerVelocidades=true)` | collider の現在のグローバルなポーズとスケールを、変わった場合または `restablecerVelocidades`（速度も 0 にする）が要求された場合にのみ物理ボディに反映する。複合形状を更新し、状態に応じてボディをアクティブ化または中断し、AABB を古いものとしてマークする。 |
| `bool estaActivo() const` | コンポーネント自身のアクティブフラグを返す。 |
| `void setActivo(bool activo)` | アクティブフラグを変更する。シミュレーションがアクティブになる場合はボディを再アクティブ化してオブジェクトから同期し、そうでない場合はシミュレーションを中断して速度を 0 にする。 |
| `void setDuenoActivo(bool activo)` | 所有する `GameObject` が階層内でアクティブかどうかを記録する。結果の状態に応じて、ボディを再アクティブ化して同期するか、シミュレーションを中断して速度を無効化する。 |
| `bool estaSimulacionActiva() const` | コンポーネントとその所有者がアクティブな場合は `true` を返す。 |
| `bool fijarVelocidadHorizontal(float x,float z)` | Y を保持したまま線速度の X と Z の成分を割り当て、物体を起こす。物体がない場合にのみ `false` を返す。シミュレーションが非アクティブな場合や値が有限でない場合は何も変更せずに `true` を返す。 |
| `bool saltar(float velocidad)` | ボディが地面に接地している場合、垂直速度を設定してアクティブにし、地面を離れたことをマークする。ボディがない場合、シミュレーションが非アクティブな場合、接地していない場合、または値が有限でない場合は `false` を返す。 |
| `bool aplicarImpulso(float x,float y,float z)` | 質量中心にインパルスを適用し、ボディをアクティブにする。ボディがない場合、シミュレーションが非アクティブの場合、実効質量が正でない場合、またはいずれかの値が有限でない場合は `false` を返す。 |
| `bool aplicarImpulsoEnPunto(float ix,float iy,float iz,float px,float py,float pz)` | ワールド座標の点（`px`、`py`、`pz`）にインパルス（`ix`、`iy`、`iz`）を適用して回転も発生させ、ボディをアクティブにする。`aplicarImpulso` と同じ条件で `false` を返す。 |
| `bool aplicarTorque(float x,float y,float z)` | トルクインパルスを適用し、ボディをアクティブにする。ボディがない場合、シミュレーションが非アクティブの場合、実効質量が正でない場合、またはいずれかの値が有限でない場合は `false` を返す。 |
| `bool fijarVelocidadLineal(float x,float y,float z)` | 線速度を割り当て、物体を起こす。アクティブな動的物体がない場合やいずれかの値が有限でない場合は `false` を返す。 |
| `bool obtenerVelocidadLineal(float * outX,float * outY,float * outZ) const` | null でないポインターに線速度を書き込む。ボディがない場合は `false` を返す。 |
| `bool fijarVelocidadAngular(float x,float y,float z)` | 角速度を割り当て、物体を起こす。アクティブな動的物体がない場合やいずれかの値が有限でない場合は `false` を返す。 |
| `bool obtenerVelocidadAngular(float * outX,float * outY,float * outZ) const` | null でないポインターに角速度を書き込む。ボディがない場合は `false` を返す。 |
| `void actualizarEstadoSuelo(bool apoyado)` | ボディが地面に接しているかどうかを記録する。この条件は `saltar` が使用する。 |
| `float masa() const` | 設定された質量を返す（0 は静的を意味する）。 |
| `float masaEfectiva() const` | シミュレーションに使う質量を返す。コライダーが静的のみを許容する場合（例えば地形）は 0、それ以外の場合は設定された質量である。 |
| `bool fijarMasa(float masa)` | 質量を割り当て（負の値は 0 とみなす）、物体の慣性と静的オブジェクトのフラグを再計算して、物体を起こす。値が有限でない場合は `false` を返す。 |
| `bool usaGravedad() const` | ボディがワールドの重力で加速される場合は `true` を返す。 |
| `void fijarUsoGravedad(bool usar)` | この物体の重力を有効または無効にし、プロパティを適用する。 |
| `float escalaGravedad() const` | この物体に対してワールドの重力に掛ける係数を返す。 |
| `bool fijarEscalaGravedad(float escala)` | 重力係数を割り当て、プロパティを適用する。値が有限でない場合は `false` を返す。 |
| `float friccion() const` | 接触摩擦を返す（0 は滑る）。 |
| `bool fijarFriccion(float friccion)` | 接触摩擦を割り当て（負の値は 0 とみなす）、プロパティを適用する。値が有限でない場合は `false` を返す。 |
| `bool posicionCongelada(int eje) const` | 指定した軸（0 = X、1 = Y、2 = Z）の平行移動がロックされている場合に `true` を返す。範囲外の軸では `false` を返す。 |
| `void fijarFreezePosicion(bool x,bool y,bool z)` | 各軸の平行移動をロックまたは解放し、プロパティを適用する。 |
| `bool rotacionCongelada(int eje) const` | 指定された軸まわりの回転がロックされている場合は `true` を返す。範囲外の軸では `false` を返す。 |
| `void fijarFreezeRotacion(bool x,bool y,bool z)` | 各軸周りの回転をロックまたは解放し、プロパティを適用する。 |
| `void fijarRestricciones2D()` | 他のロックは解除せずに、Z 方向の平行移動と X・Y 周りの回転をロックして物体を XY 平面に制限し、プロパティを適用する。 |
| `bool esSensor() const` | 物体が物理的な応答なしに接触を検出するセンサーである場合は `true` を返す。 |
| `void fijarSensor(bool esSensor)` | 物体をセンサーまたはソリッドにして、プロパティを適用する。 |
| `int capaColision() const` | ボディの衝突レイヤー（0 から 31）を返す。 |
| `void fijarCapaColision(int nuevaCapa)` | 0..31 に制限したコリジョンレイヤーを割り当て、変更された場合はワールドがペアを再度フィルターするように、レイヤーのリビジョンのグローバルカウンターを増やす。 |
| `int modoCcd() const` | 連続衝突検出のモード（0、1、または 2）を返す。 |
| `void fijarModoCcd(int modo)` | 0..2 に制限した CCD のモードを割り当て、プロパティを適用する。 |
| `bool puedeDormirCuerpo() const` | 静止したときにボディがスリープ状態に移行できる場合に `true` を返す。 |
| `void fijarPuedeDormir(bool puede)` | 物体がスリープ状態に移行することを許可または禁止し、プロパティを適用する。 |
| `static std::uint64_t revisionCapas()` | いずれかのボディがコリジョンレイヤーを変更するたびにインクリメントされるグローバルカウンタを返す。 |
| `void aplicarGravedadMundo(float x,float y,float z)` | バックエンドから受け取ったワールドの重力の有限な成分を保存し、ボディのプロパティを適用する。 |
| `btRigidBody * getRigidBody()` | 自身が持つ `btRigidBody` を返す。ボディがない場合は `nullptr` を返す。 |
| `Collider * getCollider() const` | 関連付けられたコライダーを返す。ない場合は `nullptr` を返す。 |
| `bool esCompuesto() const` | 物体が複数のコライダーを持つ複合形状を使っている場合は `true` を返す。 |
| `Collider * colliderDeSubShape(int indice) const` | 複合形状のインデックス `indice` のサブ形状のコライダーを返す。インデックスが無効な場合はメインのコライダーを返す。 |
| `void actualizarSubShapesCompuestas()` | 複合シェイプの各子コライダーのボディに対するスケールと相対変換を再計算し、変更されたものを更新する。いずれかが変わった場合はローカル AABB を再計算し、古いものとしてマークする。 |
| `bool consumirAabbSucia()` | 物体の AABB がブロードフェーズ内で古くなっているかどうかを返し、そのマークを消去する。 |

#### `struct RigidBody::UltimaSincronizacion`

`syncPhysicsToGameObject` の最後の書き込みのデータ。ボディの行列、コライダーのオフセット、所有者に書き込んだポーズを持ち、何も変わっていない場合に再計算を省略するのに使用される。

#### `enum RigidBody::ModoCcd`

連続衝突検出のモード：`CcdApagado`、`CcdSiempre` または `CcdAutomatico`（ステップあたりの移動量が半径の半分を超える場合のみ）。

### [`Objetos/Componentes/RigidBody/RigidBody.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/RigidBody/RigidBody.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `btTransform transformGlobalABullet(Transform & gt)` | グローバルな `Transform` の移動量と軸角度回転（度単位）を `btTransform` に変換する。回転軸がほぼ 0 の場合は Y 軸を使う。 |
| `void recolectarCollidersHijosSinCuerpo(Entity * nodo,Collider * excluir,std::vector<Collider * > & salida)` | `nodo` の子を再帰的に走査し、独自の `RigidBody` を持たない子の衝突形状を持つ `Collider` を、`excluir` を除いて `salida` に追加する。 |
| `std::uint64_t & contadorCapas()` | コリジョンレイヤー変更の静的カウンターへの参照を返す。 |

### [`Objetos/Componentes/RigidBody/RigidBodyDetalle.h`](../../FunshiEngineGL/src/Objetos/Componentes/RigidBody/RigidBodyDetalle.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `static void bulletWorldToMatrices(const btTransform & t,glm::vec3 & pos,glm::quat & rot)` | `btTransform` から位置を `glm::vec3` として、回転を `glm::quat` として抽出する。 |

## Objetos/Componentes/Scripting

`GameObject` に C++、Java、Rust、または Kotlin で書かれたユーザーのビヘイビアを関連付けるコンポーネント `Script`。ビヘイビアのコンパイル、ホットロード、ライフサイクル（開始、有効化、更新、接触、停止）を `ScriptRuntime` と調整し、ソースのパスを `SerializeField` フィールドの値とメタデータとともにシリアライズする。

### [`Objetos/Componentes/Scripting/Script.h`](../../FunshiEngineGL/src/Objetos/Componentes/Scripting/Script.h)

#### `class Script`

ユーザービヘイビアのコンポーネント。対応するバックエンドがコンパイルしてホットロードするソースファイル（`.cpp`、`.java`、`.rs` または `.kt`）を指し、`onStart`/`onEnable`/`onUpdate`/`onDisable`/`onStop` のサイクルと接触の通知を実行し、ソースの変更時に再読み込みし、インスペクタが編集するリフレクションされたフィールド（`SerializeField`）を保存する。

| 関数 | 説明 |
|---|---|
| `~Script()` | `liberarComportamiento` を呼び出す。`onStop` を呼び出さずにロード済みのビヘイビアをアンロードする。 |
| `void extraerValores()` | 振る舞いが有効であれば、保存されている値を実行中のインスタンスが持つ値で置き換える。 |
| `bool cargarActual(std::string & error)` | `ScriptRuntime::compilarYCargar` によって割り当てられたソースをコンパイルして読み込む。ソースが割り当てられていない場合、または読み込みに失敗した場合は `false` を返し、`error` に理由を書き込む。 |
| `bool cambioFuenteConThrottle() const` | 最大 500 ms ごとに `ScriptRuntime` に照会し、最後の読み込み以降にソースが変更された場合に `true` を返す。読み込まれていない場合、プリコンパイル済みの場合、またはホットリロードが無効な場合は常に `false` を返す。 |
| `void serializeComponent(std::ostream * fileNamePathContentObject) override` | マジックナンバーとバージョン、assets のルートからのソースの相対パス、クラス名、`SerializeField` の値（ゲーム中の場合はインスタンスから取得）、コンポーネント名、およびフィールドのメタデータを書き込む。 |
| `void deserializeComponent(std::istream * fileNamePathContentObject) override` | 長さを検証しながらコンポーネントを読み込む。マジックナンバーがある場合は、絶対パス化したパス、クラス、値、名前、およびバージョンに応じたメタデータを読み込む。ない場合は、`setDllPath` を介してパスとクラスのみを読み込む。不正なデータに対してはストリームに `failbit` を立て、終了時には再読み込みされるように振る舞いをアンロードする。 |
| `Script() = default` | デフォルトコンストラクタ。ソースは割り当てられておらず、ビヘイビアは読み込まれていない。 |
| `Script(const Script &) = delete` | 削除されたコピーコンストラクタ。`Script` はコピーできない。 |
| `Script & operator =(const Script &) = delete` | 削除されたコピー代入演算子。`Script` はコピーできない。 |
| `void setDllPath(std::string dllPath)` | ソースのパスを割り当て、ファイル名からクラス名を推定し（拡張子が無効な場合は形式に関するメッセージを保存する）、以前のビヘイビアを解放して、ロード、起動、エラーの状態をリセットする。 |
| `void setRegistroDiagnosticos(RegistroDiagnosticos * registro)` | ロード失敗を報告する診断レジストリを設定する。`nullptr` の場合はグローバルのものを使う。 |
| `std::string getPath() const` | 割り当てられたソースのパスのコピーを返す。 |
| `const std::string & getNameClass() const` | ソースから推定したクラス名を返す。 |
| `const std::string & getNombreComponente() const` | コンポーネントのカスタム名を返す（ない場合は空）。 |
| `void setNombreComponente(std::string nombre)` | コンポーネントのカスタム名を設定する。 |
| `std::string nombreParaMostrar() const` | カスタム名を返す。ない場合はクラス名を、両方とも空の場合は `"Script"` を返す。 |
| `void iniciarSiNecesario(GameObject * owner)` | ソースがあり、読み込みが延期されておらず、まだ開始していない場合、ビヘイビアがなければ読み込み、保存された値を注入し、`onStart` を呼び出し、オブジェクトが階層内でアクティブであれば `onEnable` も呼び出す。実行エラーがあればそれを保存する。 |
| `void sincronizarEstadoActivo(GameObject * owner)` | ゲーム中に、階層内でのオブジェクトのアクティブ状態が変わった場合、それに応じて `onEnable` または `onDisable` を呼び出す。 |
| `void actualizar(GameObject * owner,float deltaTime)` | フレームごとのサイクル。ビヘイビアがなければ読み込み（遅延読み込みの場合を除く）、ソースが変わっていれば再読み込みし、初回は開始処理（値の注入、`onStart` と `onEnable`）を行い、`deltaTime` を渡して `onUpdate` を呼び出す。ソースがない場合やビヘイビアが失敗した場合は何もしない。 |
| `void detener(GameObject * owner)` | 開始済みであれば、`onDisable`（アクティブであった場合）と `onStop` を呼び出し、スクリプトを停止済みとしてマークして、インスペクター用にインスタンスの最後の値を保持する。 |
| `void notificarContacto(GameObject * owner,Collider * propio,Collider * otro,TipoContacto tipo)` | スクリプトが開始済みで読み込まれている場合、自身のコライダーと相手のコライダー間の接触をそのフェーズとともにビヘイビアに転送する。 |
| `void recargar(GameObject * owner)` | 再コンパイルを強制する。ゲーム中であった場合は値を保持して `onDisable` と `onStop` を呼び出し、ビヘイビアをアンロードしてから、開始せずに再度読み込む。 |
| `void cargarSiNecesario()` | `onStart` を呼び出さずにソースを一度だけコンパイルして読み込む。失敗した場合は診断情報に `SCRIPT_LOAD_FAILED` を記録し、サービステーブルを C++ インスタンスに接続し、保存済みの値をスクリプトのフィールドと名前で対応付けて、インスタンスに注入する。 |
| `void liberarComportamiento()` | ビヘイビアが読み込まれている場合、そのフィールドのメタデータを保存し、`onStop` を呼び出さずにアンロードして（バックエンドとグローバル参照を解放する）、読み込み、開始、アクティブ、延期の各フラグをリセットする。 |
| `bool necesitaCompilar() const` | ソースが割り当てられており、まだ読み込まれていないかソースが変更された場合に `true` を返す。 |
| `bool listoEnCache() const` | 現在のソースとクラスに対して有効なコンパイル済みアーティファクトが存在する場合に `true` を返す。 |
| `bool aplicarCarga(GameObject * owner)` | 未実行の読み込みを実行するか、ソースが変わっていれば再読み込みする。ゲームシーンのコンパイルキューが使用する。ビヘイビアが有効な状態になったかどうかを返す。 |
| `void setAplazarCarga(bool aplazar)` | ロードがシーンのコンパイルキューに延期されているかを示す。延期中は `actualizar` と `iniciarSiNecesario` はコンパイルしない。 |
| `bool getAplazarCarga() const` | 読み込みがコンパイルキューに延期されているかどうかを返す。 |
| `const std::string & rutaFuente() const` | 割り当てられたソースのパスへの参照を返す。 |
| `const std::vector<ReflejoScripts::DefCampo> & obtenerCampos() const` | インスペクターが表示する、反映されたフィールドの定義を返す。 |
| `std::vector<ReflejoScripts::ValorCampo> & obtenerValores()` | 反映されたフィールドの値への変更可能な参照を返す。 |
| `const std::vector<ReflejoScripts::ValorCampo> & obtenerValores() const` | 反映されたフィールドの値への定数参照を返す。 |
| `void escribirCampo(int indice,const ReflejoScripts::ValorCampo & valor)` | フィールド `indice` の値を置き換え（範囲外のインデックスは無視する）、有効なインスタンスがあれば、すべての値をそこに再注入する。 |
| `bool estaCargado() const` | 振る舞いが読み込まれていて有効な場合は `true` を返す。 |
| `bool estaEnPlay() const` | `onStart` がすでに呼び出され、スクリプトが停止していない場合は `true` を返す。 |
| `std::string ultimoError() const` | ロードまたは実行の最後のエラーメッセージを返す。 |

### [`Objetos/Componentes/Scripting/ScriptDetalle.h`](../../FunshiEngineGL/src/Objetos/Componentes/Scripting/ScriptDetalle.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `ReflejoScripts::DefCampo metadatosCampo(const ReflejoScripts::DefCampo & campo)` | 名前、型タグ、コンポーネントの型、サブフィールドのみを再帰的にコピーした、フィールド定義のコピーを返す。 |
| `std::vector<ReflejoScripts::DefCampo> metadatosCampos(const std::vector<ReflejoScripts::DefCampo> & campos)` | 各定義に `metadatosCampo` を適用し、結果のベクターを返す。 |

### [`Objetos/Componentes/Scripting/ScriptSerializacion.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Scripting/ScriptSerializacion.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::vector<ReflejoScripts::DefCampo> metadatosDesdeValores(const std::vector<ReflejoScripts::ValorCampo> & valores)` | 値のツリーからフィールド定義（名前、タグ、サブフィールド）を再構築する。繰り返しグループについては最初の要素の構造を使う。 |
| `void guardarMetadatos(std::ostream & archivo,const std::vector<ReflejoScripts::DefCampo> & campos)` | フィールド数と、各フィールドの名前、型タグ、およびそのサブフィールドを再帰的にバイナリーで書き込む。 |
| `std::vector<ReflejoScripts::DefCampo> cargarMetadatos(std::istream & archivo,unsigned profundidad=0)` | `guardarMetadatos` が書き出した定義を再帰的に読み込み、件数、長さ、タグ、最大深度を検証する。不正なデータに対しては `failbit` を立て、空のベクターを返す。 |

## Objetos/Componentes/Sombras

ライトが投影するシャドウの設定を保存するコンポーネント `Sombras`。ライトと同じオブジェクトにアタッチされ、レンダラーがシャドウパスを設定するために参照する。各設定を有効な範囲に制限し、独自のフォーマットマーカー付きでシリアライズされる。

### [`Objetos/Componentes/Sombras/Sombras.h`](../../FunshiEngineGL/src/Objetos/Componentes/Sombras/Sombras.h)

#### `class Sombras`

同じオブジェクトのライトのシャドウ設定を格納するコンポーネント。有効かどうか、シャドウマップの解像度（2 のべき乗）、ワールド単位のバイアス、暗さの強さ、正射影フラスタムの半径、投影の最大距離を持つ。レンダラーは各ライトの所有者でこのコンポーネントを探してこれらの値を読み取る。

| 関数 | 説明 |
|---|---|
| `void serializeComponent(std::ostream * file) override` | フォーマットのマーカー、フォーマットのバージョン番号（2）、および 6 つのシャドウ設定をバイナリでストリームに書き込む。ストリームが有効でない場合は何もしない。 |
| `void deserializeComponent(std::istream * file) override` | ストリームからシャドウの設定を読み込む。形式のマークが現れない場合や読み込んだバージョンが 2 未満の場合、バイアスは `kSesgoPorDefecto` になる。すべての値をセッターで制限し、ストリームが無効な場合は `std::cerr` に報告してコンポーネントを変更しない。 |
| `Sombras()` | デフォルトコンストラクタ。シャドウ有効、解像度 1024、バイアス `kSesgoPorDefecto`、強さ 1、半径 20、距離 60 で初期化する。 |
| `bool estaActivado() const` | ライトが影を落とすかどうかを示す。 |
| `void setActivado(bool valor)` | 他の設定を変更せずにシャドウの投影を有効または無効にする。 |
| `int getResolucion() const` | シャドウマップの 1 辺をピクセル単位で返す。 |
| `void setResolucion(int valor)` | シャドウマップの解像度を 256〜4096 に制限し、最も近い 2 のべき乗に切り下げて設定する。 |
| `float getSesgo() const` | ワールド単位での深度バイアスを返す。 |
| `void setSesgo(float valor)` | バイアスを 0〜`kSesgoMaximo`（2）に制限して設定する。 |
| `float getFuerza() const` | 影の強さを 0（効果なし）から 1（完全な影）の間で返す。 |
| `void setFuerza(float valor)` | シャドウの強さを 0〜1 に制限して設定する。 |
| `float getRadio() const` | ライトの正射影視錐台の 1 辺の半分を返す。 |
| `void setRadio(float valor)` | 正射影 frustum の半辺長を 0.5〜1000 に制限して設定する。 |
| `float getDistancia() const` | シャドウのプロジェクターを描画する、ライトからの最大距離を返す。 |
| `void setDistancia(float valor)` | シャドウの最大距離を 1〜5000 に制限して設定する。 |

## Objetos/Componentes/Terreno

heightmap による地形コンポーネントと編集ツール。`Terreno` は `.ftern` ファイルのデータ（高さ、レイヤーごとのペイント、穴）、テクスチャレイヤー、およびマップごとの変更領域の記録を保持する。`PincelTerreno` と `TrazoTerreno` は地形を造形、ペイント、穿孔し、元に戻すとやり直しのためのパッチを生成する。

### [`Objetos/Componentes/Terreno/PincelTerreno.h`](../../FunshiEngineGL/src/Objetos/Componentes/Terreno/PincelTerreno.h)

#### `enum ModoPincelTerreno`

地形ブラシのモード：`Subir`、`Bajar`、`Fijar`（指定の高さにする）、`Suavizar`、`Pintar`（レイヤーの重みを増やす）、`Hueco`（穴をあける）、`Tapar`（穴をふさぐ）。

#### `struct OpcionesPincelTerreno`

地形ブラシのオプション。モード、ローカル単位の半径、強さ（0–1）、硬さ（0 は柔らかい縁、1 は均一な円盤）、`Fijar` の目標の高さ、ペイントするレイヤーを持つ。

#### `struct ToquePincelTerreno`

ブラシの 1 パスで各マップ（高さ、ペイント、穴）において変更された領域。

| 関数 | 説明 |
|---|---|
| `bool vacio() const` | タッチがどのマップも変更しなかった場合は `true` を返す。 |

#### `struct ParcheMapa`

元に戻す／やり直しのための地形のマップの変更領域のコピー。影響を受けた矩形、マップの行幅、セルあたりのチャンネル数、変更前後のその領域の内容を持つ。

| 関数 | 説明 |
|---|---|
| `bool vacio() const` | 保存された矩形が空の場合は `true` を返す。 |

#### `struct ParcheTerreno`

ブラシのストロークの完全な記録。それが有効な地形の解像度と、高さ・ペイント・穴それぞれの `ParcheMapa` を持つ。ストロークの元に戻す／やり直しに使用される。

| 関数 | 説明 |
|---|---|
| `bool vacio() const` | 3 つのパッチがすべて空の場合は `true` を返す。 |
| `std::size_t bytes() const` | 3 つの `ParcheMapa` の変更前後のデータが占めるバイト数を返す。 |

#### `class TrazoTerreno`

押してから離すまでの地形上のブラシのストローク。ストロークが各マップを初めて変更したときにそのマップをコピーし、触れた領域を蓄積し、終了時に元に戻すための `ParcheTerreno` を生成する。

| 関数 | 説明 |
|---|---|
| `bool activo() const` | 実行中のストロークがある場合に `true` を返す。 |
| `void empezar(const Terreno & terreno)` | 以前のストロークを破棄して新しいストロークを開始する。地形がデータを持つ場合にのみ有効になり、その解像度を記録する。 |
| `ToquePincelTerreno aplicar(Terreno & terreno,const OpcionesPincelTerreno & opciones,float x,float z,float dt)` | ストローク内でブラシの 1 パスを適用する。初回であれば影響を受けるマップを先にコピーし、触れた領域を蓄積する。ストローク中に地形データの解像度またはチャンネルが変わった場合は、ストロークをキャンセルして空のタッチを返す。 |
| `ParcheTerreno terminar(const Terreno & terreno)` | ストロークを終了し、コピーした各マップで触れた領域の前後の状態を含む `ParcheTerreno` を返す。ストロークがアクティブでなかった場合や地形の解像度が変わった場合は空のものを返す。ストロークは常にキャンセル状態になる。 |
| `void cancelar()` | ストロークをキャンセルし、マップのコピーと蓄積された領域を解放する。 |
| `const std::vector<std::uint16_t> * alturasIniciales() const` | ストローク開始時の地形の高さを返す。ストロークがアクティブでない場合、またはまだ高さを変更していない場合は `nullptr` を返す。 |

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `float peso(float t,float dureza)` | 正規化距離 `t` におけるブラシの重みを返す。硬さで定義されるコアの内側では 1、縁まで滑らかに減衰（smoothstep）し、`t = 1` 以降は 0 である。 |
| `ToquePincelTerreno aplicar(Terreno & terreno,const OpcionesPincelTerreno & opciones,float x,float z,float dt)` | ローカル位置（`x`、`z`）で、モードに対応するマップにブラシの 1 パスを適用し、地形の変更領域をマークする。タッチを返し、地形にデータがない場合、または半径か `dt` が正でない場合は空になる。 |
| `bool cortarRayo(const Terreno & terreno,const glm::vec3 & origen,const glm::vec3 & direccion,glm::vec3 & punto,const std::vector<std::uint16_t> * alturas=nullptr)` | ローカル空間のレイと地形の表面との交差を計算する。現在の高さ、または正しいサイズであれば代替のハイトマップ `alturas` を使う。地形のボックスでレイを切り取り、半セルずつ進めて二分法で精密化する。交差する場合は `true` とその点を返す。 |
| `bool aplicarParche(Terreno & terreno,const ParcheTerreno & parche,bool antes)` | `ParcheTerreno` の変更前または変更後の状態を地形に適用し（ペイントは splatmap のチャンネルが一致する場合のみ）、変更領域をマークする。解像度が一致しない場合、または何も適用されなかった場合は `false` を返す。 |

### [`Objetos/Componentes/Terreno/PincelTerreno.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Terreno/PincelTerreno.cpp)

#### `enum (無名)::MapaPincel`

ブラシモードが作用する地形のマップ：`Alturas`、`Splat`（レイヤーのペイント）または `Huecos`。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `MapaPincel mapaDe(ModoPincelTerreno modo)` | 各ブラシモードが変更するマップを返す。`Pintar` はスプラットマップに、`Hueco` と `Tapar` は穴マップに、その他は高さに作用する。 |
| `void agregar(RectMapa & rect,int x,int z)` | セル（`x`、`z`）を含むように矩形を拡張する。 |
| `void rango(float centro,float radio,float paso,int maximo,int & i0,int & i1)` | `centro ± radio` を覆う、間隔 `paso` のグリッドのインデックス範囲 `[i0, i1]` を `[0, maximo]` に制限して計算する。 |
| `RegionTerreno regionVertices(const fa::DatosTerrenoAsset & d,const ToquePincelTerreno & t)` | ブラシが触れた領域を heightmap の頂点領域に変換する。高さの領域、splatmap の解像度からスケーリングして 1 頂点分のマージンを加えたペイントの領域、および 1 頂点分拡張した穴の領域を統合する。 |
| `void marcar(Terreno & terreno,const ToquePincelTerreno & t)` | タッチの影響を受けた頂点の領域を、どのマップが変更されたかとともに地形に通知する。タッチが空の場合は何もしない。 |
| `std::uint16_t aAltura(float valor)` | 値を丸め、高さとして保存するために符号なし 16 ビットの範囲に制限する。 |
| `ToquePincelTerreno pincelAlturas(fa::DatosTerrenoAsset & d,const OpcionesPincelTerreno & o,float cx,float cz,float dt)` | (`cx`, `cz`) で高さブラシを 1 回適用する。モードに応じて、上げる、下げる、目標の高さに近づける、または 3 × 3 の近傍の平均（事前のコピーから読み取る）で平滑化し、ブラシの放射状の重みと `dt` で重み付けする。変更されたセルを返す。 |
| `ToquePincelTerreno pincelPintura(fa::DatosTerrenoAsset & d,const OpcionesPincelTerreno & o,float cx,float cz,float dt)` | ペイントブラシを 1 回適用する。半径内のスプラットマップの各テクセルで選択したレイヤーの重みを増やし、合計が 255 のままになるよう他のチャンネルを比例的に減らす。スプラットマップまたはレイヤーが有効でない場合は空のタッチを返す。 |
| `ToquePincelTerreno pincelHuecos(fa::DatosTerrenoAsset & d,const OpcionesPincelTerreno & o,float cx,float cz)` | 中心が半径内にある穴マップの各セルを、硬さを適用せずに穴（`Hueco`）またはソリッド（`Tapar`）としてマークする。変更されたセルを返す。 |
| `template<typename T> void copiarRect(const std::vector<T> & origen,int lado,int canales,const RectMapa & r,std::vector<T> & destino)` | 1 辺 `lado` でセルあたり `canales` 個の値を持つマップの矩形 `r` を `destino` にコピーする。 |
| `template<typename T> void pegarRect(std::vector<T> & destino,int lado,int canales,const RectMapa & r,const std::vector<T> & origen)` | 一辺 `lado`、セルごとに `canales` 個の値を持つマップの矩形 `r` に、`origen` の内容を書き込む。 |
| `template<typename T> ParcheMapa<T> armarParche(const std::vector<T> & antes,const std::vector<T> & despues,int lado,int canales,const RectMapa & rect)` | 変更前後の矩形の内容で `ParcheMapa` を構築する。矩形が空の場合は空のものを返す。 |
| `template<typename T> bool pegarParche(std::vector<T> & mapa,const ParcheMapa<T> & parche,bool antes)` | `ParcheMapa` に保存された変更前（`antes` が真）または変更後の状態をマップに書き込む。パッチが空の場合や、マップが必要なサイズより小さい場合は `false` を返す。 |

### [`Objetos/Componentes/Terreno/Terreno.h`](../../FunshiEngineGL/src/Objetos/Componentes/Terreno/Terreno.h)

#### `enum MapaTerreno`

独自のリビジョンを持つ地形のマップ：`Alturas`、`Pintura`、`Huecos`。

#### `struct RegionTerreno`

ハイトマップの頂点の矩形領域で、境界は包含的である。終了境界が開始境界より小さい場合は空である。

| 関数 | 説明 |
|---|---|
| `bool vacia() const` | 領域が頂点を 1 つも含まない場合は `true` を返す。 |
| `void unir(const RegionTerreno & otra)` | 領域を拡張して `otra` も含むようにする。領域が空の場合はもう一方を採用する。 |

#### `struct CapaTerreno`

地形のペイントレイヤー。名前、色、テクスチャと 1 回の繰り返しのワールドでのサイズ、強度（0–2）付きの任意の法線マップ、繰り返し防止の確率的サンプリングを持つ。

#### `struct EstadoCapasTerreno`

地形のレイヤーと、任意でチャンネル数付きの splatmap のスナップショット。レイヤーの変更を元に戻すのに使用される。

#### `class Terreno`

`.ftern` ファイルに保存されたハイトマップに基づく地形のコンポーネント。データ（高さ、レイヤーの splatmap、穴のマップ）、ペイントレイヤーのリスト、描画パラメータを保持し、レンダラーとコライダーが変更部分だけを再構築できるようマップごとにリビジョンと変更領域の記録を持つ。ブラシは `PincelTerreno` を通じてこれを編集する。

| 関数 | 説明 |
|---|---|
| `~Terreno() = default` | デフォルトのデストラクター。地形のデータを解放する。 |
| `static int canalesPara(int capas)` | レイヤー数に必要な splatmap のチャンネル数を返す。最小 4 で、4 の倍数に切り上げたものである。 |
| `Terreno()` | コンストラクタ。デフォルトの名前、色、テクスチャサイズで 4 つの初期レイヤーを作成する。データは読み込まれていない。 |
| `const std::string & getRutaDatos() const` | 地形の `.ftern` ファイルのパスを返す。 |
| `void setRutaDatos(const std::string & ruta)` | `.ftern` を再読み込みせずにそのパスを変更する。地形がまだデータを持っていなかった場合は、そのパスからロードする。 |
| `bool cargarDatos(const std::string & ruta)` | `ruta` の `.ftern` からデータを読み込み、それを地形のパスとして保存する。パスが空の場合、または読み込みに失敗した場合は、地形をデータなしのままにし、理由を最後のエラーに設定する。読み込んだ場合は `true` を返す。 |
| `bool guardarDatos()` | データを現在の `.ftern` に書き込む。地形のパスを指定した `guardarDatosComo` と同等である。 |
| `bool guardarDatosComo(const std::string & ruta)` | データを `ruta` の `.ftern` に書き込み、そのパスを地形のパスとし、未保存の変更マークをクリアする。データがない、パスが空、または書き込みに失敗した場合は `false` を返し、理由を最後のエラーに格納する。 |
| `bool generar(const funshi::assets::ParametrosGeneracionTerreno & parametros,const std::string & rutaDestino)` | 指定したパラメータでプロシージャルな地形を生成し、`rutaDestino` に保存して、地形のデータとして割り当てる。生成または保存に失敗した場合は、最後のエラーに理由を設定して `false` を返す。 |
| `bool crearPlano(int resolucion,float ancho,float alto,float largo,float alturaNormalizada,const std::string & rutaDestino)` | 指定した解像度（許容範囲内の 2^n + 1）で、指定した正規化高さの平坦な地形を、最初のレイヤーを塗った状態で穴なしに作成し、`rutaDestino` に保存して割り当てる。解像度が無効な場合や保存に失敗した場合は理由を設定して `false` を返す。 |
| `bool cambiarResolucion(int resolucion)` | 高さと穴をリサンプリングして 1 辺あたりの頂点数を変更し、ペイントは変更せず、すべてのマップを変更済みとしてマークする。データがない場合、または解像度が無効な場合は、理由とともに `false` を返す。 |
| `std::shared_ptr<const funshi::assets::DatosTerrenoAsset> copiaDatos() const` | マップ全体を置き換える変更を元に戻すために、現在のデータの共有された不変コピーを返す。データがない場合は `nullptr` を返す。 |
| `void restaurarDatos(const funshi::assets::DatosTerrenoAsset & datos)` | パスを変更せずにデータを `datos` のコピーで置き換え、splatmap のチャンネルを現在のレイヤーに合わせ、すべてのマップを変更済みとしてマークする。 |
| `bool tieneDatos() const` | 解像度が 2 以上で heightmap が空でないデータがある場合は `true` を返す。 |
| `const funshi::assets::DatosTerrenoAsset * datos() const` | 地形データへの読み取り専用ポインターを返す。ない場合は `nullptr` を返す。 |
| `funshi::assets::DatosTerrenoAsset * datosEditables()` | ブラシ用にデータへの変更可能なポインターを返す。変更した後は `marcarModificado` または `marcarRegion` で通知する必要がある。 |
| `void marcarModificado(bool alturas,bool pintura,bool huecos)` | 指定したマップを完全に変更されたものとして（新しいリビジョンと空にした記録で）マークし、地形を未保存の変更ありとしてマークする。 |
| `void marcarRegion(const RegionTerreno & region,bool alturas,bool pintura,bool huecos)` | 指定した各マップについて、頂点の領域の変更を新しいリビジョンで記録する。マップごとに最新 256 件の変更を保持し、1 件を破棄する際にはベースリビジョンを進める。地形を未保存の変更ありとしてマークする。 |
| `bool regionDesde(MapaTerreno mapa,std::uint64_t vista,RegionTerreno & region) const` | リビジョン `vista` より後のマップの変更の和集合を `region` に計算する。そのリビジョンが記録のベースより前の場合は `false` を返し、その場合はマップ全体を再構築する必要がある。 |
| `bool tieneCambiosSinGuardar() const` | データに `.ftern` へ書き込まれていない変更がある場合は `true` を返す。 |
| `const std::string & getUltimoError() const` | 直近の読み込み、保存、または編集エラーの理由を返す。 |
| `float ancho() const` | ローカル空間（X 軸）における地形の幅を返す。データがない場合は 0 を返す。 |
| `float alto() const` | ローカル空間（Y 軸）における地形の最大高さを返す。データがない場合は 0 を返す。 |
| `float largo() const` | ローカル空間（Z 軸）での地形の長さを返す。データがない場合は 0 を返す。 |
| `int resolucion() const` | heightmap の 1 辺あたりの頂点数を返す。データがない場合は 0 を返す。 |
| `void setTamano(float ancho,float alto,float largo)` | 正規化された高さを変更せずに地形のワールドサイズ（各軸最小 0.01）を変更し、高さを変更済みとしてマークする。 |
| `float alturaEn(float x,float z) const` | ローカル位置（`x`、`z`）でバイリニア補間した高さを返す。地形の外では最も近い縁の高さを取り、データがない場合は 0 を返す。 |
| `std::array<float,3> normalEn(float x,float z) const` | 高さの中心差分で計算した、(`x`, `z`) における表面の正規化された法線を返す。データがない場合は (0, 1, 0) を返す。 |
| `bool esHuecoEn(float x,float z) const` | ローカル位置 (`x`, `z`) が穴としてマークされたセルに入る場合は `true` を返す。 |
| `int capaDominanteEn(float x,float z) const` | ローカル位置（`x`、`z`）で splatmap の重みが最も大きいレイヤーのインデックスを返す。データまたは splatmap がない場合は -1 を返す。 |
| `int cantidadCapas() const` | ペイントレイヤーの数を返す。 |
| `const std::vector<CapaTerreno> & capas() const` | ペイントレイヤーのリストを返す。 |
| `const CapaTerreno & capa(int indice) const` | リストの範囲に制限した、指定インデックスのレイヤーを返す。 |
| `int agregarCapa(const CapaTerreno & capa)` | splatmap での重みを持たないレイヤーを末尾に追加し、色とテクスチャサイズを制限し、必要であれば splatmap のチャンネルを拡張する。そのインデックスを返し、すでに 256 レイヤーある場合は -1 を返す。 |
| `CapaTerreno capaNueva() const` | 空いている最初の名前 `"Capa N"` と、レイヤー数に応じてパレットから取った色を持つ新しいレイヤーを返す。 |
| `bool quitarCapa(int indice)` | そのインデックスのレイヤーを取り除く。後続のチャンネルをずらし、その重みを残りのレイヤーにすでに持っていた重みに比例して配分し（または最初のレイヤーに割り当て）、余ったチャンネルを減らす。インデックスが無効な場合や唯一のレイヤーである場合は `false` を返す。 |
| `void setCantidadCapas(int cantidad)` | 新しいレイヤーを追加するか末尾のレイヤーを削除して、レイヤー数を（1〜256 の範囲で）調整する。 |
| `void setCapaNombre(int indice,const std::string & nombre)` | 指定されたレイヤーの名前を変更し、レイヤーのリビジョンをインクリメントする。範囲外のインデックスは無視する。 |
| `void setCapaColor(int indice,float r,float g,float b)` | 指定されたレイヤーの色を各成分を [0, 1] に制限して変更し、レイヤーのリビジョンをインクリメントする。 |
| `void setCapaTextura(int indice,const std::string & ruta)` | 指定されたレイヤーのテクスチャのパスを変更し、レイヤーのリビジョンをインクリメントする。 |
| `void setCapaTamanoTextura(int indice,float tamano)` | レイヤーのテクスチャの各繰り返しのワールドサイズ（最小 0.01）を変更し、レイヤーのリビジョンをインクリメントする。有限でない値は無視する。 |
| `void setCapaNormal(int indice,const std::string & ruta)` | 指定されたレイヤーの法線マップのパスを変更し、レイヤーのリビジョンをインクリメントする。 |
| `void setCapaFuerzaNormal(int indice,float fuerza)` | レイヤーの法線マップの強度を [0, 2] に制限して変更し、レイヤーのリビジョンをインクリメントする。有限でない値は無視する。 |
| `void setCapaAntiTiling(int indice,bool activar)` | 指定されたレイヤーのタイリング防止サンプリングを有効または無効にし、レイヤーのリビジョンをインクリメントする。 |
| `EstadoCapasTerreno estadoCapas(bool conPintura) const` | レイヤーのキャプチャを返す。`conPintura` が真でデータがあれば、チャンネル数を含むスプラットマップのキャプチャも返す。 |
| `void restaurarCapas(const EstadoCapasTerreno & estado)` | キャプチャからレイヤーを復元し、splatmap が含まれていてサイズが一致する場合は splatmap 全体を置き換えてペイントを変更済みとしてマークする。その後チャンネルを調整し、レイヤーのリビジョンをインクリメントする。 |
| `float getDistanciaDetalle() const` | 地形の完全な詳細を描画する距離を返す（0 = 自動）。 |
| `void setDistanciaDetalle(float distancia)` | 完全な詳細を表示する距離を負でない値で設定する。有限でない値は無視する。 |
| `float getContrasteMezcla() const` | レイヤー間の高さによるブレンドのコントラストを返す（0 = 線形ブレンド）。 |
| `void setContrasteMezcla(float contraste)` | 高さによるブレンドのコントラストを [0, 8] に制限して設定する。有限でない値は無視する。 |
| `std::uint64_t revisionAlturas() const` | 高さマップの現在のリビジョンを返す。 |
| `std::uint64_t revisionPintura() const` | splatmap の現在のリビジョンを返す。 |
| `std::uint64_t revisionHuecos() const` | 穴マップの現在のリビジョンを返す。 |
| `std::uint64_t revisionCapas() const` | レイヤーリストの現在のリビジョンを返す。 |
| `void onLoaded(GameObject & dueno) override` | シーンへのオブジェクトの読み込みが完了した時点で、パスがありまだデータがない場合は `.ftern` からデータを読み込む。 |
| `void serializeComponent(std::ostream * file) override` | コンポーネントをバイナリでシリアライズする。未保存の変更がある場合は先に `.ftern` を書き込み、その後にヘッダー `FTE1`、バージョン、データの相対パス、詳細距離、ブレンドのコントラスト、および相対パス付きの各レイヤーを書き込む。 |
| `void deserializeComponent(std::istream * file) override` | バイナリからコンポーネントを読み込む。ヘッダーを検証し（一致しない場合はストリームを巻き戻す）、バージョン 1 から現在のバージョンまでを受け付けて欠けているフィールドをデフォルト値で補い、レイヤー数を調整して、パスを絶対パスに変換する。`.ftern` のデータは後で `onLoaded` で読み込まれる。 |
| `std::uint64_t & revision(MapaTerreno mapa)` | 指定されたマップのリビジョンカウンタへの変更可能な参照を返す。 |
| `std::uint64_t revision(MapaTerreno mapa) const` | 指定されたマップのリビジョンの値を返す。 |
| `void cambioCompleto(MapaTerreno mapa)` | マップを全体が変更されたものとしてマークする。リビジョンを増やし、それをベースとして設定し、変更記録を空にする。 |
| `void asignarDatos(std::unique_ptr<funshi::assets::DatosTerrenoAsset> datos,const std::string & ruta)` | 新しいデータとそのパスの所有権を取得し、エラーと未保存の変更のマークをクリアし、チャンネルをレイヤーに合わせ、3 つのマップを全体が変更されたものとしてマークする。 |
| `bool ajustarCanales()` | レイヤー数が必要とする場合は splatmap のチャンネルを拡張し、ペイントを変更済みとしてマークする。チャンネルを再配置した場合は `true` を返す。 |
| `void reacomodarCanales(int canales)` | スプラットマップをテクセルあたり `canales` チャンネル（4 の倍数、最小 4）に再編成し、既存の値をコピーして残りをゼロで埋める。 |
| `bool celdaEn(float x,float z,float & fx,float & fz) const` | ローカル位置（`x`、`z`）を、地形の範囲に制限した小数のセル座標に変換する。データがない場合、または寸法が正でない場合は `false` を返す。 |

#### `struct Terreno::RegistroCambios`

マップの領域ごとの最近の変更の記録。再構築の基準となるベースリビジョンと、リビジョンと領域のペアのキューを持つ。

### [`Objetos/Componentes/Terreno/TerrenoCapas.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Terreno/TerrenoCapas.cpp)

#### `struct (無名)::CapaPorDefecto`

地形の初期レイヤーのデフォルト値。名前、色、テクスチャのサイズを持つ。

### [`Objetos/Componentes/Terreno/TerrenoSerializacion.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Terreno/TerrenoSerializacion.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void escribirCadena(std::ostream * file,const std::string & texto)` | `texto` を、`uint32_t` の長さとそれに続くバイト列としてバイナリストリームに書き込む。 |
| `void leerCadena(std::istream * file,std::string & texto)` | 32 ビットの長さプレフィックス付きの文字列をストリームから読み込む。長さが 4096 を超える場合はスキップし、文字列を空のままにする。 |
| `void escribirFloat(std::ostream * file,float valor)` | `float` をバイナリでストリームに書き込む。 |
| `float leerFloat(std::istream * file,float porDefecto)` | ストリームからバイナリーの `float` を読み込む。読み込んだ値が有限でない場合は `porDefecto` を返す。 |
| `std::string relativa(const std::string & ruta)` | 絶対パスを assets のルートからの相対パスに変換する。空のパスはそのまま返す。 |
| `std::string absoluta(const std::string & ruta)` | 保存された相対パスを asset ルートを基準とした絶対パスに変換する。空のパスはそのまま返す。 |
