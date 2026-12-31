# Справочник API — Exportador

[Español](Exportador.md) · [English](Exportador.en.md) · [Português](Exportador.pt.md) · **Русский** · [Deutsch](Exportador.de.md) · [日本語](Exportador.ja.md)

Экспорт проектов редактора как самостоятельных игр для Linux, Windows (нативно или кросс-компиляцией с MinGW) и Android. Генерирует и компилирует проект CMake или Gradle с runtime движка, обнаруживает и предкомпилирует скрипты проекта, копирует сцены, ассеты и зависимости, применяет иконку и цифровую подпись и записывает манифест `JuegoExportado.json`, с которым запускается игра.

Каждый файл `FunshiEngineGL/src/` приводится со своими классами, структурами, объединениями и перечислениями; под каждым типом — таблица со всеми его функциями-членами. Функции, не принадлежащие типу (свободные, уровня пространства имён или внутренние для файла), перечислены в конце каждого файла.

## [`Exportador/ConfigJuegoExportado.h`](../../FunshiEngineGL/src/Exportador/ConfigJuegoExportado.h)

### `struct ConfigJuegoExportado::Datos`

Содержимое манифеста `JuegoExportado.json`, сопровождающего экспортированный исполняемый файл: имя проекта, признак запуска в игровом режиме, размерность проекта (2D или 3D), идентификатор начальной активной камеры (-1 для автоматического выбора) и необязательный путь к значку относительно исполняемого файла.

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline std::string rutaPorDefecto(const std::string & dirEjecutable)` | Возвращает путь к `JuegoExportado.json` внутри указанной папки исполняемого файла, добавляя завершающий разделитель, если его нет. |
| `inline bool leer(const std::string & ruta,Datos & datos)` | Считывает манифест из `ruta` в `datos`; если отсутствуют `modoJuego`, `dimension` или `camaraActivaId`, использует `true`, 3D и -1. Возвращает `false`, если файл не существует, не является допустимым объектом JSON или не содержит непустого имени проекта. |
| `inline bool leer(const std::string & ruta,std::string & proyecto,bool & modoJuego)` | Считывает манифест и возвращает в выходных параметрах только имя проекта и игровой режим. Возвращает `false` в тех же случаях, что и версия, принимающая `Datos`. |
| `inline bool escribir(const std::string & ruta,const Datos & datos)` | Записывает манифест в `ruta` как JSON с отступами (проект, игровой режим, размерность, активная камера и иконка, если она есть). Возвращает `false`, если проект пуст или файл не удаётся записать. |
| `inline bool escribir(const std::string & ruta,const std::string & proyecto,bool modoJuego)` | Записывает манифест с указанными проектом и игровым режимом и остальными полями по умолчанию. Возвращает `false`, если проект пуст или записать не удаётся. |

## [`Exportador/DescubrimientoScripts.h`](../../FunshiEngineGL/src/Exportador/DescubrimientoScripts.h)

### `struct ScriptDescubierto`

Скрипт проекта, обнаруженный для экспорта: абсолютный и относительный пути к исходнику, класс, язык (`cpp`, `java`, `kotlin` или `rust`) и имя цели CMake, с которой он компилируется.

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::string nombreTargetSeguro(const std::string & rutaRelativa,const std::string & clase)` | Генерирует допустимое и детерминированное имя target CMake для пары (относительный путь, класс): `funshi_script_`, за которым следуют шестнадцатеричный хеш FNV-1a нормализованного пути и класса и очищенное имя файла. |
| `void extraerReferenciasBinarias(const std::string & rutaArchivo,std::vector<std::pair<std::string,std::string>> & salida)` | Читает двоичный файл сцены (`.db`) или префаба и добавляет в `salida` пары (относительный путь, класс) для каждого найденного компонента Script, ища двоичный маркер скрипта и проверяя версию, длины, печатные символы и поддерживаемое расширение. Работает только на чтение и ничего не делает, если файл не открывается или слишком мал. |
| `std::vector<ScriptDescubierto> descubrirEnProyecto(const std::string & dirSrcProyecto,const std::string & dirBinariosEscenas)` | Обнаруживает скрипты проекта, объединяя ссылки из двоичных сцен и префабов с исходниками в `Scripts/` (и теми, на которые есть ссылки в других папках `src`). Возвращает детерминированную запись для каждой пары (путь, класс), используя имя файла в качестве класса, если ни один компонент на него не ссылается; возвращает пустой список, если папка проекта не существует. |
| `std::string generarBloqueCMakeScriptsCpp(const std::vector<ScriptDescubierto> & scripts,const std::string & engineSrcNorm,const std::string & dirSrcProyectoNorm,bool objetivoWindows)` | Генерирует блок CMake, компилирующий каждый обнаруженный скрипт C++ как библиотеку `MODULE` в `scripts_bin_cpp/` с C++17, путями включения движка и проекта, определением `FUNSHI_NOMBRE_CLASE` и агрегирующим target `funshi_scripts_export`. Возвращает пустую строку, если скриптов C++ нет. |

