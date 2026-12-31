# API リファレンス — Inspeccion

[Español](Inspeccion.md) · [English](Inspeccion.en.md) · [Português](Inspeccion.pt.md) · [Русский](Inspeccion.ru.md) · [Deutsch](Inspeccion.de.md) · **日本語**

CLI とウィンドウなしのテストで使われる、グラフィカルインターフェースを持たないシーンの検査と編集の API。オブジェクト、コンポーネント、変数のビューを持つ契約 `IApiEscena`、シーンのレジストリとエディターのコマンドマネージャー上でのその実装（各変更を元に戻せるようにする）、各コンポーネント型の読み書き可能なプロパティのカタログ、および値とテキストの相互変換を定義する。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## [`Inspeccion/ApiEscena.h`](../../FunshiEngineGL/src/Inspeccion/ApiEscena.h)

### `struct MotorInspeccion::FiltroObjetos`

シーンのオブジェクトを一覧表示するための組み合わせ可能なフィルタ。コンポーネントの種類（正規名またはエイリアス）、完全一致のタグ、完全一致または部分一致の名前、完全一致の id、オブジェクトの種類、結果の上限（0 は無制限）を持つ。空のフィールドはフィルタリングしない。

### `struct MotorInspeccion::VistaObjeto`

シーンのオブジェクトの要約。id、名前、タグ、オブジェクトの種類、親の id（ルートでは 0）、グローバルとローカルの位置、コンポーネント数を持つ。

### `struct MotorInspeccion::VistaVariable`

API が公開するコンポーネントの変数。名前、値の型名、テキストとしての現在値を持つ。

### `struct MotorInspeccion::VistaComponente`

API が公開するオブジェクトのコンポーネント。正規の型、読みやすいラベル、値付きの変数のリストを持つ。

### `class MotorInspeccion::IApiEscena`

GUI なしでシーンを検査・変更するための公開インターフェース。オブジェクトの一覧表示と照会、コンポーネントと変数の読み取り、オブジェクトの作成、タグの変更、コンポーネントの追加と削除、テキストからの変数の設定、位置の照会、シーンの保存と読み込みを提供する。`InspeccionEscena` が実装する。変更を行うメソッドは、中途半端な変更を残さずに、`error` に理由を設定して `false` を返す。

| 関数 | 説明 |
|---|---|
| `virtual ~IApiEscena() = default` | デフォルトの仮想デストラクター。 |
| `virtual std::vector<VistaObjeto> listarObjetos(const FiltroObjetos & filtro) = 0` | 純粋仮想メソッド。`filtro` を満たすシーン内オブジェクトのビューを返す。 |
| `virtual std::optional<VistaObjeto> objetoPorId(int id) = 0` | 純粋仮想メソッド。指定した id のオブジェクトのビューを返す。存在しない場合は `std::nullopt` を返す。 |
| `virtual std::vector<VistaComponente> componentesDe(int idObjeto) = 0` | 純粋仮想メソッド。オブジェクトのコンポーネントをその変数と値とともに返す。id 0 ではシーンのプロパティを返し、オブジェクトが存在しない場合は空のリストを返す。 |
| `virtual std::vector<std::string> tiposDeComponente() = 0` | 純粋仮想メソッド。追加可能なコンポーネント型の正規名を返す。 |
| `virtual bool crearObjeto(const std::string & nombre,int idPadre,int & idCreado,std::string & error) = 0` | 純粋仮想メソッド。`idPadre`（ルートの場合は 0）の下に `nombre` を持つ単純なオブジェクトを作成し、その id を `idCreado` に格納する。 |
| `virtual bool establecerEtiqueta(int idObjeto,const std::string & etiqueta,std::string & error) = 0` | 純粋仮想メソッド。オブジェクトのタグを設定する。 |
| `virtual bool crearComponente(int idObjeto,const std::string & tipo,std::string & error) = 0` | 純粋仮想メソッド。コンポーネントカタログの前提条件に従って、指定した型のコンポーネントをオブジェクトに追加する。 |
| `virtual bool quitarComponente(int idObjeto,const std::string & tipo,std::string & error) = 0` | 純粋仮想メソッド。オブジェクトから指定した型のコンポーネントを取り除く。 |
| `virtual bool asignarVariable(int idObjeto,const std::string & tipoComponente,const std::string & variable,const std::string & valor,std::string & error) = 0` | 純粋仮想メソッド。テキストの値からコンポーネントの変数を書き込む。id が 0 の場合はシーンのプロパティを書き込む。 |
| `virtual bool posicionGlobal(int idObjeto,std::array<float,3> & xyz) = 0` | 純粋仮想メソッド。オブジェクトのグローバル位置を `xyz` に取得する。 |
| `virtual bool guardarEscena(const std::string & prefijo,std::string & error) = 0` | 純粋仮想メソッド。指定したパスのプレフィックスでシーンを保存する（インデックス `<prefijo>BBDDObjetos.txt` と、フォルダー `<prefijo>/` 内のバイナリー）。 |
| `virtual bool cargarEscena(const std::string & prefijo,std::string & error) = 0` | 純粋仮想メソッド。指定されたパスのプレフィックスで保存されたシーンを読み込む。 |
| `virtual int version() const = 0` | 純粋仮想メソッド。API の契約のバージョンを返す。 |

