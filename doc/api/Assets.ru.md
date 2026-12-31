# Справочник API — Assets

[Español](Assets.md) · [English](Assets.en.md) · [Português](Assets.pt.md) · **Русский** · [Deutsch](Assets.de.md) · [日本語](Assets.ja.md)

Загружает, кеширует и описывает ресурсы проекта на CPU без зависимости от OpenGL: меши (`Mesh`, `AssetManager`, `AssimpMeshLoader`), изображения (`Image`, `TextureManager`, `StbImageLoader`), тайлсеты, геометрические примитивы и редактируемый холст спрайтов. Включает утилиты путей (`AssetPath`), классификацию файлов по типу (`TiposArchivo`) и исключения, выбрасываемые, когда ресурс отсутствует или не может быть загружен.

Каждый файл `FunshiEngineGL/src/` приводится со своими классами, структурами, объединениями и перечислениями; под каждым типом — таблица со всеми его функциями-членами. Функции, не принадлежащие типу (свободные, уровня пространства имён или внутренние для файла), перечислены в конце каждого файла.

## [`Assets/AssetException.h`](../../FunshiEngineGL/src/Assets/AssetException.h)

### `class AssetNotFoundException`

Исключение, производное от `RuntimeException`, выбрасываемое при запросе ассета, который не существует или не может быть найден (например, `AssetManager::getMesh` без зарегистрированного загрузчика).

| Функция | Описание |
|---|---|
| `explicit AssetNotFoundException(const std::string & assetPath)` | Создаёт исключение с сообщением "Asset no encontrado: ", за которым следует `assetPath`, и именем типа `AssetNotFoundException`. |

### `class AssetLoadException`

Исключение, производное от `RuntimeException`, указывающее, что ассет был найден, но его загрузка завершилась ошибкой (повреждённый файл, неподдерживаемый формат или пустая геометрия).

| Функция | Описание |
|---|---|
| `explicit AssetLoadException(const std::string & assetPath,const std::string & detail="")` | Создаёт исключение с сообщением "No se pudo cargar el asset '<ruta>'", к которому добавляются ": " и `detail`, если оно не пустое. |

## [`Assets/AssetPath.h`](../../FunshiEngineGL/src/Assets/AssetPath.h)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline std::string normalize(std::string path)` | Нормализует путь: преобразует `\` в `/`, схлопывает повторяющиеся косые черты и удаляет завершающую, сохраняя UNC-префикс `//` и корень диска `C:/`. Пути с префиксом `\\?\` или `\\.\` возвращаются без изменений. |
| `inline std::string lowercase(std::string s)` | Возвращает копию строки со всеми символами, приведёнными к нижнему регистру через `std::tolower`. |
| `inline std::string extension(const std::string & path)` | Возвращает расширение нормализованного пути без точки и в нижнем регистре (например, `obj`) или пустую строку, если в последнем компоненте нет точки. |
| `inline bool hasExtension(const std::string & path,const std::string & ext)` | Возвращает `true`, если расширение `path` совпадает с `ext` без учёта регистра. |
| `inline std::string join(const std::string & base,const std::string & rel)` | Объединяет базовый путь с относительным, вставляя `/`, и нормализует результат; если один из них пуст, возвращает другой в нормализованном виде. |
| `inline bool isAbsolute(const std::string & path)` | Возвращает `true`, если нормализованный путь является абсолютным согласно `std::filesystem::path::is_absolute`. |
| `inline std::string basename(const std::string & path)` | Возвращает имя последнего компонента пути без расширения (например, `models/cubo.obj` даёт `cubo`). |

## [`Assets/Imagenes/Image.h`](../../FunshiEngineGL/src/Assets/Imagenes/Image.h)

### `struct Image`

Изображение, декодированное на CPU, независимое от OpenGL, с шириной, высотой, количеством каналов (всегда 4, RGBA8) и вектором пикселей. Создаётся `ITextureLoader`, совместно используется `TextureManager` между материалами и загружается рендерером в GPU как `TextureGL`; каждый экземпляр имеет уникальный `idInstancia`.

| Функция | Описание |
|---|---|
| `static std::uint64_t generarIdInstancia()` | Возвращает уникальный возрастающий идентификатор для нового экземпляра `Image`, взятый из статического атомарного счётчика, начинающегося с 1. |
| `bool isEmpty() const` | Возвращает `true`, если у изображения нет пикселей. |

## [`Assets/Imagenes/LienzoSprite.h`](../../FunshiEngineGL/src/Assets/Imagenes/LienzoSprite.h)

### `struct ColorPixel`

Цвет RGBA с 8 битами на канал, используемый `LienzoSprite`; по умолчанию непрозрачный белый (255, 255, 255, 255).

