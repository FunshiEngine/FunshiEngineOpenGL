# Справочник API — ControlVersiones

[Español](ControlVersiones.md) · [English](ControlVersiones.en.md) · [Português](ControlVersiones.pt.md) · **Русский** · [Deutsch](ControlVersiones.de.md) · [日本語](ControlVersiones.ja.md)

Интеграция редактора с системой контроля версий проекта через системный `git` и CLI GitHub `gh`. `GitProyecto` выполняет операции синхронно и без интерактивного взаимодействия через терминал, а `ServicioGit` выполняет их в рабочем потоке и предоставляет редактору копии состояния репозитория, удалённого репозитория и истории.

Каждый файл `FunshiEngineGL/src/` приводится со своими классами, структурами, объединениями и перечислениями; под каждым типом — таблица со всеми его функциями-членами. Функции, не принадлежащие типу (свободные, уровня пространства имён или внутренние для файла), перечислены в конце каждого файла.

## [`ControlVersiones/GitProyecto.h`](../../FunshiEngineGL/src/ControlVersiones/GitProyecto.h)

### `struct ControlVersiones::EstadoGit`

Состояние репозитория папки проекта, полученное из `git status`: является ли она репозиторием, отсутствуют ли сохранённые версии, локальная ветка и отслеживаемая удалённая ветка, на сколько версий она опережает удалённую и отстаёт от неё, а также список изменённых, новых или удалённых несохранённых файлов.

| Функция | Описание |
|---|---|
| `int cambios() const` | Возвращает количество файлов с несохранёнными изменениями в git (размер `archivos`). |

### `enum ControlVersiones::TipoUrl`

Классификация URL удалённого репозитория: `Invalida`, `Https` (http или https без учётных данных), `Ssh` (`ssh://` или краткая форма `usuario@anfitrion:ruta`) и `ConCredenciales` (http/https со встроенными именем пользователя и паролем).

### `struct ControlVersiones::EntradaHistorial`

Запись истории git: сокращённый хеш, имя автора, дата в формате ISO 8601 и сообщение (тема).

### `struct ControlVersiones::ResultadoGit`

Результат выполнения команды `git` или `gh`: код возврата (-1, если команда не была выполнена) и объединённый вывод процесса.

| Функция | Описание |
|---|---|
| `bool ok() const` | Возвращает `true`, если код выхода равен 0. |

### `class ControlVersiones::GitProyecto`

Синхронно выполняет операции контроля версий над папкой проекта с помощью системных исполняемых файлов `git` и `gh`, не запрашивая учётные данные через терминал. Позволяет получать состояние, автора и историю, инициализировать репозиторий, сохранять версии, настраивать удалённый репозиторий `origin`, отправлять изменения, получать их с быстрой перемоткой (fast-forward) и создавать репозиторий на GitHub.

