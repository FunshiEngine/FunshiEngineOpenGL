# API リファレンス — Behaviour

[Español](Behaviour.md) · [English](Behaviour.en.md) · [Português](Behaviour.pt.md) · [Русский](Behaviour.ru.md) · [Deutsch](Behaviour.de.md) · **日本語**

エンジンのスクリプトシステム。インターフェース `IScriptBehaviour` と、C++、Rust、Java、Kotlin のスクリプトがエンジンにリンクせずにオブジェクトとサービスを操作するための C の関数テーブル（`ApiScriptGameObject` と `ScriptServices`）を定義する。`ScriptRuntime` は各言語のバックエンドを選び、ビヘイビアのコンパイル、ロード、ライフサイクルのディスパッチを行う。このフォルダには、イベントバスとシーン通知、永続的なセーブデータ、ネットワーク、シーン、セーブデータのラッパー、およびプリコンパイル済みスクリプトのマニフェストも含まれる。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## `Behaviour/` 直下のファイル

### [`Behaviour/AvisosEscenaScript.h`](../../FunshiEngineGL/src/Behaviour/AvisosEscenaScript.h)

#### `class AvisosEscenaScript`

スクリプト向けのシーン変更通知のリスナーレジストリ。`CargarEscena` は新しいシーンが開かれ、そのスクリプトが `onStart` を経た時点で発行され、`DescargarEscena` は離れるシーンのスクリプトに対して `onStop` の前に発行される。各リスナーはそれを登録したスクリプトに属し、メインスレッドからのみ使用される。`global()` でアクセスできるグローバルインスタンスがある。

| 関数 | 説明 |
|---|---|
| `int suscribir(Dueno dueno,Aviso aviso,Oyente oyente,Funcion liberar={})` | 指定された `aviso` のリスナーを `dueno` に関連付けて登録する。オプションの関数 `liberar` は、リスナーが削除されたときに 1 回呼び出される。0 より大きい id を返し、リスナーが空の場合は 0 を返す（その場合は即座に `liberar` を呼び出す）。 |
| `bool desuscribir(int id)` | 指定した id の購読を取り除いて解放する（その `liberar` を呼び出すか、リスナーが実行中であれば遅延させる）。id が存在しない場合は `false` を返す。 |
| `void quitarDe(Dueno dueno)` | 指定した `dueno` のすべてのサブスクリプションを取り除いて解放する。`nullptr` の場合はすべて取り除く。 |
| `std::size_t oyentes(Dueno dueno=nullptr) const` | 指定した `dueno` のサブスクリプション数を返す。`dueno` が `nullptr` の場合は総数を返す。 |
| `void emitir(const Datos & datos)` | リストのコピーに対して、`datos` の通知を購読しているアクティブな各リスナーを呼び出し、その所有者を `TareasScript` の現在の所有者としてマークする。リスナーの例外を捕捉して `std::cerr` に記録し、自身の呼び出し中に取り除かれたものは終了時に解放する。 |
| `static AvisosEscenaScript & global()` | プロセス内で唯一の `AvisosEscenaScript` インスタンスを返す。最初の呼び出し時に作成される。 |
| `void soltar(const std::shared_ptr<Suscripcion> & s)` | 購読を非アクティブとしてマークし、呼び出しが進行中でなければリスナーを削除してその `liberar` を呼び出す。リスナーが実行中の場合、解放はその終了時に行われる。すでに非アクティブであれば何もしない。 |

#### `enum AvisosEscenaScript::Aviso`

リスナーが購読するシーン通知の種類：`CargarEscena`（1）または `DescargarEscena`（2）。

#### `struct AvisosEscenaScript::Datos`

シーンリスナーが受け取るデータ。発行された `aviso`、開かれたシーンまたは離れるシーンである `escena`、および `otra`（`CargarEscena` では前のシーン、`DescargarEscena` では次のシーン）を持つ。

#### `struct AvisosEscenaScript::Suscripcion`

購読の内部状態。id、所有者、通知、リスナー、解放関数、`activa` フラグ、実行中の呼び出しの `enUso` カウンタを持ち、このカウンタはリスナーの実行中に解放を遅延するのに使用される。

### [`Behaviour/ComportamientoCargado.h`](../../FunshiEngineGL/src/Behaviour/ComportamientoCargado.h)

#### `struct ComportamientoCargado`

バックエンドがコンパイルまたは読み込んだスクリプトビヘイビア。ソースのパス、言語（`cpp` または `java`）、成果物、意味を各バックエンドが定義する不透明ポインタ `manejador`、`instancia`、`datos`、フィールドのリフレクション、ホットリロード用のソースのタイムスタンプ、実行時の失敗状態を保持する。

| 関数 | 説明 |
|---|---|
| `bool valido() const` | ビヘイビアがロードされ、null でないインスタンスを持つ場合は `true` を返す。 |

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline void inyectarCampos(const ComportamientoCargado & c,const std::vector<ReflejoScripts::ValorCampo> & valores)` | 反映された各フィールドを同名の値と対応付けて、シリアライズされたフィールドの値をビヘイビアのインスタンスに書き込む。値のないフィールドにはデフォルト値が設定される。ビヘイビアが有効でない場合は何もしない。 |
| `inline std::vector<ReflejoScripts::ValorCampo> extraerCampos(const ComportamientoCargado & c)` | リフレクションされた各フィールドの現在値をインスタンスから読み取り、リフレクションの順序で返す。振る舞いが無効な場合は空のベクターを返す。 |

### [`Behaviour/DatosPartida.h`](../../FunshiEngineGL/src/Behaviour/DatosPartida.h)

#### `class DatosPartida`

スクリプト向けのゲームデータストア。数値・テキスト・論理値・JSON 型のキー／値ペアを保持し、シーンの変更やスクリプトの再読み込みをまたいで維持される。サイズ制限、JSON ファイルへのアトミックな保存と読み込み、完全一致キーまたはプレフィックスによる変更の購読を備える。`global()` インスタンスを介してメインスレッドから使用される。

| 関数 | 説明 |
|---|---|
| `bool fijarNumero(const std::string & clave,double valor)` | 数値をキーに保存し、リスナーに変更を通知する。キーが無効な場合やキーの最大数に達した場合は `false` を返す。 |
| `bool fijarTexto(const std::string & clave,const std::string & valor)` | テキストをキーに保存し、変更を通知する。テキストが `kMaxTexto` を超える場合、キーが無効な場合、またはキーの最大数に達した場合は `false` を返す。 |
| `bool fijarLogico(const std::string & clave,bool valor)` | 論理値をキーに保存し、変更を通知する。キーが無効な場合やキーの最大数に達した場合は `false` を返す。 |
| `bool fijarJson(const std::string & clave,const std::string & valorJson)` | `valorJson` を解釈し、得られた値をキーに保存する。テキストが `kMaxTexto` を超える場合、有効な JSON でない場合、キーが無効な場合、またはキーの最大数に達した場合は `false` を返す。 |
| `Tipo tipo(const std::string & clave) const` | キーに保存された値の型を返す。キーが存在しない場合は `Tipo::Ninguno` を返す。 |
| `bool existe(const std::string & clave) const` | キーが保存されている場合は `true` を返す。 |
| `double numero(const std::string & clave,double porDefecto=0.0) const` | キーに保存された数値を返す。キーが存在しない場合や値が数値でない場合は `porDefecto` を返す。 |
| `std::string texto(const std::string & clave,const std::string & porDefecto={}) const` | キーに保存されたテキストを返す。キーが存在しない場合や値がテキストでない場合は `porDefecto` を返す。 |
| `bool logico(const std::string & clave,bool porDefecto=false) const` | キーに保存された論理値を返す。キーが存在しない場合や値が論理値でない場合は `porDefecto` を返す。 |
| `std::string json(const std::string & clave) const` | キーの値を、型にかかわらずコンパクトな JSON にシリアライズして返す。キーが存在しない場合は空文字列を返す。 |
| `bool borrar(const std::string & clave)` | キーを削除し、変更を通知する。キーが存在しなかった場合は `false` を返す。 |
| `void limpiar()` | リスナーに通知せずにすべてのキーを削除する。 |
| `std::size_t cantidad() const` | 保存されたキーの数を返す。 |
| `std::vector<std::string> claves() const` | 保存されているすべてのキーをアルファベット順で返す。 |
| `std::string serializarJson() const` | すべてのデータをインデント付きの JSON オブジェクトとして返す。 |
| `std::string serializarJsonPorPrefijo(const std::string & prefijo) const` | `prefijo` で始まるキーのみをインデント付きの JSON オブジェクトとして返す。プレフィックスが空の場合はすべてを返す。 |
| `static bool escribirTextoAtomico(const std::string & ruta,const std::string & texto,std::string * error=nullptr)` | 必要なディレクトリを作成して `ruta` の隣の `.tmp` ファイルに `texto` を書き込み、出力先の上に名前変更する（名前変更に失敗した場合は先に出力先を削除する）。パスが空の場合、または書き込みや置き換えに失敗した場合は `false` を返し、`error` を設定する。 |
| `bool guardar(const std::string & ruta,std::string * error=nullptr) const` | すべてのデータを JSON オブジェクトとして `ruta` にアトミックに書き込む。パスが空であるか書き込みに失敗した場合は `false` を返し、`error` を設定する。 |
| `bool cargar(const std::string & ruta,std::string * error=nullptr)` | すべてのデータを `ruta` の JSON ファイルのデータで置き換える。`cargar(ruta, false, error)` と等価である。失敗した場合は何も変更せず `false` を返す。 |
| `bool cargar(const std::string & ruta,bool mezclar,std::string * error=nullptr)` | `ruta` のファイルから JSON オブジェクトを読み込んでデータを置き換えるか、`mezclar` の場合はファイルに含まれないキーを保持して結合する。その後、変更された各キーを通知する。ファイルが存在しない場合、`kMaxArchivo` を超える場合、有効なオブジェクトでない場合、無効なキーを持つ場合、または `kMaxClaves` を超える場合は、何も変更せずに `false` を返す。 |
| `std::uint64_t suscribirCambio(const void * dueno,const std::string & patron,bool esPrefijo,CallbackCambio cb,std::function<void ()> liberar={})` | キー `patron`、または `esPrefijo` の場合はそれで始まる任意のキーが変わったときに呼び出される callback を `dueno` に関連付けて登録する。`liberar` は削除時に 1 回呼び出される。購読の id を返し、callback が空の場合やパターンが無効な場合は 0 を返す（その場合は `liberar` を呼び出す）。 |
| `bool desuscribirCambio(std::uint64_t id)` | その id の購読を無効にして解放するか、コールバックが実行中であれば解放を遅延させる。id が 0 の場合やアクティブな購読に対応しない場合は `false` を返す。 |
| `void quitarOyentesDe(const void * dueno)` | `dueno`（`nullptr` の場合はすべて）のサブスクリプションを無効にして解放する。実行中のものは、その呼び出しが終わった時点で解放される。 |
| `static DatosPartida & global()` | プロセス内で唯一の `DatosPartida` インスタンスを返す。最初の呼び出し時に作成される。 |
| `bool fijar(const std::string & clave,nlohmann::json valor)` | JSON 値をキーに保存し、既存の値と異なる場合にのみ変更を通知する。キーが空の場合や `kMaxClave` を超える場合、または新しいキーですでに `kMaxClaves` 個のキーがある場合は `false` を返す。 |
| `void notificarCambio(const std::string & clave)` | リストのコピーに対して、パターンがキーと一致する（完全一致またはプレフィックス一致）アクティブなコールバックを呼び出し、その例外を捕捉して記録する。再入は 16 階層に制限し、最も外側の階層に戻った時点で非アクティブなサブスクリプションを削除する。 |
| `static bool claveValida(const std::string & clave)` | キーが空でなく、長さが最大 `kMaxClave` 文字の場合は `true` を返す。 |
| `static Tipo tipoDe(const nlohmann::json & valor)` | JSON 値に対応する `Tipo` を返す。`Numero`、`Texto`、`Logico`、それ以外はすべて `Json` である。 |

#### `enum DatosPartida::Tipo`

キーに保存された値の型：`Ninguno`（存在しない）、`Numero`、`Texto`、`Logico` または `Json`。

#### `struct DatosPartida::SuscripcionCambio`

変更の購読の内部状態。id、所有者、パターン、プレフィックスかどうか、コールバック、解放関数、遅延解放を制御する `activa`・`enUso`・`liberada` フラグを持つ。

| 関数 | 説明 |
|---|---|
| `void liberarSeguro()` | サブスクリプションを一度だけ解放する。コールバックを消去し、関数 `liberar` があればそれを呼び出す。 |

### [`Behaviour/DatosPartida.cpp`](../../FunshiEngineGL/src/Behaviour/DatosPartida.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void fallo(std::string * error,const std::string & motivo)` | `error` が null でなければ失敗の理由をそこにコピーし、プレフィックス `[partida]` を付けて `std::cerr` に書き込む。 |

### [`Behaviour/EscenaScript.h`](../../FunshiEngineGL/src/Behaviour/EscenaScript.h)

#### `class MotorScript::Escenas`

`ScriptServices` のシーンサービスに対するスクリプト向け C++ ラッパー（バージョン 18 以上が必要。一部の操作は 22、23、26 または 27 を要求する）。シーンの変更と再読み込みの要求、シーン間でのオブジェクトの移動または維持、現在のシーンの照会、読み込み・破棄通知の購読ができる。`IScriptBehaviour::escenas()` から取得する。

| 関数 | 説明 |
|---|---|
| `explicit Escenas(const ScriptServices * s)` | サービステーブル上にラッパーを構築する。テーブルが null またはバージョンが 18 未満の場合は `nullptr` を保存し、すべての操作は効果を持たない。 |
| `bool cargar(const std::string & nombre) const` | フレームの終わりに、名前（大文字小文字を区別しない）または id で指定したシーンへ移るよう要求する。存在しない場合、このフレームですでに別の変更が要求されている場合、またはサービスがない場合は `false` を返す。 |
| `bool cargar(const std::string & nombre,void * objeto) const` | インスタンス `objeto`（とその子）を持ち越し対象としてマークし、指定されたシーンへの変更を要求する。オブジェクトが null の場合、マークできなかった場合、または変更が受け付けられなかった場合は `false` を返す。 |
| `bool cargarIndice(int indice) const` | フレーム終了時に、指定したインデックスのシーンへ切り替えるよう要求する（サービス v22 が必要）。受け付けられなかった場合は `false` を返す。 |
| `bool cargarIndice(int indice,void * objeto) const` | インスタンス `objeto` を持ち越し対象としてマークし、指定したインデックスのシーンへ切り替えるよう要求する。オブジェクトが null の場合、マークできなかった場合、または切り替えが受け付けられなかった場合は `false` を返す。 |
| `bool llevar(void * objeto) const` | 次のシーン変更時に移動させるため、インスタンスとその子をマークする（v23 のサービスが必要）。オブジェクトが null の場合や操作が利用できない場合は `false` を返す。 |
| `bool mantenerEntreEscenas(void * objeto,bool mantener=true) const` | すべてのシーン変更を通じて存続するよう、インスタンスをマークまたはマーク解除する（v23 のサービスが必要）。オブジェクトが null の場合や操作が利用できない場合は `false` を返す。 |
| `bool mantenerUnico(void * objeto,const std::string & clave,bool reemplazarCopiasPorNombre=false) const` | 一意のキーでインスタンスを永続としてマークする。同じキーを持つ別の生存インスタンスがすでにある場合、重複したものは非アクティブにされて破棄され、`false` を返す。`reemplazarCopiasPorNombre`（v27 が必要）を指定すると、遷移先のシーンにある同名のコピーも破棄する。v27 がない場合、このオプションを指定すると `false` を返す。 |
| `bool esPersistente(const void * objeto) const` | インスタンスがシーン間で永続するようマークされている場合は `true` を返す（サービス v23 が必要）。 |
| `bool recargar() const` | 開いているシーンを最初からやり直すよう要求する（v22 のサービスが必要）。受け付けられなかった場合は `false` を返す。 |
| `std::string actual() const` | 開いているシーンの名前を返す。サービスがない場合は空文字列を返す。 |
| `std::string actualId() const` | 開いているシーンの id を返す。v22 のサービスがない場合は空文字列を返す。 |
| `int actualIndice() const` | 開いているシーンのインデックスを返す。v22 のサービスがない場合は -1 を返す。 |
| `int cantidad() const` | プロジェクトのシーン数を返す。サービスがない場合は 0 を返す。 |
| `std::string nombre(int indice) const` | 指定したインデックスのシーンの名前を返す。存在しない場合やサービスがない場合は空文字列を返す。 |
| `bool existe(const std::string & nombre) const` | その名前または id のシーンが存在する場合は `true` を返す（サービス v22 が必要）。 |
| `int alCargarEscena(std::function<void (const std::string & escena,const std::string & anterior)> f) const` | 新しいシーンが開かれ、そのスクリプトが `onStart` を経た時点で、開いたシーンと前のシーンを受け取る関数を登録する（Play に入る際は `anterior` は空で届く）。`quitarOyente` 用の id を返し、登録できなかった場合は 0 を返す。 |
| `int alDescargarEscena(std::function<void (const std::string & escena,const std::string & siguiente)> f) const` | シーンの変更時に `onStop` の前に呼び出される、離れるシーンと次のシーンを受け取る関数を登録する。`quitarOyente` 用の id を返し、登録できなかった場合は 0 を返す。 |
| `bool quitarOyente(int id) const` | その id のシーンリスナーを取り除く（v22 のサービスが必要）。存在しなかった場合は `false` を返す。 |
| `bool v22() const` | バージョン 22 以上のサービスがある場合は `true` を返す。 |
| `bool v23() const` | バージョン 23 以上のサービスがある場合は `true` を返す。 |
| `bool v26() const` | バージョン 26 以上のサービスがある場合は `true` を返す。 |
| `bool v27() const` | バージョン 27 以上のサービスがある場合は `true` を返す。 |
| `static std::string texto(const char * t)` | C 文字列を `std::string` に変換する。ポインタが null の場合は空文字列を返す。 |
| `int suscribir(int aviso,std::function<void (const std::string &,const std::string &)> f) const` | ヒープに `Oyente` を作成し、その解放を引き受ける `escenaSuscribir` を介して、指定された通知（1 はロード、2 はアンロード）に登録する。id を返し、関数が空の場合や v22 のサービスがない場合は 0 を返す。 |

#### `struct MotorScript::Escenas::Oyente`

シーンリスナーの `std::function` をヒープに保持し、エンジンがサービスの C インターフェースを通じて呼び出す静的関数 `llamar` と `liberar` を公開するアダプタ。

| 関数 | 説明 |
|---|---|
| `static void llamar(void * d,const AvisoEscenaScript * a)` | `d` が指すリスナーの関数を、通知のシーン名を `std::string` に変換して呼び出す。 |
| `static void liberar(void * d)` | `d` が指す `Oyente` を破棄する。 |

#### `class MotorScript::Partida`

`ScriptServices` が公開するゲームデータに対するスクリプト向け C++ ラッパー（バージョン 22 が必要。ユーザーフォルダへの保存は v26、購読とプレフィックスは v27）。シーンの変更をまたいで維持されるキー／値ペアを読み書きし、ファイルへの保存と読み込みを行い、変更を通知する。`IScriptBehaviour::partida()` から取得する。

| 関数 | 説明 |
|---|---|
| `explicit Partida(const ScriptServices * s)` | サービステーブル上にラッパーを構築する。テーブルが null またはバージョンが 22 未満の場合は `nullptr` を保存し、操作はデフォルト値を返す。 |
| `bool disponible() const` | ゲームセッションのサービスが利用可能な場合は `true` を返す。 |
| `bool fijar(const std::string & clave,double valor) const` | 数値をキーに保存する。サービスがない場合やエンジンがキーを拒否した場合は `false` を返す。 |
| `bool fijar(const std::string & clave,int valor) const` | 整数を `double` の数値としてキーに保存する。保存できなかった場合は `false` を返す。 |
| `bool fijar(const std::string & clave,bool valor) const` | 論理値をキーに保存する。保存できなかった場合は `false` を返す。 |
| `bool fijar(const std::string & clave,const std::string & valor) const` | テキストをキーに保存する。保存できなかった場合は `false` を返す。 |
| `bool fijar(const std::string & clave,const char * valor) const` | C 文字列をテキストとしてキーに保存する（null ポインターは空のテキストとして保存する）。保存できなかった場合は `false` を返す。 |
| `bool fijarJson(const std::string & clave,const std::string & valorJson) const` | `valorJson` で記述された JSON 値をキーに保存する。JSON が無効な場合やサービスがない場合は `false` を返す。 |
| `Tipo tipo(const std::string & clave) const` | キーの値の型を返す。存在しない場合やサービスがない場合は `Tipo::Ninguno` を返す。 |
| `bool existe(const std::string & clave) const` | キーに保存された値がある場合は `true` を返す。 |
| `double numero(const std::string & clave,double porDefecto=0.0) const` | キーの数値を返す。存在しない場合、別の型の場合、またはサービスがない場合は `porDefecto` を返す。 |
| `std::string texto(const std::string & clave,const std::string & porDefecto="") const` | キーのテキストを返す。存在しない場合、型が異なる場合、またはサービスがない場合は `porDefecto` を返す。 |
| `bool logico(const std::string & clave,bool porDefecto=false) const` | キーの論理値を返す。存在しない場合、別の型の場合、またはサービスがない場合は `porDefecto` を返す。 |
| `std::string json(const std::string & clave) const` | キーの値を JSON にシリアライズして返す。存在しない場合は空文字列を返す。 |
| `bool borrar(const std::string & clave) const` | キーを削除する。存在しなかった場合、またはサービスがない場合は `false` を返す。 |
| `void limpiar() const` | すべてのセーブデータを削除する。 |
| `std::vector<std::string> claves() const` | すべてのキーをインデックスで 1 つずつ照会し、アルファベット順で返す。サービスがない場合は空を返す。 |
| `bool guardar(const std::string & ruta) const` | すべてのデータを、ゲームフォルダーからの相対パスで指定した JSON ファイルに保存する。失敗した場合は `false` を返す。 |
| `bool cargar(const std::string & ruta) const` | すべてのデータを指定された JSON ファイルのデータで置き換える。失敗した場合は何も変更せず `false` を返す。 |
| `std::string directorioGuardado() const` | ゲームのポータブルな保存ディレクトリを返す。サービスがそれを提供しない場合は空文字列を返す（v26 が必要）。 |
| `bool guardarEnUsuario(const std::string & nombreArchivoRelativo) const` | すべてのデータを、ユーザーの保存フォルダー内の相対パス（`..` を含まない）のファイルに保存する（v26 が必要）。失敗した場合または利用できない場合は `false` を返す。 |
| `bool guardarEnUsuarioPorPrefijo(const std::string & nombreArchivoRelativo,const std::string & prefijo) const` | `prefijo` で始まるキーのみをユーザーフォルダーに保存する（v27 が必要）。失敗した場合または利用できない場合は `false` を返す。 |
| `bool cargarDeUsuario(const std::string & nombreArchivoRelativo,bool mezclar=false) const` | ユーザーフォルダのファイルからデータを読み込む。`mezclar` の場合はファイルに含まれないキーを保持する（v27 が必要。`mezclar` なしなら v26 で足りる）。失敗した場合、または要求されたバリアントが利用できない場合は `false` を返す。 |
| `int guardarEnUsuarioAsincrono(const std::string & nombreArchivoRelativo,std::function<void (bool)> alTerminar={}) const` | メインスレッドでデータをシリアライズし、バックグラウンドでユーザーフォルダーに書き込み、結果をメインスレッドで `alTerminar` に渡す（v26 が必要）。保存の id を返す。利用できない場合やパスが無効な場合は 0 を返す。 |
| `int guardarEnUsuarioPorPrefijoAsincrono(const std::string & nombreArchivoRelativo,const std::string & prefijo,std::function<void (bool)> alTerminar={}) const` | `guardarEnUsuarioAsincrono` と同じだが、`prefijo` で始まるキーのみを対象とする（v27 が必要）。保存の id を返す。利用できない場合やパスが無効な場合は 0 を返す。 |
| `std::uint64_t alCambiar(const std::string & clave,std::function<void (const std::string &)> cb) const` | まさにそのキーが変更されたときにキーを受け取る関数を登録する（v27 が必要）。購読の id を返し、登録できなかった場合は 0 を返す。 |
| `std::uint64_t alCambiarPrefijo(const std::string & prefijo,std::function<void (const std::string &)> cb) const` | `prefijo` で始まるいずれかのキーが変更されたときにキーを受け取る関数を登録する（v27 が必要）。購読の id を返し、登録できなかった場合は 0 を返す。 |
| `bool desuscribirCambio(std::uint64_t id) const` | その id の変更購読を取り除く（v27 が必要）。存在しなかった場合や利用できない場合は `false` を返す。 |
| `std::uint64_t suscribirCambio(const std::string & patron,bool esPrefijo,std::function<void (const std::string &)> cb) const` | ヒープに `CallbackCambio` を作成し、完全一致のキーまたはプレフィックスに対して `partidaSuscribirCambio` で登録する。id を返し、関数が空の場合や v27 のサービスがない場合は 0 を返す。 |

#### `enum MotorScript::Partida::Tipo`

ゲームデータのキーの値の型：`Ninguno`、`Numero`、`Texto`、`Logico` または `Json`。`DatosPartida::Tipo` と一致する。

#### `struct MotorScript::Partida::CallbackGuardado`

非同期保存の完了関数をヒープに保持し、サービスの C インターフェース向けに `llamar` と `liberar` を公開するアダプタ。

| 関数 | 説明 |
|---|---|
| `static void llamar(void * d,bool ok)` | `d` に保存された関数を、保存の結果 `ok` を渡して呼び出す。 |
| `static void liberar(void * d)` | `d` が指す `CallbackGuardado` を破棄する。 |

#### `struct MotorScript::Partida::CallbackCambio`

ゲームデータの変更の購読関数をヒープに保持し、サービスの C インターフェース向けに `llamar` と `liberar` を公開するアダプタ。

| 関数 | 説明 |
|---|---|
| `static void llamar(void * d,const char * clave)` | `d` に保存された関数を、変更されたキーを `std::string` に変換して（null の場合は空）呼び出す。 |
| `static void liberar(void * d)` | `d` が指す `CallbackCambio` を破棄する。 |

### [`Behaviour/EventosScript.h`](../../FunshiEngineGL/src/Behaviour/EventosScript.h)

#### `class EventosScript`

C++、Java、Kotlin スクリプト向けのグローバルイベントバス。エンジンの内部イベント（衝突、シーンのサイクル、物理の固定ステップ）とスクリプトが発行するカスタムイベントを配信し、名前、オブジェクト、タグでフィルタリングできる。各購読はそれを作成したスクリプトインスタンスに属し、ディスパッチは id の順に従い、再帰的な発行は 16 レベルに制限される。`global()` でアクセスする。

| 関数 | 説明 |
|---|---|
| `static bool esEventoDelMotor(const std::string & nombre)` | 名前がエンジンの予約イベント（`ColisionInicio`、`ColisionPersistencia`、`ColisionFin`、`EscenaCargada`、`EscenaDescargada` または `PasoFijo`）に対応する場合は `true` を返す。 |
| `static const char * nombreColision(int tipoContacto)` | 接触の種類に対応する衝突イベントの名前（1 `ColisionInicio`、2 `ColisionPersistencia`、3 `ColisionFin`）を返す。その他の値の場合は空文字列を返す。 |
| `std::int64_t suscribir(Dueno dueno,const Filtro & filtro,Oyente oyente,Funcion liberar={})` | 指定されたフィルタを持つリスナーを `dueno` に関連付けて登録する。フィルタに `claveUnica` が含まれ、所有者が同じイベントとキーのアクティブな購読をすでに持つ場合は、新しいものを作成する前にそれを解放する。0 より大きい id を返し、リスナーが空の場合やイベント名が欠けている場合は 0 を返す（その場合は `liberar` を呼び出す）。 |
| `bool desuscribir(std::int64_t id)` | その id の購読を取り除いて解放し、リスナーが実行中であれば解放を遅延させる。id が正でない場合や存在しない場合は `false` を返す。 |
| `void quitarDe(Dueno dueno)` | `dueno` のすべてのサブスクリプションを取り除いて解放する。`nullptr` の場合はすべて取り除く。 |
| `std::size_t oyentes(Dueno dueno=nullptr) const` | `dueno` のサブスクリプション数を返す。`nullptr` の場合は総数を返す。 |
| `std::size_t oyentesDeEvento(const std::string & nombreEvento) const` | 指定したイベントのサブスクリプション数を返す。名前が空の場合は総数を返す。購読を走査せず、イベント名ごとの件数から読み取る。 |
| `bool hayOyentesDeColision() const` | `ColisionInicio`、`ColisionPersistencia`、`ColisionFin` のいずれかを購読しているものがあれば `true` を返す。シーンは各衝突のデータを組み立てる前にこれを確認する。 |
| `bool publicarPersonalizado(const std::string & nombre,const std::string & datos,void * emisor=nullptr)` | ペイロード `datos` と任意の送信者を伴うカスタムイベントを同期的に発行する。名前が空の場合やエンジンの予約イベントの場合は `false` を返す。 |
| `void emitirMotor(const Datos & datos)` | 発行元を `Motor` にしたイベントのコピーを発行する。名前が空の場合は何もしない。エンジンのサブシステム専用である。 |
| `void emitirColision(int tipoContacto,const DatosColision & colision)` | 接触の種類（1〜3）に対応する衝突イベントを指定したデータで構築して発行する。未知の種類は無視する。 |
| `void emitirPasoFijo(float segundos)` | 少なくとも 1 つのリスナーがそのイベントを購読している場合にのみ、物理のサブステップの長さ（秒）をテキストとして `PasoFijo` イベントを発行する。 |
| `static EventosScript & global()` | プロセス内で唯一のイベントバスのインスタンスを返す。最初の呼び出し時に作成される。 |
| `static bool coincide(const Filtro & filtro,const Datos & datos)` | イベントがフィルターを満たす場合は `true` を返す。名前が同じで、フィルター対象のオブジェクト（ある場合）が送信元または衝突したオブジェクトのいずれかであり、フィルターのタグが順不同で衝突のタグと一致することが条件である。フィルターにタグがある場合、衝突以外のイベントは一致しない。 |
| `void emitirInterno(const Datos & datos)` | イベントに一致するアクティブな購読を id 順に取得し、`TareasScript` の現在の所有者を設定して各リスナーを呼び出し、その例外を捕捉・記録して、呼び出し中に取り除かれたものを解放する。最大深度 16 に達した場合は、`std::cerr` にメッセージを出力して発行を破棄する。 |
| `void soltar(const std::shared_ptr<Suscripcion> & s)` | 購読を非アクティブとしてマークし、そのリスナーが実行中でなければ削除してその `liberar` を呼び出す。実行中の場合、解放は進行中の呼び出しの終了時に行われる。 |
| `void sumarAlConteo(const std::string & nombreEvento)` | `oyentesDeEvento` と `hayOyentesDeColision` が使うイベント名ごとの件数に購読を 1 件加える。 |
| `void restarDelConteo(const std::string & nombreEvento)` | イベントの件数から購読を 1 件引き、0 になったら項目を削除する。 |

#### `enum EventosScript::Origen`

イベントの発生元：内部サブシステムが発行するものは `Motor`（1）、スクリプトが発行するものは `Personalizado`（2）。

#### `struct EventosScript::DatosColision`

衝突イベントのデータ。接触の種類（1 開始、2 持続、3 終了）、関係するオブジェクトとコライダーの id・名前・タグ、接触点と法線、インパルス、センサーかどうかを持つ。

#### `struct EventosScript::Datos`

リスナーが受け取るイベント。名前、発生元、テキストのペイロード `datos`、任意の発行元オブジェクト、および `esColision` が真の場合は衝突データを持つ。

#### `struct EventosScript::Filtro`

購読の条件。イベント名（必須）、発行元であるか衝突に関与する必要がある任意のオブジェクト、衝突するオブジェクトの任意のタグ、同じ所有者による重複購読を防ぐ `claveUnica` を持つ。

#### `struct EventosScript::Suscripcion`

購読の内部状態。id、所有者、フィルタ、リスナー、解放関数、`activa` フラグ、実行中の呼び出しの `enUso` カウンタを持つ。

### [`Behaviour/IScriptBehaviour.h`](../../FunshiEngineGL/src/Behaviour/IScriptBehaviour.h)

#### `class IScriptBehaviour`

エンジンがファクトリ `FUNSHI_CREAR_COMPORTAMIENTO` を通じて動的ライブラリから読み込む C++ スクリプトビヘイビアの基底インターフェース。ライフサイクル（`onStart`、`onUpdate`、衝突、`onEnable`、`onDisable`、`onStop`）を定義し、`GameObject` へアクセスするための `api` テーブルと `servicios` テーブルを注入され、タスク、画面エフェクト、レイヤー、ネットワーク、シーン、ゲームデータ、時間、マテリアルを使用する前にそれらのテーブルのバージョンを確認するヘルパーを提供する。

