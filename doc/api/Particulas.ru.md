# Справочник API — Particulas

[Español](Particulas.md) · [English](Particulas.en.md) · [Português](Particulas.pt.md) · **Русский** · [Deutsch](Particulas.de.md) · [日本語](Particulas.ja.md)

Система частиц на CPU без зависимостей от OpenGL: параметры испускания, состояние каждой частицы, симуляция с ограниченным бюджетом и генерация геометрии четырёхугольников для рендерера. Включает профили эффектов с кривыми размера и цвета, атласом кадров и их чтением и записью в JSON.

Каждый файл `FunshiEngineGL/src/` приводится со своими классами, структурами, объединениями и перечислениями; под каждым типом — таблица со всеми его функциями-членами. Функции, не принадлежащие типу (свободные, уровня пространства имён или внутренние для файла), перечислены в конце каждого файла.

## [`Particulas/ParametrosEmisor.h`](../../FunshiEngineGL/src/Particulas/ParametrosEmisor.h)

### `struct ParametrosEmisor`

Редактируемые параметры излучателя частиц: количество в секунду, диапазоны времени жизни, скорости и размера, начальный цвет, направление и раствор конуса испускания, гравитация, трение и начальный поворот с его скоростью. `SistemaParticulas` читает их при испускании и копирует в каждую частицу необходимые ей значения.

## [`Particulas/Particula.h`](../../FunshiEngineGL/src/Particulas/Particula.h)

### `struct Particula`

Состояние живой частицы: позиция, скорость, гравитация, цвет, оставшееся и полное время жизни, базовый и эффективный размер, трение, поворот и его скорость, общий профиль эффекта, необязательная текстура, заменяющая текстуру профиля, и начальный кадр атласа. Симулируется `SistemaParticulas` и отрисовывается рендерером.

| Функция | Описание |
|---|---|
| `bool viva() const` | Возвращает `true`, если у частицы осталось время жизни. |
| `float fraccionVida() const` | Возвращает прошедшую долю времени жизни, от 0 при рождении до 1 при смерти; возвращает 1, если максимальное время жизни не положительно. |

## [`Particulas/ParticulasBuilder.h`](../../FunshiEngineGL/src/Particulas/ParticulasBuilder.h)

### `class ParticulasBuilder`

Генератор геометрии частиц на CPU: разворачивает каждую частицу в четырёхугольник из двух треугольников (6 вершин без индексов) с применёнными размером и поворотом, где каждая вершина содержит позицию, UV и цвет RGBA в 9 float. Предоставляет stride и смещения атрибутов для настройки VAO.

| Функция | Описание |
|---|---|
| `static std::size_t stride()` | Возвращает размер вершины в байтах (9 float). |
| `static std::size_t offsetPosicion()` | Возвращает смещение в байтах позиции внутри вершины (0). |
| `static std::size_t offsetUv()` | Возвращает смещение в байтах UV-координат внутри вершины (3 float). |
| `static std::size_t offsetColor()` | Возвращает смещение в байтах цвета внутри вершины (5 float). |
| `void limpiar()` | Отбрасывает накопленные вершины, сохраняя зарезервированную ёмкость, и обнуляет счётчик частиц. |
| `void agregarParticula(const Particula & particula,const float uv[4])` | Добавляет четырёхугольник частицы, развёрнутый в плоскости XY, с текстурной областью `uv` (u0, v0, u1, v1). |
| `void agregarParticula(const Particula & particula,const float uv[4],const float cameraRight[3],const float cameraUp[3])` | Добавляет четырёхугольник частицы, ориентированный на камеру: разворачивает и поворачивает каждый угол по осям `cameraRight` и `cameraUp` (XY, если они нулевые), назначает UV в пределах области `uv` и цвет частицы. |
| `bool vacio() const` | Возвращает `true`, если накопленных вершин нет. |
| `std::size_t cantidadVertices() const` | Возвращает количество накопленных вершин. |
| `std::size_t cantidadParticulas() const` | Возвращает количество добавленных частиц. |
| `const float * vertices() const` | Возвращает указатель на накопленные вершины или `nullptr`, если их нет. |
| `std::size_t bytes() const` | Возвращает размер накопленных вершин в байтах. |

## [`Particulas/Perfil/EscritorPerfil.h`](../../FunshiEngineGL/src/Particulas/Perfil/EscritorPerfil.h)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool guardarPerfilAJson(const std::string & rutaAbsoluta,const PerfilParticula & perfil,std::string & error)` | Проверяет профиль (положительное минимальное время жизни, минимумы не больше максимумов, неотрицательное трение) и записывает его как JSON в `rutaAbsoluta`, при необходимости создавая папку; записывает только непустые необязательные поля и переводит вращения в градусы. Возвращает `false` и описывает причину в `error`, если проверка или запись не удались. |

## [`Particulas/Perfil/LectorPerfil.h`](../../FunshiEngineGL/src/Particulas/Perfil/LectorPerfil.h)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool cargarPerfilDesdeJson(const std::string & rutaAbsoluta,PerfilParticula & out,std::string & error)` | Загружает профиль эффекта из файла JSON, проверяя типы и диапазоны каждого поля (время жизни, скорость, ускорение, трение, кривые размера и цвета, смешивание, повороты в градусах, атлас от 1 до 64 кадров на сторону, режим атласа и кадры в секунду). Записывает в `out`, только если весь файл корректен; иначе возвращает `false` с причиной в `error`. |

