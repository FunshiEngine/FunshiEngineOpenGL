# Справочник API — Mods

[Español](Mods.md) · [English](Mods.en.md) · [Português](Mods.pt.md) · **Русский** · [Deutsch](Mods.de.md) · [日本語](Mods.ja.md)

Система нативных модов редактора. Определяет POD-API (таблицы указателей на функции) между движком и двоичными файлами модов `.dll`/`.so`, обнаруживает и проверяет пакеты `.fmod` (ZIP с JSON-манифестом и семантическим версионированием), извлекает их в кеш, динамически загружает их двоичные файлы, упорядочивает по зависимостям и управляет их жизненным циклом, регистрируемыми ими панелями GUI и запрашиваемыми ими данными сцены.

Каждый файл `FunshiEngineGL/src/` приводится со своими классами, структурами, объединениями и перечислениями; под каждым типом — таблица со всеми его функциями-членами. Функции, не принадлежащие типу (свободные, уровня пространства имён или внутренние для файла), перечислены в конце каждого файла.

## [`Mods/Api/ApiMod.h`](../../FunshiEngineGL/src/Mods/Api/ApiMod.h)

### `struct FunshiMods::ContextoMod`

POD-контекст, который движок передаёт моду при каждой отрисовке: непрозрачный указатель на контекст ImGui движка (который мод должен активировать через `ImGui::SetCurrentContext`), ширина и высота доступной области и дельта времени в секундах.

### `struct FunshiMods::ApiModComponente`

POD-данные с именем типа компонента `GameObject` в фиксированном buffer на 64 символа.

### `struct FunshiMods::ApiModGameObject`

POD-копия данных `GameObject` на момент запроса: id, имя, тег, глобальные позиция, масштаб и поворот (угол в градусах плюс ось), количество компонентов и признак наличия коллайдера. Мод никогда не получает указателей на объекты движка.

### `struct FunshiMods::ApiModServicios`

POD-таблица сервисов, которые движок предоставляет модам, с `version` в качестве первого поля и остальными, добавленными в конец: регистрация панелей GUI, запрос объектов и компонентов сцены, имя проекта и контекст ImGui движка.

### `struct FunshiMods::IMod`

Интерфейс, который мод реализует как таблицу необязательных указателей на функции: `init` (получает сервисы), `update`, `dibujar`, `shutdown`, `nombre` и `versionStr`. Функция входа `funshi_mod_api` бинарного файла передаёт её движку.

## [`Mods/Api/DatosEscenaMods.h`](../../FunshiEngineGL/src/Mods/Api/DatosEscenaMods.h)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void inyectarEscenaMods(GameScene * escena)` | Подключает сцену движка к источнику данных модов; при `nullptr` отключает её. |
| `const FuenteDatosEscena * fuenteDatosEscenaMods()` | Возвращает статический `FuenteDatosEscena`, реализующий запросы объектов и компонентов к внедрённой сцене. |

## [`Mods/Api/DatosEscenaMods.cpp`](../../FunshiEngineGL/src/Mods/Api/DatosEscenaMods.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void copiarTexto(char * destino,size_t capacidad,const char * origen)` | Копирует `origen` в буфер фиксированного размера `destino`, обрезая то, что не помещается, и гарантируя нулевой терминатор; при нулевом `origen` оставляет пустую строку. |
| `ListaDE<GameObject * > * listaObjetos()` | Возвращает список `GameObject` внедрённой сцены или `nullptr`, если сцены нет. |
| `template<typename Lista,typename E> Position<E> * avanzar(Lista * lista,Position<E> * nodo)` | Возвращает позицию, следующую за `nodo` в списке, или `nullptr`, если `nodo` — последняя. |
| `GameObject * objetoEnIndice(int indice)` | Возвращает `GameObject` в позиции `indice` списка сцены или `nullptr`, если его нет. |
| `Component * componenteEnIndice(GameObject * objeto,int indice)` | Возвращает компонент объекта в позиции `indice` или `nullptr`, если объект равен null или индекса не существует. |
| `bool objetoTieneCollider(GameObject * objeto)` | Возвращает `true`, если какой-либо из компонентов объекта является производным от `Collider`. |
| `int contarObjetos(void *)` | Возвращает количество объектов внедрённой сцены или 0, если сцены нет; контекст игнорируется. |
| `bool obtenerObjeto(void *,int indice,ApiModGameObject * salida)` | Копирует в `salida` id, имя, тег, глобальное преобразование, количество компонентов и наличие коллайдера у объекта в `indice`. Возвращает `false`, если `salida` нулевой или объекта нет. |
| `int contarComponentes(void *,int indice)` | Возвращает количество компонентов объекта по `indice` или 0, если объекта не существует. |
| `bool obtenerComponente(void *,int indiceObjeto,int indiceComponente,ApiModComponente * salida)` | Записывает в `salida` деманглированное имя типа указанного компонента. Возвращает `false`, если `salida` нулевой или какого-либо из индексов нет. |

