# API Reference — ExcepcionesCPP

[Español](ExcepcionesCPP.md) · **English** · [Português](ExcepcionesCPP.pt.md) · [Русский](ExcepcionesCPP.ru.md) · [Deutsch](ExcepcionesCPP.de.md) · [日本語](ExcepcionesCPP.ja.md)

The engine's exception hierarchy based on `std::runtime_error`. `RuntimeException` captures the call stack on construction and stores a type name, and the derived exceptions signal data structure errors such as empty lists or trees, invalid positions and disallowed operations.

Each file of `FunshiEngineGL/src/` is listed with its classes, structs, unions and enums; under each type, a table lists all of its member functions. Functions that do not belong to a type (free, namespace-level or file-internal) are listed at the end of each file.

## [`ExcepcionesCPP/ExcepcionesEstructuras/ArbolesEnlazados/EmptyTreeException.h`](../../FunshiEngineGL/src/ExcepcionesCPP/ExcepcionesEstructuras/ArbolesEnlazados/EmptyTreeException.h)

### `class EmptyTreeException`

Exception that signals an operation on an empty tree. Derives from `RuntimeException` and appends the suffix " Arbol Vacio" to the message, with type `"EmptyTreeException"`.

| Function | Description |
|---|---|
| `EmptyTreeException(string msg)` | Constructs the exception by concatenating `msg` with " Arbol Vacio" and recording the type `"EmptyTreeException"`; the base captures the call stack. |

## [`ExcepcionesCPP/ExcepcionesEstructuras/InvalidPositionException.h`](../../FunshiEngineGL/src/ExcepcionesCPP/ExcepcionesEstructuras/InvalidPositionException.h)

### `class InvalidPositionException`

Exception that signals the use of an invalid position in a data structure. Derives from `RuntimeException` and appends the suffix " Posicion invalida" to the message.

| Function | Description |
|---|---|
| `InvalidPositionException(string msg)` | Constructs the exception by concatenating `msg` with " Posicion invalida" and recording the type `"InvalidPositionException"`. |

## [`ExcepcionesCPP/ExcepcionesEstructuras/ListasEnlazadas/EmptyListException.h`](../../FunshiEngineGL/src/ExcepcionesCPP/ExcepcionesEstructuras/ListasEnlazadas/EmptyListException.h)

### `class EmptyListException`

Exception that signals an operation on an empty linked list. Derives from `RuntimeException` and appends the suffix " Lista Vacia" to the message.

| Function | Description |
|---|---|
| `EmptyListException(string msg)` | Constructs the exception by concatenating `msg` with " Lista Vacia" and recording the type `"EmptyListException"`. |

## [`ExcepcionesCPP/InvalidOperationException.h`](../../FunshiEngineGL/src/ExcepcionesCPP/InvalidOperationException.h)

### `class InvalidOperationException`

Exception that signals an operation that cannot be performed in the current state. Derives from `RuntimeException` and appends the suffix " No es posible realizar la Operacion" to the message.

| Function | Description |
|---|---|
| `InvalidOperationException(string msg)` | Constructs the exception by concatenating `msg` with " No es posible realizar la Operacion" and recording the type `"InvalidOperationException"`. |

## [`ExcepcionesCPP/RuntimeException.h`](../../FunshiEngineGL/src/ExcepcionesCPP/RuntimeException.h)

### `class RuntimeException`

Base engine exception derived from `std::runtime_error`. When constructed it captures the call stack at the point of creation and stores a type name that derived exceptions use to identify themselves.

| Function | Description |
|---|---|
| `std::vector<std::string> generateStackTrace()` | Captures up to 100 frames of the current stack and returns the name of each: on Windows it uses `CaptureStackBackTrace` and `SymFromAddr`, on Linux `backtrace` with `dladdr` and demangling with `abi::__cxa_demangle`; on Android it returns a single text indicating that it is not available. |
| `std::string formatStackTrace()` | Private method declared to format the captured stack; it has no definition in the source code and no function invokes it. |
| `explicit RuntimeException(const string & msg,const string & tipo="RuntimeException")` | Constructs the exception with the message `msg`, captures the call stack with `generateStackTrace`, and stores `tipo` as the exception type name (by default `"RuntimeException"`). |
| `std::string getStackTrace() const` | Returns a text with the `what()` message followed by "Stack Trace:" and a "\tat <frame>" line for each captured frame. |
| `const std::string & getTipoExcepcion() const` | Returns a reference to the exception type name stored at construction. |
| `virtual ~RuntimeException() = default` | Default virtual destructor. |

## [`ExcepcionesCPP/Throwable.h`](../../FunshiEngineGL/src/ExcepcionesCPP/Throwable.h)

### `class Throwable`

Simple exception derived from `std::runtime_error` that stores the message and a stack text. `what()` returns the stored message and `getStackTrace()` the stack text, which stays empty because the class does not fill it in.

| Function | Description |
|---|---|
| `Throwable(const std::string & msg="")` | Constructs the exception storing `msg` (empty by default) both in the `std::runtime_error` base and in the `message` member; the stack text is left empty. |
| `const char * what() const override` | Returns the message stored in `message` as a C string. |
| `virtual const char * getStackTrace() const` | Returns the stored stack text as a C string; in this class it is empty unless a derived class assigns it. |
| `virtual ~Throwable() = default` | Default virtual destructor. |