## [`Inspeccion/InspeccionEscena.h`](../../FunshiEngineGL/src/Inspeccion/InspeccionEscena.h)

### `class MotorInspeccion::InspeccionEscena`

注入された `SceneRegistry`、`EditorController`、`SceneSerializer` 上の `IApiEscena` の実装で、それらを作成も破棄もしない。変更はエディタのマネージャでコマンドとして実行され、GUI にもグラフィックススタックにも依存しない。

| 関数 | 説明 |
|---|---|
| `InspeccionEscena(SceneRegistry * escena,EditorController * editor,SceneSerializer * serializador=nullptr)` | シーン、エディタのコントローラ、シリアライザ（後者は任意）へのポインタを保存する。 |
| `~InspeccionEscena() override = default` | デフォルトのデストラクター。注入された依存関係は解放しない。 |
| `std::vector<VistaObjeto> listarObjetos(const FiltroObjetos & filtro) override` | ビューを更新したうえでシーン内のオブジェクトを走査し、id、タグ、名前、オブジェクトの種類、コンポーネントによるフィルターを満たすものを、指定した上限まで返す。シーンがない場合やコンポーネントの型が存在しない場合は空のリストを返す。 |
| `std::optional<VistaObjeto> objetoPorId(int id) override` | 指定した id のオブジェクトのビューを返す。存在しない場合は `std::nullopt` を返す。 |
| `std::vector<VistaComponente> componentesDe(int idObjeto) override` | オブジェクト（id 0 の場合はルートで、ルート専用としてマークされたもののみ）の各コンポーネントを、カタログのラベルと、`CatalogoPropiedades` に従ってテキストとして読み取った変数とともに返す。オブジェクトが存在しない場合やコンポーネントを持たない場合は空のリストを返す。 |
| `std::vector<std::string> tiposDeComponente() override` | `CatalogoComponentes` のすべてのディスクリプタの正規名を返す。 |
| `bool crearObjeto(const std::string & nombre,int idPadre,int & idCreado,std::string & error) override` | `GameObjectFactory` で単純なオブジェクトを作成し、`CrearObjetoComando` によって指定した親の下でシーンに追加する。id を `idCreado` に格納する。シーンやエディターがない場合、親が存在しない場合、または作成で有効な id が得られなかった場合は `false` を返す。 |
| `bool establecerEtiqueta(int idObjeto,const std::string & etiqueta,std::string & error) override` | `EstablecerTagComando` によってオブジェクトのタグを設定する。オブジェクトやエディターが存在しない場合は `false` を返す。 |
| `bool crearComponente(int idObjeto,const std::string & tipo,std::string & error) override` | 指定した型のコンポーネントを作成し、`AgregarComponenteComando` で追加する。オブジェクトや型が存在しない場合、コンポーネントがルート専用の場合、オブジェクトがすでにそのコンポーネントまたはコライダーを持つ場合、前提条件が満たされない場合、または作成に失敗した場合は `false` を返す。 |
| `bool quitarComponente(int idObjeto,const std::string & tipo,std::string & error) override` | `QuitarComponenteComando` で指定した型のコンポーネントを取り除く。オブジェクトまたは型が存在しない場合、オブジェクトがそのコンポーネントを持たない場合、またはコンポーネントがルート専用の場合は `false` を返す。 |
| `bool asignarVariable(int idObjeto,const std::string & tipoComponente,const std::string & variable,const std::string & valor,std::string & error) override` | カタログのプロパティでテキストを検証し、`AjustarVariableComando` で値を適用する。オブジェクト、コンポーネント、変数が存在しない場合、id が 0 でコンポーネントがシーンのものでない場合、テキストが無効な場合、またはコンポーネントが値を拒否した場合は `false` を返す。 |
| `bool posicionGlobal(int idObjeto,std::array<float,3> & xyz) override` | オブジェクトのグローバル変換の平行移動を `xyz` にコピーする。オブジェクトが存在しない場合やグローバル変換を持たない場合は `false` を返す。 |
| `bool guardarEscena(const std::string & prefijo,std::string & error) override` | フォルダー `prefijo` を作成し、シリアライザーでシーンを保存して、インデックスが書き込まれたことを確認する。シリアライザーがない場合、またはフォルダーの作成や保存に失敗した場合は `false` を返す。 |
| `bool cargarEscena(const std::string & prefijo,std::string & error) override` | シリアライザを使って `<prefijo>BBDDObjetos.txt` とフォルダ `prefijo` からシーンを読み込む。シリアライザがない場合、インデックスが存在しない場合、または読み込みに失敗した場合は `false` を返す。 |
| `int version() const override` | `versionApiEscena` を返す。 |
| `GameObject * objetoPorIdInterno(int id) const` | 指定した id のシーン内オブジェクトを返す。シーンがない場合や id が正でない場合は `nullptr` を返す。 |
| `GameObject * raizSiEsEscena(int id) const` | `id` が 0 でシーンがある場合はシーンのルートを、それ以外の場合は `nullptr` を返す。 |
| `VistaObjeto vistaDe(GameObject * objeto) const` | オブジェクトの `VistaObjeto` を構築する。内容は id、名前、タグ、オブジェクトの種類、親の id、ローカルとグローバルの位置、およびコンポーネント数である。 |
| `std::string canonicalizarTipo(const std::string & tipo) const` | `CatalogoComponentes` のエイリアスを解決して、コンポーネントの型の正規名を返す。型が存在しない場合は空文字列を返す。 |

