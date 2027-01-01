# Справочник API — Rendering

[Español](Rendering.md) · [English](Rendering.en.md) · [Português](Rendering.pt.md) · **Русский** · [Deutsch](Rendering.de.md) · [日本語](Rendering.ja.md)

Каждый файл `FunshiEngineGL/src/` приводится со своими классами, структурами, объединениями и перечислениями; под каждым типом — таблица со всеми его функциями-членами. Функции, не принадлежащие типу (свободные, уровня пространства имён или внутренние для файла), перечислены в конце каждого файла.

## Rendering/Backend

Слой графической абстракции движка. `IRenderBackend` определяет контракт на основе непрозрачных handle-ов для мешей, пакетов линий и частиц, 2D-текстур, массивов и cubemap, программ shader-ов и uniform-ов, render target, карт теней, чтения пикселей и состояния конвейера; `OpenGL3Backend` реализует его на OpenGL 3.3 core или OpenGL ES 3 с функциями, загружаемыми по указателю, `CapacidadesGrafico` описывает необязательные функции реального контекста, а `CacheEstadoGL` запоминает состояние GL, меняющееся при каждой отрисовке, чтобы не повторять вызовы.

### [`Rendering/Backend/CacheEstadoGL.h`](../../FunshiEngineGL/src/Rendering/Backend/CacheEstadoGL.h)

#### `class Rendering::Backend::CacheEstadoGL`

Копия состояния OpenGL, которое бэкенд меняет при каждой отрисовке: используемая программа, смешивание и его функция, тест и маска глубины, смещение полигонов, активный текстурный блок и текстура, привязанная к каждой паре (блок, цель) первых 32 блоков. Не вызывает GL: каждый метод получает устанавливаемое значение, запоминает его и возвращает `true`, только если оно отличается от запомненного или то неизвестно, то есть когда вызов GL нужен. Корректна, только если каждое изменение этого состояния проходит через неё; инвалидируется после кода, который сам обращается к GL, или в новом контексте.

| Функция | Описание |
|---|---|
| `CacheEstadoGL()` | Создаёт копию со всем состоянием неизвестным. |
| `void invalidar()` | Забывает всё запомненное состояние, включая активный блок и текстуры: следующий вызов каждого состояния возвращает `true`. |
| `bool programa(std::uint32_t nombre)` | Запоминает используемую программу (`glUseProgram`); возвращает `true`, если она изменилась. |
| `void programaBorrado(std::uint32_t nombre)` | Если `nombre` — запомненная программа, делает её неизвестной (GL может повторно использовать имя). |
| `bool mezcla(bool activa)` | Запоминает, включён ли `GL_BLEND`; возвращает `true`, если изменилось. |
| `bool funcionMezcla(int modo)` | Запоминает функцию смешивания, определяемую режимом смешивания бэкенда; возвращает `true`, если изменилась. |
| `bool pruebaProfundidad(bool activa)` | Запоминает, включён ли `GL_DEPTH_TEST`; возвращает `true`, если изменилось. |
| `bool mascaraProfundidad(bool escribe)` | Запоминает значение `glDepthMask`; возвращает `true`, если изменилось. |
| `bool desplazamiento(bool activo)` | Запоминает, включён ли `GL_POLYGON_OFFSET_FILL`; возвращает `true`, если изменилось. |
| `bool valoresDesplazamiento(float factor,float unidades)` | Запоминает коэффициент и единицы `glPolygonOffset`; возвращает `true`, если что-то изменилось. |
| `bool unidadActiva(int unidad)` | Запоминает активный текстурный блок (`glActiveTexture`); возвращает `true`, если он изменился. |
| `bool textura(ObjetivoTextura objetivo,std::uint32_t nombre)` | Запоминает текстуру, привязанную к цели активного блока (`glBindTexture`), в том числе при созданиях и загрузках, которые привязывают к нему; возвращает `true`, если изменилось. При неизвестном активном блоке или блоке за пределами запоминаемых возвращает `true`, ничего не запоминая. |
| `void texturaBorrada(std::uint32_t nombre)` | Делает неизвестными блоки и цели, к которым была привязана текстура `nombre`. |
| `static bool cambiarBool(int & anotado,bool valor)` | Запоминает логическое состояние и возвращает `true`, если оно отличалось от запомненного. |

#### `enum Rendering::Backend::CacheEstadoGL::ObjetivoTextura`

Цель привязки текстуры внутри блока: `Textura2D`, `Cubo` или `Arreglo2D`; каждая запоминается отдельно.

### [`Rendering/Backend/CapacidadesGrafico.h`](../../FunshiEngineGL/src/Rendering/Backend/CapacidadesGrafico.h)

#### `struct Rendering::CapacidadesGrafico`

Фактические возможности графического контекста: основная и дополнительная версии, признак OpenGL ES и наличие вычислительных shader, косвенной отрисовки, множественной отрисовки диапазонов и асинхронного чтения через fence и PBO. Без контекста все поля остаются `false`/0; используется для выбора необязательных путей рендеринга и в статистике.

### [`Rendering/Backend/GLFuncs.h`](../../FunshiEngineGL/src/Rendering/Backend/GLFuncs.h)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `template<typename T> inline void cargarFuncion(const char * nombre,T & destino)` | Если указатель `destino` null, разрешает его по имени через `eglGetProcAddress` в OpenGL ES или `glfwGetProcAddress` на настольных платформах. |
| `inline bool init()` | Разрешает указатели на функции OpenGL, используемые бэкендом (прямое присваивание в OpenGL ES, загрузка по имени на десктопе), и возвращает `true`, только если разрешены все обязательные; результат сохраняется в `inicializado`. |
| `inline bool available()` | Указывает, разрешила ли последняя загрузка функций OpenGL все обязательные функции. |
| `inline bool instanciadoDisponible()` | Сообщает, доступны ли функции инстансной отрисовки (делитель атрибутов, инстансная отрисовка и отключение атрибутов). |
| `inline bool lecturaAsincronaDisponible()` | Сообщает, доступны ли функции асинхронного чтения (fences и отображение буферов). |

### [`Rendering/Backend/IRenderBackend.h`](../../FunshiEngineGL/src/Rendering/Backend/IRenderBackend.h)

#### `struct Rendering::Backend::MeshData`

Геометрия на CPU для загрузки в GPU: указатели и количества вершин, нормалей, UV, касательных, бикасательных, индексов и, при необходимости, идентификаторы и веса костей (4 float на вершину) для скиннинга.

#### `enum Rendering::Backend::TextureFilter`

Фильтр выборки 2D-текстур: `Linear` (сглаживание, по умолчанию) или `Nearest` (чёткие края для пиксель-арта).

#### `enum Rendering::Backend::TextureFormat`

Формат пикселей 2D-изображения: `RGBA8` (4 байта, цвет), `R8` (1 байт, маски) или `R16` (один `uint16_t`, высоты, которые shader читает в диапазоне [0, 1]).

#### `struct Rendering::Backend::Image2D`

Изображение на CPU для создания или обновления 2D-текстур: ширина, высота, указатель на пиксели, формат, признак генерации mipmap, фильтр и признак привязки к краю.

#### `enum Rendering::Backend::DepthFunc`

Функция сравнения глубины, предоставляемая интерфейсом: `Less` (базовая для конвейера) или `LessEqual` (принимает фрагменты на дальней плоскости, используется для фона Skybox).

#### `enum Rendering::Backend::BlendMode`

Режим смешивания пакета: `Alpha` (обычное смешивание с тем, что находится под ним) или `Additive` (складывает цвет).

#### `class Rendering::Backend::IRenderBackend`

Контракт графического бэкенда: создаёт и уничтожает ресурсы GPU по непрозрачным handle (меши, пакеты линий и частиц, 2D-текстуры, массивы, cubemap, программы, render target и цели глубины), выполняет отрисовку программируемым конвейером и управляет состоянием framebuffer. Реализуется `OpenGL3Backend`; потребители в движке не используют графический API напрямую.

| Функция | Описание |
|---|---|
| `virtual ~IRenderBackend() = default` | Виртуальный деструктор по умолчанию. |
| `virtual bool init() = 0` | Чисто виртуальный метод: загружает функции графического API и возвращает `false`, если современный конвейер недоступен. |
| `virtual bool available() const = 0` | Чисто виртуальный метод: указывает, инициализирован ли бэкенд и пригоден ли он к использованию. |
| `virtual void shutdown()` | Освобождает внутренние ресурсы backend, пока графический контекст ещё жив; реализация по умолчанию ничего не делает. |
| `virtual Handle createMesh(const MeshData & data) = 0` | Чисто виртуальный метод: загружает геометрию из `data` на GPU и возвращает хэндл сетки. |
| `virtual void destroyMesh(Handle mesh) = 0` | Чисто виртуальный метод: освобождает сетку с заданным хэндлом. |
| `virtual void drawMesh(Handle mesh,unsigned int firstIndex,unsigned int indexCount) = 0` | Чисто виртуальный метод: рисует `indexCount` индексов сетки начиная с `firstIndex`. |
| `virtual void drawMeshRangos(Handle mesh,const unsigned int * inicios,const unsigned int * cantidades,unsigned int rangos)` | Рисует несколько диапазонов индексов одной и той же сетки; реализация по умолчанию вызывает `drawMesh` по одному разу на диапазон. |
| `virtual bool soportaInstanciado() const` | Указывает, поддерживает ли backend инстансинг; по умолчанию возвращает `false`. |
| `virtual CapacidadesGrafico capacidades() const` | Возвращает фактические возможности графического контекста; по умолчанию все выключены. |
| `virtual void drawMeshInstanced(Handle,const float *,unsigned int,unsigned int,unsigned int)` | Рисует `cantidad` экземпляров диапазона сетки с заданными матрицами модели (16 float на экземпляр); реализация по умолчанию ничего не делает. |
| `virtual Handle createLineBatch(const float * vertices,std::size_t vertexCount) = 0` | Чисто виртуальный метод: создаёт пакет линий с вершинами, расширенными `LineBuilder` (12 float на вершину), и возвращает его хэндл. |
| `virtual void destroyLineBatch(Handle batch) = 0` | Чисто виртуальный метод: освобождает пакет линий. |
| `virtual void updateLineBatch(Handle batch,const float * vertices,std::size_t vertexCount) = 0` | Чисто виртуальный метод: повторно загружает вершины существующего пакета линий. |
| `virtual void drawLineBatch(Handle batch,unsigned int vertexCount) = 0` | Чисто виртуальный метод: рисует `vertexCount` вершин пакета линий как треугольники. |
| `virtual Handle createParticulasBatch(const float * vertices,std::size_t vertexCount) = 0` | Чисто виртуальный метод: создаёт пакет частиц с вершинами `ParticulasBuilder` (9 float на вершину: позиция, UV и RGBA) и возвращает его хэндл. |
| `virtual void destroyParticulasBatch(Handle batch) = 0` | Чисто виртуальный метод: освобождает пакет частиц. |
| `virtual void updateParticulasBatch(Handle batch,const float * vertices,std::size_t vertexCount) = 0` | Чисто виртуальный метод: повторно загружает вершины существующего пакета частиц. |
| `virtual void drawParticulasBatch(Handle batch,unsigned int vertexCount) = 0` | Чисто виртуальный метод: рисует `vertexCount` вершин пакета частиц как треугольники. |
| `virtual Handle createTexture2D(const Image2D & image) = 0` | Чисто виртуальный метод: создаёт 2D-текстуру из изображения и возвращает её хэндл. |
| `virtual void destroyTexture2D(Handle texture) = 0` | Чисто виртуальный метод: освобождает 2D-текстуру. |
| `virtual void bindTexture2D(Handle texture,int unit) = 0` | Чисто виртуальный метод: привязывает 2D-текстуру к текстурному блоку `unit`. |
| `virtual void updateTexture2D(Handle texture,const Image2D & image) = 0` | Чисто виртуальный метод: перезаписывает содержимое 2D-текстуры; если размеры совпадают, загружает пиксели без перераспределения хранилища, а если меняются — перераспределяет его. |
| `virtual void updateTexture2DRegion(Handle texture,int x,int y,const Image2D & image) = 0` | Чисто виртуальный метод: перезаписывает прямоугольник 2D-текстуры начиная с (`x`, `y`) пикселями изображения в формате текстуры. |
| `virtual Handle createTexture2DArray(const DescArregloTexturas2D &)` | Создаёт пустой массив 2D-текстур согласно дескриптору; реализация по умолчанию возвращает `kInvalidHandle`. |
| `virtual void destroyTexture2DArray(Handle)` | Освобождает массив 2D-текстур; реализация по умолчанию ничего не делает. |
| `virtual void bindTexture2DArray(Handle,int)` | Привязывает массив 2D-текстур к текстурному блоку; реализация по умолчанию ничего не делает. |
| `virtual void updateTexture2DArray(Handle,int,int,int,const Image2D &)` | Записывает прямоугольник слоя массива пикселями изображения; реализация по умолчанию ничего не делает. |
| `virtual void generateMipmaps2DArray(Handle)` | Заново генерирует цепочку MIP-уровней массива, созданного с MIP-уровнями; реализация по умолчанию ничего не делает. |
| `virtual Handle createTextureCube(const ImageCube & image) = 0` | Чисто виртуальный метод: создаёт кубическую текстуру из шести граней и возвращает её хэндл. |
| `virtual void destroyTextureCube(Handle texture) = 0` | Чисто виртуальный метод: освобождает кубическую текстуру. |
| `virtual void bindTextureCube(Handle texture,int unit) = 0` | Чисто виртуальный метод: привязывает cubemap-текстуру к текстурному блоку `unit`. |
| `virtual Handle createProgram(const char * vertexSource,const char * fragmentSource) = 0` | Чисто виртуальный метод: компилирует и компонует программу шейдеров из исходников вершинного и фрагментного шейдеров и возвращает её хэндл; при неудаче может выбросить исключение, специфичное для бэкенда. |
| `virtual void destroyProgram(Handle program) = 0` | Чисто виртуальный метод: освобождает программу шейдеров. |
| `virtual void useProgram(Handle program) = 0` | Чисто виртуальный метод: активирует программу shader-ов. |
| `virtual int uniformLocation(Handle program,const char * name) = 0` | Чисто виртуальный метод: возвращает расположение uniform `name` в программе. |
| `virtual void setUniformMat4(int location,const glm::mat4 & value) = 0` | Чисто виртуальный метод: загружает матрицу 4x4 в uniform с заданным расположением. |
| `virtual void setUniformMat4Array(int location,const glm::mat4 * values,int count)` | Загружает массив из `count` матриц 4x4; реализация по умолчанию загружает только первую. |
| `virtual void setUniformMat3(int location,const glm::mat3 & value) = 0` | Чисто виртуальный метод: загружает матрицу 3x3 в uniform. |
| `virtual void setUniformVec2(int,float,float)` | Загружает `vec2` в uniform; реализация по умолчанию ничего не делает. |
| `virtual void setUniformVec3(int location,const glm::vec3 & value) = 0` | Чисто виртуальный метод: загружает `vec3` в uniform. |
| `virtual void setUniformVec4(int location,const float * value) = 0` | Чисто виртуальный метод: загружает `vec4` (четыре значения с плавающей точкой) в uniform. |
| `virtual void setUniformFloat(int location,float value) = 0` | Чисто виртуальный метод: загружает значение с плавающей точкой в uniform. |
| `virtual void setUniformInt(int location,int value) = 0` | Чисто виртуальный метод: загружает целое число в uniform. |
| `virtual Handle createRenderTarget(int width,int height) = 0` | Чисто виртуальный метод: создаёт render target с цветовой текстурой размером `width` на `height` и возвращает его хэндл. |
| `virtual void destroyRenderTarget(Handle target) = 0` | Чисто виртуальный метод: освобождает render target. |
| `virtual void bindRenderTarget(Handle target) = 0` | Чисто виртуальный метод: привязывает render target как целевой framebuffer. |
| `virtual void bindDefaultFramebuffer() = 0` | Чисто виртуальный метод: привязывает framebuffer окна по умолчанию. |
| `virtual Handle renderTargetColorTexture(Handle target) const = 0` | Чисто виртуальный метод: возвращает handle цветовой текстуры render target. |
| `virtual Handle renderTargetDepthTexture(Handle) const` | Возвращает handle текстуры глубины render target; по умолчанию `kInvalidHandle`. |
| `virtual std::uint64_t iniciarLecturaColor(Handle,int,int)` | Начинает асинхронное копирование цвета render target в память без ожидания GPU и возвращает возрастающий номер копии или 0, если это невозможно; реализация по умолчанию возвращает 0. |
| `virtual bool tomarLecturaColor(std::vector<std::uint8_t> &,int &,int &,std::uint64_t &)` | Если какая-либо асинхронная копия завершилась, помещает самую свежую в `rgba` с её размером и номером копии и возвращает `true` без ожидания; реализация по умолчанию возвращает `false`. |
| `virtual Handle createDepthTarget(int size) = 0` | Чисто виртуальный метод: создаёт квадратную цель глубины со стороной `size` (карту теней) и возвращает её хэндл. |
| `virtual Handle createDepthTargetCubo(int size) = 0` | Чисто виртуальный метод: создаёт цель глубины кубической карты со стороной `size` с отдельным framebuffer на каждую грань для точечных источников света. |
| `virtual void bindDepthTargetCuboFace(Handle fbo,int cara) = 0` | Чисто виртуальный метод: привязывает framebuffer cubemap глубины и присоединяет грань `cara` (от 0 до 5) как место назначения. |
| `virtual void destroyDepthTarget(Handle target) = 0` | Чисто виртуальный метод: освобождает цель глубины. |
| `virtual void bindDepthTarget(Handle target) = 0` | Чисто виртуальный метод: привязывает цель глубины как место назначения и подгоняет окно просмотра под её сторону. |
| `virtual Handle depthTargetTexture(Handle target) const = 0` | Чисто виртуальный метод: возвращает хэндл текстуры глубины цели. |
| `virtual bool soportaCopiaProfundidad() const` | Указывает, может ли backend копировать буферы глубины между целями; по умолчанию `false`. |
| `virtual bool copyDepthTarget(Handle,Handle,int=-1)` | Копирует глубину между двумя целями одинакового размера (отрицательная грань для 2D или от 0 до 5 для кубической карты) и оставляет привязанной цель назначения; реализация по умолчанию возвращает `false`. |
| `virtual void * imguiTextureId(Handle texture) const = 0` | Чисто виртуальный метод: возвращает handle текстуры как непрозрачный дескриптор для `ImGui::Image`. |
| `virtual void setViewport(int x,int y,int width,int height) = 0` | Чисто виртуальный метод: устанавливает viewport текущего framebuffer. |
| `virtual void clearScreen(const float color[3]) = 0` | Чисто виртуальный метод: очищает цвет и глубину текущего framebuffer заданным цветом. |
| `virtual void clearScreenRgba(const float color[4])` | Очищает framebuffer цветом RGBA; реализация по умолчанию делегирует `clearScreen`. |
| `virtual void clearDepth()` | Очищает только буфер глубины; реализация по умолчанию ничего не делает. |
| `virtual void applyBaseState() = 0` | Чисто виртуальный метод: применяет базовое состояние только что созданного контекста (тест глубины и мультисэмплинг). |
| `virtual void invalidarEstadoCacheado()` | Забывает состояние, которое бэкенд запомнил, чтобы не повторять вызовы (программа, смешивание, глубина, текстуры по блокам); вызывается после кода, меняющего состояние в обход бэкенда, например отрисовки ImGui. Реализация по умолчанию ничего не делает. |
| `virtual void setClearColor(const float color[3]) = 0` | Чисто виртуальный метод: устанавливает цвет очистки framebuffer. |
| `virtual const char * diagnosticoGPU() const = 0` | Чисто виртуальный метод: возвращает текст с информацией о GPU и контексте для журналов запуска. |
| `virtual void setBlendEnabled(bool enabled) = 0` | Чисто виртуальный метод: включает или отключает смешивание framebuffer. |
| `virtual void setBlendMode(BlendMode mode) = 0` | Чисто виртуальный метод: устанавливает режим смешивания, который сохраняется при повторном включении. |
| `virtual void setDepthTestEnabled(bool enabled) = 0` | Чисто виртуальный метод: включает или отключает тест глубины. |
| `virtual void setDepthMask(bool enabled) = 0` | Чисто виртуальный метод: включает или отключает запись в буфер глубины. |
| `virtual void setPolygonOffset(bool,float=0.0f,float=0.0f)` | Включает или отключает смещение глубины полигонов с заданными коэффициентом и единицами; реализация по умолчанию ничего не делает. |
| `virtual void setDepthFunc(DepthFunc func) = 0` | Чисто виртуальный метод: устанавливает функцию сравнения глубины. |
| `virtual bool supportsWireframe() const` | Указывает, поддерживает ли backend отрисовку в режиме рёбер; по умолчанию `false`. |
| `virtual void setWireframeEnabled(bool)` | Включает или отключает отрисовку в режиме рёбер; реализация по умолчанию ничего не делает. |
| `virtual void setDescarteCarasTraseras(bool)` | Включает или отключает отсечение задних граней; реализация по умолчанию ничего не делает. |
| `virtual void setFrenteHorario(bool)` | Устанавливает направление лицевой стороны треугольников (по часовой стрелке, если `horario` истинно); реализация по умолчанию ничего не делает. |
| `virtual bool readWindowPixels(int,int,std::vector<unsigned char> &)` | Считывает framebuffer по умолчанию в RGBA8 со строкой 0 внизу; реализация по умолчанию возвращает `false`. |
| `virtual void drawFullscreenTriangle() = 0` | Чисто виртуальный метод: рисует треугольник, покрывающий viewport, используемой программой, без атрибутов вершин. |

#### `struct Rendering::Backend::IRenderBackend::DescArregloTexturas2D`

Дескриптор массива 2D-текстур: ширина, высота, количество слоёв, формат, фильтр, признак генерации mipmap и признак привязки к краю.

#### `struct Rendering::Backend::IRenderBackend::ImageCube`

Изображения RGBA8 шести граней cubemap (+X, -X, +Y, -Y, +Z, -Z) с общими размерами и возможностью генерации mipmap.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `int bytesPorPixel(TextureFormat formato)` | Возвращает количество байт на пиксель для формата: 4 для `RGBA8`, 2 для `R16` и 1 для `R8`. |
| `IRenderBackend & activeBackend()` | Возвращает активный графический бэкенд процесса: статический экземпляр `OpenGL3Backend`, создаваемый при первом использовании. |
| `void registrarCapacidadesGrafico()` | Запрашивает возможности активного backend, сохраняет их в глобальной статистике и выводит сводку в стандартный вывод; требует созданного графического контекста. |

### [`Rendering/Backend/OpenGL3Backend.h`](../../FunshiEngineGL/src/Rendering/Backend/OpenGL3Backend.h)

#### `class Rendering::Backend::OpenGL3Backend`

Реализация `IRenderBackend` поверх OpenGL 3.3 core или OpenGL ES 3. Преобразует handle в реальные имена GL, ведёт таблицы мешей, пакетов, render target, целей глубины, текстур и массивов с их размерами, запоминает в `CacheEstadoGL` программу, смешивание, глубину, смещение полигонов и текстуры по блокам (помимо состояния граней), чтобы вызывать GL только при их изменении, и управляет VBO инстансов, полноэкранным VAO и асинхронными копиями цвета.

