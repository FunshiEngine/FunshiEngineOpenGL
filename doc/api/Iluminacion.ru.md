# Справочник API — Iluminacion

[Español](Iluminacion.md) · [English](Iluminacion.en.md) · [Português](Iluminacion.pt.md) · **Русский** · [Deutsch](Iluminacion.de.md) · [日本語](Iluminacion.ja.md)

Вычисление освещения на CPU. `LightSystem` извлекает данные источников света сцены, `SeleccionLuces` выбирает те, что влияют на каждую отрисовку, а `MatrizLuz` строит матрицы вида и проекции карт теней для направленных источников, прожекторов и кубических карт.

Каждый файл `FunshiEngineGL/src/` приводится со своими классами, структурами, объединениями и перечислениями; под каждым типом — таблица со всеми его функциями-членами. Функции, не принадлежащие типу (свободные, уровня пространства имён или внутренние для файла), перечислены в конце каждого файла.

## [`Iluminacion/LightSystem.h`](../../FunshiEngineGL/src/Iluminacion/LightSystem.h)

### `struct LightData`

Описание источника света сцены на CPU, готовое к загрузке в виде uniform shader: тип (0 — направленный, 1 — точечный, 2 — прожектор), позиция в мире (направление для направленных), направление, фоновый, диффузный и зеркальный цвета, постоянный, линейный и квадратичный коэффициенты затухания и угол отсечения прожектора в градусах.

### `class LightSystem`

Подсистема освещения на CPU без состояния OpenGL: обходит объекты сцены, берёт их активные компоненты `Light` и экспортирует по одному `LightData` на источник света для рендерера. Хранит глобальное фоновое освещение и определяет `kMaxLights` (16) — максимальное число источников света на один вызов отрисовки.

| Функция | Описание |
|---|---|
| `LightSystem()` | Конструктор по умолчанию: тусклое серое глобальное фоновое освещение (0.15, 0.15, 0.15, 1). |
| `~LightSystem() = default` | Деструктор по умолчанию. |
| `void setGlobalAmbient(float r,float g,float b)` | Устанавливает цвет глобального окружающего света с альфой 1. |
| `const float * getGlobalAmbient() const` | Возвращает указатель на четыре компоненты RGBA глобального фонового света. |
| `void collectLights(ListaDE<GameObject * > * objects,std::vector<LightData> & luces,std::vector<GameObject * > * duenos=nullptr) const` | Очищает `luces` и заполняет его в порядке списка данными каждого активного в иерархии объекта, имеющего `Light`, без ограничения количества. Если получает `duenos`, параллельно заполняет его объектом каждого источника света. |
| `void collectLights(SceneRegistry & registro,std::vector<LightData> & luces,std::vector<GameObject * > * duenos=nullptr) const` | То же, что версия со списком, но по объектам сцены реестра: обходит его представление `Light` (только объекты со светом, в порядке линейного представления) вместо всех объектов. |

## [`Iluminacion/LightSystem.cpp`](../../FunshiEngineGL/src/Iluminacion/LightSystem.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void rotarAdelante(float anguloGrados,const float * eje,float out[3])` | Поворачивает вектор «вперёд» (0, 0, -1) на угол в градусах вокруг заданной оси (формула Родрига) и записывает результат в `out`; если угол равен 0 или ось почти нулевая, оставляет (0, 0, -1). |
| `void extraerDatosLuz(Light * light,Transform * transform,LightData & out)` | Заполняет `LightData` типом, фоновым, диффузным и зеркальным цветами, затуханием и углом отсечки компонента `Light`, позицией глобального transform и, кроме точечных источников, повёрнутым направлением вперёд; в направленных источниках позиция хранит направление. |
| `void recogerLuces(ListaDE<GameObject * > * objetos,SceneRegistry * registro,std::vector<LightData> & luces,std::vector<GameObject * > * duenos)` | Очищает `luces` (и `duenos`) и собирает источники света активных объектов с `Light` в порядке `objetos`, через представление света, если `registro` им владеет; используется обеими перегрузками `collectLights`. |

## [`Iluminacion/MatrizLuz.h`](../../FunshiEngineGL/src/Iluminacion/MatrizLuz.h)

### `struct FocoLuz`

