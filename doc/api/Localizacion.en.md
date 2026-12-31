# API Reference — Localizacion

[Español](Localizacion.md) · **English** · [Português](Localizacion.pt.md) · [Русский](Localizacion.ru.md) · [Deutsch](Localizacion.de.md) · [日本語](Localizacion.ja.md)

The engine's multilingual text system. All texts are defined in `Textos.inc` as positional per-language blocks that are expanded with macros into a single table; it exposes per-language text lookup, the editor's current language, ImGui labels with a language-independent ID and `printf`-style formatting.

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## [`Localizacion/Localizacion.h`](../../FunshiEngineGL/src/Localizacion/Localizacion.h)

### `enum Localizacion::Texto`

Enumeration generated from block 0 of `Textos.inc` with one value per engine text; its numeric value is the position of the text within each language block.

### `struct Localizacion::Idioma`

Description of an available language: block number in `Textos.inc`, code saved in the configuration (for example `es`) and name displayed in the selector.

### Free and internal functions

| Function | Description |
|---|---|
| `std::size_t cantidadIdiomas()` | Returns the number of languages defined in `Textos.inc`. |
| `const Idioma & idioma(std::size_t numero)` | Returns the description of the language with that number; a number out of range returns language 0. |
| `std::size_t numeroIdioma(const std::string & codigo)` | Returns the number of the language whose code exactly matches `codigo`, or 0 if it is not known. |
| `std::string normalizarIdioma(const std::string & valor)` | Returns a valid language code from a code or a name, case-insensitively; also accepts the aliases `espanol`, `spanish`, `castellano` and `ingles`. An unknown or empty value returns the base language `es`. |
| `std::string nombreIdioma(const std::string & codigo)` | Returns the visible name of the language with that code, or the code itself if it is not known. |
| `const char * texto(std::size_t numeroIdioma,Texto texto)` | Returns the text at position `numeroIdioma * N + texto` of the table; if the language does not exist or leaves the text empty, returns that of language 0, and if the `Texto` value is out of range returns an empty string. Never returns `nullptr`. |
| `const char * texto(const std::string & codigoIdioma,Texto texto)` | Returns the text in the language identified by its code, resolving the number with `numeroIdioma`. |
| `std::size_t textosSinTraducir(std::size_t numeroIdioma)` | Counts the texts that the given language leaves empty and that are therefore shown in language 0. Returns 0 for language 0 or an out-of-range number. |
| `const char * nombre(Texto texto)` | Returns the symbolic name of the text in `Textos.inc` (for example `IniciarEstudio`), used as a stable ImGui ID and in diagnostics; an empty string if it is out of range. |
| `void fijarIdiomaActual(const std::string & codigo)` | Normalizes the received code or name and stores it atomically as the editor's current language. |
| `std::size_t idiomaActual()` | Returns the number of the editor's current language, read atomically. |
| `const char * tr(Texto texto)` | Returns the text in the editor's current language. |
| `std::string etiqueta(Texto texto,const char * sufijo="")` | Builds an ImGui widget label with the text in the current language and a language-independent ID, `<texto>###<Nombre><sufijo>`; if `sufijo` starts with `###` it is used as is as the ID. |
| `std::string formato(Texto texto,...)` | Formats the variable arguments with `vsnprintf` using the text in the current language as the pattern and returns the resulting string (empty if formatting produces no characters). |

## [`Localizacion/Localizacion.cpp`](../../FunshiEngineGL/src/Localizacion/Localizacion.cpp)

### Free and internal functions

| Function | Description |
|---|---|
| `static_assert (,"Textos.inc: los IDIOMA deben numerarse 0, 1, 2... en orden") idiomasEnOrden()` | `constexpr` function that checks that the languages defined in `Textos.inc` are numbered 0, 1, 2... in order; used in a `static_assert`. |
| `static_assert (,"Textos.inc: un bloque tiene los textos en otro orden que el bloque 0") bloquesAlineados()` | `constexpr` function that checks that each language block has the same texts at the same positions as block 0; it is used in a `static_assert`. |
| `std::string minusculas(std::string s)` | Returns a copy of the string converted to lowercase with `std::tolower`. |