| Функция | Описание |
|---|---|
| `bool operator ==(const ColorPixel & o) const` | Возвращает `true`, если четыре канала (r, g, b, a) равны каналам `o`. |
| `bool operator !=(const ColorPixel & o) const` | Возвращает `true`, если какой-либо канал отличается от `o`; это отрицание `operator==`. |

### `class LienzoSprite`

Холст пикселей RGBA на CPU для редактора спрайтов размером до 2048 px по стороне. Предоставляет инструменты кисти, линии, прямоугольника, эллипса, заливки, отражения, поворота и изменения размера, историю отмены/повтора до 50 шагов, загрузку изображений через stb_image и сохранение в PNG через miniz; ведёт счётчик версий и флаг изменения.

| Функция | Описание |
|---|---|
| `LienzoSprite() = default` | Конструктор по умолчанию: оставляет пустой холст (0x0, без пикселей и истории), который `valido()` считает недействительным. |
| `bool crearNuevo(int ancho,int alto,ColorPixel relleno={0, 0, 0, 0})` | Создаёт холст `ancho` x `alto`, заполненный `relleno` (по умолчанию прозрачным), очищает историю, увеличивает версию и помечает его как изменённый. Возвращает `false` без изменений, если какое-либо измерение меньше 1 или больше 2048. |
| `bool cargarDesdeArchivo(const std::string & rutaAbsoluta,std::string & error)` | Декодирует изображение `rutaAbsoluta` в RGBA через stb_image, заменяет содержимое холста, очищает историю и помечает его как неизменённый. Возвращает `false` и описывает причину в `error`, если его не удаётся декодировать или оно превышает 2048 px по стороне. |
| `bool guardarPng(const std::string & rutaAbsoluta,std::string & error) const` | Кодирует холст в PNG в памяти с помощью miniz, создаёт недостающие целевые папки и записывает файл в `rutaAbsoluta`. Возвращает `false` с причиной в `error`, если холст пуст либо не удались кодирование, создание папок или запись. |
| `int ancho() const` | Возвращает ширину холста в пикселях. |
| `int alto() const` | Возвращает высоту холста в пикселях. |
| `bool valido() const` | Возвращает `true`, если у холста положительные ширина и высота и непустой буфер пикселей. |
| `const std::vector<std::uint8_t> & pixeles() const` | Возвращает константную ссылку на буфер пикселей RGBA, построчно начиная с верхней строки. |
| `std::uint64_t version() const` | Возвращает счётчик версий, который увеличивается при каждом изменении содержимого; служит для определения момента повторной загрузки текстуры. |
| `bool modificado() const` | Возвращает `true`, если у холста есть изменения после последнего сохранения или загрузки. |
| `void marcarGuardado()` | Сбрасывает отметку изменения, указывая, что текущее содержимое уже сохранено. |
| `ColorPixel obtenerPixel(int x,int y) const` | Возвращает цвет пикселя (`x`, `y`) или прозрачный (0, 0, 0, 0), если холст недопустим или координата вне диапазона. |
| `void pintarPixel(int x,int y,ColorPixel color)` | Закрашивает один пиксель цветом `color`, если он внутри холста и его текущий цвет отличается; в этом случае увеличивает версию и помечает холст как изменённый. |
| `void pintarPincel(int cx,int cy,int radioPx,ColorPixel color,bool simetriaH=false,bool simetriaV=false)` | Закрашивает квадратный блок со стороной `radioPx` (ограниченной от 1 до 32) с центром в (`cx`, `cy`) и зеркально повторяет его по горизонтали, вертикали или обеим осям согласно `simetriaH` и `simetriaV`. Увеличивает версию и помечает холст как изменённый. |
| `void dibujarLinea(int x0,int y0,int x1,int y1,int radioPx,ColorPixel color,bool simetriaH=false,bool simetriaV=false)` | Проходит по линии между (`x0`, `y0`) и (`x1`, `y1`) алгоритмом Брезенхэма и применяет `pintarPincel` в каждой точке с указанными размером и симметриями. |
| `void dibujarRectangulo(int x0,int y0,int x1,int y1,bool relleno,int grosor,ColorPixel color)` | Рисует прямоугольник, ограниченный двумя углами, с отсечением по холсту, закрашенный или только с рамкой толщиной `grosor` пикселей (минимум 1). Увеличивает версию и помечает холст как изменённый. |
| `void dibujarElipse(int x0,int y0,int x1,int y1,bool relleno,ColorPixel color)` | Рисует эллипс, вписанный в прямоугольник по двум углам, с заливкой или контуром толщиной примерно в один пиксель, вычисляя нормализованное уравнение эллипса в каждом пикселе. Увеличивает версию и помечает холст как изменённый. |
| `int rellenarCubeta(int x,int y,ColorPixel nuevoColor)` | Выполняет заливку (BFS с 4-связностью) связной области цвета пикселя (`x`, `y`) цветом `nuevoColor`. Возвращает количество закрашенных пикселей или 0, если координата недопустима или цвет уже совпадает. |
| `void voltearHorizontal()` | Сохраняет снимок в истории и отражает холст слева направо; увеличивает версию и помечает холст как изменённый. |
| `void voltearVertical()` | Сохраняет снимок в истории и отражает холст сверху вниз; увеличивает версию и помечает холст как изменённый. |
| `void rotar90Horario()` | Сохраняет снимок и поворачивает холст на 90° по часовой стрелке, меняя местами ширину и высоту; увеличивает версию и помечает холст как изменённый. |
| `void limpiarRectangulo(int x0,int y0,int x1,int y1)` | Сохраняет snapshot и закрашивает прозрачным (0, 0, 0, 0) заполненный прямоугольник, ограниченный двумя углами. |
| `bool redimensionar(int nuevoAncho,int nuevoAlto,bool reescalarVecino=false)` | Меняет размер холста, предварительно сохраняя snapshot: обрезает или расширяет прозрачным от верхнего левого угла либо масштабирует методом ближайшего соседа, если `reescalarVecino` равно `true`. Возвращает `false`, если холст недопустим или размер вне диапазона 1..2048, и `true` без изменений, если размер тот же. |
| `void guardarSnapshot()` | Помещает текущее состояние (размеры и пиксели) в стек отмены, отбрасывает самое старое при превышении 50 записей и очищает стек повтора. Ничего не делает, если холст недопустим. |
| `bool puedeDeshacer() const` | Возвращает `true`, если в стеке отмены есть хотя бы один snapshot. |
| `bool puedeRehacer() const` | Возвращает `true`, если в стеке повтора есть хотя бы один snapshot. |
| `bool deshacer()` | Перемещает текущее состояние в стек повтора и восстанавливает последний снимок отмены; увеличивает версию и помечает холст как изменённый. Возвращает `false`, если отменять нечего. |
| `bool rehacer()` | Перемещает текущее состояние в стек отмены и восстанавливает последний снимок повтора; увеличивает версию и помечает холст как изменённый. Возвращает `false`, если повторять нечего. |
| `void escribirCrudo(int x,int y,ColorPixel c)` | Записывает цвет в пиксель (`x`, `y`), не затрагивая версию и отметку изменения; игнорирует координаты вне холста. |