## [`Particulas/Perfil/LectorPerfil.cpp`](../../FunshiEngineGL/src/Particulas/Perfil/LectorPerfil.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool leerNumeros(const nlohmann::json & objeto,const char * campo,std::size_t cantidad,std::vector<float> & salida,std::string & error)` | Считывает из объекта JSON поле `campo` как массив JSON ровно из `cantidad` чисел в `salida`. Возвращает `true`, если поле не существует, и `false` с причиной в `error`, если оно не имеет ожидаемой формы. |

## [`Particulas/Perfil/PerfilParticula.h`](../../FunshiEngineGL/src/Particulas/Perfil/PerfilParticula.h)

### `struct PerfilParticula`

Профиль эффекта частиц: текстура, диапазоны времени жизни и скорости, ускорение, трение, кривые множителя размера и цвета RGBA в зависимости от доли времени жизни, аддитивное или альфа-смешивание, диапазоны случайного вращения и атлас кадров с режимом их выбора. Совместно используется излучателем и его частицами.

| Функция | Описание |
|---|---|
| `int cuadros() const` | Возвращает количество кадров атласа (столбцы, умноженные на строки). |
| `int cuadroEn(float fraccion,float edad,int cuadroInicial) const` | Возвращает кадр атласа для частицы в зависимости от режима: пропорционально `fraccion` в `Vida`, `cuadroInicial` в `Azar` или `cuadroInicial` плюс `edad`, умноженный на `cuadrosPorSegundo`, по модулю в `Bucle`. Возвращает 0, если в атласе только один кадр. |
| `void regionCuadro(int cuadro,float uv[4]) const` | Записывает в `uv` область (u0, v0, u1, v1) кадра внутри текстуры, обходя атлас по строкам от верхнего левого угла, с v, возрастающим вверх. |
| `bool tieneCurvas() const` | Возвращает `true`, если у профиля есть кривая размеров или цветов. |
| `float multiplicadorTamano(float f) const` | Возвращает множитель размера в доле жизни `f`, линейно интерполированный между точками кривой; возвращает 1, если кривой нет. |
| `void colorEn(float f,float salida[4]) const` | Записывает в `salida` цвет RGBA для доли времени жизни `f`, линейно интерполированный между точками кривой; при отсутствии кривой записывает непрозрачный белый. |

### `enum PerfilParticula::ModoAtlas`

Способ выбора кадра атласа каждой частицей: `Vida` (проходит все кадры за время жизни), `Azar` (один фиксированный кадр, выбранный при рождении) или `Bucle` (начинает со случайного кадра и продвигается с частотой `cuadrosPorSegundo`).

## [`Particulas/SistemaParticulas.h`](../../FunshiEngineGL/src/Particulas/SistemaParticulas.h)

### `class SistemaParticulas`

Симуляция частиц на CPU с ограниченным бюджетом живых частиц: испускает частицы из точки с параметрами излучателя и необязательным профилем, интегрирует трение, гравитацию и вращение, применяет кривые профиля и удаляет умершие частицы. При заполнении бюджета отбрасывает самую старую; использует `std::mt19937` с настраиваемым seed для воспроизводимых результатов.

| Функция | Описание |
|---|---|
| `explicit SistemaParticulas(std::size_t presupuesto=kPresupuestoPorDefecto)` | Создаёт пустую систему с указанным бюджетом (по умолчанию 4000) и генератором случайных чисел с seed 12345. |
| `void emitir(const ParametrosEmisor & parametros,const float origen[3],const std::shared_ptr<const PerfilParticula> & perfil=nullptr,const std::string & texturaOverride=std::string ())` | Создаёт частицу в `origen` со случайными временем жизни, размером, скоростью и направлением в пределах диапазонов и конуса эмиттера; если есть профиль, применяет первую точку его кривых и добавляет случайные поворот и кадр атласа. Если бюджет заполнен, отбрасывает самую старую; ничего не делает, если бюджет равен 0. |
| `void actualizar(float deltaTime)` | Продвигает симуляцию на `deltaTime` секунд: уменьшает время жизни, применяет трение и гравитацию, интегрирует позицию и поворот, обновляет размер и цвет согласно профилю и удаляет умершие частицы. Ничего не делает, если `deltaTime` не положительно. |
| `void limpiar()` | Удаляет все частицы. |
| `const std::deque<Particula> & particulas() const` | Возвращает коллекцию живых частиц, от самой старой к самой новой. |
| `std::size_t cantidad() const` | Возвращает количество живых частиц. |
| `std::size_t presupuesto() const` | Возвращает максимальный бюджет живых частиц. |
| `void fijarPresupuesto(std::size_t nuevo)` | Изменяет бюджет и отбрасывает самые старые частицы, пока он не перестанет превышаться. |
| `void fijarSemilla(std::uint32_t semilla)` | Перезапускает генератор случайных чисел с указанным seed. |
| `float uniforme(float minimo,float maximo)` | Возвращает случайное число в [`minimo`, `maximo`), деля вывод генератора на его максимум плюс один; возвращает `minimo`, не используя генератор, если диапазон пуст. |
| `void direccionAleatoria(const float direccion[3],float dispersion,float salida[3])` | Записывает в `salida` случайное направление внутри конуса вокруг `direccion` с максимальным раствором 90 градусов, умноженным на `dispersion`, и равномерным по площади распределением; если `direccion` нулевое, выбирает случайную точку на единичной сфере. |

## [`Particulas/SistemaParticulas.cpp`](../../FunshiEngineGL/src/Particulas/SistemaParticulas.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void productoVectorial(const float a[3],const float b[3],float salida[3])` | Вычисляет векторное произведение `a` и `b` и записывает его в `salida`. |
| `float norma(const float v[3])` | Возвращает евклидову норму трёхкомпонентного вектора. |
| `void normalizar(float v[3])` | Нормализует вектор на месте; если его норма почти нулевая, оставляет его без изменений. |
