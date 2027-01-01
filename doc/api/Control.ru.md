# Справочник API — Control

[Español](Control.md) · [English](Control.en.md) · [Português](Control.pt.md) · **Русский** · [Deutsch](Control.de.md) · [日本語](Control.ja.md)

Локальный канал управления редактором для внешних инструментов, таких как CLI. Принимает аутентифицированные токеном JSON-запросы через UDP-сокет на loopback, интерпретирует их согласно версионированному протоколу и выполняет в главном потоке над оркестратором состояний и вводом скриптов (Play, отладка, пауза, покадровый шаг, клавиши, мышь, консоль, статистика и снимки экрана).

Каждый файл `FunshiEngineGL/src/` приводится со своими классами, структурами, объединениями и перечислениями; под каждым типом — таблица со всеми его функциями-членами. Функции, не принадлежащие типу (свободные, уровня пространства имён или внутренние для файла), перечислены в конце каждого файла.

## [`Control/AccionesControlEditor.h`](../../FunshiEngineGL/src/Control/AccionesControlEditor.h)

### `class ControlEditor::AccionesControlEditor`

Исполнитель команд канала управления редактором: состояние, Play, отладка, пауза, возобновление, остановка, перезапуск, продвижение на N кадров, внедрение нажатий клавиш и мыши в `InputScripts` сцены, чтение консоли диагностики и статистики. Использует `OrquestadorEstadoGUI` с теми же переходами, что и сочетания клавиш редактора, и работает в главном потоке; используется `PuenteControlEditor`.

