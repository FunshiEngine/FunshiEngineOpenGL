# API リファレンス — Diagnosticos

[Español](Diagnosticos.md) · [English](Diagnosticos.en.md) · [Português](Diagnosticos.pt.md) · [Русский](Diagnosticos.ru.md) · [Deutsch](Diagnosticos.de.md) · **日本語**

エンジンの構造化された診断ログ。レベル、モジュール、メッセージ、例外の型、トレースを持つイベントを、メモリと、プロジェクト別またはグローバルな JSON Lines ファイルに保存し、エラーを伝播させずに例外や障害を記録する補助関数を提供する。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## [`Diagnosticos/EscritorDiagnosticos.h`](../../FunshiEngineGL/src/Diagnosticos/EscritorDiagnosticos.h)

### `class EscritorDiagnosticos`

診断ログの JSON 行をそのファイルに書き込む。各書き込みは戻る前にオペレーティングシステムに届き、書き込めたかどうかを返す。永続モード（POSIX のみ、`kPersistenteDisponible`）では `O_APPEND` でファイルを書き込みの間も開いたままにし、パスが変わったとき、またはパスが同じファイル（同じデバイスと inode）を指さなくなったときに開き直す。Windows では書き込みごとに開いて書いて閉じるため、ファイルは開いたままにならず、プロジェクトのフォルダーを削除や名前変更できる。

| 関数 | 説明 |
|---|---|
| `explicit EscritorDiagnosticos(bool persistente=kPersistenteDisponible)` | 書き込み器を作成する。永続モードは要求され、かつプラットフォームが対応している場合にのみ有効になる。 |
| `~EscritorDiagnosticos()` | デストラクター。開いたままのファイルがあれば閉じる。 |
| `EscritorDiagnosticos(const EscritorDiagnosticos &) = delete` | 削除されたコピーコンストラクタ。`EscritorDiagnosticos` はコピーできない。 |
| `EscritorDiagnosticos & operator =(const EscritorDiagnosticos &) = delete` | 削除されたコピー代入演算子。`EscritorDiagnosticos` はコピーできない。 |
| `bool agregar(const std::filesystem::path & archivo,const std::string & texto)` | 必要ならフォルダーを作成して、`archivo` の末尾に `texto` を追加する。永続モードではパスが同じで同じファイルを指している限り開いているファイルを再利用し、そうでなければ開き直す。フォルダーを作成できない、開けない、書き込めない場合は `false` を返す。 |
| `bool reemplazar(const std::filesystem::path & archivo,const std::string & contenido)` | 開いているファイルを手放し、必要ならフォルダーを作成して、`archivo` をちょうど `contenido` にする（切り詰めて書き込む）。永続モードでは以降の書き込みのためにファイルを開いたままにする。失敗すると `false` を返す。 |
| `void cerrar()` | 開いているファイルがあれば閉じる。次の書き込みで開き直す。 |
| `bool persistente() const` | 書き込み器が書き込みの間もファイルを開いたままにするかどうかを示す。 |
| `bool abierto() const` | ファイルが開いているかどうかを示す。 |
| `std::size_t aperturas() const` | 書き込み器の作成以降にファイルを開いた回数を返す。 |
| `bool abrir(const std::filesystem::path & archivo,bool truncar)` | POSIX では `archivo` のフォルダーを作成し、`O_WRONLY`, `O_CREAT`, `O_APPEND`, `O_CLOEXEC`（`truncar` なら `O_TRUNC` も）で開き、デバイスと inode を保存して開いた回数を数える。失敗すると `false` を返す。 |
| `bool sigueSiendoElMismo() const` | POSIX では、開いたパスが今も同じファイル（`stat` による同じデバイスと inode）を指していれば `true`、削除・名前変更・置き換えされていれば `false` を返す。 |

## [`Diagnosticos/EscritorDiagnosticos.cpp`](../../FunshiEngineGL/src/Diagnosticos/EscritorDiagnosticos.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool crearCarpetaDe(const std::filesystem::path & archivo)` | `archivo` に親フォルダーがあればそれを作成する。作成できなければ `false` を返す。 |
| `bool escribirDeUnaVez(const std::filesystem::path & archivo,const std::string & texto,bool truncar)` | `archivo` を `std::ofstream` で開き（`truncar` に応じて追記または切り詰め）、`texto` を書き込み、フラッシュして閉じる。開くか書き込むのに失敗すると `false` を返す。 |
| `bool escribirTodo(int descriptor,const std::string & texto)` | `texto` 全体を `write` で記述子に書き込み、`EINTR` と部分書き込みでは再試行する。POSIX のみ。 |

