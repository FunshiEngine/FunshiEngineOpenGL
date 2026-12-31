# Справочник API — ExcepcionesCPP

[Español](ExcepcionesCPP.md) · [English](ExcepcionesCPP.en.md) · [Português](ExcepcionesCPP.pt.md) · **Русский** · [Deutsch](ExcepcionesCPP.de.md) · [日本語](ExcepcionesCPP.ja.md)

Иерархия исключений движка на основе `std::runtime_error`. `RuntimeException` захватывает стек вызовов при создании и хранит имя типа, а производные исключения сигнализируют об ошибках структур данных, таких как пустые списки или деревья, недопустимые позиции и запрещённые операции.

Каждый файл `FunshiEngineGL/src/` приводится со своими классами, структурами, объединениями и перечислениями; под каждым типом — таблица со всеми его функциями-членами. Функции, не принадлежащие типу (свободные, уровня пространства имён или внутренние для файла), перечислены в конце каждого файла.

## [`ExcepcionesCPP/ExcepcionesEstructuras/ArbolesEnlazados/EmptyTreeException.h`](../../FunshiEngineGL/src/ExcepcionesCPP/ExcepcionesEstructuras/ArbolesEnlazados/EmptyTreeException.h)

### `class EmptyTreeException`

Исключение, сигнализирующее об операции над пустым деревом. Наследуется от `RuntimeException` и добавляет к сообщению суффикс " Arbol Vacio", с типом `"EmptyTreeException"`.

| Функция | Описание |
|---|---|
| `EmptyTreeException(string msg)` | Создаёт исключение, конкатенируя `msg` с " Arbol Vacio" и регистрируя тип `"EmptyTreeException"`; базовый класс захватывает стек вызовов. |

## [`ExcepcionesCPP/ExcepcionesEstructuras/InvalidPositionException.h`](../../FunshiEngineGL/src/ExcepcionesCPP/ExcepcionesEstructuras/InvalidPositionException.h)

### `class InvalidPositionException`

Исключение, сигнализирующее об использовании недопустимой позиции в структуре данных. Наследуется от `RuntimeException` и добавляет к сообщению суффикс " Posicion invalida".

| Функция | Описание |
|---|---|
| `InvalidPositionException(string msg)` | Создаёт исключение, конкатенируя `msg` с " Posicion invalida" и регистрируя тип `"InvalidPositionException"`. |

## [`ExcepcionesCPP/ExcepcionesEstructuras/ListasEnlazadas/EmptyListException.h`](../../FunshiEngineGL/src/ExcepcionesCPP/ExcepcionesEstructuras/ListasEnlazadas/EmptyListException.h)

### `class EmptyListException`

Исключение, сигнализирующее об операции над пустым связным списком. Наследуется от `RuntimeException` и добавляет к сообщению суффикс " Lista Vacia".

| Функция | Описание |
|---|---|
| `EmptyListException(string msg)` | Создаёт исключение, конкатенируя `msg` с " Lista Vacia" и регистрируя тип `"EmptyListException"`. |

## [`ExcepcionesCPP/InvalidOperationException.h`](../../FunshiEngineGL/src/ExcepcionesCPP/InvalidOperationException.h)

### `class InvalidOperationException`

Исключение, сигнализирующее об операции, которую невозможно выполнить в текущем состоянии. Наследуется от `RuntimeException` и добавляет к сообщению суффикс " No es posible realizar la Operacion".

| Функция | Описание |
|---|---|
| `InvalidOperationException(string msg)` | Создаёт исключение, конкатенируя `msg` с " No es posible realizar la Operacion" и регистрируя тип `"InvalidOperationException"`. |

## [`ExcepcionesCPP/RuntimeException.h`](../../FunshiEngineGL/src/ExcepcionesCPP/RuntimeException.h)

### `class RuntimeException`

Базовое исключение движка, производное от `std::runtime_error`. При создании захватывает стек вызовов в точке создания и хранит имя типа, которое производные исключения используют для самоидентификации.

| Функция | Описание |
|---|---|
| `std::vector<std::string> generateStackTrace()` | Захватывает до 100 кадров текущего стека и возвращает имя каждого: в Windows использует `CaptureStackBackTrace` и `SymFromAddr`, в Linux — `backtrace` с `dladdr` и деманглингом `abi::__cxa_demangle`; в Android возвращает единственный текст о том, что функция недоступна. |
| `std::string formatStackTrace()` | Закрытый метод, объявленный для форматирования захваченного стека; в исходном коде у него нет определения и ни одна функция его не вызывает. |
| `explicit RuntimeException(const string & msg,const string & tipo="RuntimeException")` | Создаёт исключение с сообщением `msg`, захватывает стек вызовов через `generateStackTrace` и сохраняет `tipo` как имя типа исключения (по умолчанию `"RuntimeException"`). |
| `std::string getStackTrace() const` | Возвращает текст с сообщением `what()`, за которым следуют "Stack Trace:" и строка "\tat <кадр>" для каждого захваченного кадра. |
| `const std::string & getTipoExcepcion() const` | Возвращает ссылку на имя типа исключения, сохранённое при создании. |
| `virtual ~RuntimeException() = default` | Виртуальный деструктор по умолчанию. |

## [`ExcepcionesCPP/Throwable.h`](../../FunshiEngineGL/src/ExcepcionesCPP/Throwable.h)

### `class Throwable`

Простое исключение, производное от `std::runtime_error`, которое хранит сообщение и текст стека. `what()` возвращает сохранённое сообщение, а `getStackTrace()` — текст стека, который остаётся пустым, поскольку класс его не заполняет.

| Функция | Описание |
|---|---|
| `Throwable(const std::string & msg="")` | Создаёт исключение, сохраняя `msg` (по умолчанию пустое) как в базовом `std::runtime_error`, так и в члене `message`; текст стека остаётся пустым. |
| `const char * what() const override` | Возвращает сообщение, хранящееся в `message`, как C-строку. |
| `virtual const char * getStackTrace() const` | Возвращает сохранённый текст стека в виде C-строки; в этом классе он пуст, если производный класс его не задаёт. |
| `virtual ~Throwable() = default` | Виртуальный деструктор по умолчанию. |
