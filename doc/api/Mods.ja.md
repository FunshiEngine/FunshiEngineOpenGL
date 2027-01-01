# API リファレンス — Mods

[Español](Mods.md) · [English](Mods.en.md) · [Português](Mods.pt.md) · [Русский](Mods.ru.md) · [Deutsch](Mods.de.md) · **日本語**

エディターのネイティブ mod システム。エンジンと mod のバイナリ `.dll`/`.so` の間の POD API（関数ポインタのテーブル）を定義し、`.fmod` パッケージ（JSON マニフェストとセマンティックバージョニングを持つ ZIP）を検出して検証し、キャッシュに展開し、そのバイナリを動的にロードし、依存関係で並べ替え、そのライフサイクル、登録される GUI パネル、照会されるシーンデータを管理する。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## [`Mods/Api/ApiMod.h`](../../FunshiEngineGL/src/Mods/Api/ApiMod.h)

### `struct FunshiMods::ContextoMod`

エンジンが描画のたびに mod に渡す POD コンテキスト。エンジンの ImGui コンテキストへの不透明ポインタ（mod は `ImGui::SetCurrentContext` で有効化する必要がある）、利用可能な領域の幅と高さ、秒単位の時間デルタを持つ。

### `struct FunshiMods::ApiModComponente`

`GameObject` のコンポーネントの型名を 64 文字の固定バッファに持つ POD データ。

### `struct FunshiMods::ApiModGameObject`

照会時点における `GameObject` のデータの POD コピー。id、名前、タグ、グローバルな位置・スケール・回転（度単位の角度と軸）、コンポーネント数、コライダーを持つかどうかを持つ。mod がエンジンのオブジェクトへのポインタを受け取ることはない。

### `struct FunshiMods::ApiModServicios`

エンジンが mod に提供するサービスの POD テーブル。最初のフィールドが `version` で、他のフィールドは末尾に追加される。GUI パネルの登録、シーンのオブジェクトとコンポーネントの照会、プロジェクト名、エンジンの ImGui コンテキストを提供する。

### `struct FunshiMods::IMod`

mod が任意の関数ポインタのテーブルとして実装するインターフェース：`init`（サービスを受け取る）、`update`、`dibujar`、`shutdown`、`nombre`、`versionStr`。バイナリのエントリ関数 `funshi_mod_api` がこれをエンジンに渡す。

## [`Mods/Api/DatosEscenaMods.h`](../../FunshiEngineGL/src/Mods/Api/DatosEscenaMods.h)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void inyectarEscenaMods(GameScene * escena)` | エンジンのシーンを mod のデータソースに接続する。`nullptr` を渡すと切断する。 |
| `const FuenteDatosEscena * fuenteDatosEscenaMods()` | 注入されたシーンに対してオブジェクトとコンポーネントの問い合わせを実装する、静的な `FuenteDatosEscena` を返す。 |

