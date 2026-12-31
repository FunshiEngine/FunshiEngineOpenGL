# API リファレンス — FileManager

[Español](FileManager.md) · [English](FileManager.en.md) · [Português](FileManager.pt.md) · [Русский](FileManager.ru.md) · [Deutsch](FileManager.de.md) · **日本語**

エディターのファイルエクスプローラーのファサードと関連するシステムサービス。`FileManager`（プロジェクトのファイルツリーと選択状態の所有者）、ディスク上の外部変更の監視、システムのファイルクリップボード、ウィンドウ上にドロップされたファイルの受信、およびシェルを介さない外部プロセスの起動をまとめる。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## [`FileManager/Drop/IServicioDrop.h`](../../FunshiEngineGL/src/FileManager/Drop/IServicioDrop.h)

### `class IServicioDrop`

エディタのウィンドウにドロップされたファイルを受け取るサービスのインターフェース。ウィンドウを不透明なハンドルとして受け取り、ドロップされたパスをキューに蓄積し、GUI のフレームからそれらを取り出せるようにする。`ReceptorDropGlfw` が GLFW で実装する。

| 関数 | 説明 |
|---|---|
| `virtual ~IServicioDrop() = default` | デフォルトの仮想デストラクター。 |
| `virtual void registrar(void * ventana) = 0` | 純粋仮想メソッド。不透明な handle として指定されたシステムウィンドウ上にドロップされたファイルの監視を開始する。 |
| `virtual std::vector<std::string> drenar() = 0` | 純粋仮想メソッド。前回の呼び出し以降にドロップされたパスを返し、キューを空にする。 |
| `virtual void desregistrar() = 0` | 純粋仮想メソッド。ウィンドウにドロップされたファイルの監視を停止する。 |

## [`FileManager/Drop/ReceptorDropGlfw.h`](../../FunshiEngineGL/src/FileManager/Drop/ReceptorDropGlfw.h)

### `class ReceptorDropGlfw`

GLFW による `IServicioDrop` の実装。ウィンドウに静的なドロップコールバックを設定し、アクティブなインスタンスをファイルスコープの変数に保存し、受け取ったパスを mutex で保護されたベクトルにキューイングして、GUI がフレーム内で取り出せるようにする。

| 関数 | 説明 |
|---|---|
| `~ReceptorDropGlfw()` | デストラクター。`desregistrar()` を呼び出して GLFW の callback を取り除き、アクティブな受信側でなくなる。 |
| `ReceptorDropGlfw()` | デフォルトコンストラクタ。キューを空にし、ウィンドウを登録していない状態にする。 |
| `ReceptorDropGlfw(const ReceptorDropGlfw &) = delete` | 削除されたコピーコンストラクタ。`ReceptorDropGlfw` はコピーできない。 |
| `ReceptorDropGlfw & operator =(const ReceptorDropGlfw &) = delete` | 削除されたコピー代入演算子。`ReceptorDropGlfw` はコピーできない。 |
| `void registrar(void * ventana) override` | ウィンドウを保存し、自身をファイルのアクティブな受信側として設定し、そのウィンドウに GLFW のドロップ callback として `alSoltar` をインストールする（Android では callback をインストールしない）。 |
| `std::vector<std::string> drenar() override` | mutex を取得し、保留中のパスのキューを空のベクターと交換して、蓄積されたパスを返す。 |
| `void desregistrar() override` | 登録されたウィンドウからドロップのコールバックを取り除き（Android 以外）、ウィンドウを忘れ、アクティブな受信側であった場合はそれをやめる。 |
| `static void alSoltar(GLFWwindow * ventana,int conteo,const char ** rutas)` | GLFW の静的ドロップコールバック。受け取った null でないパスをコピーし、アクティブな受信器のキューに入れる。アクティブな受信器がない場合、数が 0 の場合、またはリストが空の場合は何もしない。 |
| `void encolar(const std::vector<std::string> & rutas)` | mutex のもとで、保留中のキューの末尾にパスを追加する。 |

## [`FileManager/FileManager.h`](../../FunshiEngineGL/src/FileManager/FileManager.h)

### `class FileManager`

エディタのファイルエクスプローラーのファサード。モデル `GestorDeArchivos`、プロジェクトの `FileSystemWatcher`、ナビゲーション状態 `FileSelection` を所有する。ファイル操作（作成、コピー、移動、削除）、エディタが注入するクリップボードとドロップのサービス、静的なネイティブ操作（選択ダイアログ、他のアプリケーションで開く、ディレクトリ一覧、スクリプトテンプレート）を公開する。

