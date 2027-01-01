# Справочник API — Fisicas

[Español](Fisicas.md) · [English](Fisicas.en.md) · [Português](Fisicas.pt.md) · **Русский** · [Deutsch](Fisicas.de.md) · [日本語](Fisicas.ja.md)

Подсистема физической симуляции движка на базе Bullet. Предоставляет фасад `PhysicsEngine`, который делегирует backend `IPhysicsBackend` (реализованному `BulletPhysicsAdapter`) шаг симуляции, лучи, гравитацию и события контактов, и добавляет утилиты форм коллизии (выпуклые оболочки, блочные ландшафты) и обнаружение перекрытий для коллайдеров без `RigidBody`.

Каждый файл `FunshiEngineGL/src/` приводится со своими классами, структурами, объединениями и перечислениями; под каждым типом — таблица со всеми его функциями-членами. Функции, не принадлежащие типу (свободные, уровня пространства имён или внутренние для файла), перечислены в конце каждого файла.

## [`Fisicas/BulletPhysicsAdapter.h`](../../FunshiEngineGL/src/Fisicas/BulletPhysicsAdapter.h)

### `struct FiltroCapasFisica`

Фильтр широкой фазы Bullet (`btOverlapFilterCallback`), устанавливаемый `BulletPhysicsAdapter`. Принимает только пары, у которых группы и маски слоёв коллизий совпадают в обоих направлениях, и отбрасывает пары из двух статических или кинематических тел.

| Функция | Описание |
|---|---|
| `bool needBroadphaseCollision(btBroadphaseProxy * a,btBroadphaseProxy * b) const override` | Возвращает `true`, если группа каждого прокси входит в маску другого и оба не являются статическими или кинематическими объектами; иначе `false`. |

### `class BulletPhysicsAdapter`

Реализация `IPhysicsBackend` поверх `btDiscreteDynamicsWorld` Bullet. Ведёт реестр `RigidBody` и тех из них, которые вставлены в мир, применяет настройки физики проекта (частота, подшаги, засыпание, невидимый пол, матрица слоёв), продвигает симуляцию с фиксированным шагом и преобразует contact manifold в `EventoContacto` начала, продолжения и окончания.