## [`Inspeccion/InspeccionEscena.cpp`](../../FunshiEngineGL/src/Inspeccion/InspeccionEscena.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string minusculas(const std::string & texto)` | `std::tolower` で小文字に変換した `texto` のコピーを返す。 |
| `bool coincideNombre(const std::string & texto,const std::string & patron,bool parcial)` | 名前とパターンを大文字小文字を区別せずに比較する。完全一致、または `parcial` が真の場合はテキストがパターンを含むことを条件とする。 |

## [`Inspeccion/PropiedadesComponentes.h`](../../FunshiEngineGL/src/Inspeccion/PropiedadesComponentes.h)

### `struct MotorInspeccion::DefPropiedad`

API からアクセス可能なコンポーネントの変数。安定した名前、ラベル、`TipoValor`、列挙型で許容される値、コンポーネントの公開 getter と setter を通じてテキストへの読み取り・テキストの検証・書き込みを行う関数、任意の範囲、テキストとしてのデフォルト値を持つ。

### `class MotorInspeccion::CatalogoPropiedades`

各コンポーネントの種類が公開する変数のシングルトンカタログで、正規名でインデックスされる。`InspeccionEscena` と CLI が変数の読み書きのために参照するソースである。

| 関数 | 説明 |
|---|---|
| `static const CatalogoPropiedades & instancia()` | カタログの唯一のインスタンスを返す。初回使用時に構築される。 |
| `const std::vector<DefPropiedad> * de(const std::string & tipo) const` | 指定したコンポーネント型のプロパティを返す。その型が変数を公開していない場合は `nullptr` を返す。 |
| `const DefPropiedad * buscar(const std::string & tipo,const std::string & variable) const` | コンポーネントの型の中で、名前が `variable` に大文字小文字を区別せず一致するプロパティを探す。型または変数が存在しない場合は `nullptr` を返す。 |
| `const std::vector<std::string> & tipos() const` | 変数を公開するコンポーネント型をアルファベット順で返す。 |
| `CatalogoPropiedades()` | すべてのコンポーネントファミリー（シーン、物理、レンダー、インターフェース、エフェクト）のプロパティを登録し、型のリストをアルファベット順に並べる。 |
| `void registrar(const std::string & tipo,std::vector<DefPropiedad> propiedades)` | プロパティのリストをコンポーネント型に関連付ける。リストが空の場合は何も登録しない。 |
| `void registrarEscena()` | シーンコンポーネント `Transform`、`Light`、`CameraComponent`、`Color`、`Grid`、`Skybox`、`PropiedadesEscena` のプロパティを登録する。 |
| `void registrarFisica()` | `RigidBody` とコライダー（`EsfereCollider`、`CubeCollider`、`CapsuleCollider`、`MallaCollider`、`TilemapCollider`、`TerrenoCollider`）のプロパティを登録する。コライダーには共通の表示プロパティも含める。 |
| `void registrarRender()` | レンダーおよびアニメーションのコンポーネント `Material`、`SocketHueso`、`EmisorParticulas`、`Materiales`、`SpriteRenderer`、`Animador2D`、`Model`、`Tilemap`、`Terreno`、`AnimadorTransform`、`AnimadorEsqueletico` のプロパティを登録する。 |
| `void registrarInterfaz()` | `AudioSource`、`Musica`、`InterfaceComponent`、`Canvas`、`Script` のプロパティを登録する。 |
| `void registrarEfectos()` | プロジェクトの shader や固定モードなど、`EfectoPantalla` のスカラープロパティを登録する。 |

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `DefPropiedad conMinimo(DefPropiedad propiedad,float minimo)` | 許容される最小値を持つプロパティを返す。それより小さい値は検証時と書き込み時に拒否される。 |
| `DefPropiedad conRango(DefPropiedad propiedad,float minimo,float maximo)` | 許容範囲 `[minimo, maximo]` を持つプロパティを返す。範囲外の値や有限でない値は検証時と書き込み時に拒否される。 |
| `DefPropiedad conDefecto(DefPropiedad propiedad,std::string texto)` | `porDefecto` を `texto` にしたプロパティを返す。 |