## [`Diagnosticos/RegistroDiagnosticos.h`](../../FunshiEngineGL/src/Diagnosticos/RegistroDiagnosticos.h)

### `enum NivelDiagnostico`

診断イベントの重大度レベル：`Depuracion`、`Informacion`、`Advertencia`、`Error`、`Critico`。

### `struct EventoDiagnostico`

個々の診断イベント。UTC 日時、レベル、発生元モジュール、メッセージ、プロジェクト、例外の種類、スタックトレースを持つ。`RegistroDiagnosticos` が格納・永続化する単位である。

### `class RegistroDiagnosticos`

mutex で保護された構造化診断のストア。最新のイベントをメモリに保持し、JSON Lines ファイルに追記する。各プロジェクトは自身の `Memory/Diagnosticos` フォルダ内の専用ファイルに書き込み、プロジェクトがない場合はエンジンの `logs` フォルダ内のグローバルファイルを使用する。グローバルインスタンスと、変更を検出するためのリビジョンカウンタを公開する。 行は mutex の下で `EscritorDiagnosticos` によって書き込まれる。

| 関数 | 説明 |
|---|---|
| `explicit RegistroDiagnosticos(std::filesystem::path archivo,std::size_t maximoEnMemoria=2000)` | 指定されたファイルに関連付けられたレジストリを作成し、そのファイルの既存のイベントを最大 `maximoEnMemoria` 件（最小 1）メモリに読み込む。 |
| `bool registrar(EventoDiagnostico evento)` | mutex を取得し、イベントをメモリに追加してファイルに追記する。フォルダを作成できなかった場合や行を書き込めなかった場合は `false` を返す。 |
| `bool registrarUnaVez(EventoDiagnostico evento,const std::string & clave,std::chrono::milliseconds intervaloMinimo=std::chrono::seconds (3))` | 同じ `clave` を持つ別のイベントが `intervaloMinimo` 内に記録されていない場合にのみイベントを記録する。重複として破棄した場合は書き込まずに `true` を返す。それ以外の場合は `registrar` と同様に動作する。 |
| `std::vector<EventoDiagnostico> ultimos(std::size_t limite=100) const` | メモリ上の最新 `limite` 件のイベントのコピーを時系列順で返す。 |
| `std::vector<EventoDiagnostico> todos() const` | メモリ上のすべてのイベントのコピーを返す。 |
| `Resumen resumen() const` | mutex の下でメモリ上のイベントを走査し、エラーと警告の件数および最後のイベントを含む `Resumen` を返す。 |
| `std::filesystem::path archivo() const` | 使用中の JSON Lines ファイルのパスを返す。 |
| `bool limpiarTodo()` | メモリー上のイベントを空にし、リビジョンを増やして、ディスク上のファイルを切り詰める。フォルダーを作成できなかった場合やファイルを開けなかった場合は `false` を返す。 |
| `bool insertarAntes(std::vector<EventoDiagnostico> eventos)` | 受け取ったイベントをメモリー上の既存イベントの前に追加し、設定された最大数に切り詰めて、ファイル全体を書き直す。書き込みに失敗した場合は `false` を返す。 |
| `std::uint64_t revision() const` | イベントまたはファイルが変わるたびに増加するリビジョンカウンタを返す。 |
| `void cambiarArchivo(std::filesystem::path archivo,std::string proyecto=std::string ())` | 新しいファイルのイベントを読み込み、開いているファイルを手放して、読み書きに新しいファイルを使うようにする。プロジェクトのないイベントの既定値として `proyecto` を保存し、重複排除のキーを忘れ、リビジョンを増やす。 |
| `void usarProyecto(const std::string & nombre)` | プロジェクト `nombre` の診断ファイルに切り替える。`nombre` が空の場合はグローバルのものに切り替える。 |
| `std::string proyecto() const` | mutex の下で読み取った、アクティブなプロジェクトの名前を返す。 |
| `static RegistroDiagnosticos & global()` | レジストリのグローバルインスタンスを返す。初回に `archivoPorDefecto()` を対象として作成される。 |
| `static std::filesystem::path archivoPorDefecto()` | グローバルファイルのパスを返す。エンジンのベースディレクトリ内の `logs/FunshiEngineGL_diagnosticos.jsonl` である。 |
| `static std::filesystem::path archivoDeProyecto(const std::string & nombre)` | プロジェクト `nombre` の `Memory` フォルダ内の `Diagnosticos/diagnosticos.jsonl` のパスを返す。名前が空の場合はグローバルファイルを返す。 |
| `static std::vector<EventoDiagnostico> leerArchivo(const std::filesystem::path & archivo,std::size_t limite=100)` | JSON Lines ファイルを読み込み、最大で最新の `limite` 件のイベントを返す。空行や有効な JSON でない行は無視し、ファイルを開けない場合は空のベクターを返す。 |
| `static std::string nombreNivel(NivelDiagnostico nivel)` | ファイル内で使われるレベルのテキスト名を返す。`debug`、`info`、`warning`、`error`、または `critical` である。 |
| `bool guardarBajoBloqueo(EventoDiagnostico evento)` | 日時とプロジェクトが欠けていれば補完し、イベントをメモリーに追加して最大数に切り詰め、リビジョンを増やし、必要に応じてフォルダーを作成して JSON 行をファイルに追記する。mutex を取得した状態で呼び出す必要がある。書き込みに失敗した場合は `false` を返す。 |