## [`Exportador/DescubrimientoScripts.cpp`](../../FunshiEngineGL/src/Exportador/DescubrimientoScripts.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::string aMinusculas(std::string s)` | Возвращает копию `s`, в которой каждый символ ASCII переведён в нижний регистр. |
| `std::string lenguajePorExtension(const std::string & ext)` | Возвращает язык скрипта по его расширению без учёта регистра: `"cpp"` для `.cpp`, `.cc` и `.cxx`, `"java"`, `"kotlin"` для `.kt`, `"rust"` для `.rs` или пустую строку, если это не поддерживаемый скрипт. |
| `std::string sanitizarIdentificador(const std::string & texto)` | Преобразует текст в допустимый идентификатор, заменяя на `_` каждый символ, не являющийся буквенно-цифровым или `_`, и добавляет в начало `_`, если результат пуст или начинается с цифры. |
| `std::string escaparCMake(std::string ruta)` | Подготавливает путь для записи в кавычках в CMake: преобразует обратные косые черты в прямые и экранирует `"` и `$` обратной косой чертой. |
| `std::uint32_t fnv1a32(const std::string & texto)` | Вычисляет 32-битный хэш FNV-1a текста. |
| `bool esCadenaImprimible(const char * datos,std::size_t len)` | Указывает, являются ли `len` байт из `datos` печатными символами (без управляющих символов и DEL). |
| `template<typename T> bool leerValor(const std::vector<char> & buf,std::size_t & pos,T & out)` | Копирует `sizeof(T)` байт буфера начиная с `pos` в `out` и продвигает `pos`. Возвращает `false`, если оставшихся байт недостаточно. |
| `void escanearArbolBinarios(const fs::path & raiz,const std::string & extensionEsperada,std::vector<std::pair<std::string,std::string>> & refs)` | Рекурсивно обходит `raiz` и для каждого обычного файла с ожидаемым расширением добавляет в `refs` ссылки (путь, класс) на скрипты, найденные с помощью `extraerReferenciasBinarias`; ничего не делает, если `raiz` не является каталогом. |

## [`Exportador/EstadoExportacion.h`](../../FunshiEngineGL/src/Exportador/EstadoExportacion.h)

### `class EstadoExportacion`

Состояние диалога экспорта, проходящего фазы настройки, выполнения экспорта и результата. Хранит прогресс, текущий этап, последнюю строку журнала или итоговое сообщение и результат (ещё нет результата, успех или ошибка), чтобы интерфейс мог их отобразить.

| Функция | Описание |
|---|---|
| `void iniciar()` | Начинает экспорт: переходит в фазу `Exportando`, сбрасывает результат к начальному значению без результата, устанавливает прогресс в 0, этап в "Iniciando..." и очищает сообщение. |
| `void registrarProgreso(float progreso,const std::string & etapa)` | Регистрирует прогресс (от 0 до 1) и, если он не пуст, текущий этап. |
| `void registrarLog(const std::string & mensaje)` | Сохраняет строку журнала экспортёра как видимое сообщение, заменяя предыдущую. |
| `void finalizar(bool exito,const std::string & mensaje)` | Переходит в фазу `Resultado` с успехом или ошибкой: при успехе устанавливает прогресс в 1 и этап "Completado", при ошибке — этап "Error" и сохраняет сообщение, если оно не пустое. |
| `void reiniciar()` | Возвращается к фазе настройки и отбрасывает прогресс, этап, сообщение и результат. |
| `Fase fase() const` | Возвращает текущую фазу. |
| `Resultado resultado() const` | Возвращает результат экспорта. |
| `bool exportando() const` | Указывает, выполняется ли экспорт. |
| `bool terminado() const` | Указывает, завершился ли экспорт и находится ли он в фазе результата. |
| `bool hayMensaje() const` | Сообщает, есть ли сообщение для отображения. |
| `const std::string & mensaje() const` | Возвращает текущее сообщение: последнюю строку журнала или итоговое сообщение. |
| `float progreso() const` | Возвращает прогресс экспорта от 0 до 1. |
| `const std::string & etapa() const` | Возвращает текст текущего этапа. |

### `enum EstadoExportacion::Fase`

Фаза диалога экспорта: `Configuracion` (форма), `Exportando` (выполняется) и `Resultado` (завершена, с итоговым сообщением).

### `enum EstadoExportacion::Resultado`

Результат экспорта: `Exito`, `Error` или начальное значение, указывающее, что результата ещё нет.

## [`Exportador/ExportadorAndroid.h`](../../FunshiEngineGL/src/Exportador/ExportadorAndroid.h)

### `struct ConfigAndroidExportacion`

Параметры экспорта для Android: имя пакета, код и имя версии, минимальный и целевой SDK, ABI, ориентация, сборка debug или release, APK или AAB, необязательное развёртывание на устройство через adb, генерация только проекта Gradle, значок лаунчера и подпись с помощью keystore.