## [`Inspeccion/PropiedadesComponentes.cpp`](../../FunshiEngineGL/src/Inspeccion/PropiedadesComponentes.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `DefPropiedad aplicarRango(DefPropiedad p)` | プロパティの `validar` と `escribir` を範囲チェックでラップする。テキストは定義された最小値と最大値の範囲内の有限な float でなければならず、そうでない場合、操作は `error` に理由を設定して失敗する。 |

## [`Inspeccion/PropiedadesComponentesDetalle.h`](../../FunshiEngineGL/src/Inspeccion/PropiedadesComponentesDetalle.h)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `template<typename T> DefPropiedad propiedadFlotante(std::string nombre,std::string etiqueta,std::function<float (T *)> getter,std::function<void (T *,float)> setter)` | getter と setter から、コンポーネント `T` の浮動小数点数プロパティを作成する。`textoFlotante` で読み取り、`leerFlotante` で検証して書き込む。 |
| `template<typename T> DefPropiedad propiedadFlotanteValidado(std::string nombre,std::string etiqueta,std::function<float (T *)> getter,std::function<bool (T *,float)> setter)` | setter が `bool` を返す浮動小数点数プロパティを作成する。コンポーネントが値を拒否した場合、`escribir` はメッセージ "el motor rechazo el valor" で失敗する。 |
| `template<typename T> DefPropiedad propiedadBooleana(std::string nombre,std::string etiqueta,std::function<bool (T *)> getter,std::function<void (T *,bool)> setter)` | `true`/`false` として読み書きされる（`1`/`0` も受け付ける）、コンポーネント `T` の真偽値プロパティを作成する。 |
| `template<typename T> DefPropiedad propiedadEntera(std::string nombre,std::string etiqueta,std::function<int (T *)> getter,std::function<void (T *,int)> setter)` | `textoEntero` で読み取り、`leerEntero` で検証して書き込む、コンポーネント `T` の整数プロパティを作成する。 |
| `template<typename T> DefPropiedad propiedadTexto(std::string nombre,std::string etiqueta,std::function<std::string (T *)> getter,std::function<void (T *,const std::string &)> setter)` | コンポーネント `T` のテキストプロパティを作成する。任意のテキストが有効で、そのまま setter に渡される。 |
| `template<typename T> DefPropiedad propiedadEnumeracion(std::string nombre,std::string etiqueta,std::vector<std::string> admitidos,std::function<int (T *)> getter,std::function<void (T *,int)> setter)` | `admitidos` 内の値の名前で読み書きされる列挙型プロパティを作成する。読み取った整数が範囲外の場合はその数値を表示し、許容されないテキストは有効な値のリストとともに失敗する。 |
| `template<typename T> DefPropiedad propiedadVec2(std::string nombre,std::string etiqueta,std::function<std::array<float,2> (T *)> getter,std::function<void (T *,float,float)> setter)` | 空白で区切られた 2 つの数値として読み取り、`leerVec2` で書き込む、コンポーネント `T` の `Vec2` プロパティを作成する。 |
| `template<typename T> DefPropiedad propiedadVec3(std::string nombre,std::string etiqueta,std::function<std::array<float,3> (T *)> getter,std::function<void (T *,float,float,float)> setter)` | 空白で区切られた 3 つの数値として読み取り、`leerVec3` で書き込む、コンポーネント `T` の `Vec3` プロパティを作成する。 |
| `template<typename T> DefPropiedad propiedadVec4(std::string nombre,std::string etiqueta,std::function<std::array<float,4> (T *)> getter,std::function<void (T *,float,float,float,float)> setter)` | 空白で区切られた 4 つの数値として読み取り、`leerVec4` で書き込む、コンポーネント `T` の `Vec4` プロパティを作成する。 |
| `std::vector<DefPropiedad> propiedadesCapasTerreno()` | `Terreno` のレイヤーのプロパティ `layerCount`、`blendContrast`、`layers` を返す。最後のものはレイヤーの完全なリストを JSON で持ち、書き込むとレイヤー数と各レイヤーのデータが調整される。 |