| Функция | Описание |
|---|---|
| `explicit GitProyecto(std::string carpeta,std::string git="git",std::string gh="gh")` | Создаёт объект для указанной папки проекта и используемых исполняемых файлов `git` и `gh` (по умолчанию `git` и `gh` из `PATH`). |
| `bool gitDisponible() const` | Выполняет `git --version` и возвращает `true`, если команда завершается с кодом 0. |
| `bool ghDisponible() const` | Выполняет `gh auth status` и возвращает `true`, если `gh` установлен и в нём открыт сеанс. |
| `const std::string & carpeta() const` | Возвращает папку проекта, с которой работает. |
| `ResultadoGit git(const std::vector<std::string> & args) const` | Выполняет `git -C <carpeta>` с заданными аргументами и возвращает код и вывод. Блокирует выполнение до завершения процесса. |
| `EstadoGit estado() const` | Выполняет `git status --porcelain=v1 -b` и возвращает интерпретированный `EstadoGit`; если команда не удалась, возвращает пустое состояние (не репозиторий). |
| `std::string raizRepositorio() const` | Возвращает корень репозитория, содержащего папку, согласно `git rev-parse --show-toplevel`, или пустую строку, если папка не находится внутри репозитория. |
| `bool tieneAutor() const` | Возвращает `true`, если `user.name` и `user.email` настроены и не пусты для репозитория. |
| `ResultadoGit fijarAutor(const std::string & nombre,const std::string & correo) const` | Настраивает в репозитории `user.name`, а затем `user.email`. Возвращает результат первой команды, завершившейся ошибкой, или результат последней. |
| `ResultadoGit iniciar(const std::string & mensaje) const` | Инициализирует репозиторий, если его нет, задаёт `main` начальной веткой, создаёт `.gitignore` и `.gitattributes`, если их нет, и сохраняет первую версию с `mensaje`. Возвращает код 2, если папка находится внутри другого репозитория, и 3, если не удаётся записать файлы. |
| `ResultadoGit guardarVersion(const std::string & mensaje) const` | Добавляет все изменения в индекс и, если есть изменённые файлы, создаёт версию с `mensaje` (или сообщением по умолчанию, если оно пусто). Без изменений возвращает код 0 с пустым выводом. |
| `ResultadoGit conectarRemoto(const std::string & url) const` | Настраивает `origin` с `url`, заменяя его, если он уже существует. Возвращает код 2 с сообщением, если URL недопустим или содержит учётные данные. |
| `ResultadoGit subir() const` | Выполняет `git push -u origin <rama>` для текущей ветки. Возвращает код 2, если ветки нет или HEAD отсоединён. |
| `ResultadoGit traer() const` | Выполняет `git pull --ff-only`: интегрирует изменения только перемоткой вперёд и завершается с ошибкой, если ветки разошлись. |
| `std::vector<EntradaHistorial> historial(int cantidad) const` | Возвращает последние `cantidad` записей истории (20, если `cantidad` не положительно) или пустой список, если `git log` завершается ошибкой. |
| `ResultadoGit crearEnGitHub(const std::string & nombre,bool privado) const` | Выполняет `gh repo create`, чтобы создать на GitHub приватный или публичный репозиторий `nombre`, используя папку как источник, регистрируя его как `origin` и отправляя содержимое. |
| `ResultadoGit correr(const std::string & programa,const std::vector<std::string> & args) const` | Выполняет `programa` с `args` в папке проекта через `Proceso::ejecutar` с `GIT_TERMINAL_PROMPT=0` и `GH_PROMPT_DISABLED=1`, сбрасывает вывод во временный файл, читает его и удаляет. Возвращает код завершения и вывод. Блокирует выполнение до завершения. |

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `EstadoGit parsearEstado(const std::string & salida)` | Строит `EstadoGit` из вывода `git status --porcelain=v1 -b`: разбирает заголовок ветки и добавляет каждый путь с допустимыми кодами состояния, используя место назначения при переименованиях и пропуская игнорируемые файлы. Строки другого формата отбрасываются. |
| `TipoUrl clasificarUrl(const std::string & url)` | Классифицирует `url` как `TipoUrl`. Возвращает `Invalida`, если URL пуст, содержит пробелы или в нём отсутствует хост или путь, и `ConCredenciales`, если URL http/https содержит `@` в хосте. |
| `std::vector<EntradaHistorial> parsearHistorial(const std::string & salida)` | Преобразует вывод `git log --format=%h%x1f%an%x1f%aI%x1f%s` в список `EntradaHistorial`, разделяя поля символом 0x1F и отбрасывая строки, у которых не ровно четыре поля. |
| `const char * contenidoGitignore()` | Возвращает начальное содержимое файла `.gitignore` проекта, которое исключает диагностику, корзину, `imgui.ini`, историю отмены и изображения из `Memory/`, а также файлы `*.tmp`. |
| `const char * contenidoGitattributes()` | Возвращает начальное содержимое файла `.gitattributes` проекта, которое помечает как двоичные базы данных сцен, изображения, аудио, модели и шрифты и задаёт окончание строк LF для файлов `.fnep`. |