| 関数 | 説明 |
|---|---|
| `virtual ~IScriptBehaviour()` | インターフェースへのポインタを通じて派生ビヘイビアを破棄できるようにする、空の仮想デストラクター。 |
| `virtual void onStart(GameObject * owner) = 0` | ビヘイビアの開始時に、所有者の `GameObject` に対してエンジンが一度だけ呼び出す純粋仮想メソッド。 |
| `virtual void onUpdate(GameObject * owner,float deltaTime) = 0` | エンジンが毎フレーム、所有者と秒単位の経過時間 `deltaTime` を渡して呼び出す純粋仮想メソッド。 |
| `virtual void onCollisionEnter(GameObject * owner,Collider * propio,Collider * otro)` | 自身のコライダーが別のコライダーに触れ始めたときに呼び出される仮想フック。基底実装は何もしない。 |
| `virtual void onCollisionStay(GameObject * owner,Collider * propio,Collider * otro)` | 自身のコライダーが別のコライダーと接触し続けている間に呼び出される仮想フック。基底実装は何もしない。 |
| `virtual void onCollisionExit(GameObject * owner,Collider * propio,Collider * otro)` | 自身のコライダーが別のコライダーから離れたときに呼び出される仮想フック。基底実装は何もしない。 |
| `virtual void conectarApi(const MotorScript::ApiScriptGameObject * tabla)` | エンジンの実行ファイルに実装された `GameObject` へのアクセス関数テーブルを受け取って `api` に保存し、スクリプトのライブラリがエンジンのシンボルをリンクしないようにする。 |
| `virtual void onEnable(GameObject * owner)` | プレイ中に `GameObject` がアクティブになったとき（祖先の変更による場合も含む）に呼び出される仮想フック。基底実装は何もしない。 |
| `virtual void onDisable(GameObject * owner)` | プレイ中に `GameObject` が非アクティブになったとき（祖先の変更による場合も含む）に呼び出される仮想フック。基底実装は何もしない。 |
| `virtual void onStop(GameObject * owner)` | プレイモードの終了時に、スクリプトがリソースを解放するために呼び出される仮想フック。基底実装は何もしない。 |
| `int enSegundoPlano(std::function<void ()> trabajo,std::function<void ()> alTerminar={})` | `trabajo` をワーカースレッドにキューイングし、終了するとメインスレッドで `alTerminar` を実行する。タスクはスクリプトに属し、スクリプトの停止、再読み込み、またはシーンの切り替え時にキャンセルされる（サービス v20 が必要）。タスクの id を返し、キューに入れられなかった場合は 0 を返す。 |
| `int enHiloPrincipal(std::function<void ()> funcion)` | 次の `onUpdate` の前にメインスレッドで実行するよう関数をキューに入れる。バックグラウンド処理から呼び出すことができる（サービス v20 が必要）。タスクの id を返し、キューに入れられなかった場合は 0 を返す。 |
| `int despues(float segundos,std::function<void ()> funcion)` | 一時停止中を除くゲーム時間で `segundos` 秒後に、メインスレッドで関数を実行するよう予約する（サービス v20 が必要）。タスクの id を返し、予約できなかった場合は 0 を返す。 |
| `bool cancelarTarea(int id)` | その id のタスクをキャンセルする。存在しない場合、または v20 のサービスがない場合は `false` を返す。 |
| `bool tareaCancelada() const` | バックグラウンドの作業内で、進行中のタスクがキャンセルされた場合に `true` を返し、早期に終了できるようにする。 |
| `bool esHiloPrincipal() const` | メインスレッドで実行されている場合は `true` を返す。サービス v20 がない場合は常に `true` を返す。 |
| `bool fijarEfectoPantalla(const char * nombre,float intensidad,float segundos=0.0f)` | プロジェクトのフラグメント shader `nombre` で定義された画面エフェクトを有効化または調整し、その強度（0〜1）を `segundos`（0 で即時）かけて指定した値にする。ゲーム内でのみ表示される（サービス v28 が必要）。適用されなかった場合は `false` を返す。 |
| `float efectoPantalla(const char * nombre) const` | 指定した画面エフェクトの現在の強度を返す。存在しない場合やサービス v28 がない場合は 0 を返す。 |
| `bool fijarParametroEfectoPantalla(const char * nombre,int indice,float valor)` | 指定した画面エフェクトのインデックス `indice` の数値パラメータを設定する（サービス v28 が必要）。適用されなかった場合は `false` を返す。 |
| `void quitarEfectosPantalla()` | アクティブなすべての画面エフェクトを取り除く（v28 のサービスが必要）。 |
| `bool raycastCapas(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,unsigned int mascaraCapas,float * distancia=nullptr,void ** collider=nullptr)` | 原点から指定した方向に `alcance` まで、`mascaraCapas` に含まれるレイヤーのコライダーにのみ当たるレイを飛ばす。当たった場合は、任意のポインターに距離とコライダーを書き込む（v29 のサービスが必要）。当たった場合に `true` を返す。 |
| `bool raycastIgnorando(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,const GameObject * ignorarObjeto,unsigned int mascaraCapas=0xFFFFFFFFu,float * distancia=nullptr,void ** collider=nullptr)` | `ignorarObjeto` のコライダーを無視する、レイヤーでフィルターしたレイを飛ばし、任意のポインターに距離と当たったコライダーを書き込む（v30 のサービスが必要）。当たった場合に `true` を返す。 |
| `unsigned int mascaraDeCapa(const char * nombre) const` | `\|` で組み合わせ可能な、その名前のレイヤーのマスクビットを返す。存在しない場合や v29 のサービスがない場合は 0 を返す。 |
| `bool cuerpoDormido(const GameObject * objeto) const` | オブジェクトの物理ボディがスリープしている場合は `true` を返す（サービス v29 が必要）。 |
| `bool despertarCuerpo(GameObject * objeto)` | オブジェクトの物理ボディを起こす。物体を持たない場合やサービス v29 がない場合は `false` を返す。 |
| `const char * calidadPerfil() const` | 現在のグラフィックス品質プロファイル（`bajo`、`medio`、`alto` または `personalizado`）を返す。v29 のサービスがない場合は `personalizado` を返す。 |
| `bool calidadFijarPerfil(const char * perfil)` | 指定されたグラフィックス品質プロファイルを適用する。プロファイルが無効な場合、または v29 のサービスがない場合は `false` を返す。 |
| `template<class T,void (T::* Metodo)(float)> std::int64_t alPasoFijo(T * propio)` | `propio` のメソッド `Metodo` をイベント `PasoFijo` に購読させ、物理の各固定サブステップの開始時にその長さ（秒）を渡して呼び出されるようにする。購読はスクリプトの停止またはアンロード時に解放される（サービス v29 が必要）。購読の id を返し、できなかった場合は 0 を返す。 |
| `MotorScript::Red red() const` | このスクリプトのネットワークサービスに対する `MotorScript::Red` ラッパーを返す。 |
| `MotorScript::Escenas escenas() const` | このスクリプトのシーンサービスに対する `MotorScript::Escenas` ラッパーを返す。 |
| `MotorScript::Partida partida() const` | このスクリプトのセーブデータに対する `MotorScript::Partida` ラッパーを返す。 |
| `void cerrarJuego() const` | サービス v32 がこの操作を提供していれば、ゲームの終了を要求する。 |
| `void fijarEscalaTiempo(float escala) const` | サービス v32 がこの操作を提供していれば、ゲームのグローバルなタイムスケールを設定する。 |
| `float escalaTiempo() const` | ゲームのグローバルなタイムスケールを返す。サービス v32 がそれを提供しない場合は 1 を返す。 |
| `float deltaTimeSinEscala() const` | タイムスケールを適用しない、最後のフレームの所要時間を秒単位で返す。サービス v32 がそれを提供しない場合は 0 を返す。 |
| `std::vector<GameObject * > objetosConEtiqueta(const char * etiqueta) const` | 指定したタグを持つすべての `GameObject` を返す。まず総数を問い合わせ、次にちょうどそのサイズのベクターを埋める。v15 のサービスがない場合やタグが null の場合は空を返す。 |
| `std::vector<GameObject * > objetosConNombre(const char * nombre) const` | 指定した名前を持つすべての `GameObject` を返す。まず総数を問い合わせ、次にちょうどそのサイズのベクターを埋める。v15 のサービスがない場合や名前が null の場合は空を返す。 |
| `bool materialFijarOpacidad(GameObject * objeto,float opacidad) const` | `api` v19 を介して、オブジェクトのマテリアルの不透明度を設定する。適用されなかった場合や操作が利用できない場合は `false` を返す。 |
| `bool materialFijarModoTransparencia(GameObject * objeto,int modo,float umbralRecorte=0.5f) const` | `api` v19 を介して、オブジェクトのマテリアルの透明モードと、カットアウトモードで使うカットアウトしきい値を設定する。適用されなかった場合は `false` を返す。 |
| `bool materialFijarUvOffset(GameObject * objeto,float u,float v) const` | `api` v19 を介して、オブジェクトのマテリアルの UV 座標オフセットを設定する。適用されなかった場合は `false` を返す。 |
| `bool materialFijarUvScale(GameObject * objeto,float u,float v) const` | `api` v19 を介して、オブジェクトのマテリアルの UV 座標スケールを設定する。適用されなかった場合は `false` を返す。 |
| `bool materialFijarShader(GameObject * objeto,const char * rutaFragment,const char * rutaVertex=nullptr) const` | `api` v19 を介して、オブジェクトのマテリアルにフラグメント shader `rutaFragment` と、任意で頂点 shader `rutaVertex` を割り当てる。null または空のパスは標準の shader に戻す。適用されなかった場合は `false` を返す。 |
| `int modeloCantidadVertices(const GameObject * objeto) const` | オブジェクトのモデルの頂点数を返す。モデルがない場合や `api` v19 が利用できない場合は 0 を返す。 |
| `int modeloLeerVertices(const GameObject * objeto,float * outXyz,int maxVertices) const` | オブジェクトのモデルの XYZ 位置を最大 `maxVertices` 個まで `outXyz` にコピーし、コピーした数を返す。できなかった場合は 0 を返す。 |
| `bool modeloActualizarVertices(GameObject * objeto,const float * xyz,int cantidadVertices,bool recalcularNormales=true) const` | オブジェクトのモデルの頂点のローカル位置を `xyz` のもので置き換え（必要に応じて共有メッシュを複製する）、`recalcularNormales` が真の場合は法線を再計算する。適用されなかった場合は `false` を返す。 |
| `virtual std::vector<ReflejoScripts::DefCampo> camposReflejados() const` | スクリプトの編集可能なフィールドの定義を返す。マクロ `REFLECT_*` を使うスクリプトがこれを実装し、基底版は空のベクトルを返す。 |

#### `struct IScriptBehaviour::ParTareas`

キャプチャ付きラムダをタスクの C インターフェースに渡すためにヒープに保持される関数のペア（`primera` と `segunda`）。それらを実行・解放する静的関数を持つ。

| 関数 | 説明 |
|---|---|
| `static void correrPrimera(void * d)` | `d` が指す `ParTareas` の関数 `primera` を実行する。 |
| `static void correrSegunda(void * d)` | `d` が指す `ParTareas` の関数 `segunda` を実行する。 |
| `static void liberar(void * d)` | `d` が指す `ParTareas` を破棄する。 |

### [`Behaviour/ManifiestoScriptsPrecompilados.h`](../../FunshiEngineGL/src/Behaviour/ManifiestoScriptsPrecompilados.h)

#### `struct EntradaScriptPrecompilado`

プリコンパイル済みスクリプトのマニフェストのエントリ。ソースの相対パス、クラス、言語、コンパイル済み成果物の相対パスを持つ。

#### `struct ManifiestoScriptsPrecompilados`

エクスポートされたプロジェクトのスクリプトソースを `scripts_bin` 内のコンパイル済み成果物に関連付けるマニフェスト。形式のバージョン、ランタイムとスクリプト API のバージョン、プラットフォームも持つ。JSON として書き込み・読み込みを行い、mutex で保護されたキャッシュを使ってスクリプトの成果物を特定する静的関数を提供する。

| 関数 | 説明 |
|---|---|
| `static std::string normalizarRutaRelativa(const std::string & ruta)` | `\` を `/` に変換し、`./` プレフィックスと先頭のスラッシュを除き、連続するスラッシュを詰めて、結果のパスを返す。 |
| `static std::string extraerClaveRelativa(const std::string & dirBase,const std::string & fuente)` | ソースの相対キーを計算する。`dirBase` の内側にあればそれに対する正規の相対パス、そうでなければ最後の `scripts/` フォルダ以降の部分に `Scripts/` のプレフィックスを付けたもの、最終的には正規化したパスである。`fuente` が空の場合は空文字列を返す。 |
| `static std::string rutaPorDefecto(const std::string & dirBase)` | `dirBase` 内のパス `scripts_bin/manifiesto.json` を返す。`dirBase` が空の場合は空文字列を返す。 |
| `static std::string directorioBaseRuntime()` | プリコンパイル済みスクリプトのベースディレクトリを返す。環境変数 `FUNSHI_PRECOMPILED_DIR` が定義されていて空でなければその値を、そうでなければ実行ファイルのディレクトリを返す。 |
| `static bool escribir(const std::string & rutaArchivo,const ManifiestoScriptsPrecompilados & manifiesto)` | マニフェストをインデント付きの JSON として `rutaArchivo` に書き出す。必要なディレクトリを作成し、エントリのパスを正規化し、`apiVersion` が空であれば `runtimeVersion` から導出する。そのファイルのキャッシュを無効にする。パスが空の場合や書き込みに失敗した場合は `false` を返す。 |
| `static bool leer(const std::string & rutaArchivo,ManifiestoScriptsPrecompilados & salida)` | `rutaArchivo` の JSON マニフェストを `salida` に読み込む。パスを正規化し、`apiVersion` がなければ導出し、アーティファクトまたは言語のないエントリーを破棄する。ファイルを開けないか解釈できない場合、オブジェクトでない場合、またはその `version` が 1 未満の場合は `false` を返す。 |
| `static bool buscarArtefacto(const std::string & dirBase,const std::string & fuente,const std::string & clase,const std::string & lenguaje,int runtimeEsperado,std::string & rutaArtefactoOut,std::string & errorOut)` | `dirBase` のマニフェスト（mutex の下でキャッシュされ、変更されていれば再読み込みされる）から、言語・パス・クラス、次に言語とパス、最後に一意であればファイル名でソースの成果物を探す。ディスク上に存在すれば `true` を返し、そのパスを `rutaArtefactoOut` に設定する。ランタイムのバージョンが `runtimeEsperado` と一致しない場合は、`errorOut` にメッセージを設定して `false` を返す。 |

### [`Behaviour/ManifiestoScriptsPrecompilados.cpp`](../../FunshiEngineGL/src/Behaviour/ManifiestoScriptsPrecompilados.cpp)

#### `struct (無名)::CacheManifiesto`

ディスクから読み込まれたプリコンパイル済みスクリプトのマニフェストのメモリ内キャッシュ。ファイルの更新日時とサイズで無効化され、言語とパスとクラス、言語とパス、言語とファイル名（一致数のカウント付き）によるインデックスを持つ。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string aMinusculas(std::string s)` | ASCII 文字を小文字に変換した文字列のコピーを返す。 |
| `bool mismaRutaRelativa(const std::string & a,const std::string & b)` | 2 つの相対パスを比較する。Windows では大文字と小文字を区別しない。他のシステムでは完全一致を要求するが、両方が大文字・小文字の任意の組み合わせで `scripts/` から始まり、残りが一致する場合は例外とする。 |
| `std::string nombreArchivo(const std::string & ruta)` | `/` または `\` で区切って、パスの最後の要素を返す。 |
| `std::string claveRutaNorm(const std::string & rutaRel)` | 相対パスを検索キーとして使うために正規化する。Windows では小文字に変換し、その他のシステムでは `scripts/` プレフィックスのみを小文字に書き換える。 |
| `std::mutex & mutexCacheManifiesto()` | マニフェストキャッシュのマップを保護する静的 mutex を返す。 |
| `std::unordered_map<std::string,CacheManifiesto> & mapaCacheManifiesto()` | マニフェストファイルのパスでインデックス付けされた、マニフェストキャッシュの静的マップを返す。 |

### [`Behaviour/RedScript.h`](../../FunshiEngineGL/src/Behaviour/RedScript.h)

#### `enum MotorScript::CanalRed`

ネットワークメッセージの送信チャンネル：`NoConfiable`（失われる可能性がある）、`Confiable`（必ず届くが順序は任意）または `EnOrden`（必ず届き、送信順に届く）。

#### `enum MotorScript::MotivoRed`

接続が切断または失敗した理由。例：`CerradaPorOtro`、`SinRespuesta`、`ServidorLleno`、`VersionDistinta`、`JuegoDistinto`、`ClaveIncorrecta`、`EnvioPerdido`、`CerradaLocal`、`RechazadoPorServidor`、`Expulsado`、`NombreNoResuelto`、`SinEntrada`。`Ninguno` は理由がないことを示す。

#### `class MotorScript::EscritorMensaje`

スクリプト向けのバイナリネットワークメッセージのビルダー。32 ビットの整数と実数をリトルエンディアンで、論理値を 1 バイトで、テキストを 16 ビット長を前置して、生のバイト列をそのまま追加する。チェーン可能なインターフェースを持つ。

| 関数 | 説明 |
|---|---|
| `EscritorMensaje & entero(std::int32_t v)` | リトルエンディアンの 32 ビット整数を追加し、ライター自身を返す。 |
| `EscritorMensaje & real(float v)` | リトルエンディアンの 32 ビット `float` を追加し、ライター自身を返す。 |
| `EscritorMensaje & logico(bool v)` | 論理値に応じて 1 または 0 のバイトを追加し、ライター自身を返す。 |
| `EscritorMensaje & texto(const std::string & v)` | テキストの長さをリトルエンディアンの 16 ビット整数として追加し、その後にバイト列を続ける。65535 バイトで切り詰め、ライター自身を返す。 |
| `EscritorMensaje & bytes(const void * datos,int tam)` | `datos` から `tam` バイトの生データを追加し（ポインタが null または `tam` が正でない場合は何もしない）、ライター自身を返す。 |
| `const void * datos() const` | 構築済みのメッセージ内容へのポインターを返す。 |
| `int tam() const` | 組み立てたメッセージのバイトサイズを返す。 |
| `void vaciar()` | ライターを再利用するためにメッセージの内容を消去する。 |
| `EscritorMensaje & poner(const void * v,int n)` | 4 バイトの値をコピーし、マシンがリトルエンディアンでなければバイト順を反転して、先頭 `n` バイトをメッセージに追加する。ライター自身を返す。 |
| `static bool esLittleEndian()` | マシンが整数をリトルエンディアンで格納する場合は `true` を返す。 |

#### `class MotorScript::LectorMensaje`

`EscritorMensaje` で組み立てたネットワークメッセージを同じ順序で読み取る逐次リーダー。データが不足している場合は 0、`false` または空文字列を返し、`ok()` が `false` になる。バッファはコピーしない。

| 関数 | 説明 |
|---|---|
| `LectorMensaje(const void * datos,int tam)` | 指定されたバッファをコピーせずに、その上にリーダーを構築する。ポインタが null の場合、サイズは 0 になる。 |
| `std::int32_t entero()` | リトルエンディアンの 32 ビット整数を読み込む。4 バイト残っていない場合は 0 を返して失敗をマークする。 |
| `float real()` | リトルエンディアンの 32 ビット `float` を読み込む。4 バイト残っていない場合は 0 を返して失敗をマークする。 |
| `bool logico()` | 1 バイトを読み込み、0 以外であれば `true` を返す。データが残っていない場合は `false` を返して失敗をマークする。 |
| `std::string texto()` | 16 ビットの長さが先行するテキストを読み取る。メッセージに長さまたは完全なバイト列が含まれていない場合は空文字列を返し、失敗をマークする。 |
| `const void * datos() const` | メッセージの完全なバッファへのポインターを返す。 |
| `int tam() const` | メッセージの合計バイトサイズを返す。 |
| `int quedan() const` | 残りの読み取りバイト数を返す。 |
| `bool ok() const` | いずれかの読み込みでデータ不足が検出された場合に `false` を返す。 |
| `bool falta()` | 読み込みを失敗としてマークし、位置をバッファの末尾に移動して、`false` を返す。 |
| `void sacar(void * v)` | 現在位置から 4 バイトを `v` にコピーし（マシンがリトルエンディアンでない場合はバイト順を反転する）、位置を進める。4 バイト残っていない場合は書き込まずに失敗をマークする。 |

#### `class MotorScript::Red`

`ScriptServices` のネットワークサービスに対するスクリプト向け C++ ラッパー（バージョン 21 が必要。共有シーン変更には 22 が必要）。サーバーの開始またはクライアントとしての接続、状態とプレイヤーの照会、種類とチャンネルごとのメッセージの送受信、接続・切断・参加・シーン準備完了の通知の購読ができる。`IScriptBehaviour::red()` から取得し、メインスレッドから使用する。

| 関数 | 説明 |
|---|---|
| `explicit Red(const ScriptServices * s)` | サービステーブル上にラッパーを構築する。テーブルが null またはバージョンが 21 未満の場合は `nullptr` を保存し、すべての操作は効果を持たない。 |
| `bool disponible() const` | エンジンがネットワークサービスを提供している場合は `true` を返す。 |
| `bool iniciarServidor(int puerto,int maxJugadores=8,const std::string & clave="",unsigned idJuego=0,bool dedicado=false,const std::string & ipEscucha="") const` | 指定したポートでサーバーとしてゲームセッションを開く。最大プレイヤー数、任意のパスワード（空の場合は誰でも受け入れる）、0 でなければ他のゲームを拒否する `idJuego`、任意の待ち受け IP を指定でき、`dedicado` の場合はローカルプレイヤー 0 を持たない。開始できなかった場合は `false` を返す。 |
| `bool conectar(const std::string & direccion,int puerto,const std::string & clave="",const std::string & datosEntrada="",unsigned idJuego=0) const` | 指定したアドレス（IP または名前）とポートに、キー、サーバーが `alPedirEntrada` で受け取るテキスト `datosEntrada`、および `idJuego` を使ってクライアントとして接続を開始する。開始できなかった場合は `false` を返す。 |
| `void desconectar() const` | 現在のゲームセッションまたは接続を閉じる。 |
| `bool expulsar(int jugador) const` | サーバーから、その id のプレイヤーを追放する。できなかった場合は `false` を返す。 |
| `bool esServidor() const` | このエンジンがサーバーとしてゲームセッションを実行している場合は `true` を返す。 |
| `bool conectando() const` | クライアントとしての接続が進行中で、まだ参加が完了していない場合は `true` を返す。 |
| `bool estaConectado() const` | ゲームセッション内でクライアントとして接続している場合は `true` を返す。 |
| `bool enPartida() const` | サーバーまたは接続済みクライアントである場合は `true` を返す。 |
| `int miId() const` | 自身のプレイヤー id を返す。サーバーは 0、クライアントは 1 以上、セッションがない場合は -1 である。 |
| `std::vector<int> jugadores() const` | セッションのプレイヤーの id を返す。まず総数を問い合わせ、次にベクターを埋める。 |
| `float ping(int jugador=0) const` | 指定したプレイヤー（クライアントではサーバー）との往復時間をミリ秒単位で返す。不明な場合やサービスがない場合は -1 を返す。 |
| `float perdida(int jugador=0) const` | 指定したプレイヤーとの間で失われたパケットの割合（0 から 1）を返す。サービスがない場合は 0 を返す。 |
| `MotivoRed ultimoMotivo() const` | 直前の接続切断または障害の理由を返す。なければ `MotivoRed::Ninguno` を返す。 |
| `bool enviar(int jugador,const std::string & tipo,const EscritorMensaje & m,CanalRed canal=CanalRed::EnOrden) const` | 指定した型とチャネルで構築したメッセージを、指定したプレイヤーに送信する。送信できなかった場合は `false` を返す。 |
| `bool enviar(int jugador,const std::string & tipo,const void * datos,int tam,CanalRed canal=CanalRed::EnOrden) const` | 指定した型とチャネルで、`datos` の `tam` バイトを指定したプレイヤーに送信する。プレイヤー -1 は、サーバーからは全員に、クライアントからはサーバーに送信する。送信できなかった場合は `false` を返す。 |
| `bool enviarATodos(const std::string & tipo,const EscritorMensaje & m,CanalRed canal=CanalRed::EnOrden) const` | サーバーであれば全プレイヤーに、クライアントであればサーバーにメッセージを送信する。送信できなかった場合は `false` を返す。 |
| `bool recibir(int & jugador,std::string & tipo,std::vector<std::uint8_t> & datos) const` | どのリスナーにも取得されなかった次のメッセージを取り出し、まずそのサイズを問い合わせたうえで、プレイヤー、型、バイト列を出力パラメーターに書き込む。メッセージがない場合は `false` を返す。 |
| `int alRecibir(const std::string & tipo,std::function<void (int jugador,LectorMensaje & mensaje)> f) const` | 指定された種類のメッセージごとに、送信元プレイヤーと `LectorMensaje` を受け取る関数を登録する。`quitarOyente` 用の id を返し、できなかった場合は 0 を返す。 |
| `int alConectarJugador(std::function<void (int jugador)> f) const` | サーバーで、参加した各プレイヤーの id を渡して呼び出される関数を登録する。リスナーの id を返し、できなかった場合は 0 を返す。 |
| `int alDesconectarJugador(std::function<void (int jugador,MotivoRed motivo)> f) const` | サーバーで、プレイヤーが退出したときに id と理由を渡して呼び出される関数を登録する。リスナーの id を返し、できなかった場合は 0 を返す。 |
| `int alConectarse(std::function<void ()> f) const` | クライアントで、マッチへの参加が完了したときに呼び出される関数を登録する。リスナーの id を返し、できなかった場合は 0 を返す。 |
| `int alFallarConexion(std::function<void (MotivoRed motivo)> f) const` | クライアントで、マッチに参加できなかったときに理由を渡して呼び出される関数を登録する。リスナーの id を返し、できなかった場合は 0 を返す。 |
| `int alPerderConexion(std::function<void (MotivoRed motivo)> f) const` | クライアントで、確立済みの接続が切断されたときに理由を渡して呼び出される関数を登録する。リスナーの id を返し、できなかった場合は 0 を返す。 |
| `int alPedirEntrada(std::function<bool (int jugador,const std::string & texto)> f) const` | サーバーで、参加しようとする者のプレイヤーと参加テキストを受け取る関数を登録する。`false` を返すと参加は拒否される。リスナーの id を返し、できなかった場合は 0 を返す。 |
| `bool quitarOyente(int id) const` | その id のネットワークリスナーを取り除く。存在しなかった場合は `false` を返す。 |
| `bool cambiarEscenaParaTodos(const std::string & escena) const` | サーバーから、すべてのプレイヤーとともに指定されたシーンに切り替える。後から参加した者は直接そこに移動し、読み込み中はメッセージが新しいシーンのスクリプトを待つ（v22 が必要）。受け付けられなかった場合は `false` を返す。 |
| `int alEscenaListaEnTodos(std::function<void (const std::string & escena)> f) const` | サーバーで、すべてのプレイヤーがシーンの読み込みを終えたときにシーン名を渡して呼び出される関数を登録する（v22 が必要）。リスナーの id を返し、できなかった場合は 0 を返す。 |
| `int suscribir(int aviso,const std::string & tipo,std::function<void (AvisoRedScript &)> f) const` | ヒープに `Oyente` を作成し、指定された通知とメッセージ型に対して `redSuscribir` で登録する。エンジンがその解放を引き受ける。id を返し、関数が空の場合やサービスがない場合は 0 を返す。 |

#### `struct MotorScript::Red::Oyente`

ネットワークリスナーの `std::function` をヒープに保持し、サービスの C インターフェース向けに `llamar` と `liberar` を公開するアダプタ。

| 関数 | 説明 |
|---|---|
| `static void llamar(void * d,AvisoRedScript * a)` | `d` が指すリスナーの関数を、受信したネットワーク通知を渡して呼び出す。 |
| `static void liberar(void * d)` | `d` が指す `Oyente` を破棄する。 |

### [`Behaviour/ScriptAudioHandles.h`](../../FunshiEngineGL/src/Behaviour/ScriptAudioHandles.h)

#### `class ScriptAudioHandles`

スクリプトが開始したサウンドハンドルのリスト。個別に除去したり、呼び出し側が提供する停止関数ですべてを一度に停止したりできる。

| 関数 | 説明 |
|---|---|
| `void registrar(int handle)` | handle が 0 以上の場合にリストへ追加する。 |
| `void retirar(int handle)` | リストからその handle のすべての出現を削除する。 |
| `template<typename Detener> void detenerTodos(Detener && detener)` | 登録された各ハンドルで `detener` を呼び出し、リストを空にする。 |

### [`Behaviour/ScriptGameObject.h`](../../FunshiEngineGL/src/Behaviour/ScriptGameObject.h)

#### `struct MotorScript::ApiScriptGameObject`

スクリプトのライブラリがエンジンとリンクせずに `GameObject`（名前、ローカルおよびグローバル変換、`RigidBody` の物理、タグ、パーティクル、アニメーター、スプライト、カメラ、マテリアル、地形、ボーン、メッシュの頂点）を操作できるよう、エンジンが各スクリプトに渡す関数ポインタのテーブル。フィールドは末尾にのみ追加され、最後のフィールド `version` によってスクリプトはどの関数が存在するかを確認できる。

#### `struct MotorScript::AvisoRedScript`

ネットワークリスナーが受け取るデータ。通知コード（1 から 8）、関係するプレイヤー、切断理由、通知に応じてメッセージの種類・バイト列・サイズ・チャンネル、参加テキストまたはシーン、および `PedirEntrada` のリスナーが拒否するために `false` にする `aceptar` フラグを持つ。ポインタは呼び出しの間のみ有効である。

#### `struct MotorScript::AvisoEscenaScript`

C インターフェースを通じてシーンリスナーが受け取るデータ。通知（1 `CargarEscena`、2 `DescargarEscena`）、開かれたシーンまたは離れるシーン、関係するもう一方のシーンを持つ。テキストは呼び出しの間のみ有効である。

#### `struct MotorScript::FiltroEventoScriptC`

C インターフェースにおけるグローバルイベントバスの購読フィルタ。イベント名（必須）、任意のオブジェクト、衝突の参加者の任意のタグ、スクリプトインスタンスごとの重複を防ぐ任意のキーを持つ。

#### `struct MotorScript::EventoScriptC`

C インターフェースでグローバルバスのリスナーに配信されるイベント。名前、発生元（1 エンジン、2 カスタム）、テキストのペイロード、発行元、および衝突の場合は接触の種類、オブジェクト、コライダー、id、名前、タグ、接触点、法線、インパルス、センサーかどうかを持つ。テキストは呼び出しの間のみ有効である。

#### `struct MotorScript::ScriptServices`

スクリプト向けのシーンサービスを持つ関数ポインタのテーブル：オーディオと音楽、オブジェクトの検索と作成、キーボード・マウス・アクションの入力、物理とレイキャスト、プレハブ、Web およびネイティブのインターフェース、ネットワーク、シーン、ゲームデータ、バックグラウンドタスク、イベント、画面エフェクト、ナビゲーション、ウィンドウ、ロード画面。末尾にフィールドを追加することによってのみ拡張され、その `version` フィールドによってスクリプトは各グループが利用可能かどうかを確認できる。

#### `struct MotorScript::ServiciosEscenasScript`

Play に入る際に `GameScene` が提供する、不透明な `contexto` を伴うコールバックの集合。スクリプトサービスがシーンの変更を要求し、現在のシーンとシーンのリストを照会し、シーン間でオブジェクトを移動または維持するために使用する。返されるテキストは次のシーン変更まで有効である。

#### `struct MotorScript::EstadoPantallaCarga`

スクリプト、`GameScene`、メインループの間で共有されるロード画面の状態。有効かどうかと表示中かどうか、画像のパス、テキスト（デフォルトは `Cargando...`）、RGBA の背景色を持つ。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `const ApiScriptGameObject * tablaApi()` | エンジンがスクリプトに注入する静的テーブル `ApiScriptGameObject`（バージョン 19）を返す。各関数は `GuardiaHiloScript` でラップされ、メインスレッドからのみ動作する。ただし `imprimirConsola` はどのスレッドからでも呼び出せる。 |
| `const ScriptServices * tablaServicios()` | エンジンがスクリプトに注入する静的テーブル `ScriptServices`（バージョン 32）を返す。ほぼすべての関数は `GuardiaHiloScript` でラップされメインスレッドからのみ動作するが、タスク関連の関数はどのスレッドからでも呼び出せる。 |
| `void inyectarServiciosScript(AudioEngine * audio,SceneRegistry * escena,InputScripts * input,PhysicsEngine * fisica=nullptr,EditorController * editor=nullptr,EstadoInterfaces * interfaces=nullptr,SistemaParticulas * particulas=nullptr,bool (* fijarCamara)(void * contexto,GameObject * camara)=nullptr,void * contextoCamara=nullptr)` | スクリプトサービスをシーンのサブシステム（オーディオ、レジストリ、入力、物理、エディター、インターフェース、パーティクル、カメラのコールバック）に接続する。オーディオ、シーン、入力を null にして切断すると、スクリプトのサウンドを停止し画面エフェクトを取り除く。シーンがない場合は、オブジェクトの要求とナビゲーショングリッドを破棄する。 |
| `void inyectarEscenasScript(const ServiciosEscenasScript * servicios)` | スクリプトサービスが使用するシーンのコールバックをコピーする。`nullptr` を渡すと切断する。 |
| `void procesarPeticionesObjetos()` | スクリプトが蓄積した要求をフレームの終わりに適用する。新しいオブジェクトを挿入し（その `RigidBody` を物理に登録する）、コライダーは 1 つだけでありボディにはコライダーが必要であることを守りながら保留中のコンポーネントを追加し、マークされたオブジェクトを破棄する。エディターまたはシーンがない場合はすべての要求を破棄する。新しいオブジェクトはバッチモードで挿入され、シーンのフラットビューはコンポーネントと削除を適用する前に一度だけ再構築される。親、対象オブジェクト、破棄するオブジェクトは `ObjetoHandle` で解決される。オブジェクトが先に削除された要求は、別のオブジェクトがそのアドレスを占めていても適用されない。 |
| `void esperarGuardadosUsuarioPendientes()` | 進行中の非同期保存のカウンターが 0 になるまで、呼び出し元のスレッドをブロックする。Play の停止時と、共有プールを停止する前に使われる。 |
| `bool cierreJuegoSolicitado()` | スクリプトがゲームの終了を要求したかどうかを、要求を消費せずに返す。 |
| `bool consumirSolicitudCierreJuego()` | ゲーム終了の要求があったかどうかを返し、同じアトミック操作でそれを消去する。 |
| `void fijarDeltaTimeSinEscala(float dt)` | スクリプトが読み取れるように、スケールなしの最後のフレームの長さをアトミックに保存する。 |
| `float obtenerEscalaTiempo()` | アトミックに読み取ったグローバルなタイムスケールを返す。 |
| `void fijarEscalaTiempoMotor(float escala)` | 0〜10 に制限したグローバルなタイムスケールを保存する。有限でない値の場合は 1 にする。 |
| `const EstadoPantallaCarga & estadoPantallaCarga()` | ロード画面の共有状態への参照を返す。 |
| `void fijarPantallaCargaVisibleMotor(bool visible)` | ロード画面を表示または非表示としてマークする。エンジンがシーンを読み込む間に使用する。 |
| `void reiniciarEstadoRuntimeV32()` | スクリプト実行の共有状態をリセットする。終了要求を消去し、タイムスケールを 1、スケールなしのデルタを 0 に戻し、デフォルトのロード画面を復元し、ウィンドウ変更マークをクリアする。 |
| `void capturarEstadoVentanaEditor()` | Play に入る際、ウィンドウのサイズ、全画面、垂直同期（およびウィンドウがない場合のメモリ上の値）のコピーを保存し、ウィンドウの変更マークをクリアする。 |
| `void restaurarEstadoVentanaEditorSiModificada()` | Play 中にいずれかのスクリプトがウィンドウを変更した場合、開始時にキャプチャしたウィンドウ状態とメモリ上の値を復元する。変更がなかった場合は何もしない。 |

### [`Behaviour/ScriptGameObject.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObject.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `float posicionEje(const void * objeto,int eje)` | オブジェクトの `Transform` のローカル位置の成分 `eje`（0 X、1 Y、2 Z）を返す。オブジェクトが null の場合や `Transform` を持たない場合は 0 を返す。 |
| `Transform * transformDe(void * objeto)` | 指定された `GameObject` の `Transform` コンポーネントを返す。ポインタが null の場合やそれを持たない場合は `nullptr` を返す。 |
| `void sincronizarFisicaSubarbol(Entity * raiz)` | エンティティとその子を再帰的に走査し、各 `RigidBody` について `syncGameObjectToPhysics` でオブジェクトの変換を物理ボディにコピーする。 |
| `void fijarPosicion(void * objeto,float x,float y,float z)` | 現在の値との差が 1e-6 を超える場合にオブジェクトのローカル位置を設定し、オブジェクトとその子孫の物体を物理と同期する。 |
| `void fijarEscala(void * objeto,float x,float y,float z)` | 現在の値との差が 1e-6 を超える場合にオブジェクトのローカルスケールを設定し、オブジェクトとその子孫の物体を物理と同期する。 |
| `void fijarRotacionEjes(void * objeto,float angulo,float x,float y,float z)` | 変わる場合は、オブジェクトのローカル回転を軸 (x, y, z) 周りのラジアン単位の角度（度に変換する）として設定し、オブジェクトのサブツリーを物理と同期する。 |
| `void fijarRotacionCuaternionObjeto(void * objeto,float x,float y,float z,float w)` | クォータニオン (x, y, z, w) を正規化し、角度と軸に変換して `fijarRotacionEjes` で適用する。有限でない成分は無視し、ノルムや角度がほぼゼロの場合は単位回転を使う。 |
| `void fijarRotacionEulerObjeto(void * objeto,float pitchRad,float yawRad,float rollRad)` | ラジアン単位のオイラー角（ピッチ、ヨー、ロール）を内因性の Y-X-Z 順でクォータニオンに変換し、オブジェクトに適用する。有限でない値は無視する。 |
| `bool fijarVelocidadHorizontal(void * objeto,float x,float z)` | オブジェクトの `RigidBody` のワールド速度を X 軸と Z 軸で設定する。オブジェクトが物体を持たない場合や物体が操作を拒否した場合は `false` を返す。 |
| `bool saltar(void * objeto,float velocidad)` | ボディが接地している場合に限り、指定された垂直速度でオブジェクトの `RigidBody` にジャンプを適用する。ボディがない場合やジャンプできない場合は `false` を返す。 |
| `RigidBody * cuerpoDe(const void * objeto)` | 指し示されたオブジェクトの `RigidBody` を返す。ポインターが null の場合や物理ボディを持たない場合は `nullptr` を返す。 |
| `float masaObjeto(const void * objeto)` | オブジェクトの `RigidBody` の質量を返す。ボディがない場合は 0 を返す。 |
| `bool fijarMasaObjeto(void * objeto,float masa)` | オブジェクトの `RigidBody` の質量を設定する。物体を持たない場合や値が拒否された場合は `false` を返す。 |
| `bool usaGravedadObjeto(const void * objeto)` | オブジェクトの `RigidBody` が重力を使う場合は `true` を返す。ボディがない場合は `false` を返す。 |
| `bool fijarUsoGravedadObjeto(void * objeto,bool usar)` | オブジェクトの `RigidBody` の重力を有効または無効にする。物体を持たない場合は `false` を返す。 |
| `float escalaGravedadObjeto(const void * objeto)` | オブジェクトの `RigidBody` の重力スケール係数を返す。物体を持たない場合は 0 を返す。 |
| `bool fijarEscalaGravedadObjeto(void * objeto,float escala)` | オブジェクトの `RigidBody` の重力スケール係数を設定する。物体を持たない場合や値が拒否された場合は `false` を返す。 |
| `float friccionObjeto(const void * objeto)` | オブジェクトの `RigidBody` の摩擦を返す。物体を持たない場合は 0 を返す。 |
| `bool fijarFriccionObjeto(void * objeto,float friccion)` | オブジェクトの `RigidBody` の摩擦を設定する。物体を持たない場合や値が拒否された場合は `false` を返す。 |
| `bool freezeEje(const void * objeto,int eje,bool rotacion)` | `RigidBody` の指定した軸の回転（`rotacion` が真の場合）または位置が固定されているかどうかを返す。物体がない場合は `false` を返す。 |
| `bool fijarFreeze(void * objeto,bool x,bool y,bool z,bool rotacion)` | オブジェクトの `RigidBody` の回転（`rotacion` が真の場合）または位置を軸ごとに固定または解放する。物体を持たない場合は `false` を返す。 |
| `const char * etiquetaObjeto(const void * objeto)` | オブジェクトが存在する間有効な C 文字列としてオブジェクトのタグを返す。ポインターが null の場合は空文字列を返す。 |
| `bool tieneEtiqueta(const void * objeto,const char * etiqueta)` | オブジェクトが存在し、そのタグが指定されたものと等しい場合は `true` を返す。タグが null または空の場合は `false` を返す。 |
| `void * objetoDeCollider(const void * collider)` | 指す先の `Collider` を所有する `GameObject` を返す。コライダーが null の場合は `nullptr` を返す。 |
| `float rotacionEje(void * objeto,int indice)` | `Transform` の軸角度回転の成分 `indice` を返す。インデックス 0 はラジアンに変換した角度、1〜3 は軸の成分である。`Transform` がない場合は 0 を返す。 |
| `float escalaEje(void * objeto,int indice)` | `Transform` のローカルスケールの成分 `indice` を返す。オブジェクトが `Transform` を持たない場合は 1 を返す。 |
| `void imprimirConsola(const char * texto)` | テキストを `[script]` プレフィックスと改行付きで、バッファをフラッシュせずに `std::cout` に書き込み、モジュール `Script` の情報レベルの診断イベントとして記録する。null のテキストは無視する。 |
| `EmisorParticulas * emisorDe(const void * objeto)` | オブジェクトの `EmisorParticulas` コンポーネントを返す。持たない場合は `nullptr` を返す。 |
| `bool emisorActivoObjeto(const void * objeto)` | オブジェクトのパーティクルエミッターがアクティブな場合は `true` を返す。エミッターを持たない場合は `false` を返す。 |
| `bool emisorEstablecerActivoObjeto(void * objeto,bool activo)` | オブジェクトのパーティクルエミッターを有効または無効にする。エミッターを持たない場合は `false` を返す。 |
| `bool emisorFijarTasaObjeto(void * objeto,int cantidadPorSegundo)` | 毎秒放出するパーティクルの数を設定し、負の値は 0 に制限する。オブジェクトがエミッターを持たない場合は `false` を返す。 |
| `bool emisorEmitirRafagaObjeto(void * objeto,int cantidad)` | 注入されたパーティクルシステムで、オブジェクトのグローバルな位置と回転から `cantidad` 個のパーティクルをただちに放出する。少なくとも 1 つ放出された場合は `true` を返す。エミッター、システム、グローバルな変換が欠けている場合、または数が正でない場合は `false` を返す。 |
| `Animador2D * animador2DDe(void * objeto)` | オブジェクトの `Animador2D` コンポーネントを返す。ない場合は `nullptr` を返す。 |
| `bool animador2DFijarRangoObjeto(void * objeto,int primerFrame,int ultimoFrame,float fps,bool bucle)` | オブジェクトの `Animador2D` をフレームの範囲（最初のフレームは最小 0 に制限）、fps、ループで設定し、現在のフレームをオブジェクトに適用する。アニメーターがない場合、または `fps` が有限かつ正でない場合は `false` を返す。 |
| `bool animador2DReproducirObjeto(void * objeto,bool reproduciendo)` | オブジェクトの `Animador2D` を再生または一時停止し、現在のフレームを適用する。アニメーターがない場合は `false` を返す。 |
| `bool animador2DReiniciarObjeto(void * objeto)` | オブジェクトの `Animador2D` を最初のフレームにリセットして適用する。アニメーターがない場合は `false` を返す。 |
| `bool spriteFijarTinteObjeto(void * objeto,float r,float g,float b,float a)` | オブジェクトの `SpriteRenderer` の RGBA ティントを設定する。スプライトを持たない場合やいずれかの成分が有限でない場合は `false` を返す。 |
| `bool spriteFijarFlipXObjeto(void * objeto,bool flip)` | オブジェクトの `SpriteRenderer` の水平反転を有効または無効にする。スプライトを持たない場合は `false` を返す。 |
| `bool spriteFijarTexturaObjeto(void * objeto,const char * ruta)` | 指定されたパスをプロジェクトに対する絶対パスに変換したテクスチャを `SpriteRenderer` に割り当てる。パスが空の場合はテクスチャを除去する。スプライトがない場合やパスが null の場合は `false` を返す。 |
| `bool estaActivoObjeto(const void * objeto)` | オブジェクトが階層内でアクティブ（自身とすべての祖先）である場合は `true` を返す。null の場合は `false` を返す。 |
| `void propagarDuenoActivoRigidBodies(GameObject * nodo)` | オブジェクトとその子を再帰的に走査し、各 `RigidBody` に所有者が階層内でアクティブかどうかを伝える。 |
| `void fijarActivoObjeto(void * objeto,bool activo)` | オブジェクトを有効または無効にし、新しいアクティブ状態をそのサブツリーの `RigidBody` に伝播する。 |
| `bool materialFijarDifusoObjeto(void * objeto,float r,float g,float b)` | オブジェクトの `Material` のディフューズ RGB 色を設定する。マテリアルがない場合やいずれかの成分が有限でない場合は `false` を返す。 |
| `bool materialFijarEmisionObjeto(void * objeto,float r,float g,float b)` | オブジェクトの `Material` のエミッション RGB 色を設定する。マテリアルがない場合やいずれかの成分が有限でない場合は `false` を返す。 |
| `AnimadorTransform * animadorTransformDe(void * objeto)` | オブジェクトの `AnimadorTransform` コンポーネントを返す。ない場合は `nullptr` を返す。 |
| `bool animadorClipObjeto(void * objeto,const char * rutaClip)` | 指定されたパスのクリップを `AnimadorTransform` に割り当てる。クリップが読み込まれた場合、またはパスが空の場合は `true` を返し、アニメーターがない場合、パスが null の場合、またはクリップを読み込めなかった場合は `false` を返す。 |
| `bool animadorReproducirObjeto(void * objeto)` | オブジェクトの `AnimadorTransform` を再生状態にする。アニメーターがない場合は `false` を返す。 |
| `bool animadorPausarObjeto(void * objeto)` | オブジェクトの `AnimadorTransform` を一時停止する。アニメーターがない場合は `false` を返す。 |
| `bool animadorReiniciarObjeto(void * objeto)` | オブジェクトの `AnimadorTransform` をリセットし、現在のポーズを適用する。アニメーターがない場合は `false` を返す。 |
| `AnimadorEsqueletico * animadorEsqueleticoDe(void * objeto)` | オブジェクトの `AnimadorEsqueletico` コンポーネントを返す。ない場合は `nullptr` を返す。 |
| `bool esqueletoReproducirClipObjeto(void * objeto,const char * nombreClip,float duracionBlend,bool bucle)` | `AnimadorEsqueletico` で、その名前のクリップを `duracionBlend` 秒のブレンドと任意のループで再生する。アニメーターがない場合や名前が null の場合は `false` を返す。 |
| `bool esqueletoFijarVelocidadObjeto(void * objeto,float velocidad)` | `AnimadorEsqueletico` の再生速度を設定する。アニメーターがない場合や、速度が負または有限でない場合は `false` を返す。 |
| `bool esqueletoPausarObjeto(void * objeto)` | オブジェクトの `AnimadorEsqueletico` を一時停止する。アニメーターがない場合は `false` を返す。 |
| `bool esqueletoReanudarObjeto(void * objeto)` | オブジェクトの `AnimadorEsqueletico` を再開する。アニメーターがない場合は `false` を返す。 |
| `bool camaraFijarFovObjeto(void * objeto,float fovGrados)` | オブジェクトの `CameraComponent` の視野角（度）を 5 から 140 の範囲に制限して設定する。カメラがない場合、または値が有限でない場合は `false` を返す。 |
| `float camaraObtenerFovObjeto(const void * objeto)` | オブジェクトのカメラの視野角（度）を返す。カメラがない場合は 45 を返す。 |
| `bool camaraFijarNearPlaneObjeto(void * objeto,float nearPlane)` | オブジェクトのカメラのニア面を 0.001 から 50 の範囲に制限して設定する。カメラがない場合、または値が有限でない場合は `false` を返す。 |
| `float camaraObtenerNearPlaneObjeto(const void * objeto)` | オブジェクトのカメラのニア面を返す。カメラがない場合は 0.1 を返す。 |
| `bool modeloFijarCapaDibujoObjeto(void * objeto,int capa)` | オブジェクトの `Model` の描画レイヤー（0 ワールド、1 前景、2 3D オーバーレイ）を、値を 0 から 2 に制限して設定する。モデルがない場合は `false` を返す。 |
| `int modeloObtenerCapaDibujoObjeto(const void * objeto)` | オブジェクトの `Model` の描画レイヤーを返す。モデルがない場合は 0 を返す。 |
| `bool camaraFijarNearPrimerPlanoObjeto(void * objeto,float nearPlane)` | オブジェクトのカメラの前景レイヤーに使われるニア面を設定する。カメラがない場合、または値が有限でない場合は `false` を返す。 |
| `float camaraObtenerNearPrimerPlanoObjeto(const void * objeto)` | オブジェクトのカメラの前景のニア面を返す。カメラがない場合は 0.005 を返す。 |
| `bool camaraFijarFovPrimerPlanoObjeto(void * objeto,float fovGrados)` | オブジェクトのカメラの前景レイヤーに使われる視野角（度）を設定する。カメラがない場合、または値が有限でない場合は `false` を返す。 |
| `float camaraObtenerFovPrimerPlanoObjeto(const void * objeto)` | オブジェクトのカメラの前景の視野角を返す。カメラがない場合は 60 を返す。 |
| `void fijarEtiquetaObjeto(void * objeto,const char * etiqueta)` | オブジェクトにタグを割り当てる。null ポインターは空のタグを割り当てる。 |
| `bool rigidBodyFijarActivoObjeto(void * objeto,bool activo)` | オブジェクトの `RigidBody` を有効または無効にする。ボディがない場合は `false` を返す。 |
| `bool rigidBodyEstaActivoObjeto(const void * objeto)` | オブジェクトの `RigidBody` がアクティブであれば `true` を返し、ボディがない場合は `false` を返す。 |
| `bool materialRegionFijarDifusoObjeto(void * objeto,const char * region,float r,float g,float b)` | `Materiales` コンポーネントの指定した領域のマテリアルのディフューズ色を設定する。コンポーネントがない場合、領域が null の場合、または存在しない場合は `false` を返す。 |
| `bool materialRegionFijarEmisionObjeto(void * objeto,const char * region,float r,float g,float b)` | `Materiales` コンポーネントの指定した領域のマテリアルのエミッション色を設定する。コンポーネントがない場合、領域が null の場合、または存在しない場合は `false` を返す。 |
| `bool terrenoYMundoALocal(const void * objeto,float wx,float wz,const Terreno * & terrenoOut,glm::mat4 & modeloOut,glm::vec3 & localOut)` | オブジェクトの `Terreno`、そのグローバルなモデル行列、およびローカル座標に変換したワールドの点 (wx, 0, wz) を取得し、出力パラメータに書き込む。オブジェクトがデータ付きの地形を持たない場合、座標が有限でない場合、または行列が逆行列を持たない場合は `false` を返す。 |
| `float terrenoObtenerAlturaObjeto(const void * objeto,float x,float z)` | ワールドの点 (x, z) におけるオブジェクトの地形の高さをワールド座標で返す。計算できない場合は 0 を返す。 |
| `bool terrenoObtenerNormalObjeto(const void * objeto,float x,float z,float * outNx,float * outNy,float * outNz)` | ワールドの点 (x, z) におけるオブジェクトの地形の正規化されたワールド法線を出力ポインタに書き込む。縮退した場合は (0, 1, 0) を使う。計算できない場合は `false` を返す。 |
| `bool terrenoEsHuecoObjeto(const void * objeto,float x,float z)` | オブジェクトの地形がワールドの点 (x, z) に穴を持つ場合は `true` を返す。持たない場合や計算できない場合は `false` を返す。 |
| `int terrenoObtenerCapaDominanteObjeto(const void * objeto,float x,float z)` | ワールドの点 (x, z) におけるオブジェクトの地形の支配的なテクスチャレイヤーのインデックスを返す。計算できない場合は -1 を返す。 |
| `bool animSetBoolObjeto(void * objeto,const char * parametro,bool valor)` | オブジェクトに存在する各アニメーター（`Animador2D`、`AnimadorTransform`、`AnimadorEsqueletico`）に指定された論理パラメータを設定する。少なくとも 1 つが受け取った場合は `true` を返す。 |
| `bool animSetIntObjeto(void * objeto,const char * parametro,int valor)` | オブジェクトに存在する各アニメーターに指定された整数パラメータを設定する。少なくとも 1 つが受け取った場合は `true` を返し、名前が空の場合、またはアニメーターがない場合は `false` を返す。 |
| `bool animSetFloatObjeto(void * objeto,const char * parametro,float valor)` | オブジェクトに存在する各アニメーターに指定された実数パラメータを設定する。少なくとも 1 つが受け取った場合は `true` を返し、名前が空の場合、値が有限でない場合、またはアニメーターがない場合は `false` を返す。 |
| `bool animTriggerObjeto(void * objeto,const char * parametro)` | オブジェクトに存在する各アニメーターで指定されたトリガーを発火させる。少なくとも 1 つが受け取った場合は `true` を返す。 |
| `const char * animEstadoActualObjeto(const void * objeto)` | グラフを持つ最初のアニメーター（`Animador2D`、`AnimadorTransform` または `AnimadorEsqueletico`）のアニメーショングラフの現在の状態名を、スレッドローカルなバッファに格納して返す。ない場合は空文字列を返す。 |
| `auto tablaApi_PosicionX(const void * o)` | オブジェクトのローカル位置の X 座標を返す API テーブルのエントリ。 |
| `auto tablaApi_PosicionY(const void * o)` | オブジェクトのローカル位置の Y 座標を返す API テーブルのエントリ。 |
| `auto tablaApi_PosicionZ(const void * o)` | オブジェクトのローカル位置の Z 座標を返す API テーブルのエントリ。 |
| `auto tablaApi_RotacionAngulo(const void * o)` | オブジェクトのローカル回転の角度をラジアンで返す API テーブルのエントリ。 |
| `auto tablaApi_RotacionEjeX(const void * o)` | オブジェクトのローカル回転軸の X 成分を返す API テーブルのエントリ。 |
| `auto tablaApi_RotacionEjeY(const void * o)` | オブジェクトのローカル回転軸の Y 成分を返す API テーブルのエントリ。 |
| `auto tablaApi_RotacionEjeZ(const void * o)` | オブジェクトのローカル回転軸の Z 成分を返す API テーブルのエントリ。 |
| `float posicionGlobalEje(const void * objeto,int eje)` | オブジェクトのグローバル位置の成分 `eje` を返す。null の場合やグローバル変換を持たない場合は 0 を返す。 |
| `float tablaApi_PosicionGlobalX(const void * o)` | オブジェクトのグローバル位置の X 座標を返す API テーブルのエントリ。 |
| `float tablaApi_PosicionGlobalY(const void * o)` | オブジェクトのグローバル位置の Y 座標を返す API テーブルのエントリ。 |
| `float tablaApi_PosicionGlobalZ(const void * o)` | オブジェクトのグローバル位置の Z 座標を返す API テーブルのエントリ。 |
| `void adelanteGlobalObjeto(const void * objeto,float * outX,float * outY,float * outZ)` | オブジェクトの前方向（ローカルの -Z）をワールド座標で正規化して出力ポインタに書き込む。オブジェクトまたは変換がない場合は (0, 0, -1) を書き込む。 |
| `bool emisorFijarDireccionObjeto(void * objeto,float x,float y,float z)` | オブジェクトのパーティクルエミッターの放出方向を設定する。エミッターを持たない場合は `false` を返す。 |
| `bool socketFijarHuesoObjeto(void * objeto,const char * nombreHueso)` | オブジェクトの `SocketHueso` コンポーネントに、アタッチするボーンの名前（null の場合は空）を割り当てる。コンポーネントを持たない場合は `false` を返す。 |
| `bool esqueletoPosicionHuesoObjeto(const void * objeto,const char * nombreHueso,float * outX,float * outY,float * outZ)` | オブジェクトの `AnimadorEsqueletico` の指定したボーンのワールド位置を出力ポインターに書き込む。名前が空の場合、アニメーターがない場合、またはボーンが存在しない場合は `false` を返す。 |
| `bool esqueletoTransformHuesoObjeto(const void * objeto,const char * nombreHueso,float * outPos3,float * outQuat4)` | 行列からスケールを取り除いて、指定したボーンのワールド位置（3 つの値）と正規化クォータニオン x, y, z, w としての回転（4 つの値）を書き込む。名前が空の場合、スケルタルアニメーターがない場合、またはボーンが存在しない場合は `false` を返す。 |
| `bool animadorFijarIgnorarRootMotionObjeto(void * objeto,bool ignorar)` | アニメーションのルートモーションを無視するかどうかをオブジェクトの `AnimadorEsqueletico` に指示する。アニメーターがない場合は `false` を返す。 |
| `bool animadorIgnoraRootMotionObjeto(const void * objeto)` | オブジェクトの `AnimadorEsqueletico` がルートモーションを無視する場合に `true` を返し、無視しない場合またはアニメーターがない場合は `false` を返す。 |
| `bool animadorFijarHuesosOcultosObjeto(void * objeto,const char * listaComas)` | カンマ区切りの非表示ボーンのリスト（null の場合は空）を `AnimadorEsqueletico` に割り当てる。アニメーターがない場合は `false` を返す。 |
| `bool animadorFijarOcultarHuesosEnSombrasObjeto(void * objeto,bool ocultar)` | 非表示のボーンをシャドウの描画時にも非表示にするかどうかを `AnimadorEsqueletico` に指示する。アニメーターがない場合は `false` を返す。 |
| `auto tablaApi_EscalaX(const void * o)` | オブジェクトの X 方向のローカルスケールを返す API テーブルのエントリ。 |
| `auto tablaApi_EscalaY(const void * o)` | オブジェクトの Y 方向のローカルスケールを返す API テーブルのエントリ。 |
| `auto tablaApi_EscalaZ(const void * o)` | オブジェクトの Z 方向のローカルスケールを返す API テーブルのエントリ。 |
| `auto tablaApi_PosicionCongelada(const void * o,int eje)` | 指定された軸で `RigidBody` の位置が固定されているかどうかを返す API テーブルのエントリ。 |
| `auto tablaApi_FijarFreezePosicion(void * o,bool x,bool y,bool z)` | オブジェクトの `RigidBody` の位置を軸ごとに固定または解除する API テーブルのエントリ。ボディがない場合は `false` を返す。 |
| `auto tablaApi_RotacionCongelada(const void * o,int eje)` | 指定された軸で `RigidBody` の回転が固定されているかどうかを返す API テーブルのエントリ。 |
| `auto tablaApi_FijarFreezeRotacion(void * o,bool x,bool y,bool z)` | オブジェクトの `RigidBody` の回転を軸ごとに固定または解除する API テーブルのエントリ。ボディがない場合は `false` を返す。 |
| `bool modeloBoundsLocalObjeto(const void * objeto,float * minX,float * minY,float * minZ,float * maxX,float * maxY,float * maxZ)` | オブジェクトの `Model` のローカルバウンディングボックスの最小点と最大点を出力ポインターに書き込む。モデルがない場合やボックスが利用できない場合は `false` を返す。 |
| `bool rigidBodyAplicarImpulsoObjeto(void * objeto,float x,float y,float z)` | オブジェクトの `RigidBody` の中心に線形の衝撃を加える。ボディがない場合やボディが拒否した場合は `false` を返す。 |
| `bool rigidBodyAplicarImpulsoEnPuntoObjeto(void * objeto,float ix,float iy,float iz,float px,float py,float pz)` | オブジェクトの `RigidBody` のワールド座標の点 (px, py, pz) に衝撃 (ix, iy, iz) を加える。ボディがない場合やボディが拒否した場合は `false` を返す。 |
| `bool rigidBodyAplicarTorqueObjeto(void * objeto,float x,float y,float z)` | オブジェクトの `RigidBody` にトルクを加える。ボディがない場合やボディが拒否した場合は `false` を返す。 |
| `bool rigidBodyFijarVelocidadLinealObjeto(void * objeto,float x,float y,float z)` | オブジェクトの `RigidBody` の線速度を設定する。ボディがない場合やボディが拒否した場合は `false` を返す。 |
| `bool rigidBodyObtenerVelocidadLinealObjeto(const void * objeto,float * outX,float * outY,float * outZ)` | オブジェクトの `RigidBody` の線速度を出力ポインタに書き込む。ボディがない場合や読み取れなかった場合は `false` を返す。 |
| `bool rigidBodyFijarVelocidadAngularObjeto(void * objeto,float x,float y,float z)` | オブジェクトの `RigidBody` の角速度を設定する。ボディがない場合やボディが拒否した場合は `false` を返す。 |
| `bool rigidBodyObtenerVelocidadAngularObjeto(const void * objeto,float * outX,float * outY,float * outZ)` | オブジェクトの `RigidBody` の角速度を出力ポインタに書き込む。ボディがない場合や読み取れなかった場合は `false` を返す。 |
| `bool materialFijarOpacidadObjeto(void * objeto,float opacidad)` | オブジェクトの `Material` の不透明度を設定する。マテリアルがない場合や値が有限でない場合は `false` を返す。 |
| `bool materialFijarModoTransparenciaObjeto(void * objeto,int modo,float umbralRecorte)` | `Material` の透明モード（0 不透明、1 アルファカットアウト、2 透明）とアルファカットアウトのしきい値を設定する。マテリアルがない場合、モードが 0 から 2 の範囲外の場合、またはしきい値が有限でない場合は `false` を返す。 |
| `bool materialFijarUvOffsetObjeto(void * objeto,float u,float v)` | オブジェクトの `Material` の UV オフセットを設定する。マテリアルがない場合やいずれかの値が有限でない場合は `false` を返す。 |
| `bool materialFijarUvScaleObjeto(void * objeto,float u,float v)` | オブジェクトの `Material` の UV スケールを設定する。マテリアルがない場合やいずれかの値が有限でない場合は `false` を返す。 |
| `bool materialFijarShaderObjeto(void * objeto,const char * rutaFragment,const char * rutaVertex)` | プロジェクトを基準に絶対パスに変換したフラグメント shader と頂点 shader のパスを `Material` に割り当てる。null または空のパスは、そのステージをエンジンの標準 shader に戻す。マテリアルがない場合は `false` を返す。 |
| `bool materialRegionFijarOpacidadObjeto(void * objeto,const char * region,float opacidad)` | `Materiales` コンポーネントの指定した領域のマテリアルの不透明度を設定する。領域が存在しない場合、null の場合、または値が有限でない場合は `false` を返す。 |
| `bool materialRegionFijarUvOffsetObjeto(void * objeto,const char * region,float u,float v)` | `Materiales` コンポーネントの指定した領域のマテリアルの UV オフセットを設定する。領域が存在しない場合、null の場合、またはいずれかの値が有限でない場合は `false` を返す。 |
| `bool materialRegionFijarUvScaleObjeto(void * objeto,const char * region,float u,float v)` | `Materiales` コンポーネントの指定した領域のマテリアルの UV スケールを設定する。領域が存在しない場合、null の場合、またはいずれかの値が有限でない場合は `false` を返す。 |
| `int modeloCantidadVerticesObjeto(const void * objeto)` | オブジェクトの `Model` の頂点数を返す。モデルがない場合は 0 を返す。 |
| `int modeloLeerVerticesObjeto(const void * objeto,float * outXyz,int maxVertices)` | オブジェクトの `Model` の XYZ 位置を最大 `maxVertices` 個まで `outXyz` にコピーし、コピーした数を返す。モデルがない場合、バッファーが null の場合、または `maxVertices` が正でない場合は 0 を返す。 |
| `bool modeloActualizarVerticesObjeto(void * objeto,const float * xyz,int cantidadVertices,bool recalcularNormales)` | オブジェクトの `Model` の頂点のローカル位置を `xyz` のもので置き換える。必要に応じて共有メッシュを複製し、要求があれば法線を再計算して、GPU に再アップロードする。モデルがない場合、バッファーが null の場合、数が正でない場合、またはモデルが更新を拒否した場合は `false` を返す。 |

