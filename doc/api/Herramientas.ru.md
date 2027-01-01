# Справочник API — Herramientas

[Español](Herramientas.md) · [English](Herramientas.en.md) · [Português](Herramientas.pt.md) · **Русский** · [Deutsch](Herramientas.de.md) · [日本語](Herramientas.ja.md)

Сквозные утилиты движка: загрузка и кеширование иконок интерфейса, разрешение папок ресурсов относительно исполняемого файла, проверка длин, считываемых из двоичных файлов, сравнение путей в зависимости от платформы, переносимые имена типов RTTI, пресеты материалов и обобщённый обход деревьев для отрисовки иерархий с помощью ImGui.

Каждый файл `FunshiEngineGL/src/` приводится со своими классами, структурами, объединениями и перечислениями; под каждым типом — таблица со всеми его функциями-членами. Функции, не принадлежащие типу (свободные, уровня пространства имён или внутренние для файла), перечислены в конце каждого файла.

## [`Herramientas/IconosGUI/CatalogoIconos.h`](../../FunshiEngineGL/src/Herramientas/IconosGUI/CatalogoIconos.h)

### `class CatalogoIconos`

Реализация `IResolutorIconos`, объединяющая `IReglaIcono` (какой файл соответствует каждому типу компонента) с `IconosGUI` (который загружает этот файл как текстуру по требованию). Это механизм разрешения значков компонентов, используемый GUI.

| Функция | Описание |
|---|---|
| `CatalogoIconos(IconosGUI & iconos,const IReglaIcono & regla)` | Создаёт каталог, сохраняя невладеющие указатели на менеджер значков и правило. |
| `ImTextureID iconoPara(const std::string & tipo) const override` | Получает из правила путь к иконке типа компонента и загружает её через `IconosGUI::getIconoComponente`. Возвращает `ImTextureID_Invalid`, если отсутствует правило или менеджер, у типа нет иконки или изображение не удалось загрузить. |

## [`Herramientas/IconosGUI/IReglaIcono.h`](../../FunshiEngineGL/src/Herramientas/IconosGUI/IReglaIcono.h)

### `class IReglaIcono`

Интерфейс, определяющий, какой файл значка соответствует каждому типу компонента, и возвращающий путь относительно папки изображений. Это логика на CPU без графических зависимостей; `ReglaIconoCatalogo` реализует его, обращаясь к `CatalogoComponentes`.

| Функция | Описание |
|---|---|
| `virtual ~IReglaIcono() = default` | Виртуальный деструктор по умолчанию. |
| `virtual std::string rutaIconoPara(const std::string & tipo) const = 0` | Чисто виртуальный метод, возвращающий путь к иконке типа компонента относительно папки изображений движка или пустую строку, если у типа нет иконки. |

## [`Herramientas/IconosGUI/IResolutorIconos.h`](../../FunshiEngineGL/src/Herramientas/IconosGUI/IResolutorIconos.h)

### `class IResolutorIconos`

Интерфейс, разрешающий значок типа компонента в текстуру `ImTextureID`, которую отрисовывает GUI, изолируя инспектор от графического бэкенда и менеджера значков. Реализуется `CatalogoIconos`.

| Функция | Описание |
|---|---|
| `virtual ~IResolutorIconos() = default` | Виртуальный деструктор по умолчанию. |
| `virtual ImTextureID iconoPara(const std::string & tipo) const = 0` | Чисто виртуальный метод, возвращающий текстуру иконки типа компонента или `ImTextureID_Invalid`, если иконки нет или изображение не удалось загрузить. |

## [`Herramientas/IconosGUI/IconosGUI.h`](../../FunshiEngineGL/src/Herramientas/IconosGUI/IconosGUI.h)

### `class IconosGUI`

Менеджер текстур значков редактора. Загружает логотип при инициализации, а остальные значки (обозреватель, строка меню, расширения файлов и компоненты) — по требованию, кэшируя их как текстуры активного графического бэкенда и передавая их ImGui как `ImTextureID`.