## [`Mods/Api/RegistroPanelesMods.h`](../../FunshiEngineGL/src/Mods/Api/RegistroPanelesMods.h)

### `struct FunshiMods::PanelMod`

Панель GUI, зарегистрированная модом: id мода-владельца, id панели, видимый заголовок, уникальный и постоянный ключ окна, callback отрисовки, непрозрачный указатель на данные и состояние открыта/закрыта (открыта при регистрации).

### `class FunshiMods::RegistroPanelesMods`

Глобальный реестр без зависимостей от ImGui для панелей GUI, предоставляемых модами, и их состояния. Приписывает каждую регистрацию «выполняющемуся моду», которого движок устанавливает перед вызовом мода; используется таблицей сервисов и слоем GUI.

| Функция | Описание |
|---|---|
| `static RegistroPanelesMods & global()` | Возвращает единственный экземпляр реестра панелей модов. |
| `bool registrar(const std::string & modId,const std::string & id,const std::string & titulo,CallbackPanelMod dibujar,void * datos)` | Регистрирует панель мода `modId` с ключом окна `Mod:<modId>:<id>`. Возвращает `false`, если отсутствует id мода, id, заголовок или callback, либо если у мода уже есть панель с таким id. |
| `bool registrarDelModEnEjecucion(const char * id,const char * titulo,CallbackPanelMod dibujar,void * datos)` | Регистрирует панель, принадлежащую выполняющемуся моду. Возвращает `false`, если нет выполняющегося мода, если `id` или `titulo` равны нулю или если регистрация не удалась. |
| `void quitarMod(const std::string & modId)` | Удаляет все панели указанного мода и, если он был выполняемым модом, очищает его. |
| `void limpiar()` | Удаляет все панели и очищает выполняемый мод. |
| `const std::vector<PanelMod> & paneles() const` | Возвращает список зарегистрированных панелей. |
| `const PanelMod * buscarPorVentana(const std::string & nombreVentana) const` | Возвращает панель с этим ключом окна или `nullptr`, если её нет. |
| `bool establecerEstado(const std::string & nombreVentana,bool abierta)` | Открывает или закрывает панель с этим ключом окна. Возвращает `false`, если такой панели нет. |
| `void fijarModEnEjecucion(const std::string & modId)` | Задаёт id мода, которому приписываются панели, зарегистрированные из вызовов мода к движку. |
| `void limpiarModEnEjecucion()` | Сбрасывает выполняемый мод. |
| `const std::string & modEnEjecucion() const` | Возвращает id выполняемого мода или пустую строку, если такового нет. |
| `static std::string nombreVentanaDe(const std::string & modId,const std::string & id)` | Возвращает ключ окна панели, `Mod:<modId>:<id>`, уникальный для мода и панели и стабильный между запусками. |
| `RegistroPanelesMods() = default` | Закрытый конструктор по умолчанию: журнал можно получить только через `global`. |

## [`Mods/Api/ServiciosMods.h`](../../FunshiEngineGL/src/Mods/Api/ServiciosMods.h)

### `struct FunshiMods::FuenteDatosEscena`

