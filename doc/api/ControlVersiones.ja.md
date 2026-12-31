# API リファレンス — ControlVersiones

[Español](ControlVersiones.md) · [English](ControlVersiones.en.md) · [Português](ControlVersiones.pt.md) · [Русский](ControlVersiones.ru.md) · [Deutsch](ControlVersiones.de.md) · **日本語**

システムの `git` と GitHub の CLI `gh` によるエディターとプロジェクトのバージョン管理の統合。`GitProyecto` は操作を同期的に、ターミナルでのインタラクションなしで実行し、`ServicioGit` はそれらをワーカースレッドで実行して、リポジトリ、リモート、履歴の状態のコピーをエディターに公開する。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## [`ControlVersiones/GitProyecto.h`](../../FunshiEngineGL/src/ControlVersiones/GitProyecto.h)

### `struct ControlVersiones::EstadoGit`

`git status` から取得したプロジェクトフォルダのリポジトリの状態。リポジトリかどうか、保存されたバージョンがないかどうか、ローカルブランチと追跡するリモートブランチ、リモートより何バージョン進んでいるか・遅れているか、保存されていない変更・新規・削除ファイルのリストを持つ。

| 関数 | 説明 |
|---|---|
| `int cambios() const` | git で未保存の変更があるファイルの数（`archivos` のサイズ）を返す。 |

### `enum ControlVersiones::TipoUrl`

リモート URL の分類：`Invalida`、`Https`（認証情報なしの http または https）、`Ssh`（`ssh://` または短縮形 `usuario@anfitrion:ruta`）、`ConCredenciales`（ユーザー名とパスワードが埋め込まれた http/https）。

### `struct ControlVersiones::EntradaHistorial`

git 履歴の 1 エントリ。短縮ハッシュ、作者名、ISO 8601 形式の日付、メッセージ（件名）を持つ。

### `struct ControlVersiones::ResultadoGit`

`git` または `gh` コマンドを実行した結果。終了コード（実行されなかった場合は -1）とプロセスの結合された出力を持つ。

| 関数 | 説明 |
|---|---|
| `bool ok() const` | 終了コードが 0 の場合に `true` を返す。 |

### `class ControlVersiones::GitProyecto`

システムの `git` と `gh` の実行ファイルを使い、端末で認証情報を求めることなく、プロジェクトのフォルダに対するバージョン管理操作を同期的に実行する。状態・作者・履歴の照会、リポジトリの初期化、バージョンの保存、リモート `origin` の設定、プッシュ、早送りでのプル、GitHub でのリポジトリ作成ができる。

