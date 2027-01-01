# Справочник API — FileManager

[Español](FileManager.md) · [English](FileManager.en.md) · [Português](FileManager.pt.md) · **Русский** · [Deutsch](FileManager.de.md) · [日本語](FileManager.ja.md)

Фасад обозревателя файлов редактора и связанные системные сервисы. Объединяет `FileManager` (владелец дерева файлов проекта и состояния выделения), наблюдение за внешними изменениями на диске, системный буфер обмена файлов, приём файлов, перетаскиваемых на окно, и запуск внешних процессов без оболочки.

Каждый файл `FunshiEngineGL/src/` приводится со своими классами, структурами, объединениями и перечислениями; под каждым типом — таблица со всеми его функциями-членами. Функции, не принадлежащие типу (свободные, уровня пространства имён или внутренние для файла), перечислены в конце каждого файла.

## [`FileManager/Drop/IServicioDrop.h`](../../FunshiEngineGL/src/FileManager/Drop/IServicioDrop.h)

### `class IServicioDrop`

Интерфейс сервиса, получающего файлы, перетащенные на окно редактора. Получает окно в виде непрозрачного handle, накапливает перетащенные пути в очереди и позволяет извлекать их из кадра GUI; `ReceptorDropGlfw` реализует его через GLFW.

| Функция | Описание |
|---|---|
| `virtual ~IServicioDrop() = default` | Виртуальный деструктор по умолчанию. |
| `virtual void registrar(void * ventana) = 0` | Чисто виртуальный метод: начинает отслеживать файлы, перетаскиваемые на системное окно, указанное как непрозрачный handle. |
| `virtual std::vector<std::string> drenar() = 0` | Чисто виртуальный метод: возвращает пути, сброшенные с момента последнего вызова, и очищает очередь. |
| `virtual void desregistrar() = 0` | Чисто виртуальный метод: прекращает прослушивание файлов, перетаскиваемых на окно. |

## [`FileManager/Drop/ReceptorDropGlfw.h`](../../FunshiEngineGL/src/FileManager/Drop/ReceptorDropGlfw.h)

### `class ReceptorDropGlfw`

Реализация `IServicioDrop` через GLFW. Устанавливает статический callback перетаскивания на окно, хранит активный экземпляр в файловой переменной и ставит полученные пути в вектор, защищённый mutex, чтобы GUI извлекал их в своём кадре.

| Функция | Описание |
|---|---|
| `~ReceptorDropGlfw()` | Деструктор: вызывает `desregistrar()`, чтобы удалить callback GLFW и перестать быть активным получателем. |
| `ReceptorDropGlfw()` | Конструктор по умолчанию: оставляет очередь пустой и без зарегистрированного окна. |
| `ReceptorDropGlfw(const ReceptorDropGlfw &) = delete` | Копирующий конструктор удалён: `ReceptorDropGlfw` не копируется. |
| `ReceptorDropGlfw & operator =(const ReceptorDropGlfw &) = delete` | Удалённый оператор копирующего присваивания: `ReceptorDropGlfw` нельзя копировать. |
| `void registrar(void * ventana) override` | Сохраняет окно, помечает себя как активного получателя файла и устанавливает `alSoltar` как callback перетаскивания (drop) GLFW для этого окна (на Android callback не устанавливается). |
| `std::vector<std::string> drenar() override` | Захватывает mutex, обменивает очередь ожидающих путей на пустой вектор и возвращает накопленные пути. |
| `void desregistrar() override` | Удаляет callback сброса файлов из зарегистрированного окна (вне Android), забывает окно и перестаёт быть активным получателем, если был им. |
| `static void alSoltar(GLFWwindow * ventana,int conteo,const char ** rutas)` | Статический callback перетаскивания GLFW: копирует полученные ненулевые пути и ставит их в очередь активного приёмника. Ничего не делает, если активного приёмника нет, количество равно нулю или список пуст. |
| `void encolar(const std::vector<std::string> & rutas)` | Добавляет пути в конец очереди ожидающих под mutex. |

## [`FileManager/FileManager.h`](../../FunshiEngineGL/src/FileManager/FileManager.h)

### `class FileManager`