Таблица указателей на функции с непрозрачным контекстом, которую движок внедряет, чтобы таблица сервисов могла запрашивать объекты и компоненты сцены, не зная классов движка.

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void inyectarDatosEscena(const FuenteDatosEscena * fuente)` | Подключает источник данных сцены, используемый сервисами модов; при `nullptr` отключает его. |
| `void fijarNombreProyecto(const char * nombre)` | Сохраняет имя открытого проекта, показываемое модам; `nullptr` оставляет его пустым. |
| `const char * nombreProyectoActual()` | Возвращает имя проекта, заданное для модов. |
| `void fijarContextoImGui(void * contexto)` | Сохраняет непрозрачный указатель на контекст ImGui движка, передаваемый модам. |
| `void * contextoImGuiActual()` | Возвращает контекст ImGui, заданный для модов, или `nullptr`, если он ещё не задан. |
| `const ApiModServicios * tablaServicios()` | Возвращает статическую таблицу `ApiModServicios`, общую для всех модов, с версией API и указателями на реализации сервисов. |

## [`Mods/Api/ServiciosMods.cpp`](../../FunshiEngineGL/src/Mods/Api/ServiciosMods.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool servicioRegistrarPanel(const char * id,const char * titulo,CallbackPanelMod dibujar,void * datos)` | Реализация сервиса `registrarPanel`: регистрирует панель от имени выполняющегося мода в `RegistroPanelesMods`. |
| `int servicioContarObjetos()` | Реализация сервиса `contarObjetos`: делегирует внедрённому источнику данных; возвращает 0, если источника нет. |
| `bool servicioObtenerObjeto(int indice,ApiModGameObject * salida)` | Реализация сервиса `obtenerObjeto`: обнуляет `salida` с масштабом 1 и делегирует источнику данных. Возвращает `false`, если источника нет или `salida` равен нулю. |
| `int servicioContarComponentes(int indice)` | Реализация сервиса `contarComponentes`: делегирует внедрённому источнику данных; возвращает 0, если источника нет. |
| `bool servicioObtenerComponente(int indiceObjeto,int indiceComponente,ApiModComponente * salida)` | Реализация сервиса `obtenerComponente`: обнуляет `salida` и делегирует источнику данных. Возвращает `false`, если источника нет или `salida` равен нулю. |
| `const char * servicioNombreProyecto()` | Реализация сервиса `nombreProyecto`: возвращает установленное имя проекта или пустую строку. |
| `void * servicioContextoImGui()` | Реализация сервиса `contextoImGui`: возвращает установленный контекст ImGui или `nullptr`. |

## [`Mods/Carga/CargadorMods.h`](../../FunshiEngineGL/src/Mods/Carga/CargadorMods.h)

### `struct ModCargado`

Мод с загруженным бинарным файлом: id, отображаемое имя и версия, путь к пакету `.fmod`, папка кэша, куда он был распакован, путь к бинарному файлу, handle динамической библиотеки, указатель на его `IMod` и область происхождения.

### `class CargadorMods`

Статический загрузчик нативных модов: распаковывает каждый пакет, проверенный `GestorMods`, в папку кэша, загружает его бинарный файл через `dlopen`/`LoadLibrary`, получает его `IMod` через функцию `funshi_mod_api`, инициализирует его, обновляет каждый кадр и выгружает в порядке, обратном порядку загрузки.

| Функция | Описание |
|---|---|
| `static ResultadoCarga cargar(const GestorMods::Resultado & descubrimiento)` | Загружает действительные моды, найденные при обнаружении, используя папку кэша движка по умолчанию (`directorioCacheMods`). |
| `static ResultadoCarga cargar(const GestorMods::Resultado & descubrimiento,const std::filesystem::path & directorioCache)` | Для каждого действительного мода распаковывает пакет в его папку кэша (повторно используя её, если совпадает отпечаток размера, даты и точки входа), загружает бинарный файл, проверяет объявленную версию API, вызывает `init` с таблицей сервисов как выполняющийся мод и регистрирует его собственную панель, если он реализует `dibujar`. Не выбрасывает исключений: ошибки накапливаются в результате. |
| `static void descargar(std::vector<ModCargado> & modsCargados)` | Выгружает все моды в порядке, обратном загрузке: удаляет их панели из реестра, вызывает `shutdown`, если он существует, закрывает бинарный файл и очищает список. |
| `static void descargarPorAmbito(std::vector<ModCargado> & modsCargados,AmbitoMod ambito)` | Выгружает в обратном порядке только моды указанной области (панели, `shutdown` и закрытие бинарного файла) и удаляет их из списка, сохраняя моды другой области. |
| `static void actualizar(std::vector<ModCargado> & modsCargados,float deltaTime)` | Вызывает `update(deltaTime)` каждого мода, который его реализует, устанавливая его выполняющимся модом на время вызова. |
| `static void reportar(const ResultadoCarga & resultado,RegistroDiagnosticos & registro)` | Регистрирует событие ошибки для каждого мода, который не удалось загрузить, и, если есть загруженные моды, информационную сводку с их количеством. |
| `static void reportar(const ResultadoCarga & resultado)` | То же, что и перегрузка с журналом, но использует глобальный журнал диагностики. |
| `static std::filesystem::path directorioCacheMods()` | Возвращает папку кэша модов, `<directorioBase>/cache/mods`. |
| `static std::string sanitizarId(const std::string & id)` | Преобразует id мода в безопасное имя папки, заменяя на `_` каждый символ, не являющийся буквой ASCII, цифрой, точкой, дефисом или подчёркиванием; пустой id возвращает `mod`. |
| `static std::filesystem::path carpetaCacheDelMod(const PaqueteMod & mod,const std::filesystem::path & directorioCache)` | Возвращает папку кэша мода, `<directorioCache>/<id saneado>`. |