### `struct LienzoSprite::Snapshot`

Сохранённое состояние холста для истории отмены/повтора: ширина, высота и полная копия пикселей RGBA.

## [`Assets/Imagenes/StbImageLoader.h`](../../FunshiEngineGL/src/Assets/Imagenes/StbImageLoader.h)

### `class StbImageLoader`

Реализация `ITextureLoader` на основе stb_image: декодирует изображения в 4-канальный RGBA и отражает их по вертикали, чтобы первая строка оказалась внизу, как ожидает OpenGL.

| Функция | Описание |
|---|---|
| `static void voltearVertical(Image & imagen)` | Инвертирует порядок строк изображения на копии его пикселей, не используя глобальный параметр stb_image. Ничего не делает, если размеры не положительны или буфер меньше чем ширина x высота x 4. |
| `std::shared_ptr<Image> load(const std::string & path) override` | Декодирует файл из `path` в RGBA через `stbi_load`, копирует его в новое вертикально перевёрнутое `Image` и возвращает его. Выбрасывает `TextureLoadException` с причиной от stb_image, если файл не существует или не может быть декодирован. |
| `static bool dimensiones(const std::string & path,int & ancho,int & alto)` | Читает только заголовок файла с помощью `stbi_info` и записывает его ширину и высоту в пикселях. Возвращает `false`, не изменяя выходные значения, если файл не существует или его формат невозможно определить; не выбрасывает исключений. |

## [`Assets/Imagenes/TextureException.h`](../../FunshiEngineGL/src/Assets/Imagenes/TextureException.h)

### `class TextureNotFoundException`

Исключение, производное от `RuntimeException`, которое выбрасывает `TextureManager`, когда запрашивается текстура, отсутствующая в кэше, и нет загрузчика для её загрузки.

| Функция | Описание |
|---|---|
| `explicit TextureNotFoundException(const std::string & texturePath)` | Создаёт исключение с сообщением "Textura no encontrada: ", за которым следует `texturePath`, и именем типа `TextureNotFoundException`. |

### `class TextureLoadException`

Исключение, производное от `RuntimeException`, указывающее, что изображение было найдено, но не могло быть декодировано или оказалось пустым.

