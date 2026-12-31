# Справочник API — Localizacion

[Español](Localizacion.md) · [English](Localizacion.en.md) · [Português](Localizacion.pt.md) · **Русский** · [Deutsch](Localizacion.de.md) · [日本語](Localizacion.ja.md)

Система многоязычных текстов движка. Все тексты определяются в `Textos.inc` как позиционные блоки для каждого языка, которые разворачиваются макросами в единую таблицу; предоставляет запрос текстов по языку, действующий язык редактора, метки ImGui с ID, не зависящим от языка, и форматирование в стиле `printf`.

Каждый файл `FunshiEngineGL/src/` приводится со своими классами, структурами, объединениями и перечислениями; под каждым типом — таблица со всеми его функциями-членами. Функции, не принадлежащие типу (свободные, уровня пространства имён или внутренние для файла), перечислены в конце каждого файла.

## [`Localizacion/Localizacion.h`](../../FunshiEngineGL/src/Localizacion/Localizacion.h)

### `enum Localizacion::Texto`

Перечисление, сгенерированное из блока 0 `Textos.inc`, с одним значением для каждого текста движка; его числовое значение — позиция текста внутри каждого языкового блока.

### `struct Localizacion::Idioma`

Описание доступного языка: номер блока в `Textos.inc`, код, сохраняемый в конфигурации (например, `es`), и отображаемое имя в селекторе.

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::size_t cantidadIdiomas()` | Возвращает количество языков, определённых в `Textos.inc`. |
| `const Idioma & idioma(std::size_t numero)` | Возвращает описание языка с этим номером; номер вне диапазона возвращает язык 0. |
| `std::size_t numeroIdioma(const std::string & codigo)` | Возвращает номер языка, код которого точно совпадает с `codigo`, или 0, если язык неизвестен. |
| `std::string normalizarIdioma(const std::string & valor)` | Возвращает допустимый код языка по коду или имени без учёта регистра; также принимает псевдонимы `espanol`, `spanish`, `castellano` и `ingles`. Неизвестное или пустое значение возвращает базовый язык `es`. |
| `std::string nombreIdioma(const std::string & codigo)` | Возвращает отображаемое имя языка с этим кодом или сам код, если язык неизвестен. |
| `const char * texto(std::size_t numeroIdioma,Texto texto)` | Возвращает текст из позиции таблицы `numeroIdioma * N + texto`; если язык не существует или текст для него пуст, возвращает текст языка 0, а если значение `Texto` вне диапазона, возвращает пустую строку. Никогда не возвращает `nullptr`. |
| `const char * texto(const std::string & codigoIdioma,Texto texto)` | Возвращает текст на языке, идентифицированном его кодом, разрешая номер через `numeroIdioma`. |
| `std::size_t textosSinTraducir(std::size_t numeroIdioma)` | Подсчитывает тексты, которые указанный язык оставляет пустыми и которые поэтому отображаются на языке 0. Возвращает 0 для языка 0 или номера вне диапазона. |
| `const char * nombre(Texto texto)` | Возвращает символьное имя текста в `Textos.inc` (например, `IniciarEstudio`), используемое как стабильный ID ImGui и в диагностике; пустую строку, если индекс вне диапазона. |
| `void fijarIdiomaActual(const std::string & codigo)` | Нормализует полученный код или имя и атомарно сохраняет его как текущий язык редактора. |
| `std::size_t idiomaActual()` | Возвращает номер текущего языка редактора, считанный атомарно. |
| `const char * tr(Texto texto)` | Возвращает текст на действующем языке редактора. |
| `std::string etiqueta(Texto texto,const char * sufijo="")` | Формирует метку виджета ImGui с текстом на текущем языке и независимым от языка ID, `<texto>###<Nombre><sufijo>`; если `sufijo` начинается с `###`, он используется как ID без изменений. |
| `std::string formato(Texto texto,...)` | Форматирует с помощью `vsnprintf` переменные аргументы, используя в качестве шаблона текст на текущем языке, и возвращает полученную строку (пустую, если форматирование не даёт символов). |

## [`Localizacion/Localizacion.cpp`](../../FunshiEngineGL/src/Localizacion/Localizacion.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `static_assert (,"Textos.inc: los IDIOMA deben numerarse 0, 1, 2... en orden") idiomasEnOrden()` | Функция `constexpr`, проверяющая, что языки, определённые в `Textos.inc`, пронумерованы по порядку 0, 1, 2...; используется в `static_assert`. |
| `static_assert (,"Textos.inc: un bloque tiene los textos en otro orden que el bloque 0") bloquesAlineados()` | Функция `constexpr`, проверяющая, что каждый языковой блок содержит те же тексты в тех же позициях, что и блок 0; используется в `static_assert`. |
| `std::string minusculas(std::string s)` | Возвращает копию строки, приведённую к нижнему регистру через `std::tolower`. |