### `struct CargadorMods::ResultadoCarga`

Результат загрузки модов: готовые `ModCargado` в порядке загрузки и `FalloMod` для модов, которые не удалось загрузить, каждый со своей причиной.

## [`Mods/Carga/CargadorMods.cpp`](../../FunshiEngineGL/src/Mods/Carga/CargadorMods.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool existeArchivo(const std::filesystem::path & ruta)` | Возвращает `true`, если путь является обычным файлом, не выбрасывая исключений. |
| `bool estaDentro(const std::filesystem::path & hijo,const std::filesystem::path & padre)` | Возвращает `true`, если `hijo` находится внутри `padre`, то есть если его относительный путь не пуст и не содержит компонентов `..`. |
| `std::filesystem::path localizarBinario(const std::filesystem::path & carpetaExtraida,const std::string & puntoEntrada)` | Ищет бинарный файл мода внутри распакованной папки: сначала путь, объявленный в `puntoEntrada`, а если его нет — то же имя с расширением `dll`, `so` или `dylib`, принимая только пути внутри папки. Возвращает пустой путь, если файл не найден. |
| `void dibujarPanelPropio(const FunshiMods::ContextoMod * contexto,void * datos)` | Callback панели, вызывающий `IMod::dibujar` интерфейса, полученного как непрозрачные данные, если мод его реализует. |

## [`Mods/Carga/GestorMods.h`](../../FunshiEngineGL/src/Mods/Carga/GestorMods.h)

### `enum AmbitoMod`

Происхождение пакета мода: `Motor` (глобальная папка движка) или `Proyecto` (папка `Mods` открытого проекта).

### `struct CarpetaMods`

Папка, которую механизм обнаружения обходит без рекурсии в поисках файлов `.fmod`, вместе с её областью.

### `struct PaqueteMod`

Действительный пакет мода, готовый к загрузке: путь к файлу `.fmod`, область происхождения и уже разобранный манифест.

### `struct FalloMod`

Отклонённый пакет мода: имя пакета и понятная причина отклонения.

### `class GestorMods`

Обнаружение, проверка и определение порядка загрузки модов без выполнения их кода: читает манифест каждого `.fmod`, отклоняет дублирующиеся id, версии движка вне диапазона, конфликты, отсутствующие или недостаточные зависимости и циклы и возвращает загружаемые моды в детерминированном топологическом порядке.

| Функция | Описание |
|---|---|
| `static Resultado descubrir(const std::vector<CarpetaMods> & carpetas)` | Обходит папки (игнорируя несуществующие), читает и проверяет манифест каждого `.fmod`, применяет правила уникальности id, диапазона версий движка, конфликтов и зависимостей (с распространением отказов) и выполняет топологическую сортировку с разрешением равенства по id, отклоняя моды в циклах. Не выбрасывает исключений. |
| `static void reportar(const Resultado & resultado,RegistroDiagnosticos & registro)` | Регистрирует ошибку для каждого отклонённого мода и информационные сводки с количеством найденных модов движка и проекта; если ни одного нет, регистрирует "mods encontrados: 0" (как предупреждение, если были отклонения). |
| `static void reportar(const Resultado & resultado)` | То же, что и перегрузка с журналом, но использует глобальный журнал диагностики. |

### `struct GestorMods::Resultado`

Результат обнаружения: действительные `PaqueteMod` в порядке загрузки и отклонённые `FalloMod` с указанием причины.

## [`Mods/Carga/GestorMods.cpp`](../../FunshiEngineGL/src/Mods/Carga/GestorMods.cpp)

### `struct (анонимное)::Candidato`

Пакет мода, проходящий проверку внутри `GestorMods::descubrir`: `PaqueteMod`, причина отклонения и отметка `vivo`, которая переходит в `false` при отклонении.

### `struct GestorMods::descubrir::Encontrado`

