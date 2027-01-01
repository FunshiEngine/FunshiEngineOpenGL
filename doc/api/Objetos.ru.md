# Справочник API — Objetos

[Español](Objetos.md) · [English](Objetos.en.md) · [Português](Objetos.pt.md) · **Русский** · [Deutsch](Objetos.de.md) · [日本語](Objetos.ja.md)

Объекты сцены движка: `GameObject` и его варианты, его идентификатор времени выполнения, уникальные имена и реестр тегов. Включает глубокое копирование объектов и компонентов посредством их двоичной сериализации, буфер обмена компонентов и префабы с их библиотекой, которые сохраняют и повторно создают поддеревья объектов.

Каждый файл `FunshiEngineGL/src/` приводится со своими классами, структурами, объединениями и перечислениями; под каждым типом — таблица со всеми его функциями-членами. Функции, не принадлежащие типу (свободные, уровня пространства имён или внутренние для файла), перечислены в конце каждого файла.

## Файлы в корне `Objetos/`

### [`Objetos/ClonadorObjetos.h`](../../FunshiEngineGL/src/Objetos/ClonadorObjetos.h)

#### `class ClonadorObjetos`

Статическая утилита глубокого копирования объектов и компонентов через цикл двоичной сериализации и десериализации каждого компонента. Ничего не вставляет в сцену: возвращает копии с их целевым родителем, чтобы вызывающая сторона их вставила.

| Функция | Описание |
|---|---|
| `static std::vector<std::pair<std::unique_ptr<GameObject>,GameObject * >> clonar(GameObject * original,GameObject * padre,std::vector<std::string> tomados)` | Клонирует `original` и всё его поддерево и возвращает в прямом порядке пары (копия, целевой родитель), где корень прикрепляется к `padre`. `tomados` — занятые имена, к которым добавляются присвоенные, чтобы каждая копия получила уникальное имя; возвращает пустой вектор, если `original` равен null. |
| `static std::unique_ptr<Component> clonarComponente(Component * origen,GameObject & destino)` | Клонирует один компонент для `destino`, не добавляя его к объекту. Возвращает `nullptr`, если компонент является `Transform`, если для его типа нет фабрики или если десериализация не удалась. |
| `static std::string nombreLibre(const std::string & base,std::vector<std::string> & tomados)` | Возвращает `base`, если его нет в `tomados`, или первый свободный вариант `base 1`, `base 2` и т. д., и добавляет его в `tomados`. Возвращает пустую строку, если `base` пуст. |

### [`Objetos/ClonadorObjetos.cpp`](../../FunshiEngineGL/src/Objetos/ClonadorObjetos.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::unique_ptr<Component> clonarComponenteInterno(Component * origen,GameObject & destino,bool permitirTransform)` | Клонирует компонент, записывая его двоичную сериализацию в память и считывая её в новый компонент, созданный `ComponentFactory` для `destino`. `Transform` пропускается, если только `permitirTransform` не равен `true`; в этом случае данные загружаются в существующий `Transform` и возвращается `nullptr`; также возвращает `nullptr`, если для типа нет фабрики или чтение не удалось. |
| `bool copiarComponente(GameObject * destino,Component * origen)` | Копирует компонент в целевой объект: для `Transform` перезаписывает существующий, а для остальных добавляет клон к объекту. Возвращает `false`, если какой-либо указатель равен null или клонирование не удалось. |
| `void clonarNodo(GameObject * original,GameObject * padre,std::vector<std::string> & tomados,std::vector<std::pair<std::unique_ptr<GameObject>,GameObject * >> & salida)` | Создаёт копию `original` с её тегом, состоянием, свободным именем и копиями компонентов, добавляет её в `salida` вместе с `padre` и рекурсивно повторяет для каждого дочернего `GameObject`, используя копию в качестве родителя. |

### [`Objetos/GameObject.h`](../../FunshiEngineGL/src/Objetos/GameObject.h)

#### `class GameObject`

Игровой объект сцены: `Entity` с компонентами и иерархией потомков, к которой он добавляет идентификатор, имя длиной до 255 байт, состояние активности, размер, тег, индикатор несохранённых изменений и уникальный `ObjetoHandle` времени выполнения. Сериализует собственные атрибуты в двоичный файл сцены, в каждом кадре обновляет свои скрипты и компоненты и сравнивается с другими объектами по расстоянию до своей позиции.

| Функция | Описание |
|---|---|
| `explicit GameObject(Entity * origin)` | Создаёт объект как потомка сущности `origin`, назначает ему новый handle времени выполнения и регистрирует его тег `Untagged`. |
| `GameObject()` | Создаёт объект без родителя, назначает ему новый handle времени выполнения и регистрирует его тег `Untagged`. |
| `const char * getName() const` | Возвращает имя объекта как строку, оканчивающуюся нулём. |
| `bool setName(std::string_view nuevoNombre)` | Копирует `nuevoNombre` в буфер имени; если оно не помещается в 255 байт, усекает его, сообщает об этом в поток ошибок и возвращает `false`. |
| `int compareTo(GameObject * other) override` | Сравнивает объекты по расстоянию их позиций до начала координат: возвращает -1, если этот объект ближе, 1, если дальше, и 0, если расстояния равны или у одного из объектов нет `Transform`. |
| `float distanciaA(GameObject * other)` | Возвращает евклидово расстояние между позициями обоих объектов или `FLT_MAX`, если у одного из них нет `Transform`. |
| `void setId(int id)` | Назначает идентификатор объекта. |
| `void setState(bool state)` | Включает или отключает объект. |
| `void setTam(int tam)` | Назначает значение размера объекта. |
| `void setColor(color cor)` | Назначает цвет компоненту `Color` объекта, если он есть. |
| `const float * getColor(float * & arr,int tam)` | Возвращает вектор цвета компонента `Color`; параметры не используются, и у объекта должен быть этот компонент. |
| `~GameObject() = default` | Деструктор по умолчанию. |
| `Color * getColor()` | Возвращает компонент `Color` объекта или `nullptr`, если его нет. |
| `int getId()` | Возвращает идентификатор объекта. |
| `bool getState()` | Возвращает собственное состояние активности объекта. |
| `bool estaActivoEnJerarquia() const` | Возвращает `true`, если объект и все его предки `GameObject` активны, проходя до 256 уровней. |
| `int getTam()` | Возвращает значение размера объекта. |
| `const std::string & getTag() const` | Возвращает тег объекта. |
| `void setTag(std::string tag)` | Назначает тег (`Untagged`, если он пуст), увеличивает глобальный счётчик ревизий, если тег изменился, и регистрирует его в `TagRegistry`. |
| `static std::uint64_t revisionEtiquetas()` | Возвращает глобальный счётчик, который увеличивается каждый раз, когда меняется тег любого `GameObject`. |
| `ObjetoHandle getHandle() const` | Возвращает runtime-хэндл объекта. |
| `bool isDirty() const` | Возвращает `true`, если у объекта есть несохранённые изменения. |
| `void setDirty(bool sucio)` | Помечает объект как изменённый с момента последнего сохранения или снимает эту отметку. |
| `std::uint32_t serializeFlags() const override` | Возвращает флаг расширенного имени, если имя превышает 24 байта, иначе 0. |
| `void serializeLocalAtributes() override` | Записывает в двоичный файл состояние, идентификатор, размер и имя, усечённое до 24 байт, затем компоненты, блок тега `TAG1` и, если имя длиннее, блок `NAM1` с полным именем. |
| `void deserializeLocalAtributes() override` | Читает из двоичного формата состояние, идентификатор, размер, короткое имя и компоненты; затем читает тег `TAG1`, если он есть (устанавливает ошибку в потоке, если он недопустим), и в формате 2 или выше — полное имя из блока `NAM1`. |
| `virtual void update(float deltaTime)` | Если объект активен в иерархии, синхронизирует `RigidBody` с физикой и обходит компоненты, вызывая `actualizar` в скриптах и `onUpdate` во всех. |
| `bool saveEntity(std::string filename) override` | Сериализует объект в файл `ObjectN<id>.db` внутри папки `filename`. Возвращает `false`, если не удалось открыть или записать. |
| `bool loadEntity(std::string filename) override` | Считывает объект из файла `ObjectN<id>.db` папки `filename`. Возвращает `false`, если файл не удалось открыть. |
| `bool saveEntity(std::ostream & salida)` | Записывает в `salida` те же байты, что `saveEntity(filename)` оставляет в `ObjectN<id>.db`. Возвращает `false`, если поток не в исправном состоянии в начале или оказывается в состоянии ошибки. |
| `bool loadEntity(std::istream & entrada)` | Читает объект из `entrada` так же, как `loadEntity(filename)` из его файла. Возвращает `false`, если поток не в исправном состоянии в начале. |

### [`Objetos/GameObject.cpp`](../../FunshiEngineGL/src/Objetos/GameObject.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::size_t longitudSeguraNombre(const char * buf,std::size_t capacidad)` | Возвращает длину имени, хранящегося в буфере фиксированного размера, до первого нулевого символа или `capacidad - 1`, если он не найден. |
| `ObjetoHandle asignarHandleRuntime()` | Возвращает новый `ObjetoHandle`, взятый из глобального атомарного счётчика, начинающегося с 1. |
| `std::uint64_t & contadorRevisionEtiquetas()` | Возвращает ссылку на статический счётчик ревизий тегов, начинающийся с 1. |

### [`Objetos/GameObjectFactory.h`](../../FunshiEngineGL/src/Objetos/GameObjectFactory.h)

#### `class GameObjectFactory`

Статическая фабрика объектов сцены, создающая `SimpleObject` с именем, которое не повторяется в указанном дереве сцены.

| Функция | Описание |
|---|---|
| `static std::unique_ptr<GameObject> createSimpleObject(const GameObject * raiz=nullptr)` | Создаёт `SimpleObject` с именем по умолчанию `Objeto N`, выбирая первый свободный номер в дереве `raiz`. |
| `static std::unique_ptr<GameObject> createSimpleObject(const GameObject * raiz,const std::string & nombre)` | Создаёт `SimpleObject` с `nombre`; если имя уже используется в дереве `raiz`, добавляет числовой суффикс начиная с 2, а если оно пустое, использует имя по умолчанию `Objeto N`. |
| `static std::unique_ptr<GameObject> createSimpleObjectSinNombre(const GameObject * raiz)` | Создаёт безымянный `SimpleObject` для вызывающего, который сразу даёт ему имя, и продвигает счётчик `Objeto N` так же, как `createSimpleObject(raiz)`, чтобы последующие имена по умолчанию не менялись. |

### [`Objetos/NombreUnico.h`](../../FunshiEngineGL/src/Objetos/NombreUnico.h)

#### `struct NombresUnicos::SufijosEnUso`

Какие имена вида `base` и `base N` заняты: используется ли сама база и какие числа N заняты.

| Функция | Описание |
|---|---|
| `void anotar(const char * nombre,const std::string & baseBuscada)` | Отмечает базу как занятую, если `nombre` равен `baseBuscada`, или добавляет его номер, если `nombre` имеет вид `baseBuscada N`; пустые имена игнорирует. |
| `int primerLibreDesde(int desde)` | Сортирует занятые номера и возвращает первое N не меньше `desde`, для которого `base N` свободно. |

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline void recolectar(const GameObject * nodo,std::vector<std::string> & nombres)` | Добавляет в `nombres` непустые имена `nodo` и всего его поддерева. |
| `inline std::vector<std::string> enUso(const GameObject * raiz)` | Возвращает все непустые имена дерева `raiz`, который может быть null. |
| `inline std::string porDefecto(const std::string & base,int & contador,const GameObject * raiz)` | Возвращает первое имя `base N`, не используемое в дереве `raiz`, начиная проверку с `contador`, и обновляет `contador` выбранным номером. |
| `inline bool sufijoNumerico(const char * nombre,const std::string & base,int & sufijo)` | Возвращает `true`, если `nombre` — это ровно `base`, пробел и число не меньше 1, записанное так, как его записывает `std::to_string` (без знака и ведущих нулей), и помещает это число в `sufijo`. |
| `inline void anotarSubarbol(const GameObject * nodo,const std::string & base,SufijosEnUso & uso)` | Отмечает в `uso` имена `nodo` и всего его поддерева, равные `base` или `base N`, не копируя их. |
| `inline void avanzarContador(const std::string & base,int & contador,const GameObject * raiz)` | Устанавливает `contador` в то же значение, что и `porDefecto(base, contador, raiz)`, — первое свободное `base N`, начиная с `contador`, не собирая имя и не копируя имена дерева. |

### [`Objetos/ObjetoEscena.h`](../../FunshiEngineGL/src/Objetos/ObjetoEscena.h)

#### `class ObjetoEscena`

Структурный корневой объект каждой сцены: `SimpleObject` с именем `Scene`, от которого зависят все сущности сцены и который создаётся с компонентом `PropiedadesEscena`.

| Функция | Описание |
|---|---|
| `void init()` | Присваивает имя `Scene` и добавляет компонент `PropiedadesEscena`. |
| `explicit ObjetoEscena(Entity * origin)` | Создаёт корневой объект как потомка `origin` и инициализирует его с `init`. |
| `ObjetoEscena()` | Создаёт корневой объект без родителя и инициализирует его с `init`. |

### [`Objetos/ObjetoHandle.h`](../../FunshiEngineGL/src/Objetos/ObjetoHandle.h)

#### `struct ObjetoHandle`

Неизменяемый и возрастающий идентификатор времени выполнения `GameObject`; не сериализуется и не используется повторно. Значение 0 обозначает недействительный handle.

| Функция | Описание |
|---|---|
| `bool valido() const` | Возвращает `true`, если значение handle отлично от 0. |
| `explicit operator bool() const` | Явное преобразование в `bool`: `true`, если handle допустим. |
| `bool operator ==(const ObjetoHandle & otro) const` | Возвращает `true`, если у обоих handle одинаковое значение. |
| `bool operator !=(const ObjetoHandle & otro) const` | Возвращает `true`, если у handle разные значения. |

### [`Objetos/PortapapelesComponente.h`](../../FunshiEngineGL/src/Objetos/PortapapelesComponente.h)

#### `class PortapapelesComponente`

Глобальный буфер обмена в памяти для копирования и вставки компонентов между объектами или сценами: хранит канонический тип и сериализованную двоичную копию, не удерживая указателей на исходный компонент. Позволяет вставить новый компонент с соблюдением правил каталога или перезаписать значения существующего компонента того же типа.

| Функция | Описание |
|---|---|
| `static PortapapelesComponente & instancia()` | Возвращает единственный экземпляр буфера обмена. |
| `bool copiar(Component & componente)` | Сохраняет канонический тип и двоичную сериализацию компонента. Возвращает `false`, если тип предназначен только для корня или сериализация не удаётся либо оказывается пустой. |
| `bool tieneDatos() const` | Возвращает `true`, если есть скопированные тип и данные. |
| `const std::string & tipo() const` | Возвращает канонический тип скопированного компонента. |
| `const std::vector<char> & bytes() const` | Возвращает байты скопированной сериализации. |
| `void limpiar()` | Очищает тип и данные буфера обмена. |
| `static bool capturarBytes(Component & componente,std::vector<char> & salida)` | Сериализует компонент в `salida`; возвращает `false` при ошибке или пустом результате. |
| `static bool aplicarBytes(Component & componente,GameObject & destino,const std::vector<char> & datos)` | Загружает `datos` в компонент и вызывает `onLoaded` с `destino`; если это коллайдер, сохраняет `Transform` целевого объекта. Возвращает `false`, если данные пусты или чтение не удалось. |
| `bool puedePegarComoNuevo(const GameObject & destino) const` | Возвращает `true`, если данные есть и каталог позволяет добавить этот тип в `destino` (он не только для корня, у него есть фабрика, соблюдается уникальность и выполняется предусловие). |
| `bool coincideTipo(const Component & destinoComp) const` | Возвращает `true`, если есть данные и `destinoComp` имеет тот же канонический тип, что и скопированный компонент. |
| `std::unique_ptr<Component> crearCopiaPara(GameObject & destino) const` | Создаёт новый компонент скопированного типа для `destino` и загружает в него данные; возвращает `nullptr`, если его нельзя вставить как новый или создание либо загрузка не удались. |
| `bool pegarValoresEn(Component & destinoComp,GameObject & destinoObj) const` | Перезаписывает значения `destinoComp` скопированными данными, если он того же типа; возвращает `false` в противном случае или если загрузка не удалась. |

### [`Objetos/PortapapelesComponente.cpp`](../../FunshiEngineGL/src/Objetos/PortapapelesComponente.cpp)

#### `struct (анонимное)::EstadoTransform`

Копия позиции, поворота, масштаба и флагов `Transform`, используемая для его сохранения при вставке значений в коллайдер.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `EstadoTransform guardarTransform(const Transform * t)` | Сохраняет позицию, поворот, масштаб и флаги `Transform` в `EstadoTransform`; если указатель нулевой, возвращает его помеченным как недопустимый. |
| `void restaurarTransform(Transform * t,const EstadoTransform & s)` | Восстанавливает в `Transform` сохранённые значения, если оба допустимы. |
| `std::string tipoCanonico(const std::string & tipoCrudo)` | Возвращает каноническое имя типа компонента согласно `CatalogoComponentes` или простое имя типа, если он не внесён в каталог. |

### [`Objetos/Prefab.h`](../../FunshiEngineGL/src/Objetos/Prefab.h)

#### `class Prefab`

Префаб: поддерево `GameObject`, сохранённое в двоичном файле `.prefab` (заголовок `PREB` и версия), которое можно инстанцировать несколько раз. Хранит свойства, компоненты и потомков каждого объекта, а при повторном инстанцировании создаёт новые объекты, сохраняющие имена и теги, с идентификаторами, переназначенными сценой.

| Функция | Описание |
|---|---|
| `explicit Prefab(const std::string & nombre)` | Создаёт префаб с этим именем и устанавливает его путь в `Prefabs/<nombre>.prefab` корня ассетов, создавая папку, если её нет. |
| `static std::unique_ptr<Prefab> desdeArchivo(const std::string & ruta)` | Создаёт префаб, связанный с конкретным файлом; его имя — имя файла без расширения. |
| `~Prefab() = default` | Деструктор по умолчанию. |
| `bool guardarDesdeObjeto(GameObject * raiz,EditorController * editor)` | Записывает в файл префаба заголовок и поддерево `raiz`; `editor` не используется. Возвращает `false`, если файл не открывается или запись не удалась. |
| `GameObject * instanciar(EditorController * editor,GameObject * padre=nullptr)` | Десериализует поддерево и вставляет его в сцену через `EditorController::createGameObject` под `padre`, обновляя твёрдые тела; возвращает корень экземпляра или `nullptr`, если редактора нет или файл не удалось прочитать. |
| `std::vector<std::pair<std::unique_ptr<GameObject>,GameObject * >> deserializarNodos(GameObject * padre=nullptr,AssetManager * assets=nullptr) const` | Читает файл префаба и возвращает объекты поддерева в прямом порядке как пары (объект, родитель), не вставляя их в сцену; возвращает пустой вектор, если файл не существует, заголовок недопустим или данные повреждены. |
| `const std::string & getNombre() const` | Возвращает имя префаба. |
| `const std::string & getRutaArchivo() const` | Возвращает путь к файлу префаба. |
| `bool existeArchivo() const` | Возвращает `true`, если файл префаба существует на диске. |
| `static bool validarArchivo(const std::string & ruta)` | Проверяет заголовок файла префаба (магическое число и версию от 1 до текущей) и читает следующее 32-битное целое, требуя, чтобы оно не было 0. Возвращает `false`, если файл не открывается или не удовлетворяет этим условиям. |
| `std::string rutaParaNombre(const std::string & nombre) const` | Возвращает путь `Prefabs/<nombre>.prefab` внутри корня ассетов, создавая папку `Prefabs`, если она не существует. |

### [`Objetos/Prefab.cpp`](../../FunshiEngineGL/src/Objetos/Prefab.cpp)

#### `struct (анонимное)::GameObjectProps`

Свойства `GameObject`, прочитанные из файла префаба: состояние, идентификатор, размер, имя и тег.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void escribirGameObjectProps(GameObject * obj,std::ofstream & out)` | Записывает в поток состояние, идентификатор, размер, имя, обрезанное до 24 байт, блок тега `TAG1` и блок `NAM1` с полным именем. |
| `GameObjectProps leerGameObjectProps(std::ifstream & in,std::uint32_t versionPrefab)` | Считывает свойства объекта, записанные `escribirGameObjectProps`; если блок тега недопустим, использует `Untagged` и откатывает поток, а полное имя из `NAM1` считывает только в версии 3 и выше. |
| `std::string obtenerNombreComponente(const Component * comp)` | Возвращает простое имя динамического типа компонента без пространства имён и префикса класса. |
| `void escribirArbol(GameObject * obj,std::ofstream & out)` | Рекурсивно записывает объект в поток: его свойства, количество компонентов, каждый компонент с именем типа, размером в байтах и данными, а затем количество дочерних `GameObject` и каждый из них. |
| `bool leerArbolDiferido(std::ifstream & in,GameObject * padre,std::uint32_t versionPrefab,AssetManager * assets,std::vector<std::pair<std::unique_ptr<GameObject>,GameObject * >> & salida)` | Рекурсивно считывает объект из потока и создаёт его как `SimpleObject` с идентификатором 0, не вставляя в сцену; создаёт компоненты через `ComponentFactory` (начиная с версии 2 пропускает компоненты неизвестного типа) и добавляет в `salida` пару (объект, родитель) в прямом порядке. Возвращает `false`, если данные недопустимы или усечены. |

### [`Objetos/PrefabLibrary.h`](../../FunshiEngineGL/src/Objetos/PrefabLibrary.h)

#### `class PrefabLibrary`

Библиотека префабов из папки `Prefabs` корня ассетов: поддерживает кэш по имени и кэш по каноническому пути и позволяет перезагружать, создавать, получать, перечислять, удалять и переименовывать префабы.

| Функция | Описание |
|---|---|
| `explicit PrefabLibrary() = default` | Конструктор по умолчанию: создаёт библиотеку с пустыми кэшами. |
| `~PrefabLibrary() = default` | Деструктор по умолчанию: освобождает кешированные префабы. |
| `void recargar()` | Очищает кэши и регистрирует префаб для каждого файла `.prefab` в папке префабов; если папки нет, не создаёт её. |
| `void limpiar()` | Освобождает все записи кэшей по имени и по пути. |
| `Prefab * crearPrefab(const std::string & nombre,GameObject * raiz,EditorController * editor)` | Сохраняет новый префаб на основе `raiz` и добавляет его в кэш, добавляя к имени числовой суффикс, если оно уже существует. Возвращает `nullptr`, если `raiz` равен null или является корнем сцены, либо если сохранение не удалось. |
| `Prefab * obtener(const std::string & nombre)` | Возвращает префаб с этим именем из кэша или, если его файл существует и допустим, регистрирует и возвращает его; возвращает `nullptr`, если префаба нет или файл недопустим. |
| `Prefab * obtenerPorRuta(const std::string & ruta)` | Возвращает префаб конкретного файла, используя канонический путь как ключ кэша; если его нет в кэше, проверяет файл и регистрирует его. Возвращает `nullptr`, если файл не существует или недопустим. |
| `std::vector<std::string> listarNombres() const` | Возвращает имена префабов из кэша по имени. |
| `bool borrar(const std::string & nombre)` | Удаляет файл `.prefab`, если он существует, и удаляет префаб из кэша; всегда возвращает `true`. |
| `bool renombrar(const std::string & viejoNombre,const std::string & nuevoNombre)` | Переименовывает файл префаба и переносит его запись кеша под новое имя. Возвращает `false`, если новое имя уже есть в кеше или исходный файл не существует. |
| `std::string directorioPrefabs() const` | Возвращает путь к папке `Prefabs` внутри корня ассетов. |

### [`Objetos/SimpleObject.h`](../../FunshiEngineGL/src/Objetos/SimpleObject.h)

#### `class SimpleObject`

`GameObject` без собственной геометрии, содержащий только компоненты (например, `Transform`, источники света или сетки); это класс объектов, создаваемых `GameObjectFactory`, и база для `ObjetoEscena`.

| Функция | Описание |
|---|---|
| `explicit SimpleObject(Entity * origin)` | Создаёт объект как потомка сущности `origin`. |
| `SimpleObject()` | Создаёт объект без родителя. |

### [`Objetos/TagRegistry.h`](../../FunshiEngineGL/src/Objetos/TagRegistry.h)

#### `class TagRegistry`

Статический реестр набора известных тегов, упорядоченный по алфавиту и основанный на наборе по умолчанию (`Untagged`, `gameObject`, `camara` и т. д.).

| Функция | Описание |
|---|---|
| `static void registrar(const std::string & tag)` | Добавляет тег в множество, если он не пуст. |
| `static std::vector<std::string> registrados()` | Возвращает зарегистрированные теги в алфавитном порядке. |
| `static void reiniciarPorDefecto()` | Сбрасывает множество тегов к значениям по умолчанию. |
| `static std::set<std::string> & tags()` | Возвращает статическое множество тегов, инициализируемое значениями по умолчанию при первом обращении. |

## Objetos/Componentes/Audio

Аудиокомпоненты, прикрепляемые к `GameObject`. `AudioSource` воспроизводит глобальный или пространственный звуковой эффект, а `Musica` хранит упорядоченный список треков, которые движок воспроизводит с перекрёстным переходом; оба хранят пути к файлам и делегируют воспроизведение `AudioEngine`, который сцена внедряет в них в режиме play.

### [`Objetos/Componentes/Audio/AudioSource.h`](../../FunshiEngineGL/src/Objetos/Componentes/Audio/AudioSource.h)

#### `class AudioSource`

Компонент источника звука: хранит путь к клипу, громкость, зацикливание, автоматическое воспроизведение при входе в режим play и признак глобального (2D) или пространственного (3D) звука. Воспроизводит и останавливает клип через внедрённый `AudioEngine` и, если звук пространственный, каждый кадр обновляет позицию звука по позиции объекта.

| Функция | Описание |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Записывает компонент в двоичном виде: заголовок `AUD1` с версией и длиной полезной нагрузки, путь к клипу относительно корня ассетов проекта, громкость и флаги зацикливания, автовоспроизведения и пространственности. Ничего не делает, если поток недопустим. |
| `void deserializeComponent(std::istream * file) override` | Читает компонент из двоичного формата, принимая формат с заголовком `AUD1` и формат без заголовка, и преобразует путь в абсолютный. Устанавливает `failbit`, если заголовок или длина пути недопустимы; в формате без заголовка, если флаг пространственного звука отсутствует, оставляет его равным `false`. |
| `AudioSource() = default` | Конструктор по умолчанию: без клипа, громкость 1, без зацикливания, без автоматического воспроизведения, глобальный звук и без движка. |
| `void setMotor(AudioEngine * m)` | Назначает невладеющий `AudioEngine`, который компонент использует для воспроизведения. |
| `AudioEngine * getMotor() const` | Возвращает назначенный `AudioEngine` или `nullptr`, если его нет. |
| `const std::string & getRutaClip() const` | Возвращает абсолютный путь к аудиофайлу. |
| `void setRutaClip(std::string ruta)` | Назначает путь к аудиофайлу. |
| `float getVolume() const` | Возвращает громкость клипа. |
| `void setVolume(float v)` | Назначает громкость клипа, которая применяется при следующем воспроизведении. |
| `bool isLoop() const` | Возвращает, воспроизводится ли клип в цикле. |
| `void setLoop(bool b)` | Указывает, воспроизводится ли клип в цикле. |
| `bool isReproduccionAutomatica() const` | Возвращает, воспроизводится ли клип автоматически при входе в play. |
| `void setReproduccionAutomatica(bool b)` | Указывает, воспроизводится ли клип автоматически при входе в play. |
| `bool isEspacial() const` | Возвращает `true`, если звук пространственный (3D), и `false`, если глобальный (2D). |
| `void setEspacial(bool b)` | Выбирает между пространственным (3D, `true`) и глобальным (2D, `false`) звуком. |
| `void onUpdate(GameObject & owner,float deltaTime) override` | Если звук пространственный и звучит, передаёт движку текущую глобальную позицию `owner` для текущего handle; иначе ничего не делает. Ставит позицию в очередь, только если она изменилась с последней отправленной для того же handle и движка; после каждого `reproducir` или `detener` следующая отправляется всегда. |
| `void reproducir()` | Останавливает предыдущее воспроизведение и ставит в очередь движка воспроизведение клипа с настроенными громкостью и зацикливанием, сохраняя возвращённый handle. Если движок не назначен, выводит предупреждение в `std::cerr` и не воспроизводит. |
| `void detener()` | Останавливает в движке звук текущего хэндла, если он есть, и помечает компонент как не воспроизводящийся. |
| `bool isReproduciendo() const` | Возвращает `true`, если последнее воспроизведение получило допустимый handle и не было остановлено из компонента. |