### [`Behaviour/ScriptGameObjectDetalle.h`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectDetalle.h)

#### `struct MotorScript::ScriptGameObjectDetalle::AltaPendiente`

フレームの終わりにシーンへ入るのを待つ、スクリプトが作成したオブジェクト。新しい `GameObject` を所有し、挿入先の親(シーンのオブジェクト、または同じキューの先のエントリ)の `ObjetoHandle` を保持する。処理時に handle が解決できない場合はルートに入る。

#### `struct MotorScript::ScriptGameObjectDetalle::ComponentePendiente`

フレームの終わりに適用されるのを待つ、スクリプトが追加したコンポーネント。対象の `GameObject`、その `ObjetoHandle`、それまで所有するコンポーネントを持つ。処理時は handle がまだ同じオブジェクトに解決される場合にのみ適用される。

#### `struct MotorScript::ScriptGameObjectDetalle::BajaPendiente`

スクリプトがフレームの終わりに破棄するようマークしたオブジェクト。アドレスと `ObjetoHandle` を持つ。処理時、その handle が解決するオブジェクトがまだシーンにあれば削除される。

#### `struct MotorScript::GuardiaHiloScript`

スクリプトテーブルの関数のためのテンプレートラッパー。その `llamar` はメインスレッドからのみ関数を呼び出し、他のスレッドでは戻り値の型の中立値を返す。マクロ `SOLO_HILO_PRINCIPAL` がこのラッパーへのポインタを取得する。