| Функция | Описание |
|---|---|
| `TextureLoadException(const std::string & texturePath,const std::string & detail="")` | Создаёт исключение с сообщением "No se pudo cargar la textura '<ruta>'", к которому добавляются ": " и `detail`, если оно не пустое. |

## [`Assets/Imagenes/TextureManager.h`](../../FunshiEngineGL/src/Assets/Imagenes/TextureManager.h)

### `class ITextureLoader`

Интерфейс загрузки изображений с диска, который `TextureManager` получает через внедрение зависимостей. `StbImageLoader` реализует его с помощью stb_image; тесты без графического контекста могут использовать собственные реализации.

| Функция | Описание |
|---|---|
| `virtual ~ITextureLoader() = default` | Виртуальный деструктор по умолчанию. |
| `virtual std::shared_ptr<Image> load(const std::string & path) = 0` | Чисто виртуальная функция: должна вернуть декодированное в RGBA изображение из файла `path` или выбросить `TextureLoadException` при ошибке. |

### `class TextureManager`

Центральный реестр изображений на CPU, индексируемый по нормализованному пути: запрос того же пути возвращает тот же совместно используемый `Image`, поэтому каждый файл декодируется только один раз. Использует внедрённый `ITextureLoader`, ведёт счётчик версий, который меняется при каждом добавлении, удалении или инвалидации, и не раскрывает OpenGL; не копируется, но перемещается.

| Функция | Описание |
|---|---|
| `explicit TextureManager(std::unique_ptr<ITextureLoader> loader=nullptr)` | Создаёт пустой реестр, принимая владение `loader`, который может быть `nullptr`. |
| `~TextureManager() = default` | Деструктор по умолчанию: освобождает ссылки на кешированные изображения и загрузчик. |
| `TextureManager(const TextureManager &) = delete` | Копирующий конструктор удалён: `TextureManager` не копируется. |
| `TextureManager & operator =(const TextureManager &) = delete` | Удалённый оператор копирующего присваивания: `TextureManager` нельзя копировать. |
| `TextureManager(TextureManager &&) = default` | Перемещающий конструктор по умолчанию (`noexcept`): передаёт кэш, загрузчик и версию. |
| `TextureManager & operator =(TextureManager &&) = default` | Перемещающий оператор присваивания по умолчанию (`noexcept`). |
| `std::shared_ptr<const Image> getTexture(const std::string & path)` | Возвращает кэшированное изображение для нормализованного пути или, если его нет, загружает его загрузчиком и сохраняет в кэше. Выбрасывает `TextureNotFoundException`, если загрузчика нет, и `TextureLoadException`, если загрузчик завершается ошибкой или возвращает пустое изображение. |
| `void putTexture(const std::string & path,std::shared_ptr<Image> image)` | Вставляет или заменяет изображение, связанное с нормализованным путём, и увеличивает версию. Выбрасывает `TextureLoadException`, если изображение нулевое или пустое. |
| `bool containsTexture(const std::string & path) const` | Возвращает `true`, если для нормализованного пути есть кэшированное изображение. |
| `size_t textureCount() const` | Возвращает количество изображений в кеше. |
| `void removeTexture(const std::string & path)` | Удаляет из кеша изображение с нормализованным путём, если оно существует, и увеличивает версию. |
| `void invalidarTextura(const std::string & path)` | Удаляет изображение из кэша и увеличивает версию, чтобы следующий запрос снова прочитал его с диска, а рендереры перезагрузили свою GPU-текстуру; используется после редактирования и сохранения изображения. |
| `std::uint64_t version() const` | Возвращает монотонный счётчик изменений кеша (вставки, удаления и инвалидации). |
| `void clearUnusedTextures()` | Удаляет из кэша изображения, на которые ссылается только сам реестр (`use_count() == 1`), и увеличивает версию, если что-либо было удалено. |
| `void conservarSolo(const std::unordered_set<std::string> & rutasActivas)` | Удаляет изображения без внешних пользователей, нормализованный путь которых отсутствует в `rutasActivas`, сохраняя те, что ещё используются или входят в множество; увеличивает версию, если что-либо удалено. |
| `void setLoader(std::unique_ptr<ITextureLoader> loader)` | Заменяет загрузчик, используемый для загрузки изображений, отсутствующих в кеше. |
| `const ITextureLoader * loader() const` | Возвращает невладеющий указатель на текущий загрузчик или `nullptr`, если его нет. |

## [`Assets/Mallas/AssetManager.h`](../../FunshiEngineGL/src/Assets/Mallas/AssetManager.h)

### `class IMeshLoader`

Интерфейс загрузки мешей с диска, который `AssetManager` получает через внедрение зависимостей. `AssimpMeshLoader` реализует его с помощью Assimp; тесты без графического контекста могут использовать собственные реализации.