### [`Objetos/Componentes/Audio/AudioSource.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Audio/AudioSource.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool siguenBytesDeOtroBloqueLegacy(std::istream & file)` | При чтении `AudioSource` в двоичном формате без заголовка просматривает, не потребляя, следующие байты и возвращает `true`, если они принадлежат другому блоку (маркер тега `TAG1` или длина от 3 до 64, за которой следует заглавная буква, как имя другого компонента). Всегда восстанавливает позицию потока. |

### [`Objetos/Componentes/Audio/Musica.h`](../../FunshiEngineGL/src/Objetos/Componentes/Audio/Musica.h)

#### `class Musica`

Компонент музыкального проигрывателя: хранит упорядоченный список путей к трекам, громкость, длительность перекрёстного затухания, автоматическое воспроизведение при входе в режим play и признак повтора списка. Передаёт список внедрённому `AudioEngine`, который переходит от трека к треку с перекрёстным затуханием.

| Функция | Описание |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Записывает компонент в двоичном виде: заголовок `MUS1` с версией и длиной полезной нагрузки, количество треков и путь каждого относительно корня ассетов проекта, громкость, длительность плавного перехода и флаги автовоспроизведения и повтора. Ничего не делает, если поток недопустим. |
| `void deserializeComponent(std::istream * file) override` | Очищает список и читает компонент из двоичного формата, принимая формат с заголовком и формат без заголовка, и преобразует каждый путь в абсолютный. Устанавливает `failbit`, если заголовок, количество дорожек или длина какого-либо пути превышают ограничения сериализации. |
| `Musica() = default` | Конструктор по умолчанию: пустой список, громкость 1, затухание 2 секунды, автоматическое воспроизведение и повтор включены, без движка. |
| `void setMotor(AudioEngine * m)` | Назначает невладеющий `AudioEngine`, который компонент использует для воспроизведения. |
| `AudioEngine * getMotor() const` | Возвращает назначенный `AudioEngine` или `nullptr`, если его нет. |
| `const std::vector<std::string> & getRutas() const` | Возвращает список путей к трекам в порядке воспроизведения. |
| `void setRutas(std::vector<std::string> nuevas)` | Заменяет список путей к трекам. |
| `void anadirRuta(std::string ruta)` | Добавляет `ruta` в конец списка; пустые пути игнорируются. |
| `void quitarRuta(std::size_t indice)` | Удаляет трек в `indice`; ничего не делает, если индекс вне диапазона. |
| `void moverRuta(std::size_t desde,std::size_t hasta)` | Перемещает трек из позиции `desde` в позицию `hasta`; ничего не делает, если они равны или какая-либо вне диапазона. |
| `float getVolume() const` | Возвращает громкость музыки. |
| `void setVolume(float v)` | Назначает громкость музыки. |
| `float getDuracionFundido() const` | Возвращает длительность затухания между дорожками в секундах. |
| `void setDuracionFundido(float d)` | Назначает длительность плавного перехода между треками в секундах. |
| `bool isReproduccionAutomatica() const` | Возвращает, запускается ли музыка автоматически при входе в play. |
| `void setReproduccionAutomatica(bool b)` | Указывает, начинается ли музыка автоматически при входе в play. |
| `bool isRepetirLista() const` | Возвращает, происходит ли возврат к первому треку по окончании последнего. |
| `void setRepetirLista(bool b)` | Указывает, происходит ли по окончании последнего трека возврат к первому. |
| `void reproducir()` | Передаёт движку полный список треков с параметром повтора и запускает первый с настроенными громкостью и плавным переходом; ничего не делает без движка или при пустом списке. |
| `void detener()` | Запрашивает у движка остановку музыки с затуханием настроенной длительности; без движка ничего не делает. |

## Objetos/Componentes/Colliders

Компоненты коллизии, прикрепляемые к `GameObject`. Абстрактная база `Collider` хранит радиус, локальный transform смещения, цвет каркаса, контакты и форму Bullet, строящуюся по требованию; каждый производный класс (сфера, ящик, капсула, меш, ландшафт и тайлмап) создаёт свою конкретную `btCollisionShape` и рисует свой каркас. `TiposShapeBullet` идентифицирует формы Bullet без RTTI.

### [`Objetos/Componentes/Colliders/CapsuleCollider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/CapsuleCollider.h)

#### `class CapsuleCollider`

Коллайдер в форме капсулы: цилиндр `altura` с полусферой `radio` на каждом конце, ориентированный по локальной оси X, Y или Z. Создаёт форму `btCapsuleShape`, соответствующую оси, и сериализует высоту и ось в собственном блоке после данных `Collider`.

| Функция | Описание |
|---|---|
| `CapsuleCollider(float radio,float altura,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Создаёт капсулу с указанным радиусом, высотой цилиндра с ограничением снизу до 0, transform родителя и владельцем; начальная ось — Y. |
| `float getAltura() const` | Возвращает высоту цилиндрической части без учёта полусфер. |
| `void setAltura(float altura)` | Назначает высоту цилиндра, ограниченную минимумом 0, и инвалидирует форму коллизии, если она изменилась; игнорирует неконечные значения. |
| `int getEje() const` | Возвращает локальную ось капсулы (0 = X, 1 = Y, 2 = Z). |
| `void setEje(int eje)` | Назначает локальную ось, ограниченную диапазоном от 0 до 2, и инвалидирует форму коллизии, если она изменилась. |
| `void mediaCaja(float salida[3]) const` | Записывает в `salida` полуразмеры локального бокса, содержащего капсулу: радиус по поперечным осям и радиус плюс половину высоты по оси капсулы. |
| `std::unique_ptr<btCollisionShape> createCollisionShape() override` | Создаёт `btCapsuleShapeX`, `btCapsuleShape` или `btCapsuleShapeZ` в зависимости от оси с текущими радиусом и высотой. |
| `void dibujarCollider(const float color[4]) override` | Рисует каркас капсулы в её глобальном transform заданным цветом или зелёным, если цвет равен null: окружности на концах цилиндра, контур в двух плоскостях, содержащих ось, и боковые линии, в одном пакете линий. |
| `void serializeComponent(std::ostream * fileNamePathContentObject) override` | Записывает данные `Collider`, а затем собственный блок с меткой, версией, высотой и осью. |
| `void deserializeComponent(std::istream * fileNamePathContentObject) override` | Читает данные `Collider`, а затем собственный блок капсулы, применяя высоту и ось через их сеттеры. Устанавливает `failbit`, если маркер или версия блока недопустимы. |

#### `enum CapsuleCollider::Eje`

Локальная ось капсулы: `EjeX` (0), `EjeY` (1) или `EjeZ` (2).

### [`Objetos/Componentes/Colliders/Collider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/Collider.h)

#### `class Collider`

Абстрактный базовый компонент коллизии. Владеет своей формой Bullet, создаваемой один раз по требованию через `createCollisionShape`, локальным transform смещения относительно владельца и пакетом линий для каркаса; кроме того, хранит радиус, видимость в сцене, необязательный цвет и список соприкасающихся коллайдеров. Производные классы реализуют `createCollisionShape` и `dibujarCollider`.

| Функция | Описание |
|---|---|
| `LineBatch & obtenerWireBatch()` | Возвращает пакет линий каркаса, создавая его при первом обращении активным бэкендом рендеринга; требуется живой графический контекст. |
| `void serializeComponent(std::ostream * fileNamePathContentObject) override` | Записывает метку и версию (2, если есть пользовательский цвет, иначе 1), видимость в сцене, радиус, transform родителя и локальный transform, а в версии 2 — флаг и четыре канала цвета. |
| `void deserializeComponent(std::istream * fileNamePathContentObject) override` | Сбрасывает цвет и читает данные, записанные `serializeComponent`, также принимая формат без маркера (в этом случае видимость остаётся `false`). Устанавливает `failbit`, если версия недопустима, и оставляет гизмо локального transform отключённым. |
| `virtual std::unique_ptr<btCollisionShape> createCollisionShape() = 0` | Чисто виртуальный метод: каждый производный класс строит и возвращает свою конкретную форму Bullet. |
| `Collider(float radio,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Сохраняет радиус, transform родителя и владельца, создаёт единичный локальный transform с отключённым гизмо и устанавливает цвет по умолчанию — зелёный. |
| `virtual void setRadio(float radio)` | Назначает радиус и инвалидирует форму коллизии, если он положителен и отличается от текущего; иначе ничего не делает. |
| `virtual float getRadio()` | Возвращает радиус коллайдера. |
| `Transform * getDadTransform()` | Возвращает transform родительского объекта, полученный при создании (невладеющий). |
| `Transform * getTransform()` | Возвращает локальный transform смещения коллайдера, которым тот владеет. |
| `GameObject * getOwner() const` | Возвращает `GameObject`-владелец (невладеющий указатель) или `nullptr`, если владельца нет. |
| `bool estaVisibleEnEscena() const` | Возвращает, отображается ли каркас коллайдера в сцене. |
| `void setVisibleEnEscena(bool visible)` | Указывает, отображается ли каркас коллайдера в сцене. |
| `bool tieneColorPersonalizado() const` | Возвращает, использует ли коллайдер пользовательский цвет каркаса. |
| `void setColorPersonalizado(bool activo)` | Включает или отключает использование пользовательского цвета каркаса. |
| `const float * getColor() const` | Возвращает указатель только для чтения на четыре канала RGBA цвета каркаса. |
| `float * getColor()` | Возвращает изменяемый указатель на четыре канала RGBA цвета каркаса. |
| `void setColor(float r,float g,float b,float a=1.0f)` | Назначает цвет RGBA каркаса, ограничивая каждый канал диапазоном от 0 до 1; неконечный канал сохраняет предыдущее значение. |
| `void restablecerColor()` | Отключает пользовательский цвет и возвращает непрозрачный зелёный по умолчанию. |
| `void registrarContacto(Collider * otro)` | Добавляет `otro` в список контактов, если он не нулевой, не является этим же коллайдером и ещё не был зарегистрирован. |
| `void limpiarContactos()` | Очищает список контактов. |
| `void olvidarContacto(const Collider * otro)` | Удаляет `otro` из списка контактов, например когда он покидает физический мир. |
| `std::size_t cantidadContactos() const` | Возвращает количество соприкасающихся коллайдеров. |
| `Collider * contactoEnIndice(std::size_t indice) const` | Возвращает контактирующий коллайдер в позиции `indice` или `nullptr`, если позиция вне диапазона. |
| `Transform getGlobalTransform() const` | Возвращает по значению глобальный transform коллайдера: глобальную матрицу владельца, умноженную на локальный transform; без владельца использует transform родителя, а без того и другого возвращает копию локального transform. Глобальный transform владельца запрашивается при каждом вызове; композиция выполняется через `componerConPadre`, который повторно использует результат, если ничего не изменилось. |
| `Transform componerConPadre(int camino,Transform * padre) const` | Компонует `padre` с локальным transform и раскладывает матрицу в новый `Transform` (если она не конечна, остаётся значение по умолчанию). Если путь и 10 значений родителя и локального transform побитово совпадают с предыдущим вызовом, возвращает сохранённую копию без пересчёта. |
| `btCollisionShape * getCollisionShape()` | Возвращает форму Bullet (невладеющий указатель), создавая её с помощью `createCollisionShape` при первом обращении; если производный класс возвращает `nullptr`, использует `btSphereShape` текущего радиуса. Форма существует, пока существует коллайдер или пока она не станет недействительной. |
| `void invalidateCollisionShape()` | Уничтожает кэшированную форму Bullet, чтобы она была перестроена при следующем `getCollisionShape`; тот, у кого есть твёрдое тело с этой формой, должен его перестроить. |
| `virtual void dibujarCollider(const float color[4]) = 0` | Чисто виртуальный метод: каждый производный класс рисует свой каркас заданным цветом RGBA или зелёным по умолчанию, если цвет равен null. |
| `virtual bool soloEstatico() const` | Возвращает, допускает ли форма только статическое тело (`RigidBody` симулирует её с массой 0); в базовом классе возвращает `false`. |
| `virtual bool isCollision(Collider * other)` | Возвращает `true`, если расстояние между глобальными позициями обоих коллайдеров меньше суммы их радиусов; возвращает `false`, если `other` нулевой. |
| `~Collider() = default` | Виртуальный деструктор по умолчанию, определённый в `.cpp` для уничтожения пакета линий каркаса, формы Bullet и локального transform. |

#### `struct Collider::MemoTransformGlobal`

Последний глобальный transform, скомпонованный коллайдером: признак действительности, использованный путь (владелец или transform родителя), 10 значений родителя и локального transform в этом вычислении и результат.

### [`Objetos/Componentes/Colliders/Collider.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/Collider.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `float acotarCanalColor(float v,float defecto)` | Возвращает `v`, ограниченное диапазоном от 0 до 1, или `defecto`, если `v` не конечно. |
| `void capturarTransform10(Transform * t,float out[10])` | Копирует в `out` 10 значений, которые читает `buildMatrixFromTransform`: перенос (3), поворот как угол и ось (4) и масштаб (3). |

### [`Objetos/Componentes/Colliders/CubeCollider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/CubeCollider.h)

#### `class CubeCollider`

Коллайдер в форме ориентированного параллелепипеда, задаваемого тремя полуразмерами; радиус основания поддерживается равным наибольшему из них. Создаёт `btBoxShape`.

| Функция | Описание |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Записывает четырёхбайтовую метку, данные `Collider` и три полуразмера; ничего не делает, если поток недопустим. |
| `void deserializeComponent(std::istream * file) override` | Читает данные `Collider` и, если блок начинается с маркера бокса, три полуразмера; без маркера использует радиус как полуразмер по всем трём осям. |
| `CubeCollider(float radio,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Создаёт куб, три полуразмера которого равны `radio`. |
| `CubeCollider(float hx,float hy,float hz,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Создаёт параллелепипед с заданными полуразмерами (0,5 для неположительных) и радиусом, равным наибольшему из них, с минимумом 0,01. |
| `void setRadio(float radio) override` | Если `r` положителен, назначает его радиусом и полуразмером по всем трём осям и инвалидирует форму коллизии. |
| `void setHalfExtents(float hx,float hy,float hz)` | Назначает положительные полуразмеры (игнорирует неположительные), обновляет радиус до наибольшего из них и инвалидирует форму коллизии. |
| `const float * getHalfExtents() const` | Возвращает указатель на три полуразмера бокса. |
| `std::unique_ptr<btCollisionShape> createCollisionShape() override` | Создаёт `btBoxShape` с текущими полуразмерами. |
| `void dibujarCollider(const float color[4]) override` | Рисует рёбра бокса в его глобальном transform заданным цветом или зелёным, если цвет равен null, в одном пакете линий. |

### [`Objetos/Componentes/Colliders/EsfereCollider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/EsfereCollider.h)

#### `class EsfereCollider`

Сферический коллайдер, задаваемый только радиусом. Создаёт `btSphereShape`.

| Функция | Описание |
|---|---|
| `EsfereCollider(float radio,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Создаёт сферу с указанными радиусом, transform родителя и владельцем. |
| `std::unique_ptr<btCollisionShape> createCollisionShape() override` | Создаёт `btSphereShape` с текущим радиусом. |
| `void dibujarCollider(const float color[4]) override` | Рисует каркас сферы в её глобальном transform заданным цветом или зелёным, если цвет равен null: 8 меридианов и 4 параллели в одном пакете линий. |

### [`Objetos/Componentes/Colliders/MallaCollider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/MallaCollider.h)

#### `class MallaCollider`

Коллайдер, получаемый из меша компонента `Model` владельца. В выпуклом режиме создаёт выпуклую оболочку вершин; в вогнутом режиме создаёт `btBvhTriangleMeshShape` на основе собственного треугольного меша, что допускается только для статических тел.

| Функция | Описание |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Если меш вогнутый, записывает четырёхбайтовую метку и флаг вогнутости; затем записывает данные `Collider`. Ничего не делает, если поток недопустим. |
| `void deserializeComponent(std::istream * file) override` | Читает флаг вогнутости, если блок начинается с маркера (иначе форма остаётся выпуклой), затем данные `Collider` и отбрасывает форму и сетку треугольников, чтобы они были перестроены. |
| `MallaCollider(float radio,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Создаёт коллайдер меша в выпуклом режиме с указанными радиусом, transform родителя и владельцем. |
| `bool esConcava() const` | Возвращает `true`, если форма строится как вогнутая сетка треугольников. |
| `void setConcava(bool concava)` | Переключает между вогнутым и выпуклым режимами и, если режим изменился, отбрасывает форму и треугольную сетку. |
| `bool soloEstatico() const override` | Возвращает `true` в вогнутом режиме, поскольку Bullet не симулирует треугольные сетки в динамических телах. |
| `std::unique_ptr<btCollisionShape> createCollisionShape() override` | Строит форму на основе `Model` владельца: в вогнутом режиме — `btBvhTriangleMeshShape` с невырожденными треугольниками сетки; в выпуклом режиме — выпуклую оболочку вершин, упрощённую согласно конфигурации производительности. Возвращает `nullptr` без владельца, без модели или без допустимых треугольников. |
| `~MallaCollider()` | Освобождает форму коллизии раньше треугольной сетки, на которую эта форма ссылается. |
| `void dibujarCollider(const float color[4]) override` | Рисует в глобальном transform заданным цветом или зелёным замкнутую ломаную из точек выпуклой оболочки; если форма не является оболочкой, рисует ограничивающий бокс модели или, если его нет, бокс размером с радиус. Линии оболочки сохраняются между отрисовками и перестраиваются только при пересоздании формы или смене цвета; рамка строится при каждой отрисовке. |
| `const LineBuilder * lineasDepuracion() const` | Возвращает линии каркаса, построенные в последнем вызове `dibujarCollider`, или `nullptr`, если отрисовки ещё не было. |

### [`Objetos/Componentes/Colliders/TerrenoCollider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/TerrenoCollider.h)

#### `class TerrenoCollider`

Коллайдер компонента `Terreno` того же объекта: строит с помощью `FormaFisicaTerreno` составную форму, разбитую на упрощённые блоки, без коллизии в ячейках с дырами, и поддерживает её в актуальном состоянии по ревизиям высот и дыр. Допускает только статические тела.

| Функция | Описание |
|---|---|
| `TerrenoCollider(float radio,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Создаёт коллайдер с указанными радиусом, transform родителя и владельцем и пустым `FormaFisicaTerreno`. |
| `std::unique_ptr<btCollisionShape> createCollisionShape() override` | Строит составную форму из блоков на основе данных ландшафта с упрощёнными ячейками и сохраняет использованные ревизии высот и дыр; без ландшафта или без данных возвращает пустую `btCompoundShape`. |
| `void dibujarCollider(const float color[4]) override` | Рисует в глобальном transform по одному боксу на каждый блок коллизии с минимальной и максимальной высотой блока заданным цветом или зелёным. Боксы пересчитываются, только когда меняется ревизия высот. |
| `bool soloEstatico() const override` | Всегда возвращает `true`: ландшафт может быть только статическим телом. |
| `~TerrenoCollider() = default` | Деструктор по умолчанию, определённый в `.cpp`, где `FormaFisicaTerreno` является полным типом. |
| `Sincronizacion sincronizar()` | Сравнивает ревизии высот и дыр ландшафта с использованными и, если они изменились, перестраивает только блоки изменённого региона. Возвращает `AlDia`, если изменений нет или формы нет, `Region`, если блоки перестроены, и `Completa`, если регион определить невозможно и форму нужно пересоздать. |
| `const FormaFisicaTerreno * forma() const` | Возвращает `FormaFisicaTerreno`, который строит блоки формы. |

#### `enum TerrenoCollider::Sincronizacion`

Результат `TerrenoCollider::sincronizar`: `AlDia` (без изменений), `Region` (затронутые блоки перестроены в той же форме, и тело должно снова войти в мир) или `Completa` (необходимо пересоздать форму).

#### `struct TerrenoCollider::CajaBloque`

Кэшированный параллелепипед блока коллизии ландшафта для каркаса: центр и полуразмеры.

### [`Objetos/Componentes/Colliders/TerrenoCollider.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/TerrenoCollider.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `const Terreno * terrenoDe(GameObject * owner)` | Возвращает компонент `Terreno` объекта `owner` или `nullptr`, если `owner` нулевой или не имеет его. |

### [`Objetos/Componentes/Colliders/TilemapCollider.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/TilemapCollider.h)

#### `class TilemapCollider`

Коллайдер компонента `Tilemap` владельца: собирает составную форму из тонких параллелепипедов для тайлов с полным параллелепипедом и прямоугольником и из выдавленных выпуклых оболочек для полигонов. `sincronizar` инвалидирует форму при изменении ревизии тайлмапа.

| Функция | Описание |
|---|---|
| `TilemapCollider(float radio,Transform * transformOfDadObject,GameObject * owner=nullptr)` | Создаёт коллайдер с указанными радиусом, transform родителя и владельцем. Добавляет экземпляр к счётчику живых `TilemapCollider`. |
| `~TilemapCollider() override` | Вычитает экземпляр из счётчика живых `TilemapCollider`. |
| `static int instanciasVivas()` | Возвращает количество живых `TilemapCollider` в процессе; при 0 `EditorController::sincronizarTilemaps` не обходит сцену. |
| `std::unique_ptr<btCollisionShape> createCollisionShape() override` | Создаёт составную форму с `btBoxShape` полуглубиной 0,5 для каждого бокса и выдавленной `btConvexHullShape` для каждого полигона тайлмапа и сохраняет использованную ревизию; без тайлмапа возвращает пустую составную форму. |
| `void dibujarCollider(const float color[4]) override` | Рисует в глобальном transform заданным цветом или зелёным рёбра каждого бокса и каждого выдавленного полигона тайлмапа; ничего не делает без владельца или без тайлмапа. Линии сохраняются между отрисовками и перестраиваются только при смене тайлмапа, его ревизии или цвета. |
| `const LineBuilder * lineasDepuracion() const` | Возвращает линии каркаса, построенные в последнем вызове `dibujarCollider`, или `nullptr`, если отрисовки ещё не было. |
| `bool sincronizar()` | Если ревизия тайлмапа изменилась с момента последнего построения, инвалидирует форму коллизии и возвращает `true`; иначе возвращает `false`. |

### [`Objetos/Componentes/Colliders/TilemapCollider.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/TilemapCollider.cpp)

#### `struct (анонимное)::Tramo`

Параллелепипед коллизии в локальном пространстве тайлмапа: горизонтальный участок объединённых полных тайлов или прямоугольник тайла, с центром, полуразмерами по X и Y и поворотом вокруг Z.

#### `struct (анонимное)::PoligonoLocal`

Полигон коллизии тайла, преобразованный в локальное пространство тайлмапа: его 2D-вершины и координата Z слоя для выдавливания по глубине.

#### `struct (анонимное)::FormasTilemap`

Набор форм, собранных из тайлмапа: параллелепипеды (`Tramo`) и полигоны (`PoligonoLocal`).

#### `class (анонимное)::CompoundTilemapShape`

`btCompoundShape`, владеющий своими дочерними формами (параллелепипедами и выпуклыми оболочками) и освобождающий их при уничтожении.

| Функция | Описание |
|---|---|
| `void agregarForma(const btTransform & transformada,std::unique_ptr<btCollisionShape> hija)` | Добавляет `hija` как дочернюю форму с указанным преобразованием и принимает владение ею; нулевые указатели игнорируются. |
| `~CompoundTilemapShape() override` | Удаляет все дочерние формы из составной, а затем освобождает их. |

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `FormasTilemap recolectarFormas(const Tilemap & tilemap)` | Обходит слои тайлмапа с коллизией, применяя их позицию, поворот и масштаб, и возвращает боксы (объединяя в участки смежные тайлы с полным боксом в каждой строке и добавляя прямоугольники) и многоугольники тайлов. Возвращает пустой набор, если тайлсет недопустим. |
| `void armarLineasFormas(const Tilemap & tilemap,const float trazo[4],LineBuilder & builder)` | Очищает `builder` и добавляет в него цветом `trazo` рёбра форм столкновений тайлмапа в его локальном пространстве: каждый ящик — как призму из 12 рёбер, повёрнутую по Z, а каждый многоугольник — выдавленным по Z, с верхними, нижними и вертикальными рёбрами. |

### [`Objetos/Componentes/Colliders/TiposShapeBullet.h`](../../FunshiEngineGL/src/Objetos/Componentes/Colliders/TiposShapeBullet.h)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline btCompoundShape * comoCompuesta(btCollisionShape * shape)` | Возвращает `shape`, приведённую к `btCompoundShape`, если её тип в Bullet — составная форма, или `nullptr`, если она равна null или имеет другой тип; не использует RTTI. |
| `inline btBoxShape * comoCaja(btCollisionShape * shape)` | Возвращает `shape`, приведённую к `btBoxShape`, если её тип в Bullet — бокс, или `nullptr`, если она равна null или имеет другой тип; не использует RTTI. |
| `inline btConvexHullShape * comoCascoConvexo(btCollisionShape * shape)` | Возвращает `shape`, приведённую к `btConvexHullShape`, если её тип в Bullet — выпуклая оболочка, или `nullptr`, если она равна null или имеет другой тип; не использует RTTI. |

## Objetos/Componentes/Efectos

Компоненты визуальных эффектов и анимации, добавляемые к `GameObject`: скелетная анимация со скиннингом (`AnimadorEsqueletico`), анимация `Transform` по клипам (`AnimadorTransform`), испускание частиц (`EmisorParticulas`), экранная постобработка (`EfectoPantalla`) и привязка объектов к костям (`SocketHueso`). Каждый компонент сериализуется в двоичном виде внутри сцены и хранит свои пути относительно корня ассетов.

### [`Objetos/Componentes/Efectos/AnimadorEsqueletico.h`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/AnimadorEsqueletico.h)

#### `class RitmoFueraDeCamara`

Накапливает прошедшее время аниматора и решает, когда его вычислять, в зависимости от того, был ли он отрисован, и режима `ConfigRendimiento::AnimacionFueraDeCamara`: всегда, если он видим или режим `Normal`, каждые 4 кадра в `Reducir` и никогда в `Pausar`, пока он не виден.

| Функция | Описание |
|---|---|
| `float paso(bool visto,float deltaTime,ConfigRendimiento::AnimacionFueraDeCamara modo)` | Прибавляет `deltaTime` к накопленному времени и возвращает его целиком, если в этом кадре нужно вычисление (видим, режим `Normal` или каждые 4 кадра в `Reducir`); иначе возвращает -1. |
| `float tomar()` | Возвращает накопленное время и обнуляет накопитель и счётчик непросмотренных кадров. |

#### `class AnimadorEsqueletico`

