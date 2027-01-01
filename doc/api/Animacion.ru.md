# Справочник API — Animacion

[Español](Animacion.md) · [English](Animacion.en.md) · [Português](Animacion.pt.md) · **Русский** · [Deutsch](Animacion.de.md) · [日本語](Animacion.ja.md)

Логика анимации движка без зависимостей от OpenGL и ImGui: клипы ключевых кадров `Transform` с загрузкой и сохранением в JSON, данные и вычисление на CPU скелетов со скиннингом и графы состояний анимации с машиной состояний времени выполнения. Также включает 2D-геометрию, которую визуальный редактор графа использует для отрисовки узлов и дуг переходов и определения попадания указателя (hit-testing).

Каждый файл `FunshiEngineGL/src/` приводится со своими классами, структурами, объединениями и перечислениями; под каждым типом — таблица со всеми его функциями-членами. Функции, не принадлежащие типу (свободные, уровня пространства имён или внутренние для файла), перечислены в конце каждого файла.

## [`Animacion/ClipAnimacion.h`](../../FunshiEngineGL/src/Animacion/ClipAnimacion.h)

### `enum EasingAnimacion`

Кривая интерполяции, применяемая между одним ключевым кадром и следующим: `Lineal` или `Suave` (smoothstep).

### `struct KeyframeTransform`

Ключевой кадр `Transform` в 2D или 3D со временем в секундах и необязательными каналами позиции, поворота (`[ánguloEnGrados, ejeX, ejeY, ejeZ]`, то же соглашение, что и в `Transform::setRotatef`) и масштаба, а также easing к следующему ключевому кадру. У каждого канала есть свой флаг `tiene*`, поэтому клип может анимировать только некоторые из них.

### `struct PoseAnimacion`

Поза, получаемая при вычислении `ClipAnimacion` в заданный момент: позиция, поворот и масштаб, каждый с флагом, указывающим, определил ли клип этот канал.

### `struct ClipAnimacion`

Декларативный клип анимации `Transform`, состоящий из имени, флага зацикливания и списка `KeyframeTransform`. Вычисляет интерполированные позы по каналам без зависимости от OpenGL и ImGui; используется `AnimadorTransform`, редактором и тестами без окна.