### `struct EntornoAndroid`

Обнаруженные пути среды сборки Android: корень SDK, корень NDK и исполняемый файл Gradle.

| Функция | Описание |
|---|---|
| `bool tieneSdk() const` | Указывает, обнаружен ли Android SDK. |
| `bool tieneNdk() const` | Указывает, обнаружен ли Android NDK. |
| `bool tieneGradle() const` | Указывает, обнаружен ли исполняемый файл Gradle. |
| `bool listoParaCompilarApk() const` | Сообщает, доступны ли SDK, NDK и Gradle, необходимые для локальной сборки APK. |

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `EntornoAndroid detectarEntorno()` | Обнаруживает окружение Android, ища SDK в `Toolchains/android` движка, в `ANDROID_SDK_ROOT` или `ANDROID_HOME` и в папке пользователя `Android/Sdk`; NDK — внутри SDK или в `ANDROID_NDK_HOME` или `ANDROID_NDK_ROOT`; Gradle — в `Toolchains/gradle` или в `PATH`. Возвращает найденные пути, пустые, если они отсутствуют. |
| `bool validarPackageName(const std::string & pkg)` | Проверяет, что имя пакета состоит как минимум из двух сегментов, разделённых точками, и что каждый является допустимым идентификатором Java (начинается с буквы или `_` и содержит только буквенно-цифровые символы или `_`). |
| `std::string buscarApkGenerado(const std::string & directorioSalida,bool preferirDebug=true)` | Ищет сгенерированный `.apk` в `app/build/outputs/apk` проекта Gradle, сначала проверяя пути debug или release согласно `preferirDebug`, а затем любой `.apk` в папке. Возвращает его путь или пустую строку. |
| `bool generarProyectoGradle(const std::string & nombreProyecto,const std::string & nombreApp,const std::string & directorioSalida,const std::string & raizEngine,const ConfigAndroidExportacion & cfg,const std::function<void (const std::string &)> & logFn,std::string & errorOut)` | Генерирует в `directorioSalida` полный проект Android: файлы Gradle, свойства, необязательные подпись и иконку, `AndroidManifest.xml`, `MainActivity.kt` с `GameActivity` и мостом WebView, `CMakeLists.txt` для NDK, а также копирует сцены, конфигурацию ввода и производительности, ассеты, скрипты, манифест игры и индекс ассетов. Возвращает `false` с причиной в `errorOut`, если пакет недопустим или файлы не удаётся создать. |
| `bool exportar(const std::string & nombreProyecto,const std::string & nombreApp,const std::string & directorioSalida,const std::string & raizEngine,const ConfigAndroidExportacion & cfg,const std::string & rutaLog,const std::function<void (const std::string &)> & logFn,const std::function<void (float,const std::string &)> & progresoFn,std::string & errorOut)` | Выполняет экспорт для Android: генерирует проект Gradle и, если не запрошен только проект и в окружении есть SDK, NDK и Gradle, запускает соответствующую задачу Gradle (`assembleDebug`, `assembleRelease` или `bundleRelease`) и при необходимости устанавливает и открывает APK на устройстве. Сообщает о ходе выполнения через callback-функции и возвращает `false` с причиной в `errorOut`, если какой-либо шаг не удался. |

## [`Exportador/ExportadorAndroid.cpp`](../../FunshiEngineGL/src/Exportador/ExportadorAndroid.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::string escaparRutaCMake(const std::string & ruta)` | Возвращает путь с обратными косыми чертами, заменёнными прямыми, для использования в CMake. |
| `bool escribirArchivo(const fs::path & ruta,const std::string & contenido)` | Записывает `contenido` в `ruta` в двоичном режиме, создавая родительские папки. Возвращает `true`, если запись прошла успешно. |
| `std::string rutaPaqueteJava(const std::string & pkg)` | Преобразует имя Java-пакета (`com.ejemplo.juego`) в путь к папкам, заменяя точки на `/`. |
| `std::string buscarNdkEnSdk(const fs::path & sdk)` | Ищет внутри `<sdk>/ndk` установленные версии NDK и возвращает путь к последней по алфавиту или пустую строку, если их нет. |
| `std::string buscarGradleEnPath()` | Ищет исполняемый файл Gradle в папках переменной `PATH` (`gradle.bat`, `gradle.cmd` или `gradle.exe` в Windows и `gradle` в других системах) и возвращает его путь или пустую строку. |
| `std::string buscarGradleEnDir(const fs::path & raiz)` | Ищет исполняемый файл Gradle в `<raiz>/bin` или, если его там нет, в `bin` самой новой по алфавиту подпапки. Возвращает его путь или пустую строку. |
| `std::string buscarJdkEnDir(const fs::path & raiz)` | Возвращает папку JDK (содержащую `bin/javac`), являющуюся `raiz` или одной из её непосредственных подпапок, или пустую строку, если она не найдена. |
| `std::string buscarJdkCompatibleGradle()` | Ищет JDK, совместимый с Gradle: сначала управляемый движком в `Toolchains/jdk`, а вне Windows — стандартные системные пути JDK 17 и 21. Возвращает папку JDK или пустую строку. |
| `std::string orientacionManifest(const std::string & orientacion)` | Переводит настроенную ориентацию в значение `screenOrientation` манифеста Android: `"portrait"`, `"fullSensor"` для `"sensor"` и `"sensorLandscape"` во всех остальных случаях. |