Компонент скелетной анимации: воспроизводит клипы `DatosEsqueleto` из `Mesh` соседнего `Model` и в каждом кадре вычисляет матрицы костей, используемые `MeshRenderer` и проходом теней. Поддерживает скорость, зацикливание, смешивание клипов, машину состояний на основе `.animgraph.json`, игнорирование перемещения корневой кости, скрытие костей в камере и сокращение вычислений вне камеры.

| Функция | Описание |
|---|---|
| `AnimadorEsqueletico()` | Конструктор по умолчанию: скорость 1, зацикливание включено, воспроизведение, смешивание 0.2 с, без клипа и графа. |
| `const std::string & clipActivo() const` | Возвращает имя активного клипа (пустое значение означает первый клип скелета). |
| `void setClipActivo(const std::string & nombre)` | Изменяет активный клип без смешивания и сбрасывает время; ничего не делает, если имя то же самое. |
| `void reproducirClip(const std::string & nombre,float duracionBlend=-1.0f,bool bucle=true)` | Переключается на клип `nombre` с указанным зацикливанием, сбрасывает время и включает воспроизведение. Если есть предыдущая поза и клип меняется, запускает смешивание длительностью `duracionBlend` секунд (длительность по умолчанию, если она отрицательная, максимум 10). |
| `float velocidad() const` | Возвращает множитель скорости воспроизведения. |
| `void setVelocidad(float velocidad)` | Назначает скорость воспроизведения, ограниченную диапазоном [0, 100]; игнорирует неконечные значения. |
| `bool bucle() const` | Возвращает `true`, если активный клип зациклен. |
| `void setBucle(bool bucle)` | Включает или отключает зацикливание активного клипа. |
| `bool reproduciendo() const` | Возвращает `true`, если аниматор продвигает время. |
| `void setReproduciendo(bool reproduciendo)` | Запускает или останавливает продвижение времени анимации. |
| `float duracionBlend() const` | Возвращает длительность смешивания между клипами по умолчанию в секундах. |
| `void setDuracionBlend(float segundos)` | Назначает длительность смешивания по умолчанию, ограниченную диапазоном [0, 10] секунд; игнорирует неконечные значения. |
| `bool ignorarRootMotion() const` | Возвращает `true`, если при вычислении позы перенос корневой кости отбрасывается. |
| `void setIgnorarRootMotion(bool ignorar)` | Включает или отключает отбрасывание перемещения корневой кости и принудительно запускает вычисление в следующем кадре. |
| `const std::vector<std::string> & huesosOcultos() const` | Возвращает список имён костей, которые вместе с их потомками скрываются в проходе камеры. |
| `std::string huesosOcultosTexto() const` | Возвращает скрытые кости, объединённые через запятую. |
| `void setHuesosOcultos(const std::string & listaComas)` | Заменяет список скрытых костей на основе текста, разделённого запятыми или точками с запятой, обрезая пробелы и пропуская пустые и повторяющиеся; принудительно запускает вычисление в следующем кадре. |
| `void setHuesosOcultos(std::vector<std::string> lista)` | Заменяет список скрытых костей заданными именами, обрезая пробелы и пропуская пустые и повторяющиеся; принудительно запускает вычисление в следующем кадре. |
| `bool ocultarHuesosEnSombras() const` | Возвращает `true`, если скрытые кости скрываются и в проходе теней. |
| `void setOcultarHuesosEnSombras(bool ocultar)` | Указывает, скрываются ли скрытые кости также в тенях, и принудительно запускает вычисление в следующем кадре. |
| `float tiempoActual() const` | Возвращает время воспроизведения активного клипа в секундах. |
| `void reiniciar()` | Устанавливает время в 0, отменяет текущее смешивание и снимает отметку завершённого клипа. |
| `const std::string & rutaGrafoEstado() const` | Возвращает путь к графу состояний анимации (`.animgraph.json`), пустой, если он не используется. |
| `void setRutaGrafoEstado(const std::string & ruta)` | Назначает путь к графу состояний и перезагружает его с диска через `recargarGrafoEstado`. |
| `void setGrafoEnMemoria(std::shared_ptr<const GrafoAnimacion> grafo)` | Использует заданный граф без чтения с диска: перезапускает с ним машину состояний и применяет его начальное состояние без смешивания. |
| `const std::shared_ptr<const GrafoAnimacion> & grafo() const` | Возвращает загруженный граф состояний или нулевой указатель, если его нет. |
| `const std::string & errorGrafo() const` | Возвращает причину последнего сбоя загрузки графа или пустую строку. |
| `void recargarGrafoEstado()` | Отбрасывает текущий граф и, если есть путь, загружает его из JSON по абсолютному пути; при успехе перезапускает автомат и применяет начальное состояние, а при ошибке сохраняет причину в `errorGrafo` и оставляет автомат без графа. |
| `MaquinaEstadosAnimacion & maquinaEstados()` | Возвращает изменяемую ссылку на конечный автомат анимации. |
| `const MaquinaEstadosAnimacion & maquinaEstados() const` | Возвращает константную ссылку на конечный автомат анимации. |
| `void setParamBool(const std::string & nombre,bool valor)` | Назначает логический параметр машины состояний. |
| `void setParamInt(const std::string & nombre,int valor)` | Назначает целочисленный параметр машины состояний. |
| `void setParamFloat(const std::string & nombre,float valor)` | Назначает параметр машины состояний с плавающей точкой. |
| `void dispararTrigger(const std::string & nombre)` | Срабатывает триггер конечного автомата. |
| `std::string nombreEstadoActual() const` | Возвращает имя текущего состояния конечного автомата. |
| `const std::vector<glm::mat4> & matricesHuesos() const` | Возвращает итоговые матрицы скиннинга кадра для прохода камеры, со скрытыми костями, схлопнутыми до нулевого масштаба. |
| `const std::vector<glm::mat4> & matricesHuesosSombras() const` | Возвращает матрицы скиннинга для прохода теней: полные (без скрытия костей), если только не активен `ocultarHuesosEnSombras` или они отсутствуют. |
| `bool tienePoseValida() const` | Возвращает `true`, если матрицы костей уже вычислены. |
| `bool obtenerMatrizHueso(const std::string & nombreHueso,glm::mat4 & outMatrizModelo) const` | Записывает в `outMatrizModelo` глобальное преобразование (в пространстве модели, без матрицы смещения) указанной кости при последнем вычислении. Возвращает `false`, если имя пусто, кости нет или позы ещё нет. |
| `void marcarDibujado() const` | Отмечает, что анимированный меш был отрисован в этом кадре, чтобы следующее обновление считало его видимым. |
| `void evaluar(const DatosEsqueleto & esqueleto,float deltaTime)` | Продвигает конечный автомат и время клипа (с зацикливанием или окончанием клипа), вычисляет позу с помощью `EvaluadorEsqueleto`, смешивая с предыдущим клипом, если идёт переход, и формирует полные матрицы и матрицы камеры со скрытыми костями и их потомками, схлопнутыми в их опорную точку. Не сохраняет производные данные скелета между вызовами. |
| `void evaluar(const std::shared_ptr<const DatosEsqueleto> & esqueleto,float deltaTime)` | То же, что версия со ссылкой, но сохраняет между вызовами производные данные скелета (канал каждого узла по клипам, упорядоченность ключей, корневой узел, индекс клипа, карту костей и маску скрытых костей), пока вычисляется один и тот же объект, который при этом не должен изменяться. С другим скелетом или если прежний был уничтожен, вычисляет их заново; с нулевым указателем ничего не делает. |
| `void onLoaded(GameObject & owner) override` | При загрузке сцены перезагружает граф состояний, если настроен путь. |
| `void onUpdate(GameObject & owner,float deltaTime) override` | Получает меш `Model` владельца и, если у него есть скиннинг, запрашивает у `RitmoFueraDeCamara` время для вычисления в зависимости от того, был ли он отрисован, и от конфигурации качества; при необходимости вызывает `evaluar`. Передаёт ему разделяемый скелет меша, чтобы производные данные сохранялись между кадрами. |
| `void serializeComponent(std::ostream * file) override` | Записывает в двоичном виде маркер компонента, скорость, длительность смешивания, зацикливание, воспроизведение, активный клип, относительный путь к графу, параметры root motion и теней и список скрытых костей. |
| `void deserializeComponent(std::istream * file) override` | Читает данные компонента, если распознаёт один из маркеров формата (`V1`, `V2` или `V3`); иначе перематывает поток и оставляет значения по умолчанию. Ограничивает слишком длинные строки, пропуская их, и по окончании сбрасывает время. |
| `int resolverIndiceClip(const DatosEsqueleto & esqueleto,const std::string & nombre) const` | Возвращает индекс клипа с этим именем в скелете, 0, если имя пустое или не найдено, и -1, если в скелете нет клипов. |
| `void aplicarEstadoActual(float blendOverride=-1.0f)` | Применяет текущее состояние машины: назначает его скорость и воспроизводит его клип с его зацикливанием, используя `blendOverride` как длительность смешивания, если оно не отрицательно, или длительность состояния в противном случае. |
| `int indiceClipCacheado(const DatosEsqueleto & esqueleto,const std::string & nombre,IndiceClipCacheado & cache) const` | Возвращает индекс клипа с этим именем из `cache`, если там хранится то же имя; иначе разрешает его через `resolverIndiceClip` и сохраняет. |
| `void evaluarEsqueleto(const DatosEsqueleto & esqueleto,float deltaTime,bool conservar)` | Продвигает машину состояний и время клипа, вычисляет позу и применяет маску скрытых костей. С `conservar` использует и дополняет производные данные сохранённого скелета; без него вычисляет их при каждом вызове. |
| `void calcularMascaraOcultos(const DatosEsqueleto & esqueleto)` | Отмечает в маске скрытых узлов узлы, имя которых есть в списке скрытых костей, и их потомков. |
| `void olvidarEsqueleto()` | Отбрасывает сохранённый скелет и его производные данные: кэш вычислителя, индексы клипов, карту костей и маску. |

#### `struct AnimadorEsqueletico::IndiceClipCacheado`

Индекс клипа, разрешённый для имени на сохранённом скелете, вместе с именем и признаком действительности.

### [`Objetos/Componentes/Efectos/AnimadorEsqueletico.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/AnimadorEsqueletico.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::string recortarEspacios(const std::string & s)` | Возвращает копию строки без начальных и конечных пробельных символов. |

### [`Objetos/Componentes/Efectos/AnimadorTransform.h`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/AnimadorTransform.h)

#### `class AnimadorTransform`

Компонент, воспроизводящий `ClipAnimacion` (`.anim.json`) с интерполяцией позиции, поворота и масштаба над `Transform` объекта в каждом игровом кадре, со скоростью, зацикливанием и необязательной машиной состояний (`.animgraph.json`). Загруженный клип и время не сериализуются; клип перечитывается при загрузке сцены.

| Функция | Описание |
|---|---|
| `AnimadorTransform()` | Конструктор по умолчанию: скорость 1, зацикливание включено, воспроизведение, без клипа и графа. |
| `const std::string & rutaClip() const` | Возвращает путь к JSON-клипу. |
| `void setRutaClip(const std::string & ruta)` | Назначает путь к клипу, сбрасывает время и перезагружает клип с диска; при неудаче причина остаётся в `errorClip`. |
| `void setClipEnMemoria(std::shared_ptr<const ClipAnimacion> clip)` | Использует заданный клип без чтения с диска, сбрасывает время, очищает ошибку и берёт зацикливание из клипа. |
| `const std::shared_ptr<const ClipAnimacion> & clip() const` | Возвращает загруженный клип или нулевой указатель, если клипа нет. |
| `const std::string & errorClip() const` | Возвращает причину последнего сбоя загрузки клипа или пустую строку. |
| `float velocidad() const` | Возвращает множитель скорости воспроизведения. |
| `void setVelocidad(float velocidad)` | Назначает скорость воспроизведения, ограниченную диапазоном [0, 100]; игнорирует неконечные значения. |
| `bool bucle() const` | Возвращает `true`, если клип зациклен. |
| `void setBucle(bool bucle)` | Включает или отключает зацикливание. |
| `bool reproduciendo() const` | Возвращает `true`, если аниматор продвигает время. |
| `void setReproduciendo(bool reproduciendo)` | Запускает или останавливает продвижение времени. |
| `float tiempoActual() const` | Возвращает время воспроизведения в секундах. |
| `void setTiempoActual(float tiempo)` | Назначает время воспроизведения, ограниченное диапазоном от 0 до длительности клипа; неконечные или отрицательные значения принимаются за 0. |
| `float duracion() const` | Возвращает длительность клипа в секундах или 0, если клипа нет. |
| `void reiniciar()` | Устанавливает время в 0 и снимает отметку завершённого клипа. |
| `const std::string & rutaGrafoEstado() const` | Возвращает путь к графу состояний, пустой, если он не используется. |
| `void setRutaGrafoEstado(const std::string & ruta)` | Назначает путь к графу состояний и перезагружает его с диска. |
| `void setGrafoEnMemoria(std::shared_ptr<const GrafoAnimacion> grafo)` | Использует заданный граф без чтения с диска: перезапускает с ним машину состояний и применяет его начальное состояние. |
| `const std::shared_ptr<const GrafoAnimacion> & grafo() const` | Возвращает загруженный граф состояний или нулевой указатель, если его нет. |
| `const std::string & errorGrafo() const` | Возвращает причину последнего сбоя загрузки графа или пустую строку. |
| `void recargarGrafoEstado()` | Отбрасывает текущий граф и, если есть путь, загружает его из JSON по абсолютному пути; при успехе перезапускает автомат и применяет начальное состояние, а при ошибке сохраняет причину и оставляет автомат без графа. |
| `MaquinaEstadosAnimacion & maquinaEstados()` | Возвращает изменяемую ссылку на конечный автомат анимации. |
| `const MaquinaEstadosAnimacion & maquinaEstados() const` | Возвращает константную ссылку на конечный автомат анимации. |
| `void setParamBool(const std::string & nombre,bool valor)` | Назначает логический параметр машины состояний. |
| `void setParamInt(const std::string & nombre,int valor)` | Назначает целочисленный параметр машины состояний. |
| `void setParamFloat(const std::string & nombre,float valor)` | Назначает параметр машины состояний с плавающей точкой. |
| `void dispararTrigger(const std::string & nombre)` | Срабатывает триггер конечного автомата. |
| `std::string nombreEstadoActual() const` | Возвращает имя текущего состояния конечного автомата. |
| `void aplicarPoseActual(GameObject & owner) const` | Вычисляет клип в текущий момент времени и применяет к `Transform` объекта позицию, поворот и масштаб, определённые позой, без продвижения времени; если позиция или поворот изменились, синхронизирует `RigidBody` с физикой. |
| `void onUpdate(GameObject & owner,float deltaTime) override` | Вычисляет переходы конечного автомата, продвигает время согласно скорости (в цикле или до конца, помечая клип как завершённый) и применяет позу к `Transform`. |
| `void serializeComponent(std::ostream * file) override` | Записывает в двоичном виде маркер компонента, скорость, зацикливание, воспроизведение и относительные пути к клипу и графу. |
| `void deserializeComponent(std::istream * file) override` | Читает скорость, зацикливание, воспроизведение, путь к клипу и, с маркером `V2`, путь к графу; если маркер не распознан, перематывает поток и оставляет значения по умолчанию. Сбрасывает время, не загружая клип. |
| `void onLoaded(GameObject & owner) override` | При загрузке сцены перезагружает граф состояний, если есть путь; иначе перезагружает клип. |
| `void recargarClip()` | Отбрасывает клип и, если есть путь, загружает его из JSON по абсолютному пути; при ошибке сохраняет причину в `errorClip`. |
| `void aplicarEstadoActual()` | Применяет текущее состояние машины: берёт его скорость и зацикливание, сбрасывает время и воспроизведение и, если состояние указывает другой клип или клип ещё не загружен, загружает его. |

### [`Objetos/Componentes/Efectos/AnimadorTransform.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/AnimadorTransform.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void escribirPath(std::ostream * file,const std::string & path)` | Записывает длину строки как `uint32`, а затем её байты. |
| `void leerPath(std::istream * file,std::string & path)` | Считывает строку с префиксом длины `uint32`; если она превышает 4096 байт, пропускает её и оставляет `path` пустым. |

### [`Objetos/Componentes/Efectos/EfectoPantalla.h`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/EfectoPantalla.h)

#### `class EfectoPantalla`

Компонент постобработки с shader проекта, закреплённый за камерой или ограниченный зоной мира (параллелепипед или сфера). Его данные — это `funshi::escena::EfectoPantalla`, сериализуемый библиотекой сцен; во время игры хранит вес смешивания и время видимости.

| Функция | Описание |
|---|---|
| `const funshi::escena::EfectoPantalla & datos() const` | Возвращает константную ссылку на данные эффекта. |
| `funshi::escena::EfectoPantalla & datos()` | Возвращает изменяемую ссылку на данные эффекта. |
| `void fijarDatos(const funshi::escena::EfectoPantalla & datos)` | Заменяет данные эффекта. |
| `void serializeComponent(std::ostream * file) override` | Записывает копию данных с относительными путями в формате `funshi::escena` с помощью `AdaptadorFlujo`. |
| `void deserializeComponent(std::istream * file) override` | Читает данные с помощью `AdaptadorFlujo`, делает их пути абсолютными и сбрасывает вес и видимое время; если блок нечитаем, сообщает об этом через `std::cerr` и использует значения по умолчанию. |

### [`Objetos/Componentes/Efectos/EfectoPantalla.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/EfectoPantalla.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void rutasParaGuardar(Datos & d)` | Преобразует путь к shader и пути параметров типа текстуры в относительные к корню ассетов. |
| `void rutasAlCargar(Datos & d)` | Преобразует в абсолютные путь к shader и непустые пути параметров типа текстуры. |

### [`Objetos/Componentes/Efectos/EmisorParticulas.h`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/EmisorParticulas.h)

#### `class EmisorParticulas`

Компонент, испускающий частицы в `SistemaParticulas` с `ParametrosEmisor`, отредактированными в инспекторе; необязательный профиль эффекта (JSON) заменяет время жизни, скорость, гравитацию и трение. Может следовать за поворотом объекта и использовать собственную текстуру; аккумулятор испускания не сериализуется.

| Функция | Описание |
|---|---|
| `EmisorParticulas()` | Конструктор по умолчанию: активный излучатель, без следования за поворотом, без профиля и собственной текстуры. |
| `ParametrosEmisor & parametros()` | Возвращает изменяемую ссылку на параметры эмиттера. |
| `const ParametrosEmisor & parametros() const` | Возвращает константную ссылку на параметры эмиттера. |
| `bool activa() const` | Возвращает `true`, если непрерывное испускание активно. |
| `void setActiva(bool activa)` | Включает или отключает непрерывное испускание. |
| `bool seguirRotacion() const` | Возвращает `true`, если направление испускания поворачивается вместе с объектом. |
| `void setSeguirRotacion(bool seguir)` | Указывает, поворачивается ли направление испускания вместе с объектом. |
| `void setDireccion(float x,float y,float z)` | Назначает нормализованное направление испускания; если вектор почти нулевой, использует (0, 1, 0) и игнорирует неконечные компоненты. |
| `const std::string & rutaPerfil() const` | Возвращает путь к профилю эффекта, пустой, если его нет. |
| `void setRutaPerfil(const std::string & ruta)` | Назначает путь к профилю и заново читает его; при неудаче остаётся без профиля, а причина — в `errorPerfil`. |
| `const std::string & texturaParticula() const` | Возвращает путь к собственной текстуре частиц, пустой, если используется текстура профиля. |
| `void setTexturaParticula(const std::string & ruta)` | Назначает путь к текстуре, заменяющей текстуру профиля при рендеринге. |
| `const std::shared_ptr<const PerfilParticula> & perfil() const` | Возвращает загруженный профиль или нулевой указатель, если его нет или его не удалось прочитать. |
| `const std::string & errorPerfil() const` | Возвращает причину последнего сбоя чтения профиля или пустую строку. |
| `std::size_t emitir(SistemaParticulas & sistema,const float origen[3],float deltaTime,float fraccionTasa=1.0f,const float * rotacionGlobalAxisAngle=nullptr)` | Накапливает `deltaTime`, умноженное на скорость в секунду, масштабированную `fraccionTasa` (ограничивая накопленное значение 10), и испускает по одной частице на каждую полную единицу с эффективными параметрами и необязательным вращением. Возвращает количество испущенных частиц или 0, если эмиттер неактивен или скорость нулевая. |
| `std::size_t emitirRafaga(SistemaParticulas & sistema,const float origen[3],int cantidad,const float * rotacionGlobalAxisAngle=nullptr)` | Немедленно испускает до 1000 частиц в `origen`, даже если непрерывное испускание выключено, применяя профиль и необязательное вращение. Возвращает количество испущенных частиц или 0, если `origen` равен null или `cantidad` не положительно. |
| `void serializeComponent(std::ostream * file) override` | Записывает в двоичном виде маркер компонента, все параметры эмиттера, состояние активности, относительные пути к профилю и текстуре и, если он следует за вращением, этот параметр. |
| `void deserializeComponent(std::istream * file) override` | Читает параметры, состояние активности и пути к профилю и текстуре, а с маркером `V2` — параметр следования за вращением; если маркер не распознан, перематывает поток и оставляет значения по умолчанию. Не загружает профиль. |
| `void onLoaded(GameObject & owner) override` | При загрузке сцены заново считывает профиль эффекта по его пути. |
| `void recargarPerfil()` | Отбрасывает профиль и, если есть путь, загружает его из JSON по абсолютному пути; при ошибке сохраняет причину в `errorPerfil`. |

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `float fraccionEmisionPorDistancia(float distancia,float sesgo)` | Возвращает долю скорости испускания для эмиттера на расстоянии `distancia` от камеры: 1 до 15 / `sesgo` единиц, а затем обратно пропорционально расстоянию с минимумом 0.1. Неположительный `sesgo` принимается равным 1. |

### [`Objetos/Componentes/Efectos/EmisorParticulas.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/EmisorParticulas.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void rotarVectorPorAxisAngle(float v[3],const float rot[4])` | Поворачивает вектор `v` по формуле Родрига с вращением «ось-угол» `rot` (угол в градусах, за которым следует ось); ничего не делает, если `rot` нулевой, угол почти нулевой или не конечен либо ось нулевая. |
| `void escribirPath(std::ostream * file,const std::string & path)` | Записывает `path` в двоичный поток как длину `uint32_t`, за которой следуют его байты. |
| `void leerPath(std::istream * file,std::string & path)` | Читает из двоичного потока путь, записанный как длина `uint32_t` плюс байты. Если длина превышает `kMaxRutaPerfil`, пропускает блок и оставляет `path` пустым, чтобы не нарушить выравнивание чтения. |

### [`Objetos/Componentes/Efectos/SocketHueso.h`](../../FunshiEngineGL/src/Objetos/Componentes/Efectos/SocketHueso.h)

#### `class SocketHueso`

Компонент, привязывающий глобальное преобразование объекта к кости `AnimadorEsqueletico` его родителя; локальный `Transform` действует как смещение относительно кости.

| Функция | Описание |
|---|---|
| `SocketHueso() = default` | Конструктор по умолчанию: активный и без имени кости. |
| `const std::string & nombreHueso() const` | Возвращает имя кости, к которой привязан объект. |
| `void setNombreHueso(const std::string & nombre)` | Назначает имя кости, к которой привязывается объект. |
| `bool activo() const` | Возвращает `true`, если привязка активна. |
| `void setActivo(bool activo)` | Включает или отключает привязку. |
| `void serializeComponent(std::ostream * file) override` | Записывает в двоичном виде маркер компонента, состояние активности и имя кости с префиксом длины. |
| `void deserializeComponent(std::istream * file) override` | Читает состояние активности и имя кости; если маркер не совпадает, отматывает прочитанное, а если имя превышает 512 байт, пропускает его и оставляет пустым. |

## Objetos/Componentes/Escena

Компоненты сцены, прикрепляемые к `GameObject`: `Transform` (позиция, вращение «ось-угол» и масштаб), `CameraComponent`, `Light`, `Grid` и `PropiedadesEscena` (окружающий свет, туман, гравитация и 2D-фон корня). Каждый определяет свою двоичную сериализацию и предоставляет данные, которые читают рендер, физика и редактор.

### [`Objetos/Componentes/Escena/CameraComponent.h`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/CameraComponent.h)

#### `class CameraComponent`

Компонент камеры, прикреплённый к `GameObject`. Получает позицию и ориентацию вида из глобального `Transform` владельца, реализует FPS-навигацию, смещение в плоскости вида и орбиту, записывая результат обратно в `Transform`, и генерирует матрицы вида и перспективной, ортографической проекции и проекции переднего плана.

| Функция | Описание |
|---|---|
| `Transform * getLocalTransform() const` | Возвращает локальный `Transform` владельца или `nullptr`, если владельца нет. |
| `void leerDesdeTransform()` | Считывает позицию глобального `Transform` владельца, поворачивает векторы «вперёд» и «вверх» его поворотом, восстанавливает yaw и pitch в градусах (pitch ограничен ±89°) и пересчитывает левый вектор; без `Transform` восстанавливает ориентацию по умолчанию в начале координат. |
| `void calculardireccion()` | Пересчитывает нормализованный вектор направления по yaw и pitch и левый вектор как векторное произведение с вектором «вверх». |
| `void escribirATransform()` | Строит мировую матрицу перенос × рыскание × тангаж × локальный масштаб, переводит её в локальное пространство с помощью обратной матрицы глобального `Transform` родителя (если она конечна и не единична) и раскладывает её в локальный `Transform` владельца. |
| `void sincronizarConTransform()` | Обновляет внутреннее состояние вида по глобальному `Transform` владельца. |
| `void serializeComponent(std::ostream * file) override` | Записывает метку `CAM2`, версию и поля FOV, ближней и дальней плоскостей, скорости, предпросмотра, проекции и ортографического размера; добавляет ближнюю плоскость и FOV переднего плана (версия 3), только если они отличаются от значений по умолчанию. |
| `void deserializeComponent(std::istream * file) override` | Читает блок камеры: с маркером `CAM2` читает поля проекции и, начиная с версии 3, поля переднего плана; без маркера возвращается назад и читает FOV, плоскости, скорость и предпросмотр, оставляя перспективу и ортографический размер 5. |
| `CameraComponent()` | Создаёт камеру, смотрящую в направлении -Z с вектором вверх +Y, в перспективе с FOV 45°, плоскостями 0.1 и 1000 и скоростью 5. |
| `void setUp(GameObject * objeto)` | Устанавливает `GameObject` — владельца камеры. |
| `void onLoaded(GameObject & owner) override` | По завершении загрузки привязывает владельца и выводит состояние вида из его глобального `Transform`. |
| `void refreshFromTransform()` | Принудительно считывает позицию и направление из глобального `Transform` владельца. |
| `void getViewMatrix(float * outMatrix) const` | Заново считывает `Transform` владельца и записывает в `outMatrix` матрицу вида `lookAt` из 16 float. |
| `void getProjectionMatrix(float * outMatrix,float aspect) const` | Записывает в `outMatrix` матрицу проекции для заданного `aspect`, используя дальнюю плоскость камеры. |
| `void getProjectionMatrix(float * outMatrix,float aspect,float limiteFarPlane) const` | Записывает в `outMatrix` проекцию: ортографическую с половиной высоты `orthoSize` и половиной ширины `orthoSize * aspect` или перспективную с FOV и дальней плоскостью, ограниченной `limiteFarPlane` (не ближе ближней плоскости плюс 0.01). |
| `void getViewmodelProjectionMatrix(float * outMatrix,float aspect) const` | Записывает в `outMatrix` проекцию слоя переднего плана: перспективу с FOV переднего плана (или FOV камеры, если он меньше или равен 1), ближней плоскостью переднего плана, ограниченной диапазоном [0.0005, 0.5], и дальней не менее 30; в ортографическом режиме использует обычную проекцию. |
| `void moverDireccion(const float direccion[3],float dt)` | Перемещает камеру по вектору [вправо, вверх, вперёд] в её локальных осях, масштабированному на `speed * dt`, и записывает результат в `Transform`. |
| `void desplazarPlanoVista(float deltaDerecha,float deltaArriba)` | Смещает камеру в мировых единицах вдоль её осей вправо и вверх, без применения скорости и времени, и записывает результат в `Transform`. |
| `void updateYaw(float dYawX,float dYawY)` | Прибавляет дельты рыскания и тангажа в градусах (тангаж ограничен ±89°), пересчитывает направление и записывает ориентацию в `Transform`. |
| `float orbitAround(const float * origen,float radio,float dYawX,float dYawY)` | Поворачивает камеру горизонтально вокруг `origen`, прибавляя `dYawX`, и размещает её на окружности XZ заданного радиуса, сохраняя её высоту и направляя на начало; `dYawY` не применяется. Возвращает использованный радиус, ограниченный [`radioMin`, `radioMax`]. |
| `const float * getPosition() const` | Возвращает указатель на внутреннюю позицию камеры (3 float). |
| `void setPosition(const float pos[3])` | Копирует внутреннюю позицию камеры, не записывая её в `Transform`. |
| `const float * getDirection() const` | Возвращает указатель на внутренний вектор направления (3 float). |
| `float getYawX() const` | Возвращает горизонтальный yaw в градусах. |
| `float getFov() const` | Возвращает вертикальное поле зрения в градусах. |
| `void setFov(float v)` | Устанавливает вертикальное поле зрения в градусах. |
| `Projection getProjection() const` | Возвращает тип проекции. |
| `void setProjection(Projection v)` | Устанавливает тип проекции. |
| `float getOrthoSize() const` | Возвращает половину высоты ортографического объёма в мировых единицах. |
| `void setOrthoSize(float v)` | Устанавливает половину высоты ортографического объёма в мировых единицах. |
| `float getNearPlane() const` | Возвращает расстояние до ближней плоскости. |
| `void setNearPlane(float v)` | Устанавливает расстояние до ближней плоскости. |
| `float getFarPlane() const` | Возвращает расстояние до дальней плоскости. |
| `void setFarPlane(float v)` | Устанавливает расстояние до дальней плоскости. |
| `float getNearPrimerPlano() const` | Возвращает ближнюю плоскость проекции переднего плана. |
| `void setNearPrimerPlano(float v)` | Устанавливает ближнюю плоскость переднего плана с минимумом 0.0005. |
| `float getFovPrimerPlano() const` | Возвращает FOV проекции переднего плана в градусах (0 использует FOV камеры). |
| `void setFovPrimerPlano(float v)` | Устанавливает FOV переднего плана: 0, если значение меньше или равно нулю; иначе ограничивает его диапазоном [15, 120] градусов. |
| `float getSpeed() const` | Возвращает скорость навигации в единицах в секунду. |
| `void setSpeed(float v)` | Устанавливает скорость навигации в единицах в секунду. |
| `bool getPintar() const` | Указывает, отрисовывается ли сцена с этой камеры в текстуру для показа в качестве предпросмотра. |
| `void setPintar(bool v)` | Включает или отключает предпросмотр этой камеры. |