| Функция | Описание |
|---|---|
| `bool init() override` | Инвалидирует запомненное состояние, загружает функции OpenGL через `GLFuncs::init` и при успехе также функции framebuffer; возвращает результат основной загрузки. |
| `bool available() const override` | Возвращает `GLFuncs::available()`. |
| `void shutdown() override` | Освобождает VBO экземпляров и полноэкранный VAO, если они существуют. |
| `Handle createMesh(const MeshData & data) override` | Создаёт VAO с не более чем восемью буферами: позиции (атрибут 0, обязательный), нормали (1), UV (2), касательные и бикасательные (3 и 4), идентификаторы и веса костей (5 и 6) и индексы. Необязательные атрибуты загружаются, только если их по одному на вершину; возвращает VAO как хэндл или `kInvalidHandle`, если данных не хватает или загрузка не удалась. |
| `void destroyMesh(Handle mesh) override` | Удаляет VAO и восемь буферов сетки и удаляет её из таблицы; игнорирует недопустимые или неизвестные хэндлы. |
| `void drawMesh(Handle mesh,unsigned int firstIndex,unsigned int indexCount) override` | Привязывает VAO и индексный буфер сетки и рисует `indexCount` индексов как треугольники начиная с `firstIndex`, регистрируя отрисовку в статистике. В отладочной сборке предупреждает, если нет активной программы или GL сообщает об ошибке. |
| `bool soportaInstanciado() const override` | Возвращает `GLFuncs::instanciadoDisponible()`. |
| `CapacidadesGrafico capacidades() const override` | Запрашивает версию контекста и выводит возможности: в OpenGL ES вычисления и косвенная отрисовка — начиная с 3.1, без множественной отрисовки; на настольных платформах вычисления — с 4.3, косвенная отрисовка — с 4.0 и множественная отрисовка, если загружена `glMultiDrawElements`. Без контекста возвращает все возможности выключенными. |
| `std::uint64_t iniciarLecturaColor(Handle target,int ancho,int alto) override` | Считывает цвет render target в свободный PBO (из трёх) без ожидания GPU, ставит fence и возвращает номер копии или 0, если параметры недопустимы, асинхронного чтения нет или все три копии заняты. Восстанавливает предыдущий framebuffer чтения. |
| `bool tomarLecturaColor(std::vector<std::uint8_t> & rgba,int & ancho,int & alto,std::uint64_t & copia) override` | Без блокировки ищет самую свежую завершённую копию, освобождает предыдущие, отображает её PBO в память и копирует пиксели в `rgba` с её размером и номером копии. Возвращает `false`, если ни одна не завершена или отображение не удалось. |
| `void drawMeshRangos(Handle mesh,const unsigned int * inicios,const unsigned int * cantidades,unsigned int rangos) override` | Рисует несколько диапазонов индексов сетки одним вызовом `glMultiDrawElements`; если диапазон один, эта функция недоступна или сетка не существует, делегирует реализации по умолчанию. |
| `void drawMeshInstanced(Handle mesh,const float * modelos,unsigned int cantidad,unsigned int firstIndex,unsigned int indexCount) override` | Загружает матрицы модели в VBO экземпляров, настраивает их как атрибуты с 7 по 10 с делителем 1 и рисует `cantidad` экземпляров диапазона с помощью `glDrawElementsInstanced`; по окончании оставляет VAO без атрибутов экземпляров. Ничего не делает, если нет поддержки, данных или сетки. |
| `Handle createLineBatch(const float * vertices,std::size_t vertexCount) override` | Создаёт VAO с единственным чередующимся VBO в формате `LineBuilder` (начало, конец, сторона, продвижение и цвет в атрибутах с 0 по 4) и возвращает VAO как хэндл или `kInvalidHandle`, если вершин нет. |
| `void destroyLineBatch(Handle batch) override` | Удаляет VAO и VBO пакета линий и удаляет его из таблицы. |
| `void updateLineBatch(Handle batch,const float * vertices,std::size_t vertexCount) override` | Повторно загружает вершины пакета линий через `glBufferData` в динамическом режиме; игнорирует неизвестные handle или пустые данные. |
| `void drawLineBatch(Handle batch,unsigned int vertexCount) override` | Рисует `vertexCount` вершин пакета линий как треугольники и регистрирует отрисовку в статистике. |
| `Handle createParticulasBatch(const float * vertices,std::size_t vertexCount) override` | Создаёт VAO с единственным чередующимся VBO в формате `ParticulasBuilder` (позиция, UV и цвет в атрибутах с 0 по 2) и возвращает VAO как хэндл или `kInvalidHandle`, если вершин нет. |
| `void destroyParticulasBatch(Handle batch) override` | Удаляет VAO и VBO пакета частиц и удаляет его из таблицы. |
| `void updateParticulasBatch(Handle batch,const float * vertices,std::size_t vertexCount) override` | Повторно загружает вершины пакета частиц через `glBufferData` в динамическом режиме; игнорирует неизвестные handle или пустые данные. |
| `void drawParticulasBatch(Handle batch,unsigned int vertexCount) override` | Рисует `vertexCount` вершин пакета частиц как треугольники и регистрирует отрисовку в статистике. |
| `Handle createTexture2D(const Image2D & image) override` | Создаёт 2D-текстуру с форматом, фильтром и режимом обёртывания изображения (ближайший фильтр принудительно включает привязку к краю), генерирует MIP-уровни, если они запрошены и доступны, и регистрирует её размер (в OpenGL ES преобразует `R16` в float). Возвращает имя текстуры как хэндл или `kInvalidHandle`, если изображение недопустимо. |
| `void destroyTexture2D(Handle texture) override` | Удаляет 2D-текстуру и запись её размера; блоки, к которым она была привязана, становятся неизвестными в кэше состояния. |
| `void bindTexture2D(Handle texture,int unit) override` | Активирует блок `unit` и привязывает 2D-текстуру (или отвязывает её, если handle недействителен); каждый вызов GL выполняется, только если меняется активный блок или запомненная в нём текстура. |
| `void updateTexture2D(Handle texture,const Image2D & image) override` | Перезаписывает всю текстуру через `glTexSubImage2D`, если совпадают зарегистрированные размер и формат; иначе перераспределяет хранилище через `glTexImage2D` и обновляет запись. Игнорирует недопустимые handle или изображения. |
| `Handle createTexture2DArray(const DescArregloTexturas2D & desc) override` | Создаёт пустой `GL_TEXTURE_2D_ARRAY` с размерами, слоями, форматом, фильтром и обёртыванием из дескриптора и регистрирует его данные. Возвращает `kInvalidHandle`, если дескриптор недопустим, отсутствуют 3D-функции или GL сообщает об ошибке. |
| `void destroyTexture2DArray(Handle texture) override` | Удаляет массив текстур и его запись; блоки, к которым он был привязан, становятся неизвестными в кэше состояния. |
| `void bindTexture2DArray(Handle texture,int unit) override` | Активирует блок `unit` и привязывает массив текстур (или отвязывает его, если handle недействителен); каждый вызов GL выполняется, только если меняется активный блок или запомненный в нём массив. |
| `void updateTexture2DArray(Handle texture,int capa,int x,int y,const Image2D & image) override` | Записывает прямоугольник слоя `capa` массива через `glTexSubImage3D`; ничего не делает, если регион или слой выходят за пределы массива, формат не совпадает или функции отсутствуют. |
| `void generateMipmaps2DArray(Handle texture) override` | Заново генерирует MIP-уровни массива, если он был создан с MIP-уровнями и функция доступна. |
| `void updateTexture2DRegion(Handle texture,int x,int y,const Image2D & image) override` | Записывает прямоугольник 2D-текстуры через `glTexSubImage2D`; ничего не делает, если регион не помещается в зарегистрированную текстуру или формат не совпадает. |
| `Handle createTextureCube(const ImageCube & image) override` | Создаёт кубическую текстуру RGBA8 с шестью гранями, линейной фильтрацией, привязкой к краю и необязательными MIP-уровнями. Возвращает `kInvalidHandle`, если размеры недопустимы или отсутствует какая-либо грань. |
| `void destroyTextureCube(Handle texture) override` | Удаляет cubemap-текстуру; блоки, к которым она была привязана, становятся неизвестными в кэше состояния. |
| `void bindTextureCube(Handle texture,int unit) override` | Активирует блок `unit` и привязывает cubemap-текстуру (или отвязывает её, если handle недействителен); каждый вызов GL выполняется, только если меняется активный блок или запомненный в нём cubemap. |
| `Handle createProgram(const char * vertexSource,const char * fragmentSource) override` | Компилирует вершинную и фрагментную стадии, компонует их в программу и возвращает её хэндл. Выбрасывает `ShaderUnavailableException`, если GL недоступен, `ShaderCompileException`, если компиляция не удалась, и `ShaderLinkException` с журналом, если не удалась компоновка. |
| `void destroyProgram(Handle program) override` | Удаляет программу shader-ов, если handle действителен; если она была запомнена как используемая, становится неизвестной. |
| `void useProgram(Handle program) override` | Активирует программу через `glUseProgram`, только если она не запомнена как используемая. |
| `int uniformLocation(Handle program,const char * name) override` | Возвращает расположение uniform в программе или -1, если handle недопустим или функция отсутствует. |
| `void setUniformMat4(int location,const glm::mat4 & value) override` | Загружает матрицу 4x4 в uniform; игнорирует отрицательные расположения. |
| `void setUniformMat4Array(int location,const glm::mat4 * values,int count) override` | Загружает в uniform `count` последовательных матриц 4x4; игнорирует отрицательные расположения, нулевые указатели или неположительные количества. |
| `void setUniformMat3(int location,const glm::mat3 & value) override` | Загружает матрицу 3x3 в uniform; игнорирует отрицательные расположения. |
| `void setUniformVec2(int location,float x,float y) override` | Загружает `vec2` в uniform; игнорирует отрицательные расположения. |
| `void setUniformVec3(int location,const glm::vec3 & value) override` | Загружает `vec3` в uniform; игнорирует отрицательные расположения. |
| `void setUniformVec4(int location,const float * value) override` | Загружает `vec4` в uniform; игнорирует отрицательные расположения или нулевые указатели. |
| `void setUniformFloat(int location,float value) override` | Загружает значение с плавающей точкой в uniform; игнорирует отрицательные расположения. |
| `void setUniformInt(int location,int value) override` | Загружает целое число в uniform; игнорирует отрицательные расположения. |
| `Handle createRenderTarget(int width,int height) override` | Создаёт framebuffer с цветовой текстурой RGBA8 и текстурой глубины 24 бита, доступной для чтения из шейдеров, и возвращает FBO как хэндл. Возвращает `kInvalidHandle`, если размеры недопустимы или нет функций framebuffer; сообщает через `std::cerr`, если он оказывается неполным. |
| `void destroyRenderTarget(Handle target) override` | Удаляет render target из таблицы и удаляет его framebuffer и текстуры цвета и глубины. |
| `void bindRenderTarget(Handle target) override` | Привязывает framebuffer render target и устанавливает его цветовое вложение 0 как buffer отрисовки и чтения; неизвестные handle игнорируются. |
| `void bindDefaultFramebuffer() override` | Привязывает framebuffer по умолчанию (0). |
| `Handle renderTargetColorTexture(Handle target) const override` | Возвращает handle цветовой текстуры render target или `kInvalidHandle`, если её нет. |
| `Handle renderTargetDepthTexture(Handle target) const override` | Возвращает handle текстуры глубины render target или `kInvalidHandle`, если её нет. |
| `void * imguiTextureId(Handle texture) const override` | Возвращает имя текстуры, преобразованное в указатель для использования как `ImTextureID`, или `nullptr`, если handle недопустим. |
| `Handle createDepthTarget(int size) override` | Создаёт framebuffer без цвета с квадратной текстурой глубины в режиме сравнения (для `sampler2DShadow`), линейной фильтрацией и белой границей и возвращает FBO как хэндл. Возвращает `kInvalidHandle`, если размер недопустим, отсутствуют функции framebuffer или он оказывается неполным. |
| `Handle createDepthTargetCubo(int size) override` | Создаёт framebuffer без цвета и кубическую текстуру глубины 24 бита на грань без режима сравнения с присоединённой гранью +X и возвращает FBO как хэндл. Возвращает `kInvalidHandle`, если размер недопустим, отсутствуют функции framebuffer или он оказывается неполным. |
| `void bindDepthTargetCuboFace(Handle fbo,int cara) override` | Привязывает framebuffer cubemap глубины, присоединяет грань `cara` его текстуры и подгоняет окно просмотра под сторону карты. |
| `void destroyDepthTarget(Handle target) override` | Удаляет framebuffer и текстуру цели глубины, будь то 2D или кубическая карта, и удаляет её из таблицы. |
| `void bindDepthTarget(Handle target) override` | Привязывает framebuffer 2D-цели глубины и подгоняет окно просмотра под её сторону; неизвестные handle игнорируются. |
| `Handle depthTargetTexture(Handle target) const override` | Возвращает хэндл текстуры глубины 2D-цели или цели кубической карты или `kInvalidHandle`, если её не существует. |
| `bool soportaCopiaProfundidad() const override` | Указывает, загружены ли функции framebuffer и существует ли `glBlitFramebuffer`. |
| `bool copyDepthTarget(Handle origen,Handle destino,int cara=-1) override` | Копирует глубину между двумя целями одинакового размера с помощью `glBlitFramebuffer`, в 2D, если `cara` отрицательна, или указанную грань двух кубических карт, и оставляет привязанной цель назначения с её viewport. Возвращает `false`, если какая-либо цель не существует, размеры различаются, грань недопустима или отсутствуют функции. |
| `void setViewport(int x,int y,int width,int height) override` | Устанавливает viewport через `glViewport`; игнорирует неположительные ширину или высоту. |
| `void clearScreen(const float color[3]) override` | Если `color` не равен null, устанавливает цвет очистки с альфой 1 и очищает буферы цвета и глубины. |
| `void clearScreenRgba(const float color[4]) override` | Если `color` не равен null, устанавливает цвет очистки RGBA и очищает буферы цвета и глубины. |
| `void clearDepth() override` | Очищает только буфер глубины. |
| `void applyBaseState() override` | Инвалидирует запомненное состояние, включает тест глубины со сравнением `Less`, отключает отсечение граней с передней стороной против часовой стрелки, сбрасывая его кэш, и на настольных платформах включает мультисэмплинг. |
| `void invalidarEstadoCacheado() override` | Инвалидирует `CacheEstadoGL` и запомненное состояние граней: следующий вызов каждого состояния идёт в GL. |
| `void setClearColor(const float color[3]) override` | Устанавливает цвет очистки с альфой 1 или чёрный, если `color` нулевой. |
| `const char * diagnosticoGPU() const override` | Возвращает текст в статическом буфере потока с рендерером, версией GL, версией GLSL и профилем контекста. |
| `void setBlendEnabled(bool enabled) override` | Включает смешивание с применением текущего режима или отключает его; `glEnable`/`glDisable` вызываются, только если меняется запомненное значение. |
| `void setDescarteCarasTraseras(bool activo) override` | Включает или отключает `GL_CULL_FACE`, только если кешированное значение меняется. |
| `void setFrenteHorario(bool horario) override` | Устанавливает лицевую сторону треугольников по часовой стрелке (`GL_CW`) или против неё (`GL_CCW`), только если кешированное значение меняется. |
| `void setBlendMode(BlendMode mode) override` | Сохраняет режим смешивания и задаёт его функцию в GL, если она не текущая. |
| `void setDepthTestEnabled(bool enabled) override` | Включает или отключает `GL_DEPTH_TEST`, только если меняется запомненное значение. |
| `void setDepthMask(bool enabled) override` | Включает или отключает запись в буфер глубины через `glDepthMask`, только если меняется запомненное значение. |
| `void setPolygonOffset(bool enabled,float factor=0.0f,float units=0.0f) override` | Включает `GL_POLYGON_OFFSET_FILL` с заданными коэффициентом и единицами или отключает его; включение и значения передаются в GL, только если отличаются от запомненных. |
| `bool supportsWireframe() const override` | Возвращает `true` в настольном OpenGL и `false` в OpenGL ES. |
| `void setWireframeEnabled(bool enabled) override` | На настольных платформах рисует полигоны в режиме линий или заливки через `glPolygonMode`; в OpenGL ES ничего не делает. |
| `bool readWindowPixels(int width,int height,std::vector<unsigned char> & rgba) override` | Считывает back buffer framebuffer по умолчанию в RGBA8 с выравниванием 1 байт и затем восстанавливает выравнивание. Возвращает `false`, если размеры недопустимы или GL сообщает об ошибке. |
| `void setDepthFunc(DepthFunc func) override` | Устанавливает `glDepthFunc` в `GL_LEQUAL` или `GL_LESS` в зависимости от `func`. |
| `void drawFullscreenTriangle() override` | Привязывает собственный пустой VAO (создаваемый при первом использовании) и рисует три вершины как треугольник, покрывающий viewport, регистрируя отрисовку в статистике. |
| `bool fboFuncionesCargadas()` | Однократно загружает функции framebuffer (а в OpenGL ES также функции MIP-уровней и 3D-текстур) и возвращает, доступны ли обязательные функции. |
| `void aplicarBlend()` | Если функция текущего режима смешивания уже задана, ничего не делает; иначе переводит её в GL: аддитивный (`SRC_ALPHA`, `ONE`) или альфа (`SRC_ALPHA`, `ONE_MINUS_SRC_ALPHA`), используя `glBlendFuncSeparate`, когда он доступен, чтобы сохранить альфу приёмника. |
| `void enlazarEnActiva(CacheEstadoGL::ObjetivoTextura objetivo,unsigned int nombre)` | Привязывает текстуру к цели активного блока через `glBindTexture`, если она отличается от запомненной. Используется привязками по блокам и созданиями и загрузками текстур, render target, карт глубины и массивов. |
| `void enlazarEnUnidad(CacheEstadoGL::ObjetivoTextura objetivo,Handle textura,int unidad)` | Активирует блок, если он не активен, и привязывает к нему текстуру (0, если handle недействителен) через кэш; ничего не делает, если нет `glActiveTexture`. |
| `void borrarTextura(unsigned int nombre)` | Удаляет текстуру через `glDeleteTextures` и делает неизвестными в кэше блоки, к которым она была привязана; имя 0 игнорирует. |

#### `struct Rendering::Backend::OpenGL3Backend::GpuMesh`

GL-ресурсы меша: VAO и восемь buffer (позиции, нормали, касательные, бикасательные, UV, индексы, идентификаторы и веса костей).

#### `struct Rendering::Backend::OpenGL3Backend::GpuLineBatch`

GL-ресурсы пакета линий: VAO и чередующийся VBO.

#### `struct Rendering::Backend::OpenGL3Backend::GpuParticulasBatch`

GL-ресурсы пакета частиц: VAO и чередующийся VBO.

#### `struct Rendering::Backend::OpenGL3Backend::GpuTarget`

GL-ресурсы render target: framebuffer, текстура глубины и текстура цвета.

#### `struct Rendering::Backend::OpenGL3Backend::GpuDepthTarget`

GL-ресурсы 2D-карты теней: framebuffer, текстура глубины и сторона в пикселях.

#### `struct Rendering::Backend::OpenGL3Backend::GpuDepthCuboTarget`

GL-ресурсы cubemap-карты теней: framebuffer, общий для шести граней, cubemap-текстура глубины и сторона в пикселях.

#### `struct Rendering::Backend::OpenGL3Backend::InfoTextura2D`

Зарегистрированные размер и формат 2D-текстуры, используемые для выбора между частичной перезаписью и повторным выделением.

#### `struct Rendering::Backend::OpenGL3Backend::InfoArreglo2D`

Зарегистрированные данные массива 2D-текстур: ширина, высота, слои, формат и наличие mipmap.

#### `struct Rendering::Backend::OpenGL3Backend::LecturaColor`

Выполняющаяся асинхронная копия цвета: PBO, fence, прочитанный размер, зарезервированная ёмкость и порядковый номер.

### [`Rendering/Backend/OpenGL3BackendArreglos.cpp`](../../FunshiEngineGL/src/Rendering/Backend/OpenGL3BackendArreglos.cpp)

#### `struct Rendering::Backend::(анонимное)::FormatoArregloGL`

Внутренний формат, формат и тип пикселей GL для массива текстур.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `FormatoArregloGL formatoArregloGL(TextureFormat formato)` | Возвращает формат GL массива согласно `TextureFormat`: `GL_R8`, `GL_R16` или `GL_RGBA8`. |
| `bool funcionesArreglo()` | При необходимости загружает `glTexImage3D` и `glTexSubImage3D` и возвращает, доступны ли обе. |

### [`Rendering/Backend/OpenGL3BackendDetalle.h`](../../FunshiEngineGL/src/Rendering/Backend/OpenGL3BackendDetalle.h)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `template<typename T> void cargar(const char * nombre,T & destino)` | Если указатель `destino` null, разрешает функцию по имени через `eglGetProcAddress` в OpenGL ES или `glfwGetProcAddress` на настольных платформах. |
| `void drenarErroresPrevios(const char * contexto)` | Извлекает накопленные ошибки GL (до 16) и сообщает через `std::cerr` первую из них с заданным `contexto`. |
| `bool subirBuffer(GLenum target,GLuint buffer,const float * data,std::size_t count)` | Привязывает буфер и загружает `count` значений с плавающей точкой в статическом режиме. Возвращает `false`, если данных нет или GL сообщает об ошибке, о которой сообщается через `std::cerr`. |
| `std::string infoLog(GLuint object,void (* getiv)(GLuint,GLenum,GLint *),void (* getInfoLog)(GLuint,GLsizei,GLsizei *,GLchar *))` | Возвращает журнал информации shader или программы с помощью заданных функций запроса или пустую строку, если журнала нет. |
| `GLuint compilarEtapa(GLenum stage,const char * source)` | Создаёт и компилирует шейдер указанной стадии с заданным исходным кодом и возвращает его имя. Выбрасывает `ShaderUnavailableException`, если его не удалось создать, и `ShaderCompileException` с журналом, если компиляция не удалась. |

### [`Rendering/Backend/OpenGL3BackendTexturas.cpp`](../../FunshiEngineGL/src/Rendering/Backend/OpenGL3BackendTexturas.cpp)

#### `struct Rendering::Backend::(анонимное)::FormatoGL`

Внутренний формат, формат и тип пикселей GL для 2D-текстуры.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `FormatoGL formatoGL(TextureFormat formato)` | Возвращает формат GL 2D-текстуры согласно `TextureFormat`: `GL_R8`, `GL_RGBA8`, а для `R16` — `GL_R16` на настольных системах или `GL_R32F` в OpenGL ES. |
| `std::vector<float> convertirR16AFloat(const void * pixels,int w,int h)` | Преобразует пиксели `uint16_t` размером `w` на `h` в нормализованные числа с плавающей точкой в [0, 1]; компилируется только для OpenGL ES. |

## Rendering/Cielo

Вычисления на CPU для фона и неба сцены без зависимостей от OpenGL. Разрешает цвета и параметры градиентного неба по профилю внешнего вида, цвет очистки framebuffer, радиальное растворение пола редактора и ключ кеша cubemap для skybox.

### [`Rendering/Cielo/CacheCubemap.h`](../../FunshiEngineGL/src/Rendering/Cielo/CacheCubemap.h)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline std::string claveDeCaras(const std::string rutas[6],const std::int64_t mtimes[6])` | Формирует ключ идентичности кубической карты skybox, конкатенируя в порядке граней (+X, -X, +Y, -Y, +Z, -Z) длину, путь и дату изменения каждого файла; если ключ меняется, кубическую карту нужно снова загрузить на GPU. |

### [`Rendering/Cielo/Cielo.h`](../../FunshiEngineGL/src/Rendering/Cielo/Cielo.h)

#### `struct Cielo::ParametrosCielo`

Вычисленные параметры процедурного неба: режим пресета (0 — пользовательский, 1 — ясный день, 2 — закат, 3 — звёздная ночь, 4 — облачно, 5 — студия), цвета верха, низа и горизонта, направление и цвет солнца и ширина перехода.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline void coloresEfectivos(const Apariencia & ap,float sup[3],float inf[3])` | Записывает в `sup` и `inf` верхний и нижний цвета градиента неба в соответствии с профилем оформления, учитывая чёрно-белый режим и тему. |
| `inline void normalizarVec3(float v[3])` | Нормализует вектор на месте; если его длина почти нулевая, заменяет его на (0, 1, 0). |
| `inline ParametrosCielo parametrosEfectivos(const Apariencia & ap,float transicionBase=0.35f)` | Возвращает `ParametrosCielo` действующего пресета skybox профиля: берёт цвета градиента и назначает горизонт, направление и цвет солнца, свойственные каждому пресету (в пользовательском режиме горизонт — среднее двух цветов), с нормализованным направлением солнца. |

### [`Rendering/Cielo/Difuminado.h`](../../FunshiEngineGL/src/Rendering/Cielo/Difuminado.h)

#### `struct Difuminado`

Кривая радиального размытия пола редактора, общая для сетки и направляющей оси: полная непрозрачность до `inicio` и квадратичный спад до 0 к `fin`, который также является предельным радиусом отрисовки; `subdivisiones` указывает, на сколько отрезков разбивается каждая линия.

| Функция | Описание |
|---|---|
| `static Difuminado desdeRadio(float radio,int subdivisiones)` | Создаёт `Difuminado` для заданного радиуса: заменяет его значением по умолчанию, если оно не конечно, ограничивает допустимым диапазоном, выводит `inicio` с пропорцией `kProporcionInicio` и обеспечивает не менее одного подразделения. |
| `float opacidad(float distancia) const` | Возвращает непрозрачность в [0, 1] на заданном расстоянии: 1 до `inicio`, `1 - t²` в переходе и 0 начиная с `fin`; неконечное расстояние возвращает 1. |

### [`Rendering/Cielo/FondoEscena.h`](../../FunshiEngineGL/src/Rendering/Cielo/FondoEscena.h)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline void color(const Apariencia & apariencia,float out[3])` | Записывает в `out` цвет фона 3D-viewport в соответствии с профилем оформления. |
| `inline void limpiar(Rendering::Backend::IRenderBackend & backend,const Apariencia & apariencia)` | Задаёт фон профиля оформления цветом очистки и очищает цвет и глубину framebuffer окна через бэкенд. |
| `inline void limpiar(Rendering::Backend::IRenderBackend & backend,const float fondo[3])` | Задаёт уже разрешённый цвет цветом очистки и очищает цвет и глубину framebuffer окна через бэкенд. |

## Rendering/Efectos

Экранные эффекты (постобработка) движка. Ведёт состояние эффектов, включаемых скриптами, определяет, какие эффекты компонентов видны в каждом кадре в зависимости от камеры или зоны, применяет цепочку fragment-ов к изображению сцены с двумя чередующимися целями и предоставляет отражение uniform-ов, шаблон и предпросмотр, используемые мастерской эффектов редактора.

### [`Rendering/Efectos/EfectosPantalla.h`](../../FunshiEngineGL/src/Rendering/Efectos/EfectosPantalla.h)

#### `class Rendering::EfectosPantalla`

Глобальное состояние без зависимостей от GL для экранных эффектов, включаемых скриптами: каждый эффект — это фрагментный `.frag` или `.glsl` с интенсивностью от 0 до 1, необязательным затуханием, четырьмя параметрами и собственным временем, применяемый в порядке включения. `PasadaEfectos` читает его каждый кадр для отрисовки.

| Функция | Описание |
|---|---|
| `static EfectosPantalla & global()` | Возвращает единственный экземпляр состояния экранных эффектов движка. |
| `bool fijar(const std::string & nombre,float intensidad,float segundos,const std::string & archivo=std::string ())` | Доводит эффект до `intensidad` (ограниченной 0..1) за `segundos` (0 или неконечное значение — немедленно), создавая его, если он не существует, и применяя к нему ожидающие параметры; если эффект оказывается выключенным, удаляет его. `archivo` — разрешённый путь fragment-шейдера. Возвращает `false`, если имя не оканчивается на `.frag` или `.glsl`. |
| `float intensidad(const std::string & nombre) const` | Возвращает текущую интенсивность эффекта или 0, если он не включён. |
| `bool fijarParametro(const std::string & nombre,int indice,float valor)` | Задаёт параметр `indice` (от 0 до 3) эффекта; если эффект не включён, сохраняет значение в ожидании его включения. Возвращает `false`, если индекс вне диапазона или имя не является fragment-шейдером. |
| `float parametro(const std::string & nombre,int indice) const` | Возвращает параметр `indice` включённого эффекта или, если он не включён, сохранённое ожидающее значение; возвращает 0, если значения нет или индекс вне диапазона. |
| `void quitarTodos()` | Удаляет все эффекты и ожидающие параметры и сбрасывает глобальное время и счётчик порядка. |
| `void avanzar(float dt)` | Продвигает на `dt` секунд (с ограничением 0,25 с; неположительные и неконечные значения игнорируются) глобальное время и время каждого эффекта, перемещает интенсивности к их целевым значениям согласно скорости затухания и удаляет погасшие эффекты. |
| `float tiempo() const` | Возвращает секунды, накопленные `avanzar` с момента последнего `quitarTodos`. |
| `std::vector<const Efecto * > activos() const` | Возвращает указатели на эффекты, видимые в этом кадре (интенсивность выше порога выключения и без ошибки компиляции), упорядоченные по порядку включения. |
| `bool hayActivos() const` | Возвращает `true`, если хотя бы один эффект имеет видимую интенсивность и не помечен как сбойный. |
| `void marcarFallo(const std::string & nombre)` | Помечает эффект с этим именем как сбойный, чтобы он перестал отрисовываться и не повторялся каждый кадр. |
| `void quitarFallo(const std::string & archivo)` | Снимает отметку сбоя со всех эффектов, у которых fragment равен `archivo`, чтобы они были опробованы снова. |
| `static bool esArchivo(const std::string & nombre)` | Указывает, оканчивается ли имя на `.frag` или `.glsl` без учёта регистра. |
| `Efecto * buscar(const std::string & nombre)` | Возвращает изменяемый указатель на эффект с этим именем или `nullptr`, если его нет. |
| `const Efecto * buscar(const std::string & nombre) const` | Возвращает константный указатель на эффект с этим именем или `nullptr`, если его нет. |

#### `struct Rendering::EfectosPantalla::Efecto`

Включённый экранный эффект: имя, заданное скриптом, абсолютный путь к фрагментному shader, текущая и целевая интенсивность, скорость затухания, четыре параметра, секунды с момента включения, порядок в цепочке и отметка ошибки компиляции.

### [`Rendering/Efectos/EfectosPantalla.cpp`](../../FunshiEngineGL/src/Rendering/Efectos/EfectosPantalla.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool terminaEn(const std::string & texto,const char * fin)` | Указывает, оканчивается ли `texto` суффиксом `fin`, сравнивая окончание в нижнем регистре. |
| `float acotar01(float v)` | Ограничивает значение диапазоном `[0, 1]`; NaN возвращает 0. |

### [`Rendering/Efectos/PasadaEfectos.h`](../../FunshiEngineGL/src/Rendering/Efectos/PasadaEfectos.h)

#### `class Rendering::PasadaEfectos`

Проход постобработки: отрисовывает сцену в собственный `RenderTarget` и пропускает её через фрагментные shader эффектов компонентов, а затем через эффекты, включённые скриптами, чередуя два промежуточных изображения; последний шаг записывает результат в реальную цель. Загружает фрагментные shader с диска, перезагружает их при изменении и хранит ошибку компиляции каждого из них.

| Функция | Описание |
|---|---|
| `explicit PasadaEfectos(Backend::IRenderBackend & backend)` | Создаёт проход поверх заданного графического бэкенда без менеджера shader, менеджера текстур и созданных целей. |
| `~PasadaEfectos()` | Деструктор по умолчанию; освобождает цели и текстуры, которыми ещё владеет. |
| `void setGestorShaders(GestorShaders * gestor)` | Назначает менеджер shader-ов, в котором регистрируются и компилируются fragment-ы эффектов (невладеющий указатель). |
| `void setTextureManager(TextureManager * texturas)` | Назначает менеджер текстур, используемый для загрузки параметров типа текстуры (невладеющий указатель). |
| `void revisarArchivos(EfectosPantalla & estado)` | Не чаще одного раза в 500 мс проверяет дату изменения и существование каждого уже прочитанного fragment; если он изменился, перезагружает его и снимает отметку сбоя с его эффектов в `estado`. |
| `static bool hayQueDibujar(const EfectosPantalla & estado,const std::vector<EfectoResuelto> & componentes)` | Возвращает `true`, если есть разрешённые эффекты компонентов или активные эффекты, включённые из скриптов. |
| `bool preparar(int ancho,int alto)` | Создаёт или изменяет размер изображения сцены с глубиной, привязывает его как цель отрисовки и задаёт вьюпорт. Возвращает `false`, если размер недопустим, менеджера shader нет, бэкенд недоступен или не удалось создать цветовую текстуру. |
| `void aplicar(EfectosPantalla & estado,const std::vector<EfectoResuelto> & componentes,RenderTarget * destino,int ancho,int alto)` | Собирает цепочку из эффектов компонентов и активных эффектов `estado` (помечая не скомпилировавшиеся как ошибочные) и отрисовывает каждый шаг полноэкранным треугольником с uniform движка (`uEscena`, `uResolucion`, `uTiempo`, `uIntensidad`, `uTiempoEfecto`, `uParametros`) и именованными uniform. Последний шаг записывает в `destino` или в окно; без эффектов копирует сцену через `efecto_paso`. Отключает и восстанавливает глубину и смешивание. |
| `std::string errorDe(const std::string & archivo) const` | Возвращает сообщение последнего сбоя загрузки или компиляции fragment-шейдера по этому пути или пустую строку, если он компилируется или попытки не было. |
| `void destruir()` | Освобождает изображение сцены, промежуточные изображения и текстуры параметров и заставляет менеджер шейдеров забыть программы загруженных fragment-шейдеров. Должна вызываться при живом графическом контексте. |
| `RenderTarget * imagenEscena() const` | Возвращает `RenderTarget`, в который сцена была отрисована после `preparar`, или `nullptr`, если он ещё не существует. |
| `Archivo * archivo(const std::string & ruta)` | Возвращает запись фрагментного shader по этому пути; если её нет, создаёт её с программой `efecto_archivo:<ruta>` и загружает. Возвращает `nullptr`, если нет менеджера shader или путь пуст. |
| `TextureGL * textura(const std::string & ruta)` | Возвращает GPU-текстуру параметра типа текстуры, загружая её из менеджера текстур при первом обращении; очищает кеш, если изменилась версия менеджера. Возвращает `nullptr`, если путь пуст, менеджера нет или загрузка не удалась (сбои запоминаются). |
| `bool cargar(Archivo & archivo)` | Обновляет дату и признак существования фрагментного shader, забывает его предыдущую программу и, если файл читается, регистрирует его в менеджере shader вместе с вершинным shader эффектов. Возвращает `false` и сохраняет ошибку, если файл не существует. |

#### `struct Rendering::PasadaEfectos::Archivo`

Фрагментный shader эффекта, известный проходу: путь на диске, имя программы, зарегистрированной в менеджере shader, дата изменения, признак существования, признак ошибки компиляции и сообщение об ошибке.

### [`Rendering/Efectos/PasadaEfectos.cpp`](../../FunshiEngineGL/src/Rendering/Efectos/PasadaEfectos.cpp)

#### `struct Rendering::PasadaEfectos::Paso`

Шаг цепочки эффектов, готовый к отрисовке: программа shader, интенсивность, время эффекта, указатель на четыре параметра и, для эффектов компонентов, список именованных uniform.

### [`Rendering/Efectos/PlantillaEfecto.h`](../../FunshiEngineGL/src/Rendering/Efectos/PlantillaEfecto.h)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::string plantillaEfecto()` | Возвращает GLSL-код нового эффекта: включает `efecto_comun`, объявляет uniform цвета `uTinte` и uniform виньетки и смешивает исходное изображение с обработанным согласно `uIntensidad`. |
| `std::string nombreArchivoEfecto(const std::string & nombre)` | Преобразует имя в допустимое имя файла эффекта: обрезает пробелы, удаляет расширение `.frag` или `.glsl`, сохраняет только буквы, цифры, `_` и `-` (пробелы становятся `_`) и добавляет `.frag`. Возвращает пустую строку, если не остаётся ни одного значимого символа. |
| `std::vector<std::uint8_t> patronPruebaEfecto(int ancho,int alto)` | Генерирует пиксели RGBA тестового изображения размером `ancho` на `alto`: горизонтальный градиент с шахматным узором 32 пикселя и тремя кругами — красным, зелёным и синим. |

### [`Rendering/Efectos/PlantillaEfecto.cpp`](../../FunshiEngineGL/src/Rendering/Efectos/PlantillaEfecto.cpp)

#### `struct Rendering::patronPruebaEfecto::Circulo`

Локальная структура `patronPruebaEfecto`, описывающая круг тестового шаблона: центр и радиус в нормализованных координатах и цвет RGB.

### [`Rendering/Efectos/ReflexionUniforms.h`](../../FunshiEngineGL/src/Rendering/Efectos/ReflexionUniforms.h)

#### `struct Rendering::UniformEfecto`

Собственный uniform фрагментного shader эффекта, прочитанный из исходного кода: имя и тип `ParametroEfecto` (float, vec2, vec3, vec4, цвет или текстура).

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::vector<UniformEfecto> reflejarUniforms(const std::string & fuente)` | Анализирует исходный код GLSL построчно, игнорируя комментарии, и возвращает объявленные по одному uniform `float`, `vec2`, `vec3`, `vec4` и `sampler2D` без повторов, исключая задаваемые движком; `vec4` со словом `color` в комментарии помечается как цвет. |
| `bool sincronizarParametros(const std::vector<UniformEfecto> & uniforms,std::vector<funshi::escena::ParametroEfecto> & parametros)` | Перестраивает `parametros` в порядке `uniforms`, сохраняя значения совпадающих по имени и типу и инициализируя новые нулём (цвета — белым). Возвращает `true`, если список изменился. |

### [`Rendering/Efectos/ReflexionUniforms.cpp`](../../FunshiEngineGL/src/Rendering/Efectos/ReflexionUniforms.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool esIdentificador(const std::string & s)` | Указывает, является ли строка допустимым идентификатором GLSL: не пустая, начинается с буквы или `_` и содержит только буквы, цифры или `_`. |

### [`Rendering/Efectos/ResolucionEfectos.h`](../../FunshiEngineGL/src/Rendering/Efectos/ResolucionEfectos.h)

#### `struct Rendering::FuenteEfecto`

Запись разрешения эффектов компонентов: данные компонента `EfectoPantalla`, мировая матрица объекта и указатели на его игровое состояние (вес, признак инициализации веса и время видимости), которые читаются и обновляются.

#### `struct Rendering::EfectoResuelto`

Эффект компонента, отрисовываемый в кадре: путь к фрагментному shader, итоговая интенсивность, время видимости, указатель на его именованные uniform, порядок и приоритет.

#### `struct Rendering::VistaEfectos`

Данные вида для разрешения эффектов: позиция камеры, имя отрисовывающего объекта-камеры, признак вида редактора (который показывает только эффекты с предпросмотром) и дельта времени.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `float distanciaZona(const funshi::escena::EfectoPantalla & datos,const glm::mat4 & mundo,const glm::vec3 & punto)` | Вычисляет расстояние в мировых единицах от `punto` до зоны эффекта (бокса или сферы `tamano`, преобразованных `mundo`); возвращает 0, если точка внутри, и `1e30`, если матрица необратима. |
| `float pesoObjetivo(const funshi::escena::EfectoPantalla & datos,const glm::mat4 & mundo,const VistaEfectos & vista)` | Возвращает целевой вес (от 0 до 1) эффекта для представления до переходов: в зональном режиме 1 внутри и убывающий согласно `distanciaMezcla` снаружи; в режиме камеры 1, если камера не указана или указана та, что отрисовывает. |
| `std::vector<EfectoResuelto> resolverEfectos(std::vector<FuenteEfecto> & fuentes,const VistaEfectos & vista)` | Обновляет вес каждого источника в сторону его цели в соответствии со временем появления и исчезновения и его видимым временем и возвращает цепочку видимых эффектов: один эффект на shader (побеждает наибольший приоритет, затем наибольшая интенсивность), упорядоченных по `orden`, убыванию приоритета и порядку появления. |