Фасад файлового обозревателя редактора. Владеет моделью `GestorDeArchivos`, `FileSystemWatcher` проекта и состоянием навигации `FileSelection`; предоставляет файловые операции (создание, копирование, перемещение, удаление), сервисы буфера обмена и перетаскивания, внедряемые редактором, и статические нативные операции (диалоги выбора, открытие в другом приложении, получение содержимого каталогов и шаблоны скриптов).

| Функция | Описание |
|---|---|
| `explicit FileManager(const std::string & pathProyect,const std::string & rootName="FunshiEngine-DATA")` | Создаёт фасад для пути проекта и имени корня (по умолчанию `FunshiEngine-DATA`, если оно пустое), создаёт `GestorDeArchivos` и, если путь не пуст, `FileSystemWatcher` над ним. Наблюдатель проводника не сообщает о записи содержимого: дерево и сетка показывают только пути. |
| `~FileManager()` | Деструктор по умолчанию: освобождает принадлежащие ему `GestorDeArchivos` и `FileSystemWatcher`. |
| `FileManager(const FileManager &) = delete` | Копирующий конструктор удалён: `FileManager` не копируется. |
| `FileManager & operator =(const FileManager &) = delete` | Удалённый оператор копирующего присваивания: `FileManager` нельзя копировать. |
| `FileSelection * getSelection()` | Возвращает указатель на состояние навигации `FileSelection`, общее для панелей файлового обозревателя. |
| `ArbolEnlazado<File * > * getArbol()` | Возвращает текущее дерево файлов `GestorDeArchivos`. |
| `const std::string & getPathProyect() const` | Возвращает путь к проекту, который просматривается и отслеживается. |
| `const std::string & getRootName() const` | Возвращает имя корневой папки проекта. |
| `const std::string & getDisplayRootName() const` | Возвращает видимое имя корня или имя корня, если видимого имени нет. |
| `void setProyecto(const std::string & nuevoPath,const std::string & nuevoRootName,const std::string & nuevoNombreVisible="")` | Изменяет просматриваемый корень проекта. Если меняется только отображаемое имя, обновляет его; если меняется путь или корень, создаёт папку на диске, пересоздаёт `FileSystemWatcher`, перестраивает дерево, выбирает корневую папку, очищает отложенную навигацию и увеличивает `contadorCambios`. |
| `void refrescar()` | Повторно сканирует диск, перестраивая дерево при изменении, и заново разрешает видимую папку по `rutaVisible`; если её нет в новом дереве, выбирает корень проекта. |
| `bool huboCambiosExternos()` | Запрашивает у `FileSystemWatcher`, были ли изменения на диске, сделанные вне редактора, и сбрасывает отметку. Возвращает `false`, если наблюдателя нет. |
| `bool crearCarpeta(const std::string & ruta)` | Создаёт папку `ruta`, делегируя `GestorDeArchivos`. Возвращает `true` в случае успеха. |
| `bool eliminarCarpeta(const std::string & ruta)` | Удаляет папку `ruta`, делегируя `GestorDeArchivos`. Возвращает `true` в случае успеха. |
| `bool eliminarArchivo(const std::string & ruta)` | Удаляет файл `ruta`, делегируя `GestorDeArchivos`. Возвращает `true` в случае успеха. |
| `bool crearArchivo(const std::string & ruta,const std::string & contenido)` | Создаёт файл `ruta` с заданным `contenido`, делегируя `GestorDeArchivos`. Возвращает `true` в случае успеха. |
| `bool copiarCarpeta(const std::string & origen,const std::string & destino)` | Копирует папку `origen` в `destino`, делегируя `GestorDeArchivos`. Возвращает `true` в случае успеха. |
| `bool copiarArchivo(const std::string & origen,const std::string & destino)` | Копирует файл `origen` в `destino`, делегируя `GestorDeArchivos`. Возвращает `true` в случае успеха. |
| `bool renombrar(const std::string & ruta,const std::string & nuevoNombre)` | Переименовывает файл или папку `ruta` в `nuevoNombre`, делегируя `GestorDeArchivos`. Возвращает `true` при успехе. |
| `bool mover(const std::string & origen,const std::string & destino)` | Перемещает файл или папку по полному пути `destino`, делегируя `GestorDeArchivos`, который отказывается перезаписывать существующее место назначения или перемещать папку внутрь самой себя. Возвращает `true` при успехе. |
| `void setPortapapeles(IServicioPortapapeles * servicio)` | Внедряет сервис системного буфера обмена (без принятия владения); `nullptr` означает его отсутствие. |
| `IServicioPortapapeles * getPortapapeles() const` | Возвращает внедрённый сервис буфера обмена или `nullptr`, если его нет. |
| `void setReceptorDrop(IServicioDrop * servicio)` | Внедряет сервис, получающий файлы, перетаскиваемые на окно (без принятия владения); `nullptr` означает его отсутствие. |
| `IServicioDrop * getReceptorDrop() const` | Возвращает внедрённый сервис сброса файлов или `nullptr`, если его нет. |
| `static std::string nombreUnico(const std::string & carpetaDestino,const std::string & nombre)` | Возвращает свободное имя в `carpetaDestino` для `nombre`: то же самое, если оно не существует, или `cuerpo (N)extensión` с первым свободным N от 1 до 9999. Возвращает исходное имя, если оно пусто или свободное не найдено. |
| `Carpeta * buscarCarpetaPorRuta(const std::string & ruta)` | Ищет в прямом порядке обхода в текущем дереве папку с этим полным путём. Возвращает `nullptr`, если дерево пусто или пути в нём нет. |
| `static std::string seleccionarCarpetaSistema()` | Открывает нативный диалог выбора папки (`SHBrowseForFolderA` в Windows, `zenity` в Linux) и блокирует выполнение до его закрытия. Возвращает выбранный путь или пустую строку при отмене. |
| `static std::string seleccionarArchivoSistema()` | Открывает нативный диалог выбора файла (`GetOpenFileNameA` в Windows, `zenity` в Linux) и блокирует выполнение до его закрытия. Возвращает выбранный путь или пустую строку при отмене. |
| `static bool abrirConAppPredeterminada(const std::string & ruta)` | Открывает путь в приложении системы по умолчанию: `ShellExecuteA` в Windows или двойной `fork` и `execl` из `xdg-open` без оболочки в Linux. Возвращает `false`, если запуск не удался. |
| `static bool abrirConAppExterna(const std::string & app,const std::string & ruta)` | Запускает исполняемый файл `app`, передавая ему `ruta` в качестве аргумента (`ShellExecuteA` в Windows, двойной `fork` и `execvp` без оболочки в Linux с закрытием унаследованных дескрипторов). Возвращает `false`, если какой-либо аргумент пуст, если `app` — неисполняемый путь или если запуск не удался. |
| `static bool listarDirectorio(const std::string & path,std::vector<EntradaDirectorio> & salida)` | Очищает `salida` и заполняет его `EntradaDirectorio` для каждого элемента папки, пропуская символические ссылки и ошибочные записи. Возвращает `false`, если папку не удаётся открыть. |
| `static std::filesystem::file_time_type mtimeDirectorio(const std::string & path)` | Возвращает дату последней записи каталога или значение по умолчанию (эпоху), если её не удаётся прочитать. |
| `static bool esDirectorio(const std::string & path)` | Указывает, является ли путь существующим каталогом на диске. |
| `static std::string plantillaScript(const std::string & clase,bool esJava)` | Возвращает шаблон скрипта Java, если `esJava` истинно, или C++ в противном случае, делегируя `plantillaScriptLenguaje`. |
| `static std::string plantillaScriptLenguaje(const std::string & clase,const std::string & lenguaje)` | Возвращает исходный код начального скрипта для указанного языка (`rust`/`rs`, `kotlin`/`kt`, `java` или C++ по умолчанию), используя `clase` в качестве имени класса; шаблон C++ использует макросы `FUNSHI_NOMBRE_CLASE` и `FUNSHI_CREAR_COMPORTAMIENTO`. |