## [`Mods/Api/DatosEscenaMods.cpp`](../../FunshiEngineGL/src/Mods/Api/DatosEscenaMods.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void copiarTexto(char * destino,size_t capacidad,const char * origen)` | `origen` を固定サイズのバッファ `destino` にコピーし、収まらない部分は切り捨て、null 終端を保証する。`origen` が null の場合は空文字列にする。 |
| `ListaDE<GameObject * > * listaObjetos()` | 注入されたシーンの `GameObject` リストを返す。シーンがない場合は `nullptr` を返す。 |
| `template<typename Lista,typename E> Position<E> * avanzar(Lista * lista,Position<E> * nodo)` | リスト内で `nodo` の次の位置を返す。`nodo` が最後の場合は `nullptr` を返す。 |
| `GameObject * objetoEnIndice(int indice)` | シーンのリストの位置 `indice` にある `GameObject` を返す。存在しない場合は `nullptr` を返す。 |
| `Component * componenteEnIndice(GameObject * objeto,int indice)` | オブジェクトの位置 `indice` にあるコンポーネントを返す。オブジェクトが null の場合やインデックスが存在しない場合は `nullptr` を返す。 |
| `bool objetoTieneCollider(GameObject * objeto)` | オブジェクトのいずれかのコンポーネントが `Collider` から派生している場合に `true` を返す。 |
| `int contarObjetos(void *)` | 注入されたシーンのオブジェクト数を返す。シーンがない場合は 0 を返す。コンテキストは無視する。 |
| `bool obtenerObjeto(void *,int indice,ApiModGameObject * salida)` | `indice` のオブジェクトの id、名前、タグ、グローバル変換、コンポーネント数、コライダーの有無を `salida` にコピーする。`salida` が null の場合やオブジェクトが存在しない場合は `false` を返す。 |
| `int contarComponentes(void *,int indice)` | `indice` のオブジェクトのコンポーネント数を返す。存在しない場合は 0 を返す。 |
| `bool obtenerComponente(void *,int indiceObjeto,int indiceComponente,ApiModComponente * salida)` | 指定したコンポーネントのデマングルした型名を `salida` に書き込む。`salida` が null の場合やいずれかのインデックスが存在しない場合は `false` を返す。 |

## [`Mods/Api/RegistroPanelesMods.h`](../../FunshiEngineGL/src/Mods/Api/RegistroPanelesMods.h)

### `struct FunshiMods::PanelMod`

mod が登録した GUI パネル。所有者の mod の id、パネルの id、表示タイトル、一意で永続的なウィンドウキー、描画コールバック、不透明なデータポインタ、開閉状態（登録時は開いている）を持つ。

### `class FunshiMods::RegistroPanelesMods`

mod が提供する GUI パネルとその状態の、ImGui に依存しないグローバルレジストリ。各登録を、エンジンが mod を呼び出す前に設定する「実行中の mod」に帰属させる。サービステーブルと GUI 層が参照する。

| 関数 | 説明 |
|---|---|
| `static RegistroPanelesMods & global()` | mod パネルレジストリの唯一のインスタンスを返す。 |
| `bool registrar(const std::string & modId,const std::string & id,const std::string & titulo,CallbackPanelMod dibujar,void * datos)` | mod `modId` のパネルをウィンドウキー `Mod:<modId>:<id>` で登録する。mod の id、id、タイトル、または callback が欠けている場合、あるいはその mod がすでにその id のパネルを持つ場合は `false` を返す。 |
| `bool registrarDelModEnEjecucion(const char * id,const char * titulo,CallbackPanelMod dibujar,void * datos)` | 実行中の mod に帰属するパネルを登録する。実行中の mod がない場合、`id` または `titulo` が null の場合、あるいは登録に失敗した場合は `false` を返す。 |
| `void quitarMod(const std::string & modId)` | 指定した mod のすべてのパネルを削除し、それが実行中の mod であった場合はクリアする。 |
| `void limpiar()` | すべてのパネルを削除し、実行中の mod をクリアする。 |
| `const std::vector<PanelMod> & paneles() const` | 登録されたパネルのリストを返す。 |
| `const PanelMod * buscarPorVentana(const std::string & nombreVentana) const` | そのウィンドウキーを持つパネルを返す。存在しない場合は `nullptr` を返す。 |
| `bool establecerEstado(const std::string & nombreVentana,bool abierta)` | そのウィンドウキーのパネルを開閉する。存在しない場合は `false` を返す。 |
| `void fijarModEnEjecucion(const std::string & modId)` | mod からエンジンへの呼び出しによって登録されるパネルの帰属先となる mod の id を設定する。 |
| `void limpiarModEnEjecucion()` | 実行中の mod がない状態にする。 |
| `const std::string & modEnEjecucion() const` | 実行中の mod の id を返す。ない場合は空文字列を返す。 |
| `static std::string nombreVentanaDe(const std::string & modId,const std::string & id)` | パネルのウィンドウキー `Mod:<modId>:<id>` を返す。mod とパネルごとに一意で、起動をまたいで安定している。 |
| `RegistroPanelesMods() = default` | プライベートなデフォルトコンストラクタ。レジストリは `global` によってのみ取得される。 |