| 関数 | 説明 |
|---|---|
| `explicit FileManager(const std::string & pathProyect,const std::string & rootName="FunshiEngine-DATA")` | プロジェクトのパスとルート名（空の場合はデフォルトの `FunshiEngine-DATA`）に対してファサードを構築し、`GestorDeArchivos` を作成し、パスが空でなければそのパス上に `FileSystemWatcher` を作成する。 エクスプローラーの監視器は内容の書き込みを通知しない。ツリーとグリッドはパスしか表示しないため。 |
| `~FileManager()` | デフォルトのデストラクター。所有する `GestorDeArchivos` と `FileSystemWatcher` を解放する。 |
| `FileManager(const FileManager &) = delete` | 削除されたコピーコンストラクタ。`FileManager` はコピーできない。 |
| `FileManager & operator =(const FileManager &) = delete` | 削除されたコピー代入演算子。`FileManager` はコピーできない。 |
| `FileSelection * getSelection()` | ファイルエクスプローラーのパネル間で共有されるナビゲーション状態 `FileSelection` へのポインターを返す。 |
| `ArbolEnlazado<File * > * getArbol()` | `GestorDeArchivos` の現在のファイルツリーを返す。 |
| `const std::string & getPathProyect() const` | 探索・監視するプロジェクトのパスを返す。 |
| `const std::string & getRootName() const` | プロジェクトのルートフォルダー名を返す。 |
| `const std::string & getDisplayRootName() const` | ルートの表示名を返す。表示名がない場合はルート名を返す。 |
| `void setProyecto(const std::string & nuevoPath,const std::string & nuevoRootName,const std::string & nuevoNombreVisible="")` | 探索するプロジェクトのルートを変更する。表示名のみが変わる場合はそれを更新する。パスまたはルートが変わる場合は、ディスク上にフォルダを作成し、`FileSystemWatcher` を再作成し、ツリーを再構築し、ルートフォルダを選択し、遅延ナビゲーションをクリアして `contadorCambios` をインクリメントする。 |
| `void refrescar()` | ディスクを再スキャンし、変わっていればツリーを再構築して、`rutaVisible` から表示中のフォルダーを再解決する。新しいツリーに存在しない場合はプロジェクトのルートを選択する。 |
| `bool huboCambiosExternos()` | エディター外でディスク上の変更があったかを `FileSystemWatcher` に問い合わせ、そのマークを消費する。ウォッチャーがない場合は `false` を返す。 |
| `bool crearCarpeta(const std::string & ruta)` | `GestorDeArchivos` に委譲して、`ruta` のフォルダを作成する。成功した場合は `true` を返す。 |
| `bool eliminarCarpeta(const std::string & ruta)` | `GestorDeArchivos` に委譲して、`ruta` のフォルダを削除する。成功した場合は `true` を返す。 |
| `bool eliminarArchivo(const std::string & ruta)` | `GestorDeArchivos` に委譲して、`ruta` のファイルを削除する。成功した場合は `true` を返す。 |
| `bool crearArchivo(const std::string & ruta,const std::string & contenido)` | `GestorDeArchivos` に委譲して、指定した `contenido` でファイル `ruta` を作成する。成功した場合は `true` を返す。 |
| `bool copiarCarpeta(const std::string & origen,const std::string & destino)` | `GestorDeArchivos` に委譲して、フォルダ `origen` を `destino` にコピーする。成功した場合は `true` を返す。 |
| `bool copiarArchivo(const std::string & origen,const std::string & destino)` | `GestorDeArchivos` に委譲して、ファイル `origen` を `destino` にコピーする。成功した場合は `true` を返す。 |
| `bool renombrar(const std::string & ruta,const std::string & nuevoNombre)` | `GestorDeArchivos` に委譲して、`ruta` のファイルまたはフォルダを `nuevoNombre` に名前変更する。成功した場合は `true` を返す。 |
| `bool mover(const std::string & origen,const std::string & destino)` | `GestorDeArchivos` に委譲して、ファイルまたはフォルダーを完全パス `destino` に移動する。委譲先は既存の出力先の上書きや、フォルダーをそれ自身の中に移動することを拒否する。成功した場合は `true` を返す。 |
| `void setPortapapeles(IServicioPortapapeles * servicio)` | システムのクリップボードサービスを（所有権を取得せずに）注入する。`nullptr` はサービスがないことを示す。 |
| `IServicioPortapapeles * getPortapapeles() const` | 注入されたクリップボードサービスを返す。ない場合は `nullptr` を返す。 |
| `void setReceptorDrop(IServicioDrop * servicio)` | ウィンドウ上にドロップされたファイルを受け取るサービスを（所有権を取得せずに）注入する。`nullptr` はサービスがないことを示す。 |
| `IServicioDrop * getReceptorDrop() const` | 注入されたドロップサービスを返す。ない場合は `nullptr` を返す。 |
| `static std::string nombreUnico(const std::string & carpetaDestino,const std::string & nombre)` | `nombre` について `carpetaDestino` 内で空いている名前を返す。存在しなければ同じ名前を、存在すれば 1 から 9999 のうち最初に空いている N で `cuerpo (N)extensión` を返す。名前が空の場合や空きが見つからない場合は元の名前を返す。 |
| `Carpeta * buscarCarpetaPorRuta(const std::string & ruta)` | 現在のツリーで、そのフルパスを持つフォルダを前順で探す。ツリーが空の場合、またはパスがツリー内に存在しない場合は `nullptr` を返す。 |
| `static std::string seleccionarCarpetaSistema()` | ネイティブのフォルダ選択ダイアログ（Windows では `SHBrowseForFolderA`、Linux では `zenity`）を開き、閉じられるまでブロックする。選択されたパスを返し、キャンセルされた場合は空文字列を返す。 |
| `static std::string seleccionarArchivoSistema()` | ネイティブのファイル選択ダイアログ（Windows では `GetOpenFileNameA`、Linux では `zenity`）を開き、閉じられるまでブロックする。選択されたパスを返し、キャンセルされた場合は空文字列を返す。 |
| `static bool abrirConAppPredeterminada(const std::string & ruta)` | システムのデフォルトアプリケーションでパスを開く。Windows では `ShellExecuteA`、Linux ではシェルを介さず二重の `fork` と `xdg-open` の `execl` を使う。起動に失敗した場合は `false` を返す。 |
| `static bool abrirConAppExterna(const std::string & app,const std::string & ruta)` | 実行ファイル `app` を、`ruta` を引数として起動する（Windows では `ShellExecuteA`、Linux ではシェルを介さず二重の `fork` と `execvp` を使い、継承された記述子を閉じる）。いずれかの引数が空の場合、`app` が実行可能でないパスの場合、または起動に失敗した場合は `false` を返す。 |
| `static bool listarDirectorio(const std::string & path,std::vector<EntradaDirectorio> & salida)` | `salida` を空にし、フォルダーの各要素について `EntradaDirectorio` を 1 つずつ追加する。シンボリックリンクとエラーのあるエントリーは除外する。フォルダーを開けない場合は `false` を返す。 |
| `static std::filesystem::file_time_type mtimeDirectorio(const std::string & path)` | ディレクトリーの最終書き込み日時を返す。読み取れない場合はデフォルト値（エポック）を返す。 |
| `static bool esDirectorio(const std::string & path)` | パスがディスク上に存在するディレクトリかどうかを示す。 |
| `static std::string plantillaScript(const std::string & clase,bool esJava)` | `plantillaScriptLenguaje` に委譲して、`esJava` が真の場合は Java の、それ以外の場合は C++ のスクリプトテンプレートを返す。 |
| `static std::string plantillaScriptLenguaje(const std::string & clase,const std::string & lenguaje)` | `clase` をクラス名として、指定した言語（`rust`/`rs`、`kotlin`/`kt`、`java`、またはデフォルトでは C++）のスクリプトの初期ソースコードを返す。C++ のテンプレートはマクロ `FUNSHI_NOMBRE_CLASE` と `FUNSHI_CREAR_COMPORTAMIENTO` を使う。 |