### [`Rendering/Efectos/ResolucionEfectos.cpp`](../../FunshiEngineGL/src/Rendering/Efectos/ResolucionEfectos.cpp)

#### `struct Rendering::resolverEfectos::Candidato`

Локальная структура `resolverEfectos`, хранящая разрешённый эффект и индекс его источника, используемый для разрешения равенства порядка.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `float positivo(float v)` | Возвращает значение, если оно конечно и положительно, или 0 в противном случае. |

### [`Rendering/Efectos/VistaPreviaEfecto.h`](../../FunshiEngineGL/src/Rendering/Efectos/VistaPreviaEfecto.h)

#### `class Rendering::VistaPreviaEfecto`

Предпросмотр мастерской эффектов: компилирует фрагментный shader собственным менеджером shader и применяет его к тестовому шаблону или изображению проекта в собственном `RenderTarget`, текстуру которого отображает интерфейс.

| Функция | Описание |
|---|---|
| `explicit VistaPreviaEfecto(Backend::IRenderBackend & backend)` | Создаёт предпросмотр поверх заданного бэкенда и создаёт собственный `GestorShaders`. |
| `~VistaPreviaEfecto()` | Деструктор по умолчанию; освобождает менеджер shader-ов, цель и текстуры, которыми владеет. |
| `std::string compilar(const std::string & fuente)` | Регистрирует исходный код с вершинным шейдером эффектов под программой `taller:vista` и компилирует его. Возвращает пустую строку, если компиляция успешна, или сообщение об ошибке в противном случае. |
| `bool compilado() const` | Возвращает `true`, если последняя компиляция прошла успешно. |
| `bool fijarImagen(const std::string & ruta,TextureManager * texturas)` | Задаёт исходное изображение, загружая `ruta` из менеджера текстур и загружая его на GPU; при пустом пути возвращается к тестовому шаблону. Возвращает `false`, если загрузка не удалась или менеджер отсутствует при непустом пути. |
| `void * dibujar(int ancho,int alto,const Valores & valores,TextureManager * texturas)` | Рисует скомпилированный эффект в target запрошенного размера поверх исходного изображения, задавая uniform-переменные движка и именованные uniform (загружая текстуры параметров один раз на путь), и восстанавливает графическое состояние. Возвращает идентификатор текстуры для ImGui или `nullptr`, если нет допустимого шейдера, размер недопустим или target не удалось создать. |
| `void destruir()` | Освобождает собственный тестовый шаблон, изображение, текстуры параметров и target, делает менеджер шейдеров недействительным и помечает как нескомпилированный. Должна вызываться при живом графическом контексте. |
| `void asegurarPatron()` | Создаёт текстуру тестового шаблона 256x256, если исходной текстуры ещё нет и бэкенд доступен. |

#### `struct Rendering::VistaPreviaEfecto::Valores`

Значения, с которыми отрисовывается предпросмотр: интенсивность, время, четыре параметра и необязательный указатель на именованные uniform.

## Rendering/Escena

Рендеринг 3D- и 2D-сцены редактора и игры. `SceneRenderer` управляет каждым кадром (небо, сетка, тени, объекты, спрайты, тайлмапы, ландшафты, частицы, 3D-canvas, маркеры, подсветка выделения и предпросмотры камер), опираясь на модули CPU для отбраковки по frustum, расстоянию и размеру, окклюзии Hi-Z, упорядочивания и группировки отрисовок, объединённых статических пакетов и целей рендеринга в текстуру.

### [`Rendering/Escena/DescarteObjetos.h`](../../FunshiEngineGL/src/Rendering/Escena/DescarteObjetos.h)

#### `struct Rendering::Frustum`

Шесть нормализованных плоскостей камеры (левая, правая, нижняя, верхняя, ближняя и дальняя), извлечённых из произведения проекции на вид, с нормалью, направленной внутрь.

| Функция | Описание |
|---|---|
| `static Frustum desdeMatriz(const glm::mat4 & proyeccionPorVista)` | Извлекает шесть плоскостей frustum из матрицы проекция × вид (метод Гриба и Хартмана) и нормализует их. |
| `bool cajaVisible(const glm::vec3 & minimo,const glm::vec3 & maximo) const` | Указывает, касается ли мировой ограничивающий параллелепипед объёма камеры, проверяя самый внутренний угол по каждой плоскости; проверка консервативна и может признать видимым большой параллелепипед вблизи угла. |

#### `struct Rendering::ReglasDescarte`

Правила отсечения прохода: признаки отсечения по frustum и по расстоянию, максимальное расстояние (0 или меньше — без ограничения) и минимальный размер в пикселях на экране (0 — без минимума, только в перспективе).

#### `class Rendering::DescarteObjetos`

Отсечение объектов прохода по их мировым ограничивающим объёмам без доступа к GPU: отбрасывает объекты, находящиеся вне frustum, дальше максимального расстояния или занимающие меньше пикселей, чем минимум, и вычисляет долю экрана для выбора уровня детализации.

| Функция | Описание |
|---|---|
| `DescarteObjetos(const glm::mat4 & vista,const glm::mat4 & proyeccion,int altoPx,const ReglasDescarte & reglas)` | Создаёт механизм отсечения: извлекает frustum из произведения проекции на вид, позицию камеры из обратной матрицы вида, признак перспективной проекции и масштабы для преобразования размеров в пиксели и в долю экрана при высоте `altoPx`. |
| `bool descartar(const glm::vec3 & minimo,const glm::vec3 & maximo,MotivoDescarte & motivo) const` | Возвращает `true`, если объект с этим боксом не отрисовывается, и оставляет причину в `motivo`: вне frustum, расстояние до ближайшей точки больше или равно максимальному или проецируемый диаметр меньше минимального в пикселях. |
| `const glm::vec3 & camara() const` | Возвращает позицию камеры в мире. |
| `float fraccionPantalla(const glm::vec3 & minimo,const glm::vec3 & maximo) const` | Возвращает долю высоты экрана, которую занимает диаметр сферы, охватывающей бокс; в ортографии не зависит от расстояния. |

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void cajaEnMundo(const glm::mat4 & modelo,const glm::vec3 & minimoLocal,const glm::vec3 & maximoLocal,glm::vec3 & minimo,glm::vec3 & maximo)` | Вычисляет выровненный в мире ограничивающий параллелепипед локального параллелепипеда, преобразованного `modelo`, преобразуя центр и расширяя половину размеров с помощью абсолютного значения матрицы (метод Арво). |
| `float distanciaMasLejana(const glm::vec3 & punto,const glm::vec3 & minimo,const glm::vec3 & maximo)` | Возвращает расстояние от `punto` до самого дальнего угла бокса. |

### [`Rendering/Escena/LoteEstatico.h`](../../FunshiEngineGL/src/Rendering/Escena/LoteEstatico.h)

#### `struct Rendering::PiezaLoteEstatico`

Статический подмеш — кандидат на объединение в пакет, независимый от OpenGL: исходный индекс вызывающей стороны, объект, меш и диапазон индексов, материал и его сигнатура, матрица модели, центр в мире, дальнее расстояние и приоритет рендеринга.

#### `struct Rendering::ClaveLoteEstatico`

Ключ группировки статического пакета: ячейка XZ, сигнатура материала, приоритет рендеринга, флаги атрибутов вершин и номер раздела внутри группы.

| Функция | Описание |
|---|---|
| `bool operator ==(const ClaveLoteEstatico & o) const` | Сравнивает два ключа поле за полем. |

#### `struct Rendering::HashClaveLoteEstatico`

Функтор хеширования `ClaveLoteEstatico` для неупорядоченных контейнеров.

| Функция | Описание |
|---|---|
| `std::size_t operator ()(const ClaveLoteEstatico & k) const` | Возвращает хеш FNV-1a всех полей ключа. |

#### `struct Rendering::LoteEstaticoHorneado`

Статический пакет, готовый к отрисовке: объединённый меш в мировом пространстве, индекс представительной части, количество различных объектов и дальнее расстояние (-1, если какая-либо часть его не определяет).

#### `class Rendering::CacheLotesEstaticos`

Кэш статических пакетов, запечённых для каждой сцены. Группирует части по ячейке, материалу, приоритету и атрибутам, разбивает группы, превышающие `kMaxVerticesLote`, повторно использует меши, пока не изменится их отпечаток, и уведомляет вызывающую сторону об отбрасывании меша, чтобы она освободила его копию в GPU.

| Функция | Описание |
|---|---|
| `Resultado construir(const std::vector<PiezaLoteEstatico> & piezas,const std::function<void (std::uint64_t)> & alDescartarMalla=nullptr)` | Группирует элементы, разбивает каждую группу на блоки, не превышающие максимум вершин, повторно использует или заново запекает сетку каждого блока из двух и более элементов и вытесняет записи, не использовавшиеся более 120 кадров, вызывая `alDescartarMalla` с id каждой отброшенной сетки. Возвращает пакеты и несгруппированные элементы. |
| `void limpiar(const std::function<void (std::uint64_t)> & alDescartarMalla=nullptr)` | Очищает кэш, вызывая `alDescartarMalla`, если он передан, с id каждого хранимого меша. |
| `std::size_t cantidadEnCache() const` | Возвращает количество пакетов, хранящихся в кэше. |
| `std::size_t bytesEnCache() const` | Возвращает объём геометрии кэшированных пакетов в байтах в том виде, в каком она загружается в GPU: позиции, нормали, UV, второй набор UV, касательные, бикасательные и индексы. |

#### `struct Rendering::CacheLotesEstaticos::Resultado`

Результат `construir`: пакеты для отрисовки, исходные индексы частей, отрисовываемых по отдельности, и количества перестроенных и повторно использованных пакетов.

#### `struct Rendering::CacheLotesEstaticos::Entrada`

Запись кэша: отпечаток частей, запечённый меш и последний кадр использования.

#### `class Rendering::CacheLotesPorVista`

Кэши статических пакетов по видам: у основного прохода и у превью каждой камеры свой кэш, потому что каждый вид отсекает объекты своей камерой и видит другой набор частей, поэтому два вида одной ячейки и материала не запекают пакет заново каждый кадр. Дополнительная память — запечённая геометрия каждого живого превью.

| Функция | Описание |
|---|---|
| `CacheLotesEstaticos & vista(IdVista id)` | Возвращает кэш вида (`nullptr` — основной проход; превью определяется объектом своей камеры) и создаёт его при первом обращении. Ссылка остаётся действительной, пока вид не вытеснен. |
| `void conservarVistas(const std::vector<IdVista> & vivas,const std::function<void (std::uint64_t)> & alDescartarMalla=nullptr)` | Вытесняет кэши превью, которых нет в `vivas` (камера удалена, перестала рисовать или нет интерфейса редактора), вызывая `alDescartarMalla` с id каждой отброшенной сетки. Кэш основного прохода не вытесняется. |
| `void limpiar(const std::function<void (std::uint64_t)> & alDescartarMalla=nullptr)` | Очищает все кэши, включая кэш основного прохода, сообщая о каждой отброшенной сетке. |
| `std::size_t cantidadVistasPrevias() const` | Возвращает число превью с кэшем без учёта основного прохода. |
| `std::size_t cantidadEnCache() const` | Возвращает число пакетов, хранящихся во всех видах. |
| `std::size_t bytesEnCache() const` | Возвращает объём кэшированной геометрии во всех видах в байтах. |

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::shared_ptr<Mesh> hornearLoteEstatico(const std::vector<PiezaLoteEstatico> & piezas,const std::string & nombreSubMalla)` | Строит объединённый меш в мировом пространстве из частей: преобразует вершины, нормали и касательные матрицей каждой части, меняет порядок треугольников на обратный при отрицательном определителе, пропускает части без нормалей или с недопустимыми индексами и создаёт подмеш с `nombreSubMalla`. |
| `std::uint64_t huellaPiezasLote(const std::vector<PiezaLoteEstatico> & piezas)` | Возвращает отпечаток FNV-1a состава группы: количество, объекты, меши, диапазоны индексов, сигнатуры материалов и матрицы (с -0, нормализованным к 0). |

### [`Rendering/Escena/LoteEstatico.cpp`](../../FunshiEngineGL/src/Rendering/Escena/LoteEstatico.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void mezclarBytes(std::uint64_t & h,const void * data,std::size_t len)` | Подмешивает `len` байт в 64-битный хеш FNV-1a `h`. |
| `template<typename T> void mezclarPod(std::uint64_t & h,const T & v)` | Подмешивает байты тривиального значения в хеш FNV-1a `h`. |
| `bool mat3Finita(const glm::mat3 & m)` | Сообщает, конечны ли все девять элементов матрицы. |
| `std::uint8_t flagsDeMalla(const Mesh * m)` | Возвращает флаги атрибутов сетки: бит 0 — UV, бит 1 — касательные, бит 2 — полный второй набор UV; 0, если сетка равна null. |
| `int celdaCoord(float v)` | Возвращает индекс ячейки для координаты, деля её на `kTamCelda` (24 единицы) и округляя вниз. |

### [`Rendering/Escena/OclusionHiZ.h`](../../FunshiEngineGL/src/Rendering/Escena/OclusionHiZ.h)

#### `class Rendering::OclusionHiZ`

Hi-Z окклюзия основного прохода. После непрозрачных объектов уменьшает глубину сцены до небольшого изображения и запрашивает её асинхронное чтение из GPU; когда данные поступают, строит `PiramideProfundidad` и отбрасывает загороженные объекты, пока камера остаётся близкой к камере на момент захвата.

| Функция | Описание |
|---|---|
| `explicit OclusionHiZ(Backend::IRenderBackend & backend)` | Создаёт окклюзию поверх заданного бэкенда, без захватов и пирамиды. |
| `~OclusionHiZ()` | Деструктор по умолчанию: освобождает уменьшенную цель и shader редукции. |
| `OclusionHiZ(const OclusionHiZ &) = delete` | Копирующий конструктор удалён: `OclusionHiZ` не копируется. |
| `OclusionHiZ & operator =(const OclusionHiZ &) = delete` | Удалённый оператор копирующего присваивания: `OclusionHiZ` нельзя копировать. |
| `void empezarPasada(const glm::mat4 & vista,const glm::mat4 & proyeccion)` | Сохраняет текущую камеру, забирает завершённое чтение из бэкенда, если оно соответствует выполняющемуся захвату, и перестраивает по нему пирамиду, а также включает отбрасывание, только если пирамида допустима и камера близка к камере захвата. |
| `void capturar(GestorShaders & shaders,RenderTarget & destino,int ancho,int alto)` | Уменьшает глубину цели до изображения шириной до 256 px с помощью shader `hiz_reducir`, запускает её асинхронное чтение и снова привязывает цель с её окном просмотра и тестом глубины. Ничего не делает, если нет асинхронного чтения, читаемой глубины или shader либо уже выполняются три чтения. |
| `bool tapada(const glm::vec3 & minimo,const glm::vec3 & maximo) const` | Указывает, перекрыт ли ограничивающий объём согласно пирамиде; возвращает `true` только пока отбраковка активна. |
| `bool activa() const` | Указывает, активно ли отсечение по окклюзии в текущем проходе. |
| `void terminarPasada()` | Отключает отбраковку по перекрытию по окончании прохода. |
| `void invalidar()` | Отбрасывает пирамиду и текущие чтения и отключает отсечение, например при новой сцене или смене камеры. |
| `static bool camaraParecida(const glm::mat4 & vistaA,const glm::mat4 & proyA,const glm::mat4 & vistaB,const glm::mat4 & proyB)` | Указывает, имеют ли две камеры одинаковую проекцию, позиции, отличающиеся менее чем на 1 единицу, и направления, отличающиеся менее чем на 10 градусов. |

#### `struct Rendering::OclusionHiZ::Captura`

Выполняющееся чтение глубины: идентификатор копии в бэкенде и вид и проекция, с которыми был выполнен захват.

### [`Rendering/Escena/OrdenDibujo.h`](../../FunshiEngineGL/src/Rendering/Escena/OrdenDibujo.h)

#### `struct Rendering::ClaveDibujo`

Данные видимого меша для сортировки: признак прозрачности, расстояние от камеры до центра его ограничивающего объёма, идентичность материала первой области и индекс в иерархии для разрешения равенства.

#### `struct Rendering::ClaveInstancia`

Данные видимого меша для инстансинга: признак возможности группировки, меш, сигнатура материала, признак зеркальной матрицы и уровень детализации.

#### `struct Rendering::TramoDibujo`

Отрезок последовательных отрисовок в последовательности: начальная позиция и количество.

#### `struct Rendering::ClaveSprite`

Данные уже отсортированного спрайта, общие для спрайтов одной инстанцированной отрисовки: путь к текстуре (null или пустой для сплошного цвета), фильтр по ближайшему соседу, UV-область и оттенок.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void ordenarDibujos(std::vector<ClaveDibujo> & claves)` | Сортирует отрисовки кадра: сначала непрозрачные по участку расстояния, материалу и спереди назад; в конце прозрачные сзади вперёд, с разрешением равенства по индексу. |
| `void mezclarFirmaMaterial(std::size_t & firma,const IMaterial & material)` | Подмешивает в `firma` значения, с которыми отрисовывается материал: цвета, блеск, масштаб и смещение UV, пути к картам и shader, двусторонность, режим прозрачности и порог альфа-отсечения. |
| `void mezclarFirma(std::size_t & firma,std::size_t valor)` | Объединяет `valor` с `firma` хеш-смешиванием в стиле `hash_combine`. |
| `void mezclarFirma(std::size_t & firma,const float * valores,int cantidad)` | Объединяет в `firma` биты каждого из `cantidad` float. |
| `std::vector<std::vector<std::size_t>> agruparInstancias(const std::vector<ClaveInstancia> & claves)` | Группирует меши-кандидаты с одинаковыми мешем, сигнатурой, зеркальностью и уровнем детализации. Возвращает группы как позиции в `claves` в порядке их первого элемента; не являющиеся кандидатами остаются в собственных группах. |
| `std::vector<TramoDibujo> agruparSpritesContiguos(const std::vector<ClaveSprite> & claves)` | Разбивает последовательность спрайтов на отрезки подряд идущих спрайтов с одинаковыми путём к текстуре, фильтром, областью и оттенком, без переупорядочивания: отрезки покрывают последовательность по порядку, поэтому отрисовка каждого отрезка одним вызовом растеризует то же самое в том же порядке. |
| `std::vector<TramoDibujo> agruparTramosIguales(const std::vector<int> & clases)` | Разбивает последовательность классов на подряд идущие отрезки одного класса без переупорядочивания; ландшафт использует её с диапазоном индексов каждого узла. |

### [`Rendering/Escena/OrdenDibujo.cpp`](../../FunshiEngineGL/src/Rendering/Escena/OrdenDibujo.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `int tramo(float distancia)` | Возвращает интервал расстояния: 0 до 1 единицы, а затем по одному на каждую степень 2. |
| `bool mismaRuta(const char * a,const char * b)` | Сообщает, совпадают ли два пути к текстуре; null и пустой считаются одинаковыми (сплошной цвет). |
| `bool spritesCompatibles(const ClaveSprite & a,const ClaveSprite & b)` | Сообщает, могут ли два спрайта попасть в одну отрисовку: одинаковые путь, фильтр, область и оттенок с точными значениями. |

### [`Rendering/Escena/PiramideProfundidad.h`](../../FunshiEngineGL/src/Rendering/Escena/PiramideProfundidad.h)

#### `class Rendering::PiramideProfundidad`

Пирамида глубины на CPU для Hi-Z окклюзии: уровни половинного размера, где каждый пиксель хранит наиболее удалённую глубину своего блока. Ограничивающий объём считается загороженным, если его ближайшая точка находится за максимумом покрываемых им пикселей.

| Функция | Описание |
|---|---|
| `void fijar(std::vector<float> nivel0,int ancho,int alto,const glm::mat4 & vistaProyeccion)` | Берёт уровень 0 глубин окна и вид-проекцию его прохода и строит уровни, сокращая блоки 2x2 по максимуму до 1x1. Оставляет пирамиду недопустимой, если размеры не соответствуют данным. |
| `void invalidar()` | Удаляет все уровни; пирамида становится недействительной. |
| `bool valida() const` | Указывает, есть ли у пирамиды уровни. |
| `const glm::mat4 & vistaProyeccion() const` | Возвращает матрицу вида-проекции прохода, создавшего глубину. |
| `int ancho() const` | Возвращает ширину уровня 0 или 0, если он недействителен. |
| `int alto() const` | Возвращает высоту уровня 0 или 0, если он недействителен. |
| `bool tapada(const glm::vec3 & minimo,const glm::vec3 & maximo) const` | Проецирует восемь углов ограничивающего объёма, выбирает уровень, на котором он покрывает не более 4x4 пикселей, и возвращает `true`, если его ближайшая глубина больше максимальной глубины этих пикселей. Возвращает `false`, если объём недопустим, пересекает плоскость камеры или находится вне экрана. |
| `static void empacar(float profundidad,std::uint8_t rgba[4])` | Кодирует глубину в [0, 1] в 24 бита RGB с округлением вверх и альфой 255. |
| `static float desempacar(const std::uint8_t rgba[4])` | Декодирует 24-битную глубину, сохранённую в каналах RGB. |
| `float maximoEn(int nivel,int x0,int y0,int x1,int y1) const` | Возвращает максимальную глубину прямоугольника пикселей заданного уровня, обрезанного по его границам. |

### [`Rendering/Escena/ProyeccionCamara.h`](../../FunshiEngineGL/src/Rendering/Escena/ProyeccionCamara.h)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline bool esOrtografica(const float p[16])` | Указывает, является ли матрица проекции, хранимая по столбцам, ортографической (элемент 11 равен 0). |
| `inline float nearDesdeProyeccion(const float p[16])` | Возвращает расстояние до ближней плоскости перспективной проекции, вычисленное по элементам 10 и 14; возвращает 0 для ортографической проекции и 0.01, если из матрицы невозможно получить конечное положительное значение. |

### [`Rendering/Escena/RenderTarget.h`](../../FunshiEngineGL/src/Rendering/Escena/RenderTarget.h)

#### `class RenderTarget`

RAII-обёртка цели рендеринга в текстуру бэкенда (FBO в OpenGL) с текстурами цвета и глубины. Используется предпросмотрами камер, подсветкой и Hi-Z окклюзией. Используемый размер совпадает с размером текстур, кроме случая `resizeReservando`, который оставляет текстуры больше и рисует в подпрямоугольник (0, 0, ширина, высота); его использует панель сцены во время перехода viewport.

| Функция | Описание |
|---|---|
| `void destroy()` | Уничтожает цель в бэкенде, если она есть, делает хэндлы недействительными и обнуляет используемый размер и размер текстур. |
| `void crear(int anchoTexturas,int altoTexturas)` | Уничтожает текущую цель, создаёт новую с текстурами `anchoTexturas` на `altoTexturas` и получает её текстуры цвета и глубины; если создание не удалось, остаётся пустой. |
| `explicit RenderTarget(Rendering::Backend::IRenderBackend & backend)` | Создаёт пустую цель, связанную с бэкендом, с помощью которого она будет создавать свои ресурсы. |
| `~RenderTarget()` | Деструктор: уничтожает цель в backend. |
| `RenderTarget(const RenderTarget &) = delete` | Копирующий конструктор удалён: `RenderTarget` не копируется. |
| `RenderTarget & operator =(const RenderTarget &) = delete` | Удалённый оператор копирующего присваивания: `RenderTarget` нельзя копировать. |
| `void resize(int w,int h)` | Оставляет у цели текстуры точно заданного размера и получает её текстуры цвета и глубины: пересоздаёт её, если используемый размер или размер текстур другой. Ничего не делает, если размер не положителен или уже точно такой; если создание не удалось, остаётся пустой. |
| `void resizeReservando(int w,int h,int reservaAncho,int reservaAlto)` | Устанавливает используемый размер `w` на `h`, не пересоздавая цель, пока её текстур хватает; если не хватает, пересоздаёт их размером `max(w, reservaAncho)` на `max(h, reservaAlto)`. Рисование идёт в прямоугольник (0, 0, `w`, `h`), а показывается он с UV из `getUvMaxU` и `getUvMaxV`. Ничего не делает, если размер не положителен; если создание не удалось, остаётся пустой. |
| `void bind()` | Привязывает цель как framebuffer отрисовки, если она существует. |
| `void unbind()` | Снова привязывает framebuffer окна по умолчанию. |
| `Rendering::Backend::Handle getTargetHandle() const` | Возвращает handle цели в бэкенде. |
| `Rendering::Backend::Handle getColorTexture() const` | Возвращает хэндл цветовой текстуры. |
| `Rendering::Backend::Handle getDepthTexture() const` | Возвращает хэндл текстуры глубины или `kInvalidHandle`, если бэкенд её не предоставляет. |
| `int getWidth() const` | Возвращает используемую ширину в пикселях. |
| `int getHeight() const` | Возвращает используемую высоту в пикселях. |
| `int getAllocatedWidth() const` | Возвращает ширину текстур в пикселях; совпадает с используемой шириной, кроме случая `resizeReservando`. |
| `int getAllocatedHeight() const` | Возвращает высоту текстур в пикселях; совпадает с используемой высотой, кроме случая `resizeReservando`. |
| `float getUvMaxU() const` | Возвращает координату U, на которой заканчивается используемая ширина (используемая ширина, делённая на ширину текстур), или 1, если текстур нет. |
| `float getUvMaxV() const` | Возвращает координату V, на которой заканчивается используемая высота (используемая высота, делённая на высоту текстур), или 1, если текстур нет. |

### [`Rendering/Escena/ResaltadoSeleccion.h`](../../FunshiEngineGL/src/Rendering/Escena/ResaltadoSeleccion.h)

#### `struct ResaltadoSeleccion::Parametros`

Вычисленные параметры контура выделения: цвет, ширина ядра и спада, толщина, период и альфа линии загороженной части и радиус в пикселях, который обходят shader расстояния.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `Parametros resolver(const Apariencia * apariencia,float escalaInterfaz)` | Возвращает параметры подсветки: эффективный цвет подсветки профиля (или цвет по умолчанию, если он нулевой) и ширины, масштабированные масштабом интерфейса, ограниченным [0.5, 4] (1, если он не конечен), с радиусом, ограниченным [1, 20]. |
| `float alfaHalo(float distancia,const Parametros & p)` | Возвращает альфу контура на заданном расстоянии в пикселях: 1 внутри ядра со спадом по `smoothstep` до 0 в конце зоны спада; 0 для отрицательных или неконечных расстояний. |
| `float alfaOculto(float distancia,float x,float y,const Parametros & p)` | Возвращает альфу пунктирной линии загороженной части в пикселе (`x`, `y`): `alfaOculto` в половине каждого диагонального периода в пределах толщины и 0 в остальных случаях. |
| `float distanciaVista(float profundidad,float p10,float p14,bool ortografica)` | Преобразует глубину z-буфера в [0, 1] в положительное расстояние в пространстве вида, используя элементы 10 и 14 проекции, перспективной или ортографической; возвращает 0, если знаменатель нулевой. |
| `float margen(float distancia)` | Возвращает допуск по глубине для признания фрагмента видимым: 0.2 % расстояния с минимумом 0.01. |
| `bool esVisible(float distanciaObjeto,float distanciaEscena)` | Указывает, находится ли фрагмент объекта перед видимым в сцене с запасом по глубине для этого расстояния. |

### [`Rendering/Escena/ResaltadoSeleccion.cpp`](../../FunshiEngineGL/src/Rendering/Escena/ResaltadoSeleccion.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `float acotar(float v,float minimo,float maximo)` | Возвращает значение, ограниченное интервалом [`minimo`, `maximo`]. |
| `float smoothstep(float a,float b,float x)` | Возвращает гладкую кубическую интерполяцию `x` между `a` и `b`; если `b <= a`, возвращает ступеньку в `a`. |

### [`Rendering/Escena/SceneRenderer.h`](../../FunshiEngineGL/src/Rendering/Escena/SceneRenderer.h)

#### `class SceneRenderer`

Проход рендеринга сцены, использующий `GameObject` только как данные через `FrameContext`. Владеет `MeshRenderer` и рендерерами сетки, теней, спрайтов, тайлмапов, ландшафтов, частиц, 3D-canvas и импостеров, кэшем статических пакетов, Hi-Z окклюзией, экранными эффектами и целями предпросмотров и подсветки и обращается к GPU только через `IRenderBackend`.

