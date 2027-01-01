# Справочник API — Behaviour

[Español](Behaviour.md) · [English](Behaviour.en.md) · [Português](Behaviour.pt.md) · **Русский** · [Deutsch](Behaviour.de.md) · [日本語](Behaviour.ja.md)

Система скриптов движка: определяет интерфейс `IScriptBehaviour` и таблицы C-функций (`ApiScriptGameObject` и `ScriptServices`), которые скрипты на C++, Rust, Java и Kotlin используют для работы с объектами и сервисами без компоновки с движком. `ScriptRuntime` выбирает backend каждого языка, компилирует, загружает и диспетчеризует жизненный цикл поведений; папка также включает шины событий и уведомлений сцены, сохраняемые данные партии, обёртки сети, сцен и партии и манифест предкомпилированных скриптов.

Каждый файл `FunshiEngineGL/src/` приводится со своими классами, структурами, объединениями и перечислениями; под каждым типом — таблица со всеми его функциями-членами. Функции, не принадлежащие типу (свободные, уровня пространства имён или внутренние для файла), перечислены в конце каждого файла.

## Файлы в корне `Behaviour/`

### [`Behaviour/AvisosEscenaScript.h`](../../FunshiEngineGL/src/Behaviour/AvisosEscenaScript.h)

#### `class AvisosEscenaScript`

Реестр слушателей уведомлений о смене сцены для скриптов: `CargarEscena` отправляется, когда новая сцена открыта и её скрипты прошли `onStart`, а `DescargarEscena` — скриптам покидаемой сцены перед их `onStop`. Каждый слушатель принадлежит скрипту, который его зарегистрировал, и используется только из главного потока; существует глобальный экземпляр, доступный через `global()`.

| Функция | Описание |
|---|---|
| `int suscribir(Dueno dueno,Aviso aviso,Oyente oyente,Funcion liberar={})` | Регистрирует слушателя указанного `aviso`, связанного с `dueno`, с необязательной функцией `liberar`, которая вызывается один раз при удалении слушателя. Возвращает id больше 0 или 0, если слушатель пуст (в этом случае немедленно вызывает `liberar`). |
| `bool desuscribir(int id)` | Удаляет подписку с заданным id и освобождает её (вызывает её `liberar` или откладывает это, если слушатель выполняется). Возвращает `false`, если id не существует. |
| `void quitarDe(Dueno dueno)` | Удаляет и освобождает все подписки указанного `dueno`; при `nullptr` удаляет все. |
| `std::size_t oyentes(Dueno dueno=nullptr) const` | Возвращает количество подписок указанного `dueno` или общее количество, если `dueno` равен `nullptr`. |
| `void emitir(const Datos & datos)` | Вызывает на копии списка каждого активного слушателя, подписанного на уведомление `datos`, помечая его владельца как текущего владельца `TareasScript`. Перехватывает исключения слушателей и регистрирует их в `std::cerr`, а по завершении освобождает тех, кто был удалён во время собственного вызова. |
| `static AvisosEscenaScript & global()` | Возвращает единственный в процессе экземпляр `AvisosEscenaScript`, создаваемый при первом вызове. |
| `void soltar(const std::shared_ptr<Suscripcion> & s)` | Помечает подписку как неактивную и, если вызов не выполняется, удаляет слушателя и вызывает его `liberar`; если слушатель выполняется, освобождение откладывается до его завершения. Ничего не делает, если подписка уже была неактивной. |

#### `enum AvisosEscenaScript::Aviso`

Тип уведомления сцены, на которое подписывается слушатель: `CargarEscena` (1) или `DescargarEscena` (2).

#### `struct AvisosEscenaScript::Datos`

Данные, получаемые слушателем сцены: отправленное `aviso`, `escena`, которая была открыта или покидается, и `otra` — предыдущая сцена в `CargarEscena` или следующая в `DescargarEscena`.

#### `struct AvisosEscenaScript::Suscripcion`

Внутреннее состояние подписки: id, владелец, уведомление, слушатель, функция освобождения, индикатор `activa` и счётчик `enUso` выполняющихся вызовов, используемый для отложенного освобождения, пока слушатель выполняется.

### [`Behaviour/ComportamientoCargado.h`](../../FunshiEngineGL/src/Behaviour/ComportamientoCargado.h)

#### `struct ComportamientoCargado`

Поведение скрипта, скомпилированное или загруженное бэкендом: хранит путь к исходнику, язык (`cpp` или `java`), артефакт, непрозрачные указатели `manejador`, `instancia` и `datos`, смысл которых определяет каждый бэкенд, рефлексию его полей, метку времени исходника для горячей перезагрузки и состояние сбоя во время выполнения.

| Функция | Описание |
|---|---|
| `bool valido() const` | Возвращает `true`, если поведение загружено и имеет ненулевой экземпляр. |

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline void inyectarCampos(const ComportamientoCargado & c,const std::vector<ReflejoScripts::ValorCampo> & valores)` | Записывает в экземпляр поведения значения сериализованных полей, сопоставляя каждое отражённое поле со значением с тем же именем; поля без значения получают значение по умолчанию. Ничего не делает, если поведение недопустимо. |
| `inline std::vector<ReflejoScripts::ValorCampo> extraerCampos(const ComportamientoCargado & c)` | Читает из экземпляра текущее значение каждого отражённого поля и возвращает их в порядке отражения; возвращает пустой вектор, если поведение недопустимо. |

### [`Behaviour/DatosPartida.h`](../../FunshiEngineGL/src/Behaviour/DatosPartida.h)

#### `class DatosPartida`

Хранилище игровых данных для скриптов: пары ключ/значение типа число, текст, логическое значение или JSON, которые сохраняются при смене сцен и перезагрузке скриптов, с ограничениями размера, атомарным сохранением и загрузкой в JSON-файл и подписками на изменения по точному ключу или префиксу. Используется из главного потока через экземпляр `global()`.

| Функция | Описание |
|---|---|
| `bool fijarNumero(const std::string & clave,double valor)` | Сохраняет число по ключу и уведомляет слушателей об изменении. Возвращает `false`, если ключ недопустим или достигнуто максимальное количество ключей. |
| `bool fijarTexto(const std::string & clave,const std::string & valor)` | Сохраняет текст по ключу и уведомляет об изменении. Возвращает `false`, если текст превышает `kMaxTexto`, если ключ недопустим или если достигнуто максимальное количество ключей. |
| `bool fijarLogico(const std::string & clave,bool valor)` | Сохраняет логическое значение по ключу и уведомляет об изменении. Возвращает `false`, если ключ недопустим или достигнуто максимальное количество ключей. |
| `bool fijarJson(const std::string & clave,const std::string & valorJson)` | Интерпретирует `valorJson` и сохраняет полученное значение по ключу. Возвращает `false`, если текст превышает `kMaxTexto`, не является корректным JSON, ключ недопустим или достигнуто максимальное количество ключей. |
| `Tipo tipo(const std::string & clave) const` | Возвращает тип значения, сохранённого в ключе, или `Tipo::Ninguno`, если ключ не существует. |
| `bool existe(const std::string & clave) const` | Возвращает `true`, если ключ сохранён. |
| `double numero(const std::string & clave,double porDefecto=0.0) const` | Возвращает число, сохранённое под ключом, или `porDefecto`, если ключа нет или его значение не числовое. |
| `std::string texto(const std::string & clave,const std::string & porDefecto={}) const` | Возвращает текст, сохранённый в ключе, или `porDefecto`, если ключ не существует или его значение не является текстом. |
| `bool logico(const std::string & clave,bool porDefecto=false) const` | Возвращает логическое значение, сохранённое под ключом, или `porDefecto`, если ключа нет или его значение не логическое. |
| `std::string json(const std::string & clave) const` | Возвращает значение ключа, сериализованное в компактный JSON, независимо от его типа, или пустую строку, если ключа нет. |
| `bool borrar(const std::string & clave)` | Удаляет ключ и уведомляет об изменении. Возвращает `false`, если ключа не было. |
| `void limpiar()` | Удаляет все ключи, не уведомляя слушателей. |
| `std::size_t cantidad() const` | Возвращает количество сохранённых ключей. |
| `std::vector<std::string> claves() const` | Возвращает все сохранённые ключи в алфавитном порядке. |
| `std::string serializarJson() const` | Возвращает все данные в виде JSON-объекта с отступами. |
| `std::string serializarJsonPorPrefijo(const std::string & prefijo) const` | Возвращает в виде JSON-объекта с отступами только ключи, начинающиеся с `prefijo`, или все, если префикс пуст. |
| `static bool escribirTextoAtomico(const std::string & ruta,const std::string & texto,std::string * error=nullptr)` | Записывает `texto` в файл `.tmp` рядом с `ruta`, создавая необходимые каталоги, и переименовывает его поверх целевого (предварительно удаляя целевой, если переименование не удалось). Возвращает `false` и заполняет `error`, если путь пуст или запись либо замена не удались. |
| `bool guardar(const std::string & ruta,std::string * error=nullptr) const` | Атомарно записывает все данные как объект JSON в `ruta`. Возвращает `false` и заполняет `error`, если путь пуст или запись не удалась. |
| `bool cargar(const std::string & ruta,std::string * error=nullptr)` | Заменяет все данные данными из JSON-файла `ruta`; эквивалентно `cargar(ruta, false, error)`. При ошибке ничего не изменяет и возвращает `false`. |
| `bool cargar(const std::string & ruta,bool mezclar,std::string * error=nullptr)` | Читает JSON-объект из файла `ruta` и заменяет данные или при `mezclar` объединяет их, сохраняя ключи, отсутствующие в файле; затем уведомляет о каждом изменённом ключе. Возвращает `false`, ничего не изменяя, если файл не существует, превышает `kMaxArchivo`, не является допустимым объектом, содержит недопустимые ключи или превышает `kMaxClaves`. |
| `std::uint64_t suscribirCambio(const void * dueno,const std::string & patron,bool esPrefijo,CallbackCambio cb,std::function<void ()> liberar={})` | Регистрирует callback, связанный с `dueno`, который вызывается при изменении ключа `patron` или, при `esPrefijo`, любого ключа, начинающегося с него; `liberar` вызывается один раз при его удалении. Возвращает id подписки или 0, если callback пуст или шаблон недопустим (в этом случае вызывает `liberar`). |
| `bool desuscribirCambio(std::uint64_t id)` | Деактивирует подписку с этим id и освобождает её или откладывает освобождение, если её callback выполняется. Возвращает `false`, если id равен 0 или не соответствует активной подписке. |
| `void quitarOyentesDe(const void * dueno)` | Деактивирует и освобождает подписки `dueno` (все, если `nullptr`); выполняющиеся освобождаются по завершении своего вызова. |
| `static DatosPartida & global()` | Возвращает единственный в процессе экземпляр `DatosPartida`, создаваемый при первом вызове. |
| `bool fijar(const std::string & clave,nlohmann::json valor)` | Сохраняет значение JSON по ключу и уведомляет об изменении, только если значение отличается от существующего. Возвращает `false`, если ключ пуст или превышает `kMaxClave`, либо если он новый и ключей уже `kMaxClaves`. |
| `void notificarCambio(const std::string & clave)` | Вызывает на копии списка активные callback, шаблон которых совпадает с ключом (точно или по префиксу), перехватывая и регистрируя их исключения. Ограничивает повторный вход 16 уровнями и при возврате на внешний уровень удаляет неактивные подписки. |
| `static bool claveValida(const std::string & clave)` | Возвращает `true`, если ключ не пуст и содержит не более `kMaxClave` символов. |
| `static Tipo tipoDe(const nlohmann::json & valor)` | Возвращает `Tipo`, соответствующий значению JSON: `Numero`, `Texto`, `Logico` или `Json` для любого другого. |

#### `enum DatosPartida::Tipo`

Тип значения, хранящегося по ключу: `Ninguno` (не существует), `Numero`, `Texto`, `Logico` или `Json`.

#### `struct DatosPartida::SuscripcionCambio`

Внутреннее состояние подписки на изменения: id, владелец, шаблон, признак префикса, callback, функция освобождения и индикаторы `activa`, `enUso` и `liberada`, управляющие отложенным освобождением.

| Функция | Описание |
|---|---|
| `void liberarSeguro()` | Однократно освобождает подписку: удаляет callback и вызывает функцию `liberar`, если она есть. |

### [`Behaviour/DatosPartida.cpp`](../../FunshiEngineGL/src/Behaviour/DatosPartida.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void fallo(std::string * error,const std::string & motivo)` | Копирует причину сбоя в `error`, если он не равен null, и записывает её в `std::cerr` с префиксом `[partida]`. |

### [`Behaviour/EscenaScript.h`](../../FunshiEngineGL/src/Behaviour/EscenaScript.h)

#### `class MotorScript::Escenas`

C++-обёртка для скриптов над сервисами сцен `ScriptServices` (требуется версия 18 или выше; некоторые операции требуют 22, 23, 26 или 27). Позволяет запрашивать смену и перезагрузку сцены, переносить или сохранять объекты между сценами, запрашивать текущую сцену и подписываться на уведомления о загрузке и выгрузке; получается из `IScriptBehaviour::escenas()`.

| Функция | Описание |
|---|---|
| `explicit Escenas(const ScriptServices * s)` | Создаёт обёртку над таблицей сервисов; если она null или имеет версию ниже 18, сохраняет `nullptr`, и все операции не имеют эффекта. |
| `bool cargar(const std::string & nombre) const` | Запрашивает переход по окончании кадра к сцене, указанной по имени (без учёта регистра) или id. Возвращает `false`, если сцена не существует, в этом кадре уже запрошена другая смена или сервисов нет. |
| `bool cargar(const std::string & nombre,void * objeto) const` | Помечает экземпляр `objeto` (и его потомков) для переноса и запрашивает смену на указанную сцену. Возвращает `false`, если объект null, его не удалось пометить или смена не была принята. |
| `bool cargarIndice(int indice) const` | Запрашивает переход к сцене с заданным индексом по окончании кадра (требуются сервисы v22). Возвращает `false`, если запрос не принят. |
| `bool cargarIndice(int indice,void * objeto) const` | Помечает экземпляр `objeto` для переноса и запрашивает переход к сцене с заданным индексом. Возвращает `false`, если объект равен null, его не удалось пометить или смена сцены не принята. |
| `bool llevar(void * objeto) const` | Помечает экземпляр и его потомков для переноса при следующей смене сцены (требуются сервисы v23). Возвращает `false`, если объект нулевой или операция недоступна. |
| `bool mantenerEntreEscenas(void * objeto,bool mantener=true) const` | Помечает или снимает пометку с экземпляра, чтобы он сохранялся при всех сменах сцены (требуются сервисы v23). Возвращает `false`, если объект нулевой или операция недоступна. |
| `bool mantenerUnico(void * objeto,const std::string & clave,bool reemplazarCopiasPorNombre=false) const` | Помечает экземпляр как сохраняемый с уникальным ключом; если с тем же ключом уже есть другой живой экземпляр, дубликат деактивируется и уничтожается, и возвращается `false`. С `reemplazarCopiasPorNombre` (требуется v27) также отбрасывает копии с тем же именем в целевой сцене; без v27 этот параметр приводит к возврату `false`. |
| `bool esPersistente(const void * objeto) const` | Возвращает `true`, если экземпляр помечен для сохранения между сценами (требуются сервисы v23). |
| `bool recargar() const` | Запрашивает перезапуск открытой сцены (требуются сервисы v22). Возвращает `false`, если запрос не принят. |
| `std::string actual() const` | Возвращает имя открытой сцены или пустую строку, если сервисов нет. |
| `std::string actualId() const` | Возвращает id открытой сцены или пустую строку, если сервисов v22 нет. |
| `int actualIndice() const` | Возвращает индекс открытой сцены или -1, если сервисов v22 нет. |
| `int cantidad() const` | Возвращает количество сцен проекта или 0, если сервисов нет. |
| `std::string nombre(int indice) const` | Возвращает имя сцены с заданным индексом или пустую строку, если её нет или сервисов нет. |
| `bool existe(const std::string & nombre) const` | Возвращает `true`, если существует сцена с этим именем или id (требуются сервисы v22). |
| `int alCargarEscena(std::function<void (const std::string & escena,const std::string & anterior)> f) const` | Регистрирует функцию, получающую открытую и предыдущую сцены, когда новая сцена уже открыта и её скрипты прошли `onStart` (при входе в режим Play `anterior` приходит пустой). Возвращает id для `quitarOyente` или 0, если зарегистрировать не удалось. |
| `int alDescargarEscena(std::function<void (const std::string & escena,const std::string & siguiente)> f) const` | Регистрирует функцию, получающую покидаемую и следующую сцены, вызываемую перед `onStop` при смене сцены. Возвращает id для `quitarOyente` или 0, если зарегистрировать не удалось. |
| `bool quitarOyente(int id) const` | Удаляет слушателя сцены с этим id (требуются сервисы v22). Возвращает `false`, если его не было. |
| `bool v22() const` | Возвращает `true`, если есть сервисы версии 22 или выше. |
| `bool v23() const` | Возвращает `true`, если есть сервисы версии 23 или выше. |
| `bool v26() const` | Возвращает `true`, если есть сервисы версии 26 или выше. |
| `bool v27() const` | Возвращает `true`, если есть сервисы версии 27 или выше. |
| `static std::string texto(const char * t)` | Преобразует C-строку в `std::string`, возвращая пустую строку, если указатель нулевой. |
| `int suscribir(int aviso,std::function<void (const std::string &,const std::string &)> f) const` | Создаёт `Oyente` в куче и регистрирует его для указанного уведомления (1 — загрузка, 2 — выгрузка) через `escenaSuscribir`, который берёт на себя его освобождение. Возвращает id или 0, если функция пуста или сервисов v22 нет. |

#### `struct MotorScript::Escenas::Oyente`

Адаптер, хранящий в куче `std::function` слушателя сцены и предоставляющий статические функции `llamar` и `liberar`, которые движок вызывает через C-интерфейс сервисов.

| Функция | Описание |
|---|---|
| `static void llamar(void * d,const AvisoEscenaScript * a)` | Вызывает функцию слушателя, на который указывает `d`, с именами сцен из уведомления, преобразованными в `std::string`. |
| `static void liberar(void * d)` | Уничтожает `Oyente`, на который указывает `d`. |

#### `class MotorScript::Partida`

C++-обёртка для скриптов над игровыми данными, предоставляемыми `ScriptServices` (требуется версия 22; сохранение в пользовательскую папку — v26, подписки и префиксы — v27). Читает и записывает пары ключ/значение, которые сохраняются при смене сцен, сохраняет и загружает их в файлы и уведомляет об изменениях; получается из `IScriptBehaviour::partida()`.

| Функция | Описание |
|---|---|
| `explicit Partida(const ScriptServices * s)` | Создаёт обёртку над таблицей сервисов; если она null или имеет версию ниже 22, сохраняет `nullptr`, и операции возвращают значения по умолчанию. |
| `bool disponible() const` | Возвращает `true`, если доступны сервисы игровой партии. |
| `bool fijar(const std::string & clave,double valor) const` | Сохраняет число по ключу. Возвращает `false`, если нет сервисов или движок отклоняет ключ. |
| `bool fijar(const std::string & clave,int valor) const` | Сохраняет целое число по ключу как число `double`. Возвращает `false`, если сохранить не удалось. |
| `bool fijar(const std::string & clave,bool valor) const` | Сохраняет логическое значение по ключу. Возвращает `false`, если сохранить не удалось. |
| `bool fijar(const std::string & clave,const std::string & valor) const` | Сохраняет текст по ключу. Возвращает `false`, если сохранить не удалось. |
| `bool fijar(const std::string & clave,const char * valor) const` | Сохраняет строку C как текст по ключу (нулевой указатель сохраняется как пустой текст). Возвращает `false`, если сохранить не удалось. |
| `bool fijarJson(const std::string & clave,const std::string & valorJson) const` | Сохраняет по ключу значение JSON, описанное `valorJson`. Возвращает `false`, если JSON недопустим или нет сервисов. |
| `Tipo tipo(const std::string & clave) const` | Возвращает тип значения ключа или `Tipo::Ninguno`, если ключ не существует или сервисов нет. |
| `bool existe(const std::string & clave) const` | Возвращает `true`, если для ключа сохранено значение. |
| `double numero(const std::string & clave,double porDefecto=0.0) const` | Возвращает число ключа или `porDefecto`, если его нет, оно другого типа или сервисов нет. |
| `std::string texto(const std::string & clave,const std::string & porDefecto="") const` | Возвращает текст ключа или `porDefecto`, если ключ не существует, имеет другой тип или сервисов нет. |
| `bool logico(const std::string & clave,bool porDefecto=false) const` | Возвращает логическое значение ключа или `porDefecto`, если его нет, оно другого типа или сервисов нет. |
| `std::string json(const std::string & clave) const` | Возвращает значение ключа, сериализованное в JSON, или пустую строку, если его нет. |
| `bool borrar(const std::string & clave) const` | Удаляет ключ. Возвращает `false`, если его не было или сервисов нет. |
| `void limpiar() const` | Удаляет все данные игры. |
| `std::vector<std::string> claves() const` | Возвращает все ключи в алфавитном порядке, запрашивая их по одному по индексу; пустой результат, если сервисов нет. |
| `bool guardar(const std::string & ruta) const` | Сохраняет все данные в файл JSON по пути относительно папки игры. Возвращает `false` при ошибке. |
| `bool cargar(const std::string & ruta) const` | Заменяет все данные данными из указанного JSON-файла; при ошибке ничего не изменяет и возвращает `false`. |
| `std::string directorioGuardado() const` | Возвращает переносимый каталог сохранений игры или пустую строку, если сервисы его не предоставляют (требуется v26). |
| `bool guardarEnUsuario(const std::string & nombreArchivoRelativo) const` | Сохраняет все данные в файл по относительному пути (без `..`) внутри папки сохранений пользователя (требуется v26). Возвращает `false` при ошибке или недоступности. |
| `bool guardarEnUsuarioPorPrefijo(const std::string & nombreArchivoRelativo,const std::string & prefijo) const` | Сохраняет в папку пользователя только ключи, начинающиеся с `prefijo` (требуется v27). Возвращает `false` при ошибке или недоступности. |
| `bool cargarDeUsuario(const std::string & nombreArchivoRelativo,bool mezclar=false) const` | Загружает данные из файла в пользовательской папке; при `mezclar` сохраняет ключи, отсутствующие в файле (требуется v27, без `mezclar` достаточно v26). Возвращает `false` при ошибке или если запрошенный вариант недоступен. |
| `int guardarEnUsuarioAsincrono(const std::string & nombreArchivoRelativo,std::function<void (bool)> alTerminar={}) const` | Сериализует данные в главном потоке, записывает их в фоне в папку пользователя и передаёт результат в `alTerminar` в главном потоке (требуется v26). Возвращает id сохранения или 0, если функция недоступна или путь недопустим. |
| `int guardarEnUsuarioPorPrefijoAsincrono(const std::string & nombreArchivoRelativo,const std::string & prefijo,std::function<void (bool)> alTerminar={}) const` | То же, что `guardarEnUsuarioAsincrono`, но только для ключей, начинающихся с `prefijo` (требуется v27). Возвращает id сохранения или 0, если функция недоступна или путь недопустим. |
| `std::uint64_t alCambiar(const std::string & clave,std::function<void (const std::string &)> cb) const` | Регистрирует функцию, получающую ключ при изменении именно этого ключа (требуется v27). Возвращает id подписки или 0, если зарегистрировать не удалось. |
| `std::uint64_t alCambiarPrefijo(const std::string & prefijo,std::function<void (const std::string &)> cb) const` | Регистрирует функцию, получающую ключ при изменении любого ключа, начинающегося с `prefijo` (требуется v27). Возвращает id подписки или 0, если зарегистрировать не удалось. |
| `bool desuscribirCambio(std::uint64_t id) const` | Удаляет подписку на изменения с этим id (требуется v27). Возвращает `false`, если она не существовала или недоступна. |
| `std::uint64_t suscribirCambio(const std::string & patron,bool esPrefijo,std::function<void (const std::string &)> cb) const` | Создаёт `CallbackCambio` в куче и регистрирует его через `partidaSuscribirCambio` для точного ключа или префикса. Возвращает id или 0, если функция пуста или сервисов v27 нет. |

#### `enum MotorScript::Partida::Tipo`

Тип значения игрового ключа: `Ninguno`, `Numero`, `Texto`, `Logico` или `Json`; совпадает с `DatosPartida::Tipo`.

#### `struct MotorScript::Partida::CallbackGuardado`

Адаптер, хранящий в куче функцию завершения асинхронного сохранения и предоставляющий `llamar` и `liberar` для C-интерфейса сервисов.

| Функция | Описание |
|---|---|
| `static void llamar(void * d,bool ok)` | Вызывает функцию, сохранённую в `d`, с результатом `ok` сохранения. |
| `static void liberar(void * d)` | Уничтожает `CallbackGuardado`, на который указывает `d`. |

#### `struct MotorScript::Partida::CallbackCambio`

Адаптер, хранящий в куче функцию подписки на изменения игровых данных и предоставляющий `llamar` и `liberar` для C-интерфейса сервисов.

| Функция | Описание |
|---|---|
| `static void llamar(void * d,const char * clave)` | Вызывает функцию, сохранённую в `d`, с изменённым ключом, преобразованным в `std::string` (пустым, если он нулевой). |
| `static void liberar(void * d)` | Уничтожает `CallbackCambio`, на который указывает `d`. |

### [`Behaviour/EventosScript.h`](../../FunshiEngineGL/src/Behaviour/EventosScript.h)

#### `class EventosScript`

Глобальная шина событий для скриптов C++, Java и Kotlin: распределяет внутренние события движка (коллизии, жизненный цикл сцен и фиксированный шаг физики) и пользовательские события, публикуемые скриптами, с фильтрацией по имени, объекту и тегам. Каждая подписка принадлежит экземпляру скрипта, который её создал, диспетчеризация выполняется в порядке id, а рекурсивная отправка ограничена 16 уровнями; доступ через `global()`.

| Функция | Описание |
|---|---|
| `static bool esEventoDelMotor(const std::string & nombre)` | Возвращает `true`, если имя соответствует зарезервированному событию движка: `ColisionInicio`, `ColisionPersistencia`, `ColisionFin`, `EscenaCargada`, `EscenaDescargada` или `PasoFijo`. |
| `static const char * nombreColision(int tipoContacto)` | Возвращает имя события столкновения для типа контакта (1 `ColisionInicio`, 2 `ColisionPersistencia`, 3 `ColisionFin`) или пустую строку для других значений. |
| `std::int64_t suscribir(Dueno dueno,const Filtro & filtro,Oyente oyente,Funcion liberar={})` | Регистрирует слушателя с заданным фильтром, связанного с `dueno`; если фильтр содержит `claveUnica` и у владельца уже есть активная подписка с тем же событием и ключом, освобождает её перед созданием новой. Возвращает id больше 0 или 0, если слушатель пуст или отсутствует имя события (в этом случае вызывает `liberar`). |
| `bool desuscribir(std::int64_t id)` | Удаляет подписку с этим id и освобождает её, откладывая освобождение, если её слушатель выполняется. Возвращает `false`, если id не положителен или не существует. |
| `void quitarDe(Dueno dueno)` | Удаляет и освобождает все подписки `dueno`; при `nullptr` удаляет все. |
| `std::size_t oyentes(Dueno dueno=nullptr) const` | Возвращает количество подписок `dueno` или общее количество, если он равен `nullptr`. |
| `std::size_t oyentesDeEvento(const std::string & nombreEvento) const` | Возвращает количество подписок на указанное событие или общее количество, если имя пусто. Берёт значение из счётчика по имени события, не обходя подписки. |
| `bool hayOyentesDeColision() const` | Возвращает `true`, если хотя бы одна подписка слушает `ColisionInicio`, `ColisionPersistencia` или `ColisionFin`. Сцена проверяет это перед тем, как собирать данные каждого столкновения. |
| `bool publicarPersonalizado(const std::string & nombre,const std::string & datos,void * emisor=nullptr)` | Синхронно генерирует пользовательское событие с полезной нагрузкой `datos` и необязательным отправителем. Возвращает `false`, если имя пусто или это зарезервированное событие движка. |
| `void emitirMotor(const Datos & datos)` | Генерирует копию события с источником `Motor`; ничего не делает, если имя пустое. Предназначена только для подсистем движка. |
| `void emitirColision(int tipoContacto,const DatosColision & colision)` | Формирует и генерирует событие столкновения, соответствующее типу контакта (от 1 до 3), с заданными данными; игнорирует неизвестные типы. |
| `void emitirPasoFijo(float segundos)` | Генерирует событие `PasoFijo` с длительностью подшага физики в секундах в виде текста, только если на это событие подписан хотя бы один слушатель. |
| `static EventosScript & global()` | Возвращает единственный в процессе экземпляр шины событий, создаваемый при первом вызове. |
| `static bool coincide(const Filtro & filtro,const Datos & datos)` | Возвращает `true`, если событие удовлетворяет фильтру: имя совпадает, фильтруемый объект (если он задан) является источником или одним из объектов столкновения, а фильтруемые теги совпадают с тегами столкновения в любом порядке. Если в фильтре есть теги, событие, не являющееся столкновением, не совпадает. |
| `void emitirInterno(const Datos & datos)` | Берёт в порядке id активные подписки, соответствующие событию, и вызывает каждого слушателя с установленным текущим владельцем `TareasScript`, перехватывая и регистрируя их исключения и освобождая тех, кто был удалён во время своего вызова. Отбрасывает генерацию с сообщением в `std::cerr`, если достигнута максимальная глубина 16. |
| `void soltar(const std::shared_ptr<Suscripcion> & s)` | Помечает подписку как неактивную и, если её слушатель не выполняется, удаляет его и вызывает его `liberar`; иначе освобождение происходит по завершении текущего вызова. |
| `void sumarAlConteo(const std::string & nombreEvento)` | Добавляет одну подписку к счётчику по имени события, который используют `oyentesDeEvento` и `hayOyentesDeColision`. |
| `void restarDelConteo(const std::string & nombreEvento)` | Вычитает одну подписку из счётчика события и удаляет запись, когда он доходит до нуля. |

#### `enum EventosScript::Origen`

Источник события: `Motor` (1) для событий, отправленных внутренними подсистемами, или `Personalizado` (2) для событий, опубликованных скриптами.

#### `struct EventosScript::DatosColision`

Данные события коллизии: тип контакта (1 — начало, 2 — продолжение, 3 — конец), участвующие объекты и коллайдеры с их id, именами и тегами, точка и нормаль контакта, импульс и признак сенсора.

#### `struct EventosScript::Datos`

Событие, получаемое слушателем: имя, источник, текстовая нагрузка `datos`, необязательный объект-отправитель и, если `esColision` истинно, данные коллизии.

#### `struct EventosScript::Filtro`

Критерий подписки: имя события (обязательно), необязательный объект, который должен быть отправителем или участвовать в коллизии, необязательные теги объектов коллизии и `claveUnica`, предотвращающий дублирующиеся подписки одного владельца.

#### `struct EventosScript::Suscripcion`

Внутреннее состояние подписки: id, владелец, фильтр, слушатель, функция освобождения, индикатор `activa` и счётчик `enUso` выполняющихся вызовов.

### [`Behaviour/IScriptBehaviour.h`](../../FunshiEngineGL/src/Behaviour/IScriptBehaviour.h)

#### `class IScriptBehaviour`

Базовый интерфейс поведений скриптов C++, которые движок загружает из динамических библиотек через фабрику `FUNSHI_CREAR_COMPORTAMIENTO`. Определяет жизненный цикл (`onStart`, `onUpdate`, коллизии, `onEnable`, `onDisable`, `onStop`), получает через внедрение таблицу `api` для доступа к `GameObject` и таблицу `servicios` и предоставляет вспомогательные методы, которые проверяют версию этих таблиц перед использованием задач, экранных эффектов, слоёв, сети, сцен, игровых данных, времени и материалов.