Локальная структура `GestorMods::descubrir` с путём к найденному файлу `.fmod` и областью папки, из которой он получен.

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool extensionEsFmod(const std::filesystem::path & ruta)` | Возвращает `true`, если расширение пути — `.fmod` без учёта регистра. |
| `bool versionDelMotor(ModVersion & salida)` | Разбирает в `salida` скомпилированную версию движка (`FUNSHI_VERSION_STR`). Возвращает `false`, если она не имеет формата `X.Y.Z`. |

## [`Mods/Formato/LectorZip.h`](../../FunshiEngineGL/src/Mods/Formato/LectorZip.h)

### `class LectorZip`

Статический доступ только для чтения к пакетам модов `.fmod` (ZIP): читает запись в память или распаковывает пакет целиком в папку, полностью отклоняя любой пакет с абсолютными путями, с `..` или путями, разрешающимися за пределы места назначения. Не выбрасывает исключений.

| Функция | Описание |
|---|---|
| `static bool leerEntrada(const std::string & rutaZip,const std::string & nombreEntrada,std::string & contenido,std::string & error)` | Считывает в `contenido` запись `nombreEntrada` из ZIP. Возвращает `false` с `error`, если файл не является читаемым ZIP, запись не существует или её не удаётся извлечь. |
| `static bool extraerTodo(const std::string & rutaZip,const std::string & directorioDestino,std::string & error)` | Сначала проверяет все пути записей, а затем распаковывает ZIP в `directorioDestino` (создавая его), проверяя, что каждый разрешённый путь назначения остаётся внутри папки. Возвращает `false` с `error` при записи без имени или небезопасной записи (ничего не записывая) либо если создание или распаковка не удались. |
| `static bool esRutaSegura(const std::string & nombreEntrada)` | Возвращает `true`, если имя записи является непустым относительным путём без начального разделителя, без `:` и без компонентов `..`. |

## [`Mods/Formato/LectorZip.cpp`](../../FunshiEngineGL/src/Mods/Formato/LectorZip.cpp)

### `class (анонимное)::LectorZipRAII`

Некопируемый RAII-страж, закрывающий ZIP-читатель miniz с помощью `mz_zip_reader_end` при выходе из области видимости.

| Функция | Описание |
|---|---|
| `~LectorZipRAII()` | Закрывает связанный ZIP-читатель через `mz_zip_reader_end`. |
| `LectorZipRAII(const LectorZipRAII &) = delete` | Копирующий конструктор удалён: `LectorZipRAII` не копируется. |
| `LectorZipRAII & operator =(const LectorZipRAII &) = delete` | Удалённый оператор копирующего присваивания: `LectorZipRAII` нельзя копировать. |

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::string nombreEntrada(mz_zip_archive & zip,mz_uint indice)` | Возвращает имя записи `indice` в ZIP в том виде, в каком оно хранится (с разделителем `/`), или пустую строку, если его не удаётся получить. |
| `std::vector<std::string> componentes(const std::string & ruta)` | Разбивает входной путь на компоненты, используя `/` и `\` в качестве разделителей, включая пустые компоненты. |

## [`Mods/Formato/ManifiestoMod.h`](../../FunshiEngineGL/src/Mods/Formato/ManifiestoMod.h)

### `struct DependenciaMod`

Зависимость, которую мод объявляет от другого мода: id мода, минимальная версия semver (пустая, если требования нет), признак обязательности и относительный порядок загрузки.

### `enum DependenciaMod::Orden`

Порядок загрузки относительно зависимости: `Ninguno`, `Antes` (зависимость загружается первой) или `Despues` (мод загружается первым).

### `struct ManifiestoMod`

Содержимое `ManifiestoMod.json`, находящегося в корне пакета `.fmod`: версия схемы, id `Autor.Nombre`, имя, описание, автор, версия semver, лицензия, значок, тип, диапазон версий движка, точка входа бинарного файла, зависимости и конфликты. При разборе схема проверяется без выбрасывания исключений.

| Функция | Описание |
|---|---|
| `static bool parsear(const std::string & json,ManifiestoMod & salida,std::string & error)` | Разбирает и проверяет JSON манифеста: требует `esquemaVersion`, равный текущему, обязательные поля `id`, `nombre`, `version`, `tipo` (только `nativo`) и `puntoEntrada`, а также проверяет необязательные поля, диапазон `versionMotor`, зависимости и конфликты. Возвращает `true` и заполняет `salida` или `false` с `error`. |
| `static bool leerDeArchivo(const std::string & ruta,ManifiestoMod & salida,std::string & error)` | Считывает файл и разбирает его через `parsear`. Возвращает `false` с `error`, если его не удаётся открыть или манифест недопустим. |

## [`Mods/Formato/ManifiestoMod.cpp`](../../FunshiEngineGL/src/Mods/Formato/ManifiestoMod.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool leerCadenaObligatoria(const Json & objeto,const char * clave,std::string & destino,std::string & error)` | Считывает поле `clave` объекта JSON как непустую строку в `destino`. Возвращает `false` с сообщением в `error`, если поле отсутствует, не является строкой или пусто. |
| `bool leerCadenaOpcional(const Json & objeto,const char * clave,std::string & destino,std::string & error)` | Если поле `clave` существует, копирует его в `destino` (пустое значение допускается); возвращает `false` с `error`, если это не строка. Отсутствующее поле возвращает `true`. |
| `bool idConFormatoValido(const std::string & id)` | Возвращает `true`, если id имеет формат `Autor.Nombre`: одна точка, обе части непустые. |
| `bool parsearOrden(const std::string & texto,DependenciaMod::Orden & salida,std::string & error)` | Преобразует `ninguno`, `antes` или `despues` в значение `DependenciaMod::Orden`. Для любого другого текста возвращает `false` с `error`. |
| `bool parsearDependencia(const Json & objeto,std::size_t indice,DependenciaMod & salida,std::string & error)` | Преобразует и проверяет зависимость манифеста: обязательный `id` в формате `Autor.Nombre` и необязательные `versionMin` (semver), `requerida` (логическое) и `orden`. Возвращает `false` с `error`, указывающим индекс и ошибочное поле. |

