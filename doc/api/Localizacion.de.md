# API-Referenz — Localizacion

[Español](Localizacion.md) · [English](Localizacion.en.md) · [Português](Localizacion.pt.md) · [Русский](Localizacion.ru.md) · **Deutsch** · [日本語](Localizacion.ja.md)

Mehrsprachiges Textsystem der Engine. Alle Texte werden in `Textos.inc` als positionsbasierte Blöcke pro Sprache definiert, die mit Makros zu einer einzigen Tabelle expandiert werden; stellt die Textabfrage nach Sprache, die geltende Sprache des Editors, ImGui-Beschriftungen mit sprachunabhängiger ID und Formatierung im Stil von `printf` bereit.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## [`Localizacion/Localizacion.h`](../../FunshiEngineGL/src/Localizacion/Localizacion.h)

### `enum Localizacion::Texto`

Aus Block 0 von `Textos.inc` erzeugte Aufzählung mit einem Wert für jeden Text der Engine; ihr numerischer Wert ist die Position des Textes innerhalb jedes Sprachblocks.

### `struct Localizacion::Idioma`

Beschreibung einer verfügbaren Sprache: Blocknummer in `Textos.inc`, Code, der in der Konfiguration gespeichert wird (zum Beispiel `es`), und sichtbarer Name in der Auswahl.

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `std::size_t cantidadIdiomas()` | Gibt die Anzahl der in `Textos.inc` definierten Sprachen zurück. |
| `const Idioma & idioma(std::size_t numero)` | Gibt die Beschreibung der Sprache mit dieser Nummer zurück; eine Nummer außerhalb des Bereichs liefert die Sprache 0. |
| `std::size_t numeroIdioma(const std::string & codigo)` | Gibt die Nummer der Sprache zurück, deren Code exakt mit `codigo` übereinstimmt, oder 0, wenn er nicht bekannt ist. |
| `std::string normalizarIdioma(const std::string & valor)` | Gibt einen gültigen Sprachcode auf Basis eines Codes oder eines Namens ohne Berücksichtigung der Groß-/Kleinschreibung zurück; akzeptiert auch die Aliasnamen `espanol`, `spanish`, `castellano` und `ingles`. Ein unbekannter oder leerer Wert liefert die Basissprache `es`. |
| `std::string nombreIdioma(const std::string & codigo)` | Gibt den sichtbaren Namen der Sprache mit diesem Code zurück oder den Code selbst, wenn er nicht bekannt ist. |
| `const char * texto(std::size_t numeroIdioma,Texto texto)` | Gibt den Text an der Position `numeroIdioma * N + texto` der Tabelle zurück; existiert die Sprache nicht oder ist der Text leer, wird der der Sprache 0 zurückgegeben, und liegt der Wert von `Texto` außerhalb des Bereichs, wird eine leere Zeichenkette zurückgegeben. Gibt niemals `nullptr` zurück. |
| `const char * texto(const std::string & codigoIdioma,Texto texto)` | Gibt den Text in der durch ihren Code bezeichneten Sprache zurück, wobei die Nummer mit `numeroIdioma` aufgelöst wird. |
| `std::size_t textosSinTraducir(std::size_t numeroIdioma)` | Zählt die Texte, die die angegebene Sprache leer lässt und die daher in Sprache 0 angezeigt werden. Gibt für Sprache 0 oder eine Nummer außerhalb des Bereichs 0 zurück. |
| `const char * nombre(Texto texto)` | Gibt den symbolischen Namen des Textes in `Textos.inc` zurück (zum Beispiel `IniciarEstudio`), der als stabile ImGui-ID und in Diagnosen verwendet wird; leere Zeichenkette, wenn er außerhalb des Bereichs liegt. |
| `void fijarIdiomaActual(const std::string & codigo)` | Normalisiert den empfangenen Code oder Namen und speichert ihn atomar als aktuelle Sprache des Editors. |
| `std::size_t idiomaActual()` | Gibt die Nummer der aktuellen Sprache des Editors zurück, atomar gelesen. |
| `const char * tr(Texto texto)` | Gibt den Text in der geltenden Sprache des Editors zurück. |
| `std::string etiqueta(Texto texto,const char * sufijo="")` | Erstellt eine ImGui-Widget-Beschriftung mit dem Text in der aktuellen Sprache und einer sprachunabhängigen ID, `<texto>###<Nombre><sufijo>`; beginnt `sufijo` mit `###`, wird es unverändert als ID verwendet. |
| `std::string formato(Texto texto,...)` | Formatiert mit `vsnprintf` die variablen Argumente unter Verwendung des Texts in der aktuellen Sprache als Muster und gibt die resultierende Zeichenkette zurück (leer, wenn die Formatierung keine Zeichen erzeugt). |

## [`Localizacion/Localizacion.cpp`](../../FunshiEngineGL/src/Localizacion/Localizacion.cpp)

### Freie und interne Funktionen

| Funktion | Beschreibung |
|---|---|
| `static_assert (,"Textos.inc: los IDIOMA deben numerarse 0, 1, 2... en orden") idiomasEnOrden()` | `constexpr`-Funktion, die prüft, ob die in `Textos.inc` definierten Sprachen der Reihe nach mit 0, 1, 2... nummeriert sind; wird in einem `static_assert` verwendet. |
| `static_assert (,"Textos.inc: un bloque tiene los textos en otro orden que el bloque 0") bloquesAlineados()` | `constexpr`-Funktion, die prüft, ob jeder Sprachblock dieselben Texte an denselben Positionen wie Block 0 hat; wird in einem `static_assert` verwendet. |
| `std::string minusculas(std::string s)` | Gibt eine mit `std::tolower` in Kleinbuchstaben umgewandelte Kopie der Zeichenkette zurück. |
