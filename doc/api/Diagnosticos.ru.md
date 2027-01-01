# Справочник API — Diagnosticos

[Español](Diagnosticos.md) · [English](Diagnosticos.en.md) · [Português](Diagnosticos.pt.md) · **Русский** · [Deutsch](Diagnosticos.de.md) · [日本語](Diagnosticos.ja.md)

Структурированный журнал диагностики движка. Сохраняет события с уровнем, модулем, сообщением, типом исключения и трассировкой в памяти и в файлах JSON Lines для каждого проекта или глобальных и предоставляет вспомогательные функции для регистрации исключений и сбоев без распространения ошибок.

Каждый файл `FunshiEngineGL/src/` приводится со своими классами, структурами, объединениями и перечислениями; под каждым типом — таблица со всеми его функциями-членами. Функции, не принадлежащие типу (свободные, уровня пространства имён или внутренние для файла), перечислены в конце каждого файла.

## [`Diagnosticos/EscritorDiagnosticos.h`](../../FunshiEngineGL/src/Diagnosticos/EscritorDiagnosticos.h)

### `class EscritorDiagnosticos`

Записывает JSON-строки журнала диагностики в его файл. Каждая запись доходит до операционной системы до возврата и сообщает, удалось ли записать. В постоянном режиме (только POSIX, `kPersistenteDisponible`) держит файл открытым между записями с `O_APPEND` и открывает его заново, когда меняется путь или путь перестаёт указывать на тот же файл (то же устройство и inode); в Windows открывает, пишет и закрывает при каждой записи, поэтому файл не остаётся открытым и папку проекта можно удалить или переименовать.

| Функция | Описание |
|---|---|
| `explicit EscritorDiagnosticos(bool persistente=kPersistenteDisponible)` | Создаёт писателя; постоянный режим включается, только если он запрошен и поддерживается платформой. |
| `~EscritorDiagnosticos()` | Деструктор: закрывает файл, если он остался открытым. |
| `EscritorDiagnosticos(const EscritorDiagnosticos &) = delete` | Удалённый конструктор копирования: `EscritorDiagnosticos` нельзя копировать. |
| `EscritorDiagnosticos & operator =(const EscritorDiagnosticos &) = delete` | Удалённый оператор присваивания копированием: `EscritorDiagnosticos` нельзя копировать. |
| `bool agregar(const std::filesystem::path & archivo,const std::string & texto)` | Добавляет `texto` в конец `archivo`, при необходимости создавая его папку. В постоянном режиме повторно использует открытый файл, если путь тот же и по-прежнему указывает на тот же файл; иначе открывает его заново. Возвращает `false`, если не удалось создать папку, открыть файл или записать. |
| `bool reemplazar(const std::filesystem::path & archivo,const std::string & contenido)` | Освобождает открытый файл и оставляет в `archivo` ровно `contenido` (усекает и записывает), при необходимости создавая папку; в постоянном режиме файл остаётся открытым для следующих записей. Возвращает `false` при ошибке. |
| `void cerrar()` | Закрывает открытый файл, если он есть; следующая запись откроет его заново. |
| `bool persistente() const` | Показывает, держит ли писатель файл открытым между записями. |
| `bool abierto() const` | Показывает, открыт ли файл. |
| `std::size_t aperturas() const` | Возвращает, сколько раз открывался файл с момента создания писателя. |
| `bool abrir(const std::filesystem::path & archivo,bool truncar)` | В POSIX создаёт папку `archivo`, открывает его с `O_WRONLY`, `O_CREAT`, `O_APPEND`, `O_CLOEXEC` (и `O_TRUNC`, если `truncar`), сохраняет устройство и inode и учитывает открытие. Возвращает `false` при ошибке. |
| `bool sigueSiendoElMismo() const` | В POSIX возвращает `true`, если открытый путь по-прежнему указывает на тот же файл (то же устройство и inode по `stat`); `false`, если файл удалён, переименован или заменён. |

