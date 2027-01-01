# Справочник API — Toolchains

[Español](Toolchains.md) · [English](Toolchains.en.md) · [Português](Toolchains.pt.md) · **Русский** · [Deutsch](Toolchains.de.md) · [日本語](Toolchains.ja.md)

Управление внешними инструментами, которые движок использует для экспорта, компиляции скриптов и тестирования на Android. Обнаруживает на диске и в `PATH` JDK, Android SDK и NDK, Gradle, Kotlin, Rust, эмулятор и scrcpy, загружает и устанавливает их в папку `Toolchains` данных движка в фоновых потоках с журналированием и проверкой свободного места и запускает эмулятор, scrcpy или развёртывание APK.

Каждый файл `FunshiEngineGL/src/` приводится со своими классами, структурами, объединениями и перечислениями; под каждым типом — таблица со всеми его функциями-членами. Функции, не принадлежащие типу (свободные, уровня пространства имён или внутренние для файла), перечислены в конце каждого файла.

## [`Toolchains/CatalogoToolchains.h`](../../FunshiEngineGL/src/Toolchains/CatalogoToolchains.h)

### `enum IdToolchain`

Идентификатор каждого управляемого toolchain: `AndroidExport`, `EscritorioNativo`, `ScriptingJava`, `ScriptingKotlin`, `ScriptingRust`, `AndroidEmulator` и `Scrcpy`; `Total` обозначает их количество.

### `enum CategoriaToolchain`

Категория toolchain в интерфейсе: `Exportacion`, `Scripting` или `PruebasYEntorno`.

### `enum EstadoToolchain`

Состояние установки toolchain: `NoInstalado`, `Incompleto` или `Listo`.

### `struct SubDependenciaToolchain`

Отдельный компонент, необходимый toolchain: имя, признак установки, признак обязательности, найденный путь и краткое описание.

### `struct EstadoSistemaToolchain`

Результат сканирования toolchain: идентификатор, ключ, заголовок, описание, лицензия, категория, состояние, сводка, базовый путь, путь к журналу, требуемое место в МБ, признак возможности установки или обновления из движка и список подзависимостей.

### `struct ResultadoEspacioDisco`

Результат проверки места на диске: признак успешного запроса, признак достаточности, доступные и требуемые МБ, запрошенный путь и сообщение для пользователя.

### `struct DispositivoAndroid`