| Функция | Описание |
|---|---|
| `virtual ~IScriptBehaviour()` | Пустой виртуальный деструктор, позволяющий уничтожать производные поведения через указатель на интерфейс. |
| `virtual void onStart(GameObject * owner) = 0` | Чисто виртуальный метод, который движок вызывает один раз при запуске поведения на его `GameObject`-владельце. |
| `virtual void onUpdate(GameObject * owner,float deltaTime) = 0` | Чисто виртуальный метод, который движок вызывает каждый кадр с владельцем и прошедшим временем `deltaTime` в секундах. |
| `virtual void onCollisionEnter(GameObject * owner,Collider * propio,Collider * otro)` | Виртуальный хук, вызываемый, когда собственный коллайдер начинает касаться другого; базовая реализация ничего не делает. |
| `virtual void onCollisionStay(GameObject * owner,Collider * propio,Collider * otro)` | Виртуальный хук, вызываемый, пока собственный коллайдер остаётся в контакте с другим; базовая реализация ничего не делает. |
| `virtual void onCollisionExit(GameObject * owner,Collider * propio,Collider * otro)` | Виртуальный хук, вызываемый, когда собственный коллайдер перестаёт касаться другого; базовая реализация ничего не делает. |
| `virtual void conectarApi(const MotorScript::ApiScriptGameObject * tabla)` | Получает таблицу функций доступа к `GameObject`, реализованную в исполняемом файле движка, и сохраняет её в `api`, чтобы библиотека скрипта не связывала символы движка. |
| `virtual void onEnable(GameObject * owner)` | Виртуальный хук, вызываемый в Play, когда `GameObject` становится активным, в том числе из-за изменений в его предках; базовая реализация ничего не делает. |
| `virtual void onDisable(GameObject * owner)` | Виртуальный хук, вызываемый в Play, когда `GameObject` становится неактивным, в том числе из-за изменений в его предках; базовая реализация ничего не делает. |
| `virtual void onStop(GameObject * owner)` | Виртуальный хук, вызываемый при выходе из режима Play, чтобы скрипт освободил свои ресурсы; базовая реализация ничего не делает. |
| `int enSegundoPlano(std::function<void ()> trabajo,std::function<void ()> alTerminar={})` | Ставит `trabajo` в очередь рабочего потока и по завершении выполняет `alTerminar` в главном потоке; задача принадлежит скрипту и отменяется при его остановке, перезагрузке или смене сцены (требуются сервисы v20). Возвращает id задачи или 0, если поставить её в очередь не удалось. |
| `int enHiloPrincipal(std::function<void ()> funcion)` | Ставит функцию в очередь на выполнение в главном потоке перед следующим `onUpdate`; может вызываться из фоновой работы (требуются сервисы v20). Возвращает id задачи или 0, если это не удалось. |
| `int despues(float segundos,std::function<void ()> funcion)` | Планирует выполнение функции в главном потоке через `segundos` игрового времени без учёта паузы (требуются сервисы v20). Возвращает id задачи или 0, если это не удалось. |
| `bool cancelarTarea(int id)` | Отменяет задачу с этим id. Возвращает `false`, если её нет или сервисов v20 нет. |
| `bool tareaCancelada() const` | Внутри фоновой работы возвращает `true`, если текущая задача была отменена, чтобы её можно было завершить раньше. |
| `bool esHiloPrincipal() const` | Возвращает `true`, если выполняется в главном потоке; без сервисов v20 всегда возвращает `true`. |
| `bool fijarEfectoPantalla(const char * nombre,float intensidad,float segundos=0.0f)` | Включает или настраивает экранный эффект, заданный fragment-шейдером `nombre` проекта, доводя его интенсивность (от 0 до 1) до указанного значения за `segundos` (0 применяет немедленно); виден только в игре (требуются сервисы v28). Возвращает `false`, если эффект не применён. |
| `float efectoPantalla(const char * nombre) const` | Возвращает текущую интенсивность указанного экранного эффекта или 0, если его нет или нет сервисов v28. |
| `bool fijarParametroEfectoPantalla(const char * nombre,int indice,float valor)` | Задаёт числовой параметр с индексом `indice` указанного экранного эффекта (требуются сервисы v28). Возвращает `false`, если параметр не применён. |
| `void quitarEfectosPantalla()` | Снимает все активные экранные эффекты (требуются сервисы v28). |
| `bool raycastCapas(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,unsigned int mascaraCapas,float * distancia=nullptr,void ** collider=nullptr)` | Выпускает луч из начала в заданном направлении до `alcance`, который попадает только в коллайдеры слоёв, включённых в `mascaraCapas`; при попадании записывает расстояние и коллайдер в необязательные указатели (требуются сервисы v29). Возвращает `true`, если попадание было. |
| `bool raycastIgnorando(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,const GameObject * ignorarObjeto,unsigned int mascaraCapas=0xFFFFFFFFu,float * distancia=nullptr,void ** collider=nullptr)` | Выпускает луч с фильтрацией по слоям, игнорирующий коллайдеры `ignorarObjeto`, и записывает расстояние и задетый коллайдер в необязательные указатели (требуются сервисы v30). Возвращает `true`, если попадание было. |
| `unsigned int mascaraDeCapa(const char * nombre) const` | Возвращает бит маски слоя с этим именем, комбинируемый через `\|`, или 0, если его нет или сервисов v29 нет. |
| `bool cuerpoDormido(const GameObject * objeto) const` | Возвращает `true`, если физическое тело объекта спит (требуются сервисы v29). |
| `bool despertarCuerpo(GameObject * objeto)` | Пробуждает физическое тело объекта. Возвращает `false`, если у объекта нет тела или нет сервисов v29. |
| `const char * calidadPerfil() const` | Возвращает текущий профиль графического качества (`bajo`, `medio`, `alto` или `personalizado`); без сервисов v29 возвращает `personalizado`. |
| `bool calidadFijarPerfil(const char * perfil)` | Применяет указанный профиль графического качества. Возвращает `false`, если профиль недопустим или сервисов v29 нет. |
| `template<class T,void (T::* Metodo)(float)> std::int64_t alPasoFijo(T * propio)` | Подписывает метод `Metodo` объекта `propio` на событие `PasoFijo`, чтобы он вызывался в начале каждого фиксированного подшага физики с его длительностью в секундах; подписка освобождается при остановке или выгрузке скрипта (требуются сервисы v29). Возвращает id подписки или 0 в случае неудачи. |
| `MotorScript::Red red() const` | Возвращает обёртку `MotorScript::Red` над сетевыми сервисами этого скрипта. |
| `MotorScript::Escenas escenas() const` | Возвращает обёртку `MotorScript::Escenas` над сервисами сцен этого скрипта. |
| `MotorScript::Partida partida() const` | Возвращает обёртку `MotorScript::Partida` над данными игры этого скрипта. |
| `void cerrarJuego() const` | Запрашивает закрытие игры, если сервисы v32 предоставляют эту операцию. |
| `void fijarEscalaTiempo(float escala) const` | Задаёт глобальный масштаб времени игры, если сервисы v32 предоставляют эту операцию. |
| `float escalaTiempo() const` | Возвращает глобальный масштаб времени игры или 1, если сервисы v32 его не предоставляют. |
| `float deltaTimeSinEscala() const` | Возвращает длительность последнего кадра в секундах без применения масштаба времени или 0, если сервисы v32 её не предоставляют. |
| `std::vector<GameObject * > objetosConEtiqueta(const char * etiqueta) const` | Возвращает все `GameObject` с указанным тегом, сначала запрашивая общее количество, а затем заполняя вектор точного размера; пустой, если сервисов v15 нет или тег нулевой. |
| `std::vector<GameObject * > objetosConNombre(const char * nombre) const` | Возвращает все `GameObject` с указанным именем, сначала запрашивая общее количество, а затем заполняя вектор точного размера; пустой, если сервисов v15 нет или имя нулевое. |
| `bool materialFijarOpacidad(GameObject * objeto,float opacidad) const` | Задаёт непрозрачность материала объекта через `api` v19. Возвращает `false`, если изменение не применено или операция недоступна. |
| `bool materialFijarModoTransparencia(GameObject * objeto,int modo,float umbralRecorte=0.5f) const` | Задаёт режим прозрачности материала объекта и порог отсечения, используемый в режиме отсечения, через `api` v19. Возвращает `false`, если изменение не применено. |
| `bool materialFijarUvOffset(GameObject * objeto,float u,float v) const` | Задаёт смещение UV-координат материала объекта через `api` v19. Возвращает `false`, если изменение не применено. |
| `bool materialFijarUvScale(GameObject * objeto,float u,float v) const` | Задаёт масштаб UV-координат материала объекта через `api` v19. Возвращает `false`, если изменение не применено. |
| `bool materialFijarShader(GameObject * objeto,const char * rutaFragment,const char * rutaVertex=nullptr) const` | Назначает материалу объекта фрагментный shader `rutaFragment` и, при необходимости, вершинный `rutaVertex` через `api` v19; нулевой или пустой путь восстанавливает стандартный shader. Возвращает `false`, если изменение не применено. |
| `int modeloCantidadVertices(const GameObject * objeto) const` | Возвращает количество вершин модели объекта или 0, если модели нет или `api` v19 недоступен. |
| `int modeloLeerVertices(const GameObject * objeto,float * outXyz,int maxVertices) const` | Копирует до `maxVertices` позиций XYZ модели объекта в `outXyz` и возвращает скопированное количество или 0, если это не удалось. |
| `bool modeloActualizarVertices(GameObject * objeto,const float * xyz,int cantidadVertices,bool recalcularNormales=true) const` | Заменяет локальные позиции вершин модели объекта значениями из `xyz` (клонируя общий меш при необходимости) и, если `recalcularNormales` истинно, пересчитывает нормали. Возвращает `false`, если изменение не применено. |
| `virtual std::vector<ReflejoScripts::DefCampo> camposReflejados() const` | Возвращает определения редактируемых полей скрипта; скрипты, использующие макросы `REFLECT_*`, реализуют его, а базовая версия возвращает пустой вектор. |

#### `struct IScriptBehaviour::ParTareas`

Пара функций (`primera` и `segunda`), хранящаяся в куче для передачи лямбд с захватом в C-интерфейс задач, со статическими функциями для их выполнения и освобождения.

| Функция | Описание |
|---|---|
| `static void correrPrimera(void * d)` | Выполняет функцию `primera` структуры `ParTareas`, на которую указывает `d`. |
| `static void correrSegunda(void * d)` | Выполняет функцию `segunda` структуры `ParTareas`, на которую указывает `d`. |
| `static void liberar(void * d)` | Уничтожает `ParTareas`, на который указывает `d`. |

### [`Behaviour/ManifiestoScriptsPrecompilados.h`](../../FunshiEngineGL/src/Behaviour/ManifiestoScriptsPrecompilados.h)

#### `struct EntradaScriptPrecompilado`

Запись манифеста предкомпилированных скриптов: относительный путь к исходнику, класс, язык и относительный путь к скомпилированному артефакту.

#### `struct ManifiestoScriptsPrecompilados`

Манифест, связывающий исходники скриптов экспортированного проекта с их скомпилированными артефактами в `scripts_bin`, вместе с версией формата, версией среды выполнения и API скриптов и платформой. Предоставляет статические функции для записи и чтения его в формате JSON и для поиска артефакта скрипта с кэшем, защищённым mutex.

| Функция | Описание |
|---|---|
| `static std::string normalizarRutaRelativa(const std::string & ruta)` | Преобразует `\` в `/`, удаляет префиксы `./` и начальные косые черты и сжимает повторяющиеся косые черты; возвращает полученный путь. |
| `static std::string extraerClaveRelativa(const std::string & dirBase,const std::string & fuente)` | Вычисляет относительный ключ исходника: его канонический путь относительно `dirBase`, если он находится внутри; иначе — часть, начиная с последней папки `scripts/`, с префиксом `Scripts/`; в крайнем случае — нормализованный путь. Возвращает пустую строку, если `fuente` пуст. |
| `static std::string rutaPorDefecto(const std::string & dirBase)` | Возвращает путь `scripts_bin/manifiesto.json` внутри `dirBase` или пустую строку, если `dirBase` пуст. |
| `static std::string directorioBaseRuntime()` | Возвращает базовый каталог предкомпилированных скриптов: значение переменной окружения `FUNSHI_PRECOMPILED_DIR`, если она определена и не пуста, или каталог исполняемого файла. |
| `static bool escribir(const std::string & rutaArchivo,const ManifiestoScriptsPrecompilados & manifiesto)` | Записывает манифест как JSON с отступами в `rutaArchivo`, создавая необходимые каталоги, нормализуя пути записей и выводя `apiVersion` из `runtimeVersion`, если он пуст; делает недействительным кэш этого файла. Возвращает `false`, если путь пуст или запись не удалась. |
| `static bool leer(const std::string & rutaArchivo,ManifiestoScriptsPrecompilados & salida)` | Считывает JSON-манифест из `rutaArchivo` в `salida`, нормализуя пути, выводя `apiVersion` при его отсутствии и отбрасывая записи без артефакта или без языка. Возвращает `false`, если файл не удаётся открыть или разобрать, он не является объектом или его `version` меньше 1. |
| `static bool buscarArtefacto(const std::string & dirBase,const std::string & fuente,const std::string & clase,const std::string & lenguaje,int runtimeEsperado,std::string & rutaArtefactoOut,std::string & errorOut)` | Ищет в манифесте `dirBase` (кэшируемом под mutex и перезагружаемом при изменении) артефакт исходника по языку, пути и классу, затем по языку и пути и, наконец, по имени файла, если оно уникально. Возвращает `true` и его путь в `rutaArtefactoOut`, если он существует на диске; возвращает `false` с сообщением в `errorOut`, если версия среды выполнения не совпадает с `runtimeEsperado`. |

### [`Behaviour/ManifiestoScriptsPrecompilados.cpp`](../../FunshiEngineGL/src/Behaviour/ManifiestoScriptsPrecompilados.cpp)

#### `struct (анонимное)::CacheManifiesto`

Кэш в памяти манифеста предкомпилированных скриптов, прочитанного с диска, инвалидируемый по дате изменения и размеру файла, с индексами по языку и пути плюс классу, по языку и пути и по языку и имени файла (с подсчётом совпадений).

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::string aMinusculas(std::string s)` | Возвращает копию строки с ASCII-символами, преобразованными в нижний регистр. |
| `bool mismaRutaRelativa(const std::string & a,const std::string & b)` | Сравнивает два относительных пути: в Windows без учёта регистра; в других системах требует точного равенства, кроме случая, когда оба начинаются с `scripts/` в любой комбинации регистра, а остальное совпадает. |
| `std::string nombreArchivo(const std::string & ruta)` | Возвращает последний компонент пути, разделяя по `/` или `\`. |
| `std::string claveRutaNorm(const std::string & rutaRel)` | Нормализует относительный путь для использования в качестве ключа поиска: в Windows переводит его в нижний регистр; в других системах переводит в нижний регистр только префикс `scripts/`. |
| `std::mutex & mutexCacheManifiesto()` | Возвращает статический mutex, защищающий карту кэшей манифестов. |
| `std::unordered_map<std::string,CacheManifiesto> & mapaCacheManifiesto()` | Возвращает статическую карту кэшей манифестов, проиндексированную по пути к файлу манифеста. |

### [`Behaviour/RedScript.h`](../../FunshiEngineGL/src/Behaviour/RedScript.h)

#### `enum MotorScript::CanalRed`

Канал отправки сетевого сообщения: `NoConfiable` (может быть потеряно), `Confiable` (всегда доставляется, в любом порядке) или `EnOrden` (всегда доставляется и в порядке отправки).

#### `enum MotorScript::MotivoRed`

Причина, по которой соединение было разорвано или завершилось ошибкой, например `CerradaPorOtro`, `SinRespuesta`, `ServidorLleno`, `VersionDistinta`, `JuegoDistinto`, `ClaveIncorrecta`, `EnvioPerdido`, `CerradaLocal`, `RechazadoPorServidor`, `Expulsado`, `NombreNoResuelto` или `SinEntrada`; `Ninguno` означает отсутствие причины.

#### `class MotorScript::EscritorMensaje`

Построитель двоичных сетевых сообщений для скриптов: добавляет 32-битные целые и вещественные числа в little-endian, логические значения в виде одного байта, строки с префиксом 16-битной длины и необработанные байты, с цепочечным интерфейсом.

| Функция | Описание |
|---|---|
| `EscritorMensaje & entero(std::int32_t v)` | Добавляет 32-битное целое в little-endian и возвращает сам писатель. |
| `EscritorMensaje & real(float v)` | Добавляет 32-битный `float` в little-endian и возвращает сам писатель. |
| `EscritorMensaje & logico(bool v)` | Добавляет байт 1 или 0 в зависимости от логического значения и возвращает сам писатель. |
| `EscritorMensaje & texto(const std::string & v)` | Добавляет длину текста как 16-битное целое в порядке little-endian, за которой следуют его байты, с усечением до 65535 байт, и возвращает сам писатель. |
| `EscritorMensaje & bytes(const void * datos,int tam)` | Добавляет `tam` необработанных байт из `datos` (ничего, если указатель null или `tam` не положительно) и возвращает сам построитель. |
| `const void * datos() const` | Возвращает указатель на собранное содержимое сообщения. |
| `int tam() const` | Возвращает размер собранного сообщения в байтах. |
| `void vaciar()` | Очищает содержимое сообщения для повторного использования писателя. |
| `EscritorMensaje & poner(const void * v,int n)` | Копирует 4-байтовое значение, меняет порядок байт, если машина не little-endian, и добавляет первые `n` байт в сообщение; возвращает сам писатель. |
| `static bool esLittleEndian()` | Возвращает `true`, если машина хранит целые числа в little-endian. |

#### `class MotorScript::LectorMensaje`

Последовательный читатель сетевого сообщения, собранного с помощью `EscritorMensaje`, который читает значения в том же порядке; при нехватке данных возвращает 0, `false` или пустую строку, а `ok()` переходит в `false`. Не копирует buffer.

| Функция | Описание |
|---|---|
| `LectorMensaje(const void * datos,int tam)` | Создаёт читатель над заданным buffer без его копирования; при нулевом указателе размер остаётся равным 0. |
| `std::int32_t entero()` | Читает 32-битное целое в little-endian или возвращает 0 и отмечает сбой, если не осталось 4 байт. |
| `float real()` | Считывает 32-битный `float` в little-endian или возвращает 0 и отмечает сбой, если не осталось 4 байт. |
| `bool logico()` | Считывает байт и возвращает `true`, если он отличен от 0, или `false` с отметкой о сбое, если данных не осталось. |
| `std::string texto()` | Читает текст, которому предшествует его 16-битная длина, или возвращает пустую строку и отмечает сбой, если сообщение не содержит длину или байты полностью. |
| `const void * datos() const` | Возвращает указатель на полный буфер сообщения. |
| `int tam() const` | Возвращает общий размер сообщения в байтах. |
| `int quedan() const` | Возвращает количество байт, оставшихся для чтения. |
| `bool ok() const` | Возвращает `false`, если какое-либо чтение обнаружило нехватку данных. |
| `bool falta()` | Помечает чтение как неудачное, перемещает позицию в конец буфера и возвращает `false`. |
| `void sacar(void * v)` | Копирует 4 байта из текущей позиции в `v`, меняя порядок байтов, если машина не little-endian, и продвигается дальше; если 4 байт не осталось, отмечает сбой без записи. |

#### `class MotorScript::Red`

C++-обёртка для скриптов над сетевыми сервисами `ScriptServices` (требуется версия 21; общая смена сцены требует 22). Позволяет запустить сервер или подключиться как клиент, запрашивать состояние и игроков, отправлять и получать сообщения по типу и каналу и подписываться на уведомления о подключении, отключении, входе и готовности сцены; получается из `IScriptBehaviour::red()` и используется из главного потока.

| Функция | Описание |
|---|---|
| `explicit Red(const ScriptServices * s)` | Создаёт обёртку над таблицей сервисов; если она null или имеет версию ниже 21, сохраняет `nullptr`, и все операции не имеют эффекта. |
| `bool disponible() const` | Возвращает `true`, если движок предоставляет сетевые сервисы. |
| `bool iniciarServidor(int puerto,int maxJugadores=8,const std::string & clave="",unsigned idJuego=0,bool dedicado=false,const std::string & ipEscucha="") const` | Открывает игру как сервер на заданном порту с максимальным числом игроков, необязательным ключом (пустой пускает всех), `idJuego`, который при ненулевом значении отклоняет другие игры, необязательным IP прослушивания и, при `dedicado`, без локального игрока 0. Возвращает `false`, если запустить не удалось. |
| `bool conectar(const std::string & direccion,int puerto,const std::string & clave="",const std::string & datosEntrada="",unsigned idJuego=0) const` | Начинает подключение как клиент к заданному адресу (IP или имени) и порту с ключом, текстом `datosEntrada`, который сервер получает в `alPedirEntrada`, и `idJuego`. Возвращает `false`, если подключение не удалось начать. |
| `void desconectar() const` | Закрывает текущую партию или подключение. |
| `bool expulsar(int jugador) const` | С сервера исключает игрока с этим id. Возвращает `false`, если это не удалось. |
| `bool esServidor() const` | Возвращает `true`, если этот движок проводит партию в качестве сервера. |
| `bool conectando() const` | Возвращает `true`, если выполняется клиентское подключение, которое ещё не завершило вход. |
| `bool estaConectado() const` | Возвращает `true`, если подключён как клиент внутри партии. |
| `bool enPartida() const` | Возвращает `true`, если является сервером или подключённым клиентом. |
| `int miId() const` | Возвращает собственный id игрока: 0 для сервера, 1 и более для клиентов или -1 без игры. |
| `std::vector<int> jugadores() const` | Возвращает id игроков в игре, сначала запрашивая общее количество, а затем заполняя вектор. |
| `float ping(int jugador=0) const` | Возвращает время приёма-передачи в миллисекундах с указанным игроком (на клиенте — с сервером) или -1, если оно неизвестно или сервисов нет. |
| `float perdida(int jugador=0) const` | Возвращает долю потерянных пакетов (от 0 до 1) с указанным игроком или 0, если сервисов нет. |
| `MotivoRed ultimoMotivo() const` | Возвращает причину последнего разрыва или сбоя подключения или `MotivoRed::Ninguno`. |
| `bool enviar(int jugador,const std::string & tipo,const EscritorMensaje & m,CanalRed canal=CanalRed::EnOrden) const` | Отправляет указанному игроку собранное сообщение с заданными типом и каналом. Возвращает `false`, если отправить не удалось. |
| `bool enviar(int jugador,const std::string & tipo,const void * datos,int tam,CanalRed canal=CanalRed::EnOrden) const` | Отправляет указанному игроку `tam` байт из `datos` с заданными типом и каналом; игрок -1 означает отправку всем с сервера или серверу с клиента. Возвращает `false`, если отправить не удалось. |
| `bool enviarATodos(const std::string & tipo,const EscritorMensaje & m,CanalRed canal=CanalRed::EnOrden) const` | Отправляет сообщение всем игрокам, если является сервером, или серверу, если является клиентом. Возвращает `false`, если отправить не удалось. |
| `bool recibir(int & jugador,std::string & tipo,std::vector<std::uint8_t> & datos) const` | Извлекает следующее сообщение, которое не взял ни один слушатель, и записывает игрока, тип и байты в выходные параметры, предварительно запрашивая его размер. Возвращает `false`, если сообщений нет. |
| `int alRecibir(const std::string & tipo,std::function<void (int jugador,LectorMensaje & mensaje)> f) const` | Регистрирует функцию, получающую игрока-отправителя и `LectorMensaje` для каждого сообщения указанного типа. Возвращает id для `quitarOyente` или 0 в случае неудачи. |
| `int alConectarJugador(std::function<void (int jugador)> f) const` | На сервере регистрирует функцию, вызываемую с id каждого входящего игрока. Возвращает id слушателя или 0 в случае неудачи. |
| `int alDesconectarJugador(std::function<void (int jugador,MotivoRed motivo)> f) const` | На сервере регистрирует функцию, вызываемую с id и причиной, когда игрок уходит. Возвращает id слушателя или 0 в случае неудачи. |
| `int alConectarse(std::function<void ()> f) const` | На клиенте регистрирует функцию, вызываемую по завершении входа в игровую сессию. Возвращает id слушателя или 0 в случае неудачи. |
| `int alFallarConexion(std::function<void (MotivoRed motivo)> f) const` | На клиенте регистрирует функцию, вызываемую с причиной, когда войти в игровую сессию не удалось. Возвращает id слушателя или 0 в случае неудачи. |
| `int alPerderConexion(std::function<void (MotivoRed motivo)> f) const` | На клиенте регистрирует функцию, вызываемую с причиной при разрыве уже установленного соединения. Возвращает id слушателя или 0 в случае неудачи. |
| `int alPedirEntrada(std::function<bool (int jugador,const std::string & texto)> f) const` | На сервере регистрирует функцию, получающую игрока и текст входа желающего присоединиться; если она возвращает `false`, вход отклоняется. Возвращает id слушателя или 0 в случае неудачи. |
| `bool quitarOyente(int id) const` | Удаляет сетевого слушателя с этим id. Возвращает `false`, если его не было. |
| `bool cambiarEscenaParaTodos(const std::string & escena) const` | С сервера переключает на указанную сцену вместе со всеми игроками; входящие позже сразу попадают в неё, а сообщения ожидают скриптов новой сцены, пока она загружается (требуется v22). Возвращает `false`, если запрос не принят. |
| `int alEscenaListaEnTodos(std::function<void (const std::string & escena)> f) const` | На сервере регистрирует функцию, вызываемую с именем сцены, когда все игроки завершили её загрузку (требуется v22). Возвращает id слушателя или 0 в случае неудачи. |
| `int suscribir(int aviso,const std::string & tipo,std::function<void (AvisoRedScript &)> f) const` | Создаёт `Oyente` в куче и регистрирует его через `redSuscribir` для заданных уведомления и типа сообщения; движок берёт на себя его освобождение. Возвращает id или 0, если функция пуста или сервисов нет. |

#### `struct MotorScript::Red::Oyente`

Адаптер, хранящий в куче `std::function` сетевого слушателя и предоставляющий `llamar` и `liberar` для C-интерфейса сервисов.

| Функция | Описание |
|---|---|
| `static void llamar(void * d,AvisoRedScript * a)` | Вызывает функцию слушателя, на который указывает `d`, с полученным сетевым уведомлением. |
| `static void liberar(void * d)` | Уничтожает `Oyente`, на который указывает `d`. |

### [`Behaviour/ScriptAudioHandles.h`](../../FunshiEngineGL/src/Behaviour/ScriptAudioHandles.h)

#### `class ScriptAudioHandles`

Список handle звуков, запущенных скриптами, позволяющий удалять их по одному и останавливать все сразу с помощью функции остановки, предоставленной вызывающей стороной.

| Функция | Описание |
|---|---|
| `void registrar(int handle)` | Добавляет handle в список, если он больше или равен 0. |
| `void retirar(int handle)` | Удаляет из списка все вхождения handle. |
| `template<typename Detener> void detenerTodos(Detener && detener)` | Вызывает `detener` для каждого зарегистрированного хэндла и очищает список. |

### [`Behaviour/ScriptGameObject.h`](../../FunshiEngineGL/src/Behaviour/ScriptGameObject.h)

#### `struct MotorScript::ApiScriptGameObject`

Таблица указателей на функции, которую движок передаёт каждому скрипту для работы с `GameObject` (имя, локальное и глобальное преобразование, физика `RigidBody`, теги, частицы, аниматоры, спрайты, камеры, материалы, ландшафт, кости и вершины меша) без компоновки библиотеки скрипта с движком. Поля добавляются только в конец, а последнее поле `version` позволяет скриптам проверять, какие функции существуют.

#### `struct MotorScript::AvisoRedScript`

Данные, получаемые сетевым слушателем: код уведомления (от 1 до 8), участвующий игрок, причина разрыва и, в зависимости от уведомления, тип, байты, размер и канал сообщения, текст входа или сцена, а также индикатор `aceptar`, который слушатель `PedirEntrada` устанавливает в `false` для отклонения. Указатели действительны только во время вызова.

#### `struct MotorScript::AvisoEscenaScript`

Данные, получаемые слушателем сцены через C-интерфейс: уведомление (1 `CargarEscena`, 2 `DescargarEscena`), сцена, которая открылась или покидается, и другая участвующая сцена. Строки действительны только во время вызова.

#### `struct MotorScript::FiltroEventoScriptC`

Фильтр подписки на глобальную шину событий в C-интерфейсе: имя события (обязательно), необязательный объект, необязательные теги участников коллизии и необязательный ключ, предотвращающий дубликаты для экземпляра скрипта.

#### `struct MotorScript::EventoScriptC`

Событие, доставляемое слушателю глобальной шины в C-интерфейсе: имя, источник (1 — движок, 2 — пользовательское), текстовая нагрузка, отправитель и, для коллизий, тип контакта, объекты, коллайдеры, id, имена, теги, точка, нормаль, импульс и признак сенсора. Строки действительны только во время вызова.

#### `struct MotorScript::ScriptServices`

Таблица указателей на функции с сервисами сцены для скриптов: аудио и музыка, поиск и создание объектов, ввод с клавиатуры, мыши и действия, физика и raycast, префабы, веб- и нативные интерфейсы, сеть, сцены, игровые данные, фоновые задачи, события, экранные эффекты, навигация, окно и экран загрузки. Расширяется только добавлением полей в конец, а её поле `version` позволяет скриптам проверять доступность каждой группы.

#### `struct MotorScript::ServiciosEscenasScript`

Набор callback-ов с непрозрачным `contexto`, который `GameScene` предоставляет при входе в режим Play, чтобы сервисы скриптов могли запрашивать смену сцены, получать текущую сцену и список сцен и переносить или сохранять объекты между сценами. Возвращаемые строки действительны до следующей смены сцены.

#### `struct MotorScript::EstadoPantallaCarga`

Общее состояние экрана загрузки между скриптами, `GameScene` и главным циклом: включён ли он и виден ли, путь к изображению, текст (по умолчанию `Cargando...`) и цвет фона RGBA.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `const ApiScriptGameObject * tablaApi()` | Возвращает статическую таблицу `ApiScriptGameObject` (версия 19), которую движок внедряет в скрипты, где каждая функция обёрнута `GuardiaHiloScript`, чтобы действовать только из главного потока, кроме `imprimirConsola`, которую можно вызывать из любого потока. |
| `const ScriptServices * tablaServicios()` | Возвращает статическую таблицу `ScriptServices` (версия 32), которую движок внедряет в скрипты; почти все её функции обёрнуты `GuardiaHiloScript` и действуют только из главного потока, тогда как функции задач можно вызывать из любого потока. |
| `void inyectarServiciosScript(AudioEngine * audio,SceneRegistry * escena,InputScripts * input,PhysicsEngine * fisica=nullptr,EditorController * editor=nullptr,EstadoInterfaces * interfaces=nullptr,SistemaParticulas * particulas=nullptr,bool (* fijarCamara)(void * contexto,GameObject * camara)=nullptr,void * contextoCamara=nullptr)` | Подключает сервисы скриптов к подсистемам сцены (аудио, реестр, ввод, физика, редактор, интерфейсы, частицы и callback камеры). При отключении с нулевыми аудио, сценой и вводом останавливает звуки скриптов и снимает экранные эффекты; без сцены отбрасывает запросы объектов и навигационную сетку. |
| `void inyectarEscenasScript(const ServiciosEscenasScript * servicios)` | Копирует callback сцен, которые будут использовать сервисы скриптов; при `nullptr` отключает их. |
| `void procesarPeticionesObjetos()` | Применяет в конце кадра накопленные скриптами запросы: вставляет новые объекты (регистрируя их `RigidBody` в физике), добавляет ожидающие компоненты, соблюдая, что коллайдер должен быть один, а тело требует коллайдер, и уничтожает помеченные объекты. Без редактора или сцены отбрасывает все запросы. Новые объекты вставляются в пакетном режиме: плоское представление сцены перестраивается один раз, до применения компонентов и удалений. Родители, целевые объекты и объекты для уничтожения разрешаются по их `ObjetoHandle`: запрос, объект которого был удалён раньше, не применяется, даже если его адрес занял другой объект. |
| `void esperarGuardadosUsuarioPendientes()` | Блокирует вызывающий поток, пока счётчик выполняющихся асинхронных сохранений не достигнет 0; используется при остановке Play и перед остановкой общего пула. |
| `bool cierreJuegoSolicitado()` | Возвращает, запросил ли скрипт закрытие игры, не потребляя запрос. |
| `bool consumirSolicitudCierreJuego()` | Возвращает, был ли запрос на закрытие игры, и удаляет его в той же атомарной операции. |
| `void fijarDeltaTimeSinEscala(float dt)` | Атомарно сохраняет длительность последнего кадра без масштаба для чтения скриптами. |
| `float obtenerEscalaTiempo()` | Возвращает глобальный масштаб времени, считанный атомарно. |
| `void fijarEscalaTiempoMotor(float escala)` | Сохраняет глобальный масштаб времени, ограниченный диапазоном от 0 до 10; неконечное значение устанавливает его в 1. |
| `const EstadoPantallaCarga & estadoPantallaCarga()` | Возвращает ссылку на общее состояние экрана загрузки. |
| `void fijarPantallaCargaVisibleMotor(bool visible)` | Помечает экран загрузки как видимый или скрытый; используется движком во время загрузки сцены. |
| `void reiniciarEstadoRuntimeV32()` | Сбрасывает общее состояние выполнения скриптов: удаляет запрос на закрытие, возвращает масштаб времени к 1, а немасштабированную дельту к 0, восстанавливает экран загрузки по умолчанию и снимает отметку изменённого окна. |
| `void capturarEstadoVentanaEditor()` | При входе в режим Play сохраняет копию размера, полноэкранного режима и вертикальной синхронизации окна (и значений в памяти при отсутствии окна) и сбрасывает отметку изменения окна. |
| `void restaurarEstadoVentanaEditorSiModificada()` | Если какой-либо скрипт изменил окно во время Play, восстанавливает состояние окна, захваченное при входе, и значения в памяти; если изменений не было, ничего не делает. |

### [`Behaviour/ScriptGameObject.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObject.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `float posicionEje(const void * objeto,int eje)` | Возвращает компоненту `eje` (0 — X, 1 — Y, 2 — Z) локальной позиции `Transform` объекта или 0, если объект нулевой или у него нет `Transform`. |
| `Transform * transformDe(void * objeto)` | Возвращает компонент `Transform` указанного `GameObject` или `nullptr`, если указатель нулевой или компонента нет. |
| `void sincronizarFisicaSubarbol(Entity * raiz)` | Рекурсивно обходит сущность и её потомков и для каждого `RigidBody` копирует трансформацию объекта в физическое тело с помощью `syncGameObjectToPhysics`. |
| `void fijarPosicion(void * objeto,float x,float y,float z)` | Задаёт локальную позицию объекта, если она отличается от текущей более чем на 1e-6, и синхронизирует с физикой тела объекта и его потомков. |
| `void fijarEscala(void * objeto,float x,float y,float z)` | Задаёт локальный масштаб объекта, если он отличается от текущего более чем на 1e-6, и синхронизирует с физикой тела объекта и его потомков. |
| `void fijarRotacionEjes(void * objeto,float angulo,float x,float y,float z)` | Задаёт локальное вращение объекта как угол в радианах (преобразуемый в градусы) вокруг оси (x, y, z), если оно меняется, и синхронизирует с физикой поддерево объекта. |
| `void fijarRotacionCuaternionObjeto(void * objeto,float x,float y,float z,float w)` | Нормализует кватернион (x, y, z, w), преобразует его в угол и ось и применяет с помощью `fijarRotacionEjes`; игнорирует неконечные компоненты и использует тождественное вращение, если норма или угол почти нулевые. |
| `void fijarRotacionEulerObjeto(void * objeto,float pitchRad,float yawRad,float rollRad)` | Преобразует углы Эйлера в радианах (тангаж, рыскание, крен) в кватернион во внутреннем порядке Y-X-Z и применяет его к объекту; игнорирует неконечные значения. |
| `bool fijarVelocidadHorizontal(void * objeto,float x,float z)` | Задаёт мировую скорость `RigidBody` объекта по осям X и Z. Возвращает `false`, если у объекта нет тела или тело отклоняет операцию. |
| `bool saltar(void * objeto,float velocidad)` | Применяет прыжок с заданной вертикальной скоростью к `RigidBody` объекта, только если тело стоит на опоре. Возвращает `false`, если у объекта нет тела или он не может прыгнуть. |
| `RigidBody * cuerpoDe(const void * objeto)` | Возвращает `RigidBody` объекта, на который указывает указатель, или `nullptr`, если указатель равен null или у объекта нет физического тела. |
| `float masaObjeto(const void * objeto)` | Возвращает массу `RigidBody` объекта или 0, если у него нет тела. |
| `bool fijarMasaObjeto(void * objeto,float masa)` | Задаёт массу `RigidBody` объекта. Возвращает `false`, если тела нет или значение отклонено. |
| `bool usaGravedadObjeto(const void * objeto)` | Возвращает `true`, если `RigidBody` объекта использует гравитацию; `false`, если тела нет. |
| `bool fijarUsoGravedadObjeto(void * objeto,bool usar)` | Включает или выключает гравитацию `RigidBody` объекта. Возвращает `false`, если тела нет. |
| `float escalaGravedadObjeto(const void * objeto)` | Возвращает коэффициент масштаба гравитации `RigidBody` объекта или 0, если у него нет тела. |
| `bool fijarEscalaGravedadObjeto(void * objeto,float escala)` | Задаёт коэффициент масштаба гравитации `RigidBody` объекта. Возвращает `false`, если тела нет или значение отклонено. |
| `float friccionObjeto(const void * objeto)` | Возвращает трение `RigidBody` объекта или 0, если тела нет. |
| `bool fijarFriccionObjeto(void * objeto,float friccion)` | Задаёт трение `RigidBody` объекта. Возвращает `false`, если тела нет или значение отклонено. |
| `bool freezeEje(const void * objeto,int eje,bool rotacion)` | Возвращает, заморожено ли у указанной оси `RigidBody` вращение (при истинном `rotacion`) или позиция; `false`, если тела нет. |
| `bool fijarFreeze(void * objeto,bool x,bool y,bool z,bool rotacion)` | Замораживает или освобождает по осям вращение (при истинном `rotacion`) или позицию `RigidBody` объекта. Возвращает `false`, если тела нет. |
| `const char * etiquetaObjeto(const void * objeto)` | Возвращает тег объекта как строку C, действительную, пока объект существует, или пустую строку, если указатель равен null. |
| `bool tieneEtiqueta(const void * objeto,const char * etiqueta)` | Возвращает `true`, если объект существует и его тег равен указанному; `false`, если тег нулевой или пустой. |
| `void * objetoDeCollider(const void * collider)` | Возвращает `GameObject`, владеющий указываемым `Collider`, или `nullptr`, если коллайдер нулевой. |
| `float rotacionEje(void * objeto,int indice)` | Возвращает компонент `indice` вращения «угол-ось» `Transform`: индекс 0 — угол, преобразованный в радианы, а 1–3 — компоненты оси; 0, если `Transform` нет. |
| `float escalaEje(void * objeto,int indice)` | Возвращает компоненту `indice` локального масштаба `Transform` или 1, если у объекта нет `Transform`. |
| `void imprimirConsola(const char * texto)` | Выводит текст в `std::cout` с префиксом `[script]` и переводом строки, не сбрасывая буфер, и регистрирует его как диагностическое событие уровня «информация» модуля `Script`; игнорирует нулевые тексты. |
| `EmisorParticulas * emisorDe(const void * objeto)` | Возвращает компонент `EmisorParticulas` объекта или `nullptr`, если его нет. |
| `bool emisorActivoObjeto(const void * objeto)` | Возвращает `true`, если эмиттер частиц объекта активен; `false`, если эмиттера нет. |
| `bool emisorEstablecerActivoObjeto(void * objeto,bool activo)` | Включает или выключает эмиттер частиц объекта. Возвращает `false`, если эмиттера нет. |
| `bool emisorFijarTasaObjeto(void * objeto,int cantidadPorSegundo)` | Задаёт количество частиц, испускаемых в секунду, ограничивая отрицательные значения нулём. Возвращает `false`, если у объекта нет эмиттера. |
| `bool emisorEmitirRafagaObjeto(void * objeto,int cantidad)` | Немедленно испускает `cantidad` частиц во внедрённой системе частиц из глобальной позиции и вращения объекта. Возвращает `true`, если испущена хотя бы одна; `false`, если отсутствует эмиттер, система или глобальная трансформация либо количество не положительно. |
| `Animador2D * animador2DDe(void * objeto)` | Возвращает компонент `Animador2D` объекта или `nullptr`, если его нет. |
| `bool animador2DFijarRangoObjeto(void * objeto,int primerFrame,int ultimoFrame,float fps,bool bucle)` | Настраивает `Animador2D` объекта с диапазоном кадров (первый кадр ограничен снизу значением 0), fps и зацикливанием и применяет текущий кадр к объекту. Возвращает `false`, если аниматора нет или `fps` не является конечным положительным числом. |
| `bool animador2DReproducirObjeto(void * objeto,bool reproduciendo)` | Воспроизводит или приостанавливает `Animador2D` объекта и применяет текущий кадр. Возвращает `false`, если аниматора нет. |
| `bool animador2DReiniciarObjeto(void * objeto)` | Сбрасывает `Animador2D` объекта на первый кадр и применяет его. Возвращает `false`, если аниматора нет. |
| `bool spriteFijarTinteObjeto(void * objeto,float r,float g,float b,float a)` | Устанавливает оттенок RGBA `SpriteRenderer` объекта. Возвращает `false`, если спрайта нет или какой-либо компонент не конечен. |
| `bool spriteFijarFlipXObjeto(void * objeto,bool flip)` | Включает или отключает горизонтальное отражение `SpriteRenderer` объекта. Возвращает `false`, если спрайта нет. |
| `bool spriteFijarTexturaObjeto(void * objeto,const char * ruta)` | Назначает `SpriteRenderer` текстуру по заданному пути, преобразованному в абсолютный относительно проекта, или удаляет текстуру, если путь пуст. Возвращает `false`, если спрайта нет или путь нулевой. |
| `bool estaActivoObjeto(const void * objeto)` | Возвращает `true`, если объект активен в иерархии (он и все его предки); `false`, если он равен null. |
| `void propagarDuenoActivoRigidBodies(GameObject * nodo)` | Рекурсивно обходит объект и его потомков и сообщает каждому `RigidBody`, активен ли его владелец в иерархии. |
| `void fijarActivoObjeto(void * objeto,bool activo)` | Включает или выключает объект и распространяет новое состояние активности на `RigidBody` его поддерева. |
| `bool materialFijarDifusoObjeto(void * objeto,float r,float g,float b)` | Задаёт диффузный цвет RGB `Material` объекта. Возвращает `false`, если у него нет материала или какая-либо компонента не конечна. |
| `bool materialFijarEmisionObjeto(void * objeto,float r,float g,float b)` | Задаёт цвет излучения RGB `Material` объекта. Возвращает `false`, если у него нет материала или какая-либо компонента не конечна. |
| `AnimadorTransform * animadorTransformDe(void * objeto)` | Возвращает компонент `AnimadorTransform` объекта или `nullptr`, если его нет. |
| `bool animadorClipObjeto(void * objeto,const char * rutaClip)` | Назначает `AnimadorTransform` клип по заданному пути. Возвращает `true`, если клип загружен или путь пуст; `false`, если аниматора нет, путь null или клип не удалось загрузить. |
| `bool animadorReproducirObjeto(void * objeto)` | Запускает воспроизведение `AnimadorTransform` объекта. Возвращает `false`, если аниматора нет. |
| `bool animadorPausarObjeto(void * objeto)` | Приостанавливает `AnimadorTransform` объекта. Возвращает `false`, если аниматора нет. |
| `bool animadorReiniciarObjeto(void * objeto)` | Сбрасывает `AnimadorTransform` объекта и применяет текущую позу. Возвращает `false`, если аниматора нет. |
| `AnimadorEsqueletico * animadorEsqueleticoDe(void * objeto)` | Возвращает компонент `AnimadorEsqueletico` объекта или `nullptr`, если его нет. |
| `bool esqueletoReproducirClipObjeto(void * objeto,const char * nombreClip,float duracionBlend,bool bucle)` | Воспроизводит в `AnimadorEsqueletico` клип с этим именем со смешиванием длительностью `duracionBlend` секунд и необязательным зацикливанием. Возвращает `false`, если аниматора нет или имя равно null. |
| `bool esqueletoFijarVelocidadObjeto(void * objeto,float velocidad)` | Задаёт скорость воспроизведения `AnimadorEsqueletico`. Возвращает `false`, если аниматора нет или скорость отрицательна или не конечна. |
| `bool esqueletoPausarObjeto(void * objeto)` | Приостанавливает `AnimadorEsqueletico` объекта. Возвращает `false`, если аниматора нет. |
| `bool esqueletoReanudarObjeto(void * objeto)` | Возобновляет `AnimadorEsqueletico` объекта. Возвращает `false`, если аниматора нет. |
| `bool camaraFijarFovObjeto(void * objeto,float fovGrados)` | Устанавливает поле зрения в градусах для `CameraComponent` объекта с ограничением от 5 до 140. Возвращает `false`, если камеры нет или значение не конечно. |
| `float camaraObtenerFovObjeto(const void * objeto)` | Возвращает поле зрения в градусах камеры объекта или 45, если камеры нет. |
| `bool camaraFijarNearPlaneObjeto(void * objeto,float nearPlane)` | Устанавливает ближнюю плоскость камеры объекта с ограничением от 0,001 до 50. Возвращает `false`, если камеры нет или значение не конечно. |
| `float camaraObtenerNearPlaneObjeto(const void * objeto)` | Возвращает ближнюю плоскость камеры объекта или 0,1, если камеры нет. |
| `bool modeloFijarCapaDibujoObjeto(void * objeto,int capa)` | Задаёт слой отрисовки `Model` объекта (0 — мир, 1 — передний план, 2 — 3D-наложение), ограничивая значение диапазоном от 0 до 2. Возвращает `false`, если модели нет. |
| `int modeloObtenerCapaDibujoObjeto(const void * objeto)` | Возвращает слой отрисовки `Model` объекта или 0, если модели нет. |
| `bool camaraFijarNearPrimerPlanoObjeto(void * objeto,float nearPlane)` | Устанавливает ближнюю плоскость, используемую для слоя переднего плана камеры объекта. Возвращает `false`, если камеры нет или значение не конечно. |
| `float camaraObtenerNearPrimerPlanoObjeto(const void * objeto)` | Возвращает ближнюю плоскость переднего плана камеры объекта или 0,005, если камеры нет. |
| `bool camaraFijarFovPrimerPlanoObjeto(void * objeto,float fovGrados)` | Устанавливает поле зрения в градусах, используемое для слоя переднего плана камеры объекта. Возвращает `false`, если камеры нет или значение не конечно. |
| `float camaraObtenerFovPrimerPlanoObjeto(const void * objeto)` | Возвращает поле зрения переднего плана камеры объекта или 60, если камеры нет. |
| `void fijarEtiquetaObjeto(void * objeto,const char * etiqueta)` | Назначает тег объекту; нулевой указатель назначает пустой тег. |
| `bool rigidBodyFijarActivoObjeto(void * objeto,bool activo)` | Включает или отключает `RigidBody` объекта. Возвращает `false`, если у объекта нет тела. |
| `bool rigidBodyEstaActivoObjeto(const void * objeto)` | Возвращает `true`, если `RigidBody` объекта активен; `false`, если у объекта нет тела. |
| `bool materialRegionFijarDifusoObjeto(void * objeto,const char * region,float r,float g,float b)` | Задаёт диффузный цвет материала указанной области компонента `Materiales`. Возвращает `false`, если компонент отсутствует, область нулевая или не существует. |
| `bool materialRegionFijarEmisionObjeto(void * objeto,const char * region,float r,float g,float b)` | Задаёт цвет излучения материала указанной области компонента `Materiales`. Возвращает `false`, если компонент отсутствует, область нулевая или не существует. |
| `bool terrenoYMundoALocal(const void * objeto,float wx,float wz,const Terreno * & terrenoOut,glm::mat4 & modeloOut,glm::vec3 & localOut)` | Получает `Terreno` объекта, его глобальную матрицу модели и мировую точку (wx, 0, wz), преобразованную в локальные координаты, записывая их в выходные параметры. Возвращает `false`, если у объекта нет ландшафта с данными, координаты не конечны или матрица необратима. |
| `float terrenoObtenerAlturaObjeto(const void * objeto,float x,float z)` | Возвращает высоту ландшафта объекта в мировых координатах в мировой точке (x, z) или 0, если вычислить её невозможно. |
| `bool terrenoObtenerNormalObjeto(const void * objeto,float x,float z,float * outNx,float * outNy,float * outNz)` | Записывает в выходные указатели нормализованную мировую нормаль ландшафта объекта в мировой точке (x, z), используя (0, 1, 0), если она вырождена. Возвращает `false`, если вычислить её невозможно. |
| `bool terrenoEsHuecoObjeto(const void * objeto,float x,float z)` | Возвращает `true`, если в ландшафте объекта есть дыра в мировой точке (x, z); `false`, если её нет или вычислить это невозможно. |
| `int terrenoObtenerCapaDominanteObjeto(const void * objeto,float x,float z)` | Возвращает индекс доминирующего текстурного слоя ландшафта объекта в мировой точке (x, z) или -1, если вычислить его невозможно. |
| `bool animSetBoolObjeto(void * objeto,const char * parametro,bool valor)` | Устанавливает указанный логический параметр в каждом аниматоре объекта (`Animador2D`, `AnimadorTransform`, `AnimadorEsqueletico`). Возвращает `true`, если хотя бы один его получил. |
| `bool animSetIntObjeto(void * objeto,const char * parametro,int valor)` | Устанавливает указанный целочисленный параметр в каждом аниматоре объекта. Возвращает `true`, если хотя бы один его получил; `false`, если имя пусто или аниматоров нет. |
| `bool animSetFloatObjeto(void * objeto,const char * parametro,float valor)` | Устанавливает указанный вещественный параметр в каждом аниматоре объекта. Возвращает `true`, если хотя бы один его получил; `false`, если имя пусто, значение не конечно или аниматоров нет. |
| `bool animTriggerObjeto(void * objeto,const char * parametro)` | Активирует указанный триггер в каждом аниматоре объекта. Возвращает `true`, если хотя бы один его получил. |
| `const char * animEstadoActualObjeto(const void * objeto)` | Возвращает имя текущего состояния графа анимации первого аниматора с графом (`Animador2D`, `AnimadorTransform` или `AnimadorEsqueletico`), хранящееся в локальном для потока buffer; пустая строка, если таких нет. |
| `auto tablaApi_PosicionX(const void * o)` | Элемент таблицы API, возвращающий координату X локальной позиции объекта. |
| `auto tablaApi_PosicionY(const void * o)` | Элемент таблицы API, возвращающий координату Y локальной позиции объекта. |
| `auto tablaApi_PosicionZ(const void * o)` | Элемент таблицы API, возвращающий координату Z локальной позиции объекта. |
| `auto tablaApi_RotacionAngulo(const void * o)` | Элемент таблицы API, возвращающий угол локального вращения объекта в радианах. |
| `auto tablaApi_RotacionEjeX(const void * o)` | Элемент таблицы API, возвращающий компонент X оси локального вращения объекта. |
| `auto tablaApi_RotacionEjeY(const void * o)` | Элемент таблицы API, возвращающий компонент Y оси локального вращения объекта. |
| `auto tablaApi_RotacionEjeZ(const void * o)` | Элемент таблицы API, возвращающий компонент Z оси локального вращения объекта. |
| `float posicionGlobalEje(const void * objeto,int eje)` | Возвращает компоненту `eje` глобальной позиции объекта или 0, если он нулевой или у него нет глобального преобразования. |
| `float tablaApi_PosicionGlobalX(const void * o)` | Элемент таблицы API, возвращающий координату X глобальной позиции объекта. |
| `float tablaApi_PosicionGlobalY(const void * o)` | Элемент таблицы API, возвращающий координату Y глобальной позиции объекта. |
| `float tablaApi_PosicionGlobalZ(const void * o)` | Элемент таблицы API, возвращающий координату Z глобальной позиции объекта. |
| `void adelanteGlobalObjeto(const void * objeto,float * outX,float * outY,float * outZ)` | Записывает в выходные указатели нормализованное направление вперёд (локальное -Z) объекта в мировых координатах; при отсутствии объекта или преобразования записывает (0, 0, -1). |
| `bool emisorFijarDireccionObjeto(void * objeto,float x,float y,float z)` | Задаёт направление испускания эмиттера частиц объекта. Возвращает `false`, если эмиттера нет. |
| `bool socketFijarHuesoObjeto(void * objeto,const char * nombreHueso)` | Назначает компоненту `SocketHueso` объекта имя кости, к которой он прикрепляется (пустое, если нулевое). Возвращает `false`, если у объекта нет этого компонента. |
| `bool esqueletoPosicionHuesoObjeto(const void * objeto,const char * nombreHueso,float * outX,float * outY,float * outZ)` | Записывает в выходные указатели мировую позицию указанной кости `AnimadorEsqueletico` объекта. Возвращает `false`, если имя пусто, аниматора нет или кость не существует. |
| `bool esqueletoTransformHuesoObjeto(const void * objeto,const char * nombreHueso,float * outPos3,float * outQuat4)` | Записывает мировую позицию (3 значения) и вращение в виде нормализованного кватерниона x, y, z, w (4 значения) указанной кости, убирая масштаб из матрицы. Возвращает `false`, если имя пусто, скелетного аниматора нет или кость не существует. |
| `bool animadorFijarIgnorarRootMotionObjeto(void * objeto,bool ignorar)` | Указывает `AnimadorEsqueletico` объекта, нужно ли игнорировать корневое движение анимаций. Возвращает `false`, если аниматора нет. |
| `bool animadorIgnoraRootMotionObjeto(const void * objeto)` | Возвращает `true`, если `AnimadorEsqueletico` объекта игнорирует корневое движение; `false`, если не игнорирует или аниматора нет. |
| `bool animadorFijarHuesosOcultosObjeto(void * objeto,const char * listaComas)` | Назначает `AnimadorEsqueletico` список скрытых костей через запятую (пустой, если null). Возвращает `false`, если аниматора нет. |
| `bool animadorFijarOcultarHuesosEnSombrasObjeto(void * objeto,bool ocultar)` | Указывает `AnimadorEsqueletico`, скрываются ли скрытые кости также при отрисовке теней. Возвращает `false`, если аниматора нет. |
| `auto tablaApi_EscalaX(const void * o)` | Элемент таблицы API, возвращающий локальный масштаб объекта по X. |
| `auto tablaApi_EscalaY(const void * o)` | Элемент таблицы API, возвращающий локальный масштаб объекта по Y. |
| `auto tablaApi_EscalaZ(const void * o)` | Элемент таблицы API, возвращающий локальный масштаб объекта по Z. |
| `auto tablaApi_PosicionCongelada(const void * o,int eje)` | Элемент таблицы API, возвращающий, заморожена ли позиция `RigidBody` по заданной оси. |
| `auto tablaApi_FijarFreezePosicion(void * o,bool x,bool y,bool z)` | Элемент таблицы API, замораживающий или освобождающий по оси позицию `RigidBody` объекта. Возвращает `false`, если тела нет. |
| `auto tablaApi_RotacionCongelada(const void * o,int eje)` | Элемент таблицы API, возвращающий, заморожено ли вращение `RigidBody` по заданной оси. |
| `auto tablaApi_FijarFreezeRotacion(void * o,bool x,bool y,bool z)` | Элемент таблицы API, замораживающий или освобождающий по оси вращение `RigidBody` объекта. Возвращает `false`, если тела нет. |
| `bool modeloBoundsLocalObjeto(const void * objeto,float * minX,float * minY,float * minZ,float * maxX,float * maxY,float * maxZ)` | Записывает в выходные указатели минимальную и максимальную точки локального ограничивающего бокса `Model` объекта. Возвращает `false`, если модели нет или бокс недоступен. |
| `bool rigidBodyAplicarImpulsoObjeto(void * objeto,float x,float y,float z)` | Применяет линейный импульс к центру `RigidBody` объекта. Возвращает `false`, если у объекта нет тела или тело отклоняет импульс. |
| `bool rigidBodyAplicarImpulsoEnPuntoObjeto(void * objeto,float ix,float iy,float iz,float px,float py,float pz)` | Применяет импульс (ix, iy, iz) в точке (px, py, pz) в мировых координатах к `RigidBody` объекта. Возвращает `false`, если у объекта нет тела или тело отклоняет импульс. |
| `bool rigidBodyAplicarTorqueObjeto(void * objeto,float x,float y,float z)` | Применяет крутящий момент к `RigidBody` объекта. Возвращает `false`, если у объекта нет тела или тело отклоняет его. |
| `bool rigidBodyFijarVelocidadLinealObjeto(void * objeto,float x,float y,float z)` | Устанавливает линейную скорость `RigidBody` объекта. Возвращает `false`, если у объекта нет тела или тело её отклоняет. |
| `bool rigidBodyObtenerVelocidadLinealObjeto(const void * objeto,float * outX,float * outY,float * outZ)` | Записывает в выходные указатели линейную скорость `RigidBody` объекта. Возвращает `false`, если у объекта нет тела или её не удалось прочитать. |
| `bool rigidBodyFijarVelocidadAngularObjeto(void * objeto,float x,float y,float z)` | Устанавливает угловую скорость `RigidBody` объекта. Возвращает `false`, если у объекта нет тела или тело её отклоняет. |
| `bool rigidBodyObtenerVelocidadAngularObjeto(const void * objeto,float * outX,float * outY,float * outZ)` | Записывает в выходные указатели угловую скорость `RigidBody` объекта. Возвращает `false`, если у объекта нет тела или её не удалось прочитать. |
| `bool materialFijarOpacidadObjeto(void * objeto,float opacidad)` | Задаёт непрозрачность `Material` объекта. Возвращает `false`, если у него нет материала или значение не конечно. |
| `bool materialFijarModoTransparenciaObjeto(void * objeto,int modo,float umbralRecorte)` | Задаёт режим прозрачности `Material` (0 — непрозрачный, 1 — альфа-отсечение, 2 — прозрачный) и порог альфа-отсечения. Возвращает `false`, если материала нет, режим вне диапазона от 0 до 2 или порог не конечен. |
| `bool materialFijarUvOffsetObjeto(void * objeto,float u,float v)` | Задаёт UV-смещение `Material` объекта. Возвращает `false`, если у него нет материала или какое-либо значение не конечно. |
| `bool materialFijarUvScaleObjeto(void * objeto,float u,float v)` | Задаёт UV-масштаб `Material` объекта. Возвращает `false`, если у него нет материала или какое-либо значение не конечно. |
| `bool materialFijarShaderObjeto(void * objeto,const char * rutaFragment,const char * rutaVertex)` | Назначает `Material` пути к фрагментному и вершинному shader, преобразованные в абсолютные относительно проекта; нулевой или пустой путь восстанавливает стандартный shader движка для этого этапа. Возвращает `false`, если у объекта нет материала. |
| `bool materialRegionFijarOpacidadObjeto(void * objeto,const char * region,float opacidad)` | Задаёт непрозрачность материала указанной области компонента `Materiales`. Возвращает `false`, если область не существует, нулевая или значение не конечно. |
| `bool materialRegionFijarUvOffsetObjeto(void * objeto,const char * region,float u,float v)` | Задаёт UV-смещение материала указанной области компонента `Materiales`. Возвращает `false`, если область не существует, нулевая или какое-либо значение не конечно. |
| `bool materialRegionFijarUvScaleObjeto(void * objeto,const char * region,float u,float v)` | Задаёт UV-масштаб материала указанной области компонента `Materiales`. Возвращает `false`, если область не существует, нулевая или какое-либо значение не конечно. |
| `int modeloCantidadVerticesObjeto(const void * objeto)` | Возвращает количество вершин `Model` объекта или 0, если модели нет. |
| `int modeloLeerVerticesObjeto(const void * objeto,float * outXyz,int maxVertices)` | Копирует до `maxVertices` позиций XYZ `Model` объекта в `outXyz` и возвращает скопированное количество; 0, если модель отсутствует, буфер нулевой или `maxVertices` не положительно. |
| `bool modeloActualizarVerticesObjeto(void * objeto,const float * xyz,int cantidadVertices,bool recalcularNormales)` | Заменяет локальные позиции вершин `Model` объекта значениями из `xyz`, клонируя общий меш при необходимости, пересчитывая нормали по запросу и повторно загружая его на GPU. Возвращает `false`, если модель отсутствует, буфер нулевой, количество не положительно или модель отклоняет обновление. |