| Функция | Описание |
|---|---|
| `void sincronizarCuerpoEnMundo(RigidBody * body)` | Вставляет тело в мир или удаляет его оттуда в зависимости от наличия тела Bullet, коллайдера и активной симуляции: при входе назначает ему группу и маску слоя, покой и действующую гравитацию; если оно уже было в мире, обновляет составные подформы и его AABB, если он помечен грязным; при выходе удаляет его, очищает его состояние опоры и забывает его контакты. |
| `void sincronizarTodosEnMundo()` | Применяет `sincronizarCuerpoEnMundo` к каждому зарегистрированному телу. |
| `void olvidarContactosDe(Collider * quitado)` | Очищает контакты указанного коллайдера, удаляет его из списков контактов остальных зарегистрированных коллайдеров и удаляет пары предыдущего шага и ожидающие события, в которых он участвует. |
| `void aplicarConfiguracion()` | Читает настройки физики из `ConfigRendimiento`: если изменилась сигнатура слоёв, повторно вставляет тела с новыми группой и маской, добавляет или удаляет невидимый пол согласно `pisoInvisible` и, если изменился `dormir`, повторно применяет засыпание к телам мира. |
| `void aplicarReposo(RigidBody * body) const` | Принудительно устанавливает `DISABLE_DEACTIVATION` для тела Bullet, если засыпание отключено в проекте или тело не может засыпать; в противном случае возвращает в `ACTIVE_TAG` тело, у которого деактивация была отключена. |
| `static int grupoCapa(int capa)` | Возвращает группу столкновений Bullet для слоя проекта: бит `1 << (capa & 31)`. |
| `static int mascaraCapa(int capa)` | Возвращает маску столкновений Bullet для слоя согласно матрице слоёв конфигурации физики проекта. |
| `RigidBody * cuerpoRegistrado(const btCollisionObject * objeto) const` | Возвращает `RigidBody`, сохранённый в `userPointer` объекта Bullet, если он вставлен в мир и симуляция активна; `nullptr` для пола, неактивного тела или незарегистрированного тела. |
| `BulletPhysicsAdapter()` | Создаёт конфигурацию коллизий, диспетчер, широкую фазу DBVT, решатель последовательных импульсов и динамический мир с гравитацией `kGravedadPorDefectoY`; устанавливает фильтр слоёв и callback начала подшага, создаёт статический плоский пол на y = -1 и применяет настройки проекта. |
| `void stepSimulation(float deltaTime) override` | Применяет конфигурацию, синхронизирует тела и продвигает мир на `deltaTime` секунд с фиксированным шагом `1/hz` и ограничением подшагов, отмечая, было ли оно превышено. Затем обходит manifold-ы: обновляет состояние опоры и контакты каждого коллайдера и генерирует `EventoContacto` для каждой пары (начало или продолжение, с точкой наибольшего импульса), а также события окончания для пар, переставших соприкасаться. |
| `void addRigidBody(RigidBody * body) override` | Регистрирует тело (если у него есть тело Bullet), вставляет его в мир, если требуется, принудительно устанавливает `DISABLE_SIMULATION`, если его симуляция не активна, и применяет к нему текущую гравитацию мира. |
| `void removeRigidBody(RigidBody * body) override` | Удаляет тело из реестра и, если оно было вставлено, из мира Bullet, и забывает все контакты его коллайдера. |
| `std::vector<EventoContacto> tomarEventosContacto() override` | Возвращает события контактов, накопленные на последнем шаге, и очищает внутренний список. |
| `void tomarEventosContacto(std::vector<EventoContacto> & salida) override` | Помещает в `salida` события контактов, накопленные на последнем шаге, обменивая её хранилище с внутренним списком, который остаётся пустым; ни один из векторов не теряет ёмкость. |
| `void fijarGravedad(float x,float y,float z) override` | Задаёт гравитацию мира Bullet и распространяет её на каждое зарегистрированное тело с помощью `aplicarGravedadMundo`. |
| `void gravedad(float & x,float & y,float & z) const override` | Записывает в `x`, `y`, `z` текущую гравитацию мира; без мира возвращает (0, `kGravedadPorDefectoY`, 0). |
| `ResultadoRaycast raycast(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,std::uint32_t mascaraCapas) override` | Применяет конфигурацию, синхронизирует тела и выпускает луч из начала в заданном направлении до `alcance`, ограниченный слоями `mascaraCapas`. Возвращает ближайшее попадание с расстоянием, точкой, нормалью и задетым коллайдером (точным подколлайдером, если тело составное); без попадания `impacto` остаётся `false`. |
| `ResultadoRaycast raycastIgnorando(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,std::uint32_t mascaraCapas,const void * ignorarObjeto) override` | Как `raycast`, но собирает все попадания и возвращает ближайшее, коллайдер которого (или корневой коллайдер) не принадлежит объекту `ignorarObjeto`. Если `ignorarObjeto` равен `nullptr`, делегирует `raycast`. |
| `EstadisticasMundoFisico estadisticas() const override` | Возвращает количество активных и спящих нестатических тел мира, пары, перекрывающиеся в широкой фазе, и признак того, превысил ли последний шаг предел подшагов. |
| `void fijarAvisoPasoFijo(std::function<void (float)> aviso) override` | Сохраняет функцию, вызываемую в начале каждого фиксированного подшага Bullet с его длительностью; пустая функция отключает уведомление. |
| `static ParColliders ordenarPar(Collider * a,Collider * b)` | Возвращает пару коллайдеров, упорядоченную по адресу в памяти, чтобы `(a, b)` и `(b, a)` идентифицировали один и тот же контакт. |
| `static void alEmpezarSubpaso(btDynamicsWorld * mundo,btScalar paso)` | Callback pre-tick Bullet: получает адаптер из пользовательской информации мира и вызывает уведомление о фиксированном шаге с длительностью подшага, если оно задано. |
| `~BulletPhysicsAdapter()` | Удаляет невидимый пол из мира, если он был вставлен, и освобождает тело и форму пола, динамический мир, solver, широкую фазу, dispatcher и конфигурацию коллизий Bullet. |

### `struct BulletPhysicsAdapter::PuntoPaso`

Точка контакта шага симуляции: упорядоченная пара коллайдеров, мировая позиция, нормаль от первого коллайдера пары, приложенный импульс и признак того, что одно из тел является сенсором. Содержащий их вектор повторно используется между кадрами.

## [`Fisicas/BulletPhysicsAdapter.cpp`](../../FunshiEngineGL/src/Fisicas/BulletPhysicsAdapter.cpp)

### `struct BulletPhysicsAdapter::raycast::ClosestSubShapeCallback`