### `struct FileManager::EntradaDirectorio`

Запись содержимого каталога, отображаемая сеткой обозревателя: имя, полный путь, признак папки и расширение (с точкой, пустое у папок).

## [`FileManager/FileManager.cpp`](../../FunshiEngineGL/src/FileManager/FileManager.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `Carpeta * buscarPreOrden(ArbolEnlazado<File * > * arbol,Position<File * > * current,const std::string & ruta)` | Обходит в прямом порядке дерево файлов от `current` и возвращает первую `Carpeta`, полный путь которой (корень + имя) равен `ruta` при сравнении как `std::filesystem::path`. Возвращает `nullptr`, если она не найдена или совпавший узел не является папкой. |
| `std::unique_ptr<FileSystemWatcher> crearVigilanteArbol(const std::string & raiz)` | Создаёт `FileSystemWatcher` проводника над `raiz` с интервалом по умолчанию и без наблюдения за записью содержимого файлов. |

## [`FileManager/FileSelection.h`](../../FunshiEngineGL/src/FileManager/FileSelection.h)

### `struct FileSelection`

Состояние навигации, общее для панелей дерева и содержимого обозревателя: видимая папка и её путь, путь отложенной навигации, применяемый в следующем кадре, счётчик изменений, принудительно вызывающий повторное сканирование дерева, и флаг запроса на создание нового скрипта.