| Функция | Описание |
|---|---|
| `float duracion() const` | Возвращает длительность клипа, равную наибольшему времени среди его ключевых кадров, или 0, если ключевых кадров нет. |
| `void ordenarKeyframes()` | Сортирует ключевые кадры по возрастанию времени стабильной сортировкой, так что ключевые кадры с одинаковым временем сохраняют относительный порядок. |
| `PoseAnimacion evaluar(float tiempo) const` | Вычисляет позу в момент `tiempo` (секунды), интерполируя каждый канал только между определяющими его ключевыми кадрами: позицию и масштаб линейно, а вращение сферической интерполяцией кватернионов, применяя easing предыдущего ключевого кадра. Вне диапазона использует крайний ключевой кадр; каналы без ключевых кадров остаются неотмеченными в возвращаемой `PoseAnimacion`. Если ключевые кадры упорядочены по времени (без NaN) и `tiempo` не NaN, находит момент двоичным поиском и берёт для каждого канала последний ключевой кадр с этим каналом до точки разреза и первый начиная с неё; иначе перебирает все ключевые кадры. Оба пути выбирают одну и ту же пару. |

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool cargarClipDesdeJson(const std::string & rutaAbsoluta,ClipAnimacion & out,std::string & error)` | Загружает `ClipAnimacion` из JSON-файла с `nombre`, `bucle` и списком `keyframes`, проверяя типы, размеры и то, что времена конечны и неотрицательны. Возвращает `true` и записывает `out` или `false` с причиной в `error`, если файл не открывается, JSON не является допустимым объектом или какое-либо поле некорректно. |
| `bool guardarClipAJson(const std::string & rutaAbsoluta,const ClipAnimacion & clip,std::string & error)` | Сохраняет клип в JSON с отступами (версия, имя, цикл и ключевые кадры, упорядоченные по времени, с их каналами и easing), создавая отсутствующие родительские папки. Возвращает `false` с причиной в `error`, если какое-либо время отрицательно или не конечно либо если не удаётся создать папку или записать файл. |

## [`Animacion/ClipAnimacion.cpp`](../../FunshiEngineGL/src/Animacion/ClipAnimacion.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `float aplicarEasing(float t,EasingAnimacion easing)` | Применяет кривую easing к нормализованному коэффициенту `t`, обрезаемому до [0, 1]: при `EasingAnimacion::Suave` возвращает интерполяцию smoothstep `t²(3 − 2t)`, а при `Lineal` возвращает `t` без изменений. |
| `glm::quat rotacionACuaternion(const float r[4])` | Преобразует вращение в формате `[ánguloEnGrados, ejeX, ejeY, ejeZ]` в кватернион, нормализуя ось; если длина оси почти нулевая, использует ось Y. |
| `void cuaternionARotacion(const glm::quat & qIn,float out[4])` | Преобразует кватернион в формат `[ánguloEnGrados, ejeX, ejeY, ejeZ]`, записывая его в `out`: нормализует, принудительно делает `w` неотрицательным и, если угол почти нулевой, использует ось Y. |
| `bool leerVectorFloat(const nlohmann::json & arr,int n,float * out)` | Считывает в `out` ровно `n` чисел из списка JSON. Возвращает `false`, если значение не является списком JSON размера `n` или какой-либо элемент не числовой или не конечен. |
| `const char * nombreEasing(EasingAnimacion e)` | Возвращает текстовое имя easing для сериализации: `"suave"` для `EasingAnimacion::Suave` и `"lineal"` во всех остальных случаях. |
| `bool keyframesOrdenados(const std::vector<KeyframeTransform> & keyframes)` | Возвращает `true`, если времена ключевых кадров не убывают и ни одно не равно NaN. |

## [`Animacion/Esqueleto.h`](../../FunshiEngineGL/src/Animacion/Esqueleto.h)

### `struct Hueso`

Кость скелета со скиннингом: её имя и обратная матрица позы привязки (`offsetMatrix`, импортированная через Assimp).

### `struct NodoEsqueleto`

Узел иерархии скелета с именем, локальным преобразованием, индексом связанной кости и индексом родителя. Узлы хранятся в прямом порядке обхода (preorder), поэтому индекс родителя всегда меньше индексов его потомков; `-1` означает отсутствие кости или родителя.

### `struct ClaveVec3`

Ключ анимации `glm::vec3` (позиция или масштаб) со временем в тиках.

### `struct ClaveQuat`

Ключ анимации поворота (`glm::quat`) со временем в тиках.

### `struct CanalHueso`

Дорожка анимации узла скелета внутри клипа: имя узла и списки ключей позиции, поворота и масштаба.

### `struct ClipEsqueletico`

Импортированный клип скелетной анимации (эквивалент `aiAnimation` из Assimp): имя, длительность в тиках, тики в секунду и по одному `CanalHueso` на каждый анимированный узел.

| Функция | Описание |
|---|---|
| `float duracionSegundos() const` | Возвращает длительность клипа в секундах, деля тики на `ticksPorSegundo`, равное 25, если оно не положительно; возвращает 0, если длительность в тиках не положительна. |

### `struct DatosEsqueleto`

Полный скелет, связанный с мешем со скиннингом: обратная матрица глобального преобразования корня, таблица костей с отображением имя→индекс, иерархия узлов в прямом порядке обхода и импортированные клипы. Является входными данными для `EvaluadorEsqueleto`.

| Функция | Описание |
|---|---|
| `int buscarClip(const std::string & nombre) const` | Ищет клип по имени и возвращает его индекс в `clips` или -1, если его нет. |

## [`Animacion/EvaluadorEsqueleto.h`](../../FunshiEngineGL/src/Animacion/EvaluadorEsqueleto.h)

### `class EvaluadorEsqueleto`

Вычислитель скелетной позы на CPU со статическими методами. Вычисляет итоговые матрицы скиннинга каждой кости (`inversaRaizGlobal × global del nodo × offsetMatrix`) для одного клипа или для смешивания двух клипов без зависимости от OpenGL.

| Функция | Описание |
|---|---|
| `static void evaluarPose(const DatosEsqueleto & esqueleto,int indiceClip,float tiempoSegundos,bool bucle,std::vector<glm::mat4> & outMatrices,std::vector<glm::mat4> * outGlobalesHuesos=nullptr,bool ignorarRootMotion=false,Memoria * memoria=nullptr,CacheEsqueleto * cache=nullptr)` | Вычисляет клип в момент `tiempoSegundos`, обходя иерархию в прямом порядке, и записывает в `outMatrices` по одной матрице скиннинга на кость (до `kMaxHuesos`); если передан `outGlobalesHuesos`, также сохраняет глобальную позу каждой кости. При недопустимом индексе клипа вычисляет позу покоя, а с `ignorarRootMotion` сохраняет перенос покоя корневой кости. С `memoria` повторно использует её рабочие векторы вместо создания новых. С `cache` берёт из него канал каждого узла, признак упорядоченности ключей каждого канала и корневой узел костей и дополняет его недостающим; при упорядоченных ключах ищет отрезок двоичным поиском. |
| `static void evaluarPoseConBlend(const DatosEsqueleto & esqueleto,int indiceClipA,float tiempoA,bool bucleA,int indiceClipB,float tiempoB,bool bucleB,float factorBlend,std::vector<glm::mat4> & outMatrices,std::vector<glm::mat4> * outGlobalesHuesos=nullptr,bool ignorarRootMotion=false,Memoria * memoria=nullptr,CacheEsqueleto * cache=nullptr)` | Вычисляет два клипа и смешивает их локальные каналы по TRS (линейная интерполяция позиции и масштаба, сферическая интерполяция вращения) согласно `factorBlend`, обрезанному до [0, 1], где 0 соответствует только A, а 1 — только B. На крайних значениях или при отрицательном индексе делегирует `evaluarPose`; узлы без канала в клипе используют свою трансформацию покоя. С `memoria` повторно использует её рабочие векторы вместо создания новых. С `cache` берёт из него канал каждого узла, признак упорядоченности ключей каждого канала и корневой узел костей и дополняет его недостающим; при упорядоченных ключах ищет отрезок двоичным поиском. |

### `struct EvaluadorEsqueleto::Memoria`

Необязательная рабочая память вычислений: глобальные преобразования узлов и каналы клипов A и B, отсортированные по имени узла (а при одинаковых именах — по позиции в клипе). Частый вызывающий, например `AnimadorEsqueletico`, хранит её, чтобы повторно использовать ёмкость её векторов; между вызовами она не хранит результатов.

### `struct EvaluadorEsqueleto::CacheEsqueleto`

Данные, производные от скелета, которые не меняются между вычислениями: для каждого клипа — канал каждого узла и признак того, упорядочены ли по времени ключи позиции, вращения и масштаба каждого канала; кроме того, корневой узел костей. Вычисляются при первой необходимости. Тот, кто передаёт кэш, гарантирует, что он соответствует вычисляемому скелету и что скелет не менялся с момента заполнения.

| Функция | Описание |
|---|---|
| `void reiniciar()` | Очищает кэш для использования с другим скелетом: отбрасывает данные всех клипов и корневой узел. |

### `struct EvaluadorEsqueleto::CacheEsqueleto::Clip`

Данные клипа в кэше: признак того, что они уже вычислены, индекс канала каждого узла в `ClipEsqueletico::canales` (последний, если для узла их несколько, -1 если канала нет) и для каждого канала биты упорядоченных ключей (1 позиция, 2 вращение, 4 масштаб).

## [`Animacion/EvaluadorEsqueleto.cpp`](../../FunshiEngineGL/src/Animacion/EvaluadorEsqueleto.cpp)

### `struct (анонимное)::TrsLocal`

Локальное разложение на перенос, поворот (кватернион) и масштаб, используемое при выборке и смешивании скелетных каналов.

### `struct (анонимное)::CanalesDeClip`

Поиск канала каждого узла для клипа: использует таблицу по узлам и биты упорядоченных ключей из кэша или, без кэша, индекс каналов, упорядоченный по имени.

| Функция | Описание |
|---|---|
| `const CanalHueso * canalDe(std::size_t nodo,const std::string & nombre) const` | Возвращает канал узла `nodo` (с именем `nombre`) по таблице кэша или, без кэша, поиском по имени в индексе; `nullptr`, если канала нет. |
| `std::uint8_t ordenDe(const CanalHueso & canal) const` | Возвращает биты упорядоченных ключей канала из кэша или 0 без кэша (линейный поиск). |

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `float tiempoEnTicks(const ClipEsqueletico & clip,float tiempoSegundos,bool bucle)` | Преобразует время в секундах в тики клипа (25 тиков в секунду, если клип не задаёт положительное значение). При `bucle` заворачивает результат в пределах длительности; без зацикливания ограничивает его диапазоном [0, длительность]. Возвращает 0, если у клипа нет длительности. |
| `glm::vec3 muestrearVec3(const std::vector<ClaveVec3> & claves,float ticks,const glm::vec3 & porDefecto,bool ordenadas)` | Выбирает значение из списка ключей `ClaveVec3` в момент `ticks`, линейно интерполируя между двумя окружающими его ключами; вне диапазона возвращает крайний ключ, а если список пуст — `porDefecto`. С `ordenadas` ищет отрезок двоичным поиском (тот же отрезок, что и линейный поиск). |
| `glm::quat muestrearQuat(const std::vector<ClaveQuat> & claves,float ticks,bool ordenadas)` | Выбирает значение из списка ключей вращения в момент `ticks` с помощью slerp между соседними ключами и возвращает нормализованный кватернион; вне диапазона возвращает крайний ключ, а если список пуст — единичный кватернион. С `ordenadas` ищет отрезок двоичным поиском. |
| `TrsLocal descomponerMat4(const glm::mat4 & m)` | Раскладывает матрицу 4×4 на перенос, масштаб (длина каждого столбца) и вращение (нормализованный кватернион из столбцов без масштаба). |
| `glm::mat4 componerMat4(const TrsLocal & trs)` | Составляет матрицу 4×4 из `TrsLocal` в порядке перенос × вращение × масштаб. |
| `TrsLocal muestrearCanal(const CanalHueso & canal,float ticks,std::uint8_t ordenadas)` | Выбирает ключи позиции, вращения и масштаба `CanalHueso` в момент `ticks` и возвращает полученный `TrsLocal` с позицией 0 и масштабом 1 по умолчанию. `ordenadas` битами (1 позиция, 2 вращение, 4 масштаб) указывает, какие списки ключей упорядочены по времени. |
| `void indexarCanales(const ClipEsqueletico * clip,std::vector<std::pair<const std::string *,const CanalHueso * >> & indice)` | Заполняет `indice` (повторно используя его ёмкость) каналами клипа, отсортированными по имени узла, а при одинаковых именах — по их позиции в клипе; оставляет его пустым, если `clip` равен `nullptr`. |
| `const CanalHueso * buscarCanal(const std::vector<std::pair<const std::string *,const CanalHueso * >> & indice,const std::string & nombre)` | Двоичным поиском находит в `indice` канал узла `nombre`; если в клипе их несколько для этого узла, возвращает последний. Возвращает `nullptr`, если канала нет. |
| `int encontrarIndiceNodoRaizHueso(const DatosEsqueleto & esqueleto)` | Возвращает индекс первого узла с костью, у которого нет ни одного предка с костью (корень иерархии костей), или -1, если такого нет. |
| `template<class Clave> bool clavesOrdenadas(const std::vector<Clave> & claves)` | Возвращает `true`, если времена ключей не убывают и ни одно не равно NaN. |
| `template<class Clave> std::size_t buscarTramo(const std::vector<Clave> & claves,float ticks,bool ordenadas)` | Возвращает первый индекс `i` с `ticks < claves[i + 1].tiempo` или `claves.size() - 1`, если такого нет. С `ordenadas` и не менее чем 8 ключами ищет его двоичным поиском с тем же результатом, что и линейный перебор. |
| `CanalesDeClip prepararCanales(const DatosEsqueleto & esqueleto,int indiceClip,const ClipEsqueletico * clip,IndiceCanales & indice,EvaluadorEsqueleto::CacheEsqueleto * cache)` | Готовит поиск каналов клипа `indiceClip` (`clip` равен `nullptr`, если индекс недопустим). С `cache` один раз на клип вычисляет канал каждого узла и биты упорядоченных ключей, используя `indice` как рабочую память; без кэша оставляет в `indice` каналы, упорядоченные по имени. |
| `int indiceNodoRaiz(const DatosEsqueleto & esqueleto,EvaluadorEsqueleto::CacheEsqueleto * cache)` | Возвращает корневой узел костей (`encontrarIndiceNodoRaizHueso`), взятый из кэша и сохранённый в нём, если кэш передан. |

## [`Animacion/GeometriaGrafoAnimacion.h`](../../FunshiEngineGL/src/Animacion/GeometriaGrafoAnimacion.h)

### `struct GeometriaGrafoAnimacion::Vec2Anim`

2D-вектор из `float`, используемый геометрией редактора графа анимации.

### `struct GeometriaGrafoAnimacion::RectNodoAnim`

Выровненный по осям прямоугольник узла графа анимации с идентификатором узла и его минимальными и максимальными границами.

| Функция | Описание |
|---|---|
| `Vec2Anim centro() const` | Возвращает центральную точку прямоугольника. |

### `struct GeometriaGrafoAnimacion::GeometriaArcoAnim`

Вычисленная геометрия перехода графа в виде квадратичной кривой Безье: идентификаторы перехода и его состояний, начальная, контрольная и конечная точки, средняя точка кривой, средняя точка между центрами, касательные в середине и в конце, а также признак ручного задания контрольной точки.

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `Vec2Anim anclajeBordeRect(const RectNodoAnim & rect,Vec2Anim objetivo)` | Пересекает луч, идущий из центра прямоугольника к `objetivo`, с границей прямоугольника и возвращает эту точку привязки. Если прямоугольник вырожден, возвращает центр, а если цель совпадает с центром, возвращает середину правой стороны. |
| `Vec2Anim evaluarCuadratica(Vec2Anim p0,Vec2Anim q,Vec2Anim p2,float t)` | Вычисляет квадратичную кривую Безье с точками `p0`, `q` и `p2` при параметре `t` и возвращает полученную точку. |
| `float distanciaPuntoSegmento(Vec2Anim p,Vec2Anim a,Vec2Anim b)` | Возвращает минимальное евклидово расстояние от точки `p` до отрезка `a`–`b`; если отрезок вырожден, расстояние до `a`. |
| `int hitPuertoSalida(const std::vector<RectNodoAnim> & nodosPantalla,float mouseX,float mouseY,float zoom)` | Определяет, у какого узла выходной порт (правый край) находится под указателем в экранных координатах, используя допускающие радиус и боковую полосу, растущие с `zoom`, и обходя узлы в обратном z-порядке. Возвращает идентификатор узла или 0, если такого нет. |
| `int buscarDestinoTransicion(const std::vector<RectNodoAnim> & nodosPantalla,int desdeId,float mouseX,float mouseY,float zoom,bool permitirAutoTransicion=false)` | Ищет целевой узел при отпускании перехода: сначала узел, внутри которого находится указатель, а если такого нет — ближайший в пределах запаса вокруг узла или радиуса вокруг левого входного порта, оба масштабированные на `zoom`. Исключает «Любое состояние» и, если только `permitirAutoTransicion` не равно `true`, исходный узел; возвращает 0, если цель не найдена. |
| `std::vector<GeometriaArcoAnim> calcularGeometriasTransiciones(const GrafoAnimacion & grafo,float anchoNodo,float altoNodo,float anchoAny,float altoAny)` | Вычисляет в мировых координатах `GeometriaArcoAnim` каждого перехода графа. Автоматически разводит перпендикулярными смещениями двунаправленные или параллельные переходы, отрисовывает переходы в то же состояние как петлю над верхним краем и учитывает сохранённое ручное смещение; пропускает переходы, состояния которых не существуют. |
| `void calcularOffsetDesdePuntoMedio(const RectNodoAnim & rectA,const RectNodoAnim & rectB,Vec2Anim puntoMedioObjetivoMundo,float & outOffsetX,float & outOffsetY)` | Вычисляет в `outOffsetX` и `outOffsetY` смещение контрольной точки относительно средней точки между центрами, чтобы кривая проходила через `puntoMedioObjetivoMundo` при `t = 0.5`. Для переходов в то же состояние решает задачу напрямую, а в остальных случаях выполняет четыре итерации, перепривязывая концы к границе каждого узла. |
| `int hitTransicionPantalla(const std::vector<GeometriaArcoAnim> & arcosMundo,float origenX,float origenY,float zoom,float mouseX,float mouseY,float umbralPx=10.0f)` | Переводит каждую дугу в экранные координаты с помощью `origenX`, `origenY` и `zoom`, аппроксимирует её 20 сегментами и возвращает идентификатор ближайшего к указателю перехода в пределах `umbralPx` или 0, если ни один не попадает в порог. |

## [`Animacion/GeometriaGrafoAnimacion.cpp`](../../FunshiEngineGL/src/Animacion/GeometriaGrafoAnimacion.cpp)

### `struct GeometriaGrafoAnimacion::(анонимное)::ClavePar`

Ключ, образованный парой идентификаторов исходного и целевого состояний перехода; используется для группировки переходов между одними и теми же состояниями.

| Функция | Описание |
|---|---|
| `bool operator ==(const ClavePar & o) const` | Сравнивает два `ClavePar`: возвращает `true`, если совпадают и источник, и назначение. |

### `struct GeometriaGrafoAnimacion::(анонимное)::HashClavePar`

Функтор хеширования для `ClavePar`, объединяющий два идентификатора в `std::size_t`.

| Функция | Описание |
|---|---|
| `std::size_t operator ()(const ClavePar & k) const` | Вычисляет хеш ключа, сдвигая идентификатор источника на 32 бита и объединяя его через XOR с идентификатором назначения. |

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `Vec2Anim normalizar(Vec2Anim v,Vec2Anim respaldo)` | Нормализует вектор `v`; если его длина почти нулевая, возвращает `respaldo`. |
| `float distanciaPuntoRect(float px,float py,const RectNodoAnim & r)` | Возвращает евклидово расстояние от точки (`px`, `py`) до прямоугольника `r`, равное 0, если точка внутри. |
| `bool obtenerRectMundo(const GrafoAnimacion & grafo,int id,float anchoNodo,float altoNodo,float anchoAny,float altoAny,RectNodoAnim & out)` | Получает в `out` прямоугольник узла `id` в мировых координатах: для `kIdCualquierEstado` использует позицию узла «Любое состояние» ("Cualquier Estado") и его собственный размер, а для состояния — его позицию и размер узла. Возвращает `false`, если состояния нет. |

## [`Animacion/GrafoAnimacion.h`](../../FunshiEngineGL/src/Animacion/GrafoAnimacion.h)

### `enum TipoParametroAnimacion`

Тип параметра графа анимации: `Bool`, `Int`, `Float` или `Trigger` (логическое значение, которое расходуется при срабатывании перехода).

### `struct ParametroAnimacion`

Параметр, объявленный в `GrafoAnimacion`, с именем, типом и начальными логическим, целочисленным и вещественным значениями.

### `enum TipoEstadoAnimacion`

Тип анимации, воспроизводимой состоянием графа: `Sprite2D` (спрайт-лист с `Animador2D`), `Transform` (клип `.anim.json`) или `Esqueletico` (клип скелета).

### `struct EstadoAnimacion`

Состояние `GrafoAnimacion`: идентификатор, имя, позиция в редакторе, признак начального состояния и его тип. Хранит настройки спрайт-листа (текстура, столбцы, строки, диапазон кадров и fps) и настройки клипа (путь или имя, скорость, длительность смешивания и зацикливание).

### `enum OperadorCondicionAnim`

Оператор сравнения условия перехода: `EsTrue`, `EsFalse`, `Igual`, `Distinto`, `Mayor`, `MayorIgual`, `Menor`, `MenorIgual` или `Disparado` (для триггеров).

### `struct CondicionTransicionAnim`

Условие перехода, сравнивающее параметр по имени с помощью оператора с целочисленным или вещественным порогом.

### `struct TransicionAnimacion`

Переход между двумя состояниями графа (`desdeId`, равное `kIdCualquierEstado`, означает, что переход начинается из «Любого состояния»). Определяет, ожидается ли окончание клипа, длительность смешивания, список условий, которые должны выполняться все, и необязательное ручное смещение дуги в редакторе.

### `struct GrafoAnimacion`

Сериализуемый граф состояний анимации: имя, позиция узла «Любое состояние», параметры, состояния и переходы. Предоставляет поиск по идентификатору или имени и генерацию идентификаторов; вычисляется `MaquinaEstadosAnimacion` и редактируется визуальным редактором графа.

| Функция | Описание |
|---|---|
| `int siguienteIdEstado() const` | Возвращает свободный идентификатор состояния: наибольший идентификатор состояний плюс один. |
| `int siguienteIdTransicion() const` | Возвращает свободный идентификатор перехода: наибольший идентификатор переходов плюс один. |
| `const EstadoAnimacion * buscarEstado(int id) const` | Ищет состояние по идентификатору и возвращает константный указатель на него или `nullptr`, если его нет. |
| `EstadoAnimacion * buscarEstado(int id)` | Ищет состояние по идентификатору и возвращает изменяемый указатель на него или `nullptr`, если его нет. |
| `const EstadoAnimacion * buscarEstadoPorNombre(const std::string & nombre) const` | Ищет первое состояние с указанным именем и возвращает указатель на него или `nullptr`, если его нет. |
| `const EstadoAnimacion * estadoInicial() const` | Возвращает первое состояние, помеченное как начальное; если таких нет — первое состояние или `nullptr`, если в графе нет состояний. |
| `const ParametroAnimacion * buscarParametro(const std::string & nombre) const` | Ищет параметр по имени и возвращает константный указатель на него или `nullptr`, если его нет. |
| `ParametroAnimacion * buscarParametro(const std::string & nombre)` | Ищет параметр по имени и возвращает изменяемый указатель на него или `nullptr`, если его нет. |
| `static GrafoAnimacion crearPorDefecto(const std::string & nombre="Controlador")` | Создаёт граф с указанным именем (`"Controlador"`, если оно пустое) и единственным начальным состоянием `Sprite2D` с именем "Idle" и идентификатором 1. |

### `class MaquinaEstadosAnimacion`

Вычислитель `GrafoAnimacion` во время выполнения, который не владеет графом, а только ссылается на него. Хранит текущие значения логических, целочисленных, вещественных параметров и триггеров, активное состояние и вычисляет переходы в каждом кадре. Условия переходов разрешаются в индексы значений и параметров, а переходы группируются по исходному состоянию при первом вычислении.

| Функция | Описание |
|---|---|
| `void reiniciarConGrafo(const GrafoAnimacion * grafo)` | Связывает машину с указанным графом и сбрасывает её состояние: загружает начальные значения каждого параметра в соответствии с его типом, устанавливает триггеры в `false` и активирует начальное состояние графа (0, если графа нет или в нём нет состояний). Делает разрешённые индексы недействительными. |
| `void actualizarReferenciaGrafo(const GrafoAnimacion * grafo)` | Заменяет ссылаемый граф без сброса параметров; если активного состояния нет в новом графе, переходит к начальному состоянию, а при `nullptr` устанавливает активное состояние в 0. Делает разрешённые индексы недействительными. |
| `void setBool(const std::string & nombre,bool valor)` | Назначает значение логического параметра `nombre`. |
| `void setInt(const std::string & nombre,int valor)` | Назначает значение целочисленного параметра `nombre`. |
| `void setFloat(const std::string & nombre,float valor)` | Назначает значение параметра с плавающей точкой `nombre`; игнорирует неконечные значения. |
| `void dispararTrigger(const std::string & nombre)` | Активирует триггер `nombre`, который остаётся активным, пока переход его не потребит или не будет вызвана `limpiarTriggers`. |
| `void limpiarTriggers()` | Устанавливает все триггеры в `false`. |
| `bool getBool(const std::string & nombre,bool defecto=false) const` | Возвращает текущее значение булева параметра `nombre` или `defecto`, если он не зарегистрирован. |
| `int getInt(const std::string & nombre,int defecto=0) const` | Возвращает текущее значение целочисленного параметра `nombre` или `defecto`, если он не зарегистрирован. |
| `float getFloat(const std::string & nombre,float defecto=0.0f) const` | Возвращает текущее значение параметра float `nombre` или `defecto`, если он не зарегистрирован. |
| `int estadoActualId() const` | Возвращает идентификатор активного состояния (0, если его нет). |
| `const EstadoAnimacion * estadoActual() const` | Возвращает активное состояние графа, на который есть ссылка, или `nullptr`, если нет графа или активного состояния. |
| `std::string nombreEstadoActual() const` | Возвращает имя активного состояния или пустую строку, если его нет. |
| `bool forzarEstadoPorId(int id)` | Напрямую активирует состояние с идентификатором `id` без вычисления переходов. Возвращает `false`, если графа нет или состояние не существует. |
| `bool forzarEstadoPorNombre(const std::string & nombre)` | Напрямую активирует первое состояние с указанным именем. Возвращает `false`, если графа нет или состояние не существует. |
| `bool evaluarTransiciones(bool clipFinalizado,float * blendOut=nullptr)` | Сначала вычисляет переходы, выходящие из активного состояния, затем переходы из "Cualquier Estado" и применяет первый, все условия которого выполнены (с учётом `esperarFinClip` и `clipFinalizado`; переход без условий срабатывает только по окончании клипа). При применении потребляет его триггеры, меняет состояние, записывает длительность смешивания в `blendOut`, если он не равен null, и возвращает `true`. Предварительно разрешает индексы, если они недействительны или изменилось количество параметров или переходов, и перебирает переходы, сгруппированные по исходному состоянию, в порядке графа. |
| `void invalidarIndices()` | Заставляет следующее вычисление заново разрешить индексы параметров и переходов. Вызывается, когда граф, на который ссылается машина, был изменён на месте. |
| `bool cumpleCondicion(const CondicionTransicionAnim & cond,const CondicionResuelta & resuelta) const` | Вычисляет уже разрешённое условие по текущим значениям параметров, используя начальное значение объявленного параметра, если текущего значения нет. Сравнивает в соответствии с типом параметра (целое, логическое или вещественное с допуском 1e-4 для равенства) и возвращает `true`, если условие выполняется. |
| `void consumirTriggersDe(std::size_t transicion)` | Устанавливает в `false` триггеры, используемые условиями `Disparado` перехода с этим индексом. |
| `int indiceValores(const std::string & nombre)` | Возвращает индекс текущих значений имени, создавая их (все отсутствующие), если их ещё нет. |
| `const ValoresParametro * buscarValores(const std::string & nombre) const` | Возвращает текущие значения имени или `nullptr`, если их нет. |
| `int indiceParametro(const std::string & nombre) const` | Возвращает индекс первого объявленного параметра с этим именем или -1. |
| `CondicionResuelta resolverCondicion(const CondicionTransicionAnim & cond) const` | Разрешает условие по имени, не создавая значений; используется для перехода, у которого количество условий изменилось после разрешения индексов. |
| `void asegurarIndices()` | Разрешает условия всех переходов и группирует их по исходному состоянию, если индексы недействительны или изменилось количество параметров или переходов графа. |
| `bool condicionesResueltas(std::size_t transicion) const` | Возвращает `true`, если разрешённые условия перехода всё ещё соответствуют текущему количеству его условий. |

### `struct MaquinaEstadosAnimacion::ValoresParametro`

Текущие значения имени параметра: по одному для каждого типа (логическое, целое, вещественное и триггер), каждое присутствует или отсутствует; отсутствие означает, что при чтении используется значение по умолчанию.

### `struct MaquinaEstadosAnimacion::CondicionResuelta`

Разрешённое условие: индекс текущих значений его параметра и первого объявленного параметра с этим именем (-1, если такого нет).

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool cargarGrafoAnimacionDesdeJson(const std::string & rutaAbsoluta,GrafoAnimacion & out,std::string & error)` | Загружает `GrafoAnimacion` из JSON, применяя к полям значения по умолчанию и минимальные ограничения (столбцы и строки не меньше 1, fps не меньше 0.1, скорости и смешивания неотрицательные). Отбрасывает параметры без имени, условия без параметра и переходы без цели; возвращает `false` с причиной в `error`, если файл не открывается или не является объектом JSON. |
| `bool guardarGrafoAnimacionAJson(const std::string & rutaAbsoluta,const GrafoAnimacion & grafo,std::string & error)` | Сериализует граф в JSON с отступами (версия, имя, позиция «Любое состояние» ("Cualquier Estado"), параметры, состояния и переходы с их условиями) и записывает его в `rutaAbsoluta`, создавая родительские папки. Возвращает `false` с причиной в `error`, если не удаётся создать папку или записать файл. |