## [`Exportador/ExportarEscenas.h`](../../FunshiEngineGL/src/Exportador/ExportarEscenas.h)

### `struct ExportarEscenas::Resultado`

Результат копирования сцен в экспорт: количество скопированных сцен и активная камера начальной сцены (-1, если неизвестна).

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool copiar(const std::string & nombreProyecto,const std::string & carpetaScenes,const std::function<void (const std::string &)> & log,Resultado & out,std::string & error)` | Копирует каждую сохранённую сцену проекта в `<carpetaScenes>/<id>/` (`Scene.db` и папку `SceneDir`) и записывает экспортированный индекс сцен с их активными камерами. Несохранённые сцены пропускаются с предупреждением; возвращает `false` с причиной в `error`, если у начальной сцены нет файлов или какое-либо копирование или запись не удаётся. |

## [`Exportador/ExportarEscenas.cpp`](../../FunshiEngineGL/src/Exportador/ExportarEscenas.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::map<std::string,int> camarasDelProyecto(const std::string & nombreProyecto)` | Возвращает по сохранённой конфигурации проекта активную камеру каждой сцены по идентификатору, используя для открытой сцены её собственные поля. |

## [`Exportador/GameExporter.h`](../../FunshiEngineGL/src/Exportador/GameExporter.h)

### `class GameExporter`

Экспортёр автономных игр: в зависимости от платформы генерирует проект CMake (с постоянным кэшем), компилирует среду выполнения движка, игру и её скрипты C++ и упаковывает исполняемый файл, ассеты, сцены, зависимости, значок, подпись и манифест в выходную папку; для Android делегирует `ExportadorAndroid`. Выполняется в пуле потоков движка или в собственном потоке и сообщает о ходе работы через callback-и.