#### `enum CameraComponent::Projection`

Тип проекции камеры: `Perspective` (0) или `Orthographic` (1); сериализуется целочисленное значение.

### [`Objetos/Componentes/Escena/CameraComponent.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/CameraComponent.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void rotarVector(const float * vec,float anguloGrados,const float * eje,float out[3])` | Поворачивает `vec` на угол в градусах вокруг `eje` по формуле Родрига и записывает результат в `out`; если угол нулевой или ось почти нулевая, копирует вектор без поворота. |

### [`Objetos/Componentes/Escena/Grid.h`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/Grid.h)

#### `class Grid`

Компонент сетки пола сцены: хранит видимость и цвет RGB, которые читает рендерер сетки; располагается согласно `Transform` своего объекта. Поля `tam` и `separacion` сериализуются, но не участвуют в отрисовке, которая использует бесконечную сетку фиксированной плотности.

| Функция | Описание |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Записывает метку `GRD1`, версию, размер полезной нагрузки и поля видимости, цвета, размера и интервала. |
| `void deserializeComponent(std::istream * file) override` | Читает блок сетки: с маркером `GRD1` проверяет версию и размер (устанавливает ошибку в потоке, если они недостаточны), читает поля и пропускает дополнительные данные; без маркера возвращается к началу и читает поля без заголовка. |
| `Grid() = default` | Конструктор по умолчанию: видимая сетка с цветом по умолчанию, размером 70 и шагом 1. |
| `bool getVisible() const` | Сообщает, видима ли сетка. |
| `void setVisible(bool value)` | Показывает или скрывает сетку. |
| `const float * getColor() const` | Возвращает указатель на внутренний цвет RGB сетки. |
| `void setColor(float r,float g,float b)` | Устанавливает цвет RGB сетки. |
| `float getTam() const` | Возвращает сериализованное значение `tam`. |
| `void setTam(float value)` | Устанавливает сериализуемое значение `tam`. |
| `float getSeparacion() const` | Возвращает сериализованное значение `separacion`. |
| `void setSeparacion(float value)` | Устанавливает сериализуемое значение `separacion`. |

### [`Objetos/Componentes/Escena/Light.h`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/Light.h)

#### `enum LightType`

Тип источника света: `DIRECTIONAL`, `POINT` или `SPOT`.

#### `class Light`

Компонент источника света, прикреплённый к `GameObject`, позиция и направление которого определяются `Transform` владельца. Хранит тип, фоновый, диффузный и зеркальный цвета, постоянный, линейный и квадратичный коэффициенты затухания и угол отсечения прожектора.

| Функция | Описание |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Записывает метку `LGT1`, версию, размер полезной нагрузки, тип как 32-битное целое, три цвета, затухание и угол отсечки. |
| `void deserializeComponent(std::istream * file) override` | Читает блок источника света: с маркером `LGT1` проверяет версию и размер (устанавливает ошибку в потоке, если они недостаточны), читает поля и пропускает дополнительные данные; без маркера возвращается к началу и читает поля без заголовка. |
| `Light()` | Конструктор по умолчанию: белый направленный свет с фоновой составляющей 0.1, затуханием (1, 0.09, 0.032) и отсечением 45°. |
| `LightType getType() const` | Возвращает тип источника света. |
| `void setType(LightType value)` | Устанавливает тип источника света. |
| `const float * getAmbient() const` | Возвращает указатель на фоновый цвет RGB. |
| `const float * getDiffuse() const` | Возвращает указатель на диффузный цвет RGB. |
| `const float * getSpecular() const` | Возвращает указатель на зеркальный цвет RGB. |
| `void setAmbient(float r,float g,float b)` | Устанавливает окружающий цвет RGB. |
| `void setDiffuse(float r,float g,float b)` | Устанавливает диффузный цвет RGB. |
| `void setSpecular(float r,float g,float b)` | Устанавливает зеркальный цвет RGB. |
| `float getConstant() const` | Возвращает постоянный коэффициент затухания. |
| `float getLinear() const` | Возвращает линейный коэффициент затухания. |
| `float getQuadratic() const` | Возвращает квадратичный коэффициент затухания. |
| `void setAttenuation(float c,float l,float q)` | Устанавливает постоянный, линейный и квадратичный коэффициенты затухания. |
| `float getSpotCutOff() const` | Возвращает угол отсечения прожектора в градусах. |
| `void setSpotCutOff(float angle)` | Устанавливает угол отсечки прожектора в градусах. |

### [`Objetos/Componentes/Escena/PropiedadesEscena.h`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/PropiedadesEscena.h)

#### `class PropiedadesEscena`

Компонент корня сцены с фоновым освещением, туманом (включение, цвет и расстояния), гравитацией и собственным 2D-фоном. Оборачивает `funshi::escena::PropiedadesEscena`, проверяет значения при их установке и сериализуется в формате `FunshiEngineSceneSerialization`.

| Функция | Описание |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Кодирует данные писателем `funshi::escena` и записывает их в поток. |
| `void deserializeComponent(std::istream * file) override` | Читает данные с помощью читателя `funshi::escena`; если блок не удаётся прочитать, сообщает об этом через `stderr` и восстанавливает значения по умолчанию. |
| `PropiedadesEscena() = default` | Конструктор по умолчанию: значения `funshi::escena::PropiedadesEscena` по умолчанию. |
| `const funshi::escena::PropiedadesEscena & datos() const` | Возвращает полные данные свойств сцены. |
| `void fijarDatos(const funshi::escena::PropiedadesEscena & datos)` | Заменяет все данные без проверки. |
| `const float * luzAmbiente() const` | Возвращает указатель на цвет RGB фонового освещения. |
| `void fijarLuzAmbiente(float r,float g,float b)` | Задаёт фоновый свет с ограничением каждого канала диапазоном [0, 1]. |
| `bool nieblaActiva() const` | Сообщает, включён ли туман. |
| `void fijarNieblaActiva(bool activa)` | Включает или выключает туман. |
| `const float * nieblaColor() const` | Возвращает указатель на цвет RGB тумана. |
| `void fijarNieblaColor(float r,float g,float b)` | Задаёт цвет тумана с ограничением каждого канала диапазоном [0, 1]. |
| `float nieblaInicio() const` | Возвращает расстояние, на котором начинается туман. |
| `float nieblaFin() const` | Возвращает расстояние, на котором туман становится полным. |
| `void fijarNieblaDistancias(float inicio,float fin)` | Задаёт расстояния тумана: сохраняет прежнее значение, если какое-либо не конечно, начало не опускается ниже 0, а конец остаётся не менее чем на 0.01 дальше начала. |
| `const float * gravedad() const` | Возвращает указатель на вектор гравитации сцены. |
| `void fijarGravedad(float x,float y,float z)` | Задаёт вектор гравитации, заменяя неконечные компоненты нулём. |
| `bool fondo2DPropio() const` | Указывает, использует ли 2D-сцена собственный цвет фона. |
| `void fijarFondo2DPropio(bool propio)` | Включает или выключает собственный цвет фона 2D-сцены. |
| `const float * fondo2D() const` | Возвращает указатель на цвет RGB 2D-фона. |
| `void fijarFondo2D(float r,float g,float b)` | Задаёт цвет 2D-фона с ограничением каждого канала диапазоном [0, 1]. |
| `void tomarNieblaDe(const Skybox & skybox)` | Копирует включение, цвет и расстояния тумана из `Skybox`, проверяя их так же, как сеттеры; используется, когда сцена не содержит этого компонента. |

### [`Objetos/Componentes/Escena/PropiedadesEscena.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/PropiedadesEscena.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `float finito(float v,float porDefecto)` | Возвращает `v`, если оно конечно, или `porDefecto` в противном случае. |
| `float color01(float v)` | Возвращает значение, ограниченное диапазоном [0, 1], считая неконечные значения равными 0. |

### [`Objetos/Componentes/Escena/Transform.h`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/Transform.h)

#### `class Transform`

Компонент локального преобразования объекта: перенос, поворот в виде угла в градусах плюс ось и масштаб, флаг `childsFreeze` (сериализуется) и `gizmoHabilitado` (только для редактора, не сериализуется). Значения записываются только через сеттеры или при чтении из бинарного файла; геттеры возвращают массивы только для чтения, и каждое изменение берёт новую ревизию.

| Функция | Описание |
|---|---|
| `void serializeComponent(std::ostream * fileNamePathContentObject) override` | Преобразует transform в `funshi::escena::Transform` и записывает его кодеком `FunshiEngineSceneSerialization`. |
| `void deserializeComponent(std::istream * fileNamePathContentObject) override` | Читает `funshi::escena::Transform` кодеком `FunshiEngineSceneSerialization` (с маркером `TRF2` или без него) и применяет его. |
| `funshi::escena::Transform aDatosEscena() const` | Возвращает данные transform как `funshi::escena::Transform`: позиция, поворот, масштаб и заморозка потомков. |
| `void desdeDatosEscena(const funshi::escena::Transform & datos)` | Копирует позицию, вращение, масштаб и заморозку дочерних объектов из `funshi::escena::Transform`, обновляет копии, возвращаемые геттерами, и берёт новую ревизию, если изменились позиция, вращение или масштаб. |
| `void marcarCambio()` | Берёт новую ревизию из глобального (атомарного) счётчика. |
| `Transform()` | Создаёт единичный transform: перенос 0, масштаб 1 и нулевой поворот. |
| `void setTranslatef(float x,float y,float z)` | Устанавливает перемещение и обновляет копию, возвращаемую `getTranslatef`; берёт новую ревизию, если какое-либо значение изменилось (побитовое сравнение). |
| `void setRotatef(float angle,float x,float y,float z)` | Устанавливает вращение как угол в градусах и ось (x, y, z) и обновляет копию, возвращаемую `getRotatef`; берёт новую ревизию, если какое-либо значение изменилось (побитовое сравнение). |
| `void setScalef(float x,float y,float z)` | Устанавливает масштаб и обновляет копию, возвращаемую `getScalef`; берёт новую ревизию, если какое-либо значение изменилось (побитовое сравнение). |
| `const float * getTranslatef() const` | Возвращает перенос (3 float) только для чтения. |
| `const float * getScalef() const` | Возвращает масштаб (3 float) только для чтения. |
| `const float * getRotatef() const` | Возвращает поворот (угол и ось, 4 float) только для чтения. |
| `std::uint64_t getRevision() const` | Возвращает ревизию позиции, вращения и масштаба: номер из глобального счётчика процесса, который берётся каждый раз, когда сеттер или чтение из бинарного файла меняют какое-либо значение, поэтому два `Transform` с одинаковой ревизией имеют одинаковые значения (копия `Transform` копирует его ревизию). 0 — `Transform` со значениями по умолчанию, который никогда не менялся. |
| `static std::uint64_t revisionGlobal()` | Возвращает последнюю ревизию, выданную глобальным счётчиком: она меняется каждый раз, когда меняется любой `Transform` процесса. |

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void buildMatrixFromTransform(const class Transform * t,float outMatrix[16])` | Записывает в `outMatrix` матрицу «перенос на поворот вокруг оси на угол (если ось не почти нулевая) на масштаб» `Transform` в порядке столбцов из 16 float. |
| `void decomposeMatrixToTransform(float inMatrix[16],class Transform * t)` | Раскладывает матрицу на перенос, вращение ось-угол и масштаб и записывает их в `Transform`. Ничего не изменяет, если матрица или результат содержат неконечные значения; если у какого-либо столбца масштаб почти нулевой, задаёт перенос, нулевое вращение и этот масштаб равным 0. |

### [`Objetos/Componentes/Escena/Transform.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Escena/Transform.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool difieren(const float * a,const float * b,std::size_t n)` | Возвращает `true`, если `n` чисел float в `a` и `b` различаются хотя бы одним битом (сравнение через `memcmp`). |

## Objetos/Componentes/Interfaz

Компоненты пользовательского интерфейса игры, прикрепляемые к объектам сцены. Включает компоненты нативного Canvas (холст, прямоугольные трансформации, изображения, панели, тексты, кнопки, группы и элементы управления), компонент HTML-интерфейса, привязанного к игровой области, и унифицированный компонент `InterfazGrafica`, объединяющий нативные, веб- и Kotlin-слои с общим состоянием.

### [`Objetos/Componentes/Interfaz/CanvasUI.h`](../../FunshiEngineGL/src/Objetos/Componentes/Interfaz/CanvasUI.h)

#### `class ComponenteUI`

Базовый шаблон компонентов Canvas, хранящих структуру данных библиотеки сериализации сцен (`funshi::escena`). Сериализует и десериализует эти данные кодеками библиотеки, преобразует пути к файлам между относительными и абсолютными и предоставляет доступ к данным на чтение и запись.

| Функция | Описание |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Копирует данные, преобразует их пути в относительные и записывает их в поток кодеком библиотеки сцен через `AdaptadorFlujo`. |
| `void deserializeComponent(std::istream * file) override` | Читает данные из потока кодеком библиотеки сцен и преобразует их пути в абсолютные. Если блок нечитаем, записывает предупреждение в `std::cerr` и оставляет значения по умолчанию. |
| `const Datos & datos() const` | Возвращает константную ссылку на данные компонента. |
| `Datos & datos()` | Возвращает изменяемую ссылку на данные компонента. |
| `void fijarDatos(const Datos & datos)` | Заменяет данные компонента копией `datos`. |

#### `class Canvas`

Корневой компонент Canvas: объект, которому он принадлежит, и его потомки с `RectTransformUI` и визуальным компонентом образуют интерфейс, отрисовываемый в порядке иерархии. Помимо сериализуемых данных хранит несохраняемое игровое состояние: `LienzoUI` с виджетами, сгенерированными в последнем кадре, и `SistemaUI` с взаимодействием мыши.

| Функция | Описание |
|---|---|
| `LienzoUI & lienzo()` | Возвращает холст с виджетами, сгенерированными из элементов Canvas. |
| `const LienzoUI & lienzo() const` | Возвращает холст со сгенерированными виджетами в режиме только для чтения. |
| `SistemaUI & sistema()` | Возвращает систему взаимодействия, которая отслеживает, над каким виджетом находится мышь. |
| `const SistemaUI & sistema() const` | Возвращает систему взаимодействия Canvas в режиме только для чтения. |

#### `class RectTransformUI`

Компонент элемента Canvas с прямоугольным преобразованием элемента (привязка, позиция и размер), определяемым `funshi::escena::RectTransformUI`.

#### `class ImagenUI`

Визуальный компонент Canvas, отрисовывающий изображение по данным `funshi::escena::ImagenUI`, включая путь к текстуре, который сохраняется относительно ассетов проекта.

#### `class PanelUI`

Визуальный компонент Canvas, отрисовывающий прямоугольную панель по данным `funshi::escena::PanelUI`.

#### `class TextoUI`

Визуальный компонент Canvas, отрисовывающий текст по данным `funshi::escena::TextoUI`.

#### `class BotonUI`

Визуальный компонент Canvas, представляющий интерактивную кнопку по данным `funshi::escena::BotonUI`.

#### `struct DatosGrupoUI`

Данные `GrupoUI`: непрозрачность `alfa` (по умолчанию 1), признак интерактивности потомков и признак блокировки мыши группой.

#### `class GrupoUI`

Компонент Canvas, применяющий ко всем потомкам своего элемента наследуемые непрозрачность и интерактивность без изменения их собственных цветов. Сериализуется в двоичном формате с сигнатурой `FUG1`.

| Функция | Описание |
|---|---|
| `const DatosGrupoUI & datos() const` | Возвращает константную ссылку на данные группы. |
| `DatosGrupoUI & datos()` | Возвращает изменяемую ссылку на данные группы. |
| `void fijarDatos(const DatosGrupoUI & d)` | Заменяет данные группы. |
| `void serializeComponent(std::ostream * file) override` | Записывает сигнатуру `FUG1`, версию формата, альфу и флаги интерактивности и блокировки мыши в виде байтов. |
| `void deserializeComponent(std::istream * file) override` | Восстанавливает значения по умолчанию и, если сигнатура и версия допустимы, читает альфу (ограниченную диапазоном [0, 1]) и индикаторы интерактивности и блокировки мыши. |

#### `struct DatosDeslizadorUI`

Данные `DeslizadorUI`: минимальное, максимальное и текущее значения, шаг (0 — непрерывный), признак интерактивности и цвета фона, заливки и ползунка.

#### `class DeslizadorUI`

Нативный элемент управления Canvas, представляющий горизонтальный слайдер. Сериализуется в двоичном формате с сигнатурой `FUD1`.

| Функция | Описание |
|---|---|
| `const DatosDeslizadorUI & datos() const` | Возвращает константную ссылку на данные ползунка. |
| `DatosDeslizadorUI & datos()` | Возвращает изменяемую ссылку на данные ползунка. |
| `void fijarDatos(const DatosDeslizadorUI & d)` | Заменяет данные ползунка. |
| `void serializeComponent(std::ostream * file) override` | Записывает сигнатуру `FUD1`, версию, диапазон, значение, шаг, флаг интерактивности и три цвета ползунка. |
| `void deserializeComponent(std::istream * file) override` | Восстанавливает значения по умолчанию и, если сигнатура и версия допустимы, читает диапазон, значение, шаг, интерактивность и цвета ползунка. |

#### `struct DatosCasillaUI`

Данные `CasillaUI`: признак отметки, признак интерактивности, текст подписи, размер шрифта и цвета фона, отметки и текста.

#### `class CasillaUI`

Нативный элемент управления Canvas, представляющий флажок с подписью. Сериализуется в двоичном формате с сигнатурой `FUC1`.

| Функция | Описание |
|---|---|
| `const DatosCasillaUI & datos() const` | Возвращает константную ссылку на данные флажка. |
| `DatosCasillaUI & datos()` | Возвращает изменяемую ссылку на данные флажка. |
| `void fijarDatos(const DatosCasillaUI & d)` | Заменяет данные флажка. |
| `void serializeComponent(std::ostream * file) override` | Записывает сигнатуру `FUC1`, версию, флаги отмеченности и интерактивности, текст, размер шрифта и цвета флажка. |
| `void deserializeComponent(std::istream * file) override` | Восстанавливает значения по умолчанию и, если сигнатура и версия допустимы, читает индикаторы, текст, размер шрифта и цвета; останавливается, если текст не удаётся прочитать. |

#### `struct DatosDesplegableUI`

Данные `DesplegableUI`: список вариантов, выбранный индекс, признак интерактивности, размер шрифта и цвета фона, списка, подсветки и текста.

#### `class DesplegableUI`

Нативный элемент управления Canvas, представляющий раскрывающийся список вариантов. Сериализуется в двоичном формате с сигнатурой `FUL1`.

| Функция | Описание |
|---|---|
| `const DatosDesplegableUI & datos() const` | Возвращает константную ссылку на данные выпадающего списка. |
| `DatosDesplegableUI & datos()` | Возвращает изменяемую ссылку на данные выпадающего списка. |
| `void fijarDatos(const DatosDesplegableUI & d)` | Заменяет данные выпадающего списка. |
| `void serializeComponent(std::ostream * file) override` | Записывает сигнатуру `FUL1`, версию, количество и текст каждого варианта, выбранный индекс, интерактивность, размер шрифта и четыре цвета. |
| `void deserializeComponent(std::istream * file) override` | Восстанавливает значения по умолчанию и, если сигнатура и версия допустимы, читает до 1024 вариантов, выбранный индекс, интерактивность, размер шрифта и цвета; останавливается, если какой-либо вариант не удаётся прочитать. |

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `template<typename Datos> void rutasParaGuardar(Datos &)` | Обобщённый шаблон, не изменяющий данные: типы данных Canvas без путей к файлам не требуют преобразования при сохранении. |
| `template<typename Datos> void rutasAlCargar(Datos &)` | Обобщённый шаблон, не изменяющий данные: типы данных Canvas без путей к файлам не требуют преобразования при загрузке. |
| `void rutasParaGuardar(funshi::escena::ImagenUI & datos)` | Преобразует путь к текстуре в данных `ImagenUI` в путь относительно корня ассетов проекта для сохранения в сцене. |
| `void rutasAlCargar(funshi::escena::ImagenUI & datos)` | Если путь к текстуре в данных `ImagenUI` не пуст, преобразует его в абсолютный после загрузки из сцены. |
| `GameObject * canvasQueContiene(GameObject & objeto)` | Обходит `objeto` и его предков и возвращает первого, у которого есть компонент `Canvas`, или `nullptr`, если его нет ни у кого. |

### [`Objetos/Componentes/Interfaz/CanvasUI.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Interfaz/CanvasUI.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void escribirStr(std::ostream * f,const std::string & s)` | Записывает в поток длину строки как беззнаковое 32-битное целое, а затем её байты. |
| `bool leerStr(std::istream * f,std::string & out,std::uint32_t limite=65536u)` | Считывает из потока строку, предваряемую её 32-битной длиной, и сохраняет её в `out`. Возвращает `false`, если чтение не удалось или длина превышает `limite` (по умолчанию 65536). |

### [`Objetos/Componentes/Interfaz/InterfaceComponent.h`](../../FunshiEngineGL/src/Objetos/Componentes/Interfaz/InterfaceComponent.h)

#### `enum AnclaInterfaz`

Позиция привязки интерфейса относительно игровой области в сетке три на три: `ArribaIzquierda`, `ArribaCentro`, `ArribaDerecha`, `MedioIzquierda`, `Centro`, `MedioDerecha`, `AbajoIzquierda`, `AbajoCentro` и `AbajoDerecha`. Сериализуется её числовое значение.

#### `class InterfaceComponent`

Компонент, связывающий с объектом интерфейс игрока, определённый в файле `.html` проекта и отображаемый как HUD перед главной камерой в игровом режиме. Хранит путь, признак активности, привязку, смещение, автоматический или фиксированный размер и порядок наложения `z` среди интерфейсов.

| Функция | Описание |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Записывает метку формата, путь к HTML относительно ассетов проекта, флаг активности, якорь, смещение, режим размера, размер и `z`. |
| `void deserializeComponent(std::istream * file) override` | Читает маркер формата и, если он присутствует, путь (преобразованный в абсолютный, максимум 4096 байт), активацию, якорь (Centro, если он недопустим), смещение, размер и `z`. Без маркера интерпретирует заголовок как длину имени ассета до 256 байт и загружает его как путь, оставляя остальное по умолчанию. |
| `InterfaceComponent() = default` | Конструктор по умолчанию: без пути, активный, привязан к центру, без смещения, с автоматическим размером и `z`, равным 0. |
| `const std::string & getRutaHtml() const` | Возвращает путь к файлу `.html` интерфейса; пустую строку, если его нет. |
| `void setRutaHtml(const std::string & ruta)` | Назначает путь к файлу `.html` интерфейса. |
| `bool estaActiva() const` | Возвращает `true`, если интерфейс активен и должен отображаться. |
| `void setActivo(bool valor)` | Включает или отключает интерфейс. |
| `AnclaInterfaz getAncla() const` | Возвращает якорь интерфейса относительно игровой области. |
| `void setAncla(AnclaInterfaz valor)` | Назначает якорь интерфейса. |
| `const glm::vec2 & getDesplazamiento() const` | Возвращает смещение интерфейса, отсчитываемое от его якоря. |
| `void setDesplazamiento(const glm::vec2 & valor)` | Назначает смещение интерфейса от его якоря. |
| `bool usaTamanoAuto() const` | Возвращает `true`, если размер определяется CSS HTML-документа. |
| `void setTamanoAuto(bool valor)` | Выбирает между автоматическим размером, определяемым CSS, и фиксированным размером. |
| `const glm::vec2 & getTamano() const` | Возвращает фиксированный размер интерфейса, используемый при отключённом автоматическом размере. |
| `void setTamano(const glm::vec2 & valor)` | Назначает фиксированный размер интерфейса. |
| `float getZ() const` | Возвращает порядок наложения интерфейса относительно остальных. |
| `void setZ(float valor)` | Назначает порядок наложения интерфейса. |

### [`Objetos/Componentes/Interfaz/InterfazGrafica.h`](../../FunshiEngineGL/src/Objetos/Componentes/Interfaz/InterfazGrafica.h)

#### `enum TipoCapaInterfaz`

Тип движка, обслуживающего слой `InterfazGrafica`: `Nativa` (виджеты `LienzoUI`), `Web` (HTML/CSS/JS) или `Kotlin` (декларативный интерфейс на Kotlin).

#### `struct ConfigCapaWeb`

Конфигурация веб-слоя: путь к HTML, привязка, смещение, автоматический или фиксированный размер и размер.

#### `struct ConfigCapaKotlin`

Конфигурация слоя Kotlin: путь к скрипту `.kt`, имя класса интерфейса и параметры в JSON.

#### `class EstadoInterfazCompartido`

Хранилище ключ-значение JSON-значений, общее для всех слоёв `InterfazGrafica`. Ведёт счётчик ревизий, увеличивающийся при каждом изменении, сериализуется как JSON-объект и разрешает маркеры `{{clave}}` в строках.

| Функция | Описание |
|---|---|
| `bool establecer(const std::string & clave,const std::string & valorJson)` | Сохраняет `valorJson` под `clave` и увеличивает ревизию, если значение изменилось. Возвращает `false`, если ключ пуст. |
| `std::string leer(const std::string & clave) const` | Возвращает JSON, сохранённый под `clave`, или пустую строку, если его нет. |
| `bool existe(const std::string & clave) const` | Возвращает `true`, если под `clave` сохранено значение. |
| `void limpiar()` | Удаляет все значения и увеличивает ревизию, если какое-либо значение было. |
| `const std::map<std::string,std::string> & entradas() const` | Возвращает полное отображение ключей на значения JSON. |
| `std::size_t revision() const` | Возвращает счётчик ревизий, который меняется при каждом изменении состояния. |
| `std::string serializarJson() const` | Возвращает состояние в виде JSON-объекта; значения, не являющиеся допустимым JSON, сохраняются как строки. |
| `bool deserializarJson(const std::string & jsonObjeto)` | Интерпретирует `jsonObjeto` и добавляет или заменяет каждый его ключ значением, сериализованным в JSON, увеличивая ревизию. Возвращает `false`, если текст не является корректным объектом JSON. |
| `std::string resolverPlaceholders(const std::string & texto) const` | Возвращает `texto`, в котором каждый маркер `{{clave}}` заменён сохранённым читаемым значением; маркеры несуществующих ключей или без закрытия остаются без изменений. |

#### `struct CapaInterfaz`

Упорядочиваемый слой внутри `InterfazGrafica` с идентификатором, типом, признаком активности и локальным порядком `zLocal`. Содержит данные каждого типа (нативный холст, веб-конфигурация и конфигурация Kotlin) и несериализуемое состояние выполнения: систему взаимодействия, адаптер `InterfaceComponent` для веб-слоя, а также handle и ошибку экземпляра Kotlin.

| Функция | Описание |
|---|---|
| `CapaInterfaz() = default` | Конструктор по умолчанию: активный нативный слой с `zLocal` 0 и без состояния выполнения. |
| `CapaInterfaz(const CapaInterfaz & otra)` | Копирует идентификатор, тип, активность, `zLocal`, нативный холст и веб- и Kotlin-конфигурации; состояние выполнения (система взаимодействия, веб-адаптер и экземпляр Kotlin) не копируется. |
| `CapaInterfaz & operator =(const CapaInterfaz & otra)` | Уничтожает собственный экземпляр Kotlin, если он есть, копирует настраиваемые данные из `otra` и сбрасывает систему взаимодействия, веб-адаптер и ошибку Kotlin. |
| `CapaInterfaz(CapaInterfaz &&) = default` | Перемещающий конструктор по умолчанию. |
| `CapaInterfaz & operator =(CapaInterfaz &&) = default` | Перемещающий оператор присваивания по умолчанию. |
| `InterfaceComponent * sincronizarAdaptadorWeb(bool componenteActivo,float zComponente)` | Для веб-слоя при необходимости создаёт адаптер `InterfaceComponent` и копирует в него путь, якорь, смещение и размер с комбинированной активностью и `z`, равным `zComponente + zLocal * 0.001`. Возвращает адаптер или `nullptr`, если слой не веб. |

#### `class InterfazGrafica`

Единый компонент графических интерфейсов игры, объединяющий нативные, веб- и Kotlin-слои с порядком наложения по `z` и `zLocal`, диспетчеризацией ввода от верхнего слоя к нижнему и `EstadoInterfazCompartido`. Сериализуется в двоичный блок с меткой `IGU1`.

| Функция | Описание |
|---|---|
| `InterfazGrafica() = default` | Конструктор по умолчанию: активный, с `z` 0, без слоёв и с пустым общим состоянием. |
| `bool estaActiva() const` | Возвращает `true`, если компонент активен. |
| `void setActiva(bool valor)` | Включает или отключает компонент. |
| `float getZ() const` | Возвращает порядок наложения компонента. |
| `void setZ(float valor)` | Назначает порядок наложения компонента. |
| `EstadoInterfazCompartido & estado()` | Возвращает общее для слоёв состояние, доступное для изменения. |
| `const EstadoInterfazCompartido & estado() const` | Возвращает общее для слоёв состояние в режиме только для чтения. |
| `std::vector<CapaInterfaz> & capas()` | Возвращает изменяемый список слоёв. |
| `const std::vector<CapaInterfaz> & capas() const` | Возвращает список слоёв в режиме только для чтения. |
| `CapaInterfaz * buscarCapa(const std::string & id)` | Возвращает слой с идентификатором `id` или `nullptr`, если его нет. |
| `const CapaInterfaz * buscarCapa(const std::string & id) const` | Возвращает константный слой с идентификатором `id` или `nullptr`, если его нет. |
| `CapaInterfaz & agregarCapaNativa(const std::string & id,float zLocal=0.0f)` | Добавляет в конец нативный слой с `zLocal` и возвращает его; если `id` пусто, генерирует `capa_nativa_<n>`. |
| `CapaInterfaz & agregarCapaWeb(const std::string & id,const std::string & rutaHtml="",float zLocal=0.0f)` | Добавляет в конец веб-слой с заданными путём к HTML и `zLocal` и возвращает его; если `id` пусто, генерирует `capa_web_<n>`. |
| `CapaInterfaz & agregarCapaKotlin(const std::string & id,const std::string & rutaScriptKt="",const std::string & nombreClase="",float zLocal=0.0f)` | Добавляет в конец Kotlin-слой с заданными скриптом, классом и `zLocal` и возвращает его; если `id` пусто, генерирует `capa_kotlin_<n>`. |
| `bool quitarCapa(const std::string & id)` | Удаляет первый слой с идентификатором `id`. Возвращает `false`, если его нет. |
| `bool quitarCapaIndice(std::size_t indice)` | Уничтожает экземпляр Kotlin слоя в `indice`, если он есть, и удаляет слой из списка. Возвращает `false`, если индекс вне диапазона. |
| `bool moverCapa(std::size_t desde,std::size_t hasta)` | Перемещает слой из позиции `desde` в позицию `hasta`. Возвращает `false`, если какой-либо индекс вне диапазона или они равны. |
| `std::vector<CapaInterfaz * > capasActivasOrdenadas()` | Возвращает указатели на активные слои, стабильно упорядоченные по возрастанию `zLocal` (от задних к передним); пусто, если компонент неактивен. |
| `bool actualizarInteraccion(const EntradaUI & entrada,float anchoPantalla,float altoPantalla)` | Обновляет взаимодействие слоёв с `actualizarInteraccionFiltrando` и возвращает `true`, если какой-либо интерактивный слой захватил указатель. |
| `EntradaUI actualizarInteraccionFiltrando(const EntradaUI & entrada,float anchoPantalla,float altoPantalla,bool * outCapturoAlgo=nullptr)` | Синхронизирует Kotlin-слои с их скриптом и обходит нативные и Kotlin-слои спереди назад: вычисляет их раскладку, обновляет взаимодействие и удаляет из ввода перекрытые указатели; в Kotlin-слоях передаёт щелчки их экземпляру и повторно синхронизирует при изменении состояния. Возвращает оставшийся ввод и указывает в `outCapturoAlgo`, был ли захват. |
| `bool hayInteractivoSobre() const` | Возвращает `true`, если компонент активен и какой-либо активный нативный или Kotlin-слой имеет интерактивный виджет под указателем. |
| `static std::unique_ptr<InterfazGrafica> desdeInterfaceComponent(const InterfaceComponent & web,const std::string & idCapa="capa_web")` | Создаёт `InterfazGrafica` с активацией и `z` из `web` и единственным веб-слоем `idCapa`, который копирует его путь, якорь, смещение и размер. |
| `void serializeComponent(std::ostream * file) override` | Записывает метку `IGU1`, версию и блок с размером, содержащий активность, `z`, общее состояние в JSON и каждый слой с его данными в зависимости от типа: нативные виджеты, веб-конфигурация или конфигурация Kotlin, с путями относительно проекта. |
| `void deserializeComponent(std::istream * file) override` | Проверяет маркер и размер блока (устанавливает ошибку в потоке, если он превышает 8 МиБ) и читает активацию, `z`, общее состояние и до 256 слоёв с их данными и абсолютными путями. Уничтожает экземпляры Kotlin существующих слоёв и заменяет их прочитанными; нечитаемый слой останавливает чтение. |
| `~InterfazGrafica()` | Уничтожает в `MotorInterfazKotlin` экземпляры Kotlin, связанные со слоями. |

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline const char * nombreTipoCapaInterfaz(TipoCapaInterfaz tipo)` | Возвращает текстовое имя типа слоя: `nativa`, `web` или `kotlin`. |
| `inline bool tipoCapaInterfazDesdeNombre(const std::string & nombre,TipoCapaInterfaz & out)` | Преобразует имя в `TipoCapaInterfaz`, принимая синонимы (`native`/`ui`, `html`, `kt`), и записывает его в `out`. Возвращает `false`, если имя не соответствует ни одному типу. |