## [`Mods/Api/ServiciosMods.h`](../../FunshiEngineGL/src/Mods/Api/ServiciosMods.h)

### `struct FunshiMods::FuenteDatosEscena`

サービステーブルがエンジンのクラスを知らずにシーンのオブジェクトとコンポーネントを照会できるよう、エンジンが注入する、不透明なコンテキストを伴う関数ポインタのテーブル。

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void inyectarDatosEscena(const FuenteDatosEscena * fuente)` | mod のサービスが使用するシーンデータソースを接続する。`nullptr` を渡すと切断する。 |
| `void fijarNombreProyecto(const char * nombre)` | mod に表示する開いているプロジェクトの名前を保存する。`nullptr` は空にする。 |
| `const char * nombreProyectoActual()` | mod 用に設定されたプロジェクト名を返す。 |
| `void fijarContextoImGui(void * contexto)` | mod に渡されるエンジンの ImGui コンテキストへの不透明なポインターを保存する。 |
| `void * contextoImGuiActual()` | mod 用に設定された ImGui コンテキストを返す。まだ設定されていない場合は `nullptr` を返す。 |
| `const ApiModServicios * tablaServicios()` | すべての mod に共通の静的テーブル `ApiModServicios` を、API のバージョンとサービス実装へのポインタとともに返す。 |

## [`Mods/Api/ServiciosMods.cpp`](../../FunshiEngineGL/src/Mods/Api/ServiciosMods.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool servicioRegistrarPanel(const char * id,const char * titulo,CallbackPanelMod dibujar,void * datos)` | サービス `registrarPanel` の実装。実行中の mod の名義でパネルを `RegistroPanelesMods` に登録する。 |
| `int servicioContarObjetos()` | サービス `contarObjetos` の実装。注入されたデータソースに委譲する。ソースがない場合は 0 を返す。 |
| `bool servicioObtenerObjeto(int indice,ApiModGameObject * salida)` | サービス `obtenerObjeto` の実装。`salida` をスケール 1 でゼロクリアしてデータソースに委譲する。ソースがない場合や `salida` が null の場合は `false` を返す。 |
| `int servicioContarComponentes(int indice)` | サービス `contarComponentes` の実装。注入されたデータソースに委譲する。ソースがない場合は 0 を返す。 |
| `bool servicioObtenerComponente(int indiceObjeto,int indiceComponente,ApiModComponente * salida)` | サービス `obtenerComponente` の実装。`salida` をゼロクリアしてデータソースに委譲する。ソースがない場合や `salida` が null の場合は `false` を返す。 |
| `const char * servicioNombreProyecto()` | サービス `nombreProyecto` の実装。設定されたプロジェクト名を返し、なければ空文字列を返す。 |
| `void * servicioContextoImGui()` | サービス `contextoImGui` の実装。設定された ImGui のコンテキストを返し、なければ `nullptr` を返す。 |

## [`Mods/Carga/CargadorMods.h`](../../FunshiEngineGL/src/Mods/Carga/CargadorMods.h)

### `struct ModCargado`

バイナリが読み込まれた mod。id、表示名とバージョン、`.fmod` パッケージのパス、展開先のキャッシュフォルダ、バイナリのパス、動的ライブラリのハンドル、その `IMod` へのポインタ、発生元のスコープを持つ。

### `class CargadorMods`

ネイティブ mod の静的ローダー。`GestorMods` が検証した各パッケージをキャッシュフォルダに展開し、`dlopen`/`LoadLibrary` でバイナリを読み込み、関数 `funshi_mod_api` で `IMod` を取得し、初期化し、フレームごとに更新し、読み込みと逆の順序でアンロードする。