| Функция | Описание |
|---|---|
| `virtual ~IMeshLoader() = default` | Виртуальный деструктор по умолчанию. |
| `virtual std::shared_ptr<Mesh> load(const std::string & path) = 0` | Чисто виртуальная функция: должна вернуть меш, загруженный из `path`, или выбросить `AssetLoadException` при ошибке. |

### `class AssetManager`

Центральный реестр мешей на CPU, индексируемый по нормализованному пути: запрос того же пути возвращает тот же совместно используемый `Mesh`, поэтому файл разбирается только один раз. Использует внедрённый `IMeshLoader`, запоминает пути, загрузка которых завершилась ошибкой, чтобы не повторять ввод-вывод, и позволяет перезагрузить меш, не инвалидируя тех, кто хранит предыдущий; не копируется, но перемещается.

| Функция | Описание |
|---|---|
| `explicit AssetManager(std::unique_ptr<IMeshLoader> loader=nullptr)` | Создаёт пустой реестр, принимая владение `loader`, который может быть `nullptr`. |
| `~AssetManager() = default` | Деструктор по умолчанию: освобождает ссылки на меши, журнал сбоев и загрузчик. |
| `AssetManager(const AssetManager &) = delete` | Копирующий конструктор удалён: `AssetManager` не копируется. |
| `AssetManager & operator =(const AssetManager &) = delete` | Удалённый оператор копирующего присваивания: `AssetManager` нельзя копировать. |
| `AssetManager(AssetManager &&) = default` | Перемещающий конструктор по умолчанию (`noexcept`): передаёт кэш, зарегистрированные ошибки и загрузчик. |
| `AssetManager & operator =(AssetManager &&) = default` | Перемещающий оператор присваивания по умолчанию (`noexcept`). |
| `std::shared_ptr<const Mesh> getMesh(const std::string & path)` | Возвращает кэшированную сетку для нормализованного пути или загружает её загрузчиком и сохраняет. Если путь уже давал сбой, повторно выбрасывает `AssetLoadException`, не обращаясь к диску; выбрасывает `AssetNotFoundException` без загрузчика, а если загрузка не удалась или сетка оказалась пустой, регистрирует причину и повторно выбрасывает исключение. |
| `void putMesh(const std::string & path,std::shared_ptr<Mesh> mesh)` | Вставляет или заменяет меш нормализованного пути и удаляет зарегистрированный для этого пути сбой. Выбрасывает `AssetLoadException`, если меш нулевой или пустой. |
| `bool containsMesh(const std::string & path) const` | Возвращает `true`, если для нормализованного пути есть кэшированная сетка. |
| `size_t meshCount() const` | Возвращает количество мешей в кэше. |
| `void removeMesh(const std::string & path)` | Удаляет из кеша меш с нормализованным путём и забывает зарегистрированный для него сбой, если он был. |
| `void clearUnusedMeshes()` | Удаляет из кэша сетки, на которые ссылается только сам реестр (`use_count() == 1`). |
| `void clearFailedMeshes()` | Забывает все зарегистрированные сбои загрузки, так что при следующем `getMesh` эти пути будут загружаться повторно. |
| `bool hasFailedMesh(const std::string & path) const` | Возвращает `true`, если для нормализованного пути зарегистрирована ошибка загрузки. |
| `size_t failedMeshCount() const` | Возвращает количество путей с зарегистрированным сбоем загрузки. |
| `void reloadMesh(const std::string & path)` | Забывает сбой для пути и заново загружает меш загрузчиком, заменяя запись кеша новым `Mesh`; те, кто держит предыдущий, продолжают работать с корректными данными. Если пути не было в кеше, выполняет начальную загрузку через `getMesh`; выбрасывает `AssetLoadException`, если загрузчика нет. |
| `void setLoader(std::unique_ptr<IMeshLoader> loader)` | Заменяет загрузчик и забывает все зарегистрированные сбои, чтобы пути можно было загрузить повторно. |
| `const IMeshLoader * loader() const` | Возвращает невладеющий указатель на текущий загрузчик или `nullptr`, если его нет. |

## [`Assets/Mallas/AssimpMeshLoader.h`](../../FunshiEngineGL/src/Assets/Mallas/AssimpMeshLoader.h)

### `class AssimpMeshLoader`

Реализация `IMeshLoader` на основе Assimp: считывает вершины, нормали, касательные, UV, индексы, подмеши по материалам и, если есть кости, скелет с его анимациями. Без `FUNSHI_USE_ASSIMP` загрузка всегда выбрасывает `AssetLoadException`.