## [`FileManager/FileSystemWatcher.h`](../../FunshiEngineGL/src/FileManager/FileSystemWatcher.h)

### `class FileSystemWatcher`

Отслеживает каталог проекта для обнаружения изменений, сделанных вне редактора. В Linux использует единственный неблокирующий дескриптор `inotify` с отдельным наблюдением на каждую папку, опрашиваемый из потока GUI; на других платформах сравнивает `mtime` корня каждые `intervalo` (по умолчанию 3 с). При `vigilarContenido`, равном `false`, запись содержимого файла (`IN_MODIFY`) не считается изменением; опрос от этого параметра не зависит.

| Функция | Описание |
|---|---|
| `explicit FileSystemWatcher(const std::string & raiz,std::chrono::milliseconds intervalo=INTERVALO_POLLING_DEFECTO,bool vigilarContenido=true)` | Создаёт наблюдатель для `raiz`. В Linux открывает `inotify` в неблокирующем режиме и добавляет наблюдение на всю ветку (при ошибке остаётся неактивным с `fd_ == -1`); на других платформах сохраняет интервал и текущий `mtime` корня. При `vigilarContenido`, равном `false`, маска `inotify` не включает `IN_MODIFY`. |
| `~FileSystemWatcher()` | Деструктор: закрывает дескриптор `inotify`, если он открыт. |
| `FileSystemWatcher(const FileSystemWatcher &) = delete` | Копирующий конструктор удалён: `FileSystemWatcher` не копируется. |
| `FileSystemWatcher & operator =(const FileSystemWatcher &) = delete` | Удалённый оператор копирующего присваивания: `FileSystemWatcher` нельзя копировать. |
| `bool huboCambiosYConsumir()` | В Linux вычитывает события `inotify` и возвращает `true`, если были изменения, сбрасывая отметку. На других платформах по истечении интервала сравнивает `mtime` корня с предыдущим и возвращает `true`, если он изменился. |
| `bool tieneVigilanciaNativa() const` | Указывает, есть ли активный дескриптор `inotify`. |
| `bool vigilaContenido() const` | Показывает, считается ли запись содержимого файла изменением. |
| `void aplicarVigilanciaRecursiva()` | Добавляет наблюдение на корневую папку и все её подпапки. |
| `void agregarWatch(const std::string & rutaCarpeta)` | В Linux добавляет наблюдение `inotify` на папку с маской создания, удаления и перемещения, а также изменения содержимого, если включён `vigilarContenido`, и регистрирует дескриптор наблюдения, связанный с путём. |
| `void agregarWatchRama(const std::string & raizRama)` | Добавляет наблюдение на папку и рекурсивно обходит её подкаталоги, добавляя наблюдение на каждый. Ничего не делает, если путь пуст или нет активного дескриптора. |
| `void leerEventos()` | Считывает все доступные события из дескриптора `inotify`: отмечает наличие изменений, удаляет watch, отброшенные ядром, и добавляет watch для только что созданных папок; переполнение очереди также считается изменением. |

## [`FileManager/Portapapeles/IServicioPortapapeles.h`](../../FunshiEngineGL/src/FileManager/Portapapeles/IServicioPortapapeles.h)

### `class IServicioPortapapeles`

Интерфейс файлового буфера обмена операционной системы: сообщает, какие файлы и папки скопированы вне редактора и можно ли запрашивать буфер обмена. `PortapapelesSistema` реализует его для хост-платформы.