| 関数 | 説明 |
|---|---|
| `static ResultadoCarga cargar(const GestorMods::Resultado & descubrimiento)` | エンジンのデフォルトのキャッシュフォルダ（`directorioCacheMods`）を使って、検出された有効な mod を読み込む。 |
| `static ResultadoCarga cargar(const GestorMods::Resultado & descubrimiento,const std::filesystem::path & directorioCache)` | 有効な各 mod について、パッケージをそのキャッシュフォルダに展開し（サイズ・日付・エントリポイントのスタンプが一致すれば再利用）、バイナリを読み込み、宣言された API のバージョンを確認し、実行中の mod としてサービステーブルを渡して `init` を呼び出し、`dibujar` を実装していれば独自のパネルを登録する。例外を送出せず、失敗は結果に蓄積される。 |
| `static void descargar(std::vector<ModCargado> & modsCargados)` | 読み込みと逆の順序ですべての mod をアンロードする。レジストリからそのパネルを取り除き、`shutdown` があれば呼び出し、バイナリを閉じて、リストを空にする。 |
| `static void descargarPorAmbito(std::vector<ModCargado> & modsCargados,AmbitoMod ambito)` | 指定したスコープの mod のみを逆順にアンロードし（パネル、`shutdown`、バイナリのクローズ）、それらをリストから取り除く。もう一方のスコープの mod は保持する。 |
| `static void actualizar(std::vector<ModCargado> & modsCargados,float deltaTime)` | `update(deltaTime)` を実装する各 mod について、呼び出しの間その mod を実行中の mod として設定してそれを呼び出す。 |
| `static void reportar(const ResultadoCarga & resultado,RegistroDiagnosticos & registro)` | ロードできなかった mod ごとにエラーイベントを記録し、ロードされた mod がある場合はその数を含む情報サマリーを記録する。 |
| `static void reportar(const ResultadoCarga & resultado)` | レジストリを受け取るオーバーロードと同じだが、診断のグローバルレジストリを使う。 |
| `static std::filesystem::path directorioCacheMods()` | mod のキャッシュフォルダ `<directorioBase>/cache/mods` を返す。 |
| `static std::string sanitizarId(const std::string & id)` | ASCII 文字、数字、ドット、ハイフン、アンダースコア以外の各文字を `_` に置き換えて、mod の id を安全なフォルダ名に変換する。空の id は `mod` を返す。 |
| `static std::filesystem::path carpetaCacheDelMod(const PaqueteMod & mod,const std::filesystem::path & directorioCache)` | mod のキャッシュフォルダ `<directorioCache>/<id saneado>` を返す。 |

### `struct CargadorMods::ResultadoCarga`

mod の読み込み結果。読み込み順で準備ができた `ModCargado` と、読み込めなかったものの `FalloMod`（それぞれ原因付き）を持つ。

## [`Mods/Carga/CargadorMods.cpp`](../../FunshiEngineGL/src/Mods/Carga/CargadorMods.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool existeArchivo(const std::filesystem::path & ruta)` | 例外を送出せずに、パスが通常ファイルである場合は `true` を返す。 |
| `bool estaDentro(const std::filesystem::path & hijo,const std::filesystem::path & padre)` | `hijo` が `padre` の内側にある場合、すなわちその相対パスが空でなく `..` の構成要素を含まない場合は `true` を返す。 |
| `std::filesystem::path localizarBinario(const std::filesystem::path & carpetaExtraida,const std::string & puntoEntrada)` | 展開済みフォルダー内で mod のバイナリーを探す。まず `puntoEntrada` で宣言されたパスを、存在しない場合は同じ名前で拡張子 `dll`、`so`、または `dylib` のものを探し、フォルダー内のパスのみを受け付ける。見つからない場合は空のパスを返す。 |
| `void dibujarPanelPropio(const FunshiMods::ContextoMod * contexto,void * datos)` | 不透明なデータとして受け取ったインターフェースの `IMod::dibujar` を、mod がそれを実装していれば呼び出すパネルのコールバック。 |

## [`Mods/Carga/GestorMods.h`](../../FunshiEngineGL/src/Mods/Carga/GestorMods.h)