### `struct FileManager::EntradaDirectorio`

エクスプローラーのグリッドが描画するディレクトリ一覧のエントリ。名前、フルパス、フォルダかどうか、拡張子（ドット付き、フォルダでは空）を持つ。

## [`FileManager/FileManager.cpp`](../../FunshiEngineGL/src/FileManager/FileManager.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `Carpeta * buscarPreOrden(ArbolEnlazado<File * > * arbol,Position<File * > * current,const std::string & ruta)` | `current` からファイルツリーを前順で走査し、フルパス（ルート + 名前）が `ruta` に等しい最初の `Carpeta` を、`std::filesystem::path` として比較して返す。見つからない場合、または一致したノードがフォルダでない場合は `nullptr` を返す。 |
| `std::unique_ptr<FileSystemWatcher> crearVigilanteArbol(const std::string & raiz)` | 既定の間隔で、ファイル内容の書き込みを監視しないエクスプローラー用の `FileSystemWatcher` を `raiz` 上に作成する。 |

## [`FileManager/FileSelection.h`](../../FunshiEngineGL/src/FileManager/FileSelection.h)

### `struct FileSelection`

エクスプローラーのツリーパネルとコンテンツパネルの間で共有されるナビゲーション状態。表示中のフォルダとそのパス、次のフレームで適用される遅延ナビゲーションパス、ツリーの再スキャンを強制する変更カウンタ、新しいスクリプトの作成を要求するフラグを持つ。