| 関数 | 説明 |
|---|---|
| `explicit GitProyecto(std::string carpeta,std::string git="git",std::string gh="gh")` | 指定されたプロジェクトフォルダと、使用する `git` と `gh` の実行ファイル（デフォルトは `PATH` 上の `git` と `gh`）に対してオブジェクトを作成する。 |
| `bool gitDisponible() const` | `git --version` を実行し、終了コード 0 で終了した場合に `true` を返す。 |
| `bool ghDisponible() const` | `gh auth status` を実行し、`gh` がインストールされていてログイン済みのセッションがある場合に `true` を返す。 |
| `const std::string & carpeta() const` | 操作対象のプロジェクトフォルダを返す。 |
| `ResultadoGit git(const std::vector<std::string> & args) const` | 指定した引数で `git -C <carpeta>` を実行し、終了コードと出力を返す。プロセスが終了するまでブロックする。 |
| `EstadoGit estado() const` | `git status --porcelain=v1 -b` を実行し、解釈した `EstadoGit` を返す。コマンドが失敗した場合は空の状態（リポジトリではない）を返す。 |
| `std::string raizRepositorio() const` | `git rev-parse --show-toplevel` に基づき、フォルダーを含むリポジトリーのルートを返す。フォルダーがリポジトリー内にない場合は空文字列を返す。 |
| `bool tieneAutor() const` | リポジトリについて `user.name` と `user.email` が設定され、空でない場合は `true` を返す。 |
| `ResultadoGit fijarAutor(const std::string & nombre,const std::string & correo) const` | リポジトリで `user.name`、続いて `user.email` を設定する。最初に失敗したコマンドの結果、または最後のコマンドの結果を返す。 |
| `ResultadoGit iniciar(const std::string & mensaje) const` | リポジトリーが存在しない場合は初期化し、初期ブランチを `main` に設定し、`.gitignore` と `.gitattributes` がなければ作成して、`mensaje` で最初のバージョンを保存する。フォルダーが別のリポジトリー内にある場合は終了コード 2 を、ファイルを書き込めない場合は 3 を返す。 |
| `ResultadoGit guardarVersion(const std::string & mensaje) const` | すべての変更をインデックスに追加し、変更されたファイルがある場合は `mensaje`（空の場合はデフォルトのメッセージ）でバージョンを作成する。変更がない場合は、出力が空で終了コード 0 を返す。 |
| `ResultadoGit conectarRemoto(const std::string & url) const` | `origin` を `url` で設定し、すでに存在する場合は置き換える。URL が無効な場合や資格情報を含む場合は、メッセージとともにコード 2 を返す。 |
| `ResultadoGit subir() const` | 現在のブランチで `git push -u origin <rama>` を実行する。ブランチがない場合や HEAD がデタッチ状態の場合はコード 2 を返す。 |
| `ResultadoGit traer() const` | `git pull --ff-only` を実行する。早送りによってのみ変更を統合し、ブランチが分岐している場合は失敗する。 |
| `std::vector<EntradaHistorial> historial(int cantidad) const` | 履歴の最新 `cantidad` 件のエントリーを返す（`cantidad` が正でない場合は 20 件）。`git log` が失敗した場合は空のリストを返す。 |
| `ResultadoGit crearEnGitHub(const std::string & nombre,bool privado) const` | `gh repo create` を実行して、GitHub にプライベートまたはパブリックのリポジトリ `nombre` を作成する。フォルダをソースとして使い、`origin` として登録して内容をプッシュする。 |
| `ResultadoGit correr(const std::string & programa,const std::vector<std::string> & args) const` | `GIT_TERMINAL_PROMPT=0` と `GH_PROMPT_DISABLED=1` を設定し、`Proceso::ejecutar` によってプロジェクトフォルダで `programa` を `args` 付きで実行し、出力を一時ファイルに書き出して読み込み、そのファイルを削除する。終了コードと出力を返す。終了するまでブロックする。 |

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `EstadoGit parsearEstado(const std::string & salida)` | `git status --porcelain=v1 -b` の出力から `EstadoGit` を構築する。ブランチのヘッダーを解釈し、有効なステータスコードを持つ各パスを追加する。名前変更では移動先を使い、無視されたファイルは除外する。別の形式の行は破棄する。 |
| `TipoUrl clasificarUrl(const std::string & url)` | `url` を `TipoUrl` として分類する。空の場合、空白を含む場合、またはホストやパスが欠けている場合は `Invalida` を返し、http/https の URL のホストに `@` が含まれる場合は `ConCredenciales` を返す。 |
| `std::vector<EntradaHistorial> parsearHistorial(const std::string & salida)` | `git log --format=%h%x1f%an%x1f%aI%x1f%s` の出力を `EntradaHistorial` のリストに変換する。フィールドは文字 0x1F で区切り、ちょうど 4 つのフィールドを持たない行は破棄する。 |
| `const char * contenidoGitignore()` | プロジェクトの `.gitignore` の初期内容を返す。診断情報、ごみ箱、`imgui.ini`、元に戻す履歴、`Memory/` の画像、および `*.tmp` ファイルを除外する。 |
| `const char * contenidoGitattributes()` | プロジェクトの `.gitattributes` の初期内容を返す。シーンのデータベース、画像、オーディオ、モデル、フォントをバイナリとしてマークし、`.fnep` ファイルの改行コードを LF に固定する。 |