### `enum AmbitoMod`

mod パッケージの発生元：`Motor`（エンジンのグローバルフォルダ）または `Proyecto`（開いているプロジェクトの `Mods` フォルダ）。

### `struct CarpetaMods`

検出処理が `.fmod` ファイルを探して再帰なしで走査するフォルダとそのスコープ。

### `struct PaqueteMod`

有効で読み込み可能な mod パッケージ。`.fmod` ファイルのパス、発生元のスコープ、解析済みのマニフェストを持つ。

### `struct FalloMod`

拒否された mod パッケージ。パッケージ名と読みやすい拒否の原因を持つ。

### `class GestorMods`

mod のコードを実行せずに行う、検出、検証、読み込み順の決定。各 `.fmod` のマニフェストを読み、重複した id、範囲外のエンジンバージョン、競合、不足または不十分な依存関係、循環を拒否し、読み込み可能な mod を決定的なトポロジカル順で返す。

| 関数 | 説明 |
|---|---|
| `static Resultado descubrir(const std::vector<CarpetaMods> & carpetas)` | フォルダを走査し（存在しないものは無視する）、各 `.fmod` のマニフェストを読み込んで検証し、一意な id、エンジンのバージョン範囲、競合、依存関係（拒否の伝播を含む）の規則を適用して、id を同順位の決定に使うトポロジカルソートを行い、循環に含まれる mod を拒否する。例外は送出しない。 |
| `static void reportar(const Resultado & resultado,RegistroDiagnosticos & registro)` | 拒否された mod ごとにエラーを記録し、見つかったエンジンの mod とプロジェクトの mod の数を含む情報サマリーを記録する。1 つもない場合は "mods encontrados: 0" を記録する（拒否があった場合は警告として）。 |
| `static void reportar(const Resultado & resultado)` | レジストリを受け取るオーバーロードと同じだが、診断のグローバルレジストリを使う。 |

### `struct GestorMods::Resultado`

検出の結果。読み込み順の有効な `PaqueteMod` と、原因付きの拒否された `FalloMod` を持つ。

## [`Mods/Carga/GestorMods.cpp`](../../FunshiEngineGL/src/Mods/Carga/GestorMods.cpp)

### `struct (無名)::Candidato`

`GestorMods::descubrir` 内で検証中の mod パッケージ。`PaqueteMod`、拒否の原因、拒否時に `false` になる `vivo` マークを持つ。

### `struct GestorMods::descubrir::Encontrado`