## [`FileManager/FileSystemWatcher.h`](../../FunshiEngineGL/src/FileManager/FileSystemWatcher.h)

### `class FileSystemWatcher`

エディタの外部で行われた変更を検出するためにプロジェクトのディレクトリを監視する。Linux ではフォルダごとに watch を持つ単一のノンブロッキング `inotify` 記述子を使い、GUI のスレッドから取り出す。他のプラットフォームでは `intervalo`（デフォルトは 3 秒）ごとにルートの `mtime` を比較する。 `vigilarContenido` が `false` のときは、ファイル内容の書き込み（`IN_MODIFY`）は変更として扱わない。ポーリングはこの設定に依存しない。

| 関数 | 説明 |
|---|---|
| `explicit FileSystemWatcher(const std::string & raiz,std::chrono::milliseconds intervalo=INTERVALO_POLLING_DEFECTO,bool vigilarContenido=true)` | `raiz` 用の監視器を構築する。Linux では `inotify` をノンブロッキングモードで開き、ツリー全体に watch を追加する（失敗した場合は `fd_ == -1` で非アクティブのままになる）。他のプラットフォームでは間隔とルートの現在の `mtime` を保存する。 `vigilarContenido` が `false` のとき、`inotify` のマスクから `IN_MODIFY` を外す。 |
| `~FileSystemWatcher()` | デストラクター。`inotify` のディスクリプタが開いていれば閉じる。 |
| `FileSystemWatcher(const FileSystemWatcher &) = delete` | 削除されたコピーコンストラクタ。`FileSystemWatcher` はコピーできない。 |
| `FileSystemWatcher & operator =(const FileSystemWatcher &) = delete` | 削除されたコピー代入演算子。`FileSystemWatcher` はコピーできない。 |
| `bool huboCambiosYConsumir()` | Linux では `inotify` のイベントを排出し、変更があれば `true` を返してマークを消去する。他のプラットフォームでは、間隔が経過した時点でルートの `mtime` を前回の値と比較し、変化していれば `true` を返す。 |
| `bool tieneVigilanciaNativa() const` | アクティブな `inotify` ディスクリプタがあるかどうかを示す。 |
| `bool vigilaContenido() const` | ファイル内容の書き込みを変更として扱うかどうかを示す。 |
| `void aplicarVigilanciaRecursiva()` | ルートフォルダとそのすべてのサブフォルダに watch を追加する。 |
| `void agregarWatch(const std::string & rutaCarpeta)` | Linux では、作成・削除・移動のマスク（`vigilarContenido` が有効なら内容の変更も）でフォルダに `inotify` の watch を追加し、パスに関連付けた watch 記述子を登録する。 |
| `void agregarWatchRama(const std::string & raizRama)` | フォルダに watch を追加し、そのサブディレクトリを再帰的に走査してそれぞれに watch を追加する。パスが空の場合、またはアクティブな記述子がない場合は何もしない。 |
| `void leerEventos()` | `inotify` の記述子から利用可能なすべてのイベントを読み込む。変更があったことをマークし、カーネルが破棄した watch を削除し、新たに作成されたフォルダーに watch を追加する。キューのオーバーフローも変更として扱う。 |

## [`FileManager/Portapapeles/IServicioPortapapeles.h`](../../FunshiEngineGL/src/FileManager/Portapapeles/IServicioPortapapeles.h)

### `class IServicioPortapapeles`

オペレーティングシステムのファイルクリップボードのインターフェース。エディタの外部でどのファイルとフォルダがコピーされているか、クリップボードを照会できるかどうかを報告する。`PortapapelesSistema` がホストプラットフォーム向けに実装する。

