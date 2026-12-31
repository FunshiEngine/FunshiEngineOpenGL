# Referencia de API — ExcepcionesCPP

**Español** · [English](ExcepcionesCPP.en.md) · [Português](ExcepcionesCPP.pt.md) · [Русский](ExcepcionesCPP.ru.md) · [Deutsch](ExcepcionesCPP.de.md) · [日本語](ExcepcionesCPP.ja.md)

Jerarquía de excepciones del motor basada en `std::runtime_error`. `RuntimeException` captura la pila de llamadas al construirse y guarda un nombre de tipo, y las excepciones derivadas señalan errores de estructuras de datos como listas o árboles vacíos, posiciones inválidas y operaciones no permitidas.

Cada archivo de `FunshiEngineGL/src/` aparece con sus clases, structs, uniones y enums; debajo de cada tipo, una tabla con todas sus funciones miembro. Las funciones que no pertenecen a un tipo (libres, de un namespace o internas del archivo) se listan al final de cada archivo.

## [`ExcepcionesCPP/ExcepcionesEstructuras/ArbolesEnlazados/EmptyTreeException.h`](../../FunshiEngineGL/src/ExcepcionesCPP/ExcepcionesEstructuras/ArbolesEnlazados/EmptyTreeException.h)

### `class EmptyTreeException`

Excepción que señala una operación sobre un árbol vacío. Deriva de `RuntimeException` y agrega al mensaje el sufijo " Arbol Vacio", con tipo `"EmptyTreeException"`.

| Función | Descripción |
|---|---|
| `EmptyTreeException(string msg)` | Construye la excepción concatenando `msg` con " Arbol Vacio" y registrando el tipo `"EmptyTreeException"`; la base captura la pila de llamadas. |

## [`ExcepcionesCPP/ExcepcionesEstructuras/InvalidPositionException.h`](../../FunshiEngineGL/src/ExcepcionesCPP/ExcepcionesEstructuras/InvalidPositionException.h)

### `class InvalidPositionException`

Excepción que señala el uso de una posición inválida en una estructura de datos. Deriva de `RuntimeException` y agrega al mensaje el sufijo " Posicion invalida".

| Función | Descripción |
|---|---|
| `InvalidPositionException(string msg)` | Construye la excepción concatenando `msg` con " Posicion invalida" y registrando el tipo `"InvalidPositionException"`. |

## [`ExcepcionesCPP/ExcepcionesEstructuras/ListasEnlazadas/EmptyListException.h`](../../FunshiEngineGL/src/ExcepcionesCPP/ExcepcionesEstructuras/ListasEnlazadas/EmptyListException.h)

### `class EmptyListException`

Excepción que señala una operación sobre una lista enlazada vacía. Deriva de `RuntimeException` y agrega al mensaje el sufijo " Lista Vacia".

| Función | Descripción |
|---|---|
| `EmptyListException(string msg)` | Construye la excepción concatenando `msg` con " Lista Vacia" y registrando el tipo `"EmptyListException"`. |

## [`ExcepcionesCPP/InvalidOperationException.h`](../../FunshiEngineGL/src/ExcepcionesCPP/InvalidOperationException.h)

### `class InvalidOperationException`

Excepción que señala una operación que no se puede realizar en el estado actual. Deriva de `RuntimeException` y agrega al mensaje el sufijo " No es posible realizar la Operacion".

| Función | Descripción |
|---|---|
| `InvalidOperationException(string msg)` | Construye la excepción concatenando `msg` con " No es posible realizar la Operacion" y registrando el tipo `"InvalidOperationException"`. |

## [`ExcepcionesCPP/RuntimeException.h`](../../FunshiEngineGL/src/ExcepcionesCPP/RuntimeException.h)

### `class RuntimeException`

Excepción base del motor derivada de `std::runtime_error`. Al construirse captura la pila de llamadas del punto de creación y guarda un nombre de tipo que las excepciones derivadas usan para identificarse.

| Función | Descripción |
|---|---|
| `std::vector<std::string> generateStackTrace()` | Captura hasta 100 marcos de la pila actual y devuelve el nombre de cada uno: en Windows usa `CaptureStackBackTrace` y `SymFromAddr`, en Linux `backtrace` con `dladdr` y demangling de `abi::__cxa_demangle`; en Android devuelve un único texto indicando que no está disponible. |
| `std::string formatStackTrace()` | Método privado declarado para dar formato a la pila capturada; no tiene definición en el código fuente y ninguna función lo invoca. |
| `explicit RuntimeException(const string & msg,const string & tipo="RuntimeException")` | Construye la excepción con el mensaje `msg`, captura la pila de llamadas con `generateStackTrace` y guarda `tipo` como nombre del tipo de excepción (por defecto `"RuntimeException"`). |
| `std::string getStackTrace() const` | Devuelve un texto con el mensaje de `what()` seguido de "Stack Trace:" y una línea "\tat <marco>" por cada marco capturado. |
| `const std::string & getTipoExcepcion() const` | Devuelve una referencia al nombre del tipo de excepción guardado en la construcción. |
| `virtual ~RuntimeException() = default` | Destructor virtual por defecto. |

## [`ExcepcionesCPP/Throwable.h`](../../FunshiEngineGL/src/ExcepcionesCPP/Throwable.h)

### `class Throwable`

Excepción simple derivada de `std::runtime_error` que guarda el mensaje y un texto de pila. `what()` devuelve el mensaje almacenado y `getStackTrace()` el texto de pila, que queda vacío porque la clase no lo completa.

| Función | Descripción |
|---|---|
| `Throwable(const std::string & msg="")` | Construye la excepción guardando `msg` (vacío por defecto) tanto en la base `std::runtime_error` como en el miembro `message`; el texto de pila queda vacío. |
| `const char * what() const override` | Devuelve el mensaje almacenado en `message` como cadena C. |
| `virtual const char * getStackTrace() const` | Devuelve el texto de pila almacenado como cadena C; en esta clase está vacío salvo que una derivada lo asigne. |
| `virtual ~Throwable() = default` | Destructor virtual por defecto. |