## [`Inspeccion/PropiedadesComponentesFisica.cpp`](../../FunshiEngineGL/src/Inspeccion/PropiedadesComponentesFisica.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `template<typename T> void agregarVisualesCollider(std::vector<DefPropiedad> & props)` | コライダー `T` の共通の視覚プロパティ（ローカルオフセット、シーン内での表示、カスタム色を使うかどうか、RGBA カラー）を `props` に追加する。 |

## [`Inspeccion/PropiedadesTerreno.cpp`](../../FunshiEngineGL/src/Inspeccion/PropiedadesTerreno.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `json capasAJson(const Terreno & t)` | 地形のペイントレイヤーを、各レイヤーの名前、色、テクスチャ、テクスチャサイズ、法線マップ、法線の強さ、タイリング防止を含む JSON 配列に変換する。 |
| `bool capasDesdeJson(const std::string & texto,const Terreno & t,std::vector<CapaTerreno> & capas,std::string & error)` | 1 から `Terreno::kCapasMax` 個のレイヤーの JSON 配列を解釈する。省略された各フィールドは、その位置にある既存のレイヤーまたは新しいレイヤーの値を取る。JSON が有効なリストでない場合、レイヤーがオブジェクトでない場合、または色が 3 つの数値を持たない場合は、`error` に理由を設定して `false` を返す。 |

