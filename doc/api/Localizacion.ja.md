# API リファレンス — Localizacion

[Español](Localizacion.md) · [English](Localizacion.en.md) · [Português](Localizacion.pt.md) · [Русский](Localizacion.ru.md) · [Deutsch](Localizacion.de.md) · **日本語**

エンジンの多言語テキストシステム。すべてのテキストは `Textos.inc` で言語ごとの位置ブロックとして定義され、マクロで単一のテーブルに展開される。言語ごとのテキストの照会、エディターの現在の言語、言語に依存しない ID を持つ ImGui ラベル、`printf` 形式の書式設定を提供する。

`FunshiEngineGL/src/` の各ファイルについて、そのクラス・構造体・共用体・列挙型を示し、各型の下にすべてのメンバー関数の表を置きます。型に属さない関数(フリー関数、名前空間レベルの関数、ファイル内部の関数)は各ファイルの末尾に示します。

## [`Localizacion/Localizacion.h`](../../FunshiEngineGL/src/Localizacion/Localizacion.h)

### `enum Localizacion::Texto`

`Textos.inc` のブロック 0 から生成される、エンジンの各テキストごとに 1 つの値を持つ列挙型。数値は各言語ブロック内でのテキストの位置である。

### `struct Localizacion::Idioma`

利用可能な言語の記述。`Textos.inc` 内のブロック番号、設定に保存されるコード（例：`es`）、セレクタでの表示名を持つ。

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `std::size_t cantidadIdiomas()` | `Textos.inc` で定義された言語の数を返す。 |
| `const Idioma & idioma(std::size_t numero)` | その番号の言語の説明を返す。範囲外の番号の場合は言語 0 を返す。 |
| `std::size_t numeroIdioma(const std::string & codigo)` | コードが `codigo` と完全に一致する言語の番号を返す。不明な場合は 0 を返す。 |
| `std::string normalizarIdioma(const std::string & valor)` | 大文字と小文字を区別せずに、コードまたは名前から有効な言語コードを返す。エイリアス `espanol`、`spanish`、`castellano`、`ingles` も受け付ける。不明な値または空の値の場合はベース言語 `es` を返す。 |
| `std::string nombreIdioma(const std::string & codigo)` | そのコードの言語の表示名を返す。不明な場合はコードそのものを返す。 |
| `const char * texto(std::size_t numeroIdioma,Texto texto)` | テーブルの位置 `numeroIdioma * N + texto` のテキストを返す。言語が存在しない場合やテキストが空の場合は言語 0 のものを返し、`Texto` の値が範囲外の場合は空文字列を返す。`nullptr` は決して返さない。 |
| `const char * texto(const std::string & codigoIdioma,Texto texto)` | コードで識別される言語のテキストを返す。番号は `numeroIdioma` で解決する。 |
| `std::size_t textosSinTraducir(std::size_t numeroIdioma)` | 指定された言語で空のまま残され、したがって言語 0 で表示されるテキストの数を数える。言語 0 または範囲外の番号の場合は 0 を返す。 |
| `const char * nombre(Texto texto)` | `Textos.inc` におけるテキストのシンボル名（例えば `IniciarEstudio`）を返す。ImGui の安定した ID や診断に使われる。範囲外の場合は空文字列を返す。 |
| `void fijarIdiomaActual(const std::string & codigo)` | 受け取ったコードまたは名前を正規化し、エディターの現在の言語としてアトミックに保存する。 |
| `std::size_t idiomaActual()` | エディターの現在の言語番号をアトミックに読み取って返す。 |
| `const char * tr(Texto texto)` | エディターの現在の言語でテキストを返す。 |
| `std::string etiqueta(Texto texto,const char * sufijo="")` | 現在の言語のテキストと言語に依存しない ID で、ImGui のウィジェットラベル `<texto>###<Nombre><sufijo>` を構築する。`sufijo` が `###` で始まる場合は、それをそのまま ID として使う。 |
| `std::string formato(Texto texto,...)` | 現在の言語のテキストをパターンとして使い、`vsnprintf` で可変引数を整形して、得られた文字列を返す（整形で文字が生成されない場合は空）。 |

## [`Localizacion/Localizacion.cpp`](../../FunshiEngineGL/src/Localizacion/Localizacion.cpp)

### フリー関数と内部関数

| 関数 | 説明 |
|---|---|
| `static_assert (,"Textos.inc: los IDIOMA deben numerarse 0, 1, 2... en orden") idiomasEnOrden()` | `Textos.inc` で定義された言語が 0, 1, 2... の順に番号付けされていることを確認する `constexpr` 関数。`static_assert` で使われる。 |
| `static_assert (,"Textos.inc: un bloque tiene los textos en otro orden que el bloque 0") bloquesAlineados()` | 各言語ブロックがブロック 0 と同じ位置に同じテキストを持つことを確認する `constexpr` 関数。`static_assert` で使用される。 |
| `std::string minusculas(std::string s)` | `std::tolower` で小文字に変換した文字列のコピーを返す。 |