## [`Mods/Formato/ModVersion.h`](../../FunshiEngineGL/src/Mods/Formato/ModVersion.h)

### `class ModVersion`

Минимальная версия semver из трёх числовых сегментов `X.Y.Z`, без prerelease и метаданных, с отметкой `valida`, которую устанавливает только `parsear`. Используется для сравнения версий модов и движка.

| Функция | Описание |
|---|---|
| `static bool parsear(const std::string & texto,ModVersion & salida)` | Разбирает текст `X.Y.Z` ровно из трёх числовых сегментов и помечает его как допустимый в `salida`. Возвращает `false`, не изменяя `salida`, если формат не совпадает. |
| `int comparar(const ModVersion & otra) const` | Сравнивает посегментно, от старшего к младшему: возвращает -1, если эта версия меньше, 0, если они равны, и 1, если больше. |
| `bool satisfaceMinimo(const ModVersion & minimo) const` | Возвращает `true`, если эта версия больше или равна `minimo`; `false`, если какая-либо из двух недопустима. |
| `std::string aTexto() const` | Возвращает версию в формате `X.Y.Z`. |

### `class RangoVersion`

Диапазон версий с включающей нижней границей и необязательной исключающей верхней границей, записываемый как `>=X.Y.Z` или `>=X.Y.Z <X.Y.Z`.

| Функция | Описание |
|---|---|
| `static bool parsear(const std::string & texto,RangoVersion & salida)` | Разбирает диапазон из одного или двух токенов, разделённых пробелами: `>=X.Y.Z` и необязательно `<X.Y.Z`. Возвращает `false`, не изменяя `salida`, если формат не соблюдён. |
| `bool contiene(const ModVersion & version) const` | Возвращает `true`, если версия больше или равна минимуму и, если задан максимум, строго меньше его; недопустимые диапазон или версия возвращают `false`. |
| `std::string aTexto() const` | Возвращает каноническое представление диапазона: `>=X.Y.Z`, за которым следует ` <X.Y.Z`, если есть максимум. |

## [`Mods/Formato/ModVersion.cpp`](../../FunshiEngineGL/src/Mods/Formato/ModVersion.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool parsearSegmento(const std::string & texto,int & salida)` | Разбирает беззнаковый десятичный сегмент версии. Возвращает `false`, если он пуст, содержит что-либо кроме цифр или превышает максимум `int`. |
| `std::vector<std::string> separarPorEspacios(const std::string & texto)` | Разбивает текст по одному или нескольким пробельным символам и возвращает непустые токены по порядку. |
| `bool quitarPrefijo(const std::string & token,const std::string & prefijo,std::string & resto)` | Если токен начинается с `prefijo` и после него что-то есть, записывает остаток в `resto` и возвращает `true`; иначе возвращает `false`. |