### [`Behaviour/ScriptGameObjectDetalle.h`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectDetalle.h)

#### `struct MotorScript::ScriptGameObjectDetalle::AltaPendiente`

Объект, созданный скриптом и ожидающий добавления в сцену в конце кадра: владеет новым `GameObject` и хранит `ObjetoHandle` родителя, под которым он будет вставлен, — объекта сцены или более ранней записи той же очереди; если при обработке handle не разрешается, объект попадает в корень.

#### `struct MotorScript::ScriptGameObjectDetalle::ComponentePendiente`

Компонент, добавленный скриптом и ожидающий применения в конце кадра: целевой `GameObject`, его `ObjetoHandle` и компонент, которым он владеет до этого момента. При обработке применяется, только если handle по-прежнему разрешается в тот же объект.

#### `struct MotorScript::ScriptGameObjectDetalle::BajaPendiente`

Объект, помеченный скриптом для уничтожения в конце кадра: его адрес и его `ObjetoHandle`. При обработке удаляется объект, в который разрешается этот handle, если он ещё в сцене.

#### `struct MotorScript::GuardiaHiloScript`

Шаблонная обёртка для функции из таблиц скриптов: её `llamar` вызывает функцию только из главного потока, а в другом потоке возвращает нейтральное значение возвращаемого типа. Макрос `SOLO_HILO_PRINCIPAL` получает указатель на эту обёртку.