Локальный callback `BulletPhysicsAdapter::raycast`, производный от `btCollisionWorld::ClosestRayResultCallback`. Помимо ближайшего попадания, сохраняет в `subShapeIdx` индекс задетой подформы (или треугольника), чтобы определить суб-коллайдер составного тела.

| Функция | Описание |
|---|---|
| `ClosestSubShapeCallback(const btVector3 & from,const btVector3 & to)` | Создаёт callback для луча между `from` и `to` с `subShapeIdx`, равным -1. |
| `btScalar addSingleResult(btCollisionWorld::LocalRayResult & rayResult,bool normalInWorldSpace) override` | Регистрирует индекс подформы результата (`m_shapePart` или, если он отрицателен, `m_triangleIndex`; -1 при отсутствии локальной информации) и делегирует базовой реализации, возвращая её значение. |

### `struct BulletPhysicsAdapter::raycastIgnorando::AllHitsSubShapeCallback`

Локальный callback `BulletPhysicsAdapter::raycastIgnorando`, производный от `btCollisionWorld::AllHitsRayResultCallback`. Вместе с каждым попаданием луча сохраняет в `subShapeIndices` индекс задетой подформы или треугольника в том же порядке, что и объекты коллизии.

| Функция | Описание |
|---|---|
| `AllHitsSubShapeCallback(const btVector3 & from,const btVector3 & to)` | Создаёт callback, накапливающий все попадания луча между `from` и `to`. |
| `btScalar addSingleResult(btCollisionWorld::LocalRayResult & rayResult,bool normalInWorldSpace) override` | Добавляет в `subShapeIndices` индекс подформы или треугольника попадания (-1 при отсутствии локальной информации) и делегирует базовой реализации, возвращая её значение. |

## [`Fisicas/CascoConvexo.h`](../../FunshiEngineGL/src/Fisicas/CascoConvexo.h)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::unique_ptr<btConvexHullShape> crearCascoConvexo(const std::vector<vec3> & vertices,bool simplificar)` | Создаёт `btConvexHullShape` с заданными вершинами и оптимизирует его, оставляя только точки оболочки; если он вырождается, использует вершины как есть, а при `simplificar` и более чем `kMaxPuntosCasco` точках заменяет его приближённой оболочкой из `btShapeHull`. Возвращает `nullptr`, если вершин меньше 4. |

## [`Fisicas/ContactoFisico.h`](../../FunshiEngineGL/src/Fisicas/ContactoFisico.h)

### `enum TipoContacto`

Фаза контакта между двумя коллайдерами: `Inicio` (первый шаг, на котором они соприкасаются), `Persistencia` (продолжают соприкасаться) или `Fin` (перестали соприкасаться).

### `struct EventoContacto`

Событие контакта между двумя коллайдерами, отправляемое физическим бэкендом и `DetectorColisionesSinCuerpo`: два коллайдера, фаза (`TipoContacto`), точка и нормаль контакта, приложенный импульс и признак сенсорного контакта (без физического отклика).

## [`Fisicas/DetectorColisionesSinCuerpo.h`](../../FunshiEngineGL/src/Fisicas/DetectorColisionesSinCuerpo.h)

### `class DetectorColisionesSinCuerpo`

Геометрический детектор перекрытия для коллайдеров без `RigidBody`. Использует собственный `btCollisionWorld` для проверки пар, в которых хотя бы у одного объекта нет тела, не применяя физический отклик, и отправляет события контакта начала, продолжения и окончания, помеченные как сенсорные.

| Функция | Описание |
|---|---|
| `DetectorColisionesSinCuerpo()` | Создаёт конфигурацию коллизий, диспетчер, широкую фазу DBVT и `btCollisionWorld`, используемый для проверки пар. |
| `~DetectorColisionesSinCuerpo()` | Деструктор по умолчанию: освобождает мир коллизий и его компоненты Bullet. |
| `DetectorColisionesSinCuerpo(const DetectorColisionesSinCuerpo &) = delete` | Копирующий конструктор удалён: `DetectorColisionesSinCuerpo` не копируется. |
| `DetectorColisionesSinCuerpo & operator =(const DetectorColisionesSinCuerpo &) = delete` | Удалённый оператор копирующего присваивания: `DetectorColisionesSinCuerpo` нельзя копировать. |
| `std::vector<EventoContacto> detectar(ListaDE<GameObject * > * objetos)` | Обходит активные объекты с коллайдером, отбирает разверткой по X и матрицей слоёв пары, в которых хотя бы у одного коллайдера нет `RigidBody` и AABB соприкасаются, и проверяет их с помощью `contactPairTest`. Регистрирует контакты в коллайдерах и возвращает события начала, продолжения и окончания за кадр; при нулевом или пустом списке очищает историю и возвращает пустой вектор. |
| `void limpiar()` | Отбрасывает историю контактирующих пар предыдущего кадра. |
| `static ParColliders ordenarPar(Collider * a,Collider * b)` | Возвращает пару коллайдеров, упорядоченную по адресу в памяти, чтобы идентифицировать контакт независимо от порядка. |