Устройство Android, перечисленное `adb`: серийный номер, состояние (`device`, `offline`, `unauthorized`), модель и признак эмулятора.

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline const char * claveDeToolchain(IdToolchain id)` | Возвращает текстовый ключ toolchain (`android`, `desktop`, `java`, `kotlin`, `rust`, `emulator` или `scrcpy`) или `desconocido`. |
| `inline bool toolchainDesdeClave(const std::string & clave,IdToolchain & out)` | Интерпретирует ключ toolchain с псевдонимами, такими как `android_export`, `jdk`, `kotlinc`, `rustc` или `avd`, и записывает его в `out`. Возвращает `false`, если ключ не распознан. |
| `inline const char * textoEstadoToolchain(EstadoToolchain e)` | Возвращает читаемый текст состояния: `No instalado`, `Incompleto` или `Listo`. |
| `inline std::uint64_t espacioRequeridoMBDeToolchain(IdToolchain id)` | Возвращает минимальное рекомендуемое свободное место в МБ для загрузки и распаковки toolchain (0 для настольного). |
| `inline std::string formatearTamanoMB(std::uint64_t mb)` | Форматирует количество МБ как текст: в ГБ с одним десятичным знаком начиная с 1024 МБ или в МБ ниже этого значения. |

## [`Toolchains/ConsultaDispositivosAdb.h`](../../FunshiEngineGL/src/Toolchains/ConsultaDispositivosAdb.h)

### `class ConsultaDispositivosAdb`

Выполняет запрос устройств (`adb devices`) в `MotorHilos` и оставляет результат, чтобы окно забрало его в одном из следующих кадров. Запрос, сделанный во время выполнения другого, не запускает второй параллельно: текущий повторяется по завершении, поэтому последний забранный результат получен позже последнего запроса. Если пул не принимает задачу, запрос выполняется в запросившем потоке.

| Функция | Описание |
|---|---|
| `explicit ConsultaDispositivosAdb(Consulta consulta,MotorHilos * hilos=nullptr)` | Сохраняет функцию, перечисляющую устройства, и пул для её выполнения; при нулевом `hilos` использует `MotorHilos::compartido()`. |
| `ConsultaDispositivosAdb(const ConsultaDispositivosAdb &) = delete` | Удалённый конструктор копирования: `ConsultaDispositivosAdb` нельзя копировать. |
| `ConsultaDispositivosAdb & operator =(const ConsultaDispositivosAdb &) = delete` | Удалённый оператор присваивания копированием: `ConsultaDispositivosAdb` нельзя копировать. |
| `void solicitar()` | Запрашивает новый опрос: если опрос уже идёт, помечает его для повтора по завершении; иначе ставит в очередь пула или, если это невозможно, выполняет сразу. |
| `bool recoger(std::vector<DispositivoAndroid> & destino)` | Если пришёл ещё не забранный результат, перемещает его в `destino` и возвращает `true`; иначе оставляет `destino` без изменений и возвращает `false`. |
| `bool enCurso() const` | Показывает, есть ли запрошенный, ещё не завершённый опрос. |
| `bool huboResultado() const` | Показывает, был ли уже забран хотя бы один результат. |
| `static void correr(const std::shared_ptr<Estado> & estado,const Consulta & consulta)` | Выполняет запрос и публикует результат под mutex состояния; если тем временем пришёл другой запрос, выполняет его снова, прежде чем снять отметку выполнения. |

### `struct ConsultaDispositivosAdb::Estado`

Состояние, общее для `ConsultaDispositivosAdb` и задачи пула: mutex, флаги выполняющегося запроса, ожидающего повтора, нового и уже забранного результата, а также устройства последнего результата.

## [`Toolchains/GestorToolchains.h`](../../FunshiEngineGL/src/Toolchains/GestorToolchains.h)

### `class GestorToolchains`

Менеджер toolchain-ов: определяет состояние каждого toolchain, находит пути к `adb`, эмулятору, scrcpy, `sdkmanager` и `avdmanager`, проверяет место на диске и устанавливает или обновляет каждый toolchain в собственном потоке, допуская несколько одновременных установок с прогрессом, отменой и журналом для каждого toolchain. Сериализует через mutex доступ к общим папкам JDK и Android SDK и предоставляет глобальный экземпляр.

| Функция | Описание |
|---|---|
| `GestorToolchains()` | Создаёт менеджер, используя в качестве корня каталог toolchain-ов из `ProjectPaths`. |
| `explicit GestorToolchains(std::string raizToolchains)` | Создаёт менеджер с указанным корнем toolchain-ов и инициализирует каждый слот задачи его toolchain. |
| `~GestorToolchains()` | Запрашивает отмену всех задач и ожидает завершения их потоков. |
| `GestorToolchains(const GestorToolchains &) = delete` | Копирующий конструктор удалён: `GestorToolchains` не копируется. |
| `GestorToolchains & operator =(const GestorToolchains &) = delete` | Удалённый оператор копирующего присваивания: `GestorToolchains` нельзя копировать. |
| `static GestorToolchains & global()` | Возвращает глобальный экземпляр менеджера, создаваемый при первом обращении. |
| `const std::string & raizToolchains() const` | Возвращает корневую папку, в которую устанавливаются toolchains. |
| `std::vector<EstadoSistemaToolchain> escanearTodo() const` | Сканирует семь toolchain и возвращает их состояние. |
| `EstadoSistemaToolchain escanear(IdToolchain id) const` | Синхронно обнаруживает на диске и в `PATH` подзависимости toolchain, заполняет заголовок, описание, лицензию, категорию, пути и сводку, вычисляет состояние и место, необходимое для его установки или обновления. |
| `std::string rutaAdb() const` | Возвращает путь к `adb` в `platform-tools` SDK или в `PATH` либо пустую строку. |
| `std::string rutaEmulator() const` | Возвращает путь к исполняемому файлу эмулятора в SDK или в `PATH` либо пустую строку. |
| `std::string rutaScrcpy() const` | Возвращает путь к scrcpy в управляемой папке `scrcpy` или в `PATH` либо пустую строку. |
| `std::string rutaSdkManager() const` | Возвращает путь к `sdkmanager` в `cmdline-tools` SDK или в `PATH` либо пустую строку. |
| `std::string rutaAvdManager() const` | Возвращает путь к `avdmanager` в `cmdline-tools` SDK или в `PATH` либо пустую строку. |
| `std::string rutaAvdHome() const` | Возвращает папку виртуальных устройств `android/avd` внутри корня toolchain-ов. |
| `std::string rutaLogDe(IdToolchain id) const` | Возвращает путь к файлу журнала загрузок toolchain: `logs/descarga_<clave>.log` внутри корня. |
| `std::string leerLogDe(IdToolchain id,std::size_t maxBytes=65536) const` | Возвращает не более последних `maxBytes` журнала toolchain или пустую строку, если его нет. |
| `bool limpiarLogDe(IdToolchain id) const` | Очищает файл журнала toolchain, если он существует; возвращает `false`, если усечь его не удалось. |
| `static std::uint64_t espacioRequeridoMB(IdToolchain id)` | Возвращает рекомендуемое место в МБ для toolchain согласно каталогу. |
| `std::uint64_t espacioRequeridoParaInstalacionMB(IdToolchain id,bool actualizar=false) const` | Оценивает место в МБ, необходимое для установки или обновления toolchain, в зависимости от того, что уже присутствует (JDK, инструменты, платформа 34, NDK, Gradle или системный образ). |
| `std::uint64_t espacioLibreMB() const` | Возвращает свободные МБ на диске корня toolchain или 0, если запрос не удался. |
| `static ResultadoEspacioDisco verificarEspacioEnRuta(const std::string & ruta,std::uint64_t requeridoMB)` | Запрашивает свободное место на диске `ruta` (или первого существующего предка) и сравнивает его с `requeridoMB`, формируя соответствующее сообщение; если запросить не удаётся, возвращает результат как непроверенный и достаточный. |
| `ResultadoEspacioDisco verificarEspacioPara(IdToolchain id,bool actualizar=false) const` | Проверяет, достаточно ли места для установки toolchain, прибавляя место, зарезервированное другими активными установками. |
| `static std::vector<DispositivoAndroid> parsearSalidaAdbDevices(const std::string & salida)` | Разбирает вывод `adb devices -l` и возвращает устройства с серийным номером, состоянием, моделью и признаком эмулятора, игнорируя заголовки и служебные строки. |
| `std::vector<DispositivoAndroid> listarDispositivosAdb() const` | Выполняет `adb devices -l`, записывая вывод в собственный временный файл вызова в `logs` (с id процесса и порядковым номером), удаляет его после чтения и возвращает найденные устройства; возвращает пустой список, если `adb` нет или команда завершается ошибкой. |
| `bool iniciarInstalacion(IdToolchain id,bool actualizar=false)` | Запускает в новом потоке установку или обновление toolchain, резервируя оценочное место и записывая результат в его журнал и состояние. Возвращает `false`, если идентификатор недопустим или для него уже есть активная задача. |
| `bool instalarSincronico(IdToolchain id,bool actualizar,std::string & mensajeOut,std::vector<std::string> * logOut=nullptr)` | Запускает установку, ожидает её завершения и возвращает, была ли она успешной, с итоговым сообщением в `mensajeOut` и, при необходимости, строками журнала в `logOut`. |
| `void cancelarTarea()` | Помечает все задачи на отмену. |
| `void cancelarTarea(IdToolchain id)` | Помечает задачу указанного toolchain на отмену. |
| `EstadoTarea estadoTarea(IdToolchain id) const` | Возвращает копию состояния задачи toolchain, прочитанную под mutex. |
| `std::vector<EstadoTarea> estadosTareas() const` | Возвращает состояние активных или завершённых задач. |
| `bool tieneTareaActiva(IdToolchain id) const` | Возвращает `true`, если для toolchain есть активная задача. |
| `bool tieneAlgunaTareaActiva() const` | Возвращает `true`, если есть хотя бы одна активная задача. |
| `std::size_t cantidadTareasActivas() const` | Возвращает количество активных задач. |
| `std::uint64_t espacioReservadoActivoMB() const` | Возвращает сумму места в МБ, зарезервированного активными задачами. |
| `bool lanzarEmulador(const std::string & avd=kNombreAvdPorDefecto,std::string * errorOut=nullptr)` | Запускает в фоне эмулятор с указанным виртуальным устройством, предварительно настраивая его `config.ini` (раздел данных 2048 МБ и включённый GPU) и перенаправляя вывод в журнал. Возвращает `false` с причиной в `errorOut`, если эмулятор не установлен. |
| `bool lanzarScrcpy(const std::string & serial=std::string (),std::string * errorOut=nullptr)` | Запускает scrcpy в фоне, при необходимости для устройства `serial` и с путём к `adb` в окружении. Возвращает `false` с причиной в `errorOut`, если он не установлен. |
| `bool desplegarApkEnDispositivo(const std::string & rutaApk,const std::string & packageName,const std::string & serial,std::string & mensajeOut)` | Устанавливает APK с помощью `adb install -r` на указанное устройство и, если задано имя пакета, запускает его `MainActivity`. Возвращает `false` с причиной в `mensajeOut`, если нет `adb`, APK не существует или установка не удалась. |
| `static std::string urlAndroidCmdlineTools()` | Возвращает URL загрузки Android Command-Line Tools для текущей платформы. |
| `static std::string urlGradlePortable()` | Возвращает URL загрузки Gradle 8.7. |
| `static std::string urlJdk17Portable()` | Возвращает URL загрузки JDK 17 от Adoptium для текущей платформы. |
| `static std::string urlKotlinPortable()` | Возвращает URL загрузки компилятора Kotlin 2.0.21. |
| `static std::string urlScrcpyPortable()` | Возвращает URL загрузки scrcpy 5.0.1 для текущей платформы. |
| `static std::size_t indiceDe(IdToolchain id)` | Возвращает индекс слота toolchain или 0, если он вне диапазона. |
| `void unirHilo(IdToolchain id)` | Ожидает завершения потока toolchain, если он существует, не удерживая mutex во время ожидания. |
| `void unirTodosLosHilos()` | Ожидает завершения всех потоков установки, не удерживая mutex во время ожидания. |
| `bool cancelado(IdToolchain id) const` | Возвращает `true`, если была запрошена отмена задачи toolchain. |
| `void registrarLog(IdToolchain id,const std::string & linea)` | Добавляет строку в журнал задачи в памяти, сохраняя последние 200. |
| `void registrarLogArchivo(IdToolchain id,const std::string & logPath,const std::string & linea)` | Добавляет строку в журнал в памяти и дописывает её в файл журнала, при необходимости создавая его папку. |
| `void iniciarArchivoLog(const std::string & logPath,IdToolchain id,bool actualizar)` | Дописывает в файл журнала заголовок с локальными датой и временем, типом операции и ключом toolchain. |
| `void actualizarProgreso(IdToolchain id,float p,const std::string & etapa)` | Под mutex обновляет прогресс, ограниченный [0, 1], и этап задачи. |
| `bool ejecutarReceta(IdToolchain id,bool actualizar,std::string & errorOut)` | Проверяет место на диске и выполняет установку, соответствующую toolchain. Возвращает `false` с причиной в `errorOut` для настольного toolchain, неизвестного toolchain или при недостатке места. |
| `bool instalarJdk17(IdToolchain origen,std::string & errorOut)` | Загружает и распаковывает JDK 17 в папку `jdk`, ожидая, если mutex удерживает другая установка JDK; если запрошена как предусловие и JDK уже доступен, ничего не делает. Возвращает `false` с причиной при отмене или ошибке загрузки либо распаковки. |
| `bool instalarAndroidExport(IdToolchain origen,bool actualizar,std::string & errorOut)` | Устанавливает toolchain Android: обеспечивает наличие JDK 17 и под mutex SDK загружает Command-Line Tools, если их нет, или обновляется и выполняет `sdkmanager` с платформой 34, build-tools, NDK, CMake и platform-tools (или `--update`); затем устанавливает Gradle 8.7. Возвращает `false` с причиной, если какой-либо шаг не удался. |
| `bool instalarKotlin(std::string & errorOut)` | Загружает и распаковывает компилятор Kotlin в папку `kotlin`. Возвращает `false` с причиной, если загрузка или распаковка не удалась. |
| `bool instalarRust(bool actualizar,std::string & errorOut)` | При обновлении выполняет `rustup update`; если это неприменимо или не удаётся, загружает официальный установщик rustup и запускает его со стабильным toolchain. Возвращает `false` с причиной, если установка не удалась. |
| `bool instalarAndroidEmulator(bool actualizar,std::string & errorOut)` | Устанавливает базу SDK, если её нет, выполняет `sdkmanager` с platform-tools, эмулятором и системным образом Android 34 под mutex SDK и создаёт через `avdmanager` виртуальное устройство по умолчанию, если оно не существует. Возвращает `false` с причиной, если какой-либо шаг не удался. |
| `bool instalarScrcpy(std::string & errorOut)` | Загружает и распаковывает scrcpy в папку `scrcpy`. Возвращает `false` с причиной, если загрузка или распаковка не удалась. |
| `bool descargarArchivo(IdToolchain id,const std::string & url,const std::string & destino,const std::string & logPath,std::string & errorOut)` | Скачивает `url` в `destino` с помощью `curl`, записывая прогресс в журнал; при неудаче удаляет частично загруженный файл. Возвращает `false` с причиной и концом журнала, если загрузка была отменена или не удалась. |
| `bool extraerArchivo(IdToolchain id,const std::string & archivo,const std::string & dirDestino,const std::string & logPath,std::string & errorOut)` | Распаковывает архив в `dirDestino` с помощью `unzip` или `tar` в зависимости от платформы и расширения. Возвращает `false` с причиной, если операция отменена или распаковка не удалась. |
| `bool ejecutarSdkManager(IdToolchain id,const std::vector<std::string> & paquetes,const std::string & logPath,std::string & errorOut)` | Принимает лицензии SDK и выполняет `sdkmanager` с указанными пакетами над управляемой папкой `android` с настроенными `ANDROID_HOME` и `JAVA_HOME`. Возвращает `false` с причиной, если операция отменена, нет `sdkmanager` или команда завершается ошибкой. |

### `struct GestorToolchains::EstadoTarea`

Состояние задачи установки toolchain: признаки активности или завершения, признак успеха, toolchain, прогресс от 0 до 1, текущий этап, итоговое сообщение и последние строки журнала.

### `struct GestorToolchains::SlotTarea`

Слот задачи для каждого toolchain: его состояние, атомарный флаг отмены, поток установки и зарезервированное место.

## [`Toolchains/GestorToolchains.cpp`](../../FunshiEngineGL/src/Toolchains/GestorToolchains.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `long pidActualToolchains()` | Возвращает идентификатор текущего процесса (`_getpid` в Windows, `getpid` в остальных системах). |
| `std::string buscarEjecutableEnPath(const std::vector<const char * > & nombres)` | Ищет в каждом каталоге переменной `PATH` первый файл с одним из заданных имён и возвращает его путь или пустую строку, если не находит. |
| `std::string buscarBinarioRecursivo(const fs::path & raiz,const std::vector<const char * > & nombres,int maxProfundidad=3)` | Ищет файл с одним из имён в `raiz` или в её папке `bin`, а если не находит — рекурсивно в её подпапках до `maxProfundidad` уровней; возвращает путь или пустую строку. |
| `std::string leerTextoArchivo(const fs::path & p)` | Возвращает всё содержимое текстового файла или пустую строку, если его не удаётся открыть. |
| `EstadoToolchain resumirEstado(const std::vector<SubDependenciaToolchain> & subs)` | Сводит состояние по обязательным подзависимостям: `Listo`, если установлены все (или их нет), `NoInstalado`, если не установлено ни одной, и `Incompleto` в остальных случаях. |
| `bool tieneImagenSistemaAndroid34(const std::string & sdk)` | Возвращает `true`, если SDK содержит системный образ Android 34 `google_apis` x86_64. |
| `std::string buscarAndroidSdk(const fs::path & tcRoot)` | Возвращает управляемую папку `android` внутри `tcRoot`, если она содержит платформы или инструменты SDK; иначе — корень SDK, обнаруженный `ExportadorAndroid`. |
| `std::string buscarNdkEn(const fs::path & sdk)` | Возвращает папку самой высокой по алфавиту версии внутри папки `ndk` SDK или пустую строку, если версий нет. |
| `std::string buscarJdk(const fs::path & tcRoot)` | Ищет `javac` в управляемой папке `jdk`, затем в `JAVA_HOME` и, наконец, в `PATH`; возвращает его путь или пустую строку. |
| `std::string buscarGradle(const fs::path & tcRoot)` | Ищет исполняемый файл Gradle в управляемой папке `gradle`, а затем в `PATH`; возвращает его путь или пустую строку. |

## [`Toolchains/InstaladorToolchains.cpp`](../../FunshiEngineGL/src/Toolchains/InstaladorToolchains.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::string leerLogFinal(const fs::path & p)` | Возвращает последние 1200 символов файла журнала или пустую строку, если его не удаётся открыть. |
| `std::string detectarJdkGestionado(const fs::path & tcRoot)` | Возвращает папку управляемого JDK внутри `jdk` (или его первой подпапки), содержащую `bin/javac`, или пустую строку, если её не существует. |