| Функция | Описание |
|---|---|
| `static R llamar(A...args)` | Вызывает обёрнутую функцию с заданными аргументами, если выполнение идёт в главном потоке; в другом потоке не вызывает её и возвращает нейтральное значение (0, `false`, `nullptr` или пустую строку). |

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `const char * nombreDelObjeto(const void * objeto)` | Возвращает имя (`inputName`) указываемого `GameObject` или пустую строку, если указатель нулевой. |
| `inline ObjetoHandle handleDe(const GameObject * objeto)` | Возвращает `ObjetoHandle` объекта или недопустимый handle, если он нулевой. |
| `inline bool mismoObjeto(GameObject * guardado,ObjetoHandle handle,const GameObject * objeto)` | Указывает, совпадает ли живой объект `objeto` с тем, что хранит запрос: тот же адрес и тот же handle. |
| `int serviciosReproducirSonido(const char * ruta,float volumen,bool bucle)` | Воспроизводит аудиофайл `ruta`, разрешённый относительно корня ассетов проекта, если путь относительный, с указанными громкостью и зацикливанием и регистрирует handle среди звуков скриптов. Возвращает handle или -1, если аудиодвижка нет, путь нулевой или воспроизвести не удалось. |
| `int serviciosReproducirSonidoEn(const char * ruta,float x,float y,float z,float volumen,bool bucle)` | Воспроизводит аудиофайл как пространственный звук в мировой позиции (x, y, z) и регистрирует его handle. Возвращает handle или -1, если аудиодвижка нет, путь нулевой или воспроизвести не удалось. |
| `int serviciosReproducirSonidoEnConAtenuacion(const char * ruta,float x,float y,float z,float volumen,bool bucle,float distMin,float rolloff,float distMax)` | Воспроизводит аудиофайл как пространственный звук в (x, y, z) с затуханием, настроенным минимальным расстоянием, коэффициентом спада и максимальным расстоянием, и регистрирует его handle. Возвращает handle или -1, если аудиодвижка нет или путь нулевой. |
| `void serviciosDetenerSonido(int handle)` | Останавливает звук handle в аудиодвижке, если он существует, и удаляет его из списка звуков скриптов. |
| `void serviciosVolumenEfectos(float volumen)` | Устанавливает громкость шины звуковых эффектов, если есть аудиодвижок. |
| `void serviciosFijarVolumenSonido(int handle,float volumen)` | Устанавливает громкость звука handle, если есть аудиодвижок и handle неотрицателен. |
| `void serviciosFijarPosicionSonido(int handle,float x,float y,float z)` | Перемещает пространственный звук handle в позицию (x, y, z), если есть аудиодвижок и handle неотрицателен. |
| `void serviciosFijarAtenuacionSonido(int handle,float distMin,float rolloff,float distMax)` | Изменяет минимальное расстояние, коэффициент спада и максимальное расстояние затухания звука handle, если есть аудиодвижок и handle неотрицателен. |
| `void serviciosCerrarJuego()` | Атомарно устанавливает запрос на закрытие игры, который главный цикл проверяет через `cierreJuegoSolicitado`. |
| `int serviciosVentanaAncho()` | Возвращает ширину окна или сохранённую в памяти ширину, когда окна нет (по умолчанию 1280). |
| `int serviciosVentanaAlto()` | Возвращает высоту окна или сохранённую в памяти высоту, когда окна нет (по умолчанию 720). |
| `bool serviciosVentanaFijarResolucion(int ancho,int alto)` | Изменяет разрешение окна (или значение в памяти, если окна нет) и помечает окно как изменённое в Play. Возвращает `false`, если размер меньше 320x240 или окно отклоняет изменение. |
| `bool serviciosVentanaPantallaCompleta()` | Возвращает, находится ли окно в полноэкранном режиме, или значение в памяти, если окна нет. |
| `bool serviciosVentanaFijarPantallaCompleta(bool activo)` | Включает или отключает полноэкранный режим (или значение в памяти, если окна нет) и помечает окно как изменённое в Play. Возвращает результат окна или `true`, если окна нет. |
| `bool serviciosVentanaVsync()` | Возвращает, активна ли вертикальная синхронизация, или значение в памяти, если окна нет. |
| `bool serviciosVentanaFijarVsync(bool activo)` | Включает или отключает вертикальную синхронизацию (или значение в памяти, если окна нет) и помечает окно как изменённое в Play. Возвращает результат окна или `true`, если окна нет. |
| `void serviciosFijarEscalaTiempo(float escala)` | Устанавливает глобальный масштаб времени через `fijarEscalaTiempoMotor`, который ограничивает его диапазоном от 0 до 10. |
| `float serviciosEscalaTiempo()` | Возвращает текущий глобальный масштаб времени. |
| `float serviciosDeltaTimeSinEscala()` | Возвращает длительность последнего кадра в секундах без масштаба времени, считанную атомарно. |
| `int serviciosCantidadObjetosPorEtiqueta(const char * etiqueta)` | Возвращает количество объектов с этим тегом, не помеченных для уничтожения. |
| `int serviciosCantidadObjetosPorNombre(const char * nombre)` | Возвращает количество объектов с этим именем, не помеченных для уничтожения. |
| `bool serviciosInterfazNativaEstablecerAlfaGrupo(void * interfaz,const char * idWidget,float alfa)` | Устанавливает, с ограничением от 0 до 1, групповую прозрачность указанного элемента или, если id пуст или совпадает с именем Canvas, самого Canvas, добавляя `GrupoUI`, если его нет. Возвращает `false`, если значение не конечно или цель не существует. |
| `float serviciosInterfazNativaAlfaGrupo(const void * interfaz,const char * idWidget)` | Возвращает групповую прозрачность указанного элемента (или Canvas, если id пуст), ограниченную диапазоном от 0 до 1, или 1, если элемент не существует или не имеет `GrupoUI`. |
| `float serviciosInterfazNativaValor(const void * interfaz,const char * idWidget)` | Возвращает значение указанного элемента управления: значение ползунка, 1 или 0 для отмеченного или неотмеченного флажка либо выбранный индекс выпадающего списка; 0, если элемент не существует или не является элементом управления. |
| `bool serviciosInterfazNativaFijarValor(void * interfaz,const char * idWidget,float valor)` | Устанавливает значение указанного элемента управления: для ползунка — с ограничением его диапазоном, для флажка — отмеченным, если 0,5 или больше, а для выпадающего списка — как округлённый и ограниченный индекс. Возвращает `false`, если значение не конечно или элемент не является элементом управления. |
| `bool serviciosInterfazNativaMarcado(const void * interfaz,const char * idWidget)` | Возвращает, отмечен ли `CasillaUI` указанного элемента; `false`, если он не существует. |
| `bool serviciosInterfazNativaFijarMarcado(void * interfaz,const char * idWidget,bool marcado)` | Отмечает или снимает отметку `CasillaUI` указанного элемента. Возвращает `false`, если он не существует. |
| `int serviciosInterfazNativaIndiceSeleccionado(const void * interfaz,const char * idWidget)` | Возвращает выбранный индекс `DesplegableUI` указанного элемента или -1, если он не существует. |
| `bool serviciosInterfazNativaFijarIndiceSeleccionado(void * interfaz,const char * idWidget,int indice)` | Устанавливает выбранный индекс `DesplegableUI`, ограниченный диапазоном вариантов. Возвращает `false`, если у элемента нет выпадающего списка. |
| `bool serviciosInterfazNativaFijarOpciones(void * interfaz,const char * idWidget,const char * opcionesSaltoLinea)` | Заменяет варианты `DesplegableUI` непустыми строками текста (разделёнными переводами строк, с удалением завершающих `\r`) и заново ограничивает выбранный индекс. Возвращает `false`, если выпадающего списка нет или текст нулевой. |
| `bool serviciosInterfazNativaValorCambio(const void * interfaz,const char * idWidget)` | Возвращает, изменилось ли в текущем кадре значение указанного элемента управления Canvas; `false`, если Canvas нет или id нулевой. |
| `void serviciosPantallaCargaFijarActiva(bool activa)` | Включает или отключает экран загрузки в общем состоянии. |
| `void serviciosPantallaCargaFijarImagen(const char * rutaImagen)` | Сохраняет в состоянии экрана загрузки абсолютный путь к изображению, усечённый до 511 символов; нулевой или пустой путь удаляет его. |
| `void serviciosPantallaCargaFijarTexto(const char * texto)` | Сохраняет текст экрана загрузки, усечённый до 255 символов; нулевой указатель оставляет текст пустым. |
| `void serviciosPantallaCargaFijarColorFondo(float r,float g,float b,float a)` | Устанавливает цвет фона RGBA экрана загрузки, ограничивая каждый канал диапазоном от 0 до 1; игнорирует вызов, если какое-либо значение не конечно. |
| `bool serviciosPantallaCargaVisible()` | Возвращает, отображается ли экран загрузки. |
| `bool serviciosReproducirMusica(const char * ruta,float volumen,float fundido)` | Воспроизводит музыкальный трек по пути (относительному к корню ассетов или абсолютному) с указанными громкостью и нарастанием. Возвращает `false`, если аудиодвижка нет, путь нулевой или воспроизвести не удалось. |
| `bool serviciosReproducirMusicaBucle(const char * ruta,float volumen,float fundido,bool bucle)` | Воспроизводит указанный музыкальный трек с громкостью, плавным переходом и необязательным зацикливанием. Возвращает `false`, если аудиодвижка нет, путь нулевой или воспроизвести не удалось. |
| `const char * serviciosMusicaActual()` | Возвращает путь к текущему музыкальному треку, скопированный в локальный для потока буфер, или пустую строку, если аудиодвижка нет или музыка не звучит. |
| `bool serviciosMusicaSonando()` | Возвращает `true`, если звучит музыка; `false`, если аудиодвижка нет. |
| `bool serviciosFijarEfectoPantalla(const char * nombre,float intensidad,float segundos)` | Включает, плавно изменяет или выключает в `EfectosPantalla::global()` эффект, определённый fragment `nombre`, разрешённым относительно корня ассетов, доводя его до указанной интенсивности за `segundos`. Возвращает `false`, если имя нулевое или не является допустимым файлом fragment. |
| `float serviciosEfectoPantalla(const char * nombre)` | Возвращает текущую интенсивность указанного экранного эффекта или 0, если имя нулевое или эффект выключен. |
| `bool serviciosFijarParametroEfectoPantalla(const char * nombre,int indice,float valor)` | Устанавливает один из четырёх параметров (индекс от 0 до 3, компоненты `uParametros` в shader) указанного экранного эффекта. Возвращает `false`, если имя нулевое или рендер отклоняет изменение. |
| `void serviciosQuitarEfectosPantalla()` | Выключает все экранные эффекты `EfectosPantalla::global()`. |
| `void serviciosDetenerMusica(float fundido)` | Останавливает музыку с указанным затуханием, если есть аудиодвижок. |
| `void serviciosVolumenMusica(float volumen)` | Устанавливает громкость шины музыки (от 0 до 1), если есть аудиодвижок. |
| `void * serviciosObjetoPorNombre(const char * nombre)` | Обходит в прямом порядке список объектов реестра сцены и возвращает первый объект с этим именем, не помеченный для уничтожения, или `nullptr`, если сцены нет, имя нулевое или такого объекта нет. |
| `void * serviciosObjetoActivoPorNombre(const char * nombre)` | Возвращает первый в прямом порядке объект с этим именем, активный в иерархии и не помеченный для уничтожения, или `nullptr`, если такого нет. |
| `void * serviciosObjetoPorId(int id)` | Возвращает первый объект линейного представления сцены с этим id, не помеченный для уничтожения, или `nullptr`, если такого нет или сцены нет. При `SceneRegistry::indicePorIdCoincideConVista()` разрешает его через `getObjectByID`, исключая корень и помеченные объекты; иначе обходит линейное представление. |
| `void * serviciosObjetoPorEtiqueta(const char * etiqueta)` | Возвращает первый объект с этим тегом согласно индексу тегов реестра, пропуская помеченные для уничтожения, или `nullptr`, если таких нет. |
| `bool serviciosTeclaSostiene(const char * tecla)` | Возвращает, удерживается ли клавиша (имя GLFW); `false`, если внедрённого ввода нет. |
| `bool serviciosTeclaPresionada(const char * tecla)` | Возвращает, была ли клавиша нажата в текущем кадре; `false`, если внедрённого ввода нет. |
| `bool serviciosTeclaSoltada(const char * tecla)` | Возвращает, была ли клавиша отпущена в текущем кадре; `false`, если внедрённого ввода нет. |
| `float serviciosDeltaMouseX()` | Возвращает накопленное за кадр горизонтальное смещение мыши в пикселях или 0 без внедрённого ввода. |
| `float serviciosDeltaMouseY()` | Возвращает накопленное за кадр вертикальное смещение мыши в пикселях или 0 без внедрённого ввода. |
| `void serviciosFijarGravedadGlobal(float x,float y,float z)` | Устанавливает гравитацию физического мира и также сохраняет её в свойствах открытой сцены, если они существуют. |
| `float serviciosGravedadGlobalEje(int eje)` | Возвращает компонент гравитации физического мира по указанной оси (0 — X, 2 — Z, любое другое — Y); без физического движка возвращает (0, -1, 0). |
| `void * serviciosCrearObjeto(const char * nombre,void * padre)` | Создаёт пустой `GameObject` с запрошенным именем, сделанным уникальным, если оно не нулевое и не пустое, и ставит его в очередь на вставку в конце кадра под `padre` (или корень, если он нулевой или не находится в сцене). Сразу возвращает указатель или `nullptr`, если нет редактора или сцены. |
| `bool serviciosDestruirObjeto(void * objeto)` | Помечает объект для уничтожения в конце кадра, не дублируя отметки. Возвращает `false`, если нет редактора или сцены либо объект не принадлежит сцене. |
| `void * serviciosClonarObjeto(const void * original,void * padre)` | Создаёт глубокую копию объекта вместе с его компонентами и поддеревом, с уникальными именами, и ставит её в очередь на вставку в конце кадра под `padre`. Возвращает корень копии или `nullptr`, если оригинал не находится в сцене, является корнем сцены или копирование не удалось. |
| `bool serviciosAgregarColliderEsfera(void * objeto,float radio)` | Ставит в очередь `EsfereCollider` с заданным радиусом для добавления в конце кадра. Возвращает `false`, если радиус не конечен и не положителен, объект не находится в сцене, не имеет `Transform` или уже имеет коллайдер (или коллайдер в очереди). |
| `bool serviciosAgregarColliderCubo(void * objeto,float radio)` | Ставит в очередь равномерный `CubeCollider` заданного размера для добавления в конце кадра. Возвращает `false`, если размер не конечен и не положителен, объект не находится в сцене, не имеет `Transform` или уже имеет коллайдер. |
| `bool serviciosAgregarColliderCaja(void * objeto,float hx,float hy,float hz)` | Ставит в очередь `CubeCollider` с полуосями (hx, hy, hz) для добавления в конце кадра. Возвращает `false`, если какая-либо полуось не конечна и не положительна, объект не находится в сцене, не имеет `Transform` или уже имеет коллайдер. |
| `bool serviciosAgregarRigidBody(void * objeto,float masa)` | Ставит в очередь `RigidBody` на существующем коллайдере объекта с заданной массой (отрицательные значения приводятся к 0 — статическое тело). Возвращает `false`, если масса не конечна, объект не находится в сцене, не имеет коллайдера или уже имеет тело. |
| `void * serviciosObjetoDeCollider(const void * collider)` | Возвращает `GameObject` — владельца указанного коллайдера или `nullptr`, если тот нулевой. |
| `bool serviciosRaycast(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,float * distancia,float * px,float * py,float * pz,float * nx,float * ny,float * nz,void ** collider)` | Выпускает луч в физическом движке из начала координат в заданном направлении до `alcance`, сохраняет результат как последнее попадание и, при попадании, записывает расстояние, точку, нормаль и коллайдер в ненулевые указатели. Возвращает `true`, если было попадание. |
| `bool serviciosRaycastCapas(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,unsigned int mascaraCapas,float * distancia,float * px,float * py,float * pz,float * nx,float * ny,float * nz,void ** collider)` | То же, что `serviciosRaycast`, но луч попадает только в тела слоёв, включённых в `mascaraCapas`. Возвращает `true`, если было попадание. |
| `bool serviciosRaycastIgnorando(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,unsigned int mascaraCapas,const void * ignorarObjeto,float * distancia,float * px,float * py,float * pz,float * nx,float * ny,float * nz,void ** collider)` | Выпускает луч с фильтрацией по слоям, игнорирующий попадания в `ignorarObjeto`, сохраняет результат как последнее попадание и записывает его данные в ненулевые указатели. Возвращает `true`, если было попадание. |
| `bool serviciosNavHornear(float minX,float minZ,float maxX,float maxZ,float tamCelda)` | Генерирует навигационную сетку 2.5D на заданном прямоугольнике XZ с указанным размером ячейки, обращаясь к физическому движку. Возвращает `false`, если физики нет или запекание не удалось. |
| `int serviciosNavBuscarCamino(float ax,float ay,float az,float bx,float by,float bz,float * outPuntosXYZ,int maxPuntos)` | Ищет с помощью A* по навигационной сетке путь из точки A в точку B и записывает до `maxPuntos` последовательных точек XYZ в `outPuntosXYZ`. Возвращает количество точек или 0, если допустимой сетки нет, буфер нулевой или пути нет. |
| `void limpiarNavGridServicios()` | Очищает навигационную сетку 2.5D, используемую сервисами скриптов. |
| `unsigned int serviciosMascaraDeCapa(const char * nombre)` | Ищет имя среди физических слоёв, настроенных в `ConfigRendimiento`, и возвращает его бит (`1 << índice`) или 0, если имя нулевое или не существует. |
| `bool serviciosCuerpoDormido(const void * objeto)` | Возвращает `true`, если тело Bullet у `RigidBody` объекта находится в состоянии `ISLAND_SLEEPING`; `false`, если тела нет. |
| `bool serviciosDespertarCuerpo(void * objeto)` | Принудительно активирует тело Bullet у `RigidBody` объекта. Возвращает `false`, если тела нет. |
| `const char * serviciosCalidadPerfil()` | Возвращает имя действующего профиля качества в `ConfigRendimiento` (`bajo`, `medio`, `alto` или `personalizado`). |
| `bool serviciosCalidadFijarPerfil(const char * perfil)` | Применяет к текущей конфигурации производительности профиль качества с этим именем, не сохраняя его в проекте. Возвращает `false`, если имя нулевое или не соответствует профилю. |
| `float serviciosPuntoImpactoX()` | Возвращает координату X точки последнего raycast. |
| `float serviciosPuntoImpactoY()` | Возвращает координату Y точки последнего raycast. |
| `float serviciosPuntoImpactoZ()` | Возвращает координату Z точки последнего raycast. |
| `float serviciosNormalImpactoX()` | Возвращает компонент X нормали последнего raycast. |
| `float serviciosNormalImpactoY()` | Возвращает компонент Y нормали последнего raycast. |
| `float serviciosNormalImpactoZ()` | Возвращает компонент Z нормали последнего raycast. |
| `float serviciosDistanciaImpacto()` | Возвращает расстояние последнего raycast. |
| `void * serviciosInstanciarPrefab(const char * nombre,void * padre)` | Десериализует в памяти префаб с этим именем из библиотеки редактора и ставит его узлы в очередь на вставку в конце кадра под `padre`. Возвращает корень экземпляра или `nullptr`, если отсутствует редактор, сцена, библиотека или префаб либо имя пустое. |
| `const char ** serviciosListarPrefabs()` | Возвращает завершающийся `nullptr` список указателей на имена префабов библиотеки, хранящиеся в статическом хранилище, действительном до следующего вызова; `nullptr`, если нет редактора или библиотеки. |
| `void * serviciosInterfazDeObjeto(const char * nombreObjeto)` | Возвращает `InterfaceComponent` (веб-интерфейс) объекта с этим именем, отдавая приоритет активным объектам, или `nullptr`, если он не существует. |
| `bool serviciosInterfazActiva(const void * interfaz)` | Возвращает, активен ли веб-интерфейс handle; `false` при нулевом handle. |
| `void serviciosInterfazEstablecerActiva(void * interfaz,bool activa)` | Включает или отключает веб-интерфейс handle; при нулевом handle ничего не делает. |
| `bool serviciosInterfazEstablecerEstado(void * interfaz,const char * jsonEstado)` | Заменяет JSON-дерево состояния, которое движок передаёт веб-интерфейсу. Возвращает `false`, если внедрённого состояния интерфейсов нет, текст нулевой или не является допустимым JSON-объектом. |
| `bool serviciosInterfazEstablecerValor(void * interfaz,const char * clave,const char * valorJson)` | Устанавливает по пути (JSON Pointer) в состоянии веб-интерфейса заданный JSON-литерал, создавая промежуточные объекты. Возвращает `false`, если отсутствует состояние интерфейсов, ключ или значение либо значение недопустимо. |
| `const char * serviciosInterfazValor(void * interfaz,const char * rutaJson)` | Возвращает в виде JSON-текста значение, которое веб-интерфейс вернул движку по заданному пути, действительное до следующего чтения этого интерфейса, или `nullptr`, если его нет. |
| `void * serviciosInterfazNativaDeObjeto(const char * nombreObjeto)` | Возвращает объект с `Canvas`, содержащий объект с этим именем (или сам объект), отдавая приоритет активным объектам, или `nullptr`, если он не существует или не находится в Canvas. |
| `bool serviciosInterfazNativaVisible(const void * interfaz)` | Возвращает, активен ли объект Canvas в иерархии; `false` при нулевом handle. |
| `void serviciosInterfazNativaEstablecerVisible(void * interfaz,bool visible)` | Включает или отключает объект handle и распространяет состояние на `RigidBody` его поддерева; если у объекта нет `Canvas`, выдаёт однократное предупреждение в `std::cerr`. |
| `bool serviciosInterfazNativaEstablecerTexto(void * interfaz,const char * idWidget,const char * texto)` | Изменяет текст указанного элемента (собственный или текст потомка с текстом, как у кнопки). Возвращает `false`, если элемент не существует, не имеет текста или текст нулевой. |
| `bool serviciosInterfazNativaEstablecerVisibleWidget(void * interfaz,const char * idWidget,bool visible)` | Включает или отключает объект указанного элемента Canvas. Возвращает `false`, если он не существует. |
| `bool serviciosInterfazNativaBotonPulsado(void * interfaz,const char * idWidget)` | Возвращает, была ли нажата в текущем кадре указанная кнопка Canvas; `false`, если Canvas нет или id нулевой. |
| `bool serviciosBotonMouseSostiene(int boton)` | Возвращает, удерживается ли кнопка мыши (код GLFW: 0 — левая, 1 — правая, 2 — средняя); `false` без внедрённого ввода. |
| `bool serviciosBotonMousePresionado(int boton)` | Возвращает, была ли кнопка мыши нажата в текущем кадре; `false` без внедрённого ввода. |
| `bool serviciosBotonMouseSoltado(int boton)` | Возвращает, была ли кнопка мыши отпущена в текущем кадре; `false` без внедрённого ввода. |
| `void serviciosFijarCursorBloqueado(bool bloqueado)` | Захватывает или освобождает курсор мыши в игровом режиме, если есть внедрённый ввод. |
| `bool serviciosCursorBloqueado()` | Возвращает, захвачен ли курсор; `false` без внедрённого ввода. |
| `bool serviciosInterfazNativaEstablecerTamanoWidget(void * interfaz,const char * idWidget,float w,float h)` | Устанавливает размер `RectTransformUI` указанного элемента. Возвращает `false`, если элемент не существует, не имеет `RectTransformUI` или какое-либо значение не конечно. |
| `bool serviciosInterfazNativaEstablecerColorWidget(void * interfaz,const char * idWidget,float r,float g,float b,float a)` | Устанавливает видимый цвет RGBA элемента: цвет панели, изображения, обычный цвет кнопки или цвет текста — в этом порядке приоритета. Возвращает `false`, если элемент не существует, не имеет ни одного из этих компонентов или какое-либо значение не конечно. |
| `bool serviciosInterfazNativaEstablecerPosicionWidget(void * interfaz,const char * idWidget,float x,float y)` | Устанавливает позицию `RectTransformUI` указанного элемента. Возвращает `false`, если элемент не существует, не имеет `RectTransformUI` или какое-либо значение не конечно. |
| `bool serviciosInterfazNativaBotonSobre(const void * interfaz,const char * idWidget)` | Возвращает, находится ли указатель над указанной кнопкой Canvas; `false`, если Canvas нет или id нулевой. |
| `bool serviciosInterfazNativaEstablecerTexturaWidget(void * interfaz,const char * idWidget,const char * ruta)` | Назначает `ImagenUI` элемента текстуру по пути, преобразованному в абсолютный, или удаляет её, если путь пуст. Возвращает `false`, если у элемента нет изображения или путь нулевой. |
| `bool serviciosFijarCamaraActiva(void * objetoCamara)` | Через внедрённый callback запрашивает у сцены, чтобы указанный объект с `CameraComponent` стал активной камерой. Возвращает `false`, если callback нет, объект нулевой или сцена его отклоняет. |
| `template<typename R> inline R valorNeutroScript()` | Возвращает нейтральное значение типа `R` (его значение, сконструированное по умолчанию); специализации возвращают пустую строку для `const char*` и ничего для `void`. Используется `GuardiaHiloScript` вне главного потока. |
| `int serviciosObjetosPorEtiqueta(const char * etiqueta,void ** salida,int maxCantidad)` | Записывает в `salida`, до `maxCantidad`, объекты с этим тегом, не помеченные для уничтожения, и возвращает общее найденное количество, даже если оно превышает максимум; 0, если сцены нет или тег нулевой. |
| `int serviciosObjetosPorNombre(const char * nombre,void ** salida,int maxCantidad)` | Записывает в `salida`, до `maxCantidad`, объекты с этим именем, не помеченные для уничтожения, обходя сцену в прямом порядке, и возвращает общее найденное количество, даже если оно превышает максимум. |
| `float serviciosDistanciaEntreObjetos(const void * a,const void * b)` | Возвращает евклидово 3D-расстояние между глобальными позициями двух объектов или 0, если какой-либо из них нулевой или не имеет глобальной трансформации. |
| `const char * serviciosInterfazNativaListarWidgets(const void * interfaz)` | Возвращает имена элементов Canvas, разделённые переводами строк, в локальном для потока буфере, действительном до следующего вызова; пустую строку при нулевом handle. |
| `bool serviciosAccionActiva(const char * nombre)` | Возвращает, активно ли указанное действие ввода; `false` без внедрённого ввода или при нулевом имени. |
| `bool serviciosAccionPresionada(const char * nombre)` | Возвращает, активировалось ли действие ввода в текущем кадре. |
| `bool serviciosAccionSoltada(const char * nombre)` | Возвращает, деактивировалось ли действие ввода в текущем кадре. |
| `float serviciosAccionValor(const char * nombre)` | Возвращает аналоговое значение действия ввода или 0 без внедрённого ввода или при нулевом имени. |
| `void serviciosAccionEje2D(const char * nombre,float * outX,float * outY)` | Записывает в выходные указатели значения X и Y указанного действия оси 2D или 0, если внедрённого ввода нет. |
| `bool serviciosAccionDefinir(const char * nombre,int tipo)` | Определяет в карте действий действие с заданными именем и типом (0 — цифровое, 1 — ось 1D, 2 — ось 2D; иное значение считается цифровым). Возвращает `false`, если ввода нет, имя пустое или карта его отклоняет. |
| `bool serviciosAccionAgregarBinding(const char * nombre,const char * dispositivo,const char * codigo,float escala,int componente)` | Добавляет к действию привязку с устройством, указанным по имени (клавиатура, если пусто), кодом, масштабом и компонентом оси. Возвращает `false`, если отсутствует ввод, имя или код, устройство не распознано или карта её отклоняет. |
| `bool serviciosAccionReemplazarBindings(const char * nombre,const char * dispositivo,const char * codigo)` | Заменяет привязки действия одной привязкой с заданными устройством (клавиатура, если пусто) и кодом. Возвращает `false`, если отсутствует ввод, имя или код, устройство не распознано или карта её отклоняет. |
| `const char * serviciosAccionUltimaTeclaPresionada()` | Возвращает имя последней нажатой в кадре клавиши или кнопки, скопированное в статический буфер, действительный до следующего вызова; пустую строку, если нажатий не было или ввода нет. |
| `const char * serviciosAccionListarJson()` | Возвращает карту действий, сериализованную в JSON, в статическом буфере, действительном до следующего вызова; без внедрённого ввода возвращает пустую карту. |
| `bool serviciosAccionGuardarPerfil(const char * rutaOpcional)` | Сохраняет на диск пользовательские привязки игрока по заданному пути или, если он нулевой или пустой, по пути профиля по умолчанию. Возвращает `false`, если ввода нет или запись не удалась. |
| `bool serviciosAccionRestablecer()` | Сбрасывает привязки к значениям проекта по умолчанию. Возвращает `false`, если ввода нет или сделать это не удалось. |
| `void * serviciosInterfazGraficaDeObjeto(const char * nombreObjeto)` | Возвращает компонент `InterfazGrafica` объекта с этим именем, отдавая приоритет активным объектам, или `nullptr`, если он не существует. |
| `bool serviciosInterfazCapaActiva(const void * interfazGrafica,const char * idCapa)` | Возвращает, активен ли слой с этим id в `InterfazGrafica`; `false`, если handle или id нулевые либо слой не существует. |
| `bool serviciosInterfazCapaEstablecerActiva(void * interfazGrafica,const char * idCapa,bool activa)` | Включает или отключает слой с этим id в `InterfazGrafica`. Возвращает `false`, если handle или id нулевые либо слой не существует. |
| `bool serviciosInterfazEstadoFijar(void * interfazGrafica,const char * clave,const char * valorJson)` | Устанавливает в общем состоянии `InterfazGrafica` заданный ключ с указанным JSON-литералом. Возвращает `false`, если какой-либо параметр нулевой или состояние отклоняет значение. |
| `const char * serviciosInterfazEstadoLeer(const void * interfazGrafica,const char * clave)` | Возвращает значение ключа в состоянии `InterfazGrafica`, скопированное в локальный для потока буфер, действительный до следующего вызова; пустую строку, если handle или ключ нулевые. |
| `bool serviciosInterfazCapaBotonPulsado(const void * interfazGrafica,const char * idCapa,const char * idWidget)` | Возвращает, была ли нажата в текущем кадре указанная кнопка нативного слоя `InterfazGrafica`; `false`, если какой-либо параметр отсутствует или слой не существует. |
| `bool serviciosInterfazNativaBotonSostiene(const void * interfaz,const char * idWidget)` | Возвращает, удерживает ли какой-либо указатель (мышь или касание) нажатой указанную кнопку Canvas; `false`, если Canvas нет или id нулевой. |
| `bool serviciosInterfazCapaBotonSostiene(const void * interfazGrafica,const char * idCapa,const char * idWidget)` | Возвращает, удерживается ли нажатой указанная кнопка нативного слоя `InterfazGrafica`; `false`, если какой-либо параметр отсутствует или слой не существует. |
| `bool serviciosInterfazCapaBotonSobre(const void * interfazGrafica,const char * idCapa,const char * idWidget)` | Возвращает, находится ли указатель над указанной кнопкой нативного слоя `InterfazGrafica`; `false`, если какой-либо параметр отсутствует или слой не существует. |
| `bool serviciosInterfazNativaAlgunBotonSostenido(const void * interfaz)` | Возвращает, удерживается ли нажатой какая-либо кнопка Canvas; `false`, если Canvas нет. |
| `bool serviciosInterfazCapaAlgunBotonSostenido(const void * interfazGrafica,const char * idCapa)` | Возвращает, удерживается ли нажатой какая-либо кнопка указанного нативного слоя `InterfazGrafica`; `false`, если отсутствует handle или слой. |

### [`Behaviour/ScriptGameObjectServicios.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServicios.cpp)

#### `struct MotorScript::procesarPeticionesObjetos::LoteAltas`

Локальный страж `MotorScript::procesarPeticionesObjetos`, который держит реестр сцены в режиме пакетной загрузки, пока применяются добавления объектов, так что плоское представление перестраивается один раз при закрытии пакета.

| Функция | Описание |
|---|---|
| `explicit LoteAltas(SceneRegistry * e)` | Сохраняет реестр и запускает в нём пакетную загрузку (`iniciarCargaLote`). |
| `~LoteAltas()` | Завершает пакетную загрузку реестра (`finalizarCargaLote`). |
| `LoteAltas(const LoteAltas &) = delete` | Копирующий конструктор удалён: `LoteAltas` не копируется. |
| `LoteAltas & operator =(const LoteAltas &) = delete` | Удалённый оператор копирующего присваивания: `LoteAltas` нельзя копировать. |

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void detenerSonidosScript()` | Останавливает в аудиодвижке все звуки, запущенные скриптами, и очищает их список хэндлов. |
| `PropiedadesEscena * propiedadesAbiertas()` | Возвращает компонент `PropiedadesEscena` открытой сцены или `nullptr`, если реестра сцены нет. |
| `float canal(const float * color,int indice)` | Возвращает канал `indice` (0 — красный, 1 — зелёный, 2 — синий) заданного цвета RGB или 0, если указатель null или индекс вне диапазона от 0 до 2. |
| `float serviciosLuzAmbiente(int indice)` | Возвращает указанный канал окружающего света открытой сцены или 0, если сцены нет. |
| `void serviciosFijarLuzAmbiente(float r,float g,float b)` | Устанавливает цвет окружающего света открытой сцены; без сцены ничего не делает. |
| `bool serviciosNieblaActiva()` | Возвращает, активен ли туман открытой сцены; `false` без сцены. |
| `void serviciosFijarNieblaActiva(bool activa)` | Включает или отключает туман открытой сцены; без сцены ничего не делает. |
| `float serviciosColorNiebla(int indice)` | Возвращает указанный канал цвета тумана открытой сцены или 0 без сцены. |
| `void serviciosFijarColorNiebla(float r,float g,float b)` | Устанавливает цвет тумана открытой сцены; без сцены ничего не делает. |
| `float serviciosNieblaInicio()` | Возвращает расстояние от камеры, на котором начинается туман, или 0 без сцены. |
| `float serviciosNieblaFin()` | Возвращает расстояние от камеры, на котором туман полностью скрывает сцену, или 0 без сцены. |
| `void serviciosFijarDistanciaNiebla(float inicio,float fin)` | Устанавливает расстояния начала и конца тумана открытой сцены; без сцены ничего не делает. |
| `bool serviciosCargarEscena(const char * nombre)` | Запрашивает у внедрённых сервисов сцен переход к сцене с этим именем или id. Возвращает `false`, если имя нулевое, сервиса нет или запрос отклонён. |
| `const char * serviciosEscenaActual()` | Возвращает имя открытой сцены согласно сервисам сцен или пустую строку, если её нет. |
| `int serviciosCantidadEscenas()` | Возвращает количество сцен проекта или 0, если сервисов сцен нет. |
| `const char * serviciosNombreEscena(int indice)` | Возвращает имя сцены в этой позиции или пустую строку, если позиция вне диапазона или сервисов нет. |
| `bool serviciosCargarEscenaIndice(int indice)` | Запрашивает переход к сцене с этим индексом. Возвращает `false`, если сервиса нет или запрос отклонён. |
| `bool serviciosRecargarEscena()` | Запрашивает перезагрузку открытой сцены с начала. Возвращает `false`, если сервиса нет или запрос отклонён. |
| `const char * serviciosEscenaActualId()` | Возвращает id открытой сцены или пустую строку, если её нет. |
| `int serviciosEscenaActualIndice()` | Возвращает позицию открытой сцены в списке проекта или -1, если сервисов нет. |
| `bool serviciosExisteEscena(const char * nombre)` | Возвращает `true`, если согласно сервисам сцен существует сцена с этим именем или id. |
| `bool serviciosLlevarObjetoAEscena(void * objeto)` | Помечает объект и его потомков для переноса при следующей смене сцены. Возвращает `false`, если объект нулевой, сервиса нет или запрос отклонён. |
| `bool serviciosMantenerObjetoEntreEscenas(void * objeto,bool mantener)` | Помечает объект как сохраняющийся между сценами или снимает эту отметку. Возвращает `false`, если объект нулевой, сервиса нет или запрос отклонён. |
| `bool serviciosEsObjetoPersistente(const void * objeto)` | Возвращает `true`, если объект помечен как сохраняющийся между сценами. |
| `bool serviciosMantenerObjetoUnicoEntreEscenas(void * objeto,const char * clave)` | Помечает объект как сохраняющийся с уникальным ключом, используя вариант с параметрами, если он доступен (без замены по имени). Возвращает `false`, если объект или ключ нулевые либо пустые, сервиса нет или уже существовал другой экземпляр с этим ключом. |
| `bool serviciosMantenerObjetoUnicoEntreEscenasOpciones(void * objeto,const char * clave,bool reemplazarCopiasPorNombre)` | Помечает объект как сохраняющийся с уникальным ключом и при `reemplazarCopiasPorNombre` отбрасывает копии с тем же именем в целевой сцене. Если существует только простой вариант, использует его, когда замена не запрошена; в остальных неподдерживаемых случаях возвращает `false`. |
| `bool serviciosObjetoValido(const void * objeto)` | Возвращает `true`, если указатель соответствует `GameObject`, присутствующему в реестре текущей сцены. |
| `void descartarPeticionesObjetos()` | Отбрасывает без применения все ожидающие добавления объектов, добавленные компоненты и удаления из скриптов. |
| `auto tablaServ_GravedadGlobalX()` | Элемент таблицы сервисов, возвращающий компонент X гравитации мира. |
| `auto tablaServ_GravedadGlobalY()` | Элемент таблицы сервисов, возвращающий компонент Y гравитации мира. |
| `auto tablaServ_GravedadGlobalZ()` | Элемент таблицы сервисов, возвращающий компонент Z гравитации мира. |

### [`Behaviour/ScriptGameObjectServiciosEntorno.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosEntorno.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool estaEnBajasPendientes(const GameObject * objeto)` | Возвращает `true`, если объект находится в списке объектов, помеченных для уничтожения в конце кадра. Сравнивает адрес и handle. |

### [`Behaviour/ScriptGameObjectServiciosEscenas.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosEscenas.cpp)

#### `struct MotorScript::(анонимное)::EstadoGuardadoUsuario`

Общее состояние асинхронного сохранения в пользовательскую папку: скрипт-владелец, callback завершения, функция освобождения и её данные, результат, а также атомарные индикаторы отменённого callback и освобождённых данных.

| Функция | Описание |
|---|---|
| `void liberarDatosSeguro()` | Однократно, под защитой атомарного флага, вызывает функцию освобождения с её данными и удаляет и то, и другое. |
| `~EstadoGuardadoUsuario()` | Освобождает данные callback, если они ещё не освобождены. |

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `AvisosEscenaScript & avisos()` | Возвращает глобальный реестр уведомлений сцены и при первом вызове регистрирует в `ScriptRuntime::alSoltarScript` хук, удаляющий слушателей каждого освобождаемого экземпляра скрипта. |
| `std::string texto(const char * s)` | Преобразует C-строку в `std::string`, возвращая пустую строку, если она нулевая. |
| `const char * devolver(std::string valor)` | Сохраняет текст в общем статическом буфере и возвращает указатель на него, действительный до следующего вызова, возвращающего текст. |
| `std::mutex & mutexGuardadoUsuario()` | Возвращает статический mutex, сериализующий чтение и запись файлов в папке сохранений пользователя. |
| `bool resolverRutaGuardadoUsuario(const char * nombreArchivoRelativo,std::string & rutaOut)` | Проверяет относительное имя файла (непустое, без `:`, без корня, без сегментов `..` и хотя бы с одним реальным сегментом) и записывает в `rutaOut` его нормализованный путь внутри каталога сохранений игры. Возвращает `false`, если имя недопустимо или каталога сохранений нет. |
| `std::mutex & mutexGuardadosEnVuelo()` | Возвращает статический mutex, защищающий счётчик текущих сохранений и список активных callback. |
| `std::condition_variable & cvGuardadosEnVuelo()` | Возвращает статическую условную переменную, которая уведомляется по завершении асинхронного сохранения. |
| `std::size_t & contadorGuardadosEnVuelo()` | Возвращает ссылку на статический счётчик выполняющихся асинхронных сохранений. |
| `std::vector<std::weak_ptr<EstadoGuardadoUsuario>> & callbacksGuardadoActivos()` | Возвращает статический список слабых ссылок на состояния сохранения с ожидающими callback или освобождением. |
| `std::atomic<int> & proximoIdGuardadoUsuario()` | Возвращает статический атомарный счётчик, назначающий id асинхронным сохранениям, начиная с 1. |
| `void invalidarCallbacksGuardadoDe(const void * dueno)` | Под mutex помечает как отменённые и удаляет из списка сохранения указанного владельца (все, если `nullptr`), затем освобождает их данные, не вызывая callback; также отбрасывает просроченные ссылки. |
| `void asegurarHookSoltarGuardado()` | Однократно регистрирует в `ScriptRuntime::alSoltarScript` хук, инвалидирующий callback-и сохранения каждого освобождаемого скрипта. |
| `int despacharGuardadoUsuarioAsincrono(const char * nombreArchivoRelativo,std::string json,void (* alTerminar)(void * datos,bool ok),void (* liberar)(void * datos),void * datos)` | Ставит в очередь пула `MotorHilos::compartido()` атомарную запись JSON в папку пользователя (или выполняет её немедленно, если пул не принимает работу) и по завершении планирует `alTerminar` в главном потоке от имени скрипта, если операция не была отменена. Возвращает id сохранения или 0, если путь недопустим, после вызова `alTerminar` с `false`. |

### [`Behaviour/ScriptGameObjectServiciosEventos.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosEventos.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `EventosScript & busEventos()` | Возвращает глобальную шину `EventosScript` и при первом вызове регистрирует в `ScriptRuntime::alSoltarScript` хук, удаляющий подписки каждого освобождаемого экземпляра скрипта. |

### [`Behaviour/ScriptGameObjectServiciosInterfaz.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosInterfaz.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `InterfaceComponent * componenteInterfaz(const void * interfaz)` | Переинтерпретирует непрозрачный хэндл веб-интерфейса как указатель на `InterfaceComponent`. |
| `bool estaEnBajasPendientesInterfaz(const GameObject * objeto)` | Возвращает `true`, если объект помечен для уничтожения в конце кадра. Сравнивает адрес и handle. |
| `template<typename Extractor> decltype(extraer (* static_cast<GameObject * > (nullptr))) buscarInterfazPriorizandoActivo(const char * nombreObjeto,Extractor && extraer)` | Обходит сцену в прямом порядке в поисках объектов с этим именем, не помеченных к уничтожению, и применяет `extraer` к каждому; возвращает первый ненулевой результат активного в иерархии объекта или, если такого нет, первый результат неактивного. Возвращает `nullptr`, если сцены или совпадений нет. |
| `void sincronizarRigidBodiesSubarbol(GameObject * nodo)` | Рекурсивно обходит объект и его потомков, сообщая каждому `RigidBody`, активен ли его владелец в иерархии. |
| `GameObject * objetoCanvas(const void * interfaz)` | Интерпретирует непрозрачный handle нативного интерфейса как `GameObject`, у которого есть `Canvas`. |
| `Canvas * canvasDe(const void * interfaz)` | Возвращает компонент `Canvas` объекта по handle или `nullptr`, если handle null или компонента нет. |
| `GameObject * elementoDe(const void * interfaz,const char * idWidget)` | Возвращает элемент Canvas, объект которого имеет имя `idWidget`, или `nullptr`, если хэндл или id равны null или такого элемента нет. |
| `TextoUI * textoDe(GameObject & elemento,int profundidad=0)` | Возвращает `TextoUI` элемента или, если его нет, первого потомка, у которого он есть, с поиском на глубину до 8 уровней; `nullptr`, если такого нет. |
| `bool finitos(std::initializer_list<float> valores)` | Возвращает `true`, если все значения списка конечны. |

### [`Behaviour/ScriptGameObjectServiciosObjetos.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosObjetos.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::string nombreLibrePara(const std::string & base)` | Возвращает `base`, если его не использует ни один объект сцены и ни одно ожидающее добавление скриптов, а иначе `base N` с первым свободным N ≥ 1 (тот же результат, что и у `ClonadorObjetos::nombreLibre`), отмечая занятые суффиксы без копирования имён. |
| `std::vector<std::string> nombresTomados()` | Возвращает имена, используемые в сцене, а также имена объектов, созданных скриптами и ещё ожидающих попадания в сцену. |
| `bool encolarComponente(GameObject * o,std::unique_ptr<Component> componente)` | Ставит компонент в очередь на добавление к объекту в конце кадра. Возвращает `false`, если нет редактора или сцены, объект не принадлежит сцене или компонент равен null. |
| `bool componentePendiente(GameObject * o,bool collider)` | Возвращает `true`, если для объекта уже поставлен в очередь коллайдер (при истинном `collider`) или `RigidBody` (при ложном `collider`). |

### [`Behaviour/ScriptGameObjectServiciosRed.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosRed.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `RedScripts & red()` | Возвращает глобальный экземпляр `RedScripts` и при первом вызове регистрирует в `ScriptRuntime::alSoltarScript` хук, удаляющий сетевых слушателей каждого освобождаемого экземпляра скрипта. |
| `bool puertoValido(int puerto)` | Возвращает `true`, если порт находится между 0 и 65535. |

### [`Behaviour/ScriptGameObjectServiciosTareas.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptGameObjectServiciosTareas.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `TareasScript::Funcion envolver(FuncionC funcion,void * datos)` | Преобразует указатель на функцию C и её данные в `TareasScript::Funcion`, которая её вызывает; возвращает пустую функцию, если указатель равен null. |

### [`Behaviour/ScriptRuntime.h`](../../FunshiEngineGL/src/Behaviour/ScriptRuntime.h)

#### `class ScriptRuntime`

Статический фасад системы скриптов, независимый от языка: выбирает бэкенд по расширению исходника (`.cpp`, `.rs`, `.java`, `.kt`), компилирует и загружает поведения, диспетчеризует их жизненный цикл и сериализованные поля, обнаруживает изменения исходника для горячей перезагрузки и управляет задачами скриптов и освобождением того, что они оставляют зарегистрированным. Используется `GameScene`, компонентами скриптов и интерфейсом редактора.

| Функция | Описание |
|---|---|
| `static const char * lenguajeDeFuente(const std::string & fuente)` | Возвращает язык по расширению исходного файла: `cpp`, `java`, `rust` или `kotlin`, либо пустую строку, если расширение не распознано. |
| `static BackendScript * backendPara(const std::string & lenguaje)` | Возвращает бэкенд, зарегистрированный для языка, или `nullptr`, если его нет. |
| `static bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error)` | Компилирует и загружает исходник с параметрами компиляции по умолчанию. Возвращает `false` и заполняет `error` в случае неудачи. |
| `static bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error,const OpcionesCompilacionScript & opciones,std::string * warningsOut=nullptr)` | Определяет язык исходника и делегирует его бэкенду компиляцию и загрузку класса с заданными параметрами, возвращая предупреждения в `warningsOut`, если он не равен null. Возвращает `false` и заполняет `error`, если расширение не распознано, для языка нет бэкенда или компиляция не удалась. |
| `static bool tieneArtefactoVigente(const std::string & fuente,const std::string & nombreClase)` | Возвращает `true`, если у backend языка исходника есть действующий скомпилированный артефакт для этого класса. |
| `static void descargar(ComportamientoCargado & c)` | Освобождает задачи и записи экземпляра, а затем выгружает его через его бэкенд; если бэкенда нет, сбрасывает поведение в пустое состояние. |
| `static void descargar(ComportamientoCargado & c,GameObject * owner)` | Освобождает задачи и записи экземпляра и выгружает его через его бэкенд, указывая `GameObject`-владелец; если бэкенда нет, сбрасывает поведение в пустое состояние. |
| `static void llamarInicio(ComportamientoCargado & c,GameObject * owner)` | Вызывает `onStart` поведения через его бэкенд, с экземпляром, установленным в качестве текущего владельца задач. |
| `static void llamarActivar(ComportamientoCargado & c,GameObject * owner)` | Вызывает `onEnable` поведения через его бэкенд, с экземпляром, установленным в качестве текущего владельца. |
| `static void llamarDesactivar(ComportamientoCargado & c,GameObject * owner)` | Вызывает `onDisable` поведения через его бэкенд, с экземпляром, установленным в качестве текущего владельца. |
| `static void llamarActualizar(ComportamientoCargado & c,GameObject * owner,float deltaTime)` | Вызывает `onUpdate` поведения с `deltaTime` через его бэкенд, с экземпляром, установленным в качестве текущего владельца. |
| `static void llamarDetener(ComportamientoCargado & c,GameObject * owner)` | Вызывает `onStop` поведения через его бэкенд, затем отменяет его задачи и освобождает всё, что оно зарегистрировало (слушатели, подписки и сохранения). |
| `static void llamarContacto(ComportamientoCargado & c,GameObject * owner,Collider * propio,Collider * otro,TipoContacto tipo)` | Вызывает callback столкновения, соответствующий типу контакта (вход, пребывание или выход), через бэкенд, с экземпляром, установленным в качестве текущего владельца. |
| `static void inyectar(ComportamientoCargado & c,const std::vector<ReflejoScripts::ValorCampo> & valores)` | Записывает в экземпляр значения сериализованных полей через бэкенд языка. |
| `static std::vector<ReflejoScripts::ValorCampo> extraer(ComportamientoCargado & c)` | Читает из экземпляра значения сериализованных полей через бэкенд; пусто, если бэкенда нет. |
| `static bool cambioElFuente(const ComportamientoCargado & c)` | Возвращает `true`, если дата изменения исходника на диске отличается от зарегистрированной при компиляции; всегда `false` на Android, при отключённой горячей перезагрузке, а также для незагруженных, предкомпилированных поведений или поведений без исходника. |
| `static void setHotReloadHabilitado(bool habilitado)` | Атомарно включает или отключает обнаружение изменений исходника для горячей перезагрузки. |
| `static bool hotReloadHabilitado()` | Возвращает, включена ли горячая перезагрузка. |
| `static void apagarScripts()` | Отменяет все задачи скриптов, освобождает все регистрации и, если JVM запущена, завершает её; должен вызываться после выгрузки всех поведений. |
| `static TareasScript & tareas()` | Возвращает единственный экземпляр `TareasScript`, управляющий задачами всех скриптов. |
| `static void alSoltarScript(std::function<void (const void * instancia)> funcion)` | Регистрирует функцию, вызываемую с экземпляром скрипта при его остановке или выгрузке и с `nullptr` при завершении работы системы скриптов; пустые функции игнорируются. |
| `static EstadoHerramientas estadoHerramientas()` | Опрашивает бэкенды и возвращает `EstadoHerramientas` с путями и доступностью компиляторов C++, Rust и, если движок поддерживает JVM, Java и Kotlin, а также папку кэша. |