## [`Animacion/GrafoAnimacion.cpp`](../../FunshiEngineGL/src/Animacion/GrafoAnimacion.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `const char * tipoParamATexto(TipoParametroAnimacion t)` | Возвращает текстовое имя `TipoParametroAnimacion` (`"bool"`, `"int"`, `"float"` или `"trigger"`) для сериализации. |
| `TipoParametroAnimacion tipoParamDesdeTexto(const std::string & s)` | Преобразует текст в `TipoParametroAnimacion`; любое нераспознанное значение возвращает `Bool`. |
| `const char * tipoEstadoATexto(TipoEstadoAnimacion t)` | Возвращает текстовое имя `TipoEstadoAnimacion` (`"sprite2d"`, `"transform"` или `"esqueletico"`) для сериализации. |
| `TipoEstadoAnimacion tipoEstadoDesdeTexto(const std::string & s)` | Преобразует текст в `TipoEstadoAnimacion`; любое нераспознанное значение возвращает `Sprite2D`. |
| `const char * operadorATexto(OperadorCondicionAnim op)` | Возвращает текст `OperadorCondicionAnim` для сериализации (`"es_true"`, `"es_false"`, `"=="`, `"!="`, `">"`, `">="`, `"<"`, `"<="` или `"disparado"`). |
| `OperadorCondicionAnim operadorDesdeTexto(const std::string & s)` | Преобразует текст в `OperadorCondicionAnim`; любое нераспознанное значение возвращает `EsTrue`. |