| 関数 | 説明 |
|---|---|
| `virtual ~IServicioPortapapeles() = default` | デフォルトの仮想デストラクター。 |
| `virtual std::vector<std::string> archivosEnPortapapeles() const = 0` | 純粋仮想メソッド。システムクリップボード内のファイルとフォルダの絶対パスを返す。ない場合は空のベクトルを返す。 |
| `virtual bool disponible(std::string * motivo=nullptr) const = 0` | 純粋仮想メソッド。システムのクリップボードを照会できるかどうかを示す。照会できない場合、`motivo` が null でなければそこに説明を書き込むことがある。 |

## [`FileManager/Portapapeles/PortapapelesParsers.h`](../../FunshiEngineGL/src/FileManager/Portapapeles/PortapapelesParsers.h)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline std::string decodificarPorcentajes(const std::string & texto)` | URI の `%XX` シーケンスをバイトにデコードする。2 桁の 16 進数が続かない `%` はそのままコピーする。 |
| `inline std::string utf16aUtf8(const std::u16string & entrada)` | UTF-16 文字列を UTF-8 に変換する。サロゲートペアを結合し、孤立したサロゲートは U+FFFD に置き換える。 |
| `inline std::string recortar(const std::string & texto)` | 先頭と末尾の空白とタブを除いたテキストを返す。 |
| `inline std::string rutaDesdeUri(const std::string & uri)` | `file://` URI を、パーセントエンコードをデコードし、ドライブ文字の前のスラッシュを除去してシステムのパスに変換する。ファイル URI でない場合や `localhost` 以外のホストを指す場合は空文字列を返す。 |
| `inline std::vector<std::string> parsearUriList(const std::string & texto)` | `text/uri-list`（1 行に 1 つの URI）を解釈し、有効な `file://` URI である行のパスを返す。それ以外は破棄する。 |
| `inline bool esRutaAbsoluta(const std::string & ruta)` | パスが絶対パスであるかどうかを示す。`/` または `\` で始まるか、Windows のドライブ形式 `X:\` または `X:/` を持つことが条件である。 |
| `inline std::vector<std::string> parsearRutasSeparadas(const std::string & texto)` | 1 行に 1 つのパスを持つテキストを解釈し、トリムしてキャリッジリターンを除いた絶対パスのみを返す。 |
| `inline std::vector<std::string> parsearDropFiles(const unsigned char * datos,std::size_t tam)` | Windows の `DROPFILES` ブロック（`CF_HDROP` の内容）を解釈する。20 バイトのヘッダーからリストのオフセットとワイド文字のフラグを読み取り、二重の null までの ANSI または UTF-16 のパス（UTF-8 に変換したもの）を返す。データが null または短すぎる場合は空のベクターを返す。 |

## [`FileManager/Portapapeles/PortapapelesSistema.h`](../../FunshiEngineGL/src/FileManager/Portapapeles/PortapapelesSistema.h)

### `class PortapapelesSistema`

ホストプラットフォーム向けの `IServicioPortapapeles` の実装。Windows では `CF_HDROP` 形式を読み取り、Linux ではウィンドウを通じて GLFW のクリップボードのテキストを読み取り URI またはプレーンなパスとして解釈し、Android ではファイルを報告しない。

| 関数 | 説明 |
|---|---|
| `explicit PortapapelesSistema(void * ventana=nullptr)` | Linux でクリップボードを照会するために使うウィンドウ（不透明なハンドルとしての `GLFWwindow*`）を保存してサービスを構築する。 |
| `PortapapelesSistema(const PortapapelesSistema &) = delete` | 削除されたコピーコンストラクタ。`PortapapelesSistema` はコピーできない。 |
| `PortapapelesSistema & operator =(const PortapapelesSistema &) = delete` | 削除されたコピー代入演算子。`PortapapelesSistema` はコピーできない。 |
| `std::vector<std::string> archivosEnPortapapeles() const override` | クリップボードのファイルパスを返す。Windows では `CF_HDROP` から取得し、Linux ではテキストを `text/uri-list` として解釈し、URI がなければ行区切りの絶対パスとして解釈する。Android では空のベクトルを返す。 |
| `bool disponible(std::string * motivo=nullptr) const override` | クリップボードを照会できるかどうかを示す。Windows では `CF_HDROP` 形式がある場合、Linux では関連付けられたウィンドウがある場合（ない場合は理由を書き込む）であり、Android では常に `false` である。 |
| `~PortapapelesSistema() = default` | デフォルトのデストラクター。 |

## [`FileManager/Portapapeles/PortapapelesSistema.cpp`](../../FunshiEngineGL/src/FileManager/Portapapeles/PortapapelesSistema.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::vector<std::string> leerPortapapelesWindows(std::string * motivo)` | Windows で、クリップボードを開いて `CF_HDROP` ブロックを読み込み、`parsearDropFiles` で解釈する。ファイルがない場合やクリップボードが使用中の場合は空のベクターを返し、使用中の場合はその説明を `motivo` に書き込む。 |
| `bool hayPortapapelesWindows(std::string * motivo)` | Windows で、クリップボードに `CF_HDROP` 形式が利用可能かどうかを示す。 |