## [`Fisicas/DetectorColisionesSinCuerpo.cpp`](../../FunshiEngineGL/src/Fisicas/DetectorColisionesSinCuerpo.cpp)

### `struct (анонимное)::EntradaCollider`

Данные активного коллайдера для прохода `DetectorColisionesSinCuerpo::detectar`: коллайдер, его форма Bullet, глобальное преобразование, AABB, наличие `RigidBody`, его слой коллизий и маска слоёв, с которыми он сталкивается.

### `struct (анонимное)::CallbackPar`

Callback `contactPairTest` Bullet, сохраняющий, был ли контакт в пределах допуска, а также точку и нормаль точки с минимальным расстоянием.

| Функция | Описание |
|---|---|
| `btScalar addSingleResult(btManifoldPoint & cp,const btCollisionObjectWrapper *,int,int,const btCollisionObjectWrapper *,int,int) override` | Если расстояние точки меньше или равно допуску контакта и лучшему зарегистрированному, отмечает контакт и сохраняет среднюю точку и нормаль. Возвращает 0. |

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `btTransform construirTransformBullet(const Transform & globalTransform)` | Преобразует глобальный `Transform` движка (перенос и вращение ось-угол в градусах) в `btTransform`; использует ось Y, если ось вращения нулевая. |
| `bool aabbSeSolapan(const btVector3 & minA,const btVector3 & maxA,const btVector3 & minB,const btVector3 & maxB)` | Возвращает `true`, если два выровненных по осям параллелепипеда перекрываются по всем трём осям с учётом допуска контакта в качестве запаса. |

## [`Fisicas/FormaFisicaTerreno.h`](../../FunshiEngineGL/src/Fisicas/FormaFisicaTerreno.h)

### `class FormaFisicaTerreno`

Форма коллизии Bullet для ландшафта, разбитая на блоки внутри `btCompoundShape` в локальном пространстве ландшафта. Каждый блок без дыр является `btHeightfieldTerrainShape` с собственным buffer высот, каждый блок с дырами — мешем `btBvhTriangleMeshShape` без вырезанных ячеек, а полностью пустой блок пропускается; сохраняет дочерние формы и их buffer живыми и позволяет перестраивать только блоки заданной области.

| Функция | Описание |
|---|---|
| `FormaFisicaTerreno()` | Конструктор по умолчанию: без блоков, с шагом 1 и блоками по 64 ячейки. |
| `~FormaFisicaTerreno()` | Деструктор по умолчанию: освобождает формы блоков, их меши и их буферы высот. |
| `FormaFisicaTerreno(const FormaFisicaTerreno &) = delete` | Копирующий конструктор удалён: `FormaFisicaTerreno` не копируется. |
| `FormaFisicaTerreno & operator =(const FormaFisicaTerreno &) = delete` | Удалённый оператор копирующего присваивания: `FormaFisicaTerreno` нельзя копировать. |
| `std::unique_ptr<btCompoundShape> construir(const funshi::assets::DatosTerrenoAsset & datos,int tamanoChunk=0,int paso=1)` | Собирает все блоки по данным ландшафта с указанными размером блока (0 = размер из ассета или 64) и шагом выборки и возвращает содержащую их составную форму, владение которой переходит к вызывающему. Если карта высот не соответствует разрешению, возвращает пустую составную форму. |
| `static int pasoSimplificado(const funshi::assets::DatosTerrenoAsset & datos,float celdaMaxima=0.5f)` | Возвращает наибольшую степень 2 (до 16), которая оставляет ячейки коллизий не больше `celdaMaxima` и делит ячейки ландшафта; 1, если ячейки уже такого размера или больше. |
| `void reconstruirRegion(btCompoundShape & compuesta,const funshi::assets::DatosTerrenoAsset & datos,int x0,int z0,int x1,int z1)` | Перестраивает блоки, касающиеся прямоугольника ячеек [`x0`, `x1`] × [`z0`, `z1`] (плюс одна граничная ячейка): удаляет их формы из составной, заново собирает их с текущим масштабом составной формы и пересчитывает их AABB. |
| `int bloquesPorLado() const` | Возвращает количество блоков на сторону сетки. |
| `int paso() const` | Возвращает используемый шаг выборки высот (1 = все вершины). |
| `int tamanoChunk() const` | Возвращает размер каждого блока в ячейках коллизии. |
| `int bloquesHeightfield() const` | Возвращает количество блоков-heightfield (с формой и без треугольного меша). |
| `int bloquesMalla() const` | Возвращает количество блоков, являющихся треугольными мешами из-за наличия дыр. |
| `int bloquesVacios() const` | Возвращает количество блоков без формы, поскольку они полностью пустые. |
| `void armarBloque(Bloque & bloque,const funshi::assets::DatosTerrenoAsset & datos,int bx,int bz,float origen[3]) const` | Освобождает предыдущую форму блока (`bx`, `bz`) и строит её заново: центрированный heightfield, если в блоке нет дыр, треугольный меш без ячеек-дыр, если они есть, или ничего, если блок полностью пустой. Записывает в `origen` локальную позицию дочерней формы внутри составной. |