見つかった `.fmod` ファイルのパスと、その取得元フォルダのスコープを持つ `GestorMods::descubrir` のローカル構造体。

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool extensionEsFmod(const std::filesystem::path & ruta)` | 大文字小文字を区別せずに、パスの拡張子が `.fmod` の場合は `true` を返す。 |
| `bool versionDelMotor(ModVersion & salida)` | コンパイルされたエンジンのバージョン（`FUNSHI_VERSION_STR`）を `salida` に解析する。`X.Y.Z` 形式でない場合は `false` を返す。 |

## [`Mods/Formato/LectorZip.h`](../../FunshiEngineGL/src/Mods/Formato/LectorZip.h)

### `class LectorZip`

mod パッケージ `.fmod`（ZIP）への読み取り専用の静的アクセス。エントリをメモリに読み込むか、パッケージ全体をフォルダに展開する。絶対パス、`..` を含むパス、展開先の外に解決されるパスを持つパッケージは丸ごと拒否する。例外を送出しない。

| 関数 | 説明 |
|---|---|
| `static bool leerEntrada(const std::string & rutaZip,const std::string & nombreEntrada,std::string & contenido,std::string & error)` | ZIP のエントリー `nombreEntrada` を `contenido` に読み込む。ファイルが読み取り可能な ZIP でない場合、エントリーが存在しない場合、または展開できない場合は `false` を返し、`error` を設定する。 |
| `static bool extraerTodo(const std::string & rutaZip,const std::string & directorioDestino,std::string & error)` | まずすべての入力パスを検証し、次に `directorioDestino` の下に（それを作成して）ZIP を展開する。解決された各出力先がフォルダ内に収まることを確認する。名前のないエントリや安全でないエントリがある場合（何も書き込まない）、または作成や展開に失敗した場合は、`error` を設定して `false` を返す。 |
| `static bool esRutaSegura(const std::string & nombreEntrada)` | 入力名が、先頭の区切り文字、`:`、`..` の構成要素を含まない、空でない相対パスである場合は `true` を返す。 |

## [`Mods/Formato/LectorZip.cpp`](../../FunshiEngineGL/src/Mods/Formato/LectorZip.cpp)

### `class (無名)::LectorZipRAII`

スコープを抜けるときに `mz_zip_reader_end` で miniz の ZIP リーダーを閉じる、コピー不可の RAII ガード。

| 関数 | 説明 |
|---|---|
| `~LectorZipRAII()` | 関連付けられた ZIP リーダーを `mz_zip_reader_end` で閉じる。 |
| `LectorZipRAII(const LectorZipRAII &) = delete` | 削除されたコピーコンストラクタ。`LectorZipRAII` はコピーできない。 |
| `LectorZipRAII & operator =(const LectorZipRAII &) = delete` | 削除されたコピー代入演算子。`LectorZipRAII` はコピーできない。 |

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string nombreEntrada(mz_zip_archive & zip,mz_uint indice)` | ZIP のエントリー `indice` の名前を格納されたまま（区切り文字は `/`）返す。取得できない場合は空文字列を返す。 |
| `std::vector<std::string> componentes(const std::string & ruta)` | 入力パスを `/` と `\` を区切り文字としてその構成要素に分割する。空の構成要素も含める。 |

## [`Mods/Formato/ManifiestoMod.h`](../../FunshiEngineGL/src/Mods/Formato/ManifiestoMod.h)

### `struct DependenciaMod`

ある mod が別の mod に対して宣言する依存関係。mod の id、最小 semver バージョン（要件がない場合は空）、必須かどうか、相対的な読み込み順を持つ。

### `enum DependenciaMod::Orden`

依存関係に対する相対的な読み込み順：`Ninguno`、`Antes`（依存先が先に読み込まれる）または `Despues`（mod が先に読み込まれる）。

### `struct ManifiestoMod`

`.fmod` パッケージのルートに含まれる `ManifiestoMod.json` の内容。スキーマバージョン、id `Autor.Nombre`、名前、説明、作者、semver バージョン、ライセンス、アイコン、種類、エンジンのバージョン範囲、バイナリのエントリポイント、依存関係、競合を持つ。解析時に例外を送出せずにスキーマを検証する。

| 関数 | 説明 |
|---|---|
| `static bool parsear(const std::string & json,ManifiestoMod & salida,std::string & error)` | マニフェストの JSON をパースして検証する。`esquemaVersion` が現在の値に等しいこと、必須フィールド `id`、`nombre`、`version`、`tipo`（`nativo` のみ）、`puntoEntrada` を要求し、任意フィールド、範囲 `versionMotor`、依存関係、競合を検証する。`true` を返して `salida` を埋めるか、`false` を返して `error` を設定する。 |
| `static bool leerDeArchivo(const std::string & ruta,ManifiestoMod & salida,std::string & error)` | ファイルを読み込み、`parsear` でパースする。開けない場合やマニフェストが無効な場合は `false` を返し、`error` を設定する。 |

## [`Mods/Formato/ManifiestoMod.cpp`](../../FunshiEngineGL/src/Mods/Formato/ManifiestoMod.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool leerCadenaObligatoria(const Json & objeto,const char * clave,std::string & destino,std::string & error)` | JSON オブジェクトのフィールド `clave` を空でない文字列として `destino` に読み込む。フィールドがない場合、文字列でない場合、または空の場合は `false` を返し、メッセージを `error` に格納する。 |
| `bool leerCadenaOpcional(const Json & objeto,const char * clave,std::string & destino,std::string & error)` | フィールド `clave` が存在する場合は `destino` にコピーする（空も許容する）。文字列でない場合は `false` を返し、`error` を設定する。フィールドがない場合は `true` を返す。 |
| `bool idConFormatoValido(const std::string & id)` | id が `Autor.Nombre` 形式、すなわち両側が空でない単一のドットを持つ場合に `true` を返す。 |
| `bool parsearOrden(const std::string & texto,DependenciaMod::Orden & salida,std::string & error)` | `ninguno`、`antes`、`despues` を `DependenciaMod::Orden` の値に変換する。それ以外のテキストでは `false` を返し、`error` を設定する。 |
| `bool parsearDependencia(const Json & objeto,std::size_t indice,DependenciaMod & salida,std::string & error)` | マニフェストの依存関係を変換して検証する。`Autor.Nombre` 形式の `id` は必須で、`versionMin`（semver）、`requerida`（真偽値）、`orden` は任意である。失敗したインデックスとフィールドを示す `error` とともに `false` を返す。 |