| 関数 | 説明 |
|---|---|
| `static R llamar(A...args)` | メインスレッドで実行されている場合は、ラップした関数を指定した引数で呼び出す。別のスレッドでは呼び出さず、中立値（0、`false`、`nullptr`、または空文字列）を返す。 |

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `const char * nombreDelObjeto(const void * objeto)` | 指す先の `GameObject` の名前（`inputName`）を返す。ポインターが null の場合は空文字列を返す。 |
| `inline ObjetoHandle handleDe(const GameObject * objeto)` | オブジェクトの `ObjetoHandle` を返す。null の場合は無効な handle を返す。 |
| `inline bool mismoObjeto(GameObject * guardado,ObjetoHandle handle,const GameObject * objeto)` | 生存中のオブジェクト `objeto` が要求の保持する内容と一致するか、つまりアドレスと handle が同じかどうかを示す。 |
| `int serviciosReproducirSonido(const char * ruta,float volumen,bool bucle)` | `ruta`（相対パスの場合はプロジェクトの assets のルートに対して解決する）のオーディオファイルを指定された音量とループで再生し、handle をスクリプトのサウンドとして登録する。handle を返し、オーディオエンジンがない場合、パスが null の場合、または再生できなかった場合は -1 を返す。 |
| `int serviciosReproducirSonidoEn(const char * ruta,float x,float y,float z,float volumen,bool bucle)` | オーディオファイルをワールドの位置 (x, y, z) で空間サウンドとして再生し、その handle を登録する。handle を返し、オーディオエンジンがない場合、パスが null の場合、または再生できなかった場合は -1 を返す。 |
| `int serviciosReproducirSonidoEnConAtenuacion(const char * ruta,float x,float y,float z,float volumen,bool bucle,float distMin,float rolloff,float distMax)` | 最小距離、減衰係数、最大距離で設定した減衰を伴い、オーディオファイルを (x, y, z) で空間サウンドとして再生し、その handle を登録する。handle を返し、オーディオエンジンがない場合やパスが null の場合は -1 を返す。 |
| `void serviciosDetenerSonido(int handle)` | オーディオエンジン内でその handle のサウンドが存在すれば停止し、スクリプトのサウンドリストから除去する。 |
| `void serviciosVolumenEfectos(float volumen)` | オーディオエンジンがあれば、効果音バスの音量を設定する。 |
| `void serviciosFijarVolumenSonido(int handle,float volumen)` | オーディオエンジンがあり handle が負でない場合、その handle のサウンドの音量を設定する。 |
| `void serviciosFijarPosicionSonido(int handle,float x,float y,float z)` | オーディオエンジンがあり handle が負でない場合、その handle の空間サウンドを位置 (x, y, z) に移動する。 |
| `void serviciosFijarAtenuacionSonido(int handle,float distMin,float rolloff,float distMax)` | オーディオエンジンがあり handle が負でない場合、その handle のサウンドの最小距離、減衰係数、最大減衰距離を変更する。 |
| `void serviciosCerrarJuego()` | ゲーム終了要求をアトミックにマークする。メインループは `cierreJuegoSolicitado` でこれを確認する。 |
| `int serviciosVentanaAncho()` | ウィンドウの幅を返す。ウィンドウがない場合はメモリ上に保存された幅（デフォルトは 1280）を返す。 |
| `int serviciosVentanaAlto()` | ウィンドウの高さを返す。ウィンドウがない場合はメモリ上に保存された高さ（デフォルトは 720）を返す。 |
| `bool serviciosVentanaFijarResolucion(int ancho,int alto)` | ウィンドウの解像度（ウィンドウがない場合はメモリ上の値）を変更し、Play 中にウィンドウが変更されたとマークする。サイズが 320x240 未満の場合やウィンドウが変更を拒否した場合は `false` を返す。 |
| `bool serviciosVentanaPantallaCompleta()` | ウィンドウがフルスクリーンかどうかを返す。ウィンドウがない場合はメモリ上の値を返す。 |
| `bool serviciosVentanaFijarPantallaCompleta(bool activo)` | フルスクリーン（ウィンドウがない場合はメモリ上の値）を有効または無効にし、Play 中にウィンドウが変更されたとマークする。ウィンドウの結果を返し、ウィンドウがない場合は `true` を返す。 |
| `bool serviciosVentanaVsync()` | 垂直同期が有効かどうかを返す。ウィンドウがない場合はメモリ上の値を返す。 |
| `bool serviciosVentanaFijarVsync(bool activo)` | 垂直同期（ウィンドウがない場合はメモリ上の値）を有効または無効にし、Play 中にウィンドウが変更されたとマークする。ウィンドウの結果を返し、ウィンドウがない場合は `true` を返す。 |
| `void serviciosFijarEscalaTiempo(float escala)` | `fijarEscalaTiempoMotor` を介してグローバルなタイムスケールを設定する。値は 0〜10 に制限される。 |
| `float serviciosEscalaTiempo()` | 現在のグローバルなタイムスケールを返す。 |
| `float serviciosDeltaTimeSinEscala()` | タイムスケールを適用しない直前のフレームの長さを秒単位で、アトミックに読み取って返す。 |
| `int serviciosCantidadObjetosPorEtiqueta(const char * etiqueta)` | そのタグを持ち、破棄マークの付いていないオブジェクトの数を返す。 |
| `int serviciosCantidadObjetosPorNombre(const char * nombre)` | その名前を持ち、破棄マークの付いていないオブジェクトの数を返す。 |
| `bool serviciosInterfazNativaEstablecerAlfaGrupo(void * interfaz,const char * idWidget,float alfa)` | 指定された要素、または id が空か Canvas 名と一致する場合は Canvas 自身のグループ透明度を 0〜1 に制限して設定し、`GrupoUI` を持たない場合は追加する。値が有限でない場合や対象が存在しない場合は `false` を返す。 |
| `float serviciosInterfazNativaAlfaGrupo(const void * interfaz,const char * idWidget)` | 指定された要素（id が空の場合は Canvas）のグループ透明度を 0〜1 に制限して返す。存在しない場合や `GrupoUI` を持たない場合は 1 を返す。 |
| `float serviciosInterfazNativaValor(const void * interfaz,const char * idWidget)` | 指定されたコントロールの値を返す。スライダーの値、チェックボックスがチェック済みなら 1、そうでなければ 0、ドロップダウンの選択インデックスである。存在しない場合やコントロールでない場合は 0 を返す。 |
| `bool serviciosInterfazNativaFijarValor(void * interfaz,const char * idWidget,float valor)` | 指定されたコントロールの値を設定する。スライダーでは範囲に制限し、チェックボックスでは 0.5 以上でチェック済みとし、ドロップダウンでは丸めて制限したインデックスとする。値が有限でない場合や要素がコントロールでない場合は `false` を返す。 |
| `bool serviciosInterfazNativaMarcado(const void * interfaz,const char * idWidget)` | 指定された要素の `CasillaUI` がチェックされているかどうかを返す。存在しない場合は `false` を返す。 |
| `bool serviciosInterfazNativaFijarMarcado(void * interfaz,const char * idWidget,bool marcado)` | 指定された要素の `CasillaUI` をチェックまたはチェック解除する。存在しない場合は `false` を返す。 |
| `int serviciosInterfazNativaIndiceSeleccionado(const void * interfaz,const char * idWidget)` | 指定された要素の `DesplegableUI` の選択インデックスを返す。存在しない場合は -1 を返す。 |
| `bool serviciosInterfazNativaFijarIndiceSeleccionado(void * interfaz,const char * idWidget,int indice)` | `DesplegableUI` の選択インデックスをオプションの範囲に制限して設定する。要素がドロップダウンを持たない場合は `false` を返す。 |
| `bool serviciosInterfazNativaFijarOpciones(void * interfaz,const char * idWidget,const char * opcionesSaltoLinea)` | `DesplegableUI` のオプションを、テキストの空でない行（改行で区切り、末尾の `\r` を除去する）で置き換え、選択インデックスを再制限する。ドロップダウンがない場合やテキストが null の場合は `false` を返す。 |
| `bool serviciosInterfazNativaValorCambio(const void * interfaz,const char * idWidget)` | Canvas の指定されたコントロールの値が現在のフレームで変わったかどうかを返す。Canvas がない場合や id が null の場合は `false` を返す。 |
| `void serviciosPantallaCargaFijarActiva(bool activa)` | 共有状態においてロード画面を有効または無効にする。 |
| `void serviciosPantallaCargaFijarImagen(const char * rutaImagen)` | ロード画面の状態に、511 文字に切り詰めた画像の絶対パスを保存する。null または空のパスは画像を除去する。 |
| `void serviciosPantallaCargaFijarTexto(const char * texto)` | 255 文字に切り詰めたロード画面のテキストを保存する。null ポインタの場合はテキストを空にする。 |
| `void serviciosPantallaCargaFijarColorFondo(float r,float g,float b,float a)` | ロード画面の背景色 RGBA を、各チャンネルを 0〜1 に制限して設定する。いずれかの値が有限でない場合は呼び出しを無視する。 |
| `bool serviciosPantallaCargaVisible()` | ロード画面が表示中かどうかを返す。 |
| `bool serviciosReproducirMusica(const char * ruta,float volumen,float fundido)` | パス（assets のルートからの相対パスまたは絶対パス）の音楽トラックを、指定された音量とフェードインで再生する。オーディオエンジンがない場合、パスが null の場合、または再生できなかった場合は `false` を返す。 |
| `bool serviciosReproducirMusicaBucle(const char * ruta,float volumen,float fundido,bool bucle)` | 指定された音楽トラックを、音量、フェード、およびオプションのループ付きで再生する。オーディオエンジンがない場合、パスが null の場合、または再生できなかった場合は `false` を返す。 |
| `const char * serviciosMusicaActual()` | 現在の音楽トラックのパスをスレッドローカル buffer にコピーして返す。オーディオエンジンがない場合や音楽が再生されていない場合は空文字列を返す。 |
| `bool serviciosMusicaSonando()` | 音楽が再生中であれば `true` を返す。オーディオエンジンがない場合は `false` を返す。 |
| `bool serviciosFijarEfectoPantalla(const char * nombre,float intensidad,float segundos)` | assets のルートに対して解決した fragment `nombre` で定義されるエフェクトを、`EfectosPantalla::global()` で有効化、フェード、またはオフにし、`segundos` で指定強度に到達させる。名前が null の場合や有効な fragment ファイルでない場合は `false` を返す。 |
| `float serviciosEfectoPantalla(const char * nombre)` | 指定された画面エフェクトの現在の強度を返す。名前が null の場合やエフェクトがオフの場合は 0 を返す。 |
| `bool serviciosFijarParametroEfectoPantalla(const char * nombre,int indice,float valor)` | 指定された画面エフェクトの 4 つのパラメータ（インデックス 0〜3、shader 内の `uParametros` の成分）のうち 1 つを設定する。名前が null の場合やレンダーが変更を拒否した場合は `false` を返す。 |
| `void serviciosQuitarEfectosPantalla()` | `EfectosPantalla::global()` のすべての画面エフェクトをオフにする。 |
| `void serviciosDetenerMusica(float fundido)` | オーディオエンジンがあれば、指定されたフェードアウトで音楽を停止する。 |
| `void serviciosVolumenMusica(float volumen)` | オーディオエンジンがあれば、音楽バスの音量（0〜1）を設定する。 |
| `void * serviciosObjetoPorNombre(const char * nombre)` | シーンレジストリのオブジェクトリストを先行順で走査し、その名前を持ち破棄マークの付いていない最初のオブジェクトを返す。シーンがない場合、名前が null の場合、または存在しない場合は `nullptr` を返す。 |
| `void * serviciosObjetoActivoPorNombre(const char * nombre)` | その名前を持ち、階層内でアクティブで、破棄マークの付いていない最初のオブジェクトを先行順で返す。存在しない場合は `nullptr` を返す。 |
| `void * serviciosObjetoPorId(int id)` | その id を持ち破棄マークの付いていない、シーンの線形ビュー内の最初のオブジェクトを返す。存在しない場合やシーンがない場合は `nullptr` を返す。`SceneRegistry::indicePorIdCoincideConVista()` が成り立つときはルートとマーク付きのオブジェクトを除いて `getObjectByID` で解決し、そうでなければ線形ビューを走査する。 |
| `void * serviciosObjetoPorEtiqueta(const char * etiqueta)` | レジストリのタグインデックスに基づいて、そのタグを持つ最初のオブジェクトを、破棄マーク付きのものを除いて返す。1 つもない場合は `nullptr` を返す。 |
| `bool serviciosTeclaSostiene(const char * tecla)` | キー（GLFW 名）が押し続けられているかどうかを返す。入力が注入されていない場合は `false` を返す。 |
| `bool serviciosTeclaPresionada(const char * tecla)` | キーが現在のフレームで押されたかどうかを返す。入力が注入されていない場合は `false` を返す。 |
| `bool serviciosTeclaSoltada(const char * tecla)` | キーが現在のフレームで離されたかどうかを返す。入力が注入されていない場合は `false` を返す。 |
| `float serviciosDeltaMouseX()` | フレーム中に累積したマウスの水平移動量をピクセル単位で返す。入力が注入されていない場合は 0 を返す。 |
| `float serviciosDeltaMouseY()` | フレーム中に累積したマウスの垂直移動量をピクセル単位で返す。入力が注入されていない場合は 0 を返す。 |
| `void serviciosFijarGravedadGlobal(float x,float y,float z)` | 物理ワールドの重力を設定し、開いているシーンのプロパティがあればそこにも保存する。 |
| `float serviciosGravedadGlobalEje(int eje)` | 指定された軸（0 は X、2 は Z、それ以外は Y）における物理ワールドの重力成分を返す。物理エンジンがない場合は (0, -1, 0) を返す。 |
| `void * serviciosCrearObjeto(const char * nombre,void * padre)` | 空の `GameObject` を作成し（要求された名前が null でも空でもなければ一意な名前にする）、フレームの終わりに `padre`（null の場合やシーンにない場合はルート）の下へ挿入するようキューに入れる。ポインタを即座に返し、エディターやシーンがない場合は `nullptr` を返す。 |
| `bool serviciosDestruirObjeto(void * objeto)` | マークを重複させずに、フレームの終わりに破棄するようオブジェクトをマークする。エディターやシーンがない場合、またはオブジェクトがシーンに属さない場合は `false` を返す。 |
| `void * serviciosClonarObjeto(const void * original,void * padre)` | オブジェクトをそのコンポーネントとサブツリーごと一意な名前でディープコピーし、フレームの終わりに `padre` の下へ挿入するようキューに入れる。コピーのルートを返し、元のオブジェクトがシーンにない場合、シーンのルートである場合、またはコピーに失敗した場合は `nullptr` を返す。 |
| `bool serviciosAgregarColliderEsfera(void * objeto,float radio)` | 指定半径の `EsfereCollider` を、フレームの終わりに追加するようキューに入れる。半径が有限かつ正でない場合、オブジェクトがシーンにない場合、`Transform` を持たない場合、またはすでに collider を持つ（またはキューに入っている）場合は `false` を返す。 |
| `bool serviciosAgregarColliderCubo(void * objeto,float radio)` | 指定サイズの均一な `CubeCollider` を、フレームの終わりに追加するようキューに入れる。サイズが有限かつ正でない場合、オブジェクトがシーンにない場合、`Transform` を持たない場合、またはすでに collider を持つ場合は `false` を返す。 |
| `bool serviciosAgregarColliderCaja(void * objeto,float hx,float hy,float hz)` | 半軸 (hx, hy, hz) の `CubeCollider` を、フレームの終わりに追加するようキューに入れる。いずれかの半軸が有限かつ正でない場合、オブジェクトがシーンにない場合、`Transform` を持たない場合、またはすでに collider を持つ場合は `false` を返す。 |
| `bool serviciosAgregarRigidBody(void * objeto,float masa)` | 指定された質量（負の値は 0、すなわち静的ボディになる）で、オブジェクトの既存の collider 上に `RigidBody` をキューに入れる。質量が有限でない場合、オブジェクトがシーンにない場合、collider を持たない場合、またはすでにボディを持つ場合は `false` を返す。 |
| `void * serviciosObjetoDeCollider(const void * collider)` | 指定された collider を所有する `GameObject` を返す。null の場合は `nullptr` を返す。 |
| `bool serviciosRaycast(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,float * distancia,float * px,float * py,float * pz,float * nx,float * ny,float * nz,void ** collider)` | 物理エンジンで原点から指定方向へ `alcance` までレイを飛ばし、結果を直前のヒットとして保存する。ヒットした場合は距離、点、法線、collider を null でないポインタに書き込む。ヒットがあった場合は `true` を返す。 |
| `bool serviciosRaycastCapas(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,unsigned int mascaraCapas,float * distancia,float * px,float * py,float * pz,float * nx,float * ny,float * nz,void ** collider)` | `serviciosRaycast` と同じだが、レイは `mascaraCapas` に含まれるレイヤーのボディにのみヒットする。ヒットがあった場合は `true` を返す。 |
| `bool serviciosRaycastIgnorando(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,unsigned int mascaraCapas,const void * ignorarObjeto,float * distancia,float * px,float * py,float * pz,float * nx,float * ny,float * nz,void ** collider)` | レイヤーでフィルタリングし、`ignorarObjeto` へのヒットを無視するレイを飛ばし、結果を直前のヒットとして保存して、そのデータを null でないポインタに書き込む。ヒットがあった場合は `true` を返す。 |
| `bool serviciosNavHornear(float minX,float minZ,float maxX,float maxZ,float tamCelda)` | 物理エンジンに問い合わせ、指定された XZ の矩形上に指定セルサイズで 2.5D ナビゲーショングリッドを生成する。物理がない場合やベイクに失敗した場合は `false` を返す。 |
| `int serviciosNavBuscarCamino(float ax,float ay,float az,float bx,float by,float bz,float * outPuntosXYZ,int maxPuntos)` | ナビゲーショングリッド上で A* により点 A から点 B への経路を探索し、連続する XYZ 点を最大 `maxPuntos` 個 `outPuntosXYZ` に書き込む。点の数を返し、有効なグリッドがない場合、buffer が null の場合、または経路がない場合は 0 を返す。 |
| `void limpiarNavGridServicios()` | スクリプトサービスが使用する 2.5D ナビゲーショングリッドを空にする。 |
| `unsigned int serviciosMascaraDeCapa(const char * nombre)` | `ConfigRendimiento` で設定された物理レイヤーの中から名前を検索し、そのビット（`1 << índice`）を返す。名前が null の場合や存在しない場合は 0 を返す。 |
| `bool serviciosCuerpoDormido(const void * objeto)` | オブジェクトの `RigidBody` の Bullet ボディが `ISLAND_SLEEPING` 状態であれば `true` を返す。ボディがない場合は `false` を返す。 |
| `bool serviciosDespertarCuerpo(void * objeto)` | オブジェクトの `RigidBody` の Bullet ボディを強制的にアクティブにする。ボディがない場合は `false` を返す。 |
| `const char * serviciosCalidadPerfil()` | `ConfigRendimiento` で有効な品質プロファイルの名前（`bajo`、`medio`、`alto`、または `personalizado`）を返す。 |
| `bool serviciosCalidadFijarPerfil(const char * perfil)` | その名前の品質プロファイルを、プロジェクトに保存せずに現在のパフォーマンス設定へ適用する。名前が null の場合やプロファイルに対応しない場合は `false` を返す。 |
| `float serviciosPuntoImpactoX()` | 直前のレイキャストの点の X 座標を返す。 |
| `float serviciosPuntoImpactoY()` | 直前のレイキャストの点の Y 座標を返す。 |
| `float serviciosPuntoImpactoZ()` | 直前のレイキャストの点の Z 座標を返す。 |
| `float serviciosNormalImpactoX()` | 直前のレイキャストの法線の X 成分を返す。 |
| `float serviciosNormalImpactoY()` | 直前のレイキャストの法線の Y 成分を返す。 |
| `float serviciosNormalImpactoZ()` | 直前のレイキャストの法線の Z 成分を返す。 |
| `float serviciosDistanciaImpacto()` | 直前のレイキャストの距離を返す。 |
| `void * serviciosInstanciarPrefab(const char * nombre,void * padre)` | エディターのライブラリからその名前の prefab をメモリ上にデシリアライズし、そのノードをフレームの終わりに `padre` の下へ挿入するようキューに入れる。インスタンスのルートを返し、エディター、シーン、ライブラリ、または prefab が欠けている場合や名前が空の場合は `nullptr` を返す。 |
| `const char ** serviciosListarPrefabs()` | ライブラリの prefab 名を、次の呼び出しまで有効な静的ストレージに保存し、`nullptr` で終端するポインタのリストとして返す。エディターやライブラリがない場合は `nullptr` を返す。 |
| `void * serviciosInterfazDeObjeto(const char * nombreObjeto)` | その名前のオブジェクトの `InterfaceComponent`（Web インターフェース）を、アクティブなオブジェクトを優先して返す。存在しない場合は `nullptr` を返す。 |
| `bool serviciosInterfazActiva(const void * interfaz)` | その handle の Web インターフェースがアクティブかどうかを返す。handle が null の場合は `false` を返す。 |
| `void serviciosInterfazEstablecerActiva(void * interfaz,bool activa)` | その handle の Web インターフェースを有効または無効にする。handle が null の場合は何もしない。 |
| `bool serviciosInterfazEstablecerEstado(void * interfaz,const char * jsonEstado)` | エンジンが Web インターフェースに渡す JSON の状態ツリーを置き換える。インターフェースの状態が注入されていない場合、テキストが null の場合、または有効な JSON オブジェクトでない場合は `false` を返す。 |
| `bool serviciosInterfazEstablecerValor(void * interfaz,const char * clave,const char * valorJson)` | Web インターフェースの状態のパス（JSON Pointer）に指定された JSON リテラルを設定し、中間のオブジェクトを作成する。インターフェースの状態、キー、または値が欠けている場合や値が無効な場合は `false` を返す。 |
| `const char * serviciosInterfazValor(void * interfaz,const char * rutaJson)` | Web インターフェースが指定されたパスでエンジンに返した値を、そのインターフェースの次回の読み取りまで有効な JSON テキストとして返す。存在しない場合は `nullptr` を返す。 |
| `void * serviciosInterfazNativaDeObjeto(const char * nombreObjeto)` | その名前のオブジェクトを含む `Canvas` 付きのオブジェクト（またはそれ自身）を、アクティブなオブジェクトを優先して返す。存在しない場合や Canvas 内にない場合は `nullptr` を返す。 |
| `bool serviciosInterfazNativaVisible(const void * interfaz)` | Canvas のオブジェクトが階層内でアクティブかどうかを返す。handle が null の場合は `false` を返す。 |
| `void serviciosInterfazNativaEstablecerVisible(void * interfaz,bool visible)` | handle のオブジェクトを有効または無効にし、その状態をサブツリーの `RigidBody` に伝播する。オブジェクトが `Canvas` を持たない場合は、`std::cerr` に警告を 1 回だけ出力する。 |
| `bool serviciosInterfazNativaEstablecerTexto(void * interfaz,const char * idWidget,const char * texto)` | 指定された要素のテキスト（要素自身のもの、またはボタンのようにテキストを持つ子孫のもの）を変更する。要素が存在しない場合、テキストを持たない場合、またはテキストが null の場合は `false` を返す。 |
| `bool serviciosInterfazNativaEstablecerVisibleWidget(void * interfaz,const char * idWidget,bool visible)` | Canvas の指定された要素のオブジェクトを有効または無効にする。存在しない場合は `false` を返す。 |
| `bool serviciosInterfazNativaBotonPulsado(void * interfaz,const char * idWidget)` | Canvas の指定されたボタンが現在のフレームで押されたかどうかを返す。Canvas がない場合や id が null の場合は `false` を返す。 |
| `bool serviciosBotonMouseSostiene(int boton)` | マウスボタン（GLFW のコード: 0 は左、1 は右、2 は中央）が押し続けられているかどうかを返す。入力が注入されていない場合は `false` を返す。 |
| `bool serviciosBotonMousePresionado(int boton)` | マウスボタンが現在のフレームで押されたかどうかを返す。入力が注入されていない場合は `false` を返す。 |
| `bool serviciosBotonMouseSoltado(int boton)` | マウスボタンが現在のフレームで離されたかどうかを返す。入力が注入されていない場合は `false` を返す。 |
| `void serviciosFijarCursorBloqueado(bool bloqueado)` | 入力が注入されている場合、ゲームモードでマウスカーソルをキャプチャまたは解放する。 |
| `bool serviciosCursorBloqueado()` | カーソルがキャプチャされているかどうかを返す。入力が注入されていない場合は `false` を返す。 |
| `bool serviciosInterfazNativaEstablecerTamanoWidget(void * interfaz,const char * idWidget,float w,float h)` | 指定された要素の `RectTransformUI` のサイズを設定する。存在しない場合、`RectTransformUI` を持たない場合、またはいずれかの値が有限でない場合は `false` を返す。 |
| `bool serviciosInterfazNativaEstablecerColorWidget(void * interfaz,const char * idWidget,float r,float g,float b,float a)` | 要素の表示 RGBA 色を設定する。パネル、画像、ボタンの通常色、テキストの色の順で優先する。存在しない場合、これらのコンポーネントをいずれも持たない場合、またはいずれかの値が有限でない場合は `false` を返す。 |
| `bool serviciosInterfazNativaEstablecerPosicionWidget(void * interfaz,const char * idWidget,float x,float y)` | 指定された要素の `RectTransformUI` の位置を設定する。存在しない場合、`RectTransformUI` を持たない場合、またはいずれかの値が有限でない場合は `false` を返す。 |
| `bool serviciosInterfazNativaBotonSobre(const void * interfaz,const char * idWidget)` | ポインタが Canvas の指定されたボタン上にあるかどうかを返す。Canvas がない場合や id が null の場合は `false` を返す。 |
| `bool serviciosInterfazNativaEstablecerTexturaWidget(void * interfaz,const char * idWidget,const char * ruta)` | 要素の `ImagenUI` に、絶対パスに変換したパスのテクスチャを割り当てる。パスが空の場合は除去する。要素が画像を持たない場合やパスが null の場合は `false` を返す。 |
| `bool serviciosFijarCamaraActiva(void * objetoCamara)` | 注入された callback を介して、指定された `CameraComponent` を持つオブジェクトをアクティブカメラにするようシーンに要求する。callback がない場合、オブジェクトが null の場合、またはシーンが拒否した場合は `false` を返す。 |
| `template<typename R> inline R valorNeutroScript()` | 型 `R` のニュートラルな値（デフォルト構築した値）を返す。特殊化により `const char*` では空文字列を、`void` では何も返さない。メインスレッド外で `GuardiaHiloScript` が使用する。 |
| `int serviciosObjetosPorEtiqueta(const char * etiqueta,void ** salida,int maxCantidad)` | そのタグを持ち破棄マークの付いていないオブジェクトを最大 `maxCantidad` 個 `salida` に書き込み、最大数を超えていても見つかった総数を返す。シーンがない場合やタグが null の場合は 0 を返す。 |
| `int serviciosObjetosPorNombre(const char * nombre,void ** salida,int maxCantidad)` | シーンを先行順で走査し、その名前を持ち破棄マークの付いていないオブジェクトを最大 `maxCantidad` 個 `salida` に書き込み、最大数を超えていても見つかった総数を返す。 |
| `float serviciosDistanciaEntreObjetos(const void * a,const void * b)` | 2 つのオブジェクトのグローバル位置間の 3D ユークリッド距離を返す。いずれかが null の場合やグローバル変換を持たない場合は 0 を返す。 |
| `const char * serviciosInterfazNativaListarWidgets(const void * interfaz)` | Canvas の要素名を改行区切りで、次の呼び出しまで有効なスレッドローカル buffer で返す。handle が null の場合は空文字列を返す。 |
| `bool serviciosAccionActiva(const char * nombre)` | 指定された入力アクションがアクティブかどうかを返す。入力が注入されていない場合や名前が null の場合は `false` を返す。 |
| `bool serviciosAccionPresionada(const char * nombre)` | 入力アクションが現在のフレームでアクティブになったかどうかを返す。 |
| `bool serviciosAccionSoltada(const char * nombre)` | 入力アクションが現在のフレームで非アクティブになったかどうかを返す。 |
| `float serviciosAccionValor(const char * nombre)` | 入力アクションのアナログ値を返す。入力が注入されていない場合や名前が null の場合は 0 を返す。 |
| `void serviciosAccionEje2D(const char * nombre,float * outX,float * outY)` | 指定された 2D 軸アクションの X と Y の値を出力ポインタに書き込む。入力が注入されていない場合は 0 を書き込む。 |
| `bool serviciosAccionDefinir(const char * nombre,int tipo)` | 指定された名前と種類（0 はデジタル、1 は 1D 軸、2 は 2D 軸。その他の値はデジタルとみなす）のアクションをアクションマップに定義する。入力がない場合、名前が空の場合、またはマップが拒否した場合は `false` を返す。 |
| `bool serviciosAccionAgregarBinding(const char * nombre,const char * dispositivo,const char * codigo,float escala,int componente)` | 名前で指定されたデバイス（空の場合はキーボード）、コード、スケール、軸成分を持つ binding をアクションに追加する。入力、名前、またはコードが欠けている場合、デバイスが認識されない場合、またはマップが拒否した場合は `false` を返す。 |
| `bool serviciosAccionReemplazarBindings(const char * nombre,const char * dispositivo,const char * codigo)` | アクションの binding を、指定されたデバイス（空の場合はキーボード）とコードを持つ 1 つの binding で置き換える。入力、名前、またはコードが欠けている場合、デバイスが認識されない場合、またはマップが拒否した場合は `false` を返す。 |
| `const char * serviciosAccionUltimaTeclaPresionada()` | フレーム内で最後に押されたキーまたはボタンの名前を、次の呼び出しまで有効な静的 buffer にコピーして返す。何もなかった場合や入力がない場合は空文字列を返す。 |
| `const char * serviciosAccionListarJson()` | JSON にシリアライズしたアクションマップを、次の呼び出しまで有効な静的 buffer で返す。入力が注入されていない場合は空のマップを返す。 |
| `bool serviciosAccionGuardarPerfil(const char * rutaOpcional)` | プレイヤーのカスタム binding を指定されたパスに、null または空の場合はデフォルトのプロファイルパスにディスク保存する。入力がない場合や書き込みに失敗した場合は `false` を返す。 |
| `bool serviciosAccionRestablecer()` | binding をプロジェクトのデフォルト値に戻す。入力がない場合や戻せなかった場合は `false` を返す。 |
| `void * serviciosInterfazGraficaDeObjeto(const char * nombreObjeto)` | その名前のオブジェクトの `InterfazGrafica` コンポーネントを、アクティブなオブジェクトを優先して返す。存在しない場合は `nullptr` を返す。 |
| `bool serviciosInterfazCapaActiva(const void * interfazGrafica,const char * idCapa)` | `InterfazGrafica` のその id のレイヤーがアクティブかどうかを返す。handle や id が null の場合、またはレイヤーが存在しない場合は `false` を返す。 |
| `bool serviciosInterfazCapaEstablecerActiva(void * interfazGrafica,const char * idCapa,bool activa)` | `InterfazGrafica` のその id のレイヤーを有効または無効にする。handle や id が null の場合、またはレイヤーが存在しない場合は `false` を返す。 |
| `bool serviciosInterfazEstadoFijar(void * interfazGrafica,const char * clave,const char * valorJson)` | `InterfazGrafica` の共有状態に、指定されたキーを指定された JSON リテラルで設定する。いずれかのパラメータが null の場合や状態が値を拒否した場合は `false` を返す。 |
| `const char * serviciosInterfazEstadoLeer(const void * interfazGrafica,const char * clave)` | `InterfazGrafica` の状態におけるキーの値を、次の呼び出しまで有効なスレッドローカル buffer にコピーして返す。handle やキーが null の場合は空文字列を返す。 |
| `bool serviciosInterfazCapaBotonPulsado(const void * interfazGrafica,const char * idCapa,const char * idWidget)` | `InterfazGrafica` のネイティブレイヤーの指定されたボタンが現在のフレームで押されたかどうかを返す。いずれかのパラメータが欠けている場合やレイヤーが存在しない場合は `false` を返す。 |
| `bool serviciosInterfazNativaBotonSostiene(const void * interfaz,const char * idWidget)` | いずれかのポインタ（マウスまたはタッチ）が Canvas の指定されたボタンを押し続けているかどうかを返す。Canvas がない場合や id が null の場合は `false` を返す。 |
| `bool serviciosInterfazCapaBotonSostiene(const void * interfazGrafica,const char * idCapa,const char * idWidget)` | `InterfazGrafica` のネイティブレイヤーの指定されたボタンが押し続けられているかどうかを返す。いずれかのパラメータが欠けている場合やレイヤーが存在しない場合は `false` を返す。 |
| `bool serviciosInterfazCapaBotonSobre(const void * interfazGrafica,const char * idCapa,const char * idWidget)` | ポインタが `InterfazGrafica` のネイティブレイヤーの指定されたボタン上にあるかどうかを返す。いずれかのパラメータが欠けている場合やレイヤーが存在しない場合は `false` を返す。 |
| `bool serviciosInterfazNativaAlgunBotonSostenido(const void * interfaz)` | Canvas のいずれかのボタンが押し続けられているかどうかを返す。Canvas がない場合は `false` を返す。 |
| `bool serviciosInterfazCapaAlgunBotonSostenido(const void * interfazGrafica,const char * idCapa)` | `InterfazGrafica` の指定されたネイティブレイヤーのいずれかのボタンが押し続けられているかどうかを返す。handle またはレイヤーが欠けている場合は `false` を返す。 |

### [`Behaviour/ScriptGameObjectServicios.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServicios.cpp)

#### `struct MotorScript::procesarPeticionesObjetos::LoteAltas`

`MotorScript::procesarPeticionesObjetos` のローカルガード。オブジェクトの追加を適用する間、シーンレジストリをバッチ読み込みにしておき、フラットビューはバッチを閉じるときに 1 回だけ再構築される。

| 関数 | 説明 |
|---|---|
| `explicit LoteAltas(SceneRegistry * e)` | レジストリを保持し、そのバッチ読み込みを開始する(`iniciarCargaLote`)。 |
| `~LoteAltas()` | レジストリのバッチ読み込みを閉じる(`finalizarCargaLote`)。 |
| `LoteAltas(const LoteAltas &) = delete` | 削除されたコピーコンストラクタ。`LoteAltas` はコピーできない。 |
| `LoteAltas & operator =(const LoteAltas &) = delete` | 削除されたコピー代入演算子。`LoteAltas` はコピーできない。 |

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void detenerSonidosScript()` | スクリプトが開始したすべてのサウンドをオーディオエンジンで停止し、そのハンドルのリストを空にする。 |
| `PropiedadesEscena * propiedadesAbiertas()` | 開いているシーンの `PropiedadesEscena` コンポーネントを返す。シーンレジストリがない場合は `nullptr` を返す。 |
| `float canal(const float * color,int indice)` | 指定された RGB カラーのチャンネル `indice`（0 赤、1 緑、2 青）を返す。ポインタが null の場合、またはインデックスが 0 から 2 の範囲外の場合は 0 を返す。 |
| `float serviciosLuzAmbiente(int indice)` | 開いているシーンの環境光の指定チャンネルを返す。シーンがない場合は 0 を返す。 |
| `void serviciosFijarLuzAmbiente(float r,float g,float b)` | 開いているシーンの環境光の色を設定する。シーンがない場合は何もしない。 |
| `bool serviciosNieblaActiva()` | 開いているシーンのフォグがアクティブかどうかを返す。シーンがない場合は `false` を返す。 |
| `void serviciosFijarNieblaActiva(bool activa)` | 開いているシーンのフォグを有効または無効にする。シーンがない場合は何もしない。 |
| `float serviciosColorNiebla(int indice)` | 開いているシーンのフォグ色の指定チャンネルを返す。シーンがない場合は 0 を返す。 |
| `void serviciosFijarColorNiebla(float r,float g,float b)` | 開いているシーンのフォグの色を設定する。シーンがない場合は何もしない。 |
| `float serviciosNieblaInicio()` | フォグが始まるカメラからの距離を返す。シーンがない場合は 0 を返す。 |
| `float serviciosNieblaFin()` | フォグが完全に覆うカメラからの距離を返す。シーンがない場合は 0 を返す。 |
| `void serviciosFijarDistanciaNiebla(float inicio,float fin)` | 開いているシーンのフォグの開始距離と終了距離を設定する。シーンがない場合は何もしない。 |
| `bool serviciosCargarEscena(const char * nombre)` | 注入されたシーンサービスに、その名前または id を持つシーンへの切り替えを要求する。名前が null の場合、サービスがない場合、または要求が拒否された場合は `false` を返す。 |
| `const char * serviciosEscenaActual()` | シーンサービスによる開いているシーンの名前を返す。ない場合は空文字列を返す。 |
| `int serviciosCantidadEscenas()` | プロジェクトのシーン数を返す。シーンサービスがない場合は 0 を返す。 |
| `const char * serviciosNombreEscena(int indice)` | その位置のシーン名を返す。範囲外の場合やサービスがない場合は空文字列を返す。 |
| `bool serviciosCargarEscenaIndice(int indice)` | そのインデックスのシーンへの切り替えを要求する。サービスがない場合や要求が拒否された場合は `false` を返す。 |
| `bool serviciosRecargarEscena()` | 開いているシーンを最初から再ロードするよう要求する。サービスがない場合や拒否された場合は `false` を返す。 |
| `const char * serviciosEscenaActualId()` | 開いているシーンの id を返す。ない場合は空文字列を返す。 |
| `int serviciosEscenaActualIndice()` | プロジェクトのリスト内における開いているシーンの位置を返す。サービスがない場合は -1 を返す。 |
| `bool serviciosExisteEscena(const char * nombre)` | シーンサービスにおいて、その名前または id のシーンが存在する場合は `true` を返す。 |
| `bool serviciosLlevarObjetoAEscena(void * objeto)` | 次回のシーン切り替えで移動するよう、オブジェクトとその子をマークする。オブジェクトが null の場合、サービスがない場合、または拒否された場合は `false` を返す。 |
| `bool serviciosMantenerObjetoEntreEscenas(void * objeto,bool mantener)` | オブジェクトをシーン間で永続するようマークまたはマーク解除する。オブジェクトが null の場合、サービスがない場合、または拒否された場合は `false` を返す。 |
| `bool serviciosEsObjetoPersistente(const void * objeto)` | オブジェクトがシーン間で永続するようマークされている場合は `true` を返す。 |
| `bool serviciosMantenerObjetoUnicoEntreEscenas(void * objeto,const char * clave)` | 一意なキーでオブジェクトを永続としてマークする。利用可能であればオプション付きのバリアント（名前による置き換えなし）を使う。オブジェクトやキーが null または空の場合、サービスがない場合、またはそのキーを持つ別のインスタンスがすでに存在した場合は `false` を返す。 |
| `bool serviciosMantenerObjetoUnicoEntreEscenasOpciones(void * objeto,const char * clave,bool reemplazarCopiasPorNombre)` | 一意なキーでオブジェクトを永続としてマークし、`reemplazarCopiasPorNombre` の場合は遷移先のシーンにある同名のコピーを破棄する。単純なバリアントしか存在しない場合は、置き換えが要求されていないときにそれを使う。その他のサポートされないケースでは `false` を返す。 |
| `bool serviciosObjetoValido(const void * objeto)` | ポインタが現在のシーンのレジストリにある `GameObject` に対応する場合は `true` を返す。 |
| `void descartarPeticionesObjetos()` | スクリプトによるオブジェクトの追加、コンポーネントの追加、保留中の削除をすべて適用せずに破棄する。 |
| `auto tablaServ_GravedadGlobalX()` | ワールドの重力の X 成分を返すサービステーブルのエントリ。 |
| `auto tablaServ_GravedadGlobalY()` | ワールドの重力の Y 成分を返すサービステーブルのエントリ。 |
| `auto tablaServ_GravedadGlobalZ()` | ワールドの重力の Z 成分を返すサービステーブルのエントリ。 |

### [`Behaviour/ScriptGameObjectServiciosEntorno.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosEntorno.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool estaEnBajasPendientes(const GameObject * objeto)` | オブジェクトがフレームの終わりに破棄するようマークされたオブジェクトのリストに含まれる場合は `true` を返す。アドレスと handle を比較する。 |

### [`Behaviour/ScriptGameObjectServiciosEscenas.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosEscenas.cpp)

#### `struct MotorScript::(無名)::EstadoGuardadoUsuario`

ユーザーフォルダへの非同期保存の共有状態。所有者スクリプト、完了コールバック、解放関数とそのデータ、結果、およびコールバックのキャンセルとデータの解放を示すアトミックフラグを持つ。

| 関数 | 説明 |
|---|---|
| `void liberarDatosSeguro()` | アトミックなフラグで保護して、解放関数をそのデータとともに一度だけ呼び出し、両方を消去する。 |
| `~EstadoGuardadoUsuario()` | callback のデータがまだ解放されていなければ解放する。 |

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `AvisosEscenaScript & avisos()` | シーン通知のグローバルレジストリを返す。初回の呼び出し時には、解放される各スクリプトインスタンスのリスナーを取り除くフックを `ScriptRuntime::alSoltarScript` に登録する。 |
| `std::string texto(const char * s)` | C 文字列を `std::string` に変換する。null の場合は空文字列を返す。 |
| `const char * devolver(std::string valor)` | テキストを共有の静的バッファに保存し、そのポインターを返す。ポインターはテキストを返す次の呼び出しまで有効である。 |
| `std::mutex & mutexGuardadoUsuario()` | ユーザーの保存フォルダー内のファイルの読み書きを直列化する静的 mutex を返す。 |
| `bool resolverRutaGuardadoUsuario(const char * nombreArchivoRelativo,std::string & rutaOut)` | 相対ファイル名を検証し（空でない、`:` を含まない、ルートを持たない、`..` セグメントを含まない、少なくとも 1 つの実セグメントを持つ）、ゲームの保存ディレクトリ内での正規化パスを `rutaOut` に書き込む。名前が無効な場合や保存ディレクトリがない場合は `false` を返す。 |
| `std::mutex & mutexGuardadosEnVuelo()` | 進行中の保存のカウンターとアクティブなコールバックのリストを保護する静的 mutex を返す。 |
| `std::condition_variable & cvGuardadosEnVuelo()` | 非同期保存が終了したときに通知される静的な条件変数を返す。 |
| `std::size_t & contadorGuardadosEnVuelo()` | 進行中の非同期保存の静的カウンターへの参照を返す。 |
| `std::vector<std::weak_ptr<EstadoGuardadoUsuario>> & callbacksGuardadoActivos()` | コールバックまたは解放が保留中の保存状態への弱参照の静的リストを返す。 |
| `std::atomic<int> & proximoIdGuardadoUsuario()` | 非同期保存に id を割り当てる静的なアトミックカウンターを返す。1 から始まる。 |
| `void invalidarCallbacksGuardadoDe(const void * dueno)` | mutex の下で、指定した所有者（`nullptr` の場合はすべて）の保存をキャンセル済みとしてマークしてリストから除き、その後コールバックを呼び出さずにデータを解放する。期限切れの参照も破棄する。 |
| `void asegurarHookSoltarGuardado()` | 解放される各スクリプトの保存コールバックを無効化するフックを、`ScriptRuntime::alSoltarScript` に一度だけ登録する。 |
| `int despacharGuardadoUsuarioAsincrono(const char * nombreArchivoRelativo,std::string json,void (* alTerminar)(void * datos,bool ok),void (* liberar)(void * datos),void * datos)` | ユーザーフォルダへの JSON のアトミックな書き込みを `MotorHilos::compartido()` のプールにキューイングし（プールが処理を受け付けない場合はその場で実行する）、終了時には、キャンセルされていない限り、スクリプトの名義でメインスレッド上の `alTerminar` を予約する。保存の id を返す。パスが無効な場合は、`alTerminar` を `false` で呼び出した後に 0 を返す。 |

### [`Behaviour/ScriptGameObjectServiciosEventos.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosEventos.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `EventosScript & busEventos()` | グローバルバス `EventosScript` を返す。初回の呼び出し時には、解放される各スクリプトインスタンスの購読を取り除くフックを `ScriptRuntime::alSoltarScript` に登録する。 |

### [`Behaviour/ScriptGameObjectServiciosInterfaz.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosInterfaz.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `InterfaceComponent * componenteInterfaz(const void * interfaz)` | Web インターフェースの不透明なハンドルを `InterfaceComponent` へのポインターとして再解釈する。 |
| `bool estaEnBajasPendientesInterfaz(const GameObject * objeto)` | オブジェクトがフレームの終わりに破棄するようマークされている場合は `true` を返す。アドレスと handle を比較する。 |
| `template<typename Extractor> decltype(extraer (* static_cast<GameObject * > (nullptr))) buscarInterfazPriorizandoActivo(const char * nombreObjeto,Extractor && extraer)` | シーンを前順で走査して、破棄対象としてマークされていないその名前のオブジェクトを探し、それぞれに `extraer` を適用する。階層内でアクティブなオブジェクトの最初の null でない結果を返し、ない場合は非アクティブなオブジェクトの最初の結果を返す。シーンがない場合、または一致がない場合は `nullptr` を返す。 |
| `void sincronizarRigidBodiesSubarbol(GameObject * nodo)` | オブジェクトとその子を再帰的に走査し、各 `RigidBody` にその所有者が階層内でアクティブかどうかを伝える。 |
| `GameObject * objetoCanvas(const void * interfaz)` | ネイティブインターフェースの不透明なハンドルを、`Canvas` を持つ `GameObject` として再解釈する。 |
| `Canvas * canvasDe(const void * interfaz)` | ハンドルが指すオブジェクトの `Canvas` コンポーネントを返す。ハンドルが null の場合、またはそれを持たない場合は `nullptr` を返す。 |
| `GameObject * elementoDe(const void * interfaz,const char * idWidget)` | オブジェクト名が `idWidget` である Canvas の要素を返す。ハンドルや id が null の場合、または存在しない場合は `nullptr` を返す。 |
| `TextoUI * textoDe(GameObject & elemento,int profundidad=0)` | 要素の `TextoUI` を返す。持たない場合は、最大 8 階層の深さまで探索してそれを持つ最初の子孫のものを返す。ない場合は `nullptr` を返す。 |
| `bool finitos(std::initializer_list<float> valores)` | リストのすべての値が有限である場合は `true` を返す。 |

### [`Behaviour/ScriptGameObjectServiciosObjetos.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosObjetos.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string nombreLibrePara(const std::string & base)` | シーンのオブジェクトにもスクリプトの保留中の追加にも使われていなければ `base` を返し、そうでなければ最初に空いている N ≥ 1 の `base N` を返す（`ClonadorObjetos::nombreLibre` と同じ結果）。使用中の接尾辞は名前をコピーせずに記録する。 |
| `std::vector<std::string> nombresTomados()` | シーンで使用中の名前と、スクリプトが作成しまだシーンへの追加を待っているオブジェクトの名前を返す。 |
| `bool encolarComponente(GameObject * o,std::unique_ptr<Component> componente)` | フレームの終わりにオブジェクトに追加するコンポーネントをキューに入れる。エディターやシーンがない場合、オブジェクトがシーンに属さない場合、またはコンポーネントが null の場合は `false` を返す。 |
| `bool componentePendiente(GameObject * o,bool collider)` | オブジェクトに対してコライダー（`collider` が真の場合）または `RigidBody`（`collider` が偽の場合）がすでにキューに入っている場合は `true` を返す。 |

### [`Behaviour/ScriptGameObjectServiciosRed.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosRed.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `RedScripts & red()` | グローバルな `RedScripts` インスタンスを返す。最初の呼び出しで、解放される各スクリプトインスタンスのネットワークリスナーを取り除くフックを `ScriptRuntime::alSoltarScript` に登録する。 |
| `bool puertoValido(int puerto)` | ポートが 0 から 65535 の間にある場合に `true` を返す。 |

### [`Behaviour/ScriptGameObjectServiciosTareas.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosTareas.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `TareasScript::Funcion envolver(FuncionC funcion,void * datos)` | C の関数ポインターとそのデータを、それを呼び出す `TareasScript::Funcion` に変換する。ポインターが null の場合は空の関数を返す。 |

### [`Behaviour/ScriptRuntime.h`](../../FunshiEngineGL/src/Behaviour/ScriptRuntime.h)

#### `class ScriptRuntime`

言語に依存しないスクリプトシステムの静的ファサード。ソースの拡張子（`.cpp`、`.rs`、`.java`、`.kt`）に応じてバックエンドを選び、ビヘイビアをコンパイル・読み込みし、ライフサイクルとシリアライズされたフィールドをディスパッチし、ホットリロードのためにソースの変更を検出し、スクリプトのタスクとスクリプトが登録したままにしたものの解放を管理する。`GameScene`、スクリプトコンポーネント、エディタのインターフェースが使用する。