### `struct FormaFisicaTerreno::Bloque`

Блок формы ландшафта: buffer высот heightfield, треугольный меш, если в блоке есть дыры, и итоговая форма коллизии (null, если блок полностью пустой).

## [`Fisicas/FormaFisicaTerreno.cpp`](../../FunshiEngineGL/src/Fisicas/FormaFisicaTerreno.cpp)

### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool esHuecoFino(const fa::DatosTerrenoAsset & datos,int cx,int cz)` | Возвращает `true`, если мелкая ячейка (`cx`, `cz`) ландшафта помечена как дыра в `holemap` (значение меньше 128). |
| `bool esHueco(const fa::DatosTerrenoAsset & datos,int paso,int cx,int cz)` | Возвращает `true`, если ячейка коллизии (`cx`, `cz`), охватывающая `paso` × `paso` мелких ячеек, является дырой, потому что большинство её мелких ячеек — дыры; `false`, если у ландшафта нет `holemap`. |
| `int pasoValido(int celdas,int paso)` | Возвращает наибольшую степень 2, не превышающую минимум из `paso` и 16, которая точно делит `celdas`. |

## [`Fisicas/IPhysicsBackend.h`](../../FunshiEngineGL/src/Fisicas/IPhysicsBackend.h)

### `struct ResultadoRaycast`

Результат raycast физического мира: признак попадания, расстояние, точка и нормаль попадания и задетый `Collider`.

### `struct EstadisticasMundoFisico`

Диагностические счётчики физического мира: активные и спящие тела, пары широкой фазы и признак того, что последний шаг потребовал больше подшагов, чем допускает предел.

### `class IPhysicsBackend`

Интерфейс бэкенда физической симуляции, используемый `PhysicsEngine`: шаг симуляции, добавление и удаление `RigidBody`, события контакта, глобальная гравитация, raycast, статистика и уведомление о фиксированном подшаге. `BulletPhysicsAdapter` реализует его поверх Bullet.