#### `struct ScriptRuntime::ResultadoCarga`

Результат компиляции скрипта для строки состояния редактора: имя, признак успеха и сообщение.

#### `struct ScriptRuntime::EstadoHerramientas`

Состояние внешних инструментов компиляции для строки состояния редактора: пути к компилятору C++, `javac`, `libjvm`, `rustc`, `cargo`, `kotlinc` и стандартной библиотеке Kotlin, индикаторы поддержки и доступности каждого языка, признак запущенной JVM и папка кэша. Пустое поле означает, что инструмент не обнаружен.

### [`Behaviour/ScriptRuntime.cpp`](../../FunshiEngineGL/src/Behaviour/ScriptRuntime.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::map<std::string,std::unique_ptr<BackendScript>> & backendRegistro()` | Возвращает статический реестр бэкендов скриптов, индексированный по языку; при первом вызове создаёт бэкенды `cpp` и `rust` и, если движок скомпилирован с `FUNSHI_JAVA`, также `java` и `kotlin`. |
| `std::string mtimeDe(const std::string & ruta)` | Возвращает дату последнего изменения `ruta` в виде текста (отсчёт часов файловой системы) или пустую строку, если её не удаётся прочитать. |
| `std::vector<std::function<void (const void *)>> & funcionesAlSoltar()` | Возвращает статический список функций, зарегистрированных с помощью `alSoltarScript`. |
| `void soltarScript(TareasScript & tareas,const void * instancia)` | Отменяет и ожидает задачи указанного экземпляра скрипта (все, если `nullptr`), а затем вызывает каждую функцию, зарегистрированную через `alSoltarScript`, чтобы освободить то, что скрипт оставил зарегистрированным. |

### [`Behaviour/ScriptServiciosEscenas.h`](../../FunshiEngineGL/src/Behaviour/ScriptServiciosEscenas.h)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `int serviciosEscenaSuscribir(int aviso,void (* oyente)(void * datos,const AvisoEscenaScript * aviso),void (* liberar)(void * datos),void * datos)` | Регистрирует от имени текущего скрипта C-слушателя уведомления сцены 1 (загрузка) или 2 (выгрузка), который получает `AvisoEscenaScript`, собранный с именами сцен. Возвращает id или 0, если слушатель нулевой или уведомление недопустимо, и в этом случае вызывает `liberar`. |
| `bool serviciosEscenaDesuscribir(int id)` | Удаляет слушателя сцены с этим id. Возвращает `false`, если его не было. |
| `bool serviciosRedCambiarEscenaParaTodos(const char * nombre)` | Запрашивает у `RedScripts`, чтобы сервер перешёл к указанной сцене вместе со всеми игроками. Возвращает `false`, если это не сервер, сцена не существует или выполняется предыдущий переход. |
| `bool serviciosPartidaFijarNumero(const char * clave,double valor)` | Сохраняет число в ключе глобальных данных партии. Возвращает `false`, если ключ недопустим. |
| `bool serviciosPartidaFijarTexto(const char * clave,const char * valor)` | Сохраняет текст в ключе глобальных данных партии (нулевое значение сохраняется как пустой текст). Возвращает `false`, если он отклонён. |
| `bool serviciosPartidaFijarLogico(const char * clave,bool valor)` | Сохраняет логическое значение в ключе глобальных данных партии. Возвращает `false`, если оно отклонено. |
| `bool serviciosPartidaFijarJson(const char * clave,const char * valorJson)` | Сохраняет в ключе значение, описанное JSON-текстом. Возвращает `false`, если текст нулевой или не является допустимым JSON либо ключ отклонён. |
| `int serviciosPartidaTipo(const char * clave)` | Возвращает тип значения ключа как целое: 0 — не существует, 1 — число, 2 — текст, 3 — логическое, 4 — JSON. |
| `double serviciosPartidaNumero(const char * clave,double porDefecto)` | Возвращает число ключа или `porDefecto`, если ключ не существует или имеет другой тип. |
| `const char * serviciosPartidaTexto(const char * clave)` | Возвращает текст ключа в буфере, действительном до следующего вызова, возвращающего текст, или `nullptr`, если ключ не существует или не является текстом. |
| `bool serviciosPartidaLogico(const char * clave,bool porDefecto)` | Возвращает логическое значение ключа или `porDefecto`, если ключ не существует или имеет другой тип. |
| `const char * serviciosPartidaJson(const char * clave)` | Возвращает значение ключа, сериализованное в JSON, во временном буфере или `nullptr`, если ключ не существует. |
| `bool serviciosPartidaBorrar(const char * clave)` | Удаляет ключ из данных партии. Возвращает `false`, если его не было. |
| `void serviciosPartidaLimpiar()` | Удаляет все данные партии. |
| `int serviciosPartidaCantidad()` | Возвращает количество ключей в данных партии. |
| `const char * serviciosPartidaClave(int indice)` | Возвращает ключ в указанной позиции алфавитного порядка во временном буфере или `nullptr`, если индекс вне диапазона; каждый вызов заново вычисляет список ключей. |
| `bool serviciosPartidaGuardar(const char * ruta)` | Атомарно сохраняет все данные партии в JSON по заданному пути. Возвращает `false` при неудаче. |
| `bool serviciosPartidaCargar(const char * ruta)` | Заменяет данные партии данными из указанного JSON-файла; при неудаче ничего не меняет и возвращает `false`. |
| `const char * serviciosDirectorioGuardado()` | Возвращает переносимый каталог сохранений игры во временном буфере, действительном до следующего вызова, возвращающего текст. |
| `bool serviciosPartidaGuardarEnUsuario(const char * nombreArchivoRelativo)` | Сериализует все данные партии и атомарно записывает их в указанный относительный файл папки сохранений под mutex сохранения. Возвращает `false`, если путь недопустим или запись не удалась. |
| `bool serviciosPartidaCargarDeUsuario(const char * nombreArchivoRelativo)` | Заменяет данные партии данными из указанного относительного файла папки сохранений под mutex сохранения. Возвращает `false`, если путь недопустим или загрузка не удалась. |
| `int serviciosPartidaGuardarEnUsuarioAsincrono(const char * nombreArchivoRelativo,void (* alTerminar)(void * datos,bool ok),void (* liberar)(void * datos),void * datos)` | Сериализует все данные партии в вызывающем потоке и отправляет их асинхронную запись в пользовательскую папку. Возвращает id сохранения или 0, если путь недопустим. |
| `bool serviciosPartidaGuardarEnUsuarioPorPrefijo(const char * nombreArchivoRelativo,const char * prefijo)` | Атомарно записывает в пользовательскую папку только ключи, начинающиеся с `prefijo` (все, если он нулевой или пустой). Возвращает `false`, если путь недопустим или запись не удалась. |
| `int serviciosPartidaGuardarEnUsuarioPorPrefijoAsincrono(const char * nombreArchivoRelativo,const char * prefijo,void (* alTerminar)(void * datos,bool ok),void (* liberar)(void * datos),void * datos)` | Сериализует ключи, начинающиеся с `prefijo`, и отправляет их асинхронную запись в пользовательскую папку. Возвращает id сохранения или 0, если путь недопустим. |
| `bool serviciosPartidaCargarDeUsuarioOpciones(const char * nombreArchivoRelativo,bool mezclar)` | Загружает данные партии из относительного файла пользовательской папки, заменяя их или, при `mezclar`, объединяя. Возвращает `false`, если путь недопустим или загрузка не удалась. |
| `std::uint64_t serviciosPartidaSuscribirCambio(const char * claveOPrefijo,bool esPrefijo,void (* cb)(void * datos,const char * clave),void (* liberar)(void * datos),void * datos)` | Регистрирует от имени текущего скрипта C-callback, вызываемый с ключом при изменении точного ключа или ключа с заданным префиксом; первый вызов устанавливает хук, удаляющий слушателей при выгрузке скрипта. Возвращает id или 0, если ключ или callback нулевые (вызывая `liberar`). |
| `bool serviciosPartidaDesuscribirCambio(std::uint64_t id)` | Удаляет подписку на изменения партии с этим id. Возвращает `false`, если её не было. |

### [`Behaviour/ScriptServiciosEventos.h`](../../FunshiEngineGL/src/Behaviour/ScriptServiciosEventos.h)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::int64_t serviciosEventoSuscribir(const FiltroEventoScriptC * filtro,void (* oyente)(void * datos,const EventoScriptC * evento),void (* liberar)(void * datos),void * datos)` | Преобразует C-фильтр в `EventosScript::Filtro` и регистрирует от имени текущего скрипта C-слушателя, который получает каждое событие, преобразованное в `EventoScriptC`. Возвращает id подписки или 0, если слушатель или фильтр нулевые либо отсутствует имя события (вызывая `liberar`). |
| `bool serviciosEventoDesuscribir(std::int64_t id)` | Удаляет подписку на события с этим id. Возвращает `false`, если её не было. |
| `bool serviciosEventoPublicar(const char * nombre,const char * datos,void * emisor)` | Синхронно публикует пользовательское событие с заданными текстовой нагрузкой и отправителем. Возвращает `false`, если имя пустое или это зарезервированное событие движка. |
| `bool serviciosEventoEsDelMotor(const char * nombre)` | Возвращает `true`, если имя соответствует зарезервированному событию движка. |
| `int serviciosEventoCantidadSuscriptores(const char * nombre)` | Возвращает количество подписок на указанное событие или общее количество, если имя нулевое или пустое. |

### [`Behaviour/ScriptServiciosRed.h`](../../FunshiEngineGL/src/Behaviour/ScriptServiciosRed.h)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool serviciosRedIniciarHost(int puerto,int maxClientes)` | Запускает сервер без пароля на заданном порту с указанным максимумом клиентов. Возвращает `false`, если порт вне диапазона от 0 до 65535 или запустить сервер не удалось. |
| `bool serviciosRedConectar(const char * ip,int puerto)` | Начинает подключение как клиент к заданным IP и порту без пароля. Возвращает `false`, если IP пуст, порт не находится в диапазоне от 1 до 65535 или запустить подключение не удалось. |
| `void serviciosRedCerrar()` | Закрывает текущий сетевой сеанс, будь то сервер или клиент. |
| `int serviciosRedEstado()` | Возвращает состояние сети: 0 — отключено, 1 — сервер, 2 — подключение, 3 — подключено. |
| `int serviciosRedMiPeerId()` | Возвращает собственный id игрока: 0 — сервер, 1 и более — клиент, -1 — нет подключения. |
| `int serviciosRedCantidadPeers()` | Возвращает количество подключённых пиров. |
| `bool serviciosRedEnviar(int peerDestino,const void * datos,int tam,bool confiable)` | Отправляет необработанные байты указанному пиру (-1: всем с сервера или серверу с клиента) по надёжному или ненадёжному каналу. Возвращает `false`, если отправить не удалось. |
| `int serviciosRedRecibir(int * outPeerId,void * buffer,int maxTam)` | Извлекает следующее сообщение из необработанных байтов, записывает пира-отправителя и копирует данные в `buffer`. Возвращает количество прочитанных байтов, 0, если сообщений нет, или необходимый размер со знаком минус, если буфер нулевой или мал (сообщение остаётся в очереди). |
| `bool serviciosRedIniciarServidor(int puerto,int maxJugadores,const char * clave,unsigned idJuego,const char * ipEscucha,bool jugadorLocal)` | Запускает сервер партии с портом, максимумом игроков, паролем, `idJuego`, IP прослушивания и признаком наличия локального игрока. Возвращает `false`, если порт вне диапазона от 0 до 65535 или запустить сервер не удалось. |
| `bool serviciosRedConectarA(const char * direccion,int puerto,const char * clave,const char * datosEntrada,unsigned idJuego)` | Начинает подключение к партии как клиент по адресу (IP или имени) с паролем, текстом входа и `idJuego`; результат приходит через уведомления о подключении. Возвращает `false`, если адрес пуст или запустить подключение не удалось. |
| `bool serviciosRedExpulsar(int jugador)` | С сервера исключает указанного игрока. Возвращает `false`, если сделать это не удалось. |
| `int serviciosRedJugadores(int * salida,int maxCantidad)` | Копирует в `salida`, до `maxCantidad`, id игроков партии и возвращает общее количество, даже если оно его превышает. |
| `float serviciosRedPing(int jugador)` | Возвращает время приёма-передачи в миллисекундах с указанным игроком или -1, если оно неизвестно. |
| `float serviciosRedPerdida(int jugador)` | Возвращает долю потерянных пакетов (от 0 до 1) с указанным игроком. |
| `int serviciosRedUltimoMotivo()` | Возвращает как целое причину последнего отключения или сбоя (0 — нет). |
| `bool serviciosRedEnviarMensaje(int destino,const char * tipo,const void * datos,int tam,int canal)` | Отправляет типизированное сообщение указанному получателю по каналу 0 (ненадёжный), 1 (надёжный) или 2 (упорядоченный). Возвращает `false`, если тип нулевой, канал или размер недопустимы, отсутствуют данные или отправка не удалась. |
| `int serviciosRedRecibirMensaje(int * outJugador,char * outTipo,int maxTipo,int * outCanal,void * buffer,int maxTam,int * outTam)` | Просматривает следующее сообщение, не взятое ни одним слушателем, записывает игрока, тип (усечённый до `maxTipo`), канал и размер и копирует данные в `buffer`. Возвращает 1, если сообщение извлечено, 0, если сообщений нет, или -1, если буфер нулевой или мал, и в этом случае сообщение остаётся в очереди. |
| `int serviciosRedSuscribir(int aviso,const char * tipo,void (* oyente)(void * datos,AvisoRedScript * aviso),void (* liberar)(void * datos),void * datos)` | Регистрирует от имени текущего скрипта C-слушателя сетевого уведомления от 1 до 8 (с фильтром по типу для сообщений), который получает `AvisoRedScript`; значение `aceptar`, оставленное слушателем, возвращается в сеть. Возвращает id или 0, если слушатель нулевой или уведомление недопустимо (вызывая `liberar`). |
| `bool serviciosRedDesuscribir(int id)` | Удаляет сетевого слушателя с этим id. Возвращает `false`, если его не было. |

### [`Behaviour/ScriptServiciosTareas.h`](../../FunshiEngineGL/src/Behaviour/ScriptServiciosTareas.h)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `int serviciosTareaEnSegundoPlano(void (* trabajo)(void *),void (* alTerminar)(void *),void (* liberar)(void *),void * datos)` | Ставит в очередь `ScriptRuntime::tareas()` от имени текущего скрипта C-работу для рабочего потока с её необязательным `alTerminar` в главном потоке и её `liberar`. Возвращает id задачи или 0, если это не удалось. |
| `int serviciosTareaEnHiloPrincipal(void (* funcion)(void *),void (* liberar)(void *),void * datos)` | Ставит в очередь от имени текущего скрипта C-функцию для выполнения в главном потоке перед следующим `onUpdate`; может вызываться из любого потока. Возвращает id задачи или 0, если это не удалось. |
| `int serviciosTareaDespues(float segundos,void (* funcion)(void *),void (* liberar)(void *),void * datos)` | Планирует от имени текущего скрипта выполнение C-функции в главном потоке через указанное количество игровых секунд. Возвращает id задачи или 0, если это не удалось. |
| `bool serviciosTareaCancelar(int id)` | Отменяет задачу с этим id. Возвращает `true`, если она ещё не была завершена; уже выполняющаяся работа завершается, а её `alTerminar` не вызывается. |
| `bool serviciosTareaCancelada()` | Возвращает, была ли отменена задача, выполняющаяся в текущем потоке. |
| `bool serviciosEsHiloPrincipal()` | Возвращает `true`, если выполнение идёт в главном потоке или он ещё не был установлен. |
| `bool enHiloPrincipalScript(const char * servicio)` | Возвращает `true`, если выполняется в главном потоке или он ещё не задан; в другом потоке возвращает `false` и записывает одно предупреждение в `std::cerr` на каждое имя сервиса, защищённое mutex. |

## Behaviour/Backends

Backend-ы языков скриптов движка. Каждый backend реализует `BackendScript` для C++, Java, Kotlin или Rust: компилирует исходник скрипта соответствующим инструментом, поддерживает кеш артефактов, загружает результат (динамическую библиотеку или класс во встроенной JVM) и вызывает callback-и поведения. Также включает обнаружение toolchain-ов (JDK, Kotlin, Rust, Visual Studio), формирование команд компиляции и нативные функции JNI, предоставляющие API движка JVM-скриптам.

### [`Behaviour/Backends/BackendCpp.h`](../../FunshiEngineGL/src/Behaviour/Backends/BackendCpp.h)

#### `class BackendCpp`

Бэкенд скриптов C++: компилирует `.cpp` в разделяемую библиотеку компилятором движка, сохраняет её в кэше по хешу исходника и его заголовков, загружает через `dlopen`/`LoadLibrary` и создаёт экземпляр `IScriptBehaviour` с помощью экспортированной фабрики. Также использует предкомпилированные артефакты из манифеста и, на Android, библиотеки, упакованные в APK.

| Функция | Описание |
|---|---|
| `const char * lenguaje() const override` | Возвращает `cpp`. |
| `bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error) override` | Вызывает `compilarYCargarConOpciones` с параметрами по умолчанию и без вывода предупреждений. |
| `bool compilarYCargarConOpciones(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error,const OpcionesCompilacionScript & opciones,std::string * warningsOut=nullptr) override` | Получает библиотеку скрипта (предкомпилированную, из кэша или компилируя её во временной папке под mutex на артефакт), загружает её, создаёт экземпляр поведения экспортированной фабрикой, подключает к нему таблицу API и сервисов и заполняет `salida`. Возвращает `false` с сообщением в `error`, если отсутствуют исходник или заголовки, если компиляция не удалась или если не удаётся загрузить библиотеку или её фабрику. |
| `bool tieneArtefactoVigente(const std::string & fuente,const std::string & nombreClase) const override` | Возвращает `true`, если в манифесте есть предкомпилированный артефакт или в кеше есть непустая библиотека для текущей версии исходника; в Android всегда возвращает `true`. |
| `void descargar(ComportamientoCargado & comportamiento) override` | Выгружает поведение без объекта-владельца, то есть без вызова `onStop`. |
| `void descargar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Если есть владелец, вызывает `onStop`, уничтожает экземпляр, сбрасывает `comportamiento` перед закрытием библиотеки и, если она не предкомпилирована, закрывает её и регистрирует выгрузку в кэше артефактов. |
| `void llamarInicio(ComportamientoCargado & comportamiento,GameObject * owner) override` | Вызывает `onStart` экземпляра с защитой от исключений. |
| `void llamarActivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Вызывает `onEnable` экземпляра с защитой от исключений. |
| `void llamarDesactivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Вызывает `onDisable` экземпляра с защитой от исключений. |
| `void llamarActualizar(ComportamientoCargado & comportamiento,GameObject * owner,float deltaTime) override` | Вызывает `onUpdate` экземпляра с `deltaTime` с защитой от исключений. |
| `void llamarDetener(ComportamientoCargado & comportamiento,GameObject * owner) override` | Вызывает `onStop` экземпляра с защитой от исключений. |
| `void llamarContacto(ComportamientoCargado & comportamiento,GameObject * owner,Collider * propio,Collider * otro,TipoContacto tipo) override` | Вызывает `onCollisionEnter`, `onCollisionStay` или `onCollisionExit` в зависимости от `tipo` с защитой от исключений; ничего не делает, если поведение недопустимо или уже дало сбой. |
| `static std::string hashBaseArtefacto(const std::string & fuente)` | Возвращает в шестнадцатеричном виде 64-битный хеш FNV-1a канонического пути исходного файла, компилятора, его флагов и версии среды выполнения скриптов. |
| `static std::string artefacto(const std::string & fuente,const std::string & hashBase)` | Возвращает путь к артефакту в папке кэша, образованный из `hashBase` и отпечатка версии исходника и его include движка (вычисленного через `huellaVersionFuenteMemo`), с расширением библиотеки платформы. |
| `static std::string compiladorRuta()` | Возвращает компилятор C++, используемый для скриптов, для отображения в строке состояния редактора. |
| `static std::string cacheDir()` | Возвращает папку кэша артефактов скриптов. |

### [`Behaviour/Backends/BackendCpp.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendCpp.cpp)

#### `struct BackendCpp::compilarYCargarConOpciones::ModuloPrecompilado`

Запись статического кэша уже загруженных предкомпилированных библиотек внутри `compilarYCargarConOpciones`: дескриптор библиотеки и её фабричная функция.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `const char * nombreFabrica()` | Возвращает имя символа фабрики, экспортируемого скомпилированной библиотекой скрипта C++ (`FUNSHI_SYM_CREAR`). |
| `void registrarFalloCallback(ComportamientoCargado & comportamiento,const char * callback,const std::string & detalle)` | Помечает поведение как имеющее ошибку времени выполнения, сохраняет имя callback и подробности и регистрирует диагностическое событие уровня ошибки `SCRIPT_CALLBACK_FAILED`. Регистрирует только первый сбой и не выбрасывает исключений. |
| `template<typename Funcion> void invocarCallback(ComportamientoCargado & comportamiento,const char * callback,Funcion && funcion)` | Выполняет `funcion`, если поведение допустимо и не имеет предыдущего сбоя; перехватывает любое исключение и регистрирует его через `registrarFalloCallback`, после чего поведение перестаёт получать callback. |
| `std::string compilador()` | Возвращает компилятор C++ для скриптов: заданный переменной окружения `FUNSHI_CXX`, если она определена (с предупреждением в `std::cerr`, если путь не существует), или выбранный `CompilacionCpp::elegirCompilador` на основе компилятора движка и наличия Visual Studio. |
| `std::string directorioSrcMotor()` | Возвращает папку заголовков движка для компиляции скриптов, разрешённую с помощью `RutaCabecerasScript::resolver` на основе `FUNSHI_SRC_DIR` (окружение или значение времени компиляции) и каталога исполняемого файла; может вернуть пустую строку, если папка не найдена. |
| `std::string directorioCache()` | Возвращает папку кэша артефактов скриптов: `funshi_scripts` внутри `TEMP` в Windows или внутри `TMPDIR` (или `/tmp`) в остальных системах. |
| `std::string mtimeDe(const std::string & ruta)` | Возвращает в виде текста дату последнего изменения файла или пустую строку, если её не удаётся прочитать. |
| `bool artefactoDisponible(const std::string & artefactoPath)` | Возвращает `true`, если путь является обычным файлом размером больше нуля. |

### [`Behaviour/Backends/BackendJava.h`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJava.h)

#### `class BackendJava`

Бэкенд скриптов Java: компилирует `.java` с помощью `javac` вместе со встроенным SDK в кэшируемую папку классов и выполняет поведение на динамически загруженной (`libjvm`/`jvm.dll`) или заимствованной (ART на Android) JVM через JNI. Каждое поведение загружается собственным загрузчиком классов, а сериализуемые поля читаются и записываются через JNI-рефлексию.

| Функция | Описание |
|---|---|
| `const char * lenguaje() const override` | Возвращает `java`. |
| `bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error) override` | Использует предкомпилированный класс из манифеста, если он есть; иначе обеспечивает наличие скомпилированного SDK, перекомпилирует исходник с помощью `javac`, когда скомпилированный класс отсутствует или его дата старше даты исходника, и загружает класс в `salida`. Возвращает `false` с сообщением в `error`, если отсутствует исходник или `javac`, если компиляция не удалась или если загрузка в JVM не удалась. |
| `void descargar(ComportamientoCargado & comportamiento) override` | Выгружает поведение без объекта-владельца, то есть без вызова `detener`. |
| `void descargar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Если есть владелец, вызывает `detener` у экземпляра Java, освобождает глобальные ссылки на экземпляр, класс и загрузчик, уничтожает `DatosJava` и сбрасывает `comportamiento`. |
| `void llamarInicio(ComportamientoCargado & comportamiento,GameObject * owner) override` | Вызывает `iniciar(long)` Java-экземпляра с handle владельца и регистрирует любое исключение Java как сбой среды выполнения. |
| `void llamarActivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Вызывает `alActivar(long)` Java-экземпляра, если класс его определяет; регистрирует любое исключение как сбой среды выполнения. |
| `void llamarDesactivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Вызывает `alDesactivar(long)` Java-экземпляра, если класс его определяет; регистрирует любое исключение как сбой среды выполнения. |
| `void llamarActualizar(ComportamientoCargado & comportamiento,GameObject * owner,float deltaTime) override` | Вызывает `actualizar(long, double)` Java-экземпляра с handle владельца и `deltaTime`; регистрирует любое исключение как сбой среды выполнения. |
| `void llamarDetener(ComportamientoCargado & comportamiento,GameObject * owner) override` | Вызывает `detener(long)` Java-экземпляра; регистрирует любое исключение как сбой среды выполнения. |
| `void llamarContacto(ComportamientoCargado & comportamiento,GameObject * owner,Collider * propio,Collider * otro,TipoContacto tipo) override` | Вызывает `colisionInicio`, `colisionPersistencia` или `colisionFin` в зависимости от `tipo` с handle владельца и обоих коллайдеров; регистрирует любое исключение как сбой среды выполнения. |
| `void inyectar(ComportamientoCargado & comportamiento,const std::vector<ReflejoScripts::ValorCampo> & valores) override` | Записывает через JNI в поля Java-экземпляра значения, сопоставленные по имени в соответствии с их типом; поля объектного типа разрешаются по имени в handle `GameObject`. Поля без значения не изменяются. |
| `std::vector<ReflejoScripts::ValorCampo> extraer(ComportamientoCargado & comportamiento) override` | Читает через JNI сериализуемые поля экземпляра Java и возвращает их значения; поля объектного типа возвращаются как имя `GameObject`, на который они ссылаются. |
| `static std::string javacRuta()` | Возвращает путь к `javac`, используемый бэкендом. |
| `static std::string libjvmRuta()` | Возвращает путь к библиотеке JVM, разрешённый во время выполнения. |
| `static bool jvmArrancada()` | Возвращает, запущена ли уже JVM или принята в управление. |
| `static std::string cacheDir()` | Возвращает папку кэша Java-скриптов. |
| `static bool adoptarJvmExterna(void * javaVm)` | Принимает уже инициализированную `JavaVM*` (например, ART на Android), при необходимости присоединяя текущий поток, без загрузки `libjvm`. Возвращает `false`, если указатель null или не удаётся получить окружение JNI. |
| `static void apagarJvm()` | Освобождает кэш классов и, если JVM собственная, уничтожает её через `DestroyJavaVM`; если внешняя, просто забывает её. Должен вызываться из потока, создавшего JVM, после выгрузки всех скриптов. |

### [`Behaviour/Backends/BackendJavaCiclo.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaCiclo.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void informarExcepcion(ComportamientoCargado & comportamiento,JNIEnv * env,const char * operacion)` | Если есть необработанное исключение Java, очищает его и, если это первый сбой поведения, помечает его сбоем среды выполнения, сохраняет операцию и подробности и регистрирует диагностическое событие `SCRIPT_CALLBACK_FAILED`. |

### [`Behaviour/Backends/BackendJavaCompilacion.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaCompilacion.cpp)

#### `struct (анонимное)::CacheClaseJvm`