Параметры ортографического frustum, из которого источник света проецирует карту теней: позиция, единичное направление, половина стороны (`radio`) и ближняя и дальняя плоскости.

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `glm::mat4 vistaLuz(const glm::vec3 & posicion,const glm::vec3 & direccion)` | Возвращает матрицу вида, смотрящую из `posicion` в нормализованном направлении `direccion` (вниз, если оно нулевое), с вектором «вверх», исключающим вырождение для вертикальных направлений. |
| `glm::mat4 proyeccionLuz(float radio,float cerca,float lejos)` | Возвращает ортографическую проекцию бокса со стороной `2*radio` между ближней и дальней плоскостями, принудительно устанавливая минимальный радиус 0.001 и дальнюю плоскость впереди ближней. |
| `glm::mat4 matrizLuz(const FocoLuz & foco)` | Возвращает полную матрицу прожектора: ортографическая проекция, умноженная на вид источника света. |
| `FocoLuz focoPosicional(const glm::vec3 & posicion,const glm::vec3 & direccion,float radio,float alcance)` | Возвращает `FocoLuz`, расположенный в позиции источника света с заданными направлением и радиусом, ближней плоскостью 0.05 и дальней плоскостью, равной `alcance`. |
| `FocoLuz focoDireccional(const glm::vec3 & centro,const glm::vec3 & direccion,float radio,float alcance)` | Возвращает `FocoLuz` для направленного источника света: нормализует направление, размещает позицию на `alcance` единиц позади центра и использует плоскости от 0.05 до `2*alcance`. |
| `glm::mat4 matrizDireccionalEstable(const glm::vec3 & centro,const glm::vec3 & direccion,float radio,float alcance,int resolucion)` | Возвращает матрицу направленного источника света, центр которого округляется в пространстве света до сетки текселей карты разрешения `resolucion`, чтобы тень смещалась только на целое число текселей; при неположительном разрешении не округляет. |
| `glm::mat4 matrizDireccionalEnvolvente(const glm::vec3 & centro,const glm::vec3 & direccion,float radio,int resolucion,float profMin,float profMax)` | Возвращает матрицу направленного источника света, охватывающую бокс со стороной `2*radio` вокруг центра, выровненного по сетке текселей, и глубину от `profMin` до `profMax` вдоль направления, с запасом; если диапазон недопустим, использует ±`radio`. |
| `bool cajaFueraDelVolumen(const glm::mat4 & matriz,const glm::vec3 & minimo,const glm::vec3 & maximo)` | Возвращает `true`, если все восемь углов мирового параллелепипеда в координатах отсечения матрицы лежат с внешней стороны одной и той же плоскости объёма. Может считать находящимся внутри параллелепипед, не касающийся объёма, но никогда наоборот. |
| `glm::vec3 centroSombraDireccional(const glm::vec3 & posicionCamara,const glm::vec3 & frenteCamara,float alturaPlano,float radio)` | Возвращает центр направленной тени: точку, где луч взгляда камеры пересекает горизонтальную плоскость на высоте `alturaPlano`, если камера смотрит вниз и находится не дальше 20 радиусов, или точку на расстоянии половины радиуса перед камерой в остальных случаях. |
| `float campoSpotGrados(float anguloCorteGrados)` | Возвращает поле зрения в градусах для перспективы прожектора: удвоенный угол отсечения плюс 4 градуса с ограничением от 2 до 170. |
| `glm::mat4 matrizLuzSpot(const glm::vec3 & posicion,const glm::vec3 & direccion,float anguloCorteGrados,float alcance)` | Возвращает матрицу прожекторного источника света: квадратная перспектива с полем `campoSpotGrados` и плоскостями от `planoCercanoLuz(alcance)` до `alcance`, умноженная на вид источника света. |
| `float planoCercanoLuz(float alcance)` | Возвращает ближнюю плоскость перспективных проекций источников света: 0.2 % дальности, не менее 0.05. |
| `void matricesCaraCubo(const glm::vec3 & posicion,float alcance,glm::mat4 salida[kCarasCuboLuz])` | Записывает в `salida` шесть матриц (перспектива 90 градусов на вид) точечного источника света, по одной на грань cubemap, в порядке и с векторами «вверх» по соглашению OpenGL (+X, -X, +Y, -Y, +Z, -Z). |

## [`Iluminacion/MatrizLuz.cpp`](../../FunshiEngineGL/src/Iluminacion/MatrizLuz.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `glm::vec3 auxiliarVista(const glm::vec3 & direccion)` | Возвращает вспомогательный вектор «вверх» для вида источника света: (0, 0, 1), если направление почти вертикально, и (0, 1, 0) в остальных случаях. |
| `glm::vec3 direccionUnitaria(const glm::vec3 & direccion)` | Возвращает нормализованное направление или (0, -1, 0), если его длина почти нулевая. |

## [`Iluminacion/SeleccionLuces.h`](../../FunshiEngineGL/src/Iluminacion/SeleccionLuces.h)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `float intensidadA(const LightData & luz,float distancia)` | Возвращает интенсивность (наибольшую из диффузной и зеркальной составляющих), которую источник света даёт на заданном расстоянии, делённую на постоянное, линейное и квадратичное затухание; для направленных источников не зависит от расстояния. |
| `int seleccionar(const LightData * luces,int cantidad,const float centro[3],float radio,int salida[LightSystem::kMaxLights])` | Выбирает до `LightSystem::kMaxLights` источников света для отрисовки со сферой (центр, радиус): сначала направленные с достаточной интенсивностью, затем точечные и прожекторы, которые дают не менее `kUmbralLuz` на границе сферы (и касаются её своим конусом), более интенсивные первыми. Записывает упорядоченные индексы в `salida` и возвращает их количество. |

## [`Iluminacion/SeleccionLuces.cpp`](../../FunshiEngineGL/src/Iluminacion/SeleccionLuces.cpp)

### `struct SeleccionLuces::seleccionar::Candidata`

Точечный источник света или прожектор — кандидат для вызова отрисовки: его интенсивность в ближайшей точке сферы и его индекс в массиве источников света.

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `float maximo3(const float v[3])` | Возвращает наибольшую из трёх компонент вектора. |
| `bool fueraDelCono(const LightData & luz,const float centro[3],float radio)` | Возвращает `true`, если сфера (центр, радиус) целиком находится вне конуса прожектора, то есть если угол между осью и центром превышает раствор плюс угол, занимаемый сферой; при растворе 90 градусов и более или если источник света находится внутри сферы возвращает `false`. |