## [`FileManager/Procesos/Proceso.h`](../../FunshiEngineGL/src/FileManager/Procesos/Proceso.h)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `inline std::string citar(const std::string & ruta)` | Windows のコマンドライン用に引数を引用符で囲む。内部の引用符は `\"` としてエスケープし、末尾のバックスラッシュのみを二重にする。 |
| `inline std::string lineaDeArgumentos(const std::vector<std::string> & argv)` | 各引数を `citar` で引用符付けし、空白 1 つで区切って構成した Windows のコマンドラインを返す。 |
| `inline bool esScriptBatchWindows(const std::string & ejecutable)` | 大文字小文字を区別せずに、実行ファイルが `.bat` または `.cmd` で終わるかどうかを示す。 |
| `inline std::string lineaParaEjecutableWindows(const std::vector<std::string> & argv)` | `CreateProcessW` 用のコマンドラインを構築する。実行ファイルがバッチスクリプトの場合は `cmd.exe /d /s /c "..."` で包む。 |
| `int ejecutar(const std::vector<std::string> & argv,const std::string & log=std::string (),const std::string & cwd=std::string (),const std::vector<std::pair<std::string,std::string>> & entornoExtra={},bool truncarLog=true,const std::string & stdinArchivo=std::string ())` | シェルを使わずに（`CreateProcessW` または `fork`+`execvp`）`argv[0]` をその引数とともに起動し、終了するまでブロックする。stdout/stderr の任意のログ、作業ディレクトリ、追加の環境変数、ファイルからの stdin を指定できる。終了コードを返し、起動しなかった場合は -1（POSIX で `exec` が失敗した場合は 127）を返す。 |
| `int ejecutarConBloque(const std::vector<std::string> & argv,const std::wstring & bloqueEntorno,const std::string & log=std::string (),const std::string & cwd=std::string ())` | Windows のみ。`ejecutar` と同様だが、構築済みの完全な UTF-16 環境ブロックを使う。終了コードを返し、`argv` が空の場合や起動しなかった場合は -1 を返す。 |
| `int ejecutarCmdCrudo(const std::string & receta,const std::string & log)` | Windows のみ。レシピを引用符で囲まずにそのまま `cmd.exe` で起動し、出力をログにリダイレクトして、終了するまで待つ。終了コードを返し、起動しなかった場合は -1 を返す。 |

## [`FileManager/Procesos/Proceso.cpp`](../../FunshiEngineGL/src/FileManager/Procesos/Proceso.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::wstring ancho(const std::string & texto)` | Windows では、アクティブなコードページ（`CP_ACP`）でバイト文字列を `std::wstring` に変換する。入力が空の場合、または変換に失敗した場合は空文字列を返す。 |
| `std::wstring bloqueConExtra(const std::vector<std::pair<std::string,std::string>> & entornoExtra)` | Windows では、現在のプロセスの変数に `entornoExtra` の変数（上書きする）を加えた UTF-16 の環境ブロックを、アルファベット順に並べて二重の null で終端し、`CreateProcessW` 用に組み立てる。 |
| `int lanzar(const std::wstring & linea,const std::string & log,const std::string & cwd,const wchar_t * bloque,bool truncarLog,const std::string & stdinArchivo=std::string ())` | Windows で、`CreateProcessW` を使ってウィンドウなしでコマンドラインを起動し、stdin を `stdinArchivo`（または `NUL`）から、stdout/stderr をログファイル（切り詰めまたは追記モード）へリダイレクトして、終了するまでブロックする。終了コードを返す。ファイルを開けなかった場合やプロセスを起動できなかった場合は -1 を返す。 |