| Функция | Описание |
|---|---|
| `std::shared_ptr<Mesh> load(const std::string & path) override` | Импортирует файл через Assimp (триангуляция, сглаженные нормали и касательные; предварительно преобразует вершины, если костей нет) и строит `Mesh` с подмешами по материалам, нормализованными влияниями костей, скелетом и клипами. Пересчитывает нулевые нормали и регистрирует диагностику, если более половины граней инвертированы; выбрасывает `AssetLoadException`, если чтение не удалось или геометрии нет. |
| `bool puedeLeerFormato(const std::string &)` | Вариант, компилируемый, когда `FUNSHI_USE_ASSIMP` не определён: всегда возвращает `false`, поскольку без Assimp нет импортируемых 3D-форматов. |
| `static bool puedeLeerFormato(const std::string & path)` | Возвращает `true`, если в Assimp зарегистрирован импортёр для расширения файла (запрашивает `aiIsExtensionSupported`); возвращает `false`, если у пути нет расширения. |

## [`Assets/Mallas/AssimpMeshLoader.cpp`](../../FunshiEngineGL/src/Assets/Mallas/AssimpMeshLoader.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::string nombreMaterial(const aiScene * scene,unsigned int indice)` | Возвращает имя материала с индексом `indice` в сцене Assimp или пустую строку, если сцена нулевая, индекс вне диапазона или у материала нет имени. |
| `glm::mat4 aGlmMat4(const aiMatrix4x4 & m)` | Преобразует `aiMatrix4x4` (построчный) в `glm::mat4` (постолбцовый), транспонируя его элементы. |
| `void agregarInfluencia(std::array<int,kMaxInfluenciasVertice> & ids,std::array<float,kMaxInfluenciasVertice> & pesos,int boneId,float peso)` | Добавляет влияние кости на вершину: сохраняет его в первую свободную позицию с весом 0 или, если такой нет, заменяет влияние с наименьшим весом, когда новый вес больше. Игнорирует веса, меньшие или равные 0. |
| `void construirJerarquiaNodos(const aiNode * nodo,int indicePadre,DatosEsqueleto & esqueleto)` | Рекурсивно обходит дерево узлов Assimp и добавляет в `esqueleto.nodos` каждый узел с его именем, локальной трансформацией, индексом родителя и индексом кости, если его имя присутствует в `mapaHuesos`. |
| `void cargarAnimaciones(const aiScene * scene,DatosEsqueleto & esqueleto)` | Преобразует каждую анимацию сцены в `ClipEsqueletico` с именем (или `Animacion_<n>`, если имени нет), длительностью и тиками в секунду (по умолчанию 25), копируя по каналам ключи позиции, поворота и масштаба. |

## [`Assets/Mallas/Mesh.h`](../../FunshiEngineGL/src/Assets/Mallas/Mesh.h)

### `struct SubMalla`

Область `Mesh` с собственным материалом: имя материала, объявленное в файле, и непрерывный диапазон индексов (`indiceInicio`, `indiceCantidad`), которым она отрисовывается.

### `struct Mesh`

Геометрия меша на CPU, независимая от OpenGL: вершины, нормали, касательные, бикасательные, два набора UV, индексы, подмеши по материалам и необязательные данные скиннинга (кости на вершину и `DatosEsqueleto`). Создаётся загрузчиками или процедурным кодом, совместно используется `AssetManager` и загружается рендерером в GPU; имеет уникальный `idInstancia` и ревизию геометрии для редактируемых мешей.

| Функция | Описание |
|---|---|
| `static std::uint64_t generarIdInstancia()` | Возвращает уникальный возрастающий идентификатор для нового экземпляра `Mesh`, взятый из статического атомарного счётчика, начинающегося с 1. |
| `bool isEmpty() const` | Возвращает `true`, если у меша нет вершин. |
| `bool hasNormals() const` | Возвращает `true`, если имеется ровно одна нормаль на вершину, не проверяя, что они ненулевые. |
| `bool hasValidNormals() const` | Возвращает `true`, если имеется одна нормаль на вершину и хотя бы одна имеет длину больше 1e-6. |
| `bool hasTangents() const` | Возвращает `true`, если на каждую вершину приходится одна касательная и одна бикасательная. |
| `bool hasUvs() const` | Возвращает `true`, если имеется ровно одна UV-координата на вершину. |
| `bool hasSkinning() const` | Возвращает `true`, если у меша есть скелет с костями и списки идентификаторов и весов костей, согласованные с вершинами. |
| `bool computeNormals(bool soloFaltantes=false)` | Вычисляет повершинные нормали, накапливая векторное произведение каждого треугольника (взвешенное по площади) и нормализуя результат; вершины без граней получают нулевую нормаль. С `soloFaltantes` заполняет только нулевые нормали. Возвращает `false`, если нет триангулированных индексов. |
| `bool computeTangents()` | Вычисляет повершинные касательные и бикасательные по позициям и UV каждого треугольника, пропуская грани с вырожденной площадью UV, и нормализует их. Возвращает `false`, если отсутствуют UV, нормали или триангулированные индексы. |
| `bool computeBounds(vec3 & outMin,vec3 & outMax) const` | Вычисляет выровненный по осям ограничивающий бокс (AABB) в локальном пространстве и записывает его в `outMin` и `outMax`. Возвращает `false`, если у сетки нет вершин. |
| `float proporcionCarasInvertidas() const` | Возвращает долю (0..1) треугольников, лицевая сторона которых по обходу против часовой стрелки направлена противоположно сумме их нормалей; игнорирует вырожденные треугольники или треугольники с нулевыми нормалями и возвращает 0, если измеримых нет. |
| `const SubMalla * regionDeIndice(unsigned int indice) const` | Возвращает подмеш, диапазон которого содержит `indice`, или `nullptr`, если ни один его не содержит (включая случай меша без подмешей). |