### [`Objetos/Componentes/Interfaz/InterfazGrafica.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Interfaz/InterfazGrafica.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void escribirStr(std::ostream & out,const std::string & s)` | Записывает `s` в двоичный поток как длину `std::size_t`, за которой следуют его байты. |
| `bool leerStr(std::istream & in,std::string & s,std::size_t cota)` | Считывает строку, предваряемую её длиной в `std::size_t`. Возвращает `false`, если чтение не удалось или длина превышает `cota`. |
| `void escribirWidgetBin(std::ostream & out,const WidgetUI & w)` | Записывает в двоичном виде `WidgetUI` нативного слоя: идентификатор, тип, якорь, смещение, размер, цвета фона и текста, текст, относительный путь к текстуре, размер текста, видимость, выравнивание и перенос строк. |
| `bool leerWidgetBin(std::istream & in,WidgetUI & w)` | Считывает `WidgetUI`, записанный `escribirWidgetBin`, преобразует путь текстуры в абсолютный и заменяет тип, якорь или выравнивание вне диапазона значениями по умолчанию. Возвращает `false`, если поток даёт сбой или строка превышает свой предел. |
| `std::string valorLegibleDeJson(const std::string & rawJson)` | Интерпретирует `rawJson`: возвращает содержимое без кавычек, если это JSON-строка, его компактный дамп, если это другое значение, или исходный текст, если это недопустимый JSON. |

## Objetos/Componentes/Juego2D

Компоненты, специфичные для 2D-игр. Включает `Animador2D`, анимирующий листы спрайтов по сетке с необязательной машиной состояний, и `Tilemap` — многослойную сетку тайлов с атласом, картой коллизий и кешем отрисовки, а также инструменты кисти редактора, которые изменяют его и регистрируют изменения для отмены.

### [`Objetos/Componentes/Juego2D/Animador2D.h`](../../FunshiEngineGL/src/Objetos/Componentes/Juego2D/Animador2D.h)

#### `class Animador2D`

Компонент, анимирующий спрайт-лист: разбивает текстуру соседнего `SpriteRenderer` на сетку столбцов и строк и проходит диапазон кадров с фиксированным fps, записывая в спрайт UV-область каждого кадра. Может делегировать текстуру, сетку, диапазон, fps и зацикливание графу состояний анимации (`.animgraph.json`), вычисляемому `MaquinaEstadosAnimacion`. Текущий кадр и накопленное время не сериализуются.

| Функция | Описание |
|---|---|
| `Animador2D()` | Конструктор по умолчанию: сетка 1x1, полный диапазон, 8 fps, зацикливание, воспроизведение и без графа состояний. |
| `int getColumnas() const` | Возвращает количество столбцов сетки листа. |
| `void setColumnas(int columnas)` | Назначает количество столбцов сетки. |
| `int getFilas() const` | Возвращает количество строк сетки листа. |
| `void setFilas(int filas)` | Назначает количество строк сетки. |
| `int getPrimerFrame() const` | Возвращает индекс первого кадра анимируемого диапазона. |
| `void setPrimerFrame(int frame)` | Назначает индекс первого кадра анимируемого диапазона. |
| `int getUltimoFrame() const` | Возвращает индекс последнего кадра диапазона; отрицательное значение означает последний кадр сетки. |
| `void setUltimoFrame(int frame)` | Назначает последний кадр диапазона; отрицательное значение обозначает последний кадр сетки. |
| `float getFps() const` | Возвращает скорость анимации в кадрах в секунду. |
| `void setFps(float fps)` | Назначает скорость анимации в кадрах в секунду. |
| `bool getBucle() const` | Возвращает `true`, если анимация по окончании возвращается к первому кадру. |
| `void setBucle(bool bucle)` | Включает или отключает зацикливание. |
| `bool getReproduciendo() const` | Возвращает `true`, если анимация продвигается со временем. |
| `void setReproduciendo(bool reproduciendo)` | Воспроизводит анимацию или ставит её на паузу. |
| `int getFrameActual() const` | Возвращает индекс отображаемого в данный момент кадра. |
| `int getTotalFrames() const` | Возвращает общее количество кадров сетки (столбцы на строки). |
| `void reiniciar()` | Возвращается к первому кадру диапазона (0, если он отрицательный), обнуляет накопленное время и снимает отметку завершённого клипа. |
| `const std::string & rutaGrafoEstado() const` | Возвращает путь к назначенному графу состояний анимации; пустой, если его нет. |
| `void setRutaGrafoEstado(const std::string & ruta)` | Назначает путь к графу состояний и перезагружает его с диска. |
| `void setGrafoEnMemoria(std::shared_ptr<const GrafoAnimacion> grafo)` | Использует граф, уже загруженный в память, очищает ошибку, перезапускает с ним машину состояний и применяет параметры начального состояния, не затрагивая текстуру спрайта. |
| `const std::shared_ptr<const GrafoAnimacion> & grafo() const` | Возвращает загруженный граф состояний или пустой указатель, если его нет. |
| `const std::string & errorGrafo() const` | Возвращает сообщение последней ошибки загрузки графа; пустое, если граф загружен успешно. |
| `void recargarGrafoEstado()` | Загружает граф по назначенному пути (преобразованному в абсолютный) и перезапускает с ним конечный автомат, применяя начальное состояние. Без пути или при ошибке загрузки оставляет автомат без графа; во втором случае сохраняет сообщение об ошибке. |
| `MaquinaEstadosAnimacion & maquinaEstados()` | Возвращает конечный автомат анимации, изменяемый. |
| `const MaquinaEstadosAnimacion & maquinaEstados() const` | Возвращает конечный автомат анимации в режиме только для чтения. |
| `void setParamBool(const std::string & nombre,bool valor)` | Назначает логический параметр машины состояний. |
| `void setParamInt(const std::string & nombre,int valor)` | Назначает целочисленный параметр машины состояний. |
| `void setParamFloat(const std::string & nombre,float valor)` | Назначает вещественный параметр машины состояний. |
| `void dispararTrigger(const std::string & nombre)` | Активирует триггер конечного автомата. |
| `std::string nombreEstadoActual() const` | Возвращает имя текущего состояния конечного автомата. |
| `void aplicarFrameActual(GameObject & owner)` | Записывает в `SpriteRenderer` из `owner` UV-область текущего кадра без продвижения времени, предварительно корректируя кадр, если он вне диапазона. Ничего не делает, если сетка недопустима или спрайта нет. |
| `void onLoaded(GameObject & owner) override` | При загрузке объекта перезагружает граф состояний, если у него есть путь, и применяет его состояние (включая текстуру спрайта), а затем применяет UV-область текущего кадра. |
| `void onUpdate(GameObject & owner,float deltaTime) override` | При наличии графа применяет состояние, если оно изменилось или срабатывает переход. Если идёт воспроизведение, продвигает кадры согласно `deltaTime`, не более 200 шагов за вызов, возвращаясь к началу в цикле или останавливаясь и помечая клип как завершённый. Всегда обновляет UV-область спрайта. |
| `void serializeComponent(std::ostream * file) override` | Записывает сигнатуру `FA22`, столбцы, строки, первый и последний кадр, fps, флаги зацикливания и воспроизведения и путь к графу относительно проекта. |
| `void deserializeComponent(std::istream * file) override` | Читает данные с сигнатурой `FA21` или `FA22`, ограничивая сетку, диапазон и fps (8, если значение недопустимо), а путь к графу — только с `FA22`; сбрасывает состояние выполнения на первый кадр. С другой сигнатурой возвращает поток назад и ничего не изменяет. |
| `int finEfectivo() const` | Возвращает индекс последнего действующего кадра: последний кадр сетки, если `ultimoFrame` отрицателен, или `ultimoFrame`, ограниченный сеткой. |
| `void aplicarEstadoActual(GameObject * owner)` | Копирует в аниматор сетку, диапазон, fps (8, если недопустимы) и зацикливание текущего состояния машины, перезапускает воспроизведение с первого кадра и, если `owner` не null и состояние задаёт текстуру, назначает её `SpriteRenderer`, если она отличается. Ничего не делает без текущего состояния. |

### [`Objetos/Componentes/Juego2D/Animador2D.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Juego2D/Animador2D.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `int acotar(int valor,int minimo,int maximo)` | Возвращает `valor`, ограниченное интервалом [`minimo`, `maximo`]. |
| `void escribirRuta(std::ostream * file,const std::string & ruta)` | Записывает длину пути как 32-битное целое, а затем его байты. |
| `void leerRuta(std::istream * file,std::string & ruta)` | Считывает путь, предваряемый его 32-битной длиной; если длина превышает 4096 байт, пропускает эти байты в потоке и оставляет путь пустым. |

### [`Objetos/Componentes/Juego2D/PincelTilemap.h`](../../FunshiEngineGL/src/Objetos/Componentes/Juego2D/PincelTilemap.h)

#### `struct CeldaTilemap`

Целочисленные координаты (`x`, `y`) ячейки слоя тайлмапа; строка 0 — верхняя.

#### `struct CambioTile`

Запись изменения ячейки тайлмапа для отмены и повтора: слой, координаты, предыдущий id и новый id.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::optional<CeldaTilemap> celdaDesdeLocal(const Tilemap & tilemap,int capa,float lx,float ly)` | Преобразует точку в локальных координатах объекта (`lx`, `ly`) в ячейку указанного слоя, где ячейка (x, y) занимает [x, x+1] по X и [-(y+1), -y] по Y. Возвращает пустое значение, если слой не существует, точка не конечна или находится вне сетки. |
| `std::vector<CambioTile> pintar(Tilemap & tilemap,int capa,CeldaTilemap celda,std::uint32_t id)` | Закрашивает ячейку слоя значением `id` (0 стирает) и возвращает список фактических изменений, пустой, если ячейка вне слоя или уже имела это значение. |
| `std::vector<CambioTile> rellenar(Tilemap & tilemap,int capa,CeldaTilemap celda,std::uint32_t id)` | Заливает значением `id` связную область (четыре соседа) ячеек с тем же значением, что и у начальной ячейки, с помощью явного стека, и возвращает применённые изменения. Ничего не делает, если ячейка вне границ или уже имеет это значение. |
| `std::vector<CambioTile> rectangulo(Tilemap & tilemap,int capa,CeldaTilemap a,CeldaTilemap b,std::uint32_t id)` | Закрашивает значением `id` все ячейки прямоугольника между углами `a` и `b` включительно и в любом порядке, обрезанного по слою. Возвращает фактические изменения. |
| `void deshacer(Tilemap & tilemap,const std::vector<CambioTile> & cambios)` | Обходит изменения в обратном порядке и восстанавливает в каждой ячейке её предыдущее значение. |
| `void rehacer(Tilemap & tilemap,const std::vector<CambioTile> & cambios)` | Обходит изменения по порядку и повторно применяет к каждой ячейке её новое значение. |

### [`Objetos/Componentes/Juego2D/PincelTilemap.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Juego2D/PincelTilemap.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `bool dentro(const CapaTilemap & c,int x,int y)` | Возвращает `true`, если ячейка (`x`, `y`) находится в пределах размеров слоя. |
| `void aplicarUna(Tilemap & tilemap,int capa,int x,int y,std::uint32_t id,std::vector<CambioTile> & cambios)` | Закрашивает ячейку значением `id`, если её текущее значение отличается, и добавляет в `cambios` запись с предыдущим и новым значениями. |

### [`Objetos/Componentes/Juego2D/Tilemap.h`](../../FunshiEngineGL/src/Objetos/Componentes/Juego2D/Tilemap.h)

#### `struct CapaTilemap`

Слой `Tilemap`: имя, видимость, признак генерации коллизии, размеры и сетка id тайлов (0 — пустая ячейка, остальные индексируют тайлсет), а также локальное преобразование (позиция, поворот вокруг Z и масштаб по X и Y) относительно объекта. Его `Transform`, редактируемый гизмо, не сериализуется.

#### `class Tilemap`

Компонент 2D-карты тайлов: хранит путь к внешнему тайлсету в JSON с его атласом и коллизиями по тайлам и список слоёв, редактируемых по ячейкам. Запекает видимые слои в единый меш, кэшируемый по ревизии и используемый рендерером, а его счётчик ревизий позволяет рендерингу и физике обнаруживать изменения. Не зависит от OpenGL и физического движка.

| Функция | Описание |
|---|---|
| `Tilemap()` | Создаёт тайлмап без тайлсета и слоёв и назначает ему уникальный идентификатор экземпляра, взятый из глобального атомарного счётчика. |
| `const std::string & getRutaTileset() const` | Возвращает путь к назначенному тайлсету. |
| `void setRutaTileset(const std::string & ruta)` | Назначает путь к тайлсету, абсолютный или относительный к ассетам, и перезагружает его метаданные. |
| `const Tileset & getTileset() const` | Возвращает загруженный тайлсет. |
| `bool tilesetValido() const` | Возвращает `true`, если тайлсет загружен успешно. |
| `const std::string & getUltimoErrorTileset() const` | Возвращает сообщение о последней ошибке при загрузке или сохранении тайлсета. |
| `void recargarTileset()` | Заново считывает с диска JSON тайлсета по назначенному пути, сохраняет ошибку при неудаче и увеличивает ревизию. |
| `std::string rutaImagenTileset() const` | Возвращает абсолютный путь к изображению атласа тайлсета или пустую строку, если пути к тайлсету нет. |
| `int cantidadCapas() const` | Возвращает количество слоёв. |
| `const CapaTilemap * capa(int indice) const` | Возвращает слой по `indice` или `nullptr`, если индекс вне диапазона. |
| `CapaTilemap * capa(int indice)` | Возвращает изменяемый слой по `indice` или `nullptr`, если индекс вне диапазона. |
| `int agregarCapa(const std::string & nombre,int ancho,int alto,bool colision)` | Добавляет видимый слой со всеми пустыми ячейками и инициализированным локальным `Transform` и увеличивает ревизию. Возвращает его индекс или -1, если размеры не лежат в пределах от 1 до 4096 или слоёв уже 256. |
| `bool eliminarCapa(int indice)` | Удаляет слой с индексом `indice` и увеличивает ревизию. Возвращает `false`, если индекс недопустим. |
| `bool moverCapa(int indice,int nuevoIndice)` | Перемещает слой из `indice` в `nuevoIndice` и увеличивает ревизию. Возвращает `false`, если какой-либо индекс недопустим или они равны. |
| `std::string generarNombreCapaUnico(const std::string & base="Capa") const` | Возвращает первое имя вида `<base> <n>`, которое не использует ни один слой; при пустом `base` использует `Capa`. |
| `void setCapaVisible(int indice,bool visible)` | Изменяет видимость слоя и увеличивает ревизию, если значение изменилось. |
| `void setCapaColision(int indice,bool colision)` | Указывает, создаёт ли слой коллизию, и увеличивает ревизию, если значение изменилось. |
| `void setCapaNombre(int indice,const std::string & nombre)` | Переименовывает слой; пустое имя заменяется на `Capa`. |
| `void setCapaPosicion(int indice,float x,float y,float z)` | Назначает локальную позицию слоя, обновляет его `Transform` и увеличивает ревизию, если позиция изменилась. |
| `void setCapaRotacionZ(int indice,float grados)` | Назначает поворот слоя в градусах вокруг Z, обновляет его `Transform` и увеличивает ревизию, если поворот изменился. |
| `void setCapaEscala(int indice,float sx,float sy)` | Назначает масштаб слоя по X и Y, принудительно задавая минимальное абсолютное значение 0.0001 с сохранением знака; обновляет его `Transform` и увеличивает ревизию, если масштаб изменился. |
| `Transform * transformDeCapa(int indice)` | Возвращает локальный `Transform` слоя, создавая и синхронизируя его, если он не существует, или `nullptr`, если индекс недопустим. |
| `void sincronizarDesdeTransformCapa(int indice)` | Читает позицию, вращение и масштаб `Transform` слоя (например, после манипуляций гизмо), берёт только поворот вокруг Z, отбрасывает неконечные значения и применяет их к слою; затем нормализует вращение и масштаб `Transform`. |
| `int capaConGizmoActivo() const` | Возвращает индекс слоя с включённым гизмо или -1, если такого нет. |
| `void setGizmoCapa(int indice,bool activo)` | Включает или отключает гизмо слоя; при включении отключает его в остальных слоях, так что он есть только у одного. |
| `void matrizLocalCapa(int indice,float out[16]) const` | Записывает в `out` матрицу 4x4 слоя в порядке столбцов T(позиция)·Rz(поворот)·S(масштабX, масштабY, 1); при недопустимом индексе оставляет единичную матрицу. |
| `void pintar(int indice,int x,int y,std::uint32_t id)` | Назначает `id` ячейке (`x`, `y`) слоя (0 очищает её) и увеличивает ревизию, если значение изменилось; игнорирует недопустимые ячейки или слои. |
| `std::uint32_t tileEn(int indice,int x,int y) const` | Возвращает id ячейки (`x`, `y`) слоя или 0, если слой или ячейка недопустимы. |
| `ColisionTile colisionDeTile(std::uint32_t id) const` | Возвращает форму коллизии, заданную в тайлсете для тайла `id`. |
| `bool fijarColisionTile(std::uint32_t id,const ColisionTile & colision,bool guardarEnDisco=true)` | Назначает форму коллизии тайла `id` в тайлсете, увеличивает ревизию и, если `guardarEnDisco`, записывает JSON тайлсета. Возвращает `false`, если тайлсет недопустим, id вне диапазона или запись не удалась. |
| `std::uint64_t idInstancia() const` | Возвращает уникальный идентификатор этого работающего экземпляра. |
| `std::uint64_t revision() const` | Возвращает счётчик ревизий, который меняется при каждом редактировании тайлов, слоёв или тайлсета. |
| `bool construirGeometria(Mesh & out) const` | Генерирует в `out` по одному quad на каждую непустую ячейку каждого видимого слоя с трансформацией слоя, UV атласа и нормалью +Z в локальном пространстве (1 тайл = 1 единица, строка 0 сверху). Возвращает `false`, если тайлсет недопустим или нет закрашенных ячеек. |
| `const Mesh & mallaHorneada() const` | Возвращает кэшированный запечённый меш, перестраивая его через `construirGeometria` только при изменении ревизии; карта без ячеек возвращает пустой меш. |
| `void onLoaded(GameObject & dueno) override` | Перезагружает тайлсет с диска при загрузке объекта. |
| `void serializeComponent(std::ostream * file) override` | Записывает сигнатуру `FTM1`, версию 2, путь к тайлсету относительно проекта и для каждого слоя имя, флаги видимости и коллизий, размеры, локальную трансформацию и сетку id. |
| `void deserializeComponent(std::istream * file) override` | Читает формат с сигнатурой `FTM1` версии 1 или 2 с абсолютным путём и до 256 слоями со стороной, ограниченной 4096; версия 2 включает трансформацию каждого слоя. Сбрасывает тайлсет и увеличивает ревизию. С другой сигнатурой возвращает поток назад, ничего не изменяя. |