## [`ControlVersiones/GitProyecto.cpp`](../../FunshiEngineGL/src/ControlVersiones/GitProyecto.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::string sinFinDeLinea(std::string s)` | 受け取った文字列から末尾の改行、復帰文字、空白を除いたものを返す。 |
| `bool empiezaCon(const std::string & s,const char * prefijo)` | `s` が指定したプレフィックスで始まる場合は `true` を返す。 |
| `int numeroTras(const std::string & s,const char * clave)` | `s` 内で `clave` を探し、その後に続く数字からなる 10 進整数を返す。キーが現れない場合やその後に数字が続かない場合は 0 を返す。 |
| `void leerCabecera(const std::string & linea,EstadoGit & e)` | `git status --porcelain=v1 -b` のヘッダー行 `## ...` を解釈し、ローカルブランチ、追跡しているリモートブランチ、先行および後続しているバージョン数、バージョンのないリポジトリーのフラグ、および HEAD が切り離されたケース（ブランチ `HEAD`）を `e` に設定する。 |
| `std::string archivoTemporal()` | 静的なアトミックカウンタを使って、プロセスの出力を書き出すための一意のパスをシステムの一時ディレクトリ（取得できない場合はカレントディレクトリ）に生成する。 |
| `std::string leerArchivo(const std::string & ruta)` | `ruta` のファイルをバイナリーモードで読み込み、内容全体を返す。開けない場合は空文字列を返す。 |
| `bool escribirSiFalta(const fs::path & ruta,const char * contenido)` | まだ存在しない場合にのみ、`contenido` で `ruta` のファイルを作成する。ファイルがすでに存在していた場合や正常に書き込まれた場合は `true` を、書き込みに失敗した場合は `false` を返す。 |

## [`ControlVersiones/ServicioGit.h`](../../FunshiEngineGL/src/ControlVersiones/ServicioGit.h)

### `struct ControlVersiones::InfoGit`

エディタが利用するリポジトリのスナップショット。`git` と `gh` の利用可否、作者が設定されているかどうか、`origin` の URL、`EstadoGit`、最新の履歴エントリを持つ。

### `class ControlVersiones::ServicioGit`

`GitProyecto` の操作をワーカースレッドで 1 つずつ実行し、最新の `InfoGit` と最新の `ResultadoGit` の mutex で保護されたコピーをエディタのスレッドに提供する。完了した操作のカウンタによって新しい結果を検出できる。

| 関数 | 説明 |
|---|---|
| `ServicioGit() = default` | デフォルトコンストラクタ。フォルダ、スレッド、実行中の操作のいずれもない。 |
| `~ServicioGit()` | サービスを破棄する前に、進行中のワーカースレッドの終了を待つ。 |
| `ServicioGit(const ServicioGit &) = delete` | 削除されたコピーコンストラクタ。`ServicioGit` はコピーできない。 |
| `ServicioGit & operator =(const ServicioGit &) = delete` | 削除されたコピー代入演算子。`ServicioGit` はコピーできない。 |
| `void fijarCarpeta(const std::string & carpeta)` | 進行中の操作が終わるのを待ち、プロジェクトフォルダを変更して、mutex のもとで情報と最後の結果をリセットする。 |
| `const std::string & carpeta() const` | 設定されたプロジェクトフォルダを返す。 |
| `bool ocupado() const` | ワーカースレッドで操作が実行されている間 `true` を返す。 |
| `bool pedir(std::function<ResultadoGit (const GitProyecto &)> operacion)` | フォルダーの `GitProyecto` に対して `operacion`（null でない場合）を実行するスレッドを起動し、`InfoGit` を読み直して、両方を mutex の下で公開し、完了カウンターを増やす。フォルダーがない場合やすでに操作が進行中の場合は何もせずに `false` を返す。 |
| `bool refrescar()` | リポジトリーの情報を読み直すだけの空の操作を要求する。フォルダーがない場合やサービスが使用中の場合は `false` を返す。 |
| `InfoGit info() const` | mutex を取得して、最後に読み取った `InfoGit` のコピーを返す。 |
| `ResultadoGit ultimoResultado() const` | mutex を取得して、直前の操作の結果のコピーを返す（操作がなかった場合はコード -1 と空の出力）。 |
| `unsigned terminadas() const` | 完了した操作の数を返す。この値が変わることは新しい情報があることを示す。 |
| `void esperar()` | ワーカースレッドが join 可能であれば `join` し、終了するまでブロックする。 |
| `static InfoGit leerInfo(const GitProyecto & git)` | `git` と `gh` の利用可否、状態、作成者、`origin` の URL、履歴の最新 20 件を問い合わせて `InfoGit` を組み立てる。`git` が利用できない場合やフォルダーがリポジトリーでない場合は途中で停止し、バージョンがない場合は履歴を省略する。 |
