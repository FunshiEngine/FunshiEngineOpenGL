# API リファレンス — Diagnosticos

[Español](Diagnosticos.md) · [English](Diagnosticos.en.md) · [Português](Diagnosticos.pt.md) · [Русский](Diagnosticos.ru.md) · [Deutsch](Diagnosticos.de.md) · **日本語**

エンジンの構造化された診断ログ。レベル、モジュール、メッセージ、例外の型、トレースを持つイベントを、メモリと、プロジェクト別またはグローバルな JSON Lines ファイルに保存し、エラーを伝播させずに例外や障害を記録する補助関数を提供する。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## [`Diagnosticos/RegistroDiagnosticos.h`](../../FunshiEngineGL/src/Diagnosticos/RegistroDiagnosticos.h)

### `enum NivelDiagnostico`

診断イベントの重大度レベル：`Depuracion`、`Informacion`、`Advertencia`、`Error`、`Critico`。

### `struct EventoDiagnostico`

個々の診断イベント。UTC 日時、レベル、発生元モジュール、メッセージ、プロジェクト、例外の種類、スタックトレースを持つ。`RegistroDiagnosticos` が格納・永続化する単位である。

### `class RegistroDiagnosticos`

mutex で保護された構造化診断のストア。最新のイベントをメモリに保持し、JSON Lines ファイルに追記する。各プロジェクトは自身の `Memory/Diagnosticos` フォルダ内の専用ファイルに書き込み、プロジェクトがない場合はエンジンの `logs` フォルダ内のグローバルファイルを使用する。グローバルインスタンスと、変更を検出するためのリビジョンカウンタを公開する。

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
| `void cambiarArchivo(std::filesystem::path archivo,std::string proyecto=std::string ())` | 新しいファイルのイベントを読み込み、以後の読み書きにそのファイルを使うようにする。プロジェクトのないイベント用のデフォルト値として `proyecto` を保存し、重複排除のキーを忘れ、リビジョンを増やす。 |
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
| `EventoDiagnostico deserializar(const json & valor)` | `serializar` のキーを持つ JSON オブジェクトから `EventoDiagnostico` を構築する。欠けているキーは空のままにし、未知のレベルは `Informacion` として解釈する。 |