## [`Assets/Mallas/Primitivas2D.h`](../../FunshiEngineGL/src/Assets/Mallas/Primitivas2D.h)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline Mesh quad()` | Возвращает `Mesh` с именем `quad2D`: квадрат 1x1 с центром в начале координат в плоскости XY (Z = 0), с UV от (0,0) до (1,1) и двумя треугольниками; это базовый меш рендерера спрайтов. |

## [`Assets/Mallas/Primitivas3D.h`](../../FunshiEngineGL/src/Assets/Mallas/Primitivas3D.h)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline Mesh esferaUV(int filas=16,int columnas=24,float radio=1.0f)` | Генерирует UV-сферу радиуса `radio` с `filas` кольцами и `columnas` сегментами: вершины полюсов и колец с нормалями наружу, UV в [0,1] и триангулированными индексами. Возвращает пустую сетку, если `filas` < 2, `columnas` < 3 или `radio` <= 0. |

## [`Assets/Tiles/Tileset.h`](../../FunshiEngineGL/src/Assets/Tiles/Tileset.h)

### `enum TipoColisionTile`

Форма коллизии типа тайла: `Ninguna`, `CajaCompleta`, `Rectangulo` или `Poligono`, с нормализованными координатами в [0,1] и началом координат в левом верхнем углу.

### `struct PuntoColisionTile`

Вершина полигона коллизии тайла в нормализованных координатах [0,1] внутри тайла.

### `struct ColisionTile`

Форма коллизии тайла: тип, границы прямоугольника (`minX`, `minY`, `maxX`, `maxY`) и вершины полигона в координатах, нормализованных относительно тайла.

| Функция | Описание |
|---|---|
| `bool tieneColision() const` | Возвращает `true`, если форма участвует в коллизиях: `false` для `Ninguna`, прямоугольник — при ширине и высоте больше 1e-4, многоугольник — при наличии не менее 3 вершин и всегда `true` для `CajaCompleta`. |

### `struct Tileset`

Метаданные тайлсета для компонента `Tilemap`: путь к изображению-атласу, размеры изображения и тайла, отступ, интервал, строки, столбцы, количество тайлов и коллизия для каждого тайла. Загружается и сохраняется в подмножестве JSON-формата Tiled и не зависит от OpenGL; идентификаторы тайлов начинаются с 1 (0 означает пустую ячейку).