| Функция | Описание |
|---|---|
| `explicit AccionesControlEditor(Destinos destinos)` | Сохраняет полученные зависимости и регистрирует текущее время как начало сессии, используемое для фильтрации консоли. |
| `Resultado ejecutar(const Pedido & pedido,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Направляет команду запроса соответствующему действию и заполняет `resultado` или, в случае ошибки, `codigo` и `mensaje`. Возвращает `Error` с `unavailable`, если нет оркестратора, `busy`, если выполняется шаг (кроме `console`), `unknown_command`, если команда не существует, и `Diferido` для `step`. |
| `void alComenzarCuadro()` | В начале кадра, следующего за кадром, в котором выполнялась симуляция, отпускает активную клавишу кратковременного нажатия или нажимает следующую из очереди и отпускает клавиши и кнопки мыши, ожидающие отпускания и не удерживаемые. |
| `bool alTerminarCuadro(bool & ok,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Увеличивает счётчик кадров, обновляет метки времени начала симуляции и отбрасывает внедрённый ввод, если симуляция не выполняется. Если выполняется продвижение, вычитает один кадр, когда симуляция была выполнена, а по завершении продвижения или остановке симуляции снова ставит на паузу, если это требовалось, заполняет ответ и возвращает `true`; в противном случае возвращает `false`. |
| `bool avanceEnCurso() const` | Указывает, остались ли кадры для продвижения по команде `step`. |
| `std::uint64_t cuadro() const` | Возвращает количество кадров, прошедших с момента создания. |
| `std::string estado() const` | Возвращает состояние редактора в виде текста: `"menu"` без оркестратора или при видимом меню, `"playing"` в игровом режиме, `"debugging"` при отладке и `"editing"` в остальных случаях. |
| `nlohmann::json resumenEstado() const` | Возвращает JSON-объект с состоянием, признаком паузы симуляции, проектом, сценой, номером кадра, признаком выполняющегося шага и именами удерживаемых клавиш. |
| `bool enSimulacion() const` | Указывает, существует ли оркестратор и выполняется ли симуляция. |
| `std::string ahora() const` | Возвращает текущее время UTC в формате ISO 8601 с миллисекундами (`AAAA-MM-DDTHH:MM:SS.mmmZ`) или значение, возвращаемое `Destinos::ahoraUtc`, если она определена. Возвращает пустую строку, если преобразование в UTC не удалось. |
| `bool pausada() const` | Сообщает, существует ли оркестратор и поставлена ли симуляция на паузу. |
| `InputScripts * input() const` | Возвращает `InputScripts` текущей сцены или `nullptr`, если функции доступа нет или у сцены его нет. |
| `void olvidarInput()` | Полностью очищает состояние внедрённого ввода: удерживаемые клавиши, клавиши и кнопки, ожидающие отпускания, очередь кратких нажатий и активную краткую клавишу. |
| `Resultado iniciar(bool juego,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Запускает режим «Игра» (`juego` истинно) или «Отладка» через оркестратор, если симуляция не выполняется, отбрасывая внедрённый ввод. Возвращает `Error` с `not_in_editor`, если меню видимо; в противном случае — сводку состояния с `changed`. |
| `Resultado fijarPausa(bool pausar,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Приостанавливает или возобновляет симуляцию согласно `pausar`, переключая паузу оркестратора, только если текущее состояние отличается. Возвращает `Error` с `not_simulating`, если симуляции нет; иначе — сводку состояния с `changed`. |
| `Resultado detener(nlohmann::json & resultado)` | Останавливает симуляцию, если она выполняется, отбрасывает внедрённый ввод и возвращает сводку состояния с `changed`. |
| `Resultado reiniciar(nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Перезапускает текущую симуляцию через оркестратор и отбрасывает внедрённый ввод. Возвращает `Error` с `not_simulating`, если симуляции нет. |
| `Resultado avanzar(const nlohmann::json & args,std::string & codigo,std::string & mensaje)` | Планирует продвижение на `frames` кадров (по умолчанию 1, максимум 10000); если симуляция была на паузе, возобновляет её и помечает, что по завершении её нужно снова поставить на паузу. Возвращает `Diferido` или `Error` с `not_simulating` или `invalid_args`. |
| `Resultado teclas(const nlohmann::json & args,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Внедряет клавиши в `InputScripts` сцены: отпускает все (`releaseAll`), отпускает клавиши из `release`, нажимает и удерживает клавиши из `hold` и ставит в очередь клавиши из `tap` для нажатия и отпускания в последовательных кадрах. Проверяет все имена перед применением изменений и возвращает сводку состояния с `queuedTaps` или `Error` (`not_simulating`, `unavailable`, `invalid_args`, `invalid_key`). |
| `Resultado mouse(const nlohmann::json & args,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Внедряет движение и кнопки мыши в `InputScripts`: абсолютную позицию (`x`, `y`) или центр виджета Canvas (`widget`), относительное смещение (`dx`, `dy`) и кнопку с действием `press`, `release`, `click` или `hover`. Щелчки отпускаются в следующем кадре; возвращает сводку состояния или `Error` (`not_simulating`, `unavailable`, `invalid_args`, `widget_not_found`). |
| `Resultado consola(const nlohmann::json & args,nlohmann::json & resultado,std::string & codigo,std::string & mensaje)` | Возвращает до `limit` строк (50 по умолчанию, максимум 500) журнала диагностики в хронологическом порядке, отфильтрованных по моменту начала (`since`: `play`, `session` или `all`), модулю (`Script` по умолчанию, пусто для всех) и содержащемуся тексту. Возвращает `Error` с `invalid_args`, если `limit` или `since` недопустимы. |

### `struct ControlEditor::AccionesControlEditor::Destinos`

Набор зависимостей, получаемых `AccionesControlEditor`: указатель на оркестратор состояний и функции для получения ввода скриптов, текущих проекта и сцены, последних диагностических событий, времени UTC, перемещения курсора окна, отправки нажатий кнопок мыши в окно и определения центра виджета Canvas по имени.

### `enum ControlEditor::AccionesControlEditor::Resultado`

Результат выполнения запроса: `Listo` (немедленный ответ), `Error` (с кодом и сообщением) или `Diferido` (ответ приходит по завершении продвижения кадров).

## [`Control/AccionesControlEditor.cpp`](../../FunshiEngineGL/src/Control/AccionesControlEditor.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::string enMayusculas(std::string texto)` | Возвращает копию `texto` со всеми символами, преобразованными в верхний регистр. |
| `std::string nombreNivel(NivelDiagnostico nivel)` | Возвращает английское имя уровня диагностики (`"debug"`, `"info"`, `"warning"`, `"error"` или `"critical"`) или `"info"`, если значение не распознано. |
| `bool leerNombres(const nlohmann::json & args,const char * campo,std::vector<std::string> & salida)` | Заполняет `salida` именами клавиш из аргумента `campo` в `args`, который может быть текстом или массивом текстов. Возвращает `true`, если поле отсутствует или равно null, и `false`, если какой-либо элемент не является текстом. |
| `int botonDe(const nlohmann::json & valor)` | Преобразует JSON-значение в индекс кнопки мыши: целое число от 0 до 7 или имя (`left`/`izquierdo` = 0, `right`/`derecho` = 1, `middle`/`medio` = 2, без учёта регистра). Возвращает -1, если значение недопустимо. |

## [`Control/EstadisticasControl.h`](../../FunshiEngineGL/src/Control/EstadisticasControl.h)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `nlohmann::json cuadroJson(const Rendering::EstadisticasCuadro & c)` | Преобразует статистику кадра в объект JSON с ключами на английском: вызовы отрисовки, треугольники, отрисованные объекты, отбрасывания по причинам, экземпляры, статические пакеты, импостеры, кластеры, проходы теней, времена в миллисекундах и счётчики физики. |
| `nlohmann::json estadisticasJson(const Rendering::Estadisticas & e)` | Формирует результат команды `stats`: графические возможности (версия GL, GLES, compute, draw indirect, multi-draw, асинхронное чтение), последний кадр, среднее, количество усреднённых кадров и общее число кадров. |

## [`Control/ProtocoloControl.h`](../../FunshiEngineGL/src/Control/ProtocoloControl.h)

### `struct ControlEditor::Pedido`

Уже разобранный запрос управления: идентификатор, имя команды и JSON-объект аргументов.

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool interpretarPedido(const std::string & texto,const std::string & tokenEsperado,Pedido & pedido,std::string & codigo,std::string & mensaje)` | Разбирает полученный текст как JSON-запрос и заполняет `pedido`. Возвращает `false` с кодом `invalid_request` (превышен размер, отсутствует `cmd` или `args` не объект), `invalid_json`, `unauthorized` (токен отсутствует или не совпадает) или `unsupported_version`; `id` заполняется даже при ошибке. |
| `std::string respuestaOk(const std::string & id,const nlohmann::json & resultado)` | Сериализует успешный ответ с `version`, `id`, истинным `ok` и `result` (пустым объектом, если `resultado` равен нулю). |
| `std::string respuestaError(const std::string & id,const std::string & codigo,const std::string & mensaje)` | Сериализует ответ с ошибкой с `version`, `id`, ложным `ok` и объектом `error` с `code` и `message`. |
| `std::string generarToken()` | Генерирует случайный 128-битный токен с помощью `std::random_device` и возвращает его как 32 шестнадцатеричных символа. |
| `bool tokensIguales(const std::string & a,const std::string & b)` | Сравнивает два токена за время, не зависящее от содержимого, проходя по всем байтам; возвращает `false`, если длины различаются. |

## [`Control/ProtocoloControl.cpp`](../../FunshiEngineGL/src/Control/ProtocoloControl.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::string idDe(const nlohmann::json & j)` | Возвращает поле `id` JSON-запроса как текст, преобразуя целые числа в строку; возвращает пустую строку, если это не объект или поле отсутствует либо имеет другой тип. |
| `nlohmann::json base(const std::string & id)` | Создаёт базовый JSON-объект ответа с `version`, равным `kVersionProtocolo`, и заданным `id`. |

## [`Control/PuenteControlEditor.h`](../../FunshiEngineGL/src/Control/PuenteControlEditor.h)

### `class ControlEditor::PuenteControlEditor`

Мост канала управления: открывает UDP-сокет на 127.0.0.1 с портом, назначенным системой, и случайным токеном, публикует оба значения в файле реестра и в каждом кадре обрабатывает полученные запросы, делегируя их `AccionesControlEditor`. Кроме того, обрабатывает команду `screenshot`, которая сохраняет окно в PNG в конце кадра; работает в главном потоке.

| Функция | Описание |
|---|---|
| `explicit PuenteControlEditor(AccionesControlEditor & acciones)` | Сохраняет ссылку на действия и резервирует buffer приёма ёмкостью для сообщения максимального размера. |
| `~PuenteControlEditor()` | Закрывает канал через `cerrar`. |
| `PuenteControlEditor(const PuenteControlEditor &) = delete` | Копирующий конструктор удалён: `PuenteControlEditor` не копируется. |
| `PuenteControlEditor & operator =(const PuenteControlEditor &) = delete` | Удалённый оператор копирующего присваивания: `PuenteControlEditor` нельзя копировать. |
| `bool abrir(const std::string & archivoRegistro,const std::string & versionMotor,std::string & error)` | Закрывает любой предыдущий канал, открывает сокет на loopback, генерирует токен и публикует в `archivoRegistro` JSON с инструментом, протоколом, хостом, портом, токеном, PID и `versionMotor`. Возвращает `false` с причиной в `error`, если путь пуст или произошла ошибка сокета или записи. |
| `void cerrar()` | Отвечает `editor_closing` на ожидающие захваты и шаг, удаляет файл журнала, если он всё ещё принадлежит этому процессу, закрывает сокет и очищает токен. Ничего не делает, если уже закрыт. |
| `bool abierto() const` | Указывает, открыт ли сокет канала. |
| `std::uint16_t puerto() const` | Возвращает локальный UDP-порт, назначенный сокету. |
| `const std::string & token() const` | Возвращает токен аутентификации канала. |
| `const std::string & archivoRegistro() const` | Возвращает путь к опубликованному файлу реестра. |
| `void alComenzarCuadro()` | Уведомляет действия о начале кадра и, если сокет открыт, без блокировки читает до 64 датаграмм и обрабатывает каждую. |
| `void alTerminarCuadro(const LectorVentana & leerVentana)` | Читает окно через `leerVentana` и сохраняет ожидающие снимки в PNG, отвечая на каждый запрос результатом или `capture_failed`. Затем уведомляет действия о конце кадра и, если выполнявшееся продвижение завершилось, отправляет его ответ. |
| `static bool guardarPng(const std::string & ruta,int ancho,int alto,const std::vector<unsigned char> & rgba,std::string & error)` | Кодирует пиксели RGBA8 (строка 0 внизу) в вертикально перевёрнутый PNG с помощью miniz, создаёт целевую папку и записывает файл в `ruta`. Возвращает `false` с причиной в `error`, если изображение пусто либо не удались кодирование или запись. |
| `void atender(const std::string & texto,const FunshiRed::DireccionUdp & origen)` | Разбирает датаграмму и обрабатывает её: молча игнорирует неавторизованные запросы, отвечает ошибкой на недопустимые, ставит в очередь `screenshot` с абсолютным путём и делегирует остальное `AccionesControlEditor`, сохраняя адресата, если ответ отложенный. |
| `void enviar(const FunshiRed::DireccionUdp & destino,const std::string & texto) const` | Отправляет `texto` получателю, если сокет открыт; если текст превышает максимальный размер сообщения, отправляет вместо него ошибку `response_too_large`. |
| `void borrarRegistro()` | Удаляет файл реестра, только если его токен совпадает с токеном этого процесса, и забывает путь. |

### `struct ControlEditor::PuenteControlEditor::Destino`

UDP-адрес и `id` запроса, по которым отправляется отложенный ответ.

### `struct ControlEditor::PuenteControlEditor::Captura`

Ожидающий запрос снимка экрана: адресат ответа и абсолютный путь к PNG.

## [`Control/PuenteControlEditor.cpp`](../../FunshiEngineGL/src/Control/PuenteControlEditor.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `long idProceso()` | Возвращает идентификатор текущего процесса (`_getpid` в Windows, `getpid` в остальных системах). |
| `bool escribirRegistro(const std::string & archivo,const nlohmann::json & j,std::string & error)` | Атомарно записывает `j` в `archivo`: создаёт папку, пишет временный файл `.tmp` с правами на чтение и запись только для владельца и переименовывает его поверх целевого. Возвращает `false` с причиной в `error`, если какой-либо шаг не удался. |