## [`ControlVersiones/GitProyecto.cpp`](../../FunshiEngineGL/src/ControlVersiones/GitProyecto.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::string sinFinDeLinea(std::string s)` | Возвращает полученную строку без завершающих переводов строки, возвратов каретки и пробелов. |
| `bool empiezaCon(const std::string & s,const char * prefijo)` | Возвращает `true`, если `s` начинается с указанного префикса. |
| `int numeroTras(const std::string & s,const char * clave)` | Ищет `clave` в `s` и возвращает десятичное целое, образованное следующими за ним цифрами; возвращает 0, если ключ не найден или за ним нет цифр. |
| `void leerCabecera(const std::string & linea,EstadoGit & e)` | Разбирает строку заголовка `## ...` из `git status --porcelain=v1 -b` и заполняет в `e` локальную ветку, отслеживаемую удалённую ветку, количество версий впереди и позади, признак репозитория без версий и случай отсоединённого HEAD (ветка `HEAD`). |
| `std::string archivoTemporal()` | Генерирует уникальный путь во временном каталоге системы (или в текущем каталоге, если его не удаётся получить) для сброса вывода процесса, используя статический атомарный счётчик. |
| `std::string leerArchivo(const std::string & ruta)` | Считывает файл из `ruta` в двоичном режиме и возвращает всё его содержимое; возвращает пустую строку, если его не удаётся открыть. |
| `bool escribirSiFalta(const fs::path & ruta,const char * contenido)` | Создаёт файл `ruta` с `contenido`, только если он ещё не существует. Возвращает `true`, если файл уже существовал или был успешно записан, и `false`, если запись не удалась. |

## [`ControlVersiones/ServicioGit.h`](../../FunshiEngineGL/src/ControlVersiones/ServicioGit.h)

### `struct ControlVersiones::InfoGit`

Снимок репозитория, используемый редактором: доступность `git` и `gh`, наличие настроенного автора, URL `origin`, `EstadoGit` и последние записи истории.

### `class ControlVersiones::ServicioGit`

Выполняет операции `GitProyecto` в рабочем потоке по одной за раз и оставляет потоку редактора защищённые mutex копии последнего `InfoGit` и последнего `ResultadoGit`. Счётчик завершённых операций позволяет обнаруживать новые результаты.

| Функция | Описание |
|---|---|
| `ServicioGit() = default` | Конструктор по умолчанию: без папки, без потока и без выполняющейся операции. |
| `~ServicioGit()` | Ожидает завершения текущего рабочего потока перед уничтожением сервиса. |
| `ServicioGit(const ServicioGit &) = delete` | Копирующий конструктор удалён: `ServicioGit` не копируется. |
| `ServicioGit & operator =(const ServicioGit &) = delete` | Удалённый оператор копирующего присваивания: `ServicioGit` нельзя копировать. |
| `void fijarCarpeta(const std::string & carpeta)` | Ожидает завершения текущей операции, меняет папку проекта и сбрасывает под mutex информацию и последний результат. |
| `const std::string & carpeta() const` | Возвращает настроенную папку проекта. |
| `bool ocupado() const` | Возвращает `true`, пока в рабочем потоке выполняется операция. |
| `bool pedir(std::function<ResultadoGit (const GitProyecto &)> operacion)` | Запускает поток, который выполняет `operacion` над `GitProyecto` папки (если она не нулевая), перечитывает `InfoGit` и публикует оба под mutex, увеличивая счётчик завершённых. Возвращает `false`, ничего не делая, если папки нет или операция уже выполняется. |
| `bool refrescar()` | Запрашивает пустую операцию, которая только перечитывает информацию о репозитории. Возвращает `false`, если папки нет или сервис занят. |
| `InfoGit info() const` | Возвращает копию последнего прочитанного `InfoGit`, захватывая mutex. |
| `ResultadoGit ultimoResultado() const` | Возвращает копию результата последней операции (код -1 и пустой вывод, если операций не было), захватывая mutex. |
| `unsigned terminadas() const` | Возвращает количество завершённых операций; его изменение указывает на появление новой информации. |
| `void esperar()` | Выполняет `join` рабочего потока, если он joinable, блокируя выполнение до его завершения. |
| `static InfoGit leerInfo(const GitProyecto & git)` | Формирует `InfoGit`, запрашивая доступность `git` и `gh`, состояние, автора, URL `origin` и последние 20 записей истории; прекращает работу раньше, если `git` недоступен или папка не является репозиторием, и пропускает историю, если версий нет. |