| Функция | Описание |
|---|---|
| `static std::vector<Plataforma> plataformasDisponibles()` | Возвращает платформы, на которые можно экспортировать из текущей системы: Windows и Android в Windows; Linux, Windows (кросс-компиляция с MinGW) и Android в остальных системах. |
| `static const char * etiquetaPlataforma(Plataforma plataforma)` | Возвращает метку платформы для меню диалога, локализованную для Linux и Windows в зависимости от хост-системы. |
| `explicit GameExporter(const Config & cfg)` | Конструктор: копирует конфигурацию и дополняет имя проекта по его пути или путь по имени, если одно из них отсутствует. |
| `~GameExporter()` | Деструктор: ожидает завершения текущего экспорта, либо присоединяя его собственный поток, либо ожидая на условной переменной, если экспорт выполняется в пуле потоков. |
| `void iniciar()` | Запускает экспорт в фоне, не блокируя редактор: ждёт завершения предыдущего экспорта, сбрасывает состояние и ставит `runExportacion` в очередь пула потоков, если он настроен (завершая с ошибкой, если пул не принимает задачу), или выполняет его в собственном потоке. |
| `bool haTerminado() const` | Сообщает, завершился ли экспорт; используется для запроса состояния из редактора. |
| `std::string mensajeFinal() const` | Возвращает итоговое сообщение экспорта, пустое до его завершения; захватывает mutex состояния. |
| `void setMotorHilos(MotorHilos * motor)` | Назначает пул потоков движка, в котором выполняется экспорт; без пула используется собственный поток. |
| `static std::vector<std::string> directoriosDeDependencias(const std::string & buildDir,bool windows)` | Возвращает папки для поиска DLL игры: папку компилятора, которым был собран движок, записи `PATH`, каталог сборки и типичные библиотеки Linux. |
| `static bool esDllDelSistema(const std::string & dll)` | Указывает, является ли DLL частью Windows (список системных библиотек, `opengl32.dll`, `dbghelp.dll` и наборы `api-ms-win-*`) и поэтому не копируется; сравнивает без учёта регистра. |
| `static std::string buscarDependencia(const std::vector<std::string> & directorios,const std::string & dll)` | Возвращает первый путь среди указанных папок, где существует DLL, или пустую строку, если она не найдена. |
| `static std::vector<std::pair<std::string,std::string>> cierreDeDependencias(const std::string & rutaEjecutable,const BuscadorDll & buscador)` | Вычисляет замыкание зависимостей исполняемого файла: читает его импорты PE и рекурсивно импорты каждой найденной DLL, пропуская системные и повторяющиеся. Возвращает пары (имя DLL, исходный путь) с пустым путём, если DLL не найдена. |
| `static std::string rutaLogExportacion()` | Резервирует и возвращает путь к файлу трассировки этого экспорта (`Exportacion_<fechaUTC>.log`, с числовым суффиксом, если он уже существует) в папке журналов движка, создавая его пустым. Возвращает пустую строку, если не удаётся создать ни одну папку. |
| `static std::string directorioBuildTemporal()` | Создаёт и возвращает уникальный каталог сборки `funshi_export_<fechaUTC>_<n>` во временной папке системы, резервируя его атомарным созданием. |
| `void runExportacion()` | Выполняет `runExportacionInterna`, перехватывая любое исключение, и, если оно возникает, завершает экспорт с сообщением об ошибке. |
| `void runExportacionInterna()` | Выполняет экспорт: создаёт трассировку, проверяет иконку и подпись, а для Android делегирует `ExportadorAndroid::exportar`; для настольных систем обнаруживает скрипты, подготавливает кеш сборки, генерирует проект CMake, компилирует runtime и игру, копирует ассеты и зависимости и упаковывает дистрибутив, сообщая о прогрессе и вызывая `finalizar` с результатом. |
| `bool generarProyectoCMake(const std::string & buildDir)` | Записывает в `buildDir` файл `CMakeLists.txt` игры (только если он изменился) на основе шаблона с runtime движка в Release, параметрами Java, веб-интерфейса и CEF, исполняемым файлом с иконкой и скриптами C++, а также файл toolchain MinGW при кросс-компиляции для Windows. Возвращает `false`, если не находит корень движка или не может выполнить запись. |
| `bool compilarEngineRuntime(const std::string & buildDir)` | Конфигурирует проект с помощью CMake (с Ninja и ccache, если они доступны и кэш новый, и с toolchain MinGW при кросс-компиляции) и собирает target `funshi_engine`, направляя вывод в трассировку. Возвращает `true`, если оба процесса завершаются успешно. |
| `bool compilarJuego(const std::string & buildDir)` | Собирает target исполняемого файла игры и, если есть скрипты C++, target `funshi_scripts_export`, параллельно и с выводом в трассировку. Возвращает `false`, если сборка не удалась. |
| `bool copiarAssetsYDependencias(const std::string & buildDir)` | Копирует в выходную папку всё необходимое для игры: сцены, `InputActions.json`, `Rendimiento.json`, ассеты проекта инкрементально, шрифт текста Canvas с его лицензией, runtime-зависимости и, если используются скрипты Kotlin, стандартную библиотеку Kotlin. Возвращает `false`, если копирование сцен или ассетов не удалось. |
| `bool copiarDependenciasRuntime(const std::string & buildDir)` | Копирует библиотеки, необходимые игре: в Windows — замыкание зависимостей исполняемого файла и скриптов C++ рядом с `.exe`, а в Linux — фиксированный набор `.so` в `lib/`. Сообщает в трассировке о тех, которые не найдены или не могут быть скопированы, и возвращает `true`. |
| `bool empaquetarScriptsPrecompilados(const std::string & buildDir)` | Копирует бинарные файлы предкомпилированных скриптов C++ в `scripts_bin/cpp/` выходной папки и записывает манифест предкомпилированных скриптов с версией runtime и платформой. Возвращает `false`, если какой-либо бинарный файл отсутствует или копирование либо запись не удались. |
| `bool empaquetarDistribucion(const std::string & buildDir)` | Копирует исполняемый файл в выходную папку (удаляя символы с помощью `strip` в Linux), упаковывает предкомпилированные скрипты, копирует иконку и генерирует ярлык `.desktop` в Linux, подписывает исполняемый файл, если это включено, и записывает `JuegoExportado.json` с размерностью и камерой начальной сцены. Возвращает `false`, если какой-либо обязательный шаг не удался. |
| `std::string obtenerExtensionEjecutable() const` | Возвращает имя файла исполняемого файла игры с `.exe`, если платформа — Windows. |
| `void log(const std::string & msg)` | Регистрирует сообщение экспорта: отправляет его в callback `onLog`, печатает в стандартный вывод и добавляет в файл трассировки, если он существует. |
| `void progreso(float p,const std::string & etapa)` | Сообщает прогресс и текущий этап в callback `onProgreso`, если он есть. |
| `void finalizar(bool ok,const std::string & msg)` | Завершает экспорт: сохраняет успех и итоговое сообщение (с путём к трассировке), помечает экспорт как завершённый, вызывает `onFinalizado`, помечает экспорт как невыполняющийся и уведомляет ожидающих на условной переменной. |

### `enum GameExporter::Plataforma`

Целевая платформа экспорта: `Linux`, `Windows` или `Android`.

### `struct GameExporter::Config`