Запись кэша загруженных Java-классов: глобальные ссылки на загрузчик и на класс, а также `jmethodID` конструктора и callback-ов жизненного цикла и коллизий.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::vector<std::string> rutasSdkRed(const std::string & sdkDir)` | Возвращает пути внутри `sdkDir` к исходникам Java SDK для сети, сцен, данных партии и событий (`Red.java`, `Escena.java`, `Partida.java`, `Eventos.java` и др.). |
| `std::string firmarCaracter(const std::string & tipo)` | Возвращает дескриптор типа JNI для поддерживаемого имени типа Java (`int`, `long`, `float`, `double`, `boolean`, `java.lang.String`) или пустую строку, если тип не поддерживается. |
| `ReflejoScripts::TagTipo etiquetaDeTipo(const std::string & tipo)` | Возвращает метку типа сериализуемого поля для типа Java: `long` интерпретируется как ссылка на `GameObject` (`Objeto`), а любой нечисловой и нелогический тип — как `Texto`. |
| `std::string leerArchivo(const std::string & ruta)` | Возвращает всё содержимое файла или пустую строку, если его не удаётся открыть. |
| `void escribirSiCambia(const std::string & ruta,const std::string & contenido)` | Записывает `contenido` в `ruta`, создавая необходимые папки, только если файл не существует или его содержимое отличается. |
| `std::unordered_map<std::string,CacheClaseJvm> & mapaCacheClasesJvm()` | Возвращает статическую карту загруженных классов Java, проиндексированную по папке классов, имени класса и дате исходника. |

### [`Behaviour/Backends/BackendJavaDetalle.h`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaDetalle.h)

#### `struct BackendJavaDetalle::Jvm`

Глобальное состояние JVM, используемой `BackendJava`: загруженная библиотека `libjvm`, `JavaVM` и `JNIEnv` потока, который её создал или заимствовал, признак внешней JVM (например, ART на Android) и последнее сообщение об ошибке.

#### `struct (анонимное)::raicesRegistroWindows::Origen`

Пара из ключа реестра и имени значения, которую `raicesRegistroWindows` запрашивает для получения корня каждого JDK.

#### `class BackendJavaDetalle::MarcoLocalJNI`

RAII-страж кадра локальных ссылок JNI: `abrir` помещает его, а деструктор освобождает, если кадр был открыт.

| Функция | Описание |
|---|---|
| `explicit MarcoLocalJNI(JNIEnv * entorno)` | Сохраняет окружение JNI, не открывая никакого кадра. |
| `~MarcoLocalJNI()` | Освобождает фрейм локальных ссылок, если он был открыт. |
| `bool abrir(jint capacidad)` | Помещает кадр локальных ссылок указанной ёмкости; возвращает `true`, если он был открыт. |

#### `struct BackendJavaDetalle::DatosJava`

Приватное состояние `BackendJava` для загруженного поведения (хранится в `ComportamientoCargado::datos`): глобальные ссылки на класс и его загрузчик, `jmethodID` callback-ов жизненного цикла и коллизий и `jfieldID` сериализуемых полей по имени.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `Jvm & jvm()` | Возвращает единственный (статический) экземпляр состояния `Jvm`. |
| `std::string directorioCache()` | Возвращает папку кэша скриптов Java: `funshi_scripts/java` внутри `TEMP` в Windows или внутри `TMPDIR` (или `/tmp`) в остальных системах. |
| `void limpiarCacheClasesJvm(JNIEnv * env)` | Освобождает глобальные ссылки JNI на классы и загрузчики, хранящиеся в кэше классов Java, и очищает кэш; без `env` только очищает карту. |
| `fs::path libjvmEnRaiz(const fs::path & raiz)` | Возвращает путь к библиотеке JVM (`bin/server/jvm.dll` в Windows, `lib/server/libjvm.so` или `.dylib` в остальных системах) внутри заданного корня JDK или пустой путь, если её нет. В Windows также принимает в качестве корня путь к `jvm.lib`. |
| `fs::path javacEnRaiz(const fs::path & raiz)` | Возвращает путь к `bin/javac` (или `bin/javac.exe`) внутри заданного корня JDK или пустой путь, если его нет. |
| `fs::path raizJreEmbebido()` | Возвращает папку `jre` рядом с исполняемым файлом или пустой путь, если каталог исполняемого файла неизвестен. |
| `std::vector<fs::path> raicesRegistroWindows()` | Только в Windows: возвращает корни JDK, зарегистрированные в реестре Windows под ключами JavaSoft и Eclipse Adoptium. |
| `std::vector<fs::path> raicesComunesWindows()` | Только в Windows: возвращает подпапки обычных мест установки JDK в `Program Files` (Java, Eclipse Adoptium, Microsoft, Amazon Corretto, Zulu) и в `LOCALAPPDATA`. |
| `std::vector<fs::path> raicesJdk()` | Возвращает без дубликатов и в порядке приоритета корни-кандидаты JDK: встроенный JRE, JDK из папки toolchains движка, `JAVA_HOME` и места из реестра и обычные места установки платформы. |
| `const std::vector<fs::path> & raicesJdkCache()` | Возвращает список `raicesJdk`, вычисляемый один раз при первом вызове. |
| `const ResolucionJdk::Herramientas & herramientasJdk()` | Возвращает однократно вычисленные инструменты JDK: библиотеку JVM (из `FUNSHI_LIBJVM` или из первого корня с JVM), её корень и `javac` из того же корня; в крайнем случае использует путь к JVM, заданный при компиляции, а переменная `JAVAC` заменяет выведенный компилятор. |
| `std::string rutaLibjvm()` | Возвращает путь к библиотеке JVM, разрешённый `herramientasJdk`. |
| `bool arrancarJvm(const std::string & classesDir,std::string & error)` | Загружает библиотеку JVM и создаёт виртуальную машину с classpath `classesDir` плюс стандартная библиотека Kotlin, если она доступна. Возвращает `true`, если JVM уже была запущена или была создана; возвращает `false` с сообщением в `error`, если библиотеки нет, она не экспортирует `JNI_CreateJavaVM` или создание не удалось. |
| `JNIEnv * entorno()` | Возвращает `JNIEnv` JVM или `nullptr`, если она не запущена. |
| `std::string javacExe()` | Возвращает путь к `javac`, разрешённый `herramientasJdk`, или, если такового нет, значение, заданное при компиляции (по умолчанию `javac`). |
| `inline std::string nuevoNombreUTF8(const std::string & estrecho)` | Преобразует строку в нативной кодировке системы в UTF-8 для передачи в JNI; в POSIX возвращает её без изменений. |
| `std::string detalleExcepcion(JNIEnv * env)` | Если есть необработанное исключение Java, возвращает его сообщение или, если сообщения нет, простое имя его класса и очищает исключение; возвращает пустую строку, если исключения нет. |
| `std::string leerCadena(JNIEnv * env,jstring valor)` | Возвращает содержимое строки Java в UTF-8 или пустую строку, если `env` или `valor` нулевые либо строку не удаётся прочитать. |
| `std::string contextoHerramientas(const std::string & classesDir)` | Возвращает многострочный блок текста с папкой кэша, папкой классов и разрешёнными путями к `javac`, JVM и JDK для добавления в сообщения об ошибках. |
| `void * comoObjeto(jlong objeto)` | Преобразует хэндл `long`, полученный из Java, в непрозрачный указатель на объект движка. |
| `jstring nativoNombre(JNIEnv * env,jclass,jlong objeto)` | JNI-реализация `Nativo.nombre`: возвращает имя объекта как строку Java (пустую, если имени нет). |
| `jfloat nativoPosicionX(JNIEnv *,jclass,jlong o)` | JNI-реализация `Nativo.posicionX`: возвращает координату X позиции объекта. |
| `jfloat nativoPosicionY(JNIEnv *,jclass,jlong o)` | JNI-реализация `Nativo.posicionY`: возвращает координату Y позиции объекта. |
| `jfloat nativoPosicionZ(JNIEnv *,jclass,jlong o)` | JNI-реализация `Nativo.posicionZ`: возвращает координату Z позиции объекта. |
| `void nativoFijarPosicion(JNIEnv *,jclass,jlong o,jfloat x,jfloat y,jfloat z)` | JNI-реализация `Nativo.fijarPosicion`: назначает позицию объекта. |
| `jboolean nativoFijarVelocidadHorizontal(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | JNI-реализация `Nativo.fijarVelocidadHorizontal`: назначает горизонтальную мировую скорость (X, Z) твёрдого тела объекта; возвращает `false`, если у него нет `RigidBody`. |
| `jboolean nativoSaltar(JNIEnv *,jclass,jlong o,jfloat velocidad)` | JNI-реализация `Nativo.saltar`: выполняет прыжок с указанной скоростью, если тело стоит на опоре; возвращает, был ли прыжок. |
| `jstring nativoEtiqueta(JNIEnv * env,jclass,jlong objeto)` | JNI-реализация `Nativo.etiqueta`: возвращает тег объекта как строку Java (пустую, если тега нет). |
| `jboolean nativoTieneEtiqueta(JNIEnv * env,jclass,jlong objeto,jstring etiqueta)` | JNI-реализация `Nativo.tieneEtiqueta`: возвращает, есть ли у объекта заданный тег; `false`, если тег нулевой. |
| `jlong nativoObjetoDeCollider(JNIEnv *,jclass,jlong collider)` | JNI-реализация `Nativo.objetoDeCollider`: возвращает handle объекта-владельца коллайдера или 0. |
| `void nativoFijarEscala(JNIEnv *,jclass,jlong o,jfloat x,jfloat y,jfloat z)` | JNI-реализация `Nativo.fijarEscala`: назначает масштаб объекта. |
| `void nativoFijarRotacion(JNIEnv *,jclass,jlong o,jfloat a,jfloat x,jfloat y,jfloat z)` | JNI-реализация `Nativo.fijarRotacion`: назначает поворот объекта в виде угла и оси. |
| `jfloat nativoRotacion(JNIEnv *,jclass,jlong objeto,int eje)` | Возвращает компоненту поворота объекта согласно `eje`: 0 — угол в радианах, 1, 2 и 3 — компоненты X, Y и Z единичной оси. |
| `jfloat nativoEscala(JNIEnv *,jclass,jlong objeto,int eje)` | Возвращает компоненту масштаба объекта согласно `eje` (0 = X, 1 = Y, иное = Z). |
| `jfloat nativoRotacionAngulo(JNIEnv * e,jclass c,jlong o)` | JNI-реализация `Nativo.rotacionAngulo`: возвращает угол поворота объекта в радианах. |
| `jfloat nativoRotacionEjeX(JNIEnv * e,jclass c,jlong o)` | JNI-реализация `Nativo.rotacionEjeX`: возвращает компоненту X оси поворота. |
| `jfloat nativoRotacionEjeY(JNIEnv * e,jclass c,jlong o)` | JNI-реализация `Nativo.rotacionEjeY`: возвращает компоненту Y оси поворота. |
| `jfloat nativoRotacionEjeZ(JNIEnv * e,jclass c,jlong o)` | JNI-реализация `Nativo.rotacionEjeZ`: возвращает компоненту Z оси поворота. |
| `jfloat nativoEscalaX(JNIEnv * e,jclass c,jlong o)` | JNI-реализация `Nativo.escalaX`: возвращает масштаб объекта по X. |
| `jfloat nativoEscalaY(JNIEnv * e,jclass c,jlong o)` | JNI-реализация `Nativo.escalaY`: возвращает масштаб объекта по Y. |
| `jfloat nativoEscalaZ(JNIEnv * e,jclass c,jlong o)` | JNI-реализация `Nativo.escalaZ`: возвращает масштаб объекта по Z. |
| `void nativoImprimir(JNIEnv * env,jclass,jstring texto)` | JNI-реализация `Nativo.imprimir`: выводит текст в консоль движка; игнорирует нулевые строки. |
| `jint nativoReproducirSonido(JNIEnv * env,jclass,jstring ruta,jfloat volumen,jboolean bucle)` | JNI-реализация `Nativo.reproducirSonido`: воспроизводит звуковой файл с указанными громкостью и циклом; возвращает handle, больший или равный 0, или -1, если путь нулевой или воспроизвести не удалось. |
| `void nativoDetenerSonido(JNIEnv *,jclass,jint handle)` | JNI-реализация `Nativo.detenerSonido`: останавливает звук с заданным handle. |
| `jboolean nativoReproducirMusica(JNIEnv * env,jclass,jstring ruta,jfloat volumen,jfloat fundido)` | JNI-реализация `Nativo.reproducirMusica`: воспроизводит музыкальный трек с указанными громкостью и переходом; возвращает `false`, если путь нулевой или воспроизвести не удалось. |
| `void nativoDetenerMusica(JNIEnv *,jclass,jfloat fundido)` | JNI-реализация `Nativo.detenerMusica`: останавливает музыку с затуханием заданной длительности. |
| `void nativoVolumenMusica(JNIEnv *,jclass,jfloat volumen)` | JNI-реализация `Nativo.volumenMusica`: назначает громкость музыки. |
| `jlong nativoObjetoPorNombre(JNIEnv * env,jclass,jstring nombre)` | JNI-реализация `Nativo.objetoPorNombre`: возвращает handle объекта с этим именем или 0, если его нет или имя нулевое. |
| `jlong nativoObjetoPorId(JNIEnv *,jclass,jint id)` | JNI-реализация `Nativo.objetoPorId`: возвращает handle объекта с этим постоянным ID или 0. |
| `jlong nativoObjetoPorEtiqueta(JNIEnv * env,jclass,jstring etiqueta)` | JNI-реализация `Nativo.objetoPorEtiqueta`: возвращает handle первого объекта с этим тегом или 0, если такого нет или тег нулевой. |
| `jboolean nativoTecla(JNIEnv * env,jstring tecla,int consulta)` | Запрашивает состояние именованной клавиши согласно `consulta`: 0 — удерживается, 1 — нажата в этом кадре, иное значение — отпущена в этом кадре. Возвращает `false`, если имя нулевое. |
| `jboolean nativoTeclaSostiene(JNIEnv * env,jclass,jstring tecla)` | JNI-реализация `Nativo.teclaSostiene`: возвращает, удерживается ли именованная клавиша. |
| `jboolean nativoTeclaPresionada(JNIEnv * env,jclass,jstring tecla)` | JNI-реализация `Nativo.teclaPresionada`: возвращает, была ли именованная клавиша нажата в этом кадре. |
| `jboolean nativoTeclaSoltada(JNIEnv * env,jclass,jstring tecla)` | JNI-реализация `Nativo.teclaSoltada`: возвращает, была ли именованная клавиша отпущена в этом кадре. |
| `jfloat nativoDeltaMouseX(JNIEnv *,jclass)` | JNI-реализация `Nativo.deltaMouseX`: возвращает горизонтальное смещение мыши за кадр. |
| `jfloat nativoDeltaMouseY(JNIEnv *,jclass)` | JNI-реализация `Nativo.deltaMouseY`: возвращает вертикальное смещение мыши за кадр. |
| `jfloat nativoMasa(JNIEnv *,jclass,jlong o)` | JNI-реализация `Nativo.masa`: возвращает массу твёрдого тела (0 = статическое тело или тела нет). |
| `jboolean nativoFijarMasa(JNIEnv *,jclass,jlong o,jfloat masa)` | JNI-реализация `Nativo.fijarMasa`: назначает массу твёрдого тела; возвращает `false`, если у объекта нет требуемого компонента. |
| `jboolean nativoUsaGravedad(JNIEnv *,jclass,jlong o)` | JNI-реализация `Nativo.usaGravedad`: возвращает, использует ли твёрдое тело гравитацию. |
| `jboolean nativoFijarUsoGravedad(JNIEnv *,jclass,jlong o,jboolean usar)` | JNI-реализация `Nativo.fijarUsoGravedad`: включает или выключает гравитацию твёрдого тела; возвращает `false`, если у объекта нет требуемого компонента. |
| `jfloat nativoEscalaGravedad(JNIEnv *,jclass,jlong o)` | JNI-реализация `Nativo.escalaGravedad`: возвращает коэффициент масштаба гравитации твёрдого тела. |
| `jboolean nativoFijarEscalaGravedad(JNIEnv *,jclass,jlong o,jfloat escala)` | JNI-реализация `Nativo.fijarEscalaGravedad`: назначает коэффициент масштаба гравитации твёрдого тела; возвращает `false`, если у объекта нет требуемого компонента. |
| `jfloat nativoFriccion(JNIEnv *,jclass,jlong o)` | JNI-реализация `Nativo.friccion`: возвращает трение твёрдого тела. |
| `jboolean nativoFijarFriccion(JNIEnv *,jclass,jlong o,jfloat friccion)` | JNI-реализация `Nativo.fijarFriccion`: назначает трение твёрдого тела; возвращает `false`, если у объекта нет требуемого компонента. |
| `jboolean nativoFreezeEje(JNIEnv *,jclass,jlong o,jint eje,bool rotacion)` | Возвращает, заморожен ли у твёрдого тела по заданной оси (0 = X, 1 = Y, 2 = Z) поворот (`rotacion` истинно) или позиция. |
| `jboolean nativoPosicionCongelada(JNIEnv * e,jclass c,jlong o,jint eje)` | JNI-реализация `Nativo.posicionCongelada`: возвращает, заморожена ли позиция тела по заданной оси. |
| `jboolean nativoRotacionCongelada(JNIEnv * e,jclass c,jlong o,jint eje)` | JNI-реализация `Nativo.rotacionCongelada`: возвращает, заморожен ли поворот тела по заданной оси. |
| `jboolean nativoFijarFreeze(JNIEnv *,jclass,jlong o,jboolean x,jboolean y,jboolean z,bool rotacion)` | Замораживает или освобождает по осям поворот (`rotacion` истинно) или позицию твёрдого тела; возвращает `false`, если у объекта нет тела. |
| `jboolean nativoFijarFreezePosicion(JNIEnv * e,jclass c,jlong o,jboolean x,jboolean y,jboolean z)` | JNI-реализация `Nativo.fijarFreezePosicion`: замораживает или освобождает позицию тела по X, Y и Z; возвращает `false`, если у объекта нет требуемого компонента. |
| `jboolean nativoFijarFreezeRotacion(JNIEnv * e,jclass c,jlong o,jboolean x,jboolean y,jboolean z)` | JNI-реализация `Nativo.fijarFreezeRotacion`: замораживает или освобождает поворот тела по X, Y и Z; возвращает `false`, если у объекта нет требуемого компонента. |
| `void nativoFijarGravedadGlobal(JNIEnv *,jclass,jfloat x,jfloat y,jfloat z)` | JNI-реализация `Nativo.fijarGravedadGlobal`: назначает вектор глобальной гравитации физического мира. |
| `jfloat nativoGravedadGlobalEje(JNIEnv *,jclass,int eje)` | Возвращает компоненту глобальной гравитации согласно `eje` (0 = X, 2 = Z, иное = Y). |
| `jfloat nativoGravedadGlobalX(JNIEnv * e,jclass c)` | JNI-реализация `Nativo.gravedadGlobalX`: возвращает компоненту X глобальной гравитации. |
| `jfloat nativoGravedadGlobalY(JNIEnv * e,jclass c)` | JNI-реализация `Nativo.gravedadGlobalY`: возвращает компоненту Y глобальной гравитации. |
| `jfloat nativoGravedadGlobalZ(JNIEnv * e,jclass c)` | JNI-реализация `Nativo.gravedadGlobalZ`: возвращает компоненту Z глобальной гравитации. |
| `jlong nativoCrearObjeto(JNIEnv * env,jclass,jstring nombre,jlong padre)` | JNI-реализация `Nativo.crearObjeto`: создаёт объект с заданным именем (или без имени, если оно нулевое) как потомка `padre`; возвращает его handle, а объект попадает в сцену в конце кадра. |
| `jboolean nativoDestruirObjeto(JNIEnv *,jclass,jlong o)` | JNI-реализация `Nativo.destruirObjeto`: помечает объект для удаления в конце кадра; возвращает, был ли он помечен. |
| `jlong nativoClonarObjeto(JNIEnv *,jclass,jlong original,jlong padre)` | JNI-реализация `Nativo.clonarObjeto`: создаёт глубокую копию объекта с его компонентами как дочерний объект `padre` (корня, если 0); возвращает её handle. |
| `jboolean nativoAgregarColliderEsfera(JNIEnv *,jclass,jlong o,jfloat radio)` | JNI-реализация `Nativo.agregarColliderEsfera`: добавляет сферический коллайдер заданного радиуса; возвращает `false`, если у объекта уже есть коллайдер. |
| `jboolean nativoAgregarColliderCubo(JNIEnv *,jclass,jlong o,jfloat radio)` | JNI-реализация `Nativo.agregarColliderCubo`: добавляет кубический коллайдер с заданной полустороной; возвращает `false`, если у объекта уже есть коллайдер. |
| `jboolean nativoAgregarRigidBody(JNIEnv *,jclass,jlong o,jfloat masa)` | JNI-реализация `Nativo.agregarRigidBody`: добавляет твёрдое тело с заданной массой; возвращает `false`, если коллайдера нет или тело уже есть. |
| `jlong nativoInstanciarPrefab(JNIEnv * env,jclass,jstring nombre,jlong padre)` | JNI-реализация `Nativo.instanciarPrefab`: создаёт экземпляр именованного префаба как потомка `padre`; возвращает handle корня экземпляра или 0, если имя нулевое или префаба нет. |
| `jobjectArray nativoListarPrefabs(JNIEnv * env,jclass)` | JNI-реализация `Nativo.listarPrefabs`: возвращает Java-массив с именами доступных префабов или `null`, если списка нет. |
| `jlong nativoInterfazDeObjeto(JNIEnv * env,jclass,jstring nombreObjeto)` | JNI-реализация `Nativo.interfazDeObjeto`: возвращает handle интерфейса (`InterfaceComponent`) именованного объекта или 0, если его нет. |
| `jboolean nativoInterfazActiva(JNIEnv *,jclass,jlong interfaz)` | JNI-реализация `Nativo.interfazActiva`: возвращает, активен ли интерфейс. |
| `void nativoInterfazEstablecerActiva(JNIEnv *,jclass,jlong interfaz,jboolean activa)` | JNI-реализация `Nativo.interfazEstablecerActiva`: активирует или деактивирует интерфейс. |
| `jboolean nativoInterfazEstablecerEstado(JNIEnv * env,jclass,jlong interfaz,jstring jsonEstado)` | JNI-реализация `Nativo.interfazEstablecerEstado`: заменяет дерево состояния интерфейса заданным объектом JSON; возвращает `false`, если текст нулевой или не является допустимым JSON. |
| `jboolean nativoInterfazEstablecerValor(JNIEnv * env,jclass,jlong interfaz,jstring clave,jstring valorJson)` | JNI-реализация `Nativo.interfazEstablecerValor`: задаёт литерал JSON `valorJson` по пути JSON Pointer `clave` в состоянии интерфейса; возвращает `false`, если какой-либо аргумент нулевой или операция не удалась. |
| `jstring nativoInterfazValor(JNIEnv * env,jclass,jlong interfaz,jstring rutaJson)` | JNI-реализация `Nativo.interfazValor`: возвращает в виде текста JSON значение, которое интерфейс предоставляет по заданному пути, или `null`, если его нет. |
| `jlong nativoInterfazNativaDeObjeto(JNIEnv * env,jclass,jstring nombreObjeto)` | JNI-реализация `Nativo.interfazNativaDeObjeto`: возвращает handle `Canvas` именованного объекта или содержащего его объекта либо 0, если его нет. |
| `jboolean nativoInterfazNativaVisible(JNIEnv *,jclass,jlong interfaz)` | JNI-реализация `Nativo.interfazNativaVisible`: возвращает, видим ли `Canvas`. |
| `void nativoInterfazNativaEstablecerVisible(JNIEnv *,jclass,jlong interfaz,jboolean visible)` | JNI-реализация `Nativo.interfazNativaEstablecerVisible`: показывает или скрывает `Canvas`. |
| `jboolean nativoInterfazNativaEstablecerTexto(JNIEnv * env,jclass,jlong interfaz,jstring idWidget,jstring texto)` | JNI-реализация `Nativo.interfazNativaEstablecerTexto`: меняет текст элемента `idWidget` в `Canvas`; возвращает `false`, если какой-либо аргумент нулевой или элемента нет. |
| `jboolean nativoInterfazNativaEstablecerVisibleWidget(JNIEnv * env,jclass,jlong interfaz,jstring idWidget,jboolean visible)` | JNI-реализация `Nativo.interfazNativaEstablecerVisibleWidget`: показывает или скрывает элемент `idWidget` в `Canvas`; возвращает `false`, если id нулевой или элемента нет. |
| `jboolean nativoInterfazNativaBotonPulsado(JNIEnv * env,jclass,jlong interfaz,jstring idWidget)` | JNI-реализация `Nativo.interfazNativaBotonPulsado`: возвращает, была ли нажата кнопка `idWidget` в `Canvas` в этом кадре. |
| `jboolean nativoInterfazNativaBotonSostiene(JNIEnv * env,jclass,jlong interfaz,jstring idWidget)` | JNI-реализация `Nativo.interfazNativaBotonSostiene`: возвращает, удерживается ли кнопка `idWidget` в `Canvas`. |
| `jboolean nativoInterfazNativaBotonSobre(JNIEnv * env,jclass,jlong interfaz,jstring idWidget)` | JNI-реализация `Nativo.interfazNativaBotonSobre`: возвращает, находится ли указатель над кнопкой `idWidget` в `Canvas`. |
| `jboolean nativoInterfazNativaEstablecerTamanoWidget(JNIEnv * env,jclass,jlong interfaz,jstring idWidget,jfloat w,jfloat h)` | JNI-реализация `Nativo.interfazNativaEstablecerTamanoWidget`: меняет ширину и высоту элемента `idWidget`; возвращает `false`, если id нулевой или элемента нет. |
| `jboolean nativoInterfazNativaEstablecerColorWidget(JNIEnv * env,jclass,jlong interfaz,jstring idWidget,jfloat r,jfloat g,jfloat b,jfloat a)` | JNI-реализация `Nativo.interfazNativaEstablecerColorWidget`: меняет цвет RGBA элемента `idWidget`; возвращает `false`, если id нулевой или элемента нет. |
| `jboolean nativoInterfazNativaEstablecerPosicionWidget(JNIEnv * env,jclass,jlong interfaz,jstring idWidget,jfloat x,jfloat y)` | меняет позицию элемента `idWidget`; возвращает `false`, если id нулевой или элемента нет. |
| `jboolean nativoEmisorActivo(JNIEnv *,jclass,jlong o)` | JNI-реализация `Nativo.emisorActivo`: возвращает, активен ли эмиттер частиц объекта. |
| `jboolean nativoEmisorEstablecerActivo(JNIEnv *,jclass,jlong o,jboolean activo)` | JNI-реализация `Nativo.emisorEstablecerActivo`: активирует или деактивирует эмиттер частиц; возвращает `false`, если у объекта нет эмиттера. |
| `jboolean nativoEmisorFijarTasa(JNIEnv *,jclass,jlong o,jint cantidadPorSegundo)` | JNI-реализация `Nativo.emisorFijarTasa`: назначает количество частиц, испускаемых в секунду; возвращает `false`, если у объекта нет эмиттера. |
| `jboolean nativoEmisorEmitirRafaga(JNIEnv *,jclass,jlong o,jint cantidad)` | JNI-реализация `Nativo.emisorEmitirRafaga`: немедленно испускает `cantidad` частиц в глобальной позиции объекта; возвращает `false`, если у него нет эмиттера. |
| `jboolean nativoAnimador2DFijarRango(JNIEnv *,jclass,jlong o,jint primerFrame,jint ultimoFrame,jfloat fps,jboolean bucle)` | JNI-реализация `Nativo.animador2DFijarRango`: назначает `Animador2D` диапазон кадров, частоту кадров в секунду и цикл; возвращает `false`, если у объекта нет требуемого компонента. |
| `jboolean nativoAnimador2DReproducir(JNIEnv *,jclass,jlong o,jboolean reproduciendo)` | JNI-реализация `Nativo.animador2DReproducir`: воспроизводит или ставит на паузу `Animador2D`; возвращает `false`, если у объекта нет требуемого компонента. |
| `jboolean nativoAnimador2DReiniciar(JNIEnv *,jclass,jlong o)` | JNI-реализация `Nativo.animador2DReiniciar`: сбрасывает `Animador2D` на первый кадр; возвращает `false`, если у объекта нет требуемого компонента. |
| `jboolean nativoSpriteFijarTinte(JNIEnv *,jclass,jlong o,jfloat r,jfloat g,jfloat b,jfloat a)` | JNI-реализация `Nativo.spriteFijarTinte`: назначает оттенок RGBA `SpriteRenderer`; возвращает `false`, если у объекта нет требуемого компонента. |
| `jboolean nativoSpriteFijarFlipX(JNIEnv *,jclass,jlong o,jboolean flip)` | JNI-реализация `Nativo.spriteFijarFlipX`: зеркально отражает `SpriteRenderer` по горизонтали; возвращает `false`, если у объекта нет требуемого компонента. |
| `jboolean nativoEstaActivo(JNIEnv *,jclass,jlong o)` | JNI-реализация `Nativo.estaActivo`: возвращает, активен ли объект. |
| `void nativoFijarActivo(JNIEnv *,jclass,jlong o,jboolean activo)` | JNI-реализация `Nativo.fijarActivo`: активирует или деактивирует объект. |
| `jboolean nativoMaterialFijarDifuso(JNIEnv *,jclass,jlong o,jfloat r,jfloat g,jfloat b)` | JNI-реализация `Nativo.materialFijarDifuso`: назначает диффузный цвет материала объекта; возвращает `false`, если у объекта нет требуемого компонента. |
| `jboolean nativoMaterialFijarEmision(JNIEnv *,jclass,jlong o,jfloat r,jfloat g,jfloat b)` | JNI-реализация `Nativo.materialFijarEmision`: назначает цвет излучения материала объекта; возвращает `false`, если у объекта нет требуемого компонента. |
| `jboolean nativoAnimadorClip(JNIEnv * env,jclass,jlong o,jstring rutaClip)` | JNI-реализация `Nativo.animadorClip`: назначает клип `AnimadorTransform` по заданному пути; возвращает `false`, если путь нулевой или компонент отсутствует. |
| `jboolean nativoAnimadorReproducir(JNIEnv *,jclass,jlong o)` | JNI-реализация `Nativo.animadorReproducir`: воспроизводит `AnimadorTransform` объекта; возвращает `false`, если у объекта нет требуемого компонента. |
| `jboolean nativoAnimadorPausar(JNIEnv *,jclass,jlong o)` | JNI-реализация `Nativo.animadorPausar`: ставит на паузу `AnimadorTransform` объекта; возвращает `false`, если у объекта нет требуемого компонента. |
| `jboolean nativoAnimadorReiniciar(JNIEnv *,jclass,jlong o)` | JNI-реализация `Nativo.animadorReiniciar`: перезапускает `AnimadorTransform` объекта; возвращает `false`, если у объекта нет требуемого компонента. |
| `jboolean nativoEsqueletoReproducirClip(JNIEnv * env,jclass,jlong o,jstring nombreClip,jfloat duracionBlend,jboolean bucle)` | JNI-реализация `Nativo.esqueletoReproducirClip`: воспроизводит в `AnimadorEsqueletico` именованный клип с заданными длительностью смешивания и циклом; возвращает `false`, если имя нулевое или компонент отсутствует. |
| `jboolean nativoEsqueletoFijarVelocidad(JNIEnv *,jclass,jlong o,jfloat velocidad)` | JNI-реализация `Nativo.esqueletoFijarVelocidad`: назначает скорость воспроизведения `AnimadorEsqueletico`; возвращает `false`, если у объекта нет требуемого компонента. |
| `jboolean nativoEsqueletoPausar(JNIEnv *,jclass,jlong o)` | JNI-реализация `Nativo.esqueletoPausar`: ставит на паузу `AnimadorEsqueletico`; возвращает `false`, если у объекта нет требуемого компонента. |
| `jboolean nativoEsqueletoReanudar(JNIEnv *,jclass,jlong o)` | JNI-реализация `Nativo.esqueletoReanudar`: возобновляет `AnimadorEsqueletico`; возвращает `false`, если у объекта нет требуемого компонента. |
| `jfloat nativoTerrenoObtenerAltura(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | JNI-реализация `Nativo.terrenoObtenerAltura`: возвращает высоту поверхности ландшафта в мировой позиции (x, z) или 0, если у объекта нет `Terreno`. |
| `jfloat nativoTerrenoNormalX(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | JNI-реализация `Nativo.terrenoNormalX`: возвращает компоненту X нормали ландшафта в (x, z) или 0, если данных нет. |
| `jfloat nativoTerrenoNormalY(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | JNI-реализация `Nativo.terrenoNormalY`: возвращает компоненту Y нормали ландшафта в (x, z) или 1, если данных нет. |
| `jfloat nativoTerrenoNormalZ(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | JNI-реализация `Nativo.terrenoNormalZ`: возвращает компоненту Z нормали ландшафта в (x, z) или 0, если данных нет. |
| `jboolean nativoTerrenoEsHueco(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | JNI-реализация `Nativo.terrenoEsHueco`: возвращает, попадает ли мировая позиция (x, z) в ячейку-выемку ландшафта. |
| `jint nativoTerrenoObtenerCapaDominante(JNIEnv *,jclass,jlong o,jfloat x,jfloat z)` | JNI-реализация `Nativo.terrenoObtenerCapaDominante`: возвращает индекс доминирующего текстурного слоя ландшафта в (x, z) или -1, если данных нет. |
| `jboolean nativoSpriteFijarTextura(JNIEnv * env,jclass,jlong o,jstring ruta)` | JNI-реализация `Nativo.spriteFijarTextura`: меняет текстуру `SpriteRenderer` на заданный путь; возвращает `false`, если путь нулевой или компонент отсутствует. |
| `jlongArray nativoObjetosPorEtiqueta(JNIEnv * env,jclass,jstring etiqueta)` | JNI-реализация `Nativo.objetosPorEtiqueta`: возвращает массив `long[]` с handle всех объектов с этим тегом (пустой, если их нет или тег нулевой). |
| `jlongArray nativoObjetosPorNombre(JNIEnv * env,jclass,jstring nombre)` | JNI-реализация `Nativo.objetosPorNombre`: возвращает массив `long[]` с handle всех объектов с этим именем (пустой, если их нет или имя нулевое). |
| `jfloat nativoDistanciaEntreObjetos(JNIEnv *,jclass,jlong a,jlong b)` | JNI-реализация `Nativo.distanciaEntreObjetos`: возвращает евклидово 3D-расстояние между глобальными позициями двух объектов. |
| `jstring nativoInterfazNativaListarWidgets(JNIEnv * env,jclass,jlong interfaz)` | JNI-реализация `Nativo.interfazNativaListarWidgets`: возвращает имена элементов `Canvas`, разделённые переводами строки (пустую строку, если их нет). |
| `jboolean nativoBotonMouseSostiene(JNIEnv *,jclass,jint boton)` | JNI-реализация `Nativo.botonMouseSostiene`: возвращает, удерживается ли кнопка мыши (0 — левая, 1 — правая, 2 — средняя). |
| `jboolean nativoBotonMousePresionado(JNIEnv *,jclass,jint boton)` | JNI-реализация `Nativo.botonMousePresionado`: возвращает, была ли кнопка мыши нажата в этом кадре. |
| `jboolean nativoBotonMouseSoltado(JNIEnv *,jclass,jint boton)` | JNI-реализация `Nativo.botonMouseSoltado`: возвращает, была ли кнопка мыши отпущена в этом кадре. |
| `void nativoFijarCursorBloqueado(JNIEnv *,jclass,jboolean bloqueado)` | JNI-реализация `Nativo.fijarCursorBloqueado`: блокирует или скрывает курсор для управления от первого лица либо освобождает его. |
| `jboolean nativoCursorBloqueado(JNIEnv *,jclass)` | JNI-реализация `Nativo.cursorBloqueado`: возвращает, заблокирован ли курсор. |
| `jboolean nativoFijarCamaraActiva(JNIEnv *,jclass,jlong objetoCamara)` | JNI-реализация `Nativo.fijarCamaraActiva`: делает активной камерой сцены заданный объект с `CameraComponent`; возвращает, удалось ли это. |
| `jboolean nativoAccionActiva(JNIEnv * env,jclass,jstring nombre)` | JNI-реализация `Nativo.accionActiva`: возвращает, активно ли именованное действие ввода; `false`, если имя нулевое. |
| `jboolean nativoAccionPresionada(JNIEnv * env,jclass,jstring nombre)` | JNI-реализация `Nativo.accionPresionada`: возвращает, активировалось ли именованное действие ввода в этом кадре. |
| `jboolean nativoAccionSoltada(JNIEnv * env,jclass,jstring nombre)` | JNI-реализация `Nativo.accionSoltada`: возвращает, было ли именованное действие ввода отпущено в этом кадре. |
| `jfloat nativoAccionValor(JNIEnv * env,jclass,jstring nombre)` | JNI-реализация `Nativo.accionValor`: возвращает аналоговое значение именованного действия ввода или 0, если имя нулевое. |
| `jfloatArray nativoAccionEje2D(JNIEnv * env,jclass,jstring nombre)` | JNI-реализация `Nativo.accionEje2D`: возвращает массив `float[2]` со значениями X и Y оси 2D именованного действия (0, 0, если имя нулевое). |
| `jboolean nativoAccionDefinir(JNIEnv * env,jclass,jstring nombre,jint tipo)` | JNI-реализация `Nativo.accionDefinir`: определяет именованное действие ввода с заданным типом (0 — цифровое, 1 — ось 1D, 2 — ось 2D); возвращает `false`, если имя нулевое или операция не удалась. |
| `jboolean nativoAccionAgregarBinding(JNIEnv * env,jclass,jstring nombre,jstring dispositivo,jstring codigo,jfloat escala,jint componente)` | JNI-реализация `Nativo.accionAgregarBinding`: добавляет к действию привязку с устройством, кодом, масштабом и компонентой; возвращает `false`, если имя или код нулевые либо операция не удалась. |
| `jboolean nativoAccionReemplazarBindings(JNIEnv * env,jclass,jstring nombre,jstring dispositivo,jstring codigo)` | JNI-реализация `Nativo.accionReemplazarBindings`: заменяет привязки действия одной привязкой с заданными устройством и кодом; возвращает `false`, если имя или код нулевые либо операция не удалась. |
| `jstring nativoAccionUltimaTeclaPresionada(JNIEnv * env,jclass)` | JNI-реализация `Nativo.accionUltimaTeclaPresionada`: возвращает имя последней нажатой в кадре клавиши или кнопки либо пустую строку. |
| `jstring nativoAccionListarJson(JNIEnv * env,jclass)` | JNI-реализация `Nativo.accionListarJson`: возвращает текущую карту действий ввода в JSON (`{}`, если её нет). |
| `jboolean nativoAccionGuardarPerfil(JNIEnv * env,jclass,jstring rutaOpcional)` | JNI-реализация `Nativo.accionGuardarPerfil`: сохраняет на диск пользовательские привязки игрока по заданному пути или, если он нулевой или пустой, по пути профиля по умолчанию; возвращает, удалось ли сохранить. |
| `jboolean nativoAccionRestablecer(JNIEnv *,jclass)` | JNI-реализация `Nativo.accionRestablecer`: восстанавливает привязки к значениям проекта по умолчанию; возвращает, удалось ли это. |
| `jlong nativoInterfazGraficaDeObjeto(JNIEnv * env,jclass,jstring nombreObjeto)` | JNI-реализация `Nativo.interfazGraficaDeObjeto`: возвращает handle компонента `InterfazGrafica` именованного объекта или 0. |
| `jboolean nativoInterfazCapaActiva(JNIEnv * env,jclass,jlong ig,jstring idCapa)` | JNI-реализация `Nativo.interfazCapaActiva`: возвращает, активен ли слой `idCapa` в `InterfazGrafica`; `false`, если id нулевой. |
| `jboolean nativoInterfazCapaEstablecerActiva(JNIEnv * env,jclass,jlong ig,jstring idCapa,jboolean activa)` | JNI-реализация `Nativo.interfazCapaEstablecerActiva`: активирует или деактивирует слой `idCapa` в `InterfazGrafica`; возвращает `false`, если id нулевой или слоя нет. |
| `jboolean nativoInterfazEstadoFijar(JNIEnv * env,jclass,jlong ig,jstring clave,jstring valorJson)` | JNI-реализация `Nativo.interfazEstadoFijar`: задаёт литерал JSON `valorJson` по ключу `clave` в состоянии `InterfazGrafica`; возвращает `false`, если какой-либо аргумент нулевой или операция не удалась. |
| `jstring nativoInterfazEstadoLeer(JNIEnv * env,jclass,jlong ig,jstring clave)` | JNI-реализация `Nativo.interfazEstadoLeer`: возвращает в виде текста JSON значение ключа в состоянии `InterfazGrafica` или пустую строку. |
| `jboolean nativoInterfazCapaBotonPulsado(JNIEnv * env,jclass,jlong ig,jstring idCapa,jstring idWidget)` | JNI-реализация `Nativo.interfazCapaBotonPulsado`: возвращает, была ли нажата кнопка `idWidget` слоя `idCapa` в этом кадре. |
| `jboolean nativoInterfazCapaBotonSostiene(JNIEnv * env,jclass,jlong ig,jstring idCapa,jstring idWidget)` | JNI-реализация `Nativo.interfazCapaBotonSostiene`: возвращает, удерживается ли кнопка `idWidget` слоя `idCapa`. |
| `jboolean nativoInterfazCapaBotonSobre(JNIEnv * env,jclass,jlong ig,jstring idCapa,jstring idWidget)` | JNI-реализация `Nativo.interfazCapaBotonSobre`: возвращает, находится ли указатель над кнопкой `idWidget` слоя `idCapa`. |
| `jboolean nativoCargarEscena(JNIEnv * env,jclass,jstring nombre)` | JNI-реализация `Nativo.cargarEscena`: запрашивает переход на сцену с этим именем или id по окончании кадра; возвращает `false`, если значение нулевое или сцены нет. |
| `jstring nativoEscenaActual(JNIEnv * env,jclass)` | JNI-реализация `Nativo.escenaActual`: возвращает имя открытой сцены или пустую строку. |
| `jint nativoCantidadEscenas(JNIEnv *,jclass)` | JNI-реализация `Nativo.cantidadEscenas`: возвращает количество сцен проекта. |
| `jstring nativoNombreEscena(JNIEnv * env,jclass,jint indice)` | JNI-реализация `Nativo.nombreEscena`: возвращает имя сцены в заданной позиции или пустую строку, если позиция вне диапазона. |
| `jfloat nativoLuzAmbiente(JNIEnv *,jclass,jint canal)` | JNI-реализация `Nativo.luzAmbiente`: возвращает канал (0 — R, 1 — G, 2 — B) цвета фонового освещения. |
| `void nativoFijarLuzAmbiente(JNIEnv *,jclass,jfloat r,jfloat g,jfloat b)` | JNI-реализация `Nativo.fijarLuzAmbiente`: назначает цвет фонового освещения сцены. |
| `jboolean nativoNieblaActiva(JNIEnv *,jclass)` | JNI-реализация `Nativo.nieblaActiva`: возвращает, включён ли туман. |
| `void nativoFijarNieblaActiva(JNIEnv *,jclass,jboolean activa)` | JNI-реализация `Nativo.fijarNieblaActiva`: включает или выключает туман. |
| `jfloat nativoColorNiebla(JNIEnv *,jclass,jint canal)` | JNI-реализация `Nativo.colorNiebla`: возвращает канал (0 — R, 1 — G, 2 — B) цвета тумана. |
| `void nativoFijarColorNiebla(JNIEnv *,jclass,jfloat r,jfloat g,jfloat b)` | JNI-реализация `Nativo.fijarColorNiebla`: назначает цвет тумана. |
| `jfloat nativoNieblaInicio(JNIEnv *,jclass)` | JNI-реализация `Nativo.nieblaInicio`: возвращает расстояние от камеры, на котором начинается туман. |
| `jfloat nativoNieblaFin(JNIEnv *,jclass)` | JNI-реализация `Nativo.nieblaFin`: возвращает расстояние от камеры, на котором туман полностью покрывает сцену. |
| `void nativoFijarDistanciaNiebla(JNIEnv *,jclass,jfloat inicio,jfloat fin)` | JNI-реализация `Nativo.fijarDistanciaNiebla`: назначает начальное и конечное расстояния тумана. |
| `jint nativoTareaEnSegundoPlano(JNIEnv *,jclass,jobject trabajo,jobject alTerminar)` | JNI-реализация `Nativo.tareaEnSegundoPlano`: ставит `Runnable` `trabajo` в очередь фонового потока и, если он задан, `alTerminar` — в главный поток по завершении; ссылки Java удерживаются до завершения задачи. Возвращает id задачи или 0, если `trabajo` нулевой. |
| `jint nativoTareaEnHiloPrincipal(JNIEnv *,jclass,jobject funcion)` | JNI-реализация `Nativo.tareaEnHiloPrincipal`: ставит `Runnable` в очередь на выполнение в главном потоке; возвращает id задачи или 0, если он нулевой. |
| `jint nativoTareaDespues(JNIEnv *,jclass,jfloat segundos,jobject funcion)` | JNI-реализация `Nativo.tareaDespues`: планирует выполнение `Runnable` в главном потоке через `segundos`; возвращает id задачи или 0, если он нулевой. |
| `jboolean nativoTareaCancelar(JNIEnv *,jclass,jint id)` | JNI-реализация `Nativo.tareaCancelar`: отменяет задачу с этим id; возвращает, существовала ли она. |
| `jboolean nativoTareaCancelada(JNIEnv *,jclass)` | JNI-реализация `Nativo.tareaCancelada`: возвращает, была ли отменена задача, выполняющаяся в текущем потоке. |
| `jboolean nativoEsHiloPrincipal(JNIEnv *,jclass)` | JNI-реализация `Nativo.esHiloPrincipal`: возвращает, является ли текущий поток главным (или `true`, если главный поток ещё не зарегистрирован). |
| `jboolean nativoRedIniciarServidor(JNIEnv *,jclass,jint puerto,jint maxJugadores,jstring clave,jint idJuego,jstring ipEscucha,jboolean jugadorLocal)` | JNI-реализация `Nativo.redIniciarServidor`: запускает сетевой сервер с портом, максимальным числом игроков, ключом, id игры, IP прослушивания и необязательным локальным игроком; возвращает `false`, если сервисов нет или запуск не удался. |
| `jboolean nativoRedConectar(JNIEnv *,jclass,jstring direccion,jint puerto,jstring clave,jstring datosEntrada,jint idJuego)` | JNI-реализация `Nativo.redConectar`: начинает подключение к серверу с адресом, портом, ключом, данными входа и id игры; результат приходит через уведомления. Возвращает `false`, если адрес нулевой или подключение не удалось начать. |
| `void nativoRedDesconectar(JNIEnv *,jclass)` | JNI-реализация `Nativo.redDesconectar`: закрывает сетевое соединение или сервер. |
| `jboolean nativoRedExpulsar(JNIEnv *,jclass,jint jugador)` | JNI-реализация `Nativo.redExpulsar`: исключает указанного игрока (только на сервере); возвращает, удалось ли это. |
| `jint nativoRedEstado(JNIEnv *,jclass)` | JNI-реализация `Nativo.redEstado`: возвращает сетевое состояние: 0 — отключено, 1 — сервер, 2 — подключение, 3 — подключено. |
| `jint nativoRedMiId(JNIEnv *,jclass)` | JNI-реализация `Nativo.redMiId`: возвращает собственный id игрока (0 — сервер, от 1 до 16 — клиент) или -1, если соединения нет. |
| `jintArray nativoRedJugadores(JNIEnv *,jclass)` | JNI-реализация `Nativo.redJugadores`: возвращает массив `int[]` с id подключённых игроков. |
| `jfloat nativoRedPing(JNIEnv *,jclass,jint jugador)` | JNI-реализация `Nativo.redPing`: возвращает время приёма-передачи с игроком в миллисекундах или -1, если оно неизвестно. |
| `jfloat nativoRedPerdida(JNIEnv *,jclass,jint jugador)` | JNI-реализация `Nativo.redPerdida`: возвращает долю потерянных пакетов с игроком (от 0 до 1). |
| `jint nativoRedUltimoMotivo(JNIEnv *,jclass)` | JNI-реализация `Nativo.redUltimoMotivo`: возвращает код причины последнего отключения или сбоя (0 — нет). |
| `jboolean nativoRedEnviar(JNIEnv *,jclass,jint destino,jstring tipo,jbyteArray datos,jint canal)` | JNI-реализация `Nativo.redEnviar`: отправляет адресату сообщение заданного типа с байтами `datos` по указанному каналу (0 — ненадёжный, 1 — надёжный, 2 — упорядоченный); возвращает `false`, если тип нулевой или отправка не удалась. |
| `jint nativoRedSuscribir(JNIEnv *,jclass,jint aviso,jstring tipo,jobject oyente)` | JNI-реализация `Nativo.redSuscribir`: регистрирует Java-слушателя для заданного сетевого уведомления и типа сообщения, удерживая его глобальной ссылкой до отмены подписки; возвращает id подписки или 0 при ошибке. |
| `jboolean nativoRedDesuscribir(JNIEnv *,jclass,jint id)` | JNI-реализация `Nativo.redDesuscribir`: отменяет сетевую подписку с этим id; возвращает, существовала ли она. |
| `jboolean nativoCargarEscenaIndice(JNIEnv *,jclass,jint indice)` | JNI-реализация `Nativo.cargarEscenaIndice`: запрашивает переход на сцену в заданной позиции списка проекта; возвращает `false`, если её нет или в кадре уже был запрос. |
| `jboolean nativoRecargarEscena(JNIEnv *,jclass)` | JNI-реализация `Nativo.recargarEscena`: заново загружает открытую сцену с начала; возвращает, удалось ли отправить запрос. |
| `jstring nativoEscenaActualId(JNIEnv *,jclass)` | JNI-реализация `Nativo.escenaActualId`: возвращает id открытой сцены или пустую строку. |
| `jint nativoEscenaActualIndice(JNIEnv *,jclass)` | JNI-реализация `Nativo.escenaActualIndice`: возвращает позицию открытой сцены в списке проекта или -1. |
| `jboolean nativoExisteEscena(JNIEnv *,jclass,jstring nombreOId)` | JNI-реализация `Nativo.existeEscena`: возвращает, существует ли сцена с этим именем или id. |
| `jint nativoEscenaSuscribir(JNIEnv *,jclass,jint aviso,jobject oyente)` | JNI-реализация `Nativo.escenaSuscribir`: регистрирует Java-слушателя для заданного уведомления о смене сцены, удерживая его глобальной ссылкой; возвращает id подписки или 0 при ошибке. |
| `jboolean nativoEscenaDesuscribir(JNIEnv *,jclass,jint id)` | JNI-реализация `Nativo.escenaDesuscribir`: отменяет подписку на сцену с этим id; возвращает, существовала ли она. |
| `jboolean nativoRedCambiarEscenaParaTodos(JNIEnv *,jclass,jstring nombre)` | JNI-реализация `Nativo.redCambiarEscenaParaTodos`: со стороны сервера меняет сцену у всех игроков; возвращает `false`, если это не сервер, сцены нет или смена уже выполняется. |
| `jboolean nativoPartidaFijarNumero(JNIEnv *,jclass,jstring clave,jdouble valor)` | JNI-реализация `Nativo.partidaFijarNumero`: сохраняет число в данных игры под ключом; возвращает `false`, если ключ нулевой или сохранение не удалось. |
| `jboolean nativoPartidaFijarTexto(JNIEnv *,jclass,jstring clave,jstring valor)` | JNI-реализация `Nativo.partidaFijarTexto`: сохраняет текст в данных игры под ключом; возвращает `false`, если какой-либо аргумент нулевой или сохранение не удалось. |
| `jboolean nativoPartidaFijarLogico(JNIEnv *,jclass,jstring clave,jboolean valor)` | JNI-реализация `Nativo.partidaFijarLogico`: сохраняет логическое значение в данных игры под ключом; возвращает `false`, если ключ нулевой или сохранение не удалось. |
| `jboolean nativoPartidaFijarJson(JNIEnv *,jclass,jstring clave,jstring json)` | JNI-реализация `Nativo.partidaFijarJson`: сохраняет значение JSON (список или объект) в данных игры под ключом; возвращает `false`, если какой-либо аргумент нулевой или JSON недопустим. |
| `jint nativoPartidaTipo(JNIEnv *,jclass,jstring clave)` | JNI-реализация `Nativo.partidaTipo`: возвращает тип данных игры: 0 — не существует, 1 — число, 2 — текст, 3 — логическое, 4 — JSON. |
| `jdouble nativoPartidaNumero(JNIEnv *,jclass,jstring clave,jdouble porDefecto)` | JNI-реализация `Nativo.partidaNumero`: возвращает число, сохранённое под ключом, или `porDefecto`, если его нет или оно другого типа. |
| `jstring nativoPartidaTexto(JNIEnv *,jclass,jstring clave)` | JNI-реализация `Nativo.partidaTexto`: возвращает текст, сохранённый под ключом, или `null`, если его нет или он другого типа. |
| `jboolean nativoPartidaLogico(JNIEnv *,jclass,jstring clave,jboolean porDefecto)` | JNI-реализация `Nativo.partidaLogico`: возвращает логическое значение, сохранённое под ключом, или `porDefecto`, если его нет или оно другого типа. |
| `jstring nativoPartidaJson(JNIEnv *,jclass,jstring clave)` | JNI-реализация `Nativo.partidaJson`: возвращает в виде текста JSON, сохранённый под ключом, или `null`, если его нет или он другого типа. |
| `jboolean nativoPartidaBorrar(JNIEnv *,jclass,jstring clave)` | JNI-реализация `Nativo.partidaBorrar`: удаляет ключ из данных игры; возвращает, существовал ли он. |
| `void nativoPartidaLimpiar(JNIEnv *,jclass)` | JNI-реализация `Nativo.partidaLimpiar`: удаляет все данные игры. |
| `jint nativoPartidaCantidad(JNIEnv *,jclass)` | JNI-реализация `Nativo.partidaCantidad`: возвращает количество ключей в данных игры. |
| `jstring nativoPartidaClave(JNIEnv *,jclass,jint indice)` | JNI-реализация `Nativo.partidaClave`: возвращает ключ в заданной позиции в алфавитном порядке или `null`, если позиция вне диапазона. |
| `jboolean nativoPartidaGuardar(JNIEnv *,jclass,jstring ruta)` | JNI-реализация `Nativo.partidaGuardar`: записывает все данные игры в файл JSON относительно рабочей папки игры; возвращает, удалось ли сохранить. |
| `jboolean nativoPartidaCargar(JNIEnv *,jclass,jstring ruta)` | JNI-реализация `Nativo.partidaCargar`: заменяет данные игры данными из указанного файла JSON; при ошибке ничего не меняет и возвращает `false`. |
| `jboolean nativoLlevarObjetoAEscena(JNIEnv *,jclass,jlong objeto)` | JNI-реализация `Nativo.llevarObjetoAEscena`: помечает объект и его потомков для переноса в целевую сцену при следующей смене сцены; возвращает `false`, если handle равен 0 или таблица сервисов не предоставляет функцию. |
| `jboolean nativoMantenerObjetoEntreEscenas(JNIEnv *,jclass,jlong objeto,jboolean mantener)` | JNI-реализация `Nativo.mantenerObjetoEntreEscenas`: помечает объект как сохраняемый при сменах сцены или снимает пометку; возвращает `false`, если handle равен 0 или таблица сервисов не предоставляет функцию. |
| `jboolean nativoEsObjetoPersistente(JNIEnv *,jclass,jlong objeto)` | JNI-реализация `Nativo.esObjetoPersistente`: возвращает, помечен ли объект как сохраняемый между сценами. |
| `jlong nativoEventoSuscribir(JNIEnv * env,jclass,jstring nombreEvento,jlong filtroObjeto,jstring etiquetaA,jstring etiquetaB,jstring claveUnica,jobject oyente)` | JNI-реализация `Nativo.eventoSuscribir`: регистрирует Java-слушателя для именованного события с необязательными фильтрами по объекту, двум тегам и уникальному ключу, удерживая его глобальной ссылкой; возвращает id подписки или 0, если имя или слушатель нулевые либо регистрация не удалась. |
| `jboolean nativoEventoDesuscribir(JNIEnv *,jclass,jlong id)` | JNI-реализация `Nativo.eventoDesuscribir`: отменяет подписку на событие с этим id; возвращает, существовала ли она. |
| `jboolean nativoEventoPublicar(JNIEnv * env,jclass,jstring nombre,jstring datos,jlong emisor)` | JNI-реализация `Nativo.eventoPublicar`: публикует именованное событие с его текстом данных и объектом-отправителем; возвращает `false`, если имя нулевое или публикация не удалась. |
| `jboolean nativoEventoEsDelMotor(JNIEnv * env,jclass,jstring nombre)` | JNI-реализация `Nativo.eventoEsDelMotor`: возвращает, соответствует ли имя собственному событию движка. |
| `jint nativoEventoCantidadSuscriptores(JNIEnv * env,jclass,jstring nombre)` | JNI-реализация `Nativo.eventoCantidadSuscriptores`: возвращает количество подписчиков именованного события. |
| `jboolean nativoObjetoValido(JNIEnv *,jclass,jlong objeto)` | JNI-реализация `Nativo.objetoValido`: возвращает, соответствует ли handle живому объекту в текущей сцене. |
| `jboolean nativoReproducirMusicaBucle(JNIEnv * env,jclass,jstring ruta,jfloat volumen,jfloat fundido,jboolean bucle)` | JNI-реализация `Nativo.reproducirMusicaBucle`: воспроизводит трек с громкостью, переходом и циклом; возвращает `false`, если какой-либо обязательный аргумент нулевой или таблица сервисов не предоставляет функцию. |
| `jstring nativoMusicaActual(JNIEnv * env,jclass)` | JNI-реализация `Nativo.musicaActual`: возвращает путь к текущему музыкальному треку или пустую строку. |
| `jboolean nativoMusicaSonando(JNIEnv *,jclass)` | JNI-реализация `Nativo.musicaSonando`: возвращает, звучит ли музыка. |
| `jboolean nativoFijarEfectoPantalla(JNIEnv *,jclass,jstring,jfloat,jfloat)` | JNI-реализация `Nativo.fijarEfectoPantalla`: включает, плавно меняет или выключает экранный эффект (путь к fragment проекта) до заданной интенсивности за `segundos`; возвращает `false`, если какой-либо обязательный аргумент нулевой или таблица сервисов не предоставляет функцию. |
| `jfloat nativoEfectoPantalla(JNIEnv *,jclass,jstring)` | JNI-реализация `Nativo.efectoPantalla`: возвращает текущую интенсивность экранного эффекта (0, если он выключен или недоступен). |
| `jfloat nativoRaycastCapas(JNIEnv *,jclass,jfloat,jfloat,jfloat,jfloat,jfloat,jfloat,jfloat,jint)` | JNI-реализация `Nativo.raycastCapas`: выпускает луч из начала в заданном направлении и на заданную дальность против тел слоёв `mascara`; возвращает расстояние до попадания или -1, если луч ничего не задел или функция недоступна. |
| `jint nativoMascaraDeCapa(JNIEnv *,jclass,jstring)` | JNI-реализация `Nativo.mascaraDeCapa`: возвращает бит маски именованного физического слоя или 0, если его нет. |
| `jboolean nativoCuerpoDormido(JNIEnv *,jclass,jlong)` | JNI-реализация `Nativo.cuerpoDormido`: возвращает, спит ли твёрдое тело объекта. |
| `jboolean nativoDespertarCuerpo(JNIEnv *,jclass,jlong)` | JNI-реализация `Nativo.despertarCuerpo`: пробуждает твёрдое тело объекта; возвращает `false`, если какой-либо обязательный аргумент нулевой или таблица сервисов не предоставляет функцию. |
| `jstring nativoCalidadPerfil(JNIEnv *,jclass)` | JNI-реализация `Nativo.calidadPerfil`: возвращает текущий профиль качества (`bajo`, `medio`, `alto` или `personalizado`). |
| `jboolean nativoCalidadFijarPerfil(JNIEnv *,jclass,jstring)` | JNI-реализация `Nativo.calidadFijarPerfil`: применяет профиль качества во время игры, не сохраняя его в проекте; возвращает `false`, если какой-либо обязательный аргумент нулевой или таблица сервисов не предоставляет функцию. |
| `jboolean nativoFijarParametroEfectoPantalla(JNIEnv *,jclass,jstring,jint,jfloat)` | JNI-реализация `Nativo.fijarParametroEfectoPantalla`: назначает один из четырёх параметров (индекс от 0 до 3) экранного эффекта; возвращает `false`, если какой-либо обязательный аргумент нулевой или таблица сервисов не предоставляет функцию. |
| `void nativoQuitarEfectosPantalla(JNIEnv *,jclass)` | JNI-реализация `Nativo.quitarEfectosPantalla`: выключает все экранные эффекты. |
| `jlong nativoObjetoActivoPorNombre(JNIEnv * env,jclass,jstring nombre)` | JNI-реализация `Nativo.objetoActivoPorNombre`: возвращает handle первого активного объекта с этим именем или 0. |
| `jboolean nativoMantenerObjetoUnicoEntreEscenas(JNIEnv * env,jclass,jlong objeto,jstring clave)` | JNI-реализация `Nativo.mantenerObjetoUnicoEntreEscenas`: сохраняет объект между сценами как уникальный экземпляр, идентифицируемый `clave`; возвращает `false`, если какой-либо обязательный аргумент нулевой или таблица сервисов не предоставляет функцию. |
| `jstring nativoDirectorioGuardado(JNIEnv * env,jclass)` | JNI-реализация `Nativo.directorioGuardado`: возвращает папку сохранений пользователя или пустую строку. |
| `jboolean nativoPartidaGuardarEnUsuario(JNIEnv * env,jclass,jstring nombreArchivoRelativo)` | JNI-реализация `Nativo.partidaGuardarEnUsuario`: сохраняет данные игры в файл относительно папки сохранений пользователя; возвращает `false`, если какой-либо обязательный аргумент нулевой или таблица сервисов не предоставляет функцию. |
| `jboolean nativoPartidaCargarDeUsuario(JNIEnv * env,jclass,jstring nombreArchivoRelativo)` | JNI-реализация `Nativo.partidaCargarDeUsuario`: загружает данные игры из файла в папке сохранений пользователя; возвращает `false`, если какой-либо обязательный аргумент нулевой или таблица сервисов не предоставляет функцию. |
| `jint nativoPartidaGuardarEnUsuarioAsincrono(JNIEnv * env,jclass,jstring nombreArchivoRelativo,jobject alTerminar)` | JNI-реализация `Nativo.partidaGuardarEnUsuarioAsincrono`: сохраняет данные игры в папку пользователя в фоне и, если он задан, вызывает Java-слушателя по завершении; возвращает id операции или 0, если запустить её не удалось. |
| `jboolean nativoInterfazNativaAlgunBotonSostenido(JNIEnv *,jclass,jlong interfaz)` | JNI-реализация `Nativo.interfazNativaAlgunBotonSostenido`: возвращает, удерживается ли какая-либо кнопка `Canvas`. |
| `jboolean nativoInterfazCapaAlgunBotonSostenido(JNIEnv * env,jclass,jlong ig,jstring idCapa)` | JNI-реализация `Nativo.interfazCapaAlgunBotonSostenido`: возвращает, удерживается ли какая-либо кнопка слоя `idCapa` в `InterfazGrafica`. |
| `jboolean nativoMantenerObjetoUnicoEntreEscenasOpciones(JNIEnv * env,jclass,jlong objeto,jstring clave,jboolean reemplazarCopiasPorNombre)` | JNI-реализация `Nativo.mantenerObjetoUnicoEntreEscenasOpciones`: то же, что `mantenerObjetoUnicoEntreEscenas`, с возможностью заменить копии с тем же именем; если таблица сервисов не поддерживает этот параметр, работает только с `false`. |
| `jboolean nativoPartidaGuardarEnUsuarioPorPrefijo(JNIEnv * env,jclass,jstring nombreArchivoRelativo,jstring prefijo)` | JNI-реализация `Nativo.partidaGuardarEnUsuarioPorPrefijo`: сохраняет в папку пользователя только данные игры, ключи которых начинаются с `prefijo`; возвращает `false`, если какой-либо обязательный аргумент нулевой или таблица сервисов не предоставляет функцию. |
| `jint nativoPartidaGuardarEnUsuarioPorPrefijoAsincrono(JNIEnv * env,jclass,jstring nombreArchivoRelativo,jstring prefijo,jobject alTerminar)` | JNI-реализация `Nativo.partidaGuardarEnUsuarioPorPrefijoAsincrono`: как `partidaGuardarEnUsuarioPorPrefijo`, но в фоне и с необязательным Java-слушателем по завершении; возвращает id операции или 0, если запустить её не удалось. |
| `jboolean nativoPartidaCargarDeUsuarioOpciones(JNIEnv * env,jclass,jstring nombreArchivoRelativo,jboolean mezclar)` | JNI-реализация `Nativo.partidaCargarDeUsuarioOpciones`: загружает данные игры из папки пользователя, заменяя их или, при `mezclar`, объединяя с текущими; возвращает `false`, если какой-либо обязательный аргумент нулевой или таблица сервисов не предоставляет функцию. |
| `jlong nativoPartidaSuscribirCambio(JNIEnv * env,jclass,jstring claveOPrefijo,jboolean esPrefijo,jobject oyente)` | JNI-реализация `Nativo.partidaSuscribirCambio`: регистрирует Java-слушателя, вызываемого при изменении заданного ключа или любого ключа с этим префиксом; возвращает id подписки или 0 при ошибке. |
| `jboolean nativoPartidaDesuscribirCambio(JNIEnv *,jclass,jlong id)` | JNI-реализация `Nativo.partidaDesuscribirCambio`: отменяет подписку на изменения данных игры; возвращает `false`, если id не положителен или подписки не было. |
| `bool registrarNativos(const std::string & clasesDir,std::string & error)` | Регистрирует через `RegisterNatives` все нативные функции Java-класса `Nativo`. Возвращает `false` с сообщением в `error`, если класс отсутствует в classpath или регистрация не удалась. |
| `bool asegurarSdkJavaCompilado(std::string & clasesDirOut,std::string & sdkDirOut,std::string & error)` | Записывает исходники встроенного Java SDK в кэш текущей версии среды выполнения (очищая классы, если версия изменилась) и компилирует их с помощью `javac`, если какого-либо класса не хватает. Возвращает папки классов и исходников; возвращает `false` с сообщением в `error`, если `javac` нет или компиляция не удалась. |
| `bool cargarClaseJvmEnComportamiento(const std::string & clasesDir,const std::string & nombreClase,const std::string & fuente,const std::string & mtimeFuente,const char * lenguaje,bool incluirPrivadosKotlin,ComportamientoCargado & salida,std::string & error)` | Запускает JVM при необходимости, регистрирует нативные методы, загружает класс собственным загрузчиком (кэшируемым по папке, классу и дате исходника), разрешает его callback-и, создаёт экземпляр и отражает его сериализуемые поля в `salida`. Возвращает `false` с сообщением в `error`, если какой-либо шаг не удался или отсутствуют обязательные методы. |

### [`Behaviour/Backends/BackendJavaNativosEscenas.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaNativosEscenas.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `const MotorScript::ScriptServices * srv()` | Возвращает таблицу сервисов скриптов, если она предоставляет как минимум версию 22, или `nullptr`. |
| `JNIEnv * envPrincipal()` | Возвращает `JNIEnv` текущего потока, если он уже присоединён к JVM, или `nullptr`. |
| `std::u16string aUtf16(const char * s)` | Преобразует строку UTF-8 в UTF-16, заменяя недопустимые последовательности на U+FFFD. |
| `jstring nuevaCadena(JNIEnv * env,const char * s)` | Создаёт строку Java из текста UTF-8, преобразованного в UTF-16, поддерживая символы вне базовой плоскости. |
| `std::string leerTexto(JNIEnv * env,jstring s)` | Возвращает содержимое строки Java в UTF-8, объединяя суррогатные пары и заменяя одиночные суррогаты на U+FFFD; возвращает пустую строку, если `env` или `s` нулевые. |
| `jstring textoONulo(JNIEnv * env,const char * s)` | Возвращает Java-строку с `s` или `null`, если `s` нулевой. |
| `void llamarOyenteEscena(void * datos,const MotorScript::AvisoEscenaScript * a)` | Вызывает `aviso(String, String)` Java-слушателя со сценой и другой сценой из уведомления; если слушатель выбрасывает исключение, описывает его в `std::cerr` и очищает. |
| `void soltarOyenteEscena(void * datos)` | Освобождает глобальную ссылку JNI на слушателя сцены. |
| `jboolean jb(bool v)` | Преобразует `bool` в `JNI_TRUE` или `JNI_FALSE`. |
| `void llamarAlGuardarJava(void * datos,bool ok)` | Вызывает `listo(boolean)` Java-callback с результатом сохранения; если он выбрасывает исключение, описывает его в `std::cerr` и очищает. |
| `void soltarAlGuardarJava(void * datos)` | Освобождает глобальную ссылку JNI на Java-callback сохранения или изменения данных. |
| `void llamarAlCambiarDatoJava(void * datos,const char * clave)` | Вызывает `cambio(String)` Java-слушателя с изменившимся ключом данных игры; если он выбрасывает исключение, описывает его в `std::cerr` и очищает. |

### [`Behaviour/Backends/BackendJavaNativosEventos.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaNativosEventos.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `const MotorScript::ScriptServices * srv()` | Возвращает таблицу `ScriptServices` движка, если она существует и её версия 24 или выше; иначе `nullptr`. |
| `JNIEnv * envPrincipal()` | Возвращает `JNIEnv` текущего потока, если JVM создана и поток к ней присоединён; иначе возвращает `nullptr`. |
| `std::u16string aUtf16(const char * s)` | Преобразует завершающуюся нулём строку UTF-8 в UTF-16 с суррогатными парами для кодовых точек вне базовой плоскости; недопустимые последовательности заменяются на U+FFFD. При `nullptr` возвращает пустую строку. |
| `jstring nuevaCadena(JNIEnv * env,const char * s)` | Создаёт Java-строку `jstring` из строки UTF-8, предварительно преобразуя её в UTF-16 с помощью `aUtf16`. |
| `std::string leerTexto(JNIEnv * env,jstring s)` | Преобразует Java-строку `jstring` (UTF-16) в `std::string` в UTF-8, объединяя суррогатные пары и заменяя одиночные суррогаты на U+FFFD. Возвращает пустую строку, если `env` или `s` нулевые. |
| `jlong aHandle(const void * ptr)` | Преобразует указатель движка в handle `long`, который получает Java. |
| `void llamarOyenteEvento(void * datos,const MotorScript::EventoScriptC * ev)` | Вызывает `aviso` Java-слушателя со всеми данными события: имя, источник, данные, отправитель и, для столкновений, объекты, коллайдеры, ID, имена, теги, точка, нормаль, импульс и признак сенсора. Использует локальный кадр JNI и описывает и очищает любое исключение. |
| `void soltarOyenteEvento(void * datos)` | Освобождает глобальную ссылку JNI на слушателя событий. |
| `jboolean jb(bool v)` | Преобразует `bool` C++ в `jboolean` (`JNI_TRUE` или `JNI_FALSE`). |

### [`Behaviour/Backends/BackendJavaNativosRed.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaNativosRed.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `const MotorScript::ScriptServices * srv()` | Возвращает таблицу `ScriptServices` движка, если она существует и её версия 21 или выше; иначе `nullptr`. |
| `JNIEnv * envPrincipal()` | Возвращает `JNIEnv` текущего потока, если JVM создана и поток к ней присоединён; иначе возвращает `nullptr`. |
| `std::string cadena(JNIEnv * env,jstring s)` | Возвращает UTF-8-содержимое Java-строки или пустую строку, если она null. |
| `void llamarOyente(void * datos,MotorScript::AvisoRedScript * a)` | Вызывает `aviso(int, int, byte[], String)` Java-слушателя с игроком, причиной, байтами сообщения (только в уведомлениях о сообщениях) и текстом; в уведомлении о запросе на вход сохраняет в уведомлении, принимает ли его слушатель. Описывает и очищает любое исключение. |
| `void soltarOyente(void * datos)` | Освобождает глобальную ссылку JNI на сетевого слушателя. |

### [`Behaviour/Backends/BackendJavaNativosTareas.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendJavaNativosTareas.cpp)

#### `struct (анонимное)::RunnablesTarea`

Пара глобальных ссылок JNI на `Runnable` задачи: основная работа и работа, выполняемая по завершении.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `JNIEnv * envDeEsteHilo()` | Возвращает `JNIEnv` текущего потока, присоединяя его к JVM как поток-демон, если он ещё не присоединён; возвращает `nullptr`, если JVM нет или операция не удалась. |
| `void correr(jobject runnable)` | Вызывает `run()` у `Runnable` Java в текущем потоке; если выбрасывается исключение, описывает его в `std::cerr` и очищает. |
| `std::shared_ptr<RunnablesTarea> guardar(JNIEnv * env,jobject a,jobject b)` | Создаёт общий `RunnablesTarea` с глобальными ссылками на ненулевые `Runnable`. |
| `TareasScript::Funcion liberador(std::shared_ptr<RunnablesTarea> r)` | Возвращает функцию, освобождающую глобальные ссылки `RunnablesTarea` из потока, в котором она выполняется. |

### [`Behaviour/Backends/BackendKotlin.h`](../../FunshiEngineGL/src/Behaviour/Backends/BackendKotlin.h)

#### `class BackendKotlin`

Бэкенд скриптов Kotlin: компилирует `.kt` с помощью `kotlinc` со встроенными Java SDK и Kotlin SDK и делегирует внутреннему `BackendJava` загрузку в JVM, callback-и и рефлексию полей (включая приватные поля Kotlin).

| Функция | Описание |
|---|---|
| `const char * lenguaje() const override` | Возвращает `kotlin`. |
| `bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error) override` | Использует предкомпилированный класс из манифеста, если он есть; иначе обеспечивает наличие скомпилированных SDK, перекомпилирует исходник с помощью `kotlinc`, когда скомпилированный класс отсутствует или его дата старше даты исходника, и загружает класс в JVM. Возвращает `false` с сообщением в `error`, если отсутствует исходник или `kotlinc`, если компиляция не удалась или если загрузка не удалась. |
| `void descargar(ComportamientoCargado & comportamiento) override` | Делегирует `BackendJava::descargar` без объекта-владельца. |
| `void descargar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Делегирует `BackendJava::descargar`, который вызывает `detener`, если есть владелец, и освобождает экземпляр. |
| `void llamarInicio(ComportamientoCargado & comportamiento,GameObject * owner) override` | Делегирует `BackendJava::llamarInicio`. |
| `void llamarActivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Делегирует `BackendJava::llamarActivar`. |
| `void llamarDesactivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Делегирует `BackendJava::llamarDesactivar`. |
| `void llamarActualizar(ComportamientoCargado & comportamiento,GameObject * owner,float deltaTime) override` | Делегирует `BackendJava::llamarActualizar`. |
| `void llamarDetener(ComportamientoCargado & comportamiento,GameObject * owner) override` | Делегирует `BackendJava::llamarDetener`. |
| `void llamarContacto(ComportamientoCargado & comportamiento,GameObject * owner,Collider * propio,Collider * otro,TipoContacto tipo) override` | Делегирует `BackendJava::llamarContacto`. |
| `void inyectar(ComportamientoCargado & comportamiento,const std::vector<ReflejoScripts::ValorCampo> & valores) override` | Делегирует `BackendJava::inyectar`. |
| `std::vector<ReflejoScripts::ValorCampo> extraer(ComportamientoCargado & comportamiento) override` | Делегирует `BackendJava::extraer`. |
| `static std::string kotlincRuta()` | Возвращает путь к `kotlinc`, обнаруженный `ResolucionKotlin` исходя из каталога исполняемого файла. |
| `static std::string kotlinStdlibRuta()` | Возвращает путь к `kotlin-stdlib.jar`, обнаруженный `ResolucionKotlin`. |
| `static bool disponible()` | Возвращает, соответствует ли обнаруженный путь к `kotlinc` исполняемому компилятору. |
| `static bool asegurarSdkKotlinCompilado(std::string & clasesDirOut,std::string & error)` | Обеспечивает наличие скомпилированного Java SDK, записывает `FunshiSdk.kt` в папку SDK и компилирует его с помощью `kotlinc`, если его классов нет или они устарели. Возвращает папку классов в `clasesDirOut` или `false` с сообщением в `error`. |

### [`Behaviour/Backends/BackendKotlin.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendKotlin.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::string leerTextoArchivo(const std::string & ruta)` | Возвращает всё содержимое файла или пустую строку, если его не удаётся открыть. |
| `void escribirArchivoSiCambia(const std::string & ruta,const std::string & contenido)` | Записывает `contenido` в `ruta`, создавая необходимые папки, только если файл не существует или его содержимое отличается. |
| `std::string mtimeArchivo(const std::string & ruta)` | Возвращает в виде текста дату последнего изменения файла или пустую строку, если её не удаётся прочитать. |

### [`Behaviour/Backends/BackendRust.h`](../../FunshiEngineGL/src/Behaviour/Backends/BackendRust.h)

#### `class BackendRust`

Бэкенд скриптов Rust: компилирует `.rs` с помощью `rustc` в динамическую библиотеку `cdylib`, скомпонованную со встроенным SDK `funshi_sdk`, загружает её и использует экспортированные функции `funshi_rs_*` для создания экземпляра, вызова его callback-ов и чтения и внедрения сериализуемых полей через JSON.

| Функция | Описание |
|---|---|
| `const char * lenguaje() const override` | Возвращает `rust`. |
| `bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error) override` | Использует предкомпилированную библиотеку из манифеста или компилирует SDK и скрипт с помощью `rustc` в кэш по версии runtime, загружает её, проверяет обязательные символы и версию ABI, создаёт экземпляр с таблицами API и сервисов и отражает его поля из JSON. Возвращает `false` с сообщением в `error`, если какой-либо шаг не удался. |
| `void descargar(ComportamientoCargado & comportamiento) override` | Выгружает поведение без объекта-владельца, то есть без вызова `detener`. |
| `void descargar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Если есть владелец, вызывает `funshi_rs_detener`, уничтожает экземпляр с помощью `funshi_rs_destruir`, закрывает библиотеку и сбрасывает `comportamiento`. |
| `void llamarInicio(ComportamientoCargado & comportamiento,GameObject * owner) override` | Вызывает `funshi_rs_iniciar` экземпляра, если поведение допустимо и не дало сбой. |
| `void llamarActivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Вызывает `funshi_rs_activar`, если библиотека его экспортирует. |
| `void llamarDesactivar(ComportamientoCargado & comportamiento,GameObject * owner) override` | Вызывает `funshi_rs_desactivar`, если библиотека его экспортирует. |
| `void llamarActualizar(ComportamientoCargado & comportamiento,GameObject * owner,float deltaTime) override` | Вызывает `funshi_rs_actualizar` с `deltaTime`. |
| `void llamarDetener(ComportamientoCargado & comportamiento,GameObject * owner) override` | Вызывает `funshi_rs_detener`, если библиотека его экспортирует. |
| `void llamarContacto(ComportamientoCargado & comportamiento,GameObject * owner,Collider * propio,Collider * otro,TipoContacto tipo) override` | Вызывает `funshi_rs_contacto` с обоими коллайдерами и типом контакта в виде целого числа, если библиотека его экспортирует. |
| `void inyectar(ComportamientoCargado & comportamiento,const std::vector<ReflejoScripts::ValorCampo> & valores) override` | Сериализует значения в строки `nombre=valor` и передаёт их в `funshi_rs_inyectar_json` экземпляра; ничего не делает, если библиотека не экспортирует эту функцию. |
| `std::vector<ReflejoScripts::ValorCampo> extraer(ComportamientoCargado & comportamiento) override` | Получает от `funshi_rs_campos_json` JSON-массив полей (имя, тип и значение) и возвращает их значения; возвращает пустой список, если функции нет или JSON недопустим. |
| `static std::string rustcRuta()` | Возвращает путь к `rustc`, обнаруженный `ResolucionRust`. |
| `static std::string cargoRuta()` | Возвращает путь к `cargo`, найденный `ResolucionRust`. |
| `static std::string cacheDir()` | Возвращает папку кэша Rust-скриптов: `funshi_scripts/rust` внутри `TEMP` в Windows или `TMPDIR` (или `/tmp`) в остальных системах. |
| `static bool disponible()` | Возвращает, соответствует ли обнаруженный путь к `rustc` исполняемому компилятору. |

### [`Behaviour/Backends/BackendRust.cpp`](../../FunshiEngineGL/src/Behaviour/Backends/BackendRust.cpp)

#### `struct (анонимное)::DatosRust`

Приватное состояние `BackendRust` для загруженного поведения: указатели на функции `funshi_rs_*` уничтожения, жизненного цикла, контактов и JSON-полей библиотеки.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::string leerTexto(const std::string & ruta)` | Возвращает всё содержимое файла или пустую строку, если его не удаётся открыть. |
| `void escribirSiCambia(const std::string & ruta,const std::string & contenido)` | Записывает `contenido` в `ruta`, создавая необходимые папки, если только файл уже не существует с тем же содержимым; так дата его изменения не меняется без необходимости. |
| `std::string mtimeDe(const std::string & ruta)` | Возвращает дату последнего изменения `ruta` в виде текста (отсчёт часов файловой системы) или пустую строку, если её не удаётся прочитать. |
| `std::string extensionBiblioteca()` | Возвращает расширение динамической библиотеки платформы: `.dll`, `.dylib` или `.so`. |
| `std::string sanitizarNombreCrate(const std::string & nombre)` | Возвращает допустимое имя crate, заменяя на `_` небуквенно-цифровые символы и добавляя в начало `script_`, если результат пуст или начинается с цифры. |
| `ReflejoScripts::TagTipo tagDesdeTexto(const std::string & tipo)` | Возвращает метку типа поля для имени типа из JSON (`int`, `float`, `double`, `bool`); любой другой тип считается `Texto`. |

### [`Behaviour/Backends/BackendScript.h`](../../FunshiEngineGL/src/Behaviour/Backends/BackendScript.h)

#### `struct OpcionesCompilacionScript`

Параметры компиляции скрипта: `estricto` (предупреждения как ошибки), `capturarWarnings` (возвращать предупреждения компилятора), `forzar` (игнорировать артефакт в кэше) и `reusadoCacheOut` — необязательный указатель, через который бэкенд сообщает, использовал ли он существующий артефакт повторно.

#### `class BackendScript`

Интерфейс бэкенда языка скриптов: компилирует исходник в артефакт, загружает его, создаёт экземпляр поведения в `ComportamientoCargado`, выполняет его callback-и жизненного цикла и контактов и внедряет или извлекает сериализуемые поля. Реализуется `BackendCpp` (разделяемая библиотека), `BackendJava` (встроенная JVM через JNI), `BackendKotlin` и `BackendRust`.

| Функция | Описание |
|---|---|
| `virtual ~BackendScript() = default` | Виртуальный деструктор по умолчанию. |
| `virtual const char * lenguaje() const = 0` | Чисто виртуальный метод: возвращает идентификатор языка бэкенда (например, `cpp` или `java`). |
| `virtual bool compilarYCargar(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error) = 0` | Чисто виртуальный метод: компилирует `fuente`, загружает артефакт и создаёт экземпляр класса `nombreClase` в `salida`. Возвращает `false` и оставляет сообщение в `error`, если какой-либо шаг не удался. |
| `virtual bool compilarYCargarConOpciones(const std::string & fuente,const std::string & nombreClase,ComportamientoCargado & salida,std::string & error,const OpcionesCompilacionScript & opciones,std::string * warningsOut=nullptr)` | Вариант с `OpcionesCompilacionScript` и необязательным выводом предупреждений; реализация по умолчанию игнорирует параметры, очищает `warningsOut` и делегирует `compilarYCargar`. |
| `virtual bool tieneArtefactoVigente(const std::string & fuente,const std::string & nombreClase) const` | Указывает, не вызывая компилятор, существует ли действующий предкомпилированный или кешированный артефакт для исходника; реализация по умолчанию возвращает `false`. |
| `virtual void descargar(ComportamientoCargado & comportamiento) = 0` | Чисто виртуальный метод: освобождает экземпляр и артефакт поведения и делает его недействительным. |
| `virtual void descargar(ComportamientoCargado & comportamiento,GameObject * owner) = 0` | Чисто виртуальный метод: то же, что `descargar`, но с объектом-владельцем, чтобы реализация могла предварительно вызвать callback остановки. |
| `virtual void llamarInicio(ComportamientoCargado & comportamiento,GameObject * owner) = 0` | Чисто виртуальный метод: вызывает callback запуска поведения для `owner`. |
| `virtual void llamarActivar(ComportamientoCargado & comportamiento,GameObject * owner)` | Вызывает callback активации поведения; реализация по умолчанию ничего не делает. |
| `virtual void llamarDesactivar(ComportamientoCargado & comportamiento,GameObject * owner)` | Вызывает callback деактивации поведения; реализация по умолчанию ничего не делает. |
| `virtual void llamarActualizar(ComportamientoCargado & comportamiento,GameObject * owner,float deltaTime) = 0` | Чисто виртуальный метод: вызывает покадровый callback обновления с `deltaTime` в секундах. |
| `virtual void llamarDetener(ComportamientoCargado & comportamiento,GameObject * owner) = 0` | Чисто виртуальный метод: вызывает callback остановки поведения. |
| `virtual void llamarContacto(ComportamientoCargado &,GameObject *,Collider *,Collider *,TipoContacto)` | Вызывает callback физического контакта (начало, продолжение или конец) между собственным и другим коллайдером; реализация по умолчанию ничего не делает. |
| `virtual void inyectar(ComportamientoCargado & comportamiento,const std::vector<ReflejoScripts::ValorCampo> & valores)` | Записывает в экземпляр значения сериализуемых полей, сопоставляя их по имени; реализация по умолчанию использует `inyectarCampos`, пригодную для экземпляров с непрерывной памятью C++. |
| `virtual std::vector<ReflejoScripts::ValorCampo> extraer(ComportamientoCargado & comportamiento)` | Возвращает текущие значения сериализуемых полей экземпляра; реализация по умолчанию использует `extraerCampos`. |

### [`Behaviour/Backends/CacheArtefactosCpp.h`](../../FunshiEngineGL/src/Behaviour/Backends/CacheArtefactosCpp.h)

#### `struct CacheArtefactosCpp::EstadoRegistro`

Глобальное состояние кэша артефактов C++, защищённое mutex: mutex компиляции на каждый путь артефакта, количество активных загрузок на артефакт, последний артефакт для каждого базового хеша и базовый хеш каждого артефакта.

#### `struct CacheArtefactosCpp::MemoHuellas`

Мемо отпечатков версий на сеанс загрузки, защищённое мьютексом: количество открытых сеансов, поколение, которое меняется при открытии первого сеанса и закрытии последнего, и уже вычисленные отпечатки по исходнику и каталогам include.

#### `class CacheArtefactosCpp::SesionHuellas`

RAII-страж, который открывает сеанс мемо отпечатков при создании и закрывает его при уничтожении; сеансы могут быть вложенными.

| Функция | Описание |
|---|---|
| `SesionHuellas()` | Конструктор: открывает сеанс через `abrirSesionHuellas`. |
| `~SesionHuellas()` | Деструктор: закрывает сеанс через `cerrarSesionHuellas`. |
| `SesionHuellas(const SesionHuellas &) = delete` | Копирующий конструктор удалён: `SesionHuellas` не копируется. |
| `SesionHuellas & operator =(const SesionHuellas &) = delete` | Удалённый оператор копирующего присваивания: `SesionHuellas` нельзя копировать. |

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline std::uint64_t fnv1a64(const void * datos,std::size_t bytes,std::uint64_t semilla=14695981039346656037ULL)` | Возвращает 64-битный хэш FNV-1a `bytes` байт из `datos`, начиная с `semilla` для сцепления хэшей. |
| `inline std::uint64_t fnv1a64Texto(const std::string & texto,std::uint64_t semilla=14695981039346656037ULL)` | Возвращает 64-битный хэш FNV-1a содержимого `texto`, начиная с `semilla`. |
| `inline std::string hex64(std::uint64_t valor)` | Возвращает `valor` в виде 16 шестнадцатеричных цифр с ведущими нулями. |
| `inline bool extraerIncludeDeLinea(const std::string & linea,std::string & rutaOut,bool & esComillasOut)` | Если строка является директивой `#include` с кавычками или угловыми скобками, записывает включаемый путь в `rutaOut`, указывает в `esComillasOut`, используются ли кавычки, и возвращает `true`; иначе возвращает `false`. |
| `inline void acumularHuellaArchivoRec(const std::filesystem::path & archivo,const std::vector<std::string> & dirsInclude,std::unordered_set<std::string> & visitados,std::uint64_t & h,int profundidad)` | Накапливает в `h` размер и содержимое файла и рекурсивно — каждого include, разрешаемого в его папке (только в кавычках) или в `dirsInclude`. Посещает каждый файл один раз и ограничивается 32 уровнями и 256 файлами. |
| `inline std::string huellaVersionFuente(const std::string & fuente,const std::vector<std::string> & dirsInclude={})` | Возвращает в шестнадцатеричном виде отпечаток исходного файла и всех include, которые можно из него разрешить, так что он меняется при изменении любого из этих файлов. |
| `inline MemoHuellas & memoHuellas()` | Возвращает единственный (статический) экземпляр `MemoHuellas`. |
| `inline void abrirSesionHuellas()` | Открывает сеанс мемо; при открытии первого очищает мемо и меняет поколение. |
| `inline void cerrarSesionHuellas()` | Закрывает сеанс мемо; при закрытии последнего очищает мемо и меняет поколение, поэтому следующая загрузка снова читает файлы. |
| `inline std::string huellaVersionFuenteMemo(const std::string & fuente,const std::vector<std::string> & dirsInclude={})` | То же, что `huellaVersionFuente`, но при открытом сеансе вычисляет отпечаток каждого исходника и каталогов include только один раз и повторно использует его до закрытия последнего сеанса; без сеанса вычисляет его всегда. Вычисление выполняется без захвата мьютекса. |
| `inline EstadoRegistro & registro()` | Возвращает единственный (статический) экземпляр `EstadoRegistro`. |
| `inline std::shared_ptr<std::mutex> lockCompilacion(const std::string & artefactoPath)` | Возвращает общий mutex, связанный с путём артефакта, создавая его при отсутствии, чтобы сериализовать компиляцию одного и того же артефакта между потоками. |
| `inline void registrarCarga(const std::string & hashBase,const std::string & artefactoPath,const std::string & dirCache)` | Учитывает одну активную загрузку артефакта, регистрирует его как последний для его базового хеша и удаляет из папки кеша остальные артефакты этого базового хеша, которые не загружены. |
| `inline void registrarDescarga(const std::string & artefactoPath)` | Снимает одну активную загрузку артефакта и, если их не осталось и существует более новый артефакт для того же базового хеша, удаляет с диска артефакт и его файлы `.strict_ok` и `.warnings`. |
| `inline std::uint64_t siguienteIdTemporal()` | Возвращает возрастающий потокобезопасный идентификатор для именования временных папок сборки. |

### [`Behaviour/Backends/ComandoCompilacionCpp.h`](../../FunshiEngineGL/src/Behaviour/Backends/ComandoCompilacionCpp.h)

#### `enum CompilacionCpp::Familia`

Семейство компилятора C++, определяющее синтаксис флагов: `Msvc` (`cl`, `clang-cl`) или `Gcc` (`g++`, `gcc`, `clang++`, `clang` и варианты с версией).

#### `struct CompilacionCpp::DatosComando`

Данные для формирования командной строки компиляции скрипта C++: компилятор, имя класса, исходник, папка заголовков движка, папка объектных файлов (только MSVC), выходной артефакт и признаки включения предупреждений или обработки их как ошибок.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline std::string sinComillas(const std::string & valor)` | Возвращает `valor` без окружающих его двойных кавычек, если они есть. |
| `inline std::string runtimeFlag()` | Возвращает флаг runtime MSVC, заданный при компиляции (`FUNSHI_CXX_RUNTIME_FLAG`), без кавычек. |
| `inline std::string nombreEjecutable(const std::string & ruta)` | Возвращает имя исполняемого файла из пути без папки и расширения, в нижнем регистре. |
| `inline Familia familiaDe(const std::string & compiladorRuta)` | Возвращает семейство компилятора по имени исполняемого файла; если оно не распознано, использует `Msvc` в Windows и `Gcc` в остальных системах. |
| `inline Familia familiaCompilador()` | Возвращает семейство компилятора, заданного при компиляции (`FUNSHI_CXX_COMPILER`). |
| `inline std::string flagsFamilia(Familia familia,const std::string & nombreClase)` | Возвращает флаги для компиляции скрипта как разделяемой библиотеки на C++17 с оптимизацией и макросом `FUNSHI_NOMBRE_CLASE`: в MSVC включает runtime и экспортирует `FUNSHI_CREAR_COMPORTAMIENTO`; в GCC использует `-shared -fPIC` и в Linux — `-fno-gnu-unique`. |
| `inline std::string flagsCompilador(const std::string & nombreClase)` | Возвращает флаги `flagsFamilia` для семейства компилятора, заданного при компиляции. |
| `inline std::vector<std::string> argumentosCompilacion(const DatosComando & datos)` | Возвращает аргументы процесса компиляции без оболочки и кавычек: компилятор, флаги семейства, include заголовков движка, флаги предупреждений (`/W4`/`/WX` или `-Wall -Wextra`/`-Werror`), исходник и выходной файл (`/Fo` и `/Fe` в MSVC, `-o` в GCC). |

### [`Behaviour/Backends/ComandoCompilacionVcvars.h`](../../FunshiEngineGL/src/Behaviour/Backends/ComandoCompilacionVcvars.h)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline std::string vcvars64Ruta(const std::string & compiladorRuta)` | Если компилятор относится к семейству MSVC, ищет `Auxiliary/Build/vcvars64.bat`, поднимаясь от папки компилятора, и возвращает его путь; возвращает пустую строку, если не находит его или компилятор не MSVC. |
| `inline std::string elegirCompilador(const std::string & overrideEntorno,const std::string & horneado,bool hayToolsetEnMaquina)` | Выбирает компилятор скриптов: заданный переменной окружения, если она определена, заданный при компиляции, если он есть на машине, `cl`, если есть toolset Visual Studio, или, в крайнем случае, `g++`. |
| `inline std::vector<std::string> raicesVisualStudio()` | Возвращает папки для поиска Visual Studio: `VSINSTALLDIR` и `VCToolsInstallDir`, если они определены, и, в Windows, обычные папки установки в `Program Files`. |
| `inline std::string vcvars64EnRaices(const std::vector<std::string> & raices)` | Ищет `VC/Auxiliary/Build/vcvars64.bat` в подпапках года и редакции каждого корня и возвращает первый найденный путь или пустую строку. |
| `inline std::string comandoEntornoVcvars(const std::string & vcvarsRuta)` | Возвращает аргументы `cmd`, которые запускают `vcvarsRuta`, а затем `set` с выводом в Unicode, чтобы захватить итоговое окружение. |
| `inline std::wstring bloqueDesdeSet(const std::wstring & salida)` | Преобразует вывод `set` в блок окружения Windows (`NOMBRE=valor`, разделённые `\0` и завершённые двойным `\0`), игнорируя строки без допустимого имени; возвращает пустой результат, если переменных меньше трёх. |
| `inline std::wstring entornoVcvars(const std::string & vcvarsRuta)` | Выполняет `vcvarsRuta` в `cmd`, читает вывод `set` в UTF-16 из временного файла и возвращает итоговый блок окружения. Кэширует под защитой mutex результат для последнего пути; возвращает пустое значение, если путь пуст или операция не удалась. |
| `inline bool tieneFlag(const std::string & flags,const std::string & flag)` | Возвращает, встречается ли `flag` в `flags` как целое слово, отделённое пробелами. |

### [`Behaviour/Backends/ResolucionJdk.h`](../../FunshiEngineGL/src/Behaviour/Backends/ResolucionJdk.h)

#### `struct ResolucionJdk::Herramientas`

Найденные инструменты JDK: путь к библиотеке JVM, путь к `javac` и корень JDK, из которого они получены; каждое поле остаётся пустым, если не найдено.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `template<typename ResLibjvm,typename ResJavac> inline Herramientas desdeRaices(const std::vector<std::string> & raices,ResLibjvm libjvmEn,ResJavac javacEn)` | Возвращает инструменты первого корня, в котором `libjvmEn` находит JVM, с `javac` того же корня; если ни в одном нет JVM, возвращает пустые инструменты. |
| `inline std::string raizDesdeLibjvm(const std::string & libjvm)` | Выводит корень JDK, поднимаясь от пути к библиотеке JVM через папки `server` и `lib` или `bin`; если имя не содержит `jvm`, возвращает путь как есть. |
| `template<typename ResJavac> inline Herramientas conBibliotecaHorneada(Herramientas actual,const std::string & biblioteca,bool existe,ResJavac javacEn)` | Если в `actual` нет JVM и библиотека, заданная при компиляции, существует, использует её вместе с выведенным из неё корнем и `javac` этого корня; иначе возвращает `actual` без изменений. |
| `inline bool compiladorEjecutable(const std::string & javac)` | Возвращает `true`, если `javac` — имя без папки (ищется в `PATH`) или путь к существующему обычному файлу. |

### [`Behaviour/Backends/ResolucionKotlin.h`](../../FunshiEngineGL/src/Behaviour/Backends/ResolucionKotlin.h)

#### `struct ResolucionKotlin::Herramientas`

Найденные инструменты Kotlin: путь к `kotlinc`, путь к `kotlin-stdlib.jar` и корень установки.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline std::filesystem::path kotlincEnRaiz(const std::filesystem::path & raiz)` | Возвращает путь к `bin/kotlinc` (в Windows `kotlinc.bat`, `.exe` или `.cmd`) внутри корня или пустой путь, если его нет. |
| `inline std::filesystem::path stdlibEnRaiz(const std::filesystem::path & raiz)` | Возвращает путь к `kotlin-stdlib.jar` в `lib` или `libexec/lib` корня или пустой путь, если он не существует. |
| `inline std::filesystem::path raizDesdeKotlinc(const std::filesystem::path & exe)` | Возвращает корень установки по исполняемому файлу `kotlinc`, разрешая символические ссылки и поднимаясь от `bin`. |
| `inline std::vector<std::filesystem::path> raicesCandidatas(const std::string & exeDir=std::string ())` | Возвращает без дубликатов корни для поиска Kotlin: рядом с исполняемым файлом, папку toolchains движка, `FUNSHI_DATA_DIR`, `KOTLIN_HOME` и обычные места установки для каждой платформы. |
| `inline Herramientas detectar(const std::string & exeDir=std::string ())` | Обнаруживает `kotlinc` и стандартную библиотеку: сначала `FUNSHI_KOTLINC`, затем корни-кандидаты и в последнюю очередь `PATH`; `FUNSHI_KOTLIN_STDLIB` заменяет найденный `.jar`, если он существует. Поля остаются пустыми, если ничего не найдено. |
| `inline bool compiladorEjecutable(const std::string & kotlinc)` | Возвращает `true`, если `kotlinc` — имя без папки (ищется в `PATH`) или путь к существующему обычному файлу. |

### [`Behaviour/Backends/ResolucionRust.h`](../../FunshiEngineGL/src/Behaviour/Backends/ResolucionRust.h)

#### `struct ResolucionRust::Herramientas`

Найденные инструменты Rust: пути к `rustc` и `cargo`, пустые, если не найдены.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline std::string nombreExe(const char * base)` | Возвращает имя исполняемого файла с расширением `.exe` в Windows и без изменений в остальных системах. |
| `inline std::vector<std::filesystem::path> directoriosCandidatos()` | Возвращает без дубликатов папки для поиска `rustc` и `cargo`: `CARGO_HOME/bin`, пользовательскую `.cargo/bin`, `/usr/bin` и `/usr/local/bin` вне Windows и записи `PATH`. |
| `inline Herramientas detectar()` | Обнаруживает `rustc` и `cargo`: если определён `FUNSHI_RUSTC`, использует этот компилятор и `cargo` из его папки; иначе ищет оба в папках-кандидатах. |
| `inline bool compiladorEjecutable(const std::string & rustc)` | Возвращает `true`, если `rustc` — имя без папки (ищется в `PATH`) или путь к существующему обычному файлу. |

### [`Behaviour/Backends/RutaCabecerasScript.h`](../../FunshiEngineGL/src/Behaviour/Backends/RutaCabecerasScript.h)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline std::string resolver(const std::string & configurado,const std::string & directorioEjecutable,const std::function<bool (const std::string &)> & existe)` | Разрешает папку заголовков движка: абсолютный путь возвращается, если существует; относительный проверяется как есть, а затем рядом с каталогом исполняемого файла. Возвращает пустую строку, если папка не существует или `configurado` пуст. |

### [`Behaviour/Backends/SondeoToolchain.h`](../../FunshiEngineGL/src/Behaviour/Backends/SondeoToolchain.h)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline const char * dispositivoNulo()` | Возвращает нулевое устройство платформы: `NUL` в Windows и `/dev/null` в остальных системах. |
| `inline bool sondear(const std::string & herramienta,const std::string & flagVersion)` | Запускает инструмент с `flagVersion`, отбрасывая вывод, и возвращает `true`, если он завершается с кодом 0; возвращает `false`, если инструмент пуст. Блокирует выполнение до завершения процесса. |

## Behaviour/Reflection

Система отражения полей поведений скриптов (`IScriptBehaviour`). Макросы `REFLECT_*` генерируют дескрипторы `DefCampo` с лямбдами доступа к каждому члену, а обобщённый код использует их для чтения и записи полей экземпляра, разрешения ссылок на объекты и компоненты по имени и сериализации дерева значений `ValorCampo` в самоописывающем двоичном формате внутри файлов `.escena`.

### [`Behaviour/Reflection/BehaviourReflection.h`](../../FunshiEngineGL/src/Behaviour/Reflection/BehaviourReflection.h)

#### `enum ReflejoScripts::TagTipo`

Перечисляет типы полей, поддерживаемые рефлексией: примитивы (`Entero`, `Flotante`, `Doble`, `Booleano`, `Texto`, `Vec3`), их векторы (`Enteros`, `Flotantes`, `Dobles`, `Booleanos`, `Textos`, `Vec3s`), вложенные структуры (`Grupo`, `Grupos`), ссылки на `GameObject` (`Objeto`, `Objetos`) и ссылки на компонент другого объекта (`Componente`). Его числовое значение записывается одним байтом при сериализации.

#### `struct ReflejoScripts::ValorCampo`

Отражённое значение поля: хранит имя поля, его `TagTipo` и `std::variant` с содержимым (примитив, вектор примитивов, вектор `ValorCampo` для `Grupo` или вектор векторов для `Grupos`). Ссылки на объекты и компоненты хранятся как имена; это представление, которое сериализуется, редактируется в инспекторе и внедряется в экземпляр.

| Функция | Описание |
|---|---|
| `template<class T> const T & como() const` | Возвращает константную ссылку на содержимое как тип `T` с помощью `std::get`; выбрасывает `std::bad_variant_access`, если активная альтернатива не является `T`. |
| `template<class T> T & como()` | Возвращает изменяемую ссылку на содержимое как тип `T` с помощью `std::get`; выбрасывает `std::bad_variant_access`, если активная альтернатива не является `T`. |

#### `struct ReflejoScripts::DefCampo`

Дескриптор отражённого поля: имя, `TagTipo`, тип ссылаемого компонента (только для `Componente`), лямбда `acceder`, возвращающая указатель на данные внутри экземпляра, подполя группы, лямбды `contar`/`elemento`/`redimensionar` для векторов структур и необязательный диапазон для отображения слайдера. Создаётся функциями `crear*`, вызываемыми макросами `REFLECT_*`.

#### `struct ReflejoScripts::ResolverComponentes`

Пара функций для разрешения ссылок на компоненты: `resolver` получает указатель на компонент по имени объекта-владельца и типу компонента, а `dueno` получает имя объекта-владельца по указателю и типу. Регистрируется сценой через `fijarResolverComponentes`.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `const char * nombreDeTag(TagTipo tag)` | Возвращает понятное имя метки `tag` (например, `"Entero"` или `"Grupos"`) или `"Desconocido"`, если она не соответствует ни одному значению перечисления. |
| `ValorCampo leerCampo(const DefCampo & def,void * instancia)` | Считывает текущее значение поля `def` внутри `instancia` и возвращает его `ValorCampo`, рекурсивно обходя группы и векторы групп. `GameObject*` преобразуются в их `inputName`, а компоненты — в имя объекта-владельца через зарегистрированный резолвер компонентов (пустая строка, если резолвера нет или указатель нулевой). |
| `void escribirCampo(const DefCampo & def,void * instancia,const ValorCampo & valor)` | Записывает содержимое `valor` в поле `def` экземпляра `instancia`: группы сопоставляются по имени подполя, векторы структур изменяют размер до сохранённого, а имена объектов или компонентов разрешаются в указатели зарегистрированными резолверами (`nullptr`, если имя пустое или резолвера нет). Выбрасывает `std::bad_variant_access`, если содержимое не соответствует метке поля. |
| `ValorCampo valorPorDefecto(const DefCampo & def)` | Возвращает нулевое значение поля `def` с его именем; для `Grupo` рекурсивно включает значение по умолчанию каждого подполя. |
| `std::vector<ValorCampo> valoresPorDefecto(const std::vector<DefCampo> & defs)` | Возвращает вектор со значением по умолчанию каждого дескриптора из `defs` в том же порядке. |
| `std::vector<ValorCampo> alinearValores(std::vector<ValorCampo> leidos,const std::vector<DefCampo> & defs)` | Сопоставляет `leidos` с `defs` по имени без начальных значений: эквивалентно варианту с тремя параметрами и пустым списком, поэтому отсутствующие или несовместимые поля получают нулевое значение типа. |
| `std::vector<ValorCampo> alinearValores(std::vector<ValorCampo> leidos,const std::vector<DefCampo> & defs,const std::vector<ValorCampo> & valoresIniciales)` | Сопоставляет по имени значения `leidos` с текущими дескрипторами `defs` и возвращает ровно одно значение на дескриптор в их порядке. Выполняет преобразование между скалярными числовыми типами и из `Texto` в `Objeto`; отсутствующие поля или поля несовместимого типа получают значение из `valoresIniciales` с тем же именем и меткой или нулевое значение типа, если такого нет. |
| `void guardarValoresCampos(std::ostream & out,const std::vector<ValorCampo> & valores)` | Записывает в `out` дерево значений в двоичном виде: количество значений и для каждого его имя, однобайтовую метку и содержимое. |
| `std::vector<ValorCampo> cargarValoresCampos(std::istream & in,const std::vector<DefCampo> & defs)` | Читает двоичное дерево значений из `in` и сопоставляет его с `defs` с помощью `alinearValores`, так что возвращает по одному значению на дескриптор в текущем порядке. |
| `std::vector<ValorCampo> cargarValoresCampos(std::istream & in)` | Читает двоичное дерево значений из `in` в том виде, в каком оно было записано, без сопоставления с дескрипторами. Возвращает пустой вектор, если поток завершается ошибкой или данные превышают ограничения сериализации. |
| `void fijarResolverObjetos(ResolverObjeto resolver)` | Регистрирует глобальную функцию, преобразующую имя `GameObject` в его живой указатель; используется `escribirCampo` и `resolverObjetoPorNombre`. |
| `GameObject * resolverObjetoPorNombre(const std::string & nombre)` | Разрешает имя `GameObject` с помощью зарегистрированного резолвера. Возвращает `nullptr`, если имя пустое, резолвера нет или объект не существует. |
| `void fijarResolverComponentes(ResolverComponentes resolvers)` | Глобально регистрирует резолверы компонентов, которые используют `leerCampo` и `escribirCampo` для полей `TagTipo::Componente`. |
| `template<class T> TagTipo tagDeSingular()` | Шаблон `constexpr`, возвращающий `TagTipo` поддерживаемого скалярного типа; имеет специализации для `int`, `float`, `double`, `bool`, `std::string`, `vec3` и `GameObject*`. |
| `template<class T> TagTipo tagDeLista()` | Шаблон `constexpr`, возвращающий `TagTipo` для `std::vector` в зависимости от типа элемента; имеет специализации для `int`, `float`, `double`, `bool`, `std::string`, `vec3` и `GameObject*`. |
| `template<class C,class T,std::enable_if_t<!EsVector<T>,int>=0> DefCampo crearCampo(const char * nombre,T C::* miembro)` | Создаёт `DefCampo` скалярного члена (примитива или `GameObject*`) с меткой, выведенной `tagDeSingular`, и лямбдой, возвращающей адрес члена внутри экземпляра. |
| `template<class C,class T> DefCampo crearCampo(const char * nombre,std::vector<T> C::* miembro)` | Создаёт `DefCampo` члена `std::vector<T>` из примитивов или `GameObject*` с меткой, выведенной `tagDeLista`, и лямбдой доступа к вектору. |
| `template<class C,class T> DefCampo crearCampoRango(const char * nombre,T C::* miembro,double minV,double maxV)` | Создаёт `DefCampo` скалярного члена с диапазоном для ползунка инспектора; если `maxV` не превышает `minV`, максимум становится равным `minV + 1`. |
| `template<class C,class T> DefCampo crearComponente(const char * nombre,T * C::* miembro,const char * tipoComponente)` | Создаёт `DefCampo` члена-указателя на компонент с меткой `Componente` и именем типа компонента `tipoComponente` (пустая строка, если он равен null). |
| `template<class C,class S,std::enable_if_t<!EsVector<S>,int>=0> DefCampo crearGrupo(const char * nombre,S C::* miembro,std::vector<DefCampo> subcampos)` | Создаёт `DefCampo` вложенной отражённой структуры (`Grupo`) с её подполями и лямбдой, возвращающей адрес структуры внутри экземпляра. |
| `template<class C,class V,std::enable_if_t<EsVector<V>,int>=0> DefCampo crearGrupos(const char * nombre,V C::* miembro,std::vector<DefCampo> subcampos)` | Создаёт `DefCampo` вектора отражённых структур (`Grupos`) с их подполями и лямбдами для доступа к вектору, подсчёта элементов, получения элемента `i` и изменения размера. |

### [`Behaviour/Reflection/BehaviourReflection.cpp`](../../FunshiEngineGL/src/Behaviour/Reflection/BehaviourReflection.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `const ValorCampo * valorDeSubcampo(const std::vector<ValorCampo> & valores,const DefCampo & sub,size_t indice)` | Ищет в `valores` `ValorCampo`, имя которого совпадает с именем подполя `sub`; если не находит, использует значение в позиции `indice`. Возвращает `nullptr`, если и этой позиции нет. |
| `ValorCampo valorPorDefecto(TagTipo tag)` | Создаёт безымянный `ValorCampo` с меткой `tag` и нулевым содержимым соответствующего типа (0, `false`, пустая строка, нулевой `vec3` или пустой вектор). |

### [`Behaviour/Reflection/BehaviourReflectionDetalle.h`](../../FunshiEngineGL/src/Behaviour/Reflection/BehaviourReflectionDetalle.h)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void escribirTag(std::ostream & out,TagTipo tag)` | Записывает в `out` метку `tag` одним байтом. |

### [`Behaviour/Reflection/BehaviourReflectionValores.cpp`](../../FunshiEngineGL/src/Behaviour/Reflection/BehaviourReflectionValores.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void escribirCadena(std::ostream & out,const std::string & texto)` | Записывает в `out` длину `texto` как `uint32_t`, а затем её байты. |
| `std::string leerCadena(std::istream & in)` | Считывает строку с префиксом длины `uint32_t`. Если длина превышает предел сериализации текста, устанавливает `failbit` в потоке и возвращает пустую строку. |
| `TagTipo leerTag(std::istream & in)` | Считывает однобайтовую метку. Если чтение не удалось или значение превышает `TagTipo::Componente`, устанавливает `failbit` и возвращает `TagTipo::Entero`. |
| `template<class T> void escribirContenedor(std::ostream & out,std::function<void (std::ostream &,const T &)> escribirUno,const std::vector<T> & lista)` | Записывает количество элементов `lista` как `uint32_t`, а затем каждый элемент функцией `escribirUno`. |
| `void escribirValor(std::ostream & out,const ValorCampo & valor)` | Записывает в `out` содержимое `valor` в соответствии с его меткой, без собственных имени и метки; в группах и векторах групп рекурсивно записывает каждое подзначение с именем, меткой и содержимым. |
| `void leerValor(std::istream & in,ValorCampo & valor,unsigned profundidad=0)` | Считывает из `in` содержимое `valor` согласно уже назначенной метке, рекурсивно восстанавливая группы и векторы групп. Устанавливает `failbit`, если `profundidad` превышает предел вложенности или какая-либо длина выходит за пределы сериализации. |
| `std::vector<ValorCampo> leerValoresCrudos(std::istream & in)` | Считывает из `in` количество значений и каждое значение (имя, метку и содержимое). Возвращает пустой вектор, если количество превышает предел или поток даёт сбой на каком-либо значении. |