| Функция | Описание |
|---|---|
| `explicit SceneRenderer(Rendering::Backend::IRenderBackend & backend)` | Создаёт рендерер поверх внедрённого бэкенда: создаёт `MeshRenderer` и проход эффектов и назначает бэкенд всем внутренним рендерерам. |
| `~SceneRenderer()` | Деструктор по умолчанию: освобождает принадлежащие ему рендереры и цели. |
| `void setTextureManager(TextureManager * textureManager)` | Внедряет менеджер общих текстур в `MeshRenderer`, рендереры спрайтов, тайлмапов, ландшафтов, частиц и 3D-canvas и в проход эффектов. |
| `void setResolvedorMateriales(IResolutorMateriales * resolvedor)` | Внедряет в `MeshRenderer` резолвер, определяющий материал каждого региона меша. |
| `void setGestorShaders(Rendering::GestorShaders * gestorShaders)` | Сохраняет менеджер shader-ов и раздаёт его проходу эффектов, `MeshRenderer`, импостерам, глобальному рендереру линий и рендерерам спрайтов, тайлмапов, ландшафтов, частиц и 3D-canvas. |
| `Rendering::TerrenoRenderer & getTerrenoRenderer()` | Возвращает внутренний `TerrenoRenderer`, который инструмент кистей использует для загрузки изменённой области и отрисовки кольца кисти. |
| `void render(const FrameContext & ctx,GameObject * activeCameraObject,CameraComponent * camara)` | Рендерит кадр с активной камеры: подготавливает тени, рисует предпросмотры, собирает подсветку и разрешает экранные эффекты, затем рисует основной проход в цель панели или в окно, проходя через собственную цель, когда есть эффекты, подсветка или окклюзия. Если контекст содержит резерв для цели панели, резервирует её через `resizeReservando` и рисует в подпрямоугольник запрошенного размера. |
| `const std::vector<std::unique_ptr<RenderTarget>> & viewportTargets() const` | Возвращает цели рендеринга предпросмотров камер, созданные в последнем кадре; пусто, если в кадре нет интерфейса редактора. |
| `const std::vector<GameObject * > & viewportObjects() const` | Возвращает объекты камер, создавшие каждый предпросмотр, в том же порядке, что и `viewportTargets()`. |
| `const Rendering::CacheLotesPorVista & lotesEstaticos() const` | Возвращает кэши статического пакета основного прохода и каждого превью. |
| `void limpiarCachesEscena()` | Освобождает GPU-кэши, связанные с текущей сценой (статические пакеты, импосторы, меши тайлмапов и `MeshRenderer`, частицы, canvas и ландшафты), не отбрасывая общие shader и текстуры. |
| `void purgarTexturasExpiradas()` | Просит `MeshRenderer` освободить истёкшие общие текстуры. |
| `void destruir()` | Освобождает при активном графическом контексте все ресурсы GPU рендерера: пакеты, импостеры, сетку грида, эффекты, кубическую карту и куб skybox, спрайты, частицы, canvas, тайлмапы, ландшафты, шейдер рендерера линий, а также цели и программы подсветки. |
| `static void colorFondo(const FrameContext & ctx,float out[3])` | Записывает в `out` цвет очистки кадра: цвет из контекста, если он передан, или эффективный фон профиля оформления (чёрный, если профиля тоже нет). |
| `void dibujarViewportsPrevios(const FrameContext & ctx)` | Для каждой камеры с активным предпросмотром рисует сцену в цель 400x250, повторно используя цель предыдущего кадра для того же объекта, и заменяет списки целей и объектов. Ничего не делает, если бэкенд недоступен. Без интерфейса редактора (`hayInterfazEditor` равно false) связывает каждую камеру с предпросмотром с её объектом, но ничего не рисует, не создаёт целей и оставляет списки пустыми. В конце вытесняет кэши статического пакета превью, которые не рисовались в этом кадре. |
| `void dibujarEscena(const FrameContext & ctx,const float view[16],const float projection[16],GameObject * camaraOjo,int viewportAncho,int viewportAlto,bool esPasadaPrincipal)` | Рисует сцену с заданными видом и проекцией: настраивает рендерер линий и горизонт, рисует небо (вне 2D) и сетку, задаёт туман и освещение и рисует объекты, ландшафты, тайлмапы, спрайты (в режиме сетки, если требуется), частицы, 3D-canvas и, в основном проходе, направляющую оси. Объекты используют кэш статического пакета вида: основной или кэш камеры превью. |
| `void prepararLucesFrame(const FrameContext & ctx)` | Передаёт в `MeshRenderer` источники света кадра и глобальное фоновое освещение. |
| `void prepararSombras(const FrameContext & ctx,CameraComponent * camara)` | Формирует вход `PasadaSombras` из источников света и их владельцев, объектов, ландшафтов (вне 2D), размера framebuffer и позиции и направления взгляда камеры и выполняет проход, генерирующий карты глубины кадра. |
| `void dibujarGameObjectsConOjo(const FrameContext & ctx,GameObject * camaraOjo,const float view[16],const float projection[16],int anchoPx,int altoPx)` | Рисует сетки объектов, применяя правила отбрасывания `ConfigRendimiento`, отсечение по кластерам, окклюзию Hi-Z, порядок отрисовки, инстансинг, статические пакеты и импостеры в соответствии с конфигурацией; затем рисует отладочные маркеры и, наконец, слои переднего плана и overlay с проекцией переднего плана после очистки глубины. При включённых сортировке, инстансинге или пакетах материал каждой области каждой видимой сетки разрешается один раз и используется для сортировки, инстансинга, пакета и отрисовки. |
| `void dibujarObjectConOjo(const FrameContext & ctx,GameObject * object,GameObject * camaraOjo,const float view[16],const float projection[16],bool mallas=true,bool marcadores=true)` | Обрабатывает активный объект: если `mallas` истинно, разрешает его сетку, отбрасывает её или отправляет в импостер, в список ожидающих его слоя или рисует напрямую с выбранным уровнем детализации; если `marcadores` истинно, рисует маркеры света и камеры и видимый коллайдер. |
| `bool cajaMalla(const Mesh * malla,const float modelo[16],glm::vec3 & minimo,glm::vec3 & maximo)` | Вычисляет мировой ограничивающий параллелепипед меша с заданной матрицей, кэшируя локальный параллелепипед для каждого меша по количеству вершин и ревизии геометрии. Возвращает `false`, если меш null, имеет кости или его границы не удаётся вычислить. |
| `bool descartarMalla(const FrameContext & ctx,GameObject * object,const glm::vec3 & minimo,const glm::vec3 & maximo)` | Указывает, не отрисовывается ли объект с этим боксом из-за frustum, расстояния, размера или окклюзии, регистрируя причину в статистике. Выделенный объект никогда не отбрасывается. |
| `void dibujarCanvas3D(const FrameContext & ctx,const float view[16],const float projection[16],GameObject * camaraOjo,int viewportAncho,int viewportAlto,bool esPasadaPrincipal)` | Рисует canvas в режиме камеры (только из их камеры или в представлении редактора) и в режиме мира, упорядоченные от самого дальнего к самому ближнему; в основном проходе редактора добавляет контур выбранного canvas и выбранного элемента. |
| `void dibujarParticulas(const FrameContext & ctx,const float view[16],const float projection[16])` | Рисует частицы системы сцены, если она существует и содержит частицы. |
| `void dibujarSprites(const FrameContext & ctx,const float view[16],const float projection[16])` | Собирает активные объекты с `SpriteRenderer`, стабильно сортирует их по Z их мировой матрицы (сзади вперёд) и рисует каждый спрайт с его текстурой, оттенком, размером, UV-прямоугольником (инвертированным при горизонтальном отражении) и фильтром. Рисует их отрезками подряд идущих спрайтов с одинаковыми текстурой, фильтром, областью и оттенком (`agruparSpritesContiguos`), каждый отрезок через `SpriteRenderer::dibujarLote`, не меняя порядок. |
| `void dibujarTilemaps(const FrameContext & ctx,const float view[16],const float projection[16])` | Собирает активные объекты с `Tilemap` и запечённой сеткой, стабильно сортирует их по Z их мировой матрицы и рисует каждую сетку с изображением её тайлсета. |
| `void dibujarTerrenos(const FrameContext & ctx,const float view[16],const float projection[16])` | Начинает кадр `TerrenoRenderer` и рисует каждый активный компонент `Terreno` с данными, используя мировую матрицу его объекта и окружение освещения `MeshRenderer`. |
| `bool recogerResaltado(const FrameContext & ctx)` | Собирает меши (с их костями, если есть поза), спрайты и тайлмапы выбранного объекта и его активных потомков. Возвращает `true`, если есть что подсвечивать; `false`, если выделения нет, отладочные визуализации не показываются или shader дали сбой. |
| `std::vector<Rendering::EfectoResuelto> resolverEfectosComponentes(const FrameContext & ctx,GameObject * camaraObjeto,CameraComponent * camara)` | Собирает компоненты `EfectoPantalla` активных объектов с их мировой матрицей и разрешает их для рисующей камеры, обновляя их веса и плавные переходы. Возвращает список разрешённых эффектов, пустой, если нет камеры или эффектов. |
| `void dibujarResaltado(const FrameContext & ctx,const float view[16],const float projection[16],RenderTarget & destino,int ancho,int alto)` | Рисует рамку выделения поверх `destino` в три шага: силуэт в маске, сравниваемый с глубиной сцены (видимый и перекрытый), расстояние до маски в отдельном проходе и композиция рамки с альфой. Помечает подсветку как неудачную, если её шейдеры не удаётся получить. |
| `bool dibujarVentanaConResaltado(const FrameContext & ctx,GameObject * activeCameraObject,CameraComponent * camara)` | Рисует основной проход в собственную цель размером с окно, применяет подсветку и копирует результат в окно шейдером `copia_pantalla`. Возвращает `false`, если нет менеджера шейдеров, допустимого размера, шейдера копирования или цели. |
| `void dibujarMarcadorLuz(GameObject * object,const Apariencia * apariencia)` | Рисует каркасный октаэдр радиусом 0.5 в позиции объекта цветом маркера света из профиля или жёлтым по умолчанию. |
| `void dibujarMarcadorCamara(const FrameContext & ctx,GameObject * object)` | Рисует каркасом frustum камеры объекта (усечённую пирамиду в перспективе или бокс в ортографии) с соотношением сторон цели или ImGui и цветом маркера камеры из профиля или голубым по умолчанию. |
| `void dibujarCielo(const FrameContext & ctx,const float view[16],const float projection[16],const float camaraMundo[3])` | Рисует фон сцены без записи глубины: кубическую карту первого видимого `Skybox`, если у неё есть все шесть граней и её можно отрисовать, или, в противном случае, процедурное градиентное небо полноэкранным треугольником с эффективными параметрами профиля. Ничего не делает без профиля оформления. |
| `bool dibujarSkyboxCubemap(const Skybox * skybox,const float view[16],const float projection[16])` | Рисует кубическую карту `Skybox` на кубе с центром в камере (вид без переноса, сравнение глубины «меньше или равно» и без записи глубины), перезагружая её при изменении ключа путей и дат, который проверяется не чаще раза в секунду. Возвращает `false`, если отсутствует какая-либо грань, кубическую карту не удалось загрузить или отсутствует шейдер или сетка. |
| `bool cargarCubemap(const std::string rutas[6])` | Декодирует шесть граней в RGBA через stb_image и создаёт cubemap-текстуру с mipmap. Возвращает `false` и сообщает через `stderr`, если какую-либо грань не удаётся прочитать, грани не квадратные или имеют разный размер либо бэкенд не создаёт текстуру. |
| `void dibujarGuiaEje(const FrameContext & ctx,const float camaraMundo[3])` | Рисует направляющую прямую активной оси над выбранным объектом в глобальных или локальных координатах до горизонта с размытием сетки и цветом оси, скорректированным по контрасту относительно сетки или фона. |
| `void dibujarGrillaEditor(const FrameContext & ctx,const float camaraMundo[3],const float projection[16])` | Если сетка включена, рисует 2D-сетку в 2D-режиме или сетку первого объекта с компонентом `Grid`. |
| `void dibujarGrilla2D(const FrameContext & ctx,const float camaraMundo[3],const float projection[16])` | Рисует сетку в плоскости XY, покрывающую ортографическое представление, с шагом, растущим кратно 5 для ограничения плотности, основными линиями через каждые 5 и окрашенными осями X и Y, с серыми цветами в зависимости от яркости фона. |
| `void dibujarGrilla(const FrameContext & ctx,GameObject * object,const float camaraMundo[3])` | Рисует бесконечную сетку компонента `Grid` объекта с его мировой матрицей, эффективным цветом профиля и размытием текущего радиуса. Ничего не делает, если сетка невидима или профиль отсутствует. |
| `static float radioDifuminado(const FrameContext & ctx)` | Возвращает радиус размытия пола из профиля оформления (или значение по умолчанию без профиля), ограниченный `Difuminado::desdeRadio`. |
| `bool colorReferenciaGuia(const FrameContext & ctx,float out[3]) const` | Записывает в `out` цвет, относительно которого измеряется контраст направляющей оси: эффективный цвет первой сетки, если она видима, или цвет фона. Возвращает `false`, если профиля оформления нет или `out` равен null. |
| `bool oclusionPedida() const` | Сообщает, включено ли окклюзионное отсечение в конфигурации производительности и поддерживает ли бэкенд асинхронное чтение. |

#### `struct SceneRenderer::FrameContext`

Данные сцены для кадра рендеринга, действительные только во время `render`: список объектов, профиль внешнего вида, `AssetManager`, дельта времени, выделение, источники света и их владельцы, размер framebuffer и необязательная цель панели, направляющая оси, 2D-режим, система частиц, свойства сцены, цвет фона, игровая камера, флаги вида редактора, сетка и каркасный режим, масштаб интерфейса, а также признак наличия интерфейса редактора, который показывает предпросмотры камер. Необязательно содержит реестр, владеющий списком: с ним проходы террейнов, тайлмапов, спрайтов и 3D-канвасов обходят его представления по типу вместо всего списка.

#### `struct SceneRenderer::MallaPendiente`

Видимый меш, накопленный для последующей отрисовки: объект, меш, матрица модели, дальнее расстояние и расстояние до центра, центр в мире и уровень детализации.

#### `struct SceneRenderer::CajaCacheMalla`

Кэшированный локальный ограничивающий объём меша вместе с количеством вершин и ревизией геометрии, с которыми он был вычислен.

#### `struct SceneRenderer::MallaResaltada`

Подсвечиваемый меш: меш, матрица модели и необязательные матрицы костей с их количеством.

#### `struct SceneRenderer::SpriteResaltado`

Подсвечиваемый спрайт с его матрицей модели.

#### `struct SceneRenderer::TilemapResaltado`

Подсвечиваемый тайлмап с его матрицей модели и путём к его тайлсету.

### [`Rendering/Escena/SceneRenderer.cpp`](../../FunshiEngineGL/src/Rendering/Escena/SceneRenderer.cpp)

#### `struct SceneRenderer::render::PasadaEscena`

Локальный страж `render`, открывающий проход сцены в глобальной статистике и измеряющий время отрисовки на протяжении своего существования, закрывая проход при выходе любым путём.

| Функция | Описание |
|---|---|
| `PasadaEscena()` | Открывает проход сцены в `Estadisticas::global()` и запускает таймер отрисовки. |
| `~PasadaEscena()` | Закрывает проход сцены в глобальной статистике; секундомер прибавляет прошедшее время отрисовки. |

#### `struct SceneRenderer::render::FinFrameCanvas`

Локальный страж `render`, который при выходе вызывает `finFrame()` рендерера 3D-canvas, чтобы освободить пакеты canvas, не отрисованных в кадре.

| Функция | Описание |
|---|---|
| `~FinFrameCanvas()` | Вызывает `finFrame()` у связанного `CanvasRenderer3D`. |

### [`Rendering/Escena/SceneRendererCanvas.cpp`](../../FunshiEngineGL/src/Rendering/Escena/SceneRendererCanvas.cpp)

#### `struct SceneRenderer::dibujarCanvas3D::Visible`

Canvas, видимый в проходе: объект, плоскость отрисовки и расстояние от его центра до глаза.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void agregarRect(LineBuilder & builder,const PlanoCanvas & plano,float x,float y,float w,float h,const glm::vec3 & ojo,const float color[4])` | Добавляет в построитель линий замкнутый контур заданного прямоугольника в плоскости canvas с углами, слегка смещёнными к глазу. |

### [`Rendering/Escena/SceneRendererDetalle.h`](../../FunshiEngineGL/src/Rendering/Escena/SceneRendererDetalle.h)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `static std::int64_t mtimeSegundos(const std::string & ruta)` | Возвращает дату последнего изменения файла как отсчёт часов файловой системы от их эпохи или 0, если файла нет или запрос невозможен. |

### [`Rendering/Escena/SceneRendererObjetos.cpp`](../../FunshiEngineGL/src/Rendering/Escena/SceneRendererObjetos.cpp)

#### `struct SceneRenderer::dibujarSprites::Entrada`

Отрисовываемый спрайт с его Z порядка и мировой матрицей.

#### `struct SceneRenderer::dibujarTilemaps::Entrada`

Отрисовываемый тайлмап с его мировой матрицей, Z порядка и путём к его тайлсету.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool objetoEstaticoElegibleParaLote(GameObject * obj,const Mesh * malla)` | Сообщает, может ли объект быть объединён в статический пакет: непустой меш с нормалями, без костей и изменённой геометрии, не более `kMaxTriangulosPieza` треугольников, без аниматоров, без твёрдого тела с массой и без скриптов на нём или его предках. |

### [`Rendering/Escena/SceneRendererResaltado.cpp`](../../FunshiEngineGL/src/Rendering/Escena/SceneRendererResaltado.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool esParteDeLaSeleccion(GameObject * objeto,GameObject * seleccionado)` | Указывает, является ли объект выделенным или его потомком, проходя до 1024 уровней родителей. |

## Rendering/Estadisticas

Покадровые счётчики производительности движка. `Estadisticas` накапливает вызовы отрисовки, треугольники, объекты, отброшенные по причинам, пакеты, импостеры, кластеры, карты теней и время отрисовки и физики, закрывает каждый кадр и поддерживает скользящее среднее, которое читают overlay viewport и команда `stats` канала управления.

### [`Rendering/Estadisticas/EstadisticasCuadro.h`](../../FunshiEngineGL/src/Rendering/Estadisticas/EstadisticasCuadro.h)

#### `enum Rendering::MotivoDescarte`

Причина, по которой объект не был отрисован: `Frustum`, `Distancia`, `Tamano` или `Oclusion`; `Cantidad` — количество причин.

#### `struct Rendering::EstadisticasFisica`

Состояние физической симуляции в кадре: активные и спящие тела, пары широкой фазы и признак достижения предела подшагов.

#### `struct Rendering::EstadisticasCuadro`

Счётчики кадра: вызовы отрисовки и треугольники сцены и других видов, объекты, отрисованные и отброшенные по причинам, инстансы, статические пакеты, импостеры, кластеры, проходы теней (отрисованные и повторно использованные), время CPU на отрисовку, физику и кадр в миллисекундах и состояние физики.

| Функция | Описание |
|---|---|
| `std::uint32_t totalDescartados() const` | Возвращает сумму объектов, отброшенных по всем причинам. |

#### `class Rendering::Estadisticas`

Глобальный накопитель статистики рендеринга. Суммирует счётчики текущего кадра из главного потока, при закрытии кадра сохраняет его как последний кадр и в кольцевую историю из `kVentana` (60) кадров для вычисления средних значений и хранит возможности графического контекста.

| Функция | Описание |
|---|---|
| `static Estadisticas & global()` | Возвращает единственный экземпляр `Estadisticas`, создаваемый при первом использовании. |
| `void cerrarCuadro(float msCuadro)` | Закрывает текущий кадр с его длительностью `msCuadro`: сохраняет его как последний кадр и в истории, увеличивает общий счётчик и начинает пустой кадр, сохраняющий состояние физики; также закрывает любой открытый проход сцены. |
| `void registrarDibujo(std::uint64_t triangulos)` | Учитывает вызов отрисовки с его треугольниками: внутри прохода сцены прибавляет к счётчикам сцены, а вне его — к счётчикам других видов. |
| `void abrirPasadaEscena()` | Открывает проход сцены (допускает вложенность): регистрируемые вызовы отрисовки учитываются для сцены. |
| `void cerrarPasadaEscena()` | Закрывает открытый проход сцены; не опускается ниже нуля. |
| `bool enPasadaEscena() const` | Указывает, есть ли хотя бы один открытый проход сцены. |
| `void registrarObjetoDibujado(std::uint32_t n=1)` | Прибавляет `n` нарисованных объектов к текущему кадру. |
| `void registrarDescarte(MotivoDescarte motivo)` | Прибавляет объект, отброшенный по указанной причине; игнорирует значения вне диапазона. |
| `void registrarInstancias(std::uint32_t n)` | Прибавляет `n` нарисованных экземпляров к текущему кадру. |
| `void registrarLoteEstatico(std::uint32_t objetosAgrupados)` | Учитывает нарисованный статический пакет и прибавляет сгруппированные в нём объекты. |
| `void registrarImpostores(std::uint32_t dibujados,std::uint32_t horneados=0)` | Прибавляет нарисованные и запечённые импостеры в текущем кадре. |
| `void registrarClusteres(std::uint32_t dibujados,std::uint32_t descartados)` | Прибавляет нарисованные и отброшенные кластеры больших мешей в текущем кадре. |
| `void registrarMapaSombra()` | Учитывает нарисованный проход глубины (карту теней или грань cubemap). |
| `void registrarMapaSombraReutilizado(std::uint32_t pasadas=1)` | Прибавляет проходы теней, которые не рисовались, потому что была повторно использована карта предыдущего кадра. |
| `void registrarMapaSombraEstaticoReutilizado(std::uint32_t pasadas=1)` | Прибавляет проходы теней, в которых статическая карта была скопирована и перерисованы только динамические объекты. |
| `void sumarMallasEnSombra(std::uint32_t n)` | Прибавляет `n` мешей, нарисованных в проходах теней. |
| `void sumarMsDibujo(float ms)` | Прибавляет миллисекунды CPU ко времени отрисовки текущего кадра. |
| `void sumarMsFisica(float ms)` | Прибавляет миллисекунды CPU ко времени физики текущего кадра. |
| `void fijarFisica(const EstadisticasFisica & f)` | Заменяет состояние физики текущего кадра. |
| `void fijarCapacidades(const CapacidadesGrafico & c)` | Сохраняет возможности графического контекста; `reiniciar` их не удаляет. |
| `const CapacidadesGrafico & capacidades() const` | Возвращает сохранённые возможности графического контекста. |
| `const EstadisticasCuadro & ultimo() const` | Возвращает счётчики последнего завершённого кадра. |
| `EstadisticasCuadro promedio() const` | Возвращает среднее по кадрам истории (до 60) со счётчиками, округлёнными до ближайшего целого, и состоянием физики последнего кадра; если кадров нет, возвращает нулевые счётчики. |
| `int cuadrosEnPromedio() const` | Возвращает, сколько кадров входит в текущее среднее. |
| `std::uint64_t cuadrosTotales() const` | Возвращает общее количество закрытых кадров с последнего сброса. |
| `void reiniciar()` | Обнуляет все счётчики, историю и итоги, сохраняя возможности графического контекста. |

#### `class Rendering::CronometroEstadisticas`

Таймер области видимости: измеряет время между своим созданием и уничтожением и добавляет его к времени отрисовки или физики `Estadisticas::global()`.

| Функция | Описание |
|---|---|
| `explicit CronometroEstadisticas(Destino destino)` | Сохраняет цель и момент начала измерения. |
| `~CronometroEstadisticas()` | Вычисляет миллисекунды, прошедшие с момента создания, и прибавляет их ко времени отрисовки или физики глобальной статистики. |
| `CronometroEstadisticas(const CronometroEstadisticas &) = delete` | Копирующий конструктор удалён: `CronometroEstadisticas` не копируется. |
| `CronometroEstadisticas & operator =(const CronometroEstadisticas &) = delete` | Удалённый оператор копирующего присваивания: `CronometroEstadisticas` нельзя копировать. |

#### `enum Rendering::CronometroEstadisticas::Destino`

Счётчик, к которому добавляется измеренное время: `Dibujo` или `Fisica`.

### [`Rendering/Estadisticas/EstadisticasCuadro.cpp`](../../FunshiEngineGL/src/Rendering/Estadisticas/EstadisticasCuadro.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::int64_t ahoraNs()` | Возвращает текущий момент монотонных часов (`steady_clock`) в наносекундах. |

## Rendering/Lineas

Отрисовка толстых линий редактора с помощью современного конвейера OpenGL: каждый отрезок разворачивается в квад из двух треугольников, ширину которого в пикселях вычисляет shader. Включает построитель геометрии на CPU, пакет на GPU, рендерер линий с его shader, бесконечную сетку с радиальным растворением и направляющие осей объектов.

### [`Rendering/Lineas/GrillaRenderer.h`](../../FunshiEngineGL/src/Rendering/Lineas/GrillaRenderer.h)

#### `class GrillaRenderer`

Рендерер сетки редактора: бесконечная плоскость с фиксированным шагом (второстепенные линии каждую единицу и основные каждые 5), обрезанная кругом горизонта с центром в камере, с радиальным размытием по вершинам и окрашенными осями X, Y и Z. Хранит `LineBuilder` и `LineBatch` для каждой ширины линии (1, 2 и 3 px) и перестраивает геометрию только при изменении локальной камеры, радиуса или цвета.

| Функция | Описание |
|---|---|
| `explicit GrillaRenderer(Rendering::Backend::IRenderBackend & backend)` | Конструктор: сохраняет внедрённый бэкенд рендеринга и создаёт с его помощью три пакета линий (второстепенные, основные и оси). |
| `~GrillaRenderer()` | Деструктор: отбрасывает геометрию на CPU, вызывая `destruir`; пакеты освобождают свои ресурсы GPU в собственных деструкторах. |
| `void dibujar(const float model[16],const float colorGrilla[3],const float camaraMundo[3],const Difuminado & dif)` | Рисует сетку с матрицей `model` объекта "Grilla": преобразует камеру в локальное пространство, ограничивает размытие, перестраивает и повторно загружает геометрию, только если изменился ключ (камера, радиус, подразделения или цвет), и рисует три пакета толщиной 1, 2 и 3 px с включённым смешиванием. Ничего не делает, если отсутствует какой-либо указатель или бэкенд недоступен. |
| `void destruir()` | Очищает геометрию на CPU для трёх толщин и делает недействительным ключ кэша, так что следующий вызов `dibujar` перестраивает сетку. |
| `void reconstruir(const float color[3],float camX,float camZ,const Difuminado & dif)` | Перестраивает всю геометрию для заданных цвета, локальной камеры и размытия: второстепенные и основные линии в пределах радиуса по X и Z, оси X и Z на плоскости и вертикальный отрезок оси Y с альфой, соответствующей расстоянию камеры до начала координат. |

### [`Rendering/Lineas/GrillaRenderer.cpp`](../../FunshiEngineGL/src/Rendering/Lineas/GrillaRenderer.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void agregarSegmentoRGBA(LineBuilder & out,const float color[3],float ax,float az,float alphaA,float bx,float bz,float alphaB)` | Добавляет в `LineBuilder` отрезок сетки на плоскости Y = 0 между (`ax`, `az`) и (`bx`, `bz`) с заданным цветом и разной альфой на каждом конце, которую пакет интерполирует вдоль отрезка. |
| `void emitirLineaPlano(LineBuilder & out,const float color[3],float fija,float camX,float camZ,bool variaZ,const Difuminado & dif)` | Выводит линию сетки, параллельную Z (если `variaZ`) или X, расположенную на координате `fija`, обрезанную кругом радиуса `dif.fin` с центром в камере и разбитую на `kSubdivisiones` сегментов с альфой каждой вершины в зависимости от её радиального расстояния. Ничего не выводит, если линия находится вне круга. |
| `void colorEjeConContraste(int eje,const float colorGrilla[3],float out[3])` | Записывает в `out` цвет RGB указанной оси (X красный, Y зелёный, Z синий), скорректированный по контрасту относительно эффективного цвета сетки, с помощью `GuiaEje::colorEfectivo`. |

### [`Rendering/Lineas/GuiaEje.h`](../../FunshiEngineGL/src/Rendering/Lineas/GuiaEje.h)

#### `struct GuiaEje::Eje`