## [`Mods/Formato/ModVersion.h`](../../FunshiEngineGL/src/Mods/Formato/ModVersion.h)

### `class ModVersion`

プレリリースやメタデータを持たない、3 つの数値セグメント `X.Y.Z` からなる最小の semver バージョン。`parsear` のみが有効にする `valida` マークを持つ。mod とエンジンのバージョンの比較に使用される。

| 関数 | 説明 |
|---|---|
| `static bool parsear(const std::string & texto,ModVersion & salida)` | ちょうど 3 つの数値セグメントを持つテキスト `X.Y.Z` をパースし、`salida` で有効としてマークする。形式が一致しない場合は `salida` を変更せずに `false` を返す。 |
| `int comparar(const ModVersion & otra) const` | 最上位から最下位へセグメントごとに比較する。このバージョンが小さければ -1、等しければ 0、大きければ 1 を返す。 |
| `bool satisfaceMinimo(const ModVersion & minimo) const` | このバージョンが `minimo` 以上であれば `true` を返す。いずれかが無効な場合は `false` を返す。 |
| `std::string aTexto() const` | `X.Y.Z` 形式のバージョンを返す。 |

### `class RangoVersion`

包含的な下限と任意の排他的な上限を持つバージョン範囲。`>=X.Y.Z` または `>=X.Y.Z <X.Y.Z` と記述される。

| 関数 | 説明 |
|---|---|
| `static bool parsear(const std::string & texto,RangoVersion & salida)` | 空白で区切られた 1 つまたは 2 つのトークン（`>=X.Y.Z` と、任意で `<X.Y.Z`）からなる範囲をパースする。形式に従わない場合は `salida` を変更せずに `false` を返す。 |
| `bool contiene(const ModVersion & version) const` | バージョンが最小値以上で、最大値がある場合はそれより厳密に小さい場合に `true` を返す。範囲またはバージョンが無効な場合は `false` を返す。 |
| `std::string aTexto() const` | 範囲の正規表現を返す。`>=X.Y.Z` に、最大値がある場合は ` <X.Y.Z` が続く。 |

## [`Mods/Formato/ModVersion.cpp`](../../FunshiEngineGL/src/Mods/Formato/ModVersion.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool parsearSegmento(const std::string & texto,int & salida)` | バージョンの符号なし 10 進セグメントをパースする。空の場合、数字以外を含む場合、または `int` の最大値を超える場合は `false` を返す。 |
| `std::vector<std::string> separarPorEspacios(const std::string & texto)` | テキストを 1 つ以上の空白で分割し、空でないトークンを順に返す。 |
| `bool quitarPrefijo(const std::string & token,const std::string & prefijo,std::string & resto)` | トークンが `prefijo` で始まりその後に続きがある場合、残りを `resto` に書き込んで `true` を返す。そうでない場合は `false` を返す。 |