| Функция | Описание |
|---|---|
| `IconosGUI()` | Конструктор по умолчанию: оставляет менеджер неинициализированным, без логотипа и с пустым кэшем. |
| `~IconosGUI()` | Уничтожает в активном графическом backend текстуру логотипа и все кешированные текстуры и очищает кеш и реестр иконок, загрузка которых не удалась. |
| `void init()` | Загружает логотип движка (`Logo/FunshiEngineGL_Isotipo_Blanco.png`), регистрирует его размеры, гарантируя минимальную высоту 1, и помечает менеджер как инициализированный. Последующие вызовы ничего не делают. |
| `bool estaInicializado() const` | Возвращает `true`, если `init` уже вызывался. |
| `ImTextureID getIconoCarpeta() const` | Возвращает текстуру иконки папки (`File-Image/folder.png`), загружая её по требованию. |
| `ImTextureID getIconoArchivo() const` | Возвращает текстуру иконки обычного файла (`File-Image/file.png`), загружая её по требованию. |
| `ImTextureID getIconoCpp() const` | Возвращает текстуру иконки исходника C++ (`File-Image/cpp.png`), загружая её по требованию. |
| `ImTextureID getIconoHpp() const` | Возвращает текстуру иконки заголовочного файла C++ (`File-Image/hpp.png`), загружая её по требованию. |
| `ImTextureID getIconoJava() const` | Возвращает текстуру иконки исходника Java (`File-Image/java.png`), загружая её по требованию. |
| `ImTextureID getIconoGameObject() const` | Возвращает текстуру иконки `GameObject` инспектора (`GUI-Image/Inspector/cubo.png`), загружая её по требованию. |
| `ImTextureID getIconoEscena() const` | Возвращает текстуру иконки сцены инспектора, загружая её по требованию. |
| `ImTextureID getIconoLogo() const` | Возвращает текстуру логотипа движка, загруженную в `init`, или `ImTextureID_Invalid`, если она не загружена. |
| `ImTextureID getIconoDepuracion() const` | Возвращает текстуру кнопки отладки строки меню, загружая её по требованию. |
| `ImTextureID getIconoPlay() const` | Возвращает текстуру кнопки воспроизведения строки меню, загружая её по требованию. |
| `ImTextureID getIconoPausa() const` | Возвращает текстуру кнопки паузы строки меню, загружая её по требованию. |
| `ImTextureID getIconoReset() const` | Возвращает текстуру кнопки перезапуска строки меню, загружая её по требованию. |
| `ImTextureID getIconoStop() const` | Возвращает текстуру кнопки остановки строки меню, загружая её по требованию. |
| `float aspectoLogo() const` | Возвращает соотношение ширины к высоте логотипа или 1, если он не загружен. |
| `ImTextureID getIconoPorExtension(const std::string & extension) const` | Возвращает текстуру иконки, соответствующей расширению файла (сравнивается в нижнем регистре): исходники C/C++/Java, модели, изображения, аудио, шрифты, данные и архивы; `.fnep` использует логотип, а неизвестное расширение — иконку обычного файла. |
| `ImTextureID getIconoComponente(const std::string & rutaRelativa)` | Возвращает текстуру иконки компонента, указанной путём относительно папки изображений, загружая и кэшируя её при первом обращении. |
| `static ImTextureID aImTexture(Rendering::Backend::Handle handle)` | Преобразует handle текстуры бэкенда в `ImTextureID`, используемый ImGui, запрашивая дескриптор у активного бэкенда. Возвращает `ImTextureID_Invalid`, если handle недействителен или бэкенд не предоставляет дескриптор. |
| `static Rendering::Backend::Handle cargarPNG(const char * nombrePNG)` | Загружает PNG из папки изображений как текстуру бэкенда, отбрасывая его размеры; делегирует перегрузке с шириной и высотой. |
| `static Rendering::Backend::Handle cargarPNG(const char * nombrePNG,int * ancho,int * alto)` | Разрешает путь к PNG с помощью `RutasIconos`, декодирует его в RGBA с помощью stb_image, создаёт 2D-текстуру с MIP-уровнями в активном бэкенде и записывает ширину и высоту. Возвращает хэндл или `kInvalidHandle` (с сообщением в `stderr`), если файл не существует, не декодируется или текстура не создаётся. |
| `ImTextureID obtenerIcono(const std::string & rutaRelativa) const` | Возвращает текстуру иконки по этому относительному пути из кэша; если её там нет, загружает и сохраняет. Сбойные пути запоминаются, чтобы не повторять попытки, и возвращают `ImTextureID_Invalid`, как и пустой путь. |

## [`Herramientas/IconosGUI/ReglaIconoCatalogo.h`](../../FunshiEngineGL/src/Herramientas/IconosGUI/ReglaIconoCatalogo.h)

### `class ReglaIconoCatalogo`

Реализация `IReglaIcono`, берущая путь к значку, объявленный каждым компонентом в `CatalogoComponentes`, и принимающая также псевдонимы имён, распознаваемые каталогом.

| Функция | Описание |
|---|---|
| `std::string rutaIconoPara(const std::string & tipo) const override` | Ищет тип в `CatalogoComponentes` и возвращает поле `icono` его дескриптора или пустую строку, если тип не зарегистрирован. |