## [`Inspeccion/TextoValor.h`](../../FunshiEngineGL/src/Inspeccion/TextoValor.h)

### `enum MotorInspeccion::TipoValor`

検査 API がテキストとして読み書きするデータ型：`Entero`、`Flotante`、`Booleano`、`Texto`、`Vec2`、`Vec3`、`Vec4`、`Enumeracion`。

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `const char * nombreDeTipoValor(TipoValor tipo)` | `TipoValor` の読みやすい名前を返す。認識できない場合は `"Desconocido"` を返す。 |
| `std::string textoEntero(int valor)` | 整数を 10 進数のテキストとして返す。 |
| `std::string textoFlotante(float valor)` | 同じ `float` として読み戻せる最短の表現（6〜9 桁の有効数字）を返す。有限でない値は `nan`、`inf`、または `-inf` と書く。 |
| `std::string textoBooleano(bool valor)` | `"true"` または `"false"` を返す。 |
| `std::string textoVec2(float x,float y)` | 2 つの浮動小数点数を空白で区切って返す。 |
| `std::string textoVec3(float x,float y,float z)` | 3 つの浮動小数点数を空白で区切って返す。 |
| `std::string textoVec4(float x,float y,float z,float w)` | 4 つの浮動小数点数を空白で区切って返す。 |
| `bool leerEntero(const std::string & texto,int & valor,std::string & error)` | トリムしたテキストを 10 進整数として解釈する。空の場合、余分な文字がある場合、または `int` の範囲を超える場合は、`valor` を変更せずに `false` を返し、理由を `error` に格納する。 |
| `bool leerFlotante(const std::string & texto,float & valor,std::string & error)` | トリムしたテキストを浮動小数点数として解釈する。空の場合、数値でない場合、または有限でない場合は、`valor` を変更せずに `false` を返し、理由を `error` に格納する。 |
| `bool leerBooleano(const std::string & texto,bool & valor,std::string & error)` | 大文字と小文字を区別せずに `true`/`1` または `false`/`0` を解釈する。それ以外のテキストでは `false` を返し、理由を `error` に格納する。 |
| `bool leerVec2(const std::string & texto,float & x,float & y,std::string & error)` | 空白、カンマ、またはセミコロンで区切られたちょうど 2 つの浮動小数点数を解釈する。個数またはいずれかの数値が無効な場合は `false` と理由を返す。 |
| `bool leerVec3(const std::string & texto,float & x,float & y,float & z,std::string & error)` | 空白、カンマ、またはセミコロンで区切られたちょうど 3 つの浮動小数点数を解釈する。個数またはいずれかの数値が無効な場合は `false` と理由を返す。 |
| `bool leerVec4(const std::string & texto,float & x,float & y,float & z,float & w,std::string & error)` | 空白、カンマ、またはセミコロンで区切られたちょうど 4 つの浮動小数点数を解釈する。個数またはいずれかの数値が無効な場合は `false` と理由を返す。 |

## [`Inspeccion/TextoValor.cpp`](../../FunshiEngineGL/src/Inspeccion/TextoValor.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string recortar(const std::string & texto)` | 先頭と末尾の空白文字を除いた `texto` を返す。 |
| `std::vector<std::string> separarNumeros(const std::string & texto)` | `texto` を空白、カンマ、セミコロンで区切られた部分に分割し、連続する区切り文字は破棄する。 |
