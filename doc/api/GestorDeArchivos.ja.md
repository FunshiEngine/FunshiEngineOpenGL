# API リファレンス — GestorDeArchivos

[Español](GestorDeArchivos.md) · [English](GestorDeArchivos.en.md) · [Português](GestorDeArchivos.pt.md) · [Русский](GestorDeArchivos.ru.md) · [Deutsch](GestorDeArchivos.de.md) · **日本語**

エディターのエクスプローラーのためのファイルシステムアクセス。`std::filesystem` でプロジェクトのフォルダとファイルの連結ツリーを構築し、作成、削除、コピー、名前変更、移動の操作を提供する。ツリーのノードを構成する `File`/`Carpeta` の階層と、読み取りまたは書き込み用にバイナリファイルを開くラッパー `Binario` を含む。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## [`GestorDeArchivos/Binario.h`](../../FunshiEngineGL/src/GestorDeArchivos/Binario.h)

### `class Binario`

パスで識別されるバイナリファイルのラッパー。書き込みまたは読み取りのために必要に応じて作成される `std::ofstream` と `std::ifstream` を所有する。コピーはできない。所有しない、すでに開いている外部の `std::ostream`/`std::istream`（たとえばメモリ上）に対しても、ファイルと同じバイトで書き込みまたは読み取りができる。

| 関数 | 説明 |
|---|---|
| `explicit Binario(std::string path)` | ストリームを開かずにファイルのパスを保存する。 |
| `explicit Binario(std::ostream & salida)` | `salida` を所有せずに書き込みストリームとして使う。パスはない（`getPath()` は空文字列を返す）。ストリームは `ofCloseBinary()` まで存在している必要がある。 |
| `explicit Binario(std::istream & entrada)` | `entrada` を所有せずに読み取りストリームとして使う。パスはない（`getPath()` は空文字列を返す）。ストリームは `ifCloseBinary()` まで存在している必要がある。 |
| `~Binario()` | 作成されている書き込みストリームと読み取りストリームを閉じて解放する。 |
| `Binario(const Binario &) = delete` | 削除されたコピーコンストラクタ。`Binario` はコピーできない。 |
| `Binario & operator =(const Binario &) = delete` | 削除されたコピー代入演算子。`Binario` はコピーできない。 |
| `std::string getPath()` | ファイルのパスを返す。 |
| `bool ofOpenBinary()` | 以前の書き込みストリームを破棄し、ファイルを切り詰めてバイナリモードで新しく開く。開けない場合は `false` を返して `std::cerr` に報告し、その場合は既存のファイルはそのまま残る。外部ストリームでは何も開かず、ストリームが正常な状態かどうかを返す。 |
| `bool ifOpenBinary()` | 以前の読み取りストリームを破棄し、バイナリモードで新しく開く。開けない場合は `false` を返して `std::cerr` に報告する。外部ストリームでは何も開かず、ストリームが正常な状態かどうかを返す。 |
| `void ofCloseBinary()` | 書き込みストリームがあれば解放せずに閉じる。外部ストリームは `flush()` でフラッシュし、閉じずに手放す。 |
| `void ifCloseBinary()` | 読み取りストリームがあれば解放せずに閉じる。外部ストリームは閉じずに手放す。 |
| `std::ofstream * getOfBinariFile()` | ファイルの書き込みストリーム（`Binario` が所有）を返す。一度も開かれていない場合や外部ストリームを使う場合は `nullptr` を返す。 |
| `std::ifstream * getIfBinariFile()` | ファイルの読み取りストリーム（`Binario` が所有）を返す。一度も開かれていない場合や外部ストリームを使う場合は `nullptr` を返す。 |
| `std::ostream * getSalida()` | 現在の書き込みストリームを返す。外部ストリームか、ファイルのストリーム（開けなかった場合も含む）であり、どちらもなければ `nullptr` を返す。 |
| `std::istream * getEntrada()` | 現在の読み取りストリームを返す。外部ストリームか、ファイルのストリーム（開けなかった場合も含む）であり、どちらもなければ `nullptr` を返す。 |
| `bool salidaAbierta() const` | 使用できる書き込みストリーム（外部ストリームまたは開いているファイル）があるかを示す。 |
| `bool entradaAbierta() const` | 使用できる読み取りストリーム（外部ストリームまたは開いているファイル）があるかを示す。 |

## [`GestorDeArchivos/Carpeta.h`](../../FunshiEngineGL/src/GestorDeArchivos/Carpeta.h)

### `class Carpeta`

`File` から派生したファイルツリーのフォルダノード。エクスプローラーで開いている（展開されている）かどうかを示すフラグを持つ。

| 関数 | 説明 |
|---|---|
| `explicit Carpeta(std::string pathName)` | 名前を指定してフォルダを構築し、閉じた状態にする。 |
| `bool isOpen()` | フォルダーが開いているとマークされている場合に `true` を返す。 |
| `void setStateOpenOrClose(bool open)` | フォルダを開いているか閉じているかとしてマークする。 |

## [`GestorDeArchivos/File.h`](../../FunshiEngineGL/src/GestorDeArchivos/File.h)

### `class File`

ファイルツリーの基底ノード。要素の名前と、それを含むフォルダのパスを保持する。`Carpeta` がディレクトリ向けに特殊化する。

| 関数 | 説明 |
|---|---|
| `explicit File(std::string pathName)` | 名前と空のコンテナパスでノードを構築する。 |
| `virtual ~File() = default` | デフォルトの仮想デストラクター。 |
| `virtual std::string getPathRoot()` | 要素を含むフォルダのパスを返す。 |
| `virtual std::string getPathName()` | 要素の名前を返す。 |
| `virtual void setPathRoot(std::string pathRoot)` | 要素を含むフォルダのパスを割り当てる。 |