Конфигурация экспорта: путь и имя проекта, имя исполняемого файла и экспортированной папки, платформа, выходной каталог, значок, подпись, параметры Android и callback-и журнала, прогресса и завершения.

## [`Exportador/GameExporter.cpp`](../../FunshiEngineGL/src/Exportador/GameExporter.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool hostEsWindows()` | Сообщает, скомпилирован ли движок для Windows, то есть для хост-системы, на которой он выполняется. |
| `std::string raizDelEngine()` | Возвращает корень исходников движка для проекта экспорта: заданный при сборке (`FUNSHI_ENGINE_SOURCE_DIR`), если он содержит `CMakeLists.txt`, или иначе найденный `RaizEngine::buscar` при подъёме от папки исполняемого файла, с прямыми косыми чертами. |
| `bool proyectoUsaInterfazHtml(const std::string & nombreProyecto)` | Сообщает, содержит ли папка `src` проекта какой-либо файл `.html` или `.htm`, то есть использует ли игра HTML-интерфейсы. |
| `void copiarRuntimeCef(const std::string & salida)` | Копирует в выходную папку файлы runtime CEF, находящиеся рядом с исполняемым файлом редактора (библиотеки, данные и пакеты ресурсов), и папку `locales`. |
| `bool copiarArchivoIncremental(const fs::path & src,const fs::path & dst,std::error_code & ec)` | Копирует `src` в `dst`, только если место назначения не существует или отличается размером или датой изменения, создавая папки и сохраняя исходную дату. Возвращает `false`, если копирование не удалось. |
| `bool esNombreExcluidoExport(const std::string & nombre,bool omitirScriptsDir)` | Указывает, должен ли файл или папка исключаться из экспорта: пустые имена, `.git`, `.svn`, `.DS_Store`, папки симуляции, файлы `.tmp` и `.bak`, а также `Scripts`, если `omitirScriptsDir` равен `true`. |
| `bool copiarArbolIncremental(const fs::path & raizSrc,const fs::path & raizDst,bool omitirScriptsDir,std::string & errorOut)` | Инкрементально копирует дерево `raizSrc` в `raizDst`, пропуская исключённые имена (папку `Scripts` только на первом уровне, если это запрошено). Возвращает `true`, если источника нет или все файлы скопированы, и `false` с причиной в `errorOut`, если копирование не удалось. |
| `bool escribirSiCambio(const fs::path & ruta,const std::string & contenido)` | Записывает `contenido` в `ruta`, только если файл не существует или его содержимое отличается, чтобы не изменять его дату модификации. Возвращает `false`, если записать не удаётся. |
| `bool existeHerramientaEnPath(const char * nombre)` | Указывает, существует ли исполняемый файл с этим именем (или с `.exe` в Windows) в какой-либо папке `PATH`. |
| `std::string flagParalelismoBuild()` | Возвращает параметр `-j<n>` для параллельной компиляции с числом заданий, равным числу аппаратных потоков (не менее 1). |
| `std::string directorioBuildPersistente(GameExporter::Plataforma plataforma,bool usaHtml,bool habilitarCef,bool usaJava)` | Возвращает папку постоянного кэша сборки внутри `CacheExportacion`, имя которой сочетает платформу и признаки использования веб-интерфейсов, CEF и Java. |
| `void reemplazarTodo(std::string & texto,const std::string & busqueda,const std::string & reemplazo)` | Заменяет в `texto` все вхождения `busqueda` на `reemplazo`; ничего не делает, если `busqueda` пуст. |

## [`Exportador/IconoYFirmaExportacion.h`](../../FunshiEngineGL/src/Exportador/IconoYFirmaExportacion.h)

### `struct ConfigIconoExportacion`

Конфигурация значка экспортированной игры: путь к изображению `.png`, `.ico`, `.jpg` или `.bmp` (пустой, чтобы не использовать значок). В Windows встраивается в `.exe`, в Linux копируется рядом с бинарным файлом вместе с ярлыком `.desktop`, а в Android устанавливается в ресурсы `mipmap`.

### `struct ConfigFirmaExportacion`