Прямая направляющей оси: начало (позиция объекта в мире) и единичное направление.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool calcularEje(const float matrizGlobal[16],int eje,bool coordenadasGlobales,Eje * out)` | Вычисляет в `out` прямую направляющей оси `eje` по глобальной матрице в порядке column-major: начало — это перенос, а направление — мировая ось в глобальном режиме или нормализованный столбец оси в локальном режиме. Возвращает `false`, не изменяя `out`, если ось недопустима, матрица содержит неконечные значения или столбец вырожден. |
| `void emitir(LineBuilder & out,const Eje & eje,const float camaraMundo[3],const float color[3],const Difuminado & dif)` | Добавляет в `out` направляющую оси, аналитически обрезанную сферой горизонта с центром в камере и плоскостью пола (Y = −0.5), разбитую на `dif.subdivisiones` сегментов с альфой каждой вершины в зависимости от её 3D-расстояния до камеры. Ничего не выводит, если данные недопустимы или прямая находится за горизонтом или под полом. |
| `void colorEje(int eje,float rgba[4])` | Записывает в `rgba` непрозрачный базовый цвет оси: X красный, Y зелёный, Z синий и белый для недопустимой оси; ничего не делает, если `rgba` равен `nullptr`. |
| `void colorEfectivo(int eje,const float referencia[3],float rgba[4])` | Записывает в `rgba` базовый цвет оси, скорректированный по контрасту относительно цвета `referencia` с помощью `AparienciaUtil::ejeContraste`; при нулевом `referencia` оставляет базовый цвет, а при нулевом `rgba` ничего не делает. |

### [`Rendering/Lineas/LineBatch.h`](../../FunshiEngineGL/src/Rendering/Lineas/LineBatch.h)

#### `class LineBatch`

GPU-сторона `LineBuilder`: владеет по RAII непрозрачным handle пакета линий бэкенда (VAO и VBO в OpenGL 3) и количеством его вершин. Повторно используется сеткой, маркерами и коллайдерами от кадра к кадру: геометрия загружается в первый раз и затем обновляется, с единственным вызовом отрисовки на проход.

| Функция | Описание |
|---|---|
| `void destroy()` | Уничтожает пакет в бэкенде, если он существует, делает хэндл недействительным и обнуляет количество вершин. |
| `explicit LineBatch(Rendering::Backend::IRenderBackend & backend)` | Конструктор: сохраняет бэкенд, с помощью которого создаются и уничтожаются ресурсы, пока не создавая ни одного. |
| `~LineBatch()` | Деструктор: освобождает ресурс GPU пакета, если он существует. |
| `LineBatch(const LineBatch &) = delete` | Копирующий конструктор удалён: `LineBatch` не копируется. |
| `LineBatch & operator =(const LineBatch &) = delete` | Удалённый оператор копирующего присваивания: `LineBatch` нельзя копировать. |
| `LineBatch(LineBatch && other)` | Перемещающий конструктор: забирает бэкенд, handle и количество вершин у `other` и оставляет `other` без ресурса. |
| `LineBatch & operator =(LineBatch && other)` | Перемещающее присваивание: освобождает собственный ресурс и забирает бэкенд, handle и количество вершин у `other`, который остаётся без ресурса. Возвращает `*this`. |
| `void upload(const LineBuilder & builder)` | Создаёт новый ресурс в backend с вершинами построителя, предварительно освобождая предыдущий; если построитель пуст, ничего не делает. |
| `void update(const LineBuilder & builder)` | Повторно загружает геометрию построителя в существующий ресурс или создаёт его через `upload`, если он ещё не существует. При пустом построителе устанавливает количество вершин в 0 и сохраняет ресурс. |
| `bool isUploaded() const` | Сообщает, есть ли у batch ресурс, созданный в бэкенде. |
| `std::size_t getVertexCount() const` | Возвращает количество загруженных вершин. |
| `void draw() const` | Рисует пакет как треугольники через бэкенд; ничего не делает, если нет ресурса или вершин. |

### [`Rendering/Lineas/LineBuilder.h`](../../FunshiEngineGL/src/Rendering/Lineas/LineBuilder.h)

#### `class LineBuilder`

Построитель на CPU геометрии толстых линий (сетка, маркеры источников света и камер, каркасы коллайдеров): каждый отрезок превращается в шесть вершин по 12 float с начальной и конечной точками, стороной, продвижением и цветом RGBA, которые shader разворачивает в квад. Не зависит от OpenGL и glm, поэтому может тестироваться без окна.

| Функция | Описание |
|---|---|
| `static std::size_t stride()` | Возвращает размер вершины в байтах (12 float), используемый как stride VAO. |
| `static std::size_t offsetInicio()` | Возвращает смещение в байтах начальной точки внутри вершины (0). |
| `static std::size_t offsetFin()` | Возвращает смещение в байтах конечной точки внутри вершины (3 float). |
| `static std::size_t offsetLado()` | Возвращает смещение в байтах атрибута стороны внутри вершины (6 float). |
| `static std::size_t offsetAvance()` | Возвращает смещение в байтах атрибута продвижения внутри вершины (7 float). |
| `static std::size_t offsetColor()` | Возвращает смещение в байтах цвета RGBA внутри вершины (8 float). |
| `void limpiar()` | Отбрасывает накопленную геометрию, сохраняя зарезервированную ёмкость. |
| `void agregarSegmento(const float inicio[3],const float fin[3],const float rgba[4])` | Добавляет отрезок с одинаковым цветом RGBA на обоих концах. |
| `void agregarSegmento(const float inicio[3],const float fin[3],const float rgbaInicio[4],const float rgbaFin[4])` | Добавляет отрезок с цветом RGBA на каждом конце, который квад интерполирует вдоль отрезка; игнорирует вызов, если какой-либо указатель null. |
| `void agregarPolilinea(const float * puntos,std::size_t cantidad,bool cerrada,const float rgba[4])` | Добавляет ломаную из `cantidad` смежных точек XYZ с единым цветом, соединяя последнюю точку с первой при `cerrada`; ничего не добавляет, если точек меньше двух или какой-либо указатель null. |
| `void agregarPolilineaVertices(const float * puntosRGBA,std::size_t cantidad,bool cerrada)` | Добавляет ломаную с цветом по вершинам из точек по 7 float (XYZ и RGBA), замыкая её при `cerrada`; ничего не добавляет, если точек меньше двух или указатель null. |
| `void agregarAristas(const float * vertices,std::size_t cantidad,const int * aristas,std::size_t pares,const float rgba[4])` | Добавляет отрезок для каждой пары индексов из `aristas` по списку вершин XYZ с единым цветом; игнорирует отрицательные индексы и индексы вне диапазона. |
| `void agregarAristasColoreadas(const float * verticesRGBA,std::size_t cantidad,const int * aristas,std::size_t pares)` | Добавляет отрезок для каждой пары индексов из `aristas` по вершинам из 7 float (XYZ и RGBA) с цветом каждой вершины на соответствующем конце; игнорирует отрицательные индексы и индексы вне диапазона. |
| `void agregarCaja(const float centro[3],const float semilado[3],const float rgba[4])` | Добавляет 12 рёбер каркаса выровненного по осям параллелепипеда, заданного `centro` и `semilado`, с единым цветом; игнорирует вызов, если какой-либо указатель null. |
| `bool vacio() const` | Указывает, отсутствует ли накопленная геометрия. |
| `std::size_t cantidadVertices() const` | Возвращает количество накопленных вершин (float, делённые на 12). |
| `std::size_t cantidadSegmentos() const` | Возвращает количество накопленных отрезков (вершины, делённые на 6). |
| `const float * vertices() const` | Возвращает указатель на float вершин или `nullptr`, если геометрии нет. |
| `std::size_t bytes() const` | Возвращает размер накопленных вершин в байтах. |
| `void agregarQuad(const float a[3],const float b[3],const float rgbaA[4],const float rgbaB[4])` | Добавляет шесть вершин двух треугольников, покрывающих отрезок `a`–`b`, со стороной и продвижением каждой вершины и цветом соответствующего конца (`rgbaA` при продвижении 0 и `rgbaB` при продвижении 1). |
| `void copiarEndpoint(std::size_t base,const float punto[3])` | Копирует три компоненты точки XYZ в float-значения вершин, начиная с `base`. |

### [`Rendering/Lineas/LineRenderer.h`](../../FunshiEngineGL/src/Rendering/Lineas/LineRenderer.h)

#### `class LineRenderer`

Рендерер линий движка на современном конвейере (VBO/VAO и shader `linea`): загружает матрицы прохода, окно просмотра, ширину в пикселях и горизонт затухания и отрисовывает пакеты со смешиванием. Потребители владеют собственными `LineBuilder` и `LineBatch`; к активному экземпляру можно обратиться через `lineRenderer()`.

| Функция | Описание |
|---|---|
| `LineRenderer()` | Конструктор по умолчанию. |
| `~LineRenderer()` | Деструктор по умолчанию. |
| `bool available() const` | Указывает, загружен ли shader линий и может ли рендерер выполнять отрисовку. |
| `void setGestorShaders(Rendering::GestorShaders * gestorShaders)` | Назначает менеджер shader-ов движка, из которого получается программа линий; без менеджера рендерер не рисует. |
| `void setVista(const float view[16],const float projection[16])` | Сохраняет матрицы вида и проекции прохода и вычисляет позицию камеры по обратной матрице вида; если какая-либо из них нулевая, помечает вид как недопустимый, и отрисовка не выполняется. |
| `void setViewport(int width,int height)` | Сохраняет размер целевого framebuffer в пикселях, используемый для преобразования толщины линии в NDC; неположительные значения сохраняются как 0. |
| `void setHorizonteVisual(float inicio,float fin)` | Устанавливает расстояния начала и конца исчезновения по расстоянию; если значения не конечны или `fin` не положителен, использует 0 и 150, а иначе ограничивает `inicio` диапазоном [0, `fin`]. |
| `void dibujar(const LineBatch & batch,const float model[16],float anchoPx)` | Рисует уже загруженный пакет с толщиной `anchoPx`, используя `model` как матрицу объекта или единичную матрицу, если она равна null, с включённым во время отрисовки смешиванием. Ничего не делает, если пакет пуст или `preparar` не удаётся. |
| `void dibujar(LineBuilder & builder,LineBatch & batch,const float model[16],float anchoPx)` | Инициализирует рендерер, загружает построитель в пакет, повторно используя его ресурс, и рисует его с `model` и `anchoPx`; ничего не делает, если построитель пуст или инициализация не удалась. |
| `void reset()` | Освобождает shader линий, например при перезапуске графического контекста. |
| `bool inicializar()` | Получает shader `linea` из менеджера shader при первом обращении, после инициализации бэкенда. Не выбрасывает исключений: при ошибке регистрирует её в диагностике и возвращает `false`; возвращает `true`, если shader доступен. |
| `bool preparar(const float model[16],float anchoPx)` | Активирует shader и загружает общие uniform (матрицы, вьюпорт, ширина, ближняя плоскость, позиция камеры и горизонт). Возвращает `false`, если shader нет, вид недопустим или у вьюпорта нет размера. |

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `LineRenderer & lineRenderer()` | Возвращает активный `LineRenderer` движка — единственный статический экземпляр, который используют, например, компоненты коллизий для отрисовки своих гизмо из GUI. |

## Rendering/LuzHorneada

Подготовка мешей для запечённого освещения. Генерирует с помощью xatlas второй набор UV-координат без перекрытий для lightmap, вычисляет сигнатуру исходного меша и сохраняет или загружает результат в двоичный файл кеша, проверяемый по этой сигнатуре.

### [`Rendering/LuzHorneada/UvLightmap.h`](../../FunshiEngineGL/src/Rendering/LuzHorneada/UvLightmap.h)

#### `struct Rendering::OpcionesUv2`

Параметры генерации второго набора UV-координат для карт освещения: плотность текселей на мировую единицу (`texelesPorUnidad`, по умолчанию 16) и отступ в текселях между островами (`relleno`, по умолчанию 2).

#### `struct Rendering::ResultadoUv2`

Результат генерации или загрузки UV2 меша: индикатор `ok`, восстановленный меш с `uvs2`, нормализованными в [0, 1], рекомендуемый размер карты освещения (`ancho`, `alto`) и `firma` исходного меша.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::uint64_t firmaMalla(const Mesh & malla)` | Вычисляет 64-битную подпись FNV-1a сетки по вершинам, нормалям, UV, индексам и диапазонам каждой подсетки. Используется для проверки того, что кэшированный файл UV2 соответствует текущей сетке. |
| `ResultadoUv2 generarUv2(const Mesh & malla,const OpcionesUv2 & opciones={})` | Развёртывает сетку с помощью xatlas и возвращает переиндексированную копию с нормализованными `uvs2`, размером атласа и исходной подписью. Возвращает результат с `ok = false`, если сетка пуста, не треугольная, имеет индексы вне диапазона, имеет скиннинг или xatlas завершается ошибкой. |
| `bool guardarUv2(const std::string & ruta,const ResultadoUv2 & r)` | Записывает в `ruta` двоичный файл с заголовком "FUV2", версией, сигнатурой, размером атласа, векторами меша и его подмешами. Возвращает `false`, если `r.ok` ложно или запись не удалась. |
| `bool cargarUv2(const std::string & ruta,std::uint64_t firmaEsperada,ResultadoUv2 & r)` | Читает файл UV2, сохранённый `guardarUv2`, и помещает его в `r`, только если заголовок, версия и подпись совпадают с `firmaEsperada` и данные согласованы; в любом другом случае возвращает `false`, не изменяя `r`. |

### [`Rendering/LuzHorneada/UvLightmap.cpp`](../../FunshiEngineGL/src/Rendering/LuzHorneada/UvLightmap.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void mezclar(std::uint64_t & h,const void * datos,std::size_t bytes)` | Применяет 64-битный хеш FNV-1a к `bytes` байтам `datos`, обновляя аккумулятор `h`. |
| `template<class T> void mezclarVector(std::uint64_t & h,const std::vector<T> & v)` | Подмешивает в хеш `h` размер вектора и, если он не пуст, двоичное содержимое его элементов. |
| `template<class T> void escribirVector(std::ofstream & out,const std::vector<T> & v)` | Записывает в двоичный поток размер вектора как 64-битное целое, а затем сырое содержимое его элементов. |
| `template<class T> bool leerVector(std::ifstream & in,std::vector<T> & v)` | Считывает из двоичного потока 64-битный размер и столько же элементов в `v`. Возвращает `false`, если чтение не удалось или размер превышает 2^28 элементов. |

## Rendering/Mallas

Отрисовка 3D-мешей на backend рендеринга. `MeshRenderer` загружает меши на GPU (`MeshGPU`), применяет материалы, текстуры, источники света, туман и тени и рисует с инстансингом, уровнями детализации и отсечением по кластерам; также включает кеш пользовательских shader-ов по материалам, генерацию уровней детализации и кластеров с помощью meshoptimizer и запечённые в атлас импостеры, заменяющие удалённые меши.

### [`Rendering/Mallas/CacheShadersMaterial.h`](../../FunshiEngineGL/src/Rendering/Mallas/CacheShadersMaterial.h)

#### `class Rendering::CacheShadersMaterial`

Кэш пользовательских GLSL-программ для материалов, индексированный по паре путей вершинного и фрагментного shader. Читает исходники проекта, регистрирует и компилирует их в `GestorShaders`, проверяет изменения на диске не чаще раза в 500 мс для горячей перекомпиляции и запоминает ошибки, чтобы не повторять попытки в каждом кадре; при любой ошибке возвращает `nullptr`, чтобы использовался стандартный shader.

| Функция | Описание |
|---|---|
| `void setGestorShaders(GestorShaders * gestor)` | Назначает менеджер shader-ов; если он меняется, очищает записи кеша. |
| `std::shared_ptr<ShaderProgram> obtener(const std::string & rutaVertex,const std::string & rutaFragment)` | Возвращает программу для пары путей, компилируя её при первом обращении (пустой путь использует соответствующий shader по умолчанию) и перекомпилируя, если файлы изменились на диске. Возвращает `nullptr`, если менеджера нет, оба пути пусты или компиляция не удалась. |
| `std::string ultimoError(const std::string & rutaVertex,const std::string & rutaFragment) const` | Возвращает последнее сообщение об ошибке для пары путей или пустую строку, если компиляция прошла успешно или никогда не выполнялась. |
| `void limpiar()` | Удаляет из менеджера shader программы, зарегистрированные кэшем, и очищает записи. |
| `static std::string claveDe(const std::string & rutaVertex,const std::string & rutaFragment)` | Возвращает ключ кэша, образованный двумя путями, разделёнными переводом строки. |
| `bool archivoCambio(const std::string & ruta,bool & existia,std::filesystem::file_time_type & mtime) const` | Проверяет, появился ли, исчез ли или изменил ли дату изменения файл `ruta` по сравнению с `existia` и `mtime`, обновляя их. Возвращает `true`, если было изменение; `false` при пустом пути. |
| `void compilar(const std::string & rutaVertex,const std::string & rutaFragment,Entrada & entrada)` | Читает указанные исходники (или исходники по умолчанию, если путь пуст), заменяет программу в менеджере и получает её скомпилированной. Если менеджера нет, чтение не удаётся или компиляция выбрасывает исключение, помечает запись как неудачную с сообщением и сообщает об этом в диагностике и `std::cerr`. |

#### `struct Rendering::CacheShadersMaterial::Entrada`

Запись кэша: имя зарегистрированной программы, дата изменения и наличие каждого файла, признак ошибки, сообщение об ошибке и скомпилированная программа.

### [`Rendering/Mallas/CacheShadersMaterial.cpp`](../../FunshiEngineGL/src/Rendering/Mallas/CacheShadersMaterial.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::uint64_t hashFnv1a(const std::string & texto)` | Возвращает 64-битный хеш FNV-1a текста. |
| `bool leerArchivoTexto(const std::string & ruta,std::string & salida)` | Считывает файл из `ruta` в двоичном режиме в `salida`. Возвращает `false`, если его не удаётся открыть или он пуст. |

### [`Rendering/Mallas/Clusteres.h`](../../FunshiEngineGL/src/Rendering/Mallas/Clusteres.h)

#### `struct Rendering::Cluster`

Фрагмент большого меша, содержащий до 124 треугольников с последовательными индексами в EBO, с ограничивающей сферой и конусом нормалей (ось и порог) в пространстве модели для отсечения по frustum или по направлению от камеры; порог 1 означает, что конус не допускает отсечения.

#### `struct Rendering::ClusteresMalla`

Кластеры меша, сгруппированные по областям, в порядке `Mesh::subMallas`, вместе с индексами, переупорядоченными по кластерам, которые заменяют индексы меша в EBO.

| Функция | Описание |
|---|---|
| `bool vacio() const` | Возвращает `true`, если ни у одного региона нет кластеров. |

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `ClusteresMalla armarClusteres(const Mesh & malla,std::size_t minimoTriangulos=kTriangulosMinimosClusteres)` | Разбивает каждую область меша на кластеры с помощью meshoptimizer (64 вершины и 124 треугольника или 32 и 32 в средних областях при уменьшении `minimoTriangulos`) и вычисляет их границы. Возвращает пустой результат, если у меша есть кости, треугольников меньше минимума или индексы выходят за диапазон; слишком маленькая или неполная область остаётся без кластеров. |
| `std::vector<RangoIndices> juntarRangos(const std::vector<Cluster> & clusteres,const std::vector<bool> & visibles)` | Группирует в диапазоны индексов кластеры, помеченные как видимые, объединяя те, что оказываются смежными в EBO. |
| `std::vector<RangoIndices> juntarRangosAcotados(const std::vector<Cluster> & clusteres,const std::vector<bool> & visibles,std::size_t maxRangos=kMaxRangosClusteres)` | То же, что `juntarRangos`, но пока диапазонов больше `maxRangos`, объединяет два соседних с наименьшим промежутком, включая промежуточные индексы. |
| `bool clusterVisibleEnFrustumConMargen(const float planos[6][4],const float centro[3],float radio,const float camara[3],float margenFrustum,float radioCercano,bool * enZonaCercanaOut=nullptr)` | Возвращает `true`, если сфера кластера находится ближе `radioCercano` к камере или не лежит вне ни одной плоскости frustum, расширяя радиус на запас, пропорциональный размеру и расстоянию. Указывает в `enZonaCercanaOut`, попал ли кластер в ближнюю зону. |
| `bool clusterDeEspaldas(const float centro[3],float radio,const float eje[3],float corte,const float camara[3])` | Возвращает `true`, если при перспективной проекции кластер обращён от камеры согласно его конусу нормалей; никогда не отбрасывает, если порог больше или равен 1. |
| `bool clusterDeEspaldasOrto(const float eje[3],float corte,const float direccionVista[3])` | Возвращает `true`, если при ортографической проекции конус нормалей кластера направлен по направлению взгляда; никогда не отбрасывает, если порог больше или равен 1. |

### [`Rendering/Mallas/DibujoModelo.h`](../../FunshiEngineGL/src/Rendering/Mallas/DibujoModelo.h)

#### `struct DibujoModelo`

Результат определения отрисовки объекта с `Model`: отрисовываемый меш (заимствованный, его удерживает `AssetManager` или компонент), мировая матрица, полученная из глобального `Transform`, и признак действительности результата.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `DibujoModelo resolverDibujoModelo(GameObject * objeto,AssetManager & assets)` | Получает меш компонента `Model` объекта или, если он не загружен, запрашивает его у `AssetManager` по пути и вычисляет мировую матрицу по глобальному `Transform`. Возвращает `valido = false`, если отсутствует модель, transform или меш; ошибки загрузки регистрируются в диагностике и в `std::cerr`. |

### [`Rendering/Mallas/Impostor.h`](../../FunshiEngineGL/src/Rendering/Mallas/Impostor.h)

#### `struct Rendering::AtlasImpostor`

Размещение ортографических ракурсов импостера в текстуре-атласе: количество ракурсов, столбцы, строки, размер ячейки, общие размеры и половина текселя UV-отступа для предотвращения просачивания между ячейками.

#### `struct Rendering::EncuadreImpostor`

Ортографическое кадрирование меша в его локальном пространстве: признак действительности, центр, горизонтальная полуширина (радиус в XZ), полувысота и глубина камеры запекания.

#### `struct Rendering::CamaraHorneadoImpostor`

Ортографическая камера запекания азимутального ракурса вокруг оси Y: матрицы вида и проекции, направление к камере и угол в радианах.

#### `struct Rendering::ClaveImpostor`

Ключ кэша запечённого импостера: идентификатор меша, количества вершин и индексов, сигнатура материалов, разрешение и количество ракурсов.

| Функция | Описание |
|---|---|
| `bool operator ==(const ClaveImpostor & o) const` | Возвращает `true`, если все поля обоих ключей совпадают. |

#### `struct Rendering::HashClaveImpostor`

Функтор хеширования `ClaveImpostor` для неупорядоченных контейнеров.

| Функция | Описание |
|---|---|
| `std::size_t operator ()(const ClaveImpostor & k) const` | Объединяет все поля ключа с помощью FNV-1a и возвращает хеш. |

#### `struct Rendering::MatrizBillboardImpostor`

Упакованная матрица инстанса билборда-импостера, совместимая с атрибутами инстанса 7–10: правый и верхний столбцы, масштабированные до мирового размера (с индексом ракурса в первом), единичный вектор вперёд и мировой центр. Дополнительно включает индекс ракурса, центр и радиус в мире.

#### `enum Rendering::ModoImpostorRegla`

Режим импостера, оцениваемый `debeUsarImpostor`: `Automatico`, `Siempre` или `Nunca`.

#### `struct Rendering::ContextoDecisionImpostor`

Данные, по которым решается, отрисовывать ли объект как импостер: глобальный переключатель, порог доли экрана, режим объекта, наличие костей, прозрачность, нахождение вне мирового слоя, выделенность, количество треугольников и занимаемая доля экрана.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `AtlasImpostor calcularAtlasImpostor(int resolucionCelda,int vistas)` | Нормализует разрешение ячейки (степень двойки от 64 до 512) и количество ракурсов (1, 4, 8 или 16) и возвращает атлас с его сеткой (1x1, 2x2, 4x2 или 4x4), размерами и UV-отступом. |
| `void rectanguloCeldaImpostor(const AtlasImpostor & atlas,int indiceVista,int & x,int & y,int & ancho,int & alto)` | Записывает в `x`, `y`, `ancho` и `alto` прямоугольник в пикселях ячейки представления `indiceVista`, взятого по модулю количества представлений. |
| `EncuadreImpostor calcularEncuadreImpostor(const glm::vec3 & minLocal,const glm::vec3 & maxLocal)` | Вычисляет кадрирование по локальному ограничивающему параллелепипеду с запасом 4 %. Возвращает недействительное кадрирование, если границы не конечны, инвертированы или параллелепипед вырожден. |
| `EncuadreImpostor calcularEncuadreImpostor(const Mesh & malla)` | Вычисляет кадрирование по локальному ограничивающему параллелепипеду меша; возвращает недействительное кадрирование, если меш пуст или не имеет границ. |
| `CamaraHorneadoImpostor calcularCamaraHorneado(const EncuadreImpostor & encuadre,int indiceVista,int totalVistas)` | Строит ортографическую камеру ракурса `indiceVista` из `totalVistas`, расположенную вокруг центра под соответствующим азимутальным углом и смотрящую на него, с проекцией, охватывающей кадрирование. |
| `int elegirVistaImpostor(const glm::vec3 & direccionHaciaCamaraMundo,const glm::vec3 & ejeXMundo,const glm::vec3 & ejeZMundo,int totalVistas)` | Проецирует направление на камеру на оси X и Z объекта и возвращает индекс ближайшего азимутального вида; возвращает 0, если вид один или направление вырождено. |
| `MatrizBillboardImpostor calcularBillboardImpostor(const EncuadreImpostor & encuadre,const float modeloMundo[16],const glm::vec3 & camaraMundo,int totalVistas)` | Строит матрицу цилиндрического билборда вокруг оси Y объекта, ориентированного на камеру и масштабированного по мировой матрице, и выбирает соответствующий ракурс атласа. Использует резервные оси, если камера смотрит строго сверху или снизу. |
| `bool debeUsarImpostor(const ContextoDecisionImpostor & ctx)` | Возвращает `false`, если объект находится вне мира, имеет кости, прозрачен, не имеет треугольников или его режим — `Nunca`, и `true`, если режим — `Siempre`. В автоматическом режиме требует включённого глобального переключателя, чтобы объект не был выделен, не менее 64 треугольников и конечной доли экрана, не превышающей порог. |
| `Mesh construirQuadImpostor()` | Возвращает сетку единичного quad в [-1, 1] x [-1, 1] на Z = 0 с UV от 0 до 1 и нормалью +Z. |

### [`Rendering/Mallas/Impostor.cpp`](../../FunshiEngineGL/src/Rendering/Mallas/Impostor.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `int normalizarResolucion(int r)` | Ограничивает разрешение диапазоном [64, 512] и округляет его вниз до ближайшей степени двойки. |
| `int normalizarVistas(int v)` | Округляет количество представлений вниз до 16, 8, 4 или 1. |
| `void mezclarHash(std::size_t & h,std::uint64_t v)` | Подмешивает `v` в хеш `h` одним шагом FNV-1a (XOR и умножение на простое число FNV). |
| `glm::vec3 normalizarSeguroVec(const glm::vec3 & v,const glm::vec3 & respaldo)` | Возвращает нормализованный `v` или `respaldo`, если его длина не конечна или почти нулевая. |

### [`Rendering/Mallas/ImpostorRenderer.h`](../../FunshiEngineGL/src/Rendering/Mallas/ImpostorRenderer.h)

#### `class Rendering::ImpostorRenderer`

GPU-сервис 3D-импостеров: запекает каждый меш с его материалом в два атласа `RenderTarget` (альбедо с прозрачным фоном и карта нормалей) средствами самого бэкенда, хранит в кэше до 64 атласов по `ClaveImpostor`, вытесняя наименее используемый, и отрисовывает инстансы как билборды из двух треугольников, с инстансингом при наличии двух и более копий, с освещением, тенями, туманом и затуханием к горизонту из `MeshRenderer`.

| Функция | Описание |
|---|---|
| `explicit ImpostorRenderer(Backend::IRenderBackend & backend)` | Создаёт сервис поверх указанного бэкенда без shader, квада и кэша. |
| `~ImpostorRenderer()` | Деструктор по умолчанию: освобождает кеш атласов, квад на GPU и shader-ы. |
| `void setGestorShaders(GestorShaders * gestorShaders)` | Назначает менеджер shader-ов; если он меняется, отбрасывает полученные shader-ы и индикатор сбоя, чтобы получить их заново. |
| `bool disponible() const` | Возвращает `true`, если бэкенд доступен, есть менеджер шейдеров и шейдеры импостеров не дали сбоя. |
| `ResultadoDibujo dibujarLote(const std::vector<InstanciaPendiente> & instancias,const ContextoPasada & ctx,MeshRenderer & meshRenderer,std::vector<std::size_t> * fallidos=nullptr)` | Группирует экземпляры по ключу, запекает недостающие атласы, затем восстанавливая цель и viewport, и рисует каждую группу с её атласом, освещением и растворением, инстансингом или по одному. Изменяет состояние глубины, смешивания, граней и текстур GL. Добавляет в `fallidos` индексы, которые не удалось отрисовать. |
| `void limpiarEscena()` | Очищает кэш запечённых атласов. |
| `void destruir()` | Освобождает кэш, quad на GPU и шейдеры и сбрасывает индикатор сбоя. |
| `std::size_t cantidadEnCache() const` | Возвращает количество запечённых атласов в кэше. |
| `bool asegurarRecursos()` | Получает shader запекания альбедо, нормалей и отрисовки и загружает в GPU квад импостера, если их нет. Если при получении shader выбрасывается исключение, регистрирует его и помечает shader как неисправные. Возвращает `true`, если shader и квад готовы. |
| `EntradaCache * hornear(const ClaveImpostor & clave,const InstanciaPendiente & representante,MeshRenderer & meshRenderer,bool wireframeActivo)` | Создаёт два render target атласа и рисует меш представителя в каждой ячейке его ортографической камерой, сначала альбедо, затем нормали, временно отключая каркасный режим; вытесняет самую старую запись, если кэш заполнен, и сохраняет новую. Возвращает `nullptr`, если у меша нет нормалей, кадрирование или target недопустимы либо отрисовка не удалась. |
| `void desalojarMasAntiguo()` | Удаляет из кэша запись с самым давним последним использованием. |

#### `struct Rendering::ImpostorRenderer::InstanciaPendiente`

Объект, отрисовываемый как импостер в пакете: `GameObject`, его меш, сигнатура материалов, матрица модели и дальнее расстояние его ограничивающего объёма (-1, если неизвестно).

#### `struct Rendering::ImpostorRenderer::ContextoPasada`

Данные прохода для отрисовки импостеров: матрицы вида и проекции, позиция камеры, render target и окно просмотра, восстанавливаемые после запекания, признак разрешения инстансинга, признак активного каркасного режима, а также разрешение и количество ракурсов атласа.

#### `struct Rendering::ImpostorRenderer::ResultadoDibujo`

Счётчики пакета импостеров: сколько инстансов было отрисовано и сколько атласов запечено.

#### `struct Rendering::ImpostorRenderer::EntradaCache`

Кэшированный запечённый атлас: кадрирование, размещение атласа, render target альбедо и нормалей, свойства освещения материала (фоновый, зеркальный цвет и блеск) и номер кадра последнего использования.

### [`Rendering/Mallas/ImpostorRenderer.cpp`](../../FunshiEngineGL/src/Rendering/Mallas/ImpostorRenderer.cpp)

#### `struct Rendering::(анонимное)::PausaPasadaEscena`

RAII-страж, который, если статистика кадра учитывает проход сцены, закрывает его при создании и снова открывает при уничтожении, чтобы закадровое запекание импостеров не учитывалось как отрисовка сцены.

| Функция | Описание |
|---|---|
| `PausaPasadaEscena()` | Закрывает проход сцены в глобальной статистике, если он был открыт, и запоминает, что его нужно снова открыть. |
| `~PausaPasadaEscena()` | Повторно открывает проход сцены в глобальной статистике, если он был закрыт при создании объекта. |

#### `struct Rendering::ImpostorRenderer::dibujarLote::Grupo`

Локальная группа `dibujarLote`: `ClaveImpostor` и индексы инстансов, которые её используют совместно, в стабильном порядке.

### [`Rendering/Mallas/MeshGPU.h`](../../FunshiEngineGL/src/Rendering/Mallas/MeshGPU.h)

#### `class MeshGPU`

Представление меша в GPU, независимое от графического API: владеет по RAII непрозрачным handle `IRenderBackend` с buffer позиций, нормалей, UV, касательных, бикасательных и костей, количеством загруженных индексов и количеством индексов, принадлежащих исходному мешу (остальные относятся к уровням детализации). `MeshRenderer` кэширует его по мешу.

| Функция | Описание |
|---|---|
| `void destroy()` | Уничтожает в бэкенде ресурс сетки, если он существует, и обнуляет счётчики индексов. |
| `explicit MeshGPU(Rendering::Backend::IRenderBackend & backend)` | Создаёт объект, связанный с указанным бэкендом, без ресурсов в GPU. |
| `~MeshGPU()` | Уничтожает ресурс меша в backend. |
| `MeshGPU(const MeshGPU &) = delete` | Копирующий конструктор удалён: `MeshGPU` не копируется. |
| `MeshGPU & operator =(const MeshGPU &) = delete` | Удалённый оператор копирующего присваивания: `MeshGPU` нельзя копировать. |
| `MeshGPU(MeshGPU && other)` | Перемещающий конструктор: забирает бэкенд, handle и счётчики у `other` и оставляет его без ресурса. |
| `MeshGPU & operator =(MeshGPU && other)` | Перемещающее присваивание: уничтожает собственный ресурс, забирает ресурс `other` и оставляет его без ресурса. |
| `void upload(const float * vertices,std::size_t vertexCount,const float * normals,std::size_t normalCount,const float * uvs,std::size_t uvCount,const float * tangents,std::size_t tangentCount,const float * bitangents,std::size_t bitangentCount,const unsigned int * indices,std::size_t indexCount,const float * boneIds=nullptr,std::size_t boneIdCount=0,const float * boneWeights=nullptr,std::size_t boneWeightCount=0)` | Уничтожает предыдущий ресурс и создаёт в backend буферы с данными вершин, нормалей, UV, касательных, бикасательных, индексов, а также идентификаторов и весов костей. Ничего не делает, если нет индексов или вершин. Все индексы считаются базовыми до вызова `fijarIndicesBase`. |
| `bool isUploaded() const` | Возвращает `true`, если в бэкенде создан ресурс меша. |
| `void fijarIndicesBase(std::size_t cantidad)` | Указывает, сколько из загруженных индексов принадлежит исходной сетке, с ограничением общим числом; остальные относятся к уровням детализации. |
| `unsigned int getIndexCount() const` | Возвращает общее количество загруженных индексов. |
| `void draw() const` | Рисует индексы исходной сетки; ничего не делает, если нет ресурса или индексов. |
| `void draw(unsigned int firstIndex,unsigned int indexCount) const` | Рисует указанный диапазон индексов; игнорирует его, если он пуст или выходит за пределы загруженных индексов. |
| `void drawRangos(const unsigned int * inicios,const unsigned int * cantidades,unsigned int rangos) const` | Рисует несколько диапазонов индексов одним вызовом бэкенда; если какой-либо из них выходит за пределы загруженных индексов, ничего не рисует. |
| `void drawInstanciado(const float * modelos,unsigned int cantidad) const` | Рисует исходную сетку по одному разу для каждой мировой матрицы из `modelos` (по 16 `float` каждая) одним инстансированным вызовом. |
| `void drawInstanciado(const float * modelos,unsigned int cantidad,unsigned int firstIndex,unsigned int indexCount) const` | Инстансированно рисует указанный диапазон индексов для каждой матрицы из `modelos`; игнорирует его, если диапазон пуст или выходит за пределы загруженных индексов. |

### [`Rendering/Mallas/MeshRenderer.h`](../../FunshiEngineGL/src/Rendering/Mallas/MeshRenderer.h)

#### `class MeshRenderer`

Рендерер мешей поверх графического бэкенда с shader: кэширует по идентичности меша `MeshGPU` (с уровнями детализации и кластерами в соответствии с настройками производительности) и по изображению текстуры в GPU, определяет материал каждой области, загружает источники света, туман, горизонт и карты теней и отрисовывает обычные меши, инстансированные меши, меши предпросмотра материалов, меши глубины для теней, силуэты и запекание импостеров. Использует кэш пользовательских shader материалов.