### [`Objetos/Componentes/Juego2D/Tilemap.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Juego2D/Tilemap.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `vec3 transformarPuntoCapa(const CapaTilemap & c,float lx,float ly)` | Применяет к локальной точке (`lx`, `ly`) масштаб, поворот вокруг Z и перемещение слоя и возвращает результирующую точку в локальном пространстве объекта. |
| `void escribirCadena(std::ostream * file,const std::string & texto)` | Записывает длину текста как 32-битное целое, а затем его байты. |
| `void leerCadena(std::istream * file,std::string & texto,std::size_t cota)` | Считывает текст, предваряемый его 32-битной длиной; если длина превышает `cota`, пропускает эти байты и оставляет текст пустым, чтобы не нарушить выравнивание потока. |
| `void sincronizarTransformDesdeCapa(CapaTilemap & c)` | Создаёт локальный `Transform` слоя, если его нет, с отключённым гизмо и копирует в него позицию, поворот вокруг Z и масштаб слоя. |

## Objetos/Componentes/Nucleo

Ядро системы компонентов. Определяет базовый класс `Component` с его сериализацией и хуками, `CatalogoComponentes`, описывающий каждый тип с его создателями и панелями, и `ComponentFactory`, создающую компоненты по имени.

### [`Objetos/Componentes/Nucleo/CatalogoComponentes.h`](../../FunshiEngineGL/src/Objetos/Componentes/Nucleo/CatalogoComponentes.h)

#### `enum DimensionesComponente`

Размерность проекта, в которой компонент имеет смысл и предлагается в меню добавления компонента: `DosD`, `TresD` или `Ambas`.

#### `struct ContextoPanel`

Данные, получаемые создателями панелей инспектора: инспектируемый объект и сервисы, внедряемые сценой (`EditorController`, `AudioEngine`, размерность проекта и предпросмотр материала, который может быть `nullptr`).

#### `struct DescriptorComponente`

Метаданные типа компонента в каталоге: имя типа (ключ и сохраняемое имя), локализуемый текст и подпись на испанском, альтернативный псевдоним, размерности, подменю, значок, предварительное требование и его пояснение, флаги `soloRaiz`, `permiteMultiples` и `esCollider`, а также функции, создающие компонент и его панель инспектора.

#### `class CatalogoComponentes`

Singleton с таблицей всех типов компонентов движка, каждый из которых описывается `DescriptorComponente`. Используется `ComponentFactory`, `Entity::addComponent` и инспектором для создания компонентов и панелей, поиска типов по имени и применения политики уникальности.

| Функция | Описание |
|---|---|
| `static const CatalogoComponentes & instancia()` | Возвращает единственный экземпляр каталога, создаваемый при первом обращении. |
| `const std::vector<DescriptorComponente> & descriptores() const` | Возвращает список дескрипторов компонентов в порядке их регистрации. |
| `const DescriptorComponente * buscar(const std::string & nombre) const` | Нормализует имя до простого имени типа (без пространства имён и префикса `class`/`struct`) и возвращает дескриптор, имя или псевдоним которого совпадает, или `nullptr`, если типа нет в каталоге. |
| `bool puedeAgregar(const GameObject & objeto,const std::string & tipo) const` | Возвращает, допускает ли объект новый экземпляр типа: всегда, если тип допускает множественность; только при отсутствии какого-либо `Collider`, если это коллайдер; и если у него ещё нет компонента этого типа — в остальных случаях (включая типы вне каталога). |
| `CatalogoComponentes()` | Регистрирует дескрипторы всех компонентов движка (transform, камера, 3D- и 2D-рендеринг, ландшафт, тени, коллайдеры, твёрдое тело, скрипты, аудио, эффекты, анимация и веб- и нативный интерфейс) с их создателем, панелью, значком, размерностями, подменю, предварительными требованиями и флагами. |

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline bool dimensionesIncluyen(DimensionesComponente d,DimensionProyecto p)` | Возвращает `true`, если размерности компонента включают размерность проекта: всегда для `Ambas` и только при точном совпадении для `DosD` или `TresD`. |

### [`Objetos/Componentes/Nucleo/Component.h`](../../FunshiEngineGL/src/Objetos/Componentes/Nucleo/Component.h)

#### `class Component`

Абстрактный базовый класс всех компонентов `GameObject`. Каждый производный класс реализует свою сериализацию в двоичный поток (файл или память) и может реагировать после загрузки (`onLoaded`) и в каждом кадре (`onUpdate`).

| Функция | Описание |
|---|---|
| `virtual void serializeComponent(std::ostream * fileNamePathContentObject) = 0` | Записывает состояние компонента в выходной поток; реализуется каждым производным классом. |
| `virtual void deserializeComponent(std::istream * fileNamePathContentObject) = 0` | Читает состояние компонента из входного потока; реализуется каждым производным классом. |
| `virtual ~Component()` | Пустой виртуальный деструктор. |
| `void saveComponent(std::ostream * fileNamePathContentObject)` | Точка входа движка для сохранения компонента: перенаправляет вызов в `serializeComponent`. |
| `void loadComponent(std::istream * fileNamePathContentObject)` | Точка входа движка для загрузки компонента: перенаправляет в `deserializeComponent`. |
| `virtual void onLoaded(GameObject &)` | Хук для применения состояния к владельцу: при загрузке сцены вызывается после загрузки и добавления всех компонентов объекта в порядке чтения; при создании экземпляра префаба — сразу после загрузки компонента и до его добавления; базовая реализация ничего не делает. |
| `virtual void onUpdate(GameObject &,float)` | Покадровый хук, вызывающий `GameObject::update` с владельцем и дельтой времени; базовая реализация ничего не делает. |

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `inline bool flujoSalidaValido(const std::ostream * flujo)` | Возвращает `true`, если выходной поток не равен null и не находится в состоянии `bad`, а если это `std::ofstream` — открыт; для других потоков — если он в исправном состоянии. |
| `inline bool flujoEntradaValido(const std::istream * flujo)` | Возвращает `true`, если входной поток не равен null и не находится в состоянии `bad`, а если это `std::ifstream` — открыт; для других потоков — если он в исправном состоянии. |

### [`Objetos/Componentes/Nucleo/ComponentFactory.h`](../../FunshiEngineGL/src/Objetos/Componentes/Nucleo/ComponentFactory.h)

#### `class ComponentFactory`

Фабрика компонентов по имени типа, используемая при десериализации объектов; делегирует создание `CatalogoComponentes`.

| Функция | Описание |
|---|---|
| `static std::unique_ptr<Component> create(const std::string & typeName,GameObject & owner)` | Ищет тип в каталоге и создаёт компонент для `owner` с помощью его создателя. Возвращает `nullptr`, если тип не зарегистрирован, у него нет создателя или его предварительное условие не выполнено. |

## Objetos/Componentes/Render

Компоненты данных внешнего вида, потребляемые слоем рендеринга: сплошной цвет, материал с освещением и текстурами, материалы по регионам меша, 3D-модель со слоем отрисовки, режимом импостера и деформируемым мешем, 2D-спрайт и skybox с туманом. Включает интерфейсы `IMaterial` и `IResolutorMateriales`, с помощью которых рендерер получает материал каждого региона без зависимости от конкретных компонентов.

### [`Objetos/Componentes/Render/Color.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/Color.h)

#### `class Color`

Компонент, хранящий простой цвет RGB объекта, предоставляемый как массив RGBA с альфой 1. Сериализуется с сигнатурой `CLR1` и при загрузке копирует цвет в buffer `auxColor` объекта-владельца, используемый инспектором.

| Функция | Описание |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Записывает сигнатуру `CLR1`, версию 1, размер блока и три компонента RGB как `float`. |
| `void deserializeComponent(std::istream * file) override` | Читает формат с сигнатурой `CLR1`, проверяя версию и размер (устанавливает ошибку в потоке, если они недопустимы) и пропуская дополнительные байты блока. Без сигнатуры перематывает поток и читает цвет кодеком библиотеки сцен через `AdaptadorFlujo`. Сообщает в `std::cerr`, если поток недопустим. |
| `Color()` | Создаёт компонент с чёрным цветом и альфой 1. |
| `void setColor(const color cor)` | Назначает первые три компонента `cor` как цвет RGB и устанавливает альфу в 1. |
| `void setColor(float r,float g,float b)` | Назначает цвет RGB и устанавливает альфу в 1. |
| `void onLoaded(GameObject & owner) override` | Копирует цвет RGBA в массив `auxColor` объекта-владельца после загрузки. |
| `const float * getColor() const` | Возвращает указатель на внутренний массив RGBA из четырёх `float`. |

### [`Objetos/Componentes/Render/IMaterial.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/IMaterial.h)

#### `class IMaterial`

Интерфейс только для чтения материала для слоя рендеринга: фоновый, диффузный, зеркальный и излучаемый цвета, блеск, пути к диффузной, зеркальной, нормальной и излучаемой текстурам, масштаб и смещение UV, двусторонность, режим прозрачности с порогом отсечения и необязательные пользовательские shader. Реализуется `Material`; необязательные свойства имеют реализацию по умолчанию.

| Функция | Описание |
|---|---|
| `virtual ~IMaterial() = default` | Виртуальный деструктор по умолчанию. |
| `virtual const float * getAmbient() const = 0` | Возвращает фоновый цвет RGBA материала. |
| `virtual const float * getDiffuse() const = 0` | Возвращает диффузный цвет RGBA материала; альфа-канал — непрозрачность. |
| `virtual const float * getSpecular() const = 0` | Возвращает зеркальный цвет RGBA материала. |
| `virtual const float * getEmission() const = 0` | Возвращает эмиссионный цвет RGBA материала. |
| `virtual float getShininess() const = 0` | Возвращает показатель степени зеркального блеска. |
| `virtual const std::string & getDiffuseMapPath() const = 0` | Возвращает путь к диффузной текстуре; пустой, если её нет. |
| `virtual const std::string & getSpecularMapPath() const = 0` | Возвращает путь к зеркальной текстуре; пустой, если её нет. |
| `virtual const std::string & getNormalMapPath() const = 0` | Возвращает путь к карте нормалей; пустой, если её нет. |
| `virtual const std::string & getEmissionMapPath() const = 0` | Возвращает путь к эмиссионной текстуре; пустой, если её нет. |
| `virtual bool hasDiffuseMap() const = 0` | Возвращает `true`, если у материала есть диффузная текстура. |
| `virtual bool hasSpecularMap() const = 0` | Возвращает `true`, если у материала есть зеркальная текстура. |
| `virtual bool hasNormalMap() const = 0` | Возвращает `true`, если у материала есть карта нормалей. |
| `virtual bool hasEmissionMap() const = 0` | Возвращает `true`, если у материала есть текстура излучения. |
| `virtual const float * getUvScale() const` | Возвращает масштаб UV-координат; по умолчанию (1, 1). |
| `virtual const float * getUvOffset() const` | Возвращает смещение UV-координат; по умолчанию (0, 0). |
| `virtual bool esDobleCara() const` | Возвращает `true`, если задние грани должны рисоваться, даже если проект отбрасывает задние грани; по умолчанию `false`. |
| `virtual ModoTransparencia modoTransparencia() const` | Возвращает режим прозрачности материала; по умолчанию `Opaco`. |
| `virtual float umbralRecorteAlfa() const` | Возвращает порог альфы, используемый в режиме отсечения; по умолчанию 0.5. |
| `virtual const std::string & getShaderFragmentPath() const` | Возвращает путь к пользовательскому фрагментному shader; по умолчанию пустой, что означает стандартный shader мешей. |
| `virtual const std::string & getShaderVertexPath() const` | Возвращает путь к пользовательскому вершинному shader; по умолчанию пустой. |
| `virtual bool hasCustomShader() const` | Возвращает `true`, если материал задаёт какой-либо путь к пользовательскому shader, фрагментному или вершинному. |
| `virtual std::uint64_t revision() const` | Возвращает ревизию содержимого материала: она меняется при каждом изменении значения и не повторяется ни между материалами, ни между изменениями, поэтому идентифицирует содержимое. 0 означает, что у материала нет ревизии и рендерер ничего не кэширует на его основе. По умолчанию 0. |

#### `enum IMaterial::ModoTransparencia`

Режим прозрачности поверхности: `Opaco` игнорирует альфу, `RecorteAlfa` отбрасывает фрагменты с альфой ниже порога в непрозрачном проходе, а `Transparente` выполняет альфа-смешивание с сортировкой от дальних к ближним и без записи глубины.

### [`Objetos/Componentes/Render/IResolutorMateriales.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/IResolutorMateriales.h)

#### `class IResolutorMateriales`

Интерфейс, определяющий, какой `IMaterial` соответствует каждой области меша объекта. Рендерер запрашивает его по областям, не зная, есть ли у объекта единственный материал, материалы по областям или ни одного; `ResolvedorMateriales` является реализацией.

| Функция | Описание |
|---|---|
| `virtual ~IResolutorMateriales() = default` | Виртуальный деструктор по умолчанию. |
| `virtual const IMaterial * materialDeRegion(const GameObject * objeto,const std::string & nombreRegion) const = 0` | Возвращает материал области `nombreRegion` объекта или `nullptr`, если такового нет; в этом случае рендерер использует цвет объекта или значения по умолчанию. |

### [`Objetos/Componentes/Render/Material.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/Material.h)

#### `class Material`

Компонент материала объекта, реализующий `IMaterial`: цвета модели освещения, блеск, пути к четырём текстурам, масштаб и смещение UV, двусторонность, режим прозрачности с порогом и пути к пользовательским shader. Содержит только данные; сериализуется с сигнатурами `FMtC`, `FMtD` или `FMtE` в зависимости от используемых полей и также читает форматы `FMtA`, `FMtB` и формат без сигнатуры. Каждый сеттер, чтение с диска и конструктор присваивают ему новую ревизию из глобального счётчика.

| Функция | Описание |
|---|---|
| `void leerPathTextura(std::istream * file,std::string & out)` | Считывает путь, предваряемый его 32-битной длиной, и преобразует его в абсолютный. Если длина превышает 4096 байт, пропускает эти байты и оставляет путь пустым. |
| `void tocar()` | Присваивает ревизии новое значение из глобального атомарного счётчика; вызывается конструктором, каждым сеттером и `deserializeComponent`. |
| `void serializeComponent(std::ostream * file) override` | Записывает сигнатуру (`FMtE`, если используется прозрачность, порог, отличный от 0.5, или собственные shader-ы; `FMtD`, если материал двусторонний; иначе `FMtC`), цвета, блеск, четыре относительных пути к текстурам, масштаб и смещение UV и, в зависимости от сигнатуры, байт флагов и данные прозрачности и shader-ов. |
| `void deserializeComponent(std::istream * file) override` | Определяет сигнатуру и читает цвета и блеск; в зависимости от формата читает четыре текстуры, масштаб и смещение UV (нулевой масштаб становится 1), двусторонность, прозрачность и шейдеры или только диффузную текстуру с `FMtA`. Без сигнатуры перематывает поток и читает только цвета и блеск. Отсутствующие поля остаются по умолчанию. |
| `Material()` | Создаёт материал с фоновой составляющей 0.25, непрозрачным белым диффузным цветом, зеркальной составляющей 0.5, без излучения, с блеском 32, масштабом UV 1 и смещением 0. |
| `void setAmbient(float r,float g,float b)` | Назначает окружающий цвет RGB с альфой 1. |
| `void setDiffuse(float r,float g,float b)` | Назначает диффузный цвет RGB, не изменяя непрозрачность. |
| `void setDiffuseRgba(float r,float g,float b,float a)` | Назначает диффузный цвет RGB и непрозрачность через `setOpacidad`. |
| `void setOpacidad(float a)` | Назначает альфу диффузного цвета, ограниченную диапазоном [0, 1]; неконечное значение преобразуется в 1. |
| `float getOpacidad() const` | Возвращает непрозрачность — альфа-канал диффузного цвета. |
| `void setSpecular(float r,float g,float b)` | Назначает зеркальный цвет RGB с альфой 1. |
| `void setEmission(float r,float g,float b)` | Назначает цвет излучения RGB с альфой 1. |
| `void setShininess(float value)` | Назначает показатель степени зеркального блеска. |
| `void setUvScale(float u,float v)` | Назначает масштаб UV; компонент, равный 0, заменяется на 1. |
| `void setUvOffset(float u,float v)` | Назначает смещение UV. |
| `const float * getAmbient() const override` | Возвращает фоновый цвет RGBA. |
| `const float * getDiffuse() const override` | Возвращает диффузный цвет RGBA. |
| `const float * getSpecular() const override` | Возвращает зеркальный цвет RGBA. |
| `const float * getEmission() const override` | Возвращает эмиссионный цвет RGBA. |
| `float getShininess() const override` | Возвращает показатель степени блеска. |
| `const float * getUvScale() const override` | Возвращает UV-масштаб материала. |
| `const float * getUvOffset() const override` | Возвращает UV-смещение материала. |
| `void setDiffuseMapPath(const std::string & path)` | Назначает путь к диффузной текстуре; пустой путь удаляет её. |
| `void setSpecularMapPath(const std::string & path)` | Назначает путь к зеркальной текстуре; пустой путь удаляет её. |
| `void setNormalMapPath(const std::string & path)` | Назначает путь к карте нормалей; пустой путь удаляет её. |
| `void setEmissionMapPath(const std::string & path)` | Назначает путь к текстуре излучения; пустой путь удаляет её. |
| `const std::string & getDiffuseMapPath() const override` | Возвращает путь к диффузной текстуре. |
| `const std::string & getSpecularMapPath() const override` | Возвращает путь к зеркальной текстуре. |
| `const std::string & getNormalMapPath() const override` | Возвращает путь к карте нормалей. |
| `const std::string & getEmissionMapPath() const override` | Возвращает путь к эмиссионной текстуре. |
| `bool hasDiffuseMap() const override` | Возвращает `true`, если есть путь к диффузной текстуре. |
| `bool hasSpecularMap() const override` | Возвращает `true`, если есть путь к зеркальной текстуре. |
| `bool hasNormalMap() const override` | Возвращает `true`, если есть путь к карте нормалей. |
| `bool hasEmissionMap() const override` | Возвращает `true`, если есть путь к текстуре излучения. |
| `bool esDobleCara() const override` | Возвращает `true`, если материал двусторонний. |
| `void setDobleCara(bool valor)` | Указывает, рисует ли материал свои задние грани. |
| `ModoTransparencia modoTransparencia() const override` | Возвращает режим прозрачности материала. |
| `void setModoTransparencia(ModoTransparencia modo)` | Назначает режим прозрачности. |
| `void setModoTransparencia(std::uint8_t modo)` | Назначает режим прозрачности по его числовому значению; значения больше 2 преобразуются в `Opaco`. |
| `float umbralRecorteAlfa() const override` | Возвращает порог альфа-отсечения. |
| `void setUmbralRecorteAlfa(float umbral)` | Назначает порог альфа-отсечения, ограниченный диапазоном [0.01, 0.99]; неконечное значение преобразуется в 0.5. |
| `void setShaderFragmentPath(const std::string & path)` | Назначает путь к пользовательскому фрагментному shader. |
| `void setShaderVertexPath(const std::string & path)` | Назначает путь к пользовательскому вершинному shader. |
| `const std::string & getShaderFragmentPath() const override` | Возвращает путь к пользовательскому фрагментному shader. |
| `const std::string & getShaderVertexPath() const override` | Возвращает путь к пользовательскому вершинному shader. |
| `std::uint64_t revision() const override` | Возвращает текущую ревизию содержимого материала (никогда не 0). |

### [`Objetos/Componentes/Render/Material.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Render/Material.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void escribirPath(std::ostream * file,const std::string & path)` | Записывает `path` в двоичный поток как длину `uint32_t`, за которой следуют его байты. |

### [`Objetos/Componentes/Render/Materiales.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/Materiales.h)

#### `class Materiales`

Компонент материалов по областям: связывает с каждой областью меша, идентифицируемой по имени, объявленному в файле модели, собственный `Material`. Также хранит область, выбранную в редакторе, и сериализуется с сигнатурой `FMtR`.

| Функция | Описание |
|---|---|
| `void leerRegion(std::istream * file,Region & region)` | Считывает имя области (если оно превышает 256 байт, пропускает эти байты и оставляет её без имени) и загружает её материал через `loadComponent`. |
| `void escribirRegion(std::ostream * file,const Region & region)` | Записывает длину и имя региона, а затем его материал; если у региона нет материала, записывает материал по умолчанию для сохранения формата. |
| `void serializeComponent(std::ostream * file) override` | Записывает сигнатуру `FMtR`, количество регионов и каждый регион с его материалом. |
| `void deserializeComponent(std::istream * file) override` | Очищает регионы и, если сигнатура — `FMtR`, читает до 1024 регионов, отбрасывая оставшиеся без имени. При неизвестной сигнатуре перематывает поток и оставляет компонент пустым; сообщает о проблемах в `std::cerr`. |
| `Materiales()` | Создаёт компонент без областей и без выбранной области. |
| `const std::vector<Region> & regiones() const` | Возвращает регионы в порядке их добавления. |
| `std::size_t cantidadRegiones() const` | Возвращает количество областей. |
| `bool agregarRegion(const std::string & nombre)` | Добавляет область с материалом по умолчанию. Возвращает `false`, если имя пусто или уже существует. |
| `bool quitarRegion(const std::string & nombre)` | Удаляет область с этим именем и корректирует выделение, если оно выходит за диапазон. Возвращает `false`, если области нет. |
| `const Region * region(const std::string & nombre) const` | Возвращает область с этим именем или `nullptr`, если её нет. |
| `Region * region(const std::string & nombre)` | Возвращает изменяемую область с этим именем или `nullptr`, если её нет. |
| `const Material * materialDe(const std::string & nombre) const` | Возвращает материал области с этим именем или `nullptr`, если его нет. |
| `Material * materialDe(const std::string & nombre)` | Возвращает изменяемый материал области с этим именем или `nullptr`, если его нет. |
| `int sincronizarCon(const std::vector<std::string> & nombres)` | Добавляет с материалом по умолчанию недостающие регионы из `nombres`, не удаляя существующие, и возвращает, сколько добавлено. |
| `void setRegionSeleccionada(int indice)` | Назначает индекс региона, редактируемого в панели. |
| `int regionSeleccionada() const` | Возвращает индекс выбранного региона или -1, если выбранного нет. |

#### `struct Materiales::Region`

Область меша с её именем и `Material`, которым она владеет.

### [`Objetos/Componentes/Render/Model.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/Model.h)

#### `class Model`

Компонент 3D-модели: хранит путь к ассету и загруженный меш, совместно используемый через `AssetManager`, если он внедрён, или загружаемый через Assimp в противном случае. Определяет слой отрисовки, приоритет глубины от -8 до 8 и режим импостера и позволяет создать динамическую копию меша для его деформации во время выполнения. Сериализуется с сигнатурой `MDL1`.

| Функция | Описание |
|---|---|
| `void cargarMalla()` | Отбрасывает текущую и динамическую сетки и загружает сетку по пути: из `AssetManager`, если он внедрён, иначе с помощью `AssimpMeshLoader`. Если загрузка выбрасывает исключение, регистрирует его в диагностике и в `std::cerr` и оставляет модель без сетки. |
| `void setPath(std::string path)` | Копирует путь к ассету, усечённый до 4095 символов, и немедленно загружает меш. |
| `std::string getPath()` | Возвращает путь к ассету модели. |
| `std::uint8_t capaDibujo() const` | Возвращает слой отрисовки как целое число: 0 — мир, 1 — передний план, 2 — 3D-оверлей. |
| `void setCapaDibujo(std::uint8_t capa)` | Назначает слой отрисовки; значения больше 2 преобразуются в 2. |
| `std::int8_t prioridadRender() const` | Возвращает приоритет рендеринга от -8 до 8; при наложении более высокий отрисовывается впереди. |
| `void setPrioridadRender(int prioridad)` | Назначает приоритет рендеринга, ограниченный диапазоном [-8, 8]. |
| `bool esPrimerPlano() const` | Возвращает `true`, если модель находится в слое переднего плана. |
| `void setPrimerPlano(bool primerPlano)` | Помещает модель в слой переднего плана или в слой мира. |
| `ModoImpostor modoImpostor() const` | Возвращает режим импостора модели. |
| `void setModoImpostor(ModoImpostor modo)` | Назначает режим импостера. |
| `void setModoImpostor(std::uint8_t modo)` | Назначает режим импостера по его числовому значению; значения больше 2 преобразуются в `Automatico`. |
| `void setAssetManager(AssetManager * assets)` | Внедряет менеджер ассетов, с которым последующие загрузки разделяют кешированные меши. |
| `void setRegistroDiagnosticos(RegistroDiagnosticos * registro)` | Внедряет журнал, в который сообщается об ошибках загрузки мешей. |
| `const Mesh * getMesh() const` | Возвращает активную сетку: динамическую, если она есть, иначе общую или `nullptr`, если сетка не загружена. |
| `bool esMallaDinamica() const` | Возвращает `true`, если модель использует динамическую копию сетки. |
| `bool habilitarMallaDinamica()` | Создаёт изменяемую копию общего меша с новым идентификатором экземпляра и ревизией геометрии 1. Возвращает `true`, если копия уже существовала или была создана, и `false`, если меш не загружен. |
| `void asignarMallaDinamica(std::shared_ptr<Mesh> malla)` | Использует `malla` как динамический меш, устанавливая его ревизию геометрии не меньше 1; при `nullptr` отбрасывает динамический меш. |
| `std::size_t cantidadVertices() const` | Возвращает количество вершин активного меша или 0, если меша нет. |
| `std::size_t leerVertices(float * salidaXyz,std::size_t maxVertices,std::size_t * cantidadTotal=nullptr) const` | Копирует в `salidaXyz` координаты XYZ не более `maxVertices` вершин активного меша и возвращает количество скопированных; если передан `cantidadTotal`, записывает туда общее число вершин. |
| `bool actualizarVerticesDinamicos(const float * xyz,std::size_t cantidadVertices,bool recalcularNormales=true)` | Заменяет позиции динамического меша, создавая его при необходимости, заданными значениями XYZ; при необходимости пересчитывает нормали и касательные и увеличивает ревизию геометрии. Возвращает `false`, если количество не совпадает, есть неконечные значения или нет меша. |
| `const std::vector<vec3> & getVertices() const` | Возвращает вершины активного меша в локальном пространстве или ссылку на статический пустой вектор, если меша нет. |
| `bool getBoundingBox(vec3 & outMin,vec3 & outMax) const` | Вычисляет локальный ограничивающий бокс активной сетки в `outMin` и `outMax`. Возвращает `false`, если сетки нет или его не удалось вычислить. |
| `void serializeComponent(std::ostream * fileNamePathContentObject) override` | Записывает сигнатуру `MDL1`, минимально необходимую версию (от 1 до 4), размер блока и путь относительно проекта, за которыми следуют байты слоя, приоритета и импостера, только если они отличаются от значений по умолчанию. |
| `void deserializeComponent(std::istream * fileNamePathContentObject) override` | С сигнатурой `MDL1` проверяет версию и размер (устанавливает ошибку в потоке, если они недопустимы или путь превышает 4096 байт), читает путь как абсолютный и необязательные поля в зависимости от версии и переходит в конец блока. Без сигнатуры перематывает поток и читает путь, которому предшествует `size_t`. |
| `void onLoaded(GameObject & owner) override` | Загружает меш по пути после десериализации компонента. |

#### `enum Model::CapaDibujo`

3D-слой отрисовки модели: `Mundo` (основные глубина и проекция), `PrimerPlano` (очищает глубину и использует проекцию переднего плана) и `Overlay3D` (очищает глубину после переднего плана).

