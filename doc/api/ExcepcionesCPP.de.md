# API-Referenz — ExcepcionesCPP

[Español](ExcepcionesCPP.md) · [English](ExcepcionesCPP.en.md) · [Português](ExcepcionesCPP.pt.md) · [Русский](ExcepcionesCPP.ru.md) · **Deutsch** · [日本語](ExcepcionesCPP.ja.md)

Ausnahmehierarchie der Engine auf Basis von `std::runtime_error`. `RuntimeException` erfasst bei der Konstruktion den Aufrufstapel und speichert einen Typnamen, und die abgeleiteten Ausnahmen signalisieren Fehler von Datenstrukturen wie leere Listen oder Bäume, ungültige Positionen und unzulässige Operationen.

Jede Datei von `FunshiEngineGL/src/` wird mit ihren Klassen, Structs, Unions und Enums aufgeführt; unter jedem Typ listet eine Tabelle alle seine Memberfunktionen. Funktionen, die zu keinem Typ gehören (frei, auf Namespace-Ebene oder dateiintern), stehen am Ende jeder Datei.

## [`ExcepcionesCPP/ExcepcionesEstructuras/ArbolesEnlazados/EmptyTreeException.h`](../../FunshiEngineGL/src/ExcepcionesCPP/ExcepcionesEstructuras/ArbolesEnlazados/EmptyTreeException.h)

### `class EmptyTreeException`

Ausnahme, die eine Operation auf einem leeren Baum signalisiert. Leitet sich von `RuntimeException` ab und hängt an die Meldung das Suffix " Arbol Vacio" an, mit dem Typ `"EmptyTreeException"`.

| Funktion | Beschreibung |
|---|---|
| `EmptyTreeException(string msg)` | Konstruiert die Ausnahme, indem `msg` mit " Arbol Vacio" verkettet und der Typ `"EmptyTreeException"` registriert wird; die Basisklasse erfasst den Aufrufstapel. |

## [`ExcepcionesCPP/ExcepcionesEstructuras/InvalidPositionException.h`](../../FunshiEngineGL/src/ExcepcionesCPP/ExcepcionesEstructuras/InvalidPositionException.h)

### `class InvalidPositionException`

Ausnahme, die die Verwendung einer ungültigen Position in einer Datenstruktur signalisiert. Leitet sich von `RuntimeException` ab und hängt an die Meldung das Suffix " Posicion invalida" an.

| Funktion | Beschreibung |
|---|---|
| `InvalidPositionException(string msg)` | Konstruiert die Ausnahme, indem `msg` mit " Posicion invalida" verkettet und der Typ `"InvalidPositionException"` registriert wird. |

## [`ExcepcionesCPP/ExcepcionesEstructuras/ListasEnlazadas/EmptyListException.h`](../../FunshiEngineGL/src/ExcepcionesCPP/ExcepcionesEstructuras/ListasEnlazadas/EmptyListException.h)

### `class EmptyListException`

Ausnahme, die eine Operation auf einer leeren verketteten Liste signalisiert. Leitet sich von `RuntimeException` ab und hängt an die Meldung das Suffix " Lista Vacia" an.

| Funktion | Beschreibung |
|---|---|
| `EmptyListException(string msg)` | Konstruiert die Ausnahme, indem `msg` mit " Lista Vacia" verkettet und der Typ `"EmptyListException"` registriert wird. |

## [`ExcepcionesCPP/InvalidOperationException.h`](../../FunshiEngineGL/src/ExcepcionesCPP/InvalidOperationException.h)

### `class InvalidOperationException`

Ausnahme, die eine Operation signalisiert, die im aktuellen Zustand nicht ausgeführt werden kann. Leitet sich von `RuntimeException` ab und hängt an die Meldung das Suffix " No es posible realizar la Operacion" an.

| Funktion | Beschreibung |
|---|---|
| `InvalidOperationException(string msg)` | Konstruiert die Ausnahme, indem `msg` mit " No es posible realizar la Operacion" verkettet und der Typ `"InvalidOperationException"` registriert wird. |

## [`ExcepcionesCPP/RuntimeException.h`](../../FunshiEngineGL/src/ExcepcionesCPP/RuntimeException.h)

### `class RuntimeException`

Basisausnahme der Engine, abgeleitet von `std::runtime_error`. Erfasst bei der Konstruktion den Aufrufstapel am Erstellungsort und speichert einen Typnamen, mit dem sich die abgeleiteten Ausnahmen identifizieren.

| Funktion | Beschreibung |
|---|---|
| `std::vector<std::string> generateStackTrace()` | Erfasst bis zu 100 Frames des aktuellen Stacks und gibt den Namen jedes Frames zurück: unter Windows mit `CaptureStackBackTrace` und `SymFromAddr`, unter Linux mit `backtrace`, `dladdr` und Demangling durch `abi::__cxa_demangle`; unter Android wird ein einziger Text zurückgegeben, der angibt, dass dies nicht verfügbar ist. |
| `std::string formatStackTrace()` | Private Methode, die zur Formatierung des erfassten Stacks deklariert ist; sie hat im Quellcode keine Definition und wird von keiner Funktion aufgerufen. |
| `explicit RuntimeException(const string & msg,const string & tipo="RuntimeException")` | Konstruiert die Ausnahme mit der Meldung `msg`, erfasst den Aufrufstapel mit `generateStackTrace` und speichert `tipo` als Namen des Ausnahmetyps (standardmäßig `"RuntimeException"`). |
| `std::string getStackTrace() const` | Gibt einen Text mit der Meldung von `what()` zurück, gefolgt von "Stack Trace:" und einer Zeile "\tat <Frame>" für jeden erfassten Frame. |
| `const std::string & getTipoExcepcion() const` | Gibt eine Referenz auf den bei der Konstruktion gespeicherten Namen des Ausnahmetyps zurück. |
| `virtual ~RuntimeException() = default` | Virtueller Standarddestruktor. |

## [`ExcepcionesCPP/Throwable.h`](../../FunshiEngineGL/src/ExcepcionesCPP/Throwable.h)

### `class Throwable`

Einfache, von `std::runtime_error` abgeleitete Ausnahme, die die Meldung und einen Stacktext speichert. `what()` gibt die gespeicherte Meldung zurück und `getStackTrace()` den Stacktext, der leer bleibt, weil die Klasse ihn nicht befüllt.

| Funktion | Beschreibung |
|---|---|
| `Throwable(const std::string & msg="")` | Konstruiert die Ausnahme und speichert `msg` (standardmäßig leer) sowohl in der Basisklasse `std::runtime_error` als auch im Member `message`; der Stacktext bleibt leer. |
| `const char * what() const override` | Gibt die in `message` gespeicherte Meldung als C-Zeichenkette zurück. |
| `virtual const char * getStackTrace() const` | Gibt den gespeicherten Stack-Text als C-Zeichenkette zurück; in dieser Klasse ist er leer, sofern keine abgeleitete Klasse ihn setzt. |
| `virtual ~Throwable() = default` | Virtueller Standarddestruktor. |