| Функция | Описание |
|---|---|
| `MeshRenderer()` | Конструктор по умолчанию: без бэкенда, менеджера shader, текстур и механизма разрешения, с фоновой составляющей 0.15, горизонтом от 40 до 150 и выключенным туманом. |
| `~MeshRenderer()` | Деструктор по умолчанию: освобождает меши и текстуры на GPU, программы и кеши. |
| `bool available() const` | Возвращает `true`, если стандартная программа мешей доступна. |
| `void setBackend(Rendering::Backend::IRenderBackend & backend)` | Назначает backend, с помощью которого создаются и уничтожаются ресурсы на GPU; без backend отрисовка не выполняется. |
| `void setGestorShaders(Rendering::GestorShaders * gestorShaders)` | Назначает менеджер shader-ов движка и передаёт его в кеш shader-ов материалов. |
| `void avanzarTiempo(float deltaTime)` | Добавляет `deltaTime` к накопленным часам, загружаемым как `uTime`, если значение положительно и конечно. |
| `float tiempoAcumulado() const` | Возвращает накопленное время рендерера в секундах. |
| `void setTextureManager(TextureManager * textureManager)` | Назначает менеджер общих изображений; без него материалы рисуются без текстур. Обновляет поколение текстур кэша по материалам. |
| `void setResolvedorMateriales(IResolutorMateriales * resolvedor)` | Назначает резолвер, определяющий материал каждого региона; без него регионы рисуются без материала. |
| `void setLuces(const LightData * luces,int lucesCount,const float * globalAmbient)` | Сохраняет источники света прохода и глобальный окружающий свет (0.15, если `nullptr`), прибавляет к общему окружающему свету окружающую составляющую каждого источника и, если программа существует, загружает источники света. |
| `void setHorizonteVisual(float inicio,float fin)` | Назначает расстояния начала и конца растворения у горизонта, за которым пиксели отбрасываются. |
| `float horizonteInicio() const` | Возвращает начальное расстояние затухания горизонта. |
| `float horizonteFin() const` | Возвращает конечное расстояние затухания горизонта. |
| `void setNiebla(bool activa,const float color[3],float inicio,float fin)` | Настраивает туман: включение, цвет (если не `nullptr`) и расстояния начала и конца. |
| `void fijarVistaClusteres(const Rendering::VistaClusteres * vista)` | Назначает представление камеры основного прохода для отсечения больших сеток по кластерам или `nullptr` вне его; представление должно оставаться живым, пока оно назначено. |
| `bool intentarRenderMesh(GameObject * contexto,const Mesh * mesh,const float modelo[16],const float view[16],const float projection[16],float deltaTime,float distanciaLejana=-1.0f,int nivelDetalle=0,const IMaterial * const * materiales=nullptr)` | Рисует меш объекта с заданной мировой матрицей и материалом каждой области, разрешённым с объектом в качестве контекста, используя указанный уровень детализации. `deltaTime` не используется. Возвращает `false`, если `contexto` нулевой или меш нельзя отрисовать. С `materiales` использует материал каждой области, уже разрешённый через `resolverMateriales`. |
| `void resolverMateriales(GameObject * contexto,const Mesh * mesh,std::vector<const IMaterial * > & salida) const` | Добавляет в `salida` материал каждой области, разрешённый с объектом как контекстом: по одному на подсетку или один, если у сетки нет областей. Проход объектов вызывает её один раз на объект и передаёт список в `materialPrincipal`, `esTransparente`, `firmaMateriales` и в отрисовку; указатели действительны в пределах прохода. |
| `const IMaterial * materialPrincipal(GameObject * contexto,const Mesh * mesh,const IMaterial * const * materiales=nullptr) const` | Возвращает материал первой области меша или материал всего меша, если областей нет. С `materiales` использует материал каждой области, уже разрешённый через `resolverMateriales`. |
| `bool esTransparente(GameObject * contexto,const Mesh * mesh,const IMaterial * const * materiales=nullptr) const` | Возвращает `true`, если какой-либо непустой регион сетки рисуется с прозрачностью — в режиме `Transparente` или при диффузной альфе меньше 1 без режима отсечения. С `materiales` использует материал каждой области, уже разрешённый через `resolverMateriales`. |
| `bool puedeInstanciar(const Mesh * mesh) const` | Возвращает `true`, если бэкенд поддерживает инстансирование, а меш существует, не имеет костей и не является динамическим. |
| `bool renderMeshInstanciada(GameObject * contexto,const Mesh * mesh,const float * modelos,unsigned int cantidad,const float view[16],const float projection[16],float distanciaLejana,int nivelDetalle=0,const IMaterial * const * materiales=nullptr)` | Рисует меш по одному разу для каждой из `cantidad` матриц `modelos`, с одним вызовом на регион, используя материалы объекта `contexto`. Возвращает `false`, если инстансинг невозможен или матриц нет. С `materiales` использует материал каждой области, уже разрешённый через `resolverMateriales`. |
| `std::size_t firmaMateriales(GameObject * contexto,const Mesh * mesh,const IMaterial * const * materiales=nullptr) const` | Возвращает хэш значений, с которыми рисуется каждый непустой регион (материал, цвет объекта или значения по умолчанию), и приоритета рендеринга модели; объекты с одинаковой подписью могут рисоваться вместе. С `materiales` использует материал каждой области, уже разрешённый через `resolverMateriales`. |
| `std::size_t firmaMaterialRegion(GameObject * contexto,const std::string & nombreRegion) const` | Возвращает хэш значений отрисовки одного региона и приоритета рендеринга модели. |
| `std::size_t firmaMaterialResuelto(GameObject * contexto,const IMaterial * material) const` | Возвращает ту же подпись, что и `firmaMaterialRegion`, для области с уже разрешённым материалом. |
| `bool renderMeshConMaterial(const Mesh * mesh,const IMaterial * material,const float modelo[16],const float view[16],const float projection[16])` | Рисует весь меш одним заданным материалом, без объекта контекста и регионов; используется в предпросмотре материалов. |
| `bool intentarRenderSombra(const Mesh * mesh,const float modelo[16],const ParametrosProfundidad & pase,int nivelDetalle=0)` | Рисует меш в проходе глубины программой направленных теней или теней cubemap, с костями, если они есть, и с указанным уровнем детализации, если костей нет, объединяя смежные диапазоны. Отключает смешивание. Возвращает `false`, если программы нет, матрица не конечна или меш непригоден для отрисовки. |
| `bool intentarRenderSombraInstanciada(const Mesh * mesh,const float * modelos,unsigned int cantidad,const ParametrosProfundidad & pase,int nivelDetalle=0)` | Инстансно рисует несколько копий меша без костей в проходе глубины, передавая матрицу источника света и используя указанный уровень детализации. Возвращает `false`, если инстансирование невозможно, программы нет или меш непригоден для отрисовки. |
| `bool intentarRenderSilueta(const Mesh * mesh,const float modelo[16],const glm::mat4 & vistaProyeccion,ShaderProgram & programa,const glm::mat4 * huesos,int cantidadHuesos)` | Рисует весь меш заданной программой силуэта, загружая матрицу вида-проекции на модель и кости, если это требуется. Возвращает `false`, если меш непригоден для отрисовки или матрица не конечна. |
| `bool intentarRenderHornearImpostor(GameObject * contexto,const Mesh * mesh,const float view[16],const float projection[16],ShaderProgram & programa,bool incluirEmision,bool incluirNormalMap)` | Рисует меш программой запекания импостора с заданными матрицами, настраивая для каждой области UV-преобразование, диффузную текстуру и, в зависимости от флагов, цвет, излучение и карту нормалей, а также отсечение граней. Возвращает `false`, если у меша нет нормалей или он непригоден для отрисовки. |
| `void propiedadesIluminacionImpostor(GameObject * contexto,const Mesh * mesh,float ambientOut[3],float specularOut[3],float & shininessOut) const` | Записывает фоновую составляющую (удвоенную и ограниченную [0, 1]), зеркальную составляющую и блеск (ограниченный [0, 128]) основного материала для освещения импостора; при наличии только `Color` использует фоновую 0.4 без зеркальной, а при отсутствии всего — значения `Material` по умолчанию. |
| `bool lucesPorDibujo() const` | Возвращает `true`, если в сцене больше источников света, чем `LightSystem::kMaxLights`, так что каждая отрисовка загружает собственную выборку. |
| `void aplicarLucesPara(ShaderProgram & programa,const float centro[3],float radio,LucesSubidas & subidas) const` | При выборе на вызов отрисовки выбирает источники света, сильнее всего достигающие заданной сферы, и загружает их в программу, только если они отличаются от зарегистрированных в `subidas`. Без выбора на вызов отрисовки ничего не делает. |
| `void setSombras(const Rendering::ProyectorSombra * proyectores,int cantidad)` | Сохраняет проекторы теней прохода, пропуская те, у которых нет допустимой текстуры, и загружает их в программу, если она существует. |
| `void aplicarEntorno(ShaderProgram & programa)` | Активирует программу, загружает в неё источники света, sampler и uniform теней и туман и привязывает текстуры карт теней; оставляет её активной. |
| `void clearCache()` | Освобождает все сетки и текстуры на GPU, уровни детализации, кластеры, локальные ограничивающие боксы и записи о сбоях и очищает кэш шейдеров материалов. Также забывает текстуры по материалам и обновляет поколение текстур. |
| `void limpiarMallas()` | Освобождает меши на GPU с их уровнями детализации, кластерами и локальными боксами, сохраняя текстуры на GPU. Также забывает текстуры по материалам. |
| `void descartarMallaGpu(std::uint64_t idInstancia)` | Освобождает сетку на GPU и связанные данные сетки с идентификатором `idInstancia`. |
| `void purgarTexturasExpiradas()` | Удаляет GPU-текстуры, изображение которых было освобождено, забывает сбойные пути и синхронизирует версию менеджера текстур. Обновляет поколение текстур, поэтому текстуры по материалам разрешаются заново. |
| `bool inicializar()` | Получает у менеджера программу `malla` и, при необходимости, программы глубины и настраивает сэмплеры, источники света и тени. Если основная программа не получена, регистрирует ошибку и больше не повторяет попытку. Возвращает `true`, если программа доступна. |
| `bool renderMesh(GameObject * contexto,const Mesh * mesh,const float modelo[16],const float view[16],const float projection[16],const ProveedorMaterial & proveedor,float distanciaLejana=-1.0f,const float * modelosInstancias=nullptr,unsigned int cantidadInstancias=0,int nivelDetalle=0,const IMaterial * const * materialesRegion=nullptr)` | Рисует меш регион за регионом с материалом поставщика: выбирает стандартную или пользовательскую программу, загружает матрицы, камеру, время, кости и источники света и настраивает смешивание, глубину, грани и смещение полигонов; в зависимости от случая использует уровень детализации, инстансинг или отсечение по кластерам. По завершении восстанавливает состояние GL. Возвращает `false`, если у меша нет нормалей или его не удаётся загрузить. С `materialesRegion` берёт материал каждой области из этого списка вместо поставщика. |
| `const IMaterial * materialDeRegion(GameObject * contexto,const std::string & nombreRegion) const` | Возвращает материал области, разрешённый резолвером с объектом в качестве контекста, или `nullptr`, если резолвера нет. |
| `void configurarSamplers(ShaderProgram * programa=nullptr)` | Активирует указанную программу (или стандартную) и назначает текстурные блоки сэмплерам диффузной, зеркальной, эмиссионной карт, карты нормалей и карт теней. |
| `void aplicarLuces()` | Активирует стандартную программу, загружает в неё источники света и помечает, что выбор на вызов отрисовки нужно загрузить заново. |
| `void subirLuces(ShaderProgram & programa) const` | Загружает общий окружающий свет и, если все источники света помещаются, загружает их на их позиции; при выборе по отрисовке устанавливает количество источников света в 0. |
| `void subirSlotsLuces(ShaderProgram & programa,const int * indices,int cantidad) const` | Загружает в программу источники света с заданными индексами (тип, позиция, направление, диффузная и зеркальная составляющие, затухание и косинус конуса, без окружающей составляющей) на первые позиции и назначает каждой карте теней позицию её источника света или -1. Использует таблицы location по слотам программы, не собирая имена при каждой загрузке. |
| `bool esferaDibujo(const Mesh * mesh,const float * modelos,unsigned int cantidad,float centro[3],float & radio)` | Вычисляет мировую сферу, охватывающую все копии сетки согласно их матрицам, используя кэшированный локальный бокс, увеличенный на 25 %, если у сетки есть кости. Возвращает `false`, если не хватает данных или у сетки нет границ. |
| `void aplicarMaterial(GameObject * objeto,const IMaterial * material,ShaderProgram * programa=nullptr)` | Загружает uniform материала: цвета, блеск, UV-преобразование, использование альфы текстуры и порог отсечения. Без материала использует `Color` объекта с тусклой фоновой составляющей и без зеркальной или значения по умолчанию `Material`. |
| `void aplicarSombras()` | Загружает в стандартную программу uniform карт теней и помечает, что выбор источников света нужно загрузить заново. |
| `void enlazarTexturasSombra()` | Привязывает текстуры карт теней к зарезервированным для них блокам, если есть программа и бэкенд. |
| `const MeshGPU * obtenerGpu(const Mesh * mesh)` | Возвращает кэшированный `MeshGPU` меша или создаёт его: строит кластеры и уровни детализации согласно конфигурации (кроме динамических мешей), преобразует идентификаторы костей и загружает все буферы. Загружает его повторно, если изменилась ревизия, были включены уровни или изменился порог кластеров. Возвращает `nullptr` без меша или без бэкенда. |
| `const std::vector<Rendering::Cluster> * clusteresDeRegion(const Mesh * mesh,std::size_t region) const` | Возвращает кластеры региона, если назначено представление кластеров, отсечение включено в конфигурации и сетка их содержит; иначе `nullptr`. |
| `void dibujarRecortado(const MeshGPU & gpu,const std::vector<Rendering::Cluster> & clusteres,const GameObject * contexto,const float modelo[16],const IMaterial * material,unsigned int inicio,unsigned int cantidad)` | Определяет, какие кластеры региона видимы по frustum с запасом, конусу нормалей (при равномерном масштабе и с отбрасыванием задних граней) и окклюзии Hi-Z вне ближней зоны, регистрирует статистику и рисует только их диапазоны. Рисует регион целиком, если видимы все кластеры или диапазоны покрывают 95 %. |
| `void aplicarTexturas(const IMaterial * material,const Mesh * mesh,ShaderProgram * programa=nullptr)` | Загружает флаг использования каждого из четырёх текстурных слотов один раз за отрисовку, с его итоговым значением: если есть менеджер и материал и у меша есть UV, привязывает диффузную, зеркальную и излучаемую текстуры, а также карту нормалей, если у меша есть касательные, включая каждое использование в зависимости от результата; иначе оставляет их выключенными. Если у материала есть ревизия, сохраняет для материала GPU-текстуру каждого слота, разрешённую в первый раз, и использует её повторно, пока не изменятся ревизия и поколение текстур; перед этим очищает кэш, если изменилась версия менеджера. |
| `bool enlazarSlotTextura(const std::string & path,int unit,const char * samplerUniform,ShaderProgram * programa=nullptr)` | Получает изображение `path` из менеджера, загружает его на GPU, если его нет в кэше, привязывает к `unit` и назначает сэмплер. Если загрузка выбрасывает исключение, регистрирует путь как неудачный, чтобы не повторять попытку. Возвращает `true`, если текстура осталась привязанной. Текстура берётся из `texturaGpu`. |
| `TextureGL * texturaGpu(const std::string & path)` | Возвращает GPU-текстуру изображения по `path`, загружая её в первый раз и сначала очищая кэш, если изменилась версия менеджера; если загрузка бросает исключение, помечает путь как неудачный, чтобы не повторять попытку. Возвращает `nullptr`, если путь пуст, нет менеджера или бэкенда либо загрузка не удалась. |

#### `struct MeshRenderer::TexturasMaterial`

GPU-текстуры четырёх слотов материала (диффузная, зеркальная, эмиссия и нормали), разрешённые при первой отрисовке, вместе с ревизией материала и поколением текстур, для которых они действительны. Ключ карты — адрес материала, он только сравнивается: у нового материала по тому же адресу другая ревизия.

#### `struct MeshRenderer::ParametrosProfundidad`

Параметры прохода глубины карты теней: матрица источника света или грани cubemap, признак cubemap, позиция и дальность источника света и необязательные матрицы костей.

#### `struct MeshRenderer::LucesSubidas`

Запись о том, какие источники света были загружены в программу, когда в сцене больше источников, чем максимум на вызов отрисовки: индексы и количество, где -1 означает, что ни один не был загружен.

#### `struct MeshRenderer::TexturaCache`

Кэшированная текстура в GPU вместе со слабой ссылкой на исходное изображение, позволяющей определить, когда оно устарело.

#### `struct MeshRenderer::CajaLocal`

Кэшированный локальный ограничивающий параллелепипед меша с количеством вершин и ревизией геометрии, с которыми он был вычислен; используется для выбора источников света на вызов отрисовки.

### [`Rendering/Mallas/MeshRendererDibujo.cpp`](../../FunshiEngineGL/src/Rendering/Mallas/MeshRendererDibujo.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `float alfaDifuso(GameObject * objeto,const IMaterial * material)` | Возвращает диффузную альфу, с которой отрисовывается область: альфу материала или, без материала, альфу `Color` объекта или `Material` по умолчанию. |
| `bool regionEsTransparente(GameObject * objeto,const IMaterial * material)` | Возвращает `true`, если регион рисуется со смешиванием: режим `Transparente` или диффузная альфа меньше 0.999, когда материал не находится в режиме отсечения. |
| `bool matrizFinita(const glm::mat3 & m)` | Возвращает `true`, если все девять элементов матрицы конечны. |

### [`Rendering/Mallas/NivelesDetalle.h`](../../FunshiEngineGL/src/Rendering/Mallas/NivelesDetalle.h)

#### `struct Rendering::RangoIndices`

Диапазон индексов EBO меша: начало и количество.

#### `struct Rendering::NivelDetalle`

Уровень детализации меша: диапазон индексов на каждую область и общее количество треугольников.

#### `struct Rendering::NivelesDetalle`

Уровни детализации меша: уровень 0 — исходный, а последующие всё более упрощённые, все на одних и тех же вершинах. Включает дополнительные индексы упрощённых уровней, которые располагаются в EBO после индексов меша.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `NivelesDetalle generarNivelesDetalle(const Mesh & malla)` | Генерирует до трёх упрощённых уровней (50 %, 25 % и 12,5 % треугольников) для каждого региона с помощью `meshopt_simplify` с заблокированными границами и останавливается, когда уровень сокращает менее 10 %. Сетка с костями, менее чем с 512 треугольниками или с регионами вне диапазона возвращает только уровень 0. |
| `int elegirNivelDetalle(float fraccionPantalla,float sesgo,int cantidadNiveles)` | Выбирает уровень детализации по доле высоты экрана, занимаемой объектом, делённой на `sesgo` (пороги 0.25, 0.12 и 0.06), и ограничивает его количеством доступных уровней. |

### [`Rendering/Mallas/NivelesDetalle.cpp`](../../FunshiEngineGL/src/Rendering/Mallas/NivelesDetalle.cpp)

#### `struct Rendering::(анонимное)::ObjetivoNivel`

Цель упрощённого уровня детализации: доля сохраняемых треугольников и допустимая относительная погрешность.

### [`Rendering/Mallas/VistaClusteres.h`](../../FunshiEngineGL/src/Rendering/Mallas/VistaClusteres.h)

#### `struct Rendering::VistaClusteres`

Данные камеры основного прохода для отсечения больших мешей по кластерам: frustum, позиция, тип проекции, направление взгляда, признак отсечения задних граней, запас предзагрузки frustum, ближний радиус, активная Hi-Z окклюзия и выделенный объект (который не отсекается по окклюзии).

## Rendering/Preview

Предпросмотры материалов для редактора. Рисует образцовую сферу с редактируемым материалом в собственном render target, с фиксированными камерой и источниками света, независимыми от сцены, и предоставляет итоговую текстуру как непрозрачный дескриптор для отображения через `ImGui::Image`.

### [`Rendering/Preview/IPreviewMaterial.h`](../../FunshiEngineGL/src/Rendering/Preview/IPreviewMaterial.h)

#### `class IPreviewMaterial`

Интерфейс сервиса предпросмотра материалов, используемый GUI без зависимости от OpenGL. Управляет представлениями, идентифицируемыми ключом: позволяет проверять доступность и размер, получать дескриптор текстуры представления, отрисовывать его с `IMaterial` и помечать как устаревшее. `PreviewMaterial` — реализация поверх бэкенда рендеринга.

| Функция | Описание |
|---|---|
| `virtual ~IPreviewMaterial() = default` | Виртуальный деструктор по умолчанию. |
| `virtual bool disponible() const = 0` | Возвращает `true`, если сервис может рисовать предпросмотры. |
| `virtual int lado() const = 0` | Возвращает сторону квадратной текстуры каждого представления в пикселях, чтобы GUI отрисовывал её без искажения. |
| `virtual const void * descriptorTextura(const std::string & clave) const = 0` | Возвращает непрозрачный дескриптор текстуры представления `clave` для передачи в `ImGui::Image` или `nullptr`, если это представление ещё не существует. |
| `virtual bool renderizar(const std::string & clave,const IMaterial & material) = 0` | Рисует образцовую сферу с `material` в представлении `clave`. Возвращает `false`, если нарисовать не удалось. |
| `virtual bool sucia(const std::string & clave) const = 0` | Возвращает `true`, если представление `clave` нужно перерисовать. |
| `virtual void invalidar(const std::string & clave) = 0` | Помечает представление `clave` как грязное, чтобы оно было перерисовано. |

### [`Rendering/Preview/PreviewMaterial.h`](../../FunshiEngineGL/src/Rendering/Preview/PreviewMaterial.h)

#### `class PreviewMaterial`

Реализация `IPreviewMaterial` поверх `IRenderBackend`. Хранит до `kMaxVistas` (16) представлений по ключу, каждое с `RenderTarget` размером `kLado` (128) пикселей, и отрисовывает UV-сферу с собственным `MeshRenderer`, имеющим два фиксированных направленных источника света и предметную камеру, не завися от источников света сцены и не изменяя их.

| Функция | Описание |
|---|---|
| `~PreviewMaterial() = default` | Деструктор по умолчанию: освобождает представления с их render target, собственный рендерер и образцовую сферу. |
| `PreviewMaterial(Rendering::Backend::IRenderBackend & backend,Rendering::GestorShaders * gestorShaders,TextureManager * texturas)` | Создаёт демонстрационную UV-сферу, настраивает собственный `MeshRenderer` с бэкендом, менеджером shader и менеджером текстур (оба могут быть `nullptr`), задаёт источники света и подготавливает вид и перспективную проекцию с углом 35 градусов, кадрирующие сферу спереди и немного сверху. |
| `bool disponible() const override` | Возвращает `true`, если назначен бэкенд рендеринга. |
| `int lado() const override` | Возвращает `kLado` (128) — сторону текстуры каждого представления в пикселях. |
| `const void * descriptorTextura(const std::string & clave) const override` | Возвращает идентификатор текстуры для ImGui, который бэкенд связывает с цветовой текстурой render target представления `clave`, или `nullptr`, если нет бэкенда, представление не существует или его текстура недопустима. |
| `bool renderizar(const std::string & clave,const IMaterial & material) override` | Получает или создаёт представление `clave`, настраивает и привязывает его render target, очищает тёмным фоном и рисует сферу с `material`; затем снова привязывает framebuffer по умолчанию. Изменяет viewport и framebuffer GL. Помечает представление как чистое только при успешной отрисовке и возвращает этот результат. |
| `bool sucia(const std::string & clave) const override` | Возвращает `true`, если представление `clave` помечено как грязное или ещё не существует. |
| `void invalidar(const std::string & clave) override` | Получает или создаёт представление `clave` и помечает его как грязное. |
| `Vista * obtenerVista(const std::string & clave)` | Возвращает представление, связанное с `clave`, создавая его с новым `RenderTarget`, если его нет. Если представлений уже `kMaxVistas`, отбрасывает их все перед созданием нового. |
| `void configurarLuces()` | Настраивает в собственном рендерере два фиксированных направленных источника света — основной тёплый сверху слева и заполняющий холодный справа — вместе с тусклым фоновым светом. |

#### `struct PreviewMaterial::Vista`

Предпросмотр материала: его `RenderTarget` с текстурой цвета и индикатором необходимости перерисовки, истинным при создании и после каждой инвалидации.

## Rendering/Render2D

Проходы рендеринга 2D и интерфейса. Рисует спрайты, тайлмапы и частицы на `IRenderBackend` с кешами мешей и текстур, а также нативный игровой HUD через список отрисовки ImGui.

### [`Rendering/Render2D/ParticulasRenderer.h`](../../FunshiEngineGL/src/Rendering/Render2D/ParticulasRenderer.h)

#### `class Rendering::ParticulasRenderer`

Проход рендеринга частиц: получает `SistemaParticulas`, группирует живые частицы по профилю и текстуре, строит билборды, ориентированные на камеру, и отрисовывает их пакетами с собственным VBO, сохраняемыми между кадрами. Сначала отрисовывает группы с альфа-смешиванием (отсортированные от дальних к ближним), а затем аддитивные, без записи глубины.

| Функция | Описание |
|---|---|
| `bool inicializar()` | Получает shader `particulas` из менеджера shader, если его ещё нет. Возвращает `false`, если отсутствует бэкенд или менеджер либо получение shader выбрасывает исключение (о котором сообщается в журнале). |
| `bool enlazarTextura(const PerfilParticula * perfil,const std::string & texturaOverride=std::string ())` | Разрешает относительно папки ассетов замещающую текстуру или текстуру профиля, при первом обращении загружает её на GPU с MIP-уровнями (с кэшированием по изображению) и привязывает к блоку 0. Возвращает `false`, если текстуры нет, нет менеджера текстур или загрузка не удалась; неудачные пути повторно не загружаются. |
| `ParticulasRenderer()` | Конструктор по умолчанию: без бэкенда, менеджеров, shader, пакетов и текстур. |
| `~ParticulasRenderer()` | Освобождает пакеты, текстуры и shader, вызывая `destruir()`. |
| `void setBackend(Backend::IRenderBackend * backend)` | Назначает backend рендеринга, с помощью которого создаются и рисуются пакеты. |
| `void setGestorShaders(GestorShaders * gestor)` | Назначает менеджер shader-ов, из которого получается программа частиц. |
| `void setTextureManager(TextureManager * manager)` | Назначает менеджер изображений, используемый для загрузки текстур профилей. |
| `void dibujar(const SistemaParticulas & sistema,const float view[16],const float projection[16])` | Рисует живые частицы: группирует их по профилю и текстуре, сортирует по глубине частицы с альфа-смешиванием, генерирует ориентированные на камеру quad (с регионом атласа, если в профиле несколько кадров), создаёт или обновляет пакет профиля и рисует его с альфа- или аддитивным смешиванием, тестом глубины и без записи глубины; затем восстанавливает состояние смешивания. Группы строятся по ключу (индекс профиля, id пути) каждой частицы без копирования пути и рисуются в порядке `grupoAntes`. |
| `static bool grupoAntes(const PerfilParticula * perfilA,const std::string & rutaA,const PerfilParticula * perfilB,const std::string & rutaB)` | Сообщает, рисуется ли группа A раньше группы B в пределах прохода: по адресу профиля (нулевой первым), затем по собственному пути к текстуре (пустой первым). В этом порядке группы смешиваются друг с другом. |
| `void limpiarEscena()` | Уничтожает в бэкенде пакеты частиц и очищает кэши пакетов, текстур и сбойных путей, сохраняя shader. Также очищает группы кадра. |
| `void destruir()` | Освобождает пакеты и текстуры с помощью `limpiarEscena()` и освобождает шейдер. |

#### `struct Rendering::ParticulasRenderer::Lote`

Пакет геометрии профиля частиц: handle buffer в бэкенде и количество загруженных вершин.

#### `struct Rendering::ParticulasRenderer::Grupo`

Группа частиц кадра с одним профилем и одной собственной текстурой: профиль, путь и частицы. Группы переиспользуются между кадрами.

### [`Rendering/Render2D/SpriteRenderer.h`](../../FunshiEngineGL/src/Rendering/Render2D/SpriteRenderer.h)

#### `struct Rendering::SpriteDraw`

Плоские данные отрисовываемого спрайта: указатели на матрицы модели, вида и проекции, путь к текстуре (может быть null для сплошного цвета), оттенок RGBA, размер в мировых единицах, UV-область и признак фильтрации по ближайшему соседу.

#### `class Rendering::SpriteRenderer`

Проход 2D-спрайтов: отрисовывает единичный текстурированный квад без освещения с shader `sprite`, масштабированный по размеру спрайта, через `IRenderBackend`. Создаёт меш и shader один раз и кэширует текстуры в GPU по изображению и фильтру; отрисовывает с альфа-смешиванием, тестом глубины и без записи глубины.

| Функция | Описание |
|---|---|
| `SpriteRenderer()` | Конструктор по умолчанию: без бэкенда, shader, меша и текстур. |
| `~SpriteRenderer()` | Деструктор по умолчанию; ресурсы GPU освобождаются явно через `destruir()`. |
| `SpriteRenderer(const SpriteRenderer &) = delete` | Копирующий конструктор удалён: `SpriteRenderer` не копируется. |
| `SpriteRenderer & operator =(const SpriteRenderer &) = delete` | Удалённый оператор копирующего присваивания: `SpriteRenderer` нельзя копировать. |
| `void setTextureManager(TextureManager * textureManager)` | Назначает менеджер общих изображений; без него спрайты рисуются сплошным цветом. |
| `void setBackend(Rendering::Backend::IRenderBackend & backend)` | Назначает backend рендеринга, с помощью которого создаются, рисуются и уничтожаются ресурсы GPU. |
| `void setGestorShaders(Rendering::GestorShaders * gestorShaders)` | Назначает менеджер shader-ов; без него рендерер не получает программу и не рисует. |
| `bool dibujar(const SpriteDraw & sprite)` | Рисует спрайт: при необходимости инициализирует конвейер, привязывает его текстуру (или использует сплошной цвет, если текстуры нет или она не загружается), масштабирует модель по размеру и задаёт матрицы, UV-регион и оттенок; рисует quad с альфа-смешиванием и без записи глубины. Возвращает `false`, если отсутствуют матрицы или конвейер недоступен. |
| `bool dibujarLote(const SpriteDraw * sprites,std::size_t cantidad)` | Рисует `cantidad` подряд идущих спрайтов с общими путём к текстуре, фильтром, областью и оттенком и одинаковыми видом и проекцией. При инстансинге в бэкенде они идут одной отрисовкой: матрица каждого спрайта (с размером) — атрибут экземпляра, `uInstanciado` равно 1; копии растеризуются в порядке массива. Без инстансинга или с одним спрайтом рисует их по одному через `dibujar`. Оставляет `uInstanciado` равным 0 и возвращает `false`, если ничего не нарисовано. |
| `bool dibujarSilueta(const SpriteDraw & sprite,ShaderProgram & programa)` | Рисует тот же quad спрайта с его регионом, оттенком и текстурой в блоке 0, но с полученной программой, для подсветки выделения. Возвращает `false`, если отсутствуют матрицы или конвейер недоступен. |
| `void destruir()` | Уничтожает сетку quad в бэкенде, освобождает кэшированные текстуры и освобождает шейдер. |
| `bool inicializar()` | Однократно инициализирует бэкенд, получает shader `sprite` и создаёт меш 2D-квада. Возвращает `false`, если отсутствует бэкенд или менеджер, shader недоступен (повторных попыток нет) или меш не удалось создать. |
| `bool enlazarTextura(const std::string & path,bool filtroCercano)` | Получает GPU-текстуру по пути и привязывает её к блоку 0 шейдера. Возвращает `false`, если загрузить её не удалось. |
| `TextureGL * texturaGpu(const std::string & path,bool filtroCercano)` | Возвращает GPU-текстуру изображения по пути (разрешённому относительно ассетов) с запрошенным фильтром, загружая её при первом обращении; очищает кеш, если изменилась версия менеджера изображений. Возвращает `nullptr`, если нет пути, менеджера или backend либо загрузка не удалась (путь повторно не загружается). |

### [`Rendering/Render2D/TilemapRenderer.h`](../../FunshiEngineGL/src/Rendering/Render2D/TilemapRenderer.h)

#### `struct Rendering::TilemapDraw`

Плоские данные отрисовываемого тайлмапа: id инстанса, ревизия, изменяющаяся при редактировании, запечённый на CPU меш, путь к атласу, матрицы модели, вида и проекции и оттенок RGBA.

#### `class Rendering::TilemapRenderer`