## [`Herramientas/IconosGUI/RutasIconos.h`](../../FunshiEngineGL/src/Herramientas/IconosGUI/RutasIconos.h)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline std::string directorioEjecutable()` | Возвращает каталог исполняемого файла с завершающим разделителем, полученный с помощью `GetModuleFileNameA` в Windows или `/proc/self/exe` в Linux и вычисляемый один раз. Возвращает пустую строку, если его не удаётся определить. |
| `inline std::vector<std::string> carpetasRecurso(const std::string & sub)` | Возвращает папки-кандидаты для подпапки ресурсов `sub` (например, `Imagenes` или `Fuentes`) в порядке приоритета: сначала относительно каталога исполняемого файла, затем относительно рабочего каталога, с несколькими префиксами `../` и `FunshiEngineGL/`. |
| `inline std::vector<std::string> carpetasImagenes()` | Возвращает папки-кандидаты для подпапки `Imagenes`. |
| `inline std::string resolverRecurso(const std::string & sub,const std::string & nombreRelativo)` | Возвращает реальный путь к файлу `nombreRelativo` в первой папке-кандидате из `sub`, где он существует, сначала проверяя последнюю найденную папку для этой подпапки (кеш, защищённый mutex). Возвращает пустую строку, если файл не найден ни в одной. |
| `inline std::string resolverRuta(const std::string & nombreRelativo)` | Возвращает реальный путь к файлу относительно папки `Imagenes` или пустую строку, если он не существует. |
| `inline bool existe(const std::string & nombreRelativo)` | Возвращает `true`, если файл, путь которого задан относительно папки `Imagenes`, существует в какой-либо из папок-кандидатов. |

## [`Herramientas/LimitesSerializacion.h`](../../FunshiEngineGL/src/Herramientas/LimitesSerializacion.h)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline bool hayContenidoSuficiente(std::istream & in,std::size_t bytes)` | Сообщает, осталось ли в потоке не менее `bytes` для чтения, измеряя расстояние до конца с помощью `seekg` и восстанавливая позицию. Если поток не позволяет это определить, возвращает `true`. |
| `template<class T> bool leerLongitud(std::istream & in,T & longitud,std::size_t cota,std::size_t bytesPorElemento,std::size_t minimo=1)` | Считывает из двоичных данных длину типа `T` и проверяет её: она должна быть между `minimo` и `cota`, а поток должен содержать не менее `longitud * bytesPorElemento` байт. Возвращает `false`, если чтение не удалось или значение недопустимо, оставляя длину равной 0, если чтение не завершилось. |
| `inline bool longitudValida(std::istream & in,std::size_t longitud,std::size_t cota,std::size_t bytesPorElemento)` | Проверяет уже прочитанную длину: возвращает `false`, если она равна 0 или превышает `cota`, а иначе — достаточно ли в потоке байт для `longitud * bytesPorElemento`. |

## [`Herramientas/MaterialPresets.h`](../../FunshiEngineGL/src/Herramientas/MaterialPresets.h)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `static inline void bronze(Material & m)` | Настраивает `Material` с фоновым, диффузным, зеркальным коэффициентами и блеском бронзы. |
| `static inline void copper(Material & m)` | Настраивает `Material` с коэффициентами фонового, диффузного и зеркального отражения и блеском меди. |
| `static inline void chrome(Material & m)` | Настраивает `Material` с коэффициентами фонового, диффузного и зеркального отражения и блеском хрома. |
| `static inline void brass(Material & m)` | Настраивает `Material` с фоновым, диффузным, зеркальным коэффициентами и блеском латуни. |
| `static inline void jade(Material & m)` | Настраивает `Material` с коэффициентами фонового, диффузного, зеркального освещения и блеска нефрита. |
| `static inline void luz(Material & m)` | Настраивает `Material` как видимый источник света: фоновая, диффузная, зеркальная составляющие и блеск равны нулю, излучение жёлтое `(1, 1, 0)`. |

## [`Herramientas/PathUtils.h`](../../FunshiEngineGL/src/Herramientas/PathUtils.h)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline bool esSeparadorPath(char c)` | Указывает, является ли символ разделителем пути при сравнении путей: `/` и `\` в Windows, только `/` на остальных платформах. |
| `inline bool bytesRutaEquivalentes(char a,char b)` | Указывает, эквивалентны ли два байта пути: равны, оба являются разделителями согласно `esSeparadorPath` или, только в Windows, равны без учёта регистра. |
| `inline std::string::size_type indiceSeparadorFinal(const std::string & ruta)` | Возвращает индекс последнего разделителя пути согласно `esSeparadorPath` или `std::string::npos`, если в пути их нет. |
| `inline bool rutaBajo(const std::string & ruta,const std::string & prefijo)` | Указывает, равен ли `ruta` значению `prefijo` или находится ли под ним (префикс побайтово совпадает согласно `bytesRutaEquivalentes` и за ним следует разделитель), так что `srcA` не покрывает `srcAb`. |