#### `enum Model::ModoImpostor`

Использование импостера (билборда с запечённой картой нормалей) вместо меша: `Automatico` — согласно настройкам производительности проекта, `Siempre` — на любом расстоянии или `Nunca`.

### [`Objetos/Componentes/Render/ResolvedorMateriales.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/ResolvedorMateriales.h)

#### `class ResolvedorMateriales`

Реализация `IResolutorMateriales`: для каждой области сначала возвращает материал этой области в компоненте `Materiales`, затем единственный `Material` объекта и, если нет ни того ни другого, `nullptr`.

| Функция | Описание |
|---|---|
| `const IMaterial * materialDeRegion(const GameObject * objeto,const std::string & nombreRegion) const override` | Возвращает материал области в компоненте `Materiales` объекта, или единственный `Material` объекта, если у области его нет, или `nullptr`, если объект нулевой или у него нет материала. |

### [`Objetos/Componentes/Render/Skybox.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/Skybox.h)

#### `class Skybox`

Компонент неба: пути к шести граням cubemap (+X, -X, +Y, -Y, +Z, -Z), который, если видим, заменяет градиент неба, и необязательный атмосферный туман с цветом и расстояниями начала и конца, применяемый к 3D-мешам. Используется первый видимый skybox сцены.

| Функция | Описание |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Записывает шесть путей к граням относительно проекта и видимость, за которыми следует блок с сигнатурой `FSk2` с туманом: включение, цвет, начало и конец. |
| `void deserializeComponent(std::istream * file) override` | Принимает сигнатуру `FSk2` в начале или в конце: читает шесть путей как абсолютные и видимость, восстанавливает туман по умолчанию и читает его данные, если находит сигнатуру. |
| `Skybox() = default` | Конструктор по умолчанию: без назначенных граней, видимый и с выключенным туманом (песочный цвет, начало 22 и конец 95). |
| `const std::string & getCaraMasX() const` | Возвращает путь к грани +X (правой) кубической карты. |
| `void setCaraMasX(const std::string & s)` | Назначает путь к грани +X (правой). |
| `const std::string & getCaraMenosX() const` | Возвращает путь к грани -X (левой) кубической карты. |
| `void setCaraMenosX(const std::string & s)` | Назначает путь к грани -X (левой). |
| `const std::string & getCaraMasY() const` | Возвращает путь к грани +Y (верхней) кубической карты. |
| `void setCaraMasY(const std::string & s)` | Назначает путь к грани +Y (верхней). |
| `const std::string & getCaraMenosY() const` | Возвращает путь к грани -Y (нижней) кубической карты. |
| `void setCaraMenosY(const std::string & s)` | Назначает путь к грани -Y (нижней). |
| `const std::string & getCaraMasZ() const` | Возвращает путь к грани +Z (передней) кубической карты. |
| `void setCaraMasZ(const std::string & s)` | Назначает путь к грани +Z (передней). |
| `const std::string & getCaraMenosZ() const` | Возвращает путь к грани -Z (задней) кубической карты. |
| `void setCaraMenosZ(const std::string & s)` | Назначает путь к грани -Z (задней). |
| `bool getVisible() const` | Возвращает `true`, если cubemap нужно отрисовывать. |
| `void setVisible(bool v)` | Показывает или скрывает cubemap. |
| `bool getFogEnabled() const` | Возвращает `true`, если туман включён. |
| `void setFogEnabled(bool v)` | Включает или отключает туман. |
| `const float * getFogColor() const` | Возвращает цвет RGB тумана. |
| `void setFogColor(float r,float g,float b)` | Назначает цвет RGB тумана. |
| `float getFogStart() const` | Возвращает расстояние, на котором начинается туман. |
| `void setFogStart(float v)` | Назначает расстояние, на котором начинается туман. |
| `float getFogEnd() const` | Возвращает расстояние, на котором туман становится полным. |
| `void setFogEnd(float v)` | Назначает расстояние, на котором туман становится полным. |

### [`Objetos/Componentes/Render/SpriteRenderer.h`](../../FunshiEngineGL/src/Objetos/Componentes/Render/SpriteRenderer.h)

#### `class SpriteRenderer`

Компонент 2D-спрайта: редактируемое состояние текстурированного квада с центром в объекте (путь к текстуре, оттенок RGBA, размер в мировых единицах, UV-область, горизонтальное отражение и фильтрация по ближайшему соседу). Отрисовывается проходом спрайтов рендерера сцены с преобразованием объекта; сериализуется с сигнатурой `FSp2`.

| Функция | Описание |
|---|---|
| `SpriteRenderer()` | Конструктор по умолчанию: без текстуры, непрозрачный белый оттенок, размер 1x1, полная UV-область, без отражения и с линейной фильтрацией. |
| `void setRutaTextura(const std::string & ruta)` | Назначает путь к текстуре спрайта. |
| `const std::string & getRutaTextura() const` | Возвращает путь к текстуре спрайта. |
| `const float * getTint() const` | Возвращает оттенок RGBA; его альфа умножается на альфу текстуры. |
| `void setTint(float r,float g,float b,float a)` | Назначает оттенок RGBA спрайта. |
| `const float * getTamano() const` | Возвращает ширину и высоту спрайта в мировых единицах. |
| `void setTamano(float ancho,float alto)` | Назначает ширину и высоту спрайта в мировых единицах. |
| `const float * getUvRect() const` | Возвращает область текстуры (u0, v0, u1, v1), отображаемую спрайтом. |
| `void setUvRect(float u0,float v0,float u1,float v1)` | Назначает область текстуры, отображаемую спрайтом, например кадр из листа. |
| `bool getFlipX() const` | Возвращает `true`, если спрайт отражается по горизонтали. |
| `void setFlipX(bool flip)` | Включает или отключает горизонтальное отражение спрайта. |
| `bool getFiltroCercano() const` | Возвращает `true`, если текстура сэмплируется с фильтрацией по ближайшему (`GL_NEAREST`). |
| `void setFiltroCercano(bool cercano)` | Выбирает фильтрацию текстуры по ближайшему соседу или линейную. |
| `void serializeComponent(std::ostream * file) override` | Записывает сигнатуру `FSp2`, оттенок, размер, UV-область, путь к текстуре относительно проекта и байт флагов с фильтрацией по ближайшему соседу. |
| `void deserializeComponent(std::istream * file) override` | Читает оттенок, размер и UV-регион; с сигнатурой `FSp1` или `FSp2` дополнительно читает путь (преобразованный в абсолютный и отбрасываемый, если он превышает 4096 байт), а с `FSp2` — фильтрацию по ближайшему. Без сигнатуры перематывает поток и не читает путь. |

### [`Objetos/Componentes/Render/SpriteRenderer.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Render/SpriteRenderer.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void escribirPath(std::ostream * file,const std::string & path)` | Записывает `path` в двоичный поток как длину `uint32_t`, за которой следуют его байты. |
| `void leerPath(std::istream * file,std::string & path)` | Читает из двоичного потока путь, записанный как длина `uint32_t` плюс байты, и преобразует его в абсолютный с помощью `EditorConfig::absolutizarRuta`. Если длина превышает `kMaxSpritePathLength`, пропускает блок и оставляет `path` пустым. |

## Objetos/Componentes/RigidBody

Компонент `RigidBody`, связывающий `GameObject` с физической симуляцией Bullet: владеет `btRigidBody`, построенным на форме `Collider` (и дочерних коллайдеров без собственного тела, в виде составной формы), синхронизирует позу между физикой и `Transform` и предоставляет массу, гравитацию, трение, блокировки по осям, сенсор, слои, CCD и импульсы. Включает двоичную сериализацию своего состояния.

### [`Objetos/Componentes/RigidBody/RigidBody.h`](../../FunshiEngineGL/src/Objetos/Componentes/RigidBody/RigidBody.h)

#### `class RigidBody`

Компонент физического тела, владеющий своими `btRigidBody`, `btDefaultMotionState` и, если есть дочерние коллайдеры без тела, `btCompoundShape`; базовую форму предоставляет связанный `Collider`. Синхронизирует позу в обоих направлениях с `Transform`, применяет массу, гравитацию на уровне тела, трение, блокировку по осям, сенсор, слой коллизий, CCD и засыпание и предоставляет импульсы и скорости для скриптов.

| Функция | Описание |
|---|---|
| `void serializeComponent(std::ostream * fileNamePathContentObject) override` | Записывает маркер компонента, ревизию формата (4, если слой, CCD или покой отличаются от значений по умолчанию, иначе 3), состояние активности, массу, позицию, вращение, гравитацию, трение, блокировки по осям, сенсор, а в ревизии 4 — слой, CCD и покой. |
| `void deserializeComponent(std::istream * fileNamePathContentObject) override` | Читает состояние с помощью `leerEstado`, после чего пересоздаёт физическое тело с помощью `createRigidBody`. |
| `void leerEstado(std::istream * fileNamePathContentObject)` | Считывает сохранённое состояние: при наличии маркера компонента разбирает поля согласно ревизии формата (от 1 до 4), применяя значения по умолчанию к отсутствующим и ограничивая слой и CCD; без маркера перематывает и считывает только массу, позицию и поворот. Устанавливает `failbit`, если ревизия неизвестна. |
| `void aplicarPropiedades()` | Применяет к `btRigidBody` трение, линейный и угловой коэффициенты в соответствии с блокировками, индикатор отсутствия контактного отклика, если это сенсор, параметры CCD, режим засыпания (в зависимости от тела и настроек проекта) и масштабированную или нулевую гравитацию. |
| `RigidBody(Collider * collider,float mass)` | Сохраняет коллайдер и массу, инициализирует позу в начале координат с единичным поворотом и создаёт физическое тело через `createRigidBody`. |
| `~RigidBody()` | Деструктор по умолчанию: освобождает собственные `btRigidBody`, motion state и составную форму. |
| `void createRigidBody()` | Отбрасывает предыдущее тело и, если есть коллайдер с формой, создаёт `btRigidBody` в глобальной позе коллайдера с его масштабом, группируя в `btCompoundShape` дочерние коллайдеры без собственного тела. Вычисляет инерцию с эффективной массой, регистрируется как пользовательский указатель, отключает симуляцию, если компонент неактивен, и применяет свои свойства. |
| `void detachCollider()` | Отвязывает коллайдер и уничтожает физическое тело, оставляя компонент инертным. Должна вызываться, когда тело уже удалено из физического мира. |
| `void setCollider(Collider * nuevoCollider)` | Заменяет связанный коллайдер, инвалидирует последнюю синхронизацию и пересоздаёт физическое тело. Должен вызываться, когда тело находится вне физического мира. |
| `void syncPhysicsToGameObject()` | Копирует симулированную позу в объект: без родителя записывает позицию в коллайдер; с родителем восстанавливает глобальную позу владельца по телу и локальному смещению коллайдера и записывает только позицию и вращение. Пропускает вычисление, если ничего не изменилось, и сохраняет `Transform`, если результат не конечен. |
| `void syncGameObjectToPhysics(bool restablecerVelocidades=true)` | Переносит в физическое тело текущие глобальные позу и масштаб коллайдера, только если они изменились или запрошено `restablecerVelocidades` (которое также обнуляет скорости). Обновляет составные формы, активирует или приостанавливает тело в зависимости от его состояния и помечает AABB как устаревший. |
| `bool estaActivo() const` | Возвращает собственный индикатор активности компонента. |
| `void setActivo(bool activo)` | Изменяет индикатор активности; если симуляция остаётся активной, повторно активирует тело и синхронизирует его с объектом, а иначе приостанавливает её и обнуляет скорости. |
| `void setDuenoActivo(bool activo)` | Регистрирует, активен ли в иерархии `GameObject`-владелец; в зависимости от итогового состояния повторно активирует и синхронизирует тело или приостанавливает симуляцию и обнуляет скорости. |
| `bool estaSimulacionActiva() const` | Возвращает `true`, если компонент и его владелец активны. |
| `bool fijarVelocidadHorizontal(float x,float z)` | Назначает компоненты X и Z линейной скорости, сохраняя Y, и активирует тело. Возвращает `false`, только если тела нет; если симуляция неактивна или значения не конечны, ничего не меняет и возвращает `true`. |
| `bool saltar(float velocidad)` | Если тело стоит на земле, задаёт вертикальную скорость, активирует его и отмечает, что оно оторвалось от земли. Возвращает `false`, если тела нет, симуляция неактивна, тело не на земле или значение не конечно. |
| `bool aplicarImpulso(float x,float y,float z)` | Прикладывает импульс в центре масс и активирует тело. Возвращает `false`, если тела нет, симуляция неактивна, эффективная масса не положительна или какое-либо значение не конечно. |
| `bool aplicarImpulsoEnPunto(float ix,float iy,float iz,float px,float py,float pz)` | Прикладывает импульс (`ix`, `iy`, `iz`) в мировой точке (`px`, `py`, `pz`), создавая также вращение, и активирует тело. Возвращает `false` при тех же условиях, что и `aplicarImpulso`. |
| `bool aplicarTorque(float x,float y,float z)` | Прикладывает импульс крутящего момента и активирует тело. Возвращает `false`, если тела нет, симуляция неактивна, эффективная масса не положительна или какое-либо значение не конечно. |
| `bool fijarVelocidadLineal(float x,float y,float z)` | Назначает линейную скорость и активирует тело. Возвращает `false`, если нет активного динамического тела или какое-либо значение не конечно. |
| `bool obtenerVelocidadLineal(float * outX,float * outY,float * outZ) const` | Записывает линейную скорость в ненулевые указатели. Возвращает `false`, если тела нет. |
| `bool fijarVelocidadAngular(float x,float y,float z)` | Назначает угловую скорость и активирует тело. Возвращает `false`, если нет активного динамического тела или какое-либо значение не конечно. |
| `bool obtenerVelocidadAngular(float * outX,float * outY,float * outZ) const` | Записывает угловую скорость в ненулевые указатели. Возвращает `false`, если тела нет. |
| `void actualizarEstadoSuelo(bool apoyado)` | Регистрирует, стоит ли тело на земле — условие, используемое `saltar`. |
| `float masa() const` | Возвращает настроенную массу (0 означает статическое тело). |
| `float masaEfectiva() const` | Возвращает массу, с которой выполняется симуляция: 0, если коллайдер допускает только статичность (например, ландшафт), и настроенную массу в противном случае. |
| `bool fijarMasa(float masa)` | Назначает массу (отрицательная принимается равной 0), пересчитывает инерцию и индикатор статичности тела и активирует его. Возвращает `false`, если значение не конечно. |
| `bool usaGravedad() const` | Возвращает `true`, если тело ускоряется гравитацией мира. |
| `void fijarUsoGravedad(bool usar)` | Включает или выключает гравитацию для этого тела и применяет свойства. |
| `float escalaGravedad() const` | Возвращает коэффициент, на который умножается мировая гравитация для этого тела. |
| `bool fijarEscalaGravedad(float escala)` | Назначает коэффициент гравитации и применяет свойства. Возвращает `false`, если значение не конечно. |
| `float friccion() const` | Возвращает трение контакта (0 — скольжение). |
| `bool fijarFriccion(float friccion)` | Назначает трение контакта (отрицательное принимается равным 0) и применяет свойства. Возвращает `false`, если значение не конечно. |
| `bool posicionCongelada(int eje) const` | Возвращает `true`, если перенос по указанной оси (0 = X, 1 = Y, 2 = Z) заблокирован; `false` для осей вне диапазона. |
| `void fijarFreezePosicion(bool x,bool y,bool z)` | Блокирует или освобождает перенос по каждой оси и применяет свойства. |
| `bool rotacionCongelada(int eje) const` | Возвращает `true`, если вращение вокруг указанной оси заблокировано; `false` для осей вне диапазона. |
| `void fijarFreezeRotacion(bool x,bool y,bool z)` | Блокирует или освобождает вращение вокруг каждой оси и применяет свойства. |
| `void fijarRestricciones2D()` | Ограничивает тело плоскостью XY, блокируя перенос по Z и вращение по X и Y, не снимая остальных блокировок, и применяет свойства. |
| `bool esSensor() const` | Возвращает `true`, если тело является сенсором, обнаруживающим контакты без физической реакции. |
| `void fijarSensor(bool esSensor)` | Превращает тело в сенсор или в твёрдое тело и применяет свойства. |
| `int capaColision() const` | Возвращает слой коллизий тела (от 0 до 31). |
| `void fijarCapaColision(int nuevaCapa)` | Назначает слой коллизий, ограниченный 0..31, и, если он изменился, увеличивает глобальный счётчик ревизий слоёв, чтобы мир заново отфильтровал пары. |
| `int modoCcd() const` | Возвращает режим непрерывного обнаружения столкновений (0, 1 или 2). |
| `void fijarModoCcd(int modo)` | Назначает режим CCD, ограниченный 0..2, и применяет свойства. |
| `bool puedeDormirCuerpo() const` | Возвращает `true`, если тело может перейти в состояние покоя, когда остаётся неподвижным. |
| `void fijarPuedeDormir(bool puede)` | Разрешает или запрещает телу переходить в состояние покоя и применяет свойства. |
| `static std::uint64_t revisionCapas()` | Возвращает глобальный счётчик, который увеличивается каждый раз, когда какое-либо тело меняет слой коллизий. |
| `void aplicarGravedadMundo(float x,float y,float z)` | Сохраняет конечные компоненты гравитации мира, полученной от бэкенда, и применяет свойства тела. |
| `btRigidBody * getRigidBody()` | Возвращает собственный `btRigidBody` или `nullptr`, если тела нет. |
| `Collider * getCollider() const` | Возвращает связанный коллайдер или `nullptr`. |
| `bool esCompuesto() const` | Возвращает `true`, если тело использует составную форму с более чем одним коллайдером. |
| `Collider * colliderDeSubShape(int indice) const` | Возвращает коллайдер подформы с индексом `indice` составной формы или основной коллайдер, если индекс недопустим. |
| `void actualizarSubShapesCompuestas()` | Пересчитывает масштаб и относительное преобразование каждого дочернего коллайдера составной формы относительно тела и обновляет изменившиеся; если какой-либо изменился, пересчитывает локальный AABB и помечает его как устаревший. |
| `bool consumirAabbSucia()` | Возвращает, устарел ли AABB тела в broadphase, и сбрасывает отметку. |

#### `struct RigidBody::UltimaSincronizacion`

Данные последней записи `syncPhysicsToGameObject`: матрица тела, смещение коллайдера и поза, записанная во владельца, используемые для пропуска пересчёта, когда ничего не изменилось.

#### `enum RigidBody::ModoCcd`

Режим непрерывного обнаружения коллизий: `CcdApagado`, `CcdSiempre` или `CcdAutomatico` (только когда смещение за шаг превышает половину радиуса).

### [`Objetos/Componentes/RigidBody/RigidBody.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/RigidBody/RigidBody.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `btTransform transformGlobalABullet(Transform & gt)` | Преобразует перемещение и вращение «ось-угол» (в градусах) глобального `Transform` в `btTransform`; использует ось Y, если ось вращения почти нулевая. |
| `void recolectarCollidersHijosSinCuerpo(Entity * nodo,Collider * excluir,std::vector<Collider * > & salida)` | Рекурсивно обходит потомков `nodo` и добавляет в `salida` `Collider` с формой коллизии тех потомков, у которых нет собственного `RigidBody`, исключая `excluir`. |
| `std::uint64_t & contadorCapas()` | Возвращает ссылку на статический счётчик изменений слоя коллизий. |

### [`Objetos/Componentes/RigidBody/RigidBodyDetalle.h`](../../FunshiEngineGL/src/Objetos/Componentes/RigidBody/RigidBodyDetalle.h)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `static void bulletWorldToMatrices(const btTransform & t,glm::vec3 & pos,glm::quat & rot)` | Извлекает из `btTransform` позицию как `glm::vec3` и поворот как `glm::quat`. |

## Objetos/Componentes/Scripting

Компонент `Script`, связывающий с `GameObject` пользовательское поведение, написанное на C++, Java, Rust или Kotlin. Координирует с `ScriptRuntime` компиляцию, горячую загрузку и жизненный цикл поведения (запуск, активация, обновление, контакты, остановка) и сериализует путь к исходнику вместе со значениями и метаданными его полей `SerializeField`.

### [`Objetos/Componentes/Scripting/Script.h`](../../FunshiEngineGL/src/Objetos/Componentes/Scripting/Script.h)

#### `class Script`

Компонент пользовательского поведения. Указывает на исходный файл (`.cpp`, `.java`, `.rs` или `.kt`), который соответствующий бэкенд компилирует и загружает в горячем режиме, выполняет цикл `onStart`/`onEnable`/`onUpdate`/`onDisable`/`onStop` и уведомления о контактах, перезагружается при изменении исходника и хранит отражённые поля (`SerializeField`), редактируемые Инспектором.

| Функция | Описание |
|---|---|
| `~Script()` | Вызывает `liberarComportamiento`: выгружает загруженное поведение, не вызывая `onStop`. |
| `void extraerValores()` | Если поведение допустимо, заменяет сохранённые значения значениями живого экземпляра. |
| `bool cargarActual(std::string & error)` | Компилирует и загружает назначенный исходник через `ScriptRuntime::compilarYCargar`. Возвращает `false` и записывает причину в `error`, если исходник не назначен или загрузка не удалась. |
| `bool cambioFuenteConThrottle() const` | Возвращает `true`, если исходник изменился с момента последней загрузки, обращаясь к `ScriptRuntime` не чаще раза в 500 мс; всегда `false`, если поведение не загружено, предкомпилировано или горячая перезагрузка отключена. |
| `void serializeComponent(std::ostream * fileNamePathContentObject) override` | Записывает магическое число и версию, путь к исходнику относительно корня ассетов, имя класса, значения `SerializeField` (извлечённые из экземпляра, если идёт игра), имя компонента и метаданные полей. |
| `void deserializeComponent(std::istream * fileNamePathContentObject) override` | Читает компонент, проверяя длины: с магическим числом — абсолютизированный путь, класс, значения, имя и метаданные в зависимости от версии; без него — только путь и класс через `setDllPath`. При недопустимых данных устанавливает в потоке `failbit`, а по окончании выгружает поведение, чтобы оно было загружено заново. |
| `Script() = default` | Конструктор по умолчанию: без назначенного исходника и без загруженного поведения. |
| `Script(const Script &) = delete` | Копирующий конструктор удалён: `Script` не копируется. |
| `Script & operator =(const Script &) = delete` | Удалённый оператор копирующего присваивания: `Script` нельзя копировать. |
| `void setDllPath(std::string dllPath)` | Назначает путь к исходнику, выводит имя класса из имени файла (или сохраняет сообщение о формате, если расширение недопустимо), освобождает предыдущее поведение и сбрасывает состояние загрузки, запуска и ошибки. |
| `void setRegistroDiagnosticos(RegistroDiagnosticos * registro)` | Устанавливает журнал диагностики, в который сообщается о сбоях загрузки; `nullptr` использует глобальный. |
| `std::string getPath() const` | Возвращает копию пути к назначенному исходнику. |
| `const std::string & getNameClass() const` | Возвращает имя класса, выведенное из исходника. |
| `const std::string & getNombreComponente() const` | Возвращает пользовательское имя компонента (пустое, если его нет). |
| `void setNombreComponente(std::string nombre)` | Устанавливает пользовательское имя компонента. |
| `std::string nombreParaMostrar() const` | Возвращает пользовательское имя или, если его нет, имя класса, либо `"Script"`, если оба пусты. |
| `void iniciarSiNecesario(GameObject * owner)` | Если есть исходник, загрузка не отложена и ещё не выполнялся запуск, загружает поведение при его отсутствии, внедряет сохранённые значения, вызывает `onStart` и, если объект активен в иерархии, `onEnable`; сохраняет ошибку выполнения, если она была. |
| `void sincronizarEstadoActivo(GameObject * owner)` | Во время игры, если изменилось состояние активности объекта в иерархии, вызывает `onEnable` или `onDisable` соответственно. |
| `void actualizar(GameObject * owner,float deltaTime)` | Покадровый цикл: загружает поведение, если его нет (кроме отложенной загрузки), перезагружает его, если исходник изменился, запускает его в первый раз (внедрение значений, `onStart` и `onEnable`) и вызывает `onUpdate` с `deltaTime`. Ничего не делает без исходника или если поведение завершилось ошибкой. |
| `void detener(GameObject * owner)` | Если скрипт был запущен, вызывает `onDisable` (если он был активен) и `onStop`, помечает скрипт как остановленный и сохраняет последние значения экземпляра для Inspector. |
| `void notificarContacto(GameObject * owner,Collider * propio,Collider * otro,TipoContacto tipo)` | Если скрипт запущен и загружен, передаёт поведению контакт между собственным и другим коллайдером с его фазой. |
| `void recargar(GameObject * owner)` | Принудительно перекомпилирует: если шла игра, сохраняет значения и вызывает `onDisable` и `onStop`, выгружает поведение и загружает его снова без запуска. |
| `void cargarSiNecesario()` | Компилирует и загружает исходный код один раз, не вызывая `onStart`: при неудаче регистрирует `SCRIPT_LOAD_FAILED` в диагностике, подключает таблицу сервисов к экземпляру C++, сопоставляет сохранённые значения с полями скрипта по имени и внедряет их в экземпляр. |
| `void liberarComportamiento()` | Если поведение загружено, сохраняет метаданные его полей, выгружает его без вызова `onStop` (освобождая бэкенд и глобальные ссылки) и сбрасывает флаги загрузки, запуска, активности и откладывания. |
| `bool necesitaCompilar() const` | Возвращает `true`, если исходник назначен и ещё не загружен или исходник изменился. |
| `bool listoEnCache() const` | Возвращает `true`, если существует актуальный скомпилированный артефакт для текущих исходника и класса. |
| `bool aplicarCarga(GameObject * owner)` | Выполняет недостающую загрузку или, если исходник изменился, перезагрузку; используется очередью компиляции игровой сцены. Возвращает признак того, что поведение осталось действительным. |
| `void setAplazarCarga(bool aplazar)` | Указывает, отложена ли загрузка в очередь компиляции сцены; пока это так, `actualizar` и `iniciarSiNecesario` не компилируют. |
| `bool getAplazarCarga() const` | Возвращает, отложена ли загрузка до очереди компиляции. |
| `const std::string & rutaFuente() const` | Возвращает ссылку на путь к назначенному исходнику. |
| `const std::vector<ReflejoScripts::DefCampo> & obtenerCampos() const` | Возвращает определения отражённых полей, отображаемых Инспектором. |
| `std::vector<ReflejoScripts::ValorCampo> & obtenerValores()` | Возвращает изменяемую ссылку на значения отражённых полей. |
| `const std::vector<ReflejoScripts::ValorCampo> & obtenerValores() const` | Возвращает константную ссылку на значения отражённых полей. |
| `void escribirCampo(int indice,const ReflejoScripts::ValorCampo & valor)` | Заменяет значение поля `indice` (игнорирует индексы вне диапазона) и, если есть допустимый экземпляр, заново внедряет в него все значения. |
| `bool estaCargado() const` | Возвращает `true`, если поведение загружено и допустимо. |
| `bool estaEnPlay() const` | Возвращает `true`, если `onStart` уже был вызван и скрипт не остановлен. |
| `std::string ultimoError() const` | Возвращает последнее сообщение об ошибке загрузки или выполнения. |

### [`Objetos/Componentes/Scripting/ScriptDetalle.h`](../../FunshiEngineGL/src/Objetos/Componentes/Scripting/ScriptDetalle.h)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `ReflejoScripts::DefCampo metadatosCampo(const ReflejoScripts::DefCampo & campo)` | Возвращает копию определения поля только с именем, меткой типа, типом компонента и подполями, скопированными рекурсивно. |
| `std::vector<ReflejoScripts::DefCampo> metadatosCampos(const std::vector<ReflejoScripts::DefCampo> & campos)` | Применяет `metadatosCampo` к каждому определению и возвращает итоговый вектор. |