| Функция | Описание |
|---|---|
| `virtual ~IPhysicsBackend() = default` | Виртуальный деструктор по умолчанию. |
| `virtual void stepSimulation(float deltaTime) = 0` | Продвигает симуляцию на `deltaTime` секунд. Чисто виртуальный. |
| `virtual void addRigidBody(RigidBody * body) = 0` | Регистрирует `RigidBody` в физическом мире. Чисто виртуальный. |
| `virtual void removeRigidBody(RigidBody * body) = 0` | Удаляет `RigidBody` из физического мира. Чисто виртуальный. |
| `virtual std::vector<EventoContacto> tomarEventosContacto() = 0` | Возвращает и потребляет события контактов, сгенерированные последним шагом. Чисто виртуальный. |
| `virtual void tomarEventosContacto(std::vector<EventoContacto> & salida)` | Заменяет содержимое `salida` событиями контактов последнего шага и потребляет их, чтобы вызывающий код, работающий каждый кадр, сохранял ёмкость вектора. Реализация по умолчанию копирует результат `tomarEventosContacto()`. |
| `virtual void fijarGravedad(float x,float y,float z) = 0` | Задаёт глобальную гравитацию мира. Чисто виртуальный метод. |
| `virtual void gravedad(float & x,float & y,float & z) const = 0` | Записывает текущую глобальную гравитацию в три выходных параметра. Чисто виртуальный. |
| `virtual ResultadoRaycast raycast(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,std::uint32_t mascaraCapas) = 0` | Выпускает луч из начала в заданном направлении до `alcance` против слоёв `mascaraCapas` (бит 0 = слой 0) и возвращает попадание. Чисто виртуальный. |
| `virtual ResultadoRaycast raycastIgnorando(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,std::uint32_t mascaraCapas,const void * ignorarObjeto)` | Raycast, исключающий объект `ignorarObjeto`. Реализация по умолчанию игнорирует этот параметр и делегирует `raycast`. |
| `virtual EstadisticasMundoFisico estadisticas() const` | Возвращает статистику мира; реализация по умолчанию возвращает все счётчики равными нулю. |
| `virtual void fijarAvisoPasoFijo(std::function<void (float)> aviso) = 0` | Задаёт функцию, которую бэкенд вызывает в начале каждого фиксированного подшага с его длительностью; пустая функция не уведомляет. Чисто виртуальный метод. |

## [`Fisicas/PhysicsEngine.h`](../../FunshiEngineGL/src/Fisicas/PhysicsEngine.h)

### `class PhysicsEngine`

Фасад физического мира, используемый остальной частью движка без раскрытия Bullet. Владеет `IPhysicsBackend`, внедрённым через конструктор (по умолчанию `BulletPhysicsAdapter`), и делегирует ему все операции; при отсутствии бэкенда возвращает нейтральные значения.

| Функция | Описание |
|---|---|
| `PhysicsEngine()` | Создаёт фасад с `BulletPhysicsAdapter` в качестве бэкенда. |
| `explicit PhysicsEngine(std::unique_ptr<IPhysicsBackend> backend)` | Создаёт фасад с полученным бэкендом, принимая владение им; может быть `nullptr` для работы без физического мира. |
| `~PhysicsEngine()` | Деструктор по умолчанию: уничтожает backend. |
| `PhysicsEngine(const PhysicsEngine &) = delete` | Копирующий конструктор удалён: `PhysicsEngine` не копируется. |
| `PhysicsEngine & operator =(const PhysicsEngine &) = delete` | Удалённый оператор копирующего присваивания: `PhysicsEngine` нельзя копировать. |
| `void stepSimulation(float deltaTime)` | Продвигает симуляцию backend на `deltaTime` секунд; без backend ничего не делает. |
| `EstadisticasMundoFisico estadisticas() const` | Возвращает статистику бэкенда или нулевые счётчики, если бэкенда нет. |
| `void addRigidBody(RigidBody * body)` | Регистрирует тело в бэкенде, если он существует. |
| `void removeRigidBody(RigidBody * body)` | Удаляет тело из backend, если оно существует. |
| `std::vector<EventoContacto> tomarEventosContacto()` | Возвращает и потребляет события контактов backend; без backend возвращает пустой вектор. |
| `void tomarEventosContacto(std::vector<EventoContacto> & salida)` | Заменяет содержимое `salida` событиями контактов бэкенда и потребляет их; без бэкенда оставляет `salida` пустым. |
| `void fijarGravedad(float x,float y,float z)` | Задаёт глобальную гравитацию в бэкенде, если он существует. |
| `void gravedad(float & x,float & y,float & z) const` | Записывает гравитацию бэкенда в выходные параметры; без бэкенда возвращает (0, `kGravedadPorDefectoY`, 0). |
| `ResultadoRaycast raycast(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,std::uint32_t mascaraCapas=0xFFFFFFFFu)` | Делегирует raycast бэкенду против слоёв `mascaraCapas` (по умолчанию всех); без бэкенда возвращает результат без попадания. |
| `ResultadoRaycast raycastIgnorando(float ox,float oy,float oz,float dx,float dy,float dz,float alcance,std::uint32_t mascaraCapas,const void * ignorarObjeto)` | Делегирует бэкенду raycast, исключающий объект `ignorarObjeto`; без бэкенда возвращает результат без попадания. |
| `void fijarAvisoPasoFijo(std::function<void (float)> aviso)` | Передаёт бэкенду функцию, вызываемую в начале каждого фиксированного подшага, если бэкенд есть. |