## [`Herramientas/TreeGUI/TreeGUI.h`](../../FunshiEngineGL/src/Herramientas/TreeGUI/TreeGUI.h)

### `struct TreeIG::RowResult`

Результат, возвращаемый отрисовщиком строки дерева: `open` указывает, остался ли узел открытым (и нужно ли обходить его потомков), а `toggled` — переключил ли пользователь стрелку в этом кадре.

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `template<typename T,typename Fn> void forEachChild(TNodo<T> * node,Fn && fn)` | Вызывает `fn` для каждого дочернего узла, проходя непосредственно по его внутреннему списку дочерних узлов; ничего не делает, если у узла нет дочерних. |
| `template<typename T,typename Row,typename OpenSet,typename KeyOf> void drawTreeKeyed(ArbolEnlazado<T> * tree,Position<T> * pos,OpenSet & openState,Row && drawRow,KeyOf && keyOf,bool drawRoot=false)` | Обходит дерево в прямом порядке начиная с `pos` и вызывает `drawRow(elemento, estabaAbierto)` для каждого узла с `PushID` по целочисленному ключу или указателю, обновляя `openState` по ключу `keyOf(elemento)`, когда строка переключается, и вызывая `TreePop` для раскрытых узлов. Корень рассматривается как контейнер, если не задан `drawRoot`; нулевые элементы пропускаются. |
| `template<typename T,typename Row> void drawTree(ArbolEnlazado<T> * tree,Position<T> * pos,OpenState & openNodes,Row && drawRow)` | Рисует дерево с помощью `drawTreeKeyed`, используя в качестве ключа свёртывания указатель каждого элемента. |

## [`Herramientas/TypeUtils.h`](../../FunshiEngineGL/src/Herramientas/TypeUtils.h)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::string demangle(const char * name)` | Возвращает читаемое имя для имени типа RTTI: в GCC/Clang использует `abi::__cxa_demangle` (или исходное имя в случае неудачи), а в MSVC удаляет префикс class-key. |
| `std::string nombreSimpleTipo(const std::string & nombre)` | Возвращает простое переносимое имя типа: деманглирует его через `demangle`, удаляет префикс class-key и оставляет последний компонент после `::`. Принимает необработанные имена `typeid` или уже сохранённые. |
| `const std::string & nombreSimpleTipo(const std::type_info & tipo)` | Возвращает простое имя типа, описываемого `type_info`, то же, что `nombreSimpleTipo` даёт для его `name()`. Вычисляет его один раз для каждого типа и сохраняет в глобальном потокобезопасном кэше; последующие запросы возвращают ссылку на сохранённое имя, действительную всё время выполнения, без деманглинга и копирования. |

## [`Herramientas/TypeUtils.cpp`](../../FunshiEngineGL/src/Herramientas/TypeUtils.cpp)

### `struct (анонимное)::CacheNombresTipo`

Глобальный кэш простых имён типов: `std::shared_mutex` и отображение необработанного имени `typeid()` в простое имя. Никогда не уничтожается, поэтому к нему можно обращаться во время завершения программы.

### `struct (анонимное)::EntradaAtajoNombre`

Запись быстрого пути `nombreSimpleTipo` для каждого потока: адрес `type_info`, необработанное имя, сохранённое в глобальном кэше, и простое имя. Быстрый путь — массив `thread_local` из 64 записей, индексируемый адресом `type_info`; каждое попадание подтверждается сравнением необработанного имени.

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void quitarPrefijoClassKey(std::string & nombre)` | Удаляет из начала имени первый найденный префикс class-key (`class `, `struct `, `union ` или `enum `), изменяя полученную строку. |
| `CacheNombresTipo & cacheNombresTipo()` | Возвращает глобальный кэш имён типов, создаваемый при первом использовании и никогда не уничтожаемый. |
| `const std::pair<const std::string,std::string> & buscarOCalcularNombre(const std::type_info & tipo)` | Ищет тип в глобальном кэше по необработанному имени под блокировкой чтения; если его нет, вычисляет простое имя и вставляет его под блокировкой записи. Возвращает запись (необработанное имя, простое имя), ссылки на которую стабильны. |