Конфигурация цифровой подписи экспортированной игры: в Windows — сертификат PKCS#12 с паролем и сервер меток времени для Authenticode, в Linux — ключ GPG для отсоединённой подписи, в Android — keystore с паролями и псевдонимом для подписи release.

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool validarIcono(const ConfigIconoExportacion & icono,bool esAndroid,std::string & errorOut)` | Проверяет иконку: пустой путь допустим; иначе файл должен существовать и быть читаемым PNG в Android или допустимым `.ico` либо читаемым изображением на настольных платформах. Возвращает `false` с причиной в `errorOut`, если требование не выполнено. |
| `bool validarFirma(bool esWindows,bool esAndroid,const ConfigFirmaExportacion & firma,std::string & errorOut)` | Проверяет конфигурацию подписи, если она включена: в Android требует существующий keystore и псевдоним, в Windows — существующий сертификат, а в Linux ничего не требует. Возвращает `false` с причиной в `errorOut`, если чего-то не хватает. |
| `bool esArchivoIcoValido(const std::string & ruta)` | Указывает, начинается ли файл с допустимого заголовка иконки Windows (зарезервированное поле 0, тип 1 и хотя бы одно изображение). |
| `bool generarArchivoIco(const std::string & rutaOrigen,const std::string & rutaDestinoIco,std::string & errorOut)` | Генерирует 32-битный BGRA-файл Windows `.ico` из изображения, масштабируя его так, чтобы он не превышал 256 × 256, или копирует файл, если это уже допустимый `.ico`. Возвращает `false` с причиной в `errorOut`, если изображение не существует, не загружается или результат невозможно записать. |
| `bool generarArchivoRcIcono(const std::string & nombreArchivoIco,const std::string & rutaRcDestino,std::string & errorOut)` | Записывает файл ресурсов Windows (`.rc`), связывающий указанную иконку с исполняемым файлом. Возвращает `false` с причиной в `errorOut`, если не удаётся создать файл. |
| `bool escribirLanzadorLinuxDesktop(const std::string & directorioSalida,const std::string & nombreApp,const std::string & nombreEjecutable,const std::string & nombreArchivoIcono,std::string & errorOut)` | Записывает в выходную папку ярлык `<ejecutable>.desktop` с именем приложения, абсолютными путями к бинарному файлу, рабочей папке и иконке и даёт ему права на выполнение. Возвращает `false` с причиной в `errorOut`, если записать его не удаётся. |
| `bool instalarIconoAndroid(const std::string & rutaIconoPng,const std::string & directorioRes,std::string & errorOut)` | Копирует PNG-иконку как `ic_launcher.png` и `ic_launcher_round.png` в каждую папку плотности `mipmap-*` внутри `directorioRes`. Возвращает `false` с причиной в `errorOut`, если иконка не существует или какое-либо копирование не удалось. |
| `bool firmarEjecutableWindows(const std::string & rutaExe,const ConfigFirmaExportacion & firma,const std::string & rutaLog,std::string & errorOut)` | Подписывает исполняемый файл Windows с помощью Authenticode, используя `signtool` в Windows или `osslsigncode` в других системах (над временным файлом, который затем заменяет оригинал), с настроенными сертификатом, паролем и меткой времени. Возвращает `false` с причиной в `errorOut`, если подпись недопустима, отсутствует инструмент или процесс завершается ошибкой. |
| `bool firmarEjecutableLinux(const std::string & rutaExe,const ConfigFirmaExportacion & firma,const std::string & rutaLog,std::string & errorOut)` | Подписывает исполняемый файл Linux, записывая `<exe>.sha256` с его дайджестом SHA-256 и `<exe>.asc` с отделённой подписью GPG, используя настроенный ключ или ключ по умолчанию. Возвращает `false` с причиной в `errorOut`, если отсутствует исполняемый файл или `gpg` либо какой-либо шаг не удался. |
| `bool calcularSha256Archivo(const std::string & rutaArchivo,std::string & hexOut,std::string & errorOut)` | Вычисляет SHA-256 файла, читая его блоками по 8 КиБ, и возвращает его в `hexOut` в шестнадцатеричном виде в нижнем регистре. Возвращает `false` с причиной в `errorOut`, если файл не удаётся открыть. |

## [`Exportador/IconoYFirmaExportacion.cpp`](../../FunshiEngineGL/src/Exportador/IconoYFirmaExportacion.cpp)

### `class IconoYFirmaExportacion::(анонимное)::Sha256`

Реализация SHA-256 (FIPS 180-4), обрабатывающая данные блоками по 64 байта и выдающая дайджест в шестнадцатеричном виде; используется для создания файлов `.sha256` без внешних инструментов.

| Функция | Описание |
|---|---|
| `void actualizar(const std::uint8_t * datos,std::size_t largo)` | Добавляет байты к текущему блоку и сжимает каждый полный блок из 64 байт, обновляя общее число обработанных битов. |
| `std::string finalizarHex()` | Применяет финальное дополнение с общей длиной в битах, сжимает последние блоки и возвращает 256-битный дайджест в виде 64 шестнадцатеричных символов в нижнем регистре. |
| `static std::uint32_t rotr(std::uint32_t x,std::uint32_t n)` | Возвращает `x`, циклически сдвинутый на `n` бит вправо. |
| `void comprimir(const std::uint8_t * b)` | Применяет функцию сжатия SHA-256 к блоку из 64 байтов: расширяет блок до 64 слов, выполняет 64 раунда и прибавляет результат к состоянию. |

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::string extensionMinusculas(const std::string & ruta)` | Возвращает расширение пути в нижнем регистре, включая точку. |
| `void escribirU16LE(std::vector<std::uint8_t> & out,std::uint16_t v)` | Добавляет в вектор 16-битное целое в little-endian. |
| `void escribirU32LE(std::vector<std::uint8_t> & out,std::uint32_t v)` | Добавляет в вектор 32-битное целое в little-endian. |
| `std::string buscarEnPath(const std::vector<std::string> & nombres)` | Ищет в папках `PATH` первый файл, совпадающий с одним из указанных имён, и возвращает его путь или пустую строку. |

