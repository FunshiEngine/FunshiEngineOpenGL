# API リファレンス — ExcepcionesCPP

[Español](ExcepcionesCPP.md) · [English](ExcepcionesCPP.en.md) · [Português](ExcepcionesCPP.pt.md) · [Русский](ExcepcionesCPP.ru.md) · [Deutsch](ExcepcionesCPP.de.md) · **日本語**

`std::runtime_error` に基づくエンジンの例外階層。`RuntimeException` は構築時にコールスタックをキャプチャして型名を保存し、派生した例外は空のリストやツリー、無効な位置、許可されない操作などのデータ構造のエラーを示す。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## [`ExcepcionesCPP/ExcepcionesEstructuras/ArbolesEnlazados/EmptyTreeException.h`](../../FunshiEngineGL/src/ExcepcionesCPP/ExcepcionesEstructuras/ArbolesEnlazados/EmptyTreeException.h)

### `class EmptyTreeException`

空の木に対する操作を示す例外。`RuntimeException` から派生し、メッセージに接尾辞 " Arbol Vacio" を付加する。型名は `"EmptyTreeException"` である。

| 関数 | 説明 |
|---|---|
| `EmptyTreeException(string msg)` | `msg` に " Arbol Vacio" を連結し、型 `"EmptyTreeException"` を登録して例外を構築する。基底クラスがコールスタックを取得する。 |

## [`ExcepcionesCPP/ExcepcionesEstructuras/InvalidPositionException.h`](../../FunshiEngineGL/src/ExcepcionesCPP/ExcepcionesEstructuras/InvalidPositionException.h)

### `class InvalidPositionException`

データ構造における不正な位置の使用を示す例外。`RuntimeException` から派生し、メッセージに接尾辞 " Posicion invalida" を付加する。

| 関数 | 説明 |
|---|---|
| `InvalidPositionException(string msg)` | `msg` に " Posicion invalida" を連結し、型 `"InvalidPositionException"` を登録して例外を構築する。 |

## [`ExcepcionesCPP/ExcepcionesEstructuras/ListasEnlazadas/EmptyListException.h`](../../FunshiEngineGL/src/ExcepcionesCPP/ExcepcionesEstructuras/ListasEnlazadas/EmptyListException.h)

### `class EmptyListException`

空の連結リストに対する操作を示す例外。`RuntimeException` から派生し、メッセージに接尾辞 " Lista Vacia" を付加する。

| 関数 | 説明 |
|---|---|
| `EmptyListException(string msg)` | `msg` に " Lista Vacia" を連結し、型 `"EmptyListException"` を登録して例外を構築する。 |

## [`ExcepcionesCPP/InvalidOperationException.h`](../../FunshiEngineGL/src/ExcepcionesCPP/InvalidOperationException.h)

### `class InvalidOperationException`

現在の状態では実行できない操作を示す例外。`RuntimeException` から派生し、メッセージに接尾辞 " No es posible realizar la Operacion" を付加する。

| 関数 | 説明 |
|---|---|
| `InvalidOperationException(string msg)` | `msg` に " No es posible realizar la Operacion" を連結し、型 `"InvalidOperationException"` を登録して例外を構築する。 |

## [`ExcepcionesCPP/RuntimeException.h`](../../FunshiEngineGL/src/ExcepcionesCPP/RuntimeException.h)

### `class RuntimeException`

`std::runtime_error` から派生したエンジンの基底例外。構築時に作成地点のコールスタックを取得し、派生例外が自身を識別するために使う型名を保存する。

| 関数 | 説明 |
|---|---|
| `std::vector<std::string> generateStackTrace()` | 現在のスタックから最大 100 フレームを取得し、それぞれの名前を返す。Windows では `CaptureStackBackTrace` と `SymFromAddr` を、Linux では `dladdr` と `abi::__cxa_demangle` によるデマングルを伴う `backtrace` を使う。Android では利用できないことを示す単一のテキストを返す。 |
| `std::string formatStackTrace()` | 取得したスタックを整形するために宣言された private メソッド。ソースコード中に定義はなく、どの関数からも呼び出されない。 |
| `explicit RuntimeException(const string & msg,const string & tipo="RuntimeException")` | メッセージ `msg` で例外を構築し、`generateStackTrace` でコールスタックを取得し、`tipo` を例外の型名として保存する（デフォルトは `"RuntimeException"`）。 |
| `std::string getStackTrace() const` | `what()` のメッセージに続けて "Stack Trace:" と、キャプチャした各フレームごとに 1 行の "\tat <marco>" を並べたテキストを返す。 |
| `const std::string & getTipoExcepcion() const` | 構築時に保存された例外型の名前への参照を返す。 |
| `virtual ~RuntimeException() = default` | デフォルトの仮想デストラクター。 |

## [`ExcepcionesCPP/Throwable.h`](../../FunshiEngineGL/src/ExcepcionesCPP/Throwable.h)

### `class Throwable`

メッセージとスタックテキストを保存する、`std::runtime_error` から派生した単純な例外。`what()` は格納されたメッセージを、`getStackTrace()` はスタックテキストを返すが、クラスがそれを埋めないため空のままである。

| 関数 | 説明 |
|---|---|
| `Throwable(const std::string & msg="")` | `msg`（デフォルトは空）を基底の `std::runtime_error` とメンバー `message` の両方に保存して例外を構築する。スタックテキストは空のままである。 |
| `const char * what() const override` | `message` に格納されたメッセージを C 文字列として返す。 |
| `virtual const char * getStackTrace() const` | 保存されているスタックテキストを C 文字列として返す。このクラスでは、派生クラスが設定しない限り空である。 |
| `virtual ~Throwable() = default` | デフォルトの仮想デストラクター。 |