| Функция | Описание |
|---|---|
| `bool esValido() const` | Возвращает `true`, если размеры изображения и тайла и количество строк и столбцов положительны. |
| `bool esSolido(std::uint32_t id) const` | Возвращает `true`, если у тайла `id` (нумерация с 1) есть допустимая форма коллизии или он помечен как твёрдый; id 0 никогда не бывает твёрдым. |
| `ColisionTile colisionDe(std::uint32_t id) const` | Возвращает форму коллизии тайла `id` (нумерация с 1): явно заданную, полный бокс, если тайл только помечен как твёрдый, или коллизию `Ninguna` в остальных случаях или если `id` равен 0. |
| `void fijarColision(std::uint32_t id,const ColisionTile & col)` | Назначает форму коллизии тайла `id` (нумерация с 1), при необходимости изменяет размер внутренних векторов до `tileCount` и обновляет его отметку твёрдости. Игнорирует id 0 и id вне диапазона. |
| `void uvDeTile(std::uint32_t id,float out[4]) const` | Записывает в `out` UV-область `[u0, v0, u1, v1]` тайла `id` (с отсчётом от 1) с учётом поля и интервала, с инвертированной V для текстуры, перевёрнутой при загрузке, и внутренним отступом в полтекселя. Оставляет (0, 0, 1, 1), если тайлсет недопустим или id вне диапазона. |
| `std::string rutaImagenAbsoluta(const std::string & rutaTilesetAbs) const` | Возвращает абсолютный путь к изображению, объединяя папку `rutaTilesetAbs` с относительным путём `rutaImagen`, или пустую строку, если изображения нет. |

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool cargarTilesetDesdeJson(const std::string & rutaAbsoluta,Tileset & out,std::string & error)` | Читает JSON из `rutaAbsoluta`, проверяет изображение и размеры, вычисляет столбцы, строки и количество тайлов и загружает коллизию каждого тайла (объект `collision` или свойство `solid`) в `out`. Возвращает `false` с причиной в `error`, если файл не открывается, не является корректным JSON (регистрируется как диагностика) или отсутствуют поля. |
| `bool guardarTilesetAJson(const std::string & rutaAbsoluta,const Tileset & tileset,std::string & error)` | Записывает тайлсет в `rutaAbsoluta` как JSON с отступами, сохраняя существующие поля файла, обновляя размеры и заменяя `tiles` записями с коллизией (свойство `solid` и объект `collision`). Возвращает `false` с причиной в `error`, если путь или тайлсет недопустимы или запись невозможна. |

## [`Assets/Tiles/Tileset.cpp`](../../FunshiEngineGL/src/Assets/Tiles/Tileset.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `int leerEntero(const nlohmann::json & objeto,const char * campo,int porDefecto)` | Возвращает целочисленное значение поля `campo` объекта JSON или `porDefecto`, если поле не существует или не является целым числом. |
| `float acotarUnitario(float v)` | Ограничивает значение интервалом [0, 1]. |
| `ColisionTile leerColisionJson(const nlohmann::json & colObj)` | Преобразует объект JSON `collision` тайла в `ColisionTile`: `full` даёт полный бокс, `rect` — прямоугольник с координатами, ограниченными [0,1], а `polygon` — многоугольник до 8 точек (допустим при 3 и более). Любое другое содержимое даёт коллизию `Ninguna`. |

## [`Assets/Tiles/TilesetDesdeImagen.h`](../../FunshiEngineGL/src/Assets/Tiles/TilesetDesdeImagen.h)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::string rutaTilesetDeImagen(const std::string & rutaImagen)` | Возвращает путь к тайлсету, связанному с изображением: тот же путь с расширением, заменённым на `.tileset.json`. |
| `bool escribirTilesetDesdeImagen(const std::string & rutaImagen,int anchoImagen,int altoImagen,int anchoTile,int altoTile,std::string & rutaTileset,std::string & error)` | Записывает рядом с изображением JSON-тайлсет с регулярной сеткой тайлов указанного размера (без полей и промежутков) и возвращает его путь в `rutaTileset`. Возвращает `false` с причиной в `error`, если тайл недопустим или больше изображения либо файл не удаётся записать. |

## [`Assets/Tipos/TiposArchivo.h`](../../FunshiEngineGL/src/Assets/Tipos/TiposArchivo.h)

### `enum TipoArchivo`

Классификация файла проекта для определения того, какой объект или компонент создать при его перетаскивании в сцену или инспектор: `Desconocido`, `Prefab`, `Modelo3D`, `Imagen`, `Audio`, `Tileset`, `PerfilParticulas`, `ClipAnimacion`, `GrafoAnimacion`, `InterfazHtml`, скрипты C++/Java/Rust/Kotlin и `Proyecto`.

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::string extension(const std::string & ruta)` | Возвращает расширение файла в нижнем регистре, включая точку (например, `.png`), или пустую строку, если расширения нет. |
| `TipoArchivo clasificar(const std::string & ruta)` | Классифицирует файл по расширению как `TipoArchivo`; для `.json` читает до 4 МиБ файла и определяет тип по содержимому с помощью `clasificarJson`, возвращая `Desconocido`, если файл не открывается или превышает этот размер. |
| `TipoArchivo clasificarJson(const std::string & texto)` | Классифицирует текст JSON по его ключам: `Tileset`, если есть `tilewidth`, `tileheight` и `image`; `PerfilParticulas`, если есть `vida` и `velocidad`; `GrafoAnimacion` со списками `estados` и `transiciones`; `ClipAnimacion` со списком `keyframes`; в противном случае или если разбор не удаётся — `Desconocido`. |
| `const char * nombre(TipoArchivo tipo)` | Возвращает понятное имя типа для подсказок и сообщений (например, "Modelo 3D" или "Perfil de particulas") или "Desconocido". |

## [`Assets/Tipos/TiposArchivo.cpp`](../../FunshiEngineGL/src/Assets/Tipos/TiposArchivo.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool esUna(const std::string & ext,std::initializer_list<const char * > lista)` | Возвращает `true`, если `ext` равно одному из расширений `lista`. |