| Функция | Описание |
|---|---|
| `virtual ~IServicioPortapapeles() = default` | Виртуальный деструктор по умолчанию. |
| `virtual std::vector<std::string> archivosEnPortapapeles() const = 0` | Чисто виртуальный метод: возвращает абсолютные пути файлов и папок из системного буфера обмена или пустой вектор, если их нет. |
| `virtual bool disponible(std::string * motivo=nullptr) const = 0` | Чисто виртуальный метод: указывает, можно ли опрашивать системный буфер обмена; если нельзя, может записать пояснение в `motivo`, когда он не равен null. |

## [`FileManager/Portapapeles/PortapapelesParsers.h`](../../FunshiEngineGL/src/FileManager/Portapapeles/PortapapelesParsers.h)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline std::string decodificarPorcentajes(const std::string & texto)` | Декодирует последовательности `%XX` URI в байты; `%`, за которым не следуют две шестнадцатеричные цифры, копируется как есть. |
| `inline std::string utf16aUtf8(const std::u16string & entrada)` | Преобразует строку UTF-16 в UTF-8, объединяя суррогатные пары и заменяя одиночные суррогаты на U+FFFD. |
| `inline std::string recortar(const std::string & texto)` | Возвращает текст без пробелов и табуляций в начале и в конце. |
| `inline std::string rutaDesdeUri(const std::string & uri)` | Преобразует URI `file://` в системный путь, декодируя процентные последовательности и удаляя косую черту перед буквой диска. Возвращает пустую строку, если это не URI файла или он указывает на хост, отличный от `localhost`. |
| `inline std::vector<std::string> parsearUriList(const std::string & texto)` | Разбирает `text/uri-list` (по одному URI на строку) и возвращает пути из строк, являющихся допустимыми URI `file://`, отбрасывая остальные. |
| `inline bool esRutaAbsoluta(const std::string & ruta)` | Указывает, является ли путь абсолютным: начинается с `/` или `\` или имеет форму диска Windows `X:\` или `X:/`. |
| `inline std::vector<std::string> parsearRutasSeparadas(const std::string & texto)` | Разбирает текст с одним путём на строку и возвращает только абсолютные пути, обрезанные и без символа возврата каретки. |
| `inline std::vector<std::string> parsearDropFiles(const unsigned char * datos,std::size_t tam)` | Разбирает блок Windows `DROPFILES` (содержимое `CF_HDROP`): считывает смещение списка и флаг широких символов из 20-байтного заголовка и возвращает пути ANSI или UTF-16 (преобразованные в UTF-8) до двойного нуля. Возвращает пустой вектор, если данные нулевые или слишком короткие. |

## [`FileManager/Portapapeles/PortapapelesSistema.h`](../../FunshiEngineGL/src/FileManager/Portapapeles/PortapapelesSistema.h)

### `class PortapapelesSistema`

Реализация `IServicioPortapapeles` для хост-платформы. В Windows читает формат `CF_HDROP`; в Linux читает текст буфера обмена GLFW через окно и интерпретирует URI или обычные пути; на Android файлы не сообщает.

| Функция | Описание |
|---|---|
| `explicit PortapapelesSistema(void * ventana=nullptr)` | Создаёт сервис, сохраняя окно (`GLFWwindow*` как непрозрачный handle), через которое в Linux запрашивается буфер обмена. |
| `PortapapelesSistema(const PortapapelesSistema &) = delete` | Копирующий конструктор удалён: `PortapapelesSistema` не копируется. |
| `PortapapelesSistema & operator =(const PortapapelesSistema &) = delete` | Удалённый оператор копирующего присваивания: `PortapapelesSistema` нельзя копировать. |
| `std::vector<std::string> archivosEnPortapapeles() const override` | Возвращает пути файлов из буфера обмена: в Windows — из `CF_HDROP`; в Linux интерпретирует текст как `text/uri-list`, а при отсутствии URI — как абсолютные пути, разделённые строками; на Android возвращает пустой вектор. |
| `bool disponible(std::string * motivo=nullptr) const override` | Указывает, можно ли опрашивать буфер обмена: в Windows — если есть формат `CF_HDROP`; в Linux — если есть связанное окно (иначе записывает причину); в Android — всегда `false`. |
| `~PortapapelesSistema() = default` | Деструктор по умолчанию. |

## [`FileManager/Portapapeles/PortapapelesSistema.cpp`](../../FunshiEngineGL/src/FileManager/Portapapeles/PortapapelesSistema.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::vector<std::string> leerPortapapelesWindows(std::string * motivo)` | В Windows открывает буфер обмена, считывает блок `CF_HDROP` и разбирает его через `parsearDropFiles`. Возвращает пустой вектор, если файлов нет или буфер обмена занят; в последнем случае записывает пояснение в `motivo`. |
| `bool hayPortapapelesWindows(std::string * motivo)` | В Windows сообщает, доступен ли в буфере обмена формат `CF_HDROP`. |