### [`Objetos/Componentes/Scripting/ScriptSerializacion.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Scripting/ScriptSerializacion.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `std::vector<ReflejoScripts::DefCampo> metadatosDesdeValores(const std::vector<ReflejoScripts::ValorCampo> & valores)` | Восстанавливает определения полей (имя, метку и подполя) из дерева значений; для повторяющихся групп берёт структуру первого элемента. |
| `void guardarMetadatos(std::ostream & archivo,const std::vector<ReflejoScripts::DefCampo> & campos)` | Записывает в двоичном виде количество полей и для каждого — имя, метку типа и рекурсивно его подполя. |
| `std::vector<ReflejoScripts::DefCampo> cargarMetadatos(std::istream & archivo,unsigned profundidad=0)` | Рекурсивно читает определения, записанные `guardarMetadatos`, проверяя количества, длины, метки и максимальную глубину; при недопустимых данных устанавливает `failbit` и возвращает пустой вектор. |

## Objetos/Componentes/Sombras

Компонент `Sombras`, хранящий настройки тени, отбрасываемой источником света. Прикрепляется к тому же объекту, что и источник света, и рендерер обращается к нему для настройки прохода теней; ограничивает каждую настройку допустимым диапазоном и сериализуется с собственной меткой формата.

### [`Objetos/Componentes/Sombras/Sombras.h`](../../FunshiEngineGL/src/Objetos/Componentes/Sombras/Sombras.h)

#### `class Sombras`

Компонент, хранящий настройки тени источника света того же объекта: признак включения, разрешение карты теней (степень двойки), смещение в мировых единицах, силу затемнения, радиус ортографического frustum и максимальное расстояние отбрасывающих тень объектов. Рендерер ищет этот компонент у владельца каждого источника света, чтобы прочитать эти значения.

| Функция | Описание |
|---|---|
| `void serializeComponent(std::ostream * file) override` | Записывает в поток метку формата, номер версии формата (2) и шесть настроек тени в двоичном виде. Ничего не делает, если поток недопустим. |
| `void deserializeComponent(std::istream * file) override` | Читает настройки тени из потока; если маркер формата не найден или прочитанная версия меньше 2, смещение принимает значение `kSesgoPorDefecto`. Ограничивает все значения через сеттеры и, если поток недопустим, сообщает через `std::cerr` и не изменяет компонент. |
| `Sombras()` | Конструктор по умолчанию: тень включена, разрешение 1024, смещение `kSesgoPorDefecto`, сила 1, радиус 20 и расстояние 60. |
| `bool estaActivado() const` | Указывает, отбрасывает ли источник света тень. |
| `void setActivado(bool valor)` | Включает или отключает отбрасывание тени, не изменяя остальные настройки. |
| `int getResolucion() const` | Возвращает сторону карты теней в пикселях. |
| `void setResolucion(int valor)` | Устанавливает разрешение карты теней, ограничивая его диапазоном от 256 до 4096 и округляя вниз до ближайшей степени двойки. |
| `float getSesgo() const` | Возвращает смещение глубины в мировых единицах. |
| `void setSesgo(float valor)` | Устанавливает смещение (bias), ограниченное диапазоном от 0 до `kSesgoMaximo` (2). |
| `float getFuerza() const` | Возвращает силу тени от 0 (без эффекта) до 1 (полная тень). |
| `void setFuerza(float valor)` | Устанавливает силу тени, ограниченную диапазоном от 0 до 1. |
| `float getRadio() const` | Возвращает половину стороны ортографического frustum источника света. |
| `void setRadio(float valor)` | Устанавливает полусторону ортографического frustum, ограниченную диапазоном от 0,5 до 1000. |
| `float getDistancia() const` | Возвращает максимальное расстояние от источника света, до которого рисуются объекты, отбрасывающие тень. |
| `void setDistancia(float valor)` | Устанавливает максимальное расстояние теней, ограниченное диапазоном от 1 до 5000. |

## Objetos/Componentes/Terreno

Компонент ландшафта на основе heightmap и инструменты редактирования. `Terreno` хранит данные файла `.ftern` (высоты, послойную покраску и дыры), текстурные слои и реестр изменённых регионов по картам; `PincelTerreno` и `TrazoTerreno` лепят, красят и пробивают ландшафт и генерируют патчи для отмены и повтора.

### [`Objetos/Componentes/Terreno/PincelTerreno.h`](../../FunshiEngineGL/src/Objetos/Componentes/Terreno/PincelTerreno.h)

#### `enum ModoPincelTerreno`

Режим кисти ландшафта: `Subir`, `Bajar`, `Fijar` (приводит к заданной высоте), `Suavizar`, `Pintar` (увеличивает вес слоя), `Hueco` (пробивает дыры) и `Tapar` (закрывает дыры).

#### `struct OpcionesPincelTerreno`

Параметры кисти ландшафта: режим, радиус в локальных единицах, сила (0–1), жёсткость (0 — мягкий край, 1 — равномерный диск), целевая высота для `Fijar` и раскрашиваемый слой.

#### `struct ToquePincelTerreno`

Области каждой карты, изменённые проходом кисти: высоты, раскраска и дыры.

| Функция | Описание |
|---|---|
| `bool vacio() const` | Возвращает `true`, если касание кисти не изменило ни одной карты. |

#### `struct ParcheMapa`

Копия изменённой области карты ландшафта для отмены и повтора: затронутый прямоугольник, ширина строки карты, количество каналов на ячейку и содержимое этой области до и после изменения.

| Функция | Описание |
|---|---|
| `bool vacio() const` | Возвращает `true`, если сохранённый прямоугольник пуст. |

#### `struct ParcheTerreno`

Полная запись мазка кисти: разрешение ландшафта, для которого она действительна, и по одному `ParcheMapa` для высот, раскраски и дыр. Используется для отмены и повтора мазков.

| Функция | Описание |
|---|---|
| `bool vacio() const` | Возвращает `true`, если все три патча пусты. |
| `std::size_t bytes() const` | Возвращает количество байт, занимаемых данными до и после их трёх `ParcheMapa`. |

#### `class TrazoTerreno`

Мазок кисти по ландшафту от нажатия до отпускания. Копирует каждую карту при первом её изменении мазком, накапливает затронутые области и по завершении создаёт `ParcheTerreno` для отмены.

| Функция | Описание |
|---|---|
| `bool activo() const` | Возвращает `true`, если выполняется мазок. |
| `void empezar(const Terreno & terreno)` | Начинает штрих, отбрасывая предыдущий; штрих остаётся активным, только если у ландшафта есть данные, и запоминает его разрешение. |
| `ToquePincelTerreno aplicar(Terreno & terreno,const OpcionesPincelTerreno & opciones,float x,float z,float dt)` | Применяет проход кисти в рамках мазка, предварительно копируя затронутую карту при первом изменении и накапливая затронутые области. Отменяет мазок и возвращает пустое касание, если во время мазка изменились разрешение или каналы данных ландшафта. |
| `ParcheTerreno terminar(const Terreno & terreno)` | Завершает мазок и возвращает `ParcheTerreno` с состоянием до и после затронутых регионов каждой скопированной карты; возвращает его пустым, если мазок не был активен или ландшафт изменил разрешение. Всегда оставляет мазок отменённым. |
| `void cancelar()` | Отменяет мазок и освобождает копии карт и накопленные области. |
| `const std::vector<std::uint16_t> * alturasIniciales() const` | Возвращает высоты ландшафта на момент начала мазка или `nullptr`, если мазок не активен или ещё не изменял высоты. |

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `float peso(float t,float dureza)` | Возвращает вес кисти на нормализованном расстоянии `t`: 1 внутри ядра, определяемого жёсткостью, плавный спад (smoothstep) до края и 0 начиная с `t = 1`. |
| `ToquePincelTerreno aplicar(Terreno & terreno,const OpcionesPincelTerreno & opciones,float x,float z,float dt)` | Применяет проход кисти в локальной позиции (`x`, `z`) к карте, соответствующей режиму, и отмечает в ландшафте изменённую область. Возвращает касание, пустое, если у ландшафта нет данных или радиус или `dt` не положительны. |
| `bool cortarRayo(const Terreno & terreno,const glm::vec3 & origen,const glm::vec3 & direccion,glm::vec3 & punto,const std::vector<std::uint16_t> * alturas=nullptr)` | Вычисляет пересечение луча в локальном пространстве с поверхностью ландшафта, используя текущие высоты или альтернативную карту высот `alturas`, если она имеет правильный размер: отсекает луч боксом ландшафта, продвигается шагами в половину ячейки и уточняет результат бисекцией. Возвращает `true` и точку, если пересечение есть. |
| `bool aplicarParche(Terreno & terreno,const ParcheTerreno & parche,bool antes)` | Применяет к ландшафту предыдущее или последующее состояние `ParcheTerreno` (раскраску — только если каналы splatmap совпадают) и отмечает изменённую область. Возвращает `false`, если разрешение не совпадает или ничего не было применено. |

### [`Objetos/Componentes/Terreno/PincelTerreno.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Terreno/PincelTerreno.cpp)

#### `enum (анонимное)::MapaPincel`

Карта ландшафта, на которую воздействует режим кисти: `Alturas`, `Splat` (раскраска слоёв) или `Huecos`.

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `MapaPincel mapaDe(ModoPincelTerreno modo)` | Возвращает карту, которую изменяет каждый режим кисти: `Pintar` воздействует на splatmap, `Hueco` и `Tapar` — на карту выемок, остальные — на высоты. |
| `void agregar(RectMapa & rect,int x,int z)` | Расширяет прямоугольник так, чтобы он включал ячейку (`x`, `z`). |
| `void rango(float centro,float radio,float paso,int maximo,int & i0,int & i1)` | Вычисляет диапазон индексов `[i0, i1]` сетки с шагом `paso`, покрывающий `centro ± radio`, ограниченный `[0, maximo]`. |
| `RegionTerreno regionVertices(const fa::DatosTerrenoAsset & d,const ToquePincelTerreno & t)` | Преобразует регионы, затронутые кистью, в регион вершин heightmap: объединяет регион высот, регион покраски, масштабированный из разрешения splatmap с запасом в одну вершину, и регион дыр, расширенный на одну вершину. |
| `void marcar(Terreno & terreno,const ToquePincelTerreno & t)` | Уведомляет ландшафт об области вершин, затронутой касанием, указывая, какие карты изменились; ничего не делает, если касание пусто. |
| `std::uint16_t aAltura(float valor)` | Округляет значение и ограничивает его диапазоном 16-битных беззнаковых чисел для сохранения в качестве высоты. |
| `ToquePincelTerreno pincelAlturas(fa::DatosTerrenoAsset & d,const OpcionesPincelTerreno & o,float cx,float cz,float dt)` | Применяет один проход кисти высот в (`cx`, `cz`): в зависимости от режима поднимает, опускает, приводит к целевой высоте или сглаживает средним по соседям 3 × 3 (считанным из предварительной копии), взвешивая по радиальному весу кисти и по `dt`. Возвращает изменённые ячейки. |
| `ToquePincelTerreno pincelPintura(fa::DatosTerrenoAsset & d,const OpcionesPincelTerreno & o,float cx,float cz,float dt)` | Применяет один проход кисти окрашивания: увеличивает вес выбранного слоя в каждом текселе splatmap внутри радиуса и пропорционально уменьшает остальные каналы, чтобы сумма оставалась 255. Возвращает пустое касание, если splatmap или слой недопустимы. |
| `ToquePincelTerreno pincelHuecos(fa::DatosTerrenoAsset & d,const OpcionesPincelTerreno & o,float cx,float cz)` | Помечает как выемку (`Hueco`) или как сплошную (`Tapar`) каждую ячейку карты выемок, центр которой попадает в радиус, без применения жёсткости. Возвращает изменённые ячейки. |
| `template<typename T> void copiarRect(const std::vector<T> & origen,int lado,int canales,const RectMapa & r,std::vector<T> & destino)` | Копирует в `destino` прямоугольник `r` карты со стороной `lado` с `canales` значениями на ячейку. |
| `template<typename T> void pegarRect(std::vector<T> & destino,int lado,int canales,const RectMapa & r,const std::vector<T> & origen)` | Записывает содержимое `origen` в прямоугольник `r` карты со стороной `lado` и `canales` значениями на ячейку. |
| `template<typename T> ParcheMapa<T> armarParche(const std::vector<T> & antes,const std::vector<T> & despues,int lado,int canales,const RectMapa & rect)` | Создаёт `ParcheMapa` с содержимым прямоугольника до и после изменения; возвращает его пустым, если прямоугольник пуст. |
| `template<typename T> bool pegarParche(std::vector<T> & mapa,const ParcheMapa<T> & parche,bool antes)` | Записывает в карту предыдущее (`antes` истинно) или последующее состояние, сохранённое в `ParcheMapa`. Возвращает `false`, если патч пуст или карта меньше требуемого. |

### [`Objetos/Componentes/Terreno/Terreno.h`](../../FunshiEngineGL/src/Objetos/Componentes/Terreno/Terreno.h)

#### `enum MapaTerreno`

Карты ландшафта с собственной ревизией: `Alturas`, `Pintura` и `Huecos`.

#### `struct RegionTerreno`

Прямоугольная область вершин карты высот с включающими границами; считается пустой, если конечная граница меньше начальной.

| Функция | Описание |
|---|---|
| `bool vacia() const` | Возвращает `true`, если регион не содержит ни одной вершины. |
| `void unir(const RegionTerreno & otra)` | Расширяет регион так, чтобы он также содержал `otra`; если регион пуст, принимает другой. |

#### `struct CapaTerreno`

Слой раскраски ландшафта: имя, цвет, текстура и мировой размер каждого повторения, необязательная карта нормалей с её интенсивностью (0–2) и стохастическая выборка против повторяемости.

#### `struct EstadoCapasTerreno`

Снимок слоёв ландшафта и, при необходимости, splatmap с количеством его каналов; используется для отмены изменений слоёв.

#### `class Terreno`

Компонент ландшафта на основе карты высот, хранящейся в файле `.ftern`. Хранит данные (высоты, splatmap слоёв и карту дыр), список слоёв раскраски и параметры отрисовки и ведёт ревизии и журнал изменённых областей по картам, чтобы рендерер и коллайдер перестраивали только изменённое; кисти редактируют его через `PincelTerreno`.

| Функция | Описание |
|---|---|
| `~Terreno() = default` | Деструктор по умолчанию; освобождает данные ландшафта. |
| `static int canalesPara(int capas)` | Возвращает количество каналов splatmap, необходимое для заданного количества слоёв: минимум 4, с округлением вверх до кратного 4. |
| `Terreno()` | Конструктор: создаёт четыре начальных слоя с именем, цветом и размером текстуры по умолчанию, без загруженных данных. |
| `const std::string & getRutaDatos() const` | Возвращает путь к файлу `.ftern` ландшафта. |
| `void setRutaDatos(const std::string & ruta)` | Изменяет путь к `.ftern`, не перечитывая его; если у ландшафта ещё не было данных, загружает их по этому пути. |
| `bool cargarDatos(const std::string & ruta)` | Загружает данные из `.ftern` по пути `ruta` и сохраняет его как путь ландшафта. Если путь пуст или чтение не удалось, оставляет ландшафт без данных, а причину — в последней ошибке. Возвращает `true`, если загрузка выполнена. |
| `bool guardarDatos()` | Записывает данные в текущий `.ftern`; эквивалентно `guardarDatosComo` с путём ландшафта. |
| `bool guardarDatosComo(const std::string & ruta)` | Записывает данные в `.ftern` по пути `ruta`, который становится путём ландшафта, и сбрасывает отметку несохранённых изменений. Возвращает `false` с причиной в последней ошибке, если данных нет, путь пуст или запись не удалась. |
| `bool generar(const funshi::assets::ParametrosGeneracionTerreno & parametros,const std::string & rutaDestino)` | Генерирует процедурный ландшафт с указанными параметрами, сохраняет его в `rutaDestino` и назначает как данные ландшафта. Возвращает `false` с причиной в последней ошибке, если генерация или сохранение не удались. |
| `bool crearPlano(int resolucion,float ancho,float alto,float largo,float alturaNormalizada,const std::string & rutaDestino)` | Создаёт плоский ландшафт заданного разрешения (2^n + 1 в допустимом диапазоне) на указанной нормализованной высоте с закрашенным первым слоем, без дыр, сохраняет его в `rutaDestino` и назначает. Возвращает `false` с причиной, если разрешение недопустимо или сохранение не удалось. |
| `bool cambiarResolucion(int resolucion)` | Изменяет количество вершин на сторону, передискретизируя высоты и дыры без изменения раскраски, и помечает все карты как изменённые. Возвращает `false` с причиной, если данных нет или разрешение недопустимо. |
| `std::shared_ptr<const funshi::assets::DatosTerrenoAsset> copiaDatos() const` | Возвращает общую неизменяемую копию текущих данных для отмены изменений, заменяющих всю карту, или `nullptr`, если данных нет. |
| `void restaurarDatos(const funshi::assets::DatosTerrenoAsset & datos)` | Заменяет данные копией `datos`, не меняя путь, приводит каналы splatmap в соответствие с текущими слоями и помечает все карты как изменённые. |
| `bool tieneDatos() const` | Возвращает `true`, если есть данные с разрешением не менее 2 и непустой heightmap. |
| `const funshi::assets::DatosTerrenoAsset * datos() const` | Возвращает указатель только для чтения на данные ландшафта или `nullptr`, если их нет. |
| `funshi::assets::DatosTerrenoAsset * datosEditables()` | Возвращает изменяемый указатель на данные для кистей; после их изменения необходимо уведомить с помощью `marcarModificado` или `marcarRegion`. |
| `void marcarModificado(bool alturas,bool pintura,bool huecos)` | Помечает указанные карты как полностью изменённые (новая ревизия и очищенный журнал), а ландшафт — как изменённый и несохранённый. |
| `void marcarRegion(const RegionTerreno & region,bool alturas,bool pintura,bool huecos)` | Регистрирует изменение в области вершин для каждой указанной карты с новой ревизией; хранит последние 256 изменений на карту и при отбрасывании одного продвигает базовую ревизию. Помечает ландшафт как изменённый и несохранённый. |
| `bool regionDesde(MapaTerreno mapa,std::uint64_t vista,RegionTerreno & region) const` | Вычисляет в `region` объединение изменений карты после ревизии `vista`. Возвращает `false`, если эта ревизия старше базы журнала; в этом случае нужно перестроить всю карту. |
| `bool tieneCambiosSinGuardar() const` | Возвращает `true`, если в данных есть изменения, не записанные в `.ftern`. |
| `const std::string & getUltimoError() const` | Возвращает причину последней ошибки загрузки, сохранения или редактирования. |
| `float ancho() const` | Возвращает ширину ландшафта в локальном пространстве (ось X) или 0 при отсутствии данных. |
| `float alto() const` | Возвращает максимальную высоту ландшафта в локальном пространстве (ось Y) или 0 при отсутствии данных. |
| `float largo() const` | Возвращает длину ландшафта в локальном пространстве (ось Z) или 0 при отсутствии данных. |
| `int resolucion() const` | Возвращает количество вершин на сторону heightmap или 0 при отсутствии данных. |
| `void setTamano(float ancho,float alto,float largo)` | Изменяет размер ландшафта в мире (минимум 0.01 по каждой оси), не изменяя нормализованные высоты, и помечает высоты как изменённые. |
| `float alturaEn(float x,float z) const` | Возвращает билинейно интерполированную высоту в локальной позиции (`x`, `z`); вне ландшафта берёт высоту ближайшего края, а при отсутствии данных возвращает 0. |
| `std::array<float,3> normalEn(float x,float z) const` | Возвращает нормализованную нормаль поверхности в (`x`, `z`), вычисленную по центральным разностям высоты; без данных возвращает (0, 1, 0). |
| `bool esHuecoEn(float x,float z) const` | Возвращает `true`, если локальная позиция (`x`, `z`) попадает в ячейку, помеченную как дыра. |
| `int capaDominanteEn(float x,float z) const` | Возвращает индекс слоя с наибольшим весом в splatmap в локальной позиции (`x`, `z`) или -1, если нет данных или splatmap. |
| `int cantidadCapas() const` | Возвращает количество слоёв раскраски. |
| `const std::vector<CapaTerreno> & capas() const` | Возвращает список слоёв раскраски. |
| `const CapaTerreno & capa(int indice) const` | Возвращает слой с указанным индексом, ограниченным диапазоном списка. |
| `int agregarCapa(const CapaTerreno & capa)` | Добавляет слой в конец без веса в splatmap, ограничивая его цвет и размер текстуры, и при необходимости расширяет каналы splatmap. Возвращает его индекс или -1, если слоёв уже 256. |
| `CapaTerreno capaNueva() const` | Возвращает новый слой с первым свободным именем `"Capa N"` и цветом из палитры в зависимости от количества слоёв. |
| `bool quitarCapa(int indice)` | Удаляет слой с этим индексом: сдвигает последующие каналы, распределяет его вес между оставшимися слоями пропорционально их текущему весу (или назначает его первому) и сокращает каналы, если они лишние. Возвращает `false`, если индекс недопустим или это единственный слой. |
| `void setCantidadCapas(int cantidad)` | Настраивает количество слоёв (от 1 до 256), добавляя новые слои или удаляя последние. |
| `void setCapaNombre(int indice,const std::string & nombre)` | Изменяет имя указанного слоя и увеличивает ревизию слоёв; игнорирует индексы вне диапазона. |
| `void setCapaColor(int indice,float r,float g,float b)` | Изменяет цвет указанного слоя, ограничивая каждый компонент диапазоном [0, 1], и увеличивает ревизию слоёв. |
| `void setCapaTextura(int indice,const std::string & ruta)` | Изменяет путь к текстуре указанного слоя и увеличивает ревизию слоёв. |
| `void setCapaTamanoTextura(int indice,float tamano)` | Изменяет мировой размер каждого повторения текстуры слоя (минимум 0.01) и увеличивает ревизию слоёв; игнорирует неконечные значения. |
| `void setCapaNormal(int indice,const std::string & ruta)` | Изменяет путь к карте нормалей указанного слоя и увеличивает ревизию слоёв. |
| `void setCapaFuerzaNormal(int indice,float fuerza)` | Изменяет интенсивность карты нормалей слоя, ограниченную диапазоном [0, 2], и увеличивает ревизию слоёв; игнорирует неконечные значения. |
| `void setCapaAntiTiling(int indice,bool activar)` | Включает или отключает выборку против повторений для указанного слоя и увеличивает ревизию слоёв. |
| `EstadoCapasTerreno estadoCapas(bool conPintura) const` | Возвращает снимок слоёв и, если `conPintura` истинно и есть данные, splatmap с количеством его каналов. |
| `void restaurarCapas(const EstadoCapasTerreno & estado)` | Восстанавливает слои из снимка и, если он включает splatmap и размер совпадает, заменяет splatmap целиком, помечая покраску как изменённую; затем настраивает каналы и увеличивает ревизию слоёв. |
| `float getDistanciaDetalle() const` | Возвращает расстояние, до которого рисуется полная детализация ландшафта (0 = автоматически). |
| `void setDistanciaDetalle(float distancia)` | Устанавливает дистанцию полной детализации, неотрицательную; игнорирует неконечные значения. |
| `float getContrasteMezcla() const` | Возвращает контраст смешивания слоёв по высоте (0 = линейное смешивание). |
| `void setContrasteMezcla(float contraste)` | Устанавливает контраст смешивания по высоте, ограниченный диапазоном [0, 8]; игнорирует неконечные значения. |
| `std::uint64_t revisionAlturas() const` | Возвращает текущую ревизию карты высот. |
| `std::uint64_t revisionPintura() const` | Возвращает текущую ревизию splatmap. |
| `std::uint64_t revisionHuecos() const` | Возвращает текущую ревизию карты дыр. |
| `std::uint64_t revisionCapas() const` | Возвращает текущую ревизию списка слоёв. |
| `void onLoaded(GameObject & dueno) override` | По завершении загрузки объекта в сцену считывает данные `.ftern`, если есть путь и данных ещё нет. |
| `void serializeComponent(std::ostream * file) override` | Сериализует компонент в двоичном виде: если есть несохранённые изменения, сначала записывает `.ftern`, а затем записывает заголовок `FTE1`, версию, относительный путь к данным, дистанцию детализации, контраст смешивания и каждый слой с его относительными путями. |
| `void deserializeComponent(std::istream * file) override` | Читает компонент из двоичного формата: проверяет заголовок (если он не совпадает, возвращает поток назад), принимает версии от 1 до текущей, заполняя отсутствующие поля значениями по умолчанию, корректирует количество слоёв и преобразует пути в абсолютные. Данные `.ftern` загружаются позже в `onLoaded`. |
| `std::uint64_t & revision(MapaTerreno mapa)` | Возвращает изменяемую ссылку на счётчик ревизий указанной карты. |
| `std::uint64_t revision(MapaTerreno mapa) const` | Возвращает значение ревизии указанной карты. |
| `void cambioCompleto(MapaTerreno mapa)` | Помечает карту как полностью изменённую: увеличивает её ревизию, устанавливает её как базовую и очищает её журнал изменений. |
| `void asignarDatos(std::unique_ptr<funshi::assets::DatosTerrenoAsset> datos,const std::string & ruta)` | Принимает владение новыми данными и их путём, очищает ошибку и отметку несохранённых изменений, подгоняет каналы под слои и помечает все три карты как полностью изменённые. |
| `bool ajustarCanales()` | Расширяет каналы splatmap, если этого требует количество слоёв, и помечает раскраску как изменённую. Возвращает `true`, если каналы были перераспределены. |
| `void reacomodarCanales(int canales)` | Перестраивает splatmap на `canales` каналов на тексель (кратно 4, не менее 4), копируя существующие значения и дополняя нулями. |
| `bool celdaEn(float x,float z,float & fx,float & fz) const` | Преобразует локальную позицию (`x`, `z`) в дробные координаты ячейки, ограниченные пределами ландшафта. Возвращает `false`, если данных нет или размеры не положительны. |

#### `struct Terreno::RegistroCambios`

Журнал последних изменений карты по областям: базовая ревизия, начиная с которой их можно восстановить, и очередь пар из ревизии и области.

### [`Objetos/Componentes/Terreno/TerrenoCapas.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Terreno/TerrenoCapas.cpp)

#### `struct (анонимное)::CapaPorDefecto`

Значения по умолчанию начального слоя ландшафта: имя, цвет и размер текстуры.

### [`Objetos/Componentes/Terreno/TerrenoSerializacion.cpp`](../../FunshiEngineGL/src/Objetos/Componentes/Terreno/TerrenoSerializacion.cpp)

#### Свободные и внутренние функции

| Функция | Описание |
|---|---|
| `void escribirCadena(std::ostream * file,const std::string & texto)` | Записывает `texto` в двоичный поток как длину `uint32_t`, за которой следуют его байты. |
| `void leerCadena(std::istream * file,std::string & texto)` | Считывает из потока строку с префиксом её 32-битной длины; если длина превышает 4096, пропускает её и оставляет строку пустой. |
| `void escribirFloat(std::ostream * file,float valor)` | Записывает `float` в двоичном виде в поток. |
| `float leerFloat(std::istream * file,float porDefecto)` | Считывает двоичный `float` из потока; возвращает `porDefecto`, если прочитанное значение не конечно. |
| `std::string relativa(const std::string & ruta)` | Преобразует абсолютный путь в относительный к корню ассетов; пустые пути возвращаются без изменений. |
| `std::string absoluta(const std::string & ruta)` | Преобразует сохранённый относительный путь в абсолютный относительно корня ассетов; пустые пути возвращаются без изменений. |