## [`GestorDeArchivos/GestorDeArchivos.h`](../../FunshiEngineGL/src/GestorDeArchivos/GestorDeArchivos.h)

### `class GestorDeArchivos`

エクスプローラーのファイルシステムマネージャ。プロジェクトのフォルダとファイルから `ArbolEnlazado<File*>` を構築し（シンボリックリンクは辿らない）、`std::filesystem` でディスク操作を実行する。構築したツリーを所有し、そのノードの `File*` を解放する。コピーはできない。

| 関数 | 説明 |
|---|---|
| `void recorrerDir(const std::string & path,Position<File * > * parent)` | ディレクトリー `path` を再帰的に走査し、エントリーごとに `Carpeta` または `File` をその親パスとともに `parent` の子として追加する。シンボリックリンクとエラーのあるエントリーは除外し、ディレクトリーを開けない場合は何もしない。 |
| `void liberarPreOrden(ArbolEnlazado<File * > * arbol,Position<File * > * p)` | `p` から始まるサブツリーの `File*` を前順で解放する。ツリーのノード自体は破棄しない。 |
| `bool compareTreesByPath(ArbolEnlazado<File * > * first,ArbolEnlazado<File * > * second)` | 2 つのツリーが同じ構造を持ち、各ノードの名前とパスが等しい場合は `true` を返す。空のツリー同士は等しい。 |
| `bool preOrdenNoExaustivo(ArbolEnlazado<File * > * first,ArbolEnlazado<File * > * second,Position<File * > * left,Position<File * > * right)` | `left` と `right` のサブツリーを前順で再帰的に比較し（名前、パス、子の数と順序）、最初の相違で `false` を返す。 |
| `explicit GestorDeArchivos(std::string pathProyect,std::string rootName="FunshiEngine-DATA")` | 空の木を作成し、`rootName`（デフォルトは "FunshiEngine-DATA"）をルート名として、`setTreeFilePath` で `pathProyect` から構築する。 |
| `~GestorDeArchivos()` | すべてのノードの `File*` とツリーを解放する。 |
| `GestorDeArchivos(const GestorDeArchivos &) = delete` | 削除されたコピーコンストラクタ。`GestorDeArchivos` はコピーできない。 |
| `GestorDeArchivos & operator =(const GestorDeArchivos &) = delete` | 削除されたコピー代入演算子。`GestorDeArchivos` はコピーできない。 |
| `ArbolEnlazado<File * > * getTreeFilePath()` | 現在のファイルツリーを返す（マネージャーが所有する）。 |
| `bool setTreeFilePath(const std::string & path,std::string name)` | `name`（空の場合は現在の名前）という名前の `Carpeta` をルートとして、`path` からツリーを再構築する。結果が以前のツリーと異なる場合は置き換えて古いものを解放し、`true` を返す。同一の場合は新しいものを破棄して `false` を返す。 |
| `const std::string & getRootName() const` | ツリーのルートフォルダー名を返す。 |
| `bool eliminarCarpeta(const std::string & path)` | `path` のフォルダまたはファイルを再帰的に削除する。エラーがなく、少なくとも 1 つの要素が削除された場合は `true` を返す。 |
| `bool eliminarArchivo(const std::string & path)` | `path` の通常ファイルを削除する。パスが空の場合、通常ファイルでない場合、または削除に失敗した場合は `false` を返す。 |
| `bool crearCarpeta(const std::string & path)` | `path` のディレクトリを作成する。パスが空の場合、すでに存在していた場合、またはシステムが作成を拒否した場合は `false` を返す。 |
| `bool crearArchivo(const std::string & path,const std::string & contenido)` | `path` のファイルをバイナリモードで作成または切り詰め、`contenido` を書き込む。パスが空の場合や、オープンまたは書き込みに失敗した場合は `false` を返す。 |
| `bool copiarCarpeta(const std::string & origen,const std::string & destino)` | `origen` を `destino` に再帰的にコピーし、既存のファイルを上書きする。いずれかのパスが空の場合、コピー先がコピー元の内部にある場合、またはコピーに失敗するか `destino` にディレクトリが残らない場合は `false` を返す。 |
| `bool copiarArchivo(const std::string & origen,const std::string & destino)` | ファイル `origen` を `destino` にコピーし、存在する場合は上書きする。いずれかのパスが空の場合やコピーに失敗した場合は `false` を返す。 |
| `bool renombrar(const std::string & ruta,const std::string & nuevoNombre)` | 同じフォルダ内で `ruta` の要素を `nuevoNombre` に名前変更する。いずれかの引数が空の場合、名前に `/` または `\` が含まれる場合、変更先が存在し別の要素である場合、または名前変更に失敗した場合は `false` を返す。 |
| `bool mover(const std::string & origen,const std::string & destino)` | `rename` でファイルまたはフォルダーを完全パス `destino` に移動し、失敗した場合（例えばボリューム間）はコピーしてから移動元を削除する。移動元が存在しない場合、出力先がすでに存在する場合、フォルダーがそれ自身の中に移動される場合、または操作に失敗した場合は `false` を返す。 |

## [`GestorDeArchivos/GestorDeArchivos.cpp`](../../FunshiEngineGL/src/GestorDeArchivos/GestorDeArchivos.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `bool destinoDentroDelOrigen(const std::filesystem::path & origen,const std::filesystem::path & destino)` | 字句的に正規化したコピー先のパスがコピー元のパスの内部にあるか、それと一致する場合は `true` を返す（`rutaBajo` による構成要素単位の比較）。 |