## [`FileManager/Procesos/Proceso.h`](../../FunshiEngineGL/src/FileManager/Procesos/Proceso.h)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline std::string citar(const std::string & ruta)` | Заключает аргумент в кавычки для командной строки Windows: экранирует внутренние кавычки как `\"` и удваивает только завершающие обратные косые черты. |
| `inline std::string lineaDeArgumentos(const std::vector<std::string> & argv)` | Возвращает командную строку Windows, составленную из аргументов, каждый из которых заключён в кавычки через `citar` и отделён пробелом. |
| `inline bool esScriptBatchWindows(const std::string & ejecutable)` | Указывает, оканчивается ли исполняемый файл на `.bat` или `.cmd` без учёта регистра. |
| `inline std::string lineaParaEjecutableWindows(const std::vector<std::string> & argv)` | Строит командную строку для `CreateProcessW`; если исполняемый файл является пакетным скриптом, оборачивает её в `cmd.exe /d /s /c "..."`. |
| `int ejecutar(const std::vector<std::string> & argv,const std::string & log=std::string (),const std::string & cwd=std::string (),const std::vector<std::pair<std::string,std::string>> & entornoExtra={},bool truncarLog=true,const std::string & stdinArchivo=std::string ())` | Запускает `argv[0]` с его аргументами без оболочки (`CreateProcessW` или `fork`+`execvp`) и блокирует выполнение до его завершения, с необязательным журналом stdout/stderr, рабочим каталогом, дополнительными переменными окружения и stdin из файла. Возвращает код завершения или -1 (127, если `exec` в POSIX не удался), если процесс не запустился. |
| `int ejecutarConBloque(const std::vector<std::string> & argv,const std::wstring & bloqueEntorno,const std::string & log=std::string (),const std::string & cwd=std::string ())` | Только для Windows: как `ejecutar`, но с уже сформированным полным блоком окружения UTF-16. Возвращает код завершения или -1, если `argv` пуст или процесс не запустился. |
| `int ejecutarCmdCrudo(const std::string & receta,const std::string & log)` | Только для Windows: запускает `cmd.exe` с рецептом как есть, без экранирования кавычками, перенаправляет вывод в журнал и ожидает завершения. Возвращает код завершения или -1, если процесс не запустился. |

## [`FileManager/Procesos/Proceso.cpp`](../../FunshiEngineGL/src/FileManager/Procesos/Proceso.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::wstring ancho(const std::string & texto)` | В Windows преобразует байтовую строку в `std::wstring` с использованием активной кодовой страницы (`CP_ACP`). Возвращает пустую строку, если входные данные пусты или преобразование не удалось. |
| `std::wstring bloqueConExtra(const std::vector<std::pair<std::string,std::string>> & entornoExtra)` | В Windows формирует блок окружения UTF-16 с переменными текущего процесса плюс переменными `entornoExtra` (которые их перезаписывают), упорядоченный по алфавиту и завершённый двойным нулём, готовый для `CreateProcessW`. |
| `int lanzar(const std::wstring & linea,const std::string & log,const std::string & cwd,const wchar_t * bloque,bool truncarLog,const std::string & stdinArchivo=std::string ())` | В Windows запускает командную строку через `CreateProcessW` без окна, перенаправляя stdin из `stdinArchivo` (или `NUL`), а stdout/stderr в файл журнала (с усечением или в режиме дописывания), и блокирует до завершения. Возвращает код выхода или -1, если не удалось открыть файлы или запустить процесс. |