## [`Exportador/ImportacionesPE.h`](../../FunshiEngineGL/src/Exportador/ImportacionesPE.h)

### `class ImportacionesPE`

Читатель таблицы импорта исполняемого файла PE Windows, получающий имена DLL, от которых он зависит, чтобы экспортёр скопировал их вместе с игрой. Только читает файл и не зависит от платформы.

| Функция | Описание |
|---|---|
| `static std::vector<std::string> leer(const std::string & rutaEjecutable)` | Считывает весь файл и возвращает имена импортируемых им DLL без повторов и в порядке следования в файле; возвращает пустой список, если файл не удаётся прочитать. |
| `static std::vector<std::string> leer(const std::vector<unsigned char> & datos)` | Разбирает байты исполняемого файла PE32 или PE32+ (заголовки DOS, PE и необязательный, секции и дескрипторы импорта) и возвращает имена импортируемых DLL без повторов. Возвращает пустой список, если это не допустимый PE или у него нет таблицы импорта. |

## [`Exportador/ImportacionesPE.cpp`](../../FunshiEngineGL/src/Exportador/ImportacionesPE.cpp)

### `struct (анонимное)::Seccion`

Секция исполняемого файла PE с её виртуальными адресом и размером и позицией и размером в файле, используемая для преобразования виртуальных адресов в смещения.

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::uint16_t leerU16(const std::vector<unsigned char> & datos,std::size_t offset,bool & ok)` | Считывает 16-битное целое little-endian по `offset`; при выходе за пределы буфера устанавливает `ok` в `false` и возвращает 0. |
| `std::uint32_t leerU32(const std::vector<unsigned char> & datos,std::size_t offset,bool & ok)` | Считывает 32-битное целое little-endian по `offset`; при выходе за пределы буфера устанавливает `ok` в `false` и возвращает 0. |
| `bool rvaAOficio(const std::vector<Seccion> & secciones,std::uint32_t rva,std::size_t & offset)` | Преобразует относительный виртуальный адрес (RVA) в смещение в файле с помощью содержащей его секции. Возвращает `false`, если RVA не попадает ни в одну секцию или выходит за пределы данных на диске. |
| `std::string leerCadena(const std::vector<unsigned char> & datos,std::size_t offset)` | Возвращает ASCII-строку с завершающим нулём, начинающуюся с `offset`, или до конца данных. |

## [`Exportador/PrecondicionesExportacion.h`](../../FunshiEngineGL/src/Exportador/PrecondicionesExportacion.h)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool comprobar(const std::string & nombreProyecto,const std::string & rutaProyecto,std::string & error)` | Проверяет, можно ли запустить экспорт: должно быть задано имя проекта и его папка должна существовать. Возвращает `false` с причиной в `error`, если условие не выполнено. |

## [`Exportador/RaizEngine.h`](../../FunshiEngineGL/src/Exportador/RaizEngine.h)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline bool esRaiz(const std::string & dir,const std::function<bool (const std::string &)> & existe)` | Указывает, является ли каталог корнем исходников движка, то есть содержит ли он `CMakeLists.txt` и `src/main.cpp` согласно полученной функции `existe`. |
| `inline std::string buscar(const std::string & dirInicial,const std::function<bool (const std::string &)> & existe)` | Поднимается от `dirInicial` по родительским каталогам, не более чем на 32 уровня, до нахождения корня движка. Возвращает его путь или пустую строку, если не находит. |

## [`Exportador/RutasExportacion.h`](../../FunshiEngineGL/src/Exportador/RutasExportacion.h)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline bool esSoloEditor(const std::string & rutaRelativa)` | Указывает, относится ли относительный путь только к редактору и не должен экспортироваться: `Memory/Interfaces/`, `Memory/ConfiguracionProyecto.json` и `Memory/imgui.ini`. |
| `inline std::vector<std::pair<std::string,std::string>> rutasDatosProyecto(const std::string & nombreProyecto,const std::string & directorioSalida)` | Возвращает пары (источник, назначение) данных проекта, копируемых в экспорт: папка проекта в `<salida>/FunshiEngine-DATA/Proyects/<nombre>`. |
| `inline std::string directorioScriptsProyecto(const std::string & nombreProyecto)` | Возвращает папку исходников скриптов проекта, делегируя `EditorConfig::directorioScripts`. |
| `inline std::string nombreProyectoDesdeRuta(const std::string & rutaProyecto)` | Возвращает имя проекта по его пути — последний компонент после завершающего разделителя или весь путь, если разделителя нет. |