### `struct RegistroDiagnosticos::Resumen`

レジストリの内容の要約。エラー数（クリティカルを含む）、警告数、最後のイベントのコピーを持ち、`hayUltimo` がその存在を示す。

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `void registrarExcepcionDiagnostica(RegistroDiagnosticos & registro,const std::string & modulo,const std::exception & excepcion,NivelDiagnostico nivel=NivelDiagnostico::Error,const std::string & clave=std::string ())` | `what()` のメッセージと動的型を使って `registro` に例外を記録する。`RuntimeException` の場合はその型とトレースを使う。`clave` またはメッセージで重複を排除し、決して例外を投げない。 |
| `void registrarExcepcionDiagnostica(const std::string & modulo,const std::exception & excepcion,NivelDiagnostico nivel=NivelDiagnostico::Error,const std::string & clave=std::string ())` | 前のオーバーロードと同じだが、例外を `RegistroDiagnosticos::global()` に記録する。 |
| `void registrarFalloDiagnostico(RegistroDiagnosticos & registro,const std::string & modulo,const std::string & codigo,const std::string & mensaje,NivelDiagnostico nivel=NivelDiagnostico::Error)` | コード（例外型として保存）とメッセージを持つ障害を `registro` に記録する。モジュール、コード、メッセージで重複を排除し、決して例外を投げない。 |
| `void registrarFalloDiagnostico(const std::string & modulo,const std::string & codigo,const std::string & mensaje,NivelDiagnostico nivel=NivelDiagnostico::Error)` | 前のオーバーロードと同じだが、障害を `RegistroDiagnosticos::global()` に記録する。 |

## [`Diagnosticos/RegistroDiagnosticos.cpp`](../../FunshiEngineGL/src/Diagnosticos/RegistroDiagnosticos.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string fechaUtcAhora()` | 現在の UTC の日時をミリ秒付きの ISO 8601 形式（`AAAA-MM-DDTHH:MM:SS.mmmZ`）で返す。時刻を UTC に変換できない場合は空文字列を返す。 |
| `json serializar(const EventoDiagnostico & evento)` | `EventoDiagnostico` を、キー `timestamp`、`level`、`module`、`message`、`project`、`exception`、`stack` を持つ JSON オブジェクトに変換する。 |
| `std::deque<EventoDiagnostico> aCola(std::vector<EventoDiagnostico> eventos)` | ベクターのイベントを同じ順序で `std::deque` にムーブして返す。 |
| `EventoDiagnostico deserializar(const json & valor)` | `serializar` のキーを持つ JSON オブジェクトから `EventoDiagnostico` を構築する。欠けているキーは空のままにし、未知のレベルは `Informacion` として解釈する。 |