Проход 2D-тайлмапов: загружает в GPU запечённый меш каждого тайлмапа и повторно использует его, пока не изменится ревизия, и отрисовывает его одним вызовом с shader спрайтов и атласом, кэшированным по изображению. Использует альфа-смешивание, тест глубины и не записывает глубину.

| Функция | Описание |
|---|---|
| `TilemapRenderer()` | Конструктор по умолчанию: без бэкенда, shader, мешей и текстур. |
| `~TilemapRenderer()` | Деструктор по умолчанию; ресурсы GPU освобождаются явно через `destruir()`. |
| `TilemapRenderer(const TilemapRenderer &) = delete` | Копирующий конструктор удалён: `TilemapRenderer` не копируется. |
| `TilemapRenderer & operator =(const TilemapRenderer &) = delete` | Удалённый оператор копирующего присваивания: `TilemapRenderer` нельзя копировать. |
| `void setTextureManager(TextureManager * textureManager)` | Назначает менеджер общих изображений, используемый для загрузки атласов. |
| `void setBackend(Rendering::Backend::IRenderBackend & backend)` | Назначает backend рендеринга, с помощью которого создаются, рисуются и уничтожаются ресурсы GPU. |
| `void setGestorShaders(Rendering::GestorShaders * gestorShaders)` | Назначает менеджер shader-ов; без него рендерер не получает программу и не рисует. |
| `bool dibujar(const TilemapDraw & draw)` | Обеспечивает наличие сетки на GPU, привязывает атлас (или использует сплошной цвет, если он не загружается), задаёт матрицы, полный UV-регион и оттенок и рисует сетку с тестом глубины, альфа-смешиванием и без записи глубины. Возвращает `false`, если не хватает данных, сетка пуста или конвейер недоступен. |
| `void limpiarMallas()` | Уничтожает в бэкенде все кэшированные меши и очищает кэш. |
| `bool dibujarSilueta(const TilemapDraw & draw,ShaderProgram & programa)` | Рисует ту же запечённую сетку и атлас тайлмапа с полученной программой для подсветки выделения. Возвращает `false`, если не хватает данных или сетка недоступна. |
| `void destruir()` | Освобождает кэшированные сетки, текстуры и шейдер. |
| `bool inicializar()` | Однократно инициализирует бэкенд и получает shader `sprite`. Возвращает `false`, если отсутствует бэкенд или менеджер либо shader недоступен (повторных попыток нет). |
| `bool enlazarTextura(const std::string & path)` | Получает GPU-текстуру атласа и привязывает её к блоку 0 шейдера. Возвращает `false`, если загрузить её не удалось. |
| `TextureGL * texturaGpu(const std::string & path)` | Возвращает GPU-текстуру атласа (разрешённого относительно ассетов) с фильтрацией по ближайшему соседу, загружая её при первом обращении; очищает кеш, если изменилась версия менеджера изображений. Возвращает `nullptr`, если нет пути, менеджера или backend либо загрузка не удалась (путь повторно не загружается). |
| `bool asegurarMalla(std::uint64_t id,const Mesh & malla,std::uint64_t revision,Backend::Handle & outMalla,int & outIndices)` | Возвращает в `outMalla` и `outIndices` кэшированный меш тайлмапа, если совпадают ревизия и количество индексов; в противном случае уничтожает предыдущий и загружает новый. Возвращает `false`, если меш пуст или его не удалось создать (в этом случае он не кэшируется). |

#### `struct Rendering::TilemapRenderer::MallaCacheada`

Запись кэша мешей тайлмапов: handle меша в бэкенде, ревизия, с которой он был загружен, и количество индексов.

### [`Rendering/Render2D/UIRenderer.h`](../../FunshiEngineGL/src/Rendering/Render2D/UIRenderer.h)

#### `class UIRenderer`

Отрисовывает нативный игровой интерфейс (HUD) через список отрисовки ImGui: преобразует каждый уже размещённый виджет `LienzoUI` (панели, изображения, метки, кнопки, слайдеры, флажки и раскрывающиеся списки) в примитивы, используя состояние взаимодействия `SistemaUI`. Загружает изображения в GPU один раз на путь и кэширует их.

| Функция | Описание |
|---|---|
| `explicit UIRenderer(Rendering::Backend::IRenderBackend & backend)` | Сохраняет ссылку на бэкенд рендеринга, используемый для загрузки и уничтожения текстур. |
| `~UIRenderer()` | Уничтожает кешированные на GPU текстуры через `limpiarTexturas()`. |
| `UIRenderer(const UIRenderer &) = delete` | Копирующий конструктор удалён: `UIRenderer` не копируется. |
| `UIRenderer & operator =(const UIRenderer &) = delete` | Удалённый оператор копирующего присваивания: `UIRenderer` нельзя копировать. |
| `void setTextureManager(TextureManager * manager)` | Назначает менеджер изображений сцены; при `nullptr` виджеты изображений не рисуются. |
| `void limpiarTexturas()` | Уничтожает в бэкенде все кэшированные 2D-текстуры и очищает кэш. |
| `void dibujar(const LienzoUI & lienzo,const SistemaUI & sistema,ImDrawList * dibujo,float origenX=0.0f,float origenY=0.0f,float escala=1.0f)` | Рисует в `ImDrawList` видимые виджеты холста, смещённые на начало координат и масштабированные, с внешним видом в зависимости от состояния взаимодействия системы (подсветка, нажатие, значение, отметка, выбор); вторым проходом рисует поверх списки открытых выпадающих меню. Ничего не делает, если список равен null или layout холста не вычислен. |
| `ImTextureID texturaDe(const std::string & ruta)` | Возвращает идентификатор текстуры ImGui для изображения по пути, загружая его на GPU с mipmap при первом обращении. Возвращает `ImTextureID_Invalid`, если пути или менеджера нет либо изображение не загружается или не может быть загружено на GPU (неудачный результат кешируется). |

### [`Rendering/Render2D/UIRenderer.cpp`](../../FunshiEngineGL/src/Rendering/Render2D/UIRenderer.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `ImU32 colorU32(const ColorUI & color)` | Преобразует `ColorUI` с компонентами от 0 до 1 (с ограничением) в упакованный 32-битный цвет ImGui. |
| `float tamanoTextoEfectivo(const WidgetUI & widget)` | Возвращает размер текста виджета или размер активного шрифта ImGui, если он равен 0 или меньше. |

## Rendering/Shaders

Управление программами shader-ов GLSL движка. `GestorShaders` регистрирует исходники, встроенные в двоичный файл, и по требованию компилирует общую программу по имени, `PreprocesadorShaders` разрешает на CPU директивы `#include "nombre"` относительно зарегистрированных фрагментов, `AdaptadorGlslEs3` преобразует GLSL 3.30 в GLSL ES 3.00 при компиляции для OpenGL ES, а `ShaderProgram` оборачивает handle программы с кешем uniform-ов. Об ошибках сообщается с помощью иерархии исключений из `ShaderException.h`.

### [`Rendering/Shaders/AdaptadorGlslEs3.h`](../../FunshiEngineGL/src/Rendering/Shaders/AdaptadorGlslEs3.h)

#### `class Rendering::AdaptadorGlslEs3`

Статическая утилита, адаптирующая исходники GLSL 330 core к профилю OpenGL ES 3.00, используемому на Android и в сборках с `FUNSHI_GLES3`: заменяет директиву `#version` и вставляет обязательные квалификаторы `precision highp`.

| Функция | Описание |
|---|---|
| `static std::string adaptar(const std::string & glsl330)` | Возвращает исходник, в котором первая строка `#version` заменена на `#version 300 es` с последующими объявлениями `precision highp` для `float`, `int` и используемых типов sampler; удаляет конечные `\r` каждой строки. Если в исходнике нет `#version`, добавляет и то и другое перед исходным текстом. |
| `static bool esValidoEs3(const std::string & fuente)` | Возвращает `true`, если `fuente` содержит `#version 300 es` и `precision highp float;` и не содержит `#version 330`. |

### [`Rendering/Shaders/GestorShaders.h`](../../FunshiEngineGL/src/Rendering/Shaders/GestorShaders.h)

#### `class Rendering::GestorShaders`

Владелец программ shader движка. Хранит по имени исходники вершинных и фрагментных shader и подключаемые фрагменты и компилирует каждую программу при первом запросе, затем совместно используя её через `std::shared_ptr`; получает `IRenderBackend` через внедрение.

| Функция | Описание |
|---|---|
| `explicit GestorShaders(Backend::IRenderBackend & backend)` | Сохраняет ссылку на бэкенд рендеринга и регистрирует встроенные shader и фрагменты движка, не компилируя ни одного. |
| `void registrarFragmento(const std::string & nombre,std::string fuente)` | Регистрирует или заменяет фрагмент GLSL `nombre`, чтобы shader-ы могли включать его через `#include "nombre"`. |
| `void registrarShader(const std::string & nombre,std::string vertex,std::string fragment)` | Регистрирует или заменяет исходники vertex и fragment для shader `nombre`; не компилирует и не инвалидирует уже скомпилированную программу с этим именем. |
| `std::shared_ptr<ShaderProgram> obtener(const std::string & nombre)` | Возвращает программу `nombre`, компилируя и сохраняя её при первом обращении после предобработки её include. Выбрасывает `ShaderIncludeException`, если имя не зарегистрировано или include не удаётся, и пробрасывает исключения компиляции или компоновки, не оставляя записи в кэше. |
| `bool tiene(const std::string & nombre) const` | Возвращает `true`, если зарегистрирован shader с этим именем, независимо от того, скомпилирован он или нет. |
| `void invalidar()` | Удаляет все скомпилированные программы из кэша; последующие `obtener` компилируют их заново. Тот, кто хранит `shared_ptr`, сохраняет свою программу живой. |
| `void olvidar(const std::string & nombre)` | Удаляет из кэша только скомпилированную программу `nombre`, которая перекомпилируется при следующем `obtener`. |
| `std::size_t cantidadProgramas() const` | Возвращает количество скомпилированных программ в кэше. |
| `void registrarIncorporados()` | Регистрирует фрагменты (`iluminacion`, `resaltado_mascara`, `efecto_comun`) и встроенные shader-ы движка: меш, ландшафт, линия, спрайт, частицы, 3D UI, небо, cubemap, глубина для теней, подсветка выделения, копирование на экран, редукция Hi-Z, импостеры и сквозной экранный эффект. |

### [`Rendering/Shaders/PreprocesadorShaders.h`](../../FunshiEngineGL/src/Rendering/Shaders/PreprocesadorShaders.h)

#### `class Rendering::PreprocesadorShaders`

Статический препроцессор GLSL, который на CPU разрешает `#include "nombre"` по карте встроенных фрагментов, вставляет директивы `#line` с нумерацией по исходникам и обнаруживает циклы и чрезмерную вложенность. `#include <...>` остаются нетронутыми.

| Функция | Описание |
|---|---|
| `static std::string preprocesar(const std::string & fuente,const Fragmentos & fragmentos)` | Возвращает составной исходник со всеми разрешёнными include (shader — источник 0, а каждый фрагмент получает номер начиная с 1); при сборке для OpenGL ES дополнительно адаптирует его через `AdaptadorGlslEs3`. Выбрасывает `ShaderIncludeException` при несуществующем include, цикле или вложенности глубже 16. |

### [`Rendering/Shaders/PreprocesadorShaders.cpp`](../../FunshiEngineGL/src/Rendering/Shaders/PreprocesadorShaders.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::string recortar(const std::string & texto)` | Возвращает `texto` без пробелов, табуляций и переводов строки в начале и в конце; возвращает пустую строку, если он содержит только такие символы. |
| `std::string nombreDeInclude(const std::string & linea)` | Если `linea` начинается с `#include`, за которым следует имя в двойных кавычках, возвращает это имя; иначе, включая `#include <...>`, возвращает пустую строку. |
| `std::size_t contarLineas(const std::string & texto)` | Возвращает количество символов `\n` в `texto`. |
| `std::string preprocesarInterno(const std::string & fuente,const PreprocesadorShaders::Fragmentos & fragmentos,std::unordered_set<std::string> & enCurso,NumerosFuente & numeros,int profundidad,const std::string & nombreOrigen)` | Рекурсивно заменяет каждый `#include "nombre"` в `fuente` соответствующим фрагментом, обрамлённым комментарием с номером его источника и директивами `#line`, сохраняющими исходную нумерацию. Выбрасывает `ShaderIncludeException`, если фрагмента нет, есть цикл include или превышена максимальная глубина 16. |

### [`Rendering/Shaders/ShaderException.h`](../../FunshiEngineGL/src/Rendering/Shaders/ShaderException.h)

#### `class ShaderUnavailableException`

Исключение, производное от `RuntimeException`, указывающее, что функции современного OpenGL для shader и VAO недоступны.

| Функция | Описание |
|---|---|
| `ShaderUnavailableException()` | Создаёт исключение с фиксированным сообщением о том, что функции shader и VAO OpenGL не удалось загрузить. |

#### `class ShaderCompileException`

Исключение, производное от `RuntimeException`, указывающее, что этап shader не скомпилировался; сообщение содержит этап и журнал драйвера.

| Функция | Описание |
|---|---|
| `ShaderCompileException(const std::string & stage,const std::string & infoLog)` | Создаёт исключение с сообщением, называющим этап `stage`, и прикладывает журнал компиляции `infoLog`. |

#### `class ShaderLinkException`

Исключение, производное от `RuntimeException`, указывающее, что программу shader не удалось скомпоновать; сообщение содержит журнал драйвера.

| Функция | Описание |
|---|---|
| `ShaderLinkException(const std::string & infoLog)` | Создаёт исключение с сообщением об ошибке компоновки, к которому прикладывается журнал `infoLog`. |

#### `class ShaderIncludeException`

Исключение, производное от `RuntimeException`, для ошибок сборки исходника shader: незарегистрированное имя shader, несуществующий include, циклический include или чрезмерная вложенность.

| Функция | Описание |
|---|---|
| `explicit ShaderIncludeException(const std::string & mensaje)` | Создаёт исключение с указанным сообщением. |

### [`Rendering/Shaders/ShaderProgram.h`](../../FunshiEngineGL/src/Rendering/Shaders/ShaderProgram.h)

#### `class ShaderProgram`

RAII-программа shader: создаётся через `fromSource` с помощью внедрённого `IRenderBackend` и освобождает handle в деструкторе. Только перемещаемая; её setter-ы uniform кэшируют location (ищутся по имени в переданном виде, без создания строк), разрешают индексные uniform в таблицы по программам и пропускают вызов бэкенда, если значение уже загружено в активную программу.

| Функция | Описание |
|---|---|
| `bool yaSubido(int loc,std::uint8_t tipo,const void * datos,std::size_t bytes)` | Возвращает `true`, если эта программа активна и location `loc` уже имеет тот же тип и байты; иначе записывает новое значение и возвращает `false`. При другой активной программе или `loc`, большем или равном 1024, возвращает `false` без записи. |
| `int findUniform(const char * name) const` | Возвращает location uniform-переменной `name`, ища её в кэше по имени в том виде, в каком оно передано (без создания `std::string`), и запрашивая у бэкенда только в первый раз; возвращает -1, если имя пустое, uniform не существует или программа недопустима. |
| `Rendering::Backend::IRenderBackend & backend() const` | Возвращает бэкенд рендеринга, с которым была создана программа. |
| `ShaderProgram() = default` | Закрытый конструктор по умолчанию: программа с недействительным handle и без бэкенда; используется только `fromSource`. |
| `~ShaderProgram()` | Уничтожает программу в backend, если она допустима, и, если она была активной, перестаёт регистрировать её как таковую. |
| `ShaderProgram(const ShaderProgram &) = delete` | Копирующий конструктор удалён: `ShaderProgram` не копируется. |
| `ShaderProgram & operator =(const ShaderProgram &) = delete` | Удалённый оператор копирующего присваивания: `ShaderProgram` нельзя копировать. |
| `ShaderProgram(ShaderProgram && other)` | Конструктор перемещения: забирает handle, бэкенд и кэши `other` (location, индексные таблицы и значения); `other` остаётся с недопустимым handle, без бэкенда и с пустыми кэшами. |
| `ShaderProgram & operator =(ShaderProgram && other)` | Присваивание перемещением: уничтожает собственную программу, если она допустима, забирает handle и бэкенд `other`, который становится недопустимым, и очищает кэши location, индексных таблиц и значений у обоих. Возвращает `*this`. |
| `static ShaderProgram fromSource(Rendering::Backend::IRenderBackend & backend,const char * vertexSource,const char * fragmentSource)` | Компилирует и компонует программу из исходников вершинного и фрагментного шейдеров через `backend.createProgram` и возвращает её; сбрасывает запись активной программы. Пробрасывает исключения компиляции, компоновки или отсутствия поддержки, выбрасываемые бэкендом. |
| `Rendering::Backend::Handle getProgramId() const` | Возвращает хэндл программы в бэкенде. |
| `bool isValid() const` | Возвращает `true`, если handle программы допустим. |
| `void use() const` | Активирует программу в backend и регистрирует её как активную; ничего не делает, если handle недопустим. |
| `static void unbind(Rendering::Backend::IRenderBackend & backend)` | Оставляет конвейер backend без активной программы и очищает запись об активной программе. |
| `const int * ubicacionesIndexadas(const char * formato,int cantidad) const` | Возвращает location uniform-переменных, которые строит `formato` (формат `printf` с одним `%d`) с индексами от 0 до `cantidad`-1, например `uLightTypes[%d]` или `uShadowMap%d`. Они разрешаются один раз на программу и формат тем же поиском по имени; отсутствующие в программе равны -1. Указатель действителен, пока тот же формат не запрошен с большим числом индексов и этому объекту не присвоена другая программа. |
| `void setMat4En(int location,const glm::mat4 & value)` | Загружает матрицу 4x4 в уже разрешённую location; ничего не делает, если она равна -1 или уже имеет это значение. |
| `void setVec3En(int location,const glm::vec3 & value)` | Загружает трёхкомпонентный вектор в уже разрешённую location; ничего не делает, если она равна -1 или уже имеет это значение. |
| `void setFloatEn(int location,float value)` | Загружает float в уже разрешённую location; ничего не делает, если она равна -1 или уже имеет это значение. |
| `void setIntEn(int location,int value)` | Загружает целое в уже разрешённую location; ничего не делает, если она равна -1 или уже имеет это значение. |
| `void setMat4(const char * name,const glm::mat4 & value)` | Загружает матрицу 4x4 в uniform `name`; ничего не делает, если uniform не существует или уже имеет это значение. |
| `void setMat4Array(const char * name,const glm::mat4 * values,int count)` | Загружает `count` матриц 4x4 в uniform-массив `name` без кеширования значения; ничего не делает, если `values` нулевой, `count` не положителен или uniform не существует. |
| `void setMat3(const char * name,const glm::mat3 & value)` | Загружает матрицу 3x3 в uniform `name`; ничего не делает, если uniform не существует или уже имеет это значение. |
| `void setVec2(const char * name,float x,float y)` | Загружает двухкомпонентный вектор в uniform `name`; ничего не делает, если uniform не существует или уже имеет это значение. |
| `void setVec3(const char * name,const glm::vec3 & value)` | Загружает трёхкомпонентный вектор в uniform `name`; ничего не делает, если uniform не существует или уже имеет это значение. |
| `void setVec4(const char * name,const float * value)` | Загружает четыре float, на которые указывает `value`, в uniform `name`; ничего не делает, если `value` нулевой, uniform не существует или уже имеет это значение. |
| `void setFloat(const char * name,float value)` | Загружает float в uniform `name`; ничего не делает, если uniform не существует или уже имеет это значение. |
| `void setInt(const char * name,int value)` | Загружает целое число в uniform `name`; ничего не делает, если uniform не существует или уже имеет это значение. |

#### `struct ShaderProgram::ValorUniform`

Последнее значение, загруженное в location uniform: код типа (0, если значение неизвестно) и до 16 float данных.

## Rendering/Sombras

Проход теней рендерера: выбирает до четырёх источников света с активным компонентом `Sombras`, вычисляет их матрицы света, создаёт в backend карты глубины 2D или cubemap и рисует в них геометрию и ландшафты, касающиеся объёма каждого источника света. Повторно использует карты, сигнатура которых не изменилась, отделяет кешированную статическую геометрию от динамической и загружает проекторы и их текстуры в shader мешей.

### [`Rendering/Sombras/CacheSombras.h`](../../FunshiEngineGL/src/Rendering/Sombras/CacheSombras.h)

#### `class Rendering::FirmaSombra`

Накопительная 64-битная сигнатура содержимого, попадающего в карту теней (матрицы источника света, меши, ландшафты, разрешение и текстура); две одинаковые сигнатуры дают одинаковую глубину. Может быть помечена как недействительная, когда содержимое изменяется само по себе.

| Функция | Описание |
|---|---|
| `void agregar(std::uint64_t valor)` | Подмешивает 64-битное значение в сигнатуру с помощью функции рассеивания в стиле splitmix, так что порядок значений имеет значение. |
| `void agregar(const float * valores,int cantidad)` | Подмешивает в сигнатуру биты каждого из `cantidad` float вектора. |
| `void agregar(const void * puntero)` | Подмешивает в сигнатуру адрес указателя. |
| `void invalidar()` | Помечает сигнатуру как недействительную, чтобы соответствующая карта не сохранялась в кэше. |
| `bool valida() const` | Возвращает `true`, если сигнатура не была инвалидирована. |
| `std::uint64_t valor() const` | Возвращает накопленное значение сигнатуры. |

#### `class Rendering::CacheSombras`

Кэш содержимого каждого слота карты теней: хранит для каждого слота сигнатуру, с которой он был отрисован, чтобы определить, можно ли повторно использовать его без перерисовки.

| Функция | Описание |
|---|---|
| `bool vigente(int slot,const FirmaSombra & firma) const` | Возвращает `true`, если слот допустим и уже нарисован ровно с этой сигнатурой; недопустимая сигнатура никогда не бывает действующей. |
| `void recordar(int slot,const FirmaSombra & firma)` | Регистрирует, что слот отрисован с этой сигнатурой, при необходимости расширяя кэш; недопустимая сигнатура делает слот неактуальным. |
| `void olvidar(int slot)` | Помечает слот как неактуальный. |
| `void olvidarDesde(int slot)` | Удаляет записи начиная с указанного слота. |
| `void olvidarTodo()` | Удаляет все записи кэша. |

#### `struct Rendering::CacheSombras::Slot`

Запись кэша теней: признак действительности и сигнатура, с которой был отрисован слот.

### [`Rendering/Sombras/MapaSombras.h`](../../FunshiEngineGL/src/Rendering/Sombras/MapaSombras.h)

#### `enum Rendering::TipoLuzProyector`

Тип источника света, который может отбрасывать тень: `Direccional`, `Spot` или `Puntual`.

#### `struct Rendering::CandidatoProyector`

Источник света — кандидат на отбрасывание тени с настройками его компонента `Sombras`: позиция, направление, тип, индекс источника света в uniform, разрешение, радиус направленного frustum, дальность, смещение, сила и угол отсечения прожектора.

#### `struct Rendering::ProyectorSombra`

Выбранный источник тени: матрица источника света (или по одной на грань cubemap для точечных источников), индекс источника света, разрешение, смещение, сила, позиция и дальность источника света, размер текселя в мире, тангенс половины угла обзора и текстура карты. Его позиция в выбранном списке является его слотом в shader мешей.

#### `struct Rendering::ResultadoSeleccion`

Результат выбора источников тени: сколько было выбрано и сколько осталось за пределами лимита.

#### `class Rendering::AvisoLimiteProyectores`

Решает, когда предупреждать об источниках света с тенью, не вошедших в лимит карт: предупреждает, когда число не вошедших меняется и не равно 0, а после возврата к 0 снова предупреждает при следующем превышении лимита.

| Функция | Описание |
|---|---|
| `bool debeAvisar(int porLimite)` | Принимает число источников, не вошедших в кадре, и возвращает `true`, если оно отличается от предыдущего и больше 0. Запоминает число для следующего кадра. |

#### `class Rendering::MapaSombras`

Владелец целей глубины карт теней в бэкенде: создаёт для каждого слота 2D-карту или cubemap, если её нет или изменились её разрешение или тип, и освобождает те, которые перестали использоваться.

| Функция | Описание |
|---|---|
| `explicit MapaSombras(Backend::IRenderBackend & backend)` | Создаёт менеджер без карт, связанный с бэкендом рендеринга. |
| `~MapaSombras()` | Уничтожает в backend все созданные цели глубины. |
| `MapaSombras(const MapaSombras &) = delete` | Копирующий конструктор удалён: `MapaSombras` не копируется. |
| `MapaSombras & operator =(const MapaSombras &) = delete` | Удалённый оператор копирующего присваивания: `MapaSombras` нельзя копировать. |
| `bool preparar(int indice,int resolucion,bool esCubemap=false)` | Гарантирует, что у слота есть карта с этим разрешением и типом, пересоздавая её при изменении. Возвращает `false`, если индекс отрицателен, разрешение не положительно или бэкенд не может создать цель. |
| `const Mapa & mapa(int indice) const` | Возвращает карту слота или пустую карту, если индекс не подготовлен. |
| `void liberarDesde(int indice)` | Уничтожает карты начиная с указанного слота и сокращает список. |
| `int activos() const` | Возвращает количество слотов карт в списке. |
| `void liberar(Mapa & entrada)` | Уничтожает в бэкенде цель глубины записи и оставляет её пустой. |

#### `struct Rendering::MapaSombras::Mapa`

Карта теней в GPU: handle цели глубины, handle её текстуры, признак cubemap и её разрешение.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `ResultadoSeleccion seleccionarProyectores(const CandidatoProyector * candidatos,int cantidad,int limite,const glm::vec3 & centroEscena,ProyectorSombra * salida,const glm::vec3 * limiteMin=nullptr,const glm::vec3 * limiteMax=nullptr)` | Обходит кандидатов по порядку и, до `limite`, вычисляет в `salida` каждый проектор: шесть матриц cubemap для точечных источников, ортографическую матрицу с центром в `centroEscena` для направленных (охватывающую ограничивающий объём сцены, если он указан) и перспективную матрицу для прожекторов вместе с размером текселя. Возвращает выбранные и отброшенные по лимиту. |
| `void aplicarTopesProyecto(CandidatoProyector & candidato,const ConfigRendimiento::Sombras & tope)` | Ограничивает разрешение кандидата максимальным разрешением проекта и, если задано расстояние теней, ограничивает этим значением его дальность и радиус. |

### [`Rendering/Sombras/MapaSombras.cpp`](../../FunshiEngineGL/src/Rendering/Sombras/MapaSombras.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `float texelPerspectiva(float campoGrados,float alcance,int resolucion)` | Возвращает приблизительный размер текселя в мировых единицах для перспективной проекции с этим полем зрения и разрешением, измеренный на половине дальности. |
| `void profundidadesCaja(const glm::vec3 & centro,const glm::vec3 & direccion,const glm::vec3 & minimo,const glm::vec3 & maximo,float & profMin,float & profMax)` | Вычисляет минимальную и максимальную глубину углов бокса (и центра) вдоль направления света, округлённые наружу с шагом 8 единиц. |

### [`Rendering/Sombras/PasadaSombras.h`](../../FunshiEngineGL/src/Rendering/Sombras/PasadaSombras.h)

#### `class Rendering::PasadaSombras`

Проход теней кадра: собирает источники света с активным `Sombras`, отдаёт приоритет направленным и ближайшим к фокусу камеры, подготавливает карты, отрисовывает от каждого источника геометрию с `Model` и ландшафты, касающиеся его объёма, и передаёт источники тени `MeshRenderer`. Повторно использует неизменившиеся карты по их сигнатуре и, если возможно копирование глубины, объединяет кэшированную статическую карту с отрисовкой динамических объектов.

| Функция | Описание |
|---|---|
| `explicit PasadaSombras(Backend::IRenderBackend & backend)` | Создаёт проход, связанный с бэкендом, с менеджерами обычных и статических карт. |
| `void ejecutar(const Entrada & entrada,MeshRenderer & meshRenderer)` | Выполняет проход: собирает кандидатов и геометрию, кадрирует направленный свет перед камерой, выбирает до 4 проекторов, подготавливает и рисует или повторно использует каждую карту, освобождает лишние слоты, восстанавливает framebuffer и viewport окна и передаёт проекторы `MeshRenderer`. Сообщает в поток ошибок об источниках света, отброшенных из-за лимита, только когда меняется их количество, и о картах, которые не удалось создать. |
| `const std::vector<ProyectorSombra> & proyectores() const` | Возвращает проекторы с картой из последнего кадра. |
| `int mallasDibujadas() const` | Возвращает количество мешей, отрисованных в картах в последнем кадре, суммируя грани и источники света. |
| `void recogerCandidatos(const Entrada & entrada)` | Строит список кандидатов из источников света, объект-владелец которых имеет активный компонент `Sombras`, применяя ограничения производительности проекта. |
| `bool recogerGeometria(const Entrada & entrada)` | Обходит активные объекты и собирает ландшафты с данными и меши `Model` основного слоя с их матрицей и мировым боксом (локальный бокс кэшируется по мешу) и накапливает бокс сцены, используя ограничивающую сферу для динамических. Возвращает `false`, если геометрии нет. |
| `void dibujarGeometria(MeshRenderer & meshRenderer,const glm::mat4 & matriz,const ProyectorSombra & proyector,FiltroGeometria filtro=FiltroGeometria::Todas)` | Рисует в активную карту глубину отфильтрованной геометрии, касающейся объёма источника света, с LOD по расстоянию и инстансингом согласно конфигурации, помечает аниматоры как отрисованные и рисует ландшафты. Если какая-либо отрисовка не удалась, карта помечается как неполная. |
| `FirmaSombra firmaDe(const ProyectorSombra & proyector,const MapaSombras::Mapa & mapa,FiltroGeometria filtro=FiltroGeometria::Todas) const` | Вычисляет подпись карты по её текстуре, разрешению, типу, позиции и дальности источника света, его матрицам и каждой отфильтрованной сетке или ландшафту, касающимся объёма; сетка с костями делает подпись недействительной. |

#### `struct Rendering::PasadaSombras::Entrada`

Входные данные прохода теней: источники света с объектами-владельцами, список объектов сцены, менеджер ассетов, рендерер ландшафтов, позиция и направление вперёд камеры и размер framebuffer окна для его восстановления.

#### `struct Rendering::PasadaSombras::Geometria`

Меш объекта, отбрасывающего тень, уже в мировом пространстве: матрица модели, ограничивающий параллелепипед, матрицы костей и аниматор, если они есть, и признак статичности.

#### `enum Rendering::PasadaSombras::FiltroGeometria`

Выбор геометрии для отрисовки или подписи: `Todas`, `SoloEstaticas` или `SoloDinamicas`.

#### `struct Rendering::PasadaSombras::GeometriaTerreno`

Ландшафт, отбрасывающий тень, с его матрицей модели и ограничивающим параллелепипедом в мире.

#### `struct Rendering::PasadaSombras::CajaCacheMalla`

Кэшированный локальный ограничивающий параллелепипед меша вместе с количеством вершин и ревизией геометрии, используемыми для его инвалидации.

### [`Rendering/Sombras/PasadaSombras.cpp`](../../FunshiEngineGL/src/Rendering/Sombras/PasadaSombras.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `TipoLuzProyector tipoDe(int tipoLuz)` | Преобразует тип источника света из `LightData` (0 — направленный, 2 — прожектор, иное — точечный) в `TipoLuzProyector`. |
| `bool objetoEstaticoParaSombra(GameObject * obj,const Mesh * malla,bool tieneHuesos)` | Возвращает `true`, если объект можно считать статическим для теней: у него есть меш без костей и изменённой геометрии, нет аниматоров, его `RigidBody` не имеет положительной массы и ни у него, ни у его предков нет скриптов. |