## [`Diagnosticos/EscritorDiagnosticos.cpp`](../../FunshiEngineGL/src/Diagnosticos/EscritorDiagnosticos.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool crearCarpetaDe(const std::filesystem::path & archivo)` | Создаёт родительскую папку `archivo`, если она задана; возвращает `false`, если создать не удалось. |
| `bool escribirDeUnaVez(const std::filesystem::path & archivo,const std::string & texto,bool truncar)` | Открывает `archivo` через `std::ofstream` (с добавлением или усечением в зависимости от `truncar`), записывает `texto`, сбрасывает буфер и закрывает. Возвращает `false`, если открытие или запись не удались. |
| `bool escribirTodo(int descriptor,const std::string & texto)` | Записывает весь `texto` в дескриптор через `write`, повторяя попытку при `EINTR` и частичных записях. Только в POSIX. |

## [`Diagnosticos/RegistroDiagnosticos.h`](../../FunshiEngineGL/src/Diagnosticos/RegistroDiagnosticos.h)

### `enum NivelDiagnostico`

Уровень серьёзности диагностического события: `Depuracion`, `Informacion`, `Advertencia`, `Error` и `Critico`.

### `struct EventoDiagnostico`

Отдельное диагностическое событие: дата UTC, уровень, модуль-источник, сообщение, проект, тип исключения и трассировка стека. Это единица, которую хранит и сохраняет `RegistroDiagnosticos`.

### `class RegistroDiagnosticos`

Хранилище структурированной диагностики, защищённое mutex, которое хранит в памяти последние события и дописывает их в файл JSON Lines. Каждый проект пишет в собственный файл в своей папке `Memory/Diagnosticos`, а без проекта используется глобальный файл в папке `logs` движка; предоставляет глобальный экземпляр и счётчик ревизий для обнаружения изменений. Строки записываются через `EscritorDiagnosticos` под mutex.

| Функция | Описание |
|---|---|
| `explicit RegistroDiagnosticos(std::filesystem::path archivo,std::size_t maximoEnMemoria=2000)` | Создаёт журнал, связанный с указанным файлом, и загружает в память до `maximoEnMemoria` существующих событий из этого файла (минимум 1). |
| `bool registrar(EventoDiagnostico evento)` | Захватывает mutex, добавляет событие в память и дописывает его в файл. Возвращает `false`, если не удалось создать папку или записать строку. |
| `bool registrarUnaVez(EventoDiagnostico evento,const std::string & clave,std::chrono::milliseconds intervaloMinimo=std::chrono::seconds (3))` | Регистрирует событие, только если в пределах `intervaloMinimo` не было зарегистрировано другое с тем же `clave`; если событие отброшено как повтор, возвращает `true` без записи. В остальных случаях ведёт себя как `registrar`. |
| `std::vector<EventoDiagnostico> ultimos(std::size_t limite=100) const` | Возвращает копию последних `limite` событий в памяти в хронологическом порядке. |
| `std::vector<EventoDiagnostico> todos() const` | Возвращает копию всех событий в памяти. |
| `Resumen resumen() const` | Обходит события в памяти под mutex и возвращает `Resumen` с количеством ошибок и предупреждений и последним событием. |
| `std::filesystem::path archivo() const` | Возвращает путь к используемому файлу JSON Lines. |
| `bool limpiarTodo()` | Очищает события в памяти, увеличивает ревизию и усекает файл на диске. Возвращает `false`, если не удалось создать папку или открыть файл. |
| `bool insertarAntes(std::vector<EventoDiagnostico> eventos)` | Добавляет полученные события перед уже находящимися в памяти, обрезает до настроенного максимума и полностью перезаписывает файл. Возвращает `false`, если запись не удалась. |
| `std::uint64_t revision() const` | Возвращает счётчик ревизий, который увеличивается при каждом изменении событий или файла. |
| `void cambiarArchivo(std::filesystem::path archivo,std::string proyecto=std::string ())` | Загружает события нового файла, освобождает открытый файл и переключается на новый для чтения и записи; сохраняет `proyecto` как значение по умолчанию для событий без проекта, забывает ключи дедупликации и увеличивает ревизию. |
| `void usarProyecto(const std::string & nombre)` | Переключается на файл диагностики проекта `nombre` или на глобальный, если `nombre` пуст. |
| `std::string proyecto() const` | Возвращает имя активного проекта, прочитанное под mutex. |
| `static RegistroDiagnosticos & global()` | Возвращает глобальный экземпляр реестра, создаваемый при первом обращении на основе `archivoPorDefecto()`. |
| `static std::filesystem::path archivoPorDefecto()` | Возвращает путь к глобальному файлу: `logs/FunshiEngineGL_diagnosticos.jsonl` в базовом каталоге движка. |
| `static std::filesystem::path archivoDeProyecto(const std::string & nombre)` | Возвращает путь `Diagnosticos/diagnosticos.jsonl` в папке `Memory` проекта `nombre` или глобальный файл, если имя пустое. |
| `static std::vector<EventoDiagnostico> leerArchivo(const std::filesystem::path & archivo,std::size_t limite=100)` | Считывает файл JSON Lines и возвращает не более последних `limite` событий; игнорирует пустые строки и строки с недопустимым JSON и возвращает пустой вектор, если файл не удаётся открыть. |
| `static std::string nombreNivel(NivelDiagnostico nivel)` | Возвращает текстовое имя уровня, используемое в файле: `debug`, `info`, `warning`, `error` или `critical`. |
| `bool guardarBajoBloqueo(EventoDiagnostico evento)` | Заполняет дату и проект, если они отсутствуют, добавляет событие в память с обрезкой до максимума, увеличивает ревизию и дописывает строку JSON в файл, при необходимости создавая папку. Должен вызываться с захваченным mutex; возвращает `false`, если запись не удалась. |