| 関数 | 説明 |
|---|---|
| `static const char * lenguajeDeFuente(const std::string & fuente)` | ソースの拡張子に応じて言語を返す。`cpp`、`java`、`rust`、`kotlin` のいずれかで、拡張子が認識されない場合は空文字列を返す。 |
| `static BackendScript * backendPara(const std::string & lenguaje)` | その言語に登録されたバックエンドを返す。ない場合は `nullptr` を返す。 |
| `static bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error)` | デフォルトのコンパイルオプションでソースをコンパイルして読み込む。失敗した場合は `false` を返し、`error` を設定する。 |
| `static bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error,const OpcionesCompilacionScript & opciones,std::string * warningsOut=nullptr)` | ソースの言語を判定し、指定したオプションでのクラスのコンパイルと読み込みをその言語のバックエンドに委譲する。`warningsOut` が null でなければ警告をそこに返す。拡張子が認識されない場合、その言語のバックエンドがない場合、またはコンパイルに失敗した場合は `false` を返し、`error` を設定する。 |
| `static bool tieneArtefactoVigente(const std::string & fuente,const std::string & nombreClase)` | ソースの言語のバックエンドがそのクラスについて有効なコンパイル済み成果物を持つ場合は `true` を返す。 |
| `static void descargar(ComportamientoCargado & c)` | インスタンスのタスクと登録を手放した後、そのバックエンドでアンロードする。バックエンドがない場合は、振る舞いを空の状態にリセットする。 |
| `static void descargar(ComportamientoCargado & c,GameObject * owner)` | インスタンスのタスクと登録を手放し、所有者の `GameObject` を指定してそのバックエンドでアンロードする。バックエンドがない場合は、振る舞いを空の状態にリセットする。 |
| `static void llamarInicio(ComportamientoCargado & c,GameObject * owner)` | インスタンスをタスクの現在の所有者として設定したうえで、バックエンドを介してビヘイビアの `onStart` を呼び出す。 |
| `static void llamarActivar(ComportamientoCargado & c,GameObject * owner)` | インスタンスを現在の所有者として設定したうえで、バックエンドを介してビヘイビアの `onEnable` を呼び出す。 |
| `static void llamarDesactivar(ComportamientoCargado & c,GameObject * owner)` | インスタンスを現在の所有者として設定したうえで、バックエンドを介してビヘイビアの `onDisable` を呼び出す。 |
| `static void llamarActualizar(ComportamientoCargado & c,GameObject * owner,float deltaTime)` | インスタンスを現在の所有者として設定したうえで、バックエンドを介してビヘイビアの `onUpdate` を `deltaTime` で呼び出す。 |
| `static void llamarDetener(ComportamientoCargado & c,GameObject * owner)` | バックエンドを介してビヘイビアの `onStop` を呼び出し、その後そのタスクをキャンセルして、登録されたもの（リスナー、サブスクリプション、保存）を解放する。 |
| `static void llamarContacto(ComportamientoCargado & c,GameObject * owner,Collider * propio,Collider * otro,TipoContacto tipo)` | インスタンスを現在の所有者として設定したうえで、バックエンドを介して接触の種類（進入、滞在、退出）に対応する衝突コールバックを呼び出す。 |
| `static void inyectar(ComportamientoCargado & c,const std::vector<ReflejoScripts::ValorCampo> & valores)` | 言語のバックエンドを介して、シリアライズされたフィールドの値をインスタンスに書き込む。 |
| `static std::vector<ReflejoScripts::ValorCampo> extraer(ComportamientoCargado & c)` | バックエンドを介して、インスタンスからシリアライズされたフィールドの値を読み取る。バックエンドがない場合は空である。 |
| `static bool cambioElFuente(const ComportamientoCargado & c)` | ディスク上のソースの更新日時がコンパイル時に記録したものと異なる場合に `true` を返す。Android、ホットリロードが無効な場合、または読み込まれていない・プリコンパイル済み・ソースのないビヘイビアでは常に `false` を返す。 |
| `static void setHotReloadHabilitado(bool habilitado)` | ホットリロードのためのソース変更検出をアトミックに有効または無効にする。 |
| `static bool hotReloadHabilitado()` | ホットリロードが有効かどうかを返す。 |
| `static void apagarScripts()` | スクリプトのすべてのタスクをキャンセルし、すべての登録を解放し、JVM が起動していれば終了する。すべてのビヘイビアをアンロードした後に呼び出す必要がある。 |
| `static TareasScript & tareas()` | すべてのスクリプトのタスクを管理する `TareasScript` の唯一のインスタンスを返す。 |
| `static void alSoltarScript(std::function<void (const void * instancia)> funcion)` | スクリプトインスタンスの停止またはアンロード時にそのインスタンスを、スクリプトシステムの終了時に `nullptr` を渡して呼び出される関数を登録する。空の関数は無視する。 |
| `static EstadoHerramientas estadoHerramientas()` | バックエンドに問い合わせ、C++ と Rust のコンパイラ、およびエンジンが JVM をサポートしていれば Java と Kotlin のパスと利用可否に加えて、キャッシュフォルダを含む `EstadoHerramientas` を返す。 |

#### `struct ScriptRuntime::ResultadoCarga`

エディタのステータスバー向けのスクリプトのコンパイル結果。名前、成功したかどうか、メッセージを持つ。

#### `struct ScriptRuntime::EstadoHerramientas`

エディタのステータスバー向けの外部コンパイルツールの状態。C++ コンパイラ、`javac`、`libjvm`、`rustc`、`cargo`、`kotlinc`、Kotlin 標準ライブラリのパス、各言語のサポートと利用可否のフラグ、JVM が起動しているかどうか、キャッシュフォルダを持つ。空のフィールドは検出されなかったことを示す。

### [`Behaviour/ScriptRuntime.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptRuntime.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::map<std::string,std::unique_ptr<BackendScript>> & backendRegistro()` | 言語でインデックスされるスクリプトバックエンドの静的レジストリを返す。初回の呼び出しで `cpp` と `rust` のバックエンドを作成し、エンジンが `FUNSHI_JAVA` 付きでビルドされている場合は `java` と `kotlin` のものも作成する。 |
| `std::string mtimeDe(const std::string & ruta)` | `ruta` の最終更新日時をテキスト（ファイルシステムの時計のカウント）で返す。読み取れない場合は空文字列を返す。 |
| `std::vector<std::function<void (const void *)>> & funcionesAlSoltar()` | `alSoltarScript` で登録された関数の静的なリストを返す。 |
| `void soltarScript(TareasScript & tareas,const void * instancia)` | 指定されたスクリプトインスタンス（`nullptr` の場合はすべて）のタスクをキャンセルして待機し、その後 `alSoltarScript` で登録された各関数を呼び出して、スクリプトが登録したままにしたものを解放する。 |

### [`Behaviour/ScriptServiciosEscenas.h`](../../FunshiEngineGL/src/Behaviour/ScriptServiciosEscenas.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `int serviciosEscenaSuscribir(int aviso,void (* oyente)(void * datos,const AvisoEscenaScript * aviso),void (* liberar)(void * datos),void * datos)` | 実行中のスクリプトの名義で、シーン通知 1（ロード）または 2（アンロード）に対する C のリスナーを登録する。リスナーはシーン名で組み立てた `AvisoEscenaScript` を受け取る。id を返し、リスナーが null の場合や通知が無効な場合は 0 を返し、その場合は `liberar` を呼び出す。 |
| `bool serviciosEscenaDesuscribir(int id)` | その id のシーンリスナーを削除する。存在しなかった場合は `false` を返す。 |
| `bool serviciosRedCambiarEscenaParaTodos(const char * nombre)` | サーバーがすべてのプレイヤーとともに指定されたシーンへ切り替えるよう `RedScripts` に要求する。サーバーでない場合、シーンが存在しない場合、または以前の切り替えが進行中の場合は `false` を返す。 |
| `bool serviciosPartidaFijarNumero(const char * clave,double valor)` | グローバルなセーブデータのキーに数値を保存する。キーが無効な場合は `false` を返す。 |
| `bool serviciosPartidaFijarTexto(const char * clave,const char * valor)` | グローバルなセーブデータのキーにテキストを保存する（null 値は空のテキストとして保存する）。拒否された場合は `false` を返す。 |
| `bool serviciosPartidaFijarLogico(const char * clave,bool valor)` | グローバルなセーブデータのキーに論理値を保存する。拒否された場合は `false` を返す。 |
| `bool serviciosPartidaFijarJson(const char * clave,const char * valorJson)` | JSON テキストで記述された値をキーに保存する。テキストが null または有効な JSON でない場合、あるいはキーが拒否された場合は `false` を返す。 |
| `int serviciosPartidaTipo(const char * clave)` | キーの値の型を整数で返す。0 は存在しない、1 は数値、2 はテキスト、3 は論理値、4 は JSON である。 |
| `double serviciosPartidaNumero(const char * clave,double porDefecto)` | キーの数値を返す。存在しない場合や型が異なる場合は `porDefecto` を返す。 |
| `const char * serviciosPartidaTexto(const char * clave)` | キーのテキストを、テキストを返す次の呼び出しまで有効な buffer で返す。キーが存在しない場合やテキストでない場合は `nullptr` を返す。 |
| `bool serviciosPartidaLogico(const char * clave,bool porDefecto)` | キーの論理値を返す。存在しない場合や型が異なる場合は `porDefecto` を返す。 |
| `const char * serviciosPartidaJson(const char * clave)` | キーの値を JSON にシリアライズして一時 buffer で返す。キーが存在しない場合は `nullptr` を返す。 |
| `bool serviciosPartidaBorrar(const char * clave)` | セーブデータからそのキーを削除する。存在しなかった場合は `false` を返す。 |
| `void serviciosPartidaLimpiar()` | すべてのセーブデータを削除する。 |
| `int serviciosPartidaCantidad()` | セーブデータのキー数を返す。 |
| `const char * serviciosPartidaClave(int indice)` | アルファベット順で指定位置にあるキーを一時 buffer で返す。インデックスが範囲外の場合は `nullptr` を返す。呼び出しごとにキーのリストを再計算する。 |
| `bool serviciosPartidaGuardar(const char * ruta)` | すべてのセーブデータを JSON として指定パスにアトミックに保存する。失敗した場合は `false` を返す。 |
| `bool serviciosPartidaCargar(const char * ruta)` | セーブデータを指定された JSON ファイルの内容で置き換える。失敗した場合は何も変更せず `false` を返す。 |
| `const char * serviciosDirectorioGuardado()` | ゲームのポータブルな保存ディレクトリを、テキストを返す次の呼び出しまで有効な一時 buffer で返す。 |
| `bool serviciosPartidaGuardarEnUsuario(const char * nombreArchivoRelativo)` | すべてのセーブデータをシリアライズし、保存用 mutexの下で保存フォルダ内の指定された相対ファイルにアトミックに書き込む。パスが無効な場合や書き込みに失敗した場合は `false` を返す。 |
| `bool serviciosPartidaCargarDeUsuario(const char * nombreArchivoRelativo)` | 保存用 mutexの下で、セーブデータを保存フォルダ内の指定された相対ファイルの内容で置き換える。パスが無効な場合やロードに失敗した場合は `false` を返す。 |
| `int serviciosPartidaGuardarEnUsuarioAsincrono(const char * nombreArchivoRelativo,void (* alTerminar)(void * datos,bool ok),void (* liberar)(void * datos),void * datos)` | 呼び出し元スレッドですべてのセーブデータをシリアライズし、ユーザーフォルダへの非同期書き込みをディスパッチする。保存の id を返し、パスが無効な場合は 0 を返す。 |
| `bool serviciosPartidaGuardarEnUsuarioPorPrefijo(const char * nombreArchivoRelativo,const char * prefijo)` | `prefijo` で始まるキーのみ（null または空の場合はすべて）をユーザーフォルダにアトミックに書き込む。パスが無効な場合や書き込みに失敗した場合は `false` を返す。 |
| `int serviciosPartidaGuardarEnUsuarioPorPrefijoAsincrono(const char * nombreArchivoRelativo,const char * prefijo,void (* alTerminar)(void * datos,bool ok),void (* liberar)(void * datos),void * datos)` | `prefijo` で始まるキーをシリアライズし、ユーザーフォルダへの非同期書き込みをディスパッチする。保存の id を返し、パスが無効な場合は 0 を返す。 |
| `bool serviciosPartidaCargarDeUsuarioOpciones(const char * nombreArchivoRelativo,bool mezclar)` | ユーザーフォルダ内の相対ファイルからセーブデータをロードし、置き換えるか、`mezclar` の場合は結合する。パスが無効な場合やロードに失敗した場合は `false` を返す。 |
| `std::uint64_t serviciosPartidaSuscribirCambio(const char * claveOPrefijo,bool esPrefijo,void (* cb)(void * datos,const char * clave),void (* liberar)(void * datos),void * datos)` | 実行中のスクリプトの名義で、指定されたキーそのもの、または指定されたプレフィックスを持つキーが変わったときにそのキーを伴って呼び出される C の callback を登録する。最初の呼び出しで、スクリプトの解放時にリスナーを削除するフックをインストールする。id を返し、キーや callback が null の場合は 0 を返す（`liberar` を呼び出す）。 |
| `bool serviciosPartidaDesuscribirCambio(std::uint64_t id)` | その id のセーブデータ変更の購読を削除する。存在しなかった場合は `false` を返す。 |

### [`Behaviour/ScriptServiciosEventos.h`](../../FunshiEngineGL/src/Behaviour/ScriptServiciosEventos.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::int64_t serviciosEventoSuscribir(const FiltroEventoScriptC * filtro,void (* oyente)(void * datos,const EventoScriptC * evento),void (* liberar)(void * datos),void * datos)` | C のフィルタを `EventosScript::Filtro` に変換し、実行中のスクリプトの名義で、各イベントを `EventoScriptC` に変換して受け取る C のリスナーを登録する。購読の id を返し、リスナーやフィルタが null の場合、またはイベント名が欠けている場合は 0 を返す（`liberar` を呼び出す）。 |
| `bool serviciosEventoDesuscribir(std::int64_t id)` | その id のイベント購読を削除する。存在しなかった場合は `false` を返す。 |
| `bool serviciosEventoPublicar(const char * nombre,const char * datos,void * emisor)` | 指定されたテキストペイロードと送信元を持つカスタムイベントを同期的に発行する。名前が空の場合やエンジンの予約イベントである場合は `false` を返す。 |
| `bool serviciosEventoEsDelMotor(const char * nombre)` | 名前がエンジンの予約イベントに対応する場合は `true` を返す。 |
| `int serviciosEventoCantidadSuscriptores(const char * nombre)` | 指定されたイベントの購読数を返す。名前が null または空の場合は合計を返す。 |

### [`Behaviour/ScriptServiciosRed.h`](../../FunshiEngineGL/src/Behaviour/ScriptServiciosRed.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool serviciosRedIniciarHost(int puerto,int maxClientes)` | 指定されたポートで、指定された最大クライアント数を持つキーなしのサーバーを開始する。ポートが 0〜65535 の範囲外の場合や開始できなかった場合は `false` を返す。 |
| `bool serviciosRedConectar(const char * ip,int puerto)` | 指定された IP とポートへ、キーなしでクライアントとして接続を開始する。IP が空の場合、ポートが 1〜65535 の範囲外の場合、または開始できなかった場合は `false` を返す。 |
| `void serviciosRedCerrar()` | サーバーかクライアントかを問わず、現在のネットワークセッションを閉じる。 |
| `int serviciosRedEstado()` | ネットワークの状態を返す。0 は切断、1 はサーバー、2 は接続中、3 は接続済みである。 |
| `int serviciosRedMiPeerId()` | 自身のプレイヤー id を返す。0 はサーバー、1 以上はクライアント、-1 は未接続である。 |
| `int serviciosRedCantidadPeers()` | 接続中のピアの数を返す。 |
| `bool serviciosRedEnviar(int peerDestino,const void * datos,int tam,bool confiable)` | 指定されたピア（-1 の場合、サーバーからは全員へ、クライアントからはサーバーへ）に、信頼性ありまたはなしのチャネルで生のバイト列を送信する。送信できなかった場合は `false` を返す。 |
| `int serviciosRedRecibir(int * outPeerId,void * buffer,int maxTam)` | 次の生バイト列メッセージを取り出し、送信元ピアを書き込み、データを `buffer` にコピーする。読み取ったバイト数を返し、メッセージがない場合は 0、buffer が null または小さすぎる場合は必要なサイズを負の値で返す（メッセージはキューに残る）。 |
| `bool serviciosRedIniciarServidor(int puerto,int maxJugadores,const char * clave,unsigned idJuego,const char * ipEscucha,bool jugadorLocal)` | ポート、最大プレイヤー数、キー、`idJuego`、待ち受け IP、およびローカルプレイヤーの有無を指定してセッションサーバーを開始する。ポートが 0〜65535 の範囲外の場合や開始できなかった場合は `false` を返す。 |
| `bool serviciosRedConectarA(const char * direccion,int puerto,const char * clave,const char * datosEntrada,unsigned idJuego)` | キー、参加テキスト、`idJuego` を指定して、アドレス（IP または名前）へクライアントとしてセッション接続を開始する。結果は接続通知で届く。アドレスが空の場合や開始できなかった場合は `false` を返す。 |
| `bool serviciosRedExpulsar(int jugador)` | サーバーから指定されたプレイヤーを追放する。できなかった場合は `false` を返す。 |
| `int serviciosRedJugadores(int * salida,int maxCantidad)` | セッションのプレイヤーの id を最大 `maxCantidad` 個 `salida` にコピーし、それを超えていても総数を返す。 |
| `float serviciosRedPing(int jugador)` | 指定されたプレイヤーとの往復時間をミリ秒単位で返す。不明な場合は -1 を返す。 |
| `float serviciosRedPerdida(int jugador)` | 指定されたプレイヤーとの間で失われたパケットの割合（0〜1）を返す。 |
| `int serviciosRedUltimoMotivo()` | 直前の切断または障害の理由を整数で返す（0 はなし）。 |
| `bool serviciosRedEnviarMensaje(int destino,const char * tipo,const void * datos,int tam,int canal)` | 型付きメッセージを、チャネル 0（信頼性なし）、1（信頼性あり）、または 2（順序保証）で指定された宛先に送信する。型が null の場合、チャネルやサイズが無効な場合、データが欠けている場合、または送信に失敗した場合は `false` を返す。 |
| `int serviciosRedRecibirMensaje(int * outJugador,char * outTipo,int maxTipo,int * outCanal,void * buffer,int maxTam,int * outTam)` | どのリスナーも受け取らなかった次のメッセージを参照し、プレイヤー、型（`maxTipo` に切り詰める）、チャネル、サイズを書き込み、データを `buffer` にコピーする。メッセージを取り出した場合は 1、ない場合は 0、buffer が null または小さすぎる場合は -1 を返し、その場合メッセージはキューに残る。 |
| `int serviciosRedSuscribir(int aviso,const char * tipo,void (* oyente)(void * datos,AvisoRedScript * aviso),void (* liberar)(void * datos),void * datos)` | 実行中のスクリプトの名義で、ネットワーク通知 1〜8（メッセージには型フィルタあり）に対する C のリスナーを登録する。リスナーは `AvisoRedScript` を受け取り、リスナーが設定した `aceptar` の値はネットワークに返される。id を返し、リスナーが null の場合や通知が無効な場合は 0 を返す（`liberar` を呼び出す）。 |
| `bool serviciosRedDesuscribir(int id)` | その id のネットワークリスナーを削除する。存在しなかった場合は `false` を返す。 |

### [`Behaviour/ScriptServiciosTareas.h`](../../FunshiEngineGL/src/Behaviour/ScriptServiciosTareas.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `int serviciosTareaEnSegundoPlano(void (* trabajo)(void *),void (* alTerminar)(void *),void (* liberar)(void *),void * datos)` | 実行中のスクリプトの名義で、ワーカースレッド用の C の作業を、メインスレッドで実行されるオプションの `alTerminar` および `liberar` とともに `ScriptRuntime::tareas()` のキューに入れる。タスクの id を返し、できなかった場合は 0 を返す。 |
| `int serviciosTareaEnHiloPrincipal(void (* funcion)(void *),void (* liberar)(void *),void * datos)` | 実行中のスクリプトの名義で、次の `onUpdate` の前にメインスレッドで実行される C の関数をキューに入れる。どのスレッドからでも呼び出せる。タスクの id を返し、できなかった場合は 0 を返す。 |
| `int serviciosTareaDespues(float segundos,void (* funcion)(void *),void (* liberar)(void *),void * datos)` | 実行中のスクリプトの名義で、指定されたゲーム内秒数の経過後にメインスレッドで実行される C の関数をスケジュールする。タスクの id を返し、できなかった場合は 0 を返す。 |
| `bool serviciosTareaCancelar(int id)` | その id のタスクをキャンセルする。まだ完了していなかった場合は `true` を返す。すでに実行中の作業は最後まで実行され、その `alTerminar` は呼び出されない。 |
| `bool serviciosTareaCancelada()` | 現在のスレッドで実行中のタスクがキャンセルされたかどうかを返す。 |
| `bool serviciosEsHiloPrincipal()` | メインスレッドで実行されている場合、またはメインスレッドがまだ設定されていない場合は `true` を返す。 |
| `bool enHiloPrincipalScript(const char * servicio)` | メインスレッドで実行されている場合、またはメインスレッドがまだ設定されていない場合は `true` を返す。別のスレッドでは `false` を返し、サービス名ごとに 1 回だけ mutex で保護して `std::cerr` に警告を書き込む。 |

## Behaviour/Backends

エンジンのスクリプト言語のバックエンド。各バックエンドは C++、Java、Kotlin、または Rust 向けに `BackendScript` を実装する。対応するツールでスクリプトのソースをコンパイルし、成果物のキャッシュを保持し、結果（動的ライブラリまたは組み込み JVM 内のクラス）をロードし、ビヘイビアの callback を呼び出す。さらに、toolchain（JDK、Kotlin、Rust、Visual Studio）の検出、コンパイルコマンドの組み立て、および JVM スクリプトにエンジンの API を公開する JNI ネイティブ関数を含む。

### [`Behaviour/Backends/BackendCpp.h`](../../FunshiEngineGL/src/Behaviour/Backends/BackendCpp.h)

#### `class BackendCpp`

C++ スクリプトバックエンド。エンジンのコンパイラで `.cpp` を共有ライブラリにコンパイルし、ソースとそのヘッダーのハッシュによるキャッシュに保存し、`dlopen`/`LoadLibrary` で読み込み、エクスポートされたファクトリによって `IScriptBehaviour` をインスタンス化する。マニフェストのプリコンパイル済み成果物も使用し、Android では APK に同梱されたライブラリを使用する。

| 関数 | 説明 |
|---|---|
| `const char * lenguaje() const override` | `cpp` を返す。 |
| `bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error) override` | デフォルトのオプションで、警告の出力なしに `compilarYCargarConOpciones` を呼び出す。 |
| `bool compilarYCargarConOpciones(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error,const OpcionesCompilacionScript & opciones,std::string * warningsOut=nullptr) override` | スクリプトのライブラリを取得し（プリコンパイル済み、キャッシュ済み、または成果物ごとの mutex のもとで一時フォルダにコンパイルする）、それを読み込み、エクスポートされたファクトリで振る舞いをインスタンス化し、API テーブルとサービステーブルを接続して `salida` を設定する。ソースやヘッダーがない場合、コンパイルに失敗した場合、またはライブラリやそのファクトリを読み込めない場合は、`error` にメッセージを設定して `false` を返す。 |
| `bool tieneArtefactoVigente(const std::string & fuente,const std::string & nombreClase) const override` | ソースの現在のバージョンについて、マニフェストにプリコンパイル済みの成果物があるか、キャッシュに空でないライブラリがある場合は `true` を返す。Android では常に `true` を返す。 |
| `void descargar(ComportamientoCargado & comportamiento) override` | 所有者オブジェクトなしで、すなわち `onStop` を呼び出さずに振る舞いをアンロードする。 |
| `void descargar(ComportamientoCargado & comportamiento,GameObject * owner) override` | 所有者があれば `onStop` を呼び出し、インスタンスを破棄し、ライブラリを閉じる前に `comportamiento` をリセットする。プリコンパイル済みでなければライブラリを閉じ、成果物キャッシュにアンロードを記録する。 |
| `void llamarInicio(ComportamientoCargado & comportamiento,GameObject * owner) override` | 例外から保護してインスタンスの `onStart` を呼び出す。 |
| `void llamarActivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | 例外から保護してインスタンスの `onEnable` を呼び出す。 |
| `void llamarDesactivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | 例外から保護してインスタンスの `onDisable` を呼び出す。 |
| `void llamarActualizar(ComportamientoCargado & comportamiento,GameObject * owner,float deltaTime) override` | 例外から保護して、インスタンスの `onUpdate` を `deltaTime` で呼び出す。 |
| `void llamarDetener(ComportamientoCargado & comportamiento,GameObject * owner) override` | 例外から保護してインスタンスの `onStop` を呼び出す。 |
| `void llamarContacto(ComportamientoCargado & comportamiento,GameObject * owner,Collider * propio,Collider * otro,TipoContacto tipo) override` | `tipo` に応じて `onCollisionEnter`、`onCollisionStay`、または `onCollisionExit` を例外から保護して呼び出す。ビヘイビアが無効な場合やすでに失敗している場合は何もしない。 |
| `static std::string hashBaseArtefacto(const std::string & fuente)` | ソースの正規パス、コンパイラー、そのフラグ、スクリプトランタイムのバージョンから計算した 64 ビット FNV-1a ハッシュを 16 進数で返す。 |
| `static std::string artefacto(const std::string & fuente,const std::string & hashBase)` | `hashBase` と、ソースおよびそのエンジンのインクルードのバージョンフィンガープリント（`huellaVersionFuenteMemo` で計算）から構成され、プラットフォームのライブラリ拡張子を持つ、キャッシュフォルダ内の成果物のパスを返す。 |
| `static std::string compiladorRuta()` | エディターのステータスバーに表示するために、スクリプトに使用される C++ コンパイラを返す。 |
| `static std::string cacheDir()` | スクリプトの成果物キャッシュのフォルダを返す。 |

### [`Behaviour/Backends/BackendCpp.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendCpp.cpp)

#### `struct BackendCpp::compilarYCargarConOpciones::ModuloPrecompilado`

`compilarYCargarConOpciones` 内の、読み込み済みのプリコンパイル済みライブラリの静的キャッシュのエントリ。ライブラリのハンドルとそのファクトリ関数を持つ。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `const char * nombreFabrica()` | C++ スクリプトのコンパイル済みライブラリーがエクスポートするファクトリーシンボルの名前（`FUNSHI_SYM_CREAR`）を返す。 |
| `void registrarFalloCallback(ComportamientoCargado & comportamiento,const char * callback,const std::string & detalle)` | ビヘイビアにランタイム障害のマークを付け、callback 名と詳細を保存し、エラーレベルの診断イベント `SCRIPT_CALLBACK_FAILED` を記録する。最初の障害のみを記録し、例外は投げない。 |
| `template<typename Funcion> void invocarCallback(ComportamientoCargado & comportamiento,const char * callback,Funcion && funcion)` | ビヘイビアが有効で過去の失敗がない場合に `funcion` を実行する。あらゆる例外を捕捉して `registrarFalloCallback` で記録し、そのビヘイビアは以後コールバックを受け取らなくなる。 |
| `std::string compilador()` | スクリプト用の C++ コンパイラを返す。環境変数 `FUNSHI_CXX` が定義されていればそれを（パスが存在しない場合は `std::cerr` に警告を出す）、そうでなければエンジンのコンパイラと Visual Studio の有無に基づいて `CompilacionCpp::elegirCompilador` が選んだものを返す。 |
| `std::string directorioSrcMotor()` | スクリプトのコンパイル用にエンジンのヘッダーフォルダを返す。`FUNSHI_SRC_DIR`（環境変数またはコンパイル時の値）と実行ファイルのディレクトリから `RutaCabecerasScript::resolver` で解決する。見つからない場合は空文字列を返すことがある。 |
| `std::string directorioCache()` | スクリプトの成果物キャッシュのフォルダを返す。Windows では `TEMP` 内、その他では `TMPDIR`（または `/tmp`）内の `funshi_scripts` である。 |
| `std::string mtimeDe(const std::string & ruta)` | ファイルの最終更新日時をテキストとして返す。読み取れない場合は空文字列を返す。 |
| `bool artefactoDisponible(const std::string & artefactoPath)` | パスがサイズ 0 より大きい通常ファイルの場合に `true` を返す。 |

### [`Behaviour/Backends/BackendJava.h`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJava.h)

#### `class BackendJava`

Java スクリプトバックエンド。埋め込み SDK とともに `javac` で `.java` をキャッシュ内のクラスフォルダにコンパイルし、動的に読み込んだ JVM（`libjvm`/`jvm.dll`）または採用した JVM（Android では ART）上で JNI を介してビヘイビアを実行する。各ビヘイビアは専用のクラスローダーで読み込まれ、シリアライズ可能なフィールドは JNI リフレクションで読み書きされる。

| 関数 | 説明 |
|---|---|
| `const char * lenguaje() const override` | `java` を返す。 |
| `bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error) override` | マニフェストにプリコンパイル済みのクラスがあればそれを使う。なければコンパイル済みの SDK を確保し、コンパイル済みのクラスがない場合やその日付がソースより古い場合は `javac` でソースを再コンパイルして、クラスを `salida` に読み込む。ソースや `javac` がない場合、コンパイルに失敗した場合、または JVM への読み込みに失敗した場合は、`error` にメッセージを設定して `false` を返す。 |
| `void descargar(ComportamientoCargado & comportamiento) override` | 所有者オブジェクトなしで、すなわち `detener` を呼び出さずに振る舞いをアンロードする。 |
| `void descargar(ComportamientoCargado & comportamiento,GameObject * owner) override` | 所有者があれば Java インスタンスの `detener` を呼び出し、インスタンス、クラス、クラスローダーのグローバル参照を解放し、`DatosJava` を破棄して `comportamiento` をリセットする。 |
| `void llamarInicio(ComportamientoCargado & comportamiento,GameObject * owner) override` | 所有者のハンドルで Java インスタンスの `iniciar(long)` を呼び出し、Java の例外はすべてランタイム失敗として記録する。 |
| `void llamarActivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | クラスが定義している場合、Java インスタンスの `alActivar(long)` を呼び出す。例外はすべてランタイム失敗として記録する。 |
| `void llamarDesactivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | クラスが定義している場合、Java インスタンスの `alDesactivar(long)` を呼び出す。例外はすべてランタイム失敗として記録する。 |
| `void llamarActualizar(ComportamientoCargado & comportamiento,GameObject * owner,float deltaTime) override` | 所有者のハンドルと `deltaTime` で Java インスタンスの `actualizar(long, double)` を呼び出す。例外はすべてランタイム失敗として記録する。 |
| `void llamarDetener(ComportamientoCargado & comportamiento,GameObject * owner) override` | Java インスタンスの `detener(long)` を呼び出す。例外はすべてランタイム失敗として記録する。 |
| `void llamarContacto(ComportamientoCargado & comportamiento,GameObject * owner,Collider * propio,Collider * otro,TipoContacto tipo) override` | `tipo` に応じて、所有者と両コライダーのハンドルを渡して `colisionInicio`、`colisionPersistencia`、または `colisionFin` を呼び出す。例外はすべてランタイム失敗として記録する。 |
| `void inyectar(ComportamientoCargado & comportamiento,const std::vector<ReflejoScripts::ValorCampo> & valores) override` | JNI を介して、名前で対応付けた値をその型に応じて Java インスタンスのフィールドに書き込む。オブジェクト型のフィールドは名前で `GameObject` のハンドルに解決する。値のないフィールドは変更しない。 |
| `std::vector<ReflejoScripts::ValorCampo> extraer(ComportamientoCargado & comportamiento) override` | JNI で Java インスタンスのシリアライズ可能なフィールドを読み取り、その値を返す。オブジェクト型のフィールドは、参照している `GameObject` の名前として返す。 |
| `static std::string javacRuta()` | バックエンドが使用する `javac` のパスを返す。 |
| `static std::string libjvmRuta()` | ランタイムに解決された JVM ライブラリーのパスを返す。 |
| `static bool jvmArrancada()` | JVM がすでに起動済みまたは採用済みかどうかを返す。 |
| `static std::string cacheDir()` | Java スクリプトのキャッシュフォルダを返す。 |
| `static bool adoptarJvmExterna(void * javaVm)` | 初期化済みの `JavaVM*`（例：Android の ART）を、`libjvm` を読み込まずに採用し、必要であれば現在のスレッドをアタッチする。ポインタが null の場合、または JNI 環境を取得できない場合は `false` を返す。 |
| `static void apagarJvm()` | クラスキャッシュを解放し、JVM が自前のものであれば `DestroyJavaVM` で破棄し、外部のものであれば参照を捨てるだけにする。JVM を作成したスレッドから、すべてのスクリプトをアンロードした後に呼び出す必要がある。 |

### [`Behaviour/Backends/BackendJavaCiclo.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaCiclo.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void informarExcepcion(ComportamientoCargado & comportamiento,JNIEnv * env,const char * operacion)` | 未処理の Java 例外がある場合はそれをクリアし、ビヘイビアの最初の失敗であれば、ランタイム失敗としてマークし、操作と詳細を保存して、診断イベント `SCRIPT_CALLBACK_FAILED` を記録する。 |

### [`Behaviour/Backends/BackendJavaCompilacion.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaCompilacion.cpp)

#### `struct (無名)::CacheClaseJvm`