### [`Rendering/Sombras/UniformsSombras.h`](../../FunshiEngineGL/src/Rendering/Sombras/UniformsSombras.h)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void configurarSamplers(ShaderProgram & shader)` | Активирует программу и назначает сэмплерам `uShadowMap<s>` блоки с 4 по 7, а `uShadowCube<s>` — блоки с 8 по 11. Location по слотам разрешаются один раз на программу. |
| `void subir(ShaderProgram & shader,const std::vector<ProyectorSombra> & proyectores)` | Активирует программу и загружает `uShadowCount`, а для каждого слота — матрицу, признак cubemap, индекс источника света, смещение, силу, размер текселя, тексель в мире, тангенс поля зрения, позицию источника света и дальность. Location по слотам разрешаются один раз на программу. |
| `void enlazarTexturas(Backend::IRenderBackend & backend,const std::vector<ProyectorSombra> & proyectores)` | Привязывает текстуру каждого проектора к его блоку: кубическую карту — к блоку 8 плюс слот, 2D — к блоку 4 плюс слот; пропускает проекторы без текстуры. |

### [`Rendering/Sombras/UniformsSombras.cpp`](../../FunshiEngineGL/src/Rendering/Sombras/UniformsSombras.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `int cantidadSlots(const std::vector<ProyectorSombra> & proyectores)` | Возвращает количество источников тени, ограниченное `kMaxProyectoresSombra`. |
| `void nombre(char * destino,std::size_t tam,const char * formato,int indice)` | Записывает в `destino` имя uniform, отформатированное с индексом. |

## Rendering/Terreno

Рендеринг компонентов `Terreno` с непрерывным уровнем детализации по расстоянию (CDLOD). `QuadtreeTerreno` выбирает на CPU узлы heightmap для отрисовки с их geomorphing, а `TerrenoRenderer` хранит на GPU heightmap, splatmap, маску дыр и текстуры слоёв каждого ландшафта, обновляет их по ревизии или по региону и рисует цветовую и теневую геометрию.

### [`Rendering/Terreno/QuadtreeTerreno.h`](../../FunshiEngineGL/src/Rendering/Terreno/QuadtreeTerreno.h)

#### `struct Rendering::Cdlod::NodoSeleccionado`

Узел квадродерева, выбранный для отрисовки: угол и сторона в ячейках карты высот, уровень детализации (0 — самый детальный) и отрисовываемый квадрант (-1 — узел целиком, от 0 до 3 — четверть).

#### `struct Rendering::Cdlod::ParametrosSeleccion`

Параметры выбора узлов: позиция камеры в локальном пространстве ландшафта, признак отсечения узлов по frustum, шесть плоскостей frustum и базовый диапазон первого уровня (0 — использовать безопасный минимум).

#### `class Rendering::Cdlod::QuadtreeTerreno`

CDLOD-квадродерево карты высот с разрешением 2^n + 1 без доступа к GPU. Хранит границы высот каждого узла по уровням, вычисляет дальность и участок геоморфинга каждого уровня и выбирает узлы (целиком или по квадрантам) для отрисовки в зависимости от расстояния до камеры и frustum.

| Функция | Описание |
|---|---|
| `bool construir(int resolucion,const std::vector<std::uint16_t> & alturas,float escalaAltura,float pasoX,float pasoZ)` | Строит quadtree по 16-битным высотам: вычисляет количество уровней, пределы высоты листьев и объединяет их в направлении верхних уровней. Возвращает `false`, если разрешение не равно 2^n + 1 с не менее чем `kCeldasGrilla` ячейками или если количество высот не совпадает. |
| `void actualizarRegion(int x0,int z0,int x1,int z1,const std::vector<std::uint16_t> & alturas)` | Пересчитывает границы высот листьев, касающихся заданного прямоугольника вершин, и их предков на всех уровнях. Ничего не делает, если квадродерево недействительно или высоты имеют неожиданный размер. |
| `bool valido() const` | Указывает, построено ли quadtree хотя бы с одним уровнем. |
| `int niveles() const` | Возвращает количество уровней детализации. |
| `int resolucion() const` | Возвращает разрешение heightmap, с которым он был построен. |
| `float rangoBaseMinimo() const` | Возвращает наименьшую базовую дальность, при которой уровни стыкуются: 3D-диагональ узла уровня 1 (включая полную высоту ландшафта) с запасом 5 %. Возвращает 1, если quadtree недопустимо. |
| `float rango(int nivel,float rangoBase) const` | Возвращает дальность уровня: наибольшее из `rangoBase` и минимальной базовой дальности, умноженное на 2^nivel. |
| `void morph(int nivel,float rangoBase,float & inicio,float & fin) const` | Вычисляет в `inicio` и `fin` расстояния участка geomorphing уровня: он заканчивается на его дальности и начинается на 66 % между дальностью предыдущего уровня и собственной; самый высокий уровень получает недостижимые расстояния. |
| `void seleccionar(const ParametrosSeleccion & parametros,std::vector<NodoSeleccionado> & salida) const` | Очищает `salida` и заполняет её, обходя дерево от корневых узлов, узлами или квадрантами для отрисовки в соответствии с параметрами. Ничего не добавляет, если quadtree недопустимо. |
| `void cajaNodo(int nivel,int x0,int z0,glm::vec3 & minimo,glm::vec3 & maximo) const` | Вычисляет выровненный ограничивающий параллелепипед в локальном пространстве для узла заданного уровня, начинающегося в ячейке (`x0`, `z0`), с минимальной и максимальной высотой узла. |
| `static void extraerPlanos(const glm::mat4 & clipDesdeLocal,glm::vec4 planos[6])` | Извлекает шесть нормализованных плоскостей frustum в локальном пространстве из матрицы проекция × вид × модель; точка находится внутри, если `ax + by + cz + d >= 0`. |
| `int nodosPorLado(int nivel) const` | Возвращает количество узлов на сторону уровня. |
| `int tamanoNodo(int nivel) const` | Возвращает сторону узла уровня в ячейках: `kCeldasGrilla`, умноженное на 2^уровень. |
| `void calcularHoja(int ix,int iz,const std::vector<std::uint16_t> & alturas)` | Обходит высоты листа (`ix`, `iz`), включая его границы, и сохраняет его минимальную и максимальную высоты, масштабированные в мировые единицы. |
| `void combinar(int nivel,int ix,int iz)` | Вычисляет пределы высоты узла заданного уровня как минимум и максимум его четырёх дочерних узлов. |
| `void seleccionarNodo(const ParametrosSeleccion & p,float rangoBase,int nivel,int ix,int iz,std::vector<NodoSeleccionado> & salida) const` | Рекурсивно отбирает узел: отбрасывает его, если он вне frustum, добавляет целиком, если это лист или камера не достигает диапазона нижнего уровня, а иначе спускается к достигнутым потомкам и добавляет как квадранты родителя видимых потомков вне этого диапазона. |
| `bool enFrustum(const ParametrosSeleccion & p,int nivel,int x0,int z0) const` | Указывает, находится ли бокс узла хотя бы частично внутри frustum, проверяя самую внутреннюю вершину относительно каждой плоскости; возвращает `true`, если frustum не используется. |
| `bool tocaEsfera(int nivel,int x0,int z0,const glm::vec3 & centro,float radio) const` | Указывает, пересекается ли ограничивающий объём узла со сферой с `centro` и `radio`. |

#### `struct Rendering::Cdlod::QuadtreeTerreno::Limites`

Минимальная и максимальная высота узла квадродерева в мировых единицах.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void construirGrilla(std::vector<float> & posiciones,std::vector<unsigned int> & indices)` | Генерирует сетку, общую для всех узлов: (`kCeldasGrilla` + 1)² вершин (x, 0, z) в [0, 1] и их треугольники с диагональю от (x, z) к (x + 1, z + 1), с индексами, сгруппированными по квадрантам. |
| `void rangoCuadrante(int cuadrante,unsigned int & inicio,unsigned int & cantidad)` | Возвращает в `inicio` и `cantidad` диапазон индексов сетки для квадранта от 0 до 3 или всю сетку для любого другого значения. |

### [`Rendering/Terreno/QuadtreeTerreno.cpp`](../../FunshiEngineGL/src/Rendering/Terreno/QuadtreeTerreno.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool esPotenciaDeDos(int n)` | Указывает, является ли `n` положительной степенью двойки. |

### [`Rendering/Terreno/TerrenoRenderer.h`](../../FunshiEngineGL/src/Rendering/Terreno/TerrenoRenderer.h)

#### `class Rendering::TerrenoRenderer`

Отрисовывает компоненты `Terreno` с помощью CDLOD. Для каждого ландшафта хранит в GPU карту высот R16, слоистую текстуру splatmap RGBA8, маску дыр, массивы текстур и нормалей слоёв и таблицу данных слоёв вместе с его квадродеревом на CPU; обновляет их только при изменении соответствующей ревизии и использует освещение, тени и туман `MeshRenderer`.

| Функция | Описание |
|---|---|
| `TerrenoRenderer()` | Конструктор по умолчанию: без бэкенда, без shader и загруженных ландшафтов. |
| `~TerrenoRenderer()` | Деструктор: вызывает `clearCache()` для освобождения ресурсов GPU ландшафтов и меша сетки. |
| `TerrenoRenderer(const TerrenoRenderer &) = delete` | Копирующий конструктор удалён: `TerrenoRenderer` не копируется. |
| `TerrenoRenderer & operator =(const TerrenoRenderer &) = delete` | Удалённый оператор копирующего присваивания: `TerrenoRenderer` нельзя копировать. |
| `void setBackend(Backend::IRenderBackend & backend)` | Устанавливает backend рендеринга, с помощью которого создаются текстуры и меши и выполняется отрисовка. |
| `void setGestorShaders(GestorShaders * gestor)` | Устанавливает менеджер, из которого получаются shader-ы `terreno` и `terreno_profundidad`. |
| `void setTextureManager(TextureManager * manager)` | Устанавливает менеджер текстур, с помощью которого загружаются изображения слоёв. |
| `void iniciarFrame()` | Увеличивает счётчик кадров и освобождает GPU-ресурсы ландшафтов, которые не отрисовывались более 120 кадров. Должен вызываться один раз за кадр перед отрисовкой. |
| `bool dibujar(const Terreno & terreno,const float modelo[16],const float view[16],const float projection[16],MeshRenderer & entorno)` | Синхронизирует GPU с ландшафтом, выбирает узлы CDLOD, видимые с камеры, применяет окружение `MeshRenderer` (освещение на узел, если требуется), текстуры и кисть и рисует каждый узел или квадрант с общей сеткой. Возвращает `false`, если нет данных, шейдера или ресурсов GPU. При инстансинге в бэкенде и без освещения по узлам подряд идущие узлы с одинаковым диапазоном индексов идут одной инстанцированной отрисовкой (`dibujarNodosInstanciados`); иначе по одному. |
| `bool dibujarProfundidad(const Terreno & terreno,const float modelo[16],const glm::mat4 & matrizLuz,const glm::vec3 & camaraMundo,bool esCubo,const glm::vec3 & posicionLuz,float alcance)` | Рисует глубину ландшафта в привязанную карту теней шейдером `terreno_profundidad`, выбирая узлы по камере представления и frustum `matrizLuz`; в кубах точечного света записывает отношение расстояния к дальности. Возвращает `false`, если отсутствует шейдер или данные. При инстансинге в бэкенде группирует узлы так же, как `dibujar`. |
| `void setPincel(const Terreno * terreno,const glm::vec3 & centroLocal,float radio,const glm::vec3 & color)` | Устанавливает кольцо кисти редактора, рисуемое на указанном ландшафте, с центром в локальном пространстве, радиусом (0 скрывает его) и цветом. |
| `std::size_t nodosDibujados() const` | Возвращает количество узлов, выбранных при последнем вызове `dibujar`. |
| `void clearCache()` | Освобождает ресурсы GPU всех ландшафтов, кэшированные изображения слоёв, список неудачно загруженных текстур и сетку грида. |
| `bool inicializar()` | Получает shader `terreno` и создаёт меш сетки CDLOD, если они ещё не существуют. Возвращает `false`, если отсутствует бэкенд или менеджер shader либо shader не удалось получить; этот случай регистрируется и не повторяется. |
| `GpuTerreno * sincronizar(const Terreno & terreno)` | Обновляет копию ландшафта на GPU в соответствии с его ревизиями высот, покраски, слоёв и дыр, загружая по возможности только изменённый регион и перестраивая quadtree при изменении высот целиком. Возвращает запись GPU или `nullptr`, если heightmap нет или quadtree не удалось построить. |
| `void subirRegion(GpuTerreno & gpu,const Terreno & terreno,MapaTerreno mapa,const RegionTerreno & region)` | Загружает на GPU только изменённый прямоугольник указанной карты: высоты (и обновляет quadtree), покраску (преобразованную к разрешению splatmap с запасом в один тексель) или дыры (ячейки с вершиной в регионе). |
| `void subirPintura(GpuTerreno & gpu,const Terreno & terreno)` | Загружает весь splatmap в многослойную 2D-текстуру RGBA8 с одним слоем на каждую группу из четырёх каналов, пересоздавая её при изменении разрешения или количества групп. Ничего не делает, если размер данных несогласован. |
| `void subirPinturaRegion(GpuTerreno & gpu,const Terreno & terreno,int x0,int z0,int x1,int z1)` | Загружает в каждый слой текстуры splatmap прямоугольник текселей [`x0`, `x1`] x [`z0`, `z1`]. |
| `void subirCapas(GpuTerreno & gpu,const Terreno & terreno)` | Пересоздаёт массивы диффузных текстур и текстур нормалей слоёв (без повторения путей, передискретизированные до стороны наибольшей вплоть до 2048 и с mipmap) и таблицу слоёв из 3 строк RGBA8 с цветом, индексом текстуры, размером, индексом и силой нормали и защитой от повторений. |
| `std::shared_ptr<const Image> imagenCapa(const std::string & ruta)` | Возвращает изображение текстуры слоя по этому пути, кэшированное по пути. Возвращает `nullptr`, если путь пуст, менеджера текстур нет или загрузка не удалась (путь помечается как сбойный, а ошибка регистрируется). |
| `void dibujarNodosInstanciados(ShaderProgram & s,const Cdlod::QuadtreeTerreno & quadtree,const std::vector<Cdlod::NodoSeleccionado> & nodos,float rangoBase)` | Рисует узлы текущей программой: разбивает последовательность по диапазону индексов через `agruparTramosIguales` и рисует каждый отрезок из двух и более узлов одной инстанцированной отрисовкой, с `uNodo` в столбце 0 и `uMorph` в столбце 1 матрицы каждой копии; одиночный узел идёт через uniform-переменные. Копии растеризуются в порядке `nodos`, `uInstanciado` остаётся равным 0. |

### [`Rendering/Terreno/TerrenoRendererCapas.cpp`](../../FunshiEngineGL/src/Rendering/Terreno/TerrenoRendererCapas.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::vector<std::uint8_t> grupo(const funshi::assets::DatosTerrenoAsset & datos,int g,int x0,int z0,int x1,int z1)` | Извлекает из splatmap каналы с 4g по 4g+3 прямоугольника [`x0`, `x1`] x [`z0`, `z1`] в виде непрерывных пикселей RGBA. |
| `std::vector<std::uint8_t> remuestrear(const Image & img,int lado)` | Передискретизирует RGBA-изображение с билинейной интерполяцией до размера `lado` x `lado`, повторяя края мозаикой; если изображение уже имеет этот размер, копирует его как есть. |

### [`Rendering/Terreno/TerrenoRendererDetalle.h`](../../FunshiEngineGL/src/Rendering/Terreno/TerrenoRendererDetalle.h)

#### `struct Rendering::TerrenoRenderer::GpuTerreno`

GPU-ресурсы ландшафта: текстуры высот, дыр и таблицы слоёв, массивы splatmap, текстур и нормалей слоёв, разрешения, загруженные ревизии каждой карты, последний отрисованный кадр и CDLOD-квадродерево.

| Функция | Описание |
|---|---|
| `~GpuTerreno()` | Деструктор: уничтожает в backend допустимые 2D-текстуры и массивы текстур ландшафта. |
| `void subir(Backend::Handle & textura,const Backend::Image2D & img)` | Создаёт 2D-текстуру с изображением, если handle недопустим, или обновляет её содержимое, если она уже существует. |

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline Image2D imagen(int ancho,int alto,const void * pixels,TextureFormat formato,TextureFilter filtro)` | Формирует описание `Image2D` с заданными размером, пикселями, форматом и фильтром и обрезанными краями (`clampToEdge`). |
| `template<typename T> std::vector<T> recorte(const std::vector<T> & origen,int lado,int componentes,int x0,int z0,int ancho,int alto)` | Копирует в новый вектор прямоугольник `ancho` x `alto` пикселей, начинающийся в (`x0`, `z0`), из изображения с `lado` пикселями на строку и `componentes` значениями на пиксель. |

## Rendering/Texturas

GPU-аналог изображений движка. `TextureGL` загружает CPU-изображение `Image` как 2D-текстуру через внедрённый backend рендеринга и освобождает её при уничтожении; рендерер кеширует её по идентичности изображения.

### [`Rendering/Texturas/TextureGL.h`](../../FunshiEngineGL/src/Rendering/Texturas/TextureGL.h)

#### `class TextureGL`

2D-текстура в GPU, владеющая по RAII непрозрачным handle `Rendering::Backend::IRenderBackend`, созданным из `Image` RGBA8 с настраиваемыми фильтром, режимом края и mipmap. Не копируется, но перемещается; рендерер кэширует её по идентичности изображения.

| Функция | Описание |
|---|---|
| `void destroy()` | Уничтожает текстуру в бэкенде, если она существует, делает хэндл недействительным и устанавливает ширину и высоту в 0. |
| `explicit TextureGL(Rendering::Backend::IRenderBackend & backend)` | Создаёт пустую (не загруженную) текстуру, связанную с указанным бэкендом. |
| `~TextureGL()` | Уничтожает GPU-текстуру, если она была загружена. |
| `TextureGL(const TextureGL &) = delete` | Копирующий конструктор удалён: `TextureGL` не копируется. |
| `TextureGL & operator =(const TextureGL &) = delete` | Удалённый оператор копирующего присваивания: `TextureGL` нельзя копировать. |
| `TextureGL(TextureGL && other)` | Перемещающий конструктор: забирает бэкенд, handle и размеры у `other` и оставляет его без текстуры. |
| `TextureGL & operator =(TextureGL && other)` | Перемещающее присваивание: уничтожает собственную текстуру, забирает бэкенд, handle и размеры у `other` и оставляет его без текстуры. |
| `void upload(const Image & image,Rendering::Backend::TextureFilter filter=Rendering::Backend::TextureFilter::Linear,bool clampToEdge=false,bool generateMipmaps=false)` | Заменяет текущую текстуру, создавая новую в backend с пикселями `image`, указанными фильтром, режимом края (`clampToEdge`) и генерацией mipmap. Ничего не делает, если изображение пустое; если backend даёт сбой, текстура остаётся незагруженной. |
| `bool isUploaded() const` | Возвращает `true`, если на GPU есть допустимая текстура. |
| `int getWidth() const` | Возвращает ширину загруженной текстуры или 0. |
| `int getHeight() const` | Возвращает высоту загруженной текстуры или 0. |
| `void bindUnit(int unit) const` | Привязывает текстуру к текстурному блоку `unit` через бэкенд; ничего не делает, если она не загружена. |

## Rendering/UI

Рендеринг Canvas интерфейса в режимах «Камера» и «Мир» внутри 3D-сцены. Преобразует на CPU уже размещённые виджеты в текстурированные треугольники на плоскости, генерирует атлас глифов SDF из шрифта TTF и рисует геометрию пакетами GPU, которые повторно загружаются только при её изменении.

### [`Rendering/UI/AtlasFuente.h`](../../FunshiEngineGL/src/Rendering/UI/AtlasFuente.h)

#### `class AtlasFuente`

Атлас глифов TTF-шрифта с полем расстояний со знаком (SDF), генерируемый на CPU с одним байтом на пиксель и метриками каждого глифа. Используется текстом Canvas в режимах «Камера» и «Мир», который остаётся чётким на любом расстоянии; отрисовывающая сторона загружает изображение в GPU только один раз.

| Функция | Описание |
|---|---|
| `bool cargar(const std::string & rutaTtf,float tamanoBase=48.0f,int margen=8)` | Читает TTF-файл `rutaTtf` и строит атлас с помощью `cargarDesdeMemoria`. Возвращает `false`, если файл не удаётся прочитать или он не является допустимым шрифтом. |
| `bool cargarDesdeMemoria(const std::vector<unsigned char> & ttf,float tamanoBase=48.0f,int margen=8)` | Строит атлас по байтам TTF-шрифта: генерирует SDF для каждой кодовой точки из `codigosDelAtlas`, присутствующей в шрифте, с базовым размером (минимум 8) и отступом (минимум 1), размещает их строками на изображении фиксированной ширины и высоты, равной степени двойки, и вычисляет текстурные координаты. Возвращает `false`, если данные пусты или не являются шрифтом. |
| `bool valido() const` | Указывает, есть ли у атласа сгенерированные пиксели. |
| `const Glifo * glifo(std::uint32_t codigo) const` | Возвращает глиф для указанного кода Unicode или, если в шрифте его нет, глиф `'?'`; возвращает `nullptr`, если нет и его. |
| `float tamanoBase() const` | Возвращает высоту строки в пикселях, с которой был сгенерирован атлас. |
| `float ascenso() const` | Возвращает расстояние в пикселях от верха строки до базовой линии. |
| `int ancho() const` | Возвращает ширину изображения атласа в пикселях. |
| `int alto() const` | Возвращает высоту изображения атласа в пикселях. |
| `const std::vector<unsigned char> & pixeles() const` | Возвращает пиксели изображения атласа, по одному байту расстояния на пиксель. |
| `std::vector<std::uint32_t> codigos() const` | Возвращает коды Unicode, присутствующие в атласе, упорядоченные по возрастанию. |
| `float anchoTexto(const std::string & textoUtf8,float tamano) const` | Возвращает ширину в пикселях первой строки UTF-8-текста, отрисованного размером `tamano`, суммируя продвижения его масштабированных глифов. |
| `static std::uint32_t siguienteCodigo(const std::string & texto,std::size_t & i)` | Декодирует следующую кодовую точку Unicode из текста UTF-8 начиная с позиции `i` и продвигает `i`; возвращает U+FFFD при недопустимом начальном байте, усечённой последовательности или неверном байте продолжения. |

#### `struct AtlasFuente::Glifo`

Метрики глифа в пикселях базового размера: продвижение пера, ограничивающий прямоугольник относительно базовой линии с осью Y вниз (включая отступ SDF), текстурные координаты в атласе и признак видимости (у пробелов нет пикселей).

### [`Rendering/UI/AtlasFuente.cpp`](../../FunshiEngineGL/src/Rendering/UI/AtlasFuente.cpp)

#### `struct AtlasFuente::cargarDesdeMemoria::Mapa`

Локальная структура `cargarDesdeMemoria` со сгенерированным SDF глифа: кодовая точка Unicode, размер, смещения и указатель на пиксели, возвращённые stb_truetype.

#### `struct AtlasFuente::cargarDesdeMemoria::Lugar`

Локальная структура `cargarDesdeMemoria` с позицией (x, y) глифа в пикселях внутри изображения атласа.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::vector<std::uint32_t> codigosDelAtlas()` | Возвращает список кодов Unicode, включаемых в атлас: печатные ASCII (0x20–0x7E), Latin-1 (0xA0–0xFF) и некоторые типографские знаки (кавычки, тире, многоточие, маркер списка и евро). |

### [`Rendering/UI/CanvasRenderer3D.h`](../../FunshiEngineGL/src/Rendering/UI/CanvasRenderer3D.h)

#### `class Rendering::CanvasRenderer3D`

Рендерер Canvas в режимах «Камера» и «Мир» внутри 3D-сцены. Загружает геометрию `GeometriaCanvas` в пакеты бэкенда в формате частиц, по одному на участок, сохраняет пакеты каждого Canvas между кадрами и обновляет их только при изменении; отрисовывает с альфа-смешиванием и тестом глубины без записи глубины, используя shader `ui3d`.

| Функция | Описание |
|---|---|
| `CanvasRenderer3D()` | Конструктор по умолчанию. |
| `~CanvasRenderer3D()` | Деструктор: освобождает все ресурсы GPU, вызывая `destruir`. |
| `CanvasRenderer3D(const CanvasRenderer3D &) = delete` | Копирующий конструктор удалён: `CanvasRenderer3D` не копируется. |
| `CanvasRenderer3D & operator =(const CanvasRenderer3D &) = delete` | Удалённый оператор копирующего присваивания: `CanvasRenderer3D` нельзя копировать. |
| `void setBackend(Backend::IRenderBackend & backend)` | Назначает backend рендеринга, с помощью которого создаются, обновляются и рисуются пакеты и текстуры. |
| `void setGestorShaders(GestorShaders * gestor)` | Назначает менеджер shader-ов, из которого получается shader `ui3d`. |
| `void setTextureManager(TextureManager * manager)` | Назначает менеджер текстур, из которого загружаются изображения виджетов. |
| `const AtlasFuente * atlas()` | Возвращает текстовый атлас, который строится при первом обращении со шрифтом Noto Sans движка; возвращает `nullptr`, если шрифт не найден или атлас не удалось сгенерировать. |
| `void dibujar(const void * clave,const void * vista,const std::vector<GeometriaCanvas::Tramo> & tramos,const float view[16],const float projection[16])` | Рисует сегменты Canvas, идентифицируемого парой (`clave`, `vista`): повторно использует или создаёт пакет на сегмент, повторно загружает только изменившиеся, освобождает лишние и рисует каждый сегмент в режиме цвета, изображения или текста, привязывая соответствующую текстуру. Изменяет состояние смешивания и записи глубины и восстанавливает его по окончании. |
| `void finFrame()` | Закрывает кадр: освобождает пакеты Canvas, которые не отрисовывались более `kFramesSinUso` кадров, и увеличивает счётчик кадров. |
| `void limpiarEscena()` | Освобождает пакеты всех Canvas и очищает кэш изображений и список сбойных изображений, сохраняя shader и атлас шрифта. |
| `void destruir()` | Освобождает все пакеты, кэш изображений, текстуру атласа и шейдер. |
| `bool inicializar()` | Получает shader `ui3d` из менеджера shader при первом обращении. Возвращает `true`, если shader доступен, и `false`, если отсутствует бэкенд или менеджер либо получение не удалось; в этом случае повторных попыток не делает. |
| `bool enlazarImagen(const std::string & ruta)` | Загружает изображение `ruta` менеджером текстур, при первом обращении загружает его на GPU (с кэшированием по экземпляру изображения) и привязывает к блоку 0. Возвращает `false`, если путь пуст, отсутствуют зависимости или загрузка не удалась; неудачно загруженное изображение повторно не загружается. |
| `bool enlazarAtlas()` | При первом вызове создаёт в бэкенде текстуру R8 атласа текста и привязывает её к блоку 0. Возвращает `false`, если нет атласа, нет бэкенда или текстуру не удалось создать. |
| `void liberar(Entrada & entrada)` | Уничтожает в бэкенде пакеты указанной записи и очищает её список. |

#### `struct Rendering::CanvasRenderer3D::Lote`

GPU-пакет участка: handle бэкенда, количество вершин и копия загруженных данных, используемая для обнаружения изменений.

#### `struct Rendering::CanvasRenderer3D::Entrada`

Пакеты Canvas вместе с номером последнего кадра, в котором он был отрисован.

### [`Rendering/UI/GeometriaCanvas.h`](../../FunshiEngineGL/src/Rendering/UI/GeometriaCanvas.h)

#### `enum GeometriaCanvas::TipoTramo`

Состояние отрисовки участка геометрии Canvas: `Color` (сплошной цвет), `Imagen` (текстура из файла) или `Texto` (атлас глифов).

#### `struct GeometriaCanvas::Tramo`

Последовательность треугольников Canvas, отрисовываемых подряд с одинаковым состоянием: тип участка, путь к изображению (только для `Imagen`) и вершины из 9 float (позиция, текстурные координаты и цвет RGBA).

| Функция | Описание |
|---|---|
| `std::size_t cantidadVertices() const` | Возвращает количество вершин участка (float, делённые на 9). |

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::vector<Tramo> construir(const LienzoUI & lienzo,const SistemaUI * sistema,const PlanoCanvas & plano,const AtlasFuente * atlas)` | Строит сегменты геометрии холста, layout которого уже вычислен, на заданной плоскости: панели в виде прямоугольников, изображения, надписи и кнопки с цветом в зависимости от состояния мыши, которое предоставляет `sistema` (может быть null). Без допустимого атласа текст не генерируется; возвращает пустой список, если плоскость недопустима. |
| `std::vector<std::string> lineas(const std::string & texto,float tamano,float anchoMaximo,const AtlasFuente & atlas)` | Разбивает текст на строки по переводам строки и, если `anchoMaximo` положительно, переносит каждый абзац по словам, чтобы не превышать эту ширину; слово длиннее ширины остаётся на своей строке в одиночку. |

### [`Rendering/UI/GeometriaCanvas.cpp`](../../FunshiEngineGL/src/Rendering/UI/GeometriaCanvas.cpp)

#### `class GeometriaCanvas::(анонимное)::Constructor`

Внутренний накопитель участков геометрии: добавляет квады к последнему участку, если у него тот же тип и текстура, или открывает новый, проецируя пиксельные координаты Canvas на его плоскость.

| Функция | Описание |
|---|---|
| `explicit Constructor(const PlanoCanvas & plano)` | Конструктор: сохраняет ссылку на плоскость Canvas, на которую проецируются квады. |
| `void tramo(TipoTramo tipo,const std::string & ruta=std::string ())` | Открывает новый отрезок с указанными типом и путём к текстуре, если только последний отрезок уже не имеет тех же типа и пути. |
| `void quad(float x0,float y0,float x1,float y1,float u0,float v0,float u1,float v1,const ColorUI & c)` | Добавляет в текущий участок два треугольника прямоугольника (`x0`, `y0`)–(`x1`, `y1`) в пикселях Canvas, спроецированного на плоскость, с заданными текстурными координатами и цветом `c`. Игнорирует пустые прямоугольники или полностью прозрачные цвета. |
| `std::vector<Tramo> tomar()` | Удаляет отрезки без вершин и возвращает накопленный список отрезков, перемещая его из построителя. |
| `void vertice(const glm::vec3 & p,float u,float v,const ColorUI & c)` | Добавляет к текущему отрезку вершину из 9 float: позиция, текстурные координаты и цвет RGBA. |

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `ColorUI multiplicarAlfa(ColorUI c)` | Возвращает копию цвета с четырьмя компонентами RGBA, ограниченными диапазоном [0, 1]. |
| `void texto(Constructor & c,const AtlasFuente & atlas,const WidgetUI & w,const RectUI & r,bool esBoton)` | Генерирует текстовые квады виджета на атласе: разбивает текст на строки с необязательным переносом по ширине, выравнивает блок в прямоугольнике в зависимости от типа (кнопка или метка), горизонтального выравнивания и вертикального центрирования и добавляет по одному кваду на каждый видимый глиф в отрезке текста. |
| `void imagen(Constructor & c,const std::string & ruta,const RectUI & r,const ColorUI & color)` | Добавляет в участок изображения с указанным путём quad, покрывающий прямоугольник, с вертикально инвертированными текстурными координатами и заданным цветом. |
| `void rectangulo(Constructor & c,const RectUI & r,const ColorUI & color)` | Добавляет в участок сплошного цвета quad, покрывающий прямоугольник, с заданным цветом. |