### `struct RegistroDiagnosticos::Resumen`

Сводка содержимого журнала: количество ошибок (включая критические), количество предупреждений и копия последнего события, где `hayUltimo` указывает, существует ли оно.

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void registrarExcepcionDiagnostica(RegistroDiagnosticos & registro,const std::string & modulo,const std::exception & excepcion,NivelDiagnostico nivel=NivelDiagnostico::Error,const std::string & clave=std::string ())` | Регистрирует исключение в `registro` с сообщением из `what()` и динамическим типом; если это `RuntimeException`, использует его тип и трассировку. Устраняет дубликаты по `clave` или по сообщению и никогда не выбрасывает исключений. |
| `void registrarExcepcionDiagnostica(const std::string & modulo,const std::exception & excepcion,NivelDiagnostico nivel=NivelDiagnostico::Error,const std::string & clave=std::string ())` | То же, что и предыдущая перегрузка, но регистрирует исключение в `RegistroDiagnosticos::global()`. |
| `void registrarFalloDiagnostico(RegistroDiagnosticos & registro,const std::string & modulo,const std::string & codigo,const std::string & mensaje,NivelDiagnostico nivel=NivelDiagnostico::Error)` | Регистрирует в `registro` сбой с кодом (сохраняемым как тип исключения) и сообщением, устраняя дубликаты по модулю, коду и сообщению; никогда не выбрасывает исключений. |
| `void registrarFalloDiagnostico(const std::string & modulo,const std::string & codigo,const std::string & mensaje,NivelDiagnostico nivel=NivelDiagnostico::Error)` | То же, что и предыдущая перегрузка, но регистрирует сбой в `RegistroDiagnosticos::global()`. |

## [`Diagnosticos/RegistroDiagnosticos.cpp`](../../FunshiEngineGL/src/Diagnosticos/RegistroDiagnosticos.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::string fechaUtcAhora()` | Возвращает текущие дату и время UTC в формате ISO 8601 с миллисекундами (`AAAA-MM-DDTHH:MM:SS.mmmZ`); возвращает пустую строку, если не удаётся преобразовать время в UTC. |
| `json serializar(const EventoDiagnostico & evento)` | Преобразует `EventoDiagnostico` в JSON-объект с ключами `timestamp`, `level`, `module`, `message`, `project`, `exception` и `stack`. |
| `std::deque<EventoDiagnostico> aCola(std::vector<EventoDiagnostico> eventos)` | Перемещает события из вектора в `std::deque` в том же порядке и возвращает её. |
| `EventoDiagnostico deserializar(const json & valor)` | Строит `EventoDiagnostico` из объекта JSON с ключами `serializar`; отсутствующие ключи остаются пустыми, а неизвестный уровень интерпретируется как `Informacion`. |