読み込み済み Java クラスのキャッシュのエントリ。ローダーとクラスへのグローバル参照、およびコンストラクタとライフサイクル・衝突コールバックの `jmethodID` を持つ。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::vector<std::string> rutasSdkRed(const std::string & sdkDir)` | `sdkDir` 内にある、ネットワーク、シーン、セーブデータ、イベントの Java SDK のソース（`Red.java`、`Escena.java`、`Partida.java`、`Eventos.java` など）のパスを返す。 |
| `std::string firmarCaracter(const std::string & tipo)` | サポートされている Java の型名（`int`、`long`、`float`、`double`、`boolean`、`java.lang.String`）に対する JNI の型ディスクリプタを返す。サポートされていない場合は空文字列を返す。 |
| `ReflejoScripts::TagTipo etiquetaDeTipo(const std::string & tipo)` | Java の型に対するシリアライズ可能なフィールドの種類のタグを返す。`long` は `GameObject` への参照（`Objeto`）として解釈し、数値でも論理値でもない型はすべて `Texto` とする。 |
| `std::string leerArchivo(const std::string & ruta)` | ファイルの内容全体を返す。開けない場合は空文字列を返す。 |
| `void escribirSiCambia(const std::string & ruta,const std::string & contenido)` | ファイルが存在しないか内容が異なる場合にのみ、必要なフォルダを作成して `contenido` を `ruta` に書き込む。 |
| `std::unordered_map<std::string,CacheClaseJvm> & mapaCacheClasesJvm()` | クラスフォルダー、クラス名、ソースの日時でインデックス付けされた、読み込み済み Java クラスの静的マップを返す。 |

### [`Behaviour/Backends/BackendJavaDetalle.h`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaDetalle.h)

#### `struct BackendJavaDetalle::Jvm`

`BackendJava` が使用する JVM のグローバル状態。読み込まれた `libjvm` ライブラリ、`JavaVM` と、それを作成または採用したスレッドの `JNIEnv`、JVM が外部のもの（例：Android の ART）かどうか、最後のエラーメッセージを持つ。

#### `struct (無名)::raicesRegistroWindows::Origen`

`raicesRegistroWindows` が各 JDK のルートを取得するために参照する、レジストリキーと値の名前のペア。

#### `class BackendJavaDetalle::MarcoLocalJNI`

JNI のローカル参照フレームの RAII ガード。`abrir` がフレームをプッシュし、開かれていればデストラクタが解放する。

| 関数 | 説明 |
|---|---|
| `explicit MarcoLocalJNI(JNIEnv * entorno)` | フレームを開かずに JNI 環境を保存する。 |
| `~MarcoLocalJNI()` | ローカル参照フレームが開かれていれば解放する。 |
| `bool abrir(jint capacidad)` | 指定された容量でローカル参照フレームをプッシュする。開かれた場合は `true` を返す。 |

#### `struct BackendJavaDetalle::DatosJava`

読み込まれたビヘイビアに対する `BackendJava` のプライベート状態（`ComportamientoCargado::datos` に格納される）。クラスとそのローダーへのグローバル参照、ライフサイクル・衝突コールバックの `jmethodID`、名前ごとのシリアライズ可能なフィールドの `jfieldID` を持つ。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `Jvm & jvm()` | `Jvm` 状態の唯一の（静的な）インスタンスを返す。 |
| `std::string directorioCache()` | Java スクリプトのキャッシュフォルダを返す。Windows では `TEMP` 内、その他では `TMPDIR`（または `/tmp`）内の `funshi_scripts/java` である。 |
| `void limpiarCacheClasesJvm(JNIEnv * env)` | Java クラスのキャッシュに保存されているクラスとローダーの JNI グローバル参照を解放し、キャッシュを空にする。`env` がない場合はマップを空にするだけである。 |
| `fs::path libjvmEnRaiz(const fs::path & raiz)` | 指定した JDK ルート内の JVM ライブラリーのパス（Windows では `bin/server/jvm.dll`、それ以外では `lib/server/libjvm.so` または `.dylib`）を返す。存在しない場合は空のパスを返す。Windows では `jvm.lib` のパスもルートとして受け付ける。 |
| `fs::path javacEnRaiz(const fs::path & raiz)` | 指定した JDK ルート内の `bin/javac`（または `bin/javac.exe`）のパスを返す。存在しない場合は空のパスを返す。 |
| `fs::path raizJreEmbebido()` | 実行ファイルの隣にあるフォルダー `jre` を返す。実行ファイルのディレクトリーが不明な場合は空のパスを返す。 |
| `std::vector<fs::path> raicesRegistroWindows()` | Windows のみ。JavaSoft と Eclipse Adoptium のキーの下で Windows レジストリに登録されている JDK のルートを返す。 |
| `std::vector<fs::path> raicesComunesWindows()` | Windows のみ。`Program Files`（Java、Eclipse Adoptium、Microsoft、Amazon Corretto、Zulu）および `LOCALAPPDATA` にある、JDK の一般的なインストール場所のサブフォルダーを返す。 |
| `std::vector<fs::path> raicesJdk()` | JDK の候補ルートを重複なしで優先順に返す。組み込み JRE、エンジンのツールチェーンフォルダーの JDK、`JAVA_HOME`、プラットフォームのレジストリと一般的なインストール場所である。 |
| `const std::vector<fs::path> & raicesJdkCache()` | 最初の呼び出しで一度だけ計算した `raicesJdk` のリストを返す。 |
| `const ResolucionJdk::Herramientas & herramientasJdk()` | 使用する JDK ツールを一度だけ計算して返す。JVM ライブラリー（`FUNSHI_LIBJVM`、または JVM を持つ最初のルートから）、そのルート、および同じルートの `javac` である。最後の手段としてコンパイル時に設定された JVM のパスを使い、変数 `JAVAC` は推定されたコンパイラーを置き換える。 |
| `std::string rutaLibjvm()` | `herramientasJdk` が解決した JVM ライブラリのパスを返す。 |
| `bool arrancarJvm(const std::string & classesDir,std::string & error)` | JVM のライブラリを読み込み、classpath `classesDir` と、利用可能であれば Kotlin 標準ライブラリを使って仮想マシンを作成する。JVM がすでに起動していたか作成された場合は `true` を返す。ライブラリがない場合、`JNI_CreateJavaVM` をエクスポートしていない場合、または作成に失敗した場合は、`error` にメッセージを設定して `false` を返す。 |
| `JNIEnv * entorno()` | JVM の `JNIEnv` を返す。起動していない場合は `nullptr` を返す。 |
| `std::string javacExe()` | `herramientasJdk` によって解決された `javac` のパスを返す。存在しない場合はコンパイル時に設定された値（デフォルトは `javac`）を返す。 |
| `inline std::string nuevoNombreUTF8(const std::string & estrecho)` | システムのネイティブエンコーディングの文字列を JNI に渡すために UTF-8 に変換する。POSIX ではそのまま返す。 |
| `std::string detalleExcepcion(JNIEnv * env)` | 未処理の Java 例外があれば、そのメッセージを、メッセージがなければそのクラスの単純名を返し、例外をクリアする。例外がない場合は空文字列を返す。 |
| `std::string leerCadena(JNIEnv * env,jstring valor)` | Java 文字列の UTF-8 の内容を返す。`env` または `valor` が null の場合や読み込めない場合は空文字列を返す。 |
| `std::string contextoHerramientas(const std::string & classesDir)` | エラーメッセージに付け加えるための、キャッシュフォルダ、クラスフォルダ、および解決された `javac`、JVM、JDK のパスを含む複数行のテキストブロックを返す。 |
| `void * comoObjeto(jlong objeto)` | Java から受け取った `long` ハンドルを、エンジンのオブジェクトへの不透明なポインターに変換する。 |
| `jstring nativoNombre(JNIEnv * env,jclass,jlong objeto)` | `Nativo.nombre` の JNI 実装。オブジェクトの名前を Java 文字列として返す（ない場合は空）。 |
| `jfloat nativoPosicionX(JNIEnv *,jclass,jlong o)` | `Nativo.posicionX` の JNI 実装。オブジェクトの位置の X 座標を返す。 |
| `jfloat nativoPosicionY(JNIEnv *,jclass,jlong o)` | `Nativo.posicionY` の JNI 実装。オブジェクトの位置の Y 座標を返す。 |
| `jfloat nativoPosicionZ(JNIEnv *,jclass,jlong o)` | `Nativo.posicionZ` の JNI 実装。オブジェクトの位置の Z 座標を返す。 |
| `void nativoFijarPosicion(JNIEnv *,jclass,jlong o,jfloat x,jfloat y,jfloat z)` | `Nativo.fijarPosicion` の JNI 実装。オブジェクトの位置を設定する。 |
| `jboolean nativoFijarVelocidadHorizontal(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | `Nativo.fijarVelocidadHorizontal` の JNI 実装。オブジェクトの剛体のワールド水平速度（X、Z）を設定する。`RigidBody` がない場合は `false` を返す。 |
| `jboolean nativoSaltar(JNIEnv *,jclass,jlong o,jfloat velocidad)` | `Nativo.saltar` の JNI 実装。ボディが接地している場合、指定した速度でジャンプを適用する。ジャンプしたかどうかを返す。 |
| `jstring nativoEtiqueta(JNIEnv * env,jclass,jlong objeto)` | `Nativo.etiqueta` の JNI 実装。オブジェクトのタグを Java 文字列として返す（ない場合は空）。 |
| `jboolean nativoTieneEtiqueta(JNIEnv * env,jclass,jlong objeto,jstring etiqueta)` | `Nativo.tieneEtiqueta` の JNI 実装。オブジェクトが指定したタグを持つかどうかを返す。タグが null の場合は `false` を返す。 |
| `jlong nativoObjetoDeCollider(JNIEnv *,jclass,jlong collider)` | `Nativo.objetoDeCollider` の JNI 実装。コライダーを所有するオブジェクトのハンドルを返す。ない場合は 0 を返す。 |
| `void nativoFijarEscala(JNIEnv *,jclass,jlong o,jfloat x,jfloat y,jfloat z)` | `Nativo.fijarEscala` の JNI 実装。オブジェクトのスケールを設定する。 |
| `void nativoFijarRotacion(JNIEnv *,jclass,jlong o,jfloat a,jfloat x,jfloat y,jfloat z)` | `Nativo.fijarRotacion` の JNI 実装。オブジェクトの回転を角度と軸で設定する。 |
| `jfloat nativoRotacion(JNIEnv *,jclass,jlong objeto,int eje)` | `eje` に応じてオブジェクトの回転の成分を返す。0 はラジアン単位の角度、1、2、3 は単位軸の X、Y、Z 成分である。 |
| `jfloat nativoEscala(JNIEnv *,jclass,jlong objeto,int eje)` | `eje`（0 = X、1 = Y、それ以外 = Z）に応じて、オブジェクトのスケールの成分を返す。 |
| `jfloat nativoRotacionAngulo(JNIEnv * e,jclass c,jlong o)` | `Nativo.rotacionAngulo` の JNI 実装。オブジェクトの回転角をラジアン単位で返す。 |
| `jfloat nativoRotacionEjeX(JNIEnv * e,jclass c,jlong o)` | `Nativo.rotacionEjeX` の JNI 実装。回転軸の X 成分を返す。 |
| `jfloat nativoRotacionEjeY(JNIEnv * e,jclass c,jlong o)` | `Nativo.rotacionEjeY` の JNI 実装。回転軸の Y 成分を返す。 |
| `jfloat nativoRotacionEjeZ(JNIEnv * e,jclass c,jlong o)` | `Nativo.rotacionEjeZ` の JNI 実装。回転軸の Z 成分を返す。 |
| `jfloat nativoEscalaX(JNIEnv * e,jclass c,jlong o)` | `Nativo.escalaX` の JNI 実装。オブジェクトの X スケールを返す。 |
| `jfloat nativoEscalaY(JNIEnv * e,jclass c,jlong o)` | `Nativo.escalaY` の JNI 実装。オブジェクトの Y スケールを返す。 |
| `jfloat nativoEscalaZ(JNIEnv * e,jclass c,jlong o)` | `Nativo.escalaZ` の JNI 実装。オブジェクトの Z スケールを返す。 |
| `void nativoImprimir(JNIEnv * env,jclass,jstring texto)` | `Nativo.imprimir` の JNI 実装。テキストをエンジンのコンソールに書き込む。null の文字列は無視する。 |
| `jint nativoReproducirSonido(JNIEnv * env,jclass,jstring ruta,jfloat volumen,jboolean bucle)` | `Nativo.reproducirSonido` の JNI 実装。指定した音量とループ設定でサウンドファイルを再生する。0 以上のハンドルを返し、パスが null の場合や再生できなかった場合は -1 を返す。 |
| `void nativoDetenerSonido(JNIEnv *,jclass,jint handle)` | `Nativo.detenerSonido` の JNI 実装。指定したハンドルのサウンドを停止する。 |
| `jboolean nativoReproducirMusica(JNIEnv * env,jclass,jstring ruta,jfloat volumen,jfloat fundido)` | `Nativo.reproducirMusica` の JNI 実装。指定した音量とフェードで音楽トラックを再生する。パスが null の場合や再生できなかった場合は `false` を返す。 |
| `void nativoDetenerMusica(JNIEnv *,jclass,jfloat fundido)` | `Nativo.detenerMusica` の JNI 実装。指定した時間のフェードアウトで音楽を停止する。 |
| `void nativoVolumenMusica(JNIEnv *,jclass,jfloat volumen)` | `Nativo.volumenMusica` の JNI 実装。音楽の音量を設定する。 |
| `jlong nativoObjetoPorNombre(JNIEnv * env,jclass,jstring nombre)` | `Nativo.objetoPorNombre` の JNI 実装。その名前を持つオブジェクトのハンドルを返す。存在しない場合や名前が null の場合は 0 を返す。 |
| `jlong nativoObjetoPorId(JNIEnv *,jclass,jint id)` | `Nativo.objetoPorId` の JNI 実装。その永続 ID を持つオブジェクトのハンドルを返す。ない場合は 0 を返す。 |
| `jlong nativoObjetoPorEtiqueta(JNIEnv * env,jclass,jstring etiqueta)` | `Nativo.objetoPorEtiqueta` の JNI 実装。そのタグを持つ最初のオブジェクトのハンドルを返す。ない場合やタグが null の場合は 0 を返す。 |
| `jboolean nativoTecla(JNIEnv * env,jstring tecla,int consulta)` | `consulta` に応じて、指定した名前のキーの状態を問い合わせる。0 は押し続けている、1 はこのフレームで押された、それ以外の値はこのフレームで離されたことを示す。名前が null の場合は `false` を返す。 |
| `jboolean nativoTeclaSostiene(JNIEnv * env,jclass,jstring tecla)` | `Nativo.teclaSostiene` の JNI 実装。指定した名前のキーが押し続けられているかどうかを返す。 |
| `jboolean nativoTeclaPresionada(JNIEnv * env,jclass,jstring tecla)` | `Nativo.teclaPresionada` の JNI 実装。指定した名前のキーがこのフレームで押されたかどうかを返す。 |
| `jboolean nativoTeclaSoltada(JNIEnv * env,jclass,jstring tecla)` | `Nativo.teclaSoltada` の JNI 実装。指定した名前のキーがこのフレームで離されたかどうかを返す。 |
| `jfloat nativoDeltaMouseX(JNIEnv *,jclass)` | `Nativo.deltaMouseX` の JNI 実装。フレーム内のマウスの水平方向の移動量を返す。 |
| `jfloat nativoDeltaMouseY(JNIEnv *,jclass)` | `Nativo.deltaMouseY` の JNI 実装。フレーム内のマウスの垂直方向の移動量を返す。 |
| `jfloat nativoMasa(JNIEnv *,jclass,jlong o)` | `Nativo.masa` の JNI 実装。剛体の質量を返す（0 = 静的またはボディなし）。 |
| `jboolean nativoFijarMasa(JNIEnv *,jclass,jlong o,jfloat masa)` | `Nativo.fijarMasa` の JNI 実装。剛体の質量を設定する。オブジェクトが必要なコンポーネントを持たない場合は `false` を返す。 |
| `jboolean nativoUsaGravedad(JNIEnv *,jclass,jlong o)` | `Nativo.usaGravedad` の JNI 実装。剛体が重力を使うかどうかを返す。 |
| `jboolean nativoFijarUsoGravedad(JNIEnv *,jclass,jlong o,jboolean usar)` | `Nativo.fijarUsoGravedad` の JNI 実装。剛体の重力を有効または無効にする。オブジェクトが必要なコンポーネントを持たない場合は `false` を返す。 |
| `jfloat nativoEscalaGravedad(JNIEnv *,jclass,jlong o)` | `Nativo.escalaGravedad` の JNI 実装。剛体の重力スケール係数を返す。 |
| `jboolean nativoFijarEscalaGravedad(JNIEnv *,jclass,jlong o,jfloat escala)` | `Nativo.fijarEscalaGravedad` の JNI 実装。剛体の重力スケール係数を設定する。オブジェクトが必要なコンポーネントを持たない場合は `false` を返す。 |
| `jfloat nativoFriccion(JNIEnv *,jclass,jlong o)` | `Nativo.friccion` の JNI 実装。剛体の摩擦を返す。 |
| `jboolean nativoFijarFriccion(JNIEnv *,jclass,jlong o,jfloat friccion)` | `Nativo.fijarFriccion` の JNI 実装。剛体の摩擦を設定する。オブジェクトが必要なコンポーネントを持たない場合は `false` を返す。 |
| `jboolean nativoFreezeEje(JNIEnv *,jclass,jlong o,jint eje,bool rotacion)` | 剛体の指定した軸（0 = X、1 = Y、2 = Z）で、回転（`rotacion` が真の場合）または位置が固定されているかどうかを返す。 |
| `jboolean nativoPosicionCongelada(JNIEnv * e,jclass c,jlong o,jint eje)` | `Nativo.posicionCongelada` の JNI 実装。指定した軸でボディの位置が固定されているかどうかを返す。 |
| `jboolean nativoRotacionCongelada(JNIEnv * e,jclass c,jlong o,jint eje)` | `Nativo.rotacionCongelada` の JNI 実装。指定した軸でボディの回転が固定されているかどうかを返す。 |
| `jboolean nativoFijarFreeze(JNIEnv *,jclass,jlong o,jboolean x,jboolean y,jboolean z,bool rotacion)` | 剛体の回転（`rotacion` が真の場合）または位置を軸ごとに固定または解放する。オブジェクトがボディを持たない場合は `false` を返す。 |
| `jboolean nativoFijarFreezePosicion(JNIEnv * e,jclass c,jlong o,jboolean x,jboolean y,jboolean z)` | `Nativo.fijarFreezePosicion` の JNI 実装。ボディの位置を X、Y、Z で固定または解放する。オブジェクトが必要なコンポーネントを持たない場合は `false` を返す。 |
| `jboolean nativoFijarFreezeRotacion(JNIEnv * e,jclass c,jlong o,jboolean x,jboolean y,jboolean z)` | `Nativo.fijarFreezeRotacion` の JNI 実装。ボディの回転を X、Y、Z で固定または解放する。オブジェクトが必要なコンポーネントを持たない場合は `false` を返す。 |
| `void nativoFijarGravedadGlobal(JNIEnv *,jclass,jfloat x,jfloat y,jfloat z)` | `Nativo.fijarGravedadGlobal` の JNI 実装。物理ワールドのグローバル重力ベクトルを設定する。 |
| `jfloat nativoGravedadGlobalEje(JNIEnv *,jclass,int eje)` | `eje`（0 = X、2 = Z、それ以外 = Y）に応じて、グローバル重力の成分を返す。 |
| `jfloat nativoGravedadGlobalX(JNIEnv * e,jclass c)` | `Nativo.gravedadGlobalX` の JNI 実装。グローバル重力の X 成分を返す。 |
| `jfloat nativoGravedadGlobalY(JNIEnv * e,jclass c)` | `Nativo.gravedadGlobalY` の JNI 実装。グローバル重力の Y 成分を返す。 |
| `jfloat nativoGravedadGlobalZ(JNIEnv * e,jclass c)` | `Nativo.gravedadGlobalZ` の JNI 実装。グローバル重力の Z 成分を返す。 |
| `jlong nativoCrearObjeto(JNIEnv * env,jclass,jstring nombre,jlong padre)` | `Nativo.crearObjeto` の JNI 実装。指定した名前（null の場合は名前なし）のオブジェクトを `padre` の子として作成し、そのハンドルを返す。オブジェクトはフレームの終了時にシーンに入る。 |
| `jboolean nativoDestruirObjeto(JNIEnv *,jclass,jlong o)` | `Nativo.destruirObjeto` の JNI 実装。フレームの終了時に削除されるようオブジェクトをマークする。マークできたかどうかを返す。 |
| `jlong nativoClonarObjeto(JNIEnv *,jclass,jlong original,jlong padre)` | `Nativo.clonarObjeto` の JNI 実装。オブジェクトのディープコピーをコンポーネントとともに `padre`（0 の場合はルート）の子として作成し、そのハンドルを返す。 |
| `jboolean nativoAgregarColliderEsfera(JNIEnv *,jclass,jlong o,jfloat radio)` | `Nativo.agregarColliderEsfera` の JNI 実装。指定した半径の球体コライダーを追加する。オブジェクトがすでにコライダーを持っている場合は `false` を返す。 |
| `jboolean nativoAgregarColliderCubo(JNIEnv *,jclass,jlong o,jfloat radio)` | `Nativo.agregarColliderCubo` の JNI 実装。指定した半辺長の立方体コライダーを追加する。オブジェクトがすでにコライダーを持っている場合は `false` を返す。 |
| `jboolean nativoAgregarRigidBody(JNIEnv *,jclass,jlong o,jfloat masa)` | `Nativo.agregarRigidBody` の JNI 実装。指定した質量の剛体を追加する。コライダーがない場合やすでにボディを持っている場合は `false` を返す。 |
| `jlong nativoInstanciarPrefab(JNIEnv * env,jclass,jstring nombre,jlong padre)` | `Nativo.instanciarPrefab` の JNI 実装。指定した名前のプレハブを `padre` の子としてインスタンス化する。インスタンスのルートのハンドルを返し、名前が null の場合や存在しない場合は 0 を返す。 |
| `jobjectArray nativoListarPrefabs(JNIEnv * env,jclass)` | `Nativo.listarPrefabs` の JNI 実装。利用可能なプレハブの名前を持つ Java 配列を返す。リストがない場合は `null` を返す。 |
| `jlong nativoInterfazDeObjeto(JNIEnv * env,jclass,jstring nombreObjeto)` | `Nativo.interfazDeObjeto` の JNI 実装。指定した名前のオブジェクトのインターフェース（`InterfaceComponent`）のハンドルを返す。存在しない場合は 0 を返す。 |
| `jboolean nativoInterfazActiva(JNIEnv *,jclass,jlong interfaz)` | `Nativo.interfazActiva` の JNI 実装。インターフェースがアクティブかどうかを返す。 |
| `void nativoInterfazEstablecerActiva(JNIEnv *,jclass,jlong interfaz,jboolean activa)` | `Nativo.interfazEstablecerActiva` の JNI 実装。インターフェースを有効または無効にする。 |
| `jboolean nativoInterfazEstablecerEstado(JNIEnv * env,jclass,jlong interfaz,jstring jsonEstado)` | `Nativo.interfazEstablecerEstado` の JNI 実装。インターフェースの状態ツリーを指定した JSON オブジェクトで置き換える。テキストが null の場合や有効な JSON でない場合は `false` を返す。 |
| `jboolean nativoInterfazEstablecerValor(JNIEnv * env,jclass,jlong interfaz,jstring clave,jstring valorJson)` | `Nativo.interfazEstablecerValor` の JNI 実装。インターフェースの状態の JSON Pointer パス `clave` に JSON リテラル `valorJson` を設定する。いずれかの引数が null の場合や操作に失敗した場合は `false` を返す。 |
| `jstring nativoInterfazValor(JNIEnv * env,jclass,jlong interfaz,jstring rutaJson)` | `Nativo.interfazValor` の JNI 実装。インターフェースが指定したパスで公開している値を JSON テキストとして返す。存在しない場合は `null` を返す。 |
| `jlong nativoInterfazNativaDeObjeto(JNIEnv * env,jclass,jstring nombreObjeto)` | `Nativo.interfazNativaDeObjeto` の JNI 実装。指定した名前のオブジェクトの `Canvas`、またはそのオブジェクトを含む Canvas のハンドルを返す。存在しない場合は 0 を返す。 |
| `jboolean nativoInterfazNativaVisible(JNIEnv *,jclass,jlong interfaz)` | `Nativo.interfazNativaVisible` の JNI 実装。`Canvas` が表示されているかどうかを返す。 |
| `void nativoInterfazNativaEstablecerVisible(JNIEnv *,jclass,jlong interfaz,jboolean visible)` | `Nativo.interfazNativaEstablecerVisible` の JNI 実装。`Canvas` を表示または非表示にする。 |
| `jboolean nativoInterfazNativaEstablecerTexto(JNIEnv * env,jclass,jlong interfaz,jstring idWidget,jstring texto)` | `Nativo.interfazNativaEstablecerTexto` の JNI 実装。`Canvas` の要素 `idWidget` のテキストを変更する。いずれかの引数が null の場合や要素が存在しない場合は `false` を返す。 |
| `jboolean nativoInterfazNativaEstablecerVisibleWidget(JNIEnv * env,jclass,jlong interfaz,jstring idWidget,jboolean visible)` | `Nativo.interfazNativaEstablecerVisibleWidget` の JNI 実装。`Canvas` の要素 `idWidget` を表示または非表示にする。id が null の場合や要素が存在しない場合は `false` を返す。 |
| `jboolean nativoInterfazNativaBotonPulsado(JNIEnv * env,jclass,jlong interfaz,jstring idWidget)` | `Nativo.interfazNativaBotonPulsado` の JNI 実装。`Canvas` のボタン `idWidget` がこのフレームで押されたかどうかを返す。 |
| `jboolean nativoInterfazNativaBotonSostiene(JNIEnv * env,jclass,jlong interfaz,jstring idWidget)` | `Nativo.interfazNativaBotonSostiene` の JNI 実装。`Canvas` のボタン `idWidget` が押し続けられているかどうかを返す。 |
| `jboolean nativoInterfazNativaBotonSobre(JNIEnv * env,jclass,jlong interfaz,jstring idWidget)` | `Nativo.interfazNativaBotonSobre` の JNI 実装。ポインターが `Canvas` のボタン `idWidget` の上にあるかどうかを返す。 |
| `jboolean nativoInterfazNativaEstablecerTamanoWidget(JNIEnv * env,jclass,jlong interfaz,jstring idWidget,jfloat w,jfloat h)` | `Nativo.interfazNativaEstablecerTamanoWidget` の JNI 実装。要素 `idWidget` の幅と高さを変更する。id が null の場合や要素が存在しない場合は `false` を返す。 |
| `jboolean nativoInterfazNativaEstablecerColorWidget(JNIEnv * env,jclass,jlong interfaz,jstring idWidget,jfloat r,jfloat g,jfloat b,jfloat a)` | `Nativo.interfazNativaEstablecerColorWidget` の JNI 実装。要素 `idWidget` の RGBA 色を変更する。id が null の場合や要素が存在しない場合は `false` を返す。 |
| `jboolean nativoInterfazNativaEstablecerPosicionWidget(JNIEnv * env,jclass,jlong interfaz,jstring idWidget,jfloat x,jfloat y)` | 要素 `idWidget` の位置を変更する。id が null の場合や要素が存在しない場合は `false` を返す。 |
| `jboolean nativoEmisorActivo(JNIEnv *,jclass,jlong o)` | `Nativo.emisorActivo` の JNI 実装。オブジェクトのパーティクルエミッターがアクティブかどうかを返す。 |
| `jboolean nativoEmisorEstablecerActivo(JNIEnv *,jclass,jlong o,jboolean activo)` | `Nativo.emisorEstablecerActivo` の JNI 実装。パーティクルエミッターを有効または無効にする。オブジェクトがエミッターを持たない場合は `false` を返す。 |
| `jboolean nativoEmisorFijarTasa(JNIEnv *,jclass,jlong o,jint cantidadPorSegundo)` | `Nativo.emisorFijarTasa` の JNI 実装。1 秒あたりに放出するパーティクル数を設定する。オブジェクトがエミッターを持たない場合は `false` を返す。 |
| `jboolean nativoEmisorEmitirRafaga(JNIEnv *,jclass,jlong o,jint cantidad)` | `Nativo.emisorEmitirRafaga` の JNI 実装。オブジェクトのグローバル位置で `cantidad` 個のパーティクルを即座に放出する。エミッターがない場合は `false` を返す。 |
| `jboolean nativoAnimador2DFijarRango(JNIEnv *,jclass,jlong o,jint primerFrame,jint ultimoFrame,jfloat fps,jboolean bucle)` | `Nativo.animador2DFijarRango` の JNI 実装。`Animador2D` にフレーム範囲、1 秒あたりのフレーム数、ループを設定する。オブジェクトが必要なコンポーネントを持たない場合は `false` を返す。 |
| `jboolean nativoAnimador2DReproducir(JNIEnv *,jclass,jlong o,jboolean reproduciendo)` | `Nativo.animador2DReproducir` の JNI 実装。`Animador2D` を再生または一時停止する。オブジェクトが必要なコンポーネントを持たない場合は `false` を返す。 |
| `jboolean nativoAnimador2DReiniciar(JNIEnv *,jclass,jlong o)` | `Nativo.animador2DReiniciar` の JNI 実装。`Animador2D` を最初のフレームにリセットする。オブジェクトが必要なコンポーネントを持たない場合は `false` を返す。 |
| `jboolean nativoSpriteFijarTinte(JNIEnv *,jclass,jlong o,jfloat r,jfloat g,jfloat b,jfloat a)` | `Nativo.spriteFijarTinte` の JNI 実装。`SpriteRenderer` の RGBA ティントを設定する。オブジェクトが必要なコンポーネントを持たない場合は `false` を返す。 |
| `jboolean nativoSpriteFijarFlipX(JNIEnv *,jclass,jlong o,jboolean flip)` | `Nativo.spriteFijarFlipX` の JNI 実装。`SpriteRenderer` を水平方向に反転する。オブジェクトが必要なコンポーネントを持たない場合は `false` を返す。 |
| `jboolean nativoEstaActivo(JNIEnv *,jclass,jlong o)` | `Nativo.estaActivo` の JNI 実装。オブジェクトがアクティブかどうかを返す。 |
| `void nativoFijarActivo(JNIEnv *,jclass,jlong o,jboolean activo)` | `Nativo.fijarActivo` の JNI 実装。オブジェクトをアクティブまたは非アクティブにする。 |
| `jboolean nativoMaterialFijarDifuso(JNIEnv *,jclass,jlong o,jfloat r,jfloat g,jfloat b)` | `Nativo.materialFijarDifuso` の JNI 実装。オブジェクトのマテリアルのディフューズ色を設定する。オブジェクトが必要なコンポーネントを持たない場合は `false` を返す。 |
| `jboolean nativoMaterialFijarEmision(JNIEnv *,jclass,jlong o,jfloat r,jfloat g,jfloat b)` | `Nativo.materialFijarEmision` の JNI 実装。オブジェクトのマテリアルのエミッション色を設定する。オブジェクトが必要なコンポーネントを持たない場合は `false` を返す。 |
| `jboolean nativoAnimadorClip(JNIEnv * env,jclass,jlong o,jstring rutaClip)` | `Nativo.animadorClip` の JNI 実装。指定したパスの `AnimadorTransform` クリップを割り当てる。パスが null の場合やコンポーネントがない場合は `false` を返す。 |
| `jboolean nativoAnimadorReproducir(JNIEnv *,jclass,jlong o)` | `Nativo.animadorReproducir` の JNI 実装。オブジェクトの `AnimadorTransform` を再生する。オブジェクトが必要なコンポーネントを持たない場合は `false` を返す。 |
| `jboolean nativoAnimadorPausar(JNIEnv *,jclass,jlong o)` | `Nativo.animadorPausar` の JNI 実装。オブジェクトの `AnimadorTransform` を一時停止する。オブジェクトが必要なコンポーネントを持たない場合は `false` を返す。 |
| `jboolean nativoAnimadorReiniciar(JNIEnv *,jclass,jlong o)` | `Nativo.animadorReiniciar` の JNI 実装。オブジェクトの `AnimadorTransform` をリセットする。オブジェクトが必要なコンポーネントを持たない場合は `false` を返す。 |
| `jboolean nativoEsqueletoReproducirClip(JNIEnv * env,jclass,jlong o,jstring nombreClip,jfloat duracionBlend,jboolean bucle)` | `Nativo.esqueletoReproducirClip` の JNI 実装。指定したブレンド時間とループ設定で、名前を指定したクリップを `AnimadorEsqueletico` で再生する。名前が null の場合やコンポーネントがない場合は `false` を返す。 |
| `jboolean nativoEsqueletoFijarVelocidad(JNIEnv *,jclass,jlong o,jfloat velocidad)` | `Nativo.esqueletoFijarVelocidad` の JNI 実装。`AnimadorEsqueletico` の再生速度を設定する。オブジェクトが必要なコンポーネントを持たない場合は `false` を返す。 |
| `jboolean nativoEsqueletoPausar(JNIEnv *,jclass,jlong o)` | `Nativo.esqueletoPausar` の JNI 実装。`AnimadorEsqueletico` を一時停止する。オブジェクトが必要なコンポーネントを持たない場合は `false` を返す。 |
| `jboolean nativoEsqueletoReanudar(JNIEnv *,jclass,jlong o)` | `Nativo.esqueletoReanudar` の JNI 実装。`AnimadorEsqueletico` を再開する。オブジェクトが必要なコンポーネントを持たない場合は `false` を返す。 |
| `jfloat nativoTerrenoObtenerAltura(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | `Nativo.terrenoObtenerAltura` の JNI 実装。ワールド位置 (x, z) における地形表面の高さを返す。オブジェクトが `Terreno` を持たない場合は 0 を返す。 |
| `jfloat nativoTerrenoNormalX(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | `Nativo.terrenoNormalX` の JNI 実装。(x, z) における地形の法線の X 成分を返す。データがない場合は 0 を返す。 |
| `jfloat nativoTerrenoNormalY(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | `Nativo.terrenoNormalY` の JNI 実装。(x, z) における地形の法線の Y 成分を返す。データがない場合は 1 を返す。 |
| `jfloat nativoTerrenoNormalZ(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | `Nativo.terrenoNormalZ` の JNI 実装。(x, z) における地形の法線の Z 成分を返す。データがない場合は 0 を返す。 |
| `jboolean nativoTerrenoEsHueco(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | `Nativo.terrenoEsHueco` の JNI 実装。ワールド位置 (x, z) が地形の穴のセルに該当するかどうかを返す。 |
| `jint nativoTerrenoObtenerCapaDominante(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | `Nativo.terrenoObtenerCapaDominante` の JNI 実装。(x, z) における地形の支配的なテクスチャレイヤーのインデックスを返す。データがない場合は -1 を返す。 |
| `jboolean nativoSpriteFijarTextura(JNIEnv * env,jclass,jlong o,jstring ruta)` | `Nativo.spriteFijarTextura` の JNI 実装。`SpriteRenderer` のテクスチャを指定したパスに変更する。パスが null の場合やコンポーネントがない場合は `false` を返す。 |
| `jlongArray nativoObjetosPorEtiqueta(JNIEnv * env,jclass,jstring etiqueta)` | `Nativo.objetosPorEtiqueta` の JNI 実装。そのタグを持つすべてのオブジェクトのハンドルを含む配列 `long[]` を返す（ない場合や null の場合は空）。 |
| `jlongArray nativoObjetosPorNombre(JNIEnv * env,jclass,jstring nombre)` | `Nativo.objetosPorNombre` の JNI 実装。その名前を持つすべてのオブジェクトのハンドルを含む配列 `long[]` を返す（ない場合や null の場合は空）。 |
| `jfloat nativoDistanciaEntreObjetos(JNIEnv *,jclass,jlong a,jlong b)` | `Nativo.distanciaEntreObjetos` の JNI 実装。2 つのオブジェクトのグローバル位置間の 3D ユークリッド距離を返す。 |
| `jstring nativoInterfazNativaListarWidgets(JNIEnv * env,jclass,jlong interfaz)` | `Nativo.interfazNativaListarWidgets` の JNI 実装。`Canvas` の要素の名前を改行で区切って返す（ない場合は空）。 |
| `jboolean nativoBotonMouseSostiene(JNIEnv *,jclass,jint boton)` | `Nativo.botonMouseSostiene` の JNI 実装。マウスボタン（0 左、1 右、2 中央）が押し続けられているかどうかを返す。 |
| `jboolean nativoBotonMousePresionado(JNIEnv *,jclass,jint boton)` | `Nativo.botonMousePresionado` の JNI 実装。マウスボタンがこのフレームで押されたかどうかを返す。 |
| `jboolean nativoBotonMouseSoltado(JNIEnv *,jclass,jint boton)` | `Nativo.botonMouseSoltado` の JNI 実装。マウスボタンがこのフレームで離されたかどうかを返す。 |
| `void nativoFijarCursorBloqueado(JNIEnv *,jclass,jboolean bloqueado)` | `Nativo.fijarCursorBloqueado` の JNI 実装。一人称操作のためにカーソルをロックして非表示にするか、解放する。 |
| `jboolean nativoCursorBloqueado(JNIEnv *,jclass)` | `Nativo.cursorBloqueado` の JNI 実装。カーソルがロックされているかどうかを返す。 |
| `jboolean nativoFijarCamaraActiva(JNIEnv *,jclass,jlong objetoCamara)` | `Nativo.fijarCamaraActiva` の JNI 実装。シーンのアクティブカメラを、指定した `CameraComponent` を持つオブジェクトに変更する。できたかどうかを返す。 |
| `jboolean nativoAccionActiva(JNIEnv * env,jclass,jstring nombre)` | `Nativo.accionActiva` の JNI 実装。指定した名前の入力アクションがアクティブかどうかを返す。名前が null の場合は `false` を返す。 |
| `jboolean nativoAccionPresionada(JNIEnv * env,jclass,jstring nombre)` | `Nativo.accionPresionada` の JNI 実装。指定した名前の入力アクションがこのフレームでアクティブになったかどうかを返す。 |
| `jboolean nativoAccionSoltada(JNIEnv * env,jclass,jstring nombre)` | `Nativo.accionSoltada` の JNI 実装。指定した名前の入力アクションがこのフレームで解放されたかどうかを返す。 |
| `jfloat nativoAccionValor(JNIEnv * env,jclass,jstring nombre)` | `Nativo.accionValor` の JNI 実装。指定した名前の入力アクションのアナログ値を返す。名前が null の場合は 0 を返す。 |
| `jfloatArray nativoAccionEje2D(JNIEnv * env,jclass,jstring nombre)` | `Nativo.accionEje2D` の JNI 実装。指定した名前のアクションの 2D 軸の X 値と Y 値を持つ配列 `float[2]` を返す（名前が null の場合は 0, 0）。 |
| `jboolean nativoAccionDefinir(JNIEnv * env,jclass,jstring nombre,jint tipo)` | `Nativo.accionDefinir` の JNI 実装。指定した名前の入力アクションを指定した型（0 デジタル、1 1D 軸、2 2D 軸）で定義する。名前が null の場合や操作に失敗した場合は `false` を返す。 |
| `jboolean nativoAccionAgregarBinding(JNIEnv * env,jclass,jstring nombre,jstring dispositivo,jstring codigo,jfloat escala,jint componente)` | `Nativo.accionAgregarBinding` の JNI 実装。デバイス、コード、スケール、成分を持つバインディングをアクションに追加する。名前またはコードが null の場合や操作に失敗した場合は `false` を返す。 |
| `jboolean nativoAccionReemplazarBindings(JNIEnv * env,jclass,jstring nombre,jstring dispositivo,jstring codigo)` | `Nativo.accionReemplazarBindings` の JNI 実装。アクションのバインディングを、指定したデバイスとコードを持つ 1 つのバインディングで置き換える。名前またはコードが null の場合や操作に失敗した場合は `false` を返す。 |
| `jstring nativoAccionUltimaTeclaPresionada(JNIEnv * env,jclass)` | `Nativo.accionUltimaTeclaPresionada` の JNI 実装。フレーム内で最後に押されたキーまたはボタンの名前を返す。ない場合は空文字列を返す。 |
| `jstring nativoAccionListarJson(JNIEnv * env,jclass)` | `Nativo.accionListarJson` の JNI 実装。現在の入力アクションマップを JSON で返す（ない場合は `{}`）。 |
| `jboolean nativoAccionGuardarPerfil(JNIEnv * env,jclass,jstring rutaOpcional)` | `Nativo.accionGuardarPerfil` の JNI 実装。プレイヤーのカスタムバインディングを、指定したパス、または null か空の場合はデフォルトのプロファイルパスでディスクに保存する。保存できたかどうかを返す。 |
| `jboolean nativoAccionRestablecer(JNIEnv *,jclass)` | `Nativo.accionRestablecer` の JNI 実装。バインディングをプロジェクトのデフォルト値に戻す。できたかどうかを返す。 |
| `jlong nativoInterfazGraficaDeObjeto(JNIEnv * env,jclass,jstring nombreObjeto)` | `Nativo.interfazGraficaDeObjeto` の JNI 実装。指定した名前のオブジェクトの `InterfazGrafica` コンポーネントのハンドルを返す。ない場合は 0 を返す。 |
| `jboolean nativoInterfazCapaActiva(JNIEnv * env,jclass,jlong ig,jstring idCapa)` | `Nativo.interfazCapaActiva` の JNI 実装。`InterfazGrafica` のレイヤー `idCapa` がアクティブかどうかを返す。id が null の場合は `false` を返す。 |
| `jboolean nativoInterfazCapaEstablecerActiva(JNIEnv * env,jclass,jlong ig,jstring idCapa,jboolean activa)` | `Nativo.interfazCapaEstablecerActiva` の JNI 実装。`InterfazGrafica` のレイヤー `idCapa` を有効または無効にする。id が null の場合やレイヤーが存在しない場合は `false` を返す。 |
| `jboolean nativoInterfazEstadoFijar(JNIEnv * env,jclass,jlong ig,jstring clave,jstring valorJson)` | `Nativo.interfazEstadoFijar` の JNI 実装。`InterfazGrafica` の状態のキー `clave` に JSON リテラル `valorJson` を設定する。いずれかの引数が null の場合や操作に失敗した場合は `false` を返す。 |
| `jstring nativoInterfazEstadoLeer(JNIEnv * env,jclass,jlong ig,jstring clave)` | `Nativo.interfazEstadoLeer` の JNI 実装。`InterfazGrafica` の状態におけるキーの値を JSON テキストとして返す。ない場合は空文字列を返す。 |
| `jboolean nativoInterfazCapaBotonPulsado(JNIEnv * env,jclass,jlong ig,jstring idCapa,jstring idWidget)` | `Nativo.interfazCapaBotonPulsado` の JNI 実装。レイヤー `idCapa` のボタン `idWidget` がこのフレームで押されたかどうかを返す。 |
| `jboolean nativoInterfazCapaBotonSostiene(JNIEnv * env,jclass,jlong ig,jstring idCapa,jstring idWidget)` | `Nativo.interfazCapaBotonSostiene` の JNI 実装。レイヤー `idCapa` のボタン `idWidget` が押し続けられているかどうかを返す。 |
| `jboolean nativoInterfazCapaBotonSobre(JNIEnv * env,jclass,jlong ig,jstring idCapa,jstring idWidget)` | `Nativo.interfazCapaBotonSobre` の JNI 実装。ポインターがレイヤー `idCapa` のボタン `idWidget` の上にあるかどうかを返す。 |
| `jboolean nativoCargarEscena(JNIEnv * env,jclass,jstring nombre)` | `Nativo.cargarEscena` の JNI 実装。フレームの終了時に、その名前または id のシーンへの切り替えを要求する。null の場合や存在しない場合は `false` を返す。 |
| `jstring nativoEscenaActual(JNIEnv * env,jclass)` | `Nativo.escenaActual` の JNI 実装。開いているシーンの名前を返す。ない場合は空文字列を返す。 |
| `jint nativoCantidadEscenas(JNIEnv *,jclass)` | `Nativo.cantidadEscenas` の JNI 実装。プロジェクトのシーン数を返す。 |
| `jstring nativoNombreEscena(JNIEnv * env,jclass,jint indice)` | `Nativo.nombreEscena` の JNI 実装。指定した位置のシーンの名前を返す。範囲外の場合は空文字列を返す。 |
| `jfloat nativoLuzAmbiente(JNIEnv *,jclass,jint canal)` | `Nativo.luzAmbiente` の JNI 実装。環境光の色のチャンネル（0 R、1 G、2 B）を返す。 |
| `void nativoFijarLuzAmbiente(JNIEnv *,jclass,jfloat r,jfloat g,jfloat b)` | `Nativo.fijarLuzAmbiente` の JNI 実装。シーンの環境光の色を設定する。 |
| `jboolean nativoNieblaActiva(JNIEnv *,jclass)` | `Nativo.nieblaActiva` の JNI 実装。フォグが有効かどうかを返す。 |
| `void nativoFijarNieblaActiva(JNIEnv *,jclass,jboolean activa)` | `Nativo.fijarNieblaActiva` の JNI 実装。フォグを有効または無効にする。 |
| `jfloat nativoColorNiebla(JNIEnv *,jclass,jint canal)` | `Nativo.colorNiebla` の JNI 実装。フォグの色のチャンネル（0 R、1 G、2 B）を返す。 |
| `void nativoFijarColorNiebla(JNIEnv *,jclass,jfloat r,jfloat g,jfloat b)` | `Nativo.fijarColorNiebla` の JNI 実装。フォグの色を設定する。 |
| `jfloat nativoNieblaInicio(JNIEnv *,jclass)` | `Nativo.nieblaInicio` の JNI 実装。フォグが始まる、カメラからの距離を返す。 |
| `jfloat nativoNieblaFin(JNIEnv *,jclass)` | `Nativo.nieblaFin` の JNI 実装。フォグがシーンを完全に覆う、カメラからの距離を返す。 |
| `void nativoFijarDistanciaNiebla(JNIEnv *,jclass,jfloat inicio,jfloat fin)` | `Nativo.fijarDistanciaNiebla` の JNI 実装。フォグの開始距離と終了距離を設定する。 |
| `jint nativoTareaEnSegundoPlano(JNIEnv *,jclass,jobject trabajo,jobject alTerminar)` | `Nativo.tareaEnSegundoPlano` の JNI 実装。`Runnable` `trabajo` をバックグラウンドスレッドのキューに入れ、指定されていれば完了時に `alTerminar` をメインスレッドで実行する。Java の参照はタスクが終了するまで保持される。タスクの id を返し、`trabajo` が null の場合は 0 を返す。 |
| `jint nativoTareaEnHiloPrincipal(JNIEnv *,jclass,jobject funcion)` | `Nativo.tareaEnHiloPrincipal` の JNI 実装。メインスレッドで実行されるよう `Runnable` をキューに入れる。タスクの id を返し、null の場合は 0 を返す。 |
| `jint nativoTareaDespues(JNIEnv *,jclass,jfloat segundos,jobject funcion)` | `Nativo.tareaDespues` の JNI 実装。`segundos` 後にメインスレッドで実行されるよう `Runnable` をスケジュールする。タスクの id を返し、null の場合は 0 を返す。 |
| `jboolean nativoTareaCancelar(JNIEnv *,jclass,jint id)` | `Nativo.tareaCancelar` の JNI 実装。その id のタスクをキャンセルする。存在していたかどうかを返す。 |
| `jboolean nativoTareaCancelada(JNIEnv *,jclass)` | `Nativo.tareaCancelada` の JNI 実装。現在のスレッドで実行中のタスクがキャンセルされたかどうかを返す。 |
| `jboolean nativoEsHiloPrincipal(JNIEnv *,jclass)` | `Nativo.esHiloPrincipal` の JNI 実装。現在のスレッドがメインスレッドかどうかを返す（メインスレッドがまだ登録されていない場合は `true`）。 |
| `jboolean nativoRedIniciarServidor(JNIEnv *,jclass,jint puerto,jint maxJugadores,jstring clave,jint idJuego,jstring ipEscucha,jboolean jugadorLocal)` | `Nativo.redIniciarServidor` の JNI 実装。ポート、最大プレイヤー数、パスワード、ゲーム id、待ち受け IP、任意のローカルプレイヤーを指定してネットワークサーバーを開始する。サービスがない場合や失敗した場合は `false` を返す。 |
| `jboolean nativoRedConectar(JNIEnv *,jclass,jstring direccion,jint puerto,jstring clave,jstring datosEntrada,jint idJuego)` | `Nativo.redConectar` の JNI 実装。アドレス、ポート、パスワード、参加データ、ゲーム id を指定してサーバーへの接続を開始する。結果は通知で届く。アドレスが null の場合や開始できなかった場合は `false` を返す。 |
| `void nativoRedDesconectar(JNIEnv *,jclass)` | `Nativo.redDesconectar` の JNI 実装。ネットワーク接続またはサーバーを閉じる。 |
| `jboolean nativoRedExpulsar(JNIEnv *,jclass,jint jugador)` | `Nativo.redExpulsar` の JNI 実装。指定したプレイヤーをキックする（サーバーのみ）。できたかどうかを返す。 |
| `jint nativoRedEstado(JNIEnv *,jclass)` | `Nativo.redEstado` の JNI 実装。ネットワークの状態を返す。0 は切断、1 はサーバー、2 は接続中、3 は接続済みである。 |
| `jint nativoRedMiId(JNIEnv *,jclass)` | `Nativo.redMiId` の JNI 実装。自身のプレイヤー id（0 サーバー、1 から 16 クライアント）を返す。切断されている場合は -1 を返す。 |
| `jintArray nativoRedJugadores(JNIEnv *,jclass)` | `Nativo.redJugadores` の JNI 実装。接続中のプレイヤーの id を含む配列 `int[]` を返す。 |
| `jfloat nativoRedPing(JNIEnv *,jclass,jint jugador)` | `Nativo.redPing` の JNI 実装。そのプレイヤーとの往復時間をミリ秒単位で返す。不明な場合は -1 を返す。 |
| `jfloat nativoRedPerdida(JNIEnv *,jclass,jint jugador)` | `Nativo.redPerdida` の JNI 実装。そのプレイヤーとの間で失われたパケットの割合（0 から 1）を返す。 |
| `jint nativoRedUltimoMotivo(JNIEnv *,jclass)` | `Nativo.redUltimoMotivo` の JNI 実装。最後の切断または失敗の理由コードを返す（0 はなし）。 |
| `jboolean nativoRedEnviar(JNIEnv *,jclass,jint destino,jstring tipo,jbyteArray datos,jint canal)` | `Nativo.redEnviar` の JNI 実装。指定した型のメッセージを、`datos` のバイト列とともに、指定したチャンネル（0 非信頼、1 信頼、2 順序保証）で宛先に送信する。型が null の場合や失敗した場合は `false` を返す。 |
| `jint nativoRedSuscribir(JNIEnv *,jclass,jint aviso,jstring tipo,jobject oyente)` | `Nativo.redSuscribir` の JNI 実装。指定したネットワーク通知とメッセージ型に対して Java リスナーを登録し、解除されるまでグローバル参照で保持する。サブスクリプションの id を返し、失敗した場合は 0 を返す。 |
| `jboolean nativoRedDesuscribir(JNIEnv *,jclass,jint id)` | `Nativo.redDesuscribir` の JNI 実装。その id のネットワークのサブスクリプションを解除する。存在していたかどうかを返す。 |
| `jboolean nativoCargarEscenaIndice(JNIEnv *,jclass,jint indice)` | `Nativo.cargarEscenaIndice` の JNI 実装。プロジェクトのリスト内の指定した位置にあるシーンへの切り替えを要求する。存在しない場合や、そのフレームですでに要求があった場合は `false` を返す。 |
| `jboolean nativoRecargarEscena(JNIEnv *,jclass)` | `Nativo.recargarEscena` の JNI 実装。開いているシーンを最初から読み込み直す。要求できたかどうかを返す。 |
| `jstring nativoEscenaActualId(JNIEnv *,jclass)` | `Nativo.escenaActualId` の JNI 実装。開いているシーンの id を返す。ない場合は空文字列を返す。 |
| `jint nativoEscenaActualIndice(JNIEnv *,jclass)` | `Nativo.escenaActualIndice` の JNI 実装。プロジェクトのリスト内での開いているシーンの位置を返す。ない場合は -1 を返す。 |
| `jboolean nativoExisteEscena(JNIEnv *,jclass,jstring nombreOId)` | `Nativo.existeEscena` の JNI 実装。その名前または id のシーンが存在するかどうかを返す。 |
| `jint nativoEscenaSuscribir(JNIEnv *,jclass,jint aviso,jobject oyente)` | `Nativo.escenaSuscribir` の JNI 実装。指定したシーン変更通知に対して Java リスナーをグローバル参照で保持して登録する。サブスクリプションの id を返し、失敗した場合は 0 を返す。 |
| `jboolean nativoEscenaDesuscribir(JNIEnv *,jclass,jint id)` | `Nativo.escenaDesuscribir` の JNI 実装。その id のシーンのサブスクリプションを解除する。存在していたかどうかを返す。 |
| `jboolean nativoRedCambiarEscenaParaTodos(JNIEnv *,jclass,jstring nombre)` | `Nativo.redCambiarEscenaParaTodos` の JNI 実装。サーバーから、すべてのプレイヤーのシーンを変更する。サーバーでない場合、シーンが存在しない場合、または変更が進行中の場合は `false` を返す。 |
| `jboolean nativoPartidaFijarNumero(JNIEnv *,jclass,jstring clave,jdouble valor)` | `Nativo.partidaFijarNumero` の JNI 実装。数値をそのキーでセーブデータに保存する。キーが null の場合や失敗した場合は `false` を返す。 |
| `jboolean nativoPartidaFijarTexto(JNIEnv *,jclass,jstring clave,jstring valor)` | `Nativo.partidaFijarTexto` の JNI 実装。テキストをそのキーでセーブデータに保存する。いずれかの引数が null の場合や失敗した場合は `false` を返す。 |
| `jboolean nativoPartidaFijarLogico(JNIEnv *,jclass,jstring clave,jboolean valor)` | `Nativo.partidaFijarLogico` の JNI 実装。論理値をそのキーでセーブデータに保存する。キーが null の場合や失敗した場合は `false` を返す。 |
| `jboolean nativoPartidaFijarJson(JNIEnv *,jclass,jstring clave,jstring json)` | `Nativo.partidaFijarJson` の JNI 実装。JSON 値（リストまたはオブジェクト）をそのキーでセーブデータに保存する。いずれかの引数が null の場合や JSON が有効でない場合は `false` を返す。 |
| `jint nativoPartidaTipo(JNIEnv *,jclass,jstring clave)` | `Nativo.partidaTipo` の JNI 実装。セーブデータの型を返す。0 は存在しない、1 は数値、2 はテキスト、3 は論理値、4 は JSON である。 |
| `jdouble nativoPartidaNumero(JNIEnv *,jclass,jstring clave,jdouble porDefecto)` | `Nativo.partidaNumero` の JNI 実装。そのキーで保存されている数値を返す。存在しない場合や別の型の場合は `porDefecto` を返す。 |
| `jstring nativoPartidaTexto(JNIEnv *,jclass,jstring clave)` | `Nativo.partidaTexto` の JNI 実装。そのキーで保存されているテキストを返す。存在しない場合や別の型の場合は `null` を返す。 |
| `jboolean nativoPartidaLogico(JNIEnv *,jclass,jstring clave,jboolean porDefecto)` | `Nativo.partidaLogico` の JNI 実装。そのキーで保存されている論理値を返す。存在しない場合や別の型の場合は `porDefecto` を返す。 |
| `jstring nativoPartidaJson(JNIEnv *,jclass,jstring clave)` | `Nativo.partidaJson` の JNI 実装。そのキーで保存されている JSON をテキストとして返す。存在しない場合や別の型の場合は `null` を返す。 |
| `jboolean nativoPartidaBorrar(JNIEnv *,jclass,jstring clave)` | `Nativo.partidaBorrar` の JNI 実装。セーブデータからキーを削除する。存在していたかどうかを返す。 |
| `void nativoPartidaLimpiar(JNIEnv *,jclass)` | `Nativo.partidaLimpiar` の JNI 実装。すべてのセーブデータを削除する。 |
| `jint nativoPartidaCantidad(JNIEnv *,jclass)` | `Nativo.partidaCantidad` の JNI 実装。セーブデータのキー数を返す。 |
| `jstring nativoPartidaClave(JNIEnv *,jclass,jint indice)` | `Nativo.partidaClave` の JNI 実装。アルファベット順で指定した位置にあるキーを返す。範囲外の場合は `null` を返す。 |
| `jboolean nativoPartidaGuardar(JNIEnv *,jclass,jstring ruta)` | `Nativo.partidaGuardar` の JNI 実装。すべてのセーブデータを、ゲームの作業フォルダーからの相対パスの JSON ファイルに書き込む。保存できたかどうかを返す。 |
| `jboolean nativoPartidaCargar(JNIEnv *,jclass,jstring ruta)` | `Nativo.partidaCargar` の JNI 実装。セーブデータを指定した JSON ファイルのデータで置き換える。失敗した場合は何も変更せず `false` を返す。 |
| `jboolean nativoLlevarObjetoAEscena(JNIEnv *,jclass,jlong objeto)` | `Nativo.llevarObjetoAEscena` の JNI 実装。次のシーン変更時に遷移先のシーンへ移動させるため、オブジェクトとその子をマークする。ハンドルが 0 の場合や、サービステーブルがその関数を提供していない場合は `false` を返す。 |
| `jboolean nativoMantenerObjetoEntreEscenas(JNIEnv *,jclass,jlong objeto,jboolean mantener)` | `Nativo.mantenerObjetoEntreEscenas` の JNI 実装。シーン変更を通じて存続するよう、オブジェクトをマークまたはマーク解除する。ハンドルが 0 の場合や、サービステーブルがその関数を提供していない場合は `false` を返す。 |
| `jboolean nativoEsObjetoPersistente(JNIEnv *,jclass,jlong objeto)` | `Nativo.esObjetoPersistente` の JNI 実装。オブジェクトがシーン間で永続とマークされているかどうかを返す。 |
| `jlong nativoEventoSuscribir(JNIEnv * env,jclass,jstring nombreEvento,jlong filtroObjeto,jstring etiquetaA,jstring etiquetaB,jstring claveUnica,jobject oyente)` | `Nativo.eventoSuscribir` の JNI 実装。オブジェクト、2 つのタグ、一意キーによる任意のフィルター付きで、指定した名前のイベントに Java リスナーをグローバル参照で保持して登録する。サブスクリプションの id を返し、名前またはリスナーが null の場合や失敗した場合は 0 を返す。 |
| `jboolean nativoEventoDesuscribir(JNIEnv *,jclass,jlong id)` | `Nativo.eventoDesuscribir` の JNI 実装。その id のイベントのサブスクリプションを解除する。存在していたかどうかを返す。 |
| `jboolean nativoEventoPublicar(JNIEnv * env,jclass,jstring nombre,jstring datos,jlong emisor)` | `Nativo.eventoPublicar` の JNI 実装。指定した名前のイベントを、データテキストと送信元オブジェクトとともに発行する。名前が null の場合や失敗した場合は `false` を返す。 |
| `jboolean nativoEventoEsDelMotor(JNIEnv * env,jclass,jstring nombre)` | `Nativo.eventoEsDelMotor` の JNI 実装。名前がエンジン固有のイベントに該当するかどうかを返す。 |
| `jint nativoEventoCantidadSuscriptores(JNIEnv * env,jclass,jstring nombre)` | `Nativo.eventoCantidadSuscriptores` の JNI 実装。指定した名前のイベントの購読者数を返す。 |
| `jboolean nativoObjetoValido(JNIEnv *,jclass,jlong objeto)` | `Nativo.objetoValido` の JNI 実装。ハンドルが現在のシーンで生存しているオブジェクトに対応するかどうかを返す。 |
| `jboolean nativoReproducirMusicaBucle(JNIEnv * env,jclass,jstring ruta,jfloat volumen,jfloat fundido,jboolean bucle)` | `Nativo.reproducirMusicaBucle` の JNI 実装。音量、フェード、ループを指定してトラックを再生する。必須の引数が null の場合や、サービステーブルがその関数を提供していない場合は `false` を返す。 |
| `jstring nativoMusicaActual(JNIEnv * env,jclass)` | `Nativo.musicaActual` の JNI 実装。現在の音楽トラックのパスを返す。ない場合は空文字列を返す。 |
| `jboolean nativoMusicaSonando(JNIEnv *,jclass)` | `Nativo.musicaSonando` の JNI 実装。音楽が再生中かどうかを返す。 |
| `jboolean nativoFijarEfectoPantalla(JNIEnv *,jclass,jstring,jfloat,jfloat)` | `Nativo.fijarEfectoPantalla` の JNI 実装。画面エフェクト（プロジェクトのフラグメントのパス）を、`segundos` かけて指定した強度まで有効化、フェード、または無効化する。必須の引数が null の場合や、サービステーブルがその関数を提供していない場合は `false` を返す。 |
| `jfloat nativoEfectoPantalla(JNIEnv *,jclass,jstring)` | `Nativo.efectoPantalla` の JNI 実装。画面エフェクトの現在の強度を返す（無効または利用できない場合は 0）。 |
| `jfloat nativoRaycastCapas(JNIEnv *,jclass,jfloat,jfloat,jfloat,jfloat,jfloat,jfloat,jfloat,jint)` | `Nativo.raycastCapas` の JNI 実装。原点から指定した方向と距離で、`mascara` のレイヤーのボディに対してレイを飛ばす。交点までの距離を返し、何にも当たらない場合や関数が利用できない場合は -1 を返す。 |
| `jint nativoMascaraDeCapa(JNIEnv *,jclass,jstring)` | `Nativo.mascaraDeCapa` の JNI 実装。指定した名前の物理レイヤーのマスクビットを返す。存在しない場合は 0 を返す。 |
| `jboolean nativoCuerpoDormido(JNIEnv *,jclass,jlong)` | `Nativo.cuerpoDormido` の JNI 実装。オブジェクトの剛体がスリープ状態かどうかを返す。 |
| `jboolean nativoDespertarCuerpo(JNIEnv *,jclass,jlong)` | `Nativo.despertarCuerpo` の JNI 実装。オブジェクトの剛体をスリープから復帰させる。必須の引数が null の場合や、サービステーブルがその関数を提供していない場合は `false` を返す。 |
| `jstring nativoCalidadPerfil(JNIEnv *,jclass)` | `Nativo.calidadPerfil` の JNI 実装。現在の品質プロファイル（`bajo`、`medio`、`alto`、または `personalizado`）を返す。 |
| `jboolean nativoCalidadFijarPerfil(JNIEnv *,jclass,jstring)` | `Nativo.calidadFijarPerfil` の JNI 実装。プロジェクトに保存せずに、プレイ中に品質プロファイルを適用する。必須の引数が null の場合や、サービステーブルがその関数を提供していない場合は `false` を返す。 |
| `jboolean nativoFijarParametroEfectoPantalla(JNIEnv *,jclass,jstring,jint,jfloat)` | `Nativo.fijarParametroEfectoPantalla` の JNI 実装。画面エフェクトの 4 つのパラメーターのうち 1 つ（インデックス 0 から 3）を設定する。必須の引数が null の場合や、サービステーブルがその関数を提供していない場合は `false` を返す。 |
| `void nativoQuitarEfectosPantalla(JNIEnv *,jclass)` | `Nativo.quitarEfectosPantalla` の JNI 実装。すべての画面エフェクトを無効にする。 |
| `jlong nativoObjetoActivoPorNombre(JNIEnv * env,jclass,jstring nombre)` | `Nativo.objetoActivoPorNombre` の JNI 実装。その名前を持つ最初のアクティブなオブジェクトのハンドルを返す。ない場合は 0 を返す。 |
| `jboolean nativoMantenerObjetoUnicoEntreEscenas(JNIEnv * env,jclass,jlong objeto,jstring clave)` | `Nativo.mantenerObjetoUnicoEntreEscenas` の JNI 実装。`clave` で識別される一意のインスタンスとして、オブジェクトをシーン間で維持する。必須の引数が null の場合や、サービステーブルがその関数を提供していない場合は `false` を返す。 |
| `jstring nativoDirectorioGuardado(JNIEnv * env,jclass)` | `Nativo.directorioGuardado` の JNI 実装。ユーザーの保存フォルダーを返す。ない場合は空文字列を返す。 |
| `jboolean nativoPartidaGuardarEnUsuario(JNIEnv * env,jclass,jstring nombreArchivoRelativo)` | `Nativo.partidaGuardarEnUsuario` の JNI 実装。セーブデータをユーザーの保存フォルダーからの相対パスのファイルに保存する。必須の引数が null の場合や、サービステーブルがその関数を提供していない場合は `false` を返す。 |
| `jboolean nativoPartidaCargarDeUsuario(JNIEnv * env,jclass,jstring nombreArchivoRelativo)` | `Nativo.partidaCargarDeUsuario` の JNI 実装。ユーザーの保存フォルダー内のファイルからセーブデータを読み込む。必須の引数が null の場合や、サービステーブルがその関数を提供していない場合は `false` を返す。 |
| `jint nativoPartidaGuardarEnUsuarioAsincrono(JNIEnv * env,jclass,jstring nombreArchivoRelativo,jobject alTerminar)` | `Nativo.partidaGuardarEnUsuarioAsincrono` の JNI 実装。バックグラウンドでセーブデータをユーザーフォルダーに保存し、指定されていれば終了時に Java リスナーを呼び出す。操作の id を返し、開始できなかった場合は 0 を返す。 |
| `jboolean nativoInterfazNativaAlgunBotonSostenido(JNIEnv *,jclass,jlong interfaz)` | `Nativo.interfazNativaAlgunBotonSostenido` の JNI 実装。`Canvas` のいずれかのボタンが押し続けられているかどうかを返す。 |
| `jboolean nativoInterfazCapaAlgunBotonSostenido(JNIEnv * env,jclass,jlong ig,jstring idCapa)` | `Nativo.interfazCapaAlgunBotonSostenido` の JNI 実装。`InterfazGrafica` のレイヤー `idCapa` のいずれかのボタンが押し続けられているかどうかを返す。 |
| `jboolean nativoMantenerObjetoUnicoEntreEscenasOpciones(JNIEnv * env,jclass,jlong objeto,jstring clave,jboolean reemplazarCopiasPorNombre)` | `Nativo.mantenerObjetoUnicoEntreEscenasOpciones` の JNI 実装。`mantenerObjetoUnicoEntreEscenas` と同じだが、同名のコピーを置き換えるオプションを持つ。サービステーブルがそのオプションをサポートしていない場合は、`false` でのみ機能する。 |
| `jboolean nativoPartidaGuardarEnUsuarioPorPrefijo(JNIEnv * env,jclass,jstring nombreArchivoRelativo,jstring prefijo)` | `Nativo.partidaGuardarEnUsuarioPorPrefijo` の JNI 実装。キーが `prefijo` で始まるセーブデータのみをユーザーフォルダーに保存する。必須の引数が null の場合や、サービステーブルがその関数を提供していない場合は `false` を返す。 |
| `jint nativoPartidaGuardarEnUsuarioPorPrefijoAsincrono(JNIEnv * env,jclass,jstring nombreArchivoRelativo,jstring prefijo,jobject alTerminar)` | `Nativo.partidaGuardarEnUsuarioPorPrefijoAsincrono` の JNI 実装。`partidaGuardarEnUsuarioPorPrefijo` と同様の処理を、バックグラウンドで、終了時の任意の Java リスナー付きで行う。操作の id を返し、開始できなかった場合は 0 を返す。 |
| `jboolean nativoPartidaCargarDeUsuarioOpciones(JNIEnv * env,jclass,jstring nombreArchivoRelativo,jboolean mezclar)` | `Nativo.partidaCargarDeUsuarioOpciones` の JNI 実装。ユーザーフォルダーからセーブデータを読み込み、置き換えるか、`mezclar` の場合は現在のデータと結合する。必須の引数が null の場合や、サービステーブルがその関数を提供していない場合は `false` を返す。 |
| `jlong nativoPartidaSuscribirCambio(JNIEnv * env,jclass,jstring claveOPrefijo,jboolean esPrefijo,jobject oyente)` | `Nativo.partidaSuscribirCambio` の JNI 実装。指定したキー、またはそのプレフィックスを持つ任意のキーが変化したときに呼び出される Java リスナーを登録する。サブスクリプションの id を返し、失敗した場合は 0 を返す。 |
| `jboolean nativoPartidaDesuscribirCambio(JNIEnv *,jclass,jlong id)` | `Nativo.partidaDesuscribirCambio` の JNI 実装。セーブデータの変更に対するサブスクリプションを解除する。id が正でない場合や存在しなかった場合は `false` を返す。 |
| `bool registrarNativos(const std::string & clasesDir,std::string & error)` | `RegisterNatives` を使って Java クラス `Nativo` のすべてのネイティブ関数を登録する。クラスが classpath にない場合や登録に失敗した場合は、メッセージを `error` に入れて `false` を返す。 |
| `bool asegurarSdkJavaCompilado(std::string & clasesDirOut,std::string & sdkDirOut,std::string & error)` | 埋め込みの Java SDK のソースを現在のランタイムバージョンのキャッシュに書き込み（バージョンが変わっていればクラスを空にする）、いずれかのクラスが欠けていれば `javac` でコンパイルする。クラスとソースのフォルダを返す。`javac` がない場合、またはコンパイルに失敗した場合は、`error` にメッセージを設定して `false` を返す。 |
| `bool cargarClaseJvmEnComportamiento(const std::string & clasesDir,const std::string & nombreClase,const std::string & fuente,const std::string & mtimeFuente,const char * lenguaje,bool incluirPrivadosKotlin,ComportamientoCargado & salida,std::string & error)` | 必要であれば JVM を起動し、ネイティブを登録し、専用のローダーでクラスを読み込み（フォルダ、クラス、ソースの日付ごとにキャッシュ）、そのコールバックを解決し、インスタンス化し、シリアライズ可能なフィールドを `salida` にリフレクションする。いずれかの段階が失敗した場合、または必須のメソッドが欠けている場合は、`error` にメッセージを設定して `false` を返す。 |

### [`Behaviour/Backends/BackendJavaNativosEscenas.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaNativosEscenas.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `const MotorScript::ScriptServices * srv()` | スクリプトサービスのテーブルが少なくともバージョン 22 を提供していればそれを返し、そうでなければ `nullptr` を返す。 |
| `JNIEnv * envPrincipal()` | 現在のスレッドがすでに JVM にアタッチされていればその `JNIEnv` を返し、そうでなければ `nullptr` を返す。 |
| `std::u16string aUtf16(const char * s)` | UTF-8 文字列を UTF-16 に変換し、無効なシーケンスを U+FFFD に置き換える。 |
| `jstring nuevaCadena(JNIEnv * env,const char * s)` | UTF-8 のテキストを UTF-16 に変換して Java 文字列を作成する。基本多言語面外の文字にも対応する。 |
| `std::string leerTexto(JNIEnv * env,jstring s)` | Java 文字列の内容を UTF-8 で返す。サロゲートペアは結合し、対になっていないものは U+FFFD に置き換える。`env` または `s` が null の場合は空を返す。 |
| `jstring textoONulo(JNIEnv * env,const char * s)` | `s` を含む Java 文字列を返す。`s` が null の場合は `null` を返す。 |
| `void llamarOyenteEscena(void * datos,const MotorScript::AvisoEscenaScript * a)` | 通知のシーンともう一方のシーンを渡して Java リスナーの `aviso(String, String)` を呼び出す。リスナーが例外をスローした場合は `std::cerr` に記述してクリアする。 |
| `void soltarOyenteEscena(void * datos)` | シーンリスナーの JNI グローバル参照を解放する。 |
| `jboolean jb(bool v)` | `bool` を `JNI_TRUE` または `JNI_FALSE` に変換する。 |
| `void llamarAlGuardarJava(void * datos,bool ok)` | 保存の結果を渡して Java コールバックの `listo(boolean)` を呼び出す。例外がスローされた場合は `std::cerr` に記述してクリアする。 |
| `void soltarAlGuardarJava(void * datos)` | 保存またはデータ変更の Java callback の JNI グローバル参照を解放する。 |
| `void llamarAlCambiarDatoJava(void * datos,const char * clave)` | 変更されたセーブデータのキーを渡して Java リスナーの `cambio(String)` を呼び出す。例外がスローされた場合は `std::cerr` に記述してクリアする。 |

### [`Behaviour/Backends/BackendJavaNativosEventos.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaNativosEventos.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `const MotorScript::ScriptServices * srv()` | エンジンのテーブル `ScriptServices` が存在し、そのバージョンが 24 以上であればそれを返す。そうでなければ `nullptr` を返す。 |
| `JNIEnv * envPrincipal()` | JVM が作成されており、現在のスレッドがそれにアタッチされていれば、現在のスレッドの `JNIEnv` を返す。そうでなければ `nullptr` を返す。 |
| `std::u16string aUtf16(const char * s)` | null 終端の UTF-8 文字列を UTF-16 に変換する。基本多言語面外のコードポイントにはサロゲートペアを使い、無効なシーケンスは U+FFFD に置き換える。`nullptr` の場合は空文字列を返す。 |
| `jstring nuevaCadena(JNIEnv * env,const char * s)` | UTF-8 文字列から、先に `aUtf16` で UTF-16 に変換して Java の `jstring` を作成する。 |
| `std::string leerTexto(JNIEnv * env,jstring s)` | Java の `jstring`（UTF-16）を UTF-8 の `std::string` に変換する。サロゲートペアを結合し、孤立したサロゲートは U+FFFD に置き換える。`env` または `s` が null の場合は空文字列を返す。 |
| `jlong aHandle(const void * ptr)` | エンジンのポインタを Java が受け取る `long` ハンドルに変換する。 |
| `void llamarOyenteEvento(void * datos,const MotorScript::EventoScriptC * ev)` | イベントのすべてのデータを渡して Java リスナーの `aviso` を呼び出す。名前、発生元、データ、送信者、さらに衝突の場合はオブジェクト、コライダー、ID、名前、タグ、点、法線、力積、センサーかどうかである。JNI のローカルフレームを使い、例外はすべて記述してクリアする。 |
| `void soltarOyenteEvento(void * datos)` | イベントリスナーの JNI グローバル参照を解放する。 |
| `jboolean jb(bool v)` | C++ の `bool` を `jboolean`（`JNI_TRUE` または `JNI_FALSE`）に変換する。 |

### [`Behaviour/Backends/BackendJavaNativosRed.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaNativosRed.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `const MotorScript::ScriptServices * srv()` | エンジンのテーブル `ScriptServices` が存在し、そのバージョンが 21 以上であればそれを返す。そうでなければ `nullptr` を返す。 |
| `JNIEnv * envPrincipal()` | JVM が作成されており、現在のスレッドがそれにアタッチされていれば、現在のスレッドの `JNIEnv` を返す。そうでなければ `nullptr` を返す。 |
| `std::string cadena(JNIEnv * env,jstring s)` | Java 文字列の UTF-8 の内容を返す。null の場合は空を返す。 |
| `void llamarOyente(void * datos,MotorScript::AvisoRedScript * a)` | プレイヤー、理由、メッセージのバイト列（メッセージ通知の場合のみ）、テキストを渡して Java リスナーの `aviso(int, int, byte[], String)` を呼び出す。参加要求の通知では、リスナーが受け入れるかどうかを通知に保存する。例外はすべて記述してクリアする。 |
| `void soltarOyente(void * datos)` | ネットワークリスナーの JNI グローバル参照を解放する。 |

### [`Behaviour/Backends/BackendJavaNativosTareas.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaNativosTareas.cpp)

#### `struct (無名)::RunnablesTarea`

タスクの `Runnable` への JNI グローバル参照のペア。主処理と、終了時に実行される処理を指す。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `JNIEnv * envDeEsteHilo()` | 現在のスレッドの `JNIEnv` を返す。まだアタッチされていなければデーモンスレッドとして JVM にアタッチする。JVM がない場合や失敗した場合は `nullptr` を返す。 |
| `void correr(jobject runnable)` | 現在のスレッドで Java の `Runnable` の `run()` を呼び出す。例外が送出された場合は `std::cerr` にその内容を出力し、例外をクリアする。 |
| `std::shared_ptr<RunnablesTarea> guardar(JNIEnv * env,jobject a,jobject b)` | null でない `Runnable` へのグローバル参照を持つ共有の `RunnablesTarea` を作成する。 |
| `TareasScript::Funcion liberador(std::shared_ptr<RunnablesTarea> r)` | 実行されたスレッドから `RunnablesTarea` のグローバル参照を解放する関数を返す。 |

### [`Behaviour/Backends/BackendKotlin.h`](../../FunshiEngineGL/src/Behaviour/Backends/BackendKotlin.h)

#### `class BackendKotlin`

Kotlin スクリプトバックエンド。埋め込みの Java SDK と Kotlin SDK に対して `kotlinc` で `.kt` をコンパイルし、JVM への読み込み、コールバック、フィールドのリフレクション（Kotlin のプライベートフィールドを含む）を内部の `BackendJava` に委譲する。

| 関数 | 説明 |
|---|---|
| `const char * lenguaje() const override` | `kotlin` を返す。 |
| `bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error) override` | マニフェストにプリコンパイル済みのクラスがあればそれを使う。なければコンパイル済みの SDK を確保し、コンパイル済みのクラスがない場合やその日付がソースより古い場合は `kotlinc` でソースを再コンパイルして、クラスを JVM に読み込む。ソースや `kotlinc` がない場合、コンパイルに失敗した場合、または読み込みに失敗した場合は、`error` にメッセージを設定して `false` を返す。 |
| `void descargar(ComportamientoCargado & comportamiento) override` | 所有者オブジェクトなしで `BackendJava::descargar` に委譲する。 |
| `void descargar(ComportamientoCargado & comportamiento,GameObject * owner) override` | `BackendJava::descargar` に委譲する。所有者があれば `detener` を呼び出し、インスタンスを解放する。 |
| `void llamarInicio(ComportamientoCargado & comportamiento,GameObject * owner) override` | `BackendJava::llamarInicio` に委譲する。 |
| `void llamarActivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | `BackendJava::llamarActivar` に委譲する。 |
| `void llamarDesactivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | `BackendJava::llamarDesactivar` に委譲する。 |
| `void llamarActualizar(ComportamientoCargado & comportamiento,GameObject * owner,float deltaTime) override` | `BackendJava::llamarActualizar` に委譲する。 |
| `void llamarDetener(ComportamientoCargado & comportamiento,GameObject * owner) override` | `BackendJava::llamarDetener` に委譲する。 |
| `void llamarContacto(ComportamientoCargado & comportamiento,GameObject * owner,Collider * propio,Collider * otro,TipoContacto tipo) override` | `BackendJava::llamarContacto` に委譲する。 |
| `void inyectar(ComportamientoCargado & comportamiento,const std::vector<ReflejoScripts::ValorCampo> & valores) override` | `BackendJava::inyectar` に委譲する。 |
| `std::vector<ReflejoScripts::ValorCampo> extraer(ComportamientoCargado & comportamiento) override` | `BackendJava::extraer` に委譲する。 |
| `static std::string kotlincRuta()` | 実行ファイルのディレクトリーを起点に `ResolucionKotlin` が検出した `kotlinc` のパスを返す。 |
| `static std::string kotlinStdlibRuta()` | `ResolucionKotlin` が検出した `kotlin-stdlib.jar` のパスを返す。 |
| `static bool disponible()` | 検出された `kotlinc` のパスが実行可能なコンパイラに対応するかどうかを返す。 |
| `static bool asegurarSdkKotlinCompilado(std::string & clasesDirOut,std::string & error)` | Java SDK がコンパイル済みであることを確保し、SDK フォルダに `FunshiSdk.kt` を書き込み、そのクラスが欠けているか古い場合は `kotlinc` でコンパイルする。クラスフォルダを `clasesDirOut` に返すか、`error` にメッセージを設定して `false` を返す。 |

### [`Behaviour/Backends/BackendKotlin.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendKotlin.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string leerTextoArchivo(const std::string & ruta)` | ファイルの内容全体を返す。開けない場合は空文字列を返す。 |
| `void escribirArchivoSiCambia(const std::string & ruta,const std::string & contenido)` | ファイルが存在しないか内容が異なる場合にのみ、必要なフォルダを作成して `contenido` を `ruta` に書き込む。 |
| `std::string mtimeArchivo(const std::string & ruta)` | ファイルの最終更新日時をテキストとして返す。読み取れない場合は空文字列を返す。 |

### [`Behaviour/Backends/BackendRust.h`](../../FunshiEngineGL/src/Behaviour/Backends/BackendRust.h)

#### `class BackendRust`

Rust スクリプトバックエンド。埋め込みの `funshi_sdk` SDK とリンクした動的ライブラリ `cdylib` に `rustc` で `.rs` をコンパイルして読み込み、エクスポートされた `funshi_rs_*` 関数を使ってインスタンスの作成、コールバックの呼び出し、JSON によるシリアライズ可能なフィールドの読み取りと注入を行う。

| 関数 | 説明 |
|---|---|
| `const char * lenguaje() const override` | `rust` を返す。 |
| `bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error) override` | マニフェストのプリコンパイル済みライブラリを使うか、ランタイムのバージョンごとのキャッシュに `rustc` で SDK とスクリプトをコンパイルし、それを読み込んで、必須シンボルと ABI バージョンを検証し、API テーブルとサービステーブルでインスタンスを作成し、そのフィールドを JSON から反映する。いずれかの手順が失敗した場合は、`error` にメッセージを設定して `false` を返す。 |
| `void descargar(ComportamientoCargado & comportamiento) override` | 所有者オブジェクトなしで、すなわち `detener` を呼び出さずに振る舞いをアンロードする。 |
| `void descargar(ComportamientoCargado & comportamiento,GameObject * owner) override` | 所有者があれば `funshi_rs_detener` を呼び出し、`funshi_rs_destruir` でインスタンスを破棄し、ライブラリを閉じて `comportamiento` をリセットする。 |
| `void llamarInicio(ComportamientoCargado & comportamiento,GameObject * owner) override` | ビヘイビアが有効で失敗していない場合、インスタンスの `funshi_rs_iniciar` を呼び出す。 |
| `void llamarActivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | ライブラリーがエクスポートしている場合、`funshi_rs_activar` を呼び出す。 |
| `void llamarDesactivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | ライブラリーがエクスポートしている場合、`funshi_rs_desactivar` を呼び出す。 |
| `void llamarActualizar(ComportamientoCargado & comportamiento,GameObject * owner,float deltaTime) override` | `deltaTime` で `funshi_rs_actualizar` を呼び出す。 |
| `void llamarDetener(ComportamientoCargado & comportamiento,GameObject * owner) override` | ライブラリーがエクスポートしている場合、`funshi_rs_detener` を呼び出す。 |
| `void llamarContacto(ComportamientoCargado & comportamiento,GameObject * owner,Collider * propio,Collider * otro,TipoContacto tipo) override` | ライブラリーがエクスポートしている場合、両コライダーと整数に変換した接触の種類を渡して `funshi_rs_contacto` を呼び出す。 |
| `void inyectar(ComportamientoCargado & comportamiento,const std::vector<ReflejoScripts::ValorCampo> & valores) override` | 値を `nombre=valor` 形式の行としてシリアライズし、インスタンスの `funshi_rs_inyectar_json` に渡す。ライブラリーがその関数をエクスポートしていない場合は何もしない。 |
| `std::vector<ReflejoScripts::ValorCampo> extraer(ComportamientoCargado & comportamiento) override` | `funshi_rs_campos_json` からフィールド（名前、型、値）の JSON 配列を取得し、その値を返す。関数がない場合や JSON が無効な場合は空のリストを返す。 |
| `static std::string rustcRuta()` | `ResolucionRust` が検出した `rustc` のパスを返す。 |
| `static std::string cargoRuta()` | `ResolucionRust` が検出した `cargo` のパスを返す。 |
| `static std::string cacheDir()` | Rust スクリプトのキャッシュフォルダを返す。Windows では `TEMP` 内、それ以外では `TMPDIR`（または `/tmp`）内の `funshi_scripts/rust` である。 |
| `static bool disponible()` | 検出された `rustc` のパスが実行可能なコンパイラに対応するかどうかを返す。 |

### [`Behaviour/Backends/BackendRust.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendRust.cpp)

#### `struct (無名)::DatosRust`

読み込まれたビヘイビアに対する `BackendRust` のプライベート状態。ライブラリの破棄、ライフサイクル、接触、JSON フィールドの各 `funshi_rs_*` 関数へのポインタを持つ。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string leerTexto(const std::string & ruta)` | ファイルの内容全体を返す。開けない場合は空文字列を返す。 |
| `void escribirSiCambia(const std::string & ruta,const std::string & contenido)` | ファイルがすでに同じ内容で存在する場合を除き、必要なフォルダを作成して `contenido` を `ruta` に書き込む。これにより不必要に更新日時を変えない。 |
| `std::string mtimeDe(const std::string & ruta)` | `ruta` の最終更新日時をテキスト（ファイルシステムの時計のカウント）で返す。読み取れない場合は空文字列を返す。 |
| `std::string extensionBiblioteca()` | プラットフォームの動的ライブラリの拡張子 `.dll`、`.dylib` または `.so` を返す。 |
| `std::string sanitizarNombreCrate(const std::string & nombre)` | 英数字以外の文字を `_` に置き換え、空になった場合や数字で始まる場合は先頭に `script_` を付けて、有効な crate 名を返す。 |
| `ReflejoScripts::TagTipo tagDesdeTexto(const std::string & tipo)` | JSON の型名（`int`、`float`、`double`、`bool`）に対応するフィールド型のタグを返す。それ以外はすべて `Texto` として扱う。 |

### [`Behaviour/Backends/BackendScript.h`](../../FunshiEngineGL/src/Behaviour/Backends/BackendScript.h)

#### `struct OpcionesCompilacionScript`

スクリプトのコンパイルオプション：`estricto`（警告をエラーとして扱う）、`capturarWarnings`（コンパイラの警告を返す）、`forzar`（キャッシュ内の成果物を無視する）、`reusadoCacheOut`（既存の成果物を再利用したかどうかをバックエンドが示す任意のポインタ）。

#### `class BackendScript`

スクリプト言語バックエンドのインターフェース。ソースを成果物にコンパイルして読み込み、ビヘイビアを `ComportamientoCargado` にインスタンス化し、ライフサイクル・接触コールバックを実行し、シリアライズ可能なフィールドを注入または抽出する。`BackendCpp`（共有ライブラリ）、`BackendJava`（JNI 経由の埋め込み JVM）、`BackendKotlin`、`BackendRust` が実装する。

| 関数 | 説明 |
|---|---|
| `virtual ~BackendScript() = default` | デフォルトの仮想デストラクター。 |
| `virtual const char * lenguaje() const = 0` | 純粋仮想メソッド。バックエンドの言語識別子（例えば `cpp` や `java`）を返す。 |
| `virtual bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error) = 0` | 純粋仮想メソッド。`fuente` をコンパイルし、成果物を読み込み、クラス `nombreClase` を `salida` にインスタンス化する。いずれかの手順が失敗した場合は `false` を返し、`error` にメッセージを残す。 |
| `virtual bool compilarYCargarConOpciones(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error,const OpcionesCompilacionScript & opciones,std::string * warningsOut=nullptr)` | `OpcionesCompilacionScript` と任意の警告出力を受け取るバリアント。デフォルト実装はオプションを無視し、`warningsOut` を空にして `compilarYCargar` に委譲する。 |
| `virtual bool tieneArtefactoVigente(const std::string & fuente,const std::string & nombreClase) const` | コンパイラを呼び出さずに、ソースに対して有効なプリコンパイル済みまたはキャッシュ済みの成果物が存在するかを示す。デフォルトの実装は `false` を返す。 |
| `virtual void descargar(ComportamientoCargado & comportamiento) = 0` | 純粋仮想メソッド。振る舞いのインスタンスと成果物を解放し、無効な状態にする。 |
| `virtual void descargar(ComportamientoCargado & comportamiento,GameObject * owner) = 0` | 純粋仮想メソッド。`descargar` と同じだが、実装が事前に停止コールバックを呼び出せるように所有者オブジェクトを受け取る。 |
| `virtual void llamarInicio(ComportamientoCargado & comportamiento,GameObject * owner) = 0` | 純粋仮想メソッド。`owner` に対してビヘイビアの開始コールバックを呼び出す。 |
| `virtual void llamarActivar(ComportamientoCargado & comportamiento,GameObject * owner)` | ビヘイビアのアクティブ化コールバックを呼び出す。デフォルトの実装は何もしない。 |
| `virtual void llamarDesactivar(ComportamientoCargado & comportamiento,GameObject * owner)` | ビヘイビアの非アクティブ化コールバックを呼び出す。デフォルトの実装は何もしない。 |
| `virtual void llamarActualizar(ComportamientoCargado & comportamiento,GameObject * owner,float deltaTime) = 0` | 純粋仮想メソッド。秒単位の `deltaTime` でフレームごとの更新コールバックを呼び出す。 |
| `virtual void llamarDetener(ComportamientoCargado & comportamiento,GameObject * owner) = 0` | 純粋仮想メソッド。ビヘイビアの停止コールバックを呼び出す。 |
| `virtual void llamarContacto(ComportamientoCargado &,GameObject *,Collider *,Collider *,TipoContacto)` | 自身のコライダーと相手のコライダー間の物理接触コールバック（開始、継続、終了）を呼び出す。デフォルトの実装は何もしない。 |
| `virtual void inyectar(ComportamientoCargado & comportamiento,const std::vector<ReflejoScripts::ValorCampo> & valores)` | シリアライズ可能なフィールドの値を名前で対応付けてインスタンスに書き込む。デフォルトの実装は `inyectarCampos` を使い、連続した C++ メモリーを持つインスタンスで有効である。 |
| `virtual std::vector<ReflejoScripts::ValorCampo> extraer(ComportamientoCargado & comportamiento)` | インスタンスのシリアライズ可能なフィールドの現在値を返す。デフォルト実装は `extraerCampos` を使う。 |

### [`Behaviour/Backends/CacheArtefactosCpp.h`](../../FunshiEngineGL/src/Behaviour/Backends/CacheArtefactosCpp.h)

#### `struct CacheArtefactosCpp::EstadoRegistro`

mutex で保護された C++ 成果物キャッシュのグローバル状態。成果物パスごとのコンパイル用 mutex、成果物ごとのアクティブな読み込み数、各ベースハッシュの最後の成果物、各成果物のベースハッシュを持つ。

#### `struct CacheArtefactosCpp::MemoHuellas`

mutex で保護された、読み込みセッションごとのバージョンフィンガープリントのメモ。開いているセッションの数、最初のセッションを開いたときと最後のセッションを閉じたときに変わる世代、ソースとインクルードディレクトリごとに計算済みのフィンガープリントを持つ。

#### `class CacheArtefactosCpp::SesionHuellas`

構築時にフィンガープリントのメモのセッションを開き、破棄時に閉じる RAII ガード。セッションは入れ子にできる。

| 関数 | 説明 |
|---|---|
| `SesionHuellas()` | コンストラクタ。`abrirSesionHuellas` でセッションを開く。 |
| `~SesionHuellas()` | デストラクター。`cerrarSesionHuellas` でセッションを閉じる。 |
| `SesionHuellas(const SesionHuellas &) = delete` | 削除されたコピーコンストラクタ。`SesionHuellas` はコピーできない。 |
| `SesionHuellas & operator =(const SesionHuellas &) = delete` | 削除されたコピー代入演算子。`SesionHuellas` はコピーできない。 |

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline std::uint64_t fnv1a64(const void * datos,std::size_t bytes,std::uint64_t semilla=14695981039346656037ULL)` | ハッシュを連鎖させるために `semilla` から開始して、`datos` の `bytes` バイトの 64 ビット FNV-1a ハッシュを返す。 |
| `inline std::uint64_t fnv1a64Texto(const std::string & texto,std::uint64_t semilla=14695981039346656037ULL)` | `semilla` から開始して、`texto` の内容の 64 ビット FNV-1a ハッシュを返す。 |
| `inline std::string hex64(std::uint64_t valor)` | `valor` を先頭をゼロで埋めた 16 桁の 16 進数として返す。 |
| `inline bool extraerIncludeDeLinea(const std::string & linea,std::string & rutaOut,bool & esComillasOut)` | 行が引用符または山括弧を使った `#include` ディレクティブであれば、インクルードされるパスを `rutaOut` に書き込み、引用符を使っているかどうかを `esComillasOut` に示して `true` を返す。それ以外の場合は `false` を返す。 |
| `inline void acumularHuellaArchivoRec(const std::filesystem::path & archivo,const std::vector<std::string> & dirsInclude,std::unordered_set<std::string> & visitados,std::uint64_t & h,int profundidad)` | ファイルのサイズと内容、および再帰的に、そのフォルダ内（ダブルクォートのみ）または `dirsInclude` 内で解決される各インクルードのサイズと内容を `h` に蓄積する。各ファイルは 1 回だけ訪問し、32 レベルと 256 ファイルに制限される。 |
| `inline std::string huellaVersionFuente(const std::string & fuente,const std::vector<std::string> & dirsInclude={})` | ソースと、そこから解決できるすべてのインクルードのフィンガープリントを 16 進数で返す。これらのファイルのいずれかが変わると値が変わる。 |
| `inline MemoHuellas & memoHuellas()` | `MemoHuellas` の唯一の（静的な）インスタンスを返す。 |
| `inline void abrirSesionHuellas()` | メモのセッションを開く。最初のセッションを開くとメモを空にして世代を変える。 |
| `inline void cerrarSesionHuellas()` | メモのセッションを閉じる。最後のセッションを閉じるとメモを空にして世代を変えるため、次の読み込みではファイルを読み直す。 |
| `inline std::string huellaVersionFuenteMemo(const std::string & fuente,const std::vector<std::string> & dirsInclude={})` | `huellaVersionFuente` と同じだが、セッションが開いている間は各ソースとインクルードディレクトリのフィンガープリントを一度だけ計算し、最後のセッションが閉じるまで再利用する。セッションがなければ毎回計算する。計算は mutex を保持せずに行う。 |
| `inline EstadoRegistro & registro()` | `EstadoRegistro` の唯一の（静的な）インスタンスを返す。 |
| `inline std::shared_ptr<std::mutex> lockCompilacion(const std::string & artefactoPath)` | 同じアーティファクトのコンパイルをスレッド間で直列化するため、アーティファクトのパスに関連付けられた共有の mutex を返す。存在しない場合は作成する。 |
| `inline void registrarCarga(const std::string & hashBase,const std::string & artefactoPath,const std::string & dirCache)` | 成果物のアクティブなロードを 1 つ数え、そのベースハッシュの最新の成果物として登録し、同じベースハッシュでロードされていない他の成果物をキャッシュフォルダから削除する。 |
| `inline void registrarDescarga(const std::string & artefactoPath)` | 成果物のアクティブなロードを 1 つ減らし、残りがなく同じベースハッシュでより新しい成果物が存在する場合は、その成果物と `.strict_ok` および `.warnings` ファイルをディスクから削除する。 |
| `inline std::uint64_t siguienteIdTemporal()` | コンパイル用の一時フォルダに名前を付けるための、スレッドセーフな増加する識別子を返す。 |

### [`Behaviour/Backends/ComandoCompilacionCpp.h`](../../FunshiEngineGL/src/Behaviour/Backends/ComandoCompilacionCpp.h)

#### `enum CompilacionCpp::Familia`

フラグの構文を決める C++ コンパイラファミリー：`Msvc`（`cl`、`clang-cl`）または `Gcc`（`g++`、`gcc`、`clang++`、`clang` およびバージョン付きの派生）。

#### `struct CompilacionCpp::DatosComando`

C++ スクリプトのコンパイルコマンドラインを組み立てるためのデータ。コンパイラ、クラス名、ソース、エンジンのヘッダーフォルダ、オブジェクトフォルダ（MSVC のみ）、出力成果物、警告を有効にするかエラーとして扱うかを持つ。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline std::string sinComillas(const std::string & valor)` | `valor` が二重引用符で囲まれていれば、それを除いたものを返す。 |
| `inline std::string runtimeFlag()` | コンパイル時に固定された MSVC のランタイムフラグ（`FUNSHI_CXX_RUNTIME_FLAG`）を引用符なしで返す。 |
| `inline std::string nombreEjecutable(const std::string & ruta)` | パスの実行ファイル名を、フォルダーと拡張子を除いて小文字で返す。 |
| `inline Familia familiaDe(const std::string & compiladorRuta)` | 実行ファイルの名前からコンパイラのファミリーを返す。認識できない場合は、Windows では `Msvc`、その他では `Gcc` を使う。 |
| `inline Familia familiaCompilador()` | コンパイル時に固定されたコンパイラ（`FUNSHI_CXX_COMPILER`）のファミリーを返す。 |
| `inline std::string flagsFamilia(Familia familia,const std::string & nombreClase)` | 最適化と `FUNSHI_NOMBRE_CLASE` マクロを指定して、スクリプトを C++17 の共有ライブラリとしてコンパイルするためのフラグを返す。MSVC ではランタイムを含めて `FUNSHI_CREAR_COMPORTAMIENTO` をエクスポートし、GCC では `-shared -fPIC` を、Linux ではさらに `-fno-gnu-unique` を使う。 |
| `inline std::string flagsCompilador(const std::string & nombreClase)` | コンパイル時に固定されたコンパイラのファミリーに対する `flagsFamilia` のフラグを返す。 |
| `inline std::vector<std::string> argumentosCompilacion(const DatosComando & datos)` | シェルや引用符を使わないコンパイルプロセスの引数を返す。コンパイラ、ファミリーのフラグ、エンジンのヘッダーのインクルード、警告フラグ（`/W4`/`/WX` または `-Wall -Wextra`/`-Werror`）、ソース、出力（MSVC では `/Fo` と `/Fe`、GCC では `-o`）である。 |

### [`Behaviour/Backends/ComandoCompilacionVcvars.h`](../../FunshiEngineGL/src/Behaviour/Backends/ComandoCompilacionVcvars.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline std::string vcvars64Ruta(const std::string & compiladorRuta)` | コンパイラが MSVC 系の場合、コンパイラのフォルダから上へたどって `Auxiliary/Build/vcvars64.bat` を検索し、そのパスを返す。見つからない場合やコンパイラが MSVC でない場合は空文字列を返す。 |
| `inline std::string elegirCompilador(const std::string & overrideEntorno,const std::string & horneado,bool hayToolsetEnMaquina)` | スクリプトのコンパイラを選択する。環境変数が定義されていればそれを、コンパイル時に固定されたものがマシン上に存在すればそれを、Visual Studio のツールセットがあれば `cl` を、それ以外の場合は最終的に `g++` を選ぶ。 |
| `inline std::vector<std::string> raicesVisualStudio()` | Visual Studio を探すフォルダーを返す。定義されていれば `VSINSTALLDIR` と `VCToolsInstallDir`、さらに Windows では `Program Files` の一般的なインストールフォルダーである。 |
| `inline std::string vcvars64EnRaices(const std::vector<std::string> & raices)` | 各ルートの年とエディションのサブフォルダで `VC/Auxiliary/Build/vcvars64.bat` を検索し、最初に見つかったパスを返す。見つからなければ空文字列を返す。 |
| `inline std::string comandoEntornoVcvars(const std::string & vcvarsRuta)` | `vcvarsRuta` を実行してから `set` を実行する `cmd` の引数を、Unicode 出力付きで返す。結果として得られる環境を取得するために使う。 |
| `inline std::wstring bloqueDesdeSet(const std::wstring & salida)` | `set` の出力を Windows の環境ブロック（`\0` で区切られ二重の `\0` で終端される `NOMBRE=valor`）に変換し、有効な名前を持たない行は無視する。変数が 3 つ未満の場合は空を返す。 |
| `inline std::wstring entornoVcvars(const std::string & vcvarsRuta)` | `cmd` で `vcvarsRuta` を実行し、`set` の UTF-16 出力を一時ファイルから読み込んで、結果の環境ブロックを返す。最後のパスの結果を mutex で保護してキャッシュする。パスが空の場合や失敗した場合は空を返す。 |
| `inline bool tieneFlag(const std::string & flags,const std::string & flag)` | `flag` が `flags` 内に空白で区切られた完全な単語として現れるかどうかを返す。 |

### [`Behaviour/Backends/ResolucionJdk.h`](../../FunshiEngineGL/src/Behaviour/Backends/ResolucionJdk.h)

#### `struct ResolucionJdk::Herramientas`

解決された JDK ツール。JVM ライブラリのパス、`javac` のパス、それらの取得元である JDK ルートを持つ。見つからなかった場合、各フィールドは空になる。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `template<typename ResLibjvm,typename ResJavac> inline Herramientas desdeRaices(const std::vector<std::string> & raices,ResLibjvm libjvmEn,ResJavac javacEn)` | `libjvmEn` が JVM を見つけた最初のルートのツールを、同じルートの `javac` とともに返す。どのルートにも JVM がない場合は空のツールを返す。 |
| `inline std::string raizDesdeLibjvm(const std::string & libjvm)` | JVM ライブラリーのパスからフォルダー `server` と `lib` または `bin` を上にたどって JDK のルートを推定する。名前に `jvm` を含まない場合はパスをそのまま返す。 |
| `template<typename ResJavac> inline Herramientas conBibliotecaHorneada(Herramientas actual,const std::string & biblioteca,bool existe,ResJavac javacEn)` | `actual` に JVM がなく、コンパイル時に固定されたライブラリが存在する場合は、そこから導いたルートとそのルートの `javac` とともにそれを使う。それ以外の場合は `actual` を変更せずに返す。 |
| `inline bool compiladorEjecutable(const std::string & javac)` | `javac` がフォルダを含まない名前（`PATH` から検索される）であるか、存在する通常ファイルへのパスである場合は `true` を返す。 |

### [`Behaviour/Backends/ResolucionKotlin.h`](../../FunshiEngineGL/src/Behaviour/Backends/ResolucionKotlin.h)

#### `struct ResolucionKotlin::Herramientas`

解決された Kotlin ツール。`kotlinc` のパス、`kotlin-stdlib.jar` のパス、インストールのルートを持つ。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline std::filesystem::path kotlincEnRaiz(const std::filesystem::path & raiz)` | ルート内の `bin/kotlinc`（Windows では `kotlinc.bat`、`.exe`、または `.cmd`）のパスを返す。存在しない場合は空のパスを返す。 |
| `inline std::filesystem::path stdlibEnRaiz(const std::filesystem::path & raiz)` | ルートの `lib` または `libexec/lib` にある `kotlin-stdlib.jar` のパスを返す。存在しない場合は空のパスを返す。 |
| `inline std::filesystem::path raizDesdeKotlinc(const std::filesystem::path & exe)` | シンボリックリンクを解決し `bin` から上にたどって、実行ファイル `kotlinc` からインストールのルートを返す。 |
| `inline std::vector<std::filesystem::path> raicesCandidatas(const std::string & exeDir=std::string ())` | Kotlin を探すルートを重複なしで返す。実行ファイルの隣、エンジンのツールチェーンフォルダー、`FUNSHI_DATA_DIR`、`KOTLIN_HOME`、各プラットフォームの一般的なインストール場所である。 |
| `inline Herramientas detectar(const std::string & exeDir=std::string ())` | `kotlinc` と標準ライブラリを検出する。まず `FUNSHI_KOTLINC`、次に候補のルート、最後に `PATH` を調べる。`FUNSHI_KOTLIN_STDLIB` が存在する場合は、見つかった `.jar` をそれで置き換える。何も見つからない場合、フィールドは空のままになる。 |
| `inline bool compiladorEjecutable(const std::string & kotlinc)` | `kotlinc` がフォルダを含まない名前（`PATH` から検索される）であるか、存在する通常ファイルへのパスである場合は `true` を返す。 |

### [`Behaviour/Backends/ResolucionRust.h`](../../FunshiEngineGL/src/Behaviour/Backends/ResolucionRust.h)

#### `struct ResolucionRust::Herramientas`

解決された Rust ツール。`rustc` と `cargo` のパスを持ち、見つからなかった場合は空になる。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline std::string nombreExe(const char * base)` | Windows では拡張子 `.exe` を付けた実行ファイル名を返し、それ以外ではそのまま返す。 |
| `inline std::vector<std::filesystem::path> directoriosCandidatos()` | `rustc` と `cargo` を探すフォルダを重複なしで返す。`CARGO_HOME/bin`、ユーザーの `.cargo/bin`、Windows 以外では `/usr/bin` と `/usr/local/bin`、および `PATH` のエントリである。 |
| `inline Herramientas detectar()` | `rustc` と `cargo` を検出する。`FUNSHI_RUSTC` が定義されていればそのコンパイラとそのフォルダの `cargo` を使い、そうでなければ候補のフォルダで両方を探す。 |
| `inline bool compiladorEjecutable(const std::string & rustc)` | `rustc` がフォルダを含まない名前（`PATH` から検索される）であるか、存在する通常ファイルへのパスである場合は `true` を返す。 |

### [`Behaviour/Backends/RutaCabecerasScript.h`](../../FunshiEngineGL/src/Behaviour/Backends/RutaCabecerasScript.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline std::string resolver(const std::string & configurado,const std::string & directorioEjecutable,const std::function<bool (const std::string &)> & existe)` | エンジンのヘッダーフォルダを解決する。絶対パスは存在すればそのまま返す。相対パスはそのまま試したあと、実行ファイルのディレクトリと組み合わせて試す。存在しない場合や `configurado` が空の場合は空文字列を返す。 |

### [`Behaviour/Backends/SondeoToolchain.h`](../../FunshiEngineGL/src/Behaviour/Backends/SondeoToolchain.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline const char * dispositivoNulo()` | プラットフォームの null デバイスを返す。Windows では `NUL`、その他では `/dev/null` である。 |
| `inline bool sondear(const std::string & herramienta,const std::string & flagVersion)` | 出力を破棄しながら `flagVersion` を付けてツールを実行し、終了コード 0 で終了した場合は `true` を返す。ツールが空の場合は `false` を返す。プロセスが終了するまでブロックする。 |

## Behaviour/Reflection

スクリプトのビヘイビア（`IScriptBehaviour`）のフィールドのリフレクションシステム。マクロ `REFLECT_*` は各メンバーにアクセスするラムダを持つディスクリプタ `DefCampo` を生成し、汎用コードはそれらを使ってインスタンス上のフィールドを読み書きし、名前でオブジェクトやコンポーネントへの参照を解決し、値のツリー `ValorCampo` を `.escena` ファイル内の自己記述的なバイナリ形式でシリアライズする。

### [`Behaviour/Reflection/BehaviourReflection.h`](../../FunshiEngineGL/src/Behaviour/Reflection/BehaviourReflection.h)

#### `enum ReflejoScripts::TagTipo`

リフレクションが扱うフィールドの型を列挙する：プリミティブ（`Entero`、`Flotante`、`Doble`、`Booleano`、`Texto`、`Vec3`）、それらのベクトル（`Enteros`、`Flotantes`、`Dobles`、`Booleanos`、`Textos`、`Vec3s`）、ネストした構造体（`Grupo`、`Grupos`）、`GameObject` への参照（`Objeto`、`Objetos`）、他のオブジェクトのコンポーネントへの参照（`Componente`）。数値はシリアライズ時に 1 バイトとして書き込まれる。

#### `struct ReflejoScripts::ValorCampo`

フィールドのリフレクションされた値。フィールド名、その `TagTipo`、内容を持つ `std::variant`（プリミティブ、プリミティブのベクトル、`Grupo` 用の `ValorCampo` のベクトル、`Grupos` 用のベクトルのベクトル）を保持する。オブジェクトとコンポーネントへの参照は名前として格納される。シリアライズされ、インスペクタで編集され、インスタンスに注入される表現である。

| 関数 | 説明 |
|---|---|
| `template<class T> const T & como() const` | `std::get` によって、内容への const 参照を型 `T` として返す。アクティブな候補が `T` でない場合は `std::bad_variant_access` を送出する。 |
| `template<class T> T & como()` | `std::get` によって、内容への変更可能な参照を型 `T` として返す。アクティブな候補が `T` でない場合は `std::bad_variant_access` を送出する。 |

#### `struct ReflejoScripts::DefCampo`

リフレクションされたフィールドの記述子。名前、`TagTipo`、参照されるコンポーネントの型（`Componente` の場合のみ）、インスタンス内のデータへのポインタを返すラムダ `acceder`、グループのサブフィールド、構造体のベクトル用のラムダ `contar`/`elemento`/`redimensionar`、スライダー表示用の任意の範囲を持つ。`REFLECT_*` マクロが呼び出す `crear*` 関数が生成する。

#### `struct ReflejoScripts::ResolverComponentes`

コンポーネントへの参照を解決するための関数のペア。`resolver` は所有者オブジェクトの名前とコンポーネントの型からコンポーネントへのポインタを取得し、`dueno` はポインタと型から所有者オブジェクトの名前を取得する。シーンが `fijarResolverComponentes` で登録する。

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `const char * nombreDeTag(TagTipo tag)` | タグ `tag` の読みやすい名前（例えば `"Entero"` や `"Grupos"`）を返す。列挙型のどの値にも該当しない場合は `"Desconocido"` を返す。 |
| `ValorCampo leerCampo(const DefCampo & def,void * instancia)` | `instancia` 内のフィールド `def` の現在値を読み取り、その `ValorCampo` を返す。グループおよびグループのベクターは再帰的に走査する。`GameObject*` はその `inputName` に、コンポーネントは登録されたコンポーネントリゾルバーによって所有者オブジェクトの名前に変換する（リゾルバーがない場合やポインターが null の場合は空文字列）。 |
| `void escribirCampo(const DefCampo & def,void * instancia,const ValorCampo & valor)` | `valor` の内容を `instancia` のフィールド `def` に書き込む。グループはサブフィールド名で対応付け、構造体のベクターは保存されたサイズに合わせてリサイズし、オブジェクトやコンポーネントの名前は登録されたリゾルバーでポインターに解決する（名前が空の場合やリゾルバーがない場合は `nullptr`）。内容がフィールドのタグと一致しない場合は `std::bad_variant_access` を送出する。 |
| `ValorCampo valorPorDefecto(const DefCampo & def)` | フィールド `def` の null 値をその名前とともに返す。`Grupo` の場合は、各サブフィールドのデフォルト値を再帰的に含める。 |
| `std::vector<ValorCampo> valoresPorDefecto(const std::vector<DefCampo> & defs)` | `defs` の各ディスクリプタのデフォルト値を同じ順序で含むベクターを返す。 |
| `std::vector<ValorCampo> alinearValores(std::vector<ValorCampo> leidos,const std::vector<DefCampo> & defs)` | 初期値なしで `leidos` を `defs` と名前で照合する。空のリストを渡した 3 引数版と等価であり、欠けているフィールドや互換でないフィールドは型の null 値を取る。 |
| `std::vector<ValorCampo> alinearValores(std::vector<ValorCampo> leidos,const std::vector<DefCampo> & defs,const std::vector<ValorCampo> & valoresIniciales)` | `leidos` の値を現在の記述子 `defs` と名前で照合し、記述子ごとにちょうど 1 つの値をその順序で返す。スカラー数値型の間および `Texto` から `Objeto` への変換を行う。欠けているフィールドや型が互換でないフィールドは、同じ名前とタグを持つ `valoresIniciales` の値を取り、ない場合は型の null 値を取る。 |
| `void guardarValoresCampos(std::ostream & out,const std::vector<ValorCampo> & valores)` | 値のツリーをバイナリーで `out` に書き込む。値の数と、各値の名前、1 バイトのタグ、内容を書き込む。 |
| `std::vector<ValorCampo> cargarValoresCampos(std::istream & in,const std::vector<DefCampo> & defs)` | `in` からバイナリの値ツリーを読み込み、`alinearValores` によって `defs` と対応付け、現在の順序でディスクリプタごとに 1 つの値を返す。 |
| `std::vector<ValorCampo> cargarValoresCampos(std::istream & in)` | `in` からバイナリの値ツリーを、ディスクリプタと対応付けずに書き込まれたとおりに読み込む。ストリームが失敗した場合、またはデータがシリアライズの制限を超える場合は空のベクターを返す。 |
| `void fijarResolverObjetos(ResolverObjeto resolver)` | `GameObject` の名前をその生存中のポインターに変換するグローバル関数を登録する。`escribirCampo` と `resolverObjetoPorNombre` がこれを使う。 |
| `GameObject * resolverObjetoPorNombre(const std::string & nombre)` | 登録されたリゾルバーで `GameObject` の名前を解決する。名前が空の場合、リゾルバーがない場合、またはオブジェクトが存在しない場合は `nullptr` を返す。 |
| `void fijarResolverComponentes(ResolverComponentes resolvers)` | `TagTipo::Componente` フィールドに対して `leerCampo` と `escribirCampo` が使うコンポーネントのリゾルバーをグローバルに登録する。 |
| `template<class T> TagTipo tagDeSingular()` | サポートされるスカラー型の `TagTipo` を返す `constexpr` テンプレート。`int`、`float`、`double`、`bool`、`std::string`、`vec3`、`GameObject*` の特殊化を持つ。 |
| `template<class T> TagTipo tagDeLista()` | 要素の型に応じて `std::vector` の `TagTipo` を返す `constexpr` テンプレート。`int`、`float`、`double`、`bool`、`std::string`、`vec3`、`GameObject*` の特殊化を持つ。 |
| `template<class C,class T,std::enable_if_t<!EsVector<T>,int>=0> DefCampo crearCampo(const char * nombre,T C::* miembro)` | スカラーメンバー（プリミティブまたは `GameObject*`）の `DefCampo` を、`tagDeSingular` で推定したタグと、インスタンス内のメンバーのアドレスを返すラムダとともに作成する。 |
| `template<class C,class T> DefCampo crearCampo(const char * nombre,std::vector<T> C::* miembro)` | プリミティブまたは `GameObject*` の `std::vector<T>` メンバーの `DefCampo` を、`tagDeLista` で推定したタグとベクターへのアクセス用ラムダとともに作成する。 |
| `template<class C,class T> DefCampo crearCampoRango(const char * nombre,T C::* miembro,double minV,double maxV)` | インスペクターのスライダー用の範囲を持つスカラーメンバーの `DefCampo` を作成する。`maxV` が `minV` を超えない場合、最大値は `minV + 1` になる。 |
| `template<class C,class T> DefCampo crearComponente(const char * nombre,T * C::* miembro,const char * tipoComponente)` | コンポーネントへのポインターメンバーの `DefCampo` を、タグ `Componente` とコンポーネント型 `tipoComponente` の名前（null の場合は空文字列）とともに作成する。 |
| `template<class C,class S,std::enable_if_t<!EsVector<S>,int>=0> DefCampo crearGrupo(const char * nombre,S C::* miembro,std::vector<DefCampo> subcampos)` | リフレクションされた入れ子の構造体（`Grupo`）の `DefCampo` を、そのサブフィールドと、インスタンス内の構造体のアドレスを返すラムダとともに作成する。 |
| `template<class C,class V,std::enable_if_t<EsVector<V>,int>=0> DefCampo crearGrupos(const char * nombre,V C::* miembro,std::vector<DefCampo> subcampos)` | リフレクションされた構造体のベクター（`Grupos`）の `DefCampo` を、そのサブフィールドと、ベクターへのアクセス、要素数の取得、要素 `i` の取得、サイズ変更のためのラムダとともに作成する。 |

### [`Behaviour/Reflection/BehaviourReflection.cpp`](../../FunshiEngineGL/src/Behaviour/Reflection/BehaviourReflection.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `const ValorCampo * valorDeSubcampo(const std::vector<ValorCampo> & valores,const DefCampo & sub,size_t indice)` | `valores` から、名前がサブフィールド `sub` の名前と一致する `ValorCampo` を検索する。見つからない場合は位置 `indice` のものを使う。その位置も存在しない場合は `nullptr` を返す。 |
| `ValorCampo valorPorDefecto(TagTipo tag)` | タグ `tag` と、対応する型の null 内容（0、`false`、空文字列、ゼロの `vec3`、または空のベクター）を持つ、名前なしの `ValorCampo` を作成する。 |

### [`Behaviour/Reflection/BehaviourReflectionDetalle.h`](../../FunshiEngineGL/src/Behaviour/Reflection/BehaviourReflectionDetalle.h)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void escribirTag(std::ostream & out,TagTipo tag)` | タグ `tag` を 1 バイトとして `out` に書き込む。 |

### [`Behaviour/Reflection/BehaviourReflectionValores.cpp`](../../FunshiEngineGL/src/Behaviour/Reflection/BehaviourReflectionValores.cpp)

#### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void escribirCadena(std::ostream & out,const std::string & texto)` | `texto` の長さを `uint32_t` として、続いてそのバイト列を `out` に書き込む。 |
| `std::string leerCadena(std::istream & in)` | `uint32_t` の長さプレフィックス付きの文字列を読み込む。長さがテキストのシリアライズ上限を超える場合は、ストリームに `failbit` を設定し、空文字列を返す。 |
| `TagTipo leerTag(std::istream & in)` | 1 バイトのタグを読み込む。読み込みに失敗した場合や値が `TagTipo::Componente` を超える場合は `failbit` を設定し、`TagTipo::Entero` を返す。 |
| `template<class T> void escribirContenedor(std::ostream & out,std::function<void (std::ostream &,const T &)> escribirUno,const std::vector<T> & lista)` | `lista` の要素数を `uint32_t` として書き込み、続いて各要素を関数 `escribirUno` で書き込む。 |
| `void escribirValor(std::ostream & out,const ValorCampo & valor)` | `valor` の内容をそのタグに従って、自身の名前やタグを付けずに `out` に書き込む。グループとグループのベクターでは、各サブ値を名前、タグ、内容とともに再帰的に書き込む。 |
| `void leerValor(std::istream & in,ValorCampo & valor,unsigned profundidad=0)` | すでに割り当てられたタグに従って `in` から `valor` の内容を読み込み、グループおよびグループのベクターを再帰的に再構築する。`profundidad` がネストの上限を超えた場合や、いずれかの長さがシリアライズの上限を超えた場合は `failbit` を設定する。 |
| `std::vector<ValorCampo> leerValoresCrudos(std::istream & in)` | `in` から値の数と各値（名前、タグ、内容）を読み込む。数が上限を超えた場合や、いずれかの値でストリームが失敗した場合は空のベクターを返す。 |
